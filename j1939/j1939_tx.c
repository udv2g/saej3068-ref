/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See j1939_tx.h. SPN numbers are those of SAE J1939DA. Bits and bytes that a message does not use are ones. */
#include "config.h"
#include "j1939_codec.h"
#include "j1939_net.h"
#include "j1939_tx.h"
#include "lincp_vehicle.h"

#define MESSAGE_PRIORITY 6U
#define PILOT_GAP 1000U           /* ms; a station keeps the connection for up to 1 s of 0 V, so less than that is no unplugging */
#define CONTACTS 4U

/* the messages; the limits come first, the others take turns */
enum { LIMITS, INLET, CONNECTED, VOLTAGE, ENERGY, ENERGY_REPLY, MESSAGES };
#define BIT(message) ((uint8_t)(1U << (message)))
#define PERIODIC ((uint8_t)(BIT(LIMITS) | BIT(INLET) | BIT(CONNECTED) | BIT(ENERGY)))

#define LIMITS_PERIOD 100U        /* ms */
#if J1939_CLAIM_AGAIN + 20U > LIMITS_PERIOD
#error "J1939_CLAIM_AGAIN has to be 20 ms or more below the time between two limits: see j1939_net.h"
#endif

typedef struct { uint32_t pgn; uint16_t period, gap; } rate_t;    /* ms; period 0: only when due. gap: the shortest time between two */
static const rate_t rates[MESSAGES] = {
  { 64213UL, LIMITS_PERIOD, 10U },
  { 64214UL, 1000U, 0U },
  { 65238UL, 1000U, 0U },
  { 64196UL, 0U, 0U },
  { 32768UL, 1000U, 100U },
  { 32768UL, 0U, 0U }             /* the energy source again, to a unit that has asked for it */
};

typedef struct {
  lincp_ev_status_t status;       /* of this pass */
  uint8_t  limit_sent[CONTACTS];
  uint8_t  energy_sent;
  uint8_t  reply_to;              /* the unit that wants the energy source */
  uint8_t  due;                   /* one BIT() per message that must not wait for its period */
  bool     there;                 /* a connector */
  uint16_t seen;                  /* ms; the last pass with one, in use only while `there` */
  bool     ready;                 /* messages could be sent in the last pass */
  uint32_t last[MESSAGES];        /* when each was handed over */
} inlet_t;

static inlet_t inlet[J1939_INLETS];
static uint8_t first_limit;       /* the inlet whose limits come first */
static uint8_t turn;              /* the message, of all inlets, that comes first among the others */
#define TURNS ((uint8_t)((MESSAGES - 1U) * J1939_INLETS))

/* ---- contents -------------------------------------------------------------------------------------------------------- */

/* the current the vehicle may draw on a contact: 0 A in every case of doubt */
static uint8_t limit_of(const lincp_ev_status_t *s, uint8_t contact) {
  return (s->supply_permitted && s->limit_a[contact] <= 250U) ? s->limit_a[contact] : 0U;
}

/* byte 3 of the energy source message: 7890 (bits 1 to 4) no source or source 1, 10148 (5, 6) not available, 13154 (7, 8) AC or none */
static uint8_t energy_of(const lincp_ev_status_t *s) { return s->supply_present ? 0x33U : 0xF0U; }

/* byte 1 of the inlet status: 12861 latch (bits 1, 2), 12862 override (3, 4), 12863 lock (5 to 7) */
static uint8_t inlet_of(const lincp_ev_status_t *s) {
  uint8_t latch = (s->inlet_latch <= 3U) ? s->inlet_latch : 3U;
  uint8_t override = (s->inlet_override <= 3U) ? s->inlet_override : 3U;
  uint8_t lock = (s->inlet_lock <= 7U) ? s->inlet_lock : 7U;
  return (uint8_t)(0x80U + 16U * lock + 4U * override + latch);
}

static void contents(uint8_t message, const lincp_ev_status_t *s, uint8_t data[8]) {
  uint8_t i;
  for (i = 0; i < 8U; i++) data[i] = 0xFFU;
  switch (message) {
    case LIMITS:
      for (i = 0; i < CONTACTS; i++) j1939_put16(data, (uint8_t)(2U * i + 1U), j1939_limit_from_amps(limit_of(s, i)));
      break;
    case INLET:
      data[0] = inlet_of(s);
      data[1] = 0xFCU;            /* 21086 (bits 1, 2): the lock takes no command over CAN */
      break;
    case CONNECTED:               /* 7551 (bits 7, 8); LINCP_CONNECTOR_x has the same codes */
      data[0] = (s->connector <= 3U) ? (uint8_t)(64U * s->connector + 0x3FU) : 0xFFU;
      break;
    case VOLTAGE:
      j1939_put16(data, 1, j1939_voltage_from_lin(s->nom_volt_ln));
      j1939_put16(data, 3, j1939_voltage_from_lin(s->nom_volt_ll));
      data[4] = j1939_frequency_from_lin(s->frequency);
      break;
    default:
      data[2] = energy_of(s);
      break;
  }
}

/* ---- what is due ----------------------------------------------------------------------------------------------------- */

static bool changed(const inlet_t *p, uint8_t message) {
  uint8_t i;
  if (message == ENERGY) return (bool)(energy_of(&p->status) != p->energy_sent);
  for (i = 0; message == LIMITS && i < CONTACTS; i++) {
    if (limit_of(&p->status, i) != p->limit_sent[i]) return true;
  }
  return false;
}

