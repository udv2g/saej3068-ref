/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Scenarios for j1939/j1939_net.c on the software bus. Built and run by tests/test_j1939_net.py; see world.h. */
#include <string.h>
#include "world.h"

/* ---- address claim ----------------------------------------------------------------------------------------------------------- */

static void claim(void) {
  int first, message;
  bring_up(0, 0xA5C3);
  first = find(0, 0, ID_CLAIM(0x82));
  message = find(0, 0, ID_MESSAGE(0x82));
  CHECK(first == 0, "the first frame is the claim for 130");
  CHECK(bytes_are(first, "C3A5A0AA00560080"), "its NAME: identity A5C3, manufacturer 555, function 86, address choice");
  CHECK(at_ms(first) <= 2.0, "at once: %.2f ms", at_ms(first));
  CHECK(count(0, 0, ID_CLAIM(0x82)) == 1, "once: nobody has sent anything");
  CHECK(at_ms(message) - end_ms(first) >= 250.0 && at_ms(message) - end_ms(first) < 254.0, "the first message 250 ms after the claim: %.2f ms", at_ms(message) - end_ms(first));
  CHECK(units[0]->address(0) == 130, "address 130");
  check_messages_are_fresh(0, 0, ID_MESSAGE(0x82));
}

static void claim_lost(void) {
  int theirs, second;
  wake(VEHICLE);
  u[0].talks = true;
  power(0, 1);
  run(100);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(400);
  theirs = find(0, VEHICLE, ID_CLAIM(0x82));
  second = find(0, 0, ID_CLAIM(0x83));
  CHECK(second > theirs && at_ms(second) - end_ms(theirs) < 3.0, "131 is claimed at once after 130 is lost");
  CHECK(find(theirs, 0, ID_CLAIM(0x82)) < 0, "130 is not claimed again");
  CHECK(at_ms(find(0, 0, ID_MESSAGE(0x83))) - end_ms(second) >= 250.0, "250 ms again for the new address");
  CHECK(count(0, 0, ID_MESSAGE(0x82)) == 0, "no message ever from 130");
  CHECK(units[0]->address(0) == 131, "address %u", units[0]->address(0));
}

/* addresses that other units have claimed are passed over, also round the end of the range */
static void claim_skips_taken(void) {
  int a;
  wake(VEHICLE);
  power(0, 1);
  run(5);
  for (a = 131; a <= 247; a++) { put(VEHICLE, ID_CLAIM((uint32_t)a), NAME_HIGH); run(2); }
  put(VEHICLE, ID_CLAIM(128), NAME_HIGH);
  run(2);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(400);
  CHECK(units[0]->address(0) == 129 && units[0]->address_state(0) == J1939_CLAIMED, "129 is the only free one: %u", units[0]->address(0));
  CHECK(count(0, 0, ID_CLAIM(0x83)) == 0, "no taken address is tried");
}

static void claim_won(void) {
  int theirs, again;
  wake(VEHICLE);
  u[0].talks = true;
  power(0, 1);
  run(5);
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");                      /* so that the claim after the first frame is out of the way */
  run(200);
  put(VEHICLE, ID_CLAIM(0x82), NAME_HIGH);
  run(400);
  theirs = find(0, VEHICLE, ID_CLAIM(0x82));
  again = find(theirs, 0, ID_CLAIM(0x82));
  CHECK(again >= 0 && at_ms(again) - end_ms(theirs) < 3.0, "the claim is repeated at once");
  CHECK(at_ms(find(0, 0, ID_MESSAGE(0x82))) - end_ms(again) >= 250.0, "objected to within the 250 ms: they begin again");
  theirs = can_bus_logged;
  put(VEHICLE, ID_CLAIM(0x82), NAME_HIGH);
  run(300);
  CHECK(count(theirs, 0, ID_CLAIM(0x82)) == 1, "later the claim is repeated once");
  CHECK(count(theirs, 0, ID_MESSAGE(0x82)) >= 2, "and the messages go on: an address already held needs no new wait");
  CHECK(units[0]->address(0) == 130, "address %u", units[0]->address(0));
}

/* Frames that wait in the controller when the address is lost must not go out: a third unit keeps the bus busy with more urgent frames. */
static void busy_bus(void) {
  while (put(OTHER, 0x0CFE0000UL | 0x20, "0011223344556677")) { }
}

static void claim_lost_with_frames_waiting(void) {
  uint8_t d[8] = { 0 };
  int theirs;
  bring_up(0, 1);
  u[0].talks = false;
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");                      /* and the claim that follows the first frame is out of the way */
  run(20);
  wake(OTHER);
  vehicle = busy_bus;
  run(20);
  CHECK(units[0]->send(0, 6, PGN_MESSAGE, 0, d) && units[0]->send(0, 6, PGN_MESSAGE, 0, d), "two messages wait");
  put(VEHICLE, 0x00EEFF82UL, NAME_LOW);                        /* more urgent than the traffic */
  run(20);
  CHECK(units[0]->address(0) == 131, "130 is lost");
  vehicle = NULL;
  theirs = find(0, VEHICLE, 0x00EEFF82UL);
  run(500);
  CHECK(theirs >= 0 && count(theirs, 0, ID_MESSAGE(0x82)) == 0, "nothing goes out from 130 any more");
  CHECK(units[0]->address_state(0) == J1939_CLAIMED, "131 is claimed");
}

static int short_received;
/* a product that reads the controller itself, because it wants 11-bit frames from the same bus */
static bool passes_them_on;
static void product_reads_at(uint32_t pass) {                  /* `pass`: the time the product has read at the beginning of its pass */
  hal_can_frame_t f;
  while (passes_them_on && units[0]->can_receive(0, &f)) {
    if (!f.extended && f.id == 0x321U) short_received++;
    units[0]->frame(&f, pass);
  }
}
static void product_reads(void) { product_reads_at(now()); }

/* The address is lost while a frame from it is on the wire, and the others vanish `vanish` tenths of a millisecond after the winning claim, which begins
   `phase` tenths after a pass. The old frame's acknowledgment must not count for the new claim. */
typedef struct {
  int every;                     /* the main loop comes round every so many tenths */
  bool reads;                    /* the product reads the controller itself */
  bool busy;                     /* the vehicle sends more urgent frames, too */
  bool twice;                    /* the next address is lost as well, at once */
  uint32_t late;                 /* us; the pass has taken this long when it takes its frames back */
  int between;                   /* so many frames of another unit come after the winning claim and before the unit's own: one of these is on the wire late */
} main_loop_t;

static bool claim_lost_and_bus_gone(const main_loop_t *l, int phase, int vanish) {
  uint8_t d[8] = { 0 };
  uint32_t sa = l->twice ? 0x84U : 0x83U, pass;
  bool gone = false;
  int i, k, claimed;
  can_bus_reset();
  u[0].talks = false;
  u[0].last_talk = 0;
  wake(VEHICLE);
  wake(OTHER);
  passes_them_on = l->reads;
  vehicle = l->reads ? product_reads : NULL;
  if (l->reads) units[0]->can_open(0, 250000, any_frame, 2);
  u[0].powered = units[0]->init(1, l->reads, now());
  run(300);
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");
  run(20);
  can_bus_log_clear();
  can_bus_abort_after(0, l->late);
  for (i = 0; i < 80; i++) {                                   /* 8 ms and more, in tenths; the unit has a message to send in every pass */
    if (l->busy && i % 20 == 0) { put(VEHICLE, 0x0CFE0010UL, "0011223344556677"); put(VEHICLE, 0x0CFE0110UL, "0011223344556677"); }
    if (i == 20 + phase) {                                     /* the unit's own frames are on the bus by then */
      put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
      if (l->twice) put(VEHICLE, ID_CLAIM(0x83), NAME_LOW);
      for (k = 0; k < l->between; k++) put(OTHER, 0x18F00010UL + 256U * (uint32_t)k, "0011223344556677");
    }
    can_bus_run(100);
    k = find(0, VEHICLE, ID_CLAIM(l->twice ? 0x83U : 0x82U));
    if (k >= 0 && !gone) {
      uint64_t at = can_bus_log[k].to_us + 100U * (uint64_t)vanish;
      uint32_t in = at > can_bus_now_us() ? (uint32_t)(at - can_bus_now_us()) : 0U;
      can_bus_sleep_in(VEHICLE, in);
      can_bus_sleep_in(OTHER, in);
      gone = true;
    }
    if (i % l->every == l->every - 1) {
      pass = now();
      if (l->reads) product_reads_at(pass);
      units[0]->step(pass);
      for (k = 0; k < 3; k++) units[0]->send(0, 6, PGN_MESSAGE, 0, d);   /* 1.6 ms on the bus: one is on the wire in the next pass */
    }
  }
  can_bus_abort_after(0, 0);
  CHECK(gone && units[0]->address(0) == sa, "130 is lost: %u", units[0]->address(0));
  u[0].talks = true;
  run(500);
  can_bus_awake(VEHICLE, true);
  run(1000);
  claimed = find(0, 0, ID_CLAIM(sa));
  for (i = 0; i < can_bus_logged; i++) {
    const can_bus_entry_t *e = &can_bus_log[i];
    if (e->sender == 0 && e->frame.id == ID_MESSAGE(sa) && (claimed < 0 || at_ms(i) - end_ms(claimed) < 250.0)) return false;
  }
  return count(0, 0, ID_MESSAGE(sa)) > 2;
}

