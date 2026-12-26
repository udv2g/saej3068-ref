/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_rx.c - what the vehicle says on its bus, for the LIN-CP layer (lincp_vehicle.h). See j1939_rx.h.
 *
 * VALUES. Each message below fills one group. The first unit that sends it is held on to until nothing has come from it for the message's time, so that two units never alternate in one field; then the
 * group is Not Available, and the next one that sends is taken. A message in which none of our fields has a value is as good as none: it neither takes nor renews that hold, and when it comes from the unit
 * that is held, the group is Not Available at once.
 *
 * CONSENT AND WISH count only with J1939_REQD_FOR_CHARGE. The controller at J1939_CONTROLLER_SA allows charging with its charging status message; silence for 2.5 s, anything but a plain "yes", or
 * a "no" of any other unit in the last 2.5 s is a refusal. The layer decides what follows from both.
 */
#include <stddef.h>
#include "config.h"
#include "j1939_codec.h"
#include "j1939_net.h"
#include "j1939_rx.h"
#include "lincp_vehicle.h"

#define PGN_CHARGING_STATUS  32768UL       /* consent SPN 10148, mode SPN 7889 */
#define PGN_CHARGER_CURRENT  64197UL
#define PGN_HEALTH           64606UL       /* on our request */
#define CONTROL_TIME         2500U         /* ms: 2.5 periods of a message of 1 s */
#define CURRENT_TIME         250U          /* and of one of 100 ms */
#define SUPPLY_STEADY        1000U         /* the state of health is asked for once a session has lasted so long: ones that come and go do not fill the bus with requests */
#define HEALTH_AGAIN         60000U        /* nobody has told it: asked for again after this time, */
#define HEALTH_ASKS          5U            /* so many times in a session */
#define NO_LIMIT             0U

#define NA8  0xFFU
#define NA16 0xFFFFU
#define NA24 0xFFFFFFUL
#define NA32 0xFFFFFFFFUL

typedef struct { uint32_t pgn; uint16_t time; uint8_t group; } message_t;   /* `time` in ms, below 32768; NO_LIMIT: kept for the session */
static const message_t MESSAGES[] = {
  { 65248UL,    5000U,    LINCP_VEHICLE_ODOMETER },
  { 61600UL,    1000U,    LINCP_VEHICLE_CAPACITY },
  { 65279UL,    30000U,   LINCP_VEHICLE_FUEL_RANGE },
  { 61584UL,    1000U,    LINCP_VEHICLE_BATTERY },
  { PGN_HEALTH, NO_LIMIT, LINCP_VEHICLE_HEALTH },
  { 64706UL,    5000U,    LINCP_VEHICLE_SOC },
  { 65269UL,    5000U,    LINCP_VEHICLE_AIR },
  { 61586UL,    1000U,    LINCP_VEHICLE_BATTERY_TEMP },
  { 61589UL,    1000U,    LINCP_VEHICLE_COARSE_TEMP },
  { 61585UL,    1000U,    LINCP_VEHICLE_CELL_VOLT },
  { 61587UL,    1000U,    LINCP_VEHICLE_BALANCING },
  { 61590UL,    1000U,    LINCP_VEHICLE_BALANCE_STATE }
};
#define MESSAGE_N ((uint8_t)(sizeof MESSAGES / sizeof MESSAGES[0]))
#define HEALTH_ROW 4U

/* RAM is cleared at the start: nobody is held, nothing has been heard. Times are the low 16 bits of the ms counter: every pass looks at them, and none is above 60 s, so 5.5 s remain before they wrap.
   A time runs from the pass in which the frame came in (`fresh`), whose j1939_rx_tick() comes after its frames: so a main loop that is slow for once does not make a new value old */
#define FRESH_CURRENT    ((uint16_t)(1U << 12))   /* `fresh`: bits 0 to 11 are the rows of MESSAGES */
#define FRESH_CONTROLLER ((uint16_t)(1U << 13))
#define FRESH_VETO       ((uint16_t)(1U << 14))
static struct {
  uint16_t fresh;
  uint8_t  source[MESSAGE_N];              /* 1 + the address of the unit held on to; 0: none */
  uint16_t last[MESSAGE_N];
  bool     current_known;
  uint16_t current_last;
  bool     supply_seen, supply_steady;     /* a session is there; and for SUPPLY_STEADY */
  uint16_t supply_since;
  bool     health_asked, health_wait;      /* the request is open; HEALTH_AGAIN runs */
  uint8_t  health_asks;                    /* in this session */
  uint16_t health_since;
#ifdef J1939_REQD_FOR_CHARGE
  bool     controller_heard, vetoed, told;
  uint8_t  consent, mode;                  /* the controller's last */
  uint16_t controller_last, veto_last;
  bool     allowed;                        /* what the layer has been told */
  uint8_t  says;
#endif
} rx[J1939_INLETS];
static uint16_t now16;                     /* of this j1939_rx_tick() */

