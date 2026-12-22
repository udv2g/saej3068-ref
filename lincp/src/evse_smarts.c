/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/evse_smarts.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "evse_smarts.h"
#include "pilot.h"
#include "globals.h"
#include "lincp_defs.h"
#include "string_utils.h"
#include "config.h"
#include "lin-cp.h"
#include "lincp.h"

/* The current coding of each channel's connector (J3068 Table 10, 5.5.2.9), or for a socket-outlet SE the coding of the plug of the cable assembly
   in it (Table B1): SE_CONNECTOR_CODING_A at start-up, then what the SE measures, if it does (lincp_se_set_connector_coding()). 0: no coding resistor;
   LINCP_CODING_0_A: the 0 A plug coding. Every use reads it afresh, so the offer and the PWM duty follow a coding that changes during the session. */
static uint8_t se_coding[2];

/* A limit of the cable assembly or the connector on every contact for a reason other than its coding, for example when it runs hot
   (lincp_se_set_safety_limit()); 255: none. Like the coding it is never exceeded, and since it is the cable that limits, not the SE reducing its
   offer, it is never raised to EvMinCurrentX (offer_amps() in lin-cp.c, project decision, 2026-12-02). */
static uint8_t se_safety[2];

/* the most the coding allows when it may not be exceeded: 63 A means 70 A when Init says the session runs on two wires (lin_cp_two_wire(): the SE
   provides contact 1 only, or the EV draws single-phase only; in PWM-CP, an SE built single-phase); 0 (no coding resistor) does not limit; the 0 A
   plug coding (LINCP_CODING_0_A) allows 0 A; the 48 A plug coding allows 48 A on any number of wires */
static uint8_t se_coding_limit(uint8_t ch) {
  if (se_coding[ch] == 0U) return 255U;
  if (se_coding[ch] == LINCP_CODING_0_A) return 0U;
  return coding_limit_amps(se_coding[ch], lin_cp_two_wire(ch));
}

/* J3068 9.7.3.5: the safety limit of the SE's offer on a contact (SeAvailableCurrentX) now, the most it may offer whatever else asks; 255 = none.
   The coding counts unless the SE is case C (it has a connector, not a socket-outlet), the coding is the 32 A or the 63 A (70 A) one ("or higher if
   permitted by LIN signals"), and the connection types rule out a dumb coupler adapter (the EV's inlet is of the same coupler as the SE's connector);
   a type mismatch, or an EV that sends no connection type, puts every contact back at the coding. A safety limit (se_safety) always counts. */
static bool se_coding_counts(uint8_t ch) {
  return !(coding_may_be_exceeded(se_coding[ch]) && (SE_CONNTP != CONNTP_SE_OUTLET) && connection_types_rule_out_adapters(SE_CONNTP, lin_cp_ev_connection_type(ch)));
}

uint8_t se_offer_limit(uint8_t ch) {
  uint8_t lim = se_coding_counts(ch) ? se_coding_limit(ch) : 255U;
  if (se_safety[ch] < lim) lim = se_safety[ch];
  return lim;
}

/* the same for contacts 2 and 3: where the coding counts and a 63 A coding gives 70 A on two wires, the 70 A is for contacts 1 and 4 only, and contacts
   2 and 3 stay at 63 A (8.3.21.3; the SE writes them 0 while it offers more than 63 A on L1 or N, see RunOp in lin-cp.c). Otherwise se_offer_limit(). */
uint8_t se_offer_limit_l2_l3(uint8_t ch) {
  uint8_t lim = se_offer_limit(ch);
  if (se_coding_counts(ch) && (se_coding_limit(ch) == 70U) && (lim > 63U)) lim = 63U;
  return lim;
}

/* the PWM duty for set_c.pwm: never above the connector's coding (6.2.3.1: in PWM-CP there are no LIN signals to permit more) nor above the 80 A a PWM
   duty can signal. set_c.pwm keeps what was asked, so the duty goes back up when the coding does. */
static void evse_update_duty(struct evse_state_t *evse_state) {
  uint8_t amps = evse_state->set_c.pwm;
  if (amps > se_coding_limit(evse_state->ch)) amps = se_coding_limit(evse_state->ch);
  if (amps > se_safety[evse_state->ch]) amps = se_safety[evse_state->ch];
  if (amps > PWM_MAX_AMPS) amps = PWM_MAX_AMPS;
  evse_state->duty = amps2duty(amps);
}

/* a new reading of the SE's connector coding (Table 10: 13, 20, 32 or 63 A) or, for a socket-outlet SE, of the plug of the cable assembly in it (Table
   B1 adds 48 A and LINCP_CODING_0_A); other values are refused (FALSE) and the last good one stays. 48 A and 0 A are never exceeded: Table 10's "or
   higher if permitted by LIN signals" is for the 32 A and 63 A (70 A) codings only (coding_may_be_exceeded()). */
bool se_set_connector_coding(uint8_t ch, uint8_t coded_amps) {
  if ((ch > 1U) || !((coded_amps == 13U) || (coded_amps == 20U) || (coded_amps == 32U) || (coded_amps == 48U) || (coded_amps == 63U) ||
                     (coded_amps == LINCP_CODING_0_A))) return FALSE;
  se_coding[ch] = coded_amps;
  evse_update_duty(&evse_state[ch]);   /* the LIN currents follow at their next write (se_offer_limit) */
  return TRUE;
}

