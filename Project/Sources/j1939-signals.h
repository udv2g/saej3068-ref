
#ifndef __J1939_SIGNALS_H__
#define __J1939_SIGNALS_H__

#include "types.h"

/* The PGN and SPN numbers, positions, scales and codes are those of SAE J1939DA, which also has the full definitions.
 * The descriptions here are short notes of our own. */

/* SPN 13008 (SAE J1939DA): AC supply frequency at the EVSE */
typedef enum {

  /* 50 Hz */
  J1939_SPN13008_FIFTYHZ                        = 0x0000,

  /* 60 Hz */
  J1939_SPN13008_SIXTYHZ                        = 0x0002,

  /* Error */
  J1939_SPN13008_ERROR                          = 0x00FE,

  /* Not available */
  J1939_SPN13008_NOTAVAILABLE                   = 0x00FF,
} SPN13008_t;


/* SPN 12864 (SAE J1939DA): lock or unlock request for the inlet lock (EVSE 1) */
typedef enum {

  /* Unlock */
  J1939_SPN12864_UNLOCK                         = 0x0000,

  /* Lock */
  J1939_SPN12864_LOCK                           = 0x0001,

  /* No request */
  J1939_SPN12864_NOACTION                       = 0x00FF,
} SPN12864_t;


/* SPN 12863 (SAE J1939DA): inlet lock state (EVSE 1) */
typedef enum {

  /* Unlocked */
  J1939_SPN12863_UNLOCKED                       = 0x0000,

  /* Locked */
  J1939_SPN12863_LOCKED                         = 0x0001,

  /* Moving */
  J1939_SPN12863_INTRANSITION                   = 0x0002,

  /* No lock fitted */
  J1939_SPN12863_NOLOCK                         = 0x0005,

  /* Error */
  J1939_SPN12863_ERROR                          = 0x0006,

  /* Not available */
  J1939_SPN12863_NOTAVAILABLE                   = 0x0007,
} SPN12863_t;


/* SPN 12862 (SAE J1939DA): manual unlock switch of the inlet (EVSE 1), if fitted */
typedef enum {

  /* Not operated */
  J1939_SPN12862_NOTOVERRIDEN                   = 0x0000,

  /* Operated */
  J1939_SPN12862_OVERRIDEN                      = 0x0001,

  /* Error */
  J1939_SPN12862_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN12862_NOTAVAILABLE                   = 0x0003,
} SPN12862_t;


/* SPN 12861 (SAE J1939DA): connector latch (EVSE 1): switch S3 in the coupler */
typedef enum {

  /* Button pressed, S3 open */
  J1939_SPN12861_RELEASED                       = 0x0000,

  /* Button not pressed, S3 closed */
  J1939_SPN12861_ENGAGED                        = 0x0001,

  /* Error */
  J1939_SPN12861_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN12861_NOTAVAILABLE                   = 0x0003,
} SPN12861_t;


/* SPN 7560 (SAE J1939DA): request to shut the hybrid or electric drive system down */
typedef enum {

  /* Keep running */
  J1939_SPN7560_NORMAL                         = 0x0000,

  /* Shut down */
  J1939_SPN7560_SHUTDOWN                       = 0x0001,

  /* No request */
  J1939_SPN7560_NOACTION                       = 0x0003,
} SPN7560_t;


/* SPN 7559 (SAE J1939DA): request to block regenerative braking */
typedef enum {

  /* Regeneration may be used */
  J1939_SPN7559_REGENENABLED                   = 0x0000,

  /* Regeneration blocked */
  J1939_SPN7559_REGENDISABLED                  = 0x0001,

  /* No request */
  J1939_SPN7559_NOACTION                       = 0x0003,
} SPN7559_t;


/* SPN 7558 (SAE J1939DA): request to block hybrid drive */
typedef enum {

  /* Hybrid drive may be used */
  J1939_SPN7558_HYBRIDENABLED                  = 0x0000,

  /* Hybrid drive blocked */
  J1939_SPN7558_HYBRIDDISABLED                 = 0x0001,

  /* No request */
  J1939_SPN7558_NOACTION                       = 0x0003,
} SPN7558_t;


/* SPN 7557 (SAE J1939DA): request to bypass the drive system's self-protection */
typedef enum {

  /* No bypass */
  J1939_SPN7557_NOTACTIVE                      = 0x0000,

  /* Bypass */
  J1939_SPN7557_ACTIVE                         = 0x0001,

  /* No request */
  J1939_SPN7557_NOACTION                       = 0x0003,
} SPN7557_t;


