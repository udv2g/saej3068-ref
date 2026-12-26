/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * can_bus.h - CAN_BUSES separate CAN buses in software for the host tests, each for up to CAN_BUS_NODES controllers, with one clock that only
 * can_bus_run() moves. Nodes 0 to 7 are on the first bus, 8 to 15 on the second. The unit of the model is the frame, not the bit.
 *
 * What it models: arbitration by identifier, with 11 and 29 bits on one bus; a frame's length at the bit rate, without stuff bits; the acceptance filters
 * as the hardware compares them, all 11 bits of a short identifier and only bits 28 to 15 of a long one; the acknowledgment by any other controller that
 * is awake; repetition of an unacknowledged frame, back to back and without end; two controllers that send one identifier with different data
 * destroy each other's frame; the transmit error counter, bus-off above 255 and recovery after 128 x 11 bits; three transmit buffers and a receive
 * ring of eight. An unacknowledged frame alone never leads to bus-off. What it does not: bit timing, stuffing, receive error counters.
 */
#ifndef CAN_BUS_H
#define CAN_BUS_H

#include "hal_can.h"

#define CAN_BUSES 2
#define CAN_BUS_NODES 8            /* per bus */
#define CAN_BUS_TX_BUFFERS 3
#define CAN_BUS_RING 8
#define CAN_BUS_LOG 8192

/* One frame as it was on the bus. Repetitions of a frame, back to back, are one entry. */
typedef struct {
  uint64_t from_us;        /* start of the first try */
  uint64_t to_us;          /* end of the last one */
  uint32_t tries;
  int sender;              /* which tells the bus; with two senders of an equal frame, the lower node */
  unsigned senders;        /* one bit per node of this bus: more than one if they sent an equal frame at the same time, or destroyed each other's */
  bool acked;
  hal_can_frame_t frame;
} can_bus_entry_t;

extern can_bus_entry_t can_bus_log[CAN_BUS_LOG];
extern int can_bus_logged;

void can_bus_reset(void);
void can_bus_run(uint32_t us);
uint64_t can_bus_now_us(void);
void can_bus_log_clear(void);                                  /* for a long run that looks at the log as it goes */

/* the controller of a node: what hal_can.h asks for */
bool can_bus_open(int node, uint32_t bit_rate, const hal_can_filter_t *filters, uint8_t count);
bool can_bus_send(int node, const hal_can_frame_t *f);
bool can_bus_receive(int node, hal_can_frame_t *f);
void can_bus_abort(int node);
void can_bus_status_get(int node, hal_can_status_t *out);
void can_bus_transceiver_set(int node, bool on);

/* faults and conditions */
void can_bus_no_controller(int node);                          /* can_bus_open fails */
void can_bus_awake(int node, bool awake);                      /* asleep: neither acknowledges nor receives */
void can_bus_sleep_in(int node, uint32_t us);                  /* asleep this much later, also in the middle of a millisecond or a frame */
void can_bus_lose(int node, int frames);                       /* the next frames do not reach this node, though they were acknowledged */
void can_bus_repeat(int node, int frames);                     /* the next frames reach this node twice */
void can_bus_delay(int node, uint32_t us);                     /* frames reach this node's ring this much later */
void can_bus_buffers(int node, int free_buffers);              /* 0 to 3 transmit buffers; 0: every send fails */
void can_bus_let_through(int node, bool everything);           /* the filters let every frame through, which hal_can.h allows */
void can_bus_abort_after(int node, uint32_t us);               /* the unit's pass has taken this long when it aborts: the bus goes on meanwhile */
void can_bus_destroy(int frames);                              /* the next frames of the first bus end in a bus error; -1: all, until 0 is given */
void can_bus_force_off(int node);                              /* bus-off now */
void can_bus_counters(int node, uint16_t tx, uint16_t bus_off);/* start values, for the wrap */

#endif /* CAN_BUS_H */
