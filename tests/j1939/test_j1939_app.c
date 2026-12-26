/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * Scenarios for the whole of j1939/ on the software bus: the messages sent (j1939_tx.c), and long random runs. Built and run by
 * tests/test_j1939_app.py; see world.h. The status that lincp_vehicle.h would give is a variable here.
 */
#include <string.h>
#include "world.h"

#define CONTROLLER 0x49
#define ID_LIMITS(sa)  (0x18FAD500UL | (sa))         /* PGN 64213 */
#define ID_INLET(sa)   (0x18FAD600UL | (sa))         /* PGN 64214 */
#define ID_VOLTAGE(sa) (0x18FAC400UL | (sa))         /* PGN 64196 */
#define ID_ENERGY(dest, sa) (0x18800000UL | ((uint32_t)(dest) << 8) | (sa))   /* PGN 32768 */
#define NO_AMPS "0000000000000000"

/* ---- what lincp_vehicle.h gives ----------------------------------------------------------------------------------------- */

static lincp_ev_status_t status[UNITS][2];

void test_status_get(int unit, uint8_t ch, lincp_ev_status_t *out) { *out = status[unit][ch]; }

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
  can_bus_awake(VEHICLE, false);                               /* the bus is gone */
  run(59 * S);
  CHECK(units[0]->sending(), "59 s without an acknowledgment");
  run(2 * S);
  CHECK(!units[0]->sending(), "60 s: it stops although the supply is permitted");
  from = can_bus_logged;
  run(300 * S);
  CHECK(can_bus_logged == from, "and a supply that stays permitted does not start it again");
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
    { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_IN, true }, { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_PROX_ERROR, true }, { LINCP_CONNECTOR_NONE, LINCP_CONNECTOR_UNKNOWN, false },
    { LINCP_CONNECTOR_IN, LINCP_CONNECTOR_PROX_ERROR, false }, { LINCP_CONNECTOR_IN, LINCP_CONNECTOR_UNKNOWN, false }, { LINCP_CONNECTOR_IN, LINCP_CONNECTOR_NONE, false },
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

/* the build without the energy source */
static void left_out(void) {
  int from;
  begin(4);
  supply(4, 0, 32);
  run(3 * S);
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "008000");
  run(100);
  CHECK(count(from, 4, ID_ACK(0x82)) == 1, "a request for the energy source is refused");
  CHECK(count(0, 4, ID_ENERGY(CONTROLLER, 0x82)) == 0 && count(0, 4, ID_ENERGY(39, 0x82)) == 0, "and it never goes out");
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

/* ---- a long random run ---------------------------------------------------------------------------------------------------------- */

static uint32_t dice;
static uint32_t roll(uint32_t n) {
  dice = dice * 1103515245U + 12345U;
  return (dice >> 8) % n;
}

#define RUN_S 240U
#define HISTORY 32               /* ms of status kept */
#define RANDOM_UNITS 4           /* units 0 to 3 */

typedef struct {
  uint8_t amps[HISTORY][4];      /* the limit the status allowed, by the millisecond */
  uint32_t same_since;
  uint8_t on_bus[4];             /* the last limit that got through */
  bool seen;
  uint8_t sa;                    /* the address, and when its claim got through; 0: it has not */
  double claimed;
  uint8_t old_sa;                /* the address before, and until when a frame of it may have begun: one on the wire still ends */
  uint32_t old_until;
  uint32_t claimed_since;        /* address state CLAIMED without a break */
} watch_t;
static watch_t watch[RANDOM_UNITS][2];
static uint16_t rx_seen[RANDOM_UNITS], tx_seen[RANDOM_UNITS], off_seen[RANDOM_UNITS];
static uint32_t reason_at[RANDOM_UNITS];   /* the last event that keeps sending going */
static bool was_sending[RANDOM_UNITS], was_alone[RANDOM_UNITS], was_permitted[RANDOM_UNITS], was_in[RANDOM_UNITS][2];
static uint32_t healthy_since;
static bool one_unit;            /* only the unit with two inlets is there: our units keep each other awake, so only then can it become quiet */
static unsigned limits_checked, quiet_seen, frames_checked;

static uint8_t allowed(int i, int ch, int contact) {
  const lincp_ev_status_t *s = &status[i][ch];
  return s->supply_permitted && s->limit_a[contact] <= 250U ? s->limit_a[contact] : 0U;
}

static uint8_t most_allowed(const watch_t *w, uint32_t from, uint32_t to, int contact) {
  uint8_t most = 0;
  for (; (int32_t)(to - from) >= 0; from++) if (w->amps[from % HISTORY][contact] > most) most = w->amps[from % HISTORY][contact];
  return most;
}