/* SPN 7889 (SAE J1939DA): drive mode the driver has asked for */
typedef enum {

  /* None */
  J1939_SPN7889_NOREQUEST                      = 0x0000,

  /* Hold the battery level */
  J1939_SPN7889_SUSTAINING                     = 0x0001,

  /* Raise the battery level; this firmware reads it as a wish to charge */
  J1939_SPN7889_INCREASING                     = 0x0002,

  /* Use up the battery */
  J1939_SPN7889_DEPLETING                      = 0x0003,

  /* Battery not used */
  J1939_SPN7889_OFFLINE                        = 0x0004,

  /* Drive on the battery alone */
  J1939_SPN7889_ONLY                           = 0x0005,

  /* Error */
  J1939_SPN7889_ERROR                          = 0x000E,

  /* Not available */
  J1939_SPN7889_NOTAVAILABLE                   = 0x000F,
} SPN7889_t;


/* SPN 7888 (SAE J1939DA): operating state the driver has asked for */
typedef enum {

  /* Off */
  J1939_SPN7888_SHUTDOWN                       = 0x0000,

  /* Accessories on, 12 V or 24 V only */
  J1939_SPN7888_LOWVOLTAGEACCESSORY            = 0x0001,

  /* Battery connected */
  J1939_SPN7888_STOREDENERGYSOURCEACTIVE       = 0x0002,

  /* Ready to drive */
  J1939_SPN7888_PROPULSIONACTIVE               = 0x0003,

  /* Error */
  J1939_SPN7888_ERROR                          = 0x000E,

  /* Not available */
  J1939_SPN7888_NOTAVAILABLE                   = 0x000F,
} SPN7888_t;


/* SPN 13154 (SAE J1939DA): AC or DC supply at the connection named in SPN 7890 */
typedef enum {

  /* AC */
  J1939_SPN13154_ACSOURCE                       = 0x0000,

  /* DC */
  J1939_SPN13154_DCSOURCE                       = 0x0001,

  /* No request */
  J1939_SPN13154_NOACTION                       = 0x0003,
} SPN13154_t;


/* SPN 10148 (SAE J1939DA): permission to charge the traction battery from the EVSE */
typedef enum {

  /* Do not charge */
  J1939_SPN10148_DISALLOWED                     = 0x0000,

  /* Charging permitted */
  J1939_SPN10148_ALLOWED                        = 0x0001,

  /* Not available */
  J1939_SPN10148_NOTAVAILABLE                   = 0x0003,
} SPN10148_t;


/* SPN 7890 (SAE J1939DA): what to do with an outside energy source or load */
typedef enum {

  /* None */
  J1939_SPN7890_NOCONNECTION                   = 0x0000,

  /* Connection 1: check it */
  J1939_SPN7890_VERIFICATION1                  = 0x0001,

  /* Connection 1: supply or load */
  J1939_SPN7890_DRAINSOURCE1                   = 0x0002,

  /* Connection 1: supply */
  J1939_SPN7890_SOURCE1                        = 0x0003,

  /* Connection 1: load */
  J1939_SPN7890_DRAIN1                         = 0x0004,

  /* Connection 2: check it */
  J1939_SPN7890_VERIFICATION2                  = 0x0005,

  /* Connection 2: supply or load */
  J1939_SPN7890_DRAINSOURCE2                   = 0x0006,

  /* Connection 2: supply */
  J1939_SPN7890_SOURCE2                        = 0x0007,

  /* Connection 2: load */
  J1939_SPN7890_DRAIN2                         = 0x0008,

  /* Disconnect */
  J1939_SPN7890_DISCONNECT                     = 0x000E,

  /* No request */
  J1939_SPN7890_NOREQUEST                      = 0x000F,
} SPN7890_t;


/* SPN 6810 (SAE J1939DA): emissions-related (OBD) fault present in the drive system */
typedef enum {

  /* No fault */
  J1939_SPN6810_NOOBDDTC                       = 0x0000,

  /* Fault present */
  J1939_SPN6810_OBCDTC                         = 0x0001,

  /* Not available */
  J1939_SPN6810_NOTAVAILABLE                   = 0x0003,
} SPN6810_t;


/* SPN 5874 (SAE J1939DA): drive system stop lamp */
typedef enum {

  /* Off */
  J1939_SPN5874_STOPINDCOFF                    = 0x0000,

  /* On */
  J1939_SPN5874_STOPINDCCONT                   = 0x0001,

  /* Flashing */
  J1939_SPN5874_STOPINDCFLASH                  = 0x0002,

  /* Not available */
  J1939_SPN5874_NOTAVAILABLE                   = 0x0003,
} SPN5874_t;


