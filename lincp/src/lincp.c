/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * lincp.c - the entry points of lincp (lincp.h): start-up, the periodic tick, the pilot edge measurement, the sample-timeout window,
 * and the main-loop step.
 *
 * The logic is the reference's (commit 83b9ff0): main.c (start-up sequence, main loop) and interrupts.c (the RTI, port-P edge and
 * analog-sample-timeout interrupt routines), with every register access replaced by a call of hal.h and the interrupt routines
 * themselves left to the port, which calls these functions. What is not carried over: the J1939 transmit hook on the timebase
 * timer, the five-minute debug print, and the EV sleep check (the sleep path is re-derived from the standard in its own step).
 */
#include "lincp.h"
#include "lincp_defs.h"
#include "globals.h"
#include "console.h"
#include "scheduler.h"
#include "pilot.h"
#include "lin_sleep.h"
#include "lock.h"
#include "evse_smarts.h"
#include "serialCmds.h"
#include "lin-cp.h"
#include "ids_handler.h"
#include "j3072_handler.h"
#include "info_code_handler.h"
#include "info_codes.h"
#include "lin_cfg_init.h"

#if defined(SE_CONFIG) && defined(LIN_CHARGE_ENABLE)
/* The LIN schedule base time lingen put in the generated configuration is the period at which lincp_tick() calls l_sch_tick():
   a mismatch would stretch or shrink every schedule slot, so it does not compile. (The tick is 1000 us: project decision, 2026-11-20.) */
typedef char lincp_tick_matches_lin_time_base[(LIN_LI0_TIME_BASE_US == LINCP_TICK_US) ? 1 : -1];
#endif

/* ---- state shared by the tick, the edge routine and the window routine ------------------------------------------------ */

static bool    edge_armed[2];       /* the reference's PILOTx_WAKEUP_INTERRUPT_ENABLE */
static uint8_t timeout_counter[2];

/* counter-tick limits derived once from the port's counter frequency: a 1 kHz pilot, with twice the standard's tolerance */
static uint32_t period_min_ticks; /* counter_hz / 1040 */
static uint32_t period_max_ticks; /* counter_hz / 960 */

static bool wakeup_timer = FALSE;

static uint32_t end_Init_Timeout(void *ptr) {
  (void)ptr;
  enable_desire_to_charge(A, CHARGING_DISABLED_START_DELY);
  enable_desire_to_charge(B, CHARGING_DISABLED_START_DELY);
  PrintConsoleString("Startup Timeout Expiry\r\n", 0);
  return 0;
}

static uint32_t wakeup_timeout(void *ptr) {
  (void)ptr;
  wakeup_timer = FALSE;
  return 0;
}

/* ---- start-up --------------------------------------------------------------------------------------------------------- */

/* Everything the reference port initialised in its definitions is set here, because the S12G96 start-up clears RAM and has no
   copy-down (ports/s12g96/src/s12g96_reset.c). Each object keeps the value it had; tests/test_init_values.py checks that byte by byte
   against tests/data/initial_values_<role>.json (taken from the reference port's initialisers). */
void lincp_data_init(void) {
  globals_data_init();
  lin_cp_data_init();
  ids_data_init();
  j3072_data_init();
  info_code_data_init();
  pilot_data_init();
  lin_cfg_init_data();
}

