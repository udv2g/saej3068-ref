# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The XET256 port's HAL (ports/s12xet256/src) on the host: tests/host/test_hal_s12xet256.c runs it against a register file for both roles and the board
options, and structure checks cover what a register file cannot show. Skipped without a C compiler."""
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
PORT = os.path.join(ROOT, "ports", "s12xet256")
HAL_SRC = os.path.join(PORT, "src", "hal_s12xet256.c")
FLAG_REGS = ["PIFP", "PIFH", "PIFJ", "TFLG1", "TFLG2", "CRGFLG", "ATDSTAT0", "PITTF", r"SCI\dSR1"]   # cleared by writing a 1: never read-modify-write
VARIANTS = {"se": [], "ev": ["-DEV_CONFIG"], "se_pp2": ["-DBOARD_PILOT_DETECT_PP2"], "ev_pp2": ["-DEV_CONFIG", "-DBOARD_PILOT_DETECT_PP2"],
            "se_pe3": ["-DBOARD_PE3_DRIVE_HIGH"], "se_led": ["-DBOARD_CHARGE_LED=3"], "ev_raw": ["-DEV_CONFIG", "-DBOARD_ANALOG_RAW"],
            "se_pullup_on": ["-DBOARD_PROX_PULLUP_ON"], "ev_pullup_off": ["-DEV_CONFIG", "-DBOARD_PROX_PULLUP_OFF"],
            "ev_no_guard": ["-DEV_CONFIG", "-DBOARD_START_GUARD_OFF"]}


def slurp(p):
    with open(p, encoding="utf-8") as fh:
        return fh.read()


def body(src, fn):
    start = src.index(fn)
    return src[start:src.index("\n}\n", start)]


@unittest.skipUnless(CC, "needs a C compiler")
class HalOnTheHost(unittest.TestCase):
    def build_and_run(self, flags):
        tmp = tempfile.mkdtemp(prefix="halxe-")
        self.addCleanup(shutil.rmtree, tmp, True)
        exe = os.path.join(tmp, "t")
        cmd = [CC, "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wdeclaration-after-statement", "-Werror", "-fsanitize=address,undefined",
               "-DS12XET256_HOST_REGFILE", "-DCH_A_ONLY"] + flags + [
               "-I" + os.path.join(ROOT, "lincp", "include"), "-I" + os.path.join(PORT, "include"), "-I" + os.path.join(ROOT, "ports", "host"),
               os.path.join(ROOT, "tests", "host", "test_hal_s12xet256.c"), HAL_SRC, os.path.join(PORT, "src", "identity_ref.c"),
               os.path.join(PORT, "src", "s12xet256_isr.c"), os.path.join(PORT, "src", "s12xet256_marker.c"), "-o", exe]
        r = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr[-2000:])
        r = subprocess.run([exe], capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout[-3000:] + r.stderr[-1000:])
        self.assertIn(" 0 failures", r.stdout)

    def test_variants(self):
        for name, flags in VARIANTS.items():
            with self.subTest(variant=name):
                self.build_and_run(flags)

    def test_a_build_with_two_channels_is_refused(self):
        r = subprocess.run([CC, "-std=gnu99", "-fsyntax-only", "-DS12XET256_HOST_REGFILE", "-I" + os.path.join(ROOT, "lincp", "include"),
                            "-I" + os.path.join(PORT, "include"), HAL_SRC], capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("CH_A_ONLY", r.stderr)


@unittest.skipUnless(CC, "needs a C compiler")
class RoleFromConfigH(unittest.TestCase):
    def test_a_role_set_in_config_h_reaches_the_hal(self):
        """A build that sets EV_CONFIG (and the board options) in config.h, not with -D, must still build the EV's HAL: the board header includes config.h."""
        tmp = tempfile.mkdtemp(prefix="xecfg-")
        self.addCleanup(shutil.rmtree, tmp, True)
        cfg = slurp(os.path.join(ROOT, "lincp", "include", "config.h")).replace("//#define EV_CONFIG", "#define EV_CONFIG", 1)
        with open(os.path.join(tmp, "config.h"), "w", encoding="utf-8") as fh:
            fh.write(cfg)
        def pre(extra):
            r = subprocess.run([CC, "-E", "-DS12XET256_HOST_REGFILE", "-DCH_A_ONLY", "-I" + tmp] + extra + ["-I" + os.path.join(ROOT, "lincp", "include"),
                                "-I" + os.path.join(PORT, "include"), HAL_SRC], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr[-1500:])
            return r.stdout
        self.assertIn("(void)duty_percent", pre([]), "EV_CONFIG in config.h did not reach the HAL")
        plain = subprocess.run([CC, "-E", "-DS12XET256_HOST_REGFILE", "-DCH_A_ONLY", "-I" + os.path.join(ROOT, "lincp", "include"), "-I" + os.path.join(PORT, "include"),
                                HAL_SRC], capture_output=True, text=True).stdout
        self.assertNotIn("(void)duty_percent", plain, "the SE build has the EV's pilot drive")


