# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The inlet as a unit on the vehicle's J1939 bus (j1939/j1939_net.c), on a CAN bus in software (tests/j1939/can_bus.c): address claim, requests and
refusals, when sending starts and stops, and the faults of a bus. The scenarios are in tests/j1939/test_j1939_net.c.

    python3 -I -m unittest discover -s tests -p "test_j1939_net.py"

Several units run in one process. Each is compiled from the same sources, with its functions renamed by a header made here. Every scenario also runs
with the units' millisecond counter wrapping at several moments of it.
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
MANUFACTURER = "0x555"      # any 11 bits; it stands for nobody
FLAGS = ["-std=gnu99", "-Wall", "-Wextra", "-Werror", "-Wdeclaration-after-statement", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
INCLUDES = ["lincp/include", "j1939", "tests/j1939"]
NET_UNITS = [["-DUNIT_NET_ONLY"] + o for o in (["-DCH_A_ONLY"], ["-DCH_A_ONLY"], [], ["-DCH_A_ONLY"], ["-DCH_A_ONLY", "-DJ1939_CAN=1"])]
# the units' clock at the start: a plain one, and wraps after 0.1 s, 0.4 s, 2 s, 30 s, 61 s and 75 s
CLOCKS = [0] + [0x100000000 - ms for ms in (1, 100, 400, 2000, 30000, 61000, 75000)]
SCENARIOS = """claim claim_lost claim_skips_taken claim_won claim_lost_with_frames_waiting claim_lost_with_a_frame_on_the_wire claim_lost_late_in_a_pass silence_is_250_ms claim_equal_names message_from_our_address same_instant_alone same_instant_on_a_live_bus
    all_addresses_taken no_address_waits request_for_the_claim refusal no_refusal_in_the_silence refusal_too_late own_request long_message long_message_wrong
    long_message_from_the_unit_asked long_message_gives_way session_with_us alone_for_60_s start_reasons
    plug_in_while_sending first_acknowledgment first_frame_after_it other_pass_rates frame_before_acknowledgment quiet quiet_keeps_the_address bus_off bus_broken
    bus_errors full_buffers lost_and_repeated_frames counters_wrap received_frames two_inlets two_inlets_one_loses filters_let_the_messages_in short_frames_are_ignored
    coarse_filters bad_controller_calls two_controllers j1939_on_controller_1 product_with_its_own_reader no_can no_such_inlet""".split()


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise AssertionError("failed: %s\n%s%s" % (" ".join(cmd[:4]), r.stdout[-800:], r.stderr[-3000:]))
    return r


def functions(root):
    """The functions that j1939/ defines or calls outside itself: those its headers, hal_can.h, lincp_vehicle.h and lincp.h declare."""
    headers = [os.path.join(root, "j1939", f) for f in sorted(os.listdir(os.path.join(root, "j1939"))) if f.endswith(".h")]
    headers += [os.path.join(root, "lincp", "include", f) for f in ("hal_can.h", "lincp_vehicle.h", "lincp.h")]
    names = set()
    for h in headers:
        with open(h, encoding="utf-8") as fh:
            text = re.sub(r"/\*.*?\*/", " ", fh.read(), flags=re.S)
        names |= set(re.findall(r"\b((?:j1939|hal_can|lincp_ev)_\w+)\s*\(", text)) | set(re.findall(r"\b(j1939_(?:init|step))\b", text))
    return sorted(names)


def build(work, units, scenarios, root=ROOT):
    """work/NAME from tests/j1939/NAME.c (`scenarios`), one copy of j1939/ per entry of `units` (its options), and the sources of the tree at root;
    tests may give another root, to break the code on purpose."""
    bus = os.path.join(root, "tests", "j1939")
    common = FLAGS + ["-I" + os.path.join(root, d) for d in INCLUDES]
    names = functions(root)
    objects = []
    for n, options in enumerate(units):
        header = os.path.join(work, "unit_%d.h" % n)
        with open(header, "w", encoding="utf-8") as fh:
            fh.write("".join("#define %s u%d_%s\n" % (f, n, f) for f in names))
        sources = ["j1939/j1939_codec.c", "j1939/j1939_net.c", "j1939/j1939_transport.c", "ports/host/hal_can_host.c", "tests/j1939/j1939_unit.c"]
        if "-DUNIT_NET_ONLY" not in options:
            sources += ["j1939/j1939.c", "j1939/j1939_tx.c", "j1939/j1939_vin.c"]
        if "-DUNIT_WITH_RX" in options:
            sources += ["j1939/j1939_rx.c"]
        for s in sources:
            o = os.path.join(work, "u%d_%s.o" % (n, os.path.basename(s)))
            run([CC] + common + ["-include", header, "-DEV_CONFIG", "-DJ1939_ENABLE", "-DJ1939_MANUFACTURER_CODE=" + MANUFACTURER, "-DJ1939_CHARGER_SA_B=74",
                                 "-DHAL_CAN_HOST_NODE=%d" % n, "-DUNIT_TABLE=unit_%d" % n] + options + ["-c", os.path.join(root, s), "-o", o])
            objects.append(o)
    exe = os.path.join(work, scenarios)
    run([CC] + common + [os.path.join(bus, f) for f in ("can_bus.c", "world.c", scenarios + ".c")] + objects + ["-o", exe])
    return exe


@unittest.skipUnless(CC, "needs a C compiler")
class J1939Net(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="j1939net-")
        try:
            cls.exe = build(cls.tmp, NET_UNITS, "test_j1939_net")
        except BaseException:
            shutil.rmtree(cls.tmp, True)
            raise

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def test_the_list_is_complete(self):
        self.assertEqual(run([self.exe, "list"]).stdout.split(), SCENARIOS)


LONG = {"claim_lost_late_in_a_pass"}      # thousands of short runs, which begin at every phase of a millisecond: two clocks are enough


def scenario_test(name):
    def test(self):
        for clock in CLOCKS[:4:3] if name in LONG else CLOCKS:
            with self.subTest(clock=clock):
                r = subprocess.run([self.exe, name, str(clock)], capture_output=True, text=True, timeout=300)
                self.assertEqual(r.returncode, 0, (r.stdout + r.stderr)[-3000:])
                self.assertRegex(r.stdout, r" [1-9]\d* checks, 0 failures")
    return test


for _name in SCENARIOS:
    setattr(J1939Net, "test_" + _name, scenario_test(_name))


if __name__ == "__main__":
    unittest.main()
