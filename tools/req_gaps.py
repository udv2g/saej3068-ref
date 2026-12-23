#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Which numbered requirements of the three standards have a requirement row and a test?

    python3 -I tools/req_gaps.py [--ids] [--json OUT]       (from the root of this tree)

Each of the three standards ends with an index of its numbered requirements (J3068: 204, J3068/1: 47, J3068/2: 79). J3068/1 numbers three
more in its body that its index leaves out (5.1.2.1, 5.1.6.1, 7.2.3.1); they are counted too, so the totals are 204, 50 and 79. They are read from the text of the standards in
std/ (the workspace; the standards are not distributed and their words are not stored in the tree), and compared with oracle/requirements.py (a requirement the bench
or a test shows has a row there) and with the tags of the tests (tools/req_coverage.py). The report lists, per clause family, how many are covered, and with --ids the
identifiers that are not. Only identifiers are ever written to a file (--json): the first words of a requirement are printed to the terminal when --ids is given, for the person
reading the backlog.
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "oracle"))
import requirements  # noqa: E402

DOCS = (("J3068", "J3068_202409.txt"), ("J3068/1", "J3068_1_202312.txt"), ("J3068/2", "J3068_2_202401.txt"))
# numbered requirements a standard's body has and its index leaves out (clause numbers only)
BODY_ONLY = {"J3068/1": ("5.1.2.1", "5.1.6.1", "7.2.3.1")}
ROW = re.compile(r"^\s*(\d+(?:\.\d+){2,})\s{2,}(.*?)\s*\.{3,}\s*(\d+)\s*$")


def index_of(path):
    """The numbered requirements listed in the index at the end of a standard: id -> opening words."""
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    out = {}
    for i, l in enumerate(lines):
        m = ROW.match(l)
        if m and i > len(lines) // 2:      # the index is in the second half of the text; the table of contents lists clauses, not requirements
            out.setdefault(m.group(1), m.group(2))
    return out


def tested_ids():
    r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "req_coverage.py"), "--json"], capture_output=True, text=True)
    data = json.loads(r.stdout)
    return {row["id"] for row in data["requirements"] if row["tests"]}


def main(argv):
    show_ids = "--ids" in argv
    covered_rows = {r[0] for r in requirements.REQS}
    tested = tested_ids()
    report = {}
    for doc, fname in DOCS:
        path = os.path.join(ROOT, "std", fname)
        if not os.path.exists(path):
            print("%s: %s is not in std/" % (doc, fname))
            continue
        idx = index_of(path)
        for k in BODY_ONLY.get(doc, ()):
            idx.setdefault(k, "(numbered in the body, not in the index)")
        have = {k for k in idx if "%s %s" % (doc, k) in tested}
        rows = {k for k in idx if "%s %s" % (doc, k) in covered_rows}
        families = {}
        for k in idx:
            fam = ".".join(k.split(".")[:2])
            f = families.setdefault(fam, [0, 0])
            f[0] += 1
            f[1] += 1 if k in have else 0
        print("%s: %d numbered requirements, %d with a requirement row, %d with a test" % (doc, len(idx), len(rows), len(have)))
        for fam in sorted(families, key=lambda x: [int(p) for p in x.split(".")]):
            print("   clause %-6s %3d requirements, %3d tested" % (fam, families[fam][0], families[fam][1]))
        report[doc] = {"numbered": sorted(idx, key=lambda x: [int(p) for p in x.split(".")]), "tested": sorted(have), "not_tested": sorted(set(idx) - have, key=lambda x: [int(p) for p in x.split(".")])}
        if show_ids:
            for k in report[doc]["not_tested"]:
                print("   not tested %s %-12s %s" % (doc, k, idx[k][:70]))
    if "--json" in argv:
        with open(argv[argv.index("--json") + 1], "w", encoding="utf-8") as fh:
            json.dump(report, fh, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
