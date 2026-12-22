/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* What the XET256 port's start-up and interrupt wrappers call. The services do the work (and are what the host tests exercise); the interrupt routines in
   s12xet256_isr.c are thin wrappers that clear nothing themselves. */
#ifndef S12XET256_PORT_H
#define S12XET256_PORT_H

#include <stdint.h>
#include <stdbool.h>

void s12xet256_hw_init(void);      /* vectors, interrupt routing, COP, clock, I/O, ADC, PWM, timer, periodic interrupt, console; every output in its safe state; interrupts stay masked */
void s12xet256_cop_feed(void);     /* service the watchdog (the main loop calls it once per pass) */
uint8_t s12xet256_reset_cause(void);  /* LINCP_RESET_POWER_ON or LINCP_RESET_SYSTEM, from the CRG's reset flags, which it clears */
void s12xet256_irq_enable(void);   /* unmask interrupts (after lincp_init()) */
void s12xet256_enter_loader(void); /* ask the resident loader to stay at the next reset (0x37F0 = 0x09), then a watchdog reset; does not return on the part.
                                      Called by the console command >LOADER# confirmed by >LOADER:YES# (s12xet256_main_service). */
void s12xet256_main_service(void); /* the main loop's pass of the port: a confirmed >LOADER:YES# restarts into the loader once its reply has left the console */

void s12xet256_rti_service(void);    /* periodic interrupt: clear the flag, lincp_tick() */
void s12xet256_portp_service(void);  /* pilot edge interrupt: lincp_pilot_edge() */
void s12xet256_window_service(void); /* sample window compare (ECT channel 3): lincp_pilot_window_expired() */
void s12xet256_sci4_service(void);   /* console: receive -> lincp_console_rx(), transmit from the queue */
void s12xet256_trap_service(void);   /* any vector the port does not use: outputs to their safe levels, then a watchdog reset (does not return on the part) */

#endif
