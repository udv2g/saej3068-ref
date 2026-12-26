# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The S12G96 port's HAL (ports/s12g96/src) on the host: tests/host/test_hal_s12g96.c runs it against a register file for both roles,
and structure checks cover what a register file cannot show. Skipped without a C compiler."""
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
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
PORT = os.path.join(ROOT, "ports", "s12g96")
HAL_SRC = os.path.join(PORT, "src", "hal_s12g96.c")
FLAG_REGS = ["PIFP", "TFLG1", "TFLG2", "CPMUFLG", "ATDSTAT0", r"SCI\dSR1"]  # cleared by writing a 1: never read-modify-write


def slurp(p):
    with open(p, encoding="utf-8") as fh:
        return fh.read()


@unittest.skipUnless(CC, "needs a C compiler")
class HalOnTheHost(unittest.TestCase):
    def build_and_run(self, role):
        tmp = tempfile.mkdtemp(prefix="halg96-")
        self.addCleanup(shutil.rmtree, tmp, True)
        exe = os.path.join(tmp, "t")
        cmd = [CC, "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wdeclaration-after-statement", "-Werror", "-fsanitize=address,undefined",
               "-DS12G96_HOST_REGFILE", "-DCH_A_ONLY"] + (["-DEV_CONFIG"] if role == "ev" else []) + [
               "-I" + os.path.join(ROOT, "lincp", "include"), "-I" + os.path.join(PORT, "include"), "-I" + os.path.join(ROOT, "ports", "host"),
               os.path.join(ROOT, "tests", "host", "test_hal_s12g96.c"), HAL_SRC, os.path.join(PORT, "src", "identity_ref.c"),
               os.path.join(PORT, "src", "s12g96_isr.c"), "-o", exe]
        r = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr[-2000:])
        r = subprocess.run([exe], capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout[-3000:] + r.stderr[-1000:])
        self.assertIn(" 0 failures", r.stdout)

    def test_se(self):
        self.build_and_run("se")

    def test_ev(self):
        self.build_and_run("ev")


@unittest.skipUnless(CC, "needs a C compiler")
class RoleFromConfigH(unittest.TestCase):
    def test_a_role_set_in_config_h_reaches_the_hal(self):
        """A build that sets EV_CONFIG in config.h, not with -D (as an IDE project's build configurations can), must still build the EV's port J set-up:
        board_ref.h includes config.h. Without it an EV image set the four lock-sense pins as outputs, as an SE's."""
        tmp = tempfile.mkdtemp(prefix="g96cfg-")
        self.addCleanup(shutil.rmtree, tmp, True)
        cfg = slurp(os.path.join(ROOT, "lincp", "include", "config.h")).replace("//#define EV_CONFIG", "#define EV_CONFIG", 1)
        with open(os.path.join(tmp, "config.h"), "w", encoding="utf-8") as fh:
            fh.write(cfg)
        def pre(extra):
            r = subprocess.run([CC, "-E", "-DS12G96_HOST_REGFILE", "-DCH_A_ONLY"] + extra + ["-I" + os.path.join(ROOT, "lincp", "include"),
                                "-I" + os.path.join(PORT, "include"), HAL_SRC], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr[-1500:])
            return re.sub(r"\s+", "", r.stdout)
        ddrj = re.compile(r"\(s12g96_regfile\[\(0x026AU\)\]\)=0x([0-9A-F]+)U;")
        self.assertEqual(ddrj.findall(pre(["-I" + tmp])), ["0F"], "EV_CONFIG in config.h did not reach the HAL's port J set-up")
        self.assertEqual(ddrj.findall(pre([])), ["FF"], "the SE build")


class HalStructure(unittest.TestCase):
    def test_flag_registers_are_never_read_modify_written(self):
        src = slurp(HAL_SRC)
        for reg in FLAG_REGS:
            self.assertIsNone(re.search(r"S12G_(%s)\s*(\|=|&=|\^=)" % reg, src), "%s is cleared by writing a 1: a read-modify-write would clear its other flags" % reg)
            self.assertIsNone(re.search(r"reg_(set|clear|put)\(\s*&S12G_(%s)\b" % reg, src), "%s through a read-modify-write helper" % reg)

    def test_every_seam_function_is_defined_by_the_port(self):
        decl = set()
        for half in ("hal_core.h", "hal_j3068.h"):   # hal.h is these two since 2026-12-06
            decl |= set(re.findall(r"\b(hal_[a-z0-9_]+)\s*\(", slurp(os.path.join(ROOT, "lincp", "include", half))))
        self.assertEqual(len(decl), 24)
        defined = set(re.findall(r"^[A-Za-z_][\w \*]*?\b(hal_[a-z0-9_]+)\s*\(", slurp(HAL_SRC) + slurp(os.path.join(PORT, "src", "identity_ref.c")) +
                                 slurp(os.path.join(PORT, "src", "lin_driver", "hal_lin_diag.c")), re.M))
        self.assertEqual(sorted(decl - defined), [], "hal.h functions the S12G96 port does not define")

    def test_the_port_includes_only_the_seam_and_its_own_headers(self):
        for name in ("hal_s12g96.c", "s12g96_isr.c", "main.c", "identity_ref.c"):
            for inc in re.findall(r'#include\s+"([^"]+)"', slurp(os.path.join(PORT, "src", name))):
                self.assertIn(inc, {"hal.h", "lincp.h", "s12g96_regs.h", "s12g96_bits.h", "board_ref.h", "s12g96_port.h"}, "%s includes %s" % (name, inc))

    def test_the_vector_wrappers_are_the_ones_the_build_names(self):
        isr = slurp(os.path.join(PORT, "src", "s12g96_isr.c"))
        for fn, vec in (("s12g96_rti_isr", "RTI"), ("s12g96_portp_isr", "PORT_P"), ("s12g96_tim1_isr", "TIM_CH1"), ("s12g96_sci2_isr", "SCI2")):
            self.assertIn("void %s(void)" % fn, isr)
            self.assertIn("--vector %s=%s" % (vec, fn), isr)

    def test_the_parameter_file_composer_places_every_vector_of_the_list_at_the_manual_s_address(self):
        """ports/s12g96/link/vectors.json is the one list of routines the port puts in the vector table (ours and the open core driver's)."""
        with open(os.path.join(PORT, "link", "vectors.json"), encoding="utf-8") as fh:
            v = json.load(fh)
        with open(os.path.join(PORT, "data", "s12g96_device.json"), encoding="utf-8") as fh:
            device = json.load(fh)
        for variant in ("common", "dual"):
            table = dict(v["common"])
            if variant == "dual":
                table.update(v["dual_channel"])
            cmd = [sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12g96_prm.py"), "--reset", "lincp_reset", "--stack", "0x400"]
            for name, fn in sorted(table.items()):
                cmd += ["--vector", "%s=%s" % (name, fn)]
            out = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(out.returncode, 0, out.stderr)
            for name, fn in table.items():
                addr = "0x%04X" % device["vectors"][name]["address"]
                self.assertRegex(out.stdout, r"VECTOR ADDRESS\s+%s\s+%s\b" % (addr, fn), "%s: the vector line for %s" % (variant, fn))
        # the manual's addresses of the four this file wraps, written out once more here
        for name, addr in (("RTI", 0xFFF0), ("PORT_P", 0xFF8E), ("TIM_CH1", 0xFFEC), ("SCI2", 0xFFC2), ("SCI0", 0xFFD6), ("TIM_CH0", 0xFFEE), ("SCI1", 0xFFD4)):
            self.assertEqual(device["vectors"][name]["address"], addr, name)

    def test_no_vector_is_left_erased_and_the_resets_lead_to_the_reset_entry(self):
        """With --default-vector every vector of the part has a line: the named routines, the reset entry for RESET, the clock monitor and COP resets, the trap for the rest."""
        with open(os.path.join(PORT, "link", "vectors.json"), encoding="utf-8") as fh:
            v = json.load(fh)
        with open(os.path.join(PORT, "data", "s12g96_device.json"), encoding="utf-8") as fh:
            device = json.load(fh)
        cmd = [sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12g96_prm.py"), "--reset", "lincp_reset", "--stack", "0x400", "--default-vector", v["default"]]
        for name, fn in sorted(v["common"].items()):
            cmd += ["--vector", "%s=%s" % (name, fn)]
        out = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(out.returncode, 0, out.stderr)
        lines = re.findall(r"^VECTOR ADDRESS\s+0x([0-9A-F]{4})\s+(\S+)\s*$", out.stdout, re.M)
        placed = {int(a, 16): fn for a, fn in lines}
        self.assertEqual(len(lines), len(placed), "a vector given twice")
        self.assertEqual(len(placed), len(device["vectors"]), "a vector of the part has no line")
        for name, vec in device["vectors"].items():
            want = "lincp_reset" if name in ("RESET", "CLOCK_MONITOR", "COP") else v["common"].get(name, v["default"])
            self.assertEqual(placed[vec["address"]], want, name)
        self.assertEqual(device["vectors"]["COP"]["address"], 0xFFFA)            # the manual's vector table: COP watchdog reset
        self.assertEqual(device["vectors"]["CLOCK_MONITOR"]["address"], 0xFFFC)  # clock monitor reset

    def test_the_trap_touches_only_registers(self):
        """The trap runs when nothing can be assumed about the program: its body reads no variable and calls nothing (macros of the file aside)."""
        src = slurp(HAL_SRC)
        body = re.search(r"void s12g96_trap_service\(void\) \{(.*?)\n\}\n", src, re.S).group(1)
        code = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
        calls = set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", code)) - {"BIT8", "uint8_t", "for"}
        self.assertEqual(calls, set(), "the trap calls %s" % sorted(calls))
        self.assertIn("S12G_CPMUARMCOP = 0x00U;", body)
        self.assertNotIn("0x55", body)
        self.assertNotIn("0xAA", body)

    def test_one_interrupt_level_nothing_unmasks_inside_an_interrupt(self):
        """hal.h's rule: one interrupt level, so no interrupt routine may unmask. The only CLI instructions are in hal_irq_restore (which only
        restores what hal_irq_save found) and in the start-up's s12g96_irq_enable; none in the interrupt wrappers or services."""
        src = slurp(HAL_SRC)
        self.assertEqual(len(re.findall(r"^\s+CLI\s*$", src, re.M)), 2)
        self.assertNotRegex(slurp(os.path.join(PORT, "src", "s12g96_isr.c")), r"\bCLI\b")
        for fn in ("s12g96_rti_service", "s12g96_portp_service", "s12g96_tim1_service", "s12g96_sci2_service"):
            body = src[src.index("void %s(void) {" % fn):]
            body = body[:body.index("\n}\n")]
            self.assertNotIn("irq_enable", body)
            self.assertNotIn("CLI", body)


if __name__ == "__main__":
    unittest.main()
