# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The glue between this board and the open LIN stack's S12 SCI port (its ports/s12-sci): ports/s12g96/include/s12g96_lin_config.h and
ports/s12g96/src/lin_driver/. The port's own sources are compiled as written (host-target mode: its own switch for register access), so
this shows that the configuration resolves (part, clock, which SCIs, tick), that the driver provides everything the core's port seam needs,
that the interrupt routines it brings have the names the vector list expects, and that it cannot take the console's SCI.
It does not run the engine: the stack's own tests do that on both parts; the run of our layer over the engine is the pair bench (not built).
Skipped without a C compiler and the export of the open LIN stack (open-lincp-stack/, tools/open_stack.py fetch); the patched core is made here."""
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
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
LT = open_stack.stack_dir()
PORT = os.path.join(ROOT, "ports", "s12g96")
GLUE = ["cpu", "engine", "seam", "hal", "isr"]
READY = bool(CC and shutil.which("patch") and not open_stack.problems())


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def gen_dir(role):
    g = os.path.join(ROOT, "host", "build", role, "gen")
    if not os.path.exists(os.path.join(g, "lin_cfg.h")):
        r = run(["sh", os.path.join(ROOT, "tools", "build_host.sh"), role], cwd=ROOT)
        assert r.returncode == 0, r.stderr[-1500:]
    return g


def includes(role):
    return ["-I" + os.path.join(PORT, "include"), "-I" + os.path.join(ROOT, "lincp", "include"),
            "-I" + os.path.join(LT, "ports", "s12-sci", "include"), "-I" + os.path.join(LT, "ports", "common", "engine", "include"),
            "-I" + os.path.join(LT, "ports", "common", "hal"),
            "-I" + os.path.join(LT, "ports", "s12-sci", "src"), "-I" + os.path.join(LT, "ports", "common", "engine", "src"),
            "-I" + gen_dir(role), "-I" + os.path.join(ROOT, "host", "core", "include"), "-I" + os.path.join(ROOT, "host", "core", "coreapi"),
            "-I" + os.path.join(LT, "tests", "stubs"), "-I" + os.path.join(LT, "tests", "ports", "s12-sci", "sim"), "-I" + os.path.join(LT, "tests", "bench")]


def symbols(obj, flags):
    out = run(["nm", flags, obj]).stdout
    return {line.split()[-1].lstrip("_") for line in out.splitlines() if line.strip()}


@unittest.skipUnless(READY, "needs a C compiler, patch and open-lincp-stack/ at the pinned commit")
class Glue(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        open_stack.core(os.path.join(ROOT, "host", "core"))
        cls.tmp = tempfile.mkdtemp(prefix="lindrv-")
        cls.objs = {}
        for role in ("se", "ev"):
            for channels, defs in (("a", ["-DCH_A_ONLY"]), ("ab", [])):
                key = (role, channels)
                cls.objs[key] = []
                for w in GLUE:
                    o = os.path.join(cls.tmp, "%s_%s_%s.o" % (role, channels, w))
                    r = run([CC, "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unknown-pragmas", "-Werror", "-DLINP_TARGET_HOST"] +
                            defs + (["-DEV_CONFIG"] if role == "ev" else []) + includes(role) + ["-c", os.path.join(PORT, "src", "lin_driver", "lin_drv_%s.c" % w), "-o", o])
                    assert r.returncode == 0, "%s %s %s: %s" % (role, channels, w, r.stderr[-1500:])
                    cls.objs[key].append(o)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def defined(self, key):
        d = set()
        for o in self.objs[key]:
            d |= symbols(o, "-gU") if sys.platform == "darwin" else symbols(o, "--defined-only")
        return d

    def test_single_channel_has_the_first_sci_and_the_tick_only(self):
        for role in ("se", "ev"):
            d = self.defined((role, "a"))
            isrs = {s for s in d if s.startswith("LINP_isr_")}
            self.assertEqual(isrs, {"LINP_isr_sci0", "LINP_isr_tick"}, role)

    def test_two_channels_add_the_second_sci_and_never_the_console_s(self):
        for role in ("se", "ev"):
            isrs = {s for s in self.defined((role, "ab")) if s.startswith("LINP_isr_")}
            self.assertEqual(isrs, {"LINP_isr_sci0", "LINP_isr_sci1", "LINP_isr_tick"}, role)
            self.assertNotIn("LINP_isr_sci2", isrs, "SCI2 is the debug console's")

    def test_the_driver_provides_everything_the_core_asks_of_a_port(self):
        """Every LIN_DRV_* function the core's objects call is defined by the driver (the stub of the plain host build is what this replaces)."""
        for role in ("se", "ev"):
            objdir = os.path.join(ROOT, "host", "build", role, "objs")
            if not os.path.isdir(objdir):
                gen_dir(role)
            asked = set()
            for f in sorted(os.listdir(objdir)):
                if f.startswith("core_") and "port_stub" not in f:
                    asked |= {s for s in (symbols(os.path.join(objdir, f), "-u")) if s.startswith("LIN_DRV_")}
            self.assertTrue(asked, "the core's objects were not found")
            self.assertEqual(sorted(asked - self.defined((role, "a"))), [], "%s: seam functions the driver does not define" % role)

    def test_the_vector_list_matches_what_the_port_defines(self):
        with open(os.path.join(PORT, "link", "vectors.json"), encoding="utf-8") as fh:
            v = json.load(fh)
        with open(os.path.join(PORT, "data", "s12g96_device.json"), encoding="utf-8") as fh:
            device = json.load(fh)
        for name in list(v["common"]) + list(v["dual_channel"]):
            self.assertIn(name, device["vectors"], "%s is not a vector of the part" % name)
        self.assertEqual(len(set(v["common"].values()) | set(v["dual_channel"].values())), len(v["common"]) + len(v["dual_channel"]))
        # our own routines are the ones s12g96_isr.c defines; the driver's are the ones its object defines
        with open(os.path.join(PORT, "src", "s12g96_isr.c"), encoding="utf-8") as fh:
            ours = set(re.findall(r"void (s12g96_\w+_isr)\(void\)", fh.read()))
        self.assertEqual({fn for fn in v["common"].values() if fn.startswith("s12g96_")} | {v["default"]}, ours)   # the trap routine is the port's, named by "default"
        self.assertEqual({fn for fn in v["common"].values() if fn.startswith("LINP_")}, {"LINP_isr_sci0", "LINP_isr_tick"})
        self.assertEqual(set(v["dual_channel"].values()), {"LINP_isr_sci1"})

    def test_the_numbers_the_configuration_resolves_to(self):
        """Resolved by the compiler from the board's own divider constants: bus, tick, counts, and the baud divisor the driver will compute."""
        prog = os.path.join(self.tmp, "cfg.c")
        with open(prog, "w", encoding="utf-8") as fh:
            fh.write('#include <stdio.h>\n#include "s12g96_lin_config.h"\n#include "linp_config.h"\n'
                     'int main(void) { printf("%lu %lu %lu %d %d %d %lu\\n", (unsigned long)LINP_BUS_HZ, (unsigned long)LINP_TICK_US, (unsigned long)LINP_TCNT_PER_TICK,'
                     ' LINP_SCI0_ENABLED, LINP_SCI1_ENABLED, LINP_SCI2_ENABLED, (unsigned long)BOARD_COUNTER_HZ); return 0; }\n')
        for defs, sci1 in (([ "-DCH_A_ONLY"], 0), ([], 1)):
            exe = os.path.join(self.tmp, "cfg")
            r = run([CC, "-std=gnu99", "-w", "-DLINP_TARGET_HOST"] + defs + includes("se") + [prog, "-o", exe])
            self.assertEqual(r.returncode, 0, r.stderr[-1500:])
            bus, tick_us, counts, s0, s1, s2, counter_hz = [int(x) for x in run([exe]).stdout.split()]
            self.assertEqual(bus, 24000000)
            self.assertEqual(counter_hz, bus, "the counter the pilot edges are timed with runs at the bus clock")
            self.assertEqual(tick_us, 500)
            self.assertEqual(counts * 1000000 // counter_hz, tick_us, "counts per tick do not make 500 us of the counter")
            self.assertEqual((s0, s1, s2), (1, sci1, 0))
            divisor = round(bus / (16 * 19200.0))
            error = abs(bus / (16.0 * divisor) - 19200.0) / 19200.0
            self.assertLess(error, 0.005, "the baud divisor %d misses 19200 bit/s by %.2f %%" % (divisor, 100 * error))

    def test_the_tick_and_the_pilot_window_cannot_share_a_timer_channel(self):
        """A copy of the configuration header with the tick moved to the pilot window's channel must not compile (the real one does)."""
        with open(os.path.join(PORT, "include", "s12g96_lin_config.h"), encoding="utf-8") as fh:
            text = fh.read()
        self.assertIn("#define LINP_TICK_TIM_CH 0U", text)
        d = os.path.join(self.tmp, "clash")
        os.makedirs(d)
        with open(os.path.join(d, "s12g96_lin_config.h"), "w", encoding="utf-8") as fh:
            fh.write(text.replace("#define LINP_TICK_TIM_CH 0U", "#define LINP_TICK_TIM_CH 1U"))
        unit = os.path.join(self.tmp, "clash.c")
        with open(unit, "w", encoding="utf-8") as fh:
            fh.write('#include "s12g96_lin_config.h"\nint x;\n')
        flags = ["-std=gnu99", "-fsyntax-only", "-DCH_A_ONLY"]
        self.assertEqual(run([CC] + flags + includes("se") + [unit]).returncode, 0, "the real configuration should compile")
        self.assertNotEqual(run([CC] + flags + ["-I" + d] + includes("se") + [unit]).returncode, 0, "a tick on the pilot window's channel compiled")

    def test_the_counters_map_to_the_seam_s_structure_field_by_field(self):
        """hal_lin_diag_get() over a stand-in LINP_DiagGet that gives every counter its own value: each seam field must carry the right one."""
        prog = os.path.join(self.tmp, "diag_main.c")
        with open(prog, "w", encoding="utf-8") as fh:
            fh.write(r'''#include <stdio.h>
#include <string.h>
#include "s12g96_lin_config.h"
#include "hal.h"
#include "linp_diag.h"
uint16_t port_tick_run_max = 77, port_tick_run_max_op = 78;
unsigned char LINP_DiagGet(unsigned char sci, linp_diag_t *out) {
    memset(out, 0, sizeof *out);
    if (sci > 1) return 1;
    out->sci = sci; out->enabled = 1; out->node_state = (linp_u8)(40 + sci); out->tick = (linp_u16)(1000 + sci);
    out->xg.brk = 100000UL + sci; out->xg.rx_ok = 200000UL; out->xg.tx_ok = 300000UL;
    out->xg.fe = 11; out->xg.ovr = 12; out->xg.nf = 13; out->xg.csum = 14; out->xg.rdbk = 15; out->xg.berr = 16; out->xg.hdr = 17; out->xg.shrt = 18; out->xg.wake = 19;
    out->tick_merged = 21; out->tick_lost = 22; out->xg.thr_max = 31; out->xg.dec_max = 32;
    return 0;
}
int main(void) {
    hal_lin_diag_t d; int bad = 0;
    memset(&d, 0xAA, sizeof d);
    if (!hal_lin_diag_get(0, &d)) return 2;
    bad += d.brk != 100000UL || d.rx_ok != 200000UL || d.tx_ok != 300000UL || d.tick != 1000 || d.fe != 11 || d.ovr != 12 || d.nf != 13 || d.csum != 14 ||
           d.rdbk != 15 || d.berr != 16 || d.hdr != 17 || d.shrt != 18 || d.wake != 19 || d.tick_merged != 21 || d.tick_lost != 22 || d.thr_max != 31 ||
           d.dec_max != 32 || d.node_state != 40 || d.tick_run_max != 77 || d.tick_run_max_op != 78;
    if (!hal_lin_diag_get(1, &d) || d.brk != 100001UL || d.tick != 1001 || d.node_state != 41) bad += 100;      /* interface B is SCI1 */
    if (hal_lin_diag_get(2, &d)) bad += 1000;                                                                    /* only two interfaces */
    printf("%d\n", bad);
    return bad != 0;
}
''')
        exe = os.path.join(self.tmp, "diag")
        r = run([CC, "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Werror", "-DLINP_TARGET_HOST", "-DCH_A_ONLY"] + includes("se") +
                [prog, os.path.join(PORT, "src", "lin_driver", "hal_lin_diag.c"), "-o", exe])
        self.assertEqual(r.returncode, 0, r.stderr[-2000:])
        r = run([exe])
        self.assertEqual(r.returncode, 0, "mapping errors (decimal digits say which): " + r.stdout)

    def test_nothing_of_the_open_core_s_port_is_edited(self):
        """The wrappers only include; every driver file of this board is tiny and names the port's file it wraps."""
        for w in GLUE:
            with open(os.path.join(PORT, "src", "lin_driver", "lin_drv_%s.c" % w), encoding="utf-8") as fh:
                code = [l for l in fh.read().splitlines() if l.strip() and not l.lstrip().startswith(("/*", "*", "//"))]
            self.assertEqual(code, ['#include "s12g96_lin_config.h"', '#include "linp_%s_s12sci.c"' % w])


if __name__ == "__main__":
    unittest.main()
