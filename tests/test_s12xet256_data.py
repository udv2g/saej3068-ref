# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The XET256 port's device data, registers, bits and pins against the S12XE family reference manual (std/MC9S12XEP100RMV1.txt, `pdftotext -layout` of the
public manual), and its placement against the loader's rules (ports/s12xet256/data/loader.json). The generated files must be what the generators make from
the manual now; the register check must refuse a wrong offset; every board pin's LQFP-112 number and function must be the manual's.
The checks of the committed data alone run without the manual."""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PORT = os.path.join(ROOT, "ports", "s12xet256")
MANUAL = os.path.join(ROOT, "std", "MC9S12XEP100RMV1.txt")
HAVE_MANUAL = os.path.exists(MANUAL)
sys.path.insert(0, os.path.join(ROOT, "tools"))


def slurp(p):
    with open(p, encoding="utf-8") as fh:
        return fh.read()


def device():
    return json.loads(slurp(os.path.join(PORT, "data", "s12xet256_device.json")))


def loader():
    return json.loads(slurp(os.path.join(PORT, "data", "loader.json")))


@unittest.skipUnless(HAVE_MANUAL, "needs std/MC9S12XEP100RMV1.txt (pdftotext -layout of the public S12XE manual)")
class FromTheManual(unittest.TestCase):
    def test_generated_files_are_current(self):
        tmp = tempfile.mkdtemp(prefix="xet-")
        self.addCleanup(shutil.rmtree, tmp, True)
        os.makedirs(os.path.join(tmp, "data"))
        shutil.copy(os.path.join(PORT, "data", "loader.json"), os.path.join(tmp, "data"))
        for tool in ("gen_s12xet256_device.py", "gen_s12xet256_regs.py", "gen_s12xet256_bits.py"):
            r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", tool), MANUAL, tmp], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, tool + ": " + r.stdout + r.stderr)
        for rel in ("data/s12xet256_device.json", "data/s12xet256_regs_check.json", "data/s12xet256_bits_check.json", "include/s12xet256_device.h",
                    "include/s12xet256_regs.h", "include/s12xet256_bits.h", "link/s12xet256_segments.prm.inc"):
            self.assertEqual(slurp(os.path.join(tmp, rel)), slurp(os.path.join(PORT, rel)), "%s is not what the generator makes from the manual" % rel)

    def test_the_register_check_refuses_a_wrong_offset(self):
        """Each register moved by one or two bytes either way must not be confirmed (16-bit registers: their own low byte aside)."""
        import gen_s12xet256_regs as g
        text = slurp(MANUAL).split("\n")
        wrong = []
        for name, module, off, width, manual_name in g.REGS:
            for d in (-2, -1, 1, 2):
                if width == 2 and d == 1:
                    continue
                o = off + d
                if o < 0:
                    continue
                addr = o if module is None else g.BASES[module] + o
                if g.row_addresses(text, manual_name) & {addr, o}:
                    wrong.append("%s%+d" % (name, d))
        self.assertEqual(wrong, [])

    def test_board_pins_are_the_manual_s(self):
        """Every pin board_xet256.h numbers is the manual's LQFP-112 pin of that name (Table 1-9), with the function the port uses."""
        lines = slurp(MANUAL).split("\n")
        s = next(i for i, l in enumerate(lines) if "Table 1-9. Pin-Out Summary (Sheet 1 of 7)" in l)
        e = next(i for i in range(s, len(lines)) if "Table 1-10. Signal Properties Summary (Sheet 1 of 4)" in lines[i])
        pins = {}
        for l in lines[s:e]:
            m = re.match(r"^\s*([A-Z]{1,2}\d{1,2}|VDD\w*|VSS\w*)\s+(\d+)\s+(\d+)(?:\s+(\d+))?\s+([A-Z][A-Z0-9]*)\b(.*)$", l)
            if m:
                pins[m.group(5)] = (int(m.group(3)), m.group(6).split())
        hdr = slurp(os.path.join(PORT, "include", "board_xet256.h"))
        named = re.findall(r"/\* (P[A-Z]+\d+)(?:/(AN\d+))?, pin (\d+): ", hdr)
        self.assertGreaterEqual(len(named), 20)
        for name, an, pin in named:
            self.assertIn(name, pins, name)
            self.assertEqual(pins[name][0], int(pin), "%s: the manual's LQFP-112 pin is %d" % (name, pins[name][0]))
            if an:
                self.assertIn(an.replace("AN", "AN0") if len(an) == 3 else an, pins[name][1], name)
        functions = {"PJ0": "RXD2", "PJ1": "TXD2", "PH4": "RXD4", "PH5": "TXD4", "PP6": "PWM6", "PP1": "KWP1", "PP2": "KWP2"}
        for pin, fn in functions.items():
            self.assertIn(fn, pins[pin][1], "%s has no %s" % (pin, fn))

    def test_the_pll_rti_cop_and_atd_formulas_are_the_manual_s(self):
        """The text the board header's arithmetic rests on."""
        t = " ".join(slurp(MANUAL).split())
        for s in ("If POSTDIV = $00 then fPLL is identical to fVCO (divide by one).", "80MHz < fVCO <= 120MHz 11", "6MHz < fREF <= 12MHz 10",
                  "0101 (÷6) 6x103", "1011 (÷12) 12x103", "1 1 0 2 23", "The source clock for the RTI is OSCCLK."):
            self.assertIn(s, t)


