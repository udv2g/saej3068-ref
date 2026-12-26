/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* PLACEHOLDER for the part that sends the inlet's messages, which is not written yet: no message is sent, so every request for one is refused. */
#include "j1939_tx.h"

bool j1939_tx_requested(uint8_t ch, uint32_t pgn, uint8_t requester, uint32_t now) {
  (void)ch;
  (void)pgn;
  (void)requester;
  (void)now;
  return false;
}
