/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
#include <stdio.h>
#include <string.h>
#include "dump_common.h"
#ifndef DUMP_NO_INIT
#include "lincp.h"
#include "hal_host.h"
#endif

void dump_globals(dump_emit_fn emit);
void dump_lin_cp(dump_emit_fn emit);
void dump_ids_handler(dump_emit_fn emit);
void dump_j3072_handler(dump_emit_fn emit);
void dump_info_code_handler(dump_emit_fn emit);
void dump_pilot(dump_emit_fn emit);
void dump_protocol_version_handler(dump_emit_fn emit);
void dump_lin_cfg(dump_emit_fn emit);

static void emit(const char *name, const void *p, unsigned n) {
  const unsigned char *b = (const unsigned char *)p;
  unsigned i;
  printf("%s ", name);
  for (i = 0; i < n; i++) printf("%02x", b[i]);
  printf("\n");
}

#ifndef DUMP_NO_INIT
/* arguments NAME=text replace one of the identity strings the host port reports (NAME=@null: none), to see what the layer makes of it */
static const struct { const char *name; hal_identity_t which; } identity_names[] = {
  {"EV_VIN", HAL_ID_EV_VIN}, {"EV_SERIAL", HAL_ID_EV_SERIAL}, {"EV_VEHICLE_NAME", HAL_ID_EV_VEHICLE_NAME}, {"EV_FIRMWARE", HAL_ID_EV_FIRMWARE},
  {"EV_MANUFACTURER", HAL_ID_EV_MANUFACTURER}, {"SE_EVSE_ID", HAL_ID_SE_EVSE_ID}, {"SE_SECC_ID", HAL_ID_SE_SECC_ID}, {"SE_SERIAL", HAL_ID_SE_SERIAL},
  {"SE_FIRMWARE", HAL_ID_SE_FIRMWARE}, {"SE_MANUFACTURER", HAL_ID_SE_MANUFACTURER}, {"SE_PUBLIC_NAME", HAL_ID_SE_PUBLIC_NAME},
  {"CERT_EV_INVERTER_SMN", HAL_CERT_EV_INVERTER_SMN}, 
};
static const struct { const char *name; hal_cert_time_t which; } time_names[] = {   /* NAME=14 hexadecimal digits: the seven bytes in the order the seam gives them */
  {"TIME_EV_CERTIFICATION", HAL_TIME_EV_CERTIFICATION}, {"TIME_EV_UPDATE", HAL_TIME_EV_UPDATE}, {"TIME_SE_UPDATE", HAL_TIME_SE_UPDATE},
};
static int set_time(const char *name, const char *hex) {
  unsigned i, k, byte;
  for (i = 0; i < sizeof time_names / sizeof time_names[0]; i++) {
    if (strcmp(time_names[i].name, name) != 0) continue;
    for (k = 0; k < HAL_CERT_TIME_BYTES; k++) {
      if (sscanf(hex + 2 * k, "%2x", &byte) != 1) return 0;
      hal_host.cert_time[time_names[i].which][k] = (uint8_t)byte;
    }
    return 1;
  }
  return 0;
}
#endif

int main(int argc, char **argv) {
#ifndef DUMP_NO_INIT
  int a;
  hal_host_reset();
  for (a = 1; a < argc; a++) {
    char *eq = strchr(argv[a], '=');
    unsigned i;
    if (!eq) return 2;
    *eq = 0;
    for (i = 0; i < sizeof identity_names / sizeof identity_names[0]; i++) {
      if (strcmp(identity_names[i].name, argv[a]) == 0) {
        hal_host.identity[identity_names[i].which] = strcmp(eq + 1, "@null") == 0 ? NULL : eq + 1;
        break;
      }
    }
    if (i == sizeof identity_names / sizeof identity_names[0] && !set_time(argv[a], eq + 1)) return 2;
  }
  lincp_data_init(); /* what the start-up does first, over RAM that reset has cleared (a host process starts with zeroed data) */
#endif
  dump_globals(emit);
  dump_lin_cp(emit);
  dump_ids_handler(emit);
  dump_j3072_handler(emit);
  dump_info_code_handler(emit);
  dump_pilot(emit);
  dump_protocol_version_handler(emit);
  dump_lin_cfg(emit);
  return 0;
}
