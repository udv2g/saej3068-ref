/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * hal_j3068.h - the J3068 half of the seam between the portable LIN-CP layer (lincp/) and a port (ports/<mcu>/): the board's control pilot,
 * proximity input, contactor, charge LED, vehicle wake line and inlet lock, and the product's identity texts. The machine half (interrupt
 * mask, atomic helpers, time, console, the LIN driver's counters) is hal_core.h, included first; hal.h includes both, and lincp/ includes hal.h.
 *
 * Split out of hal.h on 2026-12-06 (the reason is in hal.h). Nothing in a function, a type or a rule changed:
 * the declarations and their comments moved here word for word.
 *
 * A port implements them, owns the vectors, the startup code and the tick/edge interrupt routines, and calls back into lincp through
 * lincp.h. Derived from what the reference's hand-written sources actually reach (every hardware access site was listed: pilot state
 * pins, PWM, contactor/LED, lock relay and sense, the interrupt mask, delays, the console), not from a wish list.
 */
#ifndef LINCP_HAL_J3068_H
#define LINCP_HAL_J3068_H

#include "hal_core.h"

/* START-UP STATE. Before lincp_init() the port has brought every output to its safe state: pilot output driven to the positive level
   (supply equipment), EV state pins at state A, contactor open, lock coasting, wake line low. lincp_init() re-asserts the pilot level. */

/* ---- pilot -------------------------------------------------------------------------------------------------------- */

typedef enum {
    HAL_PILOT_OFF = 0,      /* PWM unit stopped, pin level left as it was (what the reference does for a duty outside 6..97 %) */
    HAL_PILOT_HIGH,         /* PWM unit stopped, pin driven to the positive level (reference: duty 100) */
    HAL_PILOT_LOW,          /* PWM unit stopped, pin driven to the negative level (reference: duty 0) */
    HAL_PILOT_PWM           /* 1 kHz PWM with the duty cycle given (reference: duty 6..97 %) */
} hal_pilot_mode_t;

/* Supply equipment: drive the control pilot. duty_percent (1..99) is the duty the port's PWM unit must produce at 1 kHz; the port
   maps it to its compare value. Ignored unless mode == HAL_PILOT_PWM. */
void hal_pilot_drive(uint8_t ch, hal_pilot_mode_t mode, uint8_t duty_percent);

/* Electric vehicle: present state A, B or C to the pilot (the resistor/diode ladder pins). 'A', 'B' or 'C'. */
void hal_ev_state_set(uint8_t ch, char state);

/* One ADC conversion of the pilot or proximity input, 8 bit, taken now. The port knows the divider and the reference; the
   reference's constants that turn the 8-bit value into a voltage class stay in lincp (adc_constants). */
uint8_t hal_pilot_sample(uint8_t ch);
uint8_t hal_prox_sample(uint8_t ch);

/* Pilot edge measurement. The port arms edge capture on the pilot detect pin of the channel; lincp learns of an edge through
   lincp_pilot_edge() (lincp.h) with the free-running counter value read at the edge. These two let lincp turn counter ticks into
   time: */
uint32_t hal_counter_hz(void);           /* frequency of the free-running 16-bit counter that timestamps edges */
void hal_pilot_edge_arm(uint8_t ch, bool rising);  /* report the next rising (true) or falling (false) edge of the channel; clears stale edge flags of both channels */
void hal_pilot_edge_disarm(uint8_t ch);
void hal_pilot_window_restart(void);     /* (re)start the sample-timeout window, about 1.3 ms: if it expires, the port calls lincp_pilot_window_expired() */

/* ---- contactor, charge LED, lock ----------------------------------------------------------------------------------- */

void hal_contactor_set(uint8_t ch, bool closed);     /* logical state; the port applies its own polarity (some boards invert it) */
void hal_charge_led_set(uint8_t ch, bool on);        /* a port without the LED implements it as a no-op */
void hal_vmu_wakeup_set(bool asserted);              /* EV: the line that wakes the vehicle's controller */

typedef enum { HAL_LOCK_COAST = 0, HAL_LOCK_LOCK, HAL_LOCK_UNLOCK } hal_lock_drive_t;
void hal_lock_drive(uint8_t ch, hal_lock_drive_t what);   /* the H-bridge: both off, forward, reverse */
typedef enum { HAL_LOCK_NOT_KNOWN = 0, HAL_LOCK_LOCKED, HAL_LOCK_UNLOCKED } hal_lock_state_t;
hal_lock_state_t hal_lock_sense(uint8_t ch);         /* what the lock's monitoring function says (J3068 5.5.2.8); NOT_KNOWN while it cannot tell, for example while the lock moves */
bool hal_stop_button(uint8_t ch);                    /* EV: the button at the inlet is pressed (the layer debounces it); false on a board without one */

/* ---- the product's identity ------------------------------------------------------------------------------------------ */

/* The text strings the layer sends on the identification pages and the certification pages: which one is meant. */
typedef enum {
  HAL_ID_EV_VIN = 0, HAL_ID_EV_SERIAL, HAL_ID_EV_VEHICLE_NAME, HAL_ID_EV_FIRMWARE, HAL_ID_EV_MANUFACTURER,
  HAL_ID_SE_EVSE_ID, HAL_ID_SE_SECC_ID, HAL_ID_SE_SERIAL, HAL_ID_SE_FIRMWARE, HAL_ID_SE_MANUFACTURER, HAL_ID_SE_PUBLIC_NAME,
  HAL_CERT_EV_INVERTER_SMN,
  HAL_IDENTITY_COUNT
} hal_identity_t;

/* The product's own text for one of them: a NUL-terminated string, or NULL for "none". Called from lincp_init() (after the port's hardware
   initialisation), once per string; the layer copies what it needs and does not keep the pointer. A string longer than its field is cut
   (the fields are the standard's maxima); a missing one leaves the field empty. The pointer must be readable as a plain data pointer: ROM
   in the unpaged region or the EEPROM, not a banked page. Only the strings of the layer's own role are asked for. */
const char *hal_identity_string(hal_identity_t which);

/* The three times of the J3072 certification pages: which one is meant. */
typedef enum { HAL_TIME_EV_CERTIFICATION = 0, HAL_TIME_EV_UPDATE, HAL_TIME_SE_UPDATE, HAL_TIME_COUNT } hal_cert_time_t;
#define HAL_CERT_TIME_BYTES 7

/* One of them as J3068/2 7.3.2, 7.3.16 and 7.3.49 define it: a 56-bit number of seconds since midnight, 1 January 1970, written to `seconds` with the
   least significant byte first. All FF: not available. FE in the last (most significant) byte: error. Called from lincp_init(), once per time of the
   layer's own role. */
void hal_certification_time(hal_cert_time_t which, uint8_t seconds[HAL_CERT_TIME_BYTES]);

#endif /* LINCP_HAL_J3068_H */
