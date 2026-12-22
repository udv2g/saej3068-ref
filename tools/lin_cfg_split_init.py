#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Make the generated lin_cfg.c fit a start-up with no copy-down: the initialised frame data buffer becomes a zero-initialised buffer
plus a constant image in ROM and a function, lin_cfg_init_data(), that copies one over the other.

    python3 -I tools/lin_cfg_split_init.py <dir with lin_cfg.c>

Run on lingen's output, before the compiler sees it. Does nothing when the file already defines lin_cfg_init_data() (the day lingen
emits it). Fails when the buffer's definition is not in the form lingen writes today, so a change in the generator is noticed.
Interim: once lingen (open LIN stack, src/lingen) can emit an init image and function itself, this tool is no longer needed.
"""
import os
import re
import sys

PATTERN = re.compile(r"^volatile l_u8 g_lin_frame_data_buffer\[LIN_FRAME_BUF_SIZE\] =\s*\n?\{(.*?)\n\};", re.S | re.M)


def split(text):
    if re.search(r"\blin_cfg_init_data\s*\(", text):
        return text, False
    m = PATTERN.search(text)
    if not m:
        raise SystemExit("lin_cfg_split_init: the frame data buffer definition is not in the form this tool expects")
    new = ("volatile l_u8 g_lin_frame_data_buffer[LIN_FRAME_BUF_SIZE];\n\n"
           "/* The initial signal values packed into each frame's bytes. They stay in ROM: the start-up has no copy-down, so\n"
           "   lin_cfg_init_data() copies them over the cleared buffer (called first by lincp_init()). */\n"
           "static const l_u8 s_lin_frame_data_init[LIN_FRAME_BUF_SIZE] =\n{" + m.group(1) + "\n};\n\n"
           "void lin_cfg_init_data(void)\n{\n    l_u16 i;\n\n"
           "    for (i = 0U; i < (l_u16)LIN_FRAME_BUF_SIZE; i++)\n    {\n        g_lin_frame_data_buffer[i] = s_lin_frame_data_init[i];\n    }\n}")
    return text[:m.start()] + new + text[m.end():], True


def main(argv):
    if len(argv) != 2:
        sys.stderr.write(__doc__)
        return 2
    path = os.path.join(argv[1], "lin_cfg.c")
    text = open(path, encoding="utf-8").read()
    out, changed = split(text)
    if changed:
        with open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
