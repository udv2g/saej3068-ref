/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * Scenarios for the whole of j1939/ on the software bus: the messages sent (j1939_tx.c), the VIN (j1939_vin.c), and long random runs. Built and run by
 * tests/test_j1939_app.py; see world.h. The status and the VIN sessions that lincp_vehicle.h would give are variables here.
 */
#include <string.h>
#include "world.h"

#define CONTROLLER 0x49
#define ID_LIMITS(sa)  (0x18FAD500UL | (sa))         /* PGN 64213 */
#define ID_INLET(sa)   (0x18FAD600UL | (sa))         /* PGN 64214 */
#define ID_CONNECTED(sa) (0x18FED600UL | (sa))       /* PGN 65238 */
#define ID_VOLTAGE(sa) (0x18FAC400UL | (sa))         /* PGN 64196 */
#define ID_ENERGY(dest, sa) (0x18800000UL | ((uint32_t)(dest) << 8) | (sa))   /* PGN 32768 */
#define ID_LONG(sa)    (0x1CECFF00UL | (sa))         /* PGN 60416, to all */
#define ID_PACKET(sa)  (0x1CEBFF00UL | (sa))         /* PGN 60160 */
#define ID_VIN(sa)     (0x18FEEC00UL | (sa))         /* PGN 65260 */
#define NO_AMPS "0000000000000000"

/* ---- what lincp_vehicle.h gives ----------------------------------------------------------------------------------------- */

static lincp_ev_status_t status[UNITS][2];
static struct { bool wanted, refuses; int set, unavailable; char text[24]; uint32_t at; } vin[UNITS][2];

void test_status_get(int unit, uint8_t ch, lincp_ev_status_t *out) { *out = status[unit][ch]; }
bool test_vin_wanted(int unit, uint8_t ch) { return vin[unit][ch].wanted; }

bool test_vin_set(int unit, uint8_t ch, const char *text) {
  int i;
  CHECK(vin[unit][ch].wanted, "a VIN for a session that does not want one");
  CHECK(strlen(text) >= 8U && strlen(text) <= 17U, "8 to 17 characters: %s", text);
  for (i = 0; text[i]; i++) CHECK(text[i] > 0x20 && text[i] < 0x7F && text[i] != '*', "neither padding nor an end mark goes out: '%s'", text);
  if (vin[unit][ch].refuses) return false;
  vin[unit][ch].wanted = false;
  vin[unit][ch].set++;
  vin[unit][ch].at = ms();
  strcpy(vin[unit][ch].text, text);
  return true;
}

void test_vin_unavailable(int unit, uint8_t ch) {
  CHECK(vin[unit][ch].wanted, "a session that does not wait is told that there is no VIN");
  vin[unit][ch].wanted = false;
  vin[unit][ch].unavailable++;
  vin[unit][ch].at = ms();
}

static void supply(int unit, int ch, uint8_t amps) {
  lincp_ev_status_t *s = &status[unit][ch];
  s->supply_present = true;
  s->supply_permitted = amps > 0U;
  memset(s->limit_a, amps, 4);
}

/* nothing plugged in */
static void defaults(int unit, int ch) {
  lincp_ev_status_t *s = &status[unit][ch];
  memset(s, 0, sizeof *s);
  s->nom_volt_ln = s->nom_volt_ll = 0xFFFF;
  s->frequency = 0xFF;
  s->inlet_latch = 3;
  s->inlet_lock = 5;
  s->inlet_override = 3;
}

/* a unit with its address on a live bus, nothing plugged in */
static void begin(int unit) {
  defaults(unit, 0);
  defaults(unit, 1);
  wake(VEHICLE);
  CHECK(power(unit, 9), "the unit starts");
  run(500);
  CHECK(units[unit]->address_state(0) == J1939_CLAIMED, "it has its address");
}

/* the last frame of a kind has these bytes */
#define LAST_IS(from, sender, id, hex) CHECK(bytes_are(last(from, sender, id), hex), "%s: %s", #id, shown(last(from, sender, id)))
static int last(int from, int sender, uint32_t id) {
  int i, found = -1;
  for (i = find(from, sender, id); i >= 0; i = find(i + 1, sender, id)) found = i;
  return found;
}

static const char *shown(int entry) {
  static char text[24];
  int i;
  strcpy(text, "none");
  for (i = 0; entry >= 0 && i < can_bus_log[entry].frame.dlc; i++) snprintf(text + 2 * i, 3, "%02X", can_bus_log[entry].frame.data[i]);
  return text;
}

/* the shortest and the longest time between two frames of a kind */
static double shortest, longest;
static void gaps(int from, int sender, uint32_t id) {
  int i, before = -1;
  shortest = 1e9;
  longest = 0.0;
  for (i = find(from, sender, id); i >= 0; i = find(i + 1, sender, id)) {
    if (before >= 0) {
      double g = at_ms(i) - at_ms(before);
      if (g < shortest) shortest = g;
      if (g > longest) longest = g;
    }
    before = i;
  }
}

/* ---- the messages sent --------------------------------------------------------------------------------------------------- */

static void messages(void) {
  int from, i;
  begin(0);
  LAST_IS(0, 0, ID_LIMITS(0x82), NO_AMPS);
  LAST_IS(0, 0, ID_INLET(0x82), "DFFCFFFFFFFFFFFF");           /* no lock 5, no switch 3, no latch 3 */
  LAST_IS(0, 0, ID_MESSAGE(0x82), "3FFFFFFFFFFFFFFF");         /* nothing connected */
  LAST_IS(0, 0, ID_ENERGY(CONTROLLER, 0x82), "FFFFF0FFFFFFFFFF");
  supply(0, 0, 32);
  status[0][0].connector = LINCP_CONNECTOR_IN;
  run(1100);
  LAST_IS(0, 0, ID_LIMITS(0x82), "0002000200020002");          /* 32 A, 16 per ampere */
  LAST_IS(0, 0, ID_MESSAGE(0x82), "7FFFFFFFFFFFFFFF");
  LAST_IS(0, 0, ID_ENERGY(CONTROLLER, 0x82), "FFFF33FFFFFFFFFF");
  from = can_bus_logged;
  run(20 * S);
  CHECK(count(from, 0, ID_LIMITS(0x82)) >= 199 && count(from, 0, ID_LIMITS(0x82)) <= 201, "10 limits a second: %d in 20 s", count(from, 0, ID_LIMITS(0x82)));
  CHECK(count(from, 0, ID_INLET(0x82)) >= 19 && count(from, 0, ID_INLET(0x82)) <= 21, "inlet status once a second: %d", count(from, 0, ID_INLET(0x82)));
  CHECK(count(from, 0, ID_MESSAGE(0x82)) >= 19 && count(from, 0, ID_MESSAGE(0x82)) <= 21, "charger connected: %d", count(from, 0, ID_MESSAGE(0x82)));
  CHECK(count(from, 0, ID_ENERGY(CONTROLLER, 0x82)) >= 19 && count(from, 0, ID_ENERGY(CONTROLLER, 0x82)) <= 21, "energy source: %d", count(from, 0, ID_ENERGY(CONTROLLER, 0x82)));
  CHECK(count(0, 0, ID_VOLTAGE(0x82)) == 0, "the voltage only on request");
  for (i = from; i < can_bus_logged; i++) CHECK(can_bus_log[i].frame.dlc == 8, "eight bytes");
}

/* each value at its ends and at the first of each special range */
static void contents(void) {
  static const struct { bool permitted; uint8_t a[4]; const char *hex; } limits[] = {
    { true, { 0, 1, 250, 16 }, "00001000A00F0001" }, { true, { 251, 254, 255, 250 }, "000000000000A00F" }, { false, { 32, 250, 1, 255 }, NO_AMPS },
  };
  static const struct { uint8_t latch, override, lock; const char *hex; } inlets[] = {
    { 0, 0, 0, "80FC" }, { 1, 0, 1, "91FC" }, { 2, 1, 2, "A6FC" }, { 3, 2, 5, "DBFC" }, { 0, 3, 6, "ECFC" }, { 1, 3, 7, "FDFC" }, { 4, 9, 255, "FFFC" },
  };
  static const struct { uint8_t code; const char *hex; } connectors[] = {
    { 0, "3F" }, { 1, "7F" }, { 2, "BF" }, { 3, "FF" }, { 9, "FF" },
  };
  static const struct { uint16_t ln, ll; uint8_t f; const char *hex; } volts[] = {
    { 0, 1, 1, "0000020000FFFFFF" }, { 1200, 2080, 2, "6009401002FFFFFF" }, { 10000, 10001, 4, "204EFFFFFFFFFFFF" }, { 0xFFFF, 0x8000, 0xFF, "FFFFFFFFFFFFFFFF" },
  };
  char hex[24];
  size_t i;
  begin(0);
  for (i = 0; i < sizeof limits / sizeof limits[0]; i++) {
    status[0][0].supply_permitted = limits[i].permitted;
    memcpy(status[0][0].limit_a, limits[i].a, 4);
    run(120);
    LAST_IS(0, 0, ID_LIMITS(0x82), limits[i].hex);
  }
  for (i = 0; i < sizeof inlets / sizeof inlets[0]; i++) {
    status[0][0].inlet_latch = inlets[i].latch;
    status[0][0].inlet_override = inlets[i].override;
    status[0][0].inlet_lock = inlets[i].lock;
    run(1100);
    snprintf(hex, sizeof hex, "%sFFFFFFFFFFFF", inlets[i].hex);
    LAST_IS(0, 0, ID_INLET(0x82), hex);
  }
  for (i = 0; i < sizeof connectors / sizeof connectors[0]; i++) {
    status[0][0].connector = connectors[i].code;
    run(1100);
    snprintf(hex, sizeof hex, "%sFFFFFFFFFFFFFF", connectors[i].hex);
    LAST_IS(0, 0, ID_MESSAGE(0x82), hex);
  }
  for (i = 0; i < sizeof volts / sizeof volts[0]; i++) {
    status[0][0].nom_volt_ln = volts[i].ln;
    status[0][0].nom_volt_ll = volts[i].ll;
    status[0][0].frequency = volts[i].f;
    put(VEHICLE, ID_REQUEST(0x82, 0x27), "C4FA00");
    run(20);
    LAST_IS(0, 0, ID_VOLTAGE(0x82), volts[i].hex);
  }
}

/* a change goes out at once, but not within 10 ms of the last frame */
static void limit_changes(void) {
  int from, i;
  uint8_t amps;
  begin(0);
  supply(0, 0, 40);
  run(1050);
  for (i = 0; i < 20; i++) {                                   /* 50 ms after a frame, up and down */
    amps = (uint8_t)(i % 2 ? 40 : 20);
    from = can_bus_logged;
    supply(0, 0, amps);
    run(3);
    CHECK(count(from, 0, ID_LIMITS(0x82)) == 1 && can_bus_log[last(from, 0, ID_LIMITS(0x82))].frame.data[0] == (uint8_t)(16U * amps), "%u A within 3 ms", amps);
    run(47);
  }
  from = can_bus_logged;
  for (i = 0; i < 300; i++) {                                  /* a change every millisecond */
    supply(0, 0, (uint8_t)(1 + i % 200));
    run(1);
  }
  gaps(from, 0, ID_LIMITS(0x82));
  CHECK(shortest >= 9.4 && longest <= 12.0, "one frame every 10 ms: %.2f to %.2f", shortest, longest);
  from = can_bus_logged;
  supply(0, 0, 0);
  run(12);
  LAST_IS(from, 0, ID_LIMITS(0x82), NO_AMPS);
  from = can_bus_logged;
  run(150);
  CHECK(count(from, 0, ID_LIMITS(0x82)) <= 2, "no change, no extra frame");
  /* one contact alone */
  supply(0, 0, 16);
  run(150);
  status[0][0].limit_a[3] = 0;
  from = can_bus_logged;
  run(12);
  LAST_IS(from, 0, ID_LIMITS(0x82), "0001000100010000");
}

static void energy_changes(void) {
  int from, i;
  begin(0);
  run(1100);
  from = can_bus_logged;
  for (i = 0; i < 1000; i++) {
    status[0][0].supply_present = i % 3 == 0;
    run(1);
  }
  gaps(from, 0, ID_ENERGY(CONTROLLER, 0x82));
  CHECK(shortest >= 99.0 && longest <= 104.0, "a change every ms: one frame in 100 ms: %.1f to %.1f", shortest, longest);
  status[0][0].supply_present = false;
  run(300);
  from = can_bus_logged;
  status[0][0].supply_present = true;
  run(3);
  LAST_IS(from, 0, ID_ENERGY(CONTROLLER, 0x82), "FFFF33FFFFFFFFFF");
}

static void requests_are_answered(void) {
  static const struct { const char *asked; uint32_t id; } sent[] = {
    { "D5FA00", ID_LIMITS(0x82) }, { "D6FA00", ID_INLET(0x82) }, { "D6FE00", ID_MESSAGE(0x82) }, { "C4FA00", ID_VOLTAGE(0x82) }, { "008000", ID_ENERGY(0x27, 0x82) },
  };
  size_t i;
  int from, to_all, asked_at, answer;
  begin(0);
  supply(0, 0, 32);
  run(1050);
  for (i = 0; i < sizeof sent / sizeof sent[0]; i++) {
    for (to_all = 0; to_all < 2; to_all++) {
      from = can_bus_logged;
      put(VEHICLE, ID_REQUEST(to_all ? 255 : 0x82, 0x27), sent[i].asked);
      run(120);
      asked_at = find(from, VEHICLE, ID_REQUEST(to_all ? 255 : 0x82, 0x27));
      answer = find(asked_at, 0, sent[i].id);
      CHECK(answer >= 0 && at_ms(answer) - end_ms(asked_at) < 15.0, "%s: answered after %.1f ms", sent[i].asked, at_ms(answer) - end_ms(asked_at));
      CHECK(count(from, 0, ID_ACK(0x82)) == 0, "and not refused");
    }
  }
  CHECK(bytes_are(last(0, 0, ID_ENERGY(0x27, 0x82)), "FFFF33FFFFFFFFFF"), "the energy source for the unit that asked");
  CHECK(count(0, 0, ID_ENERGY(0x27, 0x82)) == 2, "once each time; the periodic one goes on to the controller");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "008000");
  wake(OTHER);
  put(OTHER, ID_REQUEST(0x82, 0x28), "008000");
  can_bus_run(2000);                                           /* both arrive in one pass */
  run(100);
  CHECK(count(from, 0, ID_ENERGY(255, 0x82)) == 1, "two units ask at once: the answer goes to all");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0xFE), "008000");
  run(100);
  CHECK(count(from, 0, ID_ENERGY(255, 0x82)) == 1, "a unit without an address asks: to all");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "ECFE00");
  run(100);
  CHECK(count(from, 0, ID_ACK(0x82)) == 1, "a message that the inlet does not send is refused");
  status[0][0].nom_volt_ln = 1200;                             /* fresh values */
  status[0][0].nom_volt_ll = 2080;
  status[0][0].frequency = 1;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "C4FA00");
  run(20);
  LAST_IS(from, 0, ID_VOLTAGE(0x82), "6009401000FFFFFF");
}

/* no transmit buffer for a while, and a limit that changes meanwhile */
static void full_buffers(void) {
  int from, i;
  begin(0);
  supply(0, 0, 32);
  run(1000);
  can_bus_buffers(0, 0);
  for (i = 0; i < 30; i++) { supply(0, 0, (uint8_t)(50 + i)); run(10); }
  supply(0, 0, 6);
  run(50);
  from = can_bus_logged;
  can_bus_buffers(0, 1);
  run(5);
  CHECK(bytes_are(find(from, 0, ID_LIMITS(0x82)), "6000600060006000"), "the first frame afterwards has the value of now: 6 A");
  run(1200);
  CHECK(count(from, 0, ID_INLET(0x82)) >= 1 && count(from, 0, ID_MESSAGE(0x82)) >= 1 && count(from, 0, ID_ENERGY(CONTROLLER, 0x82)) >= 1, "one buffer is enough for all messages");
}

/* The vehicle stops acknowledging while current is permitted, and the permission ends meanwhile. The frame with the old limit must not be waiting in the
   controller when the vehicle comes back. */