static void check_main_loops(const main_loop_t *l, int n, int last_vanish, int step) {
  int phase, vanish, bad, runs;
  for (; n > 0; n--, l++) {
    bad = runs = 0;
    for (phase = 0; phase < 20; phase++) for (vanish = 0; vanish <= last_vanish; vanish += step, runs++) bad += !claim_lost_and_bus_gone(l, phase, vanish);
    CHECK(bad == 0, "a pass every %d tenths, reads %d, busy %d, twice %d, late by %u us, %d frames between: in %d of %d runs a message went out without a claim 250 ms before", l->every, l->reads,
          l->busy, l->twice, l->late, l->between, bad, runs);
  }
}

static void claim_lost_with_a_frame_on_the_wire(void) {
  static const main_loop_t loops[] = {
    { 10, false, false, false, 0, 0 }, { 3, false, false, false, 0, 0 }, { 3, false, true, false, 0, 0 }, { 20, true, false, false, 0, 0 }, { 20, true, true, false, 0, 0 },
    { 1, false, false, false, 0, 0 },
  };
  check_main_loops(loops, (int)(sizeof loops / sizeof loops[0]), 15, 1);
}

/* The same when time passes between the beginning of the pass, where the clock is read, and the moment the frames are taken back. The next pass follows
   at once, as in a real main loop, or a while later. */
static void claim_lost_late_in_a_pass(void) {
  static const main_loop_t loops[] = {
    { 1, false, false, false, 700, 1 }, { 1, false, false, false, 1100, 2 }, { 1, false, false, false, 1500, 2 }, { 1, false, false, false, 1500, 3 },
    { 4, false, false, false, 1500, 3 }, { 10, false, false, false, 1500, 3 }, { 1, true, false, false, 1100, 2 }, { 1, true, false, false, 1500, 3 },
    { 4, true, false, false, 1300, 2 }, { 1, false, false, true, 1500, 2 }, { 1, true, false, true, 1500, 2 },
  };
  check_main_loops(loops, (int)(sizeof loops / sizeof loops[0]), 40, 2);
}

/* The silence after the claim is never shorter than 250 ms, although it is counted in whole ms and the acknowledgment falls anywhere in one. */
static void silence_is_250_ms(void) {
  uint8_t d[8] = { 0 };
  int start, i;
  double wait;
  for (start = 0; start < 20; start++) {
    can_bus_reset();
    wake(VEHICLE);
    can_bus_run(100U * (uint32_t)start);
    power(0, 1);
    for (i = 0; i < 2600; i++) {                               /* a pass every tenth of a ms */
      can_bus_run(100);
      units[0]->step(now());
      units[0]->send(0, 6, PGN_MESSAGE, 0, d);
    }
    wait = at_ms(find(0, 0, ID_MESSAGE(0x82))) - end_ms(find(0, 0, ID_CLAIM(0x82)));
    CHECK(wait >= 250.0 && wait < 252.0, "%.2f ms", wait);
  }
}

/* Two units with the same NAME are a mistake of the maker. It is reported; the answer tells the other unit, once in a second at most, so that the two do
   not fill the bus. */
#define OUR_NAME "C3A5A0AA00560080"
static void claim_equal_names(void) {
  int from, i;
  bring_up(0, 0xA5C3);
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");
  run(1200);
  CHECK(!units[0]->duplicate(0), "nobody else has the NAME");
  put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");               /* our last claim is only 20 ms old: the first answer goes out all the same */
  run(20);
  from = can_bus_logged;
  put(VEHICLE, ID_CLAIM(0x82), OUR_NAME);
  run(2);
  CHECK(units[0]->duplicate(0), "it is reported");
  run(2 * S);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "one answer: %d", count(from, 0, ID_CLAIM(0x82)));
  CHECK(units[0]->address(0) == 130 && units[0]->address_state(0) == J1939_CLAIMED, "the address is kept");
  from = can_bus_logged;
  for (i = 0; i < 300; i++) { put(VEHICLE, ID_CLAIM(0x82), OUR_NAME); run(10); }
  CHECK(count(from, 0, ID_CLAIM(0x82)) >= 30 && count(from, 0, ID_CLAIM(0x82)) <= 38, "3 s of claims, an answer every 80 ms at most: %d", count(from, 0, ID_CLAIM(0x82)));
  CHECK(count(from, 0, ID_MESSAGE(0x82)) >= 28, "its messages go on");
  run(62 * S);
  CHECK(!units[0]->sending(), "quiet");
  units[0]->start(now());
  run(1200);
  CHECK(units[0]->duplicate(0) && units[0]->address_state(0) == J1939_CLAIMED, "after a quiet time it looks for the other unit");
  run(200);
  CHECK(!units[0]->duplicate(0), "and is normal again when that has shown nobody");
  put(VEHICLE, ID_CLAIM(0x90), OUR_NAME);                      /* from another address it says the same */
  run(5);
  CHECK(units[0]->duplicate(0) && units[0]->address(0) == 130, "the source address does not matter");
  CHECK(!units[0]->duplicate(1), "an inlet that is not built has no duplicate");
}

/* a unit that sends from our address without a claim: ours is repeated, once in a second at most */
static void message_from_our_address(void) {
  int from, i;
  bring_up(0, 9);
  put(VEHICLE, ANY_MESSAGE | 0x10, "00");
  run(1200);
  from = can_bus_logged;
  for (i = 0; i < 300; i++) { put(VEHICLE, ANY_MESSAGE | 0x82, "00"); run(10); }
  CHECK(count(from, 0, ID_CLAIM(0x82)) >= 30 && count(from, 0, ID_CLAIM(0x82)) <= 38, "3 s, a claim every 80 ms at most: %d", count(from, 0, ID_CLAIM(0x82)));
  CHECK(!units[0]->duplicate(0), "that alone is no equal NAME");
}

/* two units that start at the same instant, with (1) or without (0) a third one that acknowledges */
static void same_instant(bool third) {
  uint32_t identity;
  for (identity = 1; identity <= 24U; identity++) {
    uint32_t swap = identity & 1U;
    can_bus_reset();
    vehicle = NULL;
    if (third) wake(VEHICLE);
    u[0].talks = u[1].talks = true;
    u[0].last_talk = u[1].last_talk = 0;
    power(0, identity * 37U + swap);
    power(1, identity * 37U + 1U - swap);
    run(5 * S);
    CHECK(units[0]->address_state(0) == J1939_CLAIMED && units[1]->address_state(0) == J1939_CLAIMED, "both have an address");
    CHECK(units[swap]->address(0) == 130 && units[1U - swap]->address(0) == 131, "the lower NAME keeps 130: %u and %u", units[0]->address(0), units[1]->address(0));
    CHECK(count(0, (int)(1U - swap), ID_MESSAGE(0x82)) == 0, "the loser never sends from 130");
    CHECK(count_all(0, 0) < 80 && count_all(0, 1) < 80, "no storm: %d and %d frames in 5 s", count_all(0, 0), count_all(0, 1));
  }
}

static void same_instant_alone(void) { same_instant(false); }
static void same_instant_on_a_live_bus(void) { same_instant(true); }

/* a unit with a lower NAME sits on every address */
static int claims_answered;
static void takes_every_address(void) {
  hal_can_frame_t f;
  while (can_bus_receive(VEHICLE, &f)) {
    if ((f.id & 0x1FFFFF00UL) != 0x18EEFF00UL || (f.id & 0xFFU) == 254U) continue;
    claims_answered++;
    put(VEHICLE, f.id, NAME_LOW);
  }
}

