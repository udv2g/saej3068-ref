/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/config.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef _CONFIG_H
#define _CONFIG_H

//#define CH_A_ONLY
//Behavior is undefined if neither LIN nor PWM are enabled
//#define PWM_CHARGE_ENABLE
//#define PWM_FOR_BENCH_TESTS_ONLY   /* PWM charging is not ready for use (docs/CONFIGURATION.md): it does not build without this second switch, which says that the firmware is for a test bench */
#if defined(PWM_CHARGE_ENABLE) && !defined(PWM_FOR_BENCH_TESTS_ONLY)
  #error "PWM charging is not ready for use: for a test bench only, define PWM_FOR_BENCH_TESTS_ONLY as well (docs/CONFIGURATION.md)"
#endif
#define LIN_CHARGE_ENABLE

//#define J1939_REQD_FOR_CHARGE
//#define J1939_ENABLE                  //the vehicle's CAN bus, EV only: see the J1939 section below
//#define J1939_SEND_SEINFO

#define INLET_LOCK_TYPE NONE
//#define INLET_LOCK_TYPE FOUR_WIRE             /* EV: a lock with an H-bridge and a switch that tells locked from unlocked */
//#define INLET_LOCK_TYPE BY_PORT               /* EV: any other lock: the port knows how to drive it, and answers locked, unlocked or not known yet (hal_lock_sense()) */
//#define EV_INLET_STOP_BUTTON                  /* EV: a button at the inlet that ends the charging and opens the inlet (hal_stop_button()) */

//#define DISABLE_PROX_CHECKING
//#define EV_VEHICLE_CONSENT_REQD                /* EV: no charging without the vehicle's consent (lincp_ev_charge_consent_set()) */
#ifdef J1939_REQD_FOR_CHARGE
  #ifndef J1939_ENABLE
    #error "J1939_REQD_FOR_CHARGE belongs to a build with J1939_ENABLE: nobody would give the consent. For another source of it: EV_VEHICLE_CONSENT_REQD"
  #endif
#define EV_VEHICLE_CONSENT_REQD
#endif

//#define EV_VIN_FROM_VEHICLE                    /* EV: the identification waits for the VIN from the vehicle, up to EV_VIN_WAIT (lincp_ev_vin_wanted()) */

/* SINGLE_PHASE, a configuration option (project decision, 2026-12-02): the unit is wired for single-phase, two wires (contacts 1 and 4).
   - An SE supplies contact 1 only, for example a three-phase unit wired single-phase: SeMaxCurrentL2 = L3 = 0 (J3068 8.3.26.2), SeAvailableCurrentL2/L3
     and SeNomVoltageLL Not Available (8.3.21.2, 8.3.28).
   - An EV draws single-phase only: EvMaxCurrentL2/L3 and the other L2/L3 values Not Available (8.3.6.2, 8.3.6.3), EvPresentCurrentL2/L3 = 0 (8.3.12.3).
   Init tells the other side, and the 63 A coding then means 70 A on both sides (lin_cp_two_wire()); in PWM-CP each side goes by this setting. */
//#define SINGLE_PHASE
//#define TYPE_I_COUPLER              //As of now, this does the same thing as SINGLE_PHASE + uses Type I prox levels

//#define PRE_RELEASE_HARDWARE
//#define WHITEBOARD_HARDWARE

//#define EV_CONFIG
/****<DO NOT MODIFY******/
#ifndef EV_CONFIG
  #define SE_CONFIG
#endif
/****DO NOT MODIFY>******/

#define UART_BAUD            115200

