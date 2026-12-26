/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* EV: the vehicle data interface (lincp_vehicle.h). The start-up clears RAM, so no group is known then. */
#include "vehicle_data.h"
#include "ids_handler.h"
#include "globals.h"
#include "pilot.h"
#include "lin-cp.h"
#include "lock.h"
#include "lin_sleep.h"
#include "lincp.h"
#include "scheduler.h"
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

/* a station that has shown itself in this connection is there until the connector is out or the pilot is gone, also while LIN sleeps: a vehicle controller that wakes up then must not hear "no source" */
static bool station_seen[2];
static void station_pass(uint8_t ch) {
  EV_STATE st = ev_state(ch);
  if (st == EV_LN || st == EV_LR || st == EV_B2 || st == EV_C2) station_seen[ch] = TRUE;
  else if (st != EV_B1) station_seen[ch] = FALSE;
  else if (ev_sleep_station_known_p(ch)) station_seen[ch] = TRUE;   /* this unit has restarted beside a station that sleeps */
}

static void status_of(uint8_t ch, lincp_ev_status_t *out) {
  uint8_t i, amps;
  EV_STATE st = ev_state(ch);
  bool lin = lin_evse_present_p(ch);
  out->supply_pwm = (bool)(st == EV_B2 || st == EV_C2);
  out->supply_present = station_seen[ch];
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

/* ---- consent and wish ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------
   A wish to charge ends when the vehicle has said no for EV_WISH_STABLE, or has not said yes for EV_SLEEP_DELAY; one that is silent for less has not refused, its controllers may just start again. A new
   wish begins when it has then said yes for EV_WISH_STABLE. Only that wakes a sleeping station (lin_sleep.c), so a vehicle bus that drops out for a moment does not. The supply follows the vehicle at
   once: it stops when the vehicle no longer says yes, and in a build that asks for consent, where the consent does that, EV_SLEEP_DELAY later. It never begins without a yes. */
typedef struct { bool on; uint32_t from; } lasting_t;
static bool lasts(lasting_t *p, bool on, uint32_t ms) {
  if (!on) { p->on = FALSE; return FALSE; }
  if (!p->on) { p->on = TRUE; p->from = GetCurrentRTITime(); }
  return (bool)((uint32_t)(GetCurrentRTITime() - p->from) >= ms);
}
static struct { uint8_t says; bool ended; lasting_t yes, no, not_yes; } wish[2];

void vehicle_init(uint8_t ch) {
#ifdef EV_VEHICLE_CONSENT_REQD
  wish[ch].says = LINCP_VEHICLE_SILENT;            /* nobody has spoken yet: the first yes is a new wish */
  wish[ch].ended = TRUE;
  ev_sleep_vehicle_silent(ch, TRUE);
  disable_desire_to_charge(ch, CHARGING_DISABLED_J1939);
  disable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);
#else
  wish[ch].says = LINCP_VEHICLE_WANTS;
  wish[ch].ended = FALSE;
#endif
  wish[ch].yes.on = wish[ch].no.on = wish[ch].not_yes.on = FALSE;
}

void vehicle_says(uint8_t ch, uint8_t says) {
  wish[ch].says = says;
  if (says == LINCP_VEHICLE_WANTS) {
    enable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);
  } else {
#ifdef EV_VEHICLE_CONSENT_REQD
    if (!ev_s2_closed_p(ch))                       /* at once, not in the next pass: a consent that comes with it must not close S2 on the yes before */
#endif
      disable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);
  }
}

static void vehicle_wish_pass(uint8_t ch) {
  bool yes = lasts(&wish[ch].yes, (bool)(wish[ch].says == LINCP_VEHICLE_WANTS), EV_WISH_STABLE);
  bool no = lasts(&wish[ch].no, (bool)(wish[ch].says == LINCP_VEHICLE_DOES_NOT), EV_WISH_STABLE);
  bool long_ago = lasts(&wish[ch].not_yes, (bool)(wish[ch].says != LINCP_VEHICLE_WANTS), EV_SLEEP_DELAY);
#ifdef EV_VEHICLE_CONSENT_REQD
  if (wish[ch].says != LINCP_VEHICLE_WANTS && (long_ago || !ev_s2_closed_p(ch))) disable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);   /* a supply that is on goes on for that long, but none begins without a yes */
#endif
  if (no || long_ago) wish[ch].ended = TRUE;
  else if (yes) wish[ch].ended = FALSE;
}

/* ---- the VIN --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- */
#ifdef EV_VIN_FROM_VEHICLE
enum { VIN_TO_ASK = 0, VIN_WANTED, VIN_SETTLED };
static struct { uint8_t state; uint32_t since; } vin[2];