/* every frame the units have put on the bus in the last millisecond */
static void check_log(void) {
  int k, c;
  for (k = 0; k < can_bus_logged; k++) {
    const can_bus_entry_t *e = &can_bus_log[k];
    uint32_t id = e->frame.id, sa = id & 0xFFU;
    int ch;
    watch_t *w = NULL;
    if (e->sender >= RANDOM_UNITS) continue;
    frames_checked++;
    if ((id & 0x1FFFFF00UL) == 0x18EEFF00UL) {
      for (ch = 0; ch < units[e->sender]->inlets; ch++) {
        w = &watch[e->sender][ch];
        if (e->acked && w->sa == sa && w->claimed == 0.0) w->claimed = end_ms(k);
      }
      continue;
    }
    for (ch = 0; ch < units[e->sender]->inlets; ch++) {
      watch_t *of = &watch[e->sender][ch];
      if (of->old_sa == sa && at_ms(k) < of->old_until) break;
      if (of->sa == sa) w = of;
    }
    if (ch < units[e->sender]->inlets) continue;
    CHECK(w && w->claimed != 0.0 && at_ms(k) - w->claimed >= 249.9, "%08lX from unit %d at %.1f ms without a claim 250 ms before", (unsigned long)id, e->sender, at_ms(k));
    if (!w || (id & 0x1FFFFF00UL) != 0x18FAD500UL) continue;
    for (c = 0; c < 4; c++) {
      unsigned raw = e->frame.data[2 * c] + 256U * e->frame.data[2 * c + 1], begun = (unsigned)at_ms(k), ended = (unsigned)end_ms(k);
      CHECK(raw % 16U == 0U && raw / 16U <= most_allowed(w, begun < 13U ? 0U : begun - 13U, begun, c), "unit %d offers %u/16 A at %.1f ms, above the status", e->sender, raw, at_ms(k));
      CHECK(raw / 16U <= most_allowed(w, ended < 13U ? 0U : ended - 13U, ended, c), "unit %d still offers %u/16 A at %.1f ms", e->sender, raw, end_ms(k));
      if (e->acked) w->on_bus[c] = (uint8_t)(raw / 16U);
    }
    if (e->acked) w->seen = true;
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
    if (status[i][ch].supply_permitted) permitted = true;
    if (in && !was_in[i][ch]) reason_at[i] = t;
    was_in[i][ch] = in;
  }
  if (permitted != was_permitted[i]) reason_at[i] = t;
  if (st.rx != rx_seen[i] || (st.tx != tx_seen[i] && (permitted || was_permitted[i] || was_alone[i]))) reason_at[i] = t;
  CHECK(!sending || t - reason_at[i] <= 60U * S + 3U, "unit %d still sends %lu ms after the last reason", i, (unsigned long)(t - reason_at[i]));
  CHECK(sending || before == 0U || t - reason_at[i] >= 60U * S - 3U, "unit %d is quiet %lu ms after a reason", i, (unsigned long)(t - reason_at[i]));
  if (!sending) quiet_seen++;
  for (ch = 0; ch < units[i]->inlets; ch++) {
    watch_t *w = &watch[i][ch];
    uint8_t sa = units[i]->address((uint8_t)ch);
    if (sa != w->sa || st.bus_off != off_seen[i] || (sending && !was_sending[i])) {
      w->old_sa = w->sa;
      w->old_until = t;
      w->sa = sa;
      w->claimed = 0.0;
      w->seen = false;
    }
    if (!sending || units[i]->address_state((uint8_t)ch) != J1939_CLAIMED) w->claimed_since = t;
    /* the limit on the bus follows the status within 100 ms and 10 ms, while the bus works */
    if (t - healthy_since > 300U && t - w->claimed_since > 130U && t - w->same_since > 112U) {
      limits_checked++;
      for (c = 0; c < 4; c++) CHECK(w->seen && w->on_bus[c] == allowed(i, ch, c), "unit %d inlet %d: %u A on the bus, %u A allowed", i, ch, w->on_bus[c], allowed(i, ch, c));
    }
  }
  rx_seen[i] = st.rx;
  tx_seen[i] = st.tx;
  off_seen[i] = st.bus_off;
  was_sending[i] = sending;
  was_alone[i] = units[i]->alone();
  was_permitted[i] = permitted;
}

