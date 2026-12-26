/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * world.h - what the scenario programs of tests/j1939/ share: the units, the vehicle's nodes, simulated time, the log of the bus, and main():
 *
 *   PROGRAM list                      the scenarios
 *   PROGRAM NAME [CLOCK]              run one; CLOCK is the units' millisecond counter at the start, so that a wrap can fall anywhere
 *
 * Nodes 0 to 4 are units (j1939_unit.h). Nodes 5 to 7 are the vehicle's: the scenario itself sends and receives there. Identifiers and bytes that
 * the units must send are typed in the scenarios by hand, not made with j1939_codec.c.
 */
#ifndef WORLD_H
#define WORLD_H

#include <stdio.h>
#include "can_bus.h"
#include "j1939_unit.h"

#define VEHICLE 5
#define OTHER 6
#define ON_BUS_2(node) ((node) + CAN_BUS_NODES)
#define NODE_OF_ANY (-1)

#define ID_CLAIM(sa)   (0x18EEFF00UL | (sa))         /* priority 6, PGN 60928, to all */
#define ID_CLAIM_NONE  0x18EEFFFEUL                  /* the same from address 254 */
#define ID_REQUEST(dest, sa) (0x18EA0000UL | ((uint32_t)(dest) << 8) | (sa))
#define ID_ACK(sa)     (0x18E8FF00UL | (sa))
#define ID_MESSAGE(sa) (0x18FED600UL | (sa))         /* PGN 65238, what the test's application sends */
#define PGN_MESSAGE    65238UL
#define PGN_UNKNOWN    65000UL                       /* any PGN that no unit here sends */

#define S 1000U

#define NAME_LOW  "0000000000000000"         /* wins against every unit */
#define NAME_HIGH "FFFFFFFFFFFFFFFF"         /* loses against every unit */
#define ANY_MESSAGE 0x18FEF100UL             /* a broadcast of the vehicle; the source address is added */

extern const j1939_unit_t *const units[UNITS];

typedef struct {
  bool powered;
  bool talks;                    /* the test's application offers PGN_MESSAGE every 100 ms, or as soon as it may */
  uint32_t last_talk;
  unsigned ticks[2];
  unsigned phase;                /* its passes come this many tenths of a millisecond after those of the others: 0 to 9 */
} unit_state_t;
extern unit_state_t u[UNITS];

/* what reached the units' applications */
typedef struct { int unit; uint8_t ch, source, dest, len, data[17]; uint32_t pgn; } heard_t;
extern heard_t heard_frame[256];
extern int heard_n;
typedef struct { int unit; uint8_t ch, requester; uint32_t pgn; } asked_t;
extern asked_t asked[64];
extern int asked_n;
extern bool we_send_it;          /* the application's answer to a request for PGN_MESSAGE */

extern uint32_t clock_start;
extern uint32_t pass_ms, passes; /* the main loops come round `passes` times every `pass_ms` ms */
extern int checks, failures;
extern void (*vehicle)(void);    /* what the vehicle's nodes do, once a millisecond */

#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { const char *name; void (*run)(void); } scenario_t;
extern const scenario_t scenarios[];
extern const int scenario_n;

/* time in ms since the start, and on the units' clock; run the world for n ms */
uint32_t ms(void);
uint32_t now(void);
void run(uint32_t n);

bool power(int i, uint32_t identity);
void bring_up(int i, uint32_t identity);                        /* it has its address and talks; the vehicle is awake but silent */

/* the vehicle's nodes: a frame from bytes in hexadecimal, sent with a 29-bit or an 11-bit identifier */
extern const hal_can_filter_t any_frame[2];                   /* filters that let everything in */
hal_can_frame_t frame(uint32_t id, bool extended, const char *hex);
bool put(int node, uint32_t id, const char *hex);
bool put_short(int node, uint32_t id, const char *hex);
void wake(int node);                                          /* on the bus: it acknowledges, and sends only what it is told to */

/* the log: the first entry from `from` on by sender and identifier, or -1; how many; every frame of a sender, acknowledged or not; the time of an entry's
   start and end in ms */
int find(int from, int sender, uint32_t id);
int count(int from, int sender, uint32_t id);
int count_all(int from, int sender);
double at_ms(int entry);
double end_ms(int entry);
bool bytes_are(int entry, const char *hex);
void check_messages_are_fresh(int from, int sender, uint32_t id);

#endif /* WORLD_H */
