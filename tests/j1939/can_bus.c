/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See can_bus.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "can_bus.h"

#define ALL_NODES (CAN_BUSES * CAN_BUS_NODES)
#define ON_THE_WAY 256
#define LONG_COMPARED 0x1FFF8000UL   /* the bits of a long identifier that the filters look at */
#define SHORT_COMPARED 0x7FFUL
#define ERROR_FRAME_BITS 20U      /* error flag, delimiter and the gap after them */
#define TEC_STEP 8
#define TEC_PASSIVE 128
#define TEC_LIMIT 255

typedef struct { bool used, on_wire, given_up; uint32_t order; hal_can_frame_t f; } buffer_t;
typedef struct { uint64_t at_us; hal_can_frame_t f; } arriving_t;

typedef struct {
  bool open, awake, transceiver, absent;
  uint32_t bit_rate;
  buffer_t tx[CAN_BUS_TX_BUFFERS];
  int buffers;
  hal_can_frame_t ring[CAN_BUS_RING];
  int ring_n;
  arriving_t way[ON_THE_WAY];
  int way_n;
  hal_can_status_t st;
  int tec;
  uint64_t off_until;
  uint64_t sleep_at;              /* 0: not planned */
  uint32_t abort_after;
  int lose, repeat;
  uint32_t delay;
  hal_can_filter_t filters[HAL_CAN_FILTERS];
  int filter_n;
  bool everything;
} node_t;

can_bus_entry_t can_bus_log[CAN_BUS_LOG];
int can_bus_logged;

typedef struct {
  bool busy;
  uint64_t from_us, end_us;
  int buffer[CAN_BUS_NODES];      /* index of the frame each node is sending, or -1 */
  int last_entry;                 /* of this bus in the log, or -1 */
} wire_t;

static node_t nodes[ALL_NODES];
static wire_t wires[CAN_BUSES];
static uint64_t now_us;
static uint32_t next_order;
static int destroy;

static void fail(const char *what) {
  printf("can_bus: %s\n", what);
  exit(3);
}

static node_t *at(int node) {
  if (node < 0 || node >= ALL_NODES) fail("no such node");
  return &nodes[node];
}

static bool on_bus(const node_t *n) { return n->open && n->awake && n->transceiver && !n->st.is_bus_off; }

static uint64_t bits_us(uint32_t bits, uint32_t rate) { return ((uint64_t)bits * 1000000U + rate - 1U) / rate; }

void can_bus_reset(void) {
  int i;
  memset(nodes, 0, sizeof nodes);
  memset(wires, 0, sizeof wires);
  for (i = 0; i < CAN_BUSES; i++) wires[i].last_entry = -1;
  for (i = 0; i < ALL_NODES; i++) {
    nodes[i].awake = nodes[i].transceiver = true;
    nodes[i].buffers = CAN_BUS_TX_BUFFERS;
  }
  can_bus_logged = 0;
  now_us = 0;
  next_order = 0;
  destroy = 0;
}

uint64_t can_bus_now_us(void) { return now_us; }

void can_bus_log_clear(void) {
  int i;
  for (i = 0; i < CAN_BUSES; i++) wires[i].last_entry = -1;
  can_bus_logged = 0;
}

/* ---- the controller of a node ---------------------------------------------------------------------------------------- */

bool can_bus_open(int node, uint32_t bit_rate, const hal_can_filter_t *filters, uint8_t count) {
  node_t *n = at(node);
  if (n->absent || (bit_rate != 250000U && bit_rate != 500000U) || count > HAL_CAN_FILTERS) return false;
  if (count > 0U) memcpy(n->filters, filters, count * sizeof filters[0]);
  n->filter_n = count;
  n->open = true;
  n->bit_rate = bit_rate;
  return true;
}

bool can_bus_send(int node, const hal_can_frame_t *f) {
  node_t *n = at(node);
  int i;
  if (f->id > (f->extended ? 0x1FFFFFFFUL : 0x7FFUL) || f->dlc > 8U) fail("a frame that no controller can send");
  for (i = 0; n->open && i < n->buffers; i++) {
    if (n->tx[i].used) continue;
    memset(&n->tx[i], 0, sizeof n->tx[i]);
    n->tx[i].used = true;
    n->tx[i].order = next_order++;
    n->tx[i].f = *f;
    return true;
  }
  return false;
}

bool can_bus_receive(int node, hal_can_frame_t *f) {
  node_t *n = at(node);
  if (n->ring_n == 0) return false;
  *f = n->ring[0];
  n->ring_n--;
  memmove(&n->ring[0], &n->ring[1], (size_t)n->ring_n * sizeof n->ring[0]);
  return true;
}

void can_bus_abort(int node) {
  node_t *n = at(node);
  int i;
  if (n->abort_after != 0U) can_bus_run(n->abort_after);
  for (i = 0; i < CAN_BUS_TX_BUFFERS; i++) {
    if (!n->tx[i].used) continue;
    n->tx[i].given_up = true;
    if (n->tx[i].on_wire) continue;
    n->tx[i].used = false;
    n->st.last_tx_failed = true;
  }
}