/* SPN 5873 (SAE J1939DA): drive system overheat lamp */
typedef enum {

  /* Off */
  J1939_SPN5873_TEMPINDCOFF                    = 0x0000,

  /* On */
  J1939_SPN5873_TEMPINDCCONT                   = 0x0001,

  /* Flashing */
  J1939_SPN5873_TEMPINDCFLASH                  = 0x0002,

  /* Not available */
  J1939_SPN5873_NOTAVAILABLE                   = 0x0003,
} SPN5873_t;


/* SPN 5872 (SAE J1939DA): drive system warning lamp */
typedef enum {

  /* Off */
  J1939_SPN5872_WARNINDCOFF                    = 0x0000,

  /* On */
  J1939_SPN5872_WARNINDCCONT                   = 0x0001,

  /* Flashing */
  J1939_SPN5872_WARNINDCFLASH                  = 0x0002,

  /* Not available */
  J1939_SPN5872_NOTAVAILABLE                   = 0x0003,
} SPN5872_t;


/* SPN 7449 (SAE J1939DA): traction motor overspeed lamp */
typedef enum {

  /* Off */
  J1939_SPN7449_OVERSPEEDINDCOFF               = 0x0000,

  /* On */
  J1939_SPN7449_OVERSPEEDINDCCONT              = 0x0001,

  /* Flashing */
  J1939_SPN7449_OVERSPEEDINDCFLASH             = 0x0002,

  /* Not available */
  J1939_SPN7449_NOTAVAILABLE                   = 0x0003,
} SPN7449_t;


/* SPN 7448 (SAE J1939DA): drive system service lamp */
typedef enum {

  /* Off */
  J1939_SPN7448_SERVINDCOFF                    = 0x0000,

  /* On */
  J1939_SPN7448_SERVINDCCONT                   = 0x0001,

  /* Flashing */
  J1939_SPN7448_SERVINDCFLASH                  = 0x0002,

  /* Not available */
  J1939_SPN7448_NOTAVAILABLE                   = 0x0003,
} SPN7448_t;


/* SPN 7418 (SAE J1939DA): whether the electric drive may be turning the engine */
typedef enum {

  /* Not turning the engine */
  J1939_SPN7418_HYBRIDON                       = 0x0000,

  /* May be turning the engine */
  J1939_SPN7418_HYBRIDMAYBE                    = 0x0001,

  /* Error */
  J1939_SPN7418_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7418_NOTAVAILABLE                   = 0x0003,
} SPN7418_t;


/* SPN 7315 (SAE J1939DA): vehicle is able to drive off */
typedef enum {

  /* Cannot drive off */
  J1939_SPN7315_PROPNOTREADY                   = 0x0000,

  /* Can drive off, or is moving */
  J1939_SPN7315_PROPREADY                      = 0x0001,

  /* Not available */
  J1939_SPN7315_NOTAVAILABLE                   = 0x0003,
} SPN7315_t;


/* SPN 7453 (SAE J1939DA): drive system has started up */
typedef enum {

  /* Not finished */
  J1939_SPN7453_SYSTEMNOTINITIALIZED           = 0x0000,

  /* Finished */
  J1939_SPN7453_SYSTEMINITIALIZED              = 0x0001,

  /* Error */
  J1939_SPN7453_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7453_NOTAVAILABLE                   = 0x0003,
} SPN7453_t;


/* SPN 7452 (SAE J1939DA): regenerative braking state */
typedef enum {

  /* Available, not in use */
  J1939_SPN7452_INACTIVE                       = 0x0000,

  /* In use */
  J1939_SPN7452_ACTIVE                         = 0x0001,

  /* Unavailable, by design or because of a fault */
  J1939_SPN7452_DISABLED                       = 0x0002,

  /* Not available */
  J1939_SPN7452_NOTAVAILABLE                   = 0x0003,
} SPN7452_t;


/* SPN 7451 (SAE J1939DA): electric alternator fault lamp */
typedef enum {

  /* Off */
  J1939_SPN7451_ALTERNATORINDCOFF              = 0x0000,

  /* On */
  J1939_SPN7451_ALTERNATORINDCON               = 0x0001,

  /* Flashing */
  J1939_SPN7451_ALTERNATORINDCFLASH            = 0x0002,

  /* Not available */
  J1939_SPN7451_NOTAVAILABLE                   = 0x0003,
} SPN7451_t;


/* SPN 7450 (SAE J1939DA): overspeed buzzer request */
typedef enum {

  /* Silent */
  J1939_SPN7450_NOOVERSPEEDALRM                = 0x0000,

  /* Sound it */
  J1939_SPN7450_OVERSPEEDALRM                  = 0x0001,

  /* Error */
  J1939_SPN7450_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7450_NOTAVAILABLE                   = 0x0003,
} SPN7450_t;


