#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Which requirements have a test? Reads the tags of tests/ (Python decorator, C comment `REQ: ...`) and oracle/requirements.py.

    python3 -I tools/req_coverage.py [--json]       (from the root of this tree)
Exit status 1 if a tag names a requirement that is not in the list (a typo hides a gap).
"""
import json
import os
import re
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "oracle"))
sys.path.insert(0, os.path.join(ROOT, "tests"))
import requirements  # noqa: E402


def python_tags():
    out = {}
    suite = unittest.defaultTestLoader.discover(os.path.join(ROOT, "tests"))

    def walk(s):
        for t in s:
            if isinstance(t, unittest.TestSuite):
                walk(t)
            else:
                fn = getattr(t, getattr(t, "_testMethodName", ""), None)
                for r in getattr(fn, "__reqs__", ()):
                    out.setdefault(r, []).append(t.id())
    walk(suite)
    return out


def c_tags():
    out = {}
    for sub in ("host", "pair"):
        d = os.path.join(ROOT, "tests", sub)
        for f in sorted(os.listdir(d)):
            if f.endswith(".c"):
                text = open(os.path.join(d, f), encoding="utf-8").read()
                for m in re.finditer(r"/\*\s*REQ:\s*([^*]+?)\s*\*/\s*\n?\s*static void (\w+)", text):
                    for r in (x.strip() for x in m.group(1).split(",")):
                        out.setdefault(r, []).append("%s/%s:%s" % (sub, f, m.group(2)))
    return out


def main(argv):
    tags = python_tags()
    for k, v in c_tags().items():
        tags.setdefault(k, []).extend(v)
    known = {r[0]: r for r in requirements.REQS}
    unknown = sorted(set(tags) - set(known))
    rows = [{"id": i, "strength": s, "statement": st, "tests": sorted(tags.get(i, []))} for i, st, s in requirements.REQS]
    if "--json" in argv:
        print(json.dumps({"requirements": rows, "unknown_tags": unknown}, indent=1))
    else:
        covered = sum(1 for r in rows if r["tests"])
        print("%d of %d requirements have a test" % (covered, len(rows)))
        for r in rows:
            print("%-18s %-6s %s" % (r["id"], r["strength"], ("%d test(s)" % len(r["tests"])) if r["tests"] else "GAP"))
        for u in unknown:
            print("UNKNOWN TAG:", u)
    return 1 if unknown else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
