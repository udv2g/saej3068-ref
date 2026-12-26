/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/pilot.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lincp_platform.h"
#include "pilot.h"
#include "lin_sleep.h"
#include "lincp_defs.h"
#include "scheduler.h"
#include "config.h"
#include "console.h"
#include "globals.h"
#include "lock.h"
#include "serialCmds.h"
#include "adc_constants.h"
#include "info_codes.h"
#include "info_code_handler.h"

#ifdef LIN_CHARGE_ENABLE
#include "lin-cp.h"

//static st_station_t station_status_struct;
//static st_vehicle_t vehicle_status_struct;
#endif

/*******************************************************
 * File Scope variables
 ********************************************************/

//volatile uint8_t COMM_MODE;

static volatile uint8_t inhibit_StateB2[2];

static EV_STATE Ev_State[2]; //starts at EV_F1 (ensure known state when in opposite mode): pilot_data_init()
static EVSE_STATE Evse_State[2] = {EVSE_A0, EVSE_A0};

//volatile uint16_t ev_pilot_first_rising, ev_pilot_second_rising, ev_pilot_first_falling, ev_pilot_period_time, ev_pilot_duty_cycle_time;
//volatile BOOL pilot_in_range, PWM_present;
//static volatile bool pilotA_in_range, PWMA_present, PWMA_5duty;
//static volatile bool pilotB_in_range, PWMB_present, PWMB_5duty;

//volatile bool main_powergood;

static volatile bool prox_safe_to_energize[2];

//static volatile int16_t NSSDigitalTimeout;
//static volatile int16_t TimeoutCount;

static volatile uint8_t EVSEProxSmart = 0; //does this need to be a variable?
static volatile uint8_t EVSEProxMode;
static volatile uint16_t ProxSum;
static volatile uint16_t ProxSumCount;
static volatile uint8_t EVSEProxValueMin;
static volatile uint8_t EVSEProxValueMax;
static volatile CHARGE_CONTROL charge_control[2];

static filter_t prox_voltage_filter[2];
//BOOL prox_filter_initialized_p = 0;

static filter_t pilot_voltage_filter[2];
static uint8_t pilot_samples[2];   /* samples added since start-up (to 255): the filter starts as zeros, which read as CP level 12 */
static filter_t pilot_voltage_neg_filter[2];
static filter_t pilot_period_filter[2];


//static uint8_t _send_status_message_p;
//static uint8_t _timeout_enabled_p;
//static uint8_t _status_message_received_p; //maybe not needed?

/*******************************************************
 * Initialization
 ********************************************************/

#ifdef EV_CONFIG
static uint8_t ev_present_a[2][4];  /* the load current: L1, L2, L3, N; 255: not known */
#endif

void pilot_init(void) {
#ifdef EV_CONFIG
  uint8_t i;
  for (i = 0; i < 4U; i++) { ev_present_a[A][i] = 255U; ev_present_a[B][i] = 255U; }   /* not known */
#endif
  inhibit_StateB2[A] = NOT_INHIBITED;
  inhibit_StateB2[B] = NOT_INHIBITED;
  //hold_StateB0 = NOT_HELD;

  LINPermitVoltage[A] = 0;
  LINPermitVoltage[B] = 0;

  ResetEVSEProxMode();

  //COMM_MODE = COMM_UNINIT;   // default

  //evse_init(&evse_state);
  //EVSE_duty = amps2duty(EVSE_DEFAULT_C);

  //ev_pilot_first_rising = ev_pilot_second_rising = ev_pilot_first_falling = ev_pilot_period_time = ev_pilot_duty_cycle_time = 0;

  // Zero out all the variables
  charge_control[A] = CHARGING_ENABLED;
  charge_control[B] = CHARGING_ENABLED;

  //if (!prox_filter_initialized_p) {
  filter_init(&prox_voltage_filter[A], FILTER_SIZE);
  filter_init(&prox_voltage_filter[B], FILTER_SIZE);
  //}
  filter_init(&pilot_voltage_filter[A], FILTER_SIZE);
  filter_init(&pilot_voltage_filter[B], FILTER_SIZE);
  filter_init(&pilot_voltage_neg_filter[A], FILTER_SIZE);
  filter_init(&pilot_voltage_neg_filter[B], FILTER_SIZE);
  filter_init(&pilot_period_filter[A], FILTER_SIZE);
  filter_init(&pilot_period_filter[B], FILTER_SIZE);

  //RTM FIXME
  //filter_init(&main_powergood_filter, FILTER_SIZE);
  //hardcode to 1
  //main_powergood = 1;

  //init_communication_structs();

  //NSSDigitalTimeout = 2000;   //default timeout
  //defaultBaudRate = CAN500KBAUD; //default rate

#ifdef EV_CONFIG
  ev_max_c[A].pwm   = 0;
  ev_max_c[A].C1_L1 = 0;
  ev_max_c[A].C2_L2 = 0;
  ev_max_c[A].C3_L3 = 0;
  ev_max_c[A].C4_N  = 0;
  ev_max_c[B]       = ev_max_c[A];
#endif

  /*
  //if(!DIP7){     //longer timeout and 20kbaud
    NSSDigitalTimeout = 20000;   //exteneded timeout
    defaultBaudRate = CAN20KBAUD;
  //}
*/

  //TimeoutCount = NSSDigitalTimeout;  //initalize timeout
}

/*******************************************************
 * Desire to Charge
 ********************************************************/

#define CHARGE_CONTROL_FAULTS (CHARGING_DISABLED_ERROR | CHARGING_DISABLED_RCD)   /* the supply is interrupted at once */

bool charging_fault_p(uint8_t ch) { return (bool)((charge_control[ch] & CHARGING_DISABLED_ERROR) != 0); }
bool ev_cp_level_0_p(uint8_t ch) { return (bool)(Ev_State[ch] == EV_E); }
bool ev_s2_closed_p(uint8_t ch) { return (bool)(Ev_State[ch] == EV_LR || Ev_State[ch] == EV_C2); }

bool desire_to_charge_p(uint8_t ch) {
  return charge_control[ch] == CHARGING_ENABLED;
}

bool charging_wanted_p(uint8_t ch) {
  return (bool)((charge_control[ch] & ~(CHARGING_DISABLED_START_DELY | CHARGING_DISABLED_UNLOCK_REQ | CHARGING_DISABLED_BUTTON | CHARGING_DISABLED_FIXED_LOAD | CHARGING_DISABLED_VEHICLE | CHARGING_DISABLED_J1939)) == 0);
}

bool se_supplies_on_lin_p(uint8_t ch) { return (bool)(Evse_State[ch] == EVSE_LR); }
bool se_contactor_closed_p(uint8_t ch) { return (bool)(Evse_State[ch] == EVSE_LR || Evse_State[ch] == EVSE_C2); }

void disable_desire_to_charge(uint8_t ch, CHARGE_CONTROL cause) {
  /* PrintConsoleString("!DC=",0); */
  /* PrintConsoleHex(cause); */
  /* PrintConsoleString("\r\n",0); */
  {
    hal_irq_state_t s = hal_irq_save();   /* the tick sets and clears causes too */
    charge_control[ch] |= cause;
    hal_irq_restore(s);
  }
}

void enable_desire_to_charge(uint8_t ch, CHARGE_CONTROL cause) {
  /* PrintConsoleString("DC=",0); */
  /* PrintConsoleHex(cause); */
  /* PrintConsoleString("\r\n",0); */
  {
    hal_irq_state_t s = hal_irq_save();
    charge_control[ch] &= ~(cause);
    hal_irq_restore(s);
  }
}

/*******************************************************
 * SE: the ramp-down before an ordinary stop (J3068 9.7.5.1)
 *
 * When the SE stops wanting to supply while it supplies (LIN-ready state, contactor closed), it first writes every
 * SeAvailableCurrentX = 0 and goes on supplying for Trampdown (6 s); only then does it write SeStatusOp = Deny_V. It opens the
 * contactor when the EV opens S2 (CP level 9, no glitch filter: the opening is now expected), and at the latest TSEopen (3 s)
 * after Deny_V (9.7.5.3). A stop for an error or a residual-current trip is one of the exceptional cases and ends the supply at
 * once. The early end that 9.7.5.1 allows when every EvPresentCurrentX reads 1 A or less is not used: the full Trampdown always
 * complies.
 ********************************************************/

enum { RAMPDOWN_NONE = 0, RAMPDOWN_RUNNING, RAMPDOWN_DENY, RAMPDOWN_DONE };
static uint8_t rampdown_state[2];
static uint32_t rampdown_since[2];
static bool rampdown_started[2];   /* Trampdown counts from the first SeStatus frame that carried the zeros (se_rampdown_zero_sent) */

void se_rampdown_zero_sent(uint8_t ch) {
  if ((rampdown_state[ch] == RAMPDOWN_RUNNING) && !rampdown_started[ch]) {
    rampdown_started[ch] = TRUE;
    rampdown_since[ch] = GetCurrentRTITime();
  }
}

/* an ordinary stop after every SeAvailableCurrentX = 0 has been on the wire for Trampdown already, in a pause at 0 A. Call it after the cause is set */
void se_zeros_are_out(uint8_t ch) {
  rampdown_state[ch] = RAMPDOWN_DENY;
  rampdown_since[ch] = GetCurrentRTITime();
}

static void se_rampdown_update(uint8_t ch) {
  uint32_t now = GetCurrentRTITime();
  if (desire_to_charge_p(ch)) {               /* 9.7.5.4: ready to supply again */
    rampdown_state[ch] = RAMPDOWN_NONE;
    return;
  }
  if ((charge_control[ch] & CHARGE_CONTROL_FAULTS) || (Evse_State[ch] != EVSE_LR)) {   /* an exceptional stop, or nothing supplied */
    if (rampdown_state[ch] != RAMPDOWN_NONE) rampdown_state[ch] = RAMPDOWN_DONE;
    return;
  }
  switch (rampdown_state[ch]) {
    case RAMPDOWN_NONE:
      rampdown_state[ch] = RAMPDOWN_RUNNING;
      rampdown_started[ch] = FALSE;
      break;
    case RAMPDOWN_RUNNING:
      if (rampdown_started[ch] && ((uint32_t)(now - rampdown_since[ch]) >= T_RAMPDOWN)) { rampdown_state[ch] = RAMPDOWN_DENY; rampdown_since[ch] = now; }
      break;
    case RAMPDOWN_DENY:
      if (((uint32_t)(now - rampdown_since[ch]) >= T_SEOPEN) || pilot_check_state_B(ch, FILTER_HIGH_THRESH)) rampdown_state[ch] = RAMPDOWN_DONE;
      break;
    default:
      break;
  }
}

bool se_supply_permitted_p(uint8_t ch) {   /* SeStatusOp = Permit_V */
  se_rampdown_update(ch);
  return desire_to_charge_p(ch) || (rampdown_state[ch] == RAMPDOWN_RUNNING);
}

bool se_contactor_stays_p(uint8_t ch) {    /* the stop does not open the contactor yet */
  se_rampdown_update(ch);
  return desire_to_charge_p(ch) || (rampdown_state[ch] == RAMPDOWN_RUNNING) || (rampdown_state[ch] == RAMPDOWN_DENY);
}

bool se_ramping_down_p(uint8_t ch) {       /* every SeAvailableCurrentX = 0 */
  /* during the ramp-down and Deny_V, and after it for as long as the SE does not want to supply (project decision, 2026-12-02): a current offered next to
     Deny_V would read as an offer; the SE writes its offer again when it wants to supply again (9.7.5.4) */
  return !desire_to_charge_p(ch);
}

/*******************************************************
 * Communication
 ********************************************************/

//#pragma MESSAGE DISABLE C5703
//#pragma MESSAGE DISABLE C1825

