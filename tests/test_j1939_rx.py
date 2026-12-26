# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The vehicle's messages (j1939/j1939_rx.c) by themselves: every field from its bytes, the numbers that are none, how long a value lives, one sender at a time, the charger's current, consent and wish.
The program is tests/j1939/test_j1939_rx.c; the mutations show that it sees what it is for.

    python3 -I -m unittest discover -s tests -p "test_j1939_rx.py"
"""
import os
import shutil
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
FLAGS = ["-std=c99", "-Wall", "-Wextra", "-Werror", "-Wdeclaration-after-statement", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
REQD = "-DJ1939_REQD_FOR_CHARGE"
BUILDS = [["-DCH_A_ONLY"], ["-DCH_A_ONLY", REQD], ["-DCH_A_ONLY", REQD, "-DJ1939_WISH_USES_MODE=0"], ["-DJ1939_CHARGER_SA_B=74", REQD]]
CLOCKS = (0, 0x100000000 - 40000, 0x100000000 - 1200, 65536 - 500)
MUTATIONS = [
    ("lin16(data, len, 7);", "lin16(data, len, 5);", "350 V, 100 A"),
    ("if (rx[ch].source[row] != 0U && rx[ch].source[row] != from) return;", "", "two units alternate"),
    ("  if (values != NULL) {\n", "  if (values == NULL && rx[ch].source[row] == 0U) { rx[ch].source[row] = from; } else if (values != NULL) {\n", "keeps out one that has the value"),
    ("if (source == charger_of(ch)) current_message", "if (source != 254U || source == charger_of(ch)) current_message", "another unit's current counts"),
    ("#define CONTROL_TIME         2500U", "#define CONTROL_TIME         3500U", "2.5 s after the last yes"),
    ("  if (rx[ch].vetoed && over(ch, FRESH_VETO, &rx[ch].veto_last, CONTROL_TIME)) rx[ch].vetoed = false;", "  rx[ch].vetoed = (bool)(!over(ch, FRESH_VETO, &rx[ch].veto_last, CONTROL_TIME));", "the veto is back"),
    ("(bool)(yes && !rx[ch].vetoed)", "yes", "a veto of another unit"),
    ("    forget(ch, HEALTH_ROW); ", "    ", "kept after the session"),
    (" && !lincp_ev_vin_wanted(ch)", "", "while the VIN is wanted"),
    ("if (rx[ch].supply_steady && !", "if (!", "before the session has lasted"),
    ("    rx[ch].supply_steady = false;\n", "", "sessions of 0.3 s"),
    ("if (j1939_net_request_time(ch, PGN_HEALTH, &when)) {", "(void)when; {", "never sent, and not asked"),
    ("rx[ch].health_asks >= HEALTH_ASKS", "rx[ch].health_asks >= 1U", "requests in minute 2"),
    (" || rx[ch].health_asks >= HEALTH_ASKS", "", "requests in minute 6"),
    ("|| rx[ch].mode == MODE_NOT_SAID", "", "consent 1, mode 15"),
    ("(uint8_t)((b <= 4U || b == 14U) ? b : 15U)", "b", "6.1.49"),
    ("  if (rx[ch].fresh & kind) {\n    *since = now16;\n    return false;\n  }\n", "  if (rx[ch].fresh & kind) *since = (uint16_t)(now16 - 5000U);\n", "a slow pass"),
]


@unittest.skipUnless(CC, "needs a C compiler")
class J1939Rx(unittest.TestCase):
    def build(self, tmp, options, mutation=None):
        source = os.path.join(ROOT, "j1939", "j1939_rx.c")
        if mutation:
            with open(source, encoding="utf-8") as fh:
                text = fh.read()
            self.assertEqual(text.count(mutation[0]), 1, "the text to change must occur once: %r" % mutation[0])
            source = os.path.join(tmp, "j1939_rx.c")
            with open(source, "w", encoding="utf-8") as fh:
                fh.write(text.replace(mutation[0], mutation[1]))
        exe = os.path.join(tmp, "rx")
        r = subprocess.run([CC] + FLAGS + ["-I" + os.path.join(ROOT, "lincp", "include"), "-I" + os.path.join(ROOT, "j1939"), "-DEV_CONFIG", "-DJ1939_ENABLE", "-DJ1939_MANUFACTURER_CODE=0x555"] + options +
                           [source, os.path.join(ROOT, "j1939", "j1939_codec.c"), os.path.join(HERE, "j1939", "test_j1939_rx.c"), "-o", exe], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr[-2500:])
        return exe

    def test_messages(self):
        for options in BUILDS:
            with tempfile.TemporaryDirectory() as tmp:
                exe = self.build(tmp, options)
                for clock in CLOCKS:
                    with self.subTest(options=options, clock=clock):
                        r = subprocess.run([exe, str(clock)], capture_output=True, text=True, timeout=120)
                        self.assertEqual(r.returncode, 0, (r.stdout + r.stderr)[-2500:])

    def test_the_mutations_are_seen(self):
        for m in MUTATIONS:
            with self.subTest(mutation=m[0]), tempfile.TemporaryDirectory() as tmp:
                r = subprocess.run([self.build(tmp, BUILDS[1], m), "0"], capture_output=True, text=True, timeout=120)
                self.assertNotEqual(r.returncode, 0, "not seen")
                self.assertIn(m[2], r.stdout)


if __name__ == "__main__":
    unittest.main()
