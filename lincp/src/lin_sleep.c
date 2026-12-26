/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* LIN sleep and wake-up (lin_sleep.h; J3068 10.1). Every time here is measured against the scheduler's clock in the LIN-CP pass (20 ms), so no delay-table entry is used. */
#include "lin-cp.h"
#include "globals.h"
#include "pilot.h"
#include "scheduler.h"
#include "console.h"
#include "utils.h"
#include "lin_cfg_init.h"
#include "info_codes.h"
#include "info_code_handler.h"
#include "lin_sleep.h"
#include "vehicle_data.h"

#define LIN_FRAME_SEEN 0x0003U        /* status word: a frame was received or sent, with or without an error in the response (LIN 2.2A 7.2.5.8) */
#define LIN_SLEEP_COMMAND 0x0008U     /* status word: the go-to-sleep command was received (EV) or sent (SE) */

static void say(uint8_t ch, const char *what, uint8_t cause) {
  PrintConsoleString(what, 0);
  PrintConsoleString(ch ? " ch B: " : " ch A: ", 0);
  PrintConsoleHex(cause);
  PrintConsoleString("\r\n", 0);
}

static bool since(uint32_t t, uint32_t ms) { return (bool)((uint32_t)(GetCurrentRTITime() - t) >= ms); }

/* channel B's LIN interface is inert in the generated configuration: its node counts as asleep */
static bool lin_node_asleep(uint8_t ch) { return ch ? TRUE : (bool)(lin_lld_get_state(LI0) == LIN_NODE_STATE_SLEEP_MODE); }

#ifdef EV_CONFIG

typedef struct {
  uint8_t  state;              /* EV_LIN_SLEEP */
  bool     unconditional;      /* asleep while the station goes on with its headers: they do not wake the EV */
  bool     mute;               /* the node answers no header */
  bool     asked_once;         /* asked_at is valid: the first request since the EV last woke or wanted to charge */
  bool     ask_at_once;        /* woken by headers: if the vehicle still does not want to charge, no EV_SLEEP_DELAY */
  uint8_t  unconditional_n;    /* sleeps of that kind in this connection */
  bool     after_failure;      /* it asked because a negotiation had failed and its restarts were used up */
  bool     header_seen;        /* last_header is valid: the station has shown a header in this connection */
  bool     may_signal;         /* the station may be a sleeping LIN station: it has shown a header, or this node has started at CP level 9 and cannot know */
  bool     boot, boot_level9;  /* the first seconds after power-up or a reset; CP level 9 was there within EV_BOOT_LEVEL9 */
  bool     want_last;          /* the wish to charge in the last pass: what wakes a station */
  bool     yes_last, yes_new;  /* the vehicle's yes itself, in the last pass; one that has come since the last request for sleep */
  bool     unwanted;           /* unwanted_since is valid */
  bool     reason;             /* a wish to charge that began after the last request: it wakes the SE */
  bool     powerless;          /* asleep at CP level 0: only the pilot ends it */
  bool     pwm_last;
  bool     vehicle_silent;     /* the vehicle does not say whether it wants to charge: its controllers may sleep */
#ifdef EV_BATTERY_SECONDS
  uint32_t charged_ms, pass_at;
#endif
  uint8_t  blocks, pulses;     /* wake-up blocks left, signals left in this block */
  uint32_t last_header, boot_at, asked_at, unwanted_since, reason_at, pulse_at;
} ev_sleep_t;
static ev_sleep_t ev_sleep[2];

/* stop answering, or answer again. Not while a response of this node is on its way: the core would lose track of it. The next pass tries again */
static void set_mute(uint8_t ch, bool mute) {
  uint8_t st;
  if (ch || ev_sleep[ch].mute == mute) return;
  st = lin_lld_get_state(LI0);
  if (mute && (st == LIN_NODE_STATE_SEND_DATA || st == LIN_NODE_STATE_SEND_DATA_COMPLETED)) return;
  lin_cfg_answer_LI0((l_bool)!mute);
  ev_sleep[ch].mute = mute;
}

