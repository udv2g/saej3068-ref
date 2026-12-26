/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_tx.h - the messages each inlet sends to the vehicle, from the status that lincp_vehicle.h gives (SAE J1939DA, edition of 2022; later editions may
 * add fields):
 *
 *   PGN 64213  current limits      every 100 ms, and 10 ms after the last at the earliest when a limit changes
 *   PGN 64214  inlet status        every second
 *   PGN 65238  charger connected   every second
 *   PGN 32768  energy source       every second, and 100 ms after the last at the earliest when it changes; to the vehicle's charging controller
 *   PGN 64196  supply voltage      on request
 *
 * The limits are 0 A whenever the supply is not permitted, and while another unit has the inlet's NAME (j1939_net_duplicate()).
 *
 * Any of them also answers a request. No message is queued: what cannot be handed over now is made again from the status of a later pass.
 */
#ifndef J1939_TX_H
#define J1939_TX_H

#include <stdbool.h>
#include <stdint.h>

void j1939_tx_init(uint32_t now);

/* Every pass, before j1939_net_step(): reads the status of every inlet and tells j1939_net.c about connector and supply. */
void j1939_tx_status(uint32_t now);

/* Every pass, after j1939_net_step(): sends what is due. */
void j1939_tx_step(uint32_t now);

/* Another unit has requested `pgn` from inlet `ch`, or from all. True: the inlet sends this message, and will do so at once.
   False: it does not send it; j1939_net.c then refuses a request to the inlet alone and ignores one to all. */
bool j1939_tx_requested(uint8_t ch, uint32_t pgn, uint8_t requester);

#endif /* J1939_TX_H */