#define INITIALIZATION_DELAY 1
#define RTI_TICKS_PER_SECOND 1000ul //scheduler time is true milliseconds here: the tick is LINCP_TICK_US (1 ms) and the scheduler keeps the remainder (the reference counted 926 ticks of 1.0833 ms per "second" and ran long)
//EV: the inlet's lock and its button (lock.c), in ms
#define LOCK_PULSE             500U              /* how long the lock is driven at a time */
#define LOCK_PAUSE             1000U             /* at least so long between the end of a pulse and the next one, whichever way; the lock has this time to answer */
#define LOCK_TRIES             5U                /* pulses in vain, then a lock that should close is a fault, and one that should open is tried more slowly */
#define LOCK_SLOW              (10*RTI_TICKS_PER_SECOND)
#define LOCK_CONNECTOR_STEADY  (1*RTI_TICKS_PER_SECOND)    /* after the stop button: the connector has been in for so long before the inlet is locked again */
#define EV_STOP_RECOVERY       (45*RTI_TICKS_PER_SECOND)   /* after the last press of the stop button, still plugged in: charging may start again */
#define EV_STOP_BUTTON_STUCK   (10*RTI_TICKS_PER_SECOND)   /* a button held down for so long is named on the console */
#define EV_RAMPDOWN_TIME       (5*RTI_TICKS_PER_SECOND)    /* an ordinary stop of the EV waits so long for the load current to fall to 1 A (J3068 9.7.4.1): TEVadapt, the time that 9.7.3.6 gives the EV to follow a lower limit */
#define EV_DENY_TO_S2          150U              /* and then so long between EvStatusOp = Deny_V and the opening of S2: a frame carries it within 131 ms, one pass (20 ms) and one period of EvStatus (8.5.1.3: at least 9 a second) */
#define SLEEP_CHECK_DELAY     100

//EV
#define CONNECTION_CLEAR_TIME 2*60*RTI_TICKS_PER_SECOND   //Time between connections to assume a new connection is not a restart
#define VMU_WAKEUP_TIME       60*RTI_TICKS_PER_SECOND     //Time to wait for ECU to wake up and request charge before deasserting wakeup signal

/*<Protocol Versions*/
//Supported Protocol Versions.  2 is always supported, 0 is controlled by PWM_CHARGE_ENABLE
//Order controls preference for EV, 2 is always last
#define PVER_PWM       0
#define PVER_BASE      2
#define PVER_SLASH_1   3
#define PVER_SLASH_1P  103
#define PVER_SLASH_2   252

//Version 252 (J3068/2) is only partly implemented (no power control), so it is offered only by a build with -DSUPPORT_PVERSION_252 (or the line below)
//#define SUPPORT_PVERSION_252
#ifdef SUPPORT_PVERSION_252
#define SUPPORTED_PVERSIONS  PVER_SLASH_2, PVER_SLASH_1,
#else
#define SUPPORTED_PVERSIONS  PVER_SLASH_1,
#endif
//#define SUPPORTED_PVERSIONS   //3068/null only
/*Protocol Versions>*/

#define SEND_CRC_PAGES                          /* close every cycle of the paged exchanges (SeID/EvID, SeJ3072/EvJ3072) with the CRC page (J3068/1 7.2.2.7, 7.2.4.1). The
                                                   standard makes it optional; a peer that ignores page 251 is not disturbed by it. Without it none is sent. A CRC the other device
                                                   sends is checked either way. */

//Connection Types
#define CONNTP_EV_CASE_A      0
#define CONNTP_SE_OUTLET      0
#define CONNTP_TYPE_1         1
#define CONNTP_TYPE_2         2
#define CONNTP_CCS_1          3
#define CONNTP_CCS_2          4
#define CONNTP_3400           5
#define CONNTP_GB_T           6
#define CONNTP_ERROR          0xFE
#define CONNTP_NOTSPECIFIED   0xFF

//PwrCtrlUnits
#define PCUNITS_PRCT_MAX_WATT         0x00
#define PCUNITS_PHASE_CURRENT         0x01
#define PCUNITS_TOT_WATT              0x02
#define PCUNITS_PRCT_MAX_WATT_VAR     0x08
#define PCUNITS_PHASE_CURRENT_PF      0x09
#define PCUNITS_PHASE_CURRENT_THETA   0x0A
#define PCUNITS_TOT_WATT_VAR          0x0B

#define PCUNIT_BITMASK(x)             (1 << (x))

