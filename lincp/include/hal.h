/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * hal.h - the seam between the portable LIN-CP layer (lincp/) and a port (ports/<mcu>/), in two halves since 2026-12-06, so that what any
 * microcontroller gives the layer stands apart from the board's J3068 hardware (a port for another board keeps the first and writes the second):
 *
 *   hal_core.h    the machine: interrupt mask and atomic helpers (the ONE INTERRUPT LEVEL rule), the tick period, a busy-wait, the console,
 *                 the LIN driver's counters
 *   hal_j3068.h   the board's J3068 hardware and the product: control pilot (drive, EV state pins, samples, edge capture), proximity,
 *                 contactor, charge LED, vehicle wake line, inlet lock, the identity texts, and the start-up state of those outputs
 *
 * lincp/ includes this file and nothing else of the seam; a port implements every function of both halves. The split moved declarations
 * and comments only: no function, type or rule changed.
 */
#ifndef LINCP_HAL_H
#define LINCP_HAL_H

#include "hal_core.h"
#include "hal_j3068.h"

#endif /* LINCP_HAL_H */