/* a new safety limit (A, every contact; 255 removes it): lincp_se_set_safety_limit() */
bool se_set_safety_limit(uint8_t ch, uint8_t amps) {
  if (ch > 1U) return FALSE;
  se_safety[ch] = amps;
  evse_update_duty(&evse_state[ch]);
  return TRUE;
}

void evse_set_c(struct evse_state_t *evse_state, three_phase_currents_t current) {
  // clang-format off
  //if (current.pwm   < evse_state->min_c.pwm)    current.pwm   = evse_state->min_c.pwm;
  //if (current.C1_L1 < evse_state->min_c.C1_L1)  current.C1_L1 = evse_state->min_c.C1_L1;
  //if (current.C2_L2 < evse_state->min_c.C2_L2)  current.C2_L2 = evse_state->min_c.C2_L2;
  //if (current.C3_L3 < evse_state->min_c.C3_L3)  current.C3_L3 = evse_state->min_c.C3_L3;
  //if (current.C4_N  < evse_state->min_c.C4_N)   current.C4_N  = evse_state->min_c.C4_N;

  if (current.pwm   > evse_state->max_c.pwm)    current.pwm   = evse_state->max_c.pwm;
  if (current.C1_L1 > evse_state->max_c.C1_L1)  current.C1_L1 = evse_state->max_c.C1_L1;
  if (current.C2_L2 > evse_state->max_c.C2_L2)  current.C2_L2 = evse_state->max_c.C2_L2;
  if (current.C3_L3 > evse_state->max_c.C3_L3)  current.C3_L3 = evse_state->max_c.C3_L3;
  if (current.C4_N  > evse_state->max_c.C4_N)   current.C4_N  = evse_state->max_c.C4_N;
  // clang-format on

  /* the PWM duty never goes above the connector's coding nor 80 A (evse_update_duty); the LIN currents get the 9.7.3.5 cap each time they are
     written (se_offer_limit, offer_amps), because whether they may exceed the coding depends on the EV of the session */
  evse_state->set_c = current;
  evse_update_duty(evse_state);
  //(void)SendStatusMessage();

  //SetPilotADutyCycle(evse_state->duty);
  evse_state->command_not_received_count = 0;
}

void evse_set_d(struct evse_state_t *evse_state, uint8_t current) {
  //FIXME needs more limit checks like evse_set_c

  evse_state->command_not_received_count = 0;
}

uint32_t command_evse(struct evse_state_t *evse_state) {
  ++evse_state->command_not_received_count;
  /* If the maximum charge rate is set to a value that is
   * *NOT* equal to the default rate AND
   * and we have not received a commend from higher up for
   * the designated wait period, revert to the default rate
   */
  if (evse_state->command_not_received_count > EVSE_DECREASE_SET_C_WAIT_PERIOD) {
    evse_set_c(evse_state, evse_state->default_c);;

    PrintConsoleString("resetting to DEF_C",0);
  }

  return EVSE_MAIN_LOOP;
}

void evse_init_defaults(uint8_t ch, struct evse_state_t *evse_state) {
  //evse_state->min_c.pwm   = EVSE_MIN_C;
  //evse_state->min_c.C1_L1 = EVSE_MIN_C;
  //evse_state->min_c.C2_L2 = EVSE_MIN_C;
  //evse_state->min_c.C3_L3 = EVSE_MIN_C;
  //evse_state->min_c.C4_N  = EVSE_MIN_C;

  evse_state->max_c.pwm   = SE_MAX_CURRENT_N;    //if L and N dfffer, N should always be smaller
  evse_state->max_c.C1_L1 = SE_MAX_CURRENT_L;
  evse_state->max_c.C2_L2 = SE_MAX_CURRENT_L;
  evse_state->max_c.C3_L3 = SE_MAX_CURRENT_L;
  evse_state->max_c.C4_N  = SE_MAX_CURRENT_N;

  evse_state->default_c.pwm   = SE_MAX_CURRENT_N;
  evse_state->default_c.C1_L1 = SE_MAX_CURRENT_L;
  evse_state->default_c.C2_L2 = SE_MAX_CURRENT_L;
  evse_state->default_c.C3_L3 = SE_MAX_CURRENT_L;
  evse_state->default_c.C4_N  = SE_MAX_CURRENT_N;

  evse_state->set_c                      = evse_state->default_c; //copy entire structure
  evse_state->command_not_received_count = 0;

  evse_state->ch   = ch;
  se_coding[ch]    = SE_CONNECTOR_CODING_A;
  se_safety[ch]    = 255U;
  evse_update_duty(evse_state);   /* PWM-CP: never above the coding nor 80 A */
}

void EVSE_Init(struct evse_state_t *evse_state) {
  evse_init_current(evse_state);
}

void evse_init_current(struct evse_state_t *evse_state) {
  evse_state->set_c                      = evse_state->default_c;
  evse_state->command_not_received_count = 0;

  evse_update_duty(evse_state);   /* PWM-CP: never above the coding nor 80 A */
}