#ifdef LIN_CHARGE_ENABLE
uint32_t DigitalSolicitationA(void *foo) {
  //USED for LIN only
  //(void)write_status_station(CAN_ID_STATION_STATUS, &station_status_struct);
  return DELAY_BETWEEN_SOLICITATIONS;
}

uint32_t DigitalSolicitationB(void *foo) {
  //USED for LIN only
  //(void)write_status_station(CAN_ID_STATION_STATUS, &station_status_struct);
  return DELAY_BETWEEN_SOLICITATIONS;
}

//this is really goofy.  consider changing
#define DigitalSolicitation(x) ((x) ? DigitalSolicitationB : DigitalSolicitationA)

uint32_t DigitalSolicitationFailedA(void *foo) {
  //USED for CAN and LIN
  unschedule(DigitalSolicitationA);
#if defined(SE_CONFIG) && defined(PWM_CHARGE_ENABLE)
  if (!lin_cp_se_may_use_pwm(A)) return 0;   /* this EV answers on LIN, and does not list PWM */
#endif
  DetermineEvseState(A, BSC_FAILED);
  return 0;
}

uint32_t DigitalSolicitationFailedB(void *foo) {
  //USED for CAN and LIN
  unschedule(DigitalSolicitationB);
#if defined(SE_CONFIG) && defined(PWM_CHARGE_ENABLE)
  if (!lin_cp_se_may_use_pwm(B)) return 0;   /* this EV answers on LIN, and does not list PWM */
#endif
  DetermineEvseState(B, BSC_FAILED);
  return 0;
}

#define DigitalSolicitationFailed(x) ((x) ? DigitalSolicitationFailedB : DigitalSolicitationFailedA)
#endif

#if 0
static void _enable_timeout() {
  _timeout_enabled_p = 1;
  /* schedule_and_reset(NSSDigitalTimeout, */
  /*                    DigitalCommunicationTimeout, NULL); */
}

static void _disable_timeout() {
  _timeout_enabled_p = 0;
  /* unschedule(DigitalCommunicationTimeout); */
}

void check_for_timeouts() {
  if (_timeout_enabled_p) {
    if (_status_message_received_p) {
      _status_message_received_p = 0;
      TimeoutCount = NSSDigitalTimeout;
    }
    else {
      TimeoutCount--;
      if (TimeoutCount <= 0) {
#ifdef LIN_CHARGE_ENABLE
        (void)DigitalCommunicationTimeout();
#endif
        TimeoutCount = NSSDigitalTimeout;
      }
    }
  }
  else {
    TimeoutCount = NSSDigitalTimeout;
  }
}
#endif

/*******************************************************
 * State Machine
 ********************************************************/

//#pragma MESSAGE DISABLE C12056

enum {
  EV_READY_FLAG_DESIRE_TO_CHARGE      = 0x01,
  EV_READY_FLAG_PROX_SAFE_TO_ENERGIZE = 0x02,
  EV_READY_FLAG_MAX_C_GOOD            = 0x04,
  EV_READY_FLAG_SE_READY              = 0x08,
  EV_READY_FLAG_SE_AVAILABLE          = 0x10,
  EV_READY_J1939_READY                = 0x20,
} EV_READY_FLAGS;

// FIXME:
// With Annex D, we can stay energized without charging for
// 15 minutes. Is J1772 compatible with C2-->C1-->C2?
/* #define _EV_READY (EV_READY_FLAG_DESIRE_TO_CHARGE | \ */
/*                    EV_READY_FLAG_PROX_SAFE_TO_ENERGIZE |    \ */
/*                    EV_READY_FLAG_MAX_C_GOOD |   \ */
/*                    EV_READY_FLAG_SE_READY |     \ */
/*                    EV_READY_FLAG_SE_AVAILABLE | \ */
/*                    EV_READY_J1939_READY) */

#define _EV_READY (EV_READY_FLAG_DESIRE_TO_CHARGE |      \
                   EV_READY_FLAG_PROX_SAFE_TO_ENERGIZE | \
                   EV_READY_FLAG_SE_READY |              \
                   EV_READY_FLAG_SE_AVAILABLE |          \
                   EV_READY_J1939_READY)

//FIXME need to add cond for error handling
//if we need to fake disable PWM
#define _DUTY_READY (EV_READY_FLAG_MAX_C_GOOD | \
                     EV_READY_FLAG_SE_READY |   \
                     EV_READY_FLAG_SE_AVAILABLE)

static uint8_t _get_ev_ready_flags(uint8_t ch, uint8_t check_flags,
                                   uint8_t *last_ready_flags,
                                   char *debug_string) {
  uint8_t ready_flags = 0;

  if ((check_flags & EV_READY_FLAG_DESIRE_TO_CHARGE) &&
      desire_to_charge_p(ch)) {
    ready_flags |= EV_READY_FLAG_DESIRE_TO_CHARGE;
  }

  if ((check_flags & EV_READY_FLAG_PROX_SAFE_TO_ENERGIZE) &&
      (prox_safe_to_energize[ch])) {
    ready_flags |= EV_READY_FLAG_PROX_SAFE_TO_ENERGIZE;
  }
  
  if ((check_flags & EV_READY_FLAG_MAX_C_GOOD) && (ev_max_c[ch].pwm > 0)) {
    ready_flags |= EV_READY_FLAG_MAX_C_GOOD;
  }

  if ((Ev_State[ch] == EV_B2) || (Ev_State[ch] == EV_C2)) {
    if (PWM_OFFER_P(ch)) {              /* J1772 4.2.1.3.4: S2 closes when the pilot shows a current */
      if (check_flags & EV_READY_FLAG_SE_READY) {
        ready_flags |= EV_READY_FLAG_SE_READY;
      }
      if (check_flags & EV_READY_FLAG_SE_AVAILABLE) {
        ready_flags |= EV_READY_FLAG_SE_AVAILABLE;
      }
    }
  } else {
#ifdef LIN_CHARGE_ENABLE
    if ((check_flags & EV_READY_FLAG_SE_READY) &&
        (SeStatusOp[ch] == 1)) {
      ready_flags |= EV_READY_FLAG_SE_READY;
    }
    if ((check_flags & EV_READY_FLAG_SE_AVAILABLE) &&
        (SeStatusOp[ch] < 2)) {
      ready_flags |= EV_READY_FLAG_SE_AVAILABLE;
    }
//#else  //probably need to change this back
/*
    if ((check_flags & EV_READY_FLAG_SE_READY) &&
      (station_status_struct.SeSupplyReadyStatus)) {
      ready_flags |= EV_READY_FLAG_SE_READY;
    }
    if ((check_flags & EV_READY_FLAG_SE_AVAILABLE) &&
      (station_status_struct.SeAvailabilityStatus)) {
      ready_flags |= EV_READY_FLAG_SE_AVAILABLE;
    }
  */
#endif
  }

  if (check_flags & EV_READY_J1939_READY) {
    ready_flags |= EV_READY_J1939_READY;
  }

#ifdef DEBUG_J1772_STATES
  if (ready_flags != *last_ready_flags) {
    PrintConsoleString("<:", 0);
    PrintConsoleString(debug_string, 0);
    PrintConsoleString("::", 0);
    PrintConsoleHex(check_flags);
    PrintConsoleString("::", 0);
    PrintConsoleHex(*last_ready_flags);
    PrintConsoleString("::", 0);
    PrintConsoleHex(ready_flags);
    PrintConsoleString(":>\r\n", 0);
    *last_ready_flags = ready_flags;
  }
#endif

  return ready_flags;
}

#ifdef EV_CONFIG
static uint32_t ev_stop_since[2];   /* 0: no ordinary stop */
static uint32_t ev_deny_since[2];   /* 0: Deny_V does not go out yet */
static uint32_t ev_s2_open_since[2];

/* S2 is closed: is the wish to charge the only thing that is missing? Once Deny_V is out the stop goes on until S2 is open, also when the wish comes back or the SE has answered with its own stop: it has read
   Deny_V, or will, and opens the contactor. On LIN it is the same stop when the SE has stopped before the EV: without it the SE, ready again, would close its contactor for an EV that has stopped */
static bool ev_ordinary_stop_p(uint8_t ch, uint8_t ready) {
  if (charging_fault_p(ch)) return FALSE;
  if (Ev_State[ch] == EV_LR) ready |= EV_READY_FLAG_SE_READY | EV_READY_FLAG_SE_AVAILABLE;
  return (bool)(ev_deny_since[ch] != 0U || ((uint8_t)(ready | EV_READY_FLAG_DESIRE_TO_CHARGE) == _EV_READY && (ready & EV_READY_FLAG_DESIRE_TO_CHARGE) == 0U));
}
bool ev_only_the_button_p(uint8_t ch) { return (bool)(charge_control[ch] == CHARGING_DISABLED_BUTTON); }
uint8_t ev_present_current(uint8_t ch, uint8_t contact) { return ev_present_a[ch][contact]; }
#ifdef PWM_CHARGE_ENABLE
#define CAN_CHARGE_ON_PWM_P(ch) PWM_OFFER_P(ch)
#else
#define CAN_CHARGE_ON_PWM_P(ch) FALSE   /* nobody's connector is held at a station at which the EV cannot charge */
#endif
bool ev_lock_wanted_p(uint8_t ch) {
  bool in_op;
  if (ev_s2_closed_p(ch) || inlet_relocks_p(ch)) return TRUE;
  in_op = (bool)((Ev_State[ch] == EV_LN && lin_cp_in_operation(ch)) ||          /* 5.4.3: once Initialization has succeeded, while somebody still holds the connector */
                 (Ev_State[ch] == EV_B2 && CAN_CHARGE_ON_PWM_P(ch)));
  return (bool)(in_op && desire_to_charge_p(ch) && prox_safe_to_energize[ch]);
}
#else
static bool ev_ordinary_stop_p(uint8_t ch, uint8_t ready) { (void)ch; (void)ready; return FALSE; }
static bool ev_stop_in_order(uint8_t ch, bool deny) { (void)ch; (void)deny; return TRUE; }
static void ev_stop_over(uint8_t ch) { (void)ch; }
bool inlet_locked_p(uint8_t ch) { (void)ch; return TRUE; }
#endif

#define STATE_A_TRANSITION_DELAY 100
static uint8_t _transition_scheduled_pA = 0, _transition_scheduled_pB = 0;
#define _transition_scheduled_p(x) (*((x) ? &_transition_scheduled_pB : &_transition_scheduled_pA))

static uint32_t _transition_ev_stateA(void *param) {
  EV_STATE *next_state = (EV_STATE *)param;
  //PrintConsoleString(">T\r\n", 0);
  SetEvState(A, *next_state);
  _transition_scheduled_pA = 0;
  return 0;
}

static uint32_t _transition_ev_stateB(void *param) {
  EV_STATE *next_state = (EV_STATE *)param;
  //PrintConsoleString(">T\r\n", 0);
  SetEvState(B, *next_state);
  _transition_scheduled_pB = 0;
  return 0;
}

//this is really goofy.  consider changing
#define _transition_ev_state(x) ((x) ? _transition_ev_stateB : _transition_ev_stateA)

#ifdef EV_CONFIG
static uint32_t ev_cp0_since[2];   /* when CP level 0 began (0: it has not) */
static bool ev_cp0[2];             /* it has lasted for longer than Tglitch, and CP is not back */
static uint32_t ev_out_since[2];   /* when the connector went out (0: it is in) */
static bool ev_pilot_stayed[2];   /* CP level 9 ever since the connector went out */

/* the proximity input shows no connector. A build that does not read it (DISABLE_PROX_CHECKING) has only CP level 0 to go by */
bool ev_connector_out_p(uint8_t ch) {
#ifdef DISABLE_PROX_CHECKING
  return pilot_check_below_level_6(ch, FILTER_HIGH_THRESH);
#else
  return !evse_prox_present_p(ch);
#endif
}