static void all_addresses_taken(void) {
  uint8_t d[8] = { 0 };
  int none, a, from, last;
  uint32_t t;
  wake(VEHICLE);
  vehicle = takes_every_address;
  u[0].talks = true;
  power(0, 77);
  claims_answered = 0;
  run(3 * S);
  CHECK(claims_answered == 120, "each address from 128 to 247 is tried once: %d", claims_answered);
  for (a = 128; a <= 247; a++) CHECK(count(0, 0, ID_CLAIM((uint32_t)a)) == 1, "address %d", a);
  CHECK(units[0]->address_state(0) == J1939_NO_ADDRESS && units[0]->address(0) == 254, "no address");
  none = find(0, 0, ID_CLAIM_NONE);
  last = find(0, VEHICLE, ID_CLAIM(129));
  CHECK(none >= 0 && bytes_are(none, "4D00A0AA00560080"), "the message that says so, with the NAME");
  CHECK(at_ms(none) - end_ms(last) <= 156.0, "within 0 to 153 ms: %.1f", at_ms(none) - end_ms(last));
  CHECK(count_all(none + 1, 0) == 0, "then nothing");
  CHECK(!units[0]->send(0, 6, PGN_MESSAGE, 0, d), "no message without an address");
  CHECK(units[0]->request(0, PGN_UNKNOWN, 255), "a request is taken");
  run(10);
  CHECK(units[0]->request_state(0, PGN_UNKNOWN) == J1939_REQUEST_NO_ANSWER, "and ends at once");

  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
  for (t = 0; t < 4U; t++) { run(40); put(VEHICLE, ID_REQUEST(255, 0x11), "00EE00"); }   /* more requests must not put the answer off */
  run(300);
  CHECK(at_ms(find(from, 0, ID_CLAIM_NONE)) - end_ms(find(from, VEHICLE, ID_REQUEST(255, 0x10))) < 200.0, "a request for the claim is answered within 200 ms");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x10), "E8FD00");
  put(VEHICLE, ID_REQUEST(254, 0x10), "E8FD00");
  heard_n = 0;
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(300);
  CHECK(count_all(from, 0) == 0, "no other request is");
  CHECK(heard_n == 1 && heard_frame[0].pgn == 65265UL, "messages to all are still received");

  run(61 * S);
  CHECK(!units[0]->sending(), "quiet");
  from = can_bus_logged;
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(500);
  CHECK(count_all(from, 0) == 1 && count(from, 0, ID_CLAIM_NONE) == 1, "a frame after the quiet time: it says once more that it has no address");
  run(61 * S);
  vehicle = NULL;
  from = can_bus_logged;
  units[0]->connector(0, true, now());
  run(500);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1 && units[0]->address(0) == 130, "a plug-in tries all of them again, from the preferred one on");
}

/* the wait before a unit says that it has no address is random, and requests that keep coming do not put the answer off */
static bool ask_every_ms;
static void takes_every_address_and_asks(void) {
  takes_every_address();
  if (ask_every_ms) put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
}

static void no_address_waits(void) {
  double longest = 0.0;
  uint32_t identity;
  for (identity = 1; identity <= 12U; identity++) {
    int none, from;
    double wait;
    can_bus_reset();
    wake(VEHICLE);
    ask_every_ms = false;
    vehicle = takes_every_address_and_asks;
    power(0, identity);
    run(S);
    none = find(0, 0, ID_CLAIM_NONE);
    wait = at_ms(none) - end_ms(find(0, VEHICLE, ID_CLAIM(129)));
    CHECK(none >= 0 && wait <= 156.0, "0 to 153 ms: %.1f", wait);
    if (wait > longest) longest = wait;
    from = can_bus_logged;
    ask_every_ms = true;
    run(300);
    wait = at_ms(find(from, 0, ID_CLAIM_NONE)) - at_ms(from);
    CHECK(wait > 0.0 && wait < 200.0, "answered within 200 ms: %.1f", wait);
  }
  CHECK(longest > 80.0, "the wait is not always short: %.1f", longest);
}

static void request_for_the_claim(void) {
  int from;
  bring_up(0, 1);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(20);
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x10), "00EE00");
  run(200);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "a request to all is answered once");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x10), "00EE00");
  run(200);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "a request to us too");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x83, 0x10), "00EE00");
  put(VEHICLE, ID_REQUEST(255, 0x10), "00EE");
  run(200);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 0, "not one to another unit, and not one that is too short");
  CHECK(asked_n == 0, "the application is not asked about the claim");
}

/* ---- requests and refusals --------------------------------------------------------------------------------------------------- */

static void refusal(void) {
  int from, r;
  bring_up(0, 1);
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD01");
  run(250);
  r = find(from, 0, ID_ACK(0x82));
  CHECK(bytes_are(r, "01FFFFFF27E8FD01"), "refused, with the requester's address and the PGN as it was asked for");
  CHECK(at_ms(r) - end_ms(from) < 200.0, "within 200 ms: %.1f", at_ms(r) - end_ms(from));
  CHECK(count(from, 0, ID_ACK(0x82)) == 1, "once");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x27), "E8FD00");
  run(250);
  CHECK(count(from, 0, ID_ACK(0x82)) == 0, "a request to all is not refused");
  CHECK(asked_n == 2 && asked[1].pgn == PGN_UNKNOWN && asked[1].requester == 0x27, "the application was asked each time");
  from = can_bus_logged;
  we_send_it = true;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "D6FE00");
  run(250);
  CHECK(asked_n == 3 && asked[2].pgn == PGN_MESSAGE && count(from, 0, ID_ACK(0x82)) == 0, "a message the application sends is not refused");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD00");
  put(VEHICLE, ID_REQUEST(0x82, 0x28), "E9FD00");
  put(VEHICLE, ID_REQUEST(0x82, 0x29), "EAFD00");
  run(250);
  CHECK(count(from, 0, ID_ACK(0x82)) == 3, "three requests in one millisecond, three refusals: %d", count(from, 0, ID_ACK(0x82)));
}

/* a request that comes before the address is ours is not refused: nothing but the claim may go out then */
static void no_refusal_in_the_silence(void) {
  wake(VEHICLE);
  power(0, 1);
  run(100);
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD00");
  run(400);
  CHECK(count(0, 0, ID_ACK(0x82)) == 0 && asked_n == 0, "no refusal");
}

static void refusal_too_late(void) {
  int from;
  bring_up(0, 1);
  u[0].talks = false;
  run(5);
  can_bus_buffers(0, 0);
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD00");
  run(100);
  from = can_bus_logged;
  can_bus_buffers(0, 3);
  run(20);
  CHECK(count(from, 0, ID_ACK(0x82)) == 1, "no buffer free for 100 ms: the refusal goes out afterwards");
  can_bus_buffers(0, 0);
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD00");
  run(250);
  from = can_bus_logged;
  can_bus_buffers(0, 3);
  run(100);
  CHECK(count(from, 0, ID_ACK(0x82)) == 0, "for 250 ms: it is too late, and dropped");
}

static void own_request(void) {
  int from, a, b, c;
  bring_up(0, 1);
  from = can_bus_logged;
  CHECK(units[0]->request_state(0, 65260UL) == J1939_REQUEST_NONE, "not asked yet");
  CHECK(units[0]->request(0, 65260UL, 255), "a request to all");
  CHECK(!units[0]->request(0, 65260UL, 255), "not twice");
  run(10 * S);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 3, "three tries, then no more: %d", count(from, 0, ID_REQUEST(255, 0x82)));
  a = find(from, 0, ID_REQUEST(255, 0x82));
  b = find(a + 1, 0, ID_REQUEST(255, 0x82));
  c = find(b + 1, 0, ID_REQUEST(255, 0x82));
  CHECK(bytes_are(a, "ECFE00"), "three bytes, the PGN");
  CHECK(at_ms(b) - at_ms(a) >= 1249.0 && at_ms(b) - at_ms(a) < 1255.0 && at_ms(c) - at_ms(b) >= 1249.0 && at_ms(c) - at_ms(b) < 1255.0,
        "1.25 s apart: %.1f and %.1f ms", at_ms(b) - at_ms(a), at_ms(c) - at_ms(b));
  CHECK(units[0]->request_state(0, 65260UL) == J1939_REQUEST_NO_ANSWER, "no answer");

  from = can_bus_logged;
  heard_n = 0;
  CHECK(units[0]->request(0, 65260UL, 255) && units[0]->request(0, 64606UL, 0x49), "two at a time");
  CHECK(!units[0]->request(0, PGN_UNKNOWN, 0x49), "not three");
  run(100);
  put(VEHICLE, 0x18FEEC49UL, "3132333435363738");             /* PGN 65260 */
  put(VEHICLE, 0x18FC5E50UL, "64");                           /* PGN 64606, from another unit than the one asked */
  run(5);
  CHECK(units[0]->request_state(0, 65260UL) == J1939_REQUEST_ANSWERED, "answered");
  CHECK(units[0]->request_state(0, 64606UL) == J1939_REQUEST_WAITING, "somebody else's message is no answer");
  run(1300);
  put(VEHICLE, ID_ACK(0x49), "01FFFFFF835EFC00");             /* a refusal, but not to us */
  put(VEHICLE, ID_ACK(0x50), "01FFFFFF825EFC00");             /* not from the unit asked */
  put(VEHICLE, ID_ACK(0x49), "00FFFFFF825EFC00");             /* not a refusal */
  run(5);
  CHECK(units[0]->request_state(0, 64606UL) == J1939_REQUEST_WAITING, "three acknowledgments that say nothing to this request");
  put(VEHICLE, ID_ACK(0x49), "01FFFFFF82FFFF00");             /* another PGN */
  put(VEHICLE, ID_ACK(0x49), "01FFFFFF825EFC00");
  run(5);
  CHECK(units[0]->request_state(0, 64606UL) == J1939_REQUEST_REFUSED, "refused");
  run(5 * S);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 1 && count(from, 0, ID_REQUEST(0x49, 0x82)) == 2, "no try after the answer");
  CHECK(units[0]->request(0, PGN_UNKNOWN, 0x49), "there is room again");
}

