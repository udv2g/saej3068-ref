/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_rx.c by itself: the frames are given to it as j1939_net.c does, and what it tells the LIN-CP layer is recorded here. Built and run by tests/test_j1939_rx.py, once for each set of options. The
 * bytes of the messages and the values expected of them are typed by hand. The argument is the ms counter at the start, so that its wrap, and that of its low 16 bits, falls into the test.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "j1939_net.h"
#include "j1939_rx.h"
#include "lincp_vehicle.h"

#define CONTROLLER 73
#define CHARGER_A  73
#define CHARGER_B  74
#define OTHER      33
#define THIRD      39

static int checks, failures;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ---- the layer and the network, as j1939_rx.c sees them ------------------------------------------------------------------------------------------------------------------------------------- */
typedef union {
  lincp_vehicle_odometer_t odometer; lincp_vehicle_capacity_t capacity; lincp_vehicle_fuel_range_t fuel; lincp_vehicle_battery_t battery; lincp_vehicle_health_t health; lincp_vehicle_soc_t soc;
  lincp_vehicle_air_t air; lincp_vehicle_battery_temp_t temp; lincp_vehicle_coarse_temp_t coarse; lincp_vehicle_cell_volt_t volt; lincp_vehicle_balancing_t cells; lincp_vehicle_balance_state_t state;
} group_t;
static const size_t SIZE[LINCP_VEHICLE_GROUPS] = { sizeof(lincp_vehicle_odometer_t), sizeof(lincp_vehicle_capacity_t), sizeof(lincp_vehicle_fuel_range_t), sizeof(lincp_vehicle_battery_t),
  sizeof(lincp_vehicle_health_t), sizeof(lincp_vehicle_soc_t), sizeof(lincp_vehicle_air_t), sizeof(lincp_vehicle_battery_temp_t), sizeof(lincp_vehicle_coarse_temp_t), sizeof(lincp_vehicle_cell_volt_t),
  sizeof(lincp_vehicle_balancing_t), sizeof(lincp_vehicle_balance_state_t) };
static struct { bool known; group_t v; } layer[2][LINCP_VEHICLE_GROUPS];
static uint8_t amps[2][4];
static int consent[2] = { -1, -1 }, says[2] = { -1, -1 }, consent_calls, wish_calls;
static bool present[2];
static struct { bool open, tried; j1939_request_state_t state; int made; } health[2];
static bool may_send = true, vin_wanted[2];

void lincp_ev_vehicle_group_set(uint8_t ch, lincp_vehicle_group_t g, const void *v) { memcpy(&layer[ch][g].v, v, SIZE[g]); layer[ch][g].known = true; }
void lincp_ev_vehicle_group_clear(uint8_t ch, lincp_vehicle_group_t g) { CHECK(layer[ch][g].known, "group %d is cleared twice", g); layer[ch][g].known = false; }
bool lincp_ev_present_current_set(uint8_t ch, const uint8_t a[4]) { memcpy(amps[ch], a, 4); return true; }
void lincp_ev_charge_consent_set(uint8_t ch, bool allowed) { consent[ch] = allowed; consent_calls++; }
bool lincp_ev_set_vehicle(uint8_t ch, uint8_t s) { says[ch] = s; wish_calls++; return true; }
void lincp_ev_status_get(uint8_t ch, lincp_ev_status_t *out) { memset(out, 0, sizeof *out); out->supply_present = present[ch]; }
bool j1939_net_request(uint8_t ch, uint32_t pgn, uint8_t dest) {
  CHECK(pgn == 64606UL && dest == 255U && !health[ch].open, "a request for %lu to %u", (unsigned long)pgn, dest);
  if (!may_send) return false;
  health[ch].open = true; health[ch].state = J1939_REQUEST_WAITING; health[ch].tried = true; health[ch].made++;
  return true;
}
j1939_request_state_t j1939_net_request_state(uint8_t ch, uint32_t pgn) { (void)pgn; return health[ch].open ? health[ch].state : J1939_REQUEST_NONE; }
bool j1939_net_request_time(uint8_t ch, uint32_t pgn, uint32_t *when) { (void)pgn; if (health[ch].open && health[ch].tried) *when = 0; return health[ch].open && health[ch].tried; }
bool lincp_ev_vin_wanted(uint8_t ch) { return vin_wanted[ch]; }
void j1939_net_request_end(uint8_t ch, uint32_t pgn) { (void)pgn; health[ch].open = false; }