/* ---- the EV's ordinary stop (J3068 9.7.4.1), S2 and the inlet -----------------------------------------------------------------------------------
   An ordinary stop: the limit for the load goes to 0 A at once; when every contact that the EV has wired carries at most 1 A, or after EV_RAMPDOWN_TIME, EvStatusOp = Deny_V goes out, and S2 opens
   EV_DENY_TO_S2 later. The load current comes from the product (lincp_ev_present_current_set()); without it the whole time passes. A cause that goes away before Deny_V is out lets the charging go on; after
   that S2 opens first. A stop for a
   fault, for the proximity circuit or by the SE is not one of these. */

void ev_present_current_set(uint8_t ch, const uint8_t amps[4]) {
  uint8_t i;
  for (i = 0; i < 4U; i++) ev_present_a[ch][i] = amps[i];
}

static bool ev_current_is_down_p(uint8_t ch) {
  uint8_t i;
  for (i = 0; i < 4U; i++) {
#ifdef SINGLE_PHASE
    if (i == 1U || i == 2U) continue;
#endif
    if (ev_present_a[ch][i] > 1U) return FALSE;
  }
  return TRUE;
}

static void ev_stop_over(uint8_t ch) {
  if (ev_stop_since[ch]) clear_info_code_when_sent(ch, EVINFOENTRY_INTERRUPT_CLEAN);
  ev_stop_since[ch] = 0;
  ev_deny_since[ch] = 0;
}

/* TRUE when S2 may open. `deny`: there is an EvStatusOp to write first (LIN). An SE that has stopped has lowered its limits before, or opens its contactor: there is no current to wait for */
static bool ev_stop_in_order(uint8_t ch, bool deny) {
  uint32_t now = GetCurrentRTITime() | 1U;
  if (!ev_stop_since[ch]) {
    ev_stop_since[ch] = now;
    (void)set_info_code(ch, EVINFOENTRY_INTERRUPT_CLEAN);
  }
  if (!ev_deny_since[ch]) {
    if (!(deny && SeStatusOp[ch] != 1U) && !ev_current_is_down_p(ch) && (uint32_t)(now - ev_stop_since[ch]) < EV_RAMPDOWN_TIME) return FALSE;
    ev_deny_since[ch] = now;
  }
  return (bool)(!deny || (uint32_t)(now - ev_deny_since[ch]) >= EV_DENY_TO_S2);
}

bool ev_s2_open_for_p(uint8_t ch, uint32_t ms) { return (bool)(!ev_s2_closed_p(ch) && (uint32_t)(GetCurrentRTITime() - ev_s2_open_since[ch]) >= ms); }

bool ev_permit_p(uint8_t ch) {
  if (ev_s2_closed_p(ch) && !charging_fault_p(ch)) return (bool)(ev_deny_since[ch] == 0U);   /* 9.7.4.1: with S2 closed only the ordinary stop takes it back, once it has got that far; a cause set since
                                                                                                the last DetermineEvState() has not begun it yet */
  return (bool)(desire_to_charge_p(ch) && inlet_locked_p(ch));   /* 9.7.2.1: the inlet is locked before Permit_V; when it opens later: 10.8.5 (lock.c) */
}
#endif

void DetermineEvState(uint8_t ch, DETERMINE_STATE_CODE code) {
  //uint8_t i = 0;

  static uint8_t last_ready_flagsA = 0, last_ready_flagsB = 0, *last_ready_flags_ptr;
  static EV_STATE next_state[2];

  last_ready_flags_ptr = (ch ? &last_ready_flagsB : &last_ready_flagsA);

#ifdef EV_CONFIG
  /* J3068 6.3.2.1, 9.4.1.3, 10.5.1.1: CP level 0 (Table 9: under 4.5 V) for longer than Tglitch, in any state: the SE has lost its power, or the connector is out. S2 opens and every
     signal goes back to its start value; what follows is a new start, with every restart (10.4.1). The filter must read it in 10 of 12 samples for the whole time, so the dominant bits
     of LIN do not count (Table 9, note 2). CP is back when at most 2 of 12 samples read it, at any other level. | 1 on both sides: this runs more than once in a tick, and the
     start may be 1 ms ahead */
  if (!pilot_check_below_level_6(ch, FILTER_SIZE - FILTER_HIGH_THRESH + 1) ||
      (!ev_cp0[ch] && !pilot_check_below_level_6(ch, FILTER_HIGH_THRESH))) {
    ev_cp0_since[ch] = 0;
    ev_cp0[ch] = FALSE;
  } else if (!ev_cp0_since[ch]) {
    ev_cp0_since[ch] = GetCurrentRTITime() | 1U;
  } else if (!ev_cp0[ch] && (uint32_t)((GetCurrentRTITime() | 1U) - ev_cp0_since[ch]) >= T_GLITCH) {
    ev_cp0[ch] = TRUE;
    if (_transition_scheduled_p(ch)) {      /* a delayed opening of S2 must not bring the old state back */
      _transition_scheduled_p(ch) = 0;
      unschedule(_transition_ev_state(ch));
    }
    SetEvState(ch, EV_E);
    lin_cp_ev_start_values(ch);
    if (!ev_connector_out_p(ch)) ev_sleep_power_lost(ch);   /* 10.5.1.1 */
  }
  /* 9.8: the connector is out for longer than Tglitch: the connection session is over, and with it the user's request to end it and what was remembered of the station */
  if (Pilot_Voltage[ch] != STATE_B) ev_pilot_stayed[ch] = FALSE;
  if (!ev_connector_out_p(ch)) {
    ev_out_since[ch] = 0;
  } else if (!ev_out_since[ch]) {
    ev_out_since[ch] = GetCurrentRTITime() | 1U;
    ev_pilot_stayed[ch] = (bool)(Pilot_Voltage[ch] == STATE_B);
  } else if ((uint32_t)((GetCurrentRTITime() | 1U) - ev_out_since[ch]) >= T_GLITCH) {
    lin_cp_ev_connection_ended(ch, ev_pilot_stayed[ch]);
    enable_desire_to_charge(ch, CHARGING_DISABLED_UNLOCK_REQ);
    inlet_connection_ended(ch);
  }
#endif

  if (code == HIDE) {
    SetEvState(ch, EV_A);
  }

  if (code == ERROR_DETECTED) {
    SetEvState(ch, EV_E);
  }

  //    if (code == BSC_ESTABLISHED)  // Debug
  //        SetEvState(EV_LN);        // Debug

  switch (Ev_State[ch]) {
    case EV_A:
      if ((Pilot_Voltage[ch] == STATE_A) ||
          (Pilot_Voltage[ch] == STATE_B) ||
          (Pilot_Voltage[ch] == STATE_F)) {
        //SetEvState(EV_B1);

        next_state[ch] = EV_B1;

        // Note: This flag is not strictly needed since
        // schedule_if_unscheduled will not reschedule or reset
        // the delay. However, this will be faster since we
        // won't have to iterate through the whole delay table.
        if (!_transition_scheduled_p(ch)) {
          schedule_if_unscheduled(STATE_A_TRANSITION_DELAY,
                                  _transition_ev_state(ch), &next_state[ch]);
          _transition_scheduled_p(ch) = 1;
        }
      } else {
        if (_transition_scheduled_p(ch)) {
          _transition_scheduled_p(ch) = 0;
          unschedule(_transition_ev_state(ch));
        }
        SetEvState(ch, EV_E);
      }
      break;
    case EV_B1:
      update_ev_maxc_pwm(ch);
      if (code == BSC_ESTABLISHED)
        SetEvState(ch, EV_LN);
      else if (Pilot_Voltage[ch] == STATE_B && PILOT_PRESENT(ch))
        SetEvState(ch, EV_B2);
      else if (Pilot_Voltage[ch] == STATE_F || Pilot_Voltage[ch] == STATE_R)
        SetEvState(ch, EV_F1);
      break;

    case EV_B2:
      update_ev_maxc_pwm(ch);

      if (code == BSC_ESTABLISHED) {
        SetEvState(ch, EV_LN);
      } else if ((Pilot_Voltage[ch] != STATE_B) && (Pilot_Voltage[ch] != STATE_C)) {
        SetEvState(ch, EV_B1);
      }
#ifdef PWM_CHARGE_ENABLE
      else if ((Pilot_Voltage[ch] == STATE_B) &&
               (_get_ev_ready_flags(ch, _EV_READY,
                                    last_ready_flags_ptr, "B2") == _EV_READY)) {
        if (inlet_locked_p(ch)) SetEvState(ch, EV_C2);   /* ev_lock_wanted_p() asks for it */
      }
#endif
      break;
    case EV_C2:
      update_ev_maxc_pwm(ch);
      if (ev_ordinary_stop_p(ch, _get_ev_ready_flags(ch, _EV_READY, last_ready_flags_ptr, "C2"))) {
        if (_transition_scheduled_p(ch)) {
          _transition_scheduled_p(ch) = 0;
          unschedule(_transition_ev_state(ch));
        }
        if (ev_stop_in_order(ch, FALSE)) SetEvState(ch, EV_B2);
      } else if (_get_ev_ready_flags(ch, _EV_READY, last_ready_flags_ptr, "C2") != _EV_READY) {   /* the SE has stopped, or a cause that does not wait */
        /* if (!PILOT_PRESENT) {  */
        /*     if (!PWM_present) { */
        /*     } */

        /*     if (!pilot_in_range){ */
        /*     } */
        /* }         */
        /* // FIXME: */
        /* // With Annex D, we can stay energized without charging for  */
        /* // 15 minutes. Is J1772 compatible with C2-->C1-->C2? */
        /* /\* if (ev_max_c == 0){     *\/ */
        /* /\* }        *\/ */
        /* else if (!prox_safe_to_energize) {       */
        /* } */
        if (!_transition_scheduled_p(ch)) {
          next_state[ch] = EV_B2;
          schedule_if_unscheduled(RTI_TICKS_PER_SECOND,
                                  _transition_ev_state(ch), &next_state[ch]);
          _transition_scheduled_p(ch) = 1;
        }
      } else {
        ev_stop_over(ch);                                /* the cause has gone away */
        if (_transition_scheduled_p(ch)) {
          _transition_scheduled_p(ch) = 0;
          unschedule(_transition_ev_state(ch));
        }
      }
      break;
    case EV_E:
#ifdef EV_CONFIG
      if (!pilot_check_below_level_6(ch, FILTER_SIZE - FILTER_HIGH_THRESH + 1)) {   /* CP is back, at any level but 0 */
        ev_sleep_power_back(ch);
        SetEvState(ch, EV_B1);   /* 9.4.1.3: ready for headers at once. Not through EV_A, whose outputs make the SE read an unplugged connector */
      }
#endif
      break;
    case EV_LN:
#ifndef LIN_CHARGE_ENABLE
      ev_max_c[ch].pwm   = 0;
      ev_max_c[ch].C1_L1 = 0;
      ev_max_c[ch].C2_L2 = 0;
      ev_max_c[ch].C3_L3 = 0;
      ev_max_c[ch].C4_N  = 0;
#else
      ev_max_c[ch] = DetermineEvMaxC(ch, SeAvailAmps[ch]);
#endif
      if (code == BSC_TIMEOUT) {
        SetEvState(ch, EV_B1);
      } else if ((Pilot_Voltage[ch] == STATE_B) &&
                 (_get_ev_ready_flags(ch, _EV_READY,
                                      last_ready_flags_ptr, "LN") == _EV_READY)) {
        if (inlet_locked_p(ch)) SetEvState(ch, EV_LR);   /* ev_lock_wanted_p() asks for it */
      }
      break;

    case EV_LR:
#ifndef LIN_CHARGE_ENABLE
      ev_max_c[ch].pwm   = 0;
      ev_max_c[ch].C1_L1 = 0;
      ev_max_c[ch].C2_L2 = 0;
      ev_max_c[ch].C3_L3 = 0;
      ev_max_c[ch].C4_N  = 0;
#else
      ev_max_c[ch] = DetermineEvMaxC(ch, SeAvailAmps[ch]);
#endif
      if (code == BSC_TIMEOUT) {
        SetEvState(ch, EV_B1);
      } else if (ev_ordinary_stop_p(ch, _get_ev_ready_flags(ch, _EV_READY, last_ready_flags_ptr, "LR"))) {
        if (_transition_scheduled_p(ch)) {
          _transition_scheduled_p(ch) = 0;
          unschedule(_transition_ev_state(ch));
        }
        if (ev_stop_in_order(ch, TRUE)) SetEvState(ch, EV_LN);
      } else if (_get_ev_ready_flags(ch, _EV_READY, last_ready_flags_ptr, "LR") != _EV_READY) {   /* the SE has stopped, or a cause that does not wait */
        if (!_transition_scheduled_p(ch)) {
          next_state[ch] = EV_LN;
          schedule_if_unscheduled(RTI_TICKS_PER_SECOND,
                                  _transition_ev_state(ch), &next_state[ch]);
          _transition_scheduled_p(ch) = 1;
        }
      } else {
        ev_stop_over(ch);                                /* the cause has gone away */
        if (_transition_scheduled_p(ch)) {
          _transition_scheduled_p(ch) = 0;
          unschedule(_transition_ev_state(ch));
        }
      }
      break;

    case EV_F1:
      if ((Pilot_Voltage[ch] == STATE_A) || (Pilot_Voltage[ch] == STATE_B)) {
        SetEvState(ch, EV_B1);
      } else if (code == BSC_ESTABLISHED) {
        SetEvState(ch, EV_LN);
      }
      break;
  }
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C12056 //debug info incorrect because of optimization or inline assembler
#endif
}