/* SPN 7894 (SAE J1939DA): battery charging drive mode can be selected */
typedef enum {

  /* No */
  J1939_SPN7894_MODENOTALLOWED                 = 0x0000,

  /* Yes */
  J1939_SPN7894_MODEALLOWED                    = 0x0001,

  /* Error */
  J1939_SPN7894_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7894_NOTAVAILABLE                   = 0x0003,
} SPN7894_t;


/* SPN 7893 (SAE J1939DA): battery-only drive mode can be selected */
typedef enum {

  /* No */
  J1939_SPN7893_MODENOTALLOWED                 = 0x0000,

  /* Yes */
  J1939_SPN7893_MODEALLOWED                    = 0x0001,

  /* Error */
  J1939_SPN7893_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7893_NOTAVAILABLE                   = 0x0003,
} SPN7893_t;


/* SPN 7454 (SAE J1939DA): high-voltage isolation or enclosure fault detected */
typedef enum {

  /* No fault found */
  J1939_SPN7454_SAFE                           = 0x0000,

  /* Fault found; parts may be live */
  J1939_SPN7454_UNSAFE                         = 0x0001,

  /* Error */
  J1939_SPN7454_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7454_NOTAVAILABLE                   = 0x0003,
} SPN7454_t;


/* SPN 7897 (SAE J1939DA): result of the last drive mode request */
typedef enum {

  /* Nothing asked */
  J1939_SPN7897_NOTRANSITION                   = 0x0000,

  /* Changing now */
  J1939_SPN7897_TRANSITIONINPROC               = 0x0001,

  /* Refused: no such mode */
  J1939_SPN7897_MODEUNAVAIL                    = 0x0002,

  /* Refused: vehicle speed */
  J1939_SPN7897_SPEEDUNACCEPTABLE              = 0x0003,

  /* Refused: battery charge level */
  J1939_SPN7897_SOCUNACCEPTABLE                = 0x0004,

  /* Refused: a limit set by the manufacturer, for example on time or distance */
  J1939_SPN7897_LIMITEXCEEDED                  = 0x0005,

  /* Refused: a battery limit */
  J1939_SPN7897_LIMITTHRESHEXCEEDED            = 0x0006,

  /* Refused: no reason given */
  J1939_SPN7897_DENIED                         = 0x000D,

  /* Error */
  J1939_SPN7897_ERROR                          = 0x000E,

  /* Not available (despite the name) */
  J1939_SPN7897_NOREQUEST                      = 0x000F,
} SPN7897_t;


/* SPN 7896 (SAE J1939DA): drive mode in use */
typedef enum {

  /* None */
  J1939_PGN7896_NOREQUEST                      = 0x0000,

  /* Hold the battery level */
  J1939_PGN7896_SUSTAINING                     = 0x0001,

  /* Raise the battery level */
  J1939_PGN7896_INCREASING                     = 0x0002,

  /* Use up the battery */
  J1939_PGN7896_DEPLETING                      = 0x0003,

  /* Battery not used */
  J1939_PGN7896_OFFLINE                        = 0x0004,

  /* Drive on the battery alone */
  J1939_PGN7896_SOURCEONLY                     = 0x0005,

  /* Error */
  J1939_PGN7896_ERROR                          = 0x000E,

  /* Not available */
  J1939_PGN7896_NOTAVAILABLE                   = 0x000F,
} PGN7896_t;


/* SPN 8267 (SAE J1939DA): drive disabled by the drive system */
typedef enum {

  /* Drive possible */
  J1939_SPN8267_ENABLED                        = 0x0000,

  /* Drive disabled */
  J1939_SPN8267_DISABLED                       = 0x0001,

  /* Error */
  J1939_SPN8267_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN8267_NOTAVAILABLE                   = 0x0003,
} SPN8267_t;


/* SPN 7898 (SAE J1939DA): state of the outside energy source or load */
typedef enum {

  /* None */
  J1939_SPN7898_NOCONNECTION                   = 0x0000,

  /* Connection 1: check failed */
  J1939_SPN7898_FAILED1                        = 0x0001,

  /* Connection 1: being checked */
  J1939_SPN7898_VERIFICATION1                  = 0x0002,

  /* Connection 1: supply and load */
  J1939_SPN7898_DRAINSOURCE1                   = 0x0003,

  /* Connection 1: supply */
  J1939_SPN7898_SOURCE1                        = 0x0004,

  /* Connection 1: load */
  J1939_SPN7898_DRAIN1                         = 0x0005,

  /* Connection 2: check failed */
  J1939_SPN7898_FAILED2                        = 0x0006,

  /* Connection 2: being checked */
  J1939_SPN7898_VERIFICATION2                  = 0x0007,

  /* Connection 2: supply and load */
  J1939_SPN7898_DRAINSOURCE2                   = 0x0008,

  /* Connection 2: supply */
  J1939_SPN7898_SOURCE2                        = 0x0009,

  /* Connection 2: load */
  J1939_SPN7898_DRAIN2                         = 0x000A,

  /* Error */
  J1939_SPN7898_ERROR                          = 0x000E,

  /* Not available */
  J1939_SPN7898_NOTAVAILABLE                   = 0x000F,
} SPN7898_t;


