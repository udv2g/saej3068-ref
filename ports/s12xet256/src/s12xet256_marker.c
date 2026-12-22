/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The word the board's resident loader reads before it starts the application: 0xABCD at 0xE7DE, the last word of the application area (data/loader.json).
   Its own segment (APP_MARKER_SEG in the linker file) and an ENTRIES line keep it there and keep the linker from dropping it, since nothing reads it. */
#include "s12xet256_device.h"

#ifdef __HIWARE__
#pragma CONST_SEG APP_MARKER
#endif
const unsigned short s12xet256_app_marker = S12XET256_MARKER_VALUE;
#ifdef __HIWARE__
#pragma CONST_SEG DEFAULT
#endif