void SetEvState(uint8_t ch, EV_STATE state) {
#ifdef EV_CONFIG
  if ((Ev_State[ch] == EV_C2 || Ev_State[ch] == EV_LR) && state != EV_C2 && state != EV_LR) {
    ev_s2_open_since[ch] = GetCurrentRTITime();
    ev_stop_over(ch);
  }
#endif
  Ev_State[ch] = state;

  /*
  PrintConsoleString("ch:",0);
  PrintConsoleHex(ch);
  PrintConsoleString(" st:",0);
  PrintConsoleHex(state);
  PrintConsoleString("\r\n",0);
  */

  switch (Ev_State[ch]) {
    case EV_A:
      hal_ev_state_set(ch, 'A');
      //_disable_timeout();
      //_send_status_message_p = 0;

      ev_max_c[ch].pwm   = 0; // FIXME: Find another place to put this
      ev_max_c[ch].C1_L1 = 0;
      ev_max_c[ch].C2_L2 = 0;
      ev_max_c[ch].C3_L3 = 0;
      ev_max_c[ch].C4_N  = 0;
      //$SetSCIRIE(SCI2_BUF, SCI_RIE_OFF);
      break;

    case EV_B1:
      hal_ev_state_set(ch, 'B');

      //_send_status_message_p = 0;

      //_disable_timeout();

      //$SetSCIRIE(SCI2_BUF, SCI_RIE_OFF);
      break;

    case EV_B2:
      hal_ev_state_set(ch, 'B');

      //$oem_evse_in_state(EVSE_STATE_PRESENT);
      //$SetSCIRIE(SCI2_BUF, SCI_RIE_OFF);
      break;

    case EV_C2:
      hal_ev_state_set(ch, 'C');

      //$oem_evse_in_state(EVSE_STATE_CHARGE);
      //$SetSCIRIE(SCI2_BUF, SCI_RIE_OFF);
      break;

    case EV_E:
      hal_ev_state_set(ch, 'B');   /* S2 open */

      //$oem_evse_in_state(EVSE_STATE_GONE);

      ev_max_c[ch].pwm   = 0; // FIXME: Find another place to put this
      ev_max_c[ch].C1_L1 = 0;
      ev_max_c[ch].C2_L2 = 0;
      ev_max_c[ch].C3_L3 = 0;
      ev_max_c[ch].C4_N  = 0;
      //$SetSCIRIE(SCI2_BUF, SCI_RIE_OFF);
      break;

    case EV_LN:
      hal_ev_state_set(ch, 'B');
      //$oem_evse_in_state(EVSE_STATE_PRESENT);
#ifdef LIN_CHARGE_ENABLE
      //vehicle_status_struct.EvSupplyRequest = 0;
#endif
      //_send_status_message_p = 1;
      break;

    case EV_LR:
      hal_ev_state_set(ch, 'C');
      //$oem_evse_in_state(EVSE_STATE_CHARGE);
      break;

    case EV_F1:
      //$oem_evse_in_state(EVSE_STATE_PRESENT);
      (void)0; //make compiler happy with above removed

      //$SetSCIRIE(SCI2_BUF, SCI_RIE_OFF);
  }
}

typedef struct {
  uint8_t *hold_variable;
  uint32_t check_period;
  uint32_t post_hold_delay;
  EVSE_STATE state;
} hold_state_info_t;

static uint32_t lr_away_since[2];     /* when CP left level 6 in the LIN-ready state (0: it has not) */
static bool cp0_wait[2];              /* CP level 0 has interrupted the supply, or ended a control sequence with the contactor open: the SE waits for the pilot, then starts over */

bool se_lin_on_trial_p(uint8_t ch) { return (bool)(Evse_State[ch] == EVSE_LT); }
bool se_waits_for_pilot_p(uint8_t ch) { return cp0_wait[ch]; }
/* it begins when 10 of 12 samples are under 4.5 V (Table 9) and is over when at most 2 are, as for the EV */
bool se_cp_level_0_p(uint8_t ch) {
  static bool low[2];
  if (!pilot_check_below_level_6(ch, FILTER_SIZE - FILTER_HIGH_THRESH + 1)) low[ch] = FALSE;
  else if (pilot_check_below_level_6(ch, FILTER_HIGH_THRESH)) low[ch] = TRUE;
  return (bool)(cp0_wait[ch] || low[ch]);
}

/* With the contactor open: CP level 0 for longer than Tglitch ends the control sequence (project decision, 2026-12-24); the SE then waits for the pilot. TRUE once, when CP is back at any level but 0:
   a new control sequence begins. A shorter dip changes nothing. LIN sleep has its own rule for CP level 0 (lin_sleep.c) */
static bool se_level_0_over(uint8_t ch) {
  static uint32_t since[2];
  bool back = (bool)!pilot_check_below_level_6(ch, FILTER_SIZE - FILTER_HIGH_THRESH + 1);
  if (back || lin_cp_se_asleep_p(ch)) {
    bool over = (bool)(back && cp0_wait[ch]);
    since[ch] = 0;
    if (over) cp0_wait[ch] = FALSE;
    return over;
  }
  if (!since[ch]) {
    if (pilot_check_below_level_6(ch, FILTER_HIGH_THRESH)) since[ch] = GetCurrentRTITime() | 1U;
  } else if ((uint32_t)((GetCurrentRTITime() | 1U) - since[ch]) >= T_GLITCH) {
    cp0_wait[ch] = TRUE;
  }
  return FALSE;
}

static uint32_t c2_stop_since[2];     /* PWM: when the pilot went steady for an ordinary stop with the contactor closed (0: it has not) */
static uint32_t pwm_off_since[2];     /* PWM: when it ended in this connection (0: it has not); it begins again only after PWM_PAUSE */

/* PWM: the SE offers current. A PWM duty cannot signal less than 6 A (amps2duty() gives 100 % then), so a coding, a safety limit or a setting below that is a stop */
static bool se_pwm_offer_p(uint8_t ch) {
  return (bool)(desire_to_charge_p(ch) && inhibit_StateB2[ch] == NOT_INHIBITED && evse_state[ch].duty != 100U);
}

#if defined(SE_CONFIG) && defined(LIN_CHARGE_ENABLE) && defined(PWM_CHARGE_ENABLE)
static bool lt_cp0[2];                /* CP level 0 has stopped the time to PWM */
/* 9.5.2.2: the time to PWM runs from the first header of each control sequence, until LIN has once been established in this connection (lin-cp.c, StartVer) */
void se_pwm_timer_start(uint8_t ch) {
  if (Evse_State[ch] == EVSE_LT) schedule_and_reset(T_PWM, DigitalSolicitationFailed(ch), NULL);
}
#endif

/* a setting of 0 A that comes between the decision to close the contactor and the closing: it stays open */
#ifdef EV_CONFIG
#define SETTING_0_P(ch) FALSE
#else
#define SETTING_0_P(ch) se_setting_is_0_p(ch)
#endif

