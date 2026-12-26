/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * lincp_defs.h - the hardware-independent constants the reference kept in hardware.h (commit 83b9ff0). The pin names, the PWM and
 * ADC macros and the port-register code of that file are not here: they are the port's, behind hal.h.
 */
#ifndef LINCP_DEFS_H
#define LINCP_DEFS_H

#include "lincp_platform.h"
#include "config.h"
#include "hal.h"

/* Channel numbers (the reference's spelling). */
#define A 0
#define B 1

/* The types of PROX states. DOMAIN: prox_type_t */
#define PROX_J1772    1
#define PROX_IEC61851 2

/* The defined set of lock types. DOMAIN: lock_type_t */
#define NONE       1
#define FOUR_WIRE  2
#define BY_PORT    3

/* Delay to allow the pilot line to settle before sampling after an edge (the port applies it with hal_delay_us). */
#define EDGE_BACKOFF_TIME_US 6

#endif /* LINCP_DEFS_H */