void lincp_init(void) {
  uint32_t hz = hal_counter_hz();
  uint32_t period = hal_tick_period_us();

  lincp_data_init(); /* before anything reads the layer's state, the generated frame buffer included */

  /* the cadence the standard-derived timing constants and the LIN schedule base assume */
  if (period * 100UL < LINCP_TICK_US * 99UL || period * 100UL > LINCP_TICK_US * 101UL) {
    PrintConsoleString("tick period differs from LINCP_TICK_US by more than 1 %\r\n", 0);
  }
  period_min_ticks = hz / 1040UL;
  period_max_ticks = hz / 960UL;

#ifdef LIN_CHARGE_ENABLE
  InitializeLINCP();
#endif

  init_delay_table();
  pilot_init();

#ifdef SE_CONFIG
  /* The supply equipment starts in state A: the pilot is held at the positive level (the reference's port did it in its pin
     set-up, "drive CP line high so LIN possible"). Stated here so the layer's initial state does not depend on that. */
  SetPilotDutyCycle(A, 100);
#ifndef CH_A_ONLY
  SetPilotDutyCycle(B, 100);
#endif
#endif

#ifdef EV_CONFIG
  disable_desire_to_charge(A, CHARGING_DISABLED_START_DELY);
  disable_desire_to_charge(B, CHARGING_DISABLED_START_DELY);
#ifdef J1939_REQD_FOR_CHARGE
  disable_desire_to_charge(A, CHARGING_DISABLED_J1939);
  disable_desire_to_charge(B, CHARGING_DISABLED_J1939);
#endif
  schedule_and_reset(INITIALIZATION_DELAY, end_Init_Timeout, NULL);
#endif

  evse_init_defaults(A, &(evse_state[A]));
  evse_init_defaults(B, &(evse_state[B]));

#ifdef EV_CONFIG
  inlet_init(A);
#ifndef CH_A_ONLY
  inlet_init(B);
#endif
#endif

  PrintConsoleString("Startup\r\n", 0);
}

uint8_t lincp_ev_current_limit(uint8_t ch, uint8_t contact) {
#ifdef EV_CONFIG
  switch (contact) {
    case 0:  return ev_max_c[ch].C1_L1;
    case 1:  return ev_max_c[ch].C2_L2;
    case 2:  return ev_max_c[ch].C3_L3;
    default: return ev_max_c[ch].C4_N;
  }
#else
  (void)ch; (void)contact;
  return 0;
#endif
}

bool lincp_se_set_connector_coding(uint8_t ch, uint8_t coded_amps) {
#ifdef SE_CONFIG
  bool taken;
  hal_irq_state_t s = hal_irq_save();   /* the tick reads what this changes */
  taken = se_set_connector_coding(ch, coded_amps);
  hal_irq_restore(s);
  return taken;
#else
  (void)ch; (void)coded_amps;
  return FALSE;
#endif
}

bool lincp_se_set_safety_limit(uint8_t ch, uint8_t amps) {
#ifdef SE_CONFIG
  bool taken;
  hal_irq_state_t s = hal_irq_save();
  taken = se_set_safety_limit(ch, amps);
  hal_irq_restore(s);
  return taken;
#else
  (void)ch; (void)amps;
  return FALSE;
#endif
}

bool lincp_ev_set_vehicle(uint8_t ch, uint8_t says) {
#ifdef EV_CONFIG
  hal_irq_state_t s;
  if (ch > 1U || says > LINCP_VEHICLE_SILENT) return FALSE;
  s = hal_irq_save();                   /* both together, as the tick sees them */
  ev_sleep_vehicle_silent(ch, (bool)(says == LINCP_VEHICLE_SILENT));
  if (says == LINCP_VEHICLE_WANTS) {
    enable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);
  } else {
    disable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);
  }
  hal_irq_restore(s);
  return TRUE;
#else
  (void)ch; (void)says;
  return FALSE;
#endif
}

bool lincp_report_fault(uint8_t ch, bool fault) {
  if (ch > 1U) return FALSE;
  if (fault) {
    disable_desire_to_charge(ch, CHARGING_DISABLED_ERROR);
  } else {
    enable_desire_to_charge(ch, CHARGING_DISABLED_ERROR);
  }
  return TRUE;
}

bool lincp_ev_present_current_set(uint8_t ch, const uint8_t amps[4]) {
#ifdef EV_CONFIG
  hal_irq_state_t s;
  if (ch > 1U) return FALSE;
  s = hal_irq_save();                   /* the four belong together */
  ev_present_current_set(ch, amps);
  hal_irq_restore(s);
  return TRUE;
#else
  (void)ch; (void)amps;
  return FALSE;
#endif
}

