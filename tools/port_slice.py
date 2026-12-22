#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""One-time mechanical step of the port to lincp/: copy the hand-written sources of the reference implementation (udv2g/saej3068-ref,
commit 83b9ff0, directory Project/Sources) into lincp/ and apply the include/pragma rewrites below. Everything after this step was edited
by hand; this script is not part of the build and is not re-run over edited files (it refuses to overwrite).

    python3 -I tools/port_slice.py SOURCES lincp      (SOURCES: Project/Sources of a checkout of commit 83b9ff0)

Rewrites (nothing else is changed):
  R1  #include <hidef.h>               removed (a compiler-installed header)
  R2  #include "derivative.h"/"types.h" -> "lincp_platform.h"
  R3  #include "hardware.h"            -> "lincp_defs.h" (the portable constants of hardware.h)
  R4  #include "sci.h"                 -> "console.h"
  R5  #include "timers.h"              removed
  R6  every #pragma line              wrapped in #ifdef __HIWARE__ (the HC12 compiler's own directives; other compilers never see them)
"""
import os
import re
import sys

SOURCES = ["lin-cp.c", "ids_handler.c", "j3072_handler.c", "info_code_handler.c", "protocol_version_handler.c", "utils.c",
           "string_utils.c", "lock.c", "evse_smarts.c", "pilot.c", "serialCmds.c", "globals.c"]
HEADERS = ["lin-cp.h", "ids_handler.h", "j3072_handler.h", "info_code_handler.h", "protocol_version_handler.h", "info_codes.h",
           "InfoCodeStrings.h", "utils.h", "string_utils.h", "lock.h", "evse_smarts.h", "pilot.h", "serialCmds.h", "globals.h",
           "config.h", "adc_constants.h", "scheduler.h"]
SNAPSHOT = "83b9ff0"


def rewrite(text, name):
    out = []
    for line in text.split("\n"):
        s = line.strip()
        if re.match(r"#\s*include\s*<hidef\.h>", s):
            continue
        if re.match(r'#\s*include\s*"timers\.h"', s):
            continue
        line = re.sub(r'#(\s*)include(\s*)"(derivative|types)\.h"', r'#\1include\2"lincp_platform.h"', line)
        line = re.sub(r'#(\s*)include(\s*)"hardware\.h"', r'#\1include\2"lincp_defs.h"', line)
        line = re.sub(r'#(\s*)include(\s*)"sci\.h"', r'#\1include\2"console.h"', line)
        if re.match(r"#\s*pragma\b", s):
            out.append("#ifdef __HIWARE__")
            out.append(line)
            out.append("#endif")
            continue
        out.append(line)
    text = "\n".join(out)
    return ("/* SPDX-License-Identifier: BSD-3-Clause */\n/* Ported from the reference implementation (udv2g/saej3068-ref, commit %s): Project/Sources/%s, mechanically (rewrites R1-R6 of "
            "tools/port_slice.py), then edited by hand. */\n%s" % (SNAPSHOT, name, text))


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    src, dst = argv[1], argv[2]
    for names, sub in ((SOURCES, "src"), (HEADERS, "include")):
        for n in names:
            target = os.path.join(dst, sub, n)
            if os.path.exists(target):
                sys.stderr.write("refusing to overwrite %s\n" % target)
                return 1
    for names, sub in ((SOURCES, "src"), (HEADERS, "include")):
        os.makedirs(os.path.join(dst, sub), exist_ok=True)
        for n in names:
            with open(os.path.join(src, n), encoding="utf-8", errors="replace", newline="") as fh:
                text = fh.read()
            with open(os.path.join(dst, sub, n), "w", encoding="utf-8", newline="") as fh:
                fh.write(rewrite(text.replace("\r\n", "\n"), n))
    print("copied %d sources and %d headers" % (len(SOURCES), len(HEADERS)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