static void old_limits_are_taken_back(void) {
  int from, i, first;
  begin(0);
  supply(0, 0, 32);
  run(1000);
  can_bus_awake(VEHICLE, false);
  run(500);
  supply(0, 0, 0);
  run(11);
  from = can_bus_logged;
  run(300);
  can_bus_awake(VEHICLE, true);
  run(1000);
  first = find(from, 0, ID_LIMITS(0x82));
  CHECK(bytes_are(first, NO_AMPS), "the first limit that gets through is 0 A: %s", shown(first));
  for (i = from; i < can_bus_logged; i++) {
    CHECK(can_bus_log[i].frame.id != ID_LIMITS(0x82) || bytes_are(i, NO_AMPS), "none above it is even offered: %s", shown(i));
  }
  /* the same on a bus that others fill */
  wake(OTHER);
  supply(0, 0, 32);
  run(200);
  for (i = 0; i < 3; i++) put(OTHER, 0x00FE0010UL, "0011223344556677");
  for (i = 0; i < 40; i++) {
    can_bus_run(1000);
    while (put(OTHER, 0x00FE0010UL, "0011223344556677")) { }
    units[0]->step(now());
    if (i == 20) { supply(0, 0, 0); from = can_bus_logged; }
  }
  run(100);
  first = find(from + 1, 0, ID_LIMITS(0x82));
  CHECK(bytes_are(first, NO_AMPS), "not in a jam either: %s", shown(first));
}

/* A limit drops while messages wait, and the bus works again at that moment: 0 A is out within a few ms, although nothing is handed over for 2 ms. */
static void drop_is_out_at_once(void) {
  int i, k;
  begin(0);
  for (i = 0; i < 30; i++) {
    uint32_t t;
    supply(0, 0, 32);
    run(300);
    can_bus_awake(VEHICLE, false);
    run(130U + (uint32_t)i);
    can_bus_log_clear();
    t = ms();
    can_bus_awake(VEHICLE, true);
    supply(0, 0, 0);
    run(20);
    for (k = 0; k < can_bus_logged && !(can_bus_log[k].acked && bytes_are(k, NO_AMPS)); k++) { }
    CHECK(k < can_bus_logged && at_ms(k) - t <= 13.0, "0 A after %.1f ms", k < can_bus_logged ? at_ms(k) - t : -1.0);
  }
}

/* a value that waits for 100 ms is taken back even if nothing changes, and the messages lost with it are made again */
static void lost_messages_are_made_again(void) {
  int from, i;
  begin(0);
  supply(0, 0, 32);
  run(1500);
  can_bus_awake(VEHICLE, false);
  run(250);
  for (i = 0; i < 10; i++) {
    uint8_t amps = (uint8_t)(40 + i);                          /* upwards: that alone takes nothing back */
    supply(0, 0, amps);
    from = can_bus_logged;
    run(102);
    for (from--; from < can_bus_logged && can_bus_log[from].frame.id != ID_LIMITS(0x82); from++) { }
    for (; from < can_bus_logged; from++) {
      const can_bus_entry_t *e = &can_bus_log[from];
      CHECK(e->frame.id != ID_LIMITS(0x82) || e->frame.data[0] == (uint8_t)(16U * amps) || end_ms(from) <= ms() - 1.0, "after 100 ms %u A is on offer", amps);
    }
  }
  from = can_bus_logged;
  can_bus_awake(VEHICLE, true);
  run(110);
  CHECK(count(from - 1, 0, ID_LIMITS(0x82)) >= 1 && count(from - 1, 0, ID_INLET(0x82)) == 1 && count(from - 1, 0, ID_MESSAGE(0x82)) == 1 &&
        count(from - 1, 0, ID_ENERGY(CONTROLLER, 0x82)) == 1, "each message soon after the vehicle is back");
}

/* a charger that listens, acknowledges and never sends */
static void listening_charger(void) {
  int from, i;
  begin(0);
  supply(0, 0, 32);
  for (i = 0; i < 20; i++) {
    from = can_bus_logged;
    run(30 * S);
    CHECK(count(from, 0, ID_LIMITS(0x82)) >= 298, "it gets its limit all the time, minute %d", i / 2);
    can_bus_log_clear();
  }
  CHECK(units[0]->sending(), "after ten minutes without a frame from the vehicle");
  supply(0, 0, 0);
  run(59900);
  CHECK(units[0]->sending(), "0 A for another 60 s");
  LAST_IS(0, 0, ID_LIMITS(0x82), NO_AMPS);
  run(200);
  CHECK(!units[0]->sending(), "then quiet, although every frame was acknowledged");
  from = can_bus_logged;
  run(10 * S);
  supply(0, 0, 16);
  run(500);
  CHECK(at_ms(find(from, 0, ID_CLAIM(0x82))) - end_ms(from - 1) >= 9.0, "the supply is permitted again: that starts it");
  LAST_IS(from, 0, ID_LIMITS(0x82), "0001000100010001");
}

/* The bus is gone for so many seconds while a charger that only listens may draw current, and then comes back. */
static void bus_gone_for(uint32_t seconds) {
  int i, claim, limit;
  uint32_t back;
  begin(0);
  supply(0, 0, 32);
  run(1000);
  can_bus_awake(VEHICLE, false);
  run(59 * S);
  CHECK(units[0]->sending() && !units[0]->alone(), "59 s without an answer: it goes on");
  for (i = 0; i < 1500 && !units[0]->alone(); i++) run(1);
  CHECK(units[0]->sending() && units[0]->alone(), "60 s: alone again");
  can_bus_log_clear();
  back = ms();
  run(1500U - (uint32_t)i);
  for (i = 0; i < can_bus_logged; i++) {
    CHECK(can_bus_log[i].frame.id == ID_CLAIM(0x82) || at_ms(i) < back, "from then on only the claim is offered, not %08lX", (unsigned long)can_bus_log[i].frame.id);
  }
  can_bus_log_clear();
  run(seconds * S - 60500U);
  CHECK(units[0]->sending() && units[0]->alone(), "and still so after %u s", seconds);
  for (i = 0; i < can_bus_logged; i++) CHECK(can_bus_log[i].frame.id == ID_CLAIM(0x82), "only the claim is offered, not %08lX", (unsigned long)can_bus_log[i].frame.id);
  supply(0, 0, 20);                                            /* another limit in the meantime */
  run(100);
  can_bus_log_clear();
  back = ms();
  can_bus_awake(VEHICLE, true);
  run(1500);
  claim = find(0, 0, ID_CLAIM(0x82));
  limit = find(0, 0, ID_LIMITS(0x82));
  CHECK(limit >= 0 && at_ms(limit) - back <= 500.0, "the limit is there again %.0f ms after the bus", at_ms(limit) - back);
  CHECK(bytes_are(limit, "4001400140014001"), "with the value of now, 20 A: %s", shown(limit));
  CHECK(claim >= 0 && at_ms(limit) - end_ms(claim) >= 250.0, "250 ms after the claim: %.1f", at_ms(limit) - end_ms(claim));
  run(120 * S);
  CHECK(count(limit, 0, ID_LIMITS(0x82)) >= 1190, "and stays there: %d in 2 minutes", count(limit, 0, ID_LIMITS(0x82)));
}

static void bus_gone_for_61_s(void) { bus_gone_for(61); }
static void bus_gone_for_10_minutes(void) { bus_gone_for(600); }

/* The bus is back in the moment in which it was given up for gone: what was on offer until then must not follow the claim. */
static void bus_back_at_the_last_moment(void) {
  int i, claim;
  begin(0);
  supply(0, 0, 32);
  run(1000);
  can_bus_awake(VEHICLE, false);
  run(59037);
  supply(0, 0, 20);                                            /* takes back what waits, so that something is on offer when the 60 s are over */
  for (i = 0; i < 1500 && !units[0]->alone(); i++) run(1);
  CHECK(units[0]->alone(), "alone again");
  can_bus_log_clear();
  can_bus_awake(VEHICLE, true);
  run(400);
  claim = find(0, 0, ID_CLAIM(0x82));
  CHECK(claim >= 0, "the claim gets through");
  for (i = claim + 1; i < can_bus_logged; i++) {
    CHECK(can_bus_log[i].sender != 0 || at_ms(i) - end_ms(claim) >= 250.0, "%08lX %.1f ms after the claim", (unsigned long)can_bus_log[i].frame.id, at_ms(i) - end_ms(claim));
  }
  LAST_IS(claim, 0, ID_LIMITS(0x82), "4001400140014001");
}

/* without a permitted supply a bus that is gone is no reason to go on */
static void bus_gone_without_supply(void) {
  int from;
  begin(0);
  status[0][0].supply_present = true;
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");
  run(10);
  can_bus_awake(VEHICLE, false);
  run(59900);
  CHECK(units[0]->sending(), "not yet 60 s");
  run(200);
  CHECK(!units[0]->sending(), "quiet after 60 s");
  from = can_bus_logged;
  can_bus_awake(VEHICLE, true);
  run(300 * S);
  CHECK(can_bus_logged == from && !units[0]->sending(), "and it stays quiet when the bus is back");
}

/* the supply ends while the inlet is alone: J1939_WAKE_TIME counts from there. With two inlets the last one that ends counts */
static void supply_ends_while_alone(void) {
  int from;
  begin(2);
  supply(2, 0, 32);
  supply(2, 1, 32);
  run(S);
  can_bus_awake(VEHICLE, false);
  run(200 * S);
  CHECK(units[2]->sending() && units[2]->alone(), "alone for more than two minutes");
  supply(2, 0, 0);
  run(100 * S);
  CHECK(units[2]->sending() && units[2]->alone(), "inlet B is still permitted");
  supply(2, 1, 0);
  run(59900);
  CHECK(units[2]->sending(), "0 A at both: 60 s more");
  run(200);
  CHECK(!units[2]->sending(), "then quiet");
  from = can_bus_logged;
  can_bus_awake(VEHICLE, true);
  run(300 * S);
  CHECK(can_bus_logged == from, "for good");
  supply(2, 1, 6);
  run(500);
  LAST_IS(from, 2, ID_LIMITS(0x82), NO_AMPS);
  LAST_IS(from, 2, ID_LIMITS(0x83), "6000600060006000");
  can_bus_awake(VEHICLE, false);
  run(62 * S);
  CHECK(units[2]->sending() && units[2]->alone(), "the bus is gone while only inlet B is permitted");
}

/* the 60 s after the end of the supply count from that end, not from the last acknowledgment */
static void supply_ends_unheard(void) {
  begin(0);
  supply(0, 0, 32);
  run(5 * S);
  can_bus_awake(VEHICLE, false);
  run(40 * S);
  supply(0, 0, 0);
  run(59900);
  CHECK(units[0]->sending(), "still offering 0 A, 100 s after the last acknowledgment");
  run(200);
  CHECK(!units[0]->sending(), "60 s after the supply ended it stops");
}

static void supply_wakes_the_vehicle(void) {
  int from;
  begin(0);
  status[0][0].connector = LINCP_CONNECTOR_IN;
  run(121 * S);
  CHECK(!units[0]->sending(), "quiet, with the connector in");
  can_bus_awake(VEHICLE, false);
  from = can_bus_logged;
  supply(0, 0, 32);
  run(5 * S);
  CHECK(units[0]->alone() && can_bus_logged > from && can_bus_log[can_bus_logged - 1].frame.id == ID_CLAIM(0x82), "the station permits charging: the claim goes out");
  can_bus_awake(VEHICLE, true);
  run(2 * S);
  LAST_IS(from, 0, ID_LIMITS(0x82), "0002000200020002");
}

static void connector_starts(void) {
  static const struct { uint8_t from, to; bool starts; } steps[] = {
    { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_IN, true }, { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_PROX_ERROR, false },
    { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_UNKNOWN, false }, { LINCP_CONNECTOR_IN, LINCP_CONNECTOR_PROX_ERROR, false },
    { LINCP_CONNECTOR_PROX_ERROR, LINCP_CONNECTOR_IN, true }, { LINCP_CONNECTOR_PROX_ERROR, LINCP_CONNECTOR_UNKNOWN, false },
    { LINCP_CONNECTOR_PROX_ERROR, LINCP_CONNECTOR_NONE, false }, { LINCP_CONNECTOR_IN, LINCP_CONNECTOR_NONE, false },
    { LINCP_CONNECTOR_IN, LINCP_CONNECTOR_UNKNOWN, false }, { LINCP_CONNECTOR_UNKNOWN, LINCP_CONNECTOR_IN, true },
    { LINCP_CONNECTOR_UNKNOWN, LINCP_CONNECTOR_PROX_ERROR, false }, { LINCP_CONNECTOR_UNKNOWN, LINCP_CONNECTOR_NONE, false },
  };
  size_t i;
  begin(0);
  for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
    status[0][0].connector = steps[i].from;
    run(125 * S);
    CHECK(!units[0]->sending(), "quiet");
    status[0][0].connector = steps[i].to;
    run(S);
    CHECK(units[0]->sending() == steps[i].starts, "connector %d to %d", steps[i].from, steps[i].to);
    can_bus_log_clear();
  }
}

/* Both inlets change their limits all the time: rising ones through one transmit buffer, falling ones, which take back what waits, through three. */
static void limits_of_two_inlets(bool falling) {
  int i, ch;
  can_bus_buffers(2, falling ? 3 : 1);
  can_bus_log_clear();
  for (i = 0; i < 10000; i++) {
    int k = falling ? 99 - i % 100 : i % 100;
    supply(2, 0, (uint8_t)(1 + k));
    supply(2, 1, (uint8_t)(101 + k));
    run(1);
  }
  for (ch = 0; ch < 2; ch++) {
    uint32_t sa = 0x82U + (uint32_t)ch;
    gaps(0, 2, ID_LIMITS(sa));
    CHECK(shortest >= 9.0 && longest <= 25.0, "limits of inlet %d: %.1f to %.1f ms", ch, shortest, longest);
    gaps(0, 2, ID_INLET(sa));
    CHECK(count(0, 2, ID_INLET(sa)) >= 9 && longest < 1100.0, "inlet status of %d: up to %.1f ms", ch, longest);
    gaps(0, 2, ID_MESSAGE(sa));
    CHECK(count(0, 2, ID_MESSAGE(sa)) >= 9 && longest < 1100.0, "charger connected of %d: up to %.1f ms", ch, longest);
    gaps(0, 2, ID_ENERGY(CONTROLLER, sa));
    CHECK(count(0, 2, ID_ENERGY(CONTROLLER, sa)) >= 9 && longest < 1100.0, "energy source of %d: up to %.1f ms", ch, longest);
  }
}

static void two_inlets_share(void) {
  int from;
  begin(2);
  CHECK(units[2]->address_state(1) == J1939_CLAIMED, "B has its address too");
  limits_of_two_inlets(false);
  limits_of_two_inlets(true);
  from = can_bus_logged;
  supply(2, 0, 10);
  supply(2, 1, 20);
  run(50);
  LAST_IS(from, 2, ID_LIMITS(0x82), "A000A000A000A000");       /* each inlet's own values */
  LAST_IS(from, 2, ID_LIMITS(0x83), "4001400140014001");
  put(VEHICLE, ID_REQUEST(0x83, 0x27), "008000");
  run(50);
  CHECK(count(from, 2, ID_ENERGY(0x27, 0x83)) == 1 && count(from, 2, ID_ENERGY(0x27, 0x82)) == 0, "a request to B is answered by B");
  /* the supply of one inlet keeps both going */
  supply(2, 0, 0);
  run(70 * S);
  CHECK(units[2]->sending(), "B is still permitted");
  supply(2, 1, 0);
  run(61 * S);
  CHECK(!units[2]->sending(), "now neither is");
}

/* a main loop that needs 15 ms */
static void slow_main_loop(void) {
  int from, ch;
  pass_ms = 15;
  begin(2);
  run(500);
  supply(2, 0, 32);
  supply(2, 1, 16);
  run(300);
  from = can_bus_logged;
  run(10 * S);
  for (ch = 0; ch < 2; ch++) {
    uint32_t sa = 0x82U + (uint32_t)ch;
    gaps(from, 2, ID_LIMITS(sa));
    CHECK(longest <= 121.0, "limits of inlet %d: up to %.1f ms", ch, longest);
    CHECK(count(from, 2, ID_INLET(sa)) >= 9 && count(from, 2, ID_MESSAGE(sa)) >= 9 && count(from, 2, ID_ENERGY(CONTROLLER, sa)) >= 9, "the others of inlet %d", ch);
  }
  can_bus_buffers(2, 1);                                       /* one frame a pass, and both limits change all the time: they take turns */
  from = can_bus_logged;
  for (ch = 0; ch < 200; ch++) {
    supply(2, 0, (uint8_t)(1 + ch));
    supply(2, 1, (uint8_t)(1 + ch));
    run(15);
  }
  for (ch = 0; ch < 2; ch++) {
    gaps(from, 2, ID_LIMITS(0x82U + (uint32_t)ch));
    CHECK(count(from, 2, ID_LIMITS(0x82U + (uint32_t)ch)) >= 95 && longest <= 46.0, "limits of inlet %d: %d, up to %.1f ms", ch,
          count(from, 2, ID_LIMITS(0x82U + (uint32_t)ch)), longest);
  }
}

