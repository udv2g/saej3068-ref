/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* EV: the inlet's lock and the stop button (lock.h).

   The lock. pilot.c says whether it is wanted (ev_lock_wanted_p()). Then it is driven in pulses of LOCK_PULSE, with at least LOCK_PAUSE between the end of one and the start of the next, whichever
   way, until hal_lock_sense() confirms it; not while the connector is out. After LOCK_TRIES pulses in vain it is a lock fault: one pulse that opens the inlet, so that a pin that is in although the switch
   does not say so holds nobody; then no more, no charging and information code 23h until the connector is out, the lock is not wanted any more or the user presses the button.
   The switch only confirms a pulse, since it may have failed: "locked" counts after a pulse that locks, and "open" does not count after one, both when the pulse is over. So one pulse at least goes in the
   direction wanted. A switch that says "locked" for ever cannot be told from a sound one after such a pulse.
   It is opened when it is not wanted, and not before S2 has been open for TSEopen (3 s): by then the SE has opened the contactor (9.7.4.2, 9.7.5.3). SeAvailableCurrentX = 0 is no proof of that: an SE that
   stops by itself shows it while its contactor is still closed (9.7.5.1). An inlet that does not open is tried again for ever, after LOCK_TRIES pulses every LOCK_SLOW.

   An inlet that opens while S2 is closed (10.8.5): the EV's current limit is 0 at once (inlet_locked_p() is FALSE), and after Tglitch it is a stop by the user, as by the button.

   The stop button. A press counts once, until the button has been released. It stops the charging in order (pilot.c), and the inlet opens as above. The stop ends when the connector is out, or
   EV_STOP_RECOVERY after the last press: if the connector has then been in for LOCK_CONNECTOR_STEADY, the inlet is locked, and with its confirmation charging may start again. If something else is against
   charging, such as the user's request on the console or a vehicle that wants no more, the stop just ends and the inlet stays open. Restarts of the control sequence, missing
   headers, CP level 0 and LIN sleep neither end nor start that time again. */
#include "lock.h"
#include "lincp_defs.h"
#include "pilot.h"
#include "lin-cp.h"
#include "lin_sleep.h"
#include "scheduler.h"
#include "console.h"
#include "info_codes.h"
#include "info_code_handler.h"
#include "hal.h"

#ifdef EV_CONFIG

#define SERVICE_MS 10U
#define SAME_READS 3U                 /* so many equal looks at the lock or the button: 30 ms, well under TEV_unlocked (100 ms, 10.8.5.1) */

typedef struct {
  uint8_t  slice;                     /* ticks to the next look */
  uint8_t  read, reads;               /* the last answer of the lock's monitoring, and how often in a row */
  uint8_t  state;                     /* hal_lock_state_t: the switch, debounced, since the last pulse */
  uint8_t  last;                      /* hal_lock_drive_t: the last pulse; HAL_LOCK_COAST: none since the start */
  bool     driving;                   /* a pulse is on */
  uint8_t  tries;                     /* pulses in vain in the direction wanted now */
  bool     toward_locked;             /* that direction */
  bool     fault;
  bool     let_go;                    /* the fault has just begun: one pulse that opens the inlet */
  bool     ended;                     /* the connector is out, and what belongs to the connection has been cleared */
  bool     paused;                    /* a pulse has ended, and LOCK_PAUSE is not over */
  uint32_t at;                        /* start of the pulse, then its end */
  uint32_t in_since;                  /* the connector (0: it is out) */
  uint32_t open_since;                /* the inlet is open with S2 closed (0: it is not) */
  bool     button, button_told;
  uint8_t  button_reads;
  uint32_t pressed_at;                /* the last press */
  bool     stopped;                   /* the user's stop by the button, or by opening the inlet by hand */
  bool     relock;
} inlet_t;
static inlet_t inlet[2];

static uint32_t now1(void) { return GetCurrentRTITime() | 1U; }   /* never 0 */
static bool since1(uint32_t t, uint32_t ms) { return (bool)((uint32_t)(now1() - t) >= ms); }

static void say(uint8_t ch, const char *what) {
  PrintConsoleString(ch ? "Inlet ch B: " : "Inlet ch A: ", 0);
  PrintConsoleString(what, 0);
  PrintConsoleString("\r\n", 0);
}

