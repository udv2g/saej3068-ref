/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/scheduler.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef _SCHEDULER_H
#define _SCHEDULER_H

#include "lincp_platform.h"


//the function pointer
typedef uint32_t (*sfp)(void *);

// Function that adds a function to the delay list and resets the delay
// if it was already scheduled
void schedule_and_reset(uint32_t, sfp, void *);
// Function that adds a function to the delay list if it wasn't previously
// scheduled
void schedule_if_unscheduled(uint32_t, sfp, void *);
//call this before using the items_list
void init_delay_table(void);
void unschedule(sfp);
void process_delay_table(void);   /* main loop: counts the time down */
void run_due_function(void);      /* tick: runs one function whose time is over */
/* the tick: lincp_tick() calls this once per tick; elapsed time is kept in microseconds from hal_tick_period_us() */
void update_delay_count(void);

uint32_t GetCurrentRTITime(void);

#endif