bool vehicle_vin_pending_p(uint8_t ch) { return (bool)(vin[ch].state != VIN_SETTLED); }
static void vin_connection_ended(uint8_t ch) {
  if (vin[ch].state == VIN_TO_ASK) return;
  vin[ch].state = VIN_TO_ASK;
  ids_not_as_cleared(ch);
  ids_init(ch);                            /* the control sequence may have ended before the connection, with the VIN still settled: the identification starts afresh, not ready */
}
static void vin_pass(uint8_t ch) {
  if (vin[ch].state == VIN_TO_ASK && lin_evse_present_p(ch)) {
    ids_set_vin(ch, hal_identity_string(HAL_ID_EV_VIN));   /* not the one of the connection before */
    vin[ch].state = VIN_WANTED;
    vin[ch].since = GetCurrentRTITime();
  } else if (vin[ch].state == VIN_WANTED && (uint32_t)(GetCurrentRTITime() - vin[ch].since) >= EV_VIN_WAIT) {
    vin[ch].state = VIN_SETTLED;
  }
}
bool lincp_ev_vin_wanted(uint8_t ch) { return (bool)(ch <= 1U && vin[ch].state == VIN_WANTED); }
void lincp_ev_vin_unavailable(uint8_t ch) {
  hal_irq_state_t s = hal_irq_save();      /* the tick may settle it, or end the connection, at the same moment */
  if (lincp_ev_vin_wanted(ch)) vin[ch].state = VIN_SETTLED;
  hal_irq_restore(s);
}
bool lincp_ev_vin_set(uint8_t ch, const char *text) {
  uint8_t n;
  bool taken = FALSE;
  hal_irq_state_t s;
  if (text == NULL) return FALSE;
  for (n = 0; text[n] != 0; n++) if (n >= 17U || text[n] < 0x20 || text[n] > 0x7E) return FALSE;
  if (n < 8U) return FALSE;                /* 6.1.59.1 */
  s = hal_irq_save();
  if (lincp_ev_vin_wanted(ch)) {
    ids_set_vin(ch, text);
    vin[ch].state = VIN_SETTLED;
    taken = TRUE;
  }
  hal_irq_restore(s);
  return taken;
}
#else
bool vehicle_vin_pending_p(uint8_t ch) { (void)ch; return FALSE; }
bool lincp_ev_vin_wanted(uint8_t ch) { (void)ch; return FALSE; }
bool lincp_ev_vin_set(uint8_t ch, const char *text) { (void)ch; (void)text; return FALSE; }
void lincp_ev_vin_unavailable(uint8_t ch) { (void)ch; }
#endif

bool vehicle_wants_p(uint8_t ch) { return (bool)(wish[ch].says == LINCP_VEHICLE_WANTS); }
bool vehicle_wish_p(uint8_t ch) { return (bool)!wish[ch].ended; }

void lincp_ev_charge_consent_set(uint8_t ch, bool allowed) {
  if (ch > 1U) return;
#ifdef EV_VEHICLE_CONSENT_REQD
  if (allowed) enable_desire_to_charge(ch, CHARGING_DISABLED_J1939); else disable_desire_to_charge(ch, CHARGING_DISABLED_J1939);
#else
  (void)allowed;
#endif
}

/* ---- once in every pass, and at the unplug ------------------------------------------------------------------------------------------------------------------------------------------------- */
void vehicle_pass(uint8_t ch) {
  station_pass(ch);
  vehicle_wish_pass(ch);
#ifdef EV_VIN_FROM_VEHICLE
  vin_pass(ch);
#endif
}

/* comes in every pass while the proximity circuit shows no connector. As long as the pilot shows a station the circuit is at fault, and the connection goes on for the vehicle */
void vehicle_connection_ended(uint8_t ch) {
  EV_STATE st = ev_state(ch);
  if (st != EV_A && st != EV_E && st != EV_F1) return;
  station_seen[ch] = FALSE;
#ifdef EV_VIN_FROM_VEHICLE
  vin_connection_ended(ch);
#endif
}

#else

void lincp_ev_vehicle_group_set(uint8_t ch, lincp_vehicle_group_t group, const void *values) { (void)ch; (void)group; (void)values; }
void lincp_ev_vehicle_group_clear(uint8_t ch, lincp_vehicle_group_t group) { (void)ch; (void)group; }
void lincp_ev_status_get(uint8_t ch, lincp_ev_status_t *out) { (void)ch; (void)out; }
void lincp_ev_charge_consent_set(uint8_t ch, bool allowed) { (void)ch; (void)allowed; }

bool lincp_ev_vin_wanted(uint8_t ch) { (void)ch; return FALSE; }
bool lincp_ev_vin_set(uint8_t ch, const char *text) { (void)ch; (void)text; return FALSE; }
void lincp_ev_vin_unavailable(uint8_t ch) { (void)ch; }

#endif
