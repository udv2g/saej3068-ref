/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * See j1939_net.h.
 *
 * One claim is on its way at a time, whichever inlet it belongs to: bus.claim_ch names the inlet until another unit has acknowledged the frame.
 * hal_can counts acknowledged frames without saying which, so a claim counts as delivered once nothing that was handed over is waiting any more.
 */
#include "config.h"
#include "hal_can.h"
#include "j1939_codec.h"
#include "j1939_net.h"
#include "j1939_rx.h"
#include "j1939_transport.h"
#include "j1939_tx.h"
#include "j1939_vin.h"

#ifndef J1939_ENABLE
#error "j1939_net.c belongs to a build with J1939_ENABLE"
#endif

#define NO_INLET 255U
#define CAN ((uint8_t)J1939_CAN)

#define PGN_ACKNOWLEDGMENT    59392UL
#define PGN_REQUEST           59904UL
#define PGN_TRANSPORT_DATA    60160UL
#define PGN_TRANSPORT_CONTROL 60416UL
#define PGN_ADDRESS_CLAIM     60928UL
#define NET_PRIORITY          6U
#define TRANSPORT_PRIORITY    7U

/* first bytes of an acknowledgment and of a transport control frame (J1939-21) */
#define REFUSED               1U
#define SESSION_WANTED        16U     /* another unit wants to send a long message to us alone */
#define SESSION_ABORTED       255U
#define NO_RESOURCES          2U      /* the reason: there is no place for such a session */

/* the addresses a unit may choose for itself (J1939-81) */
#define FIRST_SA 128U
#define SA_COUNT 120U

/* times in ms */
#define CLAIM_HOLD       251U   /* after a claim, before anything else is sent: 250 ms (J1939-81), and one for the clock's step */
#define CLAIM_AGAIN      J1939_CLAIM_AGAIN
#define LOOK_AGAIN       1050U  /* a look for another unit with our NAME: the wait before the second claim. Its length finds a unit that is silent for a while */
#define LOOK_END         251U   /* the wait after the second claim: 250 ms, and one for the clock's step */
#define CLAIM_OFFER      1000U  /* a claim that nobody acknowledges stays on the bus this long */
#define RANDOM_WAITS     154U   /* a random wait is 0 to 153 ms (J1939-81) */
#define ANSWER_TIME      200U   /* the longest time for an answer (J1939-21) */
#define SETTLE_TIME      2U     /* after frames were taken back: one of them may still be on the wire, for less than 1 ms at 250 kbit/s (settle_t) */
#define MESSAGE_WAIT     100U   /* messages that nobody acknowledges are taken back after this time */
#define REQUEST_PERIOD   1250U  /* between two tries of our own request (J1939-21) */
#define REQUEST_TRIES    3U

#define REQUEST_PLACES   2U
#define REFUSAL_PLACES   4U
#define FRAMES_PER_PASS  8U     /* as many as the port's ring holds, so that a busy bus cannot keep the main loop here */

/* What the controller has to let through: the format byte (bits 23 to 16), and once bit 15. It may let more through; frame_received() looks at the
   whole identifier. */
#define FORMAT(f) ((uint32_t)(f) << 16)
static const hal_can_filter_t filters[HAL_CAN_FILTERS] = {
  { FORMAT(0xE8), FORMAT(0xF8), true },                      /* E8 to EF: acknowledgment, request, transport, address claim */
  { FORMAT(0x80), FORMAT(0xFF), true },                      /* 80: messages of the vehicle's charging controller */
  { FORMAT(0xF0) | 0x8000UL, FORMAT(0xFF) | 0x8000UL, true },/* F0 with bit 15: battery messages */
  { FORMAT(0xF8), FORMAT(0xF8), true }                       /* F8 to FF: the other broadcast messages */
};

/* The look for the other unit, at an inlet with a duplicate: after a plug-in, and when sending starts anew after a quiet time. It is the only way, but for
   power-up, in which the duplicate ends. Our claim goes out twice: the answer to the first one may have been lost, or the other unit may have been silent for a
   moment or had claimed just before (CLAIM_AGAIN). */
typedef enum {
  LOOK_NONE,
  LOOK_FIRST_DUE,               /* the first claim has to go out */
  LOOK_FIRST_SENT,              /* it has been handed over since the look began */
  LOOK_FIRST_WAIT,              /* it was acknowledged at look_since */
  LOOK_SECOND_DUE,              /* the same with the second one */
  LOOK_SECOND_SENT,
  LOOK_SECOND_WAIT
} look_t;

typedef struct {
  uint32_t pgn;
  uint32_t since;               /* the last try */
  uint8_t  dest;
  uint8_t  tries;
  uint8_t  state;               /* j1939_request_state_t */
} request_t;

