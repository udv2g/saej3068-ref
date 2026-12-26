/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/lin-cp.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lin-cp.h"
#ifdef EV_CONFIG
#include "vehicle_data.h"
#endif
#include "globals.h"
#include "info_codes.h"
#include "info_code_handler.h"
#include "scheduler.h"
#include "protocol_version_handler.h"
#include "ids_handler.h"
#include "j3072_handler.h"
#include "lin_sleep.h"


// clang-format off
enum FrameFlag {NotReceived = 0, Compatible, Incompatible, Received = 1, Restart = 2, NotArrived = 3};
#ifdef SE_CONFIG
static enum FrameFlag EvMinVoltsFrame[2], EvCurrentsFrame[2], EvMaxVoltsFrame[2], EvStatusFrame[2];
static bool lin_Restart[2] = {FALSE, FALSE}, ver_Restart[2] = {FALSE, FALSE}, mcu_Restart[2] = {FALSE, FALSE}, pwr_Restart[2] = {FALSE, FALSE}, int_Restart[2] = {FALSE, FALSE};
static bool mcu_reset_pending[2];   /* the MCU was reset (not power-on) and CP level 12 has not been measured since: J3068 10.6.1, Table 16 0x15 */
static uint8_t EvConnType[2];          /* SE: EvConnectionType read in Init (J3068 8.3.2); Not Available until then */
static uint32_t zeros_out_since[2];      /* SE: the first SeStatus frame that carried them; 0: they are not out */
static bool overcurrent[2];             /* SE: the EV has drawn current in a pause at 0 A; until the setting changes or the connector is out */
static bool rampdown_zero_written[2];   /* SE: every SeAvailableCurrentX = 0 has been written for the ramp-down of an ordinary stop (J3068 9.7.5.1) */
#else
bool SeNomVoltagesRcvd[2] = {FALSE, FALSE}, SeMaxCurrentsRcvd[2] = {FALSE, FALSE};
#endif
enum {PWM, AnnexD, J3068, Error8bit = 254, NotAvail_8bit = 255};
enum {Incomplete = 0, Complete = 1, Error2bit = 2, NotAvail_2bit = 3};
enum {Deny_V, Permit_V};
#define NotAvail_16bit 0xFFFF
#define MaxValidVoltage 10000  // 1000V
#define MaxValidCurrent 250    // 250A
// clang-format on

// The start values below are set by lin_cp_data_init() (the S12G96 start-up has no copy-down).
static l_u8 SeCommVer[2];   // starts at 254 = error, but should never be seen except for weird crash?
static l_u8 EvCommVer[2];   // 254
static l_u8 EvStatusVer[2], EvStatusInit[2], EvStatusOp[2]; // Error2bit
static l_u16 EvMaxVoltsLL[2] = {0, 0}, EvMaxVoltsLN[2] = {0, 0}; // Don't use default NotAvailable (0xFFFF) here as it looks like a high voltage to an inequality evaulation :(
static l_u16 EvMinVoltsLL[2], EvMinVoltsLN[2];                    // NotAvail_16bit
static l_u8 EvMaxAmpsL1[2], EvMaxAmpsL2[2], EvMaxAmpsL3[2], EvMaxAmpsN[2], EvMinAmpsL1[2], EvMinAmpsL2[2], EvMinAmpsL3[2];

#ifdef SE_CONFIG
/* SE: the offer on one contact (SeAvailableCurrentX), J3068 9.6.2.5 and 9.7.3.5 as this project decided on 2026-12-02.
   - `req` is what the SE's management asks: the energy management, the console or the default setting (evse_state[].set_c).
   - `hard` is the safety limit (se_offer_limit()): the limit of the cable assembly or the connector, that is its coding when it counts and any
     other limit of it, such as when it runs hot (lincp_se_set_safety_limit()).
   - A management request between 0 and EvMinCurrentX becomes EvMinCurrentX (9.6.2.5): lowering the supply for energy management is the SE's
     choice, and it keeps to the EV's minimum.
   - The safety limit always wins. When it is below EvMinCurrentX the SE offers it all the same: EvMinCurrentX tells the SE that the EV may not
     work below it, not that charging must be denied. The exception is an EV that reports it needs EvMinCurrentX for a fixed load (Table 15, info
     code 0x25): then the SE stops as in 9.7.5.1 (se_fixed_load_check()). This keeps to 9.6.2.5, which forbids the SE to reduce its offer below
     EvMinCurrentX: here the SE does not reduce it, the cable or the connector limits it (project decision, 2026-12-02).
   - EvMinCurrentX = Not Available, or a reserved value, raises nothing; every limit applies all the same.
   The result is a number (8.3.21.1): Not Available goes out only for a contact the SE does not supply (8.3.21.2). */
static uint8_t offer_amps(uint8_t req, uint8_t ev_min, uint8_t hard) {
  uint8_t v = req;
  if ((ev_min <= MaxValidCurrent) && (v > 0U) && (v < ev_min)) v = ev_min;   /* management: never between 0 and the EV's minimum */
  if (v > hard) v = hard;                                                    /* safety: never above the limit */
  return (v > MaxValidCurrent) ? MaxValidCurrent : v;
}

static bool below_ev_min(uint8_t hard, uint8_t ev_min) {
  return (ev_min <= MaxValidCurrent) && (ev_min > hard);
}

/* writes SeAvailableCurrentX from the management's setting; SeAvailableCurrentX = 0 for a stop is written where the stop is handled */
static void write_offer(uint8_t ch) {
  three_phase_currents_t c = evse_state[ch].set_c;    /* the management's request, never above the rating (evse_set_c) */
  uint8_t lim = se_offer_limit(ch);                   /* 9.7.3.5: the coding when it counts, and any safety limit */
  uint8_t lim23 = se_offer_limit_l2_l3(ch);           /* 8.3.21.3: 63 A where a 63 A coding gives contacts 1 and 4 70 A on two wires */
  uint8_t l1v = offer_amps(c.C1_L1, EvMinAmpsL1[ch], lim), nv = offer_amps(c.C4_N, EvMinAmpsL1[ch], lim);
  bool l23_off = (lim23 < lim) && ((l1v > lim23) || (nv > lim23));   /* 8.3.21.3: L1 and N above 63 A only with L2 and L3 at 0 */
  LW(ch, l_u8, SeAvailableCurrentL1, l1v);  //R#:9.6.2.5, any value between 0 and MinAmps must be MinAmps
  LW(ch, l_u8, SeAvailableCurrentL2, SP((l23_off ? 0U : offer_amps(c.C2_L2, EvMinAmpsL2[ch], lim23)), NotAvail_8bit));
  LW(ch, l_u8, SeAvailableCurrentL3, SP((l23_off ? 0U : offer_amps(c.C3_L3, EvMinAmpsL3[ch], lim23)), NotAvail_8bit));
  LW(ch, l_u8, SeAvailableCurrentN, nv);     //Not having EvMinAmpsN is kind of a problem, this is the only solution for 1p and seems reasonable for 3p
}

/* 9.7.5.1 for a fixed load: while the EV reports info code 0x25 and the safety limit is below EvMinCurrentX on a contact it uses, the SE does not
   want to supply (the ordinary stop: zeros, Trampdown, Deny_V, as for any stop request); when either ends it wants to supply again (9.7.5.4). */
static void se_fixed_load_check(uint8_t ch) {
  uint8_t hard = se_offer_limit(ch);
  bool stop = check_remote_code(ch, EVINFOENTRY_LOAD_REQUIRES_EVMINCURRENTX) &&
              (below_ev_min(hard, EvMinAmpsL1[ch]) || SP((below_ev_min(hard, EvMinAmpsL2[ch]) || below_ev_min(hard, EvMinAmpsL3[ch])), FALSE));
  if (stop) {
    disable_desire_to_charge(ch, CHARGING_DISABLED_FIXED_LOAD);
  } else {
    enable_desire_to_charge(ch, CHARGING_DISABLED_FIXED_LOAD);
  }
}
#endif
//do not use
//l_u8 SeAvailableAmpsL1 = 254, SeAvailableAmpsL2 = 254, SeAvailableAmpsL3 = 254, l_u8 SeAvailableAmpsN = 254;
static l_u8 SeMaxAmpsL1[2], SeMaxAmpsL2[2], SeMaxAmpsL3[2], SeMaxAmpsN[2]; // Error8bit

/* Whether the session runs on two wires (contacts 1 and 4 only), which makes the 63 A coding 70 A (J3068 Table 10, 8.3.21.3, B.1.4.1.7). Init says so
   (project decision, 2026-12-02): two wires when
   - the SE provides contact 1 only: SeMaxCurrentL2 and SeMaxCurrentL3 are both 0 (8.3.26.2), or
   - the EV draws single-phase only: EvMaxCurrentL2 and EvMaxCurrentL3 are both Not Available (8.3.6.2, 8.3.6.3).
   0 and Not Available count alike on both sides, as in 8.3.21.3 ("zero or Not Available"). Each side works it out when it reads the other's values
   in Init (the EV from SeMaxCurrents, the SE from EvMaxMinCurrents) and again on every new reading; a new session starts with it cleared. Before
   that, and in PWM-CP (which has no Init), only a node built single-phase (SINGLE_PHASE or TYPE_I_COUPLER: its own values are those) counts as two-wire. */
static bool two_wire_init[2];
static bool no_current(uint8_t v) { return (v == 0U) || (v == NotAvail_8bit); }
static bool init_says_two_wire(uint8_t se_l2, uint8_t se_l3, uint8_t ev_l2, uint8_t ev_l3) {
  return (no_current(se_l2) && no_current(se_l3)) || (no_current(ev_l2) && no_current(ev_l3));
}
bool lin_cp_two_wire(uint8_t ch) { return two_wire_init[ch] || SP(FALSE, TRUE); }
#ifdef SE_CONFIG
static l_u8 EvSelectedVer[2];                                            // Error8bit (used by the supply equipment only)
#endif

/* 9.6.2.3 and 9.6.3.1, first term: at least one of the two voltages is a valid value (0.1 to 1000.0 V) on both sides. A comparison with a side that is Not Available
   passes, so without this a pair with no voltage in common would pass every check */
static bool valid_volts(l_u16 v) { return (v != 0U) && (v <= MaxValidVoltage); }
static bool voltage_in_common(l_u16 se_ln, l_u16 ev_ln, l_u16 se_ll, l_u16 ev_ll) {
  return (valid_volts(se_ln) && valid_volts(ev_ln)) || (valid_volts(se_ll) && valid_volts(ev_ll));
}

static bool pvers_rcvd[2];

void lin_cp_data_init(void) {
  uint8_t ch;
  for (ch = 0; ch < 2; ch++) {
#ifdef EV_CONFIG
    ev_sleep_boot(ch);
#endif
    SeCommVer[ch]     = Error8bit;
    EvCommVer[ch]     = Error8bit;
    EvStatusVer[ch]   = Error2bit;
    EvStatusInit[ch]  = Error2bit;
    EvStatusOp[ch]    = Error2bit;
    EvMinVoltsLL[ch]  = NotAvail_16bit;
    EvMinVoltsLN[ch]  = NotAvail_16bit;
    SeMaxAmpsL1[ch]   = Error8bit;
    SeMaxAmpsL2[ch]   = Error8bit;
    SeMaxAmpsL3[ch]   = Error8bit;
    SeMaxAmpsN[ch]    = Error8bit;
#ifdef SE_CONFIG
    EvSelectedVer[ch] = Error8bit;
#endif
  }
}

SCHEDULE_PICKER SchedulePicker[2];
//SCHEDULE_PICKER_EVENTS SchedulePickerMessage;

#ifdef SE_CONFIG
/* lincp_reset_cause(): the MCU restarted after a reset other than power-on; the next schedule Ver reports it (unless the session ends first) */
void lin_cp_note_mcu_reset(void) {
  mcu_reset_pending[A] = TRUE;
  mcu_reset_pending[B] = TRUE;
}

/* the pilot reads CP level 12: no connection session spans the reset, so there is nothing to report to the next EV */
void lin_cp_no_connection(uint8_t ch) {
  mcu_reset_pending[ch] = FALSE;
  if (overcurrent[ch]) (void)clear_info_code(ch, SEINFOENTRY_OVERCURRENT);
  overcurrent[ch] = FALSE;
}
#endif

void PrintLinCPStatus(uint8_t ch) {
  PrintConsoleString("V:", 0);
  PrintConsoleHex((SeStatusVer[ch] << 4) | EvStatusVer[ch]);
  PrintConsoleString(" I:", 0);
  PrintConsoleHex((SeStatusInit[ch] << 4) | EvStatusInit[ch]);
  PrintConsoleString(" O:", 0);
  PrintConsoleHex((SeStatusOp[ch] << 4) | EvStatusOp[ch]);
  PrintConsoleString("\r\n", 0);
}

void InitializeLINvariables(uint8_t ch);

bool lin_cp_in_operation(uint8_t ch) {
#ifdef EV_CONFIG
  return (bool)(EvStatusInit[ch] == Complete && SeStatusInit[ch] == Complete);
#else
  return (bool)(SchedulePicker[ch] == RunOp);
#endif
}

bool lin_cp_se_asleep_p(uint8_t ch) { return (bool)(SchedulePicker[ch] == StartSleep || SchedulePicker[ch] == RunSleep); }   /* in both builds: pilot.c asks */

#ifdef EV_CONFIG

/**********************************************************
************************<EV_CONFIG*************************
***********************************************************/

/* What the product has told is no leftover of the connection before: it is said again after the list has been cleared */
static bool fixed_load[2];
static void say_fixed_load(uint8_t ch) { if (fixed_load[ch]) (void)set_info_code(ch, EVINFOENTRY_LOAD_REQUIRES_EVMINCURRENTX); }
void lin_cp_ev_fixed_load_set(uint8_t ch, bool on) {
  fixed_load[ch] = on;
  if (on) say_fixed_load(ch); else (void)clear_info_code(ch, EVINFOENTRY_LOAD_REQUIRES_EVMINCURRENTX);
}

uint32_t clear_last_connectionA(void * a)  {
  clear_all_info_codes(A);
  say_fixed_load(A);
  return 0;
}

uint32_t clear_last_connectionB(void * a)  {
  clear_all_info_codes(B);
  say_fixed_load(B);
  return 0;
}

#define clear_last_connection(x) ((x) ? clear_last_connectionB : clear_last_connectionA)

uint32_t init_timeoutA(void * a);
uint32_t init_timeoutB(void * a);
uint32_t version_timeoutA(void * a);
uint32_t version_timeoutB(void * a);
uint32_t fail_hold_endA(void * a);
uint32_t fail_hold_endB(void * a);
#define fail_hold_end(x) ((x) ? fail_hold_endB : fail_hold_endA)

