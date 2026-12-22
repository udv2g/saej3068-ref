/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* What the S12G96 port's start-up and interrupt wrappers call. The services do the work (and are what the host tests exercise); the
   interrupt routines in s12g96_isr.c are thin wrappers that clear nothing themselves. */
#ifndef S12G96_PORT_H
#define S12G96_PORT_H

#include <stdint.h>
#include <stdbool.h>

void s12g96_hw_init(void);      /* COP, clock, I/O, ADC, PWM, timer, periodic interrupt, console; every output in its safe state; interrupts stay masked */
void s12g96_cop_feed(void);     /* service the watchdog (the main loop calls it once per pass) */
uint8_t s12g96_reset_cause(void);  /* LINCP_RESET_POWER_ON or LINCP_RESET_SYSTEM, from the CPMU's reset flags, which it clears */
void s12g96_irq_enable(void);   /* unmask interrupts (after lincp_init()) */

void s12g96_rti_service(void);    /* periodic interrupt: clear the flag, lincp_tick() */
void s12g96_portp_service(void);  /* pilot edge interrupt: lincp_pilot_edge() for each flagged channel */
void s12g96_tim1_service(void);   /* sample window compare: lincp_pilot_window_expired() */
void s12g96_sci2_service(void);   /* console: receive -> lincp_console_rx(), transmit from the queue */
void s12g96_trap_service(void);   /* any vector the port does not use: outputs to their reset levels, then a watchdog reset (does not return on the part) */

#endif