void ev_sleep_init(uint8_t ch) {
  ev_sleep_t *p = &ev_sleep[ch];
  if (p->mute) set_mute(ch, FALSE);
  p->state = EV_LIN_AWAKE;
  p->unconditional = FALSE;
  p->unconditional_n = 0;
  p->asked_once = FALSE;
  p->ask_at_once = FALSE;
  p->after_failure = FALSE;
  p->header_seen = FALSE;
  p->may_signal = FALSE;
  p->boot = FALSE;
  p->want_last = TRUE;          /* a wish that is already there at the start is no new reason */
  p->yes_last = TRUE;
  p->yes_new = FALSE;
  p->unwanted = FALSE;
  p->reason = FALSE;
  p->powerless = FALSE;
  p->blocks = 0;
  p->pulses = 0;
#ifdef EV_BATTERY_SECONDS
  p->charged_ms = 0;
  enable_desire_to_charge(ch, CHARGING_DISABLED_FULL);
#endif
}

/* The connector is out; in every pass until it is in again. `pilot_stayed`: the pilot has been at CP level 9 for all of that time, so it was only the proximity circuit that opened. The station is the same
   then, asleep or not, and nothing of this changes; a wish that begins meanwhile still wakes it. Otherwise the connection is over, and nothing is known of the next station: a PWM station that waits looks
   like one that sleeps */
void ev_sleep_connection_ended(uint8_t ch, bool pilot_stayed) {
  if (!pilot_stayed) ev_sleep_init(ch);
}

/* power-up or a reset: the station may be asleep, and this node has forgotten it */
void ev_sleep_boot(uint8_t ch) {
  ev_sleep_init(ch);
  ev_sleep[ch].boot = TRUE;
  ev_sleep[ch].boot_level9 = FALSE;
  ev_sleep[ch].boot_at = GetCurrentRTITime();
  ev_sleep[ch].want_last = FALSE;              /* the start counts as one new reason, if the EV wants to charge: a go-to-sleep command may be on its way already */
}

/* An EV that starts with the connector in (CP level 9) and sees no header for more than TnoLIN wakes the station if it wants to charge; otherwise it stays quiet until it does.
   A normal plug-in shows headers within TSEstart (0.5 s) */
static void after_boot(uint8_t ch, bool header) {
  ev_sleep_t *p = &ev_sleep[ch];
  if (header) { p->boot = FALSE; return; }
  if (!p->boot_level9) {
    if (Pilot_Voltage[ch] == STATE_B) p->boot_level9 = TRUE;
    else if (since(p->boot_at, EV_BOOT_LEVEL9)) p->boot = FALSE;
  } else if (since(p->boot_at, T_NOLIN + 1U)) {
    p->boot = FALSE;
    p->may_signal = TRUE;
  }
}

uint8_t ev_awake_signal(uint8_t ch) { return (ev_sleep[ch].state == EV_LIN_ASKING) ? 0 : 1; }

static void write_awake(uint8_t ch) {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C4002 //result not used -- ternary operator should not be used for assignements
#endif
  if (ch) { l_bool_wr_LI1_EvAwake(ev_awake_signal(ch)); } else { l_bool_wr_LI0_EvAwake(ev_awake_signal(ch)); }
}

static void ask(uint8_t ch) {
  ev_sleep_t *p = &ev_sleep[ch];
  if (p->state != EV_LIN_AWAKE) return;
  p->state = EV_LIN_ASKING;
  p->yes_new = FALSE;
  if (!p->asked_once) {         /* the grace time runs from the first request: a station that restarts does not start it again */
    p->asked_once = TRUE;
    p->asked_at = GetCurrentRTITime();
  }
  p->blocks = 0;
  write_awake(ch);              /* 8.3.1, 10.1.1.1 */
}

void ev_sleep_ask_after_failure(uint8_t ch) {
  ev_sleep[ch].after_failure = TRUE;
  ask(ch);
}

/* The grace time still runs from the first request: a station that starts over again and again does not keep the EV awake for ever */
void ev_sleep_withdraw(uint8_t ch) {
  if (ev_sleep[ch].state != EV_LIN_ASKING) return;
  ev_sleep[ch].state = EV_LIN_AWAKE;
  write_awake(ch);
}