/* ---- the bus -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- */
static uint32_t now;
static void pass(uint32_t ms) { uint8_t ch; now += ms; for (ch = 0; ch < J1939_INLETS; ch++) j1939_rx_tick(ch, now); }
static void run(uint32_t ms) { while (ms--) pass(1); }
static void idle(uint32_t ms) { while (ms >= 100U) { pass(100); ms -= 100U; } run(ms); }    /* nothing comes in: a slower main loop will do */
static void say_to(uint8_t ch, uint32_t pgn, uint8_t source, const char *hex) {
  uint8_t data[8], len = 0;
  unsigned b;
  while (len < 8U && sscanf(hex + 2 * len, "%2x", &b) == 1) data[len++] = (uint8_t)b;
  j1939_rx_frame(ch, pgn, source, 255, data, len);
}
static void say(uint32_t pgn, uint8_t source, const char *hex) { uint8_t ch; for (ch = 0; ch < J1939_INLETS; ch++) say_to(ch, pgn, source, hex); }   /* to all: once for each inlet */
#define KNOWN(g) (layer[0][LINCP_VEHICLE_##g].known)
#define V(g)     (layer[0][LINCP_VEHICLE_##g].v)

/* ---- the values ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- */
static void every_field(void) {
  say(65248UL, OTHER, "1111111178563412"); CHECK(KNOWN(ODOMETER) && V(ODOMETER).odometer.odometer == 0x12345678UL, "odometer %lX", (unsigned long)V(ODOMETER).odometer.odometer);
  say(61600UL, OTHER, "0102030405060777"); CHECK(KNOWN(CAPACITY) && V(CAPACITY).capacity.discharge == 0x030201UL && V(CAPACITY).capacity.charge == 0x060504UL, "capacity");
  say(65279UL, OTHER, "AAAA2C01AAAAAAAA"); CHECK(KNOWN(FUEL_RANGE) && V(FUEL_RANGE).fuel.fuel_range == 300U, "fuel range %u", V(FUEL_RANGE).fuel.fuel_range);
  say(61584UL, OTHER, "00000000581BD084"); CHECK(KNOWN(BATTERY) && V(BATTERY).battery.voltage == 0x1B58U && V(BATTERY).battery.current == 0x84D0U, "350 V, 100 A (the example of J3068/1 7.3.1.2)");
  say(64606UL, OTHER, "FA"); CHECK(KNOWN(HEALTH) && V(HEALTH).health.health == 0xFAU, "100 %% (the same)");
  say(64706UL, OTHER, "11111111AF111111"); CHECK(KNOWN(SOC) && V(SOC).soc.user_soc == 0xAFU, "70 %% (the same)");
  say(65269UL, OTHER, "1180259124111111"); CHECK(KNOWN(AIR) && V(AIR).air.cabin == 0x2580U && V(AIR).air.ambient == 0x2491U, "temperatures of the air");
  say(61586UL, OTHER, "0127022680261111"); CHECK(KNOWN(BATTERY_TEMP) && V(BATTERY_TEMP).temp.max == 0x2701U && V(BATTERY_TEMP).temp.min == 0x2602U && V(BATTERY_TEMP).temp.cell == 0x2680U, "battery temperatures");
  say(61589UL, OTHER, "1111111111114142"); CHECK(KNOWN(COARSE_TEMP) && V(COARSE_TEMP).coarse.electronics == 0x41U && V(COARSE_TEMP).coarse.battery == 0x42U, "61589");
  say(61585UL, OTHER, "1111740E100EF411"); CHECK(KNOWN(CELL_VOLT) && V(CELL_VOLT).volt.max == 0x0E74U && V(CELL_VOLT).volt.min == 0x0E10U && V(CELL_VOLT).volt.difference == 4U, "cell voltages");
  say(61587UL, OTHER, "1111111123011111"); CHECK(KNOWN(BALANCING) && V(BALANCING).cells.cells == 0x0123U, "cells balancing");
  say(61590UL, OTHER, "1111115F11111111"); CHECK(KNOWN(BALANCE_STATE) && V(BALANCE_STATE).state.balance == 1U && V(BALANCE_STATE).state.active == 1U, "balance %u, active %u", V(BALANCE_STATE).state.balance, V(BALANCE_STATE).state.active);
}

