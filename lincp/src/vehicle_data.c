/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* EV: the vehicle data interface (lincp_vehicle.h). The start-up clears RAM, so no group is known then. */
#include "vehicle_data.h"
#include "globals.h"
#include "pilot.h"
#include "lin-cp.h"
#include "lock.h"
#include "lincp.h"
#include "hal.h"

#ifdef EV_CONFIG

#ifdef CH_A_ONLY
#define CHANNELS 1U
#else
#define CHANNELS 2U
#endif

typedef struct {
  lincp_vehicle_odometer_t odometer;
  lincp_vehicle_capacity_t capacity;
  lincp_vehicle_fuel_range_t fuel_range;
  lincp_vehicle_battery_t battery;
  lincp_vehicle_air_t air;
  lincp_vehicle_battery_temp_t battery_temp;
  lincp_vehicle_cell_volt_t cell_volt;
  lincp_vehicle_balancing_t balancing;
  lincp_vehicle_coarse_temp_t coarse_temp;
  lincp_vehicle_balance_state_t balance_state;
  lincp_vehicle_health_t health;
  lincp_vehicle_soc_t soc;
} store_t;
static store_t store[CHANNELS];
static uint16_t known[CHANNELS];          /* a bit for each group */

#define KNOWN(ch, group) ((bool)((known[ch] >> (uint8_t)(group)) & 1U))

/* where a group lies in the store. By a switch: the start-up copies no initialised table of addresses (the S12G96 has no copy-down) */
static uint8_t * place(uint8_t ch, lincp_vehicle_group_t group, uint8_t *size) {
#define AT(member) *size = (uint8_t)sizeof(store[ch].member); return (uint8_t *)&store[ch].member
  switch (group) {
    case LINCP_VEHICLE_ODOMETER:      AT(odometer);
    case LINCP_VEHICLE_CAPACITY:      AT(capacity);
    case LINCP_VEHICLE_FUEL_RANGE:    AT(fuel_range);
    case LINCP_VEHICLE_BATTERY:       AT(battery);
    case LINCP_VEHICLE_HEALTH:        AT(health);
    case LINCP_VEHICLE_SOC:           AT(soc);
    case LINCP_VEHICLE_AIR:           AT(air);
    case LINCP_VEHICLE_BATTERY_TEMP:  AT(battery_temp);
    case LINCP_VEHICLE_COARSE_TEMP:   AT(coarse_temp);
    case LINCP_VEHICLE_CELL_VOLT:     AT(cell_volt);
    case LINCP_VEHICLE_BALANCING:     AT(balancing);
    case LINCP_VEHICLE_BALANCE_STATE: AT(balance_state);
    default: *size = 0; return (uint8_t *)&store[ch];
  }
#undef AT
}

void lincp_ev_vehicle_group_set(uint8_t ch, lincp_vehicle_group_t group, const void *values) {
  const uint8_t *from = (const uint8_t *)values;
  uint8_t *to;
  uint8_t i, size;
  hal_irq_state_t s;
  if (ch >= CHANNELS || group >= LINCP_VEHICLE_GROUPS || values == NULL) return;
  to = place(ch, group, &size);
  s = hal_irq_save();                     /* the tick reads the group as one */
  for (i = 0; i < size; i++) to[i] = from[i];
  known[ch] |= (uint16_t)(1U << (uint8_t)group);
  hal_irq_restore(s);
}

void lincp_ev_vehicle_group_clear(uint8_t ch, lincp_vehicle_group_t group) {
  hal_irq_state_t s;
  if (ch >= CHANNELS || group >= LINCP_VEHICLE_GROUPS) return;
  s = hal_irq_save();
  known[ch] &= (uint16_t)~(uint16_t)(1U << (uint8_t)group);
  hal_irq_restore(s);
}

/* J3068/1 6.1.50: the latch of a J1772 inlet, from the proximity circuit */
static uint8_t latch_code(uint8_t ch) {
#ifdef TYPE_I_COUPLER
#ifndef DISABLE_PROX_CHECKING
  if (IEC_Prox_Voltage[ch] == IEC_J1772_PRESSED) return EVSTATUSINLETLATCH_RELEASED;
  if (IEC_Prox_Voltage[ch] == IEC_J1772_RELEASED) return EVSTATUSINLETLATCH_ENGAGED;
#else
  (void)ch;
#endif
  return EVSTATUSINLETLATCH_ERROR;        /* "unknown": nothing plugged in, or no proximity circuit to read */
#else
  (void)ch;
  return EVSTATUSINLETLATCH_NOT_AVAILABLE;
#endif
}

