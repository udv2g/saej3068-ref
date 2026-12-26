/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See j1939.h. */
#include "j1939.h"
#include "j1939_net.h"
#include "j1939_tx.h"
#include "j1939_vin.h"

bool j1939_init(uint32_t identity, bool product_reads, uint32_t now) {
  j1939_tx_init(now);
  j1939_vin_init();
  return j1939_net_init(identity, product_reads, now);
}

void j1939_step(uint32_t now) {
  j1939_tx_status(now);
  j1939_net_step(now);
  j1939_tx_step(now);
  j1939_vin_step(now);
}
