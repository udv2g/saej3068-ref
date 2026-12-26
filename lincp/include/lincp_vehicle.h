/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * lincp_vehicle.h - EV: what the vehicle tells the LIN-CP layer, and what the layer tells the vehicle. Any source may fill it: a vehicle bus, the product's own code, a test. The layer knows J3068
 * fields only: units and codes are those of SAE J3068/1 clause 6.1, and a value with every bit set is Not Available.
 *
 * Every call is for the main loop only; the layer masks interrupts itself while it copies. The wish to charge, the load current and the limits are in lincp.h. In an SE the calls do nothing.
 */
#ifndef LINCP_VEHICLE_H
#define LINCP_VEHICLE_H

#include "lincp_platform.h"
#include "lincp.h"      /* the wish to charge, the load current, the current limit */

/* ---- values for the data stage (J3068/1 6.2.3) -----------------------------------------------------------------------------------------------------------------------------------------------
   A group is set as a whole, so values that belong together change together (6.1.22, 6.1.29), and a cycle of pages carries one consistent set: a new value goes out with the next cycle. */
typedef struct { uint32_t odometer; } lincp_vehicle_odometer_t;                                 /* 6.1.46 */
typedef struct { uint32_t discharge, charge; } lincp_vehicle_capacity_t;                        /* 6.1.23, 6.1.21: 24 bits each */
typedef struct { uint16_t fuel_range; } lincp_vehicle_fuel_range_t;                             /* 6.1.19 */
typedef struct { uint16_t voltage, current; } lincp_vehicle_battery_t;                          /* 6.1.29, 6.1.22 */
typedef struct { uint8_t health; } lincp_vehicle_health_t;                                      /* 6.1.25 */
typedef struct { uint8_t user_soc; } lincp_vehicle_soc_t;                                       /* 6.1.28 */
typedef struct { uint16_t ambient, cabin; } lincp_vehicle_air_t;                                /* 6.1.5, 6.1.6 */
typedef struct { uint16_t max, min, cell; } lincp_vehicle_battery_temp_t;                       /* 6.1.40, 6.1.42, 6.1.20 */
typedef struct { uint8_t electronics, battery; } lincp_vehicle_coarse_temp_t;                   /* 6.1.24, 6.1.27 */
typedef struct { uint16_t max, min; uint8_t difference; } lincp_vehicle_cell_volt_t;            /* 6.1.39, 6.1.41, 6.1.49: 4 bits */
typedef struct { uint16_t cells; } lincp_vehicle_balancing_t;                                   /* 6.1.44 */
typedef struct { uint8_t balance, active; } lincp_vehicle_balance_state_t;                      /* 6.1.48, 6.1.3: 2 bits each. active: 1 = being balanced, as SPN 8102; the table of 6.1.3 has it the other way round (docs/CONFORMANCE.md) */

typedef enum {                      /* the type that `values` points to */
  LINCP_VEHICLE_ODOMETER = 0,       /* lincp_vehicle_odometer_t */
  LINCP_VEHICLE_CAPACITY,           /* lincp_vehicle_capacity_t */
  LINCP_VEHICLE_FUEL_RANGE,         /* lincp_vehicle_fuel_range_t */
  LINCP_VEHICLE_BATTERY,            /* lincp_vehicle_battery_t */
  LINCP_VEHICLE_HEALTH,             /* lincp_vehicle_health_t */
  LINCP_VEHICLE_SOC,                /* lincp_vehicle_soc_t */
  LINCP_VEHICLE_AIR,                /* lincp_vehicle_air_t */
  LINCP_VEHICLE_BATTERY_TEMP,       /* lincp_vehicle_battery_temp_t */
  LINCP_VEHICLE_COARSE_TEMP,        /* lincp_vehicle_coarse_temp_t */
  LINCP_VEHICLE_CELL_VOLT,          /* lincp_vehicle_cell_volt_t */
  LINCP_VEHICLE_BALANCING,          /* lincp_vehicle_balancing_t */
  LINCP_VEHICLE_BALANCE_STATE,      /* lincp_vehicle_balance_state_t */
  LINCP_VEHICLE_GROUPS
} lincp_vehicle_group_t;