void ev_sleep_session_works(uint8_t ch) {
  if (ev_sleep[ch].state != EV_LIN_AWAKE) return;
  ev_sleep[ch].asked_once = FALSE;
  ev_sleep[ch].after_failure = FALSE;
}

static void fall_asleep(uint8_t ch, SLEEP_CAUSE cause) {
  ev_sleep_t *p = &ev_sleep[ch];
  p->state = EV_LIN_ASLEEP;
  p->unconditional = (bool)(cause == SLEEP_UNCONDITIONAL);
  if (p->unconditional && p->unconditional_n < 255U) p->unconditional_n++;
  p->blocks = 0;
  lin_cp_ev_quiet(ch);
  say(ch, "LIN sleep", (uint8_t)cause);
}

static void start_blocks(ev_sleep_t *p) {
  p->blocks = EV_WAKE_BLOCKS;
  p->pulses = 3;
  p->pulse_at = GetCurrentRTITime();
}

static void wake(uint8_t ch, WAKE_CAUSE cause) {
  ev_sleep_t *p = &ev_sleep[ch];
  /* the station sleeps too, unless it never agreed: then its headers may be on the bus, and the EV only answers them. TnoLIN need not have passed since the command */
  if (cause == WAKE_WANTS_CHARGE && !p->unconditional && p->may_signal) start_blocks(p);
  p->state = EV_LIN_AWAKE;
  p->unconditional = FALSE;
  p->unwanted = FALSE;
  p->asked_once = FALSE;
  /* W5: a vehicle that says no gets no second delay; one that says nothing has EV_SLEEP_DELAY to answer (its wake line is asserted for
     VMU_WAKEUP_TIME whenever the EV finds a station, lincp_main_step) */
  p->ask_at_once = (bool)(cause == WAKE_BY_HEADERS && !p->vehicle_silent);
  /* an EV that slept because a negotiation had failed makes one attempt when headers wake it; its own new reason, or a completed Init, gives it every restart back */
  if (cause == WAKE_WANTS_CHARGE) p->after_failure = FALSE;
  lin_cp_ev_restarts_left(ch, p->after_failure ? 0 : EV_RESTART_RETRIES);
  p->after_failure = FALSE;
  say(ch, "LIN wake", (uint8_t)cause);
}

/* 10.5.1.1: the SE has lost its control power. pilot.c has opened S2 and set the start values */
void ev_sleep_power_lost(uint8_t ch) {
  ev_sleep_t *p = &ev_sleep[ch];
  if (p->mute) set_mute(ch, FALSE);
  p->unconditional = FALSE;
  p->blocks = 0;
  p->after_failure = FALSE;        /* a new start (9.4.1.3): with every restart */
  p->powerless = TRUE;
  if (p->state != EV_LIN_ASLEEP) say(ch, "LIN sleep", (uint8_t)SLEEP_POWER_LOST);
  p->state = EV_LIN_ASLEEP;
}

/* 9.4.1.3, 10.5.1.2: ready for headers; the SE starts by itself. If no header comes for TnoLIN, the SE had not lost its power but may sleep: then as after a reboot */
void ev_sleep_power_back(uint8_t ch) {
  ev_sleep_t *p = &ev_sleep[ch];
  if (!p->powerless) return;
  wake(ch, WAKE_BY_PILOT);
  (void)set_priority_info_code(ch, EVINFOENTRY_PILOT_FAULT_RESTART);
  p->powerless = FALSE;
  p->header_seen = FALSE;
  p->may_signal = FALSE;
  p->boot = TRUE;
  p->boot_level9 = TRUE;
  p->boot_at = GetCurrentRTITime();
  p->want_last = FALSE;
  p->reason = FALSE;
}

bool ev_sleep_station_known_p(uint8_t ch) { return ev_sleep[ch].may_signal; }
void ev_sleep_vehicle_silent(uint8_t ch, bool silent) { ev_sleep[ch].vehicle_silent = silent; }