/* ---- long messages (J1939-21, transport protocol) ----------------------------------------------------------------------------- */

#define ID_LONG(sa)        (0x1CECFF00UL | (sa))            /* priority 7, PGN 60416, to all */
#define ID_PACKET(sa)      (0x1CEBFF00UL | (sa))            /* PGN 60160 */
#define ID_LONG_TO(dest, sa)   (0x1CEC0000UL | ((uint32_t)(dest) << 8) | (sa))
#define ID_PACKET_TO(dest, sa) (0x1CEB0000UL | ((uint32_t)(dest) << 8) | (sa))

/* PGN 64606 in 10 bytes, for the application: it gets the first 8 */
static void long_message(void) {
  int from;
  bring_up(0, 9);
  heard_n = 0;
  put(VEHICLE, ID_LONG(0x49), "200A0002FF5EFC00");
  run(50);
  put(VEHICLE, ID_PACKET(0x49), "0111121314151617");
  run(50);
  put(VEHICLE, ID_PACKET(0x49), "0218191AFFFFFFFF");
  run(50);
  CHECK(heard_n == 0, "nobody has asked for it: it is not followed");
  from = can_bus_logged;
  units[0]->request(0, 64606UL, 255);
  run(100);
  put(VEHICLE, ID_LONG(0x49), "200A0002FF5EFC00");
  run(700);
  put(VEHICLE, ID_PACKET(0x49), "0111121314151617");
  run(700);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 1, "the request is not repeated while the answer comes in");
  put(VEHICLE, ID_PACKET(0x49), "0218191AFFFFFFFF");
  run(5);
  CHECK(heard_n == 1 && heard_frame[0].pgn == 64606UL && heard_frame[0].source == 0x49 && heard_frame[0].dest == 255 && heard_frame[0].len == 8 &&
        memcmp(heard_frame[0].data, "\x11\x12\x13\x14\x15\x16\x17\x18", 8) == 0, "the first 8 bytes, once");
  CHECK(units[0]->request_state(0, 64606UL) == J1939_REQUEST_ANSWERED, "the request is answered");
  run(3 * S);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 1, "and not made again");
}

/* what is not an announcement that can be followed */
static void long_message_wrong(void) {
  static const char *const wrong[] = {
    "20080002FF5EFC00",           /* 8 bytes */
    "20FA0600FF5EFC00",           /* 1786 bytes */
    "200A0003FF5EFC00",           /* 10 bytes in three packets */
    "100A0002FF5EFC00",           /* not the first byte of a broadcast */
    "200A0002FF5FFC00",           /* another PGN */
    "200A0002FF5EFC",             /* 7 bytes */
  };
  size_t i;
  bring_up(0, 9);
  units[0]->request(0, 64606UL, 255);
  run(20);
  heard_n = 0;
  for (i = 0; i < sizeof wrong / sizeof wrong[0]; i++) {
    put(VEHICLE, ID_LONG(0x49), wrong[i]);
    run(5);
    put(VEHICLE, ID_PACKET(0x49), "0111121314151617");
    run(5);
    put(VEHICLE, ID_PACKET(0x49), "0218191A1B1C1D1E");
    run(5);
    CHECK(heard_n == 0, "%s is not followed", wrong[i]);
  }
}

/* the message of a request to one unit counts only from that unit */
static void long_message_from_the_unit_asked(void) {
  bring_up(0, 9);
  units[0]->request(0, 64606UL, 0x49);
  run(20);
  heard_n = 0;
  put(VEHICLE, ID_LONG(0x50), "200A0002FF5EFC00");
  run(5);
  put(VEHICLE, ID_LONG(0x49), "200A0002FF5EFC00");
  run(5);
  put(VEHICLE, ID_PACKET(0x50), "0151525354555657");
  put(VEHICLE, ID_PACKET(0x49), "0111121314151617");
  run(5);
  put(VEHICLE, ID_PACKET(0x50), "0258595AFFFFFFFF");
  put(VEHICLE, ID_PACKET(0x49), "0218191AFFFFFFFF");
  run(5);
  CHECK(heard_n == 1 && heard_frame[0].source == 0x49 && heard_frame[0].data[0] == 0x11, "the one of 0x49");
}

/* A broadcast that failed: its unit gives way to another one the next time, but only for the same message and to a proper announcement, and only until a
   broadcast of its own has been of use. */
static void announce(uint32_t sa, const char *hex) {
  put(VEHICLE, ID_LONG(sa), hex);
  run(3);
}

static void packets(uint32_t sa, const char *first) {
  put(VEHICLE, ID_PACKET(sa), first);
  run(3);
  put(VEHICLE, ID_PACKET(sa), "0218191AFFFFFFFF");
  run(3);
}

static void long_message_gives_way(void) {
  bring_up(0, 9);
  heard_n = 0;
  units[0]->request(0, 64606UL, 255);
  units[0]->request(0, 64607UL, 255);
  run(20);
  announce(0x49, "200A0002FF5EFC00");
  put(VEHICLE, ID_PACKET(0x49), "0211121314151617");           /* the first packet is missing */
  run(3);
  announce(0x49, "200A0002FF5EFC00");
  announce(0x50, "200A0003FF5EFC00");                          /* 10 bytes in three packets: nothing to give way to */
  announce(0x50, "200A0002FF5FFC00");                          /* another message, also asked for */
  packets(0x49, "0141424344454647");
  CHECK(heard_n == 1 && heard_frame[0].source == 0x49 && heard_frame[0].pgn == 64606UL, "0x49 is followed: %d", heard_n);
  units[0]->request(0, 64606UL, 255);
  run(5);
  announce(0x49, "200A0002FF5EFC00");
  announce(0x50, "200A0002FF5EFC00");
  packets(0x49, "0141424344454647");
  CHECK(heard_n == 2 && heard_frame[1].source == 0x49, "its last one was of use: it does not give way any more");
  units[0]->request(0, 64606UL, 255);
  run(5);
  announce(0x49, "200A0002FF5EFC00");
  run(760);                                                    /* and nothing more comes */
  announce(0x49, "200A0002FF5EFC00");
  announce(0x50, "200A0002FF5EFC00");
  packets(0x49, "0141424344454647");
  CHECK(heard_n == 2, "it has failed: it gives way to 0x50");
  packets(0x50, "0151525354555657");
  CHECK(heard_n == 3 && heard_frame[2].source == 0x50 && heard_frame[2].data[0] == 0x51, "which is followed");
}

/* a unit that wants to send us, and nobody else, a long message */
static void session_with_us(void) {
  int from;
  bring_up(0, 9);
  from = can_bus_logged;
  heard_n = 0;
  put(VEHICLE, ID_LONG_TO(0x82, 0x27), "101E0005FFECFE00");
  run(100);
  CHECK(count(from, 0, ID_LONG_TO(0x27, 0x82)) == 1 && bytes_are(find(from, 0, ID_LONG_TO(0x27, 0x82)), "FF02FFFFFFECFE00"), "gets an abort, with the reason and the PGN");
  from = can_bus_logged;
  put(VEHICLE, ID_LONG_TO(0x83, 0x27), "101E0005FFECFE00");    /* with another unit */
  put(VEHICLE, ID_LONG(0x27), "101E0005FFECFE00");             /* with nobody */
  put(VEHICLE, ID_LONG_TO(0x82, 0x27), "FF01FFFFFFECFE00");    /* its own abort */
  run(5);
  put(VEHICLE, ID_PACKET_TO(0x82, 0x27), "0131323334353637");
  run(200);
  CHECK(count_all(from, 0) - count(from, 0, ID_MESSAGE(0x82)) <= 0, "nothing else gets one");
  CHECK(heard_n == 0, "and nothing of it reaches the application");
}

/* ---- alone on the bus ---------------------------------------------------------------------------------------------------------- */

/* nothing but the claim may be in the log from `from` on; returns the entries */
static int only_claims(int from, int sender, uint32_t id) {
  int i, n = 0;
  for (i = from; i < can_bus_logged; i++) {
    if (can_bus_log[i].sender != sender) continue;
    CHECK(can_bus_log[i].frame.id == id, "only the claim is offered, not %08lX", (unsigned long)can_bus_log[i].frame.id);
    n++;
  }
  return n;
}