typedef struct {
  uint8_t   name[J1939_NAME_BYTES];
  uint8_t   state;              /* j1939_address_state_t */
  uint8_t   sa;
  bool      claim_due;          /* a claim, or without an address the message that says so, is still to be handed over */
  bool      connector;
  bool      supply;             /* the vehicle may draw current */
  uint32_t  since;              /* HOLDING: when the claim was acknowledged. NO_ADDRESS: when the random wait began */
  uint8_t   wait;               /* NO_ADDRESS: that wait */
  uint32_t  claimed_at;         /* the last claim was handed over */
  bool      duplicate;          /* another unit has this inlet's NAME */
  uint8_t   look;               /* look_t; never without a duplicate */
  uint32_t  look_since;
  request_t request[REQUEST_PLACES];
} inlet_t;

/* an answer to one unit's request, or to its attempt to open a session with us */
typedef struct {
  uint32_t pgn;
  uint32_t since;
  uint8_t  ch;
  uint8_t  to;                  /* the other unit */
  bool     session;             /* it wanted a session */
  bool     due;
} refusal_t;

/* After frames were taken back, nothing is handed over for a while, and no acknowledgment counts for a new frame. The time of the pass in which that
   happens is already old then, so the while is counted from the next pass that begins. */
typedef enum {
  SETTLED,
  SETTLING,                     /* since settle_since */
  SETTLE_NEXT_PASS,             /* the next j1939_net_step() is a new pass: the count begins there */
  SETTLE_PASS_AFTER             /* the next one still belongs to this pass, because the product has handed over a frame before it */
} settle_t;

typedef struct {
  bool     open;
  bool     product_reads;       /* received frames come through j1939_net_frame() only */
  bool     sending;
  bool     alone;
  bool     repeat_claims;       /* no frame has come in since sending started */
  uint32_t limit_from;          /* where the time limit of sending counts from */
  uint16_t tx_seen;             /* hal_can's counters at the last pass */
  uint16_t bus_off_seen;
  uint8_t  waiting;             /* frames handed over and not acknowledged */
  bool     messages;            /* there are others than a claim among them */
  uint32_t messages_since;
  uint8_t  settle;              /* settle_t */
  bool     before_step;         /* j1939_net_frame() is running: the j1939_net_step() of the pass is still to come */
  uint32_t settle_since;
  bool     room;                /* nothing waited when this pass began to send */
  bool     lost;                /* messages were taken back */
  uint32_t pass_at;             /* the time of this pass */
  uint8_t  claim_ch;            /* the inlet whose claim is among them, or NO_INLET */
  uint32_t claim_since;
  bool     backing_off;         /* no claim before a random wait is over */
  uint8_t  back_off;
  uint32_t back_off_since;
  uint32_t random;
  uint8_t  taken[SA_COUNT / 8U];  /* one bit per address: another unit has claimed it */
} bus_t;

static inlet_t inlet[J1939_INLETS];
static refusal_t refusal[REFUSAL_PLACES];
static bus_t bus;

static bool passed(uint32_t now, uint32_t since, uint32_t ms) { return (bool)((uint32_t)(now - since) >= ms); }

/* ---- random waits ---------------------------------------------------------------------------------------------------- */

static void stir_random(uint8_t by) { bus.random = (bus.random ^ by) * 16777619UL; }

static void seed_random(void) {
  uint8_t ch, i;
  bus.random = 2166136261UL;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    for (i = 0; i < J1939_NAME_BYTES; i++) stir_random(inlet[ch].name[i]);
  }
}

static uint8_t random_wait(void) {
  bus.random = bus.random * 1664525UL + 1013904223UL;
  return (uint8_t)((uint16_t)(bus.random >> 16) % RANDOM_WAITS);
}

/* ---- handing frames over --------------------------------------------------------------------------------------------- */

static bool hand_over(uint32_t id, const uint8_t *data, uint8_t len) {
  hal_can_frame_t f;
  uint8_t i;
  f.id = id;
  f.extended = true;
  f.dlc = len;
  for (i = 0; i < 8U; i++) f.data[i] = (i < len) ? data[i] : 0xFFU;
  if (bus.settle != SETTLED || !hal_can_send(CAN, &f)) return false;
  for (i = 0; i < len; i++) stir_random(data[i]);     /* two units with one NAME destroy each other's frames when their data differ: then so do their waits */
  bus.waiting++;
  return true;
}

static bool hand_over_message(uint32_t id, const uint8_t *data, uint8_t len) {
  if (!bus.room || !hand_over(id, data, len)) return false;
  bus.messages = true;
  bus.messages_since = bus.pass_at;
  return true;
}