/* in j1939_rx_tick(): has the time since the last frame of this kind run out? */
static bool over(uint8_t ch, uint16_t kind, uint16_t *since, uint16_t time) {
  if (rx[ch].fresh & kind) {
    *since = now16;
    return false;
  }
  return (bool)((uint16_t)(now16 - *since) >= time);
}

/* ---- values ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- */

static uint16_t lin16(const uint8_t *data, uint8_t len, uint8_t first) { return j1939_to_lin16(j1939_get16(data, len, first)); }

typedef struct {                           /* room for one group at a time; a member for each, so that no memory is ever read as another type */
  lincp_vehicle_odometer_t odometer;
  lincp_vehicle_capacity_t capacity;
  lincp_vehicle_fuel_range_t fuel_range;
  lincp_vehicle_battery_t battery;
  lincp_vehicle_health_t health;
  lincp_vehicle_soc_t soc;
  lincp_vehicle_air_t air;
  lincp_vehicle_battery_temp_t battery_temp;
  lincp_vehicle_coarse_temp_t coarse_temp;
  lincp_vehicle_cell_volt_t cell_volt;
  lincp_vehicle_balancing_t balancing;
  lincp_vehicle_balance_state_t balance_state;
} any_group_t;

/* the group from its message; NULL: none of its fields has a value */
static const void *group_from(uint8_t group, const uint8_t *data, uint8_t len, any_group_t *v) {
  uint8_t b;
  switch (group) {
    case LINCP_VEHICLE_ODOMETER:
      v->odometer.odometer = j1939_to_lin32(j1939_get32(data, len, 5));
      return (v->odometer.odometer != NA32) ? &v->odometer : NULL;
    case LINCP_VEHICLE_CAPACITY:
      v->capacity.discharge = j1939_to_lin24(j1939_get24(data, len, 1));
      v->capacity.charge = j1939_to_lin24(j1939_get24(data, len, 4));
      return (v->capacity.discharge != NA24 || v->capacity.charge != NA24) ? &v->capacity : NULL;
    case LINCP_VEHICLE_FUEL_RANGE:
      v->fuel_range.fuel_range = lin16(data, len, 3);
      return (v->fuel_range.fuel_range != NA16) ? &v->fuel_range : NULL;
    case LINCP_VEHICLE_BATTERY:
      v->battery.voltage = lin16(data, len, 5);
      v->battery.current = lin16(data, len, 7);
      return (v->battery.voltage != NA16 || v->battery.current != NA16) ? &v->battery : NULL;
    case LINCP_VEHICLE_HEALTH:
      v->health.health = j1939_to_lin8(j1939_get8(data, len, 1));
      return (v->health.health != NA8) ? &v->health : NULL;
    case LINCP_VEHICLE_SOC:
      v->soc.user_soc = j1939_to_lin8(j1939_get8(data, len, 5));
      return (v->soc.user_soc != NA8) ? &v->soc : NULL;
    case LINCP_VEHICLE_AIR:
      v->air.cabin = lin16(data, len, 2);
      v->air.ambient = lin16(data, len, 4);
      return (v->air.cabin != NA16 || v->air.ambient != NA16) ? &v->air : NULL;
    case LINCP_VEHICLE_BATTERY_TEMP:
      v->battery_temp.max = lin16(data, len, 1);
      v->battery_temp.min = lin16(data, len, 3);
      v->battery_temp.cell = lin16(data, len, 5);
      return (v->battery_temp.max != NA16 || v->battery_temp.min != NA16 || v->battery_temp.cell != NA16) ? &v->battery_temp : NULL;
    case LINCP_VEHICLE_COARSE_TEMP:
      v->coarse_temp.electronics = j1939_to_lin8(j1939_get8(data, len, 7));
      v->coarse_temp.battery = j1939_to_lin8(j1939_get8(data, len, 8));
      return (v->coarse_temp.electronics != NA8 || v->coarse_temp.battery != NA8) ? &v->coarse_temp : NULL;
    case LINCP_VEHICLE_CELL_VOLT:
      v->cell_volt.max = lin16(data, len, 3);
      v->cell_volt.min = lin16(data, len, 5);
      b = (uint8_t)(j1939_get8(data, len, 7) & 0x0FU);
      v->cell_volt.difference = (uint8_t)((b <= 4U || b == 14U) ? b : 15U);      /* the codes that J3068/1 6.1.49 has */
      return (v->cell_volt.max != NA16 || v->cell_volt.min != NA16 || v->cell_volt.difference != 15U) ? &v->cell_volt : NULL;
    case LINCP_VEHICLE_BALANCING:
      v->balancing.cells = lin16(data, len, 5);
      return (v->balancing.cells != NA16) ? &v->balancing : NULL;
    case LINCP_VEHICLE_BALANCE_STATE:
      b = j1939_get8(data, len, 4);
      v->balance_state.balance = (uint8_t)((b >> 4) & 3U);
      v->balance_state.active = (uint8_t)(b >> 6);
      return (v->balance_state.balance != 3U || v->balance_state.active != 3U) ? &v->balance_state : NULL;
    default:
      return NULL;
  }
}