/* a unit that requests a message of A over and over does not keep back the messages of B, not even through one buffer */
static void flood_of_requests(void) {
  int from, i;
  begin(2);
  can_bus_buffers(2, 1);
  run(1100);
  from = can_bus_logged;
  for (i = 0; i < 2500; i++) {
    put(VEHICLE, ID_REQUEST(0x82, 0x27), "D6FA00");
    run(1);
  }
  CHECK(count(from, 2, ID_INLET(0x82)) > 100, "A answers: %d", count(from, 2, ID_INLET(0x82)));
  CHECK(count(from, 2, ID_INLET(0x83)) >= 2 && count(from, 2, ID_MESSAGE(0x83)) >= 2 && count(from, 2, ID_ENERGY(CONTROLLER, 0x83)) >= 2 && count(from, 2, ID_MESSAGE(0x82)) >= 2,
        "the others go out too: %d, %d, %d, %d", count(from, 2, ID_INLET(0x83)), count(from, 2, ID_MESSAGE(0x83)), count(from, 2, ID_ENERGY(CONTROLLER, 0x83)),
        count(from, 2, ID_MESSAGE(0x82)));
}

/* the build without the energy source and without the VIN */
static void left_out(void) {
  int from, i, vins = 0, healths = 0;
  begin(4);
  supply(4, 0, 32);
  vin[4][0].wanted = true;
  run(1);
  CHECK(!vin[4][0].wanted && vin[4][0].unavailable == 1, "no VIN, at once");
  run(3 * S);
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "008000");
  run(100);
  CHECK(count(from, 4, ID_ACK(0x82)) == 1, "a request for the energy source is refused");
  CHECK(count(0, 4, ID_ENERGY(CONTROLLER, 0x82)) == 0 && count(0, 4, ID_ENERGY(39, 0x82)) == 0, "and it never goes out");
  for (i = 0; i < can_bus_logged; i++) {
    const uint8_t *d = can_bus_log[i].frame.data;
    if (can_bus_log[i].sender != 4 || can_bus_log[i].frame.id != ID_REQUEST(255, 0x82)) continue;
    if (d[0] == 0xEC && d[1] == 0xFE && d[2] == 0x00) vins++;
    if (d[0] == 0x5E && d[1] == 0xFC && d[2] == 0x00) healths++;
  }
  CHECK(vins == 0, "the VIN is never requested");
  CHECK(healths >= 1 && healths == count(0, 4, ID_REQUEST(255, 0x82)), "only the state of health is asked for (j1939_rx.c): %d of %d requests", healths, count(0, 4, ID_REQUEST(255, 0x82)));
  CHECK(count(0, 4, ID_LIMITS(0x82)) > 30, "the rest is there");
}

/* everything is sent again from a new address, and nothing in its first 250 ms */
static void new_address(void) {
  int from, claim, i;
  begin(0);
  supply(0, 0, 32);
  run(300);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(1);
  from = can_bus_logged - 1;
  run(400);
  claim = find(from, 0, ID_CLAIM(0x83));
  for (i = from + 1; i < can_bus_logged; i++) {
    if (can_bus_log[i].sender != 0 || i == claim) continue;
    CHECK((can_bus_log[i].frame.id & 0xFFU) == 0x83U && at_ms(i) - end_ms(claim) >= 250.0, "%08lX %.1f ms after the claim", (unsigned long)can_bus_log[i].frame.id, at_ms(i) - end_ms(claim));
  }
  CHECK(count(from, 0, ID_LIMITS(0x83)) >= 1 && count(from, 0, ID_INLET(0x83)) == 1 && count(from, 0, ID_MESSAGE(0x83)) == 1 &&
        count(from, 0, ID_ENERGY(CONTROLLER, 0x83)) == 1, "each message at once afterwards");
}

/* ---- two units with one NAME ---------------------------------------------------------------------------------------------------- */

static bool above_0_a(int entry) { return (can_bus_log[entry].frame.id & 0x1FFFFF00UL) == 0x18FAD500UL && !bytes_are(entry, NO_AMPS); }

/* Unit 1 starts `later` ms after unit 0, its passes `phase` tenths of a millisecond after those of unit 0. Both have the serial number 9; 16 A and 32 A are
   permitted. As soon as either has noticed, no limit above 0 A gets through; both notice, also if they run in step and their claims fall together. */
static void twins(uint32_t later, unsigned phase) {
  uint32_t t;
  int i, first = -1;
  can_bus_reset();
  vehicle = NULL;
  for (i = 0; i < 2; i++) {
    u[i].powered = false;
    u[i].phase = 0;
    defaults(i, 0);
    supply(i, 0, i == 0 ? 16 : 32);
  }
  wake(VEHICLE);
  power(0, 9);
  run(later);
  u[1].phase = phase;
  power(1, 9);
  for (t = 0; t < 6000U; t++) {
    if (t % 100U == 50U) put(VEHICLE, ANY_MESSAGE | 0x10, "00");
    run(1);
    if (first < 0 && (units[0]->duplicate(0) || units[1]->duplicate(0))) first = (int)ms();
  }
  CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "both know (%u ms later, phase %u): %d, %d", later, phase, units[0]->duplicate(0), units[1]->duplicate(0));
  for (i = 0; i < can_bus_logged; i++) {
    CHECK(!(can_bus_log[i].acked && above_0_a(i)) || (first >= 0 && at_ms(i) <= first + 13.0) || (first < 0), "%s at %.1f ms, noticed at %d", shown(i), at_ms(i), first);
  }
  CHECK(first >= 0 && first <= (int)later + 2000, "noticed %d ms after the second one's start", first - (int)later);
  t = (uint32_t)can_bus_logged;
  run(3 * S);
  CHECK(count((int)t, NODE_OF_ANY, ID_LIMITS(0x82)) >= 25 && count((int)t, NODE_OF_ANY, ID_INLET(0x82)) >= 2 && count((int)t, NODE_OF_ANY, ID_MESSAGE(0x82)) >= 2,
        "limits of 0 A and the other messages go on: %d, %d, %d", count((int)t, NODE_OF_ANY, ID_LIMITS(0x82)), count((int)t, NODE_OF_ANY, ID_INLET(0x82)),
        count((int)t, NODE_OF_ANY, ID_MESSAGE(0x82)));
}

static void equal_names(void) {
  static const uint32_t later[] = { 0, 1, 137, 251, 600, 5000 };
  static const unsigned phases[] = { 0, 2, 5, 9 };
  size_t i, k;
  for (i = 0; i < sizeof later / sizeof later[0]; i++) for (k = 0; k < sizeof phases / sizeof phases[0]; k++) twins(later[i], phases[k]);
}

/* The vehicle talks before the second unit starts, so nothing makes the first one claim again. It has to answer the claim that shows it the duplicate at
   once, however young its own last claim is. `lost`: so many frames do not reach the second unit from its start on. */
static double twin_on_a_live_bus(uint32_t later, int lost) {
  uint32_t t, started;
  int i;
  double last_above = 0.0;
  can_bus_reset();
  vehicle = NULL;
  for (i = 0; i < 2; i++) {
    u[i].powered = false;
    u[i].phase = 0;
    defaults(i, 0);
    supply(i, 0, i == 0 ? 16 : 32);
  }
  wake(VEHICLE);
  power(0, 9);
  for (t = 0; t < later; t++) {
    if (t % 50U == 0U) put(VEHICLE, ANY_MESSAGE | 0x10, "00");
    run(1);
  }
  started = ms();
  power(1, 9);
  can_bus_lose(1, lost);
  for (t = 0; t < 5000U; t++) {
    if (t % 50U == 0U) put(VEHICLE, ANY_MESSAGE | 0x10, "00");
    run(1);
  }
  CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "%u ms later: both know", later);
  for (i = 0; i < can_bus_logged; i++) if (can_bus_log[i].acked && above_0_a(i)) last_above = at_ms(i);
  return last_above - started;
}

static void equal_names_on_a_live_bus(void) {
  uint32_t later;
  for (later = 60; later <= 1400U; later += 20U) {
    double above = twin_on_a_live_bus(later, 0);
    CHECK(above <= 15.0, "%u ms later: a limit above 0 A %.1f ms after the start of the second unit", later, above);
  }
  for (later = 300; later <= 1300U; later += 200U) {
    double above = twin_on_a_live_bus(later, 6);
    CHECK(above <= 1500.0, "%u ms later, with frames lost: %.1f ms", later, above);
  }
}

/* a gateway that sends back every claim it hears: no exchange without end, unless it needs 80 ms for it */
static void echo_claims(void) {
  hal_can_frame_t f;
  while (can_bus_receive(OTHER, &f)) if ((f.id & 0x1FFFFF00UL) == 0x18EEFF00UL) can_bus_send(OTHER, &f);
}

static void claims_echoed_by_a_gateway(void) {
  int from;
  begin(0);
  wake(OTHER);
  supply(0, 0, 16);
  vehicle = echo_claims;
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
  run(10 * S);
  CHECK(units[0]->duplicate(0), "its own claim comes back: 0 A");
  LAST_IS(from, 0, ID_LIMITS(0x82), NO_AMPS);
  CHECK(count(from, 0, ID_CLAIM(0x82)) <= 3, "%d claims in 10 s", count(from, 0, ID_CLAIM(0x82)));
  can_bus_delay(OTHER, 90000);                                 /* a slow one: each answer comes back when the next one is due, but no faster than that */
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
  run(10 * S);
  CHECK(count(from, 0, ID_CLAIM(0x82)) >= 80 && count(from, 0, ID_CLAIM(0x82)) <= 125, "a slow gateway: %d claims in 10 s", count(from, 0, ID_CLAIM(0x82)));
  gaps(from, 0, ID_LIMITS(0x82));
  CHECK(longest <= 110.0, "the limits of 0 A go on: %.1f ms", longest);
}

/* ---- the look for the other unit, which ends the 0 A ---- */

static void talking_vehicle(void) { if (ms() % 20U == 0U) put(VEHICLE, ANY_MESSAGE | 0x10, "00"); }

/* A build without proximity checking says "unknown" when there is no pilot, and never "none". The other unit is gone: unplugging and a new plug-in end the
   duplicate, on a bus that never sleeps and after a quiet time. */
static void plug_in_without_proximity(void) {
  int quiet;
  for (quiet = 0; quiet < 2; quiet++) {
    can_bus_reset();
    vehicle = NULL;
    begin(0);
    supply(0, 0, 16);
    status[0][0].connector = LINCP_CONNECTOR_IN;
    if (!quiet) vehicle = talking_vehicle;
    put(VEHICLE, ANY_MESSAGE | 0x10, "00");
    run(S);
    put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
    run(S);
    CHECK(units[0]->duplicate(0), "a duplicate");
    supply(0, 0, 0);
    status[0][0].connector = LINCP_CONNECTOR_UNKNOWN;
    run(quiet ? 125 * S : 5 * S);
    CHECK(units[0]->sending() == !quiet && units[0]->duplicate(0), "unplugging alone starts nothing and ends nothing");
    status[0][0].connector = LINCP_CONNECTOR_IN;
    supply(0, 0, 16);
    run(200);
    CHECK(units[0]->sending() && units[0]->duplicate(0), "the look has begun");
    run(1400);
    CHECK(!units[0]->duplicate(0), "nobody there");
    LAST_IS(0, 0, ID_LIMITS(0x82), "0001000100010001");
  }
}

/* A pilot that is gone for less than 1 s is no unplugging, one that is gone for longer is: without proximity checking (`how` 0), with a proximity circuit in
   error (1), and when the two change every 70 ms (2). */
static void pilot_gone(uint32_t ms_gone, int how) {
  uint32_t t;
  for (t = 0; t < ms_gone; t++) {
    status[0][0].connector = (how == 0 || (how == 2 && t / 70U % 2U == 0U)) ? LINCP_CONNECTOR_UNKNOWN : LINCP_CONNECTOR_PROX_ERROR;
    run(1);
  }
  status[0][0].connector = LINCP_CONNECTOR_IN;
}

static void pilot_out(int how) {
  static const uint32_t gone[] = { 1, 900, 995, 1005, 1100, 70000, 131572 };      /* 131572: twice 65536 and 500 */
  size_t k;
  for (k = 0; k < sizeof gone / sizeof gone[0]; k++) {
    bool counts = gone[k] > 1000U;
    int from;
    can_bus_reset();                                           /* while quiet */
    vehicle = NULL;
    begin(0);
    status[0][0].connector = LINCP_CONNECTOR_IN;
    run(125 * S);
    CHECK(!units[0]->sending(), "quiet");
    pilot_gone(gone[k], how);
    run(20);
    CHECK(units[0]->sending() == counts, "%d: quiet, gone for %u ms", how, gone[k]);
    if (gone[k] > 2000U) continue;

    can_bus_reset();                                           /* while sending, without a supply */
    begin(0);
    status[0][0].connector = LINCP_CONNECTOR_IN;
    put(VEHICLE, ANY_MESSAGE | 0x10, "00");
    run(40 * S);
    from = can_bus_logged;
    pilot_gone(gone[k], how);
    run(19 * S - gone[k]);
    CHECK(units[0]->sending() && count(from, 0, ID_CLAIM(0x82)) == 0, "59 s");
    run(2 * S);
    CHECK(units[0]->sending() == counts, "%d: gone for %u ms: the 60 s %s", how, gone[k], counts ? "begin again" : "go on");
    run(37 * S + gone[k]);
    CHECK(units[0]->sending() == counts, "98 s");
    run(3 * S);
    CHECK(!units[0]->sending(), "quiet 60 s after the last plug-in");

    can_bus_reset();                                           /* with a duplicate, on a bus that never sleeps, and nobody there any more */
    vehicle = talking_vehicle;
    begin(0);
    status[0][0].connector = LINCP_CONNECTOR_IN;
    supply(0, 0, 16);
    run(S);
    put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
    run(2 * S);
    from = can_bus_logged;
    pilot_gone(gone[k], how);
    run(2 * S);
    CHECK(units[0]->duplicate(0) == !counts, "%d: with a duplicate, gone for %u ms: %s", how, gone[k], counts ? "a look" : "no look");
    CHECK((count(from, 0, ID_CLAIM(0x82)) > 0) == counts, "%d claims", count(from, 0, ID_CLAIM(0x82)));
  }
  can_bus_reset();                                             /* at power-up nothing has been there yet: the first connector counts at once */
  vehicle = NULL;
  defaults(0, 0);
  status[0][0].connector = how == 0 ? LINCP_CONNECTOR_UNKNOWN : LINCP_CONNECTOR_PROX_ERROR;
  wake(VEHICLE);
  power(0, 9);
  run(300);
  CHECK(units[0]->sending(), "power-up");
  put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
  run(100);
  status[0][0].connector = LINCP_CONNECTOR_IN;
  run(1500);
  CHECK(!units[0]->duplicate(0), "%d: a plug-in 400 ms after power-up is one", how);
}

static void pilot_drops_out(void) {
  int from;
  pilot_out(0);
  pilot_out(1);
  pilot_out(2);
  can_bus_reset();                                             /* "none", from a build with proximity checking, counts at once */
  vehicle = NULL;
  begin(0);
  status[0][0].connector = LINCP_CONNECTOR_IN;
  run(125 * S);
  status[0][0].connector = LINCP_CONNECTOR_NONE;
  run(5);
  CHECK(!units[0]->sending(), "quiet");
  status[0][0].connector = LINCP_CONNECTOR_IN;
  run(20);
  CHECK(units[0]->sending(), "\"none\" for 5 ms, and a connector again");
  status[0][0].connector = LINCP_CONNECTOR_NONE;               /* an error starts nothing, but a vehicle that is awake hears of it */
  run(125 * S);
  from = can_bus_logged;
  status[0][0].connector = LINCP_CONNECTOR_PROX_ERROR;
  run(5 * S);
  CHECK(!units[0]->sending() && can_bus_logged == from, "an error alone: quiet");
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");
  run(5 * S);
  CHECK(count(from, 0, ID_CONNECTED(0x82)) >= 4, "%d messages", count(from, 0, ID_CONNECTED(0x82)));
  LAST_IS(from, 0, ID_CONNECTED(0x82), "BFFFFFFFFFFFFFFF");
}