/* take back everything that waits to be sent; a claim among it is due again */
static void drop_waiting(void) {
  hal_can_abort(CAN);
  if (bus.waiting > 0U) bus.settle = bus.before_step ? SETTLE_PASS_AFTER : SETTLE_NEXT_PASS;   /* none waits while an earlier count still runs */
  if (bus.messages) bus.lost = true;
  bus.messages = false;
  bus.waiting = 0;
  if (bus.claim_ch != NO_INLET) {
    inlet[bus.claim_ch].claim_due = true;
    if (inlet[bus.claim_ch].look == LOOK_FIRST_SENT) inlet[bus.claim_ch].look = LOOK_FIRST_DUE;
    if (inlet[bus.claim_ch].look == LOOK_SECOND_SENT) inlet[bus.claim_ch].look = LOOK_SECOND_DUE;
  }
  bus.claim_ch = NO_INLET;
}

static void back_off(uint32_t now) {
  drop_waiting();
  bus.backing_off = true;
  bus.back_off = random_wait();
  bus.back_off_since = now;
}

/* ---- addresses ------------------------------------------------------------------------------------------------------- */

static void mark_taken(uint8_t sa) {
  uint8_t n = (uint8_t)(sa - FIRST_SA);
  if (sa < FIRST_SA || n >= SA_COUNT) return;
  bus.taken[n >> 3] |= (uint8_t)(1U << (n & 7U));
}

static bool is_free(uint8_t sa) {
  uint8_t n = (uint8_t)(sa - FIRST_SA), ch;
  if ((bus.taken[n >> 3] & (uint8_t)(1U << (n & 7U))) != 0U) return false;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].state != J1939_NO_ADDRESS && inlet[ch].sa == sa) return false;
  }
  return true;
}

static void say_no_address(inlet_t *p, uint32_t now) {
  p->claim_due = true;
  p->since = now;
  p->wait = random_wait();
}

/* claim the first free address from `sa` on, going round at the end of the range */
static void claim_from(inlet_t *p, uint8_t sa, uint32_t now) {
  uint8_t n;
  if (p->look != LOOK_NONE) p->look = LOOK_FIRST_DUE;
  p->state = J1939_NO_ADDRESS;
  for (n = 0; n < SA_COUNT; n++) {
    if (is_free(sa)) {
      p->sa = sa;
      p->state = J1939_CLAIMING;
      p->claim_due = true;
      return;
    }
    sa = (sa >= FIRST_SA + SA_COUNT - 1U) ? (uint8_t)FIRST_SA : (uint8_t)(sa + 1U);
  }
  say_no_address(p, now);
}

static uint8_t preferred_sa(uint8_t ch) { return (ch == 0U) ? (uint8_t)J1939_PREFERRED_SA_A : (uint8_t)J1939_PREFERRED_SA_B; }

/* Our claim again, so that another unit with our NAME or address knows of us; but not while the last one is too young: two units would answer each other
   without end. */
static void claim_again(inlet_t *p, uint32_t now) {
  if (p->state != J1939_NO_ADDRESS && passed(now, p->claimed_at, CLAIM_AGAIN)) p->claim_due = true;
}

/* Another unit has our NAME, and it has to know as well: the claim that shows it to us is answered at once, every later one if our last claim is not too young.
   When it is, that unit hears our limit of 0 A from its own address before it may send, and claims once more. */
static void duplicate_found(inlet_t *p, uint32_t now) {
  p->look = LOOK_NONE;
  if (p->duplicate) {
    claim_again(p, now);
  } else {
    p->duplicate = true;
    if (p->state != J1939_NO_ADDRESS) p->claim_due = true;
  }
}

static void claim_received(uint8_t source, const uint8_t *name, uint32_t now) {
  uint8_t ch;
  bool ours = false;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (j1939_name_compare(name, inlet[ch].name) == 0) duplicate_found(&inlet[ch], now);   /* whatever address the other one claims */
  }
  for (ch = 0; ch < J1939_INLETS && !ours; ch++) {
    inlet_t *p = &inlet[ch];
    int8_t order;
    if (p->state == J1939_NO_ADDRESS || p->sa != source) continue;
    ours = true;
    order = j1939_name_compare(name, p->name);
    if (order < 0) {
      drop_waiting();             /* nothing may go out from the old address any more */
      mark_taken(source);
      claim_from(p, source, now);
    } else if (order > 0) {
      if (p->state == J1939_HOLDING) p->state = J1939_CLAIMING;   /* the 250 ms begin again */
      p->claim_due = true;
    }                             /* equal: see above; nobody loses */
  }
  if (!ours) mark_taken(source);
}