/* SPN 7551 (SAE J1939DA): a charging cable is plugged in; used to keep the vehicle from driving off */
typedef enum {

  /* Not plugged in */
  J1939_SPN7551_NOTCONNECTED                   = 0x0000,

  /* Plugged in */
  J1939_SPN7551_CONNECTED                      = 0x0001,

  /* Error */
  J1939_SPN7551_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7551_NOTAVAILABLE                   = 0x0003,
} SPN7551_t;


/* SPN 7550 (SAE J1939DA): coolant level switch, power electronics circuit */
typedef enum {

  /* Low */
  J1939_SPN7550_COOLANTLOW                     = 0x0000,

  /* Enough */
  J1939_SPN7550_COOLANTGOOD                    = 0x0001,

  /* Error */
  J1939_SPN7550_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7550_NOTAVAILABLE                   = 0x0003,
} SPN7550_t;


/* SPN 7549 (SAE J1939DA): coolant level switch, traction motor circuit */
typedef enum {

  /* Low */
  J1939_SPN7549_COOLANTLOW                     = 0x0000,

  /* Enough */
  J1939_SPN7549_COOLANTGOOD                    = 0x0001,

  /* Error */
  J1939_SPN7549_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7549_NOTAVAILABLE                   = 0x0003,
} SPN7549_t;


/* SPN 7548 (SAE J1939DA): switch that bypasses the drive system's self-protection */
typedef enum {

  /* Off */
  J1939_SPN7548_NOTACTIVE                      = 0x0000,

  /* On */
  J1939_SPN7548_ACTIVE                         = 0x0001,

  /* Error */
  J1939_SPN7548_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7548_NOTAVAILABLE                   = 0x0003,
} SPN7548_t;


/* SPN 7555 (SAE J1939DA): driver's switch that shuts the whole drive system down */
typedef enum {

  /* Off: system may run */
  J1939_SPN7555_ENABLED                        = 0x0000,

  /* On: system shut down */
  J1939_SPN7555_DISABLED                       = 0x0001,

  /* Error */
  J1939_SPN7555_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7555_NOTAVAILABLE                   = 0x0003,
} SPN7555_t;


/* SPN 7554 (SAE J1939DA): driver's switch that turns only hybrid drive off */
typedef enum {

  /* Off: hybrid drive may be used */
  J1939_SPN7554_ENABLED                        = 0x0000,

  /* On: hybrid drive off */
  J1939_SPN7554_DISABLED                       = 0x0001,

  /* Error */
  J1939_SPN7554_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7554_NOTAVAILABLE                   = 0x0003,
} SPN7554_t;


/* SPN 7553 (SAE J1939DA): driver's switch that turns off regeneration by the brake pedal */
typedef enum {

  /* Off: the pedal may start regeneration */
  J1939_SPN7553_BRAKEPEDALREGEN                = 0x0000,

  /* On: the pedal must not start regeneration */
  J1939_SPN7553_NOBRAKEPEDALREGEN              = 0x0001,

  /* Error */
  J1939_SPN7553_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7553_NOTAVAILABLE                   = 0x0003,
} SPN7553_t;


/* SPN 7552 (SAE J1939DA): driver's switch that turns off all regeneration */
typedef enum {

  /* Off: regeneration may be used */
  J1939_SPN7552_REGENENABLED                   = 0x0000,

  /* On: no regeneration */
  J1939_SPN7552_REGENDISABLED                  = 0x0001,

  /* Error */
  J1939_SPN7552_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN7552_NOTAVAILABLE                   = 0x0003,
} SPN7552_t;


/* SPN 8476 (SAE J1939DA): coolant filling switch, traction motor circuit */
typedef enum {

  /* Off */
  J1939_SPN8476_PUMPOFF                        = 0x0000,

  /* On */
  J1939_SPN8476_PUMPON                         = 0x0001,

  /* Error */
  J1939_SPN8476_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN8476_NOTAVAILABLE                   = 0x0003,
} SPN8476_t;


