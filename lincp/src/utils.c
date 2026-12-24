/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/utils.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lincp_platform.h"
#include "utils.h"

/* read_int16_le:
 * Reads a 16 bit integer from the given circular buffer of length size
 * at the specified offset.
 *
 * Note: The offset is updated by 2 to reflect the size
 *       of the read integer in bytes
 * Returns: The just read 16-bit short integer
 */

int16_t read_int16_le(uint8_t *buf, int *offset, int size) {
  int16_t value;
  int i = *offset;

  value = (buf[(i + 1) % size] & 0x00FF);
  value = (value << 8) | (buf[i] & 0x00FF);

  *offset = (i + 2) % size;
  return value;
}

/* write_int16_le:
 * Write a signed or unsigned short value at the given offset in buf
 * The bytes are written in a LITTLE ENDIAN fashion
 */

void write_int16_le(int16_t value, uint8_t *buf, int *offset, int size) {
  int i = *offset;

  buf[i % size]       = value & 0xFF;
  buf[(i + 1) % size] = ((value >> 8) & 0xFF);
  *offset             = (i + 2) % size;
}

/* read_int16_be:
 * Reads a 16 bit integer from the given circular buffer of length size
 * at the specified offset. 
 *
 * Note: The offset is updated by 2 to reflect the size 
 *       of the read integer in bytes
 * Returns: The just read 16-bit short integer
 */
int16_t read_int16_be(int8_t *buf, int *offset, int size)
{
    int16_t value;
    int i = *offset;
    
    value = (buf[i % size] & 0x00FF);
    value = (value << 8) | (buf[(i + 1) % size] & 0x00FF);
    *offset = (i + 2) % size;
    return value;
}

/* write_int16_be:
 * Write a signed or unsigned short value at the given offset in buf
 * The bytes are written in a BIG ENDIAN fashion
 */

void write_int16_be(int16_t value, int8_t *buf, int *offset, int size)
{
    int i = *offset;
    
    buf[i % size] = ((value >> 8) & 0xFF);
    buf[(i + 1) % size] = value & 0xFF;
    *offset = (i + 2) % size;
}

/* read_int32_be:
 * Reads a 32 bit integer from the given circular buffer of length size
 * at the specified offset. 
 * Assumes BIG ENDIAN encoding
 *
 * Note: The offset is updated by 4 to reflect the size 
 *       of the read integer in bytes
 * Returns: The just read integer
 */
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C12056
#endif
int32_t read_int32_be(uint8_t *buf, int *offset, int size)
{
    int32_t value;
    int i = *offset;
    
    value = (buf[i % size] & 0x000000FF);
    value = (value << 8) | (buf[(i + 1) % size] & 0x000000FF);
    value = (value << 8) | (buf[(i + 2) % size] & 0x000000FF);
    value = (value << 8) | (buf[(i + 3) % size] & 0x000000FF);
    
    *offset = (i + 4) % size;
    
    return value;
}

/* write_int32_be:
 * Write a signed or unsigned short value at the given offset in buf
 * The bytes are written in a BIG ENDIAN fashion
 */

void write_int32_be(uint32_t value, uint8_t *buf, int *offset, int size)
{
    int i = *offset;
    
    buf[i % size]       = ((value >> 24) & 0xFF); 
    buf[(i + 1) % size] = ((value >> 16) & 0xFF);
    buf[(i + 2) % size] = ((value >>  8) & 0xFF);
    buf[(i + 3) % size] = value & 0xFF;
    
    *offset = (i + 4) % size;
}

bool mem_compare(void * _FAR_ obj1_p, void * _FAR_ obj2_p, uint16_t size) {
  uint16_t i;
  uint8_t * _FAR_ obj1_u8_p = obj1_p, * _FAR_ obj2_u8_p = obj2_p;

  for (i = 0; i < size; i++) {
    if (obj1_u8_p[i] != obj2_u8_p[i]) {
      return FALSE;
    }
  }

  return TRUE;
}

void mem_init(void * _FAR_ obj_p, uint16_t size, uint8_t value) {
  uint8_t * _FAR_ p = obj_p;

  /* a restart of the control sequence clears about 700 (SE) or 850 (EV) bytes of page buffers in one tick: eight at a time (docs/TIMING.md) */
  for (; size >= 8U; size = (uint16_t)(size - 8U)) {
    p[0] = value; p[1] = value; p[2] = value; p[3] = value;
    p[4] = value; p[5] = value; p[6] = value; p[7] = value;
    p += 8;
  }
  for (; size != 0U; size--) *p++ = value;
}

void mem_copy(const void * _FAR_ source_p, void * _FAR_ dest_p, uint16_t size) {
  uint16_t i;
  const uint8_t * _FAR_ source_u8_p = source_p;
  uint8_t * _FAR_ dest_u8_p = dest_p;

  for (i = 0; i < size; i++) {
    dest_u8_p[i] = source_u8_p[i];
  }
}

void mem_fill_string(uint8_t * _FAR_ field, uint8_t size, const char * _FAR_ text, uint8_t pad) {
  uint8_t i = 0;

  if (size == 0) {
    return;
  }
  if (text != NULL) {
    while ((uint8_t)(i + 1) < size && text[i] != '\0') {
      field[i] = (uint8_t)text[i];
      i++;
    }
  }
  while ((uint8_t)(i + 1) < size) {
    field[i++] = pad;
  }
  field[size - 1] = 0;
}