//PwrCtrlModes
#define PCMODES_NORM_CHRG       0xFF
#define PCMODES_CCL             0xB4
#define PCMODES_TC              0xA3
#define PCMODES_TGC             0x9A
#define PCMODES_TC_R            0x8D
#define PCMODES_TGC_R           0x72
#define PCMODES_AUTO_EXT        0x39
#define PCMODES_V2LH            0x17
#define PCMODES_PROCESSING      0x00
#define PCMODES_RSVD_1          0xE8
#define PCMODES_RSVD_2          0xD1
#define PCMODES_RSVD_3          0xC6
#define PCMODES_RSVD_4          0x65
#define PCMODES_RSVD_5          0x5C
#define PCMODES_RSVD_6          0x2E

#define PCMODES_BITMASK(x)      (1 << (((x) >> 4) & 0x0F))

//Grid Codes
#define GRIDCODE_UNSUPPORTED    0x0000
#define GRIDCODE_SETTINGS_A     0x0001
#define GRIDCODE_SETTINGS_B     0x0002
#define GRIDCODE_1741_SA        0x0003
#define GRIDCODE_1741_SB        0x0004

//Sleep States
#define SLEEPSTATE_OFF          0x0
#define SLEEPSTATE_DEEP_ON      0x2
#define SLEEPSTATE_DEEP_OFF     0x3
#define SLEEPSTATE_ON           0x4
#define SLEEPSTATE_TRANSITION   0x5

//PwrCtrlAuth
#define PCAUTH_NONE             0xF
#define PCAUTH_FORMING          0xA
#define PCAUTH_DISCHARFE        0x5
#define PCAUTH_PROCESSING       0x0
#define PCAUTH_RSVD_1           0x6
#define PCAUTH_RSVD_2           0x9

/*<Ratings*/
//Voltages are *10, Currents are *1

//EVSE
#define EVSE_INCREASE_SET_C_WAIT_PERIOD 100
#define EVSE_DECREASE_SET_C_WAIT_PERIOD 10
#define EVSE_MAIN_LOOP     1000

//LIN-CP Specific.  If different settings are to be used for different legs, or for the two channels, modify lin-cp.c and evse_smarts.c
//#include "lin-cp.h"                 //Defines Frequency Enums.  Must be after SE/EV_CONFIG definition
//included here instead
enum {FiftyHz = 1, SixtyHz, FiftyOrSixtyHz};

//SE Settings
#define SE_FREQUENCY SixtyHz
#define SE_NOMINAL_VOLTAGE_LL 2080
#define SE_NOMINAL_VOLTAGE_LN 1200
#define SE_MAX_CURRENT_L 48
#define SE_MAX_CURRENT_N 48
#define SE_CONNTP CONNTP_TYPE_2      /* J3068 8.3.22: an SAE J3068 AC6 (IEC 62196-2 type 2) connector, case C (the reference had type 1, a J1772 connector, which is single-phase) */
#define SE_CONNECTOR_CODING_A 32     /* J3068 Table 10: the rating the current coding resistor R6 of the SE's own connector shows (13, 20, 32 or 63; for a socket-outlet SE, the plug coding of Table B1 also gives 48, or LINCP_CODING_0_A for 0 A). A cable rated between
                                        32 A and 63 A (70 A single-phase), such as 48 A, carries the 32 A resistor; one above that carries the 63 A (70 A) resistor (5.5.2.9).
                                        The SE offers more than this only under 9.7.3.5 (se_offer_limit() in evse_smarts.c). 0: the connector has no coding resistor (a J1772
                                        connector), and only the SE's ratings and the 80 A of the PWM limit. This is the value at start-up; an SE that measures its
                                        connector's coding gives each new reading to lincp_se_set_connector_coding() (lincp.h). */

//EV settings
#define EV_FREQUENCIES FiftyOrSixtyHz
#define EV_MAX_VOLTAGE_LL 4800
#define EV_MAX_VOLTAGE_LN 2770
#define EV_MIN_VOLTAGE_LL 2080
#define EV_MIN_VOLTAGE_LN 1200
#define EV_MAX_CURRENT_L 48
#define EV_MAX_CURRENT_N 48
#define EV_MIN_CURRENT_L 0
#define EV_CONNTP CONNTP_TYPE_2
#define EV_ACCEPT_J1772_PROX                    /* a J3068 AC6 inlet also accepts the proximity values of a J1772 connector (Table 11, S3 closed or pressed), as
                                                   through an adapter: no current coding, so the EV's limit is the SE's pilot (its PWM duty or its LIN currents),
                                                   and 0 A while S3 is pressed. Without it such a connector gives 0 A. No effect with TYPE_I_COUPLER. */
