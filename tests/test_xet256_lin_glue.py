# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The glue between the XET256 board and the open LIN stack's S12 SCI port: ports/s12xet256/include/s12xet256_lin_config.h and ports/s12xet256/src/lin_driver/,
as tests/test_lin_driver_glue.py checks the S12G96's: the port's sources compiled as written (host-target mode) with every warning an error, the configuration's
numbers (part, 48 MHz clock, SCI2, the tick against the 24 MHz counter), the routines the vector list names, the counters field by field. The run of the layer
over this glue is the pair bench's PairBenchXet256Driver. Skipped without a C compiler and the export of the open LIN stack."""
import json
import os
import re
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from test_lin_driver_glue import CC, GLUE, LT, READY, gen_dir, run, symbols  # noqa: E402
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402

PORT = os.path.join(ROOT, "ports", "s12xet256")


def includes(role):
    return ["-I" + os.path.join(PORT, "include"), "-I" + os.path.join(ROOT, "lincp", "include"),
            "-I" + os.path.join(LT, "ports", "s12-sci", "include"), "-I" + os.path.join(LT, "ports", "common", "engine", "include"),
            "-I" + os.path.join(LT, "ports", "common", "hal"),
            "-I" + os.path.join(LT, "ports", "s12-sci", "src"), "-I" + os.path.join(LT, "ports", "common", "engine", "src"),
            "-I" + gen_dir(role), "-I" + os.path.join(ROOT, "host", "core", "include"), "-I" + os.path.join(ROOT, "host", "core", "coreapi"),
            "-I" + os.path.join(LT, "tests", "stubs"), "-I" + os.path.join(LT, "tests", "ports", "s12-sci", "sim"), "-I" + os.path.join(LT, "tests", "bench")]


def read(*parts):
    with open(os.path.join(*parts), encoding="utf-8") as fh:
        return fh.read()


