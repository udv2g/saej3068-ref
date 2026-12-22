/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/string_utils.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
/*************************************************************************************************
 * File:          string_utils.h
 * Originator:    the reference implementation's authors (see its LICENSE)
 * Date Created:  December 7, 2018
 * Description:   Since using the standard string library would consume a lot of space and only
 *                a few functions may be used, this file can be used to add only the necessary
 *                functions needed and also customize certain ones to the needs of this firmware
 *************************************************************************************************/

#ifndef _STRING_UTILS_H
#define _STRING_UTILS_H

#include "lincp_platform.h"

#define UINT8_MAX  255
#define UINT16_MAX 65535
#define INT32_MAX  2147483647

uint8_t StringEqualsSafe(const char *, const char *, uint8_t);
uint8_t hex_to_dex(uint8_t);
uint8_t HexToDex(uint8_t);
uint8_t HexStringToInt(const char *, uint8_t, uint32_t *const);
int32_t _atoi(char *);
char *itoa(int32_t);
char *uintToHexStr(uint32_t);
void AccumulateCRC(char, uint16_t *);
//uint8_t StringAppend(const char *, const char *, char *, uint16_t);
uint16_t SafeNPrintf(char *, uint16_t, const char *, char *, int32_t);

#endif