/* a reason to wake the station that charging_wanted_p() does not show: the time after the stop button is over */
void ev_sleep_new_reason(uint8_t ch) {
  ev_sleep[ch].reason = TRUE;
  ev_sleep[ch].reason_at = GetCurrentRTITime();
}

bool ev_sleep_no_headers(uint8_t ch) {
  if (ev_sleep[ch].state != EV_LIN_ASKING) return (bool)(ev_sleep[ch].state == EV_LIN_ASLEEP);
  fall_asleep(ch, SLEEP_BY_SILENCE);
  return TRUE;
}

/* up to EV_WAKE_BLOCKS blocks of three wake-up signals (ISO 17987-2 5.3.3), until a header comes */
static void wake_up_signals(uint8_t ch, bool header) {
  ev_sleep_t *p = &ev_sleep[ch];
  if (p->blocks == 0) return;
  if (header || !p->want_last || PILOT_PRESENT(ch)) { p->blocks = 0; p->reason = FALSE; return; }   /* a PWM pilot: that station does not wait for a LIN signal */
  if (!p->yes_last || (int32_t)(GetCurrentRTITime() - p->pulse_at) < 0) return;   /* no signal while the vehicle does not say yes; its wish may still stand */
  if (ch == 0) l_ifc_wake_up(LI0);
  p->pulse_at = GetCurrentRTITime() + EV_WAKE_REPEAT;
  if (--p->pulses == 0) {
    p->pulses = 3;
    p->pulse_at = GetCurrentRTITime() + EV_WAKE_PAUSE;
    if (--p->blocks == 0) p->reason = FALSE;
  }
}