/* ---- starting and stopping ------------------------------------------------------------------------------------------- */

static bool supply_permitted(void) {
  uint8_t ch;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].supply) return true;
  }
  return false;
}

static void begin(bool by_frame, uint32_t now) {
  uint8_t ch, i;
  bool retry = false;
  bus.limit_from = now;
  bus.repeat_claims = (bool)!by_frame;   /* the claims below are already the answer to that frame */
  bus.sending = true;
  bus.alone = (bool)!by_frame;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].state == J1939_NO_ADDRESS && !by_frame) retry = true;
  }
  if (retry) {                           /* the units that had taken every address may be gone */
    for (i = 0; i < SA_COUNT / 8U; i++) bus.taken[i] = 0;
  }
  for (ch = 0; ch < J1939_INLETS; ch++) claim_from(&inlet[ch], preferred_sa(ch), now);   /* the addresses lost before are still marked: it finds the last one again */
}

static void start(bool by_frame, uint32_t now) {
  uint8_t ch;
  if (!bus.open) return;
  if (bus.sending) {
    bus.limit_from = now;
    bus.repeat_claims = (bool)!by_frame;
    return;
  }
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].duplicate) inlet[ch].look = LOOK_FIRST_DUE;       /* after a quiet time the other unit may be gone */
  }
  begin(by_frame, now);
}

static void stop(void) {
  uint8_t ch, i;
  drop_waiting();
  bus.sending = false;
  bus.alone = false;
  bus.backing_off = false;
  for (i = 0; i < REFUSAL_PLACES; i++) refusal[i].due = false;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    inlet[ch].claim_due = false;
    for (i = 0; i < REQUEST_PLACES; i++) {
      if (inlet[ch].request[i].state == J1939_REQUEST_WAITING) inlet[ch].request[i].state = J1939_REQUEST_NO_ANSWER;
    }
  }
}

/* ---- received frames ------------------------------------------------------------------------------------------------- */

/* any frame shows that another unit's software runs */
static void heard(uint32_t now) {
  uint8_t ch;
  if (!bus.sending) {
    start(true, now);
    return;
  }
  bus.alone = false;
  bus.limit_from = now;
  if (!bus.repeat_claims) return;
  bus.repeat_claims = false;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].state != J1939_NO_ADDRESS) inlet[ch].claim_due = true;
  }
}

static bool is_for(const inlet_t *p, uint8_t dest) {
  return (bool)(dest == J1939_TO_ALL || (dest == p->sa && (p->state == J1939_HOLDING || p->state == J1939_CLAIMED)));
}

static void refuse(uint8_t ch, uint32_t pgn, uint8_t to, bool session, uint32_t now) {
  uint8_t i;
  for (i = 0; i < REFUSAL_PLACES; i++) {
    refusal_t *r = &refusal[i];
    if (r->due) continue;
    r->pgn = pgn;
    r->since = now;
    r->ch = ch;
    r->to = to;
    r->session = session;
    r->due = true;
    return;
  }                               /* no place: the other unit gets no answer and tries again */
}

static void request_received(uint8_t ch, uint32_t pgn, uint8_t requester, uint8_t dest, uint32_t now) {
  inlet_t *p = &inlet[ch];
  if (pgn == PGN_ADDRESS_CLAIM) {
    if (p->state != J1939_NO_ADDRESS) p->claim_due = true;
    else if (!p->claim_due) say_no_address(p, now);
  } else if (p->state == J1939_CLAIMED) {
    if (!j1939_tx_requested(ch, pgn, requester) && dest != J1939_TO_ALL) refuse(ch, pgn, requester, false, now);
  }
}

/* our own request to one unit has been refused */
static void refusal_received(inlet_t *p, uint8_t source, const uint8_t *data, uint8_t len) {
  uint32_t pgn = j1939_get24(data, len, 6);
  uint8_t i;
  if (len < 8U || data[0] != REFUSED || data[4] != p->sa) return;
  for (i = 0; i < REQUEST_PLACES; i++) {
    request_t *r = &p->request[i];
    if (r->state == J1939_REQUEST_WAITING && r->pgn == pgn && r->dest == source) r->state = J1939_REQUEST_REFUSED;
  }
}