/* The pilot drops out again and again, for less than 1 s each time: nothing happens, with a supply or without. */
static void flickering_connector(void) {
  static const uint32_t halves[] = { 1, 7, 50, 130, 333, 900 };
  size_t k;
  for (k = 0; k < sizeof halves / sizeof halves[0]; k++) {
    int from, i, amps = 40;
    uint32_t t, changed = 0;
    can_bus_reset();
    begin(0);
    vehicle = talking_vehicle;
    status[0][0].connector = LINCP_CONNECTOR_IN;
    supply(0, 0, 40);
    run(2 * S);
    from = can_bus_logged;
    for (t = 0; t < 90U * S; t++) {
      if (t % halves[k] == 0U) status[0][0].connector = status[0][0].connector != LINCP_CONNECTOR_IN ? LINCP_CONNECTOR_IN : k % 2U ? LINCP_CONNECTOR_PROX_ERROR : LINCP_CONNECTOR_UNKNOWN;
      if (t == 20U * S) { supply(0, 0, 0); vehicle = NULL; }   /* from now on nobody talks */
      if (t < 20U * S && t % 709U == 0U) {
        amps = amps == 40 ? 6 : 40;
        supply(0, 0, (uint8_t)amps);
        changed = ms();
      }
      run(1);
      if (t < 20U * S && ms() - changed == 13U) {
        for (i = can_bus_logged - 1; i > from && can_bus_log[i].frame.id != ID_LIMITS(0x82); i--) { }
        CHECK(can_bus_log[i].frame.data[0] + 256 * can_bus_log[i].frame.data[1] == 16 * amps, "every %u ms: %d A are not out 13 ms after the change", halves[k], amps);
      }
      if (t == 20U * S) {
        gaps(from, 0, ID_LIMITS(0x82));
        CHECK(longest <= 110.0, "every %u ms: %.1f ms between two limits", halves[k], longest);
      }
      CHECK(units[0]->sending() == (t < 80U * S) || (t >= 80U * S && t < 80U * S + 10U), "every %u ms, at %u ms: sending %d", halves[k], t, units[0]->sending());
    }
    CHECK(count(from, 0, ID_CLAIM(0x82)) == 0, "every %u ms: %d claims", halves[k], count(from, 0, ID_CLAIM(0x82)));
  }
}

static void plug(int unit, int ch, bool in) { status[unit][ch].connector = in ? LINCP_CONNECTOR_IN : LINCP_CONNECTOR_NONE; }

/* until when a limit above 0 A got through from `from` on, in ms after `t`; -1: never */
static double last_above(int from, uint32_t t) {
  double last_at = -1.0;
  for (; from < can_bus_logged; from++) if (can_bus_log[from].acked && above_0_a(from)) last_at = at_ms(from) - t;
  return last_at;
}

/* two units with one NAME that both know, on a bus where others talk; nothing is plugged in at unit 0 */
static void known_twins(void) {
  can_bus_reset();
  vehicle = talking_vehicle;
  u[0].powered = u[1].powered = false;
  u[0].phase = 0;
  defaults(0, 0);
  defaults(1, 0);
  supply(1, 0, 32);
  plug(1, 0, true);
  wake(VEHICLE);
  power(0, 9);
  run(400);
  u[1].phase = 3;
  power(1, 9);
  run(1500);
  CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "both know");
}

/* the connector goes in and out, `bounces` times in all */
static void bounce(int bounces, uint32_t gap) {
  while (bounces-- > 0) {
    plug(0, 0, true);
    run(gap);
    if (bounces > 0) { plug(0, 0, false); run(gap); }
  }
}

static void look_finds_the_other(void) {
  static const uint32_t gaps_ms[] = { 1, 15, 90, 260 };
  int from, bounces, k;
  uint32_t wait, t;
  double above;
  for (bounces = 1; bounces <= 5; bounces++) for (k = 0; k < 4; k++) for (wait = 0; wait <= 1000U; wait += 250U) {
    known_twins();
    if (k == 1) { put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00"); run(50U + wait / 2U); }   /* somebody has asked for all claims just before */
    from = can_bus_logged;
    t = ms();
    bounce(bounces, gaps_ms[k]);
    run(wait);
    supply(0, 0, 16);
    run(4 * S);
    above = last_above(from, t);
    CHECK(above < 0.0, "%d plug-ins %u ms apart, permitted after %u ms: a limit above 0 A until %.1f ms", bounces, gaps_ms[k], wait, above);
    CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "both still know");
  }
}

/* unit 0 is off the bus while the connector goes in, for a while before and after it */
static void look_while_off_the_bus(void) {
  static const uint32_t before[] = { 10, 300, 1500 }, after[] = { 0, 90, 400, 1200, 5000 };
  size_t i, k;
  int from, asked_first;
  for (i = 0; i < 3U; i++) for (k = 0; k < 5U; k++) for (asked_first = 0; asked_first < 2; asked_first++) {
    double above;
    uint32_t t;
    known_twins();
    from = can_bus_logged;
    t = ms();
    can_bus_awake(0, false);
    run(before[i]);
    plug(0, 0, true);
    supply(0, 0, 16);
    run(after[k]);
    if (asked_first) { put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00"); run(300); }
    can_bus_awake(0, true);
    run(4 * S);
    above = last_above(from, t);
    CHECK(above < 0.0, "off the bus %u ms before and %u ms after the plug-in: a limit above 0 A until %.1f ms", before[i], after[k], above);
    CHECK(units[0]->duplicate(0), "it still knows");
  }
}

/* unit 0 is off the bus for more than a minute without a supply and becomes quiet; when it comes back, somebody has just asked for all claims */
static void look_after_a_quiet_time(void) {
  uint32_t age, wait, t;
  int from;
  double above;
  for (age = 100; age < 1000U; age += 400U) for (wait = 0; wait <= 1000U; wait += 500U) {
    known_twins();
    can_bus_awake(0, false);
    run(62 * S);
    CHECK(!units[0]->sending(), "quiet");
    put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
    run(age);
    from = can_bus_logged;
    t = ms();
    can_bus_awake(0, true);
    plug(0, 0, true);
    run(wait);
    supply(0, 0, 16);
    run(4 * S);
    above = last_above(from, t);
    CHECK(above < 0.0, "claims %u ms old, permitted after %u ms: a limit above 0 A until %.1f ms", age, wait, above);
    CHECK(units[0]->duplicate(0), "it still knows");
    can_bus_log_clear();
  }
}

/* The bus never sleeps, and there is no other unit any more, or it was one stray claim: the limit is back 1.3 s after the plug-in. The other inlet of the
   unit is left alone. */
static void look_finds_nobody(void) {
  int from, i;
  uint32_t t;
  begin(2);
  vehicle = talking_vehicle;
  plug(2, 0, true);
  plug(2, 1, true);
  supply(2, 0, 16);
  supply(2, 1, 32);
  run(2 * S);
  put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
  run(100 * S);
  CHECK(units[2]->duplicate(0) && !units[2]->duplicate(1), "it does not end by itself");
  LAST_IS(0, 2, ID_LIMITS(0x82), NO_AMPS);
  can_bus_log_clear();
  plug(2, 1, false);
  run(S);
  plug(2, 1, true);
  run(3 * S);
  CHECK(units[2]->duplicate(0), "nor by a plug-in at the other inlet");
  plug(2, 0, false);
  run(3 * S);
  CHECK(units[2]->duplicate(0), "nor by unplugging");
  run(5);                                                      /* between two frames of the others: the claim does not wait for the next one */
  for (i = 1; i <= 3; i++) {                                   /* plug-ins during the look begin it anew */
    put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");             /* the last claim is only 25 ms old: that does not hold up the one of the plug-in */
    run(25);
    from = can_bus_logged;
    t = ms();
    plug(2, 0, true);
    run(600);
    CHECK(count(from, 2, ID_CLAIM(0x82)) >= 1 && at_ms(find(from, 2, ID_CLAIM(0x82))) - t <= 5.0, "each plug-in brings the claim at once");
    CHECK(units[2]->duplicate(0), "it looks for the other unit");
    if (i < 3) { plug(2, 0, false); run(300); }
  }
  gaps(from, 2, ID_LIMITS(0x82));
  CHECK(longest <= 110.0, "the limits of 0 A go on during the look: %.1f ms", longest);
  run(600);
  for (i = from; i < can_bus_logged && !(can_bus_log[i].frame.id == ID_CLAIM(0x82) && at_ms(i) - t >= 1050.0); i++) { }
  CHECK(units[2]->duplicate(0) && i < can_bus_logged && at_ms(i) - t <= 1060.0, "its second claim after %.1f ms", i < can_bus_logged ? at_ms(i) - t : -1.0);
  run(200);
  CHECK(!units[2]->duplicate(0), "nobody there");
  for (i = from; i < can_bus_logged && !(can_bus_log[i].frame.id == ID_LIMITS(0x82) && above_0_a(i)); i++) { }
  CHECK(i < can_bus_logged && at_ms(i) - t >= 1300.0 && at_ms(i) - t <= 1325.0, "the limit is back after %.1f ms", i < can_bus_logged ? at_ms(i) - t : -1.0);
  run(300);
  LAST_IS(from, 2, ID_LIMITS(0x82), "0001000100010001");
  gaps(0, 2, ID_LIMITS(0x83));
  CHECK(longest <= 110.0, "inlet B was never disturbed: %.1f ms", longest);
  for (i = 0; i < can_bus_logged; i++) CHECK(can_bus_log[i].frame.id != ID_LIMITS(0x83) || above_0_a(i), "nor its limit");
  /* the limits of B drop many times in a second, also while a message waits: that does not keep the look of A going */
  put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
  plug(2, 0, false);
  run(S);
  plug(2, 0, true);
  for (i = 0; i < 1340; i++) {
    int k;
    if (i % 20 == 0) for (k = 0; k < 5; k++) put(VEHICLE, 0x0CF00410UL, "0000000000000000");      /* more urgent: the first limit waits when the second drop comes */
    if (i % 20 < 2) supply(2, 1, (uint8_t)(200 - i / 20 - i % 20));
    run(1);
  }
  CHECK(!units[2]->duplicate(0), "it ends in time although B's limits drop every 20 ms");
}

/* one sign of the other unit during the look, and silence after it: the look is over and the 0 A stay */
static void look_ends_with_one_sign(void) {
  int sign, at;
  for (sign = 0; sign < 2; sign++) for (at = 300; at <= 1200; at += 900) {      /* in the first wait and in the second */
    begin(2);
    wake(OTHER);
    vehicle = talking_vehicle;
    supply(2, 0, 16);
    run(2 * S);
    put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
    run(2 * S);
    plug(2, 0, true);
    run((uint32_t)at);
    CHECK(units[2]->duplicate(0), "it looks");
    if (sign) put(OTHER, ID_CLAIM(0x90), "0900A0AA00560080");
    else put(OTHER, ANY_MESSAGE | 0x82, "00");
    run(10 * S);
    CHECK(units[2]->duplicate(0), "%s after %d ms: the other unit is there", sign ? "a claim" : "a message from our address", at);
    LAST_IS(0, 2, ID_LIMITS(0x82), NO_AMPS);
  }
}

/* both inlets have a duplicate: a plug-in at one of them is no look for the other */
static void look_at_one_inlet(void) {
  int ch, from;
  for (ch = 0; ch < 2; ch++) {
    begin(2);
    vehicle = talking_vehicle;
    supply(2, 0, 16);
    supply(2, 1, 32);
    run(2 * S);
    put(VEHICLE, ID_CLAIM(0x90), "0900A0AA00560080");
    put(VEHICLE, ID_CLAIM(0x91), "0900A0AA08560080");
    run(2 * S);
    CHECK(units[2]->duplicate(0) && units[2]->duplicate(1), "both inlets");
    from = can_bus_logged;
    plug(2, ch, true);
    run(3 * S);
    CHECK(!units[2]->duplicate((uint8_t)ch) && units[2]->duplicate((uint8_t)(1 - ch)), "a plug-in at inlet %d", ch);
    LAST_IS(from, 2, ID_LIMITS(0x82U + (uint32_t)(1 - ch)), NO_AMPS);
  }
}

/* The other unit is gone; unit 0 has been quiet for long. Sending starts by a plug-in, a frame or the supply, with the vehicle awake or asleep for 3 s. */
static void look_at_a_start(void) {
  int how, asleep, from, i;
  uint32_t t;
  for (how = 0; how < 3; how++) for (asleep = 0; asleep < 2; asleep++) {
    if (how == 1 && asleep) continue;
    known_twins();
    u[1].powered = false;
    can_bus_awake(1, false);
    vehicle = NULL;
    run(62 * S);
    CHECK(!units[0]->sending() && units[0]->duplicate(0), "quiet, and still a duplicate");
    if (asleep) can_bus_awake(VEHICLE, false);
    can_bus_log_clear();
    from = 0;
    if (how == 0) plug(0, 0, true);
    if (how == 1) put(VEHICLE, ANY_MESSAGE | 0x10, "00");
    supply(0, 0, how == 1 ? 0 : 16);
    if (how == 1) run(2);
    supply(0, 0, 16);
    t = ms();
    if (asleep) {
      run(3 * S);
      CHECK(units[0]->duplicate(0), "nobody acknowledges: hearing nothing proves nothing");
      can_bus_awake(VEHICLE, true);
      t = ms();
    }
    run(2 * S);
    for (i = from; i < can_bus_logged && !(can_bus_log[i].acked && above_0_a(i)); i++) { }
    CHECK(i < can_bus_logged && at_ms(i) - t >= 1300.0 && at_ms(i) - t <= 1490.0, "start %d, asleep %d: the limit is back after %.1f ms", how, asleep,
          i < can_bus_logged ? at_ms(i) - t : -1.0);
    CHECK(!units[0]->duplicate(0), "nobody there");
  }
}

/* 300 ms in which nobody acknowledges, or a bus-off, in the first wait of the look or in the second: that wait begins anew */
static void look_begins_again(void) {
  int how, second;
  for (how = 0; how < 2; how++) for (second = 0; second < 2; second++) {
    known_twins();
    u[1].powered = false;
    can_bus_awake(1, false);
    run(300);
    plug(0, 0, true);
    supply(0, 0, 16);
    run(second ? 1150 : 700);
    if (how == 0) { can_bus_awake(VEHICLE, false); run(300); can_bus_awake(VEHICLE, true); }
    else can_bus_force_off(0);
    run(second ? (how ? 230 : 120) : 1100);
    CHECK(units[0]->duplicate(0), "%s in wait %d: it still looks", how ? "bus-off" : "no acknowledgment", second + 1);
    run(500);
    CHECK(!units[0]->duplicate(0), "%s in wait %d: then it ends", how ? "bus-off" : "no acknowledgment", second + 1);
  }
}

/* The bus goes in the first or the second wait and stays away for more than a minute. The supply is permitted, so the unit is alone again and offers its claim
   anew: while nobody acknowledges that, the look does not end. */
static void look_while_the_bus_is_gone(void) {
  int second;
  uint32_t t;
  for (second = 0; second < 2; second++) {
    known_twins();
    u[1].powered = false;
    can_bus_awake(1, false);
    run(300);
    plug(0, 0, true);
    supply(0, 0, 16);
    run(second ? 1150 : 700);
    can_bus_awake(VEHICLE, false);
    for (t = 0; t < 130U && units[0]->duplicate(0); t++) run(S);
    CHECK(t == 130U, "wait %d: it has ended after %u s without a bus", second + 1, t);
    can_bus_awake(VEHICLE, true);
    run(3 * S);
    CHECK(!units[0]->duplicate(0), "wait %d: it ends when the bus is back", second + 1);
  }
}

/* The other unit has our NAME at another address, where only its claims show it, and has claimed `age` ms before the plug-in: it answers the second claim. */
static void look_finds_another_address(void) {
  uint32_t age, t;
  int from;
  double above;
  for (age = 50; age <= 1100U; age += 50U) {
    known_twins();
    vehicle = NULL;
    run(5);
    can_bus_awake(0, false);                                   /* unit 0 does not hear the claim that makes unit 1 move */
    put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
    run(3);
    can_bus_awake(0, true);
    run(1500);
    vehicle = talking_vehicle;
    CHECK(units[0]->address(0) == 130 && units[1]->address(0) == 131, "two addresses: %u, %u", units[0]->address(0), units[1]->address(0));
    put(VEHICLE, ID_REQUEST(0x83, 0x10), "00EE00");            /* unit 1 alone claims */
    run(age);
    from = can_bus_logged;
    t = ms();
    plug(0, 0, true);
    supply(0, 0, 16);
    run(4 * S);
    above = last_above(from, t);
    CHECK(above < 0.0 && units[0]->duplicate(0), "its claim %u ms old: a limit above 0 A until %.1f ms", age, above);
  }
}

/* Unit 0 knows of the other unit, and that one restarts `after` ms after unit 0's last claim, which `why` has brought: a request for all claims, a plug-in at
   unit 0, or the first start of the other unit. Both supplies are permitted all the time. */
static void restart(int why, uint32_t after, unsigned phase) {
  static const char *const reasons[] = { "a request", "a plug-in", "its first start" };
  int from;
  uint32_t t;
  double above;
  known_twins();
  supply(0, 0, 16);
  if (why == 2) {                                              /* it was off, and unit 0 has kept the state */
    u[1].powered = false;
    can_bus_awake(1, false);
    run(1500);
    can_bus_awake(1, true);
    u[1].phase = phase;
    power(1, 9);
  } else if (why == 1) {
    plug(0, 0, true);
  } else {
    put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
  }
  run(after);
  CHECK(units[0]->duplicate(0), "unit 0 knows");
  from = can_bus_logged;
  t = ms();
  u[1].phase = phase;
  power(1, 9);
  run(3 * S);
  above = last_above(from, t);
  CHECK(above < 0.0, "a restart %u ms after %s, phase %u: a limit above 0 A until %.1f ms", after, reasons[why], phase, above);
  CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "a restart %u ms after %s: both know: %d, %d", after, reasons[why], units[0]->duplicate(0), units[1]->duplicate(0));
}

