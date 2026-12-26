/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * lincp.h - what a port calls. Everything else of lincp/ is internal to it.
 *
 *   port start-up:   (hardware init) -> lincp_init() -> enable interrupts -> loop calling lincp_main_step()
 *                    (no layer object is initialised by the compiler: RAM is cleared and lincp_init() sets the rest)
 *   periodic ISR:    every LINCP_TICK_US microseconds -> lincp_tick()
 *   pilot edge ISR:  lincp_pilot_edge(ch, rising, counter, late)   (after hal_pilot_edge_arm())
 *   window timer:    lincp_pilot_window_expired()                  (after hal_pilot_window_restart())
 *   console receive: lincp_console_rx(c)
 *
 * One interrupt level (hal.h): none of these preempts another.
 */
#ifndef LINCP_H
#define LINCP_H

#include "lincp_platform.h"

#define LINCP_TICK_US 1000UL   /* the cadence of lincp_tick(); the LIN schedule time base of the generated configuration is the same 1 ms */

void lincp_init(void);       /* calls lincp_data_init() first */
void lincp_data_init(void);  /* sets every object the reference port initialised statically (the S12G96 start-up clears RAM and has no copy-down);
                                lincp_init() calls it; public so that the host tests can run it on its own */
void lincp_tick(void);
bool lincp_in_operation(void);   /* channel A is in Operation: both sides have completed Initialization. For a port that measures the tick (hal_lin_diag_t) */
void lincp_main_step(void);
void lincp_pilot_edge(uint8_t ch, bool rising, uint16_t counter, uint16_t late);   /* late: the edge came up to so many counts before `counter`, because another routine held the interrupts off; 0: at once */
void lincp_pilot_window_expired(void);
void lincp_console_rx(uint8_t rcv);

/* What the MCU's last reset was, as the port reads it from the part: after lincp_init(), before interrupts are enabled. An SE that restarts after
   a reset other than power-on reports it in schedule Ver of the connection session that spanned the reset (J3068 10.6.1, Table 16 value 0x15). */
#define LINCP_RESET_POWER_ON 0U   /* power-on or low-voltage reset */
#define LINCP_RESET_SYSTEM   1U   /* any other: the watchdog, the clock monitor, an illegal address, the reset pin */
void lincp_reset_cause(uint8_t cause);

/* EV: the largest load current (A) the application may draw on a contact (0 = L1, 1 = L2, 2 = L3, 3 = N) now: SeAvailableCurrentX, capped by
   SeMaxCurrentX and by the coupler's current coding unless the connection types allow more (J3068 9.7.3.3, 9.7.3.4); 0 while the supply is
   not permitted. The SE returns 0. */
uint8_t lincp_ev_current_limit(uint8_t ch, uint8_t contact);

/* SE: a new reading of the current coding, for an SE that measures it: its own connector's (13, 20, 32 or 63 A, J3068 Table 10), or for a
   socket-outlet SE the coding of the plug of the cable assembly in it (Table B1, North America: also 150 ohm = 48 A, and 480 ohm = 0 A, which
   B.1.2.2 uses to reduce the current when the cable assembly runs hot; give that one as LINCP_CODING_0_A, since 0 means no coding resistor).
   It starts at SE_CONNECTOR_CODING_A (config.h). The PWM duty follows at once and SeAvailableCurrentX at its next write (J3068 9.7.3.5). 48 A and
   0 A are never exceeded, whatever the connection types. Any other value, the EV, or a channel other than 0 or 1: FALSE, nothing changed. */
#define LINCP_SE_CONNECTOR_CODING 1   /* this lincp has lincp_se_set_connector_coding() */
#define LINCP_CODING_0_A 0xFEU        /* the 0 A plug coding (Table B1, 480 ohm) */
bool lincp_se_set_connector_coding(uint8_t ch, uint8_t coded_amps);

