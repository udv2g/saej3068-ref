/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* j1939_rx.h - what j1939_net.c hands to the part that uses the vehicle's messages. Both functions run in the main loop, from j1939_net_step(). */
#ifndef J1939_RX_H
#define J1939_RX_H

#include <stdint.h>

/* One received frame that is for inlet `ch` or for all; a frame for all comes once per inlet of the build. `data` has `len` bytes (0 to 8) and is
   valid during the call only. Address claims, requests, acknowledgments and transport frames stay in j1939_net.c. */
void j1939_rx_frame(uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len);

/* Once per pass and inlet, after the frames of the pass, also while nothing is sent: the place for time-outs. `now` in ms, wrapping. */
void j1939_rx_tick(uint8_t ch, uint32_t now);

#endif /* J1939_RX_H */
