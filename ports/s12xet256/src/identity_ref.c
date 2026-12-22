/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* hal_identity_string() for the XET256 port: the same placeholders as the S12G96 port's. A product replaces this file with its own text (compile-time constants in ROM,
   or values read from the EEPROM). The strings must stay in the unpaged region or the EEPROM: the layer reads them with plain 16-bit pointers. */
#include "hal.h"

static const char *const identity[HAL_IDENTITY_COUNT] = {
    "VINgoesHere234567", "SerialNumberGoesHere", "Vehicle", "Firmware", "ManufacturerGoesHere",
    "EVSEID", "SECCIDgoesHere", "A1234567B8901234", "Firmware", "Manufacturer", "MyAwesomeChargingStation",
    "D24XXXUDBMPUR2x4-000000000000001", "abcdefg", "abcdefg", "abcd123"
};

const char *hal_identity_string(hal_identity_t which) {
    return ((unsigned)which < (unsigned)HAL_IDENTITY_COUNT) ? identity[which] : 0;
}