/* J3068/1 6.1: an error stays an error, reserved and parameter-specific numbers become Not Available, and so does what the frame is too short for */
static void special_numbers(void) {
  say(61584UL, OTHER, "0000000000FE0000"); CHECK(V(BATTERY).battery.voltage == 0xFE00U && V(BATTERY).battery.current == 0U, "an error of the voltage: %04X", V(BATTERY).battery.voltage);
  say(61584UL, OTHER, "00000000FFFAFFFA"); CHECK(V(BATTERY).battery.voltage == 0xFAFFU, "the highest valid number: %04X", V(BATTERY).battery.voltage);
  say(61584UL, OTHER, "0000000000FB0100"); CHECK(V(BATTERY).battery.voltage == 0xFFFFU && V(BATTERY).battery.current == 1U, "a parameter-specific number went out: %04X", V(BATTERY).battery.voltage);
  say(61584UL, OTHER, "0000000001FE0200"); CHECK(V(BATTERY).battery.voltage == 0xFE00U, "another error code: %04X", V(BATTERY).battery.voltage);
  say(61584UL, OTHER, "000000000100"); CHECK(V(BATTERY).battery.voltage == 1U && V(BATTERY).battery.current == 0xFFFFU, "a frame of 6 bytes: %04X %04X", V(BATTERY).battery.voltage, V(BATTERY).battery.current);
  say(61600UL, OTHER, "0000FE0000FD1111"); CHECK(V(CAPACITY).capacity.discharge == 0xFE0000UL && V(CAPACITY).capacity.charge == 0xFFFFFFUL, "24 bits: %lX %lX", (unsigned long)V(CAPACITY).capacity.discharge, (unsigned long)V(CAPACITY).capacity.charge);
  say(61585UL, OTHER, "1111740E100E0511"); CHECK(V(CELL_VOLT).volt.difference == 15U, "6.1.49: a code that it does not have went out: %u", V(CELL_VOLT).volt.difference);
  say(61585UL, OTHER, "1111740E100E0E11"); CHECK(V(CELL_VOLT).volt.difference == 14U, "6.1.49: the error code %u", V(CELL_VOLT).volt.difference);
}

static void ages(void) {
  static const struct { uint32_t pgn; lincp_vehicle_group_t group; uint32_t time; } T[] = { { 65248UL, LINCP_VEHICLE_ODOMETER, 5000 }, { 61600UL, LINCP_VEHICLE_CAPACITY, 1000 }, { 65279UL, LINCP_VEHICLE_FUEL_RANGE, 30000 },
    { 61584UL, LINCP_VEHICLE_BATTERY, 1000 }, { 64706UL, LINCP_VEHICLE_SOC, 5000 }, { 65269UL, LINCP_VEHICLE_AIR, 5000 }, { 61586UL, LINCP_VEHICLE_BATTERY_TEMP, 1000 }, { 61589UL, LINCP_VEHICLE_COARSE_TEMP, 1000 },
    { 61585UL, LINCP_VEHICLE_CELL_VOLT, 1000 }, { 61587UL, LINCP_VEHICLE_BALANCING, 1000 }, { 61590UL, LINCP_VEHICLE_BALANCE_STATE, 1000 } };
  unsigned i, g;
  run(31000);
  for (g = 0; g < LINCP_VEHICLE_GROUPS; g++) CHECK(!layer[0][g].known, "group %u is older than every time and still given", g);
  for (i = 0; i < sizeof T / sizeof T[0]; i++) {
    say(T[i].pgn, OTHER, "0000000000000000"); pass(1);
    run(T[i].time - 1U); CHECK(layer[0][T[i].group].known, "PGN %lu is gone before %lu ms", (unsigned long)T[i].pgn, (unsigned long)T[i].time);
    run(1); CHECK(!layer[0][T[i].group].known, "PGN %lu is still given after %lu ms", (unsigned long)T[i].pgn, (unsigned long)T[i].time);
  }
  say(61584UL, OTHER, "0000000000000000"); pass(5000); CHECK(KNOWN(BATTERY), "a slow pass of the main loop made a value old that had just come");
  run(1000); CHECK(!KNOWN(BATTERY), "and then it never got old");
}