void can_bus_status_get(int node, hal_can_status_t *out) { *out = at(node)->st; }
void can_bus_transceiver_set(int node, bool on) { at(node)->transceiver = on; }

/* ---- faults ------------------------------------------------------------------------------------------------------------ */

void can_bus_no_controller(int node) { at(node)->absent = true; }
void can_bus_awake(int node, bool awake) {
  at(node)->awake = awake;
  at(node)->sleep_at = 0;
}

void can_bus_sleep_in(int node, uint32_t us) { at(node)->sleep_at = now_us + us + 1U; }
void can_bus_lose(int node, int frames) { at(node)->lose = frames; }
void can_bus_repeat(int node, int frames) { at(node)->repeat = frames; }
void can_bus_delay(int node, uint32_t us) { at(node)->delay = us; }
void can_bus_buffers(int node, int free_buffers) { at(node)->buffers = free_buffers; }
void can_bus_let_through(int node, bool everything) { at(node)->everything = everything; }
void can_bus_abort_after(int node, uint32_t us) { at(node)->abort_after = us; }
void can_bus_destroy(int frames) { destroy = frames; }

static void go_off(node_t *n) {
  n->st.is_bus_off = true;
  n->st.bus_off++;
  n->off_until = now_us + bits_us(128U * 11U, n->bit_rate);
}

void can_bus_force_off(int node) {
  if (at(node)->open) go_off(at(node));
}

void can_bus_counters(int node, uint16_t tx, uint16_t bus_off) {
  at(node)->st.tx = tx;
  at(node)->st.bus_off = bus_off;
}

/* ---- the bus ----------------------------------------------------------------------------------------------------------- */

static bool same_frame(const hal_can_frame_t *a, const hal_can_frame_t *b) {
  return a->extended == b->extended && a->id == b->id && a->dlc == b->dlc && memcmp(a->data, b->data, a->dlc) == 0;
}

/* the order of arbitration: the first 11 bits decide, and of two that are equal there the short identifier wins */
static uint32_t rank(const hal_can_frame_t *f) { return f->extended ? ((f->id >> 18) << 19) | 0x40000UL | (f->id & 0x3FFFFUL) : f->id << 19; }

static bool lets_in(const node_t *n, const hal_can_frame_t *f) {
  int i;
  for (i = 0; i < n->filter_n; i++) {
    uint32_t compared = n->filters[i].mask & (f->extended ? LONG_COMPARED : SHORT_COMPARED);
    if (n->filters[i].extended == f->extended && ((f->id ^ n->filters[i].id) & compared) == 0U) return true;
  }
  return n->everything;
}

static int first_to_send(const node_t *n) {
  int i, best = -1;
  for (i = 0; i < CAN_BUS_TX_BUFFERS; i++) {
    if (!n->tx[i].used) continue;
    if (best < 0 || rank(&n->tx[i].f) < rank(&n->tx[best].f) || (rank(&n->tx[i].f) == rank(&n->tx[best].f) && n->tx[i].order < n->tx[best].order)) best = i;
  }
  return best;
}

static void log_try(wire_t *w, int sender, unsigned senders, const hal_can_frame_t *f, bool acked) {
  can_bus_entry_t *e = w->last_entry >= 0 ? &can_bus_log[w->last_entry] : NULL;
  if (!(e && !e->acked && e->sender == sender && e->senders == senders && same_frame(&e->frame, f) && w->from_us - e->to_us < 100U)) {   /* not a repetition */
    if (can_bus_logged == CAN_BUS_LOG) fail("the log is full");
    w->last_entry = can_bus_logged++;
    e = &can_bus_log[w->last_entry];
    memset(e, 0, sizeof *e);
    e->from_us = w->from_us;
    e->sender = sender;
    e->senders = senders;
    e->frame = *f;
  }
  e->tries++;
  e->to_us = now_us;
  e->acked = acked;
}

/* `n` are the nodes of this wire here and below */
static void begin_frame(wire_t *w, node_t *n) {
  int i, winner = -1;
  uint32_t bits;
  for (i = 0; i < CAN_BUS_NODES; i++) {
    w->buffer[i] = on_bus(&n[i]) ? first_to_send(&n[i]) : -1;
    if (w->buffer[i] >= 0 && (winner < 0 || rank(&n[i].tx[w->buffer[i]].f) < rank(&n[winner].tx[w->buffer[winner]].f))) winner = i;
  }
  if (winner < 0) return;
  for (i = 0; i < CAN_BUS_NODES; i++) {
    if (w->buffer[i] < 0) continue;
    if (rank(&n[i].tx[w->buffer[i]].f) != rank(&n[winner].tx[w->buffer[winner]].f)) w->buffer[i] = -1;
    else n[i].tx[w->buffer[i]].on_wire = true;
  }
  bits = (n[winner].tx[w->buffer[winner]].f.extended ? 67U : 47U) + 8U * n[winner].tx[w->buffer[winner]].f.dlc;
  w->busy = true;
  w->from_us = now_us;
  w->end_us = now_us + bits_us(bits, n[winner].bit_rate);
}

