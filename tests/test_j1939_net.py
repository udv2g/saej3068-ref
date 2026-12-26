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
HEADERS = ["lincp/include/hal_can.h", "j1939/j1939_codec.h", "j1939/j1939_net.h", "j1939/j1939_rx.h", "j1939/j1939_tx.h"]
UNITS = [["-DCH_A_ONLY"], ["-DCH_A_ONLY"], [], ["-DCH_A_ONLY", "-DUNIT_WITH_STUBS"], ["-DCH_A_ONLY", "-DJ1939_CAN=1"]]
# the units' clock at the start: a plain one, and wraps after 0.1 s, 0.4 s, 2 s, 30 s, 61 s and 90 s
CLOCKS = [0] + [0x100000000 - ms for ms in (1, 100, 400, 2000, 30000, 61000, 90000)]
SCENARIOS = """claim claim_lost claim_skips_taken claim_won claim_lost_with_frames_waiting claim_equal_names same_instant_alone same_instant_on_a_live_bus
    all_addresses_taken no_address_waits request_for_the_claim refusal no_refusal_in_the_silence refusal_too_late own_request alone_for_60_s start_reasons
    plug_in_while_sending first_acknowledgment first_frame_after_it other_pass_rates frame_before_acknowledgment quiet quiet_keeps_the_address bus_off bus_broken
    bus_errors full_buffers lost_and_repeated_frames counters_wrap received_frames two_inlets two_inlets_one_loses placeholders filters_let_the_messages_in short_frames_are_ignored
    coarse_filters bad_controller_calls two_controllers j1939_on_controller_1 product_with_its_own_reader no_can no_such_inlet""".split()


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise AssertionError("failed: %s\n%s%s" % (" ".join(cmd[:4]), r.stdout[-800:], r.stderr[-3000:]))
    return r


def functions(root):
    """The functions the headers of j1939/ and hal_can.h declare."""
    names = set()
    for h in HEADERS:
        with open(os.path.join(root, h), encoding="utf-8") as fh:
            text = re.sub(r"/\*.*?\*/", " ", fh.read(), flags=re.S)
        names |= set(re.findall(r"\b((?:j1939|hal_can)_\w+)\s*\(", text))
    return sorted(names)


def build(work, root=ROOT):
    """work/test_net from the sources of the tree at root (tests/ may give another one, to break the code on purpose)."""
    bus = os.path.join(root, "tests", "j1939")
    common = FLAGS + ["-I" + os.path.join(root, d) for d in ("lincp/include", "j1939", "tests/j1939")]
    names = functions(root)
    objects = []
    for n, options in enumerate(UNITS):
        header = os.path.join(work, "unit_%d.h" % n)
        with open(header, "w", encoding="utf-8") as fh:
            fh.write("".join("#define %s u%d_%s\n" % (f, n, f) for f in names))
        sources = ["j1939/j1939_codec.c", "j1939/j1939_net.c", "ports/host/hal_can_host.c", "tests/j1939/j1939_unit.c"]
        if "-DUNIT_WITH_STUBS" in options:
            sources += ["j1939/j1939_rx_stub.c", "j1939/j1939_tx_stub.c"]
        for s in sources:
            o = os.path.join(work, "u%d_%s.o" % (n, os.path.basename(s)))
            run([CC] + common + ["-include", header, "-DEV_CONFIG", "-DJ1939_ENABLE", "-DJ1939_MANUFACTURER_CODE=" + MANUFACTURER,
                                 "-DHAL_CAN_HOST_NODE=%d" % n, "-DUNIT_TABLE=unit_%d" % n] + options + ["-c", os.path.join(root, s), "-o", o])
            objects.append(o)
    exe = os.path.join(work, "test_net")
    run([CC] + common + [os.path.join(bus, "can_bus.c"), os.path.join(bus, "test_j1939_net.c")] + objects + ["-o", exe])
    return exe


@unittest.skipUnless(CC, "needs a C compiler")
class J1939Net(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="j1939net-")
        try:
            cls.exe = build(cls.tmp)
        except BaseException:
            shutil.rmtree(cls.tmp, True)
            raise

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def test_the_list_is_complete(self):
        self.assertEqual(run([self.exe, "list"]).stdout.split(), SCENARIOS)


def scenario_test(name):
    def test(self):
        for clock in CLOCKS:
            with self.subTest(clock=clock):
                r = subprocess.run([self.exe, name, str(clock)], capture_output=True, text=True, timeout=300)
                self.assertEqual(r.returncode, 0, (r.stdout + r.stderr)[-3000:])
                self.assertRegex(r.stdout, r" [1-9]\d* checks, 0 failures")
    return test


for _name in SCENARIOS:
    setattr(J1939Net, "test_" + _name, scenario_test(_name))


if __name__ == "__main__":
    unittest.main()