bool lincp_ev_set_fixed_load(uint8_t ch, bool needs_ev_min) {
#ifdef EV_CONFIG
  hal_irq_state_t s;
  if (ch > 1U) return FALSE;
  s = hal_irq_save();
  lin_cp_ev_fixed_load_set(ch, needs_ev_min);
  hal_irq_restore(s);
  return TRUE;
#else
  (void)ch; (void)needs_ev_min;
  return FALSE;
#endif
}

void lincp_reset_cause(uint8_t cause) {
#ifdef SE_CONFIG
  if (cause == LINCP_RESET_SYSTEM) {
    lin_cp_note_mcu_reset();
  }
#else
  (void)cause;   /* the EV's own report of a reset (Table 15 value 0x15) is not wired yet */
#endif
}

bool lincp_in_operation(void) { return lin_cp_in_operation(A); }

/* ---- the periodic tick (the reference's RTI interrupt routine) ---------------------------------------------------------- */

void lincp_tick(void) {
  static uint8_t PilotSample = 0, ProxSample = 0, LINState = 0;

#ifdef EV_CONFIG
  inlet_tick(A);
  DetermineEvState(A, NO_CODE);
#ifndef CH_A_ONLY
  inlet_tick(B);
  DetermineEvState(B, NO_CODE);
#endif
#endif

#ifdef SE_CONFIG
  DetermineEvseState(A, NO_CODE);
#ifndef CH_A_ONLY
  DetermineEvseState(B, NO_CODE);
#endif
#endif

  /* sample the pilots: channel A in phase 0 of 4 ticks, channel B in phase 2 */
  PilotSample++;
  PilotSample %= 4;

  switch (PilotSample) {
    case 0:
      edge_armed[A] = TRUE;
      edge_armed[B] = FALSE;
      hal_pilot_edge_arm(A, TRUE); /* rising edge; also clears stale flags */
      hal_pilot_window_restart();
      break;

    case 2:
#ifndef CH_A_ONLY
      edge_armed[A] = FALSE;
      edge_armed[B] = TRUE;
      hal_pilot_edge_arm(B, TRUE);
      hal_pilot_window_restart();
#endif
      break;

    default:
      break;
  }

  /* sample the proximity inputs every second tick */
  ProxSample++;
  ProxSample %= 2;
  if (!ProxSample) {
    Prox_Voltage_Filter_Add(A, hal_prox_sample(A));
#ifndef CH_A_ONLY
    Prox_Voltage_Filter_Add(B, hal_prox_sample(B));
#endif
  }

  /* LIN-CP service */
#if defined(LIN_CHARGE_ENABLE)
  LINState++;
  LINState %= RTI_TICKS_PER_LINCP_LOOP;
  if (LINState == 0) {
    DetermineLINCPState(A, continueOnLIN);
#ifndef CH_A_ONLY
    DetermineLINCPState(B, continueOnLIN);
#endif
  }
#ifdef EV_CONFIG
  else {
    lin_cp_ev_pages(A);
#ifndef CH_A_ONLY
    lin_cp_ev_pages(B);
#endif
  }
#endif

#ifdef SE_CONFIG
  (void)l_sch_tick(LI0);
#ifndef CH_A_ONLY
  (void)l_sch_tick(LI1);
#endif
#endif
#endif

  run_due_function();   /* at most one scheduled function a tick; a restart it asks for is the next pass's work */
  update_delay_count();
}

/* ---- pilot edge measurement (the reference's port-P interrupt routine) ------------------------------------------------- */

/* An edge that comes while another interrupt routine runs waits for its end, so `counter` is up to `late` counts after it. The tick and the pilot both take 1 ms: such an error stays for as long as the
   crystals of the two sides need to move the edge out of the tick, seconds at least, and no median helps. A measurement with a late edge still shows that the pilot is there, but of the duty it knows
   only between which bounds it lies (Pilot_Duty_Bounds()) */
