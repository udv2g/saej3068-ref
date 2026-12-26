/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* j1939_tx.h - what j1939_net.c asks the part that sends the inlet's messages. */
#ifndef J1939_TX_H
#define J1939_TX_H

#include <stdbool.h>
#include <stdint.h>

/* Another unit has requested `pgn` from inlet `ch`, or from all. True: the inlet sends this message and answers within 200 ms.
   False: it does not send it; j1939_net.c then refuses a request to the inlet alone and ignores one to all. */
bool j1939_tx_requested(uint8_t ch, uint32_t pgn, uint8_t requester, uint32_t now);

#endif /* J1939_TX_H */
