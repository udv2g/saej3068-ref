/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
#include "hal_host.h"
#include <string.h>

hal_host_t hal_host;
uint16_t port_tick_run_max, port_tick_run_max_op;   /* an S12 port's LIN glue on the pair bench reads it; not measured on the host */

/* placeholders only: what the reference port's transmit buffers held until a product put its own in (a real port supplies its own text) */
static const char *const placeholder_identity[HAL_IDENTITY_COUNT] = {
    [HAL_ID_EV_VIN] = "VINgoesHere234567", [HAL_ID_EV_SERIAL] = "SerialNumberGoesHere", [HAL_ID_EV_VEHICLE_NAME] = "Vehicle",
    [HAL_ID_EV_FIRMWARE] = "Firmware", [HAL_ID_EV_MANUFACTURER] = "ManufacturerGoesHere",
    [HAL_ID_SE_EVSE_ID] = "EVSEID", [HAL_ID_SE_SECC_ID] = "SECCIDgoesHere", [HAL_ID_SE_SERIAL] = "A1234567B8901234",
    [HAL_ID_SE_FIRMWARE] = "Firmware", [HAL_ID_SE_MANUFACTURER] = "Manufacturer", [HAL_ID_SE_PUBLIC_NAME] = "MyAwesomeChargingStation",
    [HAL_CERT_EV_INVERTER_SMN] = "D24XXXUDBMPUR2x4-000000000000001",
};

#ifndef PAIR_REAL_DRIVER   /* with the real LIN driver (the pair bench's second build) the counters come from the driver: ports/s12g96/src/lin_driver/hal_lin_diag.c */
bool hal_lin_diag_get(uint8_t ch, hal_lin_diag_t *out) {
    if (ch > 1 || !hal_host.lin_diag_valid[ch]) return false;
    *out = hal_host.lin_diag[ch];
    return true;
}
#endif

const char *hal_identity_string(hal_identity_t which) {
    return (unsigned)which < (unsigned)HAL_IDENTITY_COUNT ? hal_host.identity[which] : NULL;
}

void hal_certification_time(hal_cert_time_t which, uint8_t seconds[HAL_CERT_TIME_BYTES]) {
    memcpy(seconds, hal_host.cert_time[which], HAL_CERT_TIME_BYTES);
}

static void set_cert_time(hal_cert_time_t which, unsigned long long seconds) {
    unsigned i;
    for (i = 0; i < HAL_CERT_TIME_BYTES; i++) hal_host.cert_time[which][i] = (uint8_t)(seconds >> (8U * i));
}

void hal_host_reset(void) {
    memset(&hal_host, 0, sizeof hal_host);
    memcpy(hal_host.identity, placeholder_identity, sizeof hal_host.identity);
    set_cert_time(HAL_TIME_EV_CERTIFICATION, HAL_HOST_EV_CERTIFICATION_TIME);
    set_cert_time(HAL_TIME_EV_UPDATE, HAL_HOST_EV_UPDATE_TIME);
    set_cert_time(HAL_TIME_SE_UPDATE, HAL_HOST_SE_UPDATE_TIME);
    hal_host.tick_period_us = 1000;
    hal_host.counter_hz = 24000000UL;
    hal_host.pilot_sample[0] = hal_host.pilot_sample[1] = 0;
    hal_host.ev_state[0] = hal_host.ev_state[1] = '?';
}

#ifdef PAIR_REAL_DRIVER
/* the layer's critical sections and the driver's share the one interrupt mask of the part, which the register model of the driver's host build keeps
   (tests/ports/s12-sci/sim/linp_host.h declares these two; linp_u8 is an unsigned char) */
unsigned char linp_host_irq_save(void);
void linp_host_irq_restore(unsigned char saved);
hal_irq_state_t hal_irq_save(void) {
    hal_irq_state_t prev = (hal_irq_state_t)linp_host_irq_save();
    hal_host.irq_depth++;
    if (hal_host.irq_depth > hal_host.irq_max_depth) hal_host.irq_max_depth = hal_host.irq_depth;
    return prev;
}
void hal_irq_restore(hal_irq_state_t previous) {
    linp_host_irq_restore((unsigned char)previous);
    if (hal_host.irq_depth) hal_host.irq_depth--;
}
#else
hal_irq_state_t hal_irq_save(void) {
    hal_irq_state_t prev = (hal_irq_state_t)(hal_host.irq_depth ? 1 : 0);
    hal_host.irq_depth++;
    if (hal_host.irq_depth > hal_host.irq_max_depth) hal_host.irq_max_depth = hal_host.irq_depth;
    return prev;
}
void hal_irq_restore(hal_irq_state_t previous) {
    (void)previous;
    if (hal_host.irq_depth) hal_host.irq_depth--;
}
#endif
bool hal_test_and_set(volatile uint8_t *flags, uint8_t mask) {
    bool was_clear = (*flags & mask) == 0;
    *flags = (uint8_t)(*flags | mask);
    return was_clear;
}
void hal_set_bits(volatile uint8_t *flags, uint8_t mask) { *flags = (uint8_t)(*flags | mask); }

uint32_t hal_tick_period_us(void) { return hal_host.tick_period_us; }
void hal_delay_us(uint16_t us) { hal_host.delay_us_total += us; }

void hal_pilot_drive(uint8_t ch, hal_pilot_mode_t mode, uint8_t duty_percent) {
    hal_host.pilot_mode[ch] = mode; hal_host.pilot_duty[ch] = duty_percent; hal_host.pilot_drive_calls[ch]++;
}
void hal_ev_state_set(uint8_t ch, char state) { hal_host.ev_state[ch] = state; hal_host.ev_state_calls[ch]++; }
uint8_t hal_pilot_sample(uint8_t ch) { return hal_host.pilot_sample[ch]; }
uint8_t hal_prox_sample(uint8_t ch) { return hal_host.prox_sample[ch]; }
uint32_t hal_counter_hz(void) { return hal_host.counter_hz; }
void hal_pilot_edge_arm(uint8_t ch, bool rising) {
    hal_host.edge_armed[ch] = true; hal_host.edge_rising[ch] = rising; hal_host.edge_arm_calls[ch]++;
}
void hal_pilot_edge_disarm(uint8_t ch) { hal_host.edge_armed[ch] = false; }
void hal_pilot_window_restart(void) { hal_host.window_restarts++; }

void hal_contactor_set(uint8_t ch, bool closed) { hal_host.contactor[ch] = closed; hal_host.contactor_calls[ch]++; }
void hal_charge_led_set(uint8_t ch, bool on) { hal_host.led[ch] = on; }
void hal_vmu_wakeup_set(bool asserted) { hal_host.vmu_wakeup = asserted; }
void hal_lock_drive(uint8_t ch, hal_lock_drive_t what) { hal_host.lock_drive[ch] = what; hal_host.lock_drive_calls[ch]++; }
hal_lock_state_t hal_lock_sense(uint8_t ch) { return hal_host.lock_state[ch]; }
bool hal_stop_button(uint8_t ch) { return hal_host.stop_button[ch]; }

bool hal_console_putc(char c) {
    if (hal_host.console_len + 1 >= sizeof hal_host.console) return false;
    hal_host.console[hal_host.console_len++] = c;
    hal_host.console[hal_host.console_len] = '\0';
    return true;
}
