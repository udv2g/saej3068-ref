# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The build-service log checker (tools/cw_check_log.py), on logs of probe P4 kept as fixtures (tests/data) and on synthetic logs."""
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))
import cw_check_log as C  # noqa: E402

BASELINE = {"se": 0, "ev": 0}  # linker-reported writable objects with initialisers, probe P4: 33 / 34 until the 2026-11-21 conversion (lincp_data_init()); zero, keep it


def fixture(role, probe="p4"):
    """probe p4: the stub-HAL image; p5: the whole image with the S12G96 port's real HAL, interrupt routines and main; p6: p5 with the open core's S12 SCI port as the LIN driver (diagnostic lines only)."""
    with open(os.path.join(HERE, "data", "cw_%s_%s_build.log" % (probe, role)), encoding="utf-8") as fh:
        return fh.read()


class LogChecker(unittest.TestCase):
    def test_probe_logs_are_clean_at_the_baseline(self):
        for probe in ("p4", "p5", "p6", "p7"):
            for role, n in BASELINE.items():
                problems, init = C.judge(fixture(role, probe), n)
                self.assertEqual(problems, [], "%s %s" % (probe, role))
                self.assertEqual(len(init), n, "%s %s" % (probe, role))

    def test_the_real_port_adds_no_warning_of_its_own(self):
        """P5 compiles the port's HAL, interrupt wrappers and main; P6 adds the open core's LIN driver (built through our wrapper units): none of
        their lines may appear in a diagnostic. The names they were built under are the project's slots: hardware.c, canbus.c, j1939.c, main.c,
        and in P6 j1939-signals.c and datapage.c (the driver's units). The core's own headers' warnings (lin.h) are known and are not these."""
        for probe in ("p5", "p6", "p7"):
            for role in BASELINE:
                for line in fixture(role, probe).splitlines():
                    self.assertNotRegex(line, r"Sources/(hardware|canbus|j1939|j1939-signals|datapage|main)\.c:\d+: C\d+", "%s %s: %s" % (probe, role, line))

    def test_extract_keeps_only_diagnostics_and_the_result(self):
        raw = ("cwb: job 1 started\ncwbuild: p4 rev x on somewhere\n  WARNING     <nofile>:-1: C1107: L1107: Object _startupData not found\n"
               "  INFORMATION a.c:1: C5703: Parameter 'p' not referenced\ncwbuild: OK -- 0 errors, 1 warnings, 1 informational in 5s\n"
               "  /some/where/Project.abs  (1 bytes)\n\n--- stderr ---\ncwb: still building, 30s\n")
        out = C.extract(raw)
        self.assertEqual(out.splitlines(), ["  WARNING     <nofile>:-1: C1107: L1107: Object _startupData not found",
                                            "  INFORMATION a.c:1: C5703: Parameter 'p' not referenced", "cwbuild: OK -- 0 errors, 1 warnings, 1 informational in 5s"])
        self.assertEqual(C.judge(out, 0)[0], [])

    def test_a_new_initialised_object_is_refused(self):
        text = fixture("se") + '  WARNING     <nofile>:-1: C1981: L1981: No copydown created for initialized object "brand_new". Initialization data lost.\n'
        problems, _ = C.judge(text, BASELINE["se"])
        self.assertTrue(any("brand_new" in p for p in problems))

    def test_errors_and_unknown_warnings_are_refused(self):
        problems, _ = C.judge(fixture("se") + "  ERROR       a.c:3: C1815: x not declared\n", None)
        self.assertTrue(any(p.startswith("error:") for p in problems))
        problems, _ = C.judge(fixture("se") + "  WARNING     a.c:3: C2705: Possible loss of data\n", None)
        self.assertTrue(any("unexpected warning" in p for p in problems))

    def test_a_failed_build_is_refused(self):
        problems, _ = C.judge("cwbuild: FAILED -- 1 errors\n", None)
        self.assertTrue(problems)


if __name__ == "__main__":
    unittest.main()