static void twin_restarts(void) {
  uint32_t after;
  int why;
  for (why = 0; why < 3; why++) for (after = 0; after <= 1000U; after += (after < 130U) ? 5U : 29U) restart(why, after, after % 10U);
}

/* A second unit starts in steps of 0.1 ms from 10 ms before one of the first one's limits to 10 ms after it, while the vehicle talks every 20 ms. When both
   claim in one pass, the two frames are one on the bus, and neither hears the other: at most one frame of the second one's limit gets out. */
static void starts_around_a_message(void) {
  int step, i;
  for (step = 0; step < 200; step++) {
    uint32_t t;
    int from, out = 0;
    can_bus_reset();
    vehicle = talking_vehicle;
    for (i = 0; i < 2; i++) {
      u[i].powered = false;
      u[i].phase = 0;
      defaults(i, 0);
      supply(i, 0, i == 0 ? 16 : 32);
    }
    wake(VEHICLE);
    power(0, 9);
    run(700);
    for (from = can_bus_logged - 1; from > 0 && can_bus_log[from].frame.id != ID_LIMITS(0x82); from--) { }
    t = (uint32_t)at_ms(from) + 100U;                          /* the next one but for a millisecond or two */
    run(t - 10U + (uint32_t)step / 10U - ms());
    from = can_bus_logged;
    u[1].phase = (unsigned)step % 10U;
    power(1, 9);
    run(2 * S);
    for (i = from; i < can_bus_logged; i++) if (can_bus_log[i].acked && above_0_a(i) && (can_bus_log[i].senders & 2U) != 0U) out++;
    CHECK(out <= 1, "step %d: %d frames with the second unit's limit", step, out);
    CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "step %d: both know", step);
  }
}

/* the unit that remains goes on with 0 A, also over an outage of the bus, until it has been quiet */
static void equal_names_until_quiet(void) {
  int from;
  twins(137, 0);
  u[1].powered = false;
  can_bus_awake(1, false);
  from = can_bus_logged;
  run(70 * S);
  can_bus_awake(VEHICLE, false);
  run(70 * S);
  CHECK(units[0]->alone(), "the bus is gone, with the supply permitted");
  can_bus_awake(VEHICLE, true);
  run(2 * S);
  CHECK(units[0]->duplicate(0), "still 0 A");
  LAST_IS(from, 0, ID_LIMITS(0x82), NO_AMPS);
  supply(0, 0, 0);
  run(62 * S);
  CHECK(!units[0]->sending(), "quiet");
  supply(0, 0, 16);
  run(500);
  CHECK(units[0]->duplicate(0), "it looks for the other unit first");
  LAST_IS(from, 0, ID_LIMITS(0x82), NO_AMPS);
  run(1000);
  CHECK(!units[0]->duplicate(0), "nobody there: normal again");
  LAST_IS(from, 0, ID_LIMITS(0x82), "0001000100010001");
}

/* an equal NAME concerns its inlet only, and different serial numbers none */
static void equal_name_at_inlet_b(void) {
  int from, i;
  begin(2);
  power(0, 10);
  power(1, 11);
  supply(2, 0, 16);
  supply(2, 1, 32);
  run(3 * S);
  for (i = 0; i < 3; i++) CHECK(!units[i]->duplicate(0) && !units[i]->duplicate(1), "three units, three serial numbers");
  from = can_bus_logged;
  put(VEHICLE, ID_CLAIM(0x90), "0900A0AA08560080");            /* unit 2, inlet B: serial number 9, function instance 1 */
  run(300);
  CHECK(!units[2]->duplicate(0) && units[2]->duplicate(1), "inlet B alone");
  LAST_IS(from, 2, ID_LIMITS(units[2]->address(0)), "0001000100010001");
  LAST_IS(from, 2, ID_LIMITS(units[2]->address(1)), NO_AMPS);
  CHECK(!units[0]->duplicate(0) && !units[1]->duplicate(0), "and no other unit");
}

/* ---- the VIN ----------------------------------------------------------------------------------------------------------------- */

#define VIN_18 "TESTVEHICLE000017*"

/* A unit of the vehicle that answers a request for the VIN with `text`: up to 8 bytes at once in one frame, filled with FF; more as a broadcast in packets,
   `gap` ms apart, announced `wait` ms after the request. */
typedef struct {
  int node;
  uint8_t sa;
  const char *text;
  uint32_t gap, wait;
  int skip, twice;               /* leave this packet out, or send it twice; 0: none */
  int runs;                      /* requests it has heard so far */
  int deaf;                      /* it does not answer the first so many */
  int only_bad;                  /* this many answers are spoilt by `skip` and `twice` */
  int packet;                    /* the next one, 0 while idle */
  uint32_t next;
  bool announce;                 /* the announcement is still to come */
} answerer_t;
#define ANSWERERS 3
static answerer_t answerers[ANSWERERS];

static void send_long(answerer_t *a) {
  hal_can_frame_t f;
  int size = (int)strlen(a->text), packets = (size + 6) / 7, i;
  bool bad = a->runs <= a->only_bad;
  memset(&f, 0xFF, sizeof f);
  f.extended = true;
  f.dlc = 8;
  if (a->packet == 0 || (int32_t)(ms() - a->next) < 0) return;
  if (a->announce) {
    f = frame(ID_LONG(a->sa), true, "20000000FFECFE00");
    f.data[1] = (uint8_t)size;
    f.data[3] = (uint8_t)packets;
    can_bus_send(a->node, &f);
    a->announce = false;
    a->next = ms() + a->gap;
    return;
  }
  if (bad && a->packet == a->skip) a->packet++;
  f.id = ID_PACKET(a->sa);
  f.data[0] = (uint8_t)a->packet;
  for (i = 0; i < 7 && 7 * (a->packet - 1) + i < size; i++) f.data[i + 1] = (uint8_t)a->text[7 * (a->packet - 1) + i];
  if (a->packet <= packets) can_bus_send(a->node, &f);
  if (bad && a->packet == a->twice) can_bus_send(a->node, &f);
  a->next = ms() + a->gap;
  if (++a->packet > packets) a->packet = 0;
}

static void answer_vin(void) {
  hal_can_frame_t f;
  int i;
  for (i = 0; i < ANSWERERS; i++) {
    answerer_t *a = &answerers[i];
    if (!a->text) continue;
    while (can_bus_receive(a->node, &f)) {
      if ((f.id & 0x1FFFFF00UL) != 0x18EAFF00UL || memcmp(f.data, "\xEC\xFE\x00", 3) != 0) continue;
      if (++a->runs <= a->deaf) continue;
      if (strlen(a->text) <= 8U) {
        f = frame(ID_VIN(a->sa), true, "FFFFFFFFFFFFFFFF");
        memcpy(f.data, a->text, strlen(a->text));
        can_bus_send(a->node, &f);
        continue;
      }
      a->packet = 1;
      a->announce = true;
      a->next = ms() + a->wait;
    }
    send_long(a);
  }
}

static void answerer(int i, int node, uint8_t sa, const char *text, uint32_t gap) {
  memset(&answerers[i], 0, sizeof answerers[i]);
  answerers[i].node = node;
  answerers[i].sa = sa;
  answerers[i].text = text;
  answerers[i].gap = gap;
  vehicle = answer_vin;
}

static void want_vin(int unit, int ch) {
  memset(&vin[unit][ch], 0, sizeof vin[unit][ch]);
  vin[unit][ch].wanted = true;
}

static void check_vin(int unit, int ch, const char *text) {
  CHECK(vin[unit][ch].set == 1 && vin[unit][ch].unavailable == 0, "one result, a VIN: %d, %d", vin[unit][ch].set, vin[unit][ch].unavailable);
  CHECK(strcmp(vin[unit][ch].text, text) == 0, "'%s'", vin[unit][ch].text);
}

static void check_no_vin(int unit, int ch) {
  CHECK(vin[unit][ch].set == 0 && vin[unit][ch].unavailable == 1, "one result, no VIN: %d, %d %s", vin[unit][ch].set, vin[unit][ch].unavailable, vin[unit][ch].text);
}

static void vin_in_packets(void) {
  uint32_t t;
  int from;
  begin(0);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  from = can_bus_logged;
  want_vin(0, 0);
  run(6 * S);
  check_vin(0, 0, "TESTVEHI");                                 /* masked */
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 1 && bytes_are(find(from, 0, ID_REQUEST(255, 0x82)), "ECFE00"), "one request, to all");
  CHECK(heard_n == 0, "the VIN does not go to j1939_rx.c");
  t = ms();
  want_vin(0, 0);                                              /* the next session */
  run(6 * S);
  check_vin(0, 0, "TESTVEHI");
  CHECK(vin[0][0].at - t < 200U, "after %u ms", vin[0][0].at - t);
  begin(3);
  want_vin(3, 0);
  run(6 * S);
  check_vin(3, 0, "TESTVEHICLE000017");                        /* the build that passes on all of it, without the '*' */
}

/* 201 bytes: 17 characters are there after three packets, however slowly the rest comes */
static void vin_of_201_bytes(void) {
  static const uint32_t speeds[] = { 5, 50, 200 };
  static char text[202];
  size_t i;
  uint32_t t;
  memset(text, 'X', 201);
  memcpy(text, VIN_18, 18);
  begin(3);
  for (i = 0; i < 3U; i++) {
    answerer(0, VEHICLE, 0x31, text, speeds[i]);
    want_vin(3, 0);
    t = ms();
    run(8 * S);
    check_vin(3, 0, "TESTVEHICLE000017");
    CHECK(vin[3][0].at - t <= 4U * speeds[i] + 20U, "after %u ms", vin[3][0].at - t);
  }
}

static void vin_in_one_frame(void) {
  static const struct { const char *hex; const char *text; } frames[] = {
    { "5445535456454849", "TESTVEHI" }, { "2130413961397E2B", NULL }, { "3041394142435A39", "0A9ABCZ9" }, { "3030303030303030", NULL },
    { "3030303030303031", "00000001" }, { "3130303030303030", "10000000" }, { "5858585858585858", NULL }, { "544553545645486A", NULL },
    { "2F45535456454849", NULL }, { "543A535456454849", NULL }, { "5445405456454849", NULL }, { "5445535B56454849", NULL },
    { "2020202020202020", NULL }, { "2041424344454647", NULL }, { "4142434445464720", NULL }, { "4142434445464700", NULL },
    { "545354564548492A", NULL }, { "54535456454849FF", NULL }, { "2A53545645484954", NULL }, { "545345561F454849", NULL },
    { "545345567F454849", NULL }, { "5453455680454849", NULL }, { "FFFFFFFFFFFFFFFF", NULL }, { "54534556", NULL }, { "", NULL },
  };
  size_t i;
  begin(3);
  for (i = 0; i < sizeof frames / sizeof frames[0]; i++) {
    want_vin(3, 0);
    run(100);
    CHECK(vin[3][0].wanted, "it waits");
    put(VEHICLE, ID_VIN(0x31), frames[i].hex);
    run(5);
    CHECK(vin[3][0].wanted == (frames[i].text == NULL), "%s", frames[i].hex);
    put(VEHICLE, ID_VIN(0x32), "4142434445464748");            /* it counts if the first one was of no use, and is too late if not */
    run(200);
    check_vin(3, 0, frames[i].text ? frames[i].text : "ABCDEFGH");
  }
}

/* where the VIN ends in a long message */
static void vin_ends(void) {
  static const struct { const char *text, *want; } texts[] = {
    { "ABCDEFGHI*", "ABCDEFGHI" }, { "ABCDEFGH*XYZ", "ABCDEFGH" }, { "ABCDEFGHIJ", "ABCDEFGHIJ" }, { "ABCDEFGHIJKLMNOPQ", "ABCDEFGHIJKLMNOPQ" },
    { "ABCDEFGHIJKLMNOPQRSTUV", "ABCDEFGHIJKLMNOPQ" }, { "ABCDEFGHIJKLMNOP*", "ABCDEFGHIJKLMNOP" }, { "ABCDEFGHI\xFF\xFF", "ABCDEFGHI" },
    { "ABCDEFGHIJ       ", "ABCDEFGHIJ" }, { "ABCDEFGH IJKLMNOP", "ABCDEFGH" }, { "                 ", NULL }, { "ABCDEFG*IJKL", NULL },
    { "*ABCDEFGHIJKL", NULL }, { "ABCDEFGHIJKLM\tOP", NULL }, { "ABCDEFGHijkl-_./", "ABCDEFGHijkl-_./" }, { "11111112", "11111112" },
    { "111111111112", NULL }, { "NOT_PROGRAMMED", NULL }, { "UNKNOWN_VIN", NULL },
  };
  size_t i;
  begin(3);
  for (i = 0; i < sizeof texts / sizeof texts[0]; i++) {
    answerer(0, VEHICLE, 0x31, texts[i].text, 20);
    want_vin(3, 0);
    run(S);
    CHECK(vin[3][0].wanted == (texts[i].want == NULL), "%s", texts[i].text);
    run(4 * S);
    if (texts[i].want) check_vin(3, 0, texts[i].want);
    else check_no_vin(3, 0);
    CHECK(answerers[0].runs == (texts[i].want ? 1 : 3), "%s: %d requests", texts[i].text, answerers[0].runs);
  }
  want_vin(3, 0);                                              /* 00 ends it too; a C string cannot hold it */
  vehicle = NULL;
  run(100);
  put(VEHICLE, ID_LONG(0x31), "200E0002FFECFE00");
  run(5);
  put(VEHICLE, ID_PACKET(0x31), "0141424344454647");
  run(5);
  put(VEHICLE, ID_PACKET(0x31), "0248494A00000000");
  run(5);
  check_vin(3, 0, "ABCDEFGHIJ");
}

/* Answers that are of no use, from units that were never programmed, beside the unit that has the VIN: every time the session gets the VIN. For the unit with
   one inlet and for the one with two. */
static void vins_wanted(int unit, bool want) {
  int ch;
  for (ch = 0; ch < units[unit]->inlets; ch++) {
    if (want) want_vin(unit, ch);
    else check_vin(unit, ch, unit == 3 ? "TESTVEHICLE000017" : "TESTVEHI");
  }
}

