/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* EV: the inlet's lock (J3068 5.4.3, 5.5.2.8, 9.7.2.1, 9.8, 10.8.5) and the stop button beside it. One call in every tick; it looks at both every 10 ms. The board's part is hal_lock_drive(),
   hal_lock_sense() and hal_stop_button(). Without a lock (INLET_LOCK_TYPE NONE) the inlet counts as locked, without a button (EV_INLET_STOP_BUTTON) nobody presses it. */
#ifndef _LOCK_H
#define _LOCK_H

#include "lincp_platform.h"
#include "config.h"

void inlet_init(uint8_t ch);
void inlet_tick(uint8_t ch);
bool inlet_locked_p(uint8_t ch);              /* the monitoring function has confirmed it. FALSE while it is open or not known */
bool inlet_relocks_p(uint8_t ch);             /* the time after the stop button is over: the lock is wanted again, and the stop ends when it is confirmed */
bool inlet_stopped_p(uint8_t ch);             /* the button's stop is on */
void inlet_connection_ended(uint8_t ch);      /* the connector has been out for Tglitch */
/* the codes of J3068/1 6.1.51 (lock) and 6.1.52 (override: here the stop button) */
uint8_t inlet_lock_code(uint8_t ch);
uint8_t inlet_override_code(uint8_t ch);

#endif