static bool limit_dropped(const inlet_t *p) {
  uint8_t i;
  for (i = 0; i < CONTACTS; i++) {
    if (limit_of(&p->status, i) < p->limit_sent[i]) return true;
  }
  return false;
}

static bool is_due(const inlet_t *p, uint8_t message, uint32_t now) {
  uint32_t since = (uint32_t)(now - p->last[message]);
  if (!p->ready) return false;
#if !J1939_SEND_ENERGY_SOURCE
  if (message >= ENERGY) return false;
#endif
  if (rates[message].period != 0U && since >= rates[message].period) return true;
  return (bool)(((p->due & BIT(message)) != 0U || changed(p, message)) && since >= rates[message].gap);
}

/* hand a message over if it is due; false: it is due, and there is no room */
static bool send_if_due(uint8_t ch, uint8_t message, uint32_t now) {
  inlet_t *p = &inlet[ch];
  uint8_t data[8], i;
  if (!is_due(p, message, now)) return true;
  contents(message, &p->status, data);
  if (!j1939_net_send(ch, MESSAGE_PRIORITY, rates[message].pgn, (message == ENERGY_REPLY) ? p->reply_to : J1939_CONTROLLER_SA, data)) return false;
  p->due &= (uint8_t)~BIT(message);
  p->last[message] = now;
  if (message == ENERGY) p->energy_sent = data[2];
  for (i = 0; message == LIMITS && i < CONTACTS; i++) p->limit_sent[i] = limit_of(&p->status, i);
  return true;
}

/* ---- interface ------------------------------------------------------------------------------------------------------- */

void j1939_tx_init(uint32_t now) {
  uint8_t ch, i;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    inlet[ch].due = 0;
    inlet[ch].there = false;
    inlet[ch].seen = 0;
    inlet[ch].ready = false;
    inlet[ch].energy_sent = 0;
    for (i = 0; i < CONTACTS; i++) inlet[ch].limit_sent[i] = 0;
    for (i = 0; i < MESSAGES; i++) inlet[ch].last[i] = now;
  }
  first_limit = 0;
  turn = 0;
}

/* Whether a connector is there, for the detection of a plug-in. "Unknown" (a build without proximity checking) and "error" both mean that there is no pilot
   and that proximity does not tell: a voltage in an error range says nothing about a connector (J3068 Table 11, note 1). They start nothing, and count as
   "not there" once they have lasted for PILOT_GAP, so a pilot that drops out for less is no plug-in. Message 65238 sends them as they are. */
static void note_connector(inlet_t *p, uint32_t now) {
  if (p->status.connector == LINCP_CONNECTOR_IN) {
    p->there = true;
    p->seen = (uint16_t)now;
  } else if (p->status.connector == LINCP_CONNECTOR_NONE || (uint16_t)((uint16_t)now - p->seen) > PILOT_GAP) {
    p->there = false;              /* and it stays so until a connector is seen: what 16 bits hold later does not matter */
  }
}

void j1939_tx_status(uint32_t now) {
  uint8_t ch;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    const lincp_ev_status_t *s = &inlet[ch].status;
    lincp_ev_status_get(ch, &inlet[ch].status);
    note_connector(&inlet[ch], now);
    j1939_net_connector(ch, inlet[ch].there, now);
    j1939_net_supply(ch, s->supply_permitted, now);
  }
}

void j1939_tx_step(uint32_t now) {
  uint8_t ch, n;
  bool lost = j1939_net_lost();
  for (ch = 0; ch < J1939_INLETS; ch++) {
    inlet_t *p = &inlet[ch];
    bool ready = j1939_net_ready(ch);
    if (j1939_net_duplicate(ch)) p->status.supply_permitted = false;                /* 0 A: a charger could take the limit for that of the other unit's station */
    if (!ready) p->due = 0;
    else if (lost || !p->ready) p->due |= PERIODIC;
    p->ready = ready;
    if (ready && limit_dropped(p) && is_due(p, LIMITS, now)) j1939_net_take_back();   /* a higher limit may be among what still waits */
  }
  for (n = 0; n < J1939_INLETS; n++) {
    if (!send_if_due(first_limit, LIMITS, now)) return;                 /* it is first again in the next pass */
    first_limit = (uint8_t)((first_limit + 1U) % J1939_INLETS);
  }
  for (n = 0; n < TURNS; n++) {
    if (!send_if_due((uint8_t)(turn % J1939_INLETS), (uint8_t)(LIMITS + 1U + turn / J1939_INLETS), now)) return;
    turn = (uint8_t)((turn + 1U) % TURNS);
  }
}

bool j1939_tx_requested(uint8_t ch, uint32_t pgn, uint8_t requester) {
  inlet_t *p = &inlet[ch];
  uint8_t message;
  for (message = 0; message < ENERGY; message++) {
    if (rates[message].pgn == pgn) {
      p->due |= BIT(message);
      return true;
    }
  }
#if J1939_SEND_ENERGY_SOURCE
  if (rates[ENERGY].pgn == pgn) {
    /* back to the unit that asked; to all if a second one asks before the first has its answer, or if it has no address */
    if ((p->due & BIT(ENERGY_REPLY)) != 0U && p->reply_to != requester) requester = J1939_TO_ALL;
    p->reply_to = (requester == J1939_NO_SA) ? J1939_TO_ALL : requester;
    p->due |= BIT(ENERGY_REPLY);
    return true;
  }
#else
  (void)requester;
#endif
  return false;
}
