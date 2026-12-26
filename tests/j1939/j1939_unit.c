/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* One unit's table and hooks; see j1939_unit.h. UNIT_TABLE names the table, HAL_CAN_HOST_NODE is the unit's number. */
#include "config.h"
#include "j1939.h"
#include "j1939_rx.h"
#include "j1939_tx.h"
#include "j1939_unit.h"
#include "j1939_vin.h"

const j1939_unit_t UNIT_TABLE = {
#ifdef CH_A_ONLY
  1,
#else
  2,
#endif
#ifdef UNIT_NET_ONLY
  j1939_net_init, j1939_net_step,
#else
  j1939_init, j1939_step,
#endif
  j1939_net_connector, j1939_net_start, j1939_net_send, j1939_net_request, j1939_net_request_state,
  j1939_net_sending, j1939_net_alone, j1939_net_address_state, j1939_net_address, j1939_net_duplicate, j1939_net_frame,
  hal_can_open, hal_can_send, hal_can_receive, hal_can_abort, hal_can_status_get, hal_can_transceiver_set
};

#ifdef UNIT_WITH_RX           /* j1939_rx.c itself: what it tells the layer is checked in test_j1939_rx.c */
void lincp_ev_vehicle_group_set(uint8_t ch, lincp_vehicle_group_t group, const void *values) { (void)ch; (void)group; (void)values; }
void lincp_ev_vehicle_group_clear(uint8_t ch, lincp_vehicle_group_t group) { (void)ch; (void)group; }
bool lincp_ev_present_current_set(uint8_t ch, const uint8_t amps[4]) { (void)ch; (void)amps; return true; }
#else
void j1939_rx_frame(uint8_t ch, uint32_t pgn, uint8_t source, uint8_t dest, const uint8_t *data, uint8_t len) {
  test_rx_frame(HAL_CAN_HOST_NODE, ch, pgn, source, dest, data, len);
}

void j1939_rx_tick(uint8_t ch, uint32_t now) { test_rx_tick(HAL_CAN_HOST_NODE, ch, now); }
#endif

#ifdef UNIT_NET_ONLY
bool j1939_tx_requested(uint8_t ch, uint32_t pgn, uint8_t requester) { return test_tx_requested(HAL_CAN_HOST_NODE, ch, pgn, requester); }
bool j1939_vin_received(uint8_t ch, const uint8_t *data, uint8_t len) {
  test_rx_frame(HAL_CAN_HOST_NODE, ch, J1939_PGN_VIN, 0, 255, data, len);
  return true;
}
#else
void lincp_ev_status_get(uint8_t ch, lincp_ev_status_t *out) { test_status_get(HAL_CAN_HOST_NODE, ch, out); }
bool lincp_ev_vin_wanted(uint8_t ch) { return test_vin_wanted(HAL_CAN_HOST_NODE, ch); }
bool lincp_ev_vin_set(uint8_t ch, const char *vin) { return test_vin_set(HAL_CAN_HOST_NODE, ch, vin); }
void lincp_ev_vin_unavailable(uint8_t ch) { test_vin_unavailable(HAL_CAN_HOST_NODE, ch); }
#endif
