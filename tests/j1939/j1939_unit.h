/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* j1939_unit.h - several copies of j1939/ in one process. tests/test_j1939_net.py compiles the sources once per unit, with every function renamed
   for that unit; a unit is reached through its table. Unit n is
   node n of the first bus with its controller 0, and of the second with its controller 1 (can_bus.h). */
#ifndef J1939_UNIT_H
#define J1939_UNIT_H

#include "j1939_net.h"

typedef struct {
  int inlets;
  bool (*init)(uint32_t identity, bool product_reads, uint32_t now);
  void (*step)(uint32_t now);
  void (*connector)(uint8_t ch, bool present, uint32_t now);
  void (*start)(uint32_t now);
  bool (*send)(uint8_t ch, uint8_t priority, uint32_t pgn, uint8_t dest, const uint8_t data[8]);
  bool (*request)(uint8_t ch, uint32_t pgn, uint8_t dest);
  j1939_request_state_t (*request_state)(uint8_t ch, uint32_t pgn);
  bool (*sending)(void);
  bool (*alone)(void);
  j1939_address_state_t (*address_state)(uint8_t ch);
  uint8_t (*address)(uint8_t ch);
  void (*frame)(const hal_can_frame_t *f, uint32_t now);
  /* its hal_can.h, for the part of a product that is not J1939 */
  bool (*can_open)(uint8_t can, uint32_t bit_rate, const hal_can_filter_t *filters, uint8_t count);
  bool (*can_send)(uint8_t can, const hal_can_frame_t *f);
  bool (*can_receive)(uint8_t can, hal_can_frame_t *f);
  void (*can_abort)(uint8_t can);
  void (*can_status)(uint8_t can, hal_can_status_t *out);
  void (*can_transceiver)(uint8_t can, bool on);
} j1939_unit_t;

/* 0 and 1 have one inlet, 2 has two, 3 has one and is built with the placeholders j1939_rx_stub.c and j1939_tx_stub.c, 4 has one and uses
   controller 1 */
#define UNITS 5
extern const j1939_unit_t unit_0, unit_1, unit_2, unit_3, unit_4;

/* what the hooks of the units call, but for unit 3 (test_j1939_net.c) */
void test_rx_frame(int unit, uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len);
void test_rx_tick(int unit, uint8_t ch, uint32_t now);
bool test_tx_requested(int unit, uint8_t ch, uint32_t pgn, uint8_t requester, uint32_t now);

#endif /* J1939_UNIT_H */