static void one_source(void) {
  unsigned k;
  for (k = 0; k < 50U; k++) { say(61584UL, OTHER, "0000000010000000"); say(61584UL, THIRD, "0000000020000000"); run(100); CHECK(V(BATTERY).battery.voltage == 0x10U, "two units alternate: %X", V(BATTERY).battery.voltage); }
  for (k = 0; k < 20U; k++) { say(61584UL, THIRD, "0000000020000000"); run(100); }
  CHECK(KNOWN(BATTERY) && V(BATTERY).battery.voltage == 0x20U, "the second unit is not taken after the first has fallen silent");
  say(61584UL, THIRD, "00000000FFFFFFFF"); CHECK(!KNOWN(BATTERY), "a unit that says \"not available\" is still quoted");
  say(61584UL, THIRD, "00000000FFFFFFFF"); say(61584UL, OTHER, "0000000010000000");
  CHECK(KNOWN(BATTERY) && V(BATTERY).battery.voltage == 0x10U, "a unit with nothing to say keeps out one that has the value");
  say(61584UL, OTHER, "0000000000FE00FE"); CHECK(KNOWN(BATTERY) && V(BATTERY).battery.voltage == 0xFE00U, "a failed sensor is not passed on as an error");
  for (k = 0; k < 20U; k++) { say(61584UL, OTHER, "0000000000FE00FE"); say(61584UL, THIRD, "0000000020000000"); run(100); }
  CHECK(V(BATTERY).battery.voltage == 0xFE00U, "another unit's number replaces the error of the one that is held: %X", V(BATTERY).battery.voltage);
  say(61584UL, OTHER, "0000000000FC00FC"); CHECK(!KNOWN(BATTERY), "reserved numbers count as a value");
  say(61584UL, OTHER, "0000000010000000");
  say(61584UL, 254, "0000000099000000"); say(61584UL, 255, "0000000099000000"); CHECK(V(BATTERY).battery.voltage == 0x10U, "a frame without a source address counts");
  run(2000);
  say(61584UL, 253, "0000000030000000"); CHECK(KNOWN(BATTERY) && V(BATTERY).battery.voltage == 0x30U, "address 253 is a unit like any other");
  say(61584UL, 0, "0000000040000000"); CHECK(V(BATTERY).battery.voltage == 0x30U, "address 0 took over"); run(2000);
  say(61584UL, 0, "0000000040000000"); say(61584UL, OTHER, "0000000050000000"); CHECK(V(BATTERY).battery.voltage == 0x40U, "address 0 is not held on to"); run(2000);
}

static void charger(void) {
  say(64197UL, OTHER, "1000100010001000"); CHECK(amps[0][0] == 0U, "another unit's current counts");
  say_to(0, 64197UL, CHARGER_A, "10001100000001FE"); CHECK(amps[0][0] == 1U && amps[0][1] == 2U && amps[0][2] == 0U && amps[0][3] == 255U, "1 A, just over 1 A, 0 A and an error: %u %u %u %u", amps[0][0], amps[0][1], amps[0][2], amps[0][3]);
  say_to(0, 64197UL, CHARGER_A, "00100000FFFFFFFA"); CHECK(amps[0][0] == 250U && amps[0][2] == 255U && amps[0][3] == 250U, "256 A, not available and the highest number: %u %u %u", amps[0][0], amps[0][2], amps[0][3]);
  pass(1); run(249); CHECK(amps[0][0] == 250U, "the current is forgotten before 250 ms");
  run(1); CHECK(amps[0][0] == 255U && amps[0][1] == 255U && amps[0][2] == 255U && amps[0][3] == 255U, "after 250 ms of silence the charger still seems to carry %u A", amps[0][0]);
  say_to(0, 64197UL, CHARGER_A, "10001000"); CHECK(amps[0][1] == 1U && amps[0][2] == 255U, "a frame of 4 bytes: %u %u", amps[0][1], amps[0][2]);
  run(300);
#ifndef CH_A_ONLY
  say(64197UL, CHARGER_B, "2000200020002000"); CHECK(amps[1][0] == 2U && amps[0][0] == 255U, "inlet B's charger: %u, %u at A", amps[1][0], amps[0][0]); run(300);
#endif
}