void DetermineEvseState(uint8_t ch, DETERMINE_STATE_CODE code) {
  static uint8_t contactor_state[2] = {0, 0}, last_contactor_state[2] = {0, 0};
  bool cp0 = FALSE, restart = FALSE;
  contactor_state[ch] = 0; //open

  if ((Evse_State[ch] != EVSE_A0) && (Pilot_Voltage[ch] == STATE_A)) {
#ifndef EV_CONFIG
    SeStatusOp[ch] = 0;                     /* 10.8.4.1: Deny_V with the contactor opening */
    LW(ch, l_u8, SeStatusOp, 0);
#endif
    /* if (Gfi_State == GFI_FAULT) { */
    /*     manual_restart_gfi = 1;  */
    /* }  */
    cp0_wait[ch] = FALSE;                   /* the connector is out: the next plug-in starts a new session */
    pwm_off_since[ch] = 0;
    SetEvseState(ch, EVSE_A0);
    return;
  }

  if (code == ERROR_DETECTED) {
    SetEvseState(ch, EVSE_E0);
  } else if (code == PWM_ENABLE) {
    inhibit_StateB2[ch] = NOT_INHIBITED;
    SetEvseState(ch, EVSE_B0);
  } else if ((code == PWM_DISABLE_TILL_UNPLUG) ||
             (code == PWM_DISABLE_TILL_CLEARED)) {
#if defined(LIN_CHARGE_ENABLE) && defined(PWM_CHARGE_ENABLE)
    unschedule(DigitalSolicitationFailed(ch));
#endif
    //_disable_timeout();
    inhibit_StateB2[ch] = (code == PWM_DISABLE_TILL_UNPLUG) ? INHIBITED_TILL_UNPLUG : INHIBITED_TILL_CLEARED;
    SetEvseState(ch, EVSE_B1);
  }

  switch (Evse_State[ch]) {
    case EVSE_A0:
      if (Pilot_Voltage[ch] == STATE_B || Pilot_Voltage[ch] == STATE_C) {   /* an EV already there (after a reset of the SE: 10.6.1.1, 10.5.1.2): begin as at CP level 9 */
        SetEvseState(ch, EVSE_B0);
      }
#ifndef EV_CONFIG
      else if ((pilot_samples[ch] >= pilot_voltage_filter[ch].size) && pilot_check_state_A(ch, FILTER_HIGH_THRESH)) {
        lin_cp_no_connection(ch);   // nothing connected: a reset before this is not reported to the next EV (J3068 11.1, "within a connection session")
      }
#endif

      // State E0 is an unplug, clear inhibit state B2
      if (inhibit_StateB2[ch] == INHIBITED_TILL_UNPLUG) {
        inhibit_StateB2[ch] = NOT_INHIBITED;
      }
      break;

    case EVSE_B0:

#ifdef LIN_CHARGE_ENABLE
      SetEvseState(ch, EVSE_LT);
#else
      SetEvseState(ch, EVSE_B1);
#endif

      break;

    case EVSE_B1:                  /* a steady pilot: no PWM, no LIN */
      if (cp0_wait[ch]) {          /* CP level 0 has interrupted the supply: the SE waits for the pilot, as on LIN */
        if (!pilot_check_below_level_6(ch, FILTER_SIZE - FILTER_HIGH_THRESH + 1)) cp0_wait[ch] = FALSE;
      } else if (se_pwm_offer_p(ch) && (!pwm_off_since[ch] || (uint32_t)((GetCurrentRTITime() | 1U) - pwm_off_since[ch]) >= PWM_PAUSE)) {
        SetEvseState(ch, EVSE_B2);
      }
      break;
    case EVSE_B2:
      SetPilotDutyCycle(ch, evse_state[ch].duty);
      if (!se_pwm_offer_p(ch)) {
        pwm_off_since[ch] = GetCurrentRTITime() | 1U;
        SetEvseState(ch, EVSE_B1);
      } else if ((pilot_check_state_C(ch, FILTER_VERY_HIGH_THRESH)) &&
                 (Negative_Pilot_Voltage[ch] == STATE_F)) {
        SetEvseState(ch, EVSE_C2);
      }
      break;

    case EVSE_C2:
      contactor_state[ch] = 1; //closed
      if (pilot_check_state_B(ch, FILTER_HIGH_THRESH)) {          /* the EV has opened S2 */
        SetEvseState(ch, (c2_stop_since[ch] || !se_pwm_offer_p(ch)) ? EVSE_B1 : EVSE_B2);
      } else if ((charge_control[ch] & CHARGE_CONTROL_FAULTS) || (inhibit_StateB2[ch] != NOT_INHIBITED)) {   /* an exceptional stop */
        SetEvseState(ch, EVSE_B1);
      } else if (!pilot_check_state_C(ch, FILTER_NOM_THRESH) ||   /* anything but CP level 6 opens the contactor after Tglitch, 0 V too, as on LIN (EVSE_LR) */
                 (!c2_stop_since[ch] && Negative_Pilot_Voltage[ch] != STATE_F)) {   /* and so does a negative half that is not at -12 V: the EV's diode, or the ground, is lost (J1772 4.2.1.3.8, E.1 j) */
        if (!lr_away_since[ch]) {
          lr_away_since[ch] = GetCurrentRTITime() | 1U;
        } else if ((uint32_t)((GetCurrentRTITime() | 1U) - lr_away_since[ch]) >= T_GLITCH) {
          cp0 = pilot_check_below_level_6(ch, FILTER_HIGH_THRESH);
          SetEvseState(ch, (c2_stop_since[ch] || !se_pwm_offer_p(ch)) ? EVSE_B1 : EVSE_B2);
        }
      } else {
        lr_away_since[ch] = 0;
      }
      if (cp0) {
        cp0_wait[ch] = TRUE;
        SetEvseState(ch, EVSE_B1);
      } else if (Evse_State[ch] == EVSE_C2) {
        if (se_pwm_offer_p(ch) && !c2_stop_since[ch]) {           /* a stop that has begun is finished: an EV may ignore a pause of the PWM, or open S2 for good (J1772 Appendix E) */
          SetPilotDutyCycle(ch, evse_state[ch].duty);             /* 6.2.3.1, B.1.4.1.1: the coding, a safety limit and the setting reach the pilot at once */
        } else if (!c2_stop_since[ch]) {                          /* an ordinary stop: the pilot goes steady, the EV opens S2, then the contactor opens */
          c2_stop_since[ch] = GetCurrentRTITime() | 1U;
          SetPilotDutyCycle(ch, 100);
        } else if ((uint32_t)((GetCurrentRTITime() | 1U) - c2_stop_since[ch]) >= T_RAMPDOWN) {   /* 9.7.5.3: 6 s for the EV; it needs up to 5 s to follow the pilot, so less can open under load */
          SetEvseState(ch, EVSE_B1);
        }
      }
      if (Evse_State[ch] != EVSE_C2) {
        if (Evse_State[ch] == EVSE_B1) pwm_off_since[ch] = c2_stop_since[ch] ? c2_stop_since[ch] : (GetCurrentRTITime() | 1U);
        lr_away_since[ch] = 0; c2_stop_since[ch] = 0; contactor_state[ch] = 0;   /* open in this pass, not in the next */
      }
      break;

    case EVSE_LT: //LIN Test (check for LIN responses)
      if (code == BSC_ESTABLISHED) {
        SetEvseState(ch, EVSE_LN);
      } else if (code == BSC_FAILED) {
        SetEvseState(ch, EVSE_B1);
      } else {
        restart = se_level_0_over(ch);
#if defined(SE_CONFIG) && defined(PWM_CHARGE_ENABLE)
        if (se_cp_level_0_p(ch)) {                 /* the time to PWM does not run at CP level 0, where no EV can answer: LIN gets the whole of it once the pilot is back (5.3.1.4) */
          unschedule(DigitalSolicitationFailed(ch));
          lt_cp0[ch] = TRUE;
        } else if (lt_cp0[ch]) {
          lt_cp0[ch] = FALSE;
          se_pwm_timer_start(ch);
        }
#endif
      }
      break;

    case EVSE_LN: //LIN Not Ready to charge
#ifdef PWM_CHARGE_ENABLE
      if (code == BSC_FAILED) {     /* LIN-CP ends for this connection, and PWM begins (9.5.4) */
        SetEvseState(ch, EVSE_B1);
        break;
      }
#endif
      restart = se_level_0_over(ch);
      if (cp0_wait[ch] || restart) {   /* no way back into the control sequence that CP level 0 has ended */
      } else if (LINPermitVoltage[ch] && desire_to_charge_p(ch) && !SETTING_0_P(ch) && pilot_check_state_C(ch, FILTER_VERY_HIGH_THRESH))
        SetEvseState(ch, EVSE_LR);
      break;

    case EVSE_LR:              //LIN Ready to charge
      contactor_state[ch] = 1; //closed
      if (!LINPermitVoltage[ch] || !se_contactor_stays_p(ch) || (!last_contactor_state[ch] && SETTING_0_P(ch))) {   /* 9.7.4.2, 9.7.5; 9.7.5.1: an ordinary stop only after Trampdown */
        SetEvseState(ch, EVSE_LN);
      } else if (!pilot_check_state_C(ch, FILTER_NOM_THRESH)) {   /* 9.7.2.6, 10.8.3.1: anything but CP level 6, in a band or between two, 0 V too, opens the contactor after Tglitch; one time for all of it, whatever the voltage changes to meanwhile. CP level 12: above */
        if (!lr_away_since[ch]) {
          lr_away_since[ch] = GetCurrentRTITime() | 1U;
        } else if ((uint32_t)((GetCurrentRTITime() | 1U) - lr_away_since[ch]) >= T_GLITCH) {   /* | 1 on both sides, as in DetermineEvState() */
          cp0 = pilot_check_below_level_6(ch, FILTER_HIGH_THRESH);   /* Table 9: a steady voltage under 4.5 V is CP level 0 too */
          SetEvseState(ch, EVSE_LN);
        }
      } else {
        lr_away_since[ch] = 0;
      }
      if (cp0) { cp0_wait[ch] = TRUE; SetEvseState(ch, EVSE_LN); }
      if (Evse_State[ch] != EVSE_LR) { lr_away_since[ch] = 0; contactor_state[ch] = 0; }   /* open in this pass, not in the next */
      break;

    case EVSE_E0:
      break;

    case EVSE_F0:
      break;

    default: //"unhandeled cases warning
      (void)0;
  }

  if (contactor_state[ch] != last_contactor_state[ch]) {
    hal_contactor_set(ch, contactor_state[ch] != 0);
    hal_charge_led_set(ch, contactor_state[ch] != 0);
    command_contactor(ch, contactor_state[ch]);
  }
  last_contactor_state[ch] = contactor_state[ch];
#if !defined(EV_CONFIG) && defined(LIN_CHARGE_ENABLE)
  if (restart) DetermineLINCPState(ch, startLIN);   /* 10.8.3.1, 9.4.1.2: start values and schedule Ver, once the pilot is back (project decision, 2026-12-24) */
#endif
}

void SetEvseState(uint8_t ch, EVSE_STATE newState) {
  Evse_State[ch] = newState;
  switch (Evse_State[ch]) {
    case EVSE_A0:
      //$LED3 = OFF;
      SetPilotDutyCycle(ch, 100);

#ifdef LIN_CHARGE_ENABLE
      //LIN_CONTROL_A_DIR = OUTPUT;
      //LIN_CONTROL_A = 0;
      DetermineLINCPState(ch, stopLIN);
#endif
      break;

    case EVSE_B1:
      //$LED3 = OFF;
      SetPilotDutyCycle(ch, 100);
#ifdef LIN_CHARGE_ENABLE
      //LIN_CONTROL_A_DIR = OUTPUT;
      //LIN_CONTROL_A = 0;
#ifdef PWM_CHARGE_ENABLE
      unschedule(DigitalSolicitationFailed(ch));
#endif
      DetermineLINCPState(ch, stopLIN);
#endif
      break;

    case EVSE_B2:
      //$LED3 = OFF;
      //RTM FIXME what should this be
      SetPilotDutyCycle(ch, evse_state[ch].duty);   /* 9.7.3.2: the setting of the energy management stays; the default is for start-up only (evse_init_defaults()) */
      break;

    case EVSE_C2:
      //$LED3 = ON;
      (void)0; //make compiler happy with empty case
      //have we added changes to relay state machine in EVSE?
      break;

    case EVSE_E0:
      //$LED3 = OFF;
      //why would we go into this state
      SetPilotDutyCycle(ch, 255);
      break;

#ifdef LIN_CHARGE_ENABLE
    case EVSE_LT:
      cp0_wait[ch] = FALSE;
      //LIN_CONTROL_A_DIR = INPUT;
      DetermineLINCPState(ch, startLIN);
      break;
#endif

    case EVSE_LN:
#if defined(LIN_CHARGE_ENABLE) && defined(PWM_CHARGE_ENABLE)
      unschedule(DigitalSolicitationFailed(ch));
#endif
      (void)0; //make the thing happy
      break;

    case EVSE_LR:   /* 9.7.3.2: the setting of the energy management stays */
      break;

    case EVSE_F0:
      //$LED3 = OFF;
      //when do we go into this state
      SetPilotDutyCycle(ch, 0);
      break;

    default: //"unhandeled cases warning
      (void)0;
  }
}

uint32_t DelayInCurrentState() {
#ifdef EV_CONFIG
  DetermineEvState(A, DELAY_FINISHED);
#else
  DetermineEvseState(A, DELAY_FINISHED);
#endif
  return 0;
}

uint8_t InLINState(uint8_t ch) {
  if (ch) {
    return Ev_State[B] == EV_LN || Ev_State[B] == EV_LR || Evse_State[B] == EVSE_LT || Evse_State[B] == EVSE_LN || Evse_State[B] == EVSE_LR;
  } else {
    return Ev_State[A] == EV_LN || Ev_State[A] == EV_LR || Evse_State[A] == EVSE_LT || Evse_State[A] == EVSE_LN || Evse_State[A] == EVSE_LR;
  }
}

/*******************************************************
 * Lookup Functions
 ********************************************************/

uint8_t LookupPilotState(uint8_t byte_value) {
  if (byte_value > STATE_A_MIN)
    return STATE_A;
  else if ((byte_value > STATE_B_MIN) && (byte_value < STATE_B_MAX))
    return STATE_B;
  else if ((byte_value > STATE_C_MIN) && (byte_value < STATE_C_MAX))
    return STATE_C;
  else if ((byte_value > STATE_D_MIN) && (byte_value < STATE_D_MAX))
    return STATE_D;
  else if ((byte_value > STATE_E_MIN) && (byte_value < STATE_E_MAX))
    return STATE_E;
  else if ((byte_value > STATE_R_MIN) && (byte_value < STATE_R_MAX))
    return STATE_R;
  else if ((byte_value > STATE_F_MIN) && (byte_value < STATE_F_MAX))
    return STATE_F;
  else if ((byte_value >= STATE_E_MAX) && (byte_value < CP_LEVEL_6_LOWEST))
    return STATE_IL;
  else
    return STATE_I;
}

