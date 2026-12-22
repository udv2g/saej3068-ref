/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * s12g96_lin_config.h - this board's configuration of the open LIN stack's S12 SCI port (its ports/s12-sci, whose wrappers use #ifndef defaults and
 * so need these macros before their own configuration header is read). Every driver translation unit of this port includes this file first and then
 * the port's wrapper of the same name (src/lin_driver/); nothing of the open core's port is edited.
 *
 * The part is the S12G96: no interrupt priority registers (one level, which hal.h also relies on), the 500 us tick on timer channel 0 (channel 1 is the
 * pilot sample window of hal_s12g96.c; the timer module itself, TSCR1.TEN and a prescaler of 0, is set by s12g96_hw_init() before the first l_ifc_init()).
 */
#ifndef S12G96_LIN_CONFIG_H
#define S12G96_LIN_CONFIG_H

#include "config.h"      /* CH_A_ONLY */
#include "board_ref.h"   /* BOARD_BUS_HZ, from the same divider constants the clock is set from */

#define LINP_PART_G96 1
#define LINP_BUS_HZ BOARD_BUS_HZ
#define LINP_TICK_TIM_CH 0U
/* the engine's 500 us tick in counts of the free-running counter (the engine's own default, 12000, is right only for a 24 MHz counter: derive it, so that a
   change of the clock changes the tick with it). The configuration's TIME_OUT_UNIT_US (500) is checked against the tick by the engine at compile time. */
#define LINP_TCNT_PER_TICK (BOARD_COUNTER_HZ / 2000UL)

/* the commander's break in bit times: 14, not the port's default 13. 13 is the LIN minimum sent exactly, so a responder counting bits at a
   slightly slower nominal rate sees it short by the baud divisor's error; 14 gives one bit of margin and stays inside LIN's limits (measured 13.99-14.00 bits on a board).
   Only the SE role sends breaks; the EV role, a responder, is built with the same value and never uses it. (May be given on the compiler's command line first, for a bench
   comparison only; the firmware never does.) */
#ifndef LINP_BREAK_BITS
#define LINP_BREAK_BITS 14
#endif

/* the tick's timer channel must not be the pilot sample window's */
typedef char s12g96_check_timer_channels[(LINP_TICK_TIM_CH != BOARD_WINDOW_TIM_CH) ? 1 : -1];

/* which SCIs carry a LIN interface: A is SCI0, B is SCI1; SCI2 is the debug console's and must never be the engine's (the port enables all three by default) */
/* (each may be given on the compiler's command line first: the pair bench puts the EV's LIN interface on SCI1 so that both nodes can share one bus model, whose hardware
   instance is the SCI number; the firmware never does) */
#ifndef LINP_SCI0_ENABLED
#define LINP_SCI0_ENABLED 1
#endif
#ifndef LINP_SCI1_ENABLED
#ifdef CH_A_ONLY
#define LINP_SCI1_ENABLED 0
#else
#define LINP_SCI1_ENABLED 1
#endif
#endif
#ifndef LINP_SCI2_ENABLED
#define LINP_SCI2_ENABLED 0
#endif

#endif /* S12G96_LIN_CONFIG_H */
