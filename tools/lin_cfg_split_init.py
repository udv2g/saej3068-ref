#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Make the generated lin_cfg.c fit a start-up with no copy-down: the initialised frame data buffer becomes a zero-initialised buffer
plus a constant image in ROM and a function, lin_cfg_init_data(), that copies one over the other. For a responder it also puts the list of the
node's identifiers in RAM and adds lin_cfg_answer_LIx(on): off, the frames this node publishes are taken out of the list, so the core finds
no frame for their headers and answers none, while the commander's frames and the go-to-sleep command are received as before (LIN sleep of an
EV whose station does not stop: lincp/src/lin_sleep.c).

    python3 -I tools/lin_cfg_split_init.py <dir with lin_cfg.c>

Run on lingen's output, before the compiler sees it. Does nothing when the file already defines lin_cfg_init_data() (the day lingen
emits it). Fails when the buffer's definition is not in the form lingen writes today, so a change in the generator is noticed.
Interim: once lingen (open LIN stack, src/lingen) can emit an init image and function itself, this tool is no longer needed.
"""
import os
import re
import sys

IDS = re.compile(r"^static const l_u8 s_lin_ids_(LI\d)\[(\d+)\] =\n(\{.*?\});", re.S | re.M)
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
    return answer_switch(text[:m.start()] + new + text[m.end():]), True


def answer_switch(text):
    """lin_cfg_answer_LIx() for each interface that is a responder."""
    calls = ""
    for m in list(IDS.finditer(text)):
        name, n = m.group(1), m.group(2)
        proto = re.search(r"/\* %s \*/\s*\{([^}]*)\}" % name, text[text.index("g_lin_protocol_user_cfg_array"):])
        if not proto:
            raise SystemExit("lin_cfg_split_init: no protocol configuration for %s" % name)
        fields = [f.strip() for f in proto.group(1).split(",")]
        if fields[3] != "LIN_SLAVE":
            continue
        start = fields[5]                       # the interface's first entry in the frame table
        text = text.replace(m.group(0), "static const l_u8 s_lin_ids_rom_%s[%s] =\n%s;\nstatic l_u8 s_lin_ids_%s[%s];" % (name, n, m.group(3), name, n))
        text = text.rstrip("\n") + ("\n\n/* off: this node answers no header (tools/lin_cfg_split_init.py) */\nvoid lin_cfg_answer_%s(l_u8 on)\n{\n    l_u8 i;\n\n"
                "    s_lin_ids_%s[0] = s_lin_ids_rom_%s[0];\n    for (i = 1U; i < %sU; i++)\n    {\n"
                "        s_lin_ids_%s[i] = ((on != 0U) || (s_lin_frames[(%s + i) - 1U].frm_response != LIN_RES_PUB)) ? s_lin_ids_rom_%s[i] : (l_u8)0xFFU;\n    }\n}\n"
                % (name, name, name, n, name, start, name))
        calls += "    lin_cfg_answer_%s(1U);\n" % name
        text = text.replace("void lin_cfg_init_data(void)\n", "void lin_cfg_answer_%s(l_u8 on);\n\nvoid lin_cfg_init_data(void)\n" % name, 1)
    return text.replace("s_lin_frame_data_init[i];\n    }\n}", "s_lin_frame_data_init[i];\n    }\n" + calls + "}", 1)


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