static void alone_for_60_s(void) {
  int i, n, from;
  double shortest = 1e9, longest = 0.0;
  u[0].talks = true;
  power(0, 9);
  units[0]->request(0, 65260UL, 255);
  run(59900);
  CHECK(units[0]->sending() && units[0]->alone(), "still trying after 59.9 s");
  CHECK(units[0]->address_state(0) == J1939_CLAIMING, "nothing is claimed: nobody has seen it");
  n = only_claims(0, 0, ID_CLAIM(0x82));
  CHECK(n >= 52 && n <= 60, "offered for a second at a time, with a pause of up to 153 ms: %d times", n);
  for (i = 0; i + 1 < can_bus_logged; i++) {
    double on = end_ms(i) - at_ms(i), off = at_ms(i + 1) - end_ms(i);
    CHECK(on >= 998.0 && on <= 1003.0, "on the bus for a second: %.1f ms", on);
    CHECK(can_bus_log[i].tries > 1500U, "repeated back to back: %u times", (unsigned)can_bus_log[i].tries);
    if (off < shortest) shortest = off;
    if (off > longest) longest = off;
  }
  CHECK(shortest < 40.0 && longest > 110.0 && longest <= 156.0, "the pauses are random, 0 to 153 ms: %.1f to %.1f", shortest, longest);
  run(200);
  CHECK(!units[0]->sending() && !units[0]->alone(), "it has given up after 60 s");
  CHECK(units[0]->request_state(0, 65260UL) == J1939_REQUEST_NO_ANSWER, "and the request with it");
  CHECK(end_ms(can_bus_logged - 1) <= 60003.0, "nothing on the bus after that: %.1f", end_ms(can_bus_logged - 1));
  from = can_bus_logged;
  units[0]->connector(0, false, now());
  run(3600 * S);
  CHECK(can_bus_logged == from, "nothing starts it again by time, for an hour");
  units[0]->connector(0, true, now());
  run(30 * S);
  CHECK(only_claims(from, 0, ID_CLAIM(0x82)) > 0 && units[0]->sending(), "a plug-in starts it again");
  for (i = 0; i < 31; i++) { units[0]->connector(0, true, now()); run(S); }
  CHECK(!units[0]->sending(), "a connector that stays there does not");
  from = can_bus_logged;
  units[0]->connector(0, false, now());
  run(5 * S);
  CHECK(can_bus_logged == from, "nor one that leaves");
  units[0]->connector(0, true, now());
  run(5 * S);
  CHECK(can_bus_logged > from, "the next one does");
}

static void start_reasons(void) {
  int from;
  power(0, 9);
  units[0]->connector(0, true, now());
  run(61 * S);
  CHECK(!units[0]->sending(), "quiet");
  from = can_bus_logged;
  units[0]->start(now());                                     /* the user, or the station */
  run(50 * S);
  CHECK(units[0]->sending() && can_bus_logged > from, "a request to start is a reason");
  units[0]->start(now());
  run(59 * S);
  CHECK(units[0]->sending(), "and one while it is still trying gives it 60 s more");
  run(2 * S);
  CHECK(!units[0]->sending(), "but not more than that");
  from = can_bus_logged;
  wake(VEHICLE);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  heard_n = 0;
  run(2 * S);
  CHECK(units[0]->sending() && !units[0]->alone(), "a frame is a reason");
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "one claim answers it: %d", count(from, 0, ID_CLAIM(0x82)));
  CHECK(heard_n == 1, "and the frame itself is not lost");
  CHECK(units[0]->address_state(0) == J1939_CLAIMED, "the address is there");
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(100);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "the next frame brings no second claim");
}

/* a plug-in when the talk on the bus has nearly died down gives the vehicle the whole time again */
static void plug_in_while_sending(void) {
  int from;
  bring_up(0, 9);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(50 * S);
  from = can_bus_logged;
  units[0]->connector(0, true, now());
  run(50 * S);
  CHECK(units[0]->sending(), "still sending 100 s after the last frame, 50 s after the plug-in");
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 0, "no claim is needed for it");
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(S);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(S);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "the first frame after it brings one claim");
}

static void first_acknowledgment(void) {
  int first, message;
  u[0].talks = true;
  power(0, 9);
  run(5 * S);
  CHECK(units[0]->alone(), "alone");
  only_claims(0, 0, ID_CLAIM(0x82));
  wake(VEHICLE);
  run(2 * S);
  CHECK(!units[0]->alone(), "not alone");
  first = find(0, 0, ID_CLAIM(0x82));
  message = find(0, 0, ID_MESSAGE(0x82));
  CHECK(count(0, 0, ID_CLAIM(0x82)) == 1, "one claim got through");
  CHECK(at_ms(message) - end_ms(first) >= 250.0 && at_ms(message) - end_ms(first) < 254.0, "the 250 ms run from the acknowledgment: %.2f", at_ms(message) - end_ms(first));
  check_messages_are_fresh(0, 0, ID_MESSAGE(0x82));
  run(57 * S);
  CHECK(units[0]->sending(), "a vehicle that only acknowledges: 59 s");
  run(2 * S);
  CHECK(!units[0]->sending(), "it stops 60 s after the first acknowledgment");
}

static void first_frame_after_it(void) {
  int from, i;
  power(0, 9);
  run(2 * S);
  wake(VEHICLE);
  run(3 * S);
  from = can_bus_logged;
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(100);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1 && at_ms(from + 1) - end_ms(from) < 3.0, "the first frame from another unit: the claim again, at once");
  for (i = 0; i < 20; i++) { put(VEHICLE, ANY_MESSAGE | (uint32_t)i, "02"); run(100); }
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "exactly one more, also when other units follow: %d", count(from, 0, ID_CLAIM(0x82)));
  CHECK(units[0]->address_state(0) == J1939_CLAIMED, "without a new silence");
}

/* a main loop that comes round five times a millisecond, and one that needs 15 ms */
static void other_pass_rates(void) {
  int slow;
  for (slow = 0; slow < 2; slow++) {
    int claim_1, message;
    double wait;
    can_bus_reset();
    pass_ms = slow ? 15U : 1U;
    passes = slow ? 1U : 5U;
    u[0].last_talk = 0;
    bring_up(0, 9);
    claim_1 = find(0, 0, ID_CLAIM(0x82));
    message = find(0, 0, ID_MESSAGE(0x82));
    wait = at_ms(message) - end_ms(claim_1);
    CHECK(count(0, 0, ID_CLAIM(0x82)) == 1 && wait >= 250.0 && wait <= 281.0, "one claim, and the message after %.1f ms", wait);
    put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD00");
    put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
    run(400);
    CHECK(count(0, 0, ID_ACK(0x82)) + count(0, 0, ID_ACK(0x83)) <= 1, "one refusal at most");
    CHECK(units[0]->address(0) == 131 && units[0]->address_state(0) == J1939_CLAIMED, "the next address: %u", units[0]->address(0));
  }
}

/* the vehicle speaks before our claim has got through: the frame does not count as an acknowledgment */
static void frame_before_acknowledgment(void) {
  uint8_t d[8] = { 0 };
  int first;
  u[0].talks = true;
  power(0, 9);
  run(1010);                                                   /* in the pause after the first second */
  wake(VEHICLE);
  can_bus_destroy(40);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(20);
  CHECK(!units[0]->send(0, 6, PGN_MESSAGE, 0, d), "no message before the claim is through");
  run(2 * S);
  first = find(0, 0, ID_CLAIM(0x82));
  CHECK(at_ms(find(0, 0, ID_MESSAGE(0x82))) - end_ms(first) >= 250.0, "250 ms after it");
}

static void quiet(void) {
  int from, i, last;
  bring_up(0, 9);
  for (i = 0; i < 10; i++) { put(VEHICLE, ANY_MESSAGE | 0x10, "01"); run(10 * S); }
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(1);
  last = find(can_bus_logged - 3 < 0 ? 0 : can_bus_logged - 3, VEHICLE, ANY_MESSAGE | 0x10);
  run(59900);
  CHECK(units[0]->sending(), "60 s after the last frame, not after the first");
  can_bus_awake(VEHICLE, false);                               /* it sleeps, and our last messages find nobody */
  run(200);
  CHECK(!units[0]->sending(), "it stops");
  CHECK(end_ms(can_bus_logged - 1) - end_ms(last) <= 60003.0, "and takes back what waits: last frame at %.1f ms", end_ms(can_bus_logged - 1) - end_ms(last));
  from = can_bus_logged;
  u[0].ticks[0] = 0;
  run(600 * S);
  CHECK(can_bus_logged == from, "quiet for 10 minutes");
  CHECK(u[0].ticks[0] == 600U * S, "the receiving side still runs: %u passes", u[0].ticks[0]);
  can_bus_awake(VEHICLE, true);
  can_bus_force_off(0);
  run(2 * S);
  CHECK(can_bus_logged == from, "bus-off is no reason to start");
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(S);
  CHECK(at_ms(find(from, 0, ID_CLAIM(0x82))) - end_ms(from) < 3.0, "a frame starts it again, with the claim");
  CHECK(at_ms(find(from, 0, ID_MESSAGE(0x82))) - end_ms(find(from, 0, ID_CLAIM(0x82))) >= 250.0, "the messages follow after 250 ms");
  check_messages_are_fresh(from, 0, ID_MESSAGE(0x82));
}