/* SPN 8475 (SAE J1939DA): coolant filling switch, power electronics circuit */
typedef enum {

  /* Off */
  J1939_SPN8475_PUMPOFF                        = 0x0000,

  /* On */
  J1939_SPN8475_PUMPON                         = 0x0001,

  /* Error */
  J1939_SPN8475_ERROR                          = 0x0002,

  /* Not available */
  J1939_SPN8475_NOTAVAILABLE                   = 0x0003,
} SPN8475_t;


/* PGN 64197 (SAE J1939DA): charger load current at EVSE 1, sent by the charger */
#define J1939_ID_EVSE1AC3PL (419087616) // 0x18FAC500
typedef struct EVSE1AC3PL {
  /* SPN 13009: present charger current, L1 or single phase; 1/16 A per bit */
  uint16_t HVESS_Charger_RMS_current_L1;

  /* SPN 13010: present charger current, L2; 1/16 A per bit */
  uint16_t HVESS_Charger_RMS_current_L2;

  /* SPN 13011: present charger current, L3; 1/16 A per bit */
  uint16_t HVESS_Charger_RMS_current_L3;

  /* SPN 13012: present charger current, neutral; 1/16 A per bit */
  uint16_t HVESS_Charger_RMS_current_N;

} EVSE1AC3PL_t;



/* PGN 64213 (SAE J1939DA): current limits of EVSE 1 (AC), sent by the inlet controller */
#define J1939_ID_EVSE1ACS1 (419091712) // 0x18FAD500
typedef struct EVSE1ACS1 {
  /* SPN 12865: EVSE current limit, L1 or single phase; 1/16 A per bit */
  uint16_t EVSE_AC_RMS_CurrentLimitL1;

  /* SPN 13003: EVSE current limit, L2; 1/16 A per bit */
  uint16_t EVSE_AC_RMS_CurrentLimitL2;

  /* SPN 13004: EVSE current limit, L3; 1/16 A per bit */
  uint16_t EVSE_AC_RMS_CurrentLimitL3;

  /* SPN 13005: EVSE current limit, neutral; 1/16 A per bit */
  uint16_t EVSE_AC_RMS_CurrentLimitN;

} EVSE1ACS1_t;



/* PGN 64196 (SAE J1939DA): nominal voltage and frequency of EVSE 1 (AC), sent by the inlet
 * controller */
#define J1939_ID_EVSE1ACSV (419087360) // 0x18FAC400
typedef struct EVSE1ACSV {
  /* SPN 13006: nominal voltage L1 to N; 0.05 V per bit */
  uint16_t SeNomVoltageL1N;

  /* SPN 13007: nominal voltage L to L; 0.05 V per bit; Not Available if single phase */
  uint16_t SeNomVoltageLL;

  /* SPN 13008: AC supply frequency at the EVSE */
  uint8_t SeFrequency;

  /*  
   */
  uint8_t unused;

  /*  
   */
  uint16_t unused1;

} EVSE1ACSV_t;



/* PGN 21248 (SAE J1939DA): commands to the inlet controller of EVSE 1; defined here but not used */
#define J1939_ID_EVSE1C1 (408092672) // 0x18530000
typedef struct EVSE1C1 {
  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /*  
   */
  unsigned int unused2 : 4;

  /* SPN 12864: lock or unlock request for the inlet lock (EVSE 1) */
  unsigned int EVSE1_ConnectorLockCommand : 4;

  /*  
   */
  uint8_t unused3;

  /*  
   */
  uint16_t unused4;

  /*  
   */
  uint16_t unused5;

  /*  
   */
  uint16_t unused6;

} EVSE1C1_t;



/* PGN 64214 (SAE J1939DA): inlet latch and lock of EVSE 1 (AC or DC), sent by the inlet controller */
#define J1939_ID_EVSE1S1 (419091968) // 0x18FAD600
typedef struct EVSE1S1 {
  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /*  
   */
  unsigned int unused7 : 1;

  /* SPN 12863: inlet lock state (EVSE 1) */
  unsigned int EVSE1_ConnectorLockState : 3;

  /* SPN 12862: manual unlock switch of the inlet (EVSE 1), if fitted */
  unsigned int EVSE1_ManualOverRide : 2;

  /* SPN 12861: connector latch (EVSE 1): switch S3 in the coupler */
  unsigned int EVSE1_ConnectorReleaseLatch : 2;

  /*  
   */
  uint8_t unused8;

  /*  
   */
  uint16_t unused9;

  /*  
   */
  uint16_t unused10;

  /*  
   */
  uint16_t unused12;

} EVSE1S1_t;