void lincp_ev_vehicle_group_set(uint8_t ch, lincp_vehicle_group_t group, const void *values);
void lincp_ev_vehicle_group_clear(uint8_t ch, lincp_vehicle_group_t group);   /* the values are too old, or their source is gone: Not Available */

/* ---- the vehicle's consent -------------------------------------------------------------------------------------------------------------------------------------------------------------------
   In a build with EV_VEHICLE_CONSENT_REQD there is no charging before the vehicle has allowed it, and when it no longer does, an ordinary stop follows (J3068 9.7.4.1). In any other build the call
   has no effect. The consent only allows: whether the vehicle wants to charge is lincp_ev_set_vehicle() (lincp.h). Charging begins with both; it goes on for EV_SLEEP_DELAY after the last yes. */
void lincp_ev_charge_consent_set(uint8_t ch, bool allowed);

/* ---- the VIN -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
   In a build with EV_VIN_FROM_VEHICLE the EV asks for the VIN once in every connection, as soon as a supply equipment has shown itself on LIN, and holds its identification back until one of the two calls
   comes, 6 s at most (EvIDStatus = ID_NOT_READY, J3068/1 7.2.2.2). Then it goes on, without an answer with the VIN of the product's identity text (hal_identity_string()). A VIN that comes later is not taken. */
bool lincp_ev_vin_wanted(uint8_t ch);                  /* TRUE from then until one of the next two */
bool lincp_ev_vin_set(uint8_t ch, const char *vin);    /* 8 to 17 characters 0x20 to 0x7E and a zero; characters not to be shown are left out at the end or are '*' (6.1.59.1). FALSE: not taken */
void lincp_ev_vin_unavailable(uint8_t ch);             /* there is none */

/* ---- what the vehicle may want to know ------------------------------------------------------------------------------------------------------------------------------------------------------- */
#define LINCP_CONNECTOR_NONE        0
#define LINCP_CONNECTOR_IN          1   /* the proximity circuit or the pilot shows one */
#define LINCP_CONNECTOR_PROX_ERROR  2   /* the pilot shows none, and the proximity voltage is out of range */
#define LINCP_CONNECTOR_UNKNOWN     3   /* a build without proximity checking, and no pilot */
typedef struct {
    bool     supply_present;     /* an SE is connected: it has shown itself on LIN or PWM, and the pilot is there. Also while LIN sleeps */
    bool     supply_pwm;         /* it is a PWM station, also while its pilot is steady for a pause */
    bool     supply_permitted;   /* the vehicle may draw current now */
    uint8_t  limit_a[4];         /* L1, L2, L3, N in A: 0 to 250; 0 while the vehicle may not draw current */
    uint16_t nom_volt_ln;        /* as SeNomVoltageL1N on LIN; 0xFFFF = not available, always so on PWM and while LIN sleeps */
    uint16_t nom_volt_ll;        /* as SeNomVoltageLL, the same */
    uint8_t  frequency;          /* as SeFrequency on LIN; 0xFF = not available, always so on PWM */
    uint8_t  inlet_latch;        /* 0 released (button pressed), 1 engaged, 2 unknown, 3 not available (J3068/1 6.1.50) */
    uint8_t  inlet_lock;         /* 0 unlocked, 1 locked, 2 moving, 5 no lock, 6 error, 7 not available (6.1.51) */
    uint8_t  inlet_override;     /* 0 not active, 1 active, 2 error, 3 not available (6.1.52); here the stop button */
    uint8_t  connector;          /* LINCP_CONNECTOR_x */
} lincp_ev_status_t;
void lincp_ev_status_get(uint8_t ch, lincp_ev_status_t *out);          /* a consistent copy */

#endif /* LINCP_VEHICLE_H */
