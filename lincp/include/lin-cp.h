/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/lin-cp.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef LIN_CP_H
#define LIN_CP_H

#include "lincp_platform.h"
#include "lincp_defs.h"
#include "pilot.h"
#include "lin.h"
#include "lin_app_names.h" /* the generated names and the l_* API (l_sch_tick etc.); lin_cfg.h comes with it */
#include "lincp_frame_ids.h" /* compile-time guard: generated frame identifiers against the standard's (J3068/1 5.2: EvID 0x0F, SeID 0x10) */

typedef enum {StartNull, RunNull, StartVer, RunVer, StartInit, RunInit, StartOp, RunOp, 
      StartErr, RunErr, StartSleep, RunSleep} SCHEDULE_PICKER;

typedef enum {continueOnLIN, startLIN, stopLIN} SCHEDULE_PICKER_EVENTS;
      
void InitializeLINCP(void);
void lin_cp_data_init(void); /* the objects the reference port initialised statically; called by lincp_data_init() */
void DetermineLINCPState(uint8_t ch, SCHEDULE_PICKER_EVENTS SchedulePickerMessage);
void lin_cp_note_mcu_reset(void);       /* SE: lincp_reset_cause() saw a reset other than power-on */
uint8_t lin_cp_se_connection_type(uint8_t ch);   /* EV: SeConnectionType read in Init (Not Available before) */
uint8_t lin_cp_ev_connection_type(uint8_t ch);   /* SE: EvConnectionType read in Init (Not Available before) */
bool lin_cp_two_wire(uint8_t ch);                /* the session runs on two wires, as Init says (the 63 A coding is then 70 A) */
void lin_cp_ev_connection_ended(uint8_t ch, bool pilot_stayed);     /* EV: the connector is out, the restart retries start again */
bool lin_cp_in_operation(uint8_t ch);            /* schedule Op, as this side knows it */
bool lin_cp_se_asleep_p(uint8_t ch);             /* SE: it goes to LIN sleep, or sleeps */
bool lin_cp_se_may_use_pwm(uint8_t ch);          /* SE built with PWM: the EV has not answered on LIN in this control sequence */
void lin_cp_ev_start_values(uint8_t ch);         /* EV: CP level 0, the control sequence is over */
#ifdef EV_CONFIG
void lin_cp_ev_supply(uint8_t ch, uint16_t *volts_ln, uint16_t *volts_ll, uint8_t *frequency);
void lin_cp_ev_pages(uint8_t ch);                /* EV, from the ticks without a pass of the state machine: clears the page buffers after a restart of the SE */
void tell_version(void);                         /* EV, from the main loop: prints the version it has chosen */
#endif
void lin_cp_ev_fixed_load_set(uint8_t ch, bool on);   /* EV: info code 0x25, for as long as the product says so */
bool se_setting_is_0_p(uint8_t ch);     /* SE: the energy management's setting stops or pauses the supply now */
void lin_cp_no_connection(uint8_t ch);  /* SE: CP level 12 measured, no connection session spans that reset */

void PrintLinCPStatus(uint8_t ch);

#define EMPTY
#define LV(t,rw,it,v,a) t##_##rw##_##it##_##v(a)
#define LF(tc,it,v) l_flg_##tc##_##it##_##v##_flag()
#define LS(it,sch,a) l_sch_set(it,it##_##sch,a)
/* Writes a signal to every frame that carries it, unless it has that value already: a write costs some 300 bus cycles for each frame, the comparison about 30, and a restart sets every signal (docs/TIMING.md).
   So `a` is evaluated twice */
#define LW(it,t,v,a) if (it) { if (LV(t,rd,LI1,v,EMPTY) != (t)(a)) {LV(t,wr,LI1,v,a);} } else { if (LV(t,rd,LI0,v,EMPTY) != (t)(a)) {LV(t,wr,LI0,v,a);} }
#define LR(it,t,v) ( (it) ? LV(t,rd,LI1,v,EMPTY): LV(t,rd,LI0,v,EMPTY) )
#define LFT(it,v) ( (it) ? LF(tst,LI1,v): LF(tst,LI0,v) )
#define LFC(it,v) if (it) {LF(clr,LI1,v);} else {LF(clr,LI0,v);}
#define LSS(it,sch,a) if (it) {LS(LI1,sch,a);} else {LS(LI0,sch,a);}