@unittest.skipUnless(READY, "needs a C compiler, patch and open-lincp-stack/ at the pinned commit")
class Xet256Glue(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        open_stack.core(os.path.join(ROOT, "host", "core"))
        cls.tmp = tempfile.mkdtemp(prefix="xetglue-")
        cls.objs = {}
        for role in ("se", "ev"):
            cls.objs[role] = []
            for w in GLUE + ["hal_lin_diag"]:
                src = os.path.join(PORT, "src", "lin_driver", ("lin_drv_%s.c" % w) if w != "hal_lin_diag" else "hal_lin_diag.c")
                o = os.path.join(cls.tmp, "%s_%s.o" % (role, w))
                r = run([CC, "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unknown-pragmas", "-Werror", "-DLINP_TARGET_HOST", "-DCH_A_ONLY"] +
                        (["-DEV_CONFIG"] if role == "ev" else []) + includes(role) + ["-c", src, "-o", o])
                assert r.returncode == 0, "%s %s: %s" % (role, w, r.stderr[-1500:])
                cls.objs[role].append(o)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def defined(self, role):
        d = set()
        for o in self.objs[role]:
            d |= symbols(o, "-gU") if sys.platform == "darwin" else symbols(o, "--defined-only")
        return d

    def test_the_board_s_sci_and_the_tick_only(self):
        for role in ("se", "ev"):
            isrs = {s for s in self.defined(role) if s.startswith("LINP_isr_")}
            self.assertEqual(isrs, {"LINP_isr_sci2", "LINP_isr_tick"}, role)

    def test_the_vector_list_matches_what_the_port_defines(self):
        v = json.loads(read(PORT, "link", "vectors.json"))
        device = json.loads(read(PORT, "data", "s12xet256_device.json"))
        for name in v["common"]:
            self.assertIn(name, device["vectors"])
        ours = set(re.findall(r"void (s12xet256_\w+_isr)\(void\)", read(PORT, "src", "s12xet256_isr.c")))
        self.assertEqual({fn for fn in v["common"].values() if fn.startswith("s12xet256_")} | {v["default"]}, ours)
        self.assertEqual({fn for fn in v["common"].values() if fn.startswith("LINP_")}, {"LINP_isr_sci2", "LINP_isr_tick"})
        self.assertEqual(v["common"]["SCI2"], "LINP_isr_sci2")
        self.assertEqual(v["common"]["PIT_CH0"], "LINP_isr_tick")

    def test_the_numbers_the_configuration_resolves_to(self):
        prog = os.path.join(self.tmp, "cfg.c")
        with open(prog, "w", encoding="utf-8") as fh:
            fh.write('#include <stdio.h>\n#include "s12xet256_lin_config.h"\n#include "linp_config.h"\n'
                     'int main(void) { printf("%lu %lu %lu %d %d %d %lu %d %d\\n", (unsigned long)LINP_BUS_HZ, (unsigned long)LINP_TICK_US, (unsigned long)LINP_TCNT_PER_TICK,'
                     ' LINP_SCI0_ENABLED, LINP_SCI1_ENABLED, LINP_SCI2_ENABLED, (unsigned long)BOARD_COUNTER_HZ, LINP_SCI_IRQ_LEVEL, LINP_BREAK_BITS); return 0; }\n')
        exe = os.path.join(self.tmp, "cfg")
        r = run([CC, "-std=gnu99", "-w", "-DLINP_TARGET_HOST", "-DCH_A_ONLY"] + includes("se") + [prog, "-o", exe])
        self.assertEqual(r.returncode, 0, r.stderr[-1500:])
        bus, tick_us, counts, s0, s1, s2, counter_hz, level, brk = [int(x) for x in run([exe]).stdout.split()]
        self.assertEqual((bus, counter_hz, tick_us, level, brk), (48000000, 24000000, 500, 1, 14))
        self.assertEqual(counts * 1000000 // counter_hz, tick_us, "counts per tick do not make 500 us of the counter")
        self.assertEqual((s0, s1, s2), (0, 0, 1))
        divisor = round(bus / (16 * 19200.0))
        self.assertLess(abs(bus / (16.0 * divisor) - 19200.0) / 19200.0, 0.005)
        r = run([CC, "-std=gnu99", "-fsyntax-only", "-DLINP_TARGET_HOST"] + includes("se") + [prog])
        self.assertNotEqual(r.returncode, 0, "a build with two channels compiled")

    def test_the_counters_map_to_the_seam_s_structure_from_sci2(self):
        prog = os.path.join(self.tmp, "diag_main.c")
        with open(prog, "w", encoding="utf-8") as fh:
            fh.write(r'''#include <stdio.h>
#include <string.h>
#include "s12xet256_lin_config.h"
#include "hal.h"
#include "linp_diag.h"
uint16_t port_tick_run_max = 77, port_tick_run_max_op = 78;
unsigned char LINP_DiagGet(unsigned char sci, linp_diag_t *out) {
    memset(out, 0, sizeof *out);
    if (sci != 2) return 1;
    out->sci = sci; out->enabled = 1; out->node_state = 42; out->tick = 1002;
    out->xg.brk = 100002UL; out->xg.rx_ok = 200000UL; out->xg.tx_ok = 300000UL;
    out->xg.fe = 11; out->xg.ovr = 12; out->xg.nf = 13; out->xg.csum = 14; out->xg.rdbk = 15; out->xg.berr = 16; out->xg.hdr = 17; out->xg.shrt = 18; out->xg.wake = 19;
    out->tick_merged = 21; out->tick_lost = 22; out->xg.thr_max = 31; out->xg.dec_max = 32;
    return 0;
}
int main(void) {
    hal_lin_diag_t d; int bad = 0;
    memset(&d, 0xAA, sizeof d);
    if (!hal_lin_diag_get(0, &d)) return 2;
    bad += d.brk != 100002UL || d.rx_ok != 200000UL || d.tx_ok != 300000UL || d.tick != 1002 || d.fe != 11 || d.ovr != 12 || d.nf != 13 || d.csum != 14 ||
           d.rdbk != 15 || d.berr != 16 || d.hdr != 17 || d.shrt != 18 || d.wake != 19 || d.tick_merged != 21 || d.tick_lost != 22 || d.thr_max != 31 ||
           d.dec_max != 32 || d.node_state != 42 || d.tick_run_max != 77 || d.tick_run_max_op != 78;
    if (hal_lin_diag_get(1, &d)) bad += 1000;     /* one channel */
    printf("%d\n", bad);
    return bad != 0;
}
''')
        exe = os.path.join(self.tmp, "diag")
        r = run([CC, "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Werror", "-DLINP_TARGET_HOST", "-DCH_A_ONLY"] + includes("se") +
                [prog, os.path.join(PORT, "src", "lin_driver", "hal_lin_diag.c"), "-o", exe])
        self.assertEqual(r.returncode, 0, r.stderr[-2000:])
        r = run([exe])
        self.assertEqual(r.returncode, 0, "mapping errors: " + r.stdout)

    def test_nothing_of_the_open_core_s_port_is_edited(self):
        for w in GLUE:
            code = [l for l in read(PORT, "src", "lin_driver", "lin_drv_%s.c" % w).splitlines() if l.strip() and not l.lstrip().startswith(("/*", "*", "//"))]
            self.assertEqual(code, ['#include "s12xet256_lin_config.h"', '#include "linp_%s_s12sci.c"' % w])


if __name__ == "__main__":
    unittest.main()
