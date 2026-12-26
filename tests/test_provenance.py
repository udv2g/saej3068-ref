# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Provenance sweep of the product tree (lincp/, j1939/, ports/, lin/ and the tools/tests/oracle that build and check it).

  * every source file carries the SPDX line of our licence in its first lines
  * no product source carries a chip-vendor or compiler-vendor copyright notice (the vendored open core, which is not in this tree, is the one allowed place)
  * none of the files the clean-room rules exclude exists anywhere in the tree (by name)
  * THIRD-PARTY.md exists and names each third-party component
"""
import os
import re
import unittest


def _read(path, **kw):
    """The whole text of a file, closed again (no ResourceWarning)."""
    with open(path, encoding="utf-8", **kw) as fh:
        return fh.read()

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PRODUCT = ["lincp", "j1939", "ports", "lin/ref-se.toml", "lin/ref-ev.toml", "oracle", "tools", "tests"]
SOURCE_SUFFIX = (".c", ".h", ".py", ".sh", ".toml", ".inc")
VENDOR_NOTICE = re.compile(r"(?i)copyright[^\n]*\b(freescale|nxp|metrowerks)\b|\b(freescale|nxp|metrowerks)\b[^\n]*copyright|all rights reserved")
EXCLUDED_NAMES = re.compile(r"(?i)^(start12\.c|datapage\.c|lin_hw_cfg\.h|lin_cfg_ev\.[ch]|lin_cfg_evse\.[ch]|project\.prm|.*\.npf|startup\.h|hidef\.h|derivative\.h|mc9s12g96\.h)$")


def product_files():
    for entry in PRODUCT:
        p = os.path.join(ROOT, entry)
        if os.path.isfile(p):
            yield p
        else:
            for dirpath, dirnames, filenames in os.walk(p):
                dirnames[:] = [d for d in dirnames if d not in ("__pycache__",)]
                for f in sorted(filenames):
                    yield os.path.join(dirpath, f)


class Provenance(unittest.TestCase):
    def test_spdx_line_on_every_source(self):
        missing = []
        for p in product_files():
            if p.endswith(SOURCE_SUFFIX):
                head = _read(p, errors="replace")[:600]
                if "SPDX-License-Identifier: BSD-3-Clause" not in head:
                    missing.append(os.path.relpath(p, ROOT))
        self.assertEqual(missing, [])

    def test_no_vendor_copyright_in_product_sources(self):
        # lincp/, j1939/ and ports/ are the shipped product; the tools and tests contain the patterns themselves
        hits = []
        for p in product_files():
            rel = os.path.relpath(p, ROOT)
            if p.endswith(SOURCE_SUFFIX) and (rel.startswith(("lincp", "j1939", "ports"))):
                for n, line in enumerate(_read(p, errors="replace").splitlines(True), 1):
                    if VENDOR_NOTICE.search(line):
                        hits.append("%s:%d" % (rel, n))
        self.assertEqual(hits, [])

    def test_excluded_files_are_absent(self):
        found = [os.path.relpath(p, ROOT) for p in product_files() if EXCLUDED_NAMES.match(os.path.basename(p))]
        self.assertEqual(found, [])

    def test_third_party_file_names_every_component(self):
        text = _read(os.path.join(ROOT, "THIRD-PARTY.md"))
        for needle in ("Open LIN core", "lingen", "lincp/", "ports/s12g96", "ports/s12xet256", "LDF", "BSD-3-Clause"):
            self.assertIn(needle, text)


if __name__ == "__main__":
    unittest.main()
