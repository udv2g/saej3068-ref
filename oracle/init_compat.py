# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Wire-fact oracle, part 3: when are the EV and the SE compatible at the end of Initialization?

Typed by hand from J3068 SEP2024 clauses 9.6.2.3 (the SE's check) and 9.6.3.1 (the EV's check): the two lists of conditions are the same, except for the last
current condition (the EV also compares its smallest current with the rating its cord's proximity circuit shows, for couplers with current coding; the SE's
comparison with its own socket-outlet code is for socket-outlet EVSE only and is not modelled here). Voltages are in 0.1 V and 16 bits, currents in A and 8 bits;
FFFF and FF are Not Available. The frequency of the SE is a code (1 50 Hz, 2 60 Hz, 4 400 Hz) and the frequencies of the EV a sum of such codes.
"""
NA16 = 0xFFFF
NA8 = 0xFF


def _valid(v):
    return v != NA16


def _le_or_na(a, b):
    return a <= b or a == NA16 or b == NA16


def voltage_ok(se_ln, se_ll, ev_max_ln, ev_min_ln, ev_max_ll, ev_min_ll):
    return (((_valid(se_ln) and _valid(ev_max_ln)) or (_valid(se_ll) and _valid(ev_max_ll)))
            and _le_or_na(se_ln, ev_max_ln) and _le_or_na(ev_min_ln, se_ln)
            and _le_or_na(se_ll, ev_max_ll) and _le_or_na(ev_min_ll, se_ll))


def current_ok(se_max, ev_min):
    """se_max, ev_min: the three line currents (L1, L2, L3)."""
    ok = se_max[0] >= ev_min[0] or ev_min[0] == NA8
    for k in (1, 2):
        ok = ok and (se_max[k] >= ev_min[k] or se_max[k] == 0 or ev_min[k] == NA8)
    return ok


def frequency_ok(se_freq, ev_freqs):
    return (se_freq & ev_freqs) != 0


def se_accepts(se, ev):
    """9.6.2.3. se: dict ln, ll, freq, max (3 currents); ev: dict max_ln, min_ln, max_ll, min_ll, freqs, min (3 currents)."""
    return (voltage_ok(se["ln"], se["ll"], ev["max_ln"], ev["min_ln"], ev["max_ll"], ev["min_ll"]) and current_ok(se["max"], ev["min"]) and frequency_ok(se["freq"], ev["freqs"]))


def coding_limit(r6_amps, types_allow_more=False, two_wire=False):
    """J3068 Table 10, 5.5.2.9, 9.7.3.4: the current a cord's coding limits the EV to. The 63 A resistor is 70 A on two wires. The 32 A and 63 A (70 A) codings
    say "or higher if permitted by LIN signals": with connection types that rule out an EV cable assembly and a dumb adapter they limit nothing (None)."""
    if r6_amps is None or (types_allow_more and r6_amps in (32, 63)):
        return None
    return 70 if (r6_amps == 63 and two_wire) else r6_amps


def ev_accepts(se, ev, r6_amps=None, types_allow_more=False, two_wire=False):
    """9.6.3.1: the same conditions, and, with a current-coded cord, EvMinCurrentX not above what the coding allows (coding_limit)."""
    ok = se_accepts(se, ev)
    lim = coding_limit(r6_amps, types_allow_more, two_wire)
    if lim is not None:
        ok = ok and all(c <= lim or c == NA8 for c in ev["min"])
    return ok