static void state_of_health(void) {
  int made = health[0].made;
  run(100); CHECK(health[0].made == made, "asked for with nothing connected");
  present[0] = true; run(990); CHECK(health[0].made == made, "asked for before the session has lasted for 1 s");
  may_send = false; run(100); may_send = true; run(5);
  CHECK(health[0].made == made + 1 && health[0].open, "not asked for once sending was possible");
  run(500); say(64606UL, OTHER, "C8"); health[0].state = J1939_REQUEST_ANSWERED; run(40000);
  CHECK(health[0].made == made + 1 && !health[0].open && KNOWN(HEALTH) && V(HEALTH).health.health == 0xC8U, "not kept for the session, or asked for again (%d times)", health[0].made - made);
  present[0] = false; run(2); CHECK(!KNOWN(HEALTH), "kept after the session");
  present[0] = true; run(1005); CHECK(health[0].open, "not asked for in the next session"); health[0].state = J1939_REQUEST_NO_ANSWER; run(10000);
  CHECK(health[0].made == made + 2 && !health[0].open, "asked for again although nobody has it");
  present[0] = false; run(2);
  present[0] = true; run(1005); CHECK(health[0].open, "not asked for"); present[0] = false; run(2); CHECK(!health[0].open, "the request outlives the session");
  made = health[0].made;
  { int i; for (i = 0; i < 17; i++) { present[0] = true; run(300); present[0] = false; run(300); } }
  CHECK(health[0].made == made, "sessions of 0.3 s put %d requests on the bus", health[0].made - made);
  vin_wanted[0] = true; present[0] = true; idle(70000); CHECK(health[0].made == made, "asked for while the VIN is wanted");
  vin_wanted[0] = false; run(2); CHECK(health[0].open && health[0].made == made + 1, "not asked for once the VIN is settled");
  health[0].tried = false; health[0].state = J1939_REQUEST_NO_ANSWER; may_send = false; run(5000);        /* nobody was there to hear it */
  CHECK(!health[0].open, "a request that was never sent stays open"); may_send = true; run(2);
  CHECK(health[0].open && health[0].made == made + 2, "never sent, and not asked for once somebody is there");
  say(64606UL, OTHER, "C8"); health[0].state = J1939_REQUEST_ANSWERED; idle(130000); CHECK(health[0].made == made + 2, "asked for again after it was answered");
  present[0] = false; run(2); made = health[0].made;
  { int i; present[0] = true; run(1005);                          /* nobody tells it: again every 60 s, five times */
    for (i = 1; i <= 7; i++) { CHECK(health[0].made == made + (i < 5 ? i : 5), "%d requests in minute %d", health[0].made - made, i); health[0].state = J1939_REQUEST_NO_ANSWER; idle(60205); } }
  present[0] = false; run(2);
}