static void deliver(node_t *n, const hal_can_frame_t *f) {
  int copies = 1;
  if (!lets_in(n, f)) return;
  if (n->lose > 0) { n->lose--; return; }
  if (n->repeat > 0) { n->repeat--; copies = 2; }
  while (copies-- > 0) {
    if (n->way_n == ON_THE_WAY) fail("too many delayed frames");
    n->way[n->way_n].at_us = now_us + n->delay;
    n->way[n->way_n++].f = *f;
  }
}

static void end_frame(wire_t *w, node_t *n) {
  int i, first = -1;
  unsigned senders = 0;
  bool collision = false, acked = false;
  hal_can_frame_t f;
  w->busy = false;
  for (i = 0; i < CAN_BUS_NODES; i++) {
    if (w->buffer[i] < 0) continue;
    senders |= 1U << i;
    if (first < 0) first = i;
    else if (!same_frame(&n[first].tx[w->buffer[first]].f, &n[i].tx[w->buffer[i]].f)) collision = true;
  }
  f = n[first].tx[w->buffer[first]].f;
  if (n[first].st.is_bus_off) collision = true;                /* forced off in the middle of its frame */
  if (w == &wires[0] && destroy != 0) {
    collision = true;
    if (destroy > 0) destroy--;
  }
  for (i = 0; i < CAN_BUS_NODES && !collision; i++) {
    if (i == first || !on_bus(&n[i]) || n[i].bit_rate != n[first].bit_rate) continue;
    acked = true;
    if (w->buffer[i] < 0) deliver(&n[i], &f);
  }
  log_try(w, (int)(&n[first] - nodes), senders, &f, acked);
  for (i = 0; i < CAN_BUS_NODES; i++) {
    buffer_t *b;
    if (w->buffer[i] < 0) continue;
    b = &n[i].tx[w->buffer[i]];
    b->on_wire = false;
    if (acked) {
      b->used = false;
      n[i].st.tx++;
      n[i].st.last_tx_failed = false;
      if (n[i].tec > 0) n[i].tec--;
    } else {
      if (collision || n[i].tec < TEC_PASSIVE) n[i].tec += TEC_STEP;
      if (b->given_up) { b->used = false; n[i].st.last_tx_failed = true; }
      if (n[i].tec > TEC_LIMIT) go_off(&n[i]);
    }
  }
  if (collision) w->end_us = now_us + bits_us(ERROR_FRAME_BITS, n[first].bit_rate);
}

static void arrivals(void) {
  int i, k, kept;
  for (i = 0; i < ALL_NODES; i++) {
    node_t *n = &nodes[i];
    if (n->sleep_at != 0U && now_us >= n->sleep_at) can_bus_awake(i, false);
    for (k = kept = 0; k < n->way_n; k++) {
      if (n->way[k].at_us > now_us) { n->way[kept++] = n->way[k]; continue; }
      if (n->ring_n == CAN_BUS_RING) { n->st.ring_full++; continue; }
      n->ring[n->ring_n++] = n->way[k].f;
      n->st.rx++;
    }
    n->way_n = kept;
    if (n->st.is_bus_off && now_us >= n->off_until) { n->st.is_bus_off = false; n->tec = 0; }
  }
}

/* the next moment at which something happens, or `stop` */
static uint64_t next_event(uint64_t stop) {
  uint64_t next = stop;
  int i, k;
  for (i = 0; i < CAN_BUSES; i++) if (wires[i].end_us > now_us && wires[i].end_us < next) next = wires[i].end_us;   /* the end of a frame, or of an error */
  for (i = 0; i < ALL_NODES; i++) {
    if (nodes[i].st.is_bus_off && nodes[i].off_until < next) next = nodes[i].off_until;
    if (nodes[i].sleep_at != 0U && nodes[i].sleep_at < next) next = nodes[i].sleep_at;
    for (k = 0; k < nodes[i].way_n; k++) if (nodes[i].way[k].at_us < next) next = nodes[i].way[k].at_us;
  }
  return next;
}

void can_bus_run(uint32_t us) {
  uint64_t stop = now_us + us;
  int i;
  while (now_us < stop) {
    for (i = 0; i < CAN_BUSES; i++) if (!wires[i].busy && now_us >= wires[i].end_us) begin_frame(&wires[i], &nodes[i * CAN_BUS_NODES]);
    now_us = next_event(stop);
    for (i = 0; i < CAN_BUSES; i++) if (wires[i].busy && now_us >= wires[i].end_us) end_frame(&wires[i], &nodes[i * CAN_BUS_NODES]);
    arrivals();
  }
}