bool ev_sleep_service(uint8_t ch, uint16_t word) {
  ev_sleep_t *p = &ev_sleep[ch];
  bool header = (bool)((word & LIN_FRAME_SEEN) != 0), command = (bool)((word & LIN_SLEEP_COMMAND) != 0);
  /* `yes`: the vehicle wants to charge now, and nothing else is against it. That decides everything while the EV is awake. `want`: its wish, which does not begin or end with a yes or a no of a moment
     (vehicle_data.c). Only a wish that begins is a reason to wake a station */
  bool nothing_else = charging_wanted_p(ch), yes = (bool)(nothing_else && vehicle_wants_p(ch)), want = (bool)(nothing_else && vehicle_wish_p(ch)), silent = (bool)(!p->header_seen || since(p->last_header, T_NOLIN + 1U)), was_silent = silent;
  bool pwm = (bool)(PILOT_PRESENT(ch) != 0), pwm_begins = (bool)(pwm && !p->pwm_last);

  p->pwm_last = pwm;
#ifdef EV_BATTERY_SECONDS
  if (ev_s2_closed_p(ch)) p->charged_ms += (uint32_t)(GetCurrentRTITime() - p->pass_at);
  p->pass_at = GetCurrentRTITime();
  if (p->charged_ms >= EV_BATTERY_SECONDS * 1000UL) disable_desire_to_charge(ch, CHARGING_DISABLED_FULL);
#endif

  if (command) header = FALSE;                 /* the command is not a header that wakes */
  if (header) { p->last_header = GetCurrentRTITime(); p->header_seen = TRUE; p->may_signal = TRUE; silent = FALSE; }

  if (want && !p->want_last) {                 /* the wish begins: a reason to wake the SE, also when a go-to-sleep command crosses it */
    p->reason = TRUE;
    p->reason_at = GetCurrentRTITime();
  } else if (!want) {
    p->reason = FALSE;
  }
  p->want_last = want;
  if (!yes) p->yes_new = FALSE; else if (!p->yes_last) p->yes_new = TRUE;
  p->yes_last = yes;
  if (p->boot) after_boot(ch, header);
  if (yes) {
    p->unwanted = FALSE;
  } else if (!p->unwanted || (header && was_silent && p->vehicle_silent)) {   /* W5: a vehicle that says nothing gets its time from the station's first header after a silence, also when the EV has not slept */
    p->unwanted = TRUE;
    p->unwanted_since = GetCurrentRTITime();
  }

  switch (p->state) {
    case EV_LIN_AWAKE:
      if (command) {                           /* 10.1.1.3: unasked, or asked and then withdrawn too late */
        fall_asleep(ch, SLEEP_UNASKED);
        break;
      }
      if (yes) p->ask_at_once = FALSE;         /* the vehicle has wanted to charge since the wake-up: EV_SLEEP_DELAY counts from its last yes */
      if (yes || want) {
        if (yes && p->reason && p->blocks == 0) {
          if (!silent) {   /* only a header that comes later shows that the station has not gone to sleep meanwhile */
            if (header && since(p->reason_at, EV_REASON_KEPT)) { p->reason = FALSE; p->asked_once = FALSE; p->ask_at_once = FALSE; }   /* the station is there and goes on: nobody has to be woken */
          } else if (p->may_signal) {
            start_blocks(p);
          }
        }
        wake_up_signals(ch, header);
      } else {
        p->blocks = 0;
        /* 10.1.1.1: with S2 open. After a wake-up by headers there is no second delay */
        if (ev_s2_closed_p(ch)) break;
        if (charging_fault_p(ch)) {            /* 10.8.1.1: no delay, but the Error goes out first */
          if (header && lin_cp_ev_error_sent(ch)) ask(ch);
        } else if (header) {
          if (p->ask_at_once || since(p->unwanted_since, EV_SLEEP_DELAY)) ask(ch);
        } else if (pwm && silent && since(p->unwanted_since, EV_SLEEP_DELAY)) {
          fall_asleep(ch, SLEEP_ON_PWM);       /* state B2: nobody to ask, so no grace time */
        }
      }
      break;

    case EV_LIN_ASKING:
      if (command) {
        fall_asleep(ch, SLEEP_BY_COMMAND);
      } else if (yes && p->yes_new) {          /* 8.3.1.1: it wants to charge again before the SE has reacted */
        p->state = EV_LIN_AWAKE;
        write_awake(ch);
        lin_cp_ev_restarts_left(ch, EV_RESTART_RETRIES);
      } else if (silent && p->header_seen) {
        fall_asleep(ch, SLEEP_BY_SILENCE);
      } else if (since(p->asked_at, EV_SLEEP_GRACE) && !ev_s2_closed_p(ch)) {
        set_mute(ch, TRUE);
        if (p->mute || ch) fall_asleep(ch, SLEEP_UNCONDITIONAL);
      }
      break;

    case EV_LIN_ASLEEP:
      if (p->powerless) break;                 /* ev_sleep_power_back() ends it */
      if (command && p->unconditional) {       /* the station has let the EV sleep after all: a normal sleep from here */
        p->unconditional = FALSE;
        set_mute(ch, FALSE);
      }
      if (yes && want && p->reason) {
        set_mute(ch, FALSE);
        wake(ch, WAKE_WANTS_CHARGE);
      } else if (header && (!p->unconditional || (was_silent && p->unconditional_n < EV_UNCONDITIONAL_MAX))) {
        set_mute(ch, FALSE);
        wake(ch, WAKE_BY_HEADERS);
      } else if (pwm_begins && silent) {       /* J1772 Appendix E, transition 14: a station with energy again. Edges that go on do not wake it */
        set_mute(ch, FALSE);
        wake(ch, WAKE_BY_PILOT);
      }
      break;

    default:
      p->state = EV_LIN_AWAKE;
      break;
  }
  if (p->state != EV_LIN_ASLEEP) return FALSE;
  lin_cp_ev_forget_frames(ch);                 /* 10.1: what is received while asleep does not count in the next control sequence */
  return TRUE;
}

#else /* SE_CONFIG */

/* a time that something has lasted: `on` is given in every pass; TRUE once it has been so for ms without a break */
typedef struct { bool on; uint32_t from; } lasting_t;
static bool lasts(lasting_t *p, bool on, uint32_t ms) {
  if (!on) { p->on = FALSE; return FALSE; }
  if (!p->on) { p->on = TRUE; p->from = GetCurrentRTITime(); }
  return since(p->from, ms);
}