static void value_message(uint8_t ch, uint8_t row, uint8_t source, const uint8_t *data, uint8_t len) {
  any_group_t room;
  uint8_t from = (uint8_t)(source + 1U);
  const void *values = group_from(MESSAGES[row].group, data, len, &room);
  if (rx[ch].source[row] != 0U && rx[ch].source[row] != from) return;
  if (values != NULL) {
    rx[ch].source[row] = from;
    rx[ch].fresh |= (uint16_t)(1U << row);
    lincp_ev_vehicle_group_set(ch, (lincp_vehicle_group_t)MESSAGES[row].group, values);
  } else if (rx[ch].source[row] != 0U) {
    rx[ch].source[row] = 0U;
    lincp_ev_vehicle_group_clear(ch, (lincp_vehicle_group_t)MESSAGES[row].group);
  }
}

static void forget(uint8_t ch, uint8_t row) {
  if (rx[ch].source[row] == 0U) return;
  rx[ch].source[row] = 0U;
  lincp_ev_vehicle_group_clear(ch, (lincp_vehicle_group_t)MESSAGES[row].group);
}

/* ---- the charger's present current, which ends an ordinary stop early (J3068 9.7.4.1) ------------------------------------------------------------------------------------------------------ */

static void current_message(uint8_t ch, const uint8_t *data, uint8_t len) {
  uint8_t amps[4], i;
  for (i = 0; i < 4U; i++) amps[i] = j1939_current_to_lin(j1939_get16(data, len, (uint8_t)(1U + 2U * i)));
  rx[ch].current_known = true;
  rx[ch].fresh |= FRESH_CURRENT;
  (void)lincp_ev_present_current_set(ch, amps);
}

static void current_tick(uint8_t ch) {
  static const uint8_t UNKNOWN[4] = { NA8, NA8, NA8, NA8 };
  if (!rx[ch].current_known || !over(ch, FRESH_CURRENT, &rx[ch].current_last, CURRENT_TIME)) return;
  rx[ch].current_known = false;
  (void)lincp_ev_present_current_set(ch, UNKNOWN);
}

static uint8_t charger_of(uint8_t ch) {
#ifdef CH_A_ONLY
  (void)ch;
  return J1939_CHARGER_SA_A;
#else
  return ch ? J1939_CHARGER_SA_B : J1939_CHARGER_SA_A;
#endif
}

/* ---- consent and wish ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- */

#ifdef J1939_REQD_FOR_CHARGE

#define CONSENT_NO  0U
#define CONSENT_YES 1U
#if J1939_WISH_USES_MODE
#define MODE_MORE_ENERGY 2U                /* SPN 7889: increase the stored energy */
#define MODE_NOT_SAID    15U               /* a controller that uses consent alone */
#endif

static void tell_layer(uint8_t ch) {
  bool heard = rx[ch].controller_heard, yes = (bool)(heard && rx[ch].consent == CONSENT_YES), allowed = (bool)(yes && !rx[ch].vetoed);
  uint8_t says = LINCP_VEHICLE_DOES_NOT;
  if (allowed) {
#if J1939_WISH_USES_MODE
    if (rx[ch].mode == MODE_MORE_ENERGY || rx[ch].mode == MODE_NOT_SAID) says = LINCP_VEHICLE_WANTS;
#else
    says = LINCP_VEHICLE_WANTS;
#endif
  } else if (!heard && !rx[ch].vetoed) {
    says = LINCP_VEHICLE_SILENT;
  }
  if (rx[ch].told && allowed == rx[ch].allowed && says == rx[ch].says) return;
  rx[ch].told = true;
  rx[ch].allowed = allowed;
  rx[ch].says = says;
  lincp_ev_charge_consent_set(ch, allowed);
  (void)lincp_ev_set_vehicle(ch, says);
}

