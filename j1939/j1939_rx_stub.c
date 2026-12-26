/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* PLACEHOLDER for j1939_rx.c, which is not written yet: received messages are ignored. Build one of the two files, never both. */
#include "j1939_rx.h"

void j1939_rx_frame(uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len) {
  (void)ch;
  (void)pgn;
  (void)source;
  (void)dest;
  (void)data;
  (void)len;
}

void j1939_rx_tick(uint8_t ch, uint32_t now) {
  (void)ch;
  (void)now;
}