#define PILOT_ABOVE_0_V 140U   /* hal_pilot_sample(): 128 is 0 V, and this 1.5 V */
void lincp_pilot_edge(uint8_t ch, bool rising, uint16_t counter, uint16_t late) {
  static uint8_t  second[2];
  static uint16_t last_rising[2];
  static uint16_t high_time[2];
#ifdef EV_CONFIG
  static uint16_t rise_late[2], fall_late[2], sure_cycle[2];
  static bool gap_over[2];   /* the low half was over before its falling edge was served */
#else
  (void)late;                /* the SE takes no time from its own pilot */
#endif

  if (ch > B || !edge_armed[ch]) return;

  if (rising) {
    uint16_t cycle_time;
    hal_pilot_edge_arm(ch, FALSE); /* next: the falling edge */
    hal_pilot_window_restart();
    timeout_counter[ch] = 0;
    cycle_time = (uint16_t)(counter - last_rising[ch]);
    if (second[ch]) {
      hal_delay_us(EDGE_BACKOFF_TIME_US); /* shift the sample from the edge to account for capacitance on the line */
      Pilot_Voltage_Filter_Add(ch, hal_pilot_sample(ch));
#ifdef EV_CONFIG
      /* a period that cannot be a pilot (a missed or an extra edge) counts as no pilot, and its duty as nothing */
      if (((uint32_t)cycle_time + rise_late[ch] > period_min_ticks) && (cycle_time < (uint32_t)period_max_ticks + late) && (high_time[ch] < cycle_time)) {
        Pilot_Period_Filter_Add(ch, 1);
        if (late == 0U && rise_late[ch] == 0U && fall_late[ch] == 0U) {
          sure_cycle[ch] = sure_cycle[ch] ? (uint16_t)((7UL * sure_cycle[ch] + cycle_time + 4U) >> 3) : cycle_time;      /* a mean: what a late edge leaves is measured against it, and one period may be 60 us off */
          Pilot_Duty_Add(ch, (uint16_t)((1000UL * high_time[ch] + (cycle_time >> 1)) / cycle_time));
        } else {
          uint16_t period = sure_cycle[ch] ? sure_cycle[ch] : (uint16_t)((period_min_ticks >> 1) + (period_max_ticks >> 1));
          uint16_t least = (high_time[ch] > fall_late[ch]) ? (uint16_t)(high_time[ch] - fall_late[ch]) : 0U;
          Pilot_Duty_Bounds(ch, (uint16_t)((1000UL * least) / period), (uint16_t)((1000UL * ((uint32_t)high_time[ch] + rise_late[ch])) / period));
        }
      } else if ((rise_late[ch] != 0U || gap_over[ch]) && (uint32_t)cycle_time + rise_late[ch] > 2UL * period_min_ticks && cycle_time < 2UL * period_max_ticks + late &&
                 (uint32_t)high_time[ch] + rise_late[ch] > period_min_ticks && high_time[ch] < (uint32_t)period_max_ticks + fall_late[ch]) {
        /* half of the period was shorter than the wait of its first edge, and what followed are edges of the next period: the pilot is there. If the line was high again after the late falling edge, it was
           the low half that is so short, otherwise the pulse. The falling edge comes one period after the rising one then; one that was only missed comes a pulse later, and the period is no good */
        uint16_t period = (uint16_t)(cycle_time >> 1);
        Pilot_Period_Filter_Add(ch, 1);
        if (gap_over[ch]) Pilot_Duty_Bounds(ch, (uint16_t)((1000UL * (uint16_t)((period > fall_late[ch]) ? period - fall_late[ch] : 0U)) / period), 1000U);
        else Pilot_Duty_Bounds(ch, 0U, (uint16_t)((1000UL * rise_late[ch]) / period));
      } else {
        Pilot_Period_Filter_Add(ch, 0);
      }
#endif
      second[ch] = 0;
      edge_armed[ch] = FALSE; /* done */
      hal_pilot_edge_disarm(ch);
    }
    last_rising[ch] = counter;
#ifdef EV_CONFIG
    rise_late[ch] = late;
#endif
  } else {
    hal_pilot_edge_arm(ch, TRUE); /* next: the rising edge */
    high_time[ch] = (uint16_t)(counter - last_rising[ch]); /* before the backoff delay */
#ifdef EV_CONFIG
    fall_late[ch] = late;
    hal_pilot_window_restart();   /* this may be the edge of the next pulse, when the wait was longer than the first: the rising edge is up to a period away */
#endif
    hal_delay_us(EDGE_BACKOFF_TIME_US);
    {
      uint8_t level = hal_pilot_sample(ch);
#ifdef EV_CONFIG
      gap_over[ch] = (bool)(late != 0U && level > PILOT_ABOVE_0_V);
      if (!gap_over[ch])
#endif
      Pilot_Voltage_Neg_Filter_Add(ch, level);
    }
    second[ch] = 1;
  }
}

