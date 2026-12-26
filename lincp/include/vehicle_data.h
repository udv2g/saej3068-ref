/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The layer's side of lincp_vehicle.h: the store of the vehicle's values, and the way from it into the pages of the data stage. */
#ifndef VEHICLE_DATA_H
#define VEHICLE_DATA_H

#include "lincp_vehicle.h"
#include "ids_handler.h"

#ifdef EV_CONFIG
/* from the tick, as a cycle of pages begins: every group the vehicle has given, and this unit's own inlet. What nobody has given stays as it is in `v` */
void vehicle_data_fill(uint8_t ch, ev_data_vars_t * _FAR_ v);
#endif

#endif
