/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* hal_can.h on the host: two controllers on the software buses of tests/j1939/can_bus.c. Controller 0 is node HAL_CAN_HOST_NODE of the first bus and
   controller 1 the same node of the second. Compile it once per unit, each with a node of its own. */
#include <string.h>
#include "can_bus.h"
#include "hal_can.h"

#ifndef HAL_CAN_HOST_NODE
#define HAL_CAN_HOST_NODE 0
#endif
#define HAL_CAN_COUNT CAN_BUSES
#define NODE(can) (HAL_CAN_HOST_NODE + (int)(can) * CAN_BUS_NODES)

bool hal_can_open(uint8_t can, uint32_t bit_rate, const hal_can_filter_t *filters, uint8_t count) {
    return can < HAL_CAN_COUNT && can_bus_open(NODE(can), bit_rate, filters, count);
}

bool hal_can_send(uint8_t can, const hal_can_frame_t *f) { return can < HAL_CAN_COUNT && can_bus_send(NODE(can), f); }
bool hal_can_receive(uint8_t can, hal_can_frame_t *f) { return can < HAL_CAN_COUNT && can_bus_receive(NODE(can), f); }

void hal_can_abort(uint8_t can) {
    if (can < HAL_CAN_COUNT) can_bus_abort(NODE(can));
}

void hal_can_status_get(uint8_t can, hal_can_status_t *out) {
    if (can < HAL_CAN_COUNT) can_bus_status_get(NODE(can), out);
    else memset(out, 0, sizeof *out);
}

void hal_can_transceiver_set(uint8_t can, bool on) {
    if (can < HAL_CAN_COUNT) can_bus_transceiver_set(NODE(can), on);
}