uint8_t LookupProxState(uint8_t byte_value) {

#ifdef DISABLE_PROX_CHECKING

  #ifdef TYPE_I_COUPLER
    return IEC_J1772_RELEASED;
  #else
    return IEC_63A;
  #endif

#else

  if ((byte_value >= IEC_PROX_ERROR_HIGH_MIN)) // no IEC_PROX_ERROR_HIGH_MAX because ff is already the ceiling
    return IEC_ERROR_HIGH;
  else if ((byte_value >= IEC_PROX_DISCONNECTED_MIN) && (byte_value <= IEC_PROX_DISCONNECTED_MAX))
    return IEC_DISCONNECTED;
  else if ((byte_value >= IEC_PROX_RESERVED_HIGH_MIN) && (byte_value <= IEC_PROX_RESERVED_HIGH_MAX))
    return IEC_RESERVED_HIGH;
  else if ((byte_value >= IEC_PROX_13A_MIN) && (byte_value <= IEC_PROX_13A_MAX))
    return IEC_13A;
  else if ((byte_value >= IEC_PROX_20A_MIN) && (byte_value <= IEC_PROX_20A_MAX))
    return IEC_20A;
  else if ((byte_value >= IEC_PROX_RESERVED_BUTTON_DOWN_MIN) && (byte_value <= IEC_PROX_RESERVED_BUTTON_DOWN_MAX))
    return IEC_J1772_PRESSED;
  else if ((byte_value >= IEC_PROX_32A_MIN) && (byte_value <= IEC_PROX_32A_MAX))
    return IEC_32A;
  else if ((byte_value >= IEC_PROX_RESERVED_BUTTON_UP_MIN) && (byte_value <= IEC_PROX_RESERVED_BUTTON_UP_MAX))
    return IEC_J1772_RELEASED;
  else if ((byte_value >= IEC_PROX_63A_MIN) && (byte_value <= IEC_PROX_63A_MAX))
    return IEC_63A;
  else if ((byte_value >= IEC_PROX_RESERVED_LOW_MIN) && (byte_value <= IEC_PROX_RESERVED_LOW_MAX))
    return IEC_RESERVED_LOW;
  else if (byte_value <= IEC_PROX_ERROR_LOW_MAX) // no IEC_PROX_ERROR_LOW_MIN because 00 is already the floor
    return IEC_ERROR_LOW;

  return IEC_ERROR_LOW; // not reached: the ranges above cover 0x00..0xFF with no gap (checked when the constants were ported); the reference fell off the end here

#endif
}

uint8_t LookupDutyState(uint8_t duty) {
  if (3 <= duty && duty <= 7)
    return DIGITAL_DUTY;
  else if (8 <= duty && duty <= 97)
    return J1772_DUTY;
  else
    return ERROR_DUTY;
}

/*******************************************************
 * Duty Cycle
 ********************************************************/

void SetPilotDutyCycle(uint8_t ch, uint8_t duty) {
  if (duty == 0) {
    hal_pilot_drive(ch, HAL_PILOT_LOW, 0);               /* negative level, PWM unit stopped */
  } else if (duty == 100) {
    hal_pilot_drive(ch, HAL_PILOT_HIGH, 0);              /* positive level, PWM unit stopped */
  } else if ((duty >= 6) && (duty <= 97)) {
    hal_pilot_drive(ch, HAL_PILOT_PWM, duty);
  } else {
    hal_pilot_drive(ch, HAL_PILOT_OFF, 0);               /* PWM unit stopped, level unchanged */
  }
}

uint8_t duty2amps(uint8_t dc) {
  if (dc < 8) return 0;
  if (dc < 10) return 6;
  if (dc <= 85) return (uint8_t)(dc * 3 / 5);                /* J1772 Table 6: 0.6 A per % up to 85 % = 51 A */
  if (dc < 97) return (uint8_t)((dc - 64) * 5 / 2);
  if (dc < 98) return 80;
  return 0; // error value
}

uint8_t amps2duty(uint8_t amp) {
  if (amp < 6) return 100; //FIXME error value
  if (amp > PWM_MAX_AMPS) amp = PWM_MAX_AMPS;   /* the PWM duty signals at most 80 A (96 %); the reference returned 100 % (no current) above 80 A */
  if (amp <= 51) return (uint8_t)((amp * 5) / 3);
  if (amp < 55) return 85;                                   /* 52 to 54 A: the next step above 51 A is 86 % = 55 A */
  return (uint8_t)(((amp * 2) / 5) + 64);
}

/*******************************************************
 * EV Max C
 ********************************************************/

void update_ev_maxc_pwm(uint8_t ch) {
  three_phase_currents_t temp;
  if (PILOT_PRESENT(ch)) {
    temp.pwm     = duty2amps(Majority_Duty_Cycle[ch]);
    temp.C1_L1   = temp.pwm;
    temp.C2_L2   = temp.pwm;
    temp.C3_L3   = temp.pwm;
    temp.C4_N    = temp.pwm;
    ev_max_c[ch] = DetermineEvMaxC(ch, temp);
  } else { //pwm mode, but duty cycle is invalid
    ev_max_c[ch].pwm   = 0;
    ev_max_c[ch].C1_L1 = 0;
    ev_max_c[ch].C2_L2 = 0;
    ev_max_c[ch].C3_L3 = 0;
    ev_max_c[ch].C4_N  = 0;
  }
}

/*******************************************************
 * Current coding and connection types (J3068 9.7.3.4, 9.7.3.5, 5.5.2.9, Tables 10 and 11)
 *
 * The proximity resistor of a J3068 AC6 connector codes 13, 20, 32 or 63 A (70 A single-phase, two wires). A connector rated between 32 A
 * and 63 A (70 A), such as 48 A, carries the 32 A resistor; one rated above 63 A (70 A) carries the 63 A (70 A) resistor. For the 32 A and the
 * 63 A (70 A) codings Table 10 adds "or higher if permitted by LIN signals": the SE may offer, and the EV may draw, more than the coding
 * shows only when the connection types rule out an EV cable assembly and a dumb coupler adapter. Otherwise (the types do not match, a node
 * did not send its type, or the SE has a socket-outlet) both fall back to the coding: 63 A with more than two wires, 70 A with two.
 * The coding is read again on every pass, so the limit follows a coding that changes during the session. With EV_ACCEPT_J1772_PROX (config.h)
 * a J3068 AC6 inlet also accepts a J1772 connector's proximity values: no coding, the SE's pilot limits, and 0 A while S3 is pressed.
 * Where each side applies the rule, its comment states that part: coding_limit_amps(), coding_may_be_exceeded() and DetermineEvMaxC()
 * below (both roles), se_offer_limit() and se_coding_limit() in evse_smarts.c (the SE).
 ********************************************************/

/* the SE has a connector (case C) of the same coupler as the EV's inlet: nothing can sit between them */
bool connection_types_rule_out_adapters(uint8_t se_type, uint8_t ev_type) {
  switch (se_type) {
    case CONNTP_TYPE_1: return (ev_type == CONNTP_TYPE_1) || (ev_type == CONNTP_CCS_1);   /* J1772 connector: J1772 or CCS1 inlet */
    case CONNTP_TYPE_2: return (ev_type == CONNTP_TYPE_2) || (ev_type == CONNTP_CCS_2);   /* J3068 AC6 connector: J3068 AC6 or CCS2 inlet */
    case CONNTP_CCS_1:
    case CONNTP_CCS_2:
    case CONNTP_3400:   return ev_type == se_type;
    default:            return FALSE;   /* a socket-outlet (an EV cable assembly may be in use), not specified, Error, Not Available */
  }
}

/* the current a coding shows: the 63 A resistor means 70 A on two wires (single-phase) */
uint8_t coding_limit_amps(uint8_t coded_amps, bool two_wire) {
  return ((coded_amps == 63U) && two_wire) ? 70U : coded_amps;
}

/* the 32 A and 63 A (70 A) codings may be exceeded when the connection types allow it (Table 10: "or higher if permitted by LIN signals") */
bool coding_may_be_exceeded(uint8_t coded_amps) {
  return (coded_amps == 32U) || (coded_amps == 63U);
}

three_phase_currents_t DetermineEvMaxC(uint8_t ch, three_phase_currents_t evse_max_c) {
  uint8_t cordset_max_c = 255;

#ifdef EV_CONFIG //only check cordset as an EV
  if (ev_stop_since[ch] || (ev_s2_closed_p(ch) && !inlet_locked_p(ch))) {   /* 9.7.4.1: the EV stops; 10.8.5.1: the inlet has opened */
    evse_max_c.pwm = 0; evse_max_c.C1_L1 = 0; evse_max_c.C2_L2 = 0; evse_max_c.C3_L3 = 0; evse_max_c.C4_N = 0;
    return evse_max_c;
  }
#ifndef TYPE_I_COUPLER 
  cordset_max_c = 0;
  switch (IEC_Prox_Voltage[ch]) {
    case IEC_13A:
      cordset_max_c = 13;
      break;
    case IEC_20A:
      cordset_max_c = 20;
      break;
    case IEC_32A:
      cordset_max_c = 32;
      break;
    case IEC_63A:
      cordset_max_c = 63;   /* 70 A on two wires: below */
      break;
#ifdef EV_ACCEPT_J1772_PROX
    case IEC_J1772_RELEASED:   /* a J1772 connector on this J3068 AC6 inlet (Table 11, S3 closed): it has no current coding, so the SE's pilot
                                  limits (its PWM duty, at most 80 A, or its LIN currents) */
      cordset_max_c = 255;
      break;
    case IEC_J1772_PRESSED:    /* S3 open, the latch pressed: 0 A (prox_safe_to_energize is false too) */
#endif
    case IEC_ERROR_LOW:     //set to zero for these cases above
    case IEC_ERROR_HIGH:
    case IEC_DISCONNECTED:
    default:
      (void)0; //unhandeled cases warning
  }
  if ((cordset_max_c != 0U) && (cordset_max_c != 255U)) {   /* a coding was read; it is read again on every pass, so a coding that changes during the session is followed */
    bool two_wire = lin_cp_two_wire(ch);   /* Init: the SE provides contact 1 only, or the EV draws single-phase only (lin-cp.c) */
    /* 9.7.3.4: in LIN mode, with the connection types known and ruling out an EV cable assembly and a dumb adapter, the 32 A and 63 A (70 A)
       codings do not limit the load (the LIN signals do); otherwise the coding does */
    if (coding_may_be_exceeded(cordset_max_c) && ((Ev_State[ch] == EV_LN) || (Ev_State[ch] == EV_LR)) &&
        connection_types_rule_out_adapters(lin_cp_se_connection_type(ch), EV_CONNTP)) {
      cordset_max_c = 255;
    } else {
      cordset_max_c = coding_limit_amps(cordset_max_c, two_wire);
    }
  }
#endif

#endif

  // Take the min of the EV_MAX_CURRENT_L and cordset_max_c
  if (EV_MAX_CURRENT_L < cordset_max_c) cordset_max_c = EV_MAX_CURRENT_L;

  if (cordset_max_c < evse_max_c.pwm) evse_max_c.pwm = cordset_max_c;
  if (cordset_max_c < evse_max_c.C1_L1) evse_max_c.C1_L1 = cordset_max_c;
  if (cordset_max_c < evse_max_c.C2_L2) evse_max_c.C2_L2 = cordset_max_c;
  if (cordset_max_c < evse_max_c.C3_L3) evse_max_c.C3_L3 = cordset_max_c;
  if (cordset_max_c < evse_max_c.C4_N) evse_max_c.C4_N = cordset_max_c;

#ifdef EV_CONFIG //only check prox as an EV
  if (!prox_safe_to_energize[ch] || ((EV_MIN_CURRENT_L < 254U) && (cordset_max_c < EV_MIN_CURRENT_L))) {   /* 254, 255: the EV gives no minimum */          //should never be set below EV min current but set to 0 to avoid inverter faults if it does
    evse_max_c.pwm   = 0;
    evse_max_c.C1_L1 = 0;
    evse_max_c.C2_L2 = 0;
    evse_max_c.C3_L3 = 0;
    evse_max_c.C4_N  = 0;
    //$(void)oem_ramp_down();
  }
#endif

  return evse_max_c;
}