//If single phase, use the "t" value, else use the "f" value.  "t" value should be 0 or the type-appropriate Not Available value as needed.
#if defined(TYPE_I_COUPLER) || defined(SINGLE_PHASE)
  #define SP(f,t) (t)
#else 
  #define SP(f,t) (f)
#endif


#define  RTI_TICKS_PER_LINCP_LOOP  20             //  How often the LIN-CP state machine is serviced

//9.3 -- Table 16 --- updated to SAE J3068 202207 May 9, 23
#define  T_SESTART     RTI_TICKS_PER_SECOND/2     //  R#:9.4.1.2                 SE max time to start LIN Schedule
#define  T_EVSTART     1*RTI_TICKS_PER_SECOND     //  R#:9.4.1.3                 EV max time to start responding
#define  T_PWM         (1*RTI_TICKS_PER_SECOND\
                       +4*RTI_TICKS_PER_SECOND/10) // R#:9.5.2.2                 SE time to attempt LIN-CP before switching to PWM-CP (Tpwm_min 1.3 s, Tpwm_max 1.5 s; PWM_CHARGE_ENABLE only)
#define  T_EVCLOSE     3*RTI_TICKS_PER_SECOND     //  R#:9.7.2.4                 EV max time to close S2
#define  T_SECLOSE     3*RTI_TICKS_PER_SECOND     //  R#:9.7.2.5                 SE max time to close the Contactor
#define  T_GLITCH      1*RTI_TICKS_PER_SECOND     //  R#:9.7.2.6   R#:9.7.2.7    SE or EV time to ignore CP level glitch
                                                  //  R#:9.7.2.8   R#:10.8.5.2   EV time to ignore prox voltage or lock glitch
#define  T_SEADAPT     10*RTI_TICKS_PER_SECOND    //  R#:9.7.3.2                 SE max time to adapt SeAvailableCurrents to external limit (for example, energy management system)
#define  T_EVADAPT     5*RTI_TICKS_PER_SECOND     //  R#:9.7.3.6                 EV max time to adapt load current to SeAvailableCurrents
#define  T_SEOPEN      3*RTI_TICKS_PER_SECOND     //  R#:9.7.4.2   R#:10.7.2.2   SE max time to open the Contactor
#define  T_RAMPDOWN    6*RTI_TICKS_PER_SECOND     //  R#:9.7.5.1   R#:10.2.1.1   SE min time to wait before interrupting supply
#define  PWM_PAUSE     3*RTI_TICKS_PER_SECOND     //  SE built with PWM: min time of the steady pilot before PWM begins again (a shorter pause may leave the EV's S2 open: SAE J1772, Appendix E)
#define  T_EVOPEN      3*RTI_TICKS_PER_SECOND     //  R#:9.7.5.2   R#:10.7.1.1   EV max time to open S2
#define  T_UNLOCK      3*RTI_TICKS_PER_SECOND     //  R#:9.8.1.1   R#:9.8.2.2    EV max time to unlock Inlet
#define  T_VER         5*RTI_TICKS_PER_SECOND     //  R#:10.3.1.1  R#:10.3.2.1   SE and EV timeout before Version selection fails
#define  T_VER_HOLD    2*RTI_TICKS_PER_SECOND     //  R#:10.3.2.1                SE time to hold SeStatusVer = Error before it restarts (project decision, 2026-12-21)
#define  T_INIT        5*RTI_TICKS_PER_SECOND     //  R#:10.4.1.1  R#:10.4.2.1   SE and EV timeout before initialization fails
#define  T_INIT_HOLD   2*RTI_TICKS_PER_SECOND     //  R#:10.4.2.1                SE time to hold SeStatusInit = Error before it restarts (project decision, 2026-12-23)
#define  T_NOLIN       2*RTI_TICKS_PER_SECOND     //  R#:10.7.1.1  R#:10.7.1.2   EV min time to wait before opening S2, no LIN Headers
                                                  //  R#:10.7.2.1  R#:10.7.2.2   SE min time to wait before opening the Contactor, no LIN Responses
#define  T_SE_12       RTI_TICKS_PER_SECOND/10    //  R#:10.8.4.1                SE max time to open the Contactor, SE detects CP Level 12
#define  T_EV_unlocked RTI_TICKS_PER_SECOND/10    //  R#:10.8.5.1                EV max time to stop drawing current if unexpectedly unlocked.

#endif
