/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * scheduler.c - the delay table: functions that run once, or repeat, after a number of milliseconds.
 *
 * Re-written over hal.h from the reference's scheduler.c (commit 83b9ff0; same public interface and the same slot protocol:
 * allocate and lock a slot with an atomic test-and-set, cancel with an atomic bit set, run from the main loop). What changed:
 *   - no S12X assembly and no compiler intrinsics: hal_test_and_set / hal_set_bits / hal_irq_save / hal_irq_restore;
 *   - time comes from the tick period the port reports, in microseconds, with the sub-millisecond remainder carried, so a
 *     port whose tick is not a whole number of milliseconds keeps correct time (the reference counted every tick as exactly
 *     one millisecond, which runs a 1.0833 ms tick about 8 % slow);
 *   - no dead code (the reference carried about 150 lines of commented-out earlier versions).
 * Contexts: update_delay_count() is called from the tick (ISR); everything else from the main loop; schedule_*() and
 * unschedule() may also be called from the tick or an edge ISR. One interrupt level (hal.h).
 */
#include "scheduler.h"
#include "console.h"
#include "hal.h"

#define DELAY_TABLE_SIZE 25

typedef struct {
  sfp func;
  void *argptr;
  uint32_t time_remaining;
  volatile uint8_t flags;
} DelayItem;

enum {
  TIMER_FLAG_CANCELED  = 0x20, /* cancel this entry; if it is running now it will not run again, even if it reschedules itself */
  TIMER_FLAG_LOCKED    = 0x40, /* an entry is being worked on */
  TIMER_FLAG_ALLOCATED = 0x80  /* the slot is in use */
};

static DelayItem delay_table[DELAY_TABLE_SIZE];

/* Elapsed time since start, in whole milliseconds, plus the microseconds not yet a millisecond. Written by the tick only. */
static volatile uint32_t elapsed_ms;
static volatile uint32_t elapsed_us_rem;
/* What the main loop has already accounted for. */
static uint32_t last_read_ms;

static bool lock_entry(DelayItem *d)     { return hal_test_and_set(&d->flags, TIMER_FLAG_LOCKED); }
static void unlock_entry(DelayItem *d)   { hal_irq_state_t s = hal_irq_save(); d->flags = (uint8_t)(d->flags & (uint8_t)~TIMER_FLAG_LOCKED); hal_irq_restore(s); }
static bool allocate_entry(DelayItem *d) { return hal_test_and_set(&d->flags, TIMER_FLAG_ALLOCATED); }

static void clear_delay_item(DelayItem *d) {
  d->func = NULL;
  d->argptr = NULL;
  d->time_remaining = 0;
  d->flags = 0; /* last: frees the slot */
}

static DelayItem *find_live(sfp funcptr) {
  uint8_t i;
  DelayItem *found = NULL;
  for (i = 0; i < DELAY_TABLE_SIZE; i++) {
    if ((delay_table[i].flags & TIMER_FLAG_ALLOCATED) && ((delay_table[i].flags & TIMER_FLAG_CANCELED) == 0) &&
        delay_table[i].func == funcptr) {
      found = &delay_table[i];
    }
  }
  return found;
}

static void add_to_delay_table(uint32_t time, sfp funcptr, void *argptr) {
  uint8_t i;
  for (i = 0; i < DELAY_TABLE_SIZE; i++) {
    DelayItem *d = &delay_table[i];
    if ((d->flags & TIMER_FLAG_ALLOCATED) == 0 && lock_entry(d)) {
      if (allocate_entry(d)) {
        d->func = funcptr;
        d->argptr = argptr;
        d->time_remaining = time;
        unlock_entry(d);
        return;
      }
      unlock_entry(d);
    }
  }
  PrintConsoleString("Schedule Overflow\r\n", 0); /* the table is full: the request is lost (the reference did the same) */
}

void init_delay_table(void) {
  uint8_t i;
  for (i = 0; i < DELAY_TABLE_SIZE; i++) clear_delay_item(&delay_table[i]);
  elapsed_ms = 0;
  elapsed_us_rem = 0;
  last_read_ms = 0;
}