static void unusable_answers(int unit) {
  static const char *const useless[] = { "", "*", "        ", "SHORT", "SHORT*AND*MORE*OF*IT", "                    ", "AB\tDEFGHIJKLMNOPQRST",
    "00000000000000000", "XXXXXXXXXXXXXXXXX", "-----------------", "?????????????????", "#################", ".................", "NOT_PROGRAMMED", "UNKNOWN_VIN",
    "not programmed at all", "TESTVEHi000000017*" };
  size_t i;
  begin(unit);
  wake(OTHER);
  wake(OTHER + 1);
  for (i = 0; i < sizeof useless / sizeof useless[0]; i++) {
    bool is_long = strlen(useless[i]) > 8U;
    uint32_t t;
    memset(answerers, 0, sizeof answerers);
    answerer(0, VEHICLE, 0x31, useless[i], 50);
    answerer(1, OTHER, 0x32, VIN_18, 50);
    answerers[1].wait = 20;                                    /* announced while a useless broadcast runs, or after a useless frame */
    vins_wanted(unit, true);
    t = ms();
    run(3 * S);
    vins_wanted(unit, false);
    CHECK(vin[unit][0].at - t < (is_long ? 1600U : 300U), "'%s': after %u ms", useless[i], vin[unit][0].at - t);
    CHECK(answerers[1].runs <= (is_long ? 2 : 1) * units[unit]->inlets, "'%s': %d requests", useless[i], answerers[1].runs);
    vins_wanted(unit, true);                                   /* the next session: the useless unit has to give way at once */
    t = ms();
    run(3 * S);
    vins_wanted(unit, false);
    CHECK(vin[unit][0].at - t < 300U, "'%s': the next time after %u ms", useless[i], vin[unit][0].at - t);
  }
  /* two units with useless broadcasts, both faster than the good one: it is the third try */
  memset(answerers, 0, sizeof answerers);
  answerer(0, VEHICLE, 0x41, "SHORT*AND*MORE*OF*IT", 50);
  answerer(1, OTHER, 0x42, "                    ", 50);
  answerers[1].wait = 10;
  answerer(2, OTHER + 1, 0x43, VIN_18, 50);
  answerers[2].wait = 20;
  vins_wanted(unit, true);
  run(5 * S);
  vins_wanted(unit, false);
  /* the good unit has failed once, and a useless one afterwards: the useless one, although faster, does not win every try */
  memset(answerers, 0, sizeof answerers);
  answerer(1, OTHER, 0x47, VIN_18, 50);
  answerers[1].skip = 2;
  answerers[1].only_bad = units[unit]->inlets;                 /* its first answer */
  vins_wanted(unit, true);
  run(S);
  answerer(0, VEHICLE, 0x46, "SHORT*AND*MORE*OF*IT", 50);
  answerers[1].wait = 20;
  run(4 * S);
  vins_wanted(unit, false);
  /* a useless one comes in complete, then the good one fails twice: it is still followed in the third try */
  memset(answerers, 0, sizeof answerers);
  answerer(0, VEHICLE, 0x48, "SHORT*AND*MORE*OF*IT", 50);
  answerer(1, OTHER, 0x49, VIN_18, 50);
  answerers[1].wait = 20;
  answerers[1].skip = 2;
  answerers[1].only_bad = 2 * units[unit]->inlets;
  vins_wanted(unit, true);
  run(5 * S);
  vins_wanted(unit, false);
  /* the useless one has come in complete once and fails later: it is still the one that gives way */
  memset(answerers, 0, sizeof answerers);
  answerer(0, VEHICLE, 0x4A, "SHORT*AND*MORE*OF*IT", 50);
  for (i = 0; i < 2; i++) {
    int ch;
    for (ch = 0; ch < units[unit]->inlets; ch++) want_vin(unit, ch);
    run(6 * S);
    for (ch = 0; ch < units[unit]->inlets; ch++) check_no_vin(unit, ch);
    answerers[0].skip = 2;
    answerers[0].only_bad = 99;
  }
  answerers[0].skip = 0;
  answerer(1, OTHER, 0x4B, VIN_18, 50);
  answerers[1].deaf = 99;
  run(10);                                                     /* the old requests that it has not read yet */
  answerers[1].runs = answerers[1].deaf = 0;
  answerers[1].wait = 20;
  answerers[1].skip = 2;
  answerers[1].only_bad = units[unit]->inlets;
  vins_wanted(unit, true);
  {
    uint32_t t = ms();
    run(5 * S);
    vins_wanted(unit, false);
    CHECK(vin[unit][0].at - t < 1800U, "the second try: after %u ms", vin[unit][0].at - t);
  }
  /* both have only failed: the one that failed later gives way. Here it would fail for ever, and the other one has the VIN at the third try */
  memset(answerers, 0, sizeof answerers);
  answerer(0, VEHICLE, 0x4C, VIN_18, 50);
  answerers[0].skip = 2;
  answerers[0].only_bad = units[unit]->inlets;
  answerer(1, OTHER, 0x4D, "ANOTHERNUMBER0002*", 50);
  answerers[1].wait = 20;
  answerers[1].skip = 2;
  answerers[1].only_bad = 99;
  vins_wanted(unit, true);
  run(5 * S);
  vins_wanted(unit, false);
  /* the good unit answers only the last try, slowly: its broadcast runs when the three tries are over, and may end within the 5 s */
  memset(answerers, 0, sizeof answerers);
  answerer(0, VEHICLE, 0x44, "*", 50);
  answerer(1, OTHER, 0x45, VIN_18, 700);
  answerers[1].deaf = 2 * units[unit]->inlets;
  vins_wanted(unit, true);
  run(4 * S);
  CHECK(vin[unit][0].wanted, "4 s: the broadcast still runs");
  run(S);
  vins_wanted(unit, false);
}

static void vin_beside_useless_answers(void) { unusable_answers(3); }
static void vin_beside_useless_answers_two_inlets(void) { unusable_answers(2); }

/* The sessions come and go: the first request of one is at least 1 s after the last one of the session before, in each inlet on its own. */
static void vin_wanted_on_and_off(void) {
  int ch, i, from;
  uint32_t t;
  can_bus_reset();
  begin(2);
  vehicle = talking_vehicle;
  for (ch = 0; ch < 2; ch++) supply(2, ch, 16);
  want_vin(2, 0);
  run(5);
  CHECK(count(0, 2, ID_REQUEST(255, 0x82)) == 1, "the first request after power-up is not delayed");
  vin[2][0].wanted = false;
  run(1500);
  from = can_bus_logged;
  for (t = 0; t < 10U * S; t++) {
    if (t % 40U == 0U) for (ch = 0; ch < 2; ch++) want_vin(2, ch);
    if (t % 40U == 20U) for (ch = 0; ch < 2; ch++) vin[2][ch].wanted = false;
    if (t % 300U == 0U) supply(2, 0, (uint8_t)(10U + t % 7U));
    run(1);
  }
  for (ch = 0; ch < 2; ch++) {
    uint32_t id = ID_REQUEST(255, 0x82U + (uint32_t)ch);
    double before = -1.0;
    CHECK(count(from, 2, id) >= 9 && count(from, 2, id) <= 10, "inlet %d: %d requests in 10 s", ch, count(from, 2, id));
    for (i = from; i < can_bus_logged; i++) {
      if (can_bus_log[i].frame.id != id) continue;
      CHECK(before < 0.0 || at_ms(i) - before >= 998.0, "inlet %d: %.1f ms between two requests", ch, at_ms(i) - before);
      before = at_ms(i);
    }
    gaps(from, 2, ID_LIMITS(0x82U + (uint32_t)ch));
    CHECK(longest <= 110.0, "inlet %d: the limits stay on time: %.1f ms", ch, longest);
  }
  run(2 * S);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);                      /* unplugged and plugged in again within 0.3 s, before the first session has its VIN or after it */
  for (i = 0; i < 2; i++) {
    double asked;
    from = can_bus_logged;
    want_vin(2, 0);
    run(i ? 400 : 60);
    CHECK(vin[2][0].wanted == !i, "session 1");
    vin[2][0].wanted = false;
    run(300);
    want_vin(2, 0);
    t = ms();
    run(4900);
    check_vin(2, 0, "TESTVEHI");
    asked = at_ms(find(from, 2, ID_REQUEST(255, 0x82)));
    CHECK(count(from, 2, ID_REQUEST(255, 0x82)) == 2 && at_ms(last(from, 2, ID_REQUEST(255, 0x82))) - asked >= 998.0, "%s: the next session asks %.1f ms after the first",
          i ? "with a VIN" : "without a VIN yet", at_ms(last(from, 2, ID_REQUEST(255, 0x82))) - asked);
    CHECK(vin[2][0].at - t <= 1000U, "found %u ms after the new session began", vin[2][0].at - t);
  }
  for (t = 64900; t < 66700U; t += 599U) {                     /* the time of the last request has 16 bits: a session long after it does not wait */
    want_vin(2, 0);
    run(5 * S);
    vin[2][0].wanted = false;
    run(t - 5U * S);
    from = can_bus_logged;
    want_vin(2, 0);
    run(5);
    CHECK(count(from, 2, ID_REQUEST(255, 0x82)) == 1, "%u ms later: at once", t);
    vin[2][0].wanted = false;
    run(2 * S);
    can_bus_log_clear();
  }
  answerers[0].text = NULL;                                    /* nobody answers any more */
  vehicle = talking_vehicle;
  want_vin(2, 0);                                              /* each inlet has its own time: a request of A does not hold up B, and A still waits */
  run(20);
  vin[2][0].wanted = false;
  run(80);
  from = can_bus_logged;
  want_vin(2, 0);
  want_vin(2, 1);
  run(20);
  CHECK(count(from, 2, ID_REQUEST(255, 0x82)) == 0 && count(from, 2, ID_REQUEST(255, 0x83)) == 1, "B asks at once, A waits: %d, %d",
        count(from, 2, ID_REQUEST(255, 0x82)), count(from, 2, ID_REQUEST(255, 0x83)));
  vin[2][0].wanted = vin[2][1].wanted = false;
  run(2 * S);
  want_vin(2, 0);                                              /* a session that has sent no request says nothing about the time of the last one */
  run(20);
  vin[2][0].wanted = false;
  run(65536U + 200U);
  can_bus_buffers(2, 0);
  want_vin(2, 0);
  run(20);
  vin[2][0].wanted = false;
  run(20);
  can_bus_buffers(2, 3);
  from = can_bus_logged;
  want_vin(2, 0);
  run(20);
  CHECK(count(from, 2, ID_REQUEST(255, 0x82)) == 1, "at once");
}

/* nobody has a VIN: one result, 1.25 s after the third request */
static void vin_only_useless_answers(void) {
  int unit, ch;
  uint32_t t;
  for (unit = 2; unit <= 3; unit++) {
    can_bus_reset();
    u[2].powered = u[3].powered = false;
    vehicle = NULL;
    begin(unit);
    wake(OTHER);
    memset(answerers, 0, sizeof answerers);
    answerer(0, VEHICLE, 0x31, "*", 50);
    answerer(1, OTHER, 0x32, "                    ", 50);
    for (ch = 0; ch < units[unit]->inlets; ch++) want_vin(unit, ch);
    t = ms();
    run(6 * S);
    for (ch = 0; ch < units[unit]->inlets; ch++) {
      check_no_vin(unit, ch);
      CHECK(vin[unit][ch].at - t >= 3700U && vin[unit][ch].at - t <= 4000U, "after %u ms", vin[unit][ch].at - t);
    }
    CHECK(answerers[0].runs == 3 * units[unit]->inlets, "three requests of each inlet: %d", answerers[0].runs);
  }
}

/* a packet that is missing, comes twice, or comes too late spoils the message; the request is made again, and its answer counts */
static void vin_with_bad_packets(void) {
  int kind;
  begin(0);
  for (kind = 0; kind < 4; kind++) {
    answerer(0, VEHICLE, 0x31, VIN_18, kind == 3 ? 800 : 50);
    if (kind == 0) answerers[0].skip = 2;
    if (kind == 1) answerers[0].twice = 1;
    if (kind == 2) answerers[0].skip = 1;
    answerers[0].only_bad = 1;
    want_vin(0, 0);
    run(1200);
    CHECK(vin[0][0].wanted, "the first answer is no good (%d)", kind);
    answerers[0].gap = 50;
    run(1500);
    check_vin(0, 0, "TESTVEHI");
    CHECK(answerers[0].runs == 2, "from the second request: %d", answerers[0].runs);
  }
  answerer(0, VEHICLE, 0x31, VIN_18, 740);                     /* slow, but not too late */
  want_vin(0, 0);
  run(4 * S);
  check_vin(0, 0, "TESTVEHI");
  CHECK(answerers[0].runs == 1, "a packet every 740 ms is still in time");
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  answerers[0].skip = 3;
  answerers[0].only_bad = 99;
  want_vin(0, 0);
  run(6 * S);
  check_no_vin(0, 0);
  CHECK(answerers[0].runs == 3, "after three tries: %d", answerers[0].runs);
}

/* two units answer the same request at the same time: the packets come mixed, and the first announcement counts */
static void vin_from_two_units(void) {
  begin(3);
  wake(OTHER);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  answerer(1, OTHER, 0x32, "ANOTHERNUMBER0002*", 50);
  want_vin(3, 0);
  run(2 * S);
  check_vin(3, 0, "TESTVEHICLE000017");
  answerers[0].skip = 2;                                       /* the first one fails: the other one's is not picked up in the middle, but in the next try */
  answerers[0].only_bad = 99;
  answerers[0].runs = answerers[1].runs = 0;
  want_vin(3, 0);
  run(6 * S);
  check_vin(3, 0, "ANOTHERNUMBER0002");
  CHECK(answerers[1].runs == 2, "in the second try: %d", answerers[1].runs);
  answerers[0].text = NULL;                                    /* the first one is silent: the other one counts */
  want_vin(3, 0);
  run(2 * S);
  check_vin(3, 0, "ANOTHERNUMBER0002");
}

/* requests of unit 3 for one number, from an entry of the log on; `first`: the entry of the first */
static int requests_for(int from, uint8_t low, uint8_t middle, int *first) {
  int i, n = 0;
  *first = -1;
  for (i = from; i < can_bus_logged; i++) {
    const hal_can_frame_t *f = &can_bus_log[i].frame;
    if (can_bus_log[i].sender != 3 || f->id != ID_REQUEST(255, 0x82) || f->data[0] != low || f->data[1] != middle) continue;
    if (n++ == 0) *first = i;
  }
  return n;
}

/* the VIN from one unit and the state of health from another, both in packets: one request each, because the second goes out when the first is settled */
static int health_looked, health_step;
static void answer_vin_and_health(void) {
  static const char *const TEXT[3] = { "200A0002FF5EFC00", "01C8FFFFFFFFFFFF", "02FFFFFFFFFFFFFF" };
  answer_vin();
  for (; health_looked < can_bus_logged; health_looked++) {
    const hal_can_frame_t *f = &can_bus_log[health_looked].frame;
    if (can_bus_log[health_looked].sender == 3 && f->id == ID_REQUEST(255, 0x82) && f->data[0] == 0x5E && f->data[1] == 0xFC) health_step = 1;
  }
  if (health_step >= 20 && health_step % 60 == 20 && health_step / 60 < 3) put(OTHER, health_step < 60 ? ID_LONG(0x32) : ID_PACKET(0x32), TEXT[health_step / 60]);
  if (health_step) health_step++;
}
static void vin_and_health_from_two_units(void) {
  int from, vin_at, health_at;
  begin(3);
  wake(OTHER);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  health_looked = from = can_bus_logged;
  health_step = 0;
  vehicle = answer_vin_and_health;
  supply(3, 0, 32);
  want_vin(3, 0);
  run(8 * S);
  check_vin(3, 0, "TESTVEHICLE000017");
  CHECK(requests_for(from, 0xEC, 0xFE, &vin_at) == 1 && requests_for(from, 0x5E, 0xFC, &health_at) == 1 && vin_at < health_at, "one request each, the VIN's first: %d and %d", requests_for(from, 0xEC, 0xFE, &vin_at),
        requests_for(from, 0x5E, 0xFC, &health_at));
}