/* Not from SAE J1939DA: proprietary message with the proximity state and page 0 of SeInfoList */
#define J1939_ID_INLETPROXANDSEINFO (436207104) // 0x19FFFE00
typedef struct InletProxAndSeInfo {
  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* Interpreted system state based on EvStatus and SeStatus
   */
  unsigned int Se_Ev_System_State : 4;

  /*  
   */
  unsigned int Prox_Status : 4;

  /*  
   */
  uint8_t SeInfoPageNumber;

  /*  
   */
  uint8_t SeInfoEntry1;

  /*  
   */
  uint8_t SeInfoEntry2;

  /*  
   */
  uint8_t SeInfoEntry3;

  /*  
   */
  uint8_t SeInfoEntry4;

  /*  
   */
  uint8_t SeInfoEntry5;

  /*  
   */
  uint8_t SeInfoEntry6;

} InletProxAndSeInfo_t;



/* PGN 32768 (SAE J1939DA): commands to the drive system; carries the charge permission */
#define J1939_ID_HSC1 (411041792) // 0x18800000
typedef struct HSC1 {
  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7560: request to shut the hybrid or electric drive system down */
  unsigned int HybridSystemShutdownCommand : 2;

  /* SPN 7559: request to block regenerative braking */
  unsigned int HybridRegenBrakingDisableRequest : 2;

  /* SPN 7558: request to block hybrid drive */
  unsigned int HybridPropulsionDisableRequest : 2;

  /* SPN 7557: request to bypass the drive system's self-protection */
  unsigned int HybridPropulsionOverrideRequest : 2;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7889: drive mode the driver has asked for */
  unsigned int HybridPropulsionModeRequest : 4;

  /* SPN 7888: operating state the driver has asked for */
  unsigned int OperatorVehicleModeRequest : 4;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 13154: AC or DC supply at the connection named in SPN 7890 */
  unsigned int ConnectedEnergySourceType : 2;

  /* SPN 10148: permission to charge the traction battery from the EVSE */
  unsigned int HVESChargeConsent : 2;

  /* SPN 7890: what to do with an outside energy source or load */
  unsigned int ExternalEnergyConnectionDemand : 4;

  /* SPN 7891: wanted battery charge or discharge rate; 0.4 % per bit */
  uint8_t Charge_DischargeRateRequest;

  /* SPN 7892: wanted battery charge level; 0.4 % per bit */
  uint8_t EnergySourceSetPointRequest;

  /* SPN 9706: speed limit wanted for the drive mode of SPN 7889; 1 km/h per bit */
  uint8_t HybridRequestedMaximumSpeed;

  /* SPN 9707: distance wanted for the drive mode of SPN 7889; 1/32 km per bit */
  uint16_t HybridModeRequestedDistance;

} HSC1_t;



/* PGN 64706 (SAE J1939DA): state of the drive system */
#define J1939_ID_HSS1 (419217920) // 0x18FCC200
typedef struct HSS1 {
  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 6810: emissions-related (OBD) fault present in the drive system */
  unsigned int HybridSystemOBDRelatedDTCStatus : 2;

  /* SPN 5874: drive system stop lamp */
  unsigned int HybridSystemStopIndicator : 2;

  /* SPN 5873: drive system overheat lamp */
  unsigned int HybridSystemOverheatIndicator : 2;

  /* SPN 5872: drive system warning lamp */
  unsigned int HybridSystemWarningIndicator : 2;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7449: traction motor overspeed lamp */
  unsigned int HybridSystemMotorOverspeedIndicator : 2;

  /* SPN 7448: drive system service lamp */
  unsigned int HybridSystemServiceIndicator : 2;

  /* SPN 7418: whether the electric drive may be turning the engine */
  unsigned int HybridSystemEngineAssistStatus : 2;

  /* SPN 7315: vehicle is able to drive off */
  unsigned int PropulsionSystemActive : 2;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7453: drive system has started up */
  unsigned int HybridSystemInitializationIndicator : 2;

  /* SPN 7452: regenerative braking state */
  unsigned int HybridSystemRegenerativeBrakingIndicator : 2;

  /* SPN 7451: electric alternator fault lamp */
  unsigned int HybridSystemElectricAlternatorIndicator : 2;

  /* SPN 7450: overspeed buzzer request */
  unsigned int HybridSystemMotorOverspeedAudibleAlarm : 2;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /*  
   */
  unsigned int unused13 : 2;

  /* SPN 7894: battery charging drive mode can be selected */
  unsigned int StoredEnergySourceIncreasingModeAllowed : 2;

  /* SPN 7893: battery-only drive mode can be selected */
  unsigned int StoredEnergySourceOnlyModeAllowed : 2;

  /* SPN 7454: high-voltage isolation or enclosure fault detected */
  unsigned int HybridSystemHighVoltageExposureIndicator : 2;

  /* SPN 7895: battery charge level; 0.4 % per bit */
  uint8_t StoredEnergySourceLevel;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7897: result of the last drive mode request */
  unsigned int HybridPropulsionModeTransitionStatus : 4;

  /* SPN 7896: drive mode in use */
  unsigned int HybridPropulsionModeStatus : 4;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /*  
   */
  unsigned int unused14 : 2;

  /* SPN 8267: drive disabled by the drive system */
  unsigned int HybridSystemPropulsionDisableStatus : 2;

  /* SPN 7898: state of the outside energy source or load */
  unsigned int ExternalEnergySourceConnectionStatus : 4;

  /*  
   */
  uint8_t unused15;

} HSS1_t;