void inlet_init(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  p->slice = 0;
  p->read = (uint8_t)HAL_LOCK_NOT_KNOWN;
  p->reads = 0;
  p->state = (uint8_t)HAL_LOCK_NOT_KNOWN;
  p->last = (uint8_t)HAL_LOCK_COAST;
  p->driving = FALSE;
  p->tries = 0;
  p->toward_locked = FALSE;
  p->fault = FALSE;
  p->let_go = FALSE;
  p->ended = FALSE;
  p->paused = FALSE;
  p->at = 0;
  p->in_since = 0;
  p->open_since = 0;
  p->button = FALSE;
  p->button_told = FALSE;
  p->button_reads = 0;
  p->pressed_at = 0;
  p->stopped = FALSE;
  p->relock = FALSE;
}

bool inlet_locked_p(uint8_t ch) {
#if INLET_LOCK_TYPE == NONE
  (void)ch;
  return TRUE;
#else
  return (bool)(inlet[ch].state == (uint8_t)HAL_LOCK_LOCKED && inlet[ch].last == (uint8_t)HAL_LOCK_LOCK);
#endif
}
#if INLET_LOCK_TYPE != NONE
static bool open_p(uint8_t ch) { return (bool)(inlet[ch].state == (uint8_t)HAL_LOCK_UNLOCKED && inlet[ch].last != (uint8_t)HAL_LOCK_LOCK); }
#endif
bool inlet_relocks_p(uint8_t ch) { return inlet[ch].relock; }
bool inlet_stopped_p(uint8_t ch) { return inlet[ch].stopped; }

uint8_t inlet_lock_code(uint8_t ch) {
#if INLET_LOCK_TYPE == NONE
  (void)ch;
  return 5U;
#else
  if (inlet[ch].fault) return 6U;
  if (inlet[ch].driving) return 2U;
  return inlet_locked_p(ch) ? 1U : (open_p(ch) ? 0U : 7U);
#endif
}
uint8_t inlet_override_code(uint8_t ch) {
#ifdef EV_INLET_STOP_BUTTON
  return inlet[ch].stopped ? 1U : 0U;
#else
  (void)ch;
  return 3U;
#endif
}

#if INLET_LOCK_TYPE != NONE || defined(EV_INLET_STOP_BUTTON)
/* the user's stop begins, or its time starts again */
static void stop(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  p->stopped = TRUE;
  p->relock = FALSE;
  p->pressed_at = now1();
  p->fault = FALSE;                                      /* the user is there: the inlet opens, and the next attempt to lock it counts afresh */
  disable_desire_to_charge(ch, CHARGING_DISABLED_BUTTON);
  (void)set_info_code(ch, EVINFOENTRY_CHARGING_DELAYED);
}
#endif

static void stop_ends(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  if (!p->stopped) return;
  p->stopped = FALSE;
  p->relock = FALSE;
  enable_desire_to_charge(ch, CHARGING_DISABLED_BUTTON);
  (void)clear_info_code(ch, EVINFOENTRY_CHARGING_DELAYED);
}

void inlet_connection_ended(uint8_t ch) {
  stop_ends(ch);                                         /* in every tick: a press without a connector stops nothing, and the next plug-in charges at once */
  if (inlet[ch].ended) return;                           /* once: the pulses in vain go on counting while the connector is out */
  inlet[ch].ended = TRUE;
  inlet[ch].fault = FALSE;
  inlet[ch].tries = 0;
}

#ifdef EV_INLET_STOP_BUTTON
static void look_at_the_button(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  if (hal_stop_button(ch) == p->button) {
    p->button_reads = 0;
  } else if (++p->button_reads >= SAME_READS) {
    p->button_reads = 0;
    p->button = (bool)!p->button;
    p->button_told = FALSE;
    if (p->button) {
      say(ch, "stop button");
      stop(ch);
    }
  }
  if (p->button && !p->button_told && since1(p->pressed_at, EV_STOP_BUTTON_STUCK)) {   /* it has stopped the charging once; held down, it does not keep it off */
    p->button_told = TRUE;
    say(ch, "the stop button is stuck");
  }
}
#endif

#if INLET_LOCK_TYPE != NONE
static void look_at_the_lock(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  uint8_t r;
  if (p->driving) { p->reads = 0; return; }   /* what the switch says while the lock moves does not count */
  r = (uint8_t)hal_lock_sense(ch);
  if (r != p->read) { p->read = r; p->reads = 0; }
  /* "not known" is no news for Tglitch: a lock may say nothing while it moves */
  if (p->reads < ((r == (uint8_t)HAL_LOCK_NOT_KNOWN) ? (uint8_t)(T_GLITCH / SERVICE_MS) : (uint8_t)SAME_READS)) p->reads++;
  else p->state = r;
}