#define EV_FAIL_HOLD (2*RTI_TICKS_PER_SECOND)   /* J3068 10.3.1.1, 10.4.1.1: how long the EV holds its Error (communication goes on) before it requests a restart */
#define EV_RESTART_RETRIES 3                    /* J3068 10.4.1: restarts after a failed selection or Init, per connection; after the last, the EV requests sleep and stops */
#define SE_UNCONFIGURED_TIME 1000U              /* SE: the EV has sent 0 for every limit for this long (ms): its controller has not been configured */
#define SE_RESTART_RETRIES 3                    /* J3068 10.4.2: the SE's restarts after a failed Init, per connection; after the last it keeps its Error */

/*<LIN sleep (J3068 10.1; times in ms). TnoLIN and Tver are the standard's (lin-cp.h); these are this implementation's choices */
#ifndef EV_SLEEP_DELAY
#define EV_SLEEP_DELAY (60*RTI_TICKS_PER_SECOND)        /* the vehicle has not wanted to charge for this long: the EV asks for sleep */
#endif
#define EV_VIN_WAIT 6000U                               /* the longest that the identification waits for the vehicle's VIN; its source gives up after 5 s */
#define EV_WISH_STABLE 1000U                            /* the vehicle's "no" ends its wish to charge, and its "yes" begins a new one, when it has lasted so long */
#define EV_SLEEP_GRACE (10*RTI_TICKS_PER_SECOND)        /* headers for this long after the first request: the EV sleeps anyway and answers no more */
#define EV_UNCONDITIONAL_MAX 3                          /* after this many sleeps of that kind in one connection headers no longer wake the EV */
#define EV_WAKE_REPEAT 200U                             /* between two wake-up signals of a block (ISO 17987-2 5.3.3: 150 to 250 ms) */
#define EV_WAKE_BLOCKS 3                                /* blocks of three signals for one reason to wake */
#ifndef EV_WAKE_PAUSE
#define EV_WAKE_PAUSE (60*RTI_TICKS_PER_SECOND)         /* between two blocks */
#endif
#define EV_BOOT_LEVEL9 1000U                            /* an EV that sees CP level 9 this soon after its start was started with the connector in */
#define EV_REASON_KEPT 1000U                            /* a wish to charge counts as new for this long while headers go on: a go-to-sleep command may cross it */
#ifndef SE_ZERO_PAUSE
#define SE_ZERO_PAUSE (15*60*RTI_TICKS_PER_SECOND)      /* SE, on LIN only: a setting of 0 A leaves the contactor closed for so long at most, then an ordinary stop. 0: stop at once */
#endif
#ifndef SE_SLEEP_DELAY
#define SE_SLEEP_DELAY (60*RTI_TICKS_PER_SECOND)        /* the SE has had nothing to offer for this long, contactor open: it starts LIN sleep itself */
#endif
#ifndef SE_RETRY_WAKE
#define SE_RETRY_WAKE (60*RTI_TICKS_PER_SECOND)         /* asleep after a failed negotiation: the SE wakes the EV once after this time, once per connection */
#endif
#define SE_STALE_REQUEST 3000U                          /* EvAwake = 0 from the EV's first answer on: the SE negotiates first, and sleeps once nothing has come of the session for this long */
//#define EV_BATTERY_SECONDS 3600                       /* EV: a simulated battery, full after S2 has been closed for this many seconds in a connection: the EV stops wanting to charge */
#define SE_SLEEP_COMMAND_TIME 500U                      /* the longest the SE waits for its go-to-sleep command to leave */
#define SE_WAKE_TO_HEADER 120U                          /* from a wake-up signal to schedule Ver: at least 100 ms (ISO 17987-2 5.3.3), within TSEstart (0.5 s, 9.4.1.2) */
/*LIN sleep>*/