enum { STATUS_COMPLETE = 1, STATUS_ERROR = 2 };   /* SeStatusVer, SeStatusInit; STATUS_ERROR also in SeStatusOp */
enum { SE_LIN_ENTERING = 0, SE_LIN_ASLEEP, SE_LIN_WOKEN };
typedef struct {
  bool     asked;              /* EvAwake = 0 in the last frame that carries it */
  bool     seen_awake;         /* EvAwake = 1 read in this control sequence */
  uint8_t  cause;              /* SLEEP_CAUSE of the sleep that is due */
  bool     failed;             /* the version selection or Initialization of this control sequence has shown Error, on either side */
  bool     retry, retried;     /* asleep after a failed negotiation: one timed wake-up, once per connection */
  bool     level9_last, cp0;   /* asleep: the last CP level was 9; CP level 0 has lasted for longer than Tglitch */
  lasting_t idle, fault, no_energy, zero;
  uint8_t  state;
  bool     could_supply;       /* the SE wanted to supply in the last pass */
  bool     reason;             /* it began to want to since it went to sleep: it wakes the EV */
  uint32_t at;
} se_sleep_t;
static se_sleep_t se_sleep[2];

static uint16_t lin_word(uint8_t ch) { return ch ? 0U : (uint16_t)l_ifc_read_status(LI0); }   /* reading it resets it; nothing else in the SE reads it */

void se_sleep_init(uint8_t ch) {
  se_sleep[ch].asked = FALSE;
  se_sleep[ch].seen_awake = FALSE;
  se_sleep[ch].failed = FALSE;
  se_sleep[ch].idle.on = FALSE;
  se_sleep[ch].fault.on = FALSE;
}

void se_sleep_unplugged(uint8_t ch) {
  se_sleep_init(ch);
  se_sleep[ch].retried = FALSE;
  se_sleep[ch].no_energy.on = FALSE;
}

void se_sleep_note_error(uint8_t ch) { se_sleep[ch].failed = TRUE; }

void se_sleep_note_ev_awake(uint8_t ch, bool awake) {
  se_sleep[ch].asked = (bool)!awake;
  if (awake) se_sleep[ch].seen_awake = TRUE;
}

static bool may_sleep(uint8_t ch) { return (bool)(!se_contactor_closed_p(ch) && Pilot_Voltage[ch] == STATE_B); }

/* nothing comes of the control sequence: it has failed, or in Op one side does not want */
static bool session_idle(uint8_t ch) {
  return (bool)(SeStatusVer[ch] == STATUS_ERROR || SeStatusInit[ch] == STATUS_ERROR ||
                (SeStatusInit[ch] == STATUS_COMPLETE && (!LINPermitVoltage[ch] || !charging_wanted_p(ch))));
}

bool se_sleep_instead_of_restart(uint8_t ch) {
  se_sleep[ch].cause = (uint8_t)SLEEP_AS_ASKED;
  return (bool)(se_sleep[ch].asked && may_sleep(ch));
}

bool se_sleep_due(uint8_t ch) {
  se_sleep_t *p = &se_sleep[ch];
  bool open = (bool)!se_contactor_closed_p(ch), fault = charging_fault_p(ch);
  bool idle = lasts(&p->idle, session_idle(ch), SE_STALE_REQUEST);
  bool shown = lasts(&p->fault, (bool)(fault && open && (SeStatusVer[ch] == STATUS_ERROR || SeStatusInit[ch] == STATUS_ERROR || SeStatusOp[ch] == STATUS_ERROR)), T_VER_HOLD);
  bool empty = lasts(&p->no_energy, (bool)(open && !fault && !charging_wanted_p(ch)), SE_SLEEP_DELAY);

  /* An EvAwake = 0 that was there from the EV's first answer may be left over from its last sleep: it counts once nothing has come of the session. Otherwise the SE obeys at once */
  if (p->asked && (p->seen_awake || idle)) p->cause = (uint8_t)SLEEP_AS_ASKED;
  else if (shown) p->cause = (uint8_t)SLEEP_OWN_FAULT;
  else if (empty) p->cause = (uint8_t)SLEEP_NO_ENERGY;
  else return FALSE;
  return may_sleep(ch);
}

