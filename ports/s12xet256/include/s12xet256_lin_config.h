/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * s12xet256_lin_config.h - this board's configuration of the open LIN stack's S12 SCI port (its ports/s12-sci, whose wrappers use #ifndef defaults and so
 * need these macros before their own configuration header is read). Every driver translation unit of this port includes this file first and then the
 * port's wrapper of the same name (src/lin_driver/); nothing of the open stack's port is edited.
 *
 * The part is the MC9S12XET256: the engine on the CPU (the XGATE is not used), the 500 us tick on PIT channel 0, every LIN vector at level 1, the level of
 * the RTI, which is what hal.h's one interrupt level needs. The ECT's free-running counter at 24 MHz (the rate the engine assumes) is set by s12xet256_hw_init()
 * before the first l_ifc_init().
 */
#ifndef S12XET256_LIN_CONFIG_H
#define S12XET256_LIN_CONFIG_H

#include "config.h"         /* CH_A_ONLY */
#include "board_xet256.h"   /* BOARD_BUS_HZ, from the same divider constants the clock is set from */

#define LINP_PART_XET256 1
#define LINP_BUS_HZ BOARD_BUS_HZ

/* one interrupt level for everything (hal.h): the LIN SCI and the tick at the RTI's level, so no doorbell */
#define LINP_SCI_IRQ_LEVEL 1
#define LINP_TICK_IRQ_LEVEL 1
#define LINP_RTI_IRQ_LEVEL 1

/* the commander's break in bit times: 14, as on the S12G96 port (s12g96_lin_config.h says why). (May be given on the compiler's command line first, for a bench comparison only.) */
#ifndef LINP_BREAK_BITS
#define LINP_BREAK_BITS 14
#endif

/* the engine's tick counts the ECT's counter at 24 MHz; the board must run it there */
typedef char s12xet256_check_counter[(BOARD_COUNTER_HZ == 24000000UL) ? 1 : -1];

/* which SCI carries the LIN interface: SCI2 (pins PJ0, PJ1), the board's only LIN channel. SCI4 is the console's and is not one the port can take.
   (Each may be given on the compiler's command line first: the pair bench puts the EV's interface on SCI1 so that both nodes can share one bus model,
   whose hardware instance is the SCI number; the firmware never does.) */
#ifndef CH_A_ONLY
#error "the XET256 board has one LIN channel: build with CH_A_ONLY"
#endif
#ifndef LINP_SCI0_ENABLED
#define LINP_SCI0_ENABLED 0
#endif
#ifndef LINP_SCI1_ENABLED
#define LINP_SCI1_ENABLED 0
#endif
#ifndef LINP_SCI2_ENABLED
#define LINP_SCI2_ENABLED 1
#endif

/* the SCI that carries channel A (hal_lin_diag.c) */
#define S12XET256_LIN_SCI_A (LINP_SCI2_ENABLED ? 2U : (LINP_SCI1_ENABLED ? 1U : 0U))

#endif /* S12XET256_LIN_CONFIG_H */
