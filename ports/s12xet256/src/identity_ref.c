/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* hal_identity_string() and hal_certification_time() for the XET256 port: the same placeholders as the S12G96 port's. A product replaces this file with its own text (compile-time constants in ROM,
   or values read from the EEPROM). The strings must stay in the unpaged region or the EEPROM: the layer reads them with plain 16-bit pointers. */
#include "hal.h"

static const char *const identity[HAL_IDENTITY_COUNT] = {
    "VINgoesHere234567", "SerialNumberGoesHere", "Vehicle", "Firmware", "ManufacturerGoesHere",
    "EVSEID", "SECCIDgoesHere", "A1234567B8901234", "Firmware", "Manufacturer", "MyAwesomeChargingStation",
    "D24XXXUDBMPUR2x4-000000000000001"
};

const char *hal_identity_string(hal_identity_t which) {
    return ((unsigned)which < (unsigned)HAL_IDENTITY_COUNT) ? identity[which] : 0;
}

/* the certification times: Not Available (all FF). A product writes its own: seconds since 1 January 1970, least significant byte first. */
void hal_certification_time(hal_cert_time_t which, uint8_t seconds[HAL_CERT_TIME_BYTES]) {
    uint8_t i;
    (void)which;
    for (i = 0; i < HAL_CERT_TIME_BYTES; i++) seconds[i] = 0xFF;
}