class AnalogScale(unittest.TestCase):
    def test_the_constants_follow_from_the_board_s_dividers(self):
        """board_xet256.h's gains and offsets, computed again from the divider figures (3.3 V reference, 8 bits; the reference's scales of adc_constants.h)."""
        h = slurp(os.path.join(PORT, "include", "board_xet256.h"))
        val = lambda n: int(re.search(r"#define %s\s+\(?(-?\d+)L" % n, h).group(1))  # noqa: E731
        lsb = 3.3 / 256
        self.assertAlmostEqual(val("BOARD_PILOT_GAIN"), 65536 * lsb / 0.09919 * 95 / 12, delta=1)
        self.assertAlmostEqual(val("BOARD_PILOT_OFFSET"), 65536 * (128 - 1.6906 / 0.09919 * 95 / 12) + 32768, delta=1)
        self.assertAlmostEqual(val("BOARD_PROX_GAIN"), 65536 * lsb / 0.648 * 255 / 5, delta=1)
        self.assertEqual(val("BOARD_PROX_OFFSET"), 32768)
        adc = slurp(os.path.join(ROOT, "lincp", "include", "adc_constants.h"))
        for name, want in (("STATE_A_NOM", 0xDF), ("STATE_E_NOM", 0x80), ("STATE_F_NOM", 0x21), ("PROX_STATE_DISCONNECTED_MAX", 0xFF)):
            self.assertEqual(int(re.search(r"#define %s\s+0x([0-9A-F]+)" % name, adc).group(1), 16), want, "the reference scale moved: %s" % name)


