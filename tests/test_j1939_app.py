# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The whole J1939 interface (j1939/) on a CAN bus in software: the messages the inlet sends (j1939_tx.c), the VIN and the long broadcast it comes in
(j1939_vin.c, j1939_transport.c), and random runs of four units in which the rules are checked every millisecond. The scenarios are in
tests/j1939/test_j1939_app.c. The functions of lincp_vehicle.h are simulated.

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

UNITS = [["-DCH_A_ONLY"], ["-DCH_A_ONLY"], [], ["-DCH_A_ONLY", "-DUNIT_WITH_RX", "-DJ1939_VIN=J1939_VIN_FULL"],
         ["-DCH_A_ONLY", "-DUNIT_WITH_RX", "-DJ1939_VIN=J1939_VIN_NONE", "-DJ1939_SEND_ENERGY_SOURCE=0", "-DJ1939_CONTROLLER_SA=39"]]
SCENARIOS = """messages contents limit_changes energy_changes requests_are_answered full_buffers old_limits_are_taken_back drop_is_out_at_once
    lost_messages_are_made_again listening_charger bus_gone_for_61_s bus_gone_for_10_minutes bus_back_at_the_last_moment
    bus_gone_without_supply supply_ends_while_alone supply_ends_unheard supply_wakes_the_vehicle connector_starts plug_in_without_proximity
    pilot_drops_out flickering_connector two_inlets_share slow_main_loop flood_of_requests left_out new_address equal_names
    equal_names_on_a_live_bus claims_echoed_by_a_gateway look_finds_the_other look_while_off_the_bus look_after_a_quiet_time
    look_finds_nobody look_ends_with_one_sign look_at_one_inlet look_at_a_start look_begins_again look_while_the_bus_is_gone
    look_finds_another_address twin_restarts starts_around_a_message equal_names_until_quiet equal_name_at_inlet_b vin_in_packets
    vin_of_201_bytes vin_in_one_frame vin_ends vin_with_bad_packets vin_and_health_from_two_units health_of_a_vehicle_that_wakes_late health_of_a_vehicle_just_asleep
    vin_from_two_units
    vin_between_other_packets vin_beside_useless_answers
    vin_beside_useless_answers_two_inlets vin_wanted_on_and_off vin_only_useless_answers vin_never_comes vin_while_the_bus_goes vin_sessions
    vin_for_two_inlets""".split()
# each number is a seed and the units' clock at the start; half of them wrap during the run
SEEDS = [1000 * n + 7 for n in range(1, 13)] + [0x100000000 - 19001 * n for n in range(1, 13)]
SEEDS += [2531234303, 2607363957, 2376255254]    # a unit without a VIN and one that loses packets once took turns, and the VIN was not found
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