/* J3068 10.3.1.1, 10.4.1.1, 10.4.1, 10.2.1.2, 10.1.1: when the version selection (Tver) or the Initialization (Tinit) fails, the EV writes Error
   and holds it for EV_FAIL_HOLD while the communication goes on ("may continue for a limited time"; the SE sees the Error and its own timer may
   run out too). Then it requests a restart by resetting all its signals to their start values (EvSelectedVersion = Not Available), at most
   EV_RESTART_RETRIES times per connection ("for a limited number of retries"). After the last it requests sleep (EvAwake = 0) and stops: it
   selects no version again until the connection ends (CP level 0) or the SE restarts it. */
static uint8_t fail_retries[2];
static bool fail_holding[2], fail_stopped[2];

static void ev_selection_failed(uint8_t ch, bool in_init) {
  unschedule(ch ? init_timeoutB : init_timeoutA);
  unschedule(ch ? version_timeoutB : version_timeoutA);
  if (in_init) {
    EvStatusInit[ch] = Error2bit;
    LW(ch, l_u8, EvStatusInit, Error2bit);
    (void)set_priority_info_code(ch, EVINFOENTRY_INITIALIZATION_FAILS);
  } else {
    EvStatusVer[ch] = Error2bit;
    LW(ch, l_u8, EvStatusVer, Error2bit);
    (void)set_priority_info_code(ch, EVINFOENTRY_VERSION_FAILS);
  }
  schedule_if_unscheduled(CONNECTION_CLEAR_TIME, clear_last_connection(ch), NULL);    //Don't tell the next station about this one's failures
  fail_holding[ch] = TRUE;
  schedule_and_reset(EV_FAIL_HOLD, fail_hold_end(ch), NULL);
}

/* J3068 10.8.1.1: an internal fault with S2 open shows as Error in the status of the task in progress, for as long as it lasts. The selection and the Initialization stand still
   meanwhile (no Tver, no Tinit: it is no failed negotiation), and end with a restart when the fault is gone. In Op the status goes back to Deny_V or Permit_V */
enum { FAULT_NOT_SHOWN = 0, FAULT_IN_VER, FAULT_IN_INIT, FAULT_IN_OP };
static uint8_t fault_shown[2];
static uint8_t fault_frames[2];          /* responses that have carried the Error */
bool lin_cp_ev_error_sent(uint8_t ch) { return (bool)(fault_shown[ch] != FAULT_NOT_SHOWN && fault_frames[ch] >= 2U); }   /* the first may have been on its way already */

/* a restart from outside, or missing headers: the Error's own time and the stop after the last restart are over. The count of the restarts stays, so an EV that has used them up makes one attempt */
static void ev_take_part_again(uint8_t ch) {
  unschedule(ch ? fail_hold_endB : fail_hold_endA);
  fail_holding[ch] = FALSE;
  if (fail_stopped[ch]) ev_sleep_withdraw(ch);
  fail_stopped[ch] = FALSE;
}

static void ev_fail_hold_end(uint8_t ch) {
  fail_holding[ch] = FALSE;
  if (fail_retries[ch] < EV_RESTART_RETRIES) {
    fail_retries[ch]++;
    InitializeLINvariables(ch);               /* 10.2.1.2: every signal to its start value, EvSelectedVersion = Not Available: the restart request */
  } else {
    fail_stopped[ch] = TRUE;                  /* the Error statuses stay on the wire */
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C4002 //result not used -- ternary operator should not be used for assignements
#endif
    ev_sleep_ask_after_failure(ch);                         /* 10.1.1: request LIN sleep (EvAwake = 0) */
  }
}

uint32_t version_timeoutA(void * a)  { ev_selection_failed(A, FALSE); return 0; }
uint32_t version_timeoutB(void * a)  { ev_selection_failed(B, FALSE); return 0; }
uint32_t init_timeoutA(void * a)     { ev_selection_failed(A, TRUE);  return 0; }
uint32_t init_timeoutB(void * a)     { ev_selection_failed(B, TRUE);  return 0; }
uint32_t fail_hold_endA(void * a)    { ev_fail_hold_end(A); return 0; }
uint32_t fail_hold_endB(void * a)    { ev_fail_hold_end(B); return 0; }

#define version_timeout(x) ((x) ? version_timeoutB : version_timeoutA)

/* the restarts a failed negotiation still has, after a wake-up from LIN sleep */
void lin_cp_ev_restarts_left(uint8_t ch, uint8_t n) {
  unschedule(fail_hold_end(ch));
  fail_retries[ch] = (uint8_t)(EV_RESTART_RETRIES - n);
  fail_holding[ch] = FALSE;
  fail_stopped[ch] = FALSE;
}

/* CP level 0: the connection is over; the next one starts with a full count of retries */
void lin_cp_ev_connection_ended(uint8_t ch, bool pilot_stayed) {
  vehicle_connection_ended(ch);
  ev_sleep_connection_ended(ch, pilot_stayed);
  if (fail_retries[ch] || fail_holding[ch] || fail_stopped[ch]) {
    unschedule(fail_hold_end(ch));
    fail_retries[ch] = 0;
    fail_holding[ch] = FALSE;
    fail_stopped[ch] = FALSE;
  }
}

#ifdef __HIWARE__
#pragma MESSAGE WARNING C2705 
#endif
#ifdef __HIWARE__
#pragma MESSAGE WARNING C4002
#endif

#define init_timeout(x) ((x) ? init_timeoutB : init_timeoutA)

//static l_u8 SeSupportedVersion[2][5]; // SeVersionPageNumber;
static l_u8 SeSelectedVersion[2];                         // There are SE selected Version signals in Frames: 0, 2, 5, 6, 7, 9, 11.
static uint8_t SeConnType[2];                             /* SeConnectionType read in Init (J3068 8.3.22); Not Available until then */

uint8_t lin_cp_se_connection_type(uint8_t ch) { return SeConnType[ch]; }
uint8_t lin_cp_ev_connection_type(uint8_t ch) { (void)ch; return EV_CONNTP; }   /* the EV's own */

static void init_signals(uint8_t ch) {
  info_codes_new_start(ch);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  //PrintConsoleString("\r\n  Inititialized Variables at EV slave  \t",0);  // Debug
  // clang-format off
  SeCommVer[ch] = NotAvail_8bit;                                 // 255 = Not Available
  SeStatusVer[ch] = NotAvail_2bit; SeStatusInit[ch] = NotAvail_2bit; SeStatusOp[ch] = NotAvail_2bit; // 3 = Not Available
  EvStatusVer[ch] = Incomplete; EvStatusInit[ch] = Incomplete; EvStatusOp[ch] = Incomplete;
  EvMaxVoltsLL[ch] = EV_MAX_VOLTAGE_LL; EvMaxVoltsLN[ch] = EV_MAX_VOLTAGE_LN;
  EvMinVoltsLL[ch] = EV_MIN_VOLTAGE_LL; EvMinVoltsLN[ch] = EV_MIN_VOLTAGE_LN;
  EvMaxAmpsL1[ch] = EV_MAX_CURRENT_L; EvMaxAmpsL2[ch] = EV_MAX_CURRENT_L; EvMaxAmpsL3[ch] = EV_MAX_CURRENT_L; EvMaxAmpsN[ch] = EV_MAX_CURRENT_N;
  EvMinAmpsL1[ch] = EV_MIN_CURRENT_L; EvMinAmpsL2[ch] = EV_MIN_CURRENT_L; EvMinAmpsL3[ch] = EV_MIN_CURRENT_L;  // Would an array be more efficient?
  //do we need this anymore?
  // SeAvailableAmpsL1 = 0; SeAvailableAmpsL2 = 0; SeAvailableAmpsL3 = 0;
  //SeAvailableAmpsN =0;
  SeFrequency[ch] = NotAvail_2bit; EvFrequencies[ch] = EV_FREQUENCIES;
  SeMaxAmpsL1[ch] = 0; SeMaxAmpsL2[ch] = 0; SeMaxAmpsL3[ch] = 0; SeMaxAmpsN[ch] = 0;
  EvCommVer[ch] = NotAvail_8bit;
  // 0x0AD2 is  SeNomVoltsLL = 4800; // 277 VAC Line to Neutral, 480 VAC line to line
  //SeNomVoltsLN = 0x08FC; SeNomVoltsLL = 0x0FA0; // 230/400 VAC for testing
  SeNomVoltsLN[ch] = NotAvail_16bit; SeNomVoltsLL[ch] = NotAvail_16bit;
  LINPermitVoltage[ch] = Deny_V; // 0 = Deny_V
  SeNomVoltagesRcvd[ch] = FALSE, SeMaxCurrentsRcvd[ch] = FALSE;
  SeConnType[ch] = NotAvail_8bit;
  two_wire_init[ch] = FALSE;
  // clang-format on

  unschedule(init_timeout(ch));   /* start values: Initialization has not begun, so no Tinit runs (10.4.1.1) */
  xmit_protocol_version_page(ch);
  LW(ch, l_u8, EvSelectedVersion, NotAvail_8bit);
  LW(ch, l_u16, EvMaxVoltageL1N, EvMaxVoltsLN[ch]);
  LW(ch, l_u16, EvMinVoltageL1N, EvMinVoltsLN[ch]);
  LW(ch, l_u16, EvMaxVoltageLL, SP(EvMaxVoltsLL[ch],NotAvail_16bit));
  LW(ch, l_u16, EvMinVoltageLL, SP(EvMinVoltsLL[ch],NotAvail_16bit));
  LW(ch, l_u8, EvMaxCurrentL1, EvMaxAmpsL1[ch]);
  LW(ch, l_u8, EvMinCurrentL1, EvMinAmpsL1[ch]);
  LW(ch, l_u8, EvMaxCurrentL2, SP(EvMaxAmpsL2[ch],NotAvail_8bit));
  LW(ch, l_u8, EvMinCurrentL2, SP(EvMinAmpsL2[ch],NotAvail_8bit));
  LW(ch, l_u8, EvMaxCurrentL3, SP(EvMaxAmpsL3[ch],NotAvail_8bit));
  LW(ch, l_u8, EvMinCurrentL3, SP(EvMinAmpsL3[ch],NotAvail_8bit));
  LW(ch, l_u8, EvMaxCurrentN, EvMaxAmpsN[ch]);
  LW(ch, l_u8, EvFrequencies, EvFrequencies[ch]);
  LW(ch, l_u8, EvStatusVer, EvStatusVer[ch]);
  LW(ch, l_u8, EvStatusInit, EvStatusInit[ch]);
  LW(ch, l_u8, EvStatusOp, EvStatusOp[ch]);
  LW(ch, l_u8, EvRequestedCurrentL1, NotAvail_8bit);
  LW(ch, l_u8, EvRequestedCurrentL2, SP(NotAvail_8bit,0));
  LW(ch, l_u8, EvRequestedCurrentL3, SP(NotAvail_8bit,0));
  LW(ch, l_u8, EvRequestedCurrentN, NotAvail_8bit);
  LW(ch, l_u8, EvPresentCurrentL2, SP(NotAvail_8bit,0));   /* 8.3.12.3: a contact that is not wired reads zero */
  LW(ch, l_u8, EvPresentCurrentL3, SP(NotAvail_8bit,0));
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C4002 //result not used -- ternary operator should not be used for assignements
#endif
  if (ch) { l_bool_wr_LI1_EvAwake(ev_awake_signal(ch)); } else { l_bool_wr_LI0_EvAwake(ev_awake_signal(ch)); }   /* 1, or 0 while the EV asks for sleep: a restart does not take the request back */
  LW(ch, l_bool, EvGridCodeStatusMod, TRUE);
  LW(ch, l_u16, EvGridCodeStatus, 0x7FFF);
  LW(ch, l_u8, EvInverterState, SLEEPSTATE_ON);
  LW(ch, l_u8, EvPwrCtrlModeAck, 0xFF);
  LW(ch, l_u16, EvPwrCtrlModesAvail, 0x0000);            /* J3068/2 9.5.2.1, 6.1.6: no mode is offered, because this layer operates none (it reads no SePwrCtrlMode) */
  LW(ch, l_u16, EvPwrCtrlUnitsAvail, NotAvail_16bit);    /* J3068/2 6.1.8: units go with a Target mode only */

  
  /* for (i = 0; i < 5; i++) // Compiler says this is never used
  { SeSupportedVersion[i] == 255;
  } */
}

/* what the SE has said in Initialization; Not Available before (init_signals()) */
void lin_cp_ev_supply(uint8_t ch, uint16_t *volts_ln, uint16_t *volts_ll, uint8_t *frequency) {
  *volts_ln = SeNomVoltsLN[ch];
  *volts_ll = SeNomVoltsLL[ch];
  *frequency = (SeNomVoltsLN[ch] == NotAvail_16bit && SeNomVoltsLL[ch] == NotAvail_16bit) ? NotAvail_8bit : SeFrequency[ch];
}

void InitializeLINvariables(uint8_t ch) {
  init_signals(ch);
  ids_init(ch);
  j3072_init(ch);
}

/* The SE has started over. The same pass reads its SeVersionList and chooses the version; with the page buffers cleared, too, it was the EV's longest (docs/TIMING.md). So the
   buffers wait for the next tick: schedule Ver asks for no page (J3068 Table 13), and no pass of the state machine comes before that tick. */
static bool pages_wait[2];

static void start_over_with_the_se(uint8_t ch) {
  init_signals(ch);
  pages_wait[ch] = TRUE;
}

void lin_cp_ev_pages(uint8_t ch) {
  if (!pages_wait[ch]) return;
  pages_wait[ch] = FALSE;
  ids_init(ch);
  j3072_init(ch);
}
#ifdef __HIWARE__
#pragma MESSAGE WARNING C4002
#endif

void __op_timeout(uint8_t ch)  {
  if (ev_sleep_no_headers(ch)) return;   /* 10.7.1.2: "no sleep agreed": an EV that has asked takes the silence for the SE's consent */
  ev_take_part_again(ch);                /* 10.7.1.2 */
  unschedule(init_timeout(ch));
  SeAvailAmps[ch].pwm   = 0;
  SeAvailAmps[ch].C1_L1 = 0;
  SeAvailAmps[ch].C2_L2 = 0;
  SeAvailAmps[ch].C3_L3 = 0;
  SeAvailAmps[ch].C4_N  = 0;
  EvStatusOp[ch] = Error2bit;
  LW(ch, l_u8, EvStatusOp, EvStatusOp[ch]);
  DetermineEvState(ch, BSC_TIMEOUT); // Also need to clear variables to request to get back to Ver
  schedule_if_unscheduled(CONNECTION_CLEAR_TIME, clear_last_connection(ch), NULL);    //Don't tell the next station about this one's failures
  unschedule(version_timeout(ch));   /* 9.4.1.3: the next header begins a new selection */
  InitializeLINvariables(ch);
  (void)set_priority_info_code(ch, EVINFOENTRY_NO_LIN);
  //PrintConsoleString("\r\n  LIN Timeout in Op schedule \t",0);
}