class HalStructure(unittest.TestCase):
    def test_the_tick_period_is_computed_in_32_bits(self):
        # finding T1 (2026-12-20): cycles x 10^6 overflowed 32 bits on the part and the tick read 284 us; both ports must divide first
        for src in (HAL_SRC, os.path.join(ROOT, "ports", "s12g96", "src", "hal_s12g96.c")):
            b = body(slurp(src), "uint32_t hal_tick_period_us(void)")
            self.assertNotIn("1000000", b, src)
            self.assertIn("uint32_t", b, src)

    def test_flag_registers_are_never_read_modify_written(self):
        src = slurp(HAL_SRC)
        for reg in FLAG_REGS:
            self.assertIsNone(re.search(r"S12XE_(%s)\s*(\|=|&=|\^=)" % reg, src), reg)
            self.assertIsNone(re.search(r"S12XE_(%s)\s*=\s*\(uint8_t\)\(S12XE_\1(?!\w)" % reg, src), reg + " written from its own value")
            self.assertIsNone(re.search(r"reg_(set|clear|put)\(\s*&S12XE_(%s)\b" % reg, src), reg)

    def test_every_seam_function_is_defined_by_the_port(self):
        decl = set()
        for half in ("hal_core.h", "hal_j3068.h"):
            decl |= set(re.findall(r"\b(hal_[a-z0-9_]+)\s*\(", slurp(os.path.join(ROOT, "lincp", "include", half))))
        self.assertEqual(len(decl), 24)
        defined = set(re.findall(r"^[A-Za-z_][\w \*]*?\b(hal_[a-z0-9_]+)\s*\(", slurp(HAL_SRC) + slurp(os.path.join(PORT, "src", "identity_ref.c")) +
                                 slurp(os.path.join(PORT, "src", "lin_driver", "hal_lin_diag.c")), re.M))
        self.assertEqual(sorted(decl - defined), [])

    def test_the_port_includes_only_the_seam_and_its_own_headers(self):
        allowed = {"hal.h", "lincp.h", "config.h", "s12xet256_regs.h", "s12xet256_bits.h", "s12xet256_device.h", "board_xet256.h", "s12xet256_port.h", "s12xet256_layout.h"}
        for name in ("hal_s12xet256.c", "s12xet256_isr.c", "main.c", "identity_ref.c", "s12xet256_reset.c", "s12xet256_marker.c"):
            for inc in re.findall(r'#include\s+"([^"]+)"', slurp(os.path.join(PORT, "src", name))):
                self.assertIn(inc, allowed, "%s includes %s" % (name, inc))

    def test_the_vector_wrappers_are_the_ones_the_list_names(self):
        isr = slurp(os.path.join(PORT, "src", "s12xet256_isr.c"))
        v = json.loads(slurp(os.path.join(PORT, "link", "vectors.json")))
        for vec, fn in v["common"].items():
            if fn.startswith("s12xet256_"):
                self.assertIn("void %s(void)" % fn, isr)
                self.assertIn("--vector %s=%s" % (vec, fn), isr)
        self.assertIn("void %s(void)" % v["default"], isr)

    def test_the_parameter_file_places_every_word_of_the_table(self):
        """Every word of the table at IVBR 0x7F: the routines of the list at (0x7F << 8) + the manual's offset, the trap elsewhere, the entry in the three reset
        slots; nothing at the hardware's own reset vectors (the loader's)."""
        v = json.loads(slurp(os.path.join(PORT, "link", "vectors.json")))
        device = json.loads(slurp(os.path.join(PORT, "data", "s12xet256_device.json")))
        cmd = [sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12xet256_prm.py"), "--default-vector", v["default"]]
        for name, fn in sorted(v["common"].items()):
            cmd += ["--vector", "%s=%s" % (name, fn)]
        out = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(out.returncode, 0, out.stderr)
        placed = {int(a, 16): fn for a, fn in re.findall(r"^VECTOR ADDRESS\s+0x([0-9A-F]{4})\s+(\S+)\s*$", out.stdout, re.M)}
        self.assertEqual(sorted(placed), list(range(0x7F10, 0x8000, 2)))
        for name, vec in device["vectors"].items():
            if vec.get("fixed"):
                self.assertEqual(placed[0x7F00 + (vec["address"] & 0xFF)], "lincp_reset", name)
                self.assertNotIn(vec["address"], placed)
            else:
                self.assertEqual(placed[0x7F00 + vec["offset"]], v["common"].get(name, v["default"]), name)
        self.assertEqual(placed[0x7FFE], "lincp_reset")
        self.assertIn("ENTRIES s12xet256_app_marker END", out.stdout)
        self.assertRegex(out.stdout, r"APP_MARKER\s+INTO APP_MARKER_SEG;")
        bad = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "gen_s12xet256_prm.py"), "--vector", "RESET=x"], capture_output=True, text=True)
        self.assertNotEqual(bad.returncode, 0, "the hardware's reset vector must not be given")

    def test_the_trap_touches_only_registers(self):
        b = body(slurp(HAL_SRC), "void s12xet256_trap_service(void) {")
        code = re.sub(r"/\*.*?\*/", "", b, flags=re.S)
        calls = set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", code)) - {"uint8_t", "for", "s12xet256_trap_service"}
        self.assertEqual(calls, set())
        self.assertIn("S12XE_ARMCOP = 0x00U;", b)
        for rail in ("PORTK", "DDRK", "PORTE", "DDRE"):
            self.assertNotIn("S12XE_%s " % rail, b, "the trap must leave the rails")

    def test_one_interrupt_level_nothing_unmasks_inside_an_interrupt(self):
        src = slurp(HAL_SRC)
        self.assertEqual(len(re.findall(r"^\s+CLI\s*$", src, re.M)), 2)
        self.assertNotRegex(slurp(os.path.join(PORT, "src", "s12xet256_isr.c")), r"\bCLI\b")
        for fn in ("s12xet256_rti_service", "s12xet256_portp_service", "s12xet256_window_service", "s12xet256_sci4_service"):
            b = body(src, "void %s(void) {" % fn)
            self.assertNotIn("irq_enable", b)
            self.assertNotIn("CLI", b)
        # every vector the port takes is routed at level 1, as the LIN port's (s12xet256_lin_config.h)
        self.assertIn("(uint8_t)(1U << S12XE_INT_CFDATA_PRIOLVL_SHIFT)", src)
        cfg = slurp(os.path.join(PORT, "include", "s12xet256_lin_config.h"))
        for m in ("LINP_SCI_IRQ_LEVEL 1", "LINP_TICK_IRQ_LEVEL 1", "LINP_RTI_IRQ_LEVEL 1"):
            self.assertIn("#define " + m, cfg)

    def test_the_start_up_order(self):
        """The watchdog's one write first; then the start guard (it needs the watchdog, and must come before anything that can hang); the clock (the part starts at a 6 MHz bus) before the console, whose divisor is the 48 MHz bus's; a feed after the
        lock wait; the console before anything prints (lincp_init runs after hw_init in main)."""
        b = body(slurp(HAL_SRC), "void s12xet256_hw_init(void) {")
        order = [b.index(s) for s in ("interrupts_init();", "S12XE_COPCTL =", "start_guard()", "clock_init();", "s12xet256_cop_feed();", "console_init();")]
        self.assertEqual(order, sorted(order))
        main = slurp(os.path.join(PORT, "src", "main.c"))
        self.assertLess(main.index("s12xet256_hw_init();"), main.index("lincp_init();"))
        self.assertLess(main.index("for (;;)"), main.index("s12xet256_cop_feed();"))

    def test_rails_are_set_data_first(self):
        """PK5, PE2 (and PE3 when the build drives it): the data bit before the direction, so the pin never drives its reset latch value of 0."""
        b = body(slurp(HAL_SRC), "static void io_init(void) {")
        for port, ddr in (("PORTK", "DDRK"), ("PORTE", "DDRE")):
            self.assertLess(b.index("S12XE_%s = " % port), b.index("S12XE_%s = " % ddr), port)
        pe3 = b[b.index("#ifdef BOARD_PE3_DRIVE_HIGH"):]
        self.assertLess(pe3.index("S12XE_PORTE"), pe3.index("S12XE_DDRE"))

    def test_off_limits_pins_are_never_made_outputs(self):
        """Port T is all inputs (PT1, PT2 share the detector's net; PT6 would hold the companion computer in reset); ECT channels 1 and 2 are never named;
        PAD08 (the loader's DIP1) and PB3 are never written."""
        src = re.sub(r"/\*.*?\*/", "", slurp(HAL_SRC), flags=re.S)
        self.assertEqual(re.findall(r"S12XE_DDRT\s*=\s*([^;]+);", src), ["0"])
        self.assertNotRegex(src, r"\bTC[12]\b|S12XE_DDRB|S12XE_PORTB")
        self.assertNotIn("BOARD_PT0AD0_LOADER_DIP1", src)

    def test_the_entry_clears_ram_around_the_guard_and_the_handshake(self):
        reset = slurp(os.path.join(PORT, "src", "s12xet256_reset.c"))
        asm = reset[reset.index("__asm {"):reset.index("}", reset.index("__asm {"))]
        self.assertEqual(asm.split()[2], "sei", "interrupts are masked first")
        self.assertIn("cpx  #S12XET256_GUARD_START", asm)
        self.assertIn("ldx  #(S12XET256_HANDSHAKE_END + 1)", asm)
        dev = slurp(os.path.join(PORT, "include", "s12xet256_device.h"))
        self.assertRegex(dev, r"S12XET256_HANDSHAKE_START\s+0x37F0U")
        self.assertRegex(dev, r"S12XET256_HANDSHAKE_END\s+0x37FFU")
        self.assertRegex(dev, r"S12XET256_GUARD_START\s+0x37E8U")
        self.assertRegex(dev, r"S12XET256_GUARD_END\s+0x37EFU")


if __name__ == "__main__":
    unittest.main()