/****<DO NOT MODIFY******/
#if defined(SINGLE_PHASE) || defined(TYPE_I_COUPLER)
  #undef  SE_NOMINAL_VOLTAGE_LL
  #undef  EV_MAX_VOLTAGE_LL
  #undef  EV_MIN_VOLTAGE_LL
  #define SE_NOMINAL_VOLTAGE_LL 0xFFFF
  #define EV_MAX_VOLTAGE_LL 0xFFFF
  #define EV_MIN_VOLTAGE_LL 0xFFFF
#endif
/* J3068 5.3.2.2: no PWM-CP above 480Y/277 V (480.0 V line to line, 277.0 V line to neutral). Such an SE uses LIN-CP only, whatever PWM_CHARGE_ENABLE says */
#if defined(SE_CONFIG) && defined(PWM_CHARGE_ENABLE)
  #if ((SE_NOMINAL_VOLTAGE_LL != 0xFFFF) && (SE_NOMINAL_VOLTAGE_LL > 4800)) || ((SE_NOMINAL_VOLTAGE_LN != 0xFFFF) && (SE_NOMINAL_VOLTAGE_LN > 2770))
    #undef PWM_CHARGE_ENABLE
  #endif
#endif
/****DO NOT MODIFY>******/ 
/*Ratings>*/

/*<J1939*/
#define J1939_100MS_MESSAGE_TIMEOUT 250
#define J1939_1S_MESSAGE_TIMEOUT 2500

//J1939 CAN IDs
//NOTE: These MUST be declared unsigned or the bitshift operations can fail 
#define J1939_CHANNEL_A_INVERTER_ID 0x49u
#define J1939_CHANNEL_B_INVERTER_ID 0x50u