static void pulse(uint8_t ch, bool lock_it) {
  inlet_t *p = &inlet[ch];
  p->driving = TRUE;
  p->last = lock_it ? (uint8_t)HAL_LOCK_LOCK : (uint8_t)HAL_LOCK_UNLOCK;
  p->state = (uint8_t)HAL_LOCK_NOT_KNOWN;
  p->reads = 0;
  p->paused = TRUE;
  p->at = now1();
  if (p->tries < 255U) p->tries++;
  hal_lock_drive(ch, lock_it ? HAL_LOCK_LOCK : HAL_LOCK_UNLOCK);
}

static void drive_the_lock(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  bool wanted = ev_lock_wanted_p(ch);
  if (p->driving) {
    if (!since1(p->at, LOCK_PULSE)) return;
    hal_lock_drive(ch, HAL_LOCK_COAST);
    p->driving = FALSE;
    p->at = now1();
    return;
  }
  if (p->paused && since1(p->at, LOCK_PAUSE)) p->paused = FALSE;
  if (wanted != p->toward_locked) { p->toward_locked = wanted; p->tries = 0; p->fault = FALSE; p->let_go = FALSE; }
  if (wanted) {
    if (inlet_locked_p(ch)) {
      if (p->tries) say(ch, "locked");
      p->tries = 0;
      p->fault = FALSE;
      (void)clear_info_code(ch, EVINFOENTRY_CHARGING_DELAYED_LOCK);
    } else if (p->fault) {
      if (p->let_go && !p->paused && ev_s2_open_for_p(ch, T_SEOPEN)) {
        p->let_go = FALSE;
        pulse(ch, FALSE);
      }
    } else if (!p->paused && !ev_s2_closed_p(ch)) {      /* 10.8.5: an inlet that somebody opens while charging is not locked against them */
      if (p->tries) (void)set_info_code(ch, EVINFOENTRY_CHARGING_DELAYED_LOCK);   /* a pulse and its pause have not done it */
      if (p->tries >= LOCK_TRIES) {
        p->fault = TRUE;
        p->let_go = TRUE;
        say(ch, "does not lock");
      } else if (p->in_since) {                           /* 5.4.3: quickly, while the connector is still being held */
        pulse(ch, TRUE);
      }
    }
  } else {
    (void)clear_info_code(ch, EVINFOENTRY_CHARGING_DELAYED_LOCK);
    if (open_p(ch)) {
      if (p->tries) say(ch, "unlocked");
      p->tries = 0;
    } else if (!p->paused && ev_s2_open_for_p(ch, T_SEOPEN) && (p->tries < LOCK_TRIES || since1(p->at, LOCK_SLOW))) {
      if (p->tries == LOCK_TRIES) say(ch, "does not unlock");
      pulse(ch, FALSE);
    }
  }
}
#endif

void inlet_tick(uint8_t ch) {
  inlet_t *p = &inlet[ch];
  if (p->slice) { p->slice--; return; }
  p->slice = SERVICE_MS - 1U;

  if (ev_connector_out_p(ch)) p->in_since = 0;
  else if (!p->in_since) p->in_since = now1();
  if (p->in_since) p->ended = FALSE;

#ifdef EV_INLET_STOP_BUTTON
  look_at_the_button(ch);
#endif
#if INLET_LOCK_TYPE != NONE
  look_at_the_lock(ch);
  if (!ev_s2_closed_p(ch) || inlet_locked_p(ch)) {
    p->open_since = 0;
  } else if (!p->open_since) {
    p->open_since = now1();
  } else if (since1(p->open_since, T_GLITCH) && !p->stopped) {        /* 10.8.5.2 */
    say(ch, "opened while charging");
    stop(ch);
  }
#endif
  if (p->stopped && since1(p->pressed_at, EV_STOP_RECOVERY) && p->in_since && since1(p->in_since, LOCK_CONNECTOR_STEADY)) {
    p->relock = ev_only_the_button_p(ch);
    if (!p->relock) stop_ends(ch);
  }
#if INLET_LOCK_TYPE != NONE
  drive_the_lock(ch);
#endif
  if (p->relock && inlet_locked_p(ch)) {
    say(ch, "charging is allowed again");
    stop_ends(ch);
    ev_sleep_new_reason(ch);                               /* if the link sleeps: a reason to wake the SE */
  }
}

#endif /* EV_CONFIG */