/* the vehicle has just fallen asleep: the unit still takes it for awake, and its tries go to a bus on which nobody acknowledges. 30 s later the vehicle wakes */
static void health_of_a_vehicle_just_asleep(void) {
  int from, at;
  begin(3);
  can_bus_awake(VEHICLE, false);
  supply(3, 0, 0);
  status[3][0].connector = LINCP_CONNECTOR_IN;
  run(30 * S);
  can_bus_awake(VEHICLE, true);
  put(VEHICLE, ANY_MESSAGE | 0x31U, "0000000000000000");
  run(1);
  from = can_bus_logged;
  run(65 * S);
  CHECK(requests_for(from, 0x5E, 0xFC, &at) >= 1, "the state of health is not asked for after the vehicle has woken");
}

/* a session begins while the vehicle sleeps, and nobody hears the unit; after 70 s the vehicle wakes, in the same session */
static void health_of_a_vehicle_that_wakes_late(void) {
  int from, at;
  begin(3);
  run(121 * S);
  can_bus_awake(VEHICLE, false);
  from = can_bus_logged;
  supply(3, 0, 0);
  status[3][0].connector = LINCP_CONNECTOR_IN;
  run(70 * S);
  CHECK(requests_for(from, 0x5E, 0xFC, &at) == 0, "a request that nobody can hear");
  can_bus_awake(VEHICLE, true);
  put(VEHICLE, ANY_MESSAGE | 0x31U, "0000000000000000");
  run(5 * S);
  CHECK(requests_for(from, 0x5E, 0xFC, &at) >= 1, "the state of health is not asked for after the vehicle has woken");
  run(80 * S);
  CHECK(requests_for(from, 0x5E, 0xFC, &at) == 3 && !units[3]->sending(), "one request with three tries, and then quiet, because the vehicle says nothing more: %d", requests_for(from, 0x5E, 0xFC, &at));
}

/* a broadcast of the VIN by hand, with other frames between its packets */
static void vin_between_other_packets(void) {
  int from, i;
  begin(3);
  wake(OTHER);
  want_vin(3, 0);
  run(20);
  from = can_bus_logged;
  put(VEHICLE, ID_LONG(0x31), "20120003FFECFE00");
  run(2);
  put(VEHICLE, 0x1CEC8231UL, "101E0005FFECFE00");              /* the same unit opens a session with us: an abort, and the broadcast goes on */
  put(OTHER, ID_LONG(0x32), "200A0002FFCAFE00");               /* another unit broadcasts something else */
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0154455354564548");
  put(OTHER, ID_PACKET(0x32), "0111111111111111");
  run(2);
  put(VEHICLE, 0x1CEB8231UL, "0199999999999999");              /* packets to us alone */
  run(2);
  put(VEHICLE, 0x1CEB8231UL, "0299999999999999");
  put(OTHER, ID_PACKET(0x32), "02111111FFFFFFFF");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0249434C45303030");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "033031372AFFFFFF");
  run(2);
  check_vin(3, 0, "TESTVEHICLE000017");
  CHECK(count(from, 3, 0x1CEC3182UL) == 1 && bytes_are(find(from, 3, 0x1CEC3182UL), "FF02FFFFFFECFE00"), "one abort, for the session with us");

  run(S);                                                      /* a new session asks 1 s after the last one at the earliest */
  want_vin(3, 0);                                              /* the same unit announces it again: that ends the first */
  run(20);
  put(VEHICLE, ID_LONG(0x31), "20120003FFECFE00");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0158585858585858");
  run(2);
  put(VEHICLE, ID_LONG(0x31), "20120003FFECFE00");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0154455354564548");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0249434C45303030");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "033031372AFFFFFF");
  run(2);
  check_vin(3, 0, "TESTVEHICLE000017");

  run(S);
  want_vin(3, 0);                                              /* and so does something else from it */
  run(20);
  put(VEHICLE, ID_LONG(0x31), "20120003FFECFE00");
  run(2);
  put(VEHICLE, ID_LONG(0x31), "20120003FFCAFE00");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0154455354564548");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "0249434C45303030");
  run(2);
  put(VEHICLE, ID_PACKET(0x31), "033031372AFFFFFF");
  run(5);
  CHECK(vin[3][0].wanted, "the packets belong to the other message");

  run(1300);                                                   /* a frame of another unit has the VIN before the broadcast is over: that says nothing against it */
  put(VEHICLE, ID_LONG(0x51), "20120003FFECFE00");
  run(2);
  put(VEHICLE, ID_VIN(0x52), "4142434445464748");
  run(2);
  check_vin(3, 0, "ABCDEFGH");
  for (i = 0; i < 2; i++) {
    put(VEHICLE, ID_PACKET(0x51), "0154455354564548");
    run(2);
    put(VEHICLE, ID_PACKET(0x51), "0249434C45303030");
    run(2);
    put(VEHICLE, ID_PACKET(0x51), "033031372AFFFFFF");
    run(2);
    if (i == 1) break;
    run(S);
    want_vin(3, 0);                                            /* the next time it does not have to give way */
    run(20);
    put(VEHICLE, ID_LONG(0x51), "20120003FFECFE00");
    run(2);
    put(VEHICLE, ID_LONG(0x53), "20120003FFECFE00");
    run(2);
  }
  check_vin(3, 0, "TESTVEHICLE000017");
}

static void vin_never_comes(void) {
  uint32_t t;
  int from;
  begin(0);
  from = can_bus_logged;
  want_vin(0, 0);
  t = ms();
  run(10 * S);
  check_no_vin(0, 0);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 3, "three tries");
  CHECK(vin[0][0].at - t >= 3700U && vin[0][0].at - t <= 5001U, "given up after %u ms", vin[0][0].at - t);
  put(VEHICLE, ID_VIN(0x31), "5445535456454849");
  run(100);
  check_no_vin(0, 0);                                          /* a late one is ignored */

  run(61 * S);                                                 /* the vehicle sleeps, and sending is off */
  CHECK(!units[0]->sending(), "quiet");
  can_bus_awake(VEHICLE, false);
  from = can_bus_logged;
  want_vin(0, 0);
  t = ms();
  run(2 * S);
  CHECK(units[0]->sending() && can_bus_logged > from, "the session starts it");
  run(8 * S);
  check_no_vin(0, 0);
  CHECK(vin[0][0].at - t >= 4999U && vin[0][0].at - t <= 5001U, "nobody there: given up after %u ms", vin[0][0].at - t);

  want_vin(0, 0);                                              /* it wakes up in time */
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  run(3 * S);
  can_bus_awake(VEHICLE, true);
  run(5 * S);
  check_vin(0, 0, "TESTVEHI");
}

/* a session wants the VIN just before the bus is given up for gone: one result, and none when the bus is back */
static void vin_while_the_bus_goes(void) {
  begin(0);
  supply(0, 0, 32);
  run(S);
  can_bus_awake(VEHICLE, false);
  run(58 * S);
  want_vin(0, 0);
  run(S);
  CHECK(vin[0][0].wanted && !units[0]->alone(), "it waits");
  run(10 * S);
  CHECK(units[0]->alone(), "the bus is gone");
  check_no_vin(0, 0);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  can_bus_awake(VEHICLE, true);
  run(10 * S);
  check_no_vin(0, 0);
  CHECK(answerers[0].runs == 0, "it is not requested any more");
  want_vin(0, 0);
  run(2 * S);
  check_vin(0, 0, "TESTVEHI");                                 /* the next session */

  can_bus_awake(VEHICLE, false);                               /* gone again; a session begins 1 s before the first minute alone is over */
  while (!units[0]->alone() && units[0]->sending()) run(1);
  run(59 * S);
  want_vin(0, 0);
  run(2 * S);
  CHECK(vin[0][0].wanted, "the end of that minute does not end its wait");
  can_bus_awake(VEHICLE, true);
  run(2 * S);
  check_vin(0, 0, "TESTVEHI");
}

/* the session ends, or the layer does not take the result */
static void vin_sessions(void) {
  int from;
  begin(0);
  want_vin(0, 0);
  run(500);
  vin[0][0].wanted = false;                                    /* the connector has gone */
  run(5);
  from = can_bus_logged;
  run(3 * S);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 0, "no further request for a session that is over");
  put(VEHICLE, ID_VIN(0x31), "5445535456454849");
  run(100);
  CHECK(vin[0][0].set == 0 && vin[0][0].unavailable == 0, "and no result");
  want_vin(0, 0);
  run(100);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 1, "the next session asks at once");
  vin[0][0].refuses = true;
  put(VEHICLE, ID_VIN(0x31), "5445535456454849");
  run(10 * S);
  check_no_vin(0, 0);                                          /* not taken: the session is told that there is none */
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 1, "without another request");
}

static void vin_for_two_inlets(void) {
  begin(2);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  want_vin(2, 0);
  want_vin(2, 1);
  run(2 * S);
  check_vin(2, 0, "TESTVEHI");
  check_vin(2, 1, "TESTVEHI");
  want_vin(2, 1);
  vin[2][0].set = 0;
  run(2 * S);
  check_vin(2, 1, "TESTVEHI");
  CHECK(vin[2][0].set == 0, "a session of B is none of A");
}

/* ---- a long random run ---------------------------------------------------------------------------------------------------------- */

static uint32_t dice;
static uint32_t roll(uint32_t n) {
  dice = dice * 1103515245U + 12345U;
  return (dice >> 8) % n;
}

#define RUN_S 240U
#define ONE_UNIT_RUN_S 360U      /* long enough for both silences: the bus gone in the middle of a charge, and at the end nothing for two minutes */
#define NOTHING_S 120U
#define HISTORY 32               /* ms of status kept */
#define RANDOM_UNITS 4           /* units 0 to 3 */

typedef struct {
  uint8_t amps[HISTORY][4];      /* the limit the status allowed, by the millisecond */
  uint8_t after[HISTORY][4];     /* the same after a pass in which a duplicate has ended: the status may change before the next millisecond. Otherwise 0 */
  uint8_t allowed_now[4];        /* at the last check, and since when it has been the same */
  uint32_t same_since;
  uint8_t on_bus[4];             /* the last limit that got through */
  bool seen;
  bool wanted;
  uint32_t wanted_at;
  uint8_t sa;                    /* the address, and when its claim got through; 0: it has not */
  double claimed;
  bool duplicate;                /* reported at the last check */
  uint32_t look_from;            /* the last plug-in or start of sending: a duplicate can end 1.3 s later at the earliest */
  uint8_t old_sa;                /* the address before, and until when a frame of it may have begun: one on the wire still ends */
  uint32_t old_until;
  uint32_t claimed_since;        /* address state CLAIMED without a break */
} watch_t;
static watch_t watch[RANDOM_UNITS][2];
static uint16_t rx_seen[RANDOM_UNITS], tx_seen[RANDOM_UNITS], off_seen[RANDOM_UNITS];
static uint32_t reason_at[RANDOM_UNITS];   /* the last event that keeps sending going */
static bool was_sending[RANDOM_UNITS], was_alone[RANDOM_UNITS], was_permitted[RANDOM_UNITS], was_in[RANDOM_UNITS][2], was_permitted_at[RANDOM_UNITS][2];
static uint32_t permitted_since[RANDOM_UNITS], last_in[RANDOM_UNITS][2];
static uint32_t healthy_since;
static bool twin_units;          /* units 0 and 1 have one serial number */
static bool one_unit;            /* only the unit with two inlets is there: our units keep each other awake, so only then can it become quiet */
static unsigned limits_checked, quiet_seen, gone_seen, vins, none, vins_due, twins_checked, frames_checked;

/* what the vehicle's units and the bus do */
static struct { uint32_t texts_since, talk_until, silent_until, fault_until, permit_until, gone_at; bool nothing; } world;

static uint8_t allowed(int i, int ch, int contact) {
  const lincp_ev_status_t *s = &status[i][ch];
  return s->supply_permitted && !units[i]->duplicate((uint8_t)ch) && s->limit_a[contact] <= 250U ? s->limit_a[contact] : 0U;
}

static uint8_t most_allowed(const watch_t *w, uint32_t from, uint32_t to, int contact) {
  uint8_t most = 0;
  for (; (int32_t)(to - from) >= 0; from++) {
    if (w->amps[from % HISTORY][contact] > most) most = w->amps[from % HISTORY][contact];
    if (w->after[from % HISTORY][contact] > most) most = w->after[from % HISTORY][contact];
  }
  return most;
}

/* one frame, as sent by unit `i` */
static void check_frame(int k, int i) {
  const can_bus_entry_t *e = &can_bus_log[k];
  uint32_t id = e->frame.id, sa = id & 0xFFU;
  watch_t *w = NULL;
  int ch, c;
  frames_checked++;
  if ((id & 0x1FFFFF00UL) == 0x18EEFF00UL) {
    for (ch = 0; ch < units[i]->inlets; ch++) {
      w = &watch[i][ch];
      if (e->acked && w->sa == sa && w->claimed == 0.0) w->claimed = end_ms(k);
    }
    return;
  }
  for (ch = 0; ch < units[i]->inlets; ch++) {
    watch_t *of = &watch[i][ch];
    if (of->old_sa == sa && at_ms(k) < of->old_until) return;
    if (of->sa == sa) w = of;
  }
  CHECK(w && w->claimed != 0.0 && at_ms(k) - w->claimed >= 249.9, "%08lX from unit %d at %.1f ms without a claim 250 ms before", (unsigned long)id, i, at_ms(k));
  if (!w || (id & 0x1FFFFF00UL) != 0x18FAD500UL) return;
  if (e->senders != 1U << i && !e->acked) return;              /* two units have destroyed each other's frame: the log has the bytes of one */
  for (c = 0; c < 4; c++) {
    unsigned raw = e->frame.data[2 * c] + 256U * e->frame.data[2 * c + 1], begun = (unsigned)at_ms(k), ended = (unsigned)end_ms(k);
    CHECK(raw % 16U == 0U && raw / 16U <= most_allowed(w, begun < 13U ? 0U : begun - 13U, begun, c), "unit %d offers %u/16 A at %.1f ms, above the status", i, raw, at_ms(k));
    CHECK(raw / 16U <= most_allowed(w, ended < 13U ? 0U : ended - 13U, ended, c), "unit %d still offers %u/16 A at %.1f ms", i, raw, end_ms(k));
    if (e->acked) w->on_bus[c] = (uint8_t)(raw / 16U);
  }
  if (e->acked) w->seen = true;
}

/* every frame the units have put on the bus in the last millisecond */
static void check_log(void) {
  int k, i;
  for (k = 0; k < can_bus_logged; k++) {
    for (i = 0; i < RANDOM_UNITS; i++) if ((can_bus_log[k].senders & (1U << i)) != 0U) check_frame(k, i);
  }
  can_bus_log_clear();
}