/* A message for inlet `ch`, in one frame or the beginning of a long one. It answers the inlet's request for it, but for a VIN that cannot be used: false. */
static bool message_received(uint8_t ch, const j1939_id_t *id, const uint8_t *data, uint8_t len) {
  uint8_t i;
  bool vin = (bool)(id->pgn == J1939_PGN_VIN);
  if (vin && !j1939_vin_received(ch, data, len)) return false;
  for (i = 0; i < REQUEST_PLACES; i++) {
    request_t *r = &inlet[ch].request[i];
    if (r->state == J1939_REQUEST_WAITING && r->pgn == id->pgn && (r->dest == J1939_TO_ALL || r->dest == id->source)) r->state = J1939_REQUEST_ANSWERED;
  }
  if (!vin) j1939_rx_frame(ch, id->pgn, id->source, id->dest, data, (len > 8U) ? 8U : len);
  return true;
}

static bool requested(uint32_t pgn, uint8_t source) {
  uint8_t ch, i;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    for (i = 0; i < REQUEST_PLACES; i++) {
      const request_t *r = &inlet[ch].request[i];
      if (r->state == J1939_REQUEST_WAITING && r->pgn == pgn && (r->dest == J1939_TO_ALL || r->dest == source)) return true;
    }
  }
  return false;
}

/* a frame of a long message to all; it belongs to the unit, not to one inlet */
static void broadcast_received(const j1939_id_t *id, const uint8_t *data, uint32_t now) {
  j1939_id_t message;
  uint8_t ch, len;
  bool open, usable = false;
  if (id->pgn == PGN_TRANSPORT_CONTROL) {
    j1939_transport_control(id->source, data, requested(j1939_get24(data, 8, 6), id->source), now);
    return;
  }
  data = j1939_transport_packet(id->source, data, now, &message.pgn, &len);
  if (data == 0) return;
  message.source = id->source;
  message.dest = J1939_TO_ALL;
  message.priority = id->priority;
  open = requested(message.pgn, message.source);
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (message_received(ch, &message, data, len)) usable = true;
  }
  if (open) j1939_transport_judge(message.source, usable);
}

static void frame_received(const hal_can_frame_t *f, uint32_t now) {
  j1939_id_t id;
  uint8_t ch, len = (f->dlc > 8U) ? 8U : f->dlc;
  if (!bus.open || !f->extended) return;
  j1939_id_parse(f->id, &id);
  heard(now);
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (id.source != inlet[ch].sa || id.pgn == PGN_ADDRESS_CLAIM || inlet[ch].state == J1939_NO_ADDRESS) continue;
    /* another unit sends from our address: it may have our NAME too, or not know our claim */
    inlet[ch].look = LOOK_NONE;
    if (!inlet[ch].duplicate) claim_again(&inlet[ch], now);
  }
  if (id.pgn == PGN_ADDRESS_CLAIM) {
    if (id.dest == J1939_TO_ALL && len == J1939_NAME_BYTES) claim_received(id.source, f->data, now);
    return;
  }
  if (id.pgn == PGN_TRANSPORT_CONTROL || id.pgn == PGN_TRANSPORT_DATA) {
    if (len < 8U) return;
    if (id.dest == J1939_TO_ALL) {
      broadcast_received(&id, f->data, now);
      return;
    }
  }
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (!is_for(&inlet[ch], id.dest)) continue;
    switch (id.pgn) {
      case PGN_REQUEST:
        if (len >= 3U) request_received(ch, j1939_get24(f->data, len, 1), id.source, id.dest, now);
        break;
      case PGN_ACKNOWLEDGMENT:
        refusal_received(&inlet[ch], id.source, f->data, len);
        break;
      case PGN_TRANSPORT_CONTROL:
        if (f->data[0] == SESSION_WANTED) refuse(ch, j1939_get24(f->data, len, 6), id.source, true, now);
        break;
      case PGN_TRANSPORT_DATA:
        break;                    /* of a session that we have refused */
      default:
        (void)message_received(ch, &id, f->data, len);
        break;
    }
  }
}

/* ---- what the controller reports --------------------------------------------------------------------------------------- */

static void note_acknowledged(const hal_can_status_t *st, uint32_t now) {
  uint16_t sent = (uint16_t)(st->tx - bus.tx_seen);
  bus.tx_seen = st->tx;
  if (sent == 0U || !bus.sending) return;
  if (bus.alone || supply_permitted()) bus.limit_from = now;
  bus.alone = false;
  bus.waiting = (sent >= bus.waiting) ? 0U : (uint8_t)(bus.waiting - sent);
  if (bus.waiting == 0U) bus.messages = false;
  if (bus.waiting == 0U && bus.claim_ch != NO_INLET) {
    inlet_t *p = &inlet[bus.claim_ch];
    bus.claim_ch = NO_INLET;
    if (p->look == LOOK_FIRST_SENT || p->look == LOOK_SECOND_SENT) {
      p->look++;
      p->look_since = now;
    }
    if (p->state == J1939_CLAIMING) {
      p->state = J1939_HOLDING;
      p->since = now;
    }
  }
}