/* PGN 65238 (SAE J1939DA): switches and inputs of the drive system; carries the plugged-in signal */
#define J1939_ID_HSI1 (419354112) // 0x18FED600
typedef struct HSI1 {
  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7551: a charging cable is plugged in; used to keep the vehicle from driving off */
  unsigned int HybridSystemOffBoardChargerConnectionStatus : 2;

  /* SPN 7550: coolant level switch, power electronics circuit */
  unsigned int HybridSystemPowerElectronicsCoolantLevelSwitch : 2;

  /* SPN 7549: coolant level switch, traction motor circuit */
  unsigned int HybridSystemPropulsionCoolantLevelSwitch : 2;

  /* SPN 7548: switch that bypasses the drive system's self-protection */
  unsigned int HybridSystemProtectionOverrideSwitch : 2;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /* SPN 7555: driver's switch that shuts the whole drive system down */
  unsigned int HybridSystemShutdownSwitch : 2;

  /* SPN 7554: driver's switch that turns only hybrid drive off */
  unsigned int HybridSystemPropulsionDisableSwitch : 2;

  /* SPN 7553: driver's switch that turns off regeneration by the brake pedal */
  unsigned int HybridSystemBrakePedalRegenerativeBrakingDisableSwitch : 2;

  /* SPN 7552: driver's switch that turns off all regeneration */
  unsigned int HybridSystemRegenerativeBrakingDisableSwitch : 2;

  /* SPN 7556: driver's setting for regeneration while coasting; 0.4 % per bit */
  uint8_t HybridSystemCoastingRegenerativeBrakingLevelSelector;

  
  /* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
   * Starting a bitmapped block of 1 bytes
   * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
  /*  
   */
  unsigned int unused16 : 4;

  /* SPN 8476: coolant filling switch, traction motor circuit.  The names of this member and the
   * next are swapped; neither is used. */
  unsigned int PowerElectronicsCoolantFillSwitch : 2;

  /* SPN 8475: coolant filling switch, power electronics circuit.  See the note on SPN 8476. */
  unsigned int PropulsionMotorCoolantFillSwitch : 2;

  /*  
   */
  uint16_t unused17;

  /*  
   */
  uint16_t unused18;

} HSI1_t;



/* ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ * 
 * Read/Write Function Prototypes
 * ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ */
int read_EVSE1AC3PL (void *dest, uint8_t *buf, int offset, int buf_size);
int write_EVSE1AC3PL (uint8_t *can_data, void *src);
int read_EVSE1ACS1 (void *dest, uint8_t *buf, int offset, int buf_size);
int write_EVSE1ACS1 (uint8_t *can_data, void *src);
int read_EVSE1ACSV (void *dest, uint8_t *buf, int offset, int buf_size);
int write_EVSE1ACSV (uint8_t *can_data, void *src);
int read_EVSE1C1 (void *dest, uint8_t *buf, int offset, int buf_size);
int write_EVSE1C1 (uint8_t *can_data, void *src);
int read_EVSE1S1 (void *dest, uint8_t *buf, int offset, int buf_size);
int write_EVSE1S1 (uint8_t *can_data, void *src);
int read_InletProxAndSeInfo (void *dest, uint8_t *buf, int offset, int buf_size);
int write_InletProxAndSeInfo (uint8_t *can_data, void *src);
int read_HSC1 (void *dest, uint8_t *buf, int offset, int buf_size);
int write_HSC1 (uint8_t *can_data, void *src);
int read_HSS1 (void *dest, uint8_t *buf, int offset, int buf_size);
int write_HSS1 (uint8_t *can_data, void *src);
int read_HSI1 (void *dest, uint8_t *buf, int offset, int buf_size);
int write_HSI1 (uint8_t *can_data, void *src);

#endif // HEADER GUARD