/* what the vehicle's units and the bus do */
static struct { uint32_t talk_until, silent_until, fault_until; } world;
static void random_vehicle(void) {
  uint32_t t = ms();
  if (t >= world.talk_until && t >= world.silent_until) {      /* talk for a while, then be silent, sometimes for longer than a minute */
    world.talk_until = t + 1000U + roll(one_unit ? 10U * S : 40U * S);
    world.silent_until = world.talk_until + (one_unit ? 30U * S + roll(150U * S) : roll(5U * S));
  }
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
    for (i = 0; i < RANDOM_UNITS; i++) { can_bus_buffers(i, 3); can_bus_delay(i, 0); can_bus_awake(i, true); }
    healthy_since = t;
  }
  if (roll(3000) == 0U) {
    int i = (int)roll(RANDOM_UNITS);
    world.fault_until = t + 1U + roll(roll(8) == 0U ? 20U * S : 500U);
    healthy_since = t;
    switch (roll(8)) {
      case 0: can_bus_force_off(i); break;
      case 1: can_bus_destroy(roll(3) == 0U ? -1 : (int)roll(60)); break;
      case 2: can_bus_buffers(i, (int)roll(3)); break;
      case 3: can_bus_delay(i, 1000U * roll(150)); break;
      case 4: can_bus_lose(i, (int)roll(10)); break;
      case 5: can_bus_repeat(i, (int)roll(10)); break;
      case 6: can_bus_awake(VEHICLE, false); can_bus_awake(OTHER, false); break;
      default:                                                 /* everybody sleeps but one unit: nobody acknowledges */
        can_bus_awake(VEHICLE, false);
        can_bus_awake(OTHER, false);
        for (i = 1; i < RANDOM_UNITS; i++) can_bus_awake(i, false);
        break;
    }
  }
}

static void random_status(int i, int ch) {
  lincp_ev_status_t *s = &status[i][ch];
  uint32_t t = ms();
  int c;
  bool same = true;
  if (roll(one_unit ? 200000 : 20000) == 0U) s->connector = (uint8_t)(s->connector == LINCP_CONNECTOR_IN ? LINCP_CONNECTOR_NONE : LINCP_CONNECTOR_IN);
  if (roll(s->supply_permitted || !one_unit ? 30000 : 300000) == 0U) s->supply_permitted = !s->supply_permitted;
  if (roll(1000) == 0U) s->supply_present = !s->supply_present;
  if (roll(400) == 0U) for (c = 0; c < 4; c++) s->limit_a[c] = (uint8_t)roll(256);
  for (c = 0; c < 4; c++) {
    if (allowed(i, ch, c) != watch[i][ch].amps[(t - 1U) % HISTORY][c]) same = false;
    watch[i][ch].amps[t % HISTORY][c] = allowed(i, ch, c);
  }
  if (!same) watch[i][ch].same_since = t;
}

/* the units' clock at the start, which main() was given, is also the seed */
static void random_run(void) {
  uint32_t n;
  int i, ch;
  dice = clock_start ^ 0x2F6E2B1U;
  wake(VEHICLE);
  wake(OTHER);
  one_unit = roll(2) == 0U;
  for (i = 0; i < RANDOM_UNITS; i++) {
    for (ch = 0; ch < 2; ch++) defaults(i, ch);
    if (!one_unit || i == 2) power(i, 100U + roll(1000) * 4U + (uint32_t)i);
  }
  vehicle = random_vehicle;
  for (n = 0; n < RUN_S * S && failures == 0; n++) {
    uint32_t before = ms();
    for (i = 0; i < RANDOM_UNITS; i++) for (ch = 0; u[i].powered && ch < units[i]->inlets; ch++) random_status(i, ch);
    run(1);
    check_log();
    for (i = 0; i < RANDOM_UNITS; i++) if (u[i].powered) check_unit(i, before);
  }
  CHECK(frames_checked > 1500U && limits_checked > 5000U, "the run has shown something: %u frames, %u limits, %u ms quiet", frames_checked, limits_checked, quiet_seen);
  printf("random: %u frames, %u limits, %u ms quiet\n", frames_checked, limits_checked, quiet_seen);
}

const scenario_t scenarios[] = {
  { "messages", messages },
  { "contents", contents },
  { "limit_changes", limit_changes },
  { "energy_changes", energy_changes },
  { "requests_are_answered", requests_are_answered },
  { "full_buffers", full_buffers },
  { "old_limits_are_taken_back", old_limits_are_taken_back },
  { "lost_messages_are_made_again", lost_messages_are_made_again },
  { "listening_charger", listening_charger },
  { "supply_ends_unheard", supply_ends_unheard },
  { "supply_wakes_the_vehicle", supply_wakes_the_vehicle },
  { "connector_starts", connector_starts },
  { "two_inlets_share", two_inlets_share },
  { "slow_main_loop", slow_main_loop },
  { "flood_of_requests", flood_of_requests },
  { "left_out", left_out },
  { "new_address", new_address },
  { "random_run", random_run },
};

const int scenario_n = (int)(sizeof scenarios / sizeof scenarios[0]);
