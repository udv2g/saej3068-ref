/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* LIN sleep and wake-up (J3068 10.1). "Asleep" means that LIN is quiet and the node waits for a wake-up; the pilot, the proximity input, the lock, the console and
   the watchdog go on. lin-cp.c calls this module once per pass of its state machine; the module never closes S2 or the contactor. */
#ifndef LIN_SLEEP_H
#define LIN_SLEEP_H

#include "lincp_platform.h"
#include "config.h"   /* the role: a product build defines it there, not on the command line */

/* why a node went to sleep, or woke: shown on the console ("LIN sleep ch A: 2"), one named cause for each change */
typedef enum {
  SLEEP_CAUSE_NONE = 0,
  SLEEP_BY_COMMAND,          /* EV: the go-to-sleep command after its request (10.1.1.3) */
  SLEEP_BY_SILENCE,          /* EV: no header for more than TnoLIN after its request: agreed, the command was lost */
  SLEEP_UNASKED,             /* EV: a go-to-sleep command it did not ask for (10.1.1.3) */
  SLEEP_UNCONDITIONAL,       /* EV: the station went on with its headers for EV_SLEEP_GRACE after the request; the EV answers no more */
  SLEEP_AS_ASKED,            /* SE: EvAwake = 0 read, command sent (10.1.1.2) */
  SLEEP_POWER_LOST,          /* EV: CP level 0 with the connector in: the SE has no control power (10.5.1.1) */
  SLEEP_ON_PWM,              /* EV: S2 open on an oscillating pilot (state B2), where there is nobody to ask */
  SLEEP_OWN_FAULT,           /* SE: an internal fault, shown as Error for its hold time (10.8.2.1) */
  SLEEP_NO_ENERGY            /* SE: nothing to offer for SE_SLEEP_DELAY */
} SLEEP_CAUSE;

typedef enum {
  WAKE_CAUSE_NONE = 0,
  WAKE_BY_HEADERS,           /* EV (10.1.3.2) */
  WAKE_BY_SIGNAL,            /* SE: a LIN wake-up signal (10.1.2.2) */
  WAKE_WANTS_CHARGE,         /* EV: it wants to charge again (10.1.2.1) */
  WAKE_CAN_SUPPLY,           /* SE: it wants to supply again (10.1.3.1) */
  WAKE_BY_PILOT,             /* CP level 0 is over (10.5.1.1); EV: also the pilot begins to oscillate (B1 to B2) */
  WAKE_BY_S2,                /* SE: CP level 9 to 6, the EV has closed S2 */
  WAKE_TIMED                 /* SE: once after a failed negotiation, SE_RETRY_WAKE after it went to sleep */
} WAKE_CAUSE;

#ifdef EV_CONFIG

typedef enum { EV_LIN_AWAKE = 0, EV_LIN_ASKING, EV_LIN_ASLEEP } EV_LIN_SLEEP;

/* one pass; `word` is the LIN status word read since the last pass (l_ifc_read_status). TRUE: the node sleeps, the caller does nothing more with LIN in this pass */
bool ev_sleep_service(uint8_t ch, uint16_t word);
void ev_sleep_boot(uint8_t ch);                    /* power-up or a reset */
void ev_sleep_init(uint8_t ch);                    /* start values */
void ev_sleep_connection_ended(uint8_t ch, bool pilot_stayed);   /* in every pass while the connector is out */
void ev_sleep_ask_after_failure(uint8_t ch);       /* ask now, without EV_SLEEP_DELAY (10.1.1.1): the last restart of a failed negotiation is used up */
void ev_sleep_withdraw(uint8_t ch);                /* the station has started over instead of letting the EV sleep: the EV takes part again */
void ev_sleep_session_works(uint8_t ch);           /* both sides have completed Initialization */
bool ev_sleep_no_headers(uint8_t ch);              /* TnoLIN has run out: TRUE when the EV had asked, so that it sleeps instead of restarting (10.7.1.2) */
void ev_sleep_new_reason(uint8_t ch);              /* a reason to wake the station, if this EV sleeps */
void ev_sleep_power_lost(uint8_t ch);              /* CP level 0 for longer than Tglitch, the connector in: asleep, without a request or a command */
void ev_sleep_power_back(uint8_t ch);              /* CP level 0 is over */
void ev_sleep_vehicle_silent(uint8_t ch, bool silent);
bool ev_sleep_station_known_p(uint8_t ch);         /* there is a station that may be asleep: it has shown a header, or this node has started at CP level 9 and sees none */
uint8_t ev_awake_signal(uint8_t ch);               /* the value of EvAwake: 0 while the EV asks for sleep */
/* in lin-cp.c: every timer of the control sequence stopped, every signal at its start value, S2 open, the frames received before not counted */
void lin_cp_ev_quiet(uint8_t ch);
void lin_cp_ev_forget_frames(uint8_t ch);
void lin_cp_ev_restarts_left(uint8_t ch, uint8_t n);
bool lin_cp_ev_error_sent(uint8_t ch);             /* an internal fault: the Error has gone out (10.8.1.1) */

#else

void se_sleep_init(uint8_t ch);                        /* schedule Ver begins */
void se_sleep_unplugged(uint8_t ch);                   /* no control sequence: the connector is out */
void se_sleep_note_error(uint8_t ch);                  /* a status of the version selection or of Initialization shows Error, on either side */
void se_sleep_note_ev_awake(uint8_t ch, bool awake);   /* EvAwake as read from a frame of the control sequence in progress */
bool se_sleep_due(uint8_t ch);                         /* the EV has asked, or the SE has a cause of its own, and the contactor is open with CP level 9 (10.1) */
bool se_sleep_instead_of_restart(uint8_t ch);          /* the negotiation has failed, its Error has been held, and the EV asks for sleep */
void se_sleep_begin(uint8_t ch);                       /* the command has been given to the schedule */
/* one pass while the SE goes to sleep or sleeps. The result says what the schedule picker does next */
typedef enum { SE_SLEEP_STAY = 0, SE_SLEEP_ENTERED, SE_SLEEP_START_VER } SE_SLEEP_STEP;
SE_SLEEP_STEP se_sleep_service(uint8_t ch);

#endif

#endif