class CommittedData(unittest.TestCase):
    def test_no_register_or_field_is_contradicted_or_unconfirmed(self):
        regs = json.loads(slurp(os.path.join(PORT, "data", "s12xet256_regs_check.json")))
        bits = json.loads(slurp(os.path.join(PORT, "data", "s12xet256_bits_check.json")))
        self.assertEqual((regs["unconfirmed"], regs["contradicted"]), ([], []))
        self.assertEqual((bits["unconfirmed"], bits["contradicted"], bits["pin_registers_not_confirmed"]), ([], [], []))
        self.assertGreaterEqual(len(regs["confirmed"]), 120)
        self.assertEqual(set(bits["pin_registers_hand_confirmed"]), {"PER0AD0", "PWMCLK"})

    def test_memory_map_and_the_application_s_place(self):
        d, ld = device(), loader()
        self.assertEqual(d["memory"]["flash_blocks_global"], [["0x780000", "0x79FFFF"], ["0x7E0000", "0x7FFFFF"]])
        self.assertEqual(len(d["memory"]["ppages"]), 16)
        self.assertEqual(d["application"]["banked_pages"], ["0xFA", "0xFB", "0xFC", "0xFE"])
        self.assertEqual(d["application"]["ivbr"], 0x7F)
        self.assertEqual(d["application"]["marker_local"], 0xE7DE)
        self.assertEqual(d["application"]["ram"], [["0x2000", "0x37E7"], ["0x3800", "0x3FFF"]])
        self.assertEqual(d["application"]["start_guard"], ["0x37E8", "0x37EF"])   # below the handshake, far above the loader's own stack (0x3000 down)
        self.assertEqual(ld["app_use_global"], ["0x7E8000", "0x7FE7DF"])
        self.assertIn("0xC081", d["part_ids"])   # the bench's SE board
        self.assertIn("0xC082", d["part_ids"])   # and its EV board: both XET256 mask sets (Table 1-6)

    def test_segments_stay_in_the_application_range_and_off_the_loader(self):
        seg = slurp(os.path.join(PORT, "link", "s12xet256_segments.prm.inc"))
        ranges = {m.group(1): (int(m.group(2), 16), int(m.group(3), 16)) for m in re.finditer(r"^\s*(\w+)\s*=\s*READ_\w+\s+0x([0-9A-F]+)\s+TO\s+0x([0-9A-F]+);", seg, re.M)}
        def glob(name, addr):
            if name.startswith("PAGE_"):
                return 0x400000 + 0x4000 * (addr >> 16) + ((addr & 0xFFFF) - 0x8000)
            return 0x7F4000 + (addr - 0x4000) if addr < 0x8000 else 0x7FC000 + (addr - 0xC000)   # pages 0xFD and 0xFF
        for name, (lo, hi) in ranges.items():
            if name.startswith("RAM"):
                self.assertTrue(0x2000 <= lo <= hi <= 0x3FFF, name)
                self.assertTrue(hi < 0x37E8 or lo > 0x37FF, "%s covers the start guard or the loader's handshake bytes" % name)
                continue
            g_lo, g_hi = glob(name, lo), glob(name, hi)
            self.assertTrue(0x7E8000 <= g_lo <= g_hi <= 0x7FE7DF, "%s: 0x%06X-0x%06X outside the application range" % (name, g_lo, g_hi))
            self.assertFalse(g_lo <= 0x7F7F10 <= g_hi, "%s covers the vector table" % name)
        self.assertEqual(ranges["APP_MARKER_SEG"], (0xE7DE, 0xE7DF))

    def test_vectors_of_the_table_and_the_fixed_reset_vectors(self):
        d = device()
        table = {n: v for n, v in d["vectors"].items() if not v.get("fixed")}
        self.assertEqual(sorted(v["offset"] for v in table.values()), list(range(0x10, 0xFA, 2)))
        self.assertEqual({n: d["vectors"][n]["address"] for n in ("RESET", "CLOCK_MONITOR", "COP")}, {"RESET": 0xFFFE, "CLOCK_MONITOR": 0xFFFC, "COP": 0xFFFA})
        # the manual's offsets of the ones the port and the LIN port take, written out once more here
        for name, off in (("RTI", 0xF0), ("PORT_P", 0x8E), ("ECT_CH3", 0xE8), ("SCI4", 0x86), ("SCI2", 0x8A), ("PIT_CH0", 0x7A)):
            self.assertEqual(d["vectors"][name]["offset"], off, name)

    def test_agrees_with_the_open_stack_s_part_header(self):
        """The open LIN stack's ports/s12-sci/include/linp_part_xet256.h was written from the same manual by other hands: the facts both use must agree."""
        import open_stack
        part = os.path.join(open_stack.stack_dir(), "ports", "s12-sci", "include", "linp_part_xet256.h")
        if not os.path.exists(part):
            self.skipTest("open-lincp-stack/ is not fetched")
        h = slurp(part)
        val = lambda name: int(re.search(r"#define %s (0x[0-9A-F]+)U" % name, h).group(1), 16)  # noqa: E731
        d = device()
        self.assertEqual(val("LINP_SCI2_VECTOR"), d["vectors"]["SCI2"]["offset"])
        self.assertEqual(val("LINP_TICK_VECTOR"), d["vectors"]["PIT_CH0"]["offset"])
        regs = slurp(os.path.join(PORT, "include", "s12xet256_regs.h"))
        reg = lambda name: int(re.search(r"#define S12XE_%s_ADDR (0x[0-9A-F]+)U" % name, regs).group(1), 16)  # noqa: E731
        self.assertEqual(val("LINP_SCI2_BASE"), reg("SCI2BDH"))
        self.assertEqual(val("LINP_TCNT_ADDR"), reg("TCNT"))
        self.assertEqual(val("LINP_PIT_BASE"), reg("PITCFLMT"))
        self.assertEqual(val("LINP_INT_CFADDR_ADDR"), reg("INT_CFADDR"))
        self.assertEqual(val("LINP_INT_CFDATA_ADDR"), reg("INT_CFDATA0"))


if __name__ == "__main__":
    unittest.main()
