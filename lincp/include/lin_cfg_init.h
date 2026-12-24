/* SPDX-License-Identifier: BSD-3-Clause */
/* The one function the generated configuration (lin_cfg.c) provides for start-up: it copies the initial signal values, which the
   configuration keeps in ROM, into the frame data buffer. The S12G96 start-up clears RAM and has no copy-down, so a configuration
   with an initialised buffer is converted by tools/lin_cfg_split_init.py until lingen emits this function itself. */
#ifndef LIN_CFG_INIT_H
#define LIN_CFG_INIT_H

#include "config.h"   /* the role: a product build defines it there, not on the command line */

void lin_cfg_init_data(void);

#ifdef EV_CONFIG
/* 0: this responder answers no header any more and still receives the commander's frames and the go-to-sleep command; 1: it answers as configured (the state after
   lin_cfg_init_data()). Call it with the LIN interrupt held off and no response of this node on its way */
void lin_cfg_answer_LI0(unsigned char on);
#endif

#endif
