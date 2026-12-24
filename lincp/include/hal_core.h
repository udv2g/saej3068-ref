/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * hal_core.h - the machine half of the seam between the portable LIN-CP layer (lincp/) and a port (ports/<mcu>/): what any microcontroller
 * gives the layer whatever the board around it is. The other half, hal_j3068.h, is the board's J3068 hardware (pilot, contactor, lock, wake
 * line) and the product's identity. hal.h includes both; lincp/ includes hal.h.
 *
 * Split out of hal.h on 2026-12-06 (the reason is in hal.h). Nothing in a function, a type or a rule changed:
 * the declarations and their comments moved here word for word; the one line below on the open LIN stack's interrupt model is new.
 *
 * ONE INTERRUPT LEVEL. Every context that calls into lincp (the tick ISR, the pilot edge ISR, the console receive ISR, the main
 * loop with interrupts enabled) runs at one priority, so an ISR never preempts another ISR. The main loop is the only context an
 * ISR can interrupt; the atomic helpers below exist for main-loop-versus-ISR sharing and nothing else. A port whose hardware
 * nests interrupts must raise the mask in its ISR prologues so that the rule holds (hal_irq_save is then a no-op inside an ISR).
 * (This is the "one level" interrupt model of the open LIN stack's port contract, its docs/PORT-CONTRACT.md row I0 at the commit
 * tools/open_stack.py pins; the open S12 SCI port the S12G96 uses is a one-level port.)
 *
 * C90 plus <stdint.h>/<stdbool.h> (on the HC12 compiler: the shims of the LIN stack's port directory).
 */
#ifndef LINCP_HAL_CORE_H
#define LINCP_HAL_CORE_H

#include <stdbool.h>
#include <stdint.h>

/* Channel numbers: 0 = A, 1 = B. A single-channel build only ever passes 0. */

/* ---- interrupt mask and atomic access ------------------------------------------------------------------------------- */

/* Mask interrupts and return what the mask was; hal_irq_restore puts it back. Nesting-safe (unlike an unconditional disable/enable). */
typedef uint8_t hal_irq_state_t;
hal_irq_state_t hal_irq_save(void);
void hal_irq_restore(hal_irq_state_t previous);

/* Atomically set the bits of mask in *flags and return true if none of them was set before (the S12X BTAS pattern; any port can
   build it from hal_irq_save). Used to claim a timer slot between the main loop and the tick ISR. */
bool hal_test_and_set(volatile uint8_t *flags, uint8_t mask);

/* Atomically set bits (the cancel flag of a timer slot, from either context). */
void hal_set_bits(volatile uint8_t *flags, uint8_t mask);

/* ---- time ----------------------------------------------------------------------------------------------------------- */

/* The port calls lincp_tick() every LINCP_TICK_US microseconds (see lincp.h) from one periodic interrupt. These two let lincp
   convert between its cadence and wall time without knowing the timer: */
uint32_t hal_tick_period_us(void);       /* the period the port actually runs lincp_tick at; lincp asserts it is within 1 % of LINCP_TICK_US */

/* Busy-wait. Only used for the hardware settling time after a pilot edge. */
void hal_delay_us(uint16_t us);

/* ---- console --------------------------------------------------------------------------------------------------------- */

/* Queue one character for the debug console; never block with interrupts masked, and drop the character rather than wait for ever.
   Returns false if it was dropped. Receive is the port's: it calls lincp_console_rx() for each received character. */
bool hal_console_putc(char c);

/* ---- the LIN driver's own counters --------------------------------------------------------------------------------------------- */

/* What a port's LIN driver counts, for bring-up and soak runs (the console command >D:A# prints it). Counters saturate at 65535 unless 32 bits. */
typedef struct {
    uint32_t brk, rx_ok, tx_ok;      /* breaks recognised (the node's own included), frames received and sent without error */
    uint16_t tick;                   /* the driver's 500 us timeout ticks, wrapping: it must advance 2000 a second */
    uint16_t fe, ovr, nf, csum;      /* framing errors, receive overruns, noise flags, checksum errors */
    uint16_t rdbk, berr, hdr, shrt;  /* read-back errors, bit-error interrupts, sync/PID errors, responses cut short by the next break */
    uint16_t wake;                   /* wake-ups seen */
    uint16_t tick_merged, tick_lost; /* ticks run late and merged / ticks the core's timeouts ran slow by */
    uint16_t thr_max, dec_max;       /* longest engine run in an interrupt; longest wait from a PID to the decision (counter ticks) */
    uint16_t tick_run_max;           /* the longest run of lincp_tick() since the start, in ticks of the counter of hal_counter_hz(); 0 where the port does not measure it */
    uint16_t tick_run_max_op;        /* the longest of those that began and ended in Operation (lincp_in_operation()): without the restarts, which set every signal and page buffer */
    uint8_t  node_state;             /* the core's node state as the driver keeps it */
} hal_lin_diag_t;

/* Fill *out for LIN interface ch. Returns false when the port keeps no such counters or the interface is not part of the build. Safe from any context. */
bool hal_lin_diag_get(uint8_t ch, hal_lin_diag_t *out);

#endif /* LINCP_HAL_CORE_H */