/*******************************************************
 * VEHICLE MANAGEMENT SYSTEM (VMS)
 *******************************************************/

EV_STATE ev_state(uint8_t ch) { return Ev_State[ch]; }

#ifdef __HIWARE__
#pragma INLINE
#endif
bool evse_present_p(uint8_t ch) {
#ifndef DISABLE_EVSE_CHECKING
  return (((Ev_State[ch] == EV_B2) ||
           (Ev_State[ch] == EV_C2) ||
           (Ev_State[ch] == EV_NN) ||
           (Ev_State[ch] == EV_NR) ||
           (Ev_State[ch] == EV_LN) ||
           (Ev_State[ch] == EV_LR)) //&&
          //ev_max_c != 0);
  );
#else
  return 1;
#endif
}

#ifdef __HIWARE__
#pragma INLINE
#endif
bool charging_evse_present_p(uint8_t ch) {
#ifndef DISABLE_EVSE_CHECKING
  return (((Ev_State[ch] == EV_C2) ||
           (Ev_State[ch] == EV_NR) ||
           (Ev_State[ch] == EV_LR)) &&
          ev_max_c[ch].pwm != 0);
#else
  return 1;
#endif
}

#ifdef __HIWARE__
#pragma INLINE
#endif
bool lin_evse_present_p(uint8_t ch) {
  return ((Ev_State[ch] == EV_LN) ||
          (Ev_State[ch] == EV_LR));
}

#ifdef __HIWARE__
#pragma INLINE
#endif
bool evse_prox_present_p(uint8_t ch) {
  return !((IEC_Prox_Voltage[ch] == IEC_DISCONNECTED) ||
           (IEC_Prox_Voltage[ch] == IEC_ERROR_HIGH  ));  //Don't immobilize a vehicle if its inlet is disconnected.
}


#define POWER_UNAVAILABLE_SLEEP_COUNT 60 // 1 minute
static int8_t power_unavailable_sleep_count; //starts at POWER_UNAVAILABLE_SLEEP_COUNT: pilot_data_init()
uint8_t power_unavailable_sleep_p(void) {
  if (Ev_State[A] == EV_B1) {
    if (power_unavailable_sleep_count <= 0) {
      return 1;
    }
    --power_unavailable_sleep_count;
  } else {
    power_unavailable_sleep_count = POWER_UNAVAILABLE_SLEEP_COUNT;
  }
  return 0;
}

/* The start-up clears RAM and has no copy-down (ports/s12g96/src/s12g96_reset.c): what the reference port gave these objects as
   initialisers is set here, once, by lincp_data_init(). */
void pilot_data_init(void) {
  Ev_State[A] = EV_F1;
  Ev_State[B] = EV_F1;
  power_unavailable_sleep_count = POWER_UNAVAILABLE_SLEEP_COUNT;
}

uint32_t process_enable_pwmA(void *param) {
  PrintConsoleString("Enabling PWM A\r\n", 0);
  inhibit_StateB2[A] = NOT_INHIBITED;
  return 0;
}

uint32_t process_enable_pwmB(void *param) {
  PrintConsoleString("Enabling PWM B\r\n", 0);
  inhibit_StateB2[B] = NOT_INHIBITED;
  return 0;
}

uint32_t process_disable_pwmA(void *param) {
  uint32_t disable_pwm_duration = *((uint32_t *)param);

  if (inhibit_StateB2[A] != NOT_INHIBITED) {
    PrintConsoleString("PWM already disabled!\r\n", 0);
  } else {
    PrintConsoleString("Disabling PWM A for: ", 0);
    PrintConsoleHex((disable_pwm_duration >> 16) & 0xFFFF);
    PrintConsoleHex(disable_pwm_duration & 0xFFFF);
    PrintConsoleString("\r\n: ", 0);

    // FIXME: State B2 should only be inhibited 10 times before
    // an unplug
    if (disable_pwm_duration == 0) {
      DetermineEvseState(A, PWM_DISABLE_TILL_UNPLUG);
    } else {
      // FIXME: Should this be disable till cleared?
      DetermineEvseState(A, PWM_DISABLE_TILL_UNPLUG);
      schedule_if_unscheduled(disable_pwm_duration,
                              process_enable_pwmA, 0);
    }
  }
  return 0;
}

uint32_t process_disable_pwmB(void *param) {
  uint32_t disable_pwm_duration = *((uint32_t *)param);

  if (inhibit_StateB2[B] != NOT_INHIBITED) {
    PrintConsoleString("PWM already disabled!\r\n", 0);
  } else {
    PrintConsoleString("Disabling PWM B for: ", 0);
    PrintConsoleHex((disable_pwm_duration >> 16) & 0xFFFF);
    PrintConsoleHex(disable_pwm_duration & 0xFFFF);
    PrintConsoleString("\r\n: ", 0);

    // FIXME: State B2 should only be inhibited 10 times before
    // an unplug
    if (disable_pwm_duration == 0) {
      DetermineEvseState(B, PWM_DISABLE_TILL_UNPLUG);
    } else {
      // FIXME: Should this be disable till cleared?
      DetermineEvseState(B, PWM_DISABLE_TILL_UNPLUG);
      schedule_if_unscheduled(disable_pwm_duration,
                              process_enable_pwmB, 0);
    }
  }
  return 0;
}

/*******************************************************
 * Prox
 ********************************************************/

void ResetEVSEProxMode(void) {
  ProxSum      = 0;
  ProxSumCount = 0;
  EVSEProxMode = EVSE_LEARN_PROX;
}

void EVSELearnProx(void) {

  if (EVSEProxMode == EVSE_LEARN_PROX) {
    if (ProxSumCount >= 32) {

      //should be power of 2^5 = 32
      ProxSum = ProxSum / ProxSumCount;

      if (ProxSum > 25)
        EVSEProxValueMin = ProxSum - 25;
      else
        EVSEProxValueMin = 0;

      if (ProxSum < 230)
        EVSEProxValueMax = ProxSum + 25;
      else
        EVSEProxValueMax = 255;

      if (EVSEProxValueMin < 15)
        ResetEVSEProxMode();
      else
        EVSEProxMode = EVSE_LOCK_PROX;
    }
  }
}

uint8_t prox_safe_to_energize_filter_func(uint8_t prox_state) {
#ifdef TYPE_I_COUPLER
  return ((IEC_PROX_VOLTAGE)prox_state == IEC_J1772_RELEASED);
#else
  return (((IEC_PROX_VOLTAGE)prox_state == IEC_13A) ||
#ifdef EV_ACCEPT_J1772_PROX
          ((IEC_PROX_VOLTAGE)prox_state == IEC_J1772_RELEASED) ||   /* a J1772 connector, S3 closed (config.h) */
#endif
          ((IEC_PROX_VOLTAGE)prox_state == IEC_20A) ||
          ((IEC_PROX_VOLTAGE)prox_state == IEC_32A) ||
          ((IEC_PROX_VOLTAGE)prox_state == IEC_63A));
#endif
}

