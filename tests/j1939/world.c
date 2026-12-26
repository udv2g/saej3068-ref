/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See world.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"

const j1939_unit_t *const units[UNITS] = { &unit_0, &unit_1, &unit_2, &unit_3, &unit_4 };

unit_state_t u[UNITS];
heard_t heard_frame[256];
int heard_n;
asked_t asked[64];
int asked_n;
bool we_send_it;
uint32_t clock_start, pass_ms = 1, passes = 1;
int checks, failures;
void (*vehicle)(void);
/* ---- hooks of the units ------------------------------------------------------------------------------------------------ */

void test_rx_frame(int unit, uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len) {
  if (heard_n == 256) return;
  heard_frame[heard_n].unit = unit;
  heard_frame[heard_n].ch = ch;
  heard_frame[heard_n].pgn = pgn;
  heard_frame[heard_n].source = source;
  heard_frame[heard_n].dest = dest;
  heard_frame[heard_n].len = len;
  memcpy(heard_frame[heard_n].data, data, len);
  heard_n++;
}

void test_rx_tick(int unit, uint8_t ch, uint32_t now) {
  (void)now;
  u[unit].ticks[ch]++;
}

bool test_tx_requested(int unit, uint8_t ch, uint32_t pgn, uint8_t requester) {
  if (asked_n < 64) {
    asked[asked_n].unit = unit;
    asked[asked_n].ch = ch;
    asked[asked_n].pgn = pgn;
    asked[asked_n].requester = requester;
    asked_n++;
  }
  return we_send_it && pgn == PGN_MESSAGE;
}

/* ---- time ---------------------------------------------------------------------------------------------------------------- */

uint32_t ms(void) { return (uint32_t)(can_bus_now_us() / 1000U); }
uint32_t now(void) { return clock_start + ms(); }

/* the test's application: the first four bytes say when the frame was handed over, so that an old one shows */
static void talk(int i) {
  uint8_t d[8] = { 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF };
  uint32_t t = ms();
  if (!u[i].talks || (u[i].last_talk != 0U && t - u[i].last_talk < 100U)) return;
  memcpy(d, &t, 4);
  if (units[i]->send(0, 6, PGN_MESSAGE, 0, d)) u[i].last_talk = t;
}

static void pass(int i) {
  uint32_t k;
  for (k = 0; k < passes; k++) {
    units[i]->step(now());
    talk(i);
  }
}

void run(uint32_t n) {
  int i, tenth;
  while (n-- > 0U) {
    bool phases = false;
    for (i = 0; i < UNITS; i++) if (u[i].powered && u[i].phase != 0U) phases = true;
    for (tenth = 1; phases && tenth < 10; tenth++) {
      can_bus_run(100);
      for (i = 0; i < UNITS; i++) if (u[i].powered && u[i].phase == (unsigned)tenth && ms() % pass_ms == 0U) pass(i);
    }
    can_bus_run(phases ? 100U : 1000U);
    if (vehicle) vehicle();
    if (ms() % pass_ms != 0U) continue;
    for (i = 0; i < UNITS; i++) if (u[i].powered && u[i].phase == 0U) pass(i);
  }
}

bool power(int i, uint32_t identity) {
  u[i].powered = units[i]->init(identity, false, now());
  return u[i].powered;
}

/* ---- the vehicle's nodes ------------------------------------------------------------------------------------------------- */

hal_can_frame_t frame(uint32_t id, bool extended, const char *hex) {
  hal_can_frame_t f;
  unsigned v;
  memset(&f, 0, sizeof f);
  f.id = id;
  f.extended = extended;
  for (; f.dlc < 8U && sscanf(hex, "%2x", &v) == 1; hex += 2) f.data[f.dlc++] = (uint8_t)v;
  return f;
}

bool put(int node, uint32_t id, const char *hex) {
  hal_can_frame_t f = frame(id, true, hex);
  return can_bus_send(node, &f);
}

bool put_short(int node, uint32_t id, const char *hex) {
  hal_can_frame_t f = frame(id, false, hex);
  return can_bus_send(node, &f);
}

/* filters that let everything in */
const hal_can_filter_t any_frame[2] = { { 0, 0, true }, { 0, 0, false } };

/* the vehicle's controllers are on the bus: they acknowledge, and send nothing unless told to */
void wake(int node) {
  can_bus_open(node, 250000, any_frame, 2);
  can_bus_awake(node, true);
}

/* ---- the log ------------------------------------------------------------------------------------------------------------- */

/* entry of the log from `from` on, by sender and identifier; -1 if there is none */
int find(int from, int sender, uint32_t id) {
  int i;
  for (i = from; i < can_bus_logged; i++) {
    if ((sender == NODE_OF_ANY || can_bus_log[i].sender == sender) && can_bus_log[i].frame.id == id && can_bus_log[i].frame.extended && can_bus_log[i].acked) return i;
  }
  return -1;
}

int count(int from, int sender, uint32_t id) {
  int n = 0;
  for (from = find(from, sender, id); from >= 0; from = find(from + 1, sender, id)) n++;
  return n;
}

/* every frame of a sender, acknowledged or not */
int count_all(int from, int sender) {
  int i, n = 0;
  for (i = from; i < can_bus_logged; i++) n += can_bus_log[i].sender == sender;
  return n;
}

double at_ms(int entry) { return entry < 0 ? -1.0 : (double)can_bus_log[entry].from_us / 1000.0; }
double end_ms(int entry) { return entry < 0 ? -1.0 : (double)can_bus_log[entry].to_us / 1000.0; }

bool bytes_are(int entry, const char *hex) {
  char text[17] = "";
  int i;
  if (entry < 0) return false;
  for (i = 0; i < can_bus_log[entry].frame.dlc; i++) snprintf(text + 2 * i, 3, "%02X", can_bus_log[entry].frame.data[i]);
  return strcmp(text, hex) == 0;
}

/* how old the values of a talk() frame were when it went out */
static double age_ms(int entry) {
  uint32_t t;
  memcpy(&t, can_bus_log[entry].frame.data, 4);
  return at_ms(entry) - (double)t;
}

void check_messages_are_fresh(int from, int sender, uint32_t id) {
  int i;
  double worst = 0.0;
  for (i = find(from, sender, id); i >= 0; i = find(i + 1, sender, id)) if (age_ms(i) > worst) worst = age_ms(i);
  CHECK(worst < 5.0, "a message was %.1f ms old when it went out", worst);
}

/* a unit that has its address and talks; the vehicle is awake but silent */
void bring_up(int i, uint32_t identity) {
  wake(VEHICLE);
  u[i].talks = true;
  CHECK(power(i, identity), "the unit starts");
  run(400);
  CHECK(units[i]->address_state(0) == J1939_CLAIMED, "the unit has its address after 400 ms");
}

/* ---- main ---------------------------------------------------------------------------------------------------------------- */

int main(int argc, char **argv) {
  int i;
  if (argc > 2) clock_start = (uint32_t)strtoul(argv[2], NULL, 0);
  for (i = 0; i < scenario_n; i++) {
    if (argc < 2 || strcmp(argv[1], "list") == 0) {
      printf("%s\n", scenarios[i].name);
    } else if (strcmp(argv[1], scenarios[i].name) == 0) {
      can_bus_reset();
      scenarios[i].run();
      printf("%s at %lu: %d checks, %d failures\n", scenarios[i].name, (unsigned long)clock_start, checks, failures);
      return failures ? 1 : 0;
    }
  }
  return argc < 2 || strcmp(argv[1], "list") == 0 ? 0 : 2;
}
