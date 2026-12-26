/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * hal_can.h - the optional third part of the seam: the CAN controllers and their transceivers. It serves any use of CAN, not only J1939. lincp/
 * calls none of it, and hal.h does not include it (tests/test_seam_structure.py checks both). j1939/ uses one controller through it; a product may
 * use another one for a bus of its own.
 *
 * CONTROLLERS. `can` counts from 0 to HAL_CAN_COUNT - 1. The port defines that number, and its board file says which controller of the part, which
 * pins and which standby line each one is. The controllers share nothing: a bus-off, a full buffer or an abort on one leaves the other alone. With a
 * number that does not exist every function does nothing; those that return a bool return false.
 *
 * ONE READER per controller: a frame is received once, by whoever asks first.
 *
 * Every function belongs to the main loop. The port's receive interrupts only move one frame per entry into the controller's own ring, so that a
 * waiting LIN interrupt gets in between two frames.
 *
 * C90 plus <stdint.h>/<stdbool.h>.
 */
#ifndef LINCP_HAL_CAN_H
#define LINCP_HAL_CAN_H

#include <stdbool.h>
#include <stdint.h>

/* One data frame. The port drops remote frames. */
typedef struct {
    uint32_t id;             /* 29 bits, or 11 */
    bool     extended;       /* the identifier has 29 bits */
    uint8_t  dlc;            /* 0 to 8 */
    uint8_t  data[8];        /* the bytes in the order of the bus; those from dlc on mean nothing */
} hal_can_frame_t;

/* A frame matches if it has the same length of identifier and the same bits wherever `mask` has a 1.
   Filters are a promise in one direction: every frame that matches one of them arrives, and others may arrive too, because the hardware compares fewer
   bits (with four filters of 16 bits all 11 bits of a short identifier, but only bits 28 to 15 of a long one). The caller checks the whole identifier. */
typedef struct {
    uint32_t id;
    uint32_t mask;
    bool     extended;
} hal_can_filter_t;

#define HAL_CAN_FILTERS 4    /* at most, per controller; short and long ones can be mixed */

/* The counters wrap at 65536: compare for a difference. */
typedef struct {
    uint16_t rx;             /* frames received */
    uint16_t tx;             /* frames that another unit has acknowledged, not frames handed over */
    uint16_t overrun;        /* times the controller lost a frame because its own buffers were full */
    uint16_t ring_full;      /* frames lost because the port's ring was full */
    uint16_t bus_off;        /* times the controller went bus-off */
    bool     is_bus_off;     /* now; the controller recovers by itself */
    bool     last_tx_failed; /* the frame that ended last was given up (hal_can_abort); false once one is acknowledged */
} hal_can_status_t;

/* Start a controller, with its transceiver in the normal mode when the function returns. Without a filter no frame has to arrive. False: no such
   controller, a bit rate (in bit/s) the board does not have, or more than HAL_CAN_FILTERS filters.
   The controller repeats a frame that nobody acknowledges until hal_can_abort. */
bool hal_can_open(uint8_t can, uint32_t bit_rate, const hal_can_filter_t *filters, uint8_t count);

/* Hand over a frame. False: no transmit buffer is free. Never waits. Frames with the same identifier leave in the order given. */
bool hal_can_send(uint8_t can, const hal_can_frame_t *f);

/* Take the oldest frame received. False: there is none. Frames this controller sent are not among them. */
bool hal_can_receive(uint8_t can, hal_can_frame_t *f);

/* Give up every frame that waits to be sent, by abort request, without leaving normal operation. A frame that is on the wire at this moment
   still ends, and counts in tx if it is acknowledged. */
void hal_can_abort(uint8_t can);

/* All zero for a controller that does not exist. */
void hal_can_status_get(uint8_t can, hal_can_status_t *out);

/* The transceiver's standby line: true is normal mode. The port knows the line's polarity. */
void hal_can_transceiver_set(uint8_t can, bool on);

#endif /* LINCP_HAL_CAN_H */