void vehicle_data_fill(uint8_t ch, ev_data_vars_t * _FAR_ v) {
  const store_t *p;
  v->EvStatusInletLatch = latch_code(ch);
  v->EvStatusInletOverride = inlet_override_code(ch);
  v->EvStatusInletLock = inlet_lock_code(ch);
  if (ch >= CHANNELS || known[ch] == 0U) return;
  p = &store[ch];
  if (KNOWN(ch, LINCP_VEHICLE_ODOMETER)) v->EvOdometer = p->odometer.odometer;
  if (KNOWN(ch, LINCP_VEHICLE_CAPACITY)) { v->EvHVESSDishargeCapacity = p->capacity.discharge; v->EvHVESSChargeCapacity = p->capacity.charge; }
  if (KNOWN(ch, LINCP_VEHICLE_FUEL_RANGE)) v->EvFuelRange = p->fuel_range.fuel_range;
  if (KNOWN(ch, LINCP_VEHICLE_BATTERY)) { v->EvHVESSVoltage = p->battery.voltage; v->EvHVESSCurrent = p->battery.current; }
  if (KNOWN(ch, LINCP_VEHICLE_HEALTH)) v->EvHVESSHealth = p->health.health;
  if (KNOWN(ch, LINCP_VEHICLE_SOC)) v->EvHVESSUserSOC = p->soc.user_soc;
  if (KNOWN(ch, LINCP_VEHICLE_AIR)) { v->EvAmbientTemp = p->air.ambient; v->EvCabinTemp = p->air.cabin; }
  if (KNOWN(ch, LINCP_VEHICLE_BATTERY_TEMP)) { v->EvMaxHVESSTemp = p->battery_temp.max; v->EvMinHVESSTemp = p->battery_temp.min; v->EvHVESSCellTemp = p->battery_temp.cell; }
  if (KNOWN(ch, LINCP_VEHICLE_COARSE_TEMP)) { v->EvHVESSElecTemp = p->coarse_temp.electronics; v->EvHVESSTemp = p->coarse_temp.battery; }
  if (KNOWN(ch, LINCP_VEHICLE_CELL_VOLT)) { v->EvMaxHVESSCellVolt = p->cell_volt.max; v->EvMinHVESSCellVolt = p->cell_volt.min; v->EvStatusCellVoltDiff = p->cell_volt.difference; }
  if (KNOWN(ch, LINCP_VEHICLE_BALANCING)) v->EvNumHVESSCellBalancing = p->balancing.cells;
  if (KNOWN(ch, LINCP_VEHICLE_BALANCE_STATE)) { v->EvStatusCellBal = p->balance_state.balance; v->EvActiveCellBal = p->balance_state.active; }
}

/* the pilot first: it is there with every live station, also where the proximity circuit has failed */
static uint8_t connector_code(uint8_t ch) {
  EV_STATE st = ev_state(ch);
  if (st != EV_A && st != EV_E && st != EV_F1) return LINCP_CONNECTOR_IN;
#ifdef DISABLE_PROX_CHECKING
  return LINCP_CONNECTOR_UNKNOWN;
#else
  if (IEC_Prox_Voltage[ch] == IEC_ERROR_LOW || IEC_Prox_Voltage[ch] == IEC_ERROR_HIGH) return LINCP_CONNECTOR_PROX_ERROR;
  return evse_prox_present_p(ch) ? LINCP_CONNECTOR_IN : LINCP_CONNECTOR_NONE;
#endif
}

static void status_of(uint8_t ch, lincp_ev_status_t *out) {
  uint8_t i, amps;
  EV_STATE st = ev_state(ch);
  bool lin = lin_evse_present_p(ch);
  out->supply_pwm = (bool)(st == EV_B2 || st == EV_C2);
  out->supply_present = (bool)(lin || out->supply_pwm);
  out->supply_permitted = FALSE;
  for (i = 0; i < 4U; i++) {
    amps = (st == EV_C2 || st == EV_LR) ? lincp_ev_current_limit(ch, i) : 0;
    if (amps > 250U) amps = 0;            /* no value of a limit (J3068 8.3.20) */
    out->limit_a[i] = amps;
    if (i < 3U && amps != 0U) out->supply_permitted = TRUE;
  }
  out->nom_volt_ln = 0xFFFFU;
  out->nom_volt_ll = 0xFFFFU;
  out->frequency = 0xFFU;
  if (lin) lin_cp_ev_supply(ch, &out->nom_volt_ln, &out->nom_volt_ll, &out->frequency);
  out->inlet_latch = latch_code(ch);
  out->inlet_lock = inlet_lock_code(ch);
  out->inlet_override = inlet_override_code(ch);
  out->connector = connector_code(ch);
}

void lincp_ev_status_get(uint8_t ch, lincp_ev_status_t *out) {
  hal_irq_state_t s;
  if (ch > 1U || out == NULL) return;
  s = hal_irq_save();                     /* the tick writes what this reads */
  status_of(ch, out);
  hal_irq_restore(s);
}

#else

void lincp_ev_vehicle_group_set(uint8_t ch, lincp_vehicle_group_t group, const void *values) { (void)ch; (void)group; (void)values; }
void lincp_ev_vehicle_group_clear(uint8_t ch, lincp_vehicle_group_t group) { (void)ch; (void)group; }
void lincp_ev_status_get(uint8_t ch, lincp_ev_status_t *out) { (void)ch; (void)out; }

#endif