/* Add the function unless it is already scheduled and not cancelled; if it is, leave its timer running. */
void schedule_if_unscheduled(uint32_t time, sfp funcptr, void *argptr) {
  if (find_live(funcptr) != NULL) return;
  add_to_delay_table(time, funcptr, argptr);
}

/* Add the function, or restart the timer of the one already scheduled. time is in milliseconds. */
void schedule_and_reset(uint32_t time, sfp funcptr, void *argptr) {
  DelayItem *d = find_live(funcptr);
  if (d == NULL) {
    add_to_delay_table(time, funcptr, argptr);
  } else if (lock_entry(d)) {
    d->time_remaining = time;
    unlock_entry(d);
  } else {
    PrintConsoleString("schedule reset failure\r\n", 0);
  }
}

/* Cancel every scheduled instance of the function. Only this function sets the cancel bit, so no lock is needed. */
void unschedule(sfp funcptr) {
  uint8_t i;
  for (i = 0; i < DELAY_TABLE_SIZE; i++) {
    if (delay_table[i].func == funcptr) hal_set_bits(&delay_table[i].flags, TIMER_FLAG_CANCELED);
  }
}

/* The tick: one more hal_tick_period_us() of time has passed. */
void update_delay_count(void) {
  uint32_t us = elapsed_us_rem + hal_tick_period_us();
  elapsed_ms += us / 1000UL;
  elapsed_us_rem = us % 1000UL;
}

uint32_t GetCurrentRTITime(void) {
  uint32_t now;
  hal_irq_state_t s = hal_irq_save();   /* four bytes: the tick must not change them half way */
  now = elapsed_ms;
  hal_irq_restore(s);
  return now;
}

/* Milliseconds since the previous call (modulo 2^32). The read of elapsed_ms must not tear against the tick. */
static uint32_t get_elapsed_time(void) {
  uint32_t now, delta;
  hal_irq_state_t s = hal_irq_save();
  now = elapsed_ms;
  hal_irq_restore(s);
  delta = now - last_read_ms;
  last_read_ms = now;
  return delta;
}

static void decrement_time_remaining(DelayItem *d, uint32_t millis_elapsed) {
  if (d->flags & TIMER_FLAG_CANCELED) d->time_remaining = 0;
  if (d->time_remaining != 0) {
    if (d->time_remaining <= millis_elapsed) d->time_remaining = 0;
    else d->time_remaining -= millis_elapsed;
  }
}

/* The functions run from the main loop, but on what the tick works on as well: the state machines, the LIN signals (a write reads, changes and writes back a byte that signals share) and the information
   codes. So they run as the tick does, with interrupts masked, and one that the tick has cancelled meanwhile does not run any more. They must be as short as the tick's own work. */
static void process_delay_entry(DelayItem *d) {
  if (d->time_remaining == 0 && lock_entry(d)) {
    hal_irq_state_t s = hal_irq_save();
    /* the time is tested again after the lock, and the function pointer must be set */
    if (d->func != NULL && d->time_remaining == 0) {
      if ((d->flags & TIMER_FLAG_CANCELED) == 0) {
        uint32_t resch_time = d->func(d->argptr);
        if (resch_time != 0) {
          d->time_remaining = resch_time;
          unlock_entry(d);
        } else {
          clear_delay_item(d); /* not rescheduled */
        }
      } else {
        clear_delay_item(d); /* cancelled */
      }
    } else {
      unlock_entry(d);
    }
    hal_irq_restore(s);
  }
}

void process_delay_table(void) {
  uint8_t i;
  uint32_t millis_elapsed = get_elapsed_time();
  if (millis_elapsed > 0) {
    for (i = 0; i < DELAY_TABLE_SIZE; i++) {
      if (delay_table[i].flags & TIMER_FLAG_ALLOCATED) {
        decrement_time_remaining(&delay_table[i], millis_elapsed);
        process_delay_entry(&delay_table[i]);
      }
    }
  }
}
