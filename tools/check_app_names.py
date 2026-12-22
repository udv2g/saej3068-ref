#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Accessor-level name check: does the generated lin_app_names.h of each role define every accessor the
hand-written application sources use?

Complements a check that resolves the names in the sources against the LDF directly (such a check leaves the names that
firmware macros build as 'unresolved'). This script
  * expands the four name-building macros of the application (XMIT_INFO, RCV_INFO, XMIT_PVER, RCV_PVER) per role,
    from the macro definitions in the sources, for the role's own build (EV: XMIT = Ev, RCV = Se; SE: the reverse), and
  * checks every use of LR / LW / LFT / LFC against the *generated header* (the accessor macro must exist for LI0 and
    LI1), not against the LDF.

Not an oracle for wire facts: it says nothing about frame IDs. Those come from the typed standard tables
(oracle/j3068_frames.py).

    python3 -I tools/check_app_names.py --src Project/Sources --header lin/out/se/lin_app_names.h --role SE
"""
import argparse
import re
import sys

MACRO_PREFIX = {
    "EV": {"XMIT_INFO": "EvInfo", "RCV_INFO": "SeInfo", "XMIT_PVER": "Ev", "RCV_PVER": "Se"},
    "SE": {"XMIT_INFO": "SeInfo", "RCV_INFO": "EvInfo", "XMIT_PVER": "Se", "RCV_PVER": "Ev"},
}
NAME = r"[A-Za-z_]\w*"
MACRO = r"(?:XMIT_INFO|RCV_INFO|XMIT_PVER|RCV_PVER)"
RE_SIG = re.compile(r"\b(LR|LW)\(\s*[^,()]+,\s*(l_\w+)\s*,\s*(%s\(\s*\w+\s*\)|%s)" % (MACRO, NAME))
RE_FRM = re.compile(r"\b(LFT|LFC)\(\s*[^,()]+,\s*(%s\(\s*\w+\s*\)|%s)" % (MACRO, NAME))
RE_MAC = re.compile(r"(%s)\(\s*(\w+)\s*\)" % MACRO)


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    # a macro *definition* (such as LR in lin-cp.h) is not a use
    return re.sub(r"^[ \t]*#[ \t]*define[^\n]*(?:\\\n[^\n]*)*", " ", text, flags=re.M)


def expand(name, role):
    m = RE_MAC.fullmatch(name.strip())
    if not m:
        return name
    return MACRO_PREFIX[role][m.group(1)] + m.group(2)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", required=True, action="append")
    ap.add_argument("--header", required=True, help="generated lin_app_names.h of the role")
    ap.add_argument("--role", required=True, choices=("EV", "SE"))
    a = ap.parse_args()
    import os
    header = open(a.header, encoding="utf-8").read()
    uses = {}  # (kind, type, name) -> first "file:line"
    for d in a.src:
        for root, _dirs, files in os.walk(d):
            for fn in sorted(files):
                if not fn.endswith((".c", ".h")):
                    continue
                path = os.path.join(root, fn)
                text = strip_comments(open(path, encoding="utf-8", errors="replace").read())
                for rx, kind in ((RE_SIG, "sig"), (RE_FRM, "frm")):
                    for m in rx.finditer(text):
                        line = text.count("\n", 0, m.start()) + 1
                        if kind == "sig":
                            op = "rd" if m.group(1) == "LR" else "wr"
                            key = (op, m.group(2), expand(m.group(3), a.role))
                        else:
                            op = "tst" if m.group(1) == "LFT" else "clr"
                            key = (op, None, expand(m.group(2), a.role))
                        uses.setdefault(key, "%s:%d" % (path, line))
    missing = []
    for (op, typ, name), where in sorted(uses.items(), key=lambda kv: (kv[0][2], kv[0][0])):
        for li in ("LI0", "LI1"):
            if typ is None:
                token = "l_flg_%s_%s_%s_flag(" % (op, li, name)
            else:
                token = "%s_%s_%s_%s(" % (typ, op, li, name)
            if ("#define " + token) not in header:
                missing.append((token, where))
    print("role %s: %d distinct (operation, name) uses checked against %s, %d accessor(s) missing"
          % (a.role, len(uses), a.header, len(missing)))
    for token, where in missing:
        print("missing %s   (first use %s)" % (token, where))
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