static void charging_status(uint8_t ch, uint8_t source, const uint8_t *data, uint8_t len) {
  uint8_t consent = (uint8_t)((j1939_get8(data, len, 3) >> 4) & 3U);
  if (source == J1939_CONTROLLER_SA) {
    rx[ch].controller_heard = true;
    rx[ch].fresh |= FRESH_CONTROLLER;
    rx[ch].consent = consent;
    rx[ch].mode = (uint8_t)(j1939_get8(data, len, 2) >> 4);
  } else if (consent == CONSENT_NO) {      /* whoever sends it: one refusal is enough */
    rx[ch].vetoed = true;
    rx[ch].fresh |= FRESH_VETO;
  } else {
    return;
  }
  tell_layer(ch);                          /* a refusal at once */
}

static void consent_tick(uint8_t ch) {
  if (rx[ch].controller_heard && over(ch, FRESH_CONTROLLER, &rx[ch].controller_last, CONTROL_TIME)) rx[ch].controller_heard = false;
  if (rx[ch].vetoed && over(ch, FRESH_VETO, &rx[ch].veto_last, CONTROL_TIME)) rx[ch].vetoed = false;
  tell_layer(ch);
}

#endif

/* ---- the state of health, once in every session -------------------------------------------------------------------------------------------------------------------------------------------- */

static void session_tick(uint8_t ch) {
  lincp_ev_status_t s;
  j1939_request_state_t state;
  uint32_t when;
  lincp_ev_status_get(ch, &s);
  if (!s.supply_present) {
    if (rx[ch].health_asked) j1939_net_request_end(ch, PGN_HEALTH);
    forget(ch, HEALTH_ROW);                /* one that came unasked, too: nobody knows how old it is at the next plug-in */
    rx[ch].supply_seen = false;
    rx[ch].supply_steady = false;
    rx[ch].health_asked = false;
    rx[ch].health_wait = false;
    rx[ch].health_asks = 0U;
    return;
  }
  if (!rx[ch].supply_seen) {
    rx[ch].supply_seen = true;
    rx[ch].supply_since = now16;
  }
  if ((uint16_t)(now16 - rx[ch].supply_since) >= SUPPLY_STEADY) rx[ch].supply_steady = true;
  if (rx[ch].health_asked) {
    state = j1939_net_request_state(ch, PGN_HEALTH);
    if (state == J1939_REQUEST_WAITING) return;
    if (j1939_net_request_time(ch, PGN_HEALTH, &when)) {                  /* one that was never sent, because nobody was on the bus, does not count */
      rx[ch].health_asks++;
      rx[ch].health_wait = true;
      rx[ch].health_since = now16;
    }
    j1939_net_request_end(ch, PGN_HEALTH);
    rx[ch].health_asked = false;
    return;
  }
  if ((uint16_t)(now16 - rx[ch].health_since) >= HEALTH_AGAIN) rx[ch].health_wait = false;
  if (rx[ch].source[HEALTH_ROW] != 0U || rx[ch].health_wait || rx[ch].health_asks >= HEALTH_ASKS) return;
  if (rx[ch].supply_steady && !lincp_ev_vin_wanted(ch)) {                  /* the VIN first: one long answer at a time is followed, and the session waits for that one */
    rx[ch].health_asked = j1939_net_request(ch, PGN_HEALTH, J1939_TO_ALL); /* false: sending is off, or there is no place yet */
  }
}

/* ---- from j1939_net.c ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- */

void j1939_rx_frame(uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len) {
  uint8_t row;
  (void)dest;
  if (source >= J1939_NO_SA) return;       /* no unit has these addresses */
  if (pgn == PGN_CHARGING_STATUS) {
#ifdef J1939_REQD_FOR_CHARGE
    charging_status(ch, source, data, len);
#endif
    return;
  }
  if (pgn == PGN_CHARGER_CURRENT) {
    if (source == charger_of(ch)) current_message(ch, data, len);
    return;
  }
  for (row = 0; row < MESSAGE_N; row++) {
    if (MESSAGES[row].pgn == pgn) { value_message(ch, row, source, data, len); return; }
  }
}

void j1939_rx_tick(uint8_t ch, uint32_t now) {
  uint8_t row;
  now16 = (uint16_t)now;
  for (row = 0; row < MESSAGE_N; row++) {
    if (rx[ch].source[row] != 0U && MESSAGES[row].time != NO_LIMIT && over(ch, (uint16_t)(1U << row), &rx[ch].last[row], MESSAGES[row].time)) forget(ch, row);
  }
  current_tick(ch);
#ifdef J1939_REQD_FOR_CHARGE
  consent_tick(ch);
#endif
  rx[ch].fresh = 0U;
  session_tick(ch);
}