/* After bus-off every address is claimed anew: a claim against it may have gone unheard. Two units that claim one address at the same instant also
   end here, because they destroy each other's frame; the random wait separates them. */
static void note_bus_off(const hal_can_status_t *st, uint32_t now) {
  uint8_t ch;
  if (st->bus_off == bus.bus_off_seen) return;
  bus.bus_off_seen = st->bus_off;
  if (!bus.sending) return;
  back_off(now);
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].state == J1939_NO_ADDRESS) continue;
    inlet[ch].state = J1939_CLAIMING;
    inlet[ch].claim_due = true;
    if (inlet[ch].look == LOOK_FIRST_WAIT) inlet[ch].look = LOOK_FIRST_DUE;     /* the wait begins anew with this claim */
    if (inlet[ch].look == LOOK_SECOND_WAIT) inlet[ch].look = LOOK_SECOND_DUE;
  }
}

/* ---- timers and sending ---------------------------------------------------------------------------------------------- */

/* Nobody has acknowledged us: then hearing nothing of the other unit proves nothing, and a wait begins anew. Frames taken back for a limit that drops are no
   reason: with two inlets that can happen many times in a second on a bus that works. */
static void look_waits_anew(uint32_t now) {
  uint8_t ch;
  for (ch = 0; ch < J1939_INLETS; ch++) inlet[ch].look_since = now;
}

static void run_looks(uint32_t now) {
  uint8_t ch;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    inlet_t *p = &inlet[ch];
    if (p->look == LOOK_FIRST_WAIT && passed(now, p->look_since, LOOK_AGAIN)) {
      p->look = LOOK_SECOND_DUE;
      if (p->state == J1939_NO_ADDRESS) say_no_address(p, now);
      else p->claim_due = true;
    } else if (p->look == LOOK_SECOND_WAIT && passed(now, p->look_since, LOOK_END)) {
      p->look = LOOK_NONE;
      p->duplicate = false;
    }
  }
}

static void run_timers(uint32_t now) {
  uint8_t ch;
  bool supply = supply_permitted();
  if (!(supply && bus.alone) && passed(now, bus.limit_from, bus.alone ? J1939_WAKE_TIME : J1939_QUIET_TIME)) {
    stop();
    if (!supply) return;
    begin(false, now);            /* the bus is gone: alone again, for as long as the supply is permitted */
  }
  if (bus.claim_ch != NO_INLET && passed(now, bus.claim_since, CLAIM_OFFER)) {
    back_off(now);
    look_waits_anew(now);
  }
  if (bus.messages && passed(now, bus.messages_since, MESSAGE_WAIT)) {
    drop_waiting();
    look_waits_anew(now);
  }
  run_looks(now);
  if (bus.backing_off && passed(now, bus.back_off_since, (uint32_t)bus.back_off + 1U)) bus.backing_off = false;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (inlet[ch].state == J1939_HOLDING && passed(now, inlet[ch].since, CLAIM_HOLD)) inlet[ch].state = J1939_CLAIMED;
  }
}

static void send_claim(uint32_t now) {
  uint8_t ch;
  if (bus.claim_ch != NO_INLET || bus.backing_off) return;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    inlet_t *p = &inlet[ch];
    if (!p->claim_due || (p->state == J1939_NO_ADDRESS && !passed(now, p->since, p->wait))) continue;
    if (!hand_over(j1939_id_build(NET_PRIORITY, PGN_ADDRESS_CLAIM, J1939_TO_ALL, j1939_net_address(ch)), p->name, J1939_NAME_BYTES)) return;
    p->claim_due = false;
    p->claimed_at = now;
    if (p->look == LOOK_FIRST_DUE || p->look == LOOK_SECOND_DUE) p->look++;
    bus.claim_ch = ch;
    bus.claim_since = now;
    return;
  }
}

static bool send_refusal(const refusal_t *r) {
  uint8_t data[8] = { REFUSED, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0 };
  j1939_put24(data, 6, r->pgn);
  if (r->session) {
    data[0] = SESSION_ABORTED;
    data[1] = NO_RESOURCES;
    return j1939_net_send(r->ch, TRANSPORT_PRIORITY, PGN_TRANSPORT_CONTROL, r->to, data);
  }
  data[4] = r->to;
  return j1939_net_send(r->ch, NET_PRIORITY, PGN_ACKNOWLEDGMENT, J1939_TO_ALL, data);
}

