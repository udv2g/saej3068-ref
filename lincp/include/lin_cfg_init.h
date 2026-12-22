/* SPDX-License-Identifier: BSD-3-Clause */
/* The one function the generated configuration (lin_cfg.c) provides for start-up: it copies the initial signal values, which the
   configuration keeps in ROM, into the frame data buffer. The S12G96 start-up clears RAM and has no copy-down, so a configuration
   with an initialised buffer is converted by tools/lin_cfg_split_init.py until lingen emits this function itself. */
#ifndef LIN_CFG_INIT_H
#define LIN_CFG_INIT_H

void lin_cfg_init_data(void);

#endif
