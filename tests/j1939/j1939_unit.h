/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* j1939_unit.h - several copies of j1939/ in one process. tests/test_j1939_net.py compiles the sources once per unit, with every function renamed
   for that unit; a unit is reached through its table. Unit n is
   node n of the first bus with its controller 0, and of the second with its controller 1 (can_bus.h). */
#ifndef J1939_UNIT_H
#define J1939_UNIT_H

#include "j1939_net.h"
#include "lincp_vehicle.h"

typedef struct {
  int inlets;
  /* j1939_net_init and j1939_net_step in a unit built with UNIT_NET_ONLY, otherwise j1939_init and j1939_step */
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
  bool (*duplicate)(uint8_t ch);
  void (*frame)(const hal_can_frame_t *f, uint32_t now);
  /* its hal_can.h, for the part of a product that is not J1939 */
  bool (*can_open)(uint8_t can, uint32_t bit_rate, const hal_can_filter_t *filters, uint8_t count);
  bool (*can_send)(uint8_t can, const hal_can_frame_t *f);
  bool (*can_receive)(uint8_t can, hal_can_frame_t *f);
  void (*can_abort)(uint8_t can);
  void (*can_status)(uint8_t can, hal_can_status_t *out);
  void (*can_transceiver)(uint8_t can, bool on);
} j1939_unit_t;

/* 0 and 1 have one inlet, 2 has two. In the program for j1939_net.c, whose units are built with UNIT_NET_ONLY, 4 uses CAN controller 1. In the other one, 3
   is built with the placeholder j1939_rx_stub.c and J1939_VIN_FULL, and 4 with J1939_VIN_NONE, without the energy source, for a controller at 39. */
#define UNITS 5
extern const j1939_unit_t unit_0, unit_1, unit_2, unit_3, unit_4;

/* What the units call. UNIT_NET_ONLY: the hooks of j1939_net.c come here, a VIN as a frame with its PGN. Otherwise: received frames, and the functions of
   lincp_vehicle.h. */
void test_rx_frame(int unit, uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len);
void test_rx_tick(int unit, uint8_t ch, uint32_t now);
bool test_tx_requested(int unit, uint8_t ch, uint32_t pgn, uint8_t requester);
void test_status_get(int unit, uint8_t ch, lincp_ev_status_t *out);
bool test_vin_wanted(int unit, uint8_t ch);
bool test_vin_set(int unit, uint8_t ch, const char *vin);
void test_vin_unavailable(int unit, uint8_t ch);

#endif /* J1939_UNIT_H */
