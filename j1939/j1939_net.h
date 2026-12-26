/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_net.h - the inlet as a unit on the vehicle's J1939 bus: address claim (J1939-81), requests and refusals (J1939-21), and when to send at all.
 *
 * Every inlet of the build is a unit of its own, with its own NAME and address; they share one CAN controller,
 * number J1939_CAN of hal_can.h. Only frames with 29-bit identifiers count; all others are ignored.
 *
 * WHEN IT SENDS. Sending starts at power-up, at a plug-in, when the supply becomes permitted, when the user or the station asks, and when a frame
 * comes in. Until another unit has acknowledged or sent a frame, the inlet is "alone": only the address claim is on the bus, to wake the vehicle's
 * controllers, and after J1939_WAKE_TIME it stops. Later it stops when no frame has come in for J1939_QUIET_TIME. While the supply is permitted an
 * acknowledged frame counts as well, because a charger that only listens needs its current limit. No timer starts it again.
 *
 * WHAT WAITS IN THE CONTROLLER is one pass's worth of messages. New ones are taken only when the last have been acknowledged, and what has waited for
 * 100 ms is taken back, so that no old value reaches a vehicle that wakes up.
 *
 * All functions belong to the main loop. `now` is a millisecond counter that may wrap. Nothing here calls lincp/.
 */
#ifndef J1939_NET_H
#define J1939_NET_H

#include <stdbool.h>
#include <stdint.h>
#include "hal_can.h"

/* the inlets of the build, numbered from 0; `ch` below is that number */
#ifdef CH_A_ONLY
#define J1939_INLETS 1U
#else
#define J1939_INLETS 2U
#endif

/* The state of an inlet's address. Only J1939_CLAIMED allows messages. */
typedef enum {
  J1939_CLAIMING,         /* the claim has not reached another unit yet */
  J1939_HOLDING,          /* it has; the 250 ms in which another unit may object are running */
  J1939_CLAIMED,
  J1939_NO_ADDRESS        /* every address from 128 to 247 is taken by a unit with a lower NAME */
} j1939_address_state_t;

typedef enum {
  J1939_REQUEST_NONE,     /* never made, or its place has been used again */
  J1939_REQUEST_WAITING,
  J1939_REQUEST_ANSWERED,
  J1939_REQUEST_REFUSED,
  J1939_REQUEST_NO_ANSWER /* three tries without an answer, or sending has stopped */
} j1939_request_state_t;

/* Power-up. `identity` is the product's serial number (21 bits), the same for every inlet of the unit and different in every unit made. Starts
   sending. `product_reads` false, the usual case: this module opens the controller and takes its frames. True: the product has opened the controller
   J1939_CAN and reads it itself, because it also wants other frames from this bus, and hands them to j1939_net_frame(). Its filters must let through the
   29-bit identifiers with a format byte (bits 23 to 16) of 80, E8 to EF, F8 to FF, and F0 with bit 15 set.
   False: the controller could not be opened; the other functions then do nothing. */
bool j1939_net_init(uint32_t identity, bool product_reads, uint32_t now);

/* Every pass of the main loop: takes the received frames, runs the timers, sends what is due. */
void j1939_net_step(uint32_t now);

/* One received frame, before the pass's j1939_net_step(). Only for a product that reads the controller itself. A frame with an 11-bit identifier, or one
   that is not for an inlet, is ignored. */
void j1939_net_frame(const hal_can_frame_t *f, uint32_t now);

/* Whether proximity or the pilot shows a connector at inlet `ch`. Call it as often as you like: a connector that was not there before starts sending. */
void j1939_net_connector(uint8_t ch, bool present, uint32_t now);

/* Whether the vehicle may draw current at inlet `ch`. Call it as often as you like. When it becomes true, sending starts. While it is true at any
   inlet, sending goes on for as long as frames are acknowledged; when that ends, the J1939_QUIET_TIME begins. */
void j1939_net_supply(uint8_t ch, bool permitted, uint32_t now);

/* The user asks to charge, or the station has woken the LIN link and the vehicle is silent: start sending. While sending is on already, its
   limit begins again. */
void j1939_net_start(uint32_t now);

/* Send 8 bytes from the address of inlet `ch`. `dest` counts only for a PGN that has a destination. False: not now (sending is off, the inlet has no
   confirmed address, which is also so after bus-off, earlier messages still wait, or no buffer is free); nothing is kept, so try again later with fresh
   values. */
bool j1939_net_send(uint8_t ch, uint8_t priority, uint32_t pgn, uint8_t dest, const uint8_t data[8]);

/* Request `pgn` from `dest` (255: from all). At most three tries, 1.25 s apart. The answer goes to j1939_rx_frame(); this module only sees that it came.
   False: sending is off, this PGN is waiting already, or both places of this inlet are. */
bool j1939_net_request(uint8_t ch, uint32_t pgn, uint8_t dest);
j1939_request_state_t j1939_net_request_state(uint8_t ch, uint32_t pgn);

/* Forget a request; its state is J1939_REQUEST_NONE afterwards. */
void j1939_net_request_end(uint8_t ch, uint32_t pgn);

/* Take the waiting messages back, so that j1939_net_send() has room for a more important one. */
void j1939_net_take_back(void);

/* True once after messages have been taken back that were handed over before, for whatever reason: they have not been sent. */
bool j1939_net_lost(void);

bool j1939_net_sending(void);
bool j1939_net_ready(uint8_t ch);           /* messages of this inlet may be sent */
bool j1939_net_alone(void);                 /* sending, and nobody has answered yet: worth one console line, printed by the caller */
j1939_address_state_t j1939_net_address_state(uint8_t ch);
uint8_t j1939_net_address(uint8_t ch);      /* the address held or being claimed; 254 without one */

#endif /* J1939_NET_H */
