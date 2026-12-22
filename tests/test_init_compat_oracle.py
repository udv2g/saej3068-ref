# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The Initialization compatibility oracle (oracle/init_compat.py) says what J3068 9.6.2.3 and 9.6.3.1 say, on the corners of each condition."""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "oracle"))
import init_compat as C  # noqa: E402

SE = dict(ln=1200, ll=2080, freq=2, max=(48, 48, 48))
EV = dict(max_ln=2770, min_ln=1200, max_ll=4800, min_ll=2080, freqs=3, min=(0, 0, 0))


class InitCompat(unittest.TestCase):
    def ev(self, **kw):
        d = dict(EV)
        d.update(kw)
        return d

    def test_nominal(self):
        self.assertTrue(C.se_accepts(SE, EV))
        self.assertTrue(C.ev_accepts(SE, EV, 32))

    def test_voltage_corners(self):
        self.assertTrue(C.se_accepts(SE, self.ev(min_ln=1200)))
        self.assertFalse(C.se_accepts(SE, self.ev(min_ln=1201)))
        self.assertTrue(C.se_accepts(SE, self.ev(max_ln=1200)))
        self.assertFalse(C.se_accepts(SE, self.ev(max_ln=1199)))
        self.assertFalse(C.se_accepts(SE, self.ev(min_ll=2081)))
        self.assertTrue(C.se_accepts(SE, self.ev(max_ll=2080)))
        self.assertFalse(C.se_accepts(SE, self.ev(max_ll=2079)))

    def test_not_available_voltages(self):
        na = C.NA16
        self.assertTrue(C.se_accepts(SE, self.ev(max_ll=na, min_ll=na)))                    # line-neutral values are valid on both sides
        self.assertFalse(C.se_accepts(SE, self.ev(max_ln=na, min_ln=na, max_ll=na, min_ll=na)))   # no pair of valid values at all
        self.assertTrue(C.se_accepts(dict(SE, ll=na), self.ev(max_ll=300, min_ll=200)))     # either side Not Available passes the comparison

    def test_frequency(self):
        self.assertTrue(C.se_accepts(SE, self.ev(freqs=2)))
        self.assertFalse(C.se_accepts(SE, self.ev(freqs=1)))
        self.assertFalse(C.se_accepts(SE, self.ev(freqs=4)))

    def test_currents(self):
        self.assertTrue(C.se_accepts(SE, self.ev(min=(48, 48, 48))))
        self.assertFalse(C.se_accepts(SE, self.ev(min=(49, 0, 0))))
        self.assertTrue(C.se_accepts(dict(SE, max=(48, 0, 0)), self.ev(min=(48, 60, 60))))   # contacts the SE does not provide are not compared
        self.assertTrue(C.se_accepts(SE, self.ev(min=(C.NA8, C.NA8, C.NA8))))

    def test_cord_rating_is_an_ev_condition(self):
        ev = self.ev(min=(40, 40, 40))
        self.assertTrue(C.se_accepts(SE, ev))
        self.assertFalse(C.ev_accepts(SE, ev, 32))
        self.assertTrue(C.ev_accepts(SE, ev, 63))


if __name__ == "__main__":
    unittest.main()
