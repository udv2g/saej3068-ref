/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The host stub of hal.h: records what lincp does to the machine and lets a test set what the machine reports. Not a simulator. */
#ifndef HAL_HOST_H
#define HAL_HOST_H

#include "hal.h"

/* The host port's certification times as numbers. No two bytes of one are alike, so that a page with its bytes in another order shows, and each
   has a byte 00 and a byte FF, which a copy made for text would end at or change. (Test values, not dates.) */
#define HAL_HOST_EV_CERTIFICATION_TIME 0x010200FF050607ULL
#define HAL_HOST_EV_UPDATE_TIME        0x111200FF151617ULL
#define HAL_HOST_SE_UPDATE_TIME        0x210023FF252627ULL

typedef struct {
    /* what lincp did */
    hal_pilot_mode_t pilot_mode[2];
    uint8_t pilot_duty[2];
    unsigned pilot_drive_calls[2];
    char ev_state[2];
    unsigned ev_state_calls[2];
    bool contactor[2];
    unsigned contactor_calls[2];
    bool led[2];
    hal_lock_drive_t lock_drive[2];
    unsigned lock_drive_calls[2];
    bool vmu_wakeup;
    bool edge_armed[2];
    bool edge_rising[2];
    unsigned edge_arm_calls[2];
    unsigned window_restarts;
    unsigned delay_us_total;
    unsigned irq_depth;       /* must be 0 whenever lincp returns to its caller */
    unsigned irq_max_depth;
    char console[4096];
    unsigned console_len;
    /* what the machine reports (set by the test) */
    uint8_t pilot_sample[2];
    uint8_t prox_sample[2];
    hal_lock_state_t lock_state[2];
    bool stop_button[2];
    uint32_t tick_period_us;
    uint32_t counter_hz;
    uint32_t ticks;
    /* the identity strings the host port reports (hal_host_reset() sets the reference's placeholders; a test may replace any, NULL included) */
    const char *identity[HAL_IDENTITY_COUNT];
    /* the certification times it reports, least significant byte first (hal_host_reset() sets HAL_HOST_*_TIME) */
    uint8_t cert_time[HAL_TIME_COUNT][HAL_CERT_TIME_BYTES];
    /* what the host port's pretend LIN driver reports (a test sets it) */
    hal_lin_diag_t lin_diag[2];
    bool lin_diag_valid[2];
} hal_host_t;

extern hal_host_t hal_host;
void hal_host_reset(void);

#endif
