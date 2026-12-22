/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The XET256 port's main: hardware first (every output safe, interrupts masked), then the layer, then interrupts on, then the loop. */
#include "lincp.h"
#include "s12xet256_port.h"

void main(void) {
    uint8_t cause = s12xet256_reset_cause();   /* first: nothing else has touched the reset flags since the loader */
    s12xet256_hw_init();
    lincp_init();
    lincp_reset_cause(cause);
    s12xet256_irq_enable();
    for (;;) {
        s12xet256_cop_feed();
        s12xet256_main_service();
        lincp_main_step();
    }
}