void se_sleep_begin(uint8_t ch) {
  se_sleep[ch].asked = FALSE;
  se_sleep[ch].retry = (bool)(se_sleep[ch].cause == (uint8_t)SLEEP_AS_ASKED && (se_sleep[ch].failed || SeStatusVer[ch] == STATUS_ERROR || SeStatusInit[ch] == STATUS_ERROR) && !se_sleep[ch].retried);
  se_sleep[ch].level9_last = FALSE;
  se_sleep[ch].cp0 = FALSE;
  se_sleep[ch].zero.on = FALSE;
  se_sleep[ch].no_energy.on = FALSE;           /* after a wake-up the time runs afresh */
  se_sleep[ch].state = SE_LIN_ENTERING;
  se_sleep[ch].could_supply = charging_wanted_p(ch);
  se_sleep[ch].reason = FALSE;
  (void)lin_word(ch);                          /* what the status word says from here on is about this command */
  se_sleep[ch].at = GetCurrentRTITime();
  say(ch, "LIN sleep", se_sleep[ch].cause);
}

SE_SLEEP_STEP se_sleep_service(uint8_t ch) {
  se_sleep_t *p = &se_sleep[ch];
  bool can = charging_wanted_p(ch);
  if (!can) { p->reason = FALSE; } else if (!p->could_supply) { p->reason = TRUE; }   /* also while the command is still on its way */
  p->could_supply = can;
  if (lasts(&p->zero, pilot_check_state_E(ch, FILTER_HIGH_THRESH), T_GLITCH)) p->cp0 = TRUE;

  switch (p->state) {
    case SE_LIN_ENTERING:                      /* the core puts the node to sleep once the command is out, and says so in the status word. A node that is awake although the
                                                  command is out has been woken since the last pass: the next state sees that */
      if (!lin_node_asleep(ch) && !(lin_word(ch) & LIN_SLEEP_COMMAND)) {
        if (!since(p->at, SE_SLEEP_COMMAND_TIME)) return SE_SLEEP_STAY;
        if (ch == 0) (void)lin_lld_set_low_power_mode(LI0);   /* the command never left (a bus held down): the node sleeps all the same, or it would not notice a wake-up signal */
      }
      p->state = SE_LIN_ASLEEP;
      return SE_SLEEP_ENTERED;

    case SE_LIN_ASLEEP:
      if (!lin_node_asleep(ch)) {              /* 10.1.2.2 */
        say(ch, "LIN wake", (uint8_t)WAKE_BY_SIGNAL);
      } else if (p->reason) {                  /* 10.1.3.1 */
        say(ch, "LIN wake", (uint8_t)WAKE_CAN_SUPPLY);
      } else if (p->cp0 && Pilot_Voltage[ch] == STATE_B) {      /* the EV takes CP level 0 for a loss of this SE's power, and waits for headers */
        say(ch, "LIN wake", (uint8_t)WAKE_BY_PILOT);
      } else if (p->level9_last && Pilot_Voltage[ch] == STATE_C) {
        say(ch, "LIN wake", (uint8_t)WAKE_BY_S2);
      } else if (p->retry && since(p->at, SE_RETRY_WAKE)) {
        p->retried = TRUE;
        say(ch, "LIN wake", (uint8_t)WAKE_TIMED);
      } else {
        if (Pilot_Voltage[ch] == STATE_B) p->level9_last = TRUE;
        else if (Pilot_Voltage[ch] != STATE_C) p->level9_last = FALSE;
        return SE_SLEEP_STAY;
      }
      p->state = SE_LIN_WOKEN;
      p->at = GetCurrentRTITime();
      return SE_SLEEP_STAY;

    default:                                   /* ISO 17987-2 5.3.3: the first header at least 100 ms after the signal; 9.4.1.2: within 0.5 s */
      return since(p->at, SE_WAKE_TO_HEADER) ? SE_SLEEP_START_VER : SE_SLEEP_STAY;
  }
}

#endif
