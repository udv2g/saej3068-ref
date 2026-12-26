/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Driver of tests/test_j1939_codec.py: one call of j1939/j1939_codec.c per line of standard input, "function argument ...", numbers in hexadecimal, a frame
   as its bytes without spaces ("-" for none). Prints the result, one line each. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "j1939_codec.h"

static unsigned long number(void) {
  const char *t = strtok(NULL, " \n");
  if (!t) { printf("a number is missing\n"); exit(1); }
  return strtoul(t, NULL, 16);
}

/* the frame in a block of exactly its size, so that the sanitizer sees a byte read past it */
static uint8_t *frame(uint8_t *len) {
  const char *t = strtok(NULL, " \n");
  uint8_t *data;
  unsigned v;
  *len = 0;
  if (!t) { printf("a frame is missing\n"); exit(1); }
  data = malloc(strlen(t) / 2U + 1U);
  for (; sscanf(t, "%2x", &v) == 1; t += 2) data[(*len)++] = (uint8_t)v;
  return realloc(data, *len ? *len : 1U);
}

static void print_bytes(const uint8_t *b, unsigned n) {
  while (n--) printf("%02X", *b++);
  printf("\n");
}

int main(void) {
  char line[128];
  while (fgets(line, sizeof line, stdin)) {
    const char *f = strtok(line, " \n");
    unsigned long a, b, c;
    uint8_t len, *data;
    if (!f) continue;
    if (strcmp(f, "id_build") == 0) {
      a = number(); b = number(); c = number();
      printf("%lX\n", (unsigned long)j1939_id_build((uint8_t)a, (uint32_t)b, (uint8_t)c, (uint8_t)number()));
    } else if (strcmp(f, "id_parse") == 0) {
      j1939_id_t id;
      j1939_id_parse((uint32_t)number(), &id);
      printf("%X %lX %X %X\n", id.priority, (unsigned long)id.pgn, id.dest, id.source);
    } else if (strcmp(f, "name") == 0) {
      uint8_t name[8];
      a = number(); b = number();
      j1939_name_build(name, (uint16_t)a, (uint32_t)b, (uint8_t)number());
      print_bytes(name, 8);
    } else if (strcmp(f, "compare") == 0) {
      uint8_t *x = frame(&len), *y = frame(&len);
      printf("%d\n", j1939_name_compare(x, y));
      free(x);
      free(y);
    } else if (strncmp(f, "get", 3) == 0) {
      data = frame(&len);
      a = number();
      if (strcmp(f, "get8") == 0) printf("%X\n", j1939_get8(data, len, (uint8_t)a));
      else if (strcmp(f, "get16") == 0) printf("%X\n", j1939_get16(data, len, (uint8_t)a));
      else if (strcmp(f, "get24") == 0) printf("%lX\n", (unsigned long)j1939_get24(data, len, (uint8_t)a));
      else printf("%lX\n", (unsigned long)j1939_get32(data, len, (uint8_t)a));
      free(data);
    } else if (strncmp(f, "put", 3) == 0) {
      uint8_t d[8] = { 0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xEE };
      a = number();
      if (strcmp(f, "put16") == 0) j1939_put16(d, (uint8_t)a, (uint16_t)number());
      else j1939_put24(d, (uint8_t)a, (uint32_t)number());
      print_bytes(d, 8);
    } else {
      a = number();
      if (strcmp(f, "lin8") == 0) printf("%X\n", j1939_to_lin8((uint8_t)a));
      else if (strcmp(f, "lin16") == 0) printf("%X\n", j1939_to_lin16((uint16_t)a));
      else if (strcmp(f, "lin24") == 0) printf("%lX\n", (unsigned long)j1939_to_lin24((uint32_t)a));
      else if (strcmp(f, "lin32") == 0) printf("%lX\n", (unsigned long)j1939_to_lin32((uint32_t)a));
      else if (strcmp(f, "current") == 0) printf("%X\n", j1939_current_to_lin((uint16_t)a));
      else if (strcmp(f, "limit") == 0) printf("%X\n", j1939_limit_from_amps((uint8_t)a));
      else if (strcmp(f, "voltage") == 0) printf("%X\n", j1939_voltage_from_lin((uint16_t)a));
      else if (strcmp(f, "frequency") == 0) printf("%X\n", j1939_frequency_from_lin((uint8_t)a));
      else { printf("unknown: %s\n", f); return 1; }
    }
  }
  return 0;
}