#ifdef J1939_ENABLE
  #ifndef EV_CONFIG
    #error "J1939_ENABLE is for the EV role only: the SE has no CAN interface"
  #endif
  #ifndef J1939_MANUFACTURER_CODE
    #error "J1939_ENABLE needs J1939_MANUFACTURER_CODE, the product maker's own number from SAE (J1939-81); there is no default"
  #endif
  #if (J1939_MANUFACTURER_CODE < 0) || (J1939_MANUFACTURER_CODE > 2047)
    #error "J1939_MANUFACTURER_CODE has 11 bits: 0 to 2047"
  #endif
  #ifndef J1939_CAN
  #define J1939_CAN 0                                   /* the number of the CAN controller; the board file says which one of the part it is */
  #endif
  #if (J1939_CAN < 0) || (J1939_CAN > 255)
    #error "J1939_CAN is the number of a CAN controller, 0 or more"
  #endif
  #ifndef J1939_BIT_RATE
  #define J1939_BIT_RATE 250000ul                       /* bit/s: 250000 or 500000 */
  #endif
  #if (J1939_BIT_RATE != 250000) && (J1939_BIT_RATE != 500000)
    #error "J1939_BIT_RATE is 250000 or 500000"
  #endif
  #ifndef J1939_WAKE_TIME
  #define J1939_WAKE_TIME (60*RTI_TICKS_PER_SECOND)     /* nobody on the bus answers: the address claim is offered this long (ms); without limit while the supply is permitted */
  #endif
  #ifndef J1939_QUIET_TIME
  #define J1939_QUIET_TIME (60*RTI_TICKS_PER_SECOND)    /* no frame from another unit for this long (ms): nothing more is sent, so that the vehicle can sleep; not while the supply is permitted */
  #endif
  #ifndef J1939_PREFERRED_SA_A
  #define J1939_PREFERRED_SA_A 130                      /* the address inlet A claims first */
  #endif
  #ifndef J1939_PREFERRED_SA_B
  #define J1939_PREFERRED_SA_B 131                      /* the same for inlet B */
  #endif
  #if (J1939_PREFERRED_SA_A < 128) || (J1939_PREFERRED_SA_A > 247) || (J1939_PREFERRED_SA_B < 128) || (J1939_PREFERRED_SA_B > 247) || (J1939_PREFERRED_SA_A == J1939_PREFERRED_SA_B)
    #error "J1939_PREFERRED_SA_A and _B are two different addresses from 128 to 247 (J1939-81: the range a unit may choose from)"
  #endif
  #ifndef J1939_CONTROLLER_SA
  #define J1939_CONTROLLER_SA 73                        /* the address of the vehicle's charging controller */
  #endif
  #if (J1939_CONTROLLER_SA < 0) || (J1939_CONTROLLER_SA > 253)
    #error "J1939_CONTROLLER_SA is the address of one unit: 0 to 253"
  #endif
  #ifndef J1939_SEND_ENERGY_SOURCE
  #define J1939_SEND_ENERGY_SOURCE 1                    /* 0: a controller of the vehicle's own sends the energy source (SPN 7890), and the inlet must not */
  #endif
  #define J1939_VIN_NONE   0                            /* the VIN is never asked for */
  #define J1939_VIN_MASKED 1                            /* its first 8 characters go to the station, and nothing after them */
  #define J1939_VIN_FULL   2                            /* all of it, up to 17 characters: it identifies the vehicle to every station */
  #ifndef J1939_VIN
  #define J1939_VIN J1939_VIN_MASKED
  #endif
  #if (J1939_VIN != J1939_VIN_NONE) && (J1939_VIN != J1939_VIN_MASKED) && (J1939_VIN != J1939_VIN_FULL)
    #error "J1939_VIN is J1939_VIN_NONE, J1939_VIN_MASKED or J1939_VIN_FULL"
  #endif
  #if (J1939_VIN != J1939_VIN_NONE) && !defined(EV_VIN_FROM_VEHICLE)
  #define EV_VIN_FROM_VEHICLE                           /* the identification waits for the VIN that j1939/ asks the vehicle for */
  #endif
  #ifndef J1939_CHARGER_SA_A
  #define J1939_CHARGER_SA_A 73                         /* the address of the charger at inlet A, which reports the present current */
  #endif
  #if !defined(CH_A_ONLY) && !defined(J1939_CHARGER_SA_B)
    #error "J1939_ENABLE with two inlets needs J1939_CHARGER_SA_B, the address of the charger at inlet B; there is no default"
  #endif
  #if (J1939_CHARGER_SA_A < 0) || (J1939_CHARGER_SA_A > 253)
    #error "J1939_CHARGER_SA_A is the address of one unit: 0 to 253"
  #endif
  #ifdef J1939_CHARGER_SA_B
    #if (J1939_CHARGER_SA_B < 0) || (J1939_CHARGER_SA_B > 253) || (J1939_CHARGER_SA_B == J1939_CHARGER_SA_A)
      #error "J1939_CHARGER_SA_B is the address of one unit, 0 to 253, and not that of the charger at inlet A"
    #endif
  #endif
  #ifndef J1939_WISH_USES_MODE
  #define J1939_WISH_USES_MODE 1                        /* with J1939_REQD_FOR_CHARGE: the vehicle wants to charge when it consents and its mode asks for more stored energy, or says nothing. 0: consent alone */
  #endif
#endif
/*J1939>*/

/*<Filters*/
#define FILTER_SIZE             12    //How many values to store
#define FILTER_LOW_THRESH       6
#define FILTER_NOM_THRESH       8
#define FILTER_HIGH_THRESH      10
#define FILTER_VERY_HIGH_THRESH 11
/*Filters>*/

/*<Debug Printing*/
//#define DEBUG_J1772_STATES          //Print safety checks when checked by the state machines
/*Debug Printing>*/  

#endif

/*
defines to consider moving here
hardware.h:       STATE_CB_TRANSITION_DELAY
lock.h:           DRIVE_TIME
                  RETRY_DELAY
                  UNVERIFIED_UNLOCK_DELAY
pilot.c:          STATE_A_TRANSITION_DELAY
                  POWER_UNAVAILABLE_SLEEP_COUNT
scheduler.c       DELAY_TABLE_SIZE
*/
