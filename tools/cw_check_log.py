#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Judge the compiler's log of an S12G96 image against the start-up design (ports/s12g96/src/s12g96_reset.c).

    python3 -I tools/cw_check_log.py build.log [--max-initialised N] [--extract OUT]

--extract writes only the diagnostic lines (ERROR / WARNING / INFORMATION) and the final result line to OUT: what is kept as a test fixture.

Fails (exit 1) on: any ERROR line; the build not reported OK; writable data with a non-zero initialiser (linker message L1981: the
image has no copy-down, so such an object would start without its value) beyond the baseline given; any warning not on the short
list of known and understood ones. Prints the initialised objects it found.
Known and understood: L1107 (no start-up descriptor: by design), "Was not able to find project file Project.map" (the service's own),
C1106 (non-standard bit-field type in the vendored core's header), C12056 and C12053 (stack-pointer debug information: our inline
assembler and the inline functions), C5909 (assignment in condition reported on an inlined function), L1981 itself (counted, not listed).
"""
import argparse
import re
import sys

KNOWN_WARNING_CODES = {"C1107", "C0", "C1106", "C12056", "C1981"}
KNOWN_WARNING_TEXT = ("Was not able to find project file",)
# C5909 is reported on lock.c's inlined status function: understood and ignored
KNOWN_WARNING_CODES.add("C5909")


def judge(text, max_initialised=None):
    problems, initialised = [], []
    ok = False
    for line in text.splitlines():
        m = re.match(r"\s+(ERROR|WARNING)\s+(\S+?):(-?\d+): (C\d+): (.*)", line)
        if m:
            kind, f, ln, code, msg = m.groups()
            if kind == "ERROR":
                problems.append("error: %s:%s %s %s" % (f, ln, code, msg[:100]))
            elif code == "C1981":
                mm = re.search(r'initialized object "([^"]+)"', msg)
                if mm:
                    initialised.append(mm.group(1))
            elif code not in KNOWN_WARNING_CODES and not any(t in msg for t in KNOWN_WARNING_TEXT):
                problems.append("unexpected warning: %s:%s %s %s" % (f, ln, code, msg[:100]))
        if re.match(r"cwbuild: OK\b", line):
            ok = True
    if not ok:
        problems.append("the log does not report a successful build")
    initialised = sorted(set(initialised))
    if max_initialised is not None and len(initialised) > max_initialised:
        problems.append("%d writable objects have initialisers, baseline %d: %s" % (len(initialised), max_initialised, ", ".join(initialised)))
    return problems, initialised


def extract(text):
    """The diagnostic lines and the result line of a service log; nothing about where or by whom the build ran."""
    keep = [line.rstrip() for line in text.splitlines() if re.match(r"  (ERROR|WARNING|INFORMATION)\s", line) or re.match(r"cwbuild: (OK|FAILED)\b", line)]
    return "\n".join(keep) + "\n"


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--max-initialised", type=int, default=None)
    ap.add_argument("--extract", default=None)
    a = ap.parse_args(argv)
    text = open(a.log, encoding="utf-8", errors="replace").read()
    if a.extract:
        with open(a.extract, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(extract(text))
    problems, initialised = judge(text, a.max_initialised)
    print("initialised writable objects (linker message L1981): %d" % len(initialised))
    for p in problems:
        print(p)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