/* an address that was changed is kept over a quiet time */
static void quiet_keeps_the_address(void) {
  int from;
  bring_up(0, 9);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(62 * S);
  CHECK(!units[0]->sending() && units[0]->address(0) == 131, "quiet, address 131");
  from = can_bus_logged;
  units[0]->start(now());
  run(S);
  CHECK(count(from, 0, ID_CLAIM(0x83)) == 1 && count(from, 0, ID_CLAIM(0x82)) == 0, "it claims 131 again, not the one it has lost");
}

/* ---- faults of the bus ------------------------------------------------------------------------------------------------------------ */

static void bus_off(void) {
  int from;
  uint8_t d[8] = { 0 };
  double off;
  bring_up(0, 9);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(20);
  from = can_bus_logged;
  off = (double)ms();
  can_bus_force_off(0);
  run(1);
  CHECK(!units[0]->send(0, 6, PGN_MESSAGE, 0, d), "nothing is handed over while the controller is off");
  run(600);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "the address is claimed again");
  CHECK(at_ms(find(from, 0, ID_CLAIM(0x82))) - off <= 160.0, "after a random wait of up to 153 ms");
  CHECK(at_ms(find(from, 0, ID_MESSAGE(0x82))) - end_ms(find(from, 0, ID_CLAIM(0x82))) >= 250.0, "and the messages follow 250 ms later");
  CHECK(find(from, 0, ID_MESSAGE(0x82)) > find(from, 0, ID_CLAIM(0x82)), "none before the claim");
}

/* a wiring fault: every frame is destroyed */
static void bus_broken(void) {
  hal_can_status_t st;
  int from;
  wake(VEHICLE);
  power(0, 9);
  can_bus_destroy(-1);
  run(20 * S);
  can_bus_status_get(0, &st);
  CHECK(st.bus_off >= 80U && st.bus_off <= 400U, "each bus-off is followed by a pause: %u times in 20 s", st.bus_off);
  run(41 * S);
  CHECK(!units[0]->sending(), "60 s without an answer: it stops");
  can_bus_destroy(0);
  from = can_bus_logged;
  run(60 * S);
  CHECK(can_bus_logged == from, "the repair alone does not start it");
  units[0]->start(now());
  run(500);
  CHECK(units[0]->address_state(0) == J1939_CLAIMED, "the user does");
}

static void bus_errors(void) {
  wake(VEHICLE);
  power(0, 9);
  can_bus_destroy(5);
  run(400);
  CHECK(units[0]->address_state(0) == J1939_CLAIMED, "five destroyed frames: the controller repeats by itself");
  CHECK(count(0, 0, ID_CLAIM(0x82)) == 1, "one claim got through");
}

static void full_buffers(void) {
  int from;
  wake(VEHICLE);
  can_bus_buffers(0, 0);
  u[0].talks = true;
  power(0, 9);
  run(3 * S);
  CHECK(can_bus_logged == 0 && units[0]->address_state(0) == J1939_CLAIMING, "no buffer: the claim is not counted as sent");
  can_bus_buffers(0, 1);
  run(400);
  CHECK(count(0, 0, ID_CLAIM(0x82)) == 1 && units[0]->address_state(0) == J1939_CLAIMED, "one buffer is enough");
  units[0]->request(0, 65260UL, 255);
  can_bus_buffers(0, 0);
  run(5 * S);
  CHECK(units[0]->request_state(0, 65260UL) == J1939_REQUEST_WAITING, "a request that cannot be handed over does not count as a try");
  from = can_bus_logged;
  can_bus_buffers(0, 3);
  run(6 * S);
  CHECK(count(from, 0, ID_REQUEST(255, 0x82)) == 3, "three tries afterwards: %d", count(from, 0, ID_REQUEST(255, 0x82)));
}

static void lost_and_repeated_frames(void) {
  int from;
  bring_up(0, 9);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(20);
  can_bus_repeat(0, 1);
  from = can_bus_logged;
  put(VEHICLE, ID_CLAIM(0x82), NAME_HIGH);
  run(100);
  CHECK(count(from, 0, ID_CLAIM(0x82)) >= 1 && count(from, 0, ID_CLAIM(0x82)) <= 2, "a claim that arrives twice: %d answers", count(from, 0, ID_CLAIM(0x82)));
  can_bus_lose(0, 1);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(300);
  CHECK(units[0]->address(0) == 130, "a claim that is lost changes nothing");
  can_bus_repeat(0, 1);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(300);
  CHECK(units[0]->address(0) == 131, "the next one does, and only once although it arrives twice: %u", units[0]->address(0));
  can_bus_delay(0, 120000);
  from = can_bus_logged;
  put(VEHICLE, ID_CLAIM(0x83), NAME_LOW);
  run(110);
  CHECK(units[0]->address(0) == 131, "a claim on its way");
  run(100);
  CHECK(units[0]->address(0) == 132 && count(from, 0, ID_CLAIM(0x84)) == 1, "it arrives 120 ms later");
}

static void counters_wrap(void) {
  can_bus_counters(0, 65535U, 65535U);
  bring_up(0, 9);
  CHECK(count(0, 0, ID_CLAIM(0x82)) == 1, "the count of sent frames goes from 65535 to 0");
  can_bus_force_off(0);
  run(500);
  CHECK(count(0, 0, ID_CLAIM(0x82)) == 2, "and so does the count of bus-offs");
}

/* ---- what reaches the application ------------------------------------------------------------------------------------------------ */

static void received_frames(void) {
  bring_up(0, 9);
  heard_n = 0;
  put(VEHICLE, 0x0C808249UL, "0102030405060708");              /* PGN 32768 to us */
  put(VEHICLE, 0x0C80FF49UL, "11");                            /* the same to all, one byte */
  put(VEHICLE, 0x0C808349UL, "0102030405060708");              /* to somebody else */
  run(5);
  put(VEHICLE, 0x18FEF149UL, "");                              /* PGN 65265, no byte at all */
  put(VEHICLE, 0x18ECFF49UL, "20120003FFECFE00");              /* a long message to all is announced: a later step */
  put(VEHICLE, 0x18EBFF49UL, "0131323334353637");
  run(5);
  CHECK(heard_n == 3, "three of them are for us: %d", heard_n);
  CHECK(heard_frame[0].pgn == 32768UL && heard_frame[0].source == 0x49 && heard_frame[0].dest == 0x82 && heard_frame[0].len == 8 && heard_frame[0].data[7] == 8, "to us");
  CHECK(heard_frame[1].pgn == 32768UL && heard_frame[1].dest == 255 && heard_frame[1].len == 1 && heard_frame[1].data[0] == 0x11, "to all");
  CHECK(heard_frame[2].pgn == 65265UL && heard_frame[2].dest == 255 && heard_frame[2].len == 0, "without a byte");
}

/* the unit with two inlets */
static void two_inlets(void) {
  int from, a, b;
  uint8_t d[8] = { 0 };
  power(2, 0xA5C3);
  run(3 * S);
  only_claims(0, 2, ID_CLAIM(0x82));                            /* alone: one frame on offer, not two */
  wake(VEHICLE);
  run(600);
  a = find(0, 2, ID_CLAIM(0x82));
  b = find(0, 2, ID_CLAIM(0x83));
  CHECK(bytes_are(a, "C3A5A0AA00560080") && bytes_are(b, "C3A5A0AA08560080"), "two NAMEs: the inlet is the function instance");
  CHECK(units[2]->address(0) == 130 && units[2]->address(1) == 131, "addresses 130 and 131");
  CHECK(units[2]->address_state(0) == J1939_CLAIMED && units[2]->address_state(1) == J1939_CLAIMED, "both claimed");
  CHECK(units[2]->send(1, 6, PGN_MESSAGE, 0, d), "a message from inlet B");
  heard_n = 0;
  from = can_bus_logged;
  put(VEHICLE, 0x0C808349UL, "0102030405060708");
  put(VEHICLE, 0x0C80FF49UL, "0102030405060708");
  put(VEHICLE, ID_REQUEST(0x83, 0x27), "E8FD00");
  run(20);
  CHECK(count(0, 2, ID_MESSAGE(0x83)) == 1, "sent from 131");
  CHECK(heard_n == 3 && heard_frame[0].ch == 1 && heard_frame[0].dest == 0x83, "a frame to 131 is for B alone");
  CHECK(heard_n == 3 && heard_frame[1].ch == 0 && heard_frame[2].ch == 1, "one to all is for both");
  CHECK(count(from, 2, ID_ACK(0x83)) == 1 && count(from, 2, ID_ACK(0x82)) == 0, "the inlet that was asked refuses");
  CHECK(count(from, 2, ID_CLAIM(0x82)) == 1 && count(from, 2, ID_CLAIM(0x83)) == 1, "the first frame brings one claim of each");
  from = can_bus_logged;
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(400);
  CHECK(units[2]->address(0) == 132 && units[2]->address(1) == 131, "A moves past B's address: %u and %u", units[2]->address(0), units[2]->address(1));
  CHECK(count(from, 2, ID_CLAIM(0x83)) == 0, "B is not disturbed");
  from = can_bus_logged;
  put(VEHICLE, ID_REQUEST(255, 0x27), "00EE00");
  run(50);
  CHECK(count(from, 2, ID_CLAIM(0x84)) == 1 && count(from, 2, ID_CLAIM(0x83)) == 1, "a request to all: both answer");
  run(61 * S);
  CHECK(!units[2]->sending(), "quiet");
  units[2]->connector(1, true, now());
  run(S);
  CHECK(units[2]->sending() && units[2]->address_state(0) == J1939_CLAIMED && units[2]->address_state(1) == J1939_CLAIMED, "a plug-in at B starts both");
  CHECK(u[2].ticks[0] == u[2].ticks[1] && u[2].ticks[1] == ms(), "each inlet gets its pass every time");
}