static void check_unit(int i, uint32_t before) {   /* `before`: when the pass began */
  hal_can_status_t st;
  int ch, c;
  bool sending = units[i]->sending(), permitted = false;
  uint32_t t = ms();
  can_bus_status_get(i, &st);
  for (ch = 0; ch < units[i]->inlets; ch++) {
    bool in = status[i][ch].connector == LINCP_CONNECTOR_IN;
    if (in) last_in[i][ch] = t;
    else if (status[i][ch].connector != LINCP_CONNECTOR_NONE && was_in[i][ch] && t - last_in[i][ch] <= 1000U) in = true;     /* the pilot is gone for a moment */
    if (status[i][ch].supply_permitted) permitted = true;
    if (status[i][ch].supply_permitted && !was_permitted_at[i][ch]) reason_at[i] = t;
    was_permitted_at[i][ch] = status[i][ch].supply_permitted;
    if (in && !was_in[i][ch]) reason_at[i] = watch[i][ch].look_from = t;
    was_in[i][ch] = in;
  }
  if (permitted != was_permitted[i]) reason_at[i] = permitted_since[i] = t;
  if (st.rx != rx_seen[i] || (st.tx != tx_seen[i] && (permitted || was_permitted[i] || was_alone[i]))) reason_at[i] = t;
  if (sending && !was_sending[i]) reason_at[i] = t;            /* the VIN; the other reasons are above */
  /* while the supply is permitted it never stops: after 60 s without an answer it is alone. Otherwise it stops then */
  CHECK(sending || !permitted, "unit %d is quiet although its supply is permitted", i);
  CHECK(t - reason_at[i] <= 60U * S + 3U || (permitted ? units[i]->alone() : !sending), "unit %d goes on %lu ms after the last reason", i, (unsigned long)(t - reason_at[i]));
  if (permitted && t - reason_at[i] > 60U * S + 3U) gone_seen++;
  CHECK(sending || before == 0U || t - reason_at[i] >= 60U * S - 3U, "unit %d is quiet %lu ms after a reason", i, (unsigned long)(t - reason_at[i]));
  if (!sending) quiet_seen++;
  for (ch = 0; ch < units[i]->inlets; ch++) {
    watch_t *w = &watch[i][ch];
    uint8_t sa = units[i]->address((uint8_t)ch);
    bool ended = w->duplicate && !units[i]->duplicate((uint8_t)ch);
    if (sending && !was_sending[i]) w->look_from = t;
    CHECK(!ended || t - w->look_from >= 1300U, "unit %d inlet %d: a duplicate has ended %u ms after the look began", i, ch, t - w->look_from);
    CHECK(!ended || !twin_units || t - healthy_since < 2000U || !u[1 - i].powered || units[0]->address(0) != units[1]->address(0) || t - watch[1 - i][0].old_until < 2000U,
          "unit %d takes unit %d for gone", i, 1 - i);
    w->duplicate = units[i]->duplicate((uint8_t)ch);
    if (sa != w->sa || st.bus_off != off_seen[i] || (sending && !was_sending[i]) || (units[i]->alone() && !was_alone[i])) {
      w->old_sa = w->sa;
      w->old_until = t;
      w->sa = sa;
      w->claimed = 0.0;
      w->seen = false;
    }
    if (!sending || units[i]->address_state((uint8_t)ch) != J1939_CLAIMED) w->claimed_since = t;
    /* the bus works again: the limit is back soon */
    if (permitted && t - healthy_since > 1500U && t - permitted_since[i] > 1500U && t - w->old_until > 1500U) {
      CHECK(units[i]->address_state((uint8_t)ch) == J1939_CLAIMED && w->seen, "unit %d inlet %d has not sent its limit yet", i, ch);
    }
    for (c = 0; c < 4; c++) {                                  /* the status may have changed, or the unit has noticed or forgotten a duplicate in this pass */
      if (w->allowed_now[c] != allowed(i, ch, c)) w->same_since = t;
      w->allowed_now[c] = allowed(i, ch, c);
    }
    /* the limit on the bus follows the status within 100 ms and 10 ms, while the bus works */
    if (t - healthy_since > 300U && t - w->claimed_since > 130U && t - w->same_since > 112U) {
      limits_checked++;
      for (c = 0; c < 4; c++) CHECK(w->seen && w->on_bus[c] == allowed(i, ch, c), "unit %d inlet %d: %u A on the bus, %u A allowed", i, ch, w->on_bus[c], allowed(i, ch, c));
    }
    /* a duplicate is reported by the two units with one NAME, and by no other */
    CHECK(!units[i]->duplicate((uint8_t)ch) || (twin_units && i < 2), "unit %d has no duplicate", i);
    if (twin_units && i == 1 && t - healthy_since > 4000U && t - watch[0][0].old_until > 4000U && t - w->old_until > 4000U && units[0]->address(0) == units[1]->address(0)) {
      twins_checked++;
      CHECK(units[0]->duplicate(0) && units[1]->duplicate(0), "two units with one NAME and one address for 4 s, and it is not reported: %d, %d", units[0]->duplicate(0),
            units[1]->duplicate(0));
    }
    /* one VIN result per session, within 5 s */
    CHECK(!w->wanted || !vin[i][ch].wanted || t - w->wanted_at <= 5002U, "unit %d waits for its VIN longer than 5 s", i);
    if (w->wanted && !vin[i][ch].wanted) {
      CHECK(vin[i][ch].set + vin[i][ch].unavailable == 1, "one result: %d and %d", vin[i][ch].set, vin[i][ch].unavailable);
      if (vin[i][ch].set) vins++; else none++;
      /* the bus worked all the time and a unit had the VIN: then no useless answer may have hidden it */
      if (one_unit && healthy_since + 300U < w->wanted_at && world.texts_since < w->wanted_at && w->claimed_since < w->wanted_at &&
          ((answerers[0].text && answerers[0].text[0] == 'T' && answerers[0].runs > 5) || (answerers[1].text && (answerers[1].text[0] == 'T' || answerers[1].text[0] == 'A')))) {
        vins_due++;
        CHECK(vin[i][ch].set == 1, "unit %d inlet %d: a VIN was there and has not been found", i, ch);
      }
      w->wanted = false;
    }
  }
  rx_seen[i] = st.rx;
  tx_seen[i] = st.tx;
  off_seen[i] = st.bus_off;
  was_sending[i] = sending;
  was_alone[i] = units[i]->alone();
  was_permitted[i] = permitted;
}

static void random_vehicle(void) {
  uint32_t t = ms();
  answer_vin();
  world.nothing = one_unit && t >= (ONE_UNIT_RUN_S - NOTHING_S) * S;
  if (world.nothing && t >= world.fault_until) world.talk_until = world.silent_until = t + 1U;
  if (roll(30000) == 0U) {                                     /* silent, with a VIN, or with an answer that is of no use */
    static const char *const texts[] = { NULL, VIN_18, "ANOTHERNUMBER0002*", "", "*", "        ", "SHORT*AND*MORE*OF*IT", "NOT_PROGRAMMED" };
    answerers[roll(2)].text = texts[roll(8)];
    world.texts_since = t;
  }
  if (t >= world.talk_until && t >= world.silent_until) {      /* talk for a while, then be silent, sometimes for longer than a minute */
    world.talk_until = t + 1000U + roll(one_unit ? 10U * S : 40U * S);
    world.silent_until = world.talk_until + (one_unit ? 30U * S + roll(150U * S) : roll(5U * S));
  }
  if (world.nothing && world.fault_until == 0U) return;
  if (t < world.talk_until && roll(20) == 0U) put(OTHER, ANY_MESSAGE | (0x10U + roll(8)), "0011223344556677");
  if (t < world.talk_until && roll(400) == 0U) {
    static const char *const pgns[] = { "D5FA00", "D6FA00", "D6FE00", "C4FA00", "008000", "00EE00", "E8FD00" };
    put(OTHER, ID_REQUEST(roll(2) ? 255U : 0x82U + roll(4), 0x10U + roll(8)), pgns[roll(7)]);
  }
  if (t < world.talk_until && roll(4000) == 0U) put(OTHER, ID_CLAIM(0x82U + roll(4)), roll(2) ? NAME_LOW : NAME_HIGH);
  if (t < world.fault_until) {
    healthy_since = t;
    return;
  }
  if (world.fault_until != 0U) {                               /* the fault is over */
    int i;
    world.fault_until = 0;
    can_bus_destroy(0);
    can_bus_awake(VEHICLE, true);
    can_bus_awake(OTHER, true);
    for (i = 0; i < RANDOM_UNITS; i++) { can_bus_buffers(i, 3); can_bus_delay(i, 0); can_bus_lose(i, 0); can_bus_repeat(i, 0); can_bus_awake(i, true); }
    healthy_since = t;
  }
  if (roll(3000) == 0U || (one_unit && t >= world.gone_at)) {
    int i = one_unit ? 2 : (int)roll(RANDOM_UNITS);
    uint32_t at = roll(2000);                                  /* us: in the middle of a frame, too */
    bool planned = t >= world.gone_at, gone = one_unit && (planned || (t < 130U * S && roll(30) == 0U));   /* nobody is there for more than a minute */
    world.fault_until = t + 1U + (gone ? 61U * S + roll(40U * S) : roll(roll(8) == 0U ? 20U * S : 500U));
    healthy_since = t;
    if (gone && (planned || roll(2) == 0U)) world.permit_until = world.fault_until + 5U * S;   /* in the middle of a charge */
    if (planned) world.gone_at = 0xFFFFFFFFU;
    switch (gone ? 6U : roll(8)) {
      case 0: can_bus_force_off(i); break;
      case 1: can_bus_destroy(roll(3) == 0U ? -1 : (int)roll(60)); break;
      case 2: can_bus_buffers(i, (int)roll(3)); break;
      case 3: can_bus_delay(i, 1000U * roll(150)); break;
      case 4: can_bus_lose(i, (int)roll(10)); break;
      case 5: can_bus_repeat(i, (int)roll(10)); break;
      case 6: can_bus_sleep_in(VEHICLE, at); can_bus_sleep_in(OTHER, at); break;
      default:                                                 /* everybody sleeps but one unit: nobody acknowledges */
        can_bus_sleep_in(VEHICLE, at);
        can_bus_sleep_in(OTHER, at);
        for (i = 1; i < RANDOM_UNITS; i++) can_bus_sleep_in(i, at);
        break;
    }
  }
}

static void random_status(int i, int ch) {
  lincp_ev_status_t *s = &status[i][ch];
  uint32_t t = ms();
  int c;
  bool twin = twin_units && i < 2;                             /* these two are plugged in and supplied more often than the others */
  bool charge = t < world.permit_until;                        /* the connector stays in, and nothing else begins that would start sending */
  if (world.nothing) s->supply_permitted = false;
  if (charge) s->connector = LINCP_CONNECTOR_IN;
  else if (!world.nothing && roll(one_unit ? 200000 : twin ? 3000 : 20000) == 0U) {
    static const uint8_t out[] = { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_UNKNOWN, LINCP_CONNECTOR_PROX_ERROR };
    s->connector = s->connector == LINCP_CONNECTOR_IN ? out[t % 3U] : LINCP_CONNECTOR_IN;
  }
  if (!world.nothing && !charge && roll(twin ? 3000 : s->supply_permitted || !one_unit ? 30000 : 300000) == 0U) s->supply_permitted = !s->supply_permitted;
  if (ch == 0 && charge) s->supply_permitted = true;
  if (roll(1000) == 0U) s->supply_present = !s->supply_present;
  if (roll(400) == 0U) for (c = 0; c < 4; c++) s->limit_a[c] = (uint8_t)roll(256);
  if (!world.nothing && roll(one_unit ? 15000 : 6000) == 0U && !vin[i][ch].wanted) {
    want_vin(i, ch);
    watch[i][ch].wanted = true;
    watch[i][ch].wanted_at = t;
  }
  for (c = 0; c < 4; c++) watch[i][ch].amps[t % HISTORY][c] = allowed(i, ch, c);
}

/* right after a pass, before the status changes */
static void note_allowed(int i, int ch) {
  watch_t *w = &watch[i][ch];
  bool ended = w->duplicate && !units[i]->duplicate((uint8_t)ch);
  int c;
  for (c = 0; c < 4; c++) w->after[ms() % HISTORY][c] = ended ? allowed(i, ch, c) : 0U;
}

/* the units' clock at the start, which main() was given, is also the seed */
static void random_run(void) {
  uint32_t n;
  int i, ch;
  dice = clock_start ^ 0x2F6E2B1U;
  wake(VEHICLE);
  wake(OTHER);
  answerer(0, VEHICLE, 0x31, VIN_18, 50);
  answerer(1, OTHER, 0x32, "ANOTHERNUMBER0002*", 70);
  answerers[0].skip = 2;
  answerers[0].only_bad = 5;
  one_unit = roll(2) == 0U;
  twin_units = !one_unit && roll(2) == 0U;
  world.gone_at = 5U * S + roll(60U * S);
  for (i = 0; i < RANDOM_UNITS; i++) {
    for (ch = 0; ch < 2; ch++) defaults(i, ch);
    if (!one_unit || i == 2) power(i, twin_units && i < 2 ? 100U : 200U + roll(1000) * 4U + (uint32_t)i);
  }
  vehicle = random_vehicle;
  for (n = 0; n < (one_unit ? ONE_UNIT_RUN_S : RUN_S) * S && failures == 0; n++) {
    uint32_t before = ms();
    for (i = 0; i < RANDOM_UNITS; i++) for (ch = 0; u[i].powered && ch < units[i]->inlets; ch++) random_status(i, ch);
    run(1);
    for (i = 0; i < RANDOM_UNITS; i++) for (ch = 0; u[i].powered && ch < units[i]->inlets; ch++) note_allowed(i, ch);
    check_log();
    for (i = 0; i < RANDOM_UNITS; i++) if (u[i].powered) check_unit(i, before);
  }
  CHECK(frames_checked > 1500U && limits_checked > 5000U && (one_unit || vins + none > 0U), "the run has shown something: %u frames, %u limits, %u VINs (%u due), %u without, %u ms quiet, %u ms gone, %u ms with twins", frames_checked,
        limits_checked, vins, vins_due, none, quiet_seen, gone_seen, twins_checked);
  CHECK(!one_unit || (quiet_seen > 0U && gone_seen > 0U), "both long silences have come: %u ms quiet, %u ms gone", quiet_seen, gone_seen);
  printf("random: %u frames, %u limits, %u VINs (%u due), %u without, %u ms quiet, %u ms gone, %u ms with twins\n", frames_checked, limits_checked, vins, vins_due, none, quiet_seen, gone_seen, twins_checked);
}

const scenario_t scenarios[] = {
  { "messages", messages },
  { "contents", contents },
  { "limit_changes", limit_changes },
  { "energy_changes", energy_changes },
  { "requests_are_answered", requests_are_answered },
  { "full_buffers", full_buffers },
  { "old_limits_are_taken_back", old_limits_are_taken_back },
  { "drop_is_out_at_once", drop_is_out_at_once },
  { "lost_messages_are_made_again", lost_messages_are_made_again },
  { "listening_charger", listening_charger },
  { "bus_gone_for_61_s", bus_gone_for_61_s },
  { "bus_gone_for_10_minutes", bus_gone_for_10_minutes },
  { "bus_back_at_the_last_moment", bus_back_at_the_last_moment },
  { "bus_gone_without_supply", bus_gone_without_supply },
  { "supply_ends_while_alone", supply_ends_while_alone },
  { "supply_ends_unheard", supply_ends_unheard },
  { "supply_wakes_the_vehicle", supply_wakes_the_vehicle },
  { "connector_starts", connector_starts },
  { "plug_in_without_proximity", plug_in_without_proximity },
  { "pilot_drops_out", pilot_drops_out },
  { "flickering_connector", flickering_connector },
  { "two_inlets_share", two_inlets_share },
  { "slow_main_loop", slow_main_loop },
  { "flood_of_requests", flood_of_requests },
  { "left_out", left_out },
  { "new_address", new_address },
  { "equal_names", equal_names },
  { "equal_names_on_a_live_bus", equal_names_on_a_live_bus },
  { "claims_echoed_by_a_gateway", claims_echoed_by_a_gateway },
  { "look_finds_the_other", look_finds_the_other },
  { "look_while_off_the_bus", look_while_off_the_bus },
  { "look_after_a_quiet_time", look_after_a_quiet_time },
  { "look_finds_nobody", look_finds_nobody },
  { "look_ends_with_one_sign", look_ends_with_one_sign },
  { "look_at_one_inlet", look_at_one_inlet },
  { "look_at_a_start", look_at_a_start },
  { "look_begins_again", look_begins_again },
  { "look_while_the_bus_is_gone", look_while_the_bus_is_gone },
  { "look_finds_another_address", look_finds_another_address },
  { "twin_restarts", twin_restarts },
  { "starts_around_a_message", starts_around_a_message },
  { "equal_names_until_quiet", equal_names_until_quiet },
  { "equal_name_at_inlet_b", equal_name_at_inlet_b },
  { "vin_in_packets", vin_in_packets },
  { "vin_of_201_bytes", vin_of_201_bytes },
  { "vin_in_one_frame", vin_in_one_frame },
  { "vin_ends", vin_ends },
  { "vin_with_bad_packets", vin_with_bad_packets },
  { "vin_and_health_from_two_units", vin_and_health_from_two_units }, { "health_of_a_vehicle_that_wakes_late", health_of_a_vehicle_that_wakes_late }, { "health_of_a_vehicle_just_asleep", health_of_a_vehicle_just_asleep }, { "vin_from_two_units", vin_from_two_units },
  { "vin_between_other_packets", vin_between_other_packets },
  { "vin_beside_useless_answers", vin_beside_useless_answers },
  { "vin_beside_useless_answers_two_inlets", vin_beside_useless_answers_two_inlets },
  { "vin_wanted_on_and_off", vin_wanted_on_and_off },
  { "vin_only_useless_answers", vin_only_useless_answers },
  { "vin_never_comes", vin_never_comes },
  { "vin_while_the_bus_goes", vin_while_the_bus_goes },
  { "vin_sessions", vin_sessions },
  { "vin_for_two_inlets", vin_for_two_inlets },
  { "random_run", random_run },
};

const int scenario_n = (int)(sizeof scenarios / sizeof scenarios[0]);
