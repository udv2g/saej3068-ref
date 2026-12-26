/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_transport.h - receiving a message of 9 to 1785 bytes that another unit broadcasts in packets (the transport protocol of J1939-21). Part of
 * j1939_net.c; nothing else calls it.
 *
 * One broadcast at a time is followed. Only its beginning is kept: it is handed on as soon as J1939_LONG_KEPT bytes, or all of it, have come. A
 * broadcast that goes wrong is dropped without a word, as the protocol asks.
 *
 * Two units may answer one request with a broadcast at the same time, and the first announcement wins. So that a unit without a usable answer does not win
 * every time, the last two units whose broadcast failed or was of no use are remembered. They give way to any other unit that announces the message. Of the
 * two, one whose broadcast came in complete and was of no use gives way to one that has only failed, which may have been bad luck; if they are equal, the
 * later to the earlier. Beside three or more useless ones the good one can be missed.
 */
#ifndef J1939_TRANSPORT_H
#define J1939_TRANSPORT_H

#include <stdbool.h>
#include <stdint.h>

#define J1939_LONG_KEPT 17U      /* the characters of a VIN */

void j1939_transport_init(void);

/* A control frame to all, 8 bytes, from `source`. `wanted`: this unit has asked for the message it announces. An announcement ends an earlier broadcast
   of the same unit; one of another unit is ignored while a broadcast is followed, unless that one has to give way. */
void j1939_transport_control(uint8_t source, const uint8_t data[8], bool wanted, uint32_t now);

/* A data packet to all, 8 bytes, from `source`. Returns the beginning of the message when enough of it is there, with its PGN and the number of bytes
   kept; valid until the next call. Otherwise 0. */
const uint8_t *j1939_transport_packet(uint8_t source, const uint8_t data[8], uint32_t now, uint32_t *pgn, uint8_t *len);

/* Whether the message that j1939_transport_packet() has returned from `source` was of use. */
void j1939_transport_judge(uint8_t source, bool usable);

/* A message with this PGN is coming in. */
bool j1939_transport_follows(uint32_t pgn);

/* Every pass, before the frames of the pass. */
void j1939_transport_tick(uint32_t now);

#endif /* J1939_TRANSPORT_H */