/* B's claim is taken back when A loses its address in the same moment, and must go out afterwards */
static void two_inlets_one_loses(void) {
  wake(VEHICLE);
  power(2, 1);
  put(VEHICLE, 0x00EEFF82UL, NAME_LOW);
  run(700);
  CHECK(units[2]->address(0) == 132 && units[2]->address(1) == 131, "addresses %u and %u", units[2]->address(0), units[2]->address(1));
  CHECK(units[2]->address_state(0) == J1939_CLAIMED && units[2]->address_state(1) == J1939_CLAIMED, "both claimed");
}

/* ---- the controllers ----------------------------------------------------------------------------------------------------------------- */

static uint16_t received(int node) {
  hal_can_status_t st;
  can_bus_status_get(node, &st);
  return st.rx;
}

/* every message this interface is to send or use, and those of the network, passes the four filters that the unit gives its controller; the model shows that they are there */
static void filters_let_the_messages_in(void) {
  static const uint32_t pgns[] = { 32768, 59392, 59904, 60160, 60416, 60928, 61584, 61585, 61586, 61587, 61589, 61590, 61600, 64196, 64197, 64213, 64214,
                                   64606, 64706, 65238, 65248, 65260, 65265, 65269, 65279 };
  static const uint32_t others[] = { 0, 256, 32512, 33024, 59136, 61440, 61443, 61567, 61696, 63232 };
  size_t i;
  bring_up(0, 9);
  u[0].talks = false;
  for (i = 0; i < sizeof pgns / sizeof pgns[0]; i++) {
    uint16_t before = received(0);
    uint32_t to_all = pgns[i] < 61440U ? 0xFF00UL : 0;         /* below format 240 the low byte is the destination */
    put(VEHICLE, 0x0C000049UL | (pgns[i] << 8) | to_all, "FFFFFFFFFFFFFFFF");
    put(VEHICLE, 0x18000049UL | (pgns[i] << 8) | to_all, "FFFFFFFFFFFFFFFF");
    run(5);
    CHECK((uint16_t)(received(0) - before) == 2U, "PGN %lu arrives, whatever its priority", (unsigned long)pgns[i]);
  }
  for (i = 0; i < sizeof others / sizeof others[0]; i++) {
    uint16_t before = received(0);
    put(VEHICLE, 0x18000049UL | (others[i] << 8), "FFFFFFFFFFFFFFFF");
    run(5);
    CHECK(received(0) == before, "PGN %lu is not one the filters ask for", (unsigned long)others[i]);
  }
}

/* frames with 11-bit identifiers, let through by the controller or handed over by the product */
static void short_frames_are_ignored(void) {
  hal_can_frame_t f;
  uint32_t id;
  int from;
  bring_up(0, 9);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(62 * S);
  CHECK(!units[0]->sending(), "quiet");
  can_bus_let_through(0, true);
  heard_n = 0;
  for (id = 0; id < 0x800U; id += 0x82U) { put_short(VEHICLE, id, "0102030405060708"); run(2); }
  put_short(VEHICLE, 0x7FF, "00EE00");
  run(100);
  CHECK(received(0) >= 17U && !units[0]->sending(), "they arrive, and do not start anything");
  f = frame(ID_CLAIM(0x82), false, NAME_LOW);                  /* the bits of a claim, were it a long identifier */
  units[0]->frame(&f, now());
  f = frame(ID_REQUEST(0x82, 0x27), false, "E8FD00");
  units[0]->frame(&f, now());
  f = frame(ANY_MESSAGE | 0x10, false, "01");
  units[0]->frame(&f, now());
  run(100);
  CHECK(!units[0]->sending() && heard_n == 0, "nor do these");
  units[0]->start(now());
  run(500);
  CHECK(units[0]->address(0) == 130, "the address is kept");
  from = can_bus_logged;
  put_short(VEHICLE, 0x123, "01");
  run(59 * S);
  put_short(VEHICLE, 0x123, "01");
  run(2 * S);
  CHECK(!units[0]->sending(), "nor do they count as a sign that the vehicle's J1939 units are awake");
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 0, "or bring another claim");
}

/* the exact check of a long identifier: a filter compares only its upper bits */
static void coarse_filters(void) {
  static const hal_can_filter_t exact[2] = { { 0x18FED682UL, 0x1FFFFFFFUL, true }, { 0x123, 0x7FF, false } };
  hal_can_frame_t f;
  int n = 0;
  wake(VEHICLE);
  CHECK(units[0]->can_open(0, 250000, exact, 2), "two filters");
  put(VEHICLE, 0x18FED682UL, "");
  put(VEHICLE, 0x18FED111UL, "");                              /* the same down to bit 15 */
  put(VEHICLE, 0x18FE5682UL, "");                              /* bit 15 differs */
  can_bus_run(3000);
  put_short(VEHICLE, 0x123, "");
  put_short(VEHICLE, 0x122, "");
  can_bus_run(3000);
  while (units[0]->can_receive(0, &f)) n++;
  CHECK(n == 3, "a neighbour of the long identifier comes too, one of the short does not: %d", n);
}

static void bad_controller_calls(void) {
  static const hal_can_filter_t five[5] = { { 0, 0, true } };
  hal_can_status_t st;
  hal_can_frame_t f = frame(0x123, false, "01");
  CHECK(!units[0]->can_open(0, 250000, five, 5), "five filters are refused");
  CHECK(units[0]->can_open(0, 250000, five, 4), "four are not");
  CHECK(units[0]->can_open(1, 500000, NULL, 0), "none is not either");
  CHECK(!units[0]->can_open(0, 125000, five, 1), "a bit rate that the board does not have");
  CHECK(!units[0]->can_open(2, 250000, five, 1) && !units[0]->can_open(255, 250000, five, 1), "there are two controllers, 0 and 1");
  CHECK(!units[0]->can_send(2, &f) && !units[0]->can_receive(2, &f), "nothing to send or receive on a third");
  units[0]->can_abort(2);
  units[0]->can_transceiver(2, true);
  memset(&st, 0xFF, sizeof st);
  units[0]->can_status(2, &st);
  CHECK(st.tx == 0U && st.rx == 0U && st.bus_off == 0U && !st.is_bus_off, "its status is all zero");
}

/* a product with 11-bit frames at 500 kbit/s on controller 1 beside J1939 on controller 0 */
static void product_on_controller_1(void) {
  hal_can_frame_t f;
  while (units[0]->can_receive(1, &f)) short_received += !f.extended && f.id == 0x321U;
}