static void send_refusals(uint32_t now) {
  uint8_t i;
  for (i = 0; i < REFUSAL_PLACES; i++) {
    if (refusal[i].due && (passed(now, refusal[i].since, ANSWER_TIME) || send_refusal(&refusal[i]))) refusal[i].due = false;
  }
}

static void send_requests(uint8_t ch, uint32_t now) {
  inlet_t *p = &inlet[ch];
  uint8_t i, data[3];
  for (i = 0; i < REQUEST_PLACES; i++) {
    request_t *r = &p->request[i];
    if (r->state != J1939_REQUEST_WAITING || (r->tries > 0U && !passed(now, r->since, REQUEST_PERIOD))) continue;
    if (j1939_transport_follows(r->pgn)) continue;             /* the answer is coming in; a new request could make its sender begin again */
    if (r->tries >= REQUEST_TRIES || p->state == J1939_NO_ADDRESS) {
      r->state = J1939_REQUEST_NO_ANSWER;
    } else if (p->state == J1939_CLAIMED) {
      j1939_put24(data, 1, r->pgn);
      if (!hand_over_message(j1939_id_build(NET_PRIORITY, PGN_REQUEST, r->dest, p->sa), data, 3)) return;
      r->tries++;
      r->since = now;
    }
  }
}

/* ---- interface ------------------------------------------------------------------------------------------------------- */

bool j1939_net_init(uint32_t identity, bool product_reads, uint32_t now) {
  hal_can_status_t st;
  uint8_t ch, i;
  bus.sending = false;
  bus.alone = false;
  bus.waiting = 0;
  bus.messages = false;
  bus.room = false;
  bus.settle = SETTLED;
  bus.before_step = false;
  bus.pass_at = now;
  bus.lost = false;
  bus.claim_ch = NO_INLET;
  bus.backing_off = false;
  for (i = 0; i < SA_COUNT / 8U; i++) bus.taken[i] = 0;
  for (i = 0; i < REFUSAL_PLACES; i++) refusal[i].due = false;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    j1939_name_build(inlet[ch].name, J1939_MANUFACTURER_CODE, identity, ch);
    inlet[ch].state = J1939_NO_ADDRESS;
    inlet[ch].sa = J1939_NO_SA;
    inlet[ch].claim_due = false;
    inlet[ch].connector = false;
    inlet[ch].supply = false;
    inlet[ch].duplicate = false;
    inlet[ch].look = LOOK_NONE;
    inlet[ch].claimed_at = now;
    for (i = 0; i < REQUEST_PLACES; i++) inlet[ch].request[i].state = J1939_REQUEST_NONE;
  }
  seed_random();
  j1939_transport_init();
  bus.product_reads = product_reads;
  bus.open = (bool)(product_reads || hal_can_open(CAN, J1939_BIT_RATE, filters, HAL_CAN_FILTERS));
  hal_can_status_get(CAN, &st);
  bus.tx_seen = st.tx;
  bus.bus_off_seen = st.bus_off;
  start(false, now);
  return bus.open;
}

void j1939_net_frame(const hal_can_frame_t *f, uint32_t now) {
  bus.before_step = true;
  frame_received(f, now);
  bus.before_step = false;
}

/* at the beginning of a pass */
static void settle(uint32_t now) {
  switch (bus.settle) {
    case SETTLE_PASS_AFTER:
      bus.settle = SETTLE_NEXT_PASS;
      break;
    case SETTLE_NEXT_PASS:
      bus.settle = SETTLING;
      bus.settle_since = now;
      break;
    case SETTLING:
      if (passed(now, bus.settle_since, SETTLE_TIME)) bus.settle = SETTLED;
      break;
    default:
      break;
  }
}

void j1939_net_step(uint32_t now) {
  hal_can_status_t st;
  hal_can_frame_t f;
  uint8_t ch, n;
  if (!bus.open) return;
  bus.pass_at = now;
  hal_can_status_get(CAN, &st);
  note_acknowledged(&st, now);           /* before the next line: what has ended since the frames were taken back shows only that somebody is there */
  settle(now);
  note_bus_off(&st, now);
  j1939_transport_tick(now);
  for (n = 0; n < FRAMES_PER_PASS && !bus.product_reads && hal_can_receive(CAN, &f); n++) frame_received(&f, now);
  if (bus.sending) run_timers(now);
  if (bus.sending) {                     /* also while the controller is bus-off: what it is given then waits for the recovery */
    bus.room = (bool)(bus.waiting == 0U && bus.settle == SETTLED);
    send_claim(now);
    if (!bus.alone) {
      send_refusals(now);
      for (ch = 0; ch < J1939_INLETS; ch++) send_requests(ch, now);
    }
  }
  for (ch = 0; ch < J1939_INLETS; ch++) j1939_rx_tick(ch, now);
}