/* ---- consent and wish (section by section of the rules in j1939_rx.c) ----------------------------------------------------------------------------------------------------------------------- */
#ifdef J1939_REQD_FOR_CHARGE
static void expect(int allowed, int wish, const char *what) { CHECK(consent[0] == allowed && says[0] == wish, "%s: consent %d, wish %d, not %d, %d", what, consent[0], says[0], allowed, wish); }
static void consent_and_wish(void) {
  char hex[17];
  unsigned c, m, k;
  int before;
  pass(1); expect(0, LINCP_VEHICLE_SILENT, "nobody has spoken");
  for (c = 0; c < 4U; c++) for (m = 0; m < 16U; m++) {
    snprintf(hex, sizeof hex, "FF%X0%X0FFFFFFFFFF", m, c);     /* byte 2 bits 5-8: the mode; byte 3 bits 5-6: the consent */
    say(32768UL, CONTROLLER, hex);
    k = (unsigned)(c == 1U && (!J1939_WISH_USES_MODE || m == 2U || m == 15U));
    CHECK(consent[0] == (c == 1U) && says[0] == (k ? LINCP_VEHICLE_WANTS : LINCP_VEHICLE_DOES_NOT), "consent %u, mode %u: %d, %d", c, m, consent[0], says[0]);
  }
  say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); pass(1); expect(1, LINCP_VEHICLE_WANTS, "yes, more energy");
  before = consent_calls + wish_calls; for (k = 0; k < 10U; k++) { run(1000); say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); } CHECK(consent_calls + wish_calls == before, "the layer is told the same again and again");
  pass(1); run(2499); expect(1, LINCP_VEHICLE_WANTS, "2.499 s after the last yes"); run(1); expect(0, LINCP_VEHICLE_SILENT, "2.5 s after the last yes");
  say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); say(32768UL, OTHER, "FFFFCFFFFFFFFFFF"); expect(0, LINCP_VEHICLE_DOES_NOT, "a veto of another unit");
  for (k = 0; k < 24U; k++) { run(100); if (k % 10U == 0U) say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); }
  expect(0, LINCP_VEHICLE_DOES_NOT, "2.4 s after the veto"); run(101); expect(1, LINCP_VEHICLE_WANTS, "2.5 s after the veto");
  say(32768UL, OTHER, "FFFFFFFFFFFFFFFF"); say(32768UL, THIRD, "FF20DFFFFFFFFFFF"); expect(1, LINCP_VEHICLE_WANTS, "other units that refuse nothing");
  run(2600); say(32768UL, OTHER, "FF2010FFFFFFFFFF"); expect(0, LINCP_VEHICLE_SILENT, "another unit's yes is not the controller's");
  say(32768UL, OTHER, "FF2000FFFFFFFFFF"); expect(0, LINCP_VEHICLE_DOES_NOT, "a veto while the controller is silent"); run(2600); expect(0, LINCP_VEHICLE_SILENT, "and after it");
  say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); say(32768UL, OTHER, "FF2000FFFFFFFFFF");
  for (k = 0; k < 70U; k++) {              /* a veto that is over does not come back when the 16 bits of its time wrap, 65.5 s later */
    run(1000); say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF");
    if (k >= 3U && consent[0] != 1) { CHECK(0, "the veto is back after %u s", k + 1U); break; }
  }
  say(32768UL, OTHER, "FF2000FFFFFFFFFF"); pass(1); run(1500);
  say(32768UL, CONTROLLER, "FF2000FFFFFFFFFF"); expect(0, LINCP_VEHICLE_DOES_NOT, "the controller's own no"); run(500);
  say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); expect(0, LINCP_VEHICLE_DOES_NOT, "the controller's yes 2 s after another unit's veto"); run(499);
  expect(0, LINCP_VEHICLE_DOES_NOT, "2.499 s after the veto"); run(1); expect(1, LINCP_VEHICLE_WANTS, "2.5 s after the veto: the controller's own no has not moved its time");
  say(32768UL, CONTROLLER, "FF2000FFFFFFFFFF"); expect(0, LINCP_VEHICLE_DOES_NOT, "a no at once"); say(32768UL, CONTROLLER, "FF2010FFFFFFFFFF"); expect(1, LINCP_VEHICLE_WANTS, "a yes at once"); run(2600);
  say(32768UL, CONTROLLER, "FF20"); expect(0, LINCP_VEHICLE_DOES_NOT, "a frame without the consent"); run(2600);
}
#else
static void consent_and_wish(void) {
  say(32768UL, CONTROLLER, "FF2000FFFFFFFFFF"); say(32768UL, OTHER, "FF2000FFFFFFFFFF"); run(3000);
  CHECK(consent_calls == 0 && wish_calls == 0, "a build that asks for no consent reads it all the same");
}
#endif

int main(int argc, char **argv) {
  now = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : 0U;
  memset(amps, 0, sizeof amps);
  pass(0);
  consent_and_wish();
  every_field();
  special_numbers();
  ages();
  one_source();
  charger();
  state_of_health();
#ifndef CH_A_ONLY
  say(61584UL, OTHER, "0000000011000000"); CHECK(layer[1][LINCP_VEHICLE_BATTERY].known, "the vehicle's battery is not given at inlet B");
#endif
  printf("j1939_rx: %d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
