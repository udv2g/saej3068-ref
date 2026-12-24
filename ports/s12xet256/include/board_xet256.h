/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * board_xet256.h - how the first XET256 board wires the MC9S12XET256 (LQFP-112): a controller board with a LIN add-on, the same board for both roles
 * (a link on the add-on joins LIN to the +12 V pilot source in the SE's board). LIN runs on the control pilot itself: there is no separate LIN wire.
 * The wiring is the board maintainers' pin list; it has not been checked on the boards here. The pin numbers are checked against the manual's
 * pin-out (Table 1-9) by tests/test_s12xet256_data.py; a pin is a bit number of its port (bit n is pin n, checked by tools/gen_s12xet256_bits.py).
 *
 * One charging channel (A). Build options of this file: BOARD_PILOT_DETECT_PP2 (the reworked boards, see below), BOARD_PE3_DRIVE_HIGH, BOARD_CHARGE_LED,
 * BOARD_PROX_PULLUP_ON / BOARD_PROX_PULLUP_OFF, BOARD_ANALOG_RAW, BOARD_START_GUARD_OFF.
 */
#ifndef BOARD_XET256_H
#define BOARD_XET256_H

#include "config.h"   /* EV_CONFIG, CH_A_ONLY, DISABLE_PROX_CHECKING and the board options below, whether a build gives them with -D or in config.h */

/* ---- clock: 12 MHz crystal, PLL to a 48 MHz bus (S12XECRG 11.3.2.1-11.3.2.3; the formula fVCO = 2 x fOSC x (SYNDIV + 1) / (REFDIV + 1)) ---------------------- */
#define BOARD_OSC_HZ       12000000UL
#define BOARD_REFDIV       0U     /* fREF = fOSC / (REFDIV + 1)                       REFDV, 11.3.2.2 */
#define BOARD_REFFRQ       2U     /* 6 MHz < fREF <= 12 MHz                           Table 11-3 */
#define BOARD_SYNDIV       3U     /*                                                  SYNR, 11.3.2.1 */
#define BOARD_VCOFRQ       3U     /* 80 MHz < fVCO <= 120 MHz                         Table 11-2 */
#define BOARD_POSTDIV      0U     /* fPLL = fVCO (POSTDIV 0), else fVCO / (2 POSTDIV)   POSTDIV, 11.3.2.3; fBUS = fPLL / 2 */
#define BOARD_FREF_HZ      (BOARD_OSC_HZ / (BOARD_REFDIV + 1UL))
#define BOARD_FVCO_HZ      (2UL * BOARD_OSC_HZ * (BOARD_SYNDIV + 1UL) / (BOARD_REFDIV + 1UL))
#define BOARD_FPLL_HZ      (BOARD_FVCO_HZ / ((BOARD_POSTDIV == 0U) ? 1UL : (2UL * BOARD_POSTDIV)))   /* no branch divides by zero: the vendor compiler evaluates both */
#define BOARD_BUS_HZ       (BOARD_FPLL_HZ / 2UL)

typedef char board_check_reffrq[(BOARD_FREF_HZ > 6000000UL && BOARD_FREF_HZ <= 12000000UL && BOARD_REFFRQ == 2U) ? 1 : -1];
typedef char board_check_vcofrq[(BOARD_FVCO_HZ > 80000000UL && BOARD_FVCO_HZ <= 120000000UL && BOARD_VCOFRQ == 3U) ? 1 : -1];
typedef char board_check_bus[(BOARD_BUS_HZ == 48000000UL) ? 1 : -1];   /* the 50 MHz limit of the part, and the 48 MHz the LIN port's divisor is computed for */

/* the periodic interrupt: the RTI on the oscillator clock, decimal divider (RTDEC = 1): RTR[6:4] = 000 (1 x 10^3), RTR[3:0] = 1011 (x 12): 12 000 cycles = 1 ms (Table 11-11) */
#define BOARD_RTI_RTR      0x0BU
#define BOARD_RTI_OSC_CYCLES 12000UL
typedef char board_check_tick_fits[(BOARD_OSC_HZ % 1000UL == 0UL && BOARD_RTI_OSC_CYCLES <= 4294967UL) ? 1 : -1];   /* hal_tick_period_us(): cycles x 1000 in 32 bits */

/* the watchdog: CR[2:0] = 110, 2^23 oscillator cycles = 0.70 s (Table 11-13). COPCTL takes one write after reset, and the loader does not use it. Its reset value
   comes from the flash option byte (Table 1-15, 1-16): the boards' byte is FF, which is CR 000 (the watchdog off) and WCOP 0, so this write is what turns it on. */
#define BOARD_COP_CR       6U

/* the start guard: a start counts as failed until the main loop has run for BOARD_START_GUARD_MS; after BOARD_START_GUARD_STARTS failed starts in a row (resets
   other than power-on between them) the next start hands the part back to the resident loader, as the console's >LOADER# does. So a program that resets
   itself over and over (a trap, a watchdog reset in its start-up) cannot keep a board without a debug pod from its loader. A power-on start resets the count.
   The count lives in S12XET256_GUARD_START..END, outside the application's RAM and not cleared by the entry. -DBOARD_START_GUARD_OFF leaves the guard out. */
#define BOARD_START_GUARD_STARTS 3U
#define BOARD_START_GUARD_MS     2000U

/* the free-running counter: the ECT's TCNT at bus / 2 = 24 MHz (TSCR2 PR = 1, PRNT = 0), the rate the LIN port's engine assumes. One pilot sample window is 1.3 ms of it,
   on ECT channel 3 as an output compare with its pin disconnected (PT3 is not connected on the board; PT1 and PT2 share the pilot detector's net and are never touched). */
#define BOARD_ECT_PR       1U
#define BOARD_COUNTER_HZ   (BOARD_BUS_HZ / 2UL)
#define BOARD_WINDOW_ECT_CH 3U
#define BOARD_WINDOW_COUNTS (BOARD_COUNTER_HZ / 1000UL * 13UL / 10UL)

/* ---- port K ---------------------------------------------------------------------------------------------------------------------------- */
#define BOARD_PORTK_3V3_ENABLE   5U   /* PK5, pin 19: output, high = the 3.3 V rail on (the console's USB-UART, the add-on's comparator bias) */
#define BOARD_PORTK_LED1         3U   /* PK3, pin 5: output, high = on (green); no function is assigned to any of the four */
#define BOARD_PORTK_LED2         2U   /* PK2, pin 6: output, high = on */
#define BOARD_PORTK_LED3         1U   /* PK1, pin 7: output, high = on */
#define BOARD_PORTK_LED4         0U   /* PK0, pin 8: output, high = on */
#define BOARD_PORTK_COMPANION_3V3 7U  /* PK7, pin 108: input (the companion computer's 3.3 V is present) */
/* the charge indicator: none by default (the board assigns no LED to charging); -DBOARD_CHARGE_LED=n drives port K bit n, one of the LEDs above */
#ifdef BOARD_CHARGE_LED          /* nested: the vendor preprocessor evaluates both sides of && and warns on an undefined name */
#if BOARD_CHARGE_LED > 3
#error "BOARD_CHARGE_LED: one of the LEDs, port K bit 0 to 3"
#endif
#endif

/* ---- port E ---------------------------------------------------------------------------------------------------------------------------- */
#define BOARD_PORTE_PILOT_SUPPLY 2U   /* PE2, pin 54: output, high = the pilot's +/-12 V supply on; both roles (the EV's LIN transceiver is fed from it) */
#define BOARD_PORTE_COMPANION_5V 3U   /* PE3, pin 53: the companion computer's 5 V rail; left as the loader set it unless BOARD_PE3_DRIVE_HIGH */

/* ---- port A: EV state ------------------------------------------------------------------------------------------------------------------ */
#define BOARD_PORTA_STATE_B      2U   /* PA2, pin 59: output, high = state B: 3.16 k, about 2.98 k with the board's pilot divider in parallel [calculated] (J3068 6.2.1.2, Table 6: 3000 ohm, 3 %) */
#define BOARD_PORTA_STATE_C      3U   /* PA3, pin 60: output, high = state C: 976 ohm, about 958 ohm with the divider, the whole load of state C (Table 6: 3000 ohm with 1400 ohm in parallel, 955 ohm). Never both: 746 ohm */

/* ---- port P: pilot ---------------------------------------------------------------------------------------------------------------------- */
#define BOARD_PTP_PILOT_PWM      6U   /* PP6, pin 110: SE: PWM channel 6, high = +12 V, low = -12 V, input = the add-on's output off; EV: input */
#ifdef BOARD_PILOT_DETECT_PP2
#define BOARD_PTP_PILOT_DET      2U   /* PP2, pin 2: the pilot edge detector on a reworked board (the EV board of the first bench) */
#else
#define BOARD_PTP_PILOT_DET      1U   /* PP1, pin 3: a digital input fed from CP through 47 k, clamped to 3.3 V and GND (an unreworked board; the SE board of the first bench) */
#endif
#define BOARD_PTP_PROX           0U   /* PP0, pin 4: input, on the proximity net */

/* ---- port H ---------------------------------------------------------------------------------------------------------------------------- */
#define BOARD_PTH_5V_FAULT_1     0U   /* PH0: input with its pull-up */
#define BOARD_PTH_5V_FAULT_2     1U   /* PH1: input with its pull-up */
#define BOARD_PTH_PROX_PULLUP    3U   /* PH3, pin 49: output, low = the 330 ohm pull-up from +5 V onto PP on, high = off */
#define BOARD_PTH_CONSOLE_RX     4U   /* PH4, pin 35: RXD4, with its pull-up */
#define BOARD_PTH_CONSOLE_TX     5U   /* PH5, pin 34: TXD4 */

/* ---- port J: LIN ------------------------------------------------------------------------------------------------------------------------ */
#define BOARD_PTJ_LIN_RX         0U   /* PJ0, pin 22: RXD2, with its pull-up */
#define BOARD_PTJ_LIN_TX         1U   /* PJ1, pin 21: TXD2 */

/* ---- port AD0 -------------------------------------------------------------------------------------------------------------------------- */
#define BOARD_PT0AD0_LIN_ENABLE  7U   /* PAD15/AN15, pin 82: input with its pull-up: the LIN transceiver's enable (also DIP switch A, which stays open) */
#define BOARD_PT0AD0_LOADER_DIP1 0U   /* PAD08: the loader's DIP1 input; never written here */
#define BOARD_ATD_PILOT          0U   /* PAD00/AN00, pin 67: the pilot level */
#define BOARD_ATD_PROX           3U   /* PAD03/AN03, pin 73: the proximity level */

/* the proximity pull-up: on in the EV (the vehicle inlet's pull-up), off in the SE, unless the build says otherwise */
#if defined(BOARD_PROX_PULLUP_ON) && defined(BOARD_PROX_PULLUP_OFF)
#error "BOARD_PROX_PULLUP_ON and BOARD_PROX_PULLUP_OFF: one or neither"
#endif
#if defined(BOARD_PROX_PULLUP_ON) || (defined(EV_CONFIG) && !defined(BOARD_PROX_PULLUP_OFF))
#define BOARD_PROX_PULLUP 1
#else
#define BOARD_PROX_PULLUP 0
#endif

/* ---- analog scale ---------------------------------------------------------------------------------------------------------------------
   The application's levels (lincp/include/adc_constants.h) are those of the reference board: pilot 0x80 + V x 95/12 (0x21 at -12 V, 0xDF at +12 V), proximity
   V x 255/5. This board's ATD reference is 3.3 V, and its dividers (the board's BOM and netlist, arithmetic only, not measured on a board) give
     AN00 = 0.09919 x V_pilot + 1.6906 V        (47 k from CP, 9.1 k to 3.3 V, 12 k to GND)
     AN03 = 0.648 x V_prox                      (12 k from PP, 22.1 k to GND)
   so a reading c (8 bits, 3.3 V / 256 per count) becomes the reference's count as (c x GAIN + OFFSET) / 65536:
     pilot: GAIN = 65536 x (3.3 / 256) / 0.09919 x 95 / 12 = 67426, OFFSET = 65536 x (128 - 1.6906 / 0.09919 x 95 / 12) + 32768 = -421535
     prox:  GAIN = 65536 x (3.3 / 256) / 0.648 x 255 / 5  = 66489, OFFSET = 32768 (rounding)
   tests/test_hal_s12xet256.py computes both again from the divider figures. BOARD_ANALOG_RAW returns the converter's reading as it is. */
#define BOARD_PILOT_GAIN    67426L
#define BOARD_PILOT_OFFSET  (-421535L)
#define BOARD_PROX_GAIN     66489L
#define BOARD_PROX_OFFSET   32768L

/* ---- serial: LIN on SCI2 (the open stack's port, hardware instance 2), the console on SCI4 -------------------------------------------- */
#define BOARD_CONSOLE_BAUD 115200UL
#define BOARD_CONSOLE_SBR  ((BOARD_BUS_HZ + 8UL * BOARD_CONSOLE_BAUD) / (16UL * BOARD_CONSOLE_BAUD))   /* rounded: 26, 115 385 bit/s (+0.16 %) */

/* ---- PWM: clock B = bus / 16 (PCKB = 4), scaled clock SB = B / (2 x 15) = 100 kHz, period 100 = 1 kHz, one duty step per percent ------ */
#define BOARD_PWM_PCKB     4U
#define BOARD_PWM_SCLB     15U
#define BOARD_PWM_PERIOD   100U
typedef char board_check_pwm[((BOARD_BUS_HZ >> BOARD_PWM_PCKB) / (2UL * BOARD_PWM_SCLB) / BOARD_PWM_PERIOD == 1000UL) ? 1 : -1];

/* ---- ATD clock: bus / (2 (PRS + 1)) = 4 MHz with PRS = 5, inside the converter's 0.25 to 8.3 MHz --------------------------------------- */
#define BOARD_ATD_PRS      5U
typedef char board_check_atd[(BOARD_BUS_HZ / (2UL * (BOARD_ATD_PRS + 1UL)) <= 8300000UL && BOARD_BUS_HZ / (2UL * (BOARD_ATD_PRS + 1UL)) >= 250000UL) ? 1 : -1];

#endif /* BOARD_XET256_H */
