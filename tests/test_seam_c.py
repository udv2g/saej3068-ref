# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The C-level checks of tests/host/test_seam.c, in both roles: lincp/ on the host port, called directly (tools/build_host.sh builds it).

    python3 -I -m unittest discover -s tests -p "test_seam_c.py"
"""
import os
import re
import shutil
import subprocess
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
READY = bool(shutil.which("cc") and shutil.which("patch") and shutil.which("sh") and not open_stack.problems())


@unittest.skipUnless(READY, "needs a C compiler, patch and the open LIN stack (tools/open_stack.py fetch)")
class SeamC(unittest.TestCase):
    def test_both_roles(self):
        for role in ("se", "ev"):
            with self.subTest(role=role):
                r = subprocess.run(["sh", os.path.join("tools", "build_host.sh"), role], cwd=ROOT, capture_output=True, text=True)
                self.assertEqual(r.returncode, 0, r.stderr[-1500:])
                r = subprocess.run([os.path.join(ROOT, "host", "build", role, "test_seam")], capture_output=True, text=True)
                self.assertEqual(r.returncode, 0, r.stdout[-1500:] + r.stderr[-1500:])
                self.assertRegex(r.stdout, re.compile(r"\b[1-9]\d* checks, 0 failures"))


@unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
class PwmIsNotReady(unittest.TestCase):
    """PWM charging is not ready for use: config.h refuses PWM_CHARGE_ENABLE without the second switch that says "test bench"."""

    def compile_config(self, *switches):
        return subprocess.run(["cc", "-fsyntax-only", "-x", "c", "-DSE_CONFIG", "-I", os.path.join(ROOT, "lincp", "include")] + ["-D" + d for d in switches] + ["-"],
                              input='#include "config.h"\n', capture_output=True, text=True)

    def test_the_second_switch(self):
        self.assertEqual(self.compile_config().returncode, 0, "the default")
        r = self.compile_config("PWM_CHARGE_ENABLE")
        self.assertNotEqual(r.returncode, 0, "PWM_CHARGE_ENABLE alone builds")
        self.assertIn("not ready for use", r.stderr)
        self.assertEqual(self.compile_config("PWM_CHARGE_ENABLE", "PWM_FOR_BENCH_TESTS_ONLY").returncode, 0, "both switches")


if __name__ == "__main__":
    unittest.main()