uint32_t op_timeoutA(void * a)  {
  __op_timeout(A);
  return 0;
}

uint32_t op_timeoutB(void * a)  {
  __op_timeout(B);   /* channel B's TnoLIN acts on channel B */
  return 0;
}

#define op_timeout(x) ((x) ? op_timeoutB : op_timeoutA)

/* CP level 0 (pilot.c): the control sequence is over. No timer of it runs on, no frame of it counts in the next one, every signal is at its start value */
void lin_cp_ev_start_values(uint8_t ch) {
  unschedule(op_timeout(ch));
  unschedule(version_timeout(ch));
  unschedule(init_timeout(ch));
  lin_cp_ev_restarts_left(ch, EV_RESTART_RETRIES);
  fault_shown[ch] = FAULT_NOT_SHOWN;
  fault_frames[ch] = 0;
  lin_cp_ev_forget_frames(ch);
  SeAvailAmps[ch].pwm = SeAvailAmps[ch].C1_L1 = SeAvailAmps[ch].C2_L2 = SeAvailAmps[ch].C3_L3 = SeAvailAmps[ch].C4_N = 0;
  InitializeLINvariables(ch);
}

static void show_fault(uint8_t ch) {
  if (fail_stopped[ch]) return;                           /* its Error is on the wire already, and it takes no part */
  if (!charging_fault_p(ch) || ev_s2_closed_p(ch)) {      /* 10.8.1.2: with S2 closed the supply ends first, as in 9.7.4 */
    if (fault_shown[ch] == FAULT_IN_VER || fault_shown[ch] == FAULT_IN_INIT) {
      InitializeLINvariables(ch);                         /* the fault is gone: a restart (10.2.1.2) that is not one of the three after a failed negotiation */
      (void)set_priority_info_code(ch, EVINFOENTRY_INT_FAULT_RESTART);
    }
    fault_shown[ch] = FAULT_NOT_SHOWN;
    fault_frames[ch] = 0;
    return;
  }
  if (fault_shown[ch] != FAULT_NOT_SHOWN && (LFT(ch, EvVersionList) || LFT(ch, EvStatus)) && fault_frames[ch] < 2U) fault_frames[ch]++;
  LFC(ch, EvStatus);
  if (LFT(ch, SeVersionList) && fault_shown[ch] != FAULT_IN_VER) {   /* the SE is in Ver: the other statuses at their start values */
    if (fault_shown[ch] != FAULT_NOT_SHOWN || EvStatusInit[ch] != Incomplete) InitializeLINvariables(ch);
    EvStatusVer[ch] = Incomplete;
  }
  if (EvStatusInit[ch] == Complete && SeStatusInit[ch] == Complete) {
    fault_shown[ch] = FAULT_IN_OP;                        /* EvStatusOp is written at the end of the pass */
  } else if (EvStatusVer[ch] == Complete && SeStatusVer[ch] == Complete) {   /* both have completed Ver. With its own choice only, the EV is still in it */
    fault_shown[ch] = FAULT_IN_INIT;
    EvStatusInit[ch] = Error2bit;
    LW(ch, l_u8, EvStatusInit, EvStatusInit[ch]);
  } else {
    fault_shown[ch] = FAULT_IN_VER;
    EvStatusVer[ch] = Error2bit;
    LW(ch, l_u8, EvStatusVer, EvStatusVer[ch]);
  }
  unschedule(version_timeout(ch));
  unschedule(init_timeout(ch));
  ev_take_part_again(ch);                                 /* the hold after a failed negotiation rests too */
}

void verify_comm_ver(uint8_t ch, uint8_t received_ver, bool op)  {
  if (SeCommVer[ch] != received_ver)  {
      if(received_ver == NotAvail_8bit)  {   //restart requested (10.2.2.3: the SE wrote SeSelectedVersion = Not Available)
        DetermineEvState(ch, BSC_TIMEOUT);    //not exactly a timeout, but does what we want
        ev_take_part_again(ch);
        InitializeLINvariables(ch);
      } else if (SeCommVer[ch] == NotAvail_8bit && received_ver == EvCommVer[ch]) {
        /* J3068 9.5.2.3: the SE's selection, read here for the first time (no SeVersionList carried it before the SE moved to Init, as after a
           delayed start). It is the version this EV chose: no change, so no restart. */
        SeCommVer[ch] = received_ver;
      } else if (!op)  {   /* version changed while S2 is open: J3068 10.2.1.2, the restart request resets every published and subscribed signal */
        DetermineEvState(ch, BSC_TIMEOUT);
        InitializeLINvariables(ch);           /* EvSelectedVersion = Not Available, EvStatusVer/Init/Op = their start values */
        (void)set_priority_info_code(ch, EVINFOENTRY_VERSION_RESTART);
      } else{ //version changed
        (void)set_priority_info_code(ch, EVINFOENTRY_VERSION_RESTART);    //there isn't a perfect code to represent this
        if(op)  {
          EvStatusOp[ch] = Error2bit;
          LW(ch, l_u8, EvStatusOp, EvStatusOp[ch]);
          LW(ch, l_u8, EvSelectedVersion, NotAvail_8bit);
        } else{
          EvStatusInit[ch] = Error2bit;
          LW(ch, l_u8, EvStatusInit, EvStatusInit[ch]);
          LW(ch, l_u8, EvSelectedVersion, NotAvail_8bit);
        }
      }
    }
}

