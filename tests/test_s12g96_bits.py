# SPDX-License-Identifier: BSD-3-Clause
"""The S12G96 bit and field masks (ports/s12g96/include/s12g96_bits.h) are generated from a typed table and every typed field is checked
against the register summary figures of the reference manual's text. Needs the manual as text
(`pdftotext -layout MC9S12GRMV1.pdf std/MC9S12GRMV1.txt`); skipped without it."""
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MANUAL = os.environ.get("S12G_MANUAL_TXT", os.path.join(ROOT, "std", "MC9S12GRMV1.txt"))
PORT = os.path.join(ROOT, "ports", "s12g96")


def load_tool():
    spec = importlib.util.spec_from_file_location("gen_s12g96_bits", os.path.join(ROOT, "tools", "gen_s12g96_bits.py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


@unittest.skipUnless(os.path.exists(MANUAL), "manual text not available")
class Bits(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tool = load_tool()
        with open(MANUAL, encoding="utf-8") as fh:
            cls.regions, cls.lines = cls.tool.regions(fh.read())

    def rows(self, module, offset):
        lo, hi = self.regions[module]
        return self.tool.rows_at(self.lines, lo, hi, offset)

    def test_header_is_current_and_every_field_is_confirmed(self):
        tmp = tempfile.mkdtemp(prefix="s12g-bits-")
        self.addCleanup(shutil.rmtree, tmp, True)
        os.makedirs(os.path.join(tmp, "include"))
        os.makedirs(os.path.join(tmp, "data"))
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12g96_bits.py"), MANUAL, tmp], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(os.path.join(tmp, "include", "s12g96_bits.h"), encoding="utf-8") as a, open(os.path.join(PORT, "include", "s12g96_bits.h"), encoding="utf-8") as b:
            self.assertEqual(a.read(), b.read(), "ports/s12g96/include/s12g96_bits.h is stale: run tools/gen_s12g96_bits.py")
        with open(os.path.join(tmp, "data", "s12g96_bits_check.json"), encoding="utf-8") as fh:
            res = json.load(fh)
        self.assertEqual(res["contradicted"], [])
        self.assertEqual(res["unconfirmed"], [], "fields the text check could not read need a person with the manual open (and a hand-confirmed entry)")

    def test_the_check_can_fail(self):
        """A bit typed one position off is reported, not waved through (single bit and a multi-bit field)."""
        t = self.tool
        self.assertEqual(t.check_field(self.rows("CPMU", 0x37), "RTIF", 7, 7, [])[0], "CONFIRMED")
        self.assertEqual(t.check_field(self.rows("CPMU", 0x37), "RTIF", 6, 6, [])[0], "CONTRADICTED")
        self.assertEqual(t.check_field(self.rows("CPMU", 0x34), "SYNDIV", 5, 0, ["SYNDIV[5:0]"])[0], "CONFIRMED")
        self.assertEqual(t.check_field(self.rows("CPMU", 0x34), "SYNDIV", 7, 2, ["SYNDIV[5:0]"])[0], "CONTRADICTED")
        self.assertEqual(t.check_field(self.rows("ADC", 0x06), "SCF", 7, 7, [])[0], "CONFIRMED")
        self.assertEqual(t.check_field(self.rows("ADC", 0x06), "SCF", 0, 0, [])[0], "CONTRADICTED")

    def test_pin_registers_list_every_pin_in_order(self):
        t = self.tool
        for name, addr in t.PIN_REGS:
            lo, hi = self.regions["PIM"]
            self.assertTrue(t.pin_reg_ok(t.rows_at(self.lines, lo, hi, addr), name), name)
        lo, hi = self.regions["PIM"]
        self.assertFalse(t.pin_reg_ok(t.rows_at(self.lines, lo, hi, 0x25E), "PIFP"), "a register's row does not list another register's pins")

    def test_masks_in_the_header_are_what_the_driver_expects(self):
        with open(os.path.join(PORT, "include", "s12g96_bits.h"), encoding="utf-8") as fh:
            h = fh.read()
        for line in ("#define S12G_CPMUFLG_RTIF      0x80U", "#define S12G_CPMUCLKS_PLLSEL      0x80U", "#define S12G_CPMUCLKS_RTIOSCSEL      0x02U",
                     "#define S12G_ATDSTAT0_SCF      0x80U", "#define S12G_SCI_CR2_TE      0x08U", "#define S12G_SCI_SR1_TDRE      0x80U",
                     "#define S12G_TSCR1_TEN      0x80U", "#define S12G_CPMUSYNR_SYNDIV_MASK  0x3FU", "#define S12G_CPMUSYNR_VCOFRQ_MASK  0xC0U"):
            self.assertIn(line, h)


if __name__ == "__main__":
    unittest.main()
