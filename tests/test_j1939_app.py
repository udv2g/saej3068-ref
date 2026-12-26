# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The whole J1939 interface (j1939/) on a CAN bus in software: the messages the inlet sends (j1939_tx.c), and random
runs of four units in which the rules are checked every millisecond. The scenarios are in
tests/j1939/test_j1939_app.c. What lincp_vehicle.h gives is simulated.

    python3 -I -m unittest discover -s tests -p "test_j1939_app.py"
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from test_j1939_net import CC, CLOCKS, build, run  # noqa: E402

UNITS = [["-DCH_A_ONLY"], ["-DCH_A_ONLY"], [], ["-DCH_A_ONLY", "-DUNIT_WITH_STUBS"],
         ["-DCH_A_ONLY", "-DUNIT_WITH_STUBS", "-DJ1939_SEND_ENERGY_SOURCE=0", "-DJ1939_CONTROLLER_SA=39"]]
SCENARIOS = """messages contents limit_changes energy_changes requests_are_answered full_buffers old_limits_are_taken_back lost_messages_are_made_again
    listening_charger supply_ends_unheard supply_wakes_the_vehicle connector_starts two_inlets_share slow_main_loop flood_of_requests left_out new_address
   """.split()
# each number is a seed and the units' clock at the start; half of them wrap during the run
SEEDS = [1000 * n + 7 for n in range(1, 13)] + [0x100000000 - 19001 * n for n in range(1, 13)]
GROUPS = 6


@unittest.skipUnless(CC, "needs a C compiler")
class J1939App(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="j1939app-")
        try:
            cls.exe = build(cls.tmp, UNITS, "test_j1939_app")
        except BaseException:
            shutil.rmtree(cls.tmp, True)
            raise

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def scenario(self, name, clocks):
        for clock in clocks:
            with self.subTest(clock=clock):
                r = subprocess.run([self.exe, name, str(clock)], capture_output=True, text=True, timeout=300)
                self.assertEqual(r.returncode, 0, (r.stdout + r.stderr)[-3000:])
                self.assertRegex(r.stdout, r" [1-9]\d* checks, 0 failures")

    def test_the_list_is_complete(self):
        self.assertEqual(run([self.exe, "list"]).stdout.split(), SCENARIOS + ["random_run"])


for _name in SCENARIOS:
    setattr(J1939App, "test_" + _name, lambda self, name=_name: self.scenario(name, CLOCKS))
for _n in range(GROUPS):
    setattr(J1939App, "test_random_run_%d" % (_n + 1), lambda self, n=_n: self.scenario("random_run", SEEDS[n::GROUPS]))


if __name__ == "__main__":
    unittest.main()
