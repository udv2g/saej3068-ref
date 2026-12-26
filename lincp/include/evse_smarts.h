/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/evse_smarts.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef __EVSE_SMARTS_H_
#define __EVSE_SMARTS_H_

#include "lincp_platform.h"

typedef struct {
  uint8_t pwm;
  uint8_t C1_L1;
  uint8_t C2_L2;
  uint8_t C3_L3;
  uint8_t C4_N;
} three_phase_currents_t;

struct evse_state_t {
  //three_phase_currents_t min_c;
  three_phase_currents_t max_c;
  three_phase_currents_t default_c;
  three_phase_currents_t set_c;

  uint8_t command_not_received_count;
  uint16_t nominal_voltage;

  uint8_t duty;
  uint8_t ch;
};

void evse_init_defaults(uint8_t ch, struct evse_state_t *evse_state);
uint32_t command_evse(struct evse_state_t *evse_state);
void evse_set_c(struct evse_state_t *evse_state, three_phase_currents_t current);
void evse_set_d(struct evse_state_t *evse_state, uint8_t current);
uint8_t se_offer_limit(uint8_t ch);                                       /* J3068 9.7.3.5: the safety limit of the offer now (the coding when it counts, a safety limit; 255: none) */
bool se_safety_is_0_p(uint8_t ch);                                        /* the product allows no current now, for example because the connector is too hot */
bool se_coding_is_0_p(uint8_t ch);                                        /* the 0 A plug coding (480 ohm, Table B1): a thermal cut-out has opened (B.1.2.2) */
uint8_t se_offer_limit_l2_l3(uint8_t ch);                                 /* the same for contacts 2 and 3 (63 A where contacts 1 and 4 get 70 A, 8.3.21.3) */
bool se_set_safety_limit(uint8_t ch, uint8_t amps);                       /* lincp_se_set_safety_limit() */
bool se_set_connector_coding(uint8_t ch, uint8_t coded_amps);             /* a new reading of the connector coding: lincp_se_set_connector_coding() */

void InitMonitoring(void);
void InitVoltagePhases(void);
uint32_t rcd_relay_monitor(void *);
void PrintRCDTransceiverStats(void);

#endif