/* SE: a limit (A) of the cable assembly or the connector, on every contact, for a reason other than its coding, for example when it runs hot; 255
   removes it. Like the coding it caps SeAvailableCurrentX and the PWM duty and is never exceeded. It is the cable or the connector that limits, not
   the SE reducing its offer, so unlike an energy-management setting (which the SE raises to EvMinCurrentX, J3068 9.6.2.5) it is offered even when it
   is below EvMinCurrentX, unless the EV reports a fixed load (info code 0x25): then the SE stops as in 9.7.5.1 and supplies again when the limit
   allows EvMinCurrentX. A reduction for a reason of the SE's own is not for this call: 9.6.2.5 applies to it (at least EvMinCurrentX, or a stop).
   The EV: FALSE. */
#define LINCP_SE_SAFETY_LIMIT 1
bool lincp_se_set_safety_limit(uint8_t ch, uint8_t amps);

/* EV: the load current now, in whole amperes rounded up, on L1, L2, L3 and N; 255 where it is not known or too old. The product gives it as it measures it, from the main loop. An ordinary stop of the EV
   waits for at most 1 A on every contact that the EV has wired before it writes EvStatusOp = Deny_V and opens S2 (J3068 9.7.4.1), or for EV_RAMPDOWN_TIME (5 s) if it is not told; EvPresentCurrentX carries it. The SE, or a channel other
   than 0 or 1: FALSE. */
#define LINCP_EV_PRESENT_CURRENT 1
bool lincp_ev_present_current_set(uint8_t ch, const uint8_t amps[4]);

/* EV: whether it needs at least EvMinCurrentX now to supply a fixed load, such as a refrigerated trailer (J3068 8.3.9, Table 15 info code 0x25 in
   EvInfoList). The SE then stops rather than offer less (see above). The SE: FALSE. */
#define LINCP_EV_FIXED_LOAD 1
bool lincp_ev_set_fixed_load(uint8_t ch, bool needs_ev_min);

/* EV: what the vehicle says about charging. LINCP_VEHICLE_WANTS (the start value): it wants to charge, as far as nothing else is against it. LINCP_VEHICLE_DOES_NOT: an ordinary stop, S2 opens, and
   EV_SLEEP_DELAY later the EV asks for LIN sleep; when a station wakes it, it asks again at once. LINCP_VEHICLE_SILENT: the vehicle's controllers do not answer; the same, but when a station
   wakes the EV it asserts the vehicle's wake line (hal_vmu_wakeup_set) and waits up to EV_SLEEP_DELAY for an answer. While the EV is awake, WANTS counts at once. A sleeping station is woken by a new
   wish only: WANTS for EV_WISH_STABLE (1 s), after DOES_NOT for as long, or after no WANTS for EV_SLEEP_DELAY. In a build with EV_VEHICLE_CONSENT_REQD nothing is wanted before the first WANTS, and it is the
   consent (lincp_vehicle.h) that stops the charging; the wish stops it only after EV_SLEEP_DELAY without a WANTS. The SE, another value, or a channel other than 0 or 1: FALSE. */
#define LINCP_EV_VEHICLE 1
#define LINCP_VEHICLE_WANTS    0U
#define LINCP_VEHICLE_DOES_NOT 1U
#define LINCP_VEHICLE_SILENT   2U
bool lincp_ev_set_vehicle(uint8_t ch, uint8_t says);

/* Both roles: the product's own tests say that charging is not possible or has to stop (J3068 10.8.1, 10.8.2), and `fault` = FALSE that it is possible again. A supply that is on is interrupted
   first; with S2 open the node writes Error in the status of the task in progress for as long as the fault lasts or until it goes to LIN sleep, and starts over when the fault is gone (in Op
   it goes on). Not for a residual-current trip. The same as the console's >EU:83:S# and >EU:83:C#. A channel other than 0 or 1: FALSE. */
#define LINCP_REPORT_FAULT 1
bool lincp_report_fault(uint8_t ch, bool fault);

#endif /* LINCP_H */
