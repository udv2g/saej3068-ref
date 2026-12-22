# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Where the signals sit in the frames: the generated configuration against the standard.

The oracle is oracle/j3068_layouts.py (typed from J3068 SEP2024 Table 12 and the status-signal tables). The frames.json lingen writes for each
role is the thing under test: every signal of the oracle that the generated configuration names must sit at the same bit with the same width,
in the same frame, for the SE and the EV.

    python3 -I -m unittest discover -s tests          (from the root of this tree)
"""
import copy
import json
import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "oracle"))
import j3068_frames as F  # noqa: E402
import j3068_layouts as L  # noqa: E402
from reqtag import req  # noqa: E402

LINGEN_SRC = os.path.join(ROOT, "open-lincp-stack", "src")
TOMLS = {"SE": os.path.join(ROOT, "lin", "ref-se.toml"), "EV": os.path.join(ROOT, "lin", "ref-ev.toml")}


def generated_frames(role):
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, PYTHONPATH=LINGEN_SRC)
        r = subprocess.run([sys.executable, "-m", "lingen", "--config", TOMLS[role], "--out", d], env=env, capture_output=True, text=True)
        assert r.returncode == 0, r.stderr[-800:]
        with open(os.path.join(d, "frames.json"), encoding="utf-8") as fh:
            data = json.load(fh)
    return {f["id"]: f for f in data["interfaces"][0]["frames"]}


class OracleItself(unittest.TestCase):
    def test_no_overlap_and_inside_eight_bytes(self):
        for fid, sigs in L.LAYOUT.items():
            used = set()
            for name, byte, bit, width in sigs:
                bits = set(range(byte * 8 + bit, byte * 8 + bit + width))
                self.assertLess(max(bits), 64, (fid, name))
                self.assertFalse(bits & used, "overlap in frame %d at %s" % (fid, name))
                used |= bits

    def test_publishers_agree_with_the_frame_table(self):
        for fid, who in L.PUBLISHER.items():
            self.assertEqual(F.FRAMES[fid][1], who, fid)
        for fid in L.LAYOUT:
            self.assertIn(fid, F.FRAMES)
            self.assertTrue(F.FRAMES[fid][0].startswith(F.FRAMES[fid][1].title()), "frame %d: name prefix says who publishes it" % fid)

    def test_schedules_use_known_frames(self):
        for sched, ids in L.SCHEDULE_FRAMES.items():
            self.assertTrue(ids <= set(L.LAYOUT), sched)

    def test_extract(self):
        data = [0x02, 0x0B, 0, 0, 0, 0, 0, 0]       # byte 1 = 0b00001011: bit 0 = 1, SeStatusVer = 01, SeStatusInit = 10
        self.assertEqual(L.extract(0, "SeStatusVer", data), 1)
        self.assertEqual(L.extract(0, "SeStatusInit", data), 1)
        self.assertEqual(L.extract(0, "SeStatusOp", data), 0)
        data = [0, 0, 0, 0x34, 0x12, 0, 0, 0]
        self.assertEqual(L.extract(5, "SeNomVoltageLL", [0, 0, 0, 0x34, 0x12, 0, 0, 0]), 0x1234)


class GeneratedAgainstOracle(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.gen = {role: generated_frames(role) for role in ("SE", "EV")}

    def check_role(self, role):
        frames = self.gen[role]
        seen = 0
        for fid, sigs in L.LAYOUT.items():
            self.assertIn(fid, frames, "frame %d is missing from the %s configuration" % (fid, role))
            got = {s["name"]: s for s in frames[fid]["signals"]}
            for name, byte, bit, width in sigs:
                if name.startswith("reserved"):
                    continue
                self.assertIn(name, got, "%s: frame %d has no signal %s" % (role, fid, name))
                self.assertEqual((got[name]["bit_offset"], got[name]["width"]), (byte * 8 + bit, width), "%s: frame %d signal %s" % (role, fid, name))
                seen += 1
        self.assertGreater(seen, 80)

    @req("J3068 8.4.1.2")
    def test_se_layout(self):
        self.check_role("SE")

    @req("J3068 8.4.1.2")
    def test_ev_layout(self):
        self.check_role("EV")

    def test_a_moved_signal_is_caught(self):
        frames = copy.deepcopy(self.gen["SE"])
        for s in frames[0]["signals"]:
            if s["name"] == "SeStatusOp":
                s["bit_offset"] += 1
        saved, self.gen["SE"] = self.gen["SE"], frames
        try:
            with self.assertRaises(AssertionError):
                self.check_role("SE")
        finally:
            self.gen["SE"] = saved


if __name__ == "__main__":
    unittest.main()
