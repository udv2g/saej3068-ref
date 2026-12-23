/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * board_ref.h - how the reference board wires the S12G96, as the reference's own hand-written hardware header lists it (the default build:
 * not the "pre-release" or "whiteboard" variants). A pin is a bit number of its port; a port register's bit n is pin n (checked against the
 * manual by tools/gen_s12g96_bits.py). The wiring itself is not yet checked against the board's netlist (the plan's hardware step 5).
 *
 * The EV and the SE firmware run on the same board; the EV state pins and the SE contactor outputs are the same four pins of port T.
 */
#ifndef BOARD_REF_H
#define BOARD_REF_H

#include "config.h"   /* EV_CONFIG and CH_A_ONLY, whether a build gives them with -D or in config.h (the HAL's port J set-up follows the role) */

/* ---- clock: 12 MHz crystal, PLL to a 24 MHz bus ----------------------------------------------------------------------------------- */
#define BOARD_OSC_HZ       12000000UL
#define BOARD_REFDIV       0U     /* fREF = fOSC / (REFDIV + 1)                      CPMUREFDIV, 10.3.2.2 */
#define BOARD_REFFRQ       2U     /* 6 MHz < fREF <= 12 MHz                          Table 10-2 */
#define BOARD_SYNDIV       1U     /* fVCO = 2 * fREF * (SYNDIV + 1)                  CPMUSYNR, 10.3.2.1 */
#define BOARD_VCOFRQ       0U     /* 32 MHz <= fVCO <= 48 MHz                        Table 10-1 */
#define BOARD_POSTDIV      0U     /* fPLL = fVCO / (POSTDIV + 1); fBUS = fPLL / 2    CPMUPOSTDIV, 10.3.2.3; CPMUCLKS, Table 10-5 */
#define BOARD_FREF_HZ      (BOARD_OSC_HZ / (BOARD_REFDIV + 1UL))
#define BOARD_FVCO_HZ      (2UL * BOARD_FREF_HZ * (BOARD_SYNDIV + 1UL))
#define BOARD_BUS_HZ       (BOARD_FVCO_HZ / (BOARD_POSTDIV + 1UL) / 2UL)

/* the numbers above must fit the manual's tables (a wrong code makes a PLL that does not lock) and the bus must stay within its limit */
typedef char board_check_reffrq[(BOARD_FREF_HZ > 6000000UL && BOARD_FREF_HZ <= 12000000UL && BOARD_REFFRQ == 2U) ? 1 : -1];
typedef char board_check_vcofrq[(BOARD_FVCO_HZ >= 32000000UL && BOARD_FVCO_HZ <= 48000000UL && BOARD_VCOFRQ == 0U) ? 1 : -1];
typedef char board_check_bus[(BOARD_BUS_HZ <= 25000000UL) ? 1 : -1];

/* the periodic interrupt: the real-time interrupt on the oscillator clock, (RTR[3:0] + 1) * 1000 cycles (RTDEC = 1, RTR[6:4] = 0: Table 10-11) */
#define BOARD_RTI_RTR_LOW  11U
#define BOARD_RTI_OSC_CYCLES ((BOARD_RTI_RTR_LOW + 1UL) * 1000UL)
typedef char board_check_tick_fits[(BOARD_OSC_HZ % 1000UL == 0UL && BOARD_RTI_OSC_CYCLES <= 4294967UL) ? 1 : -1];   /* hal_tick_period_us(): cycles x 1000 in 32 bits */

/* the timer channels in use: channel 1 is the pilot sample window (hal_s12g96.c names TC1, the TIE/TIOS/TFLG1 bit and the vector for it); channel 0 is
   the open core's 500 us tick (s12g96_lin_config.h). They must differ: a compile-time check in the driver configuration. */
#define BOARD_WINDOW_TIM_CH 1U

/* the free-running timer counter runs at the bus clock (prescaler 0); one pilot sample window is 1.3 ms of it */
#define BOARD_COUNTER_HZ   BOARD_BUS_HZ
#define BOARD_WINDOW_COUNTS (BOARD_COUNTER_HZ / 1000UL * 13UL / 10UL)

/* ---- port T: EV state pins / SE contactor outputs ------------------------------------------------------------------------------------ */
#define BOARD_PTT_STATE_B_A      2U   /* EV: pin high = state B or C of channel A */
#define BOARD_PTT_STATE_C_A      3U   /* EV: pin high = state C of channel A */
#define BOARD_PTT_STATE_B_B      4U
#define BOARD_PTT_STATE_C_B      5U
#define BOARD_PTT_CONTACTOR_A    2U   /* SE: pin high = contactor A closed */
#define BOARD_PTT_CONTACTOR_B    4U

/* ---- port P: pilot ------------------------------------------------------------------------------------------------------------------- */
#define BOARD_PTP_PWM_A          5U   /* PWM channel 5 */
#define BOARD_PTP_PWM_B          4U   /* PWM channel 4 */
#define BOARD_PTP_PILOT_DET_A    2U   /* edge interrupts on port P */
#define BOARD_PTP_PILOT_DET_B    3U
#define BOARD_PTP_OVER_TEMP      7U   /* input */

/* ---- port J: LIN enables, wake line, shutdown line, lock sense (EV) ------------------------------------------------------------------- */
#define BOARD_PTJ_LIN_A_ENABLE   0U
#define BOARD_PTJ_LIN_B_ENABLE   1U
#define BOARD_PTJ_VMU_WAKEUP     2U
#define BOARD_PTJ_SLEEP_SHDN     3U
#define BOARD_PTJ_SENSE_LOCK_A   4U   /* low = locked */
#define BOARD_PTJ_SENSE_UNLOCK_A 5U
#define BOARD_PTJ_SENSE_LOCK_B   6U
#define BOARD_PTJ_SENSE_UNLOCK_B 7U

/* ---- port AD (the 0AD half): inlet lock H-bridge, PWM switch enables ------------------------------------------------------------------ */
#define BOARD_PT0AD_RELAY_B_PLUS  7U
#define BOARD_PT0AD_RELAY_B_MINUS 6U
#define BOARD_PT0AD_RELAY_A_PLUS  5U
#define BOARD_PT0AD_RELAY_A_MINUS 4U
#define BOARD_PT0AD_PWM_ENABLE_B  2U  /* SW2 (DG470, EN active low): low = the switch drives pilot B, high = both its sides open; high in EV builds */
#define BOARD_PT0AD_PWM_ENABLE_A  1U  /* SW1, the same for pilot A */

/* ---- analog inputs (port 1AD pins AN0..AN3) ------------------------------------------------------------------------------------------- */
#define BOARD_ATD_PILOT_A 0U
#define BOARD_ATD_PILOT_B 1U
#define BOARD_ATD_PROX_A  2U
#define BOARD_ATD_PROX_B  3U

/* ---- serial: the LIN interfaces use SCI0 (A) and SCI1 (B) through the open core's driver; the debug console is SCI2 --------------------- */
#define BOARD_CONSOLE_BAUD 115200UL
#define BOARD_CONSOLE_SBR  ((BOARD_BUS_HZ + 8UL * BOARD_CONSOLE_BAUD) / (16UL * BOARD_CONSOLE_BAUD))   /* rounded */

#endif /* BOARD_REF_H */
