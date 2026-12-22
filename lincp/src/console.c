/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * console.c - formatters and line assembly of the debug console, from the reference's sci.c (commit 83b9ff0). Same output format.
 * What is gone: the SCI register setup, the circular buffer and the transmit-interrupt enabling (the port's, behind
 * hal_console_putc), the dead CRC variants. What changed: the receive line buffer is bounded (the reference wrote one byte past
 * its 255-byte buffer when a line had no terminator).
 */
#include "console.h"
#include "globals.h"
#include "string_utils.h"
#include "hal.h"

#define PREV(i, size) (uint8_t)((index - i + size) % size)

uint8_t ConvertCharAscii(uint8_t value) {
  if (value < 10) return (uint8_t)(value + 48);
  return (uint8_t)(value + 55);
}

uint8_t get_hex8_from_2char(uint8_t char1, uint8_t char2) {
  return (uint8_t)((hex_to_dex(char1) << 4) | hex_to_dex(char2));
}

uint16_t get_hex16_from_4char(uint8_t *buf, uint8_t index, uint8_t size) {
  int i;
  uint16_t val = 0;
  for (i = 4; i > 0; --i) val = (uint16_t)((val << 4) | hex_to_dex(buf[PREV(i, size)]));
  return val;
}

void console_print_char(char c) {
  (void)hal_console_putc(c);
}

void console_print_string(const char *s, uint16_t size) {
  uint16_t i;
  if (size == 0) {
    for (i = 0; s[i] != '\0'; i++) console_print_char(s[i]);
  } else {
    for (i = 0; i < size; i++) console_print_char(s[i]);
  }
}

void console_print_hex(uint16_t hex_value) {
  uint8_t hex_0 = ConvertCharAscii(hex_value & 0x000F);
  uint8_t hex_1 = ConvertCharAscii((hex_value >> 4) & 0x000F);
  if (hex_value <= 255) {
    console_print_char((char)hex_1);
    console_print_char((char)hex_0);
  } else {
    console_print_char((char)ConvertCharAscii((uint8_t)(hex_value >> 12)));
    console_print_char((char)ConvertCharAscii((hex_value >> 8) & 0x000F));
    console_print_char((char)hex_1);
    console_print_char((char)hex_0);
  }
}

void console_print_hex_fixed(uint16_t hex_value) {
  console_print_char((char)ConvertCharAscii((uint8_t)(hex_value >> 12)));
  console_print_char((char)ConvertCharAscii((hex_value >> 8) & 0x000F));
  console_print_char((char)ConvertCharAscii((hex_value >> 4) & 0x000F));
  console_print_char((char)ConvertCharAscii(hex_value & 0x000F));
}

void console_print_long_hex(uint32_t hex32_value) {
  int i;
  for (i = 0; i < 8; ++i) {
    uint8_t shift = (uint8_t)(4 * (8 - i - 1));
    console_print_char((char)ConvertCharAscii((uint8_t)((hex32_value >> shift) & 0x0F)));
  }
}

void console_print_dec(uint16_t dec_value) {
  uint8_t ones = (uint8_t)(dec_value % 10);
  uint8_t tens = (uint8_t)((dec_value / 10) % 10);
  uint8_t hundreds = (uint8_t)((dec_value / 100) % 10);
  uint8_t thousands = (uint8_t)(dec_value / 1000); /* values above 9999 print a hex-style digit here, as in the reference */
  if (dec_value > 999) console_print_char((char)ConvertCharAscii(thousands));
  if (dec_value > 99) console_print_char((char)ConvertCharAscii(hundreds));
  if (dec_value > 9) console_print_char((char)ConvertCharAscii(tens));
  console_print_char((char)ConvertCharAscii(ones));
}

/* A line ends with CR LF. Characters beyond the buffer are dropped until the line ends. */
void lincp_console_rx(uint8_t rcv) {
  static uint8_t prev;
  if (console_rx_pointer < (uint8_t)(sizeof console_rx_buffer - 1)) {
    console_rx_buffer[console_rx_pointer++] = (int8_t)rcv;
  }
  if (prev == '\r' && rcv == '\n') {
    console_rx_buffer[console_rx_pointer] = '\0';
    console_rx_pointer = 0;
    console_rx_flag = TRUE;
  }
  prev = rcv;
}