void InitChecks(uint8_t ch) {
  bool initComplete = voltage_in_common(SeNomVoltsLN[ch], EvMaxVoltsLN[ch], SeNomVoltsLL[ch], EvMaxVoltsLL[ch]);   /* 9.6.3.1, first term; then assume all checks pass and set to false if one fails */

  if (!((SeNomVoltsLN[ch] == NotAvail_16bit) || (EvMaxVoltsLN[ch] == NotAvail_16bit))) {        // Only do the check if neither value is not available
    if(!((EvMaxVoltsLN[ch] <= MaxValidVoltage) && (SeNomVoltsLN[ch] <= EvMaxVoltsLN[ch]))) {    // Only need to check if the larger value is valid
      (void)set_priority_info_code(ch, EVINFOENTRY_AVAILABLE_VOLTAGE_TOO_HIGH);
      initComplete = FALSE;
    }
  }
  if (!((SeNomVoltsLN[ch] == NotAvail_16bit) || (EvMinVoltsLN[ch] == NotAvail_16bit))) {        // Only do the check if neither value is not available
    if(!((SeNomVoltsLN[ch] <= MaxValidVoltage) && (SeNomVoltsLN[ch] >= EvMinVoltsLN[ch]))) {    // Only need to check if the larger value is valid
      (void)set_priority_info_code(ch, EVINFOENTRY_AVAILABLE_VOLTAGE_TOO_LOW);
      initComplete = FALSE;
    }
  }
  if (!((SeNomVoltsLL[ch] == NotAvail_16bit) || (EvMaxVoltsLL[ch] == NotAvail_16bit))) {        // Only do the check if neither value is not available
    if(!((EvMaxVoltsLL[ch] <= MaxValidVoltage) && (SeNomVoltsLL[ch] <= EvMaxVoltsLL[ch]))) {    // Only need to check if the larger value is valid
      (void)set_priority_info_code(ch, EVINFOENTRY_AVAILABLE_VOLTAGE_TOO_HIGH);
      initComplete = FALSE;
    }
  }
  if (!((SeNomVoltsLL[ch] == NotAvail_16bit) || (EvMinVoltsLL[ch] == NotAvail_16bit))) {        // Only do the check if neither value is not available
    if(!((SeNomVoltsLL[ch] <= MaxValidVoltage) && (SeNomVoltsLL[ch] >= EvMinVoltsLL[ch]))) {    // Only need to check if the larger value is valid
      (void)set_priority_info_code(ch, EVINFOENTRY_AVAILABLE_VOLTAGE_TOO_LOW);
      initComplete = FALSE;
    }
  }

#define LINE_CURRENT_CHECK(l) \
  if (!((SeMaxAmps##l [ch] == NotAvail_8bit) || (EvMinAmps##l [ch] == NotAvail_8bit))) {        /*Only do the check if neither value is not available*/\
    if (!((SeMaxAmps##l [ch] <= MaxValidCurrent) && (SeMaxAmps##l [ch] >= EvMinAmps##l [ch]))) { /*Only need to check if the larger value is valid*/\
      (void)set_priority_info_code(ch, EVINFOENTRY_AVAILABLE_CURRENT_TOO_LOW);                  \
      initComplete = FALSE;                                                                     \
    }                                                                                           \
  }
  LINE_CURRENT_CHECK(L1);
  if (SeMaxAmpsL2[ch] != 0) { LINE_CURRENT_CHECK(L2); }   /* 9.6.3.1: a contact the SE does not provide (SeMaxCurrentLx = 0) is not compared */
  if (SeMaxAmpsL3[ch] != 0) { LINE_CURRENT_CHECK(L3); }
  {   /* 9.6.3.1: EvMinCurrentX not above the rating the cord's coding resistor shows (DetermineEvMaxC: the proximity reading; no limit where there is no coding) */
    three_phase_currents_t cord = {255, 255, 255, 255, 255};
    cord = DetermineEvMaxC(ch, cord);
    if (((EvMinAmpsL1[ch] != NotAvail_8bit) && (EvMinAmpsL1[ch] > cord.C1_L1)) ||
        ((EvMinAmpsL2[ch] != NotAvail_8bit) && (EvMinAmpsL2[ch] > cord.C2_L2)) ||
        ((EvMinAmpsL3[ch] != NotAvail_8bit) && (EvMinAmpsL3[ch] > cord.C3_L3))) {
      (void)set_priority_info_code(ch, EVINFOENTRY_AVAILABLE_CURRENT_TOO_LOW);
      initComplete = FALSE;
    }
  }

  // Bitwise and to check if whatever bit is set in SeFrequency is also set in EvFrequency.  Also check that both values are valid
  if ((SeFrequency[ch] == NotAvail_8bit) || ( EvFrequencies[ch]== NotAvail_8bit) || !(SeFrequency[ch] & EvFrequencies[ch]))  {
    (void)set_priority_info_code(ch, EVINFOENTRY_FREQUENCY_MISMATCH);
    initComplete = FALSE;
  }

  if (initComplete) {          /* Tinit runs on until the SE has completed too (10.4.1.1; project decision, 2026-12-23) */
    EvStatusInit[ch] = Complete;
    LW(ch, l_u8, EvStatusInit, EvStatusInit[ch]);
  }
}

/* LIN sleep (lin_sleep.c): frames received so far do not count in the next control sequence */
void lin_cp_ev_forget_frames(uint8_t ch) {
  LFC(ch, SeVersionList);
  LFC(ch, SeStatus);
  LFC(ch, SeNomVoltages);
  LFC(ch, SeMaxCurrents);
  LFC(ch, SeInfoList);
  LFC(ch, SeID);
  LFC(ch, SeJ3072);
  LFC(ch, EvID);          /* and what this node has sent while asleep does not move its page streams on */
  LFC(ch, EvJ3072);
}

void lin_cp_ev_quiet(uint8_t ch) {
  unschedule(op_timeout(ch));
  unschedule(version_timeout(ch));
  unschedule(init_timeout(ch));
  unschedule(fail_hold_end(ch));
  fail_holding[ch] = FALSE;
  fault_shown[ch] = FAULT_NOT_SHOWN;
  fault_frames[ch] = 0;
  SeAvailAmps[ch].pwm   = 0;
  SeAvailAmps[ch].C1_L1 = 0;
  SeAvailAmps[ch].C2_L2 = 0;
  SeAvailAmps[ch].C3_L3 = 0;
  SeAvailAmps[ch].C4_N  = 0;
  DetermineEvState(ch, BSC_TIMEOUT);      /* S2 opens at once, if it was closed (a command the EV did not ask for: 10.1, 10.7.1.1) */
  InitializeLINvariables(ch);
}

static volatile uint8_t version_to_tell[2];

/* from the main loop */
void tell_version(void) {
  uint8_t ch, version;
  for (ch = 0; ch < 2U; ch++) {
    if (!version_to_tell[ch]) continue;
    version_to_tell[ch] = FALSE;
    version = EvCommVer[ch];
    if (version == NotAvail_8bit) continue;      /* a restart in between */
    PrintConsoleString("Version Negotiation successful.  Chose Version: ", 0);
    PrintConsoleHex(version);
    PrintConsoleString("\r\n", 0);
    return;
  }
}

void DetermineLINCPState(uint8_t ch, SCHEDULE_PICKER_EVENTS SchedulePickerMessage) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  uint8_t chosen_pver = NotAvail_8bit;
  l_u16 lin_word = (ch) ? l_ifc_read_status(LI1) : l_ifc_read_status(LI0);   /* read once a pass: reading it resets it */

  if (ev_sleep_service(ch, lin_word)) return;   /* 10.1: LIN sleep */

  /* 10.7.1.1, 10.7.1.2: TnoLIN counts from the last header, whichever frame and in every schedule: the core's status word (read-reset, LIN 2.2A 7.2.5.8) shows a processed frame since
     the last pass. A header after a restart starts it again, so nothing of the old sequence is left in it */
  if (lin_word & 0x0003U) schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);
  show_fault(ch);

  /* 10.2.2.3: the SE has restarted after a failed Initialization: this EV starts over at once, whether it holds its Error or has stopped. A failed version selection (EvStatusVer = Error)
     is another matter: there schedule Ver simply goes on, and a SeVersionList shows nothing new */
  if (LFT(ch, SeVersionList) && (fail_holding[ch] || fail_stopped[ch]) && EvStatusVer[ch] == Complete) ev_take_part_again(ch);
  if (LFT(ch, SeVersionList) && (fail_holding[ch] || fail_stopped[ch] || fault_shown[ch])) {   /* holding an Error, or stopped: no new selection, no new Tver */
    LW(ch, l_u8, EvStatusVer, EvStatusVer[ch]);
  } else if (LFT(ch, SeVersionList)) {
    //LFC(ch, SeVersionList);
    unschedule(clear_last_connection(ch));
    unschedule(init_timeout(ch));                       /* schedule Ver: a Tinit of an earlier Init schedule does not run on into it (9.4.1.2) */
    if (EvStatusInit[ch] != Incomplete || EvStatusOp[ch] != Deny_V) {
      /* SeVersionList is in schedule Ver only (J3068 Table 13): the SE has restarted (9.4.1.2, 10.7.2) while this EV was past the version selection.
         J3068 9.4.1.3 (an exceptional situation of Section 10): every signal back to its start value, so the SE reads EvStatusInit = Incomplete and
         EvStatusOp = Deny_V in Ver (9.5.2.1, 8.3.17.2) */
      DetermineEvState(ch, BSC_TIMEOUT);
      start_over_with_the_se(ch);
    }
    schedule_if_unscheduled(T_VER, version_timeout(ch), NULL);
    SeStatusVer[ch]           = LR(ch, l_u8, SeStatusVer_SeVersionList);
    SeStatusInit[ch]          = LR(ch, l_u8, SeStatusInit_SeVersionList);
    SeStatusOp[ch]            = LR(ch, l_u8, SeStatusOp_SeVersionList);
    SeCommVer[ch]             = LR(ch, l_u8, SeSelectedVersion_SeVersionList);
    if (SeStatusVer[ch] != Complete) {   /* the SE is in the selection: Init frames read so far, in this pass too, are of the control sequence before (9.4.1.3) */
      LFC(ch, SeNomVoltages);
      LFC(ch, SeMaxCurrents);
      SeNomVoltagesRcvd[ch] = FALSE;
      SeMaxCurrentsRcvd[ch] = FALSE;
    }

    if ((SeStatusVer[ch] == Incomplete || EvCommVer[ch] != NotAvail_8bit) && SeStatusInit[ch] == Incomplete && SeStatusOp[ch] == Deny_V &&
        !ev_cp_level_0_p(ch)) {   /* no choice at CP level 0: the pilot state machine would not follow it, and S2 would never close */
      chosen_pver = rcv_protocol_version_page(ch);
      if (chosen_pver != NotAvail_8bit) {                 // we need to keep the chosen value in EvCommVer in case it takes the SE into the next paging cycle to reply
        EvCommVer[ch] = chosen_pver;
        LW(ch, l_u8, EvSelectedVersion, EvCommVer[ch]);
      }

      if (EvCommVer[ch] != NotAvail_8bit) {   /* 9.5.3.2: EvStatusVer = Complete goes out with the choice, not after the SE's echo */
        EvStatusVer[ch] = Complete;
        LW(ch, l_u8, EvConnectionType, EV_CONNTP);  //Edition 3 of 3068 defines connection type in protocol version 2
        if (EvCommVer[ch] != PVER_PWM) DetermineEvState(ch, BSC_ESTABLISHED);   /* 9.5.4: with version 0 the SE stops LIN and offers PWM, and the pilot state machine follows the pilot */
        version_to_tell[ch] = TRUE;   /* the main loop prints it */
        if (SeStatusVer[ch] == Complete) unschedule(version_timeout(ch));   /* 10.3.1.1: the selection is done when the SE has completed it too (or its Init frames come) */
        clear_info_codes_but_restarts(ch);  //clear anything that might be left over from previous connection
        say_fixed_load(ch);
      }
    } else  {
      PrintConsoleString("Incorrect SE Status, V:" ,0);
      PrintConsoleHex(SeStatusVer[ch]);
      PrintConsoleString(" I:",0);
      PrintConsoleHex(SeStatusInit[ch]);
      PrintConsoleString(" O:",0);
      PrintConsoleHex(SeStatusOp[ch]);
      PrintConsoleString("\r\n",0);
      /* 9.5.3.1 read with 9.5.1.1 (project decision, 2026-12-01): an SE status other than the start values is not a failure yet; the EV waits, and only Tver
         running out (version_timeout, 10.3.1.1) writes EvStatusVer = Error. The SE may still reach the start values within Tver. */
    }

    LW(ch, l_u8, EvStatusVer, EvStatusVer[ch]);
  }

  if (LFT(ch, EvVersionList)) {
    xmit_protocol_version_page(ch);
  }

  /* J3068 10.4.1.1: Tinit runs from the first header of schedule Init (project decision, 2026-12-06), not from the EV's choice in Ver, which the SE may
     take up to Tver to complete. SeStatus opens that schedule; the other two are the SE's Init frames, should the first SeStatus be lost. An EV that
     holds an Error, or has stopped, shows it in one of the two statuses. */
  if ((LFT(ch, SeStatus) || LFT(ch, SeNomVoltages) || LFT(ch, SeMaxCurrents)) &&
      EvStatusVer[ch] == Complete && EvStatusInit[ch] == Incomplete && !fault_shown[ch]) {
    schedule_if_unscheduled(T_INIT, init_timeout(ch), NULL);
  }

  if (LFT(ch, SeNomVoltages)) // This handles the Init schedule but is NOT FINISHED FIXME
  {
    LFC(ch, SeNomVoltages);
    unschedule(version_timeout(ch));                    /* the SE is in Init: its version selection is complete */
    SeNomVoltsLN[ch]      = LR(ch, l_u16, SeNomVoltageL1N);
    SeNomVoltsLL[ch]      = LR(ch, l_u16, SeNomVoltageLL);
    SeFrequency[ch]       = LR(ch, l_u8, SeFrequency);
    SeSelectedVersion[ch] = LR(ch, l_u8, SeSelectedVersion_SeNomVoltages);
    SeNomVoltagesRcvd[ch] = TRUE;
  }
  if (LFT(ch, SeMaxCurrents)) {
    LFC(ch, SeMaxCurrents);
    SeMaxAmpsL1[ch]       = LR(ch, l_u8, SeMaxCurrentL1);
    SeMaxAmpsL2[ch]       = LR(ch, l_u8, SeMaxCurrentL2);
    SeMaxAmpsL3[ch]       = LR(ch, l_u8, SeMaxCurrentL3);
    SeMaxAmpsN[ch]        = LR(ch, l_u8, SeMaxCurrentN);
    SeConnType[ch]        = LR(ch, l_u8, SeConnectionType);   /* 9.7.3.4: with EvConnectionType, whether an adapter may sit between */
    SeSelectedVersion[ch] = LR(ch, l_u8, SeSelectedVersion_SeMaxCurrents);
    SeMaxCurrentsRcvd[ch] = TRUE;
    two_wire_init[ch]     = init_says_two_wire(SeMaxAmpsL2[ch], SeMaxAmpsL3[ch], SP(EvMaxAmpsL2[ch], NotAvail_8bit), SP(EvMaxAmpsL3[ch], NotAvail_8bit));   /* the EV's own as it writes them */
  }
  info_code_pages(ch);
  if (LFT(ch, SeInfoList)) {
    rcv_info_code_page(ch);
  }

  /* the paged exchanges are in schedule Op only, so after EvStatusInit = Complete. A page that was still on its way when the control sequence started over must not move the new exchange past its control page */
  if (LFT(ch, EvID)) {
    if (EvStatusInit[ch] == Complete) on_id_frame_xmit(ch);
    LFC(ch, EvID);
  }
  if (LFT(ch, SeID)) {
    if (EvStatusInit[ch] == Complete) on_id_frame_receipt(ch);
    LFC(ch, SeID);
  }

  if (LFT(ch, EvJ3072)) {
    if (EvStatusInit[ch] == Complete) on_j3072_frame_xmit(ch);
    LFC(ch, EvJ3072);
  }
  if (LFT(ch, SeJ3072)) {
    if (EvStatusInit[ch] == Complete) on_j3072_frame_receipt(ch);
    LFC(ch, SeJ3072);
  }

  if ((SeNomVoltagesRcvd[ch] && SeMaxCurrentsRcvd[ch]) && ((SeNomVoltsLN[ch] != NotAvail_16bit) || (SeNomVoltsLL[ch] != NotAvail_16bit)) && EvStatusVer[ch] == Complete && !fail_holding[ch] && !fail_stopped[ch] && !fault_shown[ch])  {  // Perform initialization checks only after all information has been read to prevent unread data from bypassing checks R#:9.6.3.1
    InitChecks(ch);
    // Clear any Restart info codes, but not before an EvInfoList has carried them once: the choice and the Init checks may come before its slot in schedule Ver
    clear_info_code_when_sent(ch, EVINFOENTRY_NO_LIN);
    clear_info_code_when_sent(ch, EVINFOENTRY_VERSION_RESTART);
    //clear_info_code_when_sent(ch, EVINFOENTRY_BIT_RATE_RESTART);   //Skip this as we don't support different bit rates
    clear_info_code_when_sent(ch, EVINFOENTRY_MCU_RESET_RESTART);
    clear_info_code_when_sent(ch, EVINFOENTRY_PILOT_FAULT_RESTART);
    clear_info_code_when_sent(ch, EVINFOENTRY_INT_FAULT_RESTART);
    SeNomVoltagesRcvd[ch] = FALSE; SeMaxCurrentsRcvd[ch] = FALSE; // Clear read flags so the checks don't keep happening once in Op
  }
  if (LFT(ch, SeStatus)) // Check for LIN communication timeout, after 2 seconds should open S2
  {
    LFC(ch, SeStatus);
    SeStatusVer[ch]        = LR(ch, l_u8, SeStatusVer_SeStatus);
    SeStatusInit[ch]       = LR(ch, l_u8, SeStatusInit_SeStatus);
    SeStatusOp[ch]         = LR(ch, l_u8, SeStatusOp_SeStatus);

    verify_comm_ver(ch, LR(ch, l_u8, SeSelectedVersion_SeStatus), (SeStatusInit[ch] == Complete) && (EvStatusInit[ch] == Complete));

    //Make sure all currents are 0 if charging is disallowed.  This is probably redundant but there is no harm in being sure.
    if((SeStatusOp[ch] == Permit_V) && (EvStatusOp[ch] == Permit_V))  {
      SeAvailAmps[ch].C1_L1 = LR(ch, l_u8, SeAvailableCurrentL1);
      SeAvailAmps[ch].C2_L2 = LR(ch, l_u8, SeAvailableCurrentL2);
      SeAvailAmps[ch].C3_L3 = LR(ch, l_u8, SeAvailableCurrentL3);
      SeAvailAmps[ch].C4_N  = LR(ch, l_u8, SeAvailableCurrentN);

      //Do not allow available current to exceed maximum current as defined in Init.
      if (SeMaxAmpsL1[ch] < SeAvailAmps[ch].C1_L1) SeAvailAmps[ch].C1_L1 = SeMaxAmpsL1[ch];
      if (SeMaxAmpsL2[ch] < SeAvailAmps[ch].C2_L2) SeAvailAmps[ch].C2_L2 = SeMaxAmpsL2[ch];
      if (SeMaxAmpsL3[ch] < SeAvailAmps[ch].C3_L3) SeAvailAmps[ch].C3_L3 = SeMaxAmpsL3[ch];
      if (SeMaxAmpsN[ch]  < SeAvailAmps[ch].C4_N)  SeAvailAmps[ch].C4_N  = SeMaxAmpsN[ch];

      //Set PWM current to the lowest of the contact currents.  
      SeAvailAmps[ch].pwm = SeAvailAmps[ch].C1_L1;
      if (SeAvailAmps[ch].C2_L2 < SeAvailAmps[ch].pwm) SeAvailAmps[ch].pwm = SeAvailAmps[ch].C2_L2;
      if (SeAvailAmps[ch].C3_L3 < SeAvailAmps[ch].pwm) SeAvailAmps[ch].pwm = SeAvailAmps[ch].C3_L3;
      if (SeAvailAmps[ch].C4_N < SeAvailAmps[ch].pwm) SeAvailAmps[ch].pwm = SeAvailAmps[ch].C4_N;
    } else  {
      SeAvailAmps[ch].pwm   = 0;
      SeAvailAmps[ch].C1_L1 = 0;
      SeAvailAmps[ch].C2_L2 = 0;
      SeAvailAmps[ch].C3_L3 = 0;
      SeAvailAmps[ch].C4_N  = 0;
    }

    if ((SeStatusInit[ch] == Complete) && (EvStatusInit[ch] == Complete)) { //schedule is op
      unschedule(init_timeout(ch));   /* both have completed: the Initialization has succeeded */
      fail_retries[ch] = 0;           /* a later failure counts its retries afresh */
      ev_sleep_session_works(ch);
    }

  }
  if ((EvStatusInit[ch] == Complete) && (SeStatusInit[ch] == Complete) ) {
    LW(ch, l_u8, EvPresentCurrentL1, ev_present_current(ch, 0U));          /* 8.3.12.1, 8.3.12.2: what the product tells, else Not Available */
    LW(ch, l_u8, EvPresentCurrentL2, SP(ev_present_current(ch, 1U), 0));   /* 8.3.12.3 */
    LW(ch, l_u8, EvPresentCurrentL3, SP(ev_present_current(ch, 2U), 0));
    LW(ch, l_u8, EvPresentCurrentN, ev_present_current(ch, 3U));
    EvStatusOp[ch] = (fault_shown[ch] == FAULT_IN_OP) ? Error2bit : (ev_permit_p(ch) ? Permit_V : Deny_V);   /* 9.7.2.1: the inlet is locked; 9.7.4: Deny_V when the EV interrupts the supply; 10.8.1.1: Error for an internal fault, once S2 is open */
    LW(ch, l_u8, EvStatusOp, EvStatusOp[ch]);
  } else if (EvStatusOp[ch] != Deny_V) {   /* J3068 8.3.17.2: Permit_V only while SeStatusVer and SeStatusInit are Complete (the schedule is Op) */
    EvStatusOp[ch] = Deny_V;
    LW(ch, l_u8, EvStatusOp, EvStatusOp[ch]);
  }
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C12056 //debug info incorrect because of optimization or inline assembler
#endif
}

/**********************************************************
************************EV_CONFIG>*************************
***********************************************************/

#else //SE_CONFIG

/**********************************************************
************************<SE_CONFIG*************************
***********************************************************/

uint32_t version_timeoutA(void * a)  {
  if (SeStatusVer[A] == Complete) return 0;   /* it has just succeeded, in the same tick; the next pass cancels this time-out */
  SeStatusVer[A] = Error2bit;
  PrintConsoleString("Ver timeout ch A\r\n",0);
  (void)set_priority_info_code(A, SEINFOENTRY_VERSION_FAILS);
  //Allow the EV to decide to stop communication
  return 0;
}

uint32_t version_timeoutB(void * a)  {
  if (SeStatusVer[B] == Complete) return 0;   /* it has just succeeded, in the same tick; the next pass cancels this time-out */
  SeStatusVer[B] = Error2bit;
  PrintConsoleString("Ver timeout ch B\r\n",0);
  (void)set_priority_info_code(B, SEINFOENTRY_VERSION_FAILS);
  //Allow the EV to decide to stop communication
  return 0;
}

#define version_timeout(x) ((x) ? version_timeoutB : version_timeoutA)

uint32_t init_timeoutA(void * a)  {
  if (SeStatusInit[A] == Complete) return 0;   /* it has just succeeded, in the same tick; the next pass cancels this time-out */
  SeStatusInit[A] = Error2bit;
  PrintConsoleString("Init timeout ch A\r\n",0);
  (void)set_priority_info_code(A, SEINFOENTRY_INITIALIZATION_FAILS);
  //Allow the EV to decide to stop communication
  return 0;
}

uint32_t init_timeoutB(void * a)  {
  if (SeStatusInit[B] == Complete) return 0;   /* it has just succeeded, in the same tick; the next pass cancels this time-out */
  SeStatusInit[B] = Error2bit;
  PrintConsoleString("Init timeout ch B\r\n",0);
  (void)set_priority_info_code(B, SEINFOENTRY_INITIALIZATION_FAILS);
  //Allow the EV to decide to stop communication
  return 0;
}

#define init_timeout(x) ((x) ? init_timeoutB : init_timeoutA)

/* J3068 10.3.2.1: after the SE writes SeStatusVer = Error, communication "may continue for a limited time". The SE holds its Error on the wire for
   T_VER_HOLD, then restarts the control sequence (9.4.1.2) with Version_Restart (project decision, 2026-12-21). Without this an EV that answers only
   after the SE's Error, and has restarted on its own Tver meanwhile, waits on the SE's Error while the SE waits on the EV's Complete. */
#ifdef PWM_CHARGE_ENABLE
static bool ev_answered[2];
/* 9.5.3, 5.3.1.4: Tver is over, the EV has chosen no version, and version 0 is in its list: PWM takes the place of the restart. An EV that does not list it stays on LIN (J3068/1 4.2.2.1), and so does
   one with which LIN has been established before in this connection: it has lost the bus for a while, and LIN works */
static bool se_pwm_after_tver_p(uint8_t ch) { return (bool)(se_lin_on_trial_p(ch) && ev_answered[ch] && EvCommVer[ch] == NotAvail_8bit && pvers_rcvd[ch] && check_rcvd_pvers(ch, PVER_PWM)); }
#endif

uint32_t ver_holdA(void * a)  {
#ifdef PWM_CHARGE_ENABLE
  if (se_pwm_after_tver_p(A)) { DetermineEvseState(A, BSC_FAILED); return 0; }
#endif
  if (se_sleep_instead_of_restart(A)) { SchedulePicker[A] = StartSleep; return 0; }
  ver_Restart[A] = TRUE;
  SchedulePicker[A] = StartVer;
  return 0;
}

uint32_t ver_holdB(void * a)  {
#ifdef PWM_CHARGE_ENABLE
  if (se_pwm_after_tver_p(B)) { DetermineEvseState(B, BSC_FAILED); return 0; }
#endif
  if (se_sleep_instead_of_restart(B)) { SchedulePicker[B] = StartSleep; return 0; }
  ver_Restart[B] = TRUE;
  SchedulePicker[B] = StartVer;
  return 0;
}

#define ver_hold(x) ((x) ? ver_holdB : ver_holdA)

/* J3068 10.4.2, 10.4.2.1: the SE holds SeStatusInit = Error on the wire for T_INIT_HOLD, then restarts the control sequence, at most SE_RESTART_RETRIES times ("for a limited number of
   retries"); after the last the Error stays (project decision, 2026-12-23). The count starts again when an Initialization succeeds and when the connector is out. */
static uint32_t init_error_since[2];   /* 0: no Error of the Initialization on the wire */
static uint8_t init_restarts[2];

enum { DENY_TO_SEND = 0, DENY_WRITTEN, DENY_SENT };
static uint8_t fault_deny[2];          /* an internal fault in Op: how far Deny_V, which goes out before the Error, has come */
static uint32_t fault_deny_at[2];      /* when it was sent */
static bool fault_error[2];            /* the Error in Ver or Init is an internal fault's */
static bool ev_answered[2];            /* the EV has answered on LIN in this control sequence */
static uint8_t pwm_lists[2];           /* version 0 agreed: 1 + the SeVersionLists that have gone out since (0: not agreed) */
static bool ver_list_sent[2];          /* a SeVersionList of this control sequence has gone out */

void __op_timeout(uint8_t ch)  {
  LW(ch, l_u8, SeAvailableCurrentL1, 0);
  LW(ch, l_u8, SeAvailableCurrentL2, SP(0, NotAvail_8bit));
  LW(ch, l_u8, SeAvailableCurrentL3, SP(0, NotAvail_8bit));
  LW(ch, l_u8, SeAvailableCurrentN, 0);

  (void)set_priority_info_code(ch, SEINFOENTRY_NO_LIN);
  lin_Restart[ch] = TRUE;         // Set the comm fault code in Ver after the restart

  LINPermitVoltage[ch] = Deny_V; // Requirement R#:10.7.2.1
  SchedulePicker[ch] = StartVer; // Restart
}

uint32_t op_timeoutA(void * a)  {
  __op_timeout(A);
  return 0;
}

uint32_t op_timeoutB(void * a)  {
  __op_timeout(B);   /* channel B's TnoLIN acts on channel B */
  return 0;
}

#define op_timeout(x) ((x) ? op_timeoutB : op_timeoutA)

void InitializeLINvariables(uint8_t ch) {
  // clang-format off
  SeCommVer[ch] = NotAvail_8bit; EvCommVer[ch] = NotAvail_8bit;      // 255 = Not Available
  SeStatusVer[ch] = Incomplete; SeStatusInit[ch] = Incomplete; SeStatusOp[ch] =Incomplete; // 3 = Not Available
  EvStatusVer[ch] = NotAvail_2bit; EvStatusInit[ch] = NotAvail_2bit; EvStatusOp[ch] = NotAvail_2bit;
  EvMaxVoltsLL[ch] = 0; EvMaxVoltsLN[ch] = 0;
  EvMinVoltsLL[ch] = NotAvail_16bit; EvMinVoltsLN[ch] = NotAvail_16bit;
  EvMaxAmpsL1[ch] = 0; EvMaxAmpsL2[ch] = 0; EvMaxAmpsL3[ch] = 0; EvMaxAmpsN[ch] = 0;
  EvMinAmpsL1[ch] = NotAvail_8bit; EvMinAmpsL2[ch] = NotAvail_8bit; EvMinAmpsL3[ch] = NotAvail_8bit;
  SeFrequency[ch] = SE_FREQUENCY;
  SeMaxAmpsL1[ch] = SE_MAX_CURRENT_L; SeMaxAmpsL2[ch] = SP(SE_MAX_CURRENT_L,0); SeMaxAmpsL3[ch] = SP(SE_MAX_CURRENT_L,0); SeMaxAmpsN[ch] = SE_MAX_CURRENT_N;
  EvSelectedVer[ch] = NotAvail_8bit;
  EvConnType[ch] = NotAvail_8bit;
  // clang-format on
  SeNomVoltsLN[ch]       = SE_NOMINAL_VOLTAGE_LN;
  SeNomVoltsLL[ch]       = SE_NOMINAL_VOLTAGE_LL;
  LINPermitVoltage[ch]   = Deny_V; // 0 = contactors open.  Related to SeStatusOp but SeStatusOp is inconsistent between J3068 and Annex D.
  SchedulePicker[ch]     = StartNull;
  pvers_rcvd[ch]         = FALSE;
  two_wire_init[ch]      = FALSE;

  LW(ch, l_u16, SeGridCodeRequest, 0x7FFF);
  LW(ch, l_u8, SeInverterRequest, 0xF);
  LW(ch, l_u8, SePwrCtrlMode, PCMODES_NORM_CHRG);
  LW(ch, l_u8, SePwrCtrlUnits, 0xF);
  LW(ch, l_u8, SePwrCtrlAuth, PCAUTH_NONE);
  LW(ch, l_u8, SeTimeStamp, 0xFF);

  ids_init(ch);
  j3072_init(ch);

  //testing info codes {
  //set_info_code(ch, SEINFOENTRY_PILOT_FAULT);
  //set_info_code(ch, SEINFOENTRY_CONTACTOR_FAULT);
  //set_info_code(ch, SEINFOENTRY_INPUT_MISWIRED);

  //print_all_info_codes(ch);
  //}
}

//only checks primary head for now

void LINUpdateEvState(uint8_t ch) {
  /*
  ev_state.e_cap =  LR(ch,l_u16,EvEnergyFull);
  ev_state.soc   =  (uint8_t)LR(ch,l_u16,EvEndCountDownTime2);

  ev_state.voltage_x10  =  LR(ch,l_u16,EvStartCountDownTime2);
  ev_state.i_line_x10   =  LR(ch,l_u16,EvPowerRequest1);
  if (ev_state.i_line_x10 & 0x0800) ev_state.i_line_x10 |= 0xF000;

  ev_state.i_up_x10     =  LR(ch,l_u16,EvPowerRequest2);
  ev_state.i_down_x10   =  LR(ch,l_u16,EvPowerRequest3);
  ev_state.current_mode =  LR(ch,l_u16,EvStartCountDownTime1);

  ev_state.oem1 = LR(ch,l_u16,EvStartTimeCountDown1_EvMin);
  ev_state.oem2 = LR(ch,l_u16,EvEndTimeCountDown1_EvMin);
  ev_state.oem3 = LR(ch,l_u16,EvStartTimeCountDown2_EvMin);
  ev_state.oem4 = LR(ch,l_u16,EvEndTimeCountDown2_EvMin);

  ev_state.v12_batt = (uint8_t)LR(ch,l_u16,EvStartTimeCountDown3_EvMin);

  LW(ch,l_u16,StMaxPowerOffer1,ev_state.requested_amps);
  LW(ch,l_u16,StStartTimeCountDown1,ev_state.desired_mode);
  */

  //LINUpdateSeInfoFrame(ch); //update info list    --Removed; Needs to be rewritten
}

void WriteSeStatus(uint8_t ch) // Use in more places?
{
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LW(ch, l_u8, SeStatusVer, SeStatusVer[ch]);
  LW(ch, l_u8, SeStatusInit, SeStatusInit[ch]);
  LW(ch, l_u8, SeStatusOp, SeStatusOp[ch]);
}

void StartScheduleNull(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LSS(ch, LIN_NULL_SCHEDULE, 0); // Start the NULL schedule
}

void StartScheduleVer(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LW(ch, l_u8, SeSelectedVersion, NotAvail_8bit); // Initialize LIN signals
  xmit_protocol_version_page(ch);
  LW(ch, l_u8, SeFrequency, SeFrequency[ch]);
  WriteSeStatus(ch);
  LSS(ch, Ver, 0);          // Start the Ver schedule
}
void StartScheduleInit(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LW(ch, l_u8, SeMaxCurrentL1, SeMaxAmpsL1[ch]);
  LW(ch, l_u8, SeMaxCurrentL2, SeMaxAmpsL2[ch]);
  LW(ch, l_u8, SeMaxCurrentL3, SeMaxAmpsL3[ch]);
  LW(ch, l_u8, SeMaxCurrentN, SeMaxAmpsN[ch]);

  LW(ch, l_u16, SeNomVoltageL1N, SeNomVoltsLN[ch]);
  LW(ch, l_u16, SeNomVoltageLL, SP(SeNomVoltsLL[ch],NotAvail_16bit));
  write_offer(ch);   /* with every limit: until the EV has sent its connection type, the coding counts */
  EvMinVoltsFrame[ch] = NotReceived, EvCurrentsFrame[ch] = NotReceived, EvStatusFrame[ch] = NotReceived;
  EvMaxVoltsFrame[ch] = NotReceived;

  LW(ch, l_u8, SeConnectionType, SE_CONNTP);  //Edition 3 of 3068 defines connection type in protocol version 2

  LSS(ch, Init, 0); // Start the Init schedule
}
void StartScheduleOp(uint8_t ch) {
  switch(EvCommVer[ch]) {
    case PVER_BASE:
      LSS(ch, Op, 0); // Start the J3068/null Op schedule
      break;
    case PVER_SLASH_1:
      LSS(ch, Op3, 0); // Start the J3068/1 Op schedule
      break;
    case PVER_SLASH_2:
      LSS(ch, Op252, 0);
      break;
  }
}
void StartScheduleSleep(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LSS(ch, GOTO_SLEEP_SCHEDULE, 0);
}
void WriteSeVersion(uint8_t ch) {
  LW(ch, l_u8, SeSelectedVersion, SeCommVer[ch]);
}
void ReadEvVersionListSignals(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LFC(ch, EvVersionList); // Clear the flag once an EvVersionList frame is received.
  EvStatusVer[ch]  = LR(ch, l_u8, EvStatusVer_EvVersionList);
  EvStatusInit[ch] = LR(ch, l_u8, EvStatusInit_EvVersionList);
  EvStatusOp[ch]   = LR(ch, l_u8, EvStatusOp_EvVersionList);
  EvCommVer[ch]    = LR(ch, l_u8, EvSelectedVersion_EvVersionList);
}
void ReadEvMaxVoltsAndFreq(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LFC(ch, EvMaxVoltages);
  EvMaxVoltsLL[ch]  = LR(ch, l_u16, EvMaxVoltageLL);
  EvMaxVoltsLN[ch]  = LR(ch, l_u16, EvMaxVoltageL1N);
  EvFrequencies[ch] = LR(ch, l_u8, EvFrequencies);
  EvSelectedVer[ch] = LR(ch, l_u8, EvSelectedVersion_EvMaxVoltages);
}
void ReadEvMinVolts(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LFC(ch, EvMinVoltages);
  EvMinVoltsLL[ch]  = LR(ch, l_u16, EvMinVoltageLL);
  EvMinVoltsLN[ch]  = LR(ch, l_u16, EvMinVoltageL1N);
  EvConnType[ch]    = LR(ch, l_u8, EvConnectionType);   /* 9.7.3.5: with SeConnectionType, whether an adapter may sit between */
  EvSelectedVer[ch] = LR(ch, l_u8, EvSelectedVersion_EvMinVoltages);
}

uint8_t lin_cp_ev_connection_type(uint8_t ch) { return EvConnType[ch]; }
void ReadEvCurrentRatings(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif

  LFC(ch, EvMaxMinCurrents);
  EvMaxAmpsL1[ch]   = LR(ch, l_u8, EvMaxCurrentL1);
  EvMaxAmpsL2[ch]   = LR(ch, l_u8, EvMaxCurrentL2);
  EvMaxAmpsL3[ch]   = LR(ch, l_u8, EvMaxCurrentL3);
  EvMaxAmpsN[ch]    = LR(ch, l_u8, EvMaxCurrentN);
  EvMinAmpsL1[ch]   = LR(ch, l_u8, EvMinCurrentL1);
  EvMinAmpsL2[ch]   = LR(ch, l_u8, EvMinCurrentL2);
  EvMinAmpsL3[ch]   = LR(ch, l_u8, EvMinCurrentL3);
  two_wire_init[ch] = init_says_two_wire(SeMaxAmpsL2[ch], SeMaxAmpsL3[ch], EvMaxAmpsL2[ch], EvMaxAmpsL3[ch]);
  EvSelectedVer[ch] = LR(ch, l_u8, EvSelectedVersion_EvMaxMinCurrents);
}
void ReadEvStatus(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705
#endif
  LFC(ch, EvStatus);                                            // Don't forget to clear the flag or things go squirrely
  EvSelectedVer[ch] = LR(ch, l_u8, EvSelectedVersion_EvStatus); // There should be 4 identical signals in different frames, check all
  EvStatusVer[ch]   = LR(ch, l_u8, EvStatusVer_EvStatus);
  EvStatusInit[ch]  = LR(ch, l_u8, EvStatusInit_EvStatus);
  EvStatusOp[ch]    = LR(ch, l_u8, EvStatusOp_EvStatus);
  EvStatusFrame[ch] = Received; // No other frames use "Received" value, they use "Compatible" or "Incompatible" instead
}

#ifdef PWM_CHARGE_ENABLE
/* J3068 9.5.2.2, 5.3.1.4: PWM at Tpwm only if LIN communication fails, so not at an EV that has answered in this control sequence: LIN is established, and it has until Tver to choose */
bool lin_cp_se_may_use_pwm(uint8_t ch) { return (bool)!ev_answered[ch]; }
#endif

/* An EV controller that answers on LIN but has not been configured sends 0 for every limit in schedule Init: no SE can be compatible with that, and starting over does not help. It is judged only on
   all three limit frames of this control sequence, and only after they have shown 0 for SE_UNCONFIGURED_TIME, because an EV may send its values a little late. The SE then keeps its Error without
   using up its restarts, and says why on the console, once in a connection. When valid values come it starts over.
   An SE built with PWM charging leaves LIN instead and offers PWM until the connector is out: on a plain PWM pilot the same vehicle can charge. Not at an EV that lists protocol version 3 and not
   version 0, where J3068/1 4.2.2.1 rules PWM out. Returns TRUE when the SE has left LIN */
static uint32_t ev_zero_since[2];          /* 0: not all of them are 0, or not all have been read */
static bool ev_unconfigured[2], ev_unconfigured_said[2];

#ifdef PWM_CHARGE_ENABLE
static bool se_unconfigured_ev_pwm_p(uint8_t ch) { return (bool)(check_rcvd_pvers(ch, PVER_PWM) || !check_rcvd_pvers(ch, PVER_SLASH_1)); }
#endif

static bool limits_did_not_fit[2];         /* in this control sequence */
static uint8_t late_restarts[2];           /* restarts because limits that had not fitted came to fit, in this connection */
static bool limits_fit_p(uint8_t ch) { return (bool)(EvMaxVoltsFrame[ch] == Compatible && EvCurrentsFrame[ch] == Compatible && EvMinVoltsFrame[ch] == Compatible); }

static bool se_check_ev_configured(uint8_t ch) {
  if (EvMaxVoltsFrame[ch] == NotReceived || EvCurrentsFrame[ch] == NotReceived || EvMinVoltsFrame[ch] == NotReceived) return FALSE;
  if (EvMaxVoltsLL[ch] || EvMaxVoltsLN[ch] || EvMinVoltsLL[ch] || EvMinVoltsLN[ch] || EvMinAmpsL1[ch] || EvMinAmpsL2[ch] || EvMinAmpsL3[ch] || EvFrequencies[ch]) {
    ev_zero_since[ch]   = 0;
    ev_unconfigured[ch] = FALSE;
  } else if (!ev_zero_since[ch]) {
    ev_zero_since[ch] = GetCurrentRTITime() | 1U;
  } else if (!ev_unconfigured[ch] && (uint32_t)((GetCurrentRTITime() | 1U) - ev_zero_since[ch]) >= SE_UNCONFIGURED_TIME) {
    ev_unconfigured[ch] = TRUE;
    if (!ev_unconfigured_said[ch]) {
      ev_unconfigured_said[ch] = TRUE;
      PrintConsoleString(ch ? "EV ch B: " : "EV ch A: ", 0);
      PrintConsoleString("controller not configured, all its limits are 0\r\n", 0);
#ifdef PWM_CHARGE_ENABLE
      PrintConsoleString(se_unconfigured_ev_pwm_p(ch) ? "PWM: instead of LIN\r\n" : "PWM: not for an EV that lists version 3 without 0\r\n", 0);
#endif
    }
#ifdef PWM_CHARGE_ENABLE
    if (se_unconfigured_ev_pwm_p(ch)) {
      DetermineEvseState(ch, BSC_FAILED);
      return TRUE;
    }
#endif
  }
  return FALSE;
}

/* The energy management's setting is 0 A. On LIN the permission to supply (SeStatusOp) and the current limit (SeAvailableCurrentX) are two signals, so 0 A need not end the supply: while the contactor is
   closed the SE pauses, with 0 A on every contact, SeStatusOp = Permit_V and the contactor closed, for SE_ZERO_PAUSE at most. That is for a shortage that soon ends: 9.6.2.5 allows nothing below
   EvMinCurrentX while power is available. Then, when the EV draws current all the same (se_pause_load()), and at once when nothing is supplied yet, when the EV reports a fixed load (info code 0x25) or on PWM, where one pilot signal says both, it is an ordinary
   stop (9.7.5.1: zeros, Trampdown, Deny_V). A pause never closes the contactor. The setting counts as 0 A
   when every line contact is at 0, and when a contact that the SE supplies is at 0 and the EV needs current there (N goes by EvMinCurrentL1, as in the offer). Otherwise that contact is offered
   0 and the others their setting. The SE says why (Table 16, 0x19) and supplies again when the setting allows it (9.7.5.4). */
static bool setting_0[2];
static three_phase_currents_t setting_0_at[2];   /* the setting that made it so: it stays so while no minimum is known, as after a restart or in LIN sleep */

static bool needs_amps(l_u8 ev_min) { return (bool)(ev_min != 0U && ev_min < Error8bit); }

static bool setting_is_0(uint8_t ch) {
  three_phase_currents_t c = evse_state[ch].set_c;
  if (c.C1_L1 == 0U && c.C2_L2 == 0U && c.C3_L3 == 0U) return TRUE;
  if (EvMinAmpsL1[ch] == NotAvail_8bit && EvMinAmpsL2[ch] == NotAvail_8bit && EvMinAmpsL3[ch] == NotAvail_8bit) {
    return (bool)(setting_0[ch] && SchedulePicker[ch] != StartNull && SchedulePicker[ch] != RunNull && c.C1_L1 == setting_0_at[ch].C1_L1 && c.C2_L2 == setting_0_at[ch].C2_L2 &&
                  c.C3_L3 == setting_0_at[ch].C3_L3 && c.C4_N == setting_0_at[ch].C4_N);
  }
  return (bool)(((c.C1_L1 == 0U || c.C4_N == 0U) && needs_amps(EvMinAmpsL1[ch])) ||
                SP(((c.C2_L2 == 0U && SeMaxAmpsL2[ch] != 0U && needs_amps(EvMinAmpsL2[ch])) || (c.C3_L3 == 0U && SeMaxAmpsL3[ch] != 0U && needs_amps(EvMinAmpsL3[ch]))), FALSE));
}

bool se_setting_is_0_p(uint8_t ch) { return (bool)(setting_is_0(ch) || se_safety_is_0_p(ch) || se_coding_is_0_p(ch)); }

static bool pausing[2];
static uint32_t pause_since[2], load_since[2], load_last[2];   /* load_since: the first of the reports of a load that have come without a break; 0: none */

/* the SE may go on with its pause, or begin one: not again after a stop, whose setting is still the same */
static bool may_pause(uint8_t ch) {
#if SE_ZERO_PAUSE > 0
  return (bool)(se_supplies_on_lin_p(ch) && !check_remote_code(ch, EVINFOENTRY_LOAD_REQUIRES_EVMINCURRENTX));
#else
  (void)ch;
  return FALSE;
#endif
}

/* An EvPresentCurrents frame has come. An EV that reports a load of PAUSE_LOAD_A or more on a line contact in every frame for PAUSE_LOAD_TIME does not follow the 0 A: overcurrent (the recommendation in
   J3068 9.7.3.5: more than 1.3 A above an offer under 12 A). One frame without such a load, or TnoLIN without a frame, and the time starts again. Error and Not Available are no load: an EV that does not
   report cannot be judged here. This goes by the EV's own word; protection against overcurrent needs a meter in the product */
#define PAUSE_LOAD_A     3U                                /* the product may round up (lincp.h): 2 A may be 1.01 A */
#define PAUSE_LOAD_TIME  (31UL * RTI_TICKS_PER_SECOND / 5UL)   /* 6.2 s */
static bool is_load(l_u8 amps) { return (bool)(amps >= PAUSE_LOAD_A && amps <= 250U); }
static void se_pause_load(uint8_t ch) {
  uint32_t now = GetCurrentRTITime();
  if (!pausing[ch] || !(is_load(LR(ch, l_u8, EvPresentCurrentL1)) || is_load(LR(ch, l_u8, EvPresentCurrentL2)) || is_load(LR(ch, l_u8, EvPresentCurrentL3)))) {
    load_since[ch] = 0;
  } else if (!load_since[ch] || (uint32_t)(now - load_last[ch]) >= T_NOLIN) {
    load_since[ch] = now | 1U;
  } else if ((uint32_t)((now | 1U) - load_since[ch]) >= PAUSE_LOAD_TIME) {
    overcurrent[ch] = TRUE;
  }
  load_last[ch] = now;
}

/* Deny_V at once when the zeros have been out for Trampdown; after a shorter pause the ordinary stop counts it */
static void stop_after_the_zeros(uint8_t ch) {
  if (zeros_out_since[ch] && (uint32_t)((GetCurrentRTITime() | 1U) - zeros_out_since[ch]) >= T_RAMPDOWN) se_zeros_are_out(ch);
}

/* A safety limit of 0 A is no shortage that soon ends but a danger, such as a connector that is too hot: an ordinary stop at once, also out of a pause, and no supply until it is gone. The 0 A coding of a
   plug says the same, a thermal cut-out has opened (B.1.2.2, Table B1), but it is a reading: 0 A is offered at once, and it is a stop once it has lasted for Tglitch, so that a short disturbance is none
   (project decision, 2026-12-25). In every pass, so that the SE wakes the EV when it can supply again */
static void se_safety_check(uint8_t ch) {
  static bool stopped[2];
  static uint32_t coding_since[2];
  uint32_t now = GetCurrentRTITime() | 1U;
  bool zero = se_safety_is_0_p(ch);
  if (!se_coding_is_0_p(ch)) coding_since[ch] = 0;
  else if (!coding_since[ch]) coding_since[ch] = now;
  else if ((uint32_t)(now - coding_since[ch]) >= T_GLITCH) zero = TRUE;
  if (zero == stopped[ch]) return;
  stopped[ch] = zero;
  if (zero) {
    disable_desire_to_charge(ch, CHARGING_DISABLED_LIMIT_0);
    stop_after_the_zeros(ch);
  } else {
    enable_desire_to_charge(ch, CHARGING_DISABLED_LIMIT_0);
  }
}

static void se_setting_check(uint8_t ch) {
  bool zero = setting_is_0(ch);
  if (zero) setting_0_at[ch] = evse_state[ch].set_c;
  if (zero && pausing[ch]) {
    if (!may_pause(ch)) {                                      /* a fixed load, or the contactor has opened for another reason */
      pausing[ch] = FALSE;
      disable_desire_to_charge(ch, CHARGING_DISABLED_SETTING_0);
    } else if (overcurrent[ch] || (uint32_t)(GetCurrentRTITime() - pause_since[ch]) >= SE_ZERO_PAUSE) {
      pausing[ch] = FALSE;
      disable_desire_to_charge(ch, CHARGING_DISABLED_SETTING_0);
      stop_after_the_zeros(ch);
      if (overcurrent[ch]) (void)set_info_code(ch, SEINFOENTRY_OVERCURRENT);
    }
  }
  if (zero == setting_0[ch]) return;
  setting_0[ch] = zero;
  pausing[ch] = (bool)(zero && may_pause(ch));
  load_since[ch] = 0;
  if (zero) {
    pause_since[ch] = GetCurrentRTITime();
    if (!pausing[ch]) disable_desire_to_charge(ch, CHARGING_DISABLED_SETTING_0);
    (void)set_priority_info_code(ch, SEINFOENTRY_EMS_CHARGING_DELAYED);
  } else {
    enable_desire_to_charge(ch, CHARGING_DISABLED_SETTING_0);
    (void)clear_info_code(ch, SEINFOENTRY_EMS_CHARGING_DELAYED);
    if (overcurrent[ch]) (void)clear_info_code(ch, SEINFOENTRY_OVERCURRENT);
    overcurrent[ch] = FALSE;
  }
}

void DetermineLINCPState(uint8_t ch, SCHEDULE_PICKER_EVENTS SchedulePickerMessage) {
  bool list_out = ver_list_sent[ch];   /* before this pass; an EvInfoList seen together with the first SeVersionList is older than that */
  //PrintConsoleHex(SchedulePicker);
  //PrintConsoleString("$\r\n",0);
  if (SchedulePickerMessage == startLIN) {
    SchedulePicker[ch] = StartVer;
    //my_peer.valid_p = 0;
  } else if (SchedulePickerMessage == stopLIN) {
    SchedulePicker[ch] = StartNull; //else if (SchedulePickerMessage == continueLin), no action needed.
    //my_peer.valid_p = 0;
  }
  se_safety_check(ch);
  se_setting_check(ch);
  if (SchedulePicker[ch] == RunVer && !ver_list_sent[ch]) {   /* an answer that was on its way at the restart does not count in the new sequence, only what follows its first SeVersionList. When both
                                                                 came since the last pass their order is not known: an answer without a choice can do no harm, one with a choice is not used */
    ver_list_sent[ch] = (bool)(LFT(ch, SeVersionList) != 0);
    if (!ver_list_sent[ch] || LR(ch, l_u8, EvSelectedVersion_EvVersionList) != NotAvail_8bit) LFC(ch, EvVersionList);
  }
  /* J3068 10.1.1.2: EvAwake as the EV's frames of this control sequence carry it, in every schedule */
  if (SchedulePicker[ch] == RunVer && LFT(ch, EvVersionList)) {
    se_sleep_note_ev_awake(ch, (bool)(LR(ch, l_u8, EvAwake_EvVersionList) != 0));
    if (LR(ch, l_u8, EvStatusVer_EvVersionList) == Error2bit) se_sleep_note_error(ch);
  } else if ((SchedulePicker[ch] == RunInit || SchedulePicker[ch] == RunOp) && LFT(ch, EvStatus)) {
    se_sleep_note_ev_awake(ch, (bool)(LR(ch, l_u8, EvAwake_EvStatus) != 0));
    if (LR(ch, l_u8, EvStatusVer_EvStatus) == Error2bit || LR(ch, l_u8, EvStatusInit_EvStatus) == Error2bit) se_sleep_note_error(ch);
  }
  if ((SchedulePicker[ch] == RunVer || SchedulePicker[ch] == RunInit || SchedulePicker[ch] == RunOp) && se_sleep_due(ch)) SchedulePicker[ch] = StartSleep;

  /* At CP level 0 the SE waits for the pilot (project decisions, 2026-12-24, on 10.8.3.1 and 10.7.2.2): a restart, whatever its reason, is put off until CP is back, and then comes at once */
  if (SchedulePicker[ch] == StartVer && se_cp_level_0_p(ch)) return;
  switch (SchedulePicker[ch]) //done with async messages, continue normal operation
  {
    case StartNull:
      unschedule(op_timeout(ch));   /* no control sequence: no TnoLIN (J3068 10.7.2 applies to a running sequence) */
      unschedule(ver_hold(ch));
      InitializeLINvariables(ch);
      init_restarts[ch] = 0;
      late_restarts[ch] = 0;
      init_error_since[ch] = 0;
      ev_unconfigured[ch] = FALSE;
      ev_unconfigured_said[ch] = FALSE;
      se_sleep_unplugged(ch);
      lin_Restart[ch] = FALSE;  //disconnect means this is not a restart
      ver_Restart[ch] = FALSE;
      mcu_Restart[ch] = FALSE;
      pwr_Restart[ch] = FALSE;
      int_Restart[ch] = FALSE;
      StartScheduleNull(ch);
      SchedulePicker[ch] = RunNull;
      break;
    case RunNull: // Do nothing: the wake-up code handles wake up
      break;
    case StartVer:
      /* J3068 9.4.1.2: a new control sequence. Tver runs from the first header of this Ver schedule (10.3.2.1; project decision, 2026-12-06), and a
         Tinit of an earlier sequence does not. TnoLIN (10.7.2.2) is not armed here: it applies once the SE has read valid values from the EV in this
         control sequence (project decision, 2026-12-20), so the EV's first response arms it and every later one rearms it, in every phase. An EV that
         never answers gets SeStatusVer = Error at Tver (10.3.2.1), not a restart. */
      schedule_and_reset(T_VER, version_timeout(ch), NULL);
      unschedule(init_timeout(ch));
      unschedule(op_timeout(ch));
      unschedule(ver_hold(ch));
      se_sleep_init(ch);
      LFC(ch, EvVersionList);   /* 9.4.1.2, 9.5.2.3: the new selection acts on the EV's frames of this schedule only, not on one read before the restart */
      LFC(ch, EvStatus);
      init_error_since[ch] = 0;
      ev_zero_since[ch] = 0;
      ev_unconfigured[ch] = FALSE;
      limits_did_not_fit[ch] = FALSE;
      fault_error[ch] = FALSE;
      ver_list_sent[ch] = FALSE;
      ev_answered[ch] = FALSE;
      pwm_lists[ch] = 0;
#ifdef PWM_CHARGE_ENABLE
      se_pwm_timer_start(ch);
#endif
      LFC(ch, SeVersionList);
      InitializeLINvariables(ch); // reinit if a restart
      clear_all_info_codes(ch); // Clear any info codes from a previous connection
      if (setting_0[ch]) (void)set_priority_info_code(ch, SEINFOENTRY_EMS_CHARGING_DELAYED);   /* still so */
      if (overcurrent[ch]) (void)set_info_code(ch, SEINFOENTRY_OVERCURRENT);
      if (lin_Restart[ch])  {
        (void)set_priority_info_code(ch, SEINFOENTRY_NO_LIN);
        lin_Restart[ch] = FALSE;
      }
      if (ver_Restart[ch])  {
        (void)set_priority_info_code(ch, SEINFOENTRY_VERSION_RESTART);
        ver_Restart[ch] = FALSE;
      }
      if (mcu_Restart[ch] || mcu_reset_pending[ch])  {
        (void)set_priority_info_code(ch, SEINFOENTRY_MCU_RESET_RESTART);
        mcu_Restart[ch] = FALSE;
        mcu_reset_pending[ch] = FALSE;
      }
      if (pwr_Restart[ch])  {
        (void)set_priority_info_code(ch, SEINFOENTRY_POWER_FAULT_RESTART);
        pwr_Restart[ch] = FALSE;
      }
      if (int_Restart[ch])  {
        (void)set_priority_info_code(ch, SEINFOENTRY_INT_FAULT_RESTART);
        int_Restart[ch] = FALSE;
      }
      info_codes_new_start(ch);
      StartScheduleVer(ch);
      SchedulePicker[ch] = RunVer; // Will run next time through this loop
      break;
    case RunVer:                  // Ver schedule running, now service the signals
#ifdef PWM_CHARGE_ENABLE
      if (pwm_lists[ch]) {        /* 9.5.4.1: SeSelectedVersion = 0 goes out for at least one cycle of schedule Ver. The first list may have been on its way before the choice: after the third the schedule stops */
        if (LFT(ch, SeVersionList) && ++pwm_lists[ch] > 3U) {
          PrintConsoleString("PWM: the EV has chosen version 0\r\n", 0);
          DetermineEvseState(ch, BSC_FAILED);
          return;
        }
        LFC(ch, EvVersionList);
        break;
      }
#endif
      if (LFT(ch, EvVersionList)) // If EV is responding, process Version signals, otherwise wait for wakeup
      {
        schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);   /* J3068 10.7.2.2: a response */
        ev_answered[ch] = TRUE;
        ReadEvVersionListSignals(ch);
        /* 9.5.2.1 (with the project decision of 2026-11-25: EvStatusVer = Complete with a chosen version is accepted in place of Incomplete):
           the EV's own Init and Op statuses must be at their start values. */
        if (!((EvStatusVer[ch] == Incomplete || EvCommVer[ch] != NotAvail_8bit) && EvStatusInit[ch] == Incomplete && EvStatusOp[ch] == Deny_V)) {
          PrintConsoleString("Incorrect EV Status, V:" ,0);
          PrintConsoleHex(EvStatusVer[ch]);
          PrintConsoleString(" I:",0);
          PrintConsoleHex(EvStatusInit[ch]);
          PrintConsoleString(" O:",0);
          PrintConsoleHex(EvStatusOp[ch]);
          PrintConsoleString("\r\n",0);
          /* 9.5.2.1 (project decision, 2026-12-20): other EV statuses are no failure yet; the SE waits, and only Tver running out (version_timeout,
             10.3.2.1) writes SeStatusVer = Error. The EV may still reach its start values within Tver. */
        } else {
          if(!rcv_protocol_version_page(ch)) pvers_rcvd[ch] = TRUE;
          if (pvers_rcvd[ch]) {                      // We have the EV support list
            if (check_pver_supported(EvCommVer[ch])) // EV picked a supported version
            {
              /* 9.5.2.3: the SE completes only once it reads EvStatusVer = Complete. It returns a choice that it supports before that, with its own status still Incomplete: an EV may wait to
                 see its choice in SeSelectedVersion before it writes Complete, as version 1's EV does. The SE follows an EV that changes its choice meanwhile (project decision, 2026-12-24). */
              if (SeStatusVer[ch] == Error2bit) {
                SeCommVer[ch] = NotAvail_8bit;
                /* J3068 10.3.2.1, 9.5.2.4: an Error this sequence has written is not turned into Complete, and an EV that completes late does not shorten its time; the SE restarts after
                   the hold time (below) and completes in the new sequence */
              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {
                SeCommVer[ch] = EvCommVer[ch]; // SE accepts EV's choice
                //LW(ch,l_u8,SeInfoEntry1,NotAvail_8bit); // Clear any info code that might have been set previously
                //LW(ch,l_u8,SeInfoEntry2,NotAvail_8bit);
                SeStatusVer[ch] = Complete;
                if (EvCommVer[ch] == PVER_PWM) {   /* 9.5.2.5 */
                  pwm_lists[ch] = 1;
                  unschedule(version_timeout(ch));
                } else {
                  SchedulePicker[ch] = StartInit; // Signal transition to Init schedule, which happens next time through this loop
                }
                // DetermineEvseStateA(BSC_ESTABLISHED); // Tells the supervior system that LIN Baseband Communication has been established (it does not determine whether it has, we just did that so it is misnamed)
              } else {
                SeCommVer[ch] = (EvStatusVer[ch] == Incomplete && !charging_fault_p(ch)) ? EvCommVer[ch] : NotAvail_8bit;
              }
            } else // EvCommVer must be either NotAvailable, Error, or invalid version
            {
              SeCommVer[ch]   = NotAvail_8bit;
              if (SeStatusVer[ch] != Error2bit) SeStatusVer[ch] = Incomplete;                                      // Assumption to be refined below (a Tver time-out's Error stays, 10.3.2.1)
              if ((EvCommVer[ch] != NotAvail_8bit && EvCommVer[ch] != Error8bit) || (EvStatusVer[ch] == Complete)) // An invalid version was chosen  OR  EV signaled complete too soon
              {
                SeStatusVer[ch] = Error2bit;
                (void)set_priority_info_code(ch, SEINFOENTRY_VERSION_FAILS);
              } else // EvCommVer = NotAvailable or Error
              {
                (void)clear_info_code(ch, SEINFOENTRY_VERSION_FAILS);
              }
            }
          }
        }
      }             // End of "if LFT(ch,EvVersionList)"   IE end of processing Version schedule signals
      if (charging_fault_p(ch) && SchedulePicker[ch] == RunVer) {   /* 10.8.2.1: an internal fault. Its Error stays for as long as the fault lasts, then the SE starts over */
        SeStatusVer[ch] = Error2bit;
        fault_error[ch] = TRUE;
        unschedule(version_timeout(ch));
        unschedule(ver_hold(ch));
      } else if (fault_error[ch] && SchedulePicker[ch] == RunVer) {
        int_Restart[ch] = TRUE;
        SchedulePicker[ch] = StartVer;
      } else if (SeStatusVer[ch] == Error2bit && SchedulePicker[ch] == RunVer) {
        schedule_if_unscheduled(T_VER_HOLD, ver_hold(ch), NULL);   /* 10.3.2.1: the Error holds for a limited time, then a restart (project decision, 2026-12-21) */
      }
      /* J3068 10.3.2.1: the statuses go out on every pass, so an Error that Tver wrote is on the wire while the EV is silent too */
      WriteSeVersion(ch);
      WriteSeStatus(ch);
      break;        // End of case RunVer
    case StartInit: // Triggers change to Initialization schedule
      unschedule(version_timeout(ch));
      schedule_if_unscheduled(T_INIT, init_timeout(ch), NULL);
      StartScheduleInit(ch);
      SchedulePicker[ch] = RunInit;
      DetermineEvseState(ch, BSC_ESTABLISHED); // This should move up to Ver right before it exits
      //Clear any Restart fault codes once we reach Init, but not before the SeInfoList has carried them once (a short Ver schedule may have had no list slot).  Not all of these can be set with the current code
      clear_info_code_when_sent(ch, SEINFOENTRY_NO_LIN);
      clear_info_code_when_sent(ch, SEINFOENTRY_VERSION_RESTART);
      //(void)clear_info_code(ch, SEINFOENTRY_BIT_RATE_RESTART);    //Skip this as we don't support different bit rates
      clear_info_code_when_sent(ch, SEINFOENTRY_MCU_RESET_RESTART);
      clear_info_code_when_sent(ch, SEINFOENTRY_POWER_FAULT_RESTART);
      clear_info_code_when_sent(ch, SEINFOENTRY_INT_FAULT_RESTART);
      break;
    case RunInit:
      //This will cause resets if STATE_E is detected during dominate transmit
      /*if ((PilotA_Voltage != STATE_B) && (PilotA_Voltage != STATE_C))
        { SchedulePicker = StartVer;         // Used to be StartNull before the wake-up code was merged
        }  */
      if (LFT(ch, EvStatus) || LFT(ch, EvMaxVoltages) || LFT(ch, EvMaxMinCurrents) || LFT(ch, EvMinVoltages)) {
        schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);   /* J3068 10.7.2.2: a response */
      }
      if (LFT(ch, EvStatus)) // Check for EV reboot and check for premature "Complete" from EV
      {
        ReadEvStatus(ch);
        if ((SeCommVer[ch] != EvSelectedVer[ch]) || (EvStatusVer[ch] != Complete)) {
          SchedulePicker[ch] = StartVer; // Restart if any EvSelectedVersion signal that has arrived has changed: add EvVer 12? Not required to read it otherwise...
        }
        if (((EvStatusInit[ch] == Complete) || !voltage_in_common(SeNomVoltsLN[ch], EvMaxVoltsLN[ch], SeNomVoltsLL[ch], EvMaxVoltsLL[ch])) && (SeStatusInit[ch] == Error2bit)) {
          (void)set_priority_info_code(ch, SEINFOENTRY_INITIALIZATION_FAILS);
        } else {
          (void)clear_info_code(ch, SEINFOENTRY_INITIALIZATION_FAILS); // Clear Se Info Code, this does not clear if it is the last error to clear, that is done below
        }
      }
      if (LFT(ch, EvMaxVoltages)) {
        ReadEvMaxVoltsAndFreq(ch);
        EvMaxVoltsFrame[ch] = Compatible; //  Starting assumption to be changed below if needed
        if (!( ((EvMaxVoltsLL[ch] == NotAvail_16bit) || (SeNomVoltsLL[ch] == NotAvail_16bit) || ((EvMaxVoltsLL[ch] <= MaxValidVoltage) && (EvMaxVoltsLL[ch] >= SeNomVoltsLL[ch]))) && 
               ((EvMaxVoltsLN[ch] == NotAvail_16bit) || (SeNomVoltsLN[ch] == NotAvail_16bit) || ((EvMaxVoltsLN[ch] <= MaxValidVoltage) && (EvMaxVoltsLN[ch] >= SeNomVoltsLN[ch]))) )) {
          EvMaxVoltsFrame[ch] = Incompatible;                                       // Voltage too high
          (void)set_priority_info_code(ch, SEINFOENTRY_AVAILABLE_VOLTAGE_TOO_HIGH); // Info code meaning Supply Voltage Too High for EV
        } else if (!voltage_in_common(SeNomVoltsLN[ch], EvMaxVoltsLN[ch], SeNomVoltsLL[ch], EvMaxVoltsLL[ch])) {   /* 9.6.2.3, first term */
          EvMaxVoltsFrame[ch] = Incompatible;
          (void)set_priority_info_code(ch, SEINFOENTRY_INITIALIZATION_FAILS);   //No code says more
        } else {
          (void)clear_info_code(ch, SEINFOENTRY_AVAILABLE_VOLTAGE_TOO_HIGH);
        }
        if ((EvFrequencies[ch] == NotAvail_8bit) || (SeFrequency[ch] == NotAvail_8bit) || !(EvFrequencies[ch] & SeFrequency[ch] & 0x07U)) {   /* 9.6.2.3, 8.3.3: one defined bit in common is enough */
          EvMaxVoltsFrame[ch] = Incompatible;                               // Will this get fooled if both EvFrequenices and SeFrequency = 0xFF?  Might need another check.
          (void)set_priority_info_code(ch, SEINFOENTRY_FREQUENCY_MISMATCH); // Info code meaning Power Frequency Not Supported by EV
        } else {
          (void)clear_info_code(ch, SEINFOENTRY_FREQUENCY_MISMATCH); // Clear the info code
        }
      }
      if (LFT(ch, EvMaxMinCurrents)) {
        ReadEvCurrentRatings(ch);
        if (((EvMinAmpsL1[ch] != NotAvail_8bit) && (EvMinAmpsL1[ch] > SeMaxAmpsL1[ch])) || 
            ((EvMinAmpsL2[ch] != NotAvail_8bit) && (SeMaxAmpsL2[ch] != 0) && (EvMinAmpsL2[ch] > SeMaxAmpsL2[ch])) || 
            ((EvMinAmpsL3[ch] != NotAvail_8bit) && (SeMaxAmpsL3[ch] != 0) && (EvMinAmpsL3[ch] > SeMaxAmpsL3[ch]))) // Current too low (9.6.2.3: contacts the SE does not provide are not compared)
        {
          EvCurrentsFrame[ch] = Incompatible;
          (void)set_priority_info_code(ch, SEINFOENTRY_AVAILABLE_CURRENT_TOO_LOW); // Info code meaning Minimum available current is too low
        }                                                                          // Need to check for NotAvailable values as well because that looks like a high current, and would fail just because the EV is not three phase
        else {
          EvCurrentsFrame[ch] = Compatible;
          (void)clear_info_code(ch, SEINFOENTRY_AVAILABLE_CURRENT_TOO_LOW); // Clear the info code
        }
      }
      if (LFT(ch, EvMinVoltages)) {
        ReadEvMinVolts(ch);
        if (((EvMinVoltsLL[ch] != NotAvail_16bit) && (SeNomVoltsLL[ch] != NotAvail_16bit) && (EvMinVoltsLL[ch] > SeNomVoltsLL[ch])) ||
            ((EvMinVoltsLN[ch] != NotAvail_16bit) && (SeNomVoltsLN[ch] != NotAvail_16bit) && (EvMinVoltsLN[ch] > SeNomVoltsLN[ch]))) {   /* 9.6.2.3: a side that is Not Available is not compared, on one or on both voltages */
          EvMinVoltsFrame[ch] = Incompatible;
          (void)set_priority_info_code(ch, SEINFOENTRY_AVAILABLE_VOLTAGE_TOO_LOW); // Info code meaning Supply Voltage Too Low for EV
        } else {
          EvMinVoltsFrame[ch] = Compatible;
          (void)clear_info_code(ch, SEINFOENTRY_AVAILABLE_VOLTAGE_TOO_LOW);
        }
      }
      if (SchedulePicker[ch] == StartVer) {
        /* J3068 10.2.1.3: a restart noted above (the EV's version or status changed) is not overridden by the move to Op in the same pass */
      } else if (charging_fault_p(ch)) {
        SeStatusInit[ch] = Error2bit;                                      /* 10.8.2.1: an internal fault, with the contactor open */
        fault_error[ch] = TRUE;
        unschedule(init_timeout(ch));
      } else if (fault_error[ch]) {                                        /* it is gone: a restart that does not count as one after a failed Initialization */
        int_Restart[ch] = TRUE;
        SchedulePicker[ch] = StartVer;
      } else if (SeStatusInit[ch] == Error2bit) {
        /* 10.4.2.1: an Error this sequence has written is not turned into Complete (9.6.2.6 has no way back either); the SE restarts after the hold time, below */
      } else if ((EvMaxVoltsFrame[ch] == Compatible) && (EvCurrentsFrame[ch] == Compatible) && (EvMinVoltsFrame[ch] == Compatible) && (EvStatusInit[ch] == Complete)) // 9.6.2.3: all EV Init frames read AND EvStatusInit = Complete read
      {
        SeStatusInit[ch] = Complete;
        if (EvStatusInit[ch] == Complete) {
          (void)clear_info_code(ch, SEINFOENTRY_INITIALIZATION_FAILS); // Clear Se Info Code if any. this clears when an incompatibility clears while EvStatsInit == Complete, which is obscure
          SchedulePicker[ch] = StartOp;                                // Next time through loop, trigger the Operation schedule
        }
      } else if ((EvMaxVoltsFrame[ch] == Incompatible) || (EvCurrentsFrame[ch] == Incompatible) || (EvMinVoltsFrame[ch] == Incompatible)) {
        SeStatusInit[ch] = Error2bit;
      }
      if (se_check_ev_configured(ch)) return;
      if (SeStatusInit[ch] != Error2bit || charging_fault_p(ch)) {
        init_error_since[ch] = 0;                                          /* a fault holds its Error for as long as it lasts */
      } else if (!init_error_since[ch]) {
        init_error_since[ch] = GetCurrentRTITime() | 1U;
      } else if ((SchedulePicker[ch] == RunInit) && !ev_unconfigured[ch] && (init_restarts[ch] < SE_RESTART_RETRIES) && ((uint32_t)((GetCurrentRTITime() | 1U) - init_error_since[ch]) >= T_INIT_HOLD)) {
        init_restarts[ch]++;
        ver_Restart[ch] = TRUE;
        SchedulePicker[ch] = StartVer;                                     /* 10.2.2, 9.4.1.2 */
      } else if ((SchedulePicker[ch] == RunInit) && limits_did_not_fit[ch] && limits_fit_p(ch) && (late_restarts[ch] < SE_RESTART_RETRIES) && ((uint32_t)((GetCurrentRTITime() | 1U) - init_error_since[ch]) >= T_INIT_HOLD)) {
        ver_Restart[ch] = TRUE;                                            /* the restarts are used up, but the EV has changed its limits, and they fit now: once more for each such change, a limited number of times (10.4.2) */
        late_restarts[ch]++;
        SchedulePicker[ch] = StartVer;
      }
      if (EvMaxVoltsFrame[ch] == Incompatible || EvCurrentsFrame[ch] == Incompatible || EvMinVoltsFrame[ch] == Incompatible) limits_did_not_fit[ch] = TRUE;
      WriteSeStatus(ch);

      break;      // End of case RunInit
    case StartOp: // Triggers change to Op schedule
      init_restarts[ch] = 0;
      late_restarts[ch] = 0;
      unschedule(init_timeout(ch));
      StartScheduleOp(ch);
      SchedulePicker[ch] = RunOp;
      break;
    case RunOp:
      if (LFT(ch, SeStatus)) {                  /* 9.7.5.1: Trampdown counts from the frame that carried SeAvailableCurrentX = 0 */
        LFC(ch, SeStatus);
        if (rampdown_zero_written[ch]) {
          if (!zeros_out_since[ch]) zeros_out_since[ch] = GetCurrentRTITime() | 1U;
          se_rampdown_zero_sent(ch);
        }
        if (fault_deny[ch] == DENY_WRITTEN) { fault_deny[ch] = DENY_SENT; fault_deny_at[ch] = GetCurrentRTITime(); }
      }
      SeStatusOp[ch] = (se_supply_permitted_p(ch) && (se_contactor_closed_p(ch) || Pilot_Voltage[ch] == STATE_B || Pilot_Voltage[ch] == STATE_C)) ? Permit_V : Deny_V;   /* 9.7.5, 10.8.3.1, 10.8.4.1: Permit_V only while the SE is willing to supply (or ramps down, 9.7.5.1) and CP is at level 9 or 6. While the contactor is closed the CP level alone does not take it back: a level that stays wrong opens the contactor after Tglitch (9.7.2.6, pilot.c), and Deny_V goes out with that */
      /* 10.8.2.1, 10.8.2.2: an internal fault. The supply is interrupted first, which includes Deny_V on the wire (9.7.5); then the status is Error for as long as the fault lasts */
      if (!charging_fault_p(ch) || se_contactor_closed_p(ch)) {
        fault_deny[ch] = DENY_TO_SEND;
      } else if (fault_deny[ch] == DENY_SENT && (Pilot_Voltage[ch] == STATE_B || (uint32_t)(GetCurrentRTITime() - fault_deny_at[ch]) >= T_SEOPEN)) {
        SeStatusOp[ch] = Error2bit;                    /* once S2 is open: the EV opens it on Deny_V (9.7.5.2) */
      } else {
        SeStatusOp[ch] = Deny_V;
        if (fault_deny[ch] == DENY_TO_SEND) { fault_deny[ch] = DENY_WRITTEN; }
      }
      LW(ch, l_u8, SeStatusOp, SeStatusOp[ch]); // Need to clear this on timeout?
      if (LFT(ch, EvStatus))                    // Check for EV reboot
      {
        schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);
        ReadEvStatus(ch);
        if (((SeCommVer[ch] != EvSelectedVer[ch]) || (EvStatusVer[ch] != Complete) || (EvStatusInit[ch] != Complete)) && !se_waits_for_pilot_p(ch)) {   /* at CP level 0 the SE waits for the pilot, and starts over then (10.8.3.1) */
          SchedulePicker[ch] = StartVer; // Restart if EvSelectedVersion or EvStatus has changed
        }
        LINPermitVoltage[ch] = (LR(ch, l_u8, EvStatusOp_EvStatus) == Permit_V); // = 1 when contactor closure is allowed
        se_fixed_load_check(ch);
        if (se_ramping_down_p(ch) || pausing[ch]) {   /* 9.7.5.1: every SeAvailableCurrentX = 0 for Trampdown before Deny_V */
          LW(ch, l_u8, SeAvailableCurrentL1, 0);
          LW(ch, l_u8, SeAvailableCurrentL2, SP(0, NotAvail_8bit));
          LW(ch, l_u8, SeAvailableCurrentL3, SP(0, NotAvail_8bit));
          LW(ch, l_u8, SeAvailableCurrentN, 0);
          if (!rampdown_zero_written[ch]) {     /* a SeStatus flag from before these writes does not count */
            LFC(ch, SeStatus);
            rampdown_zero_written[ch] = TRUE;
          }
        } else {
          rampdown_zero_written[ch] = FALSE;
          zeros_out_since[ch] = 0;
          write_offer(ch);
        }
      }
      break;
    case StartSleep:                /* J3068 10.1.1.2: the schedule stops and the go-to-sleep command goes out, once */
      unschedule(op_timeout(ch));   /* no timer of the control sequence runs while the SE sleeps: no responses are due */
      unschedule(ver_hold(ch));
      unschedule(version_timeout(ch));
      unschedule(init_timeout(ch));
      LINPermitVoltage[ch] = Deny_V;
      se_sleep_begin(ch);
      StartScheduleSleep(ch);
      SchedulePicker[ch] = RunSleep;
      break;
    case RunSleep:
      switch (se_sleep_service(ch)) {
        case SE_SLEEP_ENTERED:
          StartScheduleNull(ch);
          InitializeLINvariables(ch);   /* every signal at its start value */
          SchedulePicker[ch] = RunSleep;
          break;
        case SE_SLEEP_START_VER:        /* 10.1.2.2, 10.1.3.1 */
          SchedulePicker[ch] = StartVer;
          break;
        default:
          break;
      }
      break;
    default:
      (void)0;    //make clang happy

  } // End of switch SchedulePicker

  if (SchedulePicker[ch] == RunVer || SchedulePicker[ch] == RunInit || SchedulePicker[ch] == RunOp) {   /* 10.7.2.1, 10.7.2.2: TnoLIN counts from the last response of the EV, whichever frame */
    /* a frame of the control sequence before may still have come in after the restart. Only one that this sequence has asked for is a response in it: these but EvInfoList are in schedule Op only */
    bool in_op = (bool)(SchedulePicker[ch] == RunOp);
    bool ev_responded = (bool)((LFT(ch, EvInfoList) && list_out && ver_list_sent[ch]) || (in_op && (LFT(ch, EvID) || LFT(ch, EvJ3072))));   /* cleared by their handlers below */
    if (LFT(ch, EvPresentCurrents)) { LFC(ch, EvPresentCurrents); if (in_op) { ev_responded = TRUE; se_pause_load(ch); } }
    if (LFT(ch, EvModeCtrl)) { LFC(ch, EvModeCtrl); if (in_op) ev_responded = TRUE; }   /* no handler reads it */
    if (ev_responded) schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);
  }
  info_code_pages(ch);
  if (LFT(ch, EvInfoList)) {
    rcv_info_code_page(ch);
  }

  if (LFT(ch, SeVersionList)) {
    xmit_protocol_version_page(ch);
  }

  /* the paged exchanges are in schedule Op only. A page that was still on its way when the control sequence started over must not move the new exchange past its control page */
  if (LFT(ch, SeID)) {
    if (SchedulePicker[ch] == RunOp) on_id_frame_xmit(ch);
    LFC(ch, SeID);
  }
  if (LFT(ch, EvID)) {
    if (SchedulePicker[ch] == RunOp) on_id_frame_receipt(ch);
    LFC(ch, EvID);
  }

  if (LFT(ch, SeJ3072)) {
    if (SchedulePicker[ch] == RunOp) on_j3072_frame_xmit(ch);
    LFC(ch, SeJ3072);
  }
  if (LFT(ch, EvJ3072)) {
    if (SchedulePicker[ch] == RunOp) on_j3072_frame_receipt(ch);
    LFC(ch, EvJ3072);
  }
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C12056 //debug info incorrect because of optimization or inline assembler
#endif
} // End of DetermineLINCPState (which is not all it does)

/**********************************************************
************************SE_CONFIG>*************************
***********************************************************/

#endif

void InitializeLINCP(void) {
  (void)l_sys_init();
  (void)l_ifc_init(LI0);
  InitializeLINvariables(A);
#ifndef CH_A_ONLY
  (void)l_ifc_init(LI1);
  InitializeLINvariables(B);
#endif
}

