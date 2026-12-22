/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/utils.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef _UTILS_H
#define _UTILS_H

#include "lincp_platform.h"

int16_t read_int16_le(uint8_t *buf, int *offset, int size);
void write_int16_le(int16_t value, uint8_t *buf, int *offset, int size);
int16_t read_int16_be(int8_t *buf, int *offset, int size);
void write_int16_be(int16_t value, int8_t *buf, int *offset, int size);
int32_t read_int32_be(uint8_t *buf, int *offset, int size);
void write_int32_be(uint32_t value, uint8_t *buf, int *offset, int size);

bool mem_compare(void * _FAR_ obj1_p, void * _FAR_ obj2_p, uint16_t size);
void mem_init(void * _FAR_ obj_p, uint16_t size, uint8_t value);
void mem_copy(const void * _FAR_ source_p, void * _FAR_ dest_p, uint16_t size);
/* A text field of `size` bytes: the text cut to size-1 characters (NULL = none), then `pad` up to the last byte, which is the terminating NUL. */
void mem_fill_string(uint8_t * _FAR_ field, uint8_t size, const char * _FAR_ text, uint8_t pad);

#endif