/* How many of the last pilot samples show one of the levels that a table names. A table and a pointer, not a function called for each sample: the state machines ask several times in a tick (docs/TIMING.md) */
#define LEVELS ((uint8_t)STATE_IL + 1U)
/*                                          A  B  C  D  E  F  R  I  IL */
static const uint8_t level_12[LEVELS]      = { 1, 0, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t level_9[LEVELS]       = { 0, 1, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t level_6[LEVELS]       = { 0, 0, 1, 0, 0, 0, 0, 0, 0 };
static const uint8_t level_0[LEVELS]       = { 0, 0, 0, 0, 1, 0, 0, 0, 0 };   /* measured as 0 V */
static const uint8_t below_level_6[LEVELS] = { 0, 0, 0, 1, 1, 0, 0, 0, 1 };

static bool pilot_check(uint8_t ch, const uint8_t *levels, uint8_t threshold) {
  const uint8_t *p = pilot_voltage_filter[ch].filter, *end = p + pilot_voltage_filter[ch].size;
  uint8_t found = 0;
  for (; p != end; p++) {
    if (*p < LEVELS) found = (uint8_t)(found + levels[*p]);
  }
  return (bool)(found >= threshold);
}

bool pilot_check_state_A(uint8_t ch, uint8_t threshold) { return pilot_check(ch, level_12, threshold); }
bool pilot_check_state_B(uint8_t ch, uint8_t threshold) { return pilot_check(ch, level_9, threshold); }
bool pilot_check_state_C(uint8_t ch, uint8_t threshold) { return pilot_check(ch, level_6, threshold); }
bool pilot_check_state_E(uint8_t ch, uint8_t threshold) { return pilot_check(ch, level_0, threshold); }
bool pilot_check_below_level_6(uint8_t ch, uint8_t threshold) { return pilot_check(ch, below_level_6, threshold); }

/*******************************************************
 * Arbitrary Filter Code
 ********************************************************/

#ifdef EV_CONFIG
/* The EV's reading of a PWM pilot, made to ride through noise. A measurement is one whole period in 4 ms; one whose length cannot be a pilot's says nothing about the duty. The duty is the median of
   the last PWM_MEDIAN good ones, so single wild values do not count. A change of more than PWM_STEP is taken over as soon as the median shows it; a smaller one only when it has lasted for
   PWM_SETTLE, so the limit does not move with the jitter. The pilot counts as there from 8 good measurements in 12, and as gone when at most 2 in 12 have been good for PWM_LOST: until then the last
   duty stands. Both times are far below the seconds that the EV has to follow the pilot (J3068 9.7.3.6: TEVadapt, 5 s) */
#define PWM_MEDIAN 24U      /* 96 ms; a new duty shows after half of them */
#define PWM_STEP   30       /* tenths of a per cent */
#define PWM_BAND   7        /* a deviation from the duty in use that is no more than rounding and jitter */
#define PWM_SETTLE 200UL    /* ms */
#define PWM_LOST   200UL
#define PWM_UNSURE 3000UL   /* with the median still within TEVadapt */
#define PWM_NO_OFFER 80U    /* below 8 % the pilot offers no current ... */
#define PWM_LEAST_OFFER 100U /* ... and 8 to 10 % are 6 A (J1772 Table 6) */
static volatile uint16_t pwm_duty_ring[2][PWM_MEDIAN];   /* tenths of a per cent, written by the edge interrupt */
static volatile uint8_t pwm_duty_index[2], pwm_duty_count[2];
static uint32_t pwm_lost_since[2], pwm_drift_since[2];
static volatile uint32_t pwm_sure_at[2];                 /* the last measurement without a late edge; 0: none of this pilot */

static void duty_ring_add(uint8_t ch, uint16_t tenths) {
  pwm_duty_ring[ch][pwm_duty_index[ch]] = tenths;
  pwm_duty_index[ch] = (uint8_t)((pwm_duty_index[ch] + 1U) % PWM_MEDIAN);
  if (pwm_duty_count[ch] < PWM_MEDIAN) pwm_duty_count[ch]++;
}

/* a good measurement. One that shows less than the duty in use does not start the 3 s of Pilot_Duty_Bounds() again: then a lower offer is followed in any mixture of good measurements and late edges, by the median
   or by the lower bound */
void Pilot_Duty_Add(uint8_t ch, uint16_t tenths) {
  if (Majority_Duty_Cycle[ch] == 0U || tenths + PWM_BAND >= 10U * (uint16_t)Majority_Duty_Cycle[ch]) pwm_sure_at[ch] = GetCurrentRTITime() | 1U;
  duty_ring_add(ch, tenths);
}

/* An edge came while the interrupts were held off, so the duty is only known to lie between two bounds. The last good duty stands, but not above the upper bound; and when no measurement has been good
   for PWM_UNSURE the lower one counts, so that the EV never takes more than the SE offers for longer than it may take to follow a lower offer. While the pilot has been an offer and the upper bound still
   is one, a lower bound below 8 % counts as 6 A, the least that a pilot can offer: an SE that stops ends the PWM, and that is seen at once */
void Pilot_Duty_Bounds(uint8_t ch, uint16_t least, uint16_t most) {
  if (!pwm_sure_at[ch]) pwm_sure_at[ch] = GetCurrentRTITime() | 1U;      /* the time counts from the first measurement of this pilot */
  if ((uint32_t)((GetCurrentRTITime() | 1U) - pwm_sure_at[ch]) < PWM_UNSURE) {
    if (pwm_duty_count[ch] && most + PWM_BAND < 10U * (uint16_t)Majority_Duty_Cycle[ch]) duty_ring_add(ch, most);
    return;
  }
  if (least < PWM_NO_OFFER) {
    if (PWM_present[ch] && most >= PWM_NO_OFFER) least = (most < PWM_LEAST_OFFER) ? most : PWM_LEAST_OFFER;
    else least = 0U;                           /* not the 5 % of a station that asks for digital communication, either */
  }
  duty_ring_add(ch, least);
}

static uint16_t pwm_duty_median(uint8_t ch, uint8_t n) {
  uint16_t v[PWM_MEDIAN], x;
  uint8_t i, k;
  for (i = 0; i < n; i++) {                    /* sorted as they are read */
    x = pwm_duty_ring[ch][i];
    for (k = i; k > 0U && v[k - 1U] > x; k--) v[k] = v[k - 1U];
    v[k] = x;
  }
  return (n & 1U) ? v[n >> 1] : (uint16_t)((v[(n >> 1) - 1U] + v[n >> 1]) >> 1);
}

static void process_pwm_pilot(uint8_t ch) {
  uint32_t now = GetCurrentRTITime() | 1U;
  uint8_t n = pwm_duty_count[ch];
  if (!pilot_period_filter[ch].needs_processing) return;
  pilot_period_filter[ch].needs_processing = 0;

  if (filter_check_for_val(&pilot_period_filter[ch], 1, FILTER_NOM_THRESH, NULL)) {
    pilot_in_range[ch] = TRUE;
    pwm_lost_since[ch] = 0;
  } else if (!pilot_in_range[ch] || filter_check_for_val(&pilot_period_filter[ch], 1, 3, NULL)) {
    pwm_lost_since[ch] = 0;
  } else if (!pwm_lost_since[ch]) {
    pwm_lost_since[ch] = now;
  } else if ((uint32_t)(now - pwm_lost_since[ch]) >= PWM_LOST) {
    pilot_in_range[ch] = FALSE;
    pwm_lost_since[ch] = 0;
    pwm_duty_count[ch] = 0;                    /* what comes back is measured afresh */
    pwm_duty_index[ch] = 0;
    pwm_sure_at[ch] = 0;
    Majority_Duty_Cycle[ch] = 0;
  }

  if (pilot_in_range[ch] && n >= FILTER_NOM_THRESH) {
    int16_t duty = (int16_t)pwm_duty_median(ch, n), off = (int16_t)(duty - 10 * (int16_t)Majority_Duty_Cycle[ch]);
    if (off < 0) off = (int16_t)-off;
    if (off <= PWM_BAND) {
      pwm_drift_since[ch] = 0;
    } else if (off > PWM_STEP || (pwm_drift_since[ch] && (uint32_t)(now - pwm_drift_since[ch]) >= PWM_SETTLE)) {
      Majority_Duty_Cycle[ch] = (uint8_t)((duty + 5) / 10);
      pwm_drift_since[ch] = 0;
    } else if (!pwm_drift_since[ch]) {
      pwm_drift_since[ch] = now;
    }
  }
  PWM_present[ch] = (bool)(LookupDutyState(Majority_Duty_Cycle[ch]) == J1772_DUTY);
  PWM_5duty[ch]   = (bool)(LookupDutyState(Majority_Duty_Cycle[ch]) == DIGITAL_DUTY);
}
#endif

uint32_t ProcessFilters(void *unused) {
  int8_t neg_pilotA_voltage, pilotA_voltage, proxA_voltage;
#ifndef CH_A_ONLY
  int8_t neg_pilotB_voltage, pilotB_voltage, proxB_voltage;
#endif
  (void)unused;

  //PILOTA
  if (pilot_voltage_filter[A].needs_processing) {
    pilotA_voltage = filter_check_majority(&pilot_voltage_filter[A]);
    //SendString(&print_c2buf, "paf:", 0);
    //SendHexValue(&print_c2buf, FALSE, pilotA_voltage);
    //SendString(&print_c2buf, "\r\n", 0);
    if (pilotA_voltage != -1)
      Pilot_Voltage[A] = (PILOT_VOLTAGE)pilotA_voltage;
    pilot_voltage_filter[A].needs_processing = 0;
  }

  //NEGATIVE PILOT A
  if (pilot_voltage_neg_filter[A].needs_processing) {
    neg_pilotA_voltage = filter_check_majority(&pilot_voltage_neg_filter[A]);
    if (neg_pilotA_voltage != -1)
      Negative_Pilot_Voltage[A] = (PILOT_VOLTAGE)neg_pilotA_voltage;
    pilot_voltage_neg_filter[A].needs_processing = 0;
  }

#ifndef CH_A_ONLY
  //PILOTB
  if (pilot_voltage_filter[B].needs_processing) {
    pilotB_voltage = filter_check_majority(&pilot_voltage_filter[B]);
    if (pilotB_voltage != -1)
      Pilot_Voltage[B] = (PILOT_VOLTAGE)pilotB_voltage;
    pilot_voltage_filter[B].needs_processing = 0;
  }

  //NEGATIVE PILOT B
  if (pilot_voltage_neg_filter[B].needs_processing) {
    neg_pilotB_voltage = filter_check_majority(&pilot_voltage_neg_filter[B]);
    if (neg_pilotB_voltage != -1)
      Negative_Pilot_Voltage[B] = (PILOT_VOLTAGE)neg_pilotB_voltage;
    pilot_voltage_neg_filter[B].needs_processing = 0;
  }
#endif

  //PROX A
  if (prox_voltage_filter[A].needs_processing) {
    //Prox Voltage
    proxA_voltage = filter_check_majority(&prox_voltage_filter[A]);
    if (proxA_voltage != -1) {
      IEC_Prox_Voltage[A] = (IEC_PROX_VOLTAGE)proxA_voltage;
    }

    //Prox Safe to energize
#ifdef EV_CONFIG
    prox_safe_to_energize[A] = //this may need to change
        filter_check_for_val(&prox_voltage_filter[A], 1, FILTER_LOW_THRESH,
                             prox_safe_to_energize_filter_func);
#else
    prox_safe_to_energize[A] = 1;
#endif
    prox_voltage_filter[A].needs_processing = 0;
  }

#ifndef CH_A_ONLY
  //PROX B
  if (prox_voltage_filter[B].needs_processing) {
    //Prox Voltage
    proxB_voltage = filter_check_majority(&prox_voltage_filter[B]);
    if (proxB_voltage != -1) {
      IEC_Prox_Voltage[B] = (IEC_PROX_VOLTAGE)proxB_voltage;
    }

    //Prox Safe to energize
#ifdef EV_CONFIG
    prox_safe_to_energize[B] = //this may need to change
        filter_check_for_val(&prox_voltage_filter[B], 1, FILTER_LOW_THRESH,
                             prox_safe_to_energize_filter_func);
#else
    prox_safe_to_energize[B] = 1;
#endif
    prox_voltage_filter[B].needs_processing = 0;
  }

#endif

  /*    //PILOT IN RANGE
  if(pilot_period_filter.needs_processing){
    pilot_in_range = filter_check_for_val(&pilot_period_filter, 1, FILTER_NOM_THRESH, NULL);
    pilot_period_filter.needs_processing = 0;
  } */

#ifdef EV_CONFIG
  process_pwm_pilot(A);
#ifndef CH_A_ONLY
  process_pwm_pilot(B);
#endif
#endif

  return PROCESS_FILTERS_DELAY;
}

void filter_init(filter_t *f, uint8_t size) {
  f->index            = 0;
  f->size             = size;
  f->needs_processing = 0;
  EmptyBuffers(f->filter, size);
}

void filter_init_value(filter_t *f, uint8_t size, uint8_t value) {
  uint16_t i;
  f->index            = 0;
  f->size             = size;
  f->needs_processing = 0;
  for (i = 0; i < f->size; ++i) {
    f->filter[i] = value;
  }
}

void filter_add(filter_t *f, uint8_t val_to_add) {
  f->index            = (uint8_t)((f->index + 1) % f->size);
  f->filter[f->index] = val_to_add;
  f->needs_processing = 1;
}

uint8_t filter_check_for_val(filter_t *f, uint8_t desired_val, uint8_t num_req, uint8_t (*func)(uint8_t)) {
  uint8_t i;
  uint8_t num_found = 0;
  for (i = 0; i < (f->size); i++) {
    if (func) {
      if ((*func)((f->filter)[i]) == desired_val)
        num_found++;
    } else {
      if ((f->filter)[i] == desired_val)
        num_found++;
    }
  }
  return (num_found >= num_req);
}

int8_t filter_check_majority(filter_t *f) {

  uint8_t counter = 0;
  int8_t x;
  int8_t y = 1;

  for (x = (f->size) - 1; x >= 0; x--) {
    for (y = x; y > 0; y--) {
      if ((f->filter)[x] == (f->filter)[x - y])
        if (counter < 255) counter++;
    }
    if (counter >= ((f->size) / 2)) {
      return (f->filter)[x];
    } else
      counter = 0;
  }

  //No majority found
  return -1;
}

uint8_t filter_avg(filter_t *f) {
  uint8_t i;
  uint16_t avg = 0;
  for (i = 0; i < (f->size); i++)
    avg += (f->filter)[i];
  avg = avg / (f->size);
  return (uint8_t)avg;
}

void EmptyBuffers(unsigned char *ptr, uint16_t length) {
  uint16_t i;
  for (i = 0; i < length; i++) {
    ptr[i] = 0;
  }
}

/*******************************************************
 * Specific Filter Code
 ********************************************************/

#ifdef __HIWARE__
#pragma INLINE
#endif
void Pilot_Voltage_Filter_Add(uint8_t ch, uint8_t value) {
  filter_add(&pilot_voltage_filter[ch], LookupPilotState(value));
  if (pilot_samples[ch] < 255U) pilot_samples[ch]++;   /* the filter holds real samples only once it has had as many as it is long */
}

#ifdef __HIWARE__
#pragma INLINE
#endif
void Pilot_Voltage_Neg_Filter_Add(uint8_t ch, uint8_t value) {
  filter_add(&pilot_voltage_neg_filter[ch], LookupPilotState(value));
}

#ifdef __HIWARE__
#pragma INLINE
#endif
void Pilot_Period_Filter_Add(uint8_t ch, uint8_t value) {
  filter_add(&pilot_period_filter[ch], value);
}

#ifdef __HIWARE__
#pragma INLINE
#endif
void Prox_Voltage_Filter_Add(uint8_t ch, uint8_t value) {
  filter_add(&prox_voltage_filter[ch], LookupProxState(value));
}
