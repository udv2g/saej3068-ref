# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The typed oracle against the standards' PDFs, read back by script: a check on the typing, not a second oracle.

The three frame tables (J3068 Table 12, J3068/1 Table 1, J3068/2 Table 2) and the LIN 2.2A protected-identifier table are
extracted with pdftotext and compared with oracle/j3068_frames.py (names, identifiers, reserved ranges, page numbers in the
cites, protected identifiers). Skipped when pdftotext or the PDFs are not there; set J3068_STANDARDS_DIR to point at them.
"""
import os
import re
import shutil
import subprocess
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "oracle"))
import j3068_frames as O  # noqa: E402

# the standards are licensed and not distributed: a folder holding the PDFs named below (default: std/ at the root of this tree)
STD = os.environ.get("J3068_STANDARDS_DIR") or os.path.join(os.path.dirname(HERE), "std")
PDFS = {"base": "J3068_202409.pdf", "/1": "J3068_1_202312.pdf", "/2": "J3068_2_202401.pdf", "LIN": "lin_spec_2.2A.pdf"}
# where each frame table starts and ends in the text, and the edition label the oracle's cites use
TABLES = {
    "base": (r"Table 12 - Frames", r"8\.4\.2\s+Paged Frames", "J3068 SEP2024"),
    "/1": (r"Table 1 - Frames", r"5\.3\s+LIN Schedules", "J3068/1 DEC2023"),
    "/2": (r"Table 2 - Frames", r"6\.3\s+LIN Schedules", "J3068/2 JAN2024"),
}
RE_PAGE = re.compile(r"Page (\d+) of \d+")
RE_ROW = re.compile(r"^\s{5,30}(\d+)(?: to (\d+))?\s{2,}(\w[\w ,;().-]*?)(?:\s{2,}|$)")


def text_of(key):
    path = os.path.join(STD, PDFS[key])
    r = subprocess.run(["pdftotext", "-layout", path, "-"], capture_output=True, text=True)
    if r.returncode != 0:
        raise unittest.SkipTest("pdftotext failed on %s" % path)
    return r.stdout


@unittest.skipUnless(shutil.which("pdftotext") and all(os.path.exists(os.path.join(STD, f)) for f in PDFS.values()),
                     "pdftotext or the standards' PDFs (J3068_STANDARDS_DIR, default std/) are missing")
class OracleAgainstPdf(unittest.TestCase):
    def rows(self, key):
        start_re, end_re, _label = TABLES[key]
        lines = text_of(key).split("\n")
        page, inside, out = None, False, []
        for line in lines:
            m = RE_PAGE.search(line)
            if m:
                page = int(m.group(1))
            if not inside:
                # the table caption also appears in the list of tables near the front: the body one has no dot leaders
                if re.search(start_re, line) and "...." not in line:
                    inside = True
                continue
            if re.search(end_re, line) and "...." not in line:
                break
            m = RE_ROW.match(line)
            if m:
                out.append((page, int(m.group(1)), int(m.group(2)) if m.group(2) else None, m.group(3).strip()))
        return out

    def test_each_frame_table_matches_the_oracle(self):
        for key in ("base", "/1", "/2"):
            rows = self.rows(key)
            self.assertGreater(len(rows), 15, key)
            seen = {}
            ranges = []
            for page, lo, hi, what in rows:
                if hi is None and re.fullmatch(r"[A-Z][A-Za-z0-9]+", what) and not what.startswith("Reserved"):
                    seen[lo] = (what, page)
                elif hi is not None or what.startswith(("Reserved", "Available", "Refer")):
                    ranges.append((lo, hi if hi is not None else lo, what))
            expected = {fid: v for fid, v in O.FRAMES.items() if self.defined_in(key, v[2])}
            # frames 13 and 14 are in the table of every edition, with the names the oracle gives
            self.assertEqual(sorted(seen), sorted(expected), "%s: identifiers in the table" % key)
            for fid, (name, page) in seen.items():
                self.assertEqual(name, expected[fid][0], "%s id %d" % (key, fid))
                label = TABLES[key][2]
                cite = [c.strip() for c in expected[fid][3].split(";") if c.strip().startswith(label)]
                self.assertEqual(len(cite), 1, "%s id %d: no cite for %s" % (key, fid, label))
                self.assertTrue(cite[0].endswith(" p%d" % page) or (" p%d " % page) in cite[0],
                                "%s id %d: PDF page %d, cite says %r" % (key, fid, page, cite[0]))
            got = sorted((lo, hi) for lo, hi, what in ranges if not what.startswith("Refer to ISO 17987, used"))
            want = sorted((lo, hi) for lo, hi, _w in O.RESERVED[key])
            self.assertEqual(got, want, "%s: reserved/unused ranges" % key)
            sleep = [r for r in ranges if r[0] == 60]
            self.assertEqual(len(sleep), 1, key)

    @staticmethod
    def defined_in(table, defined_by):
        order = {"base": 0, "/1": 1, "/2": 2}
        return order[defined_by] <= order[table]

    def test_protected_identifiers_match_lin_table_2_4(self):
        got = {}
        for line in text_of("LIN").split("\n"):
            m = re.match(r"^\s*(\d+)[abc]?\s+0x[0-9A-F]{2}\s+(?:\d\s+){4}\d \d\s+\d \d \d \d\s+(\d+)\s+0x([0-9A-F]{2})\s*$", line)
            if m:
                got[int(m.group(1))] = int(m.group(3), 16)
                self.assertEqual(int(m.group(2)), int(m.group(3), 16))
        self.assertEqual(len(got), 64)
        for fid, pid in O.PID.items():
            self.assertEqual(got[fid], pid, "identifier %d" % fid)


if __name__ == "__main__":
    unittest.main()
