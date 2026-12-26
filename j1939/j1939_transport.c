/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See j1939_transport.h. */
#include "j1939_codec.h"
#include "j1939_transport.h"

#define ANNOUNCEMENT    32U      /* first byte of the control frame that begins a broadcast */
#define PACKET_BYTES    7U
#define LONG_MIN_SIZE   9U
#define LONG_MAX_SIZE   1785U
#define PACKET_TIME     750U     /* ms; the longest wait for the next packet (T1 of J1939-21) */

static struct {
  bool     open;
  uint8_t  source;
  uint8_t  next;                 /* sequence number of the packet to come, from 1 */
  uint8_t  kept;                 /* bytes in data */
  uint8_t  keep;                 /* bytes wanted there */
  uint32_t pgn;
  uint32_t since;                /* the last frame of the broadcast */
  uint8_t  data[J1939_LONG_KEPT];
} session;

#define NOBODY 255U               /* no unit sends from this address */

/* the last two units whose broadcast failed or was of no use, the last one first */
static struct {
  uint8_t source;
  bool    complete;              /* one came in complete and was of no use; otherwise it has only failed, which may have been bad luck */
} useless[2];

void j1939_transport_init(void) {
  session.open = false;
  useless[0].source = NOBODY;
  useless[1].source = NOBODY;
}

/* A unit gives way to one with a lower rank: a useless one to every other. Between the two, one that came in complete gives way to one that only failed; if
   they are equal, the later to the earlier. */
static uint8_t rank(uint8_t source) {
  bool first_gives_way = (bool)(useless[0].complete || !useless[1].complete);
  if (useless[0].source == source) return first_gives_way ? 2U : 1U;
  if (useless[1].source == source) return first_gives_way ? 1U : 2U;
  return 0;
}

/* takes a unit off the list; whether a complete broadcast of it was of no use */
static bool take_off(uint8_t source) {
  bool complete = false;
  if (useless[0].source == source) {
    complete = useless[0].complete;
    useless[0] = useless[1];
    useless[1].source = NOBODY;
  } else if (useless[1].source == source) {
    complete = useless[1].complete;
    useless[1].source = NOBODY;
  }
  return complete;
}

static void put_on(uint8_t source, bool complete) {
  useless[1] = useless[0];
  useless[0].source = source;
  useless[0].complete = complete;
}

void j1939_transport_judge(uint8_t source, bool usable) {
  (void)take_off(source);
  if (!usable) put_on(source, true);
}

static void fail(void) {
  session.open = false;
  put_on(session.source, take_off(session.source));      /* what a complete one has shown before still holds */
}

void j1939_transport_control(uint8_t source, const uint8_t data[8], bool wanted, uint32_t now) {
  uint16_t size = j1939_get16(data, 8, 2);
  uint32_t pgn = j1939_get24(data, 8, 6);
  if (data[0] != ANNOUNCEMENT) return;
  if (size < LONG_MIN_SIZE || size > LONG_MAX_SIZE || data[3] != (uint8_t)((size + PACKET_BYTES - 1U) / PACKET_BYTES)) wanted = false;
  if (session.open && session.source != source &&
      !(wanted && pgn == session.pgn && rank(session.source) > rank(source))) return;
  session.open = wanted;
  if (!wanted) return;
  session.source = source;
  session.next = 1;
  session.kept = 0;
  session.keep = (size < J1939_LONG_KEPT) ? (uint8_t)size : (uint8_t)J1939_LONG_KEPT;
  session.pgn = pgn;
  session.since = now;
}

const uint8_t *j1939_transport_packet(uint8_t source, const uint8_t data[8], uint32_t now, uint32_t *pgn, uint8_t *len) {
  uint8_t i;
  if (!session.open || session.source != source) return 0;
  if (data[0] != session.next) {
    fail();
    return 0;
  }
  session.next++;
  session.since = now;
  for (i = 1; i <= PACKET_BYTES && session.kept < session.keep; i++) session.data[session.kept++] = data[i];
  if (session.kept < session.keep) return 0;
  session.open = false;
  *pgn = session.pgn;
  *len = session.kept;
  return session.data;
}

bool j1939_transport_follows(uint32_t pgn) { return (bool)(session.open && session.pgn == pgn); }

void j1939_transport_tick(uint32_t now) {
  if (session.open && (uint32_t)(now - session.since) >= PACKET_TIME) fail();
}
