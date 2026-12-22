/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/globals.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lincp_platform.h"
#include "globals.h"
#include "pilot.h"
#include "console.h"
#include "lincp_defs.h"
#include "evse_smarts.h"
#include "lin-cp.h"
#include "lock.h"
#include "ids_handler.h"
#include "j3072_handler.h"

int8_t console_rx_buffer[CONSOLE_RX_BUFFER_SIZE];
uint8_t console_rx_pointer = 0;
uint8_t console_rx_flag    = FALSE;

uint8_t debug_gate = FALSE;
bool timebase_flag = FALSE;

bool j1939_charge_desired[2] = {FALSE,FALSE};

/*********<Pilot**********/
PILOT_VOLTAGE Pilot_Voltage[2], Negative_Pilot_Voltage[2];
IEC_PROX_VOLTAGE IEC_Prox_Voltage[2];

volatile bool pilot_in_range[2], PWM_present[2], PWM_5duty[2];

uint8_t Majority_Duty_Cycle[2];

three_phase_currents_t ev_max_c[2];
bool is_single_phase = FALSE;
/*********Pilot>**********/

/*********<EVSE**********/
struct evse_state_t evse_state[2];
/*********EVSE>**********/

/*********<SCI**********/
/*********SCI>**********/

/*********<LIN**********/
uint8_t LINPermitVoltage[2];
three_phase_currents_t SeAvailAmps[2];
l_u8 SeStatusVer[2], SeStatusInit[2], SeStatusOp[2];  // start at 2 (3 = Not Available): globals_data_init()
l_u16 SeNomVoltsLN[2], SeNomVoltsLL[2];                // start at 0xFFFF (Not Available)
l_u8 SeFrequency[2], EvFrequencies[2];                 // start at 254 (2 is 60 Hz)
/*********LIN>**********/


/*********<SLASH1**********/
uint8_t ev_id_status[2];  // start at ID_INCOMPLETE
uint8_t se_id_status[2];
/*********SLASH1>**********/

/*********<SLASH2**********/
uint8_t ev_j3072_status[2];  // start at CERT_INCOMPLETE
uint8_t se_j3072_status[2];
/*********SLASH2>**********/

/* The start-up clears RAM and has no copy-down (ports/s12g96/src/s12g96_reset.c), so what the reference port gave these objects as
   initialisers is set here, once, by lincp_data_init(). */
void globals_data_init(void) {
  uint8_t ch;
  for (ch = 0; ch < 2; ch++) {
    SeStatusVer[ch]    = 2;
    SeStatusInit[ch]   = 2;
    SeStatusOp[ch]     = 2;
    SeNomVoltsLN[ch]   = 0xFFFF;
    SeNomVoltsLL[ch]   = 0xFFFF;
    SeFrequency[ch]    = 254;
    EvFrequencies[ch]  = 254;
    ev_id_status[ch]   = ID_INCOMPLETE;
    se_id_status[ch]   = ID_INCOMPLETE;
    ev_j3072_status[ch] = CERT_INCOMPLETE;
    se_j3072_status[ch] = CERT_INCOMPLETE;
  }
}
