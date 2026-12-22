# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The S12G96 device data and register header (ports/s12g96): generated from the reference manual, checked against it, against each other,
and against an independent record (the open LIN stack's own S12 SCI port header, written separately). Needs the manual as text
(`pdftotext -layout MC9S12GRMV1.pdf std/MC9S12GRMV1.txt`); skipped without it.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest


def _text(path, **kw):
    """The whole text of a file, closed again (no ResourceWarning)."""
    with open(path, encoding="utf-8", **kw) as fh:
        return fh.read()


def _json(path):
    with open(path, encoding="utf-8") as fh:
        return json.load(fh)

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MANUAL = os.environ.get("S12G_MANUAL_TXT", os.path.join(ROOT, "std", "MC9S12GRMV1.txt"))
PORT = os.path.join(ROOT, "ports", "s12g96")
STACK_G96 = os.path.join(ROOT, "open-lincp-stack", "ports", "s12-sci", "include", "linp_part_g96.h")


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def slurp(p):
    with open(p, encoding="utf-8") as fh:
        return fh.read()


@unittest.skipUnless(os.path.exists(MANUAL), "manual text not available")
class DeviceData(unittest.TestCase):
    def test_generated_files_are_current(self):
        tmp = tempfile.mkdtemp(prefix="s12g-")
        self.addCleanup(shutil.rmtree, tmp, True)
        r = run([sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12g96_device.py"), MANUAL, tmp])
        self.assertEqual(r.returncode, 0, r.stderr)
        r = run([sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12g96_regs.py"), MANUAL, tmp])
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        for rel in ("data/s12g96_device.json", "include/s12g96_device.h", "include/s12g96_regs.h", "link/s12g96_segments.prm.inc"):
            self.assertEqual(slurp(os.path.join(tmp, rel)), slurp(os.path.join(PORT, rel)), rel + " is stale: rerun the generators")

    def test_no_register_is_contradicted_or_unconfirmed(self):
        chk = _json(os.path.join(PORT, "data", "s12g96_regs_check.json"))
        self.assertEqual(chk["contradicted"], [])
        self.assertEqual(chk["unconfirmed"], [])
        self.assertGreater(len(chk["confirmed"]), 100)

    def test_memory_map(self):
        d = _json(os.path.join(PORT, "data", "s12g96_device.json"))["memory"]
        self.assertEqual((d["ram_low_local"], d["ram_bytes"]), (0x2000, 8192))
        self.assertEqual((d["eeprom_bytes"], d["eeprom_high_local"]), (3072, 0x0FFF))
        self.assertEqual(d["pflash_bytes"], 96 * 1024)
        self.assertEqual(d["ppages"], ["0x0A", "0x0B", "0x0C", "0x0D", "0x0E", "0x0F"])

    def test_linker_segments_do_not_overlap_and_stay_in_the_device(self):
        segs = re.findall(r"^\s*(\w+)\s*=\s*(READ_\w+)\s+0x([0-9A-F]+)\s+TO\s+0x([0-9A-F]+);", slurp(os.path.join(PORT, "link", "s12g96_segments.prm.inc")), flags=re.M)
        self.assertGreaterEqual(len(segs), 7)
        spans = []
        for name, kind, lo, hi in segs:
            lo, hi = int(lo, 16), int(hi, 16)
            self.assertLess(lo, hi, name)
            if name.startswith("PAGE_"):
                page = int(name[5:], 16)
                self.assertEqual((lo >> 16, hi >> 16), (page, page), name)
                self.assertEqual((lo & 0xFFFF, hi & 0xFFFF), (0x8000, 0xBFFF), name)
                lo = (page << 14) | (lo & 0x3FFF)  # the global address
                hi = (page << 14) | (hi & 0x3FFF)
                self.assertTrue(0x28000 <= lo and hi <= 0x3FFFF, name)
            elif name == "RAM":
                self.assertEqual((lo, hi, kind), (0x2000, 0x3FFF, "READ_WRITE"))
            else:  # unpaged flash windows: page 0xD at 0x4000, page 0xF at 0xC000; vectors and the flash configuration field stay clear
                self.assertLessEqual(hi, 0xFEFF, name)
                lo = ((0x0D if lo < 0x8000 else 0x0F) << 14) | (lo & 0x3FFF)
                hi = ((0x0D if hi < 0x8000 else 0x0F) << 14) | (hi & 0x3FFF)
            spans.append((name, lo, hi))
        flash = [s for s in spans if s[0] != "RAM"]
        for i, a in enumerate(flash):
            for b in flash[i + 1:]:
                self.assertTrue(a[2] < b[1] or b[2] < a[1], "%s overlaps %s" % (a[0], b[0]))

    def test_composed_prm_is_well_formed(self):
        r = run([sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12g96_prm.py"), "--out", "fw.abs", "--names", "a.o b.o",
                 "--vector", "RTI=rti_isr", "--vector", "SCI0=sci0_isr", "--vector", "PORT_P=portp_isr"])
        self.assertEqual(r.returncode, 0, r.stderr)
        prm = r.stdout
        seg_block = re.search(r"^SEGMENTS\n(.*?)^END", prm, flags=re.S | re.M).group(1)
        defined = set(re.findall(r"^\s*(\w+)\s*=", seg_block, flags=re.M))
        place = re.search(r"^PLACEMENT\n(.*?)^END", prm, flags=re.S | re.M).group(1)
        for line in place.split("\n"):
            line = re.sub(r"/\*.*?\*/", "", line)
            if "INTO" in line:
                for target in re.split(r"[,\s]+", line.split("INTO")[1].strip().rstrip(";")):
                    if target:
                        self.assertIn(target, defined, line)
        self.assertRegex(place, r"DEFAULT_ROM\s+INTO PAGE_0A")   # user code is banked
        self.assertNotRegex(place, r"DEFAULT_ROM[^;]*ROM_[4C]000")
        self.assertNotIn("COPY", place)      # the design has no copy-down and no start-up descriptors
        self.assertNotIn("STARTUP", place)
        self.assertRegex(prm, r"(?m)^STACKSIZE 0x[0-9A-Fa-f]+$")
        vecs = re.findall(r"^VECTOR ADDRESS 0x([0-9A-F]{4}) (\w+)$", prm, flags=re.M)
        self.assertIn(("FFFE", "lincp_reset"), vecs)
        self.assertRegex(prm, r"(?m)^INIT lincp_reset$")
        self.assertEqual(len({a for a, _ in vecs}), len(vecs))
        for a, _ in vecs:
            self.assertTrue(0xFF80 <= int(a, 16) <= 0xFFFE)

    def test_vectors_are_distinct_and_in_the_vector_page(self):
        v = _json(os.path.join(PORT, "data", "s12g96_device.json"))["vectors"]
        addrs = [x["address"] for x in v.values()]
        self.assertEqual(len(addrs), len(set(addrs)))
        for name, x in v.items():
            self.assertTrue(0xFF80 <= x["address"] <= 0xFFFE and x["address"] % 2 == 0, name)
        self.assertEqual(v["RESET"]["address"], 0xFFFE)

    @unittest.skipUnless(os.path.exists(STACK_G96), "open-lincp-stack/ not present")
    def test_agrees_with_the_independent_s12_sci_port_header(self):
        """The open LIN stack's own S12G96 header was written separately; where the two speak of the same fact they must agree."""
        other = slurp(STACK_G96)

        def val(name):
            return int(re.search(r"#define\s+%s\s+0x([0-9A-Fa-f]+)U" % name, other).group(1), 16)
        mine = slurp(os.path.join(PORT, "include", "s12g96_regs.h"))
        dev = slurp(os.path.join(PORT, "include", "s12g96_device.h"))

        def mine_addr(name):
            return int(re.search(r"#define\s+S12G_%s_ADDR\s+0x([0-9A-F]+)U" % name, mine).group(1), 16)

        def vec(name):
            return int(re.search(r"#define\s+S12G96_VECTOR_%s\s+0x([0-9A-F]+)U" % name, dev).group(1), 16) & 0xFF
        self.assertEqual(mine_addr("SCI0BDH"), val("LINP_SCI0_BASE"))
        self.assertEqual(mine_addr("SCI1BDH"), val("LINP_SCI1_BASE"))
        self.assertEqual(mine_addr("SCI2BDH"), val("LINP_SCI2_BASE"))
        self.assertEqual(mine_addr("TCNT"), val("LINP_TCNT_ADDR"))
        self.assertEqual(mine_addr("TIOS"), val("LINP_TIM_BASE"))
        self.assertEqual(vec("SCI0"), val("LINP_SCI0_VECTOR"))
        self.assertEqual(vec("SCI1"), val("LINP_SCI1_VECTOR"))
        self.assertEqual(vec("SCI2"), val("LINP_SCI2_VECTOR"))
        ch = int(re.search(r"#define\s+LINP_TICK_TIM_CH\s+(\d+)U", other).group(1))
        self.assertEqual(vec("TIM_CH%d" % ch), 0xEE - 2 * ch)  # the other header derives the tick vector as 0xEE - 2 * channel


if __name__ == "__main__":
    unittest.main()