static void two_controllers(void) {
  static const hal_can_filter_t own[1] = { { 0x320, 0x7F0, false } };
  hal_can_frame_t f = frame(0x111, false, "AA");
  hal_can_status_t st;
  int i, from;
  short_received = 0;
  vehicle = product_on_controller_1;
  CHECK(units[0]->can_open(1, 500000, own, 1), "controller 1");
  can_bus_open(ON_BUS_2(OTHER), 500000, any_frame, 2);
  bring_up(0, 9);
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(20);
  heard_n = 0;
  for (i = 0; i < 20; i++) {
    put_short(ON_BUS_2(OTHER), 0x321, "01");
    put(VEHICLE, ANY_MESSAGE | 0x10, "01");
    CHECK(units[0]->can_send(1, &f), "a frame on controller 1");
    run(10);
  }
  CHECK(short_received == 20 && heard_n == 20, "both receive: %d and %d", short_received, heard_n);
  can_bus_status_get(ON_BUS_2(0), &st);
  CHECK(st.tx == 20U, "and both send: %u", st.tx);

  /* a fault on the product's controller */
  from = can_bus_logged;
  can_bus_awake(ON_BUS_2(OTHER), false);                       /* nobody acknowledges there */
  for (i = 0; i < 3; i++) units[0]->can_send(1, &f);
  CHECK(!units[0]->can_send(1, &f), "its buffers are full");
  run(300);
  CHECK(count(from, 0, ID_MESSAGE(0x82)) == 3, "J1939 goes on beside full buffers: %d", count(from, 0, ID_MESSAGE(0x82)));
  can_bus_force_off(ON_BUS_2(0));
  run(500);
  CHECK(count(from, 0, ID_MESSAGE(0x82)) == 8 && count(from, 0, ID_CLAIM(0x82)) == 0, "a bus-off there is none here: %d", count(from, 0, ID_MESSAGE(0x82)));
  u[0].talks = false;
  can_bus_awake(VEHICLE, false);
  run(1);
  units[0]->send(0, 6, PGN_MESSAGE, 0, f.data);
  units[0]->can_abort(1);
  run(20);
  can_bus_awake(VEHICLE, true);
  run(20);
  CHECK(count(from, 0, ID_MESSAGE(0x82)) == 9, "an abort there takes nothing back here: %d", count(from, 0, ID_MESSAGE(0x82)));

  /* a fault on the J1939 controller */
  CHECK(units[0]->can_send(1, &f), "there is room on controller 1 again");
  can_bus_force_off(0);                                        /* j1939_net.c aborts, waits and claims again */
  run(500);
  CHECK(count(from, 0, ID_CLAIM(0x82)) == 1, "J1939 claims again");
  can_bus_awake(ON_BUS_2(OTHER), true);
  run(5);
  can_bus_status_get(ON_BUS_2(0), &st);
  CHECK(st.tx == 21U && st.bus_off == 1U, "the frame on controller 1 was still there, and its bus was never off: %u, %u", st.tx, st.bus_off);
}

/* the unit whose J1939 is on controller 1 */
static void j1939_on_controller_1(void) {
  int i;
  wake(VEHICLE);
  wake(ON_BUS_2(VEHICLE));
  power(4, 9);
  run(500);
  CHECK(units[4]->address_state(0) == J1939_CLAIMED && count(0, ON_BUS_2(4), ID_CLAIM(0x82)) == 1, "claimed on the second bus");
  heard_n = 0;
  put(ON_BUS_2(VEHICLE), ANY_MESSAGE | 0x10, "01");
  put(VEHICLE, ANY_MESSAGE | 0x10, "01");
  run(20);
  CHECK(heard_n == 1, "it hears the second bus only: %d", heard_n);
  for (i = 0; i < can_bus_logged; i++) CHECK(can_bus_log[i].sender != 4, "nothing on the first");
}

static void product_with_its_own_reader(void) {
  static const hal_can_filter_t own[4] = { { 0x00E80000UL, 0x00F80000UL, true }, { 0x00800000UL, 0x00FF0000UL, true }, { 0x00F00000UL, 0x00F00000UL, true },
                                           { 0x321, 0x7FF, false } };
  hal_can_frame_t f = frame(ANY_MESSAGE | 0x10, true, "01");
  int from;
  units[0]->frame(&f, now());
  CHECK(!units[0]->sending() && heard_n == 0, "a frame before the start does nothing");
  wake(VEHICLE);
  short_received = 0;
  passes_them_on = true;
  vehicle = product_reads;
  units[0]->can_open(0, 250000, own, 4);
  u[0].powered = units[0]->init(9, true, now());
  u[0].talks = true;
  run(400);
  CHECK(units[0]->address_state(0) == J1939_CLAIMED && count(0, 0, ID_CLAIM(0x82)) == 1, "the address is claimed");
  put_short(VEHICLE, 0x321, "01");
  run(20);
  CHECK(short_received == 1 && count(0, 0, ID_CLAIM(0x82)) == 1, "its own frame");
  from = can_bus_logged;
  heard_n = 0;
  put(VEHICLE, 0x18FEF149UL, "01");
  put(VEHICLE, ID_REQUEST(0x82, 0x27), "E8FD00");
  run(20);
  put(VEHICLE, ID_CLAIM(0x82), NAME_LOW);
  run(400);
  CHECK(heard_n == 1 && count(from, 0, ID_ACK(0x82)) == 1 && units[0]->address(0) == 131, "J1939 works as with its own reader");
  passes_them_on = false;
  put(VEHICLE, 0x18FEF149UL, "01");
  run(20);
  CHECK(units[0]->can_receive(0, &f) && f.id == 0x18FEF149UL && heard_n == 1, "and takes no frame from the controller itself");
}

static void no_can(void) {
  uint8_t d[8] = { 0 };
  can_bus_no_controller(0);
  CHECK(!power(0, 9), "the port has no CAN: the start says so");
  units[0]->connector(0, true, now());
  units[0]->start(now());
  units[0]->step(now());
  CHECK(!units[0]->sending() && !units[0]->send(0, 6, PGN_MESSAGE, 0, d) && !units[0]->request(0, PGN_MESSAGE, 255), "and nothing is sent");
  CHECK(units[0]->address(0) == 254 && units[0]->address(1) == 254, "no address");
}

static void no_such_inlet(void) {
  uint8_t d[8] = { 0 };
  bring_up(0, 9);
  run(62 * S);
  units[0]->connector(1, true, now());
  CHECK(!units[0]->sending(), "a plug-in at an inlet that is not built does nothing");
  units[0]->start(now());
  run(400);
  CHECK(!units[0]->send(1, 6, PGN_MESSAGE, 0, d) && !units[0]->request(1, PGN_MESSAGE, 255), "nor does it send");
  CHECK(units[0]->address_state(1) == J1939_NO_ADDRESS && units[0]->request_state(1, PGN_MESSAGE) == J1939_REQUEST_NONE, "nor has it a state");
}

/* ---- the list ---------------------------------------------------------------------------------------------------------------------------- */

const scenario_t scenarios[] = {
  { "claim", claim },
  { "claim_lost", claim_lost },
  { "claim_skips_taken", claim_skips_taken },
  { "claim_won", claim_won },
  { "claim_lost_with_frames_waiting", claim_lost_with_frames_waiting },
  { "claim_lost_with_a_frame_on_the_wire", claim_lost_with_a_frame_on_the_wire },
  { "claim_lost_late_in_a_pass", claim_lost_late_in_a_pass },
  { "silence_is_250_ms", silence_is_250_ms },
  { "claim_equal_names", claim_equal_names },
  { "message_from_our_address", message_from_our_address },
  { "same_instant_alone", same_instant_alone },
  { "same_instant_on_a_live_bus", same_instant_on_a_live_bus },
  { "all_addresses_taken", all_addresses_taken },
  { "no_address_waits", no_address_waits },
  { "request_for_the_claim", request_for_the_claim },
  { "refusal", refusal },
  { "no_refusal_in_the_silence", no_refusal_in_the_silence },
  { "refusal_too_late", refusal_too_late },
  { "own_request", own_request },
  { "long_message", long_message },
  { "long_message_wrong", long_message_wrong },
  { "long_message_from_the_unit_asked", long_message_from_the_unit_asked },
  { "long_message_gives_way", long_message_gives_way },
  { "session_with_us", session_with_us },
  { "alone_for_60_s", alone_for_60_s },
  { "start_reasons", start_reasons },
  { "plug_in_while_sending", plug_in_while_sending },
  { "first_acknowledgment", first_acknowledgment },
  { "first_frame_after_it", first_frame_after_it },
  { "other_pass_rates", other_pass_rates },
  { "frame_before_acknowledgment", frame_before_acknowledgment },
  { "quiet", quiet },
  { "quiet_keeps_the_address", quiet_keeps_the_address },
  { "bus_off", bus_off },
  { "bus_broken", bus_broken },
  { "bus_errors", bus_errors },
  { "full_buffers", full_buffers },
  { "lost_and_repeated_frames", lost_and_repeated_frames },
  { "counters_wrap", counters_wrap },
  { "received_frames", received_frames },
  { "two_inlets", two_inlets },
  { "two_inlets_one_loses", two_inlets_one_loses },
  { "filters_let_the_messages_in", filters_let_the_messages_in },
  { "short_frames_are_ignored", short_frames_are_ignored },
  { "coarse_filters", coarse_filters },
  { "bad_controller_calls", bad_controller_calls },
  { "two_controllers", two_controllers },
  { "j1939_on_controller_1", j1939_on_controller_1 },
  { "product_with_its_own_reader", product_with_its_own_reader },
  { "no_can", no_can },
  { "no_such_inlet", no_such_inlet },
};

const int scenario_n = (int)(sizeof scenarios / sizeof scenarios[0]);