void j1939_net_connector(uint8_t ch, bool present, uint32_t now) {
  inlet_t *p;
  bool plug_in;
  if (ch >= J1939_INLETS) return;
  p = &inlet[ch];
  plug_in = (bool)(present && !p->connector);
  p->connector = present;
  if (!plug_in) return;
  start(false, now);
  if (!p->duplicate) return;
  p->look = LOOK_FIRST_DUE;              /* look for the other unit, whether sending has just started or goes on */
  if (p->state == J1939_NO_ADDRESS) say_no_address(p, now);
  else p->claim_due = true;
}

void j1939_net_supply(uint8_t ch, bool permitted, uint32_t now) {
  bool before;
  if (ch >= J1939_INLETS) return;
  before = inlet[ch].supply;
  inlet[ch].supply = permitted;
  if (permitted && !before) start(false, now);
  if (before && !supply_permitted()) bus.limit_from = now;     /* a limit of 0 A has to go out for a while yet */
}

void j1939_net_start(uint32_t now) { start(false, now); }

bool j1939_net_send(uint8_t ch, uint8_t priority, uint32_t pgn, uint8_t dest, const uint8_t data[8]) {
  if (!j1939_net_ready(ch)) return false;
  return hand_over_message(j1939_id_build(priority, pgn, dest, inlet[ch].sa), data, 8);
}

bool j1939_net_request(uint8_t ch, uint32_t pgn, uint8_t dest) {
  uint8_t i;
  request_t *place = 0;
  if (ch >= J1939_INLETS || !bus.sending) return false;
  for (i = 0; i < REQUEST_PLACES; i++) {
    request_t *r = &inlet[ch].request[i];
    if (r->state != J1939_REQUEST_NONE && r->pgn == pgn) {     /* the same request again: its own place, or no second one while it waits */
      if (r->state == J1939_REQUEST_WAITING) return false;
      place = r;
      break;
    }
    if (r->state != J1939_REQUEST_WAITING && place == 0) place = r;
  }
  if (place == 0) return false;
  place->pgn = pgn;
  place->dest = dest;
  place->tries = 0;
  place->state = J1939_REQUEST_WAITING;
  return true;
}

j1939_request_state_t j1939_net_request_state(uint8_t ch, uint32_t pgn) {
  uint8_t i;
  if (ch >= J1939_INLETS) return J1939_REQUEST_NONE;
  for (i = 0; i < REQUEST_PLACES; i++) {
    const request_t *r = &inlet[ch].request[i];
    if (r->state != J1939_REQUEST_NONE && r->pgn == pgn) return (j1939_request_state_t)r->state;
  }
  return J1939_REQUEST_NONE;
}

bool j1939_net_request_time(uint8_t ch, uint32_t pgn, uint32_t *when) {
  uint8_t i;
  if (ch >= J1939_INLETS) return false;
  for (i = 0; i < REQUEST_PLACES; i++) {
    const request_t *r = &inlet[ch].request[i];
    if (r->state == J1939_REQUEST_NONE || r->pgn != pgn || r->tries == 0U) continue;
    *when = r->since;
    return true;
  }
  return false;
}

void j1939_net_request_end(uint8_t ch, uint32_t pgn) {
  uint8_t i;
  if (ch >= J1939_INLETS) return;
  for (i = 0; i < REQUEST_PLACES; i++) {
    if (inlet[ch].request[i].pgn == pgn) inlet[ch].request[i].state = J1939_REQUEST_NONE;
  }
}

void j1939_net_take_back(void) {
  if (!bus.messages) return;
  drop_waiting();
}

bool j1939_net_lost(void) {
  bool lost = bus.lost;
  bus.lost = false;
  return lost;
}

bool j1939_net_sending(void) { return bus.sending; }

bool j1939_net_duplicate(uint8_t ch) { return (bool)(ch < J1939_INLETS && inlet[ch].duplicate); }

bool j1939_net_ready(uint8_t ch) { return (bool)(ch < J1939_INLETS && bus.sending && !bus.alone && inlet[ch].state == J1939_CLAIMED); }

bool j1939_net_alone(void) { return bus.alone; }

j1939_address_state_t j1939_net_address_state(uint8_t ch) { return (ch < J1939_INLETS) ? (j1939_address_state_t)inlet[ch].state : J1939_NO_ADDRESS; }

uint8_t j1939_net_address(uint8_t ch) { return (ch < J1939_INLETS && inlet[ch].state != J1939_NO_ADDRESS) ? inlet[ch].sa : (uint8_t)J1939_NO_SA; }