/* ---- analog sample timeout (the reference's timer-1 interrupt routine) -------------------------------------------------- */

static void window_expired_channel(uint8_t ch) {
  if (edge_armed[ch]) { /* no PWM was detected in an appropriate period */
    timeout_counter[ch]++;
    timeout_counter[ch] %= 5;
    /* the timeout is five times longer while in LIN, to account for larger gaps */
    if (timeout_counter[ch] == 0 || !InLINState(ch)) {
      uint8_t sample = hal_pilot_sample(ch);
      Pilot_Voltage_Filter_Add(ch, sample); /* positive and negative the same: the signal is not changing */
      Pilot_Voltage_Neg_Filter_Add(ch, sample);
#ifdef EV_CONFIG /* period and duty cycle "invalid" */
      Pilot_Period_Filter_Add(ch, (Pilot_Voltage[ch] == STATE_E) ? 0 : 100);
#endif
      edge_armed[ch] = FALSE;
      hal_pilot_edge_disarm(ch);
    }
  }
}

void lincp_pilot_window_expired(void) {
  window_expired_channel(A);
#ifndef CH_A_ONLY
  window_expired_channel(B);
#endif
  hal_pilot_window_restart();
}

/* ---- the main loop's work ------------------------------------------------------------------------------------------------ */

void lincp_main_step(void) {
  static bool last_wakeup = FALSE;
  static uint32_t filters_at;                            /* when the filters were last worked through (ms) */
  uint32_t now;
  bool wakeup;

  if (console_rx_flag) {
    parse_command(console_rx_buffer);
    console_rx_flag = FALSE;
  }

  process_delay_table(); /* the scheduled functions whose time is over run in the tick */

  now = GetCurrentRTITime();                             /* the pilot and proximity filters take longer than an interrupt may wait, so they are no scheduled event */
  if ((uint32_t)(now - filters_at) >= PROCESS_FILTERS_DELAY) {
    filters_at = now;
    (void)ProcessFilters(NULL);
  }

#ifdef EV_CONFIG
  tell_version();
#endif
  tell_certification();
  tell_identity();
  tell_info_code_changes();

#ifdef CH_A_ONLY
  wakeup = evse_present_p(A);
#else
  wakeup = (evse_present_p(A) || evse_present_p(B));
#endif

  if (wakeup && !last_wakeup) { /* rising edge */
    wakeup_timer = TRUE;
    schedule_and_reset(VMU_WAKEUP_TIME, wakeup_timeout, NULL);
  }

  hal_vmu_wakeup_set(wakeup && (wakeup_timer || j1939_charge_desired[A] || j1939_charge_desired[B]));

  last_wakeup = wakeup;
}
