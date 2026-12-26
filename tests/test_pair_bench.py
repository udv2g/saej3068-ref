# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The pair bench: the SE and the EV role of lincp in one process on one virtual LIN bus (tests/pair/, tools/build_pair.py).

Each scenario of tests/pair/pair_main.c runs in its own process (the layer keeps its state in globals). A scenario that carries a `REQ:` tag shows
requirements of the standard; the others describe what the ported layer does. The checks compare with the standard's tables typed in oracle/.

A scenario can show that the layer does something the standard does not allow. Those results are listed in KNOWN_DEVIATIONS with the text of the
check that fails; the test passes while exactly those checks fail and fails when one of them stops failing (a fixed defect must leave the list)
or another check fails. Each entry is an open finding, not a statement that the behaviour is right. The deviations that were fixed on 2026-11-26 left the list;
PairBenchAppliedFixes (run where the workspace's record of those changes is present) takes each fix out again and requires its deviation to come back.

    python3 -I -m unittest discover -s tests -p "test_pair_bench.py"     (from the root of this tree; builds the bench first, about half a minute)
"""
import os
import re
import shutil
import subprocess
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from reqtag import req  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT = os.path.join(ROOT, "host", "build", "pair")
OUT_REAL = os.path.join(ROOT, "host", "build", "pair_real")
OUT_REAL_XET = os.path.join(ROOT, "host", "build", "pair_real_xet256")
EXE = os.environ.get("PAIR_BENCH_EXE") or os.path.join(OUT, "pair_bench")
EXE_REAL = os.path.join(OUT_REAL, "pair_bench")
RESULTS = os.path.join(OUT, "results")
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
SCENARIO_TIMEOUT = 600

# scenario -> the texts of the checks that fail today, and why it matters (one line each: the list of open findings)
KNOWN_DEVIATIONS = {
}

# the two scenarios whose result depends on where in the Op schedule's cycle the silence begins: swept over the cycle (offsets in ms)
CYCLE_SWEEP = {"ev_no_headers_s2_closed": (0, 25, 50, 75, 100, 125, 150, 175), "se_no_responses_contactor_closed": (0, 25, 50, 75, 100, 125, 150, 175)}
TICK_PHASES = ((0, 0), (250, 0), (500, 0), (750, 0), (0, 500), (330, 500), (990, 990))   # (EV phase, SE phase) in us; the bench steps 10 us


def build(real=False, port="s12g96"):
    r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "build_pair.py")] + (["--driver", "real", "--port", port] if real else []), cwd=ROOT,
                       capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError("build_pair.py failed:\n" + (r.stdout + r.stderr)[-3000:])


def setUpModule():
    if not CC:
        raise unittest.SkipTest("no C compiler")
    if not os.path.exists(os.path.join(ROOT, "open-lincp-stack", "tests", "bench", "vbus.c")):
        raise unittest.SkipTest("open-lincp-stack/ (export of the pinned open LIN stack, tools/open_stack.py fetch) is missing")
    if os.environ.get("PAIR_BENCH_EXE") is None:
        build()
    os.makedirs(RESULTS, exist_ok=True)


def run_scenario(name, *args, **kw):
    exe, results = kw.get("exe", EXE), kw.get("results", RESULTS)
    r = subprocess.run([exe, name] + [str(a) for a in args], cwd=ROOT, capture_output=True, text=True, timeout=SCENARIO_TIMEOUT)
    text = r.stdout + r.stderr
    os.makedirs(results, exist_ok=True)
    with open(os.path.join(results, "%s%s.txt" % (name, "".join("_%s" % a for a in args))), "w", encoding="utf-8") as fh:
        fh.write(text)
    return r.returncode, text


def failures_of(text):
    return [l.split(": ", 1)[1] if ": " in l else l for l in text.splitlines() if l.startswith("FAIL ")]


class PairBench(unittest.TestCase):
    """The scenarios on the build with the bus model's own driver functions."""
    exe, results = None, None   # None: the module's EXE and RESULTS

    def check_scenario(self, name, *args):
        code, text = run_scenario(name, *args, exe=self.exe or EXE, results=self.results or RESULTS)
        self.assertNotIn("ERROR: AddressSanitizer", text, text[-3000:])
        self.assertNotIn("runtime error", text, text[-3000:])
        self.assertIn("pair %s:" % name, text, text[-2000:])
        fails = failures_of(text)
        known = KNOWN_DEVIATIONS.get(name, {})
        unexpected = [f for f in fails if not any(k in f for k in known)]
        self.assertEqual(unexpected, [], "unexpected failures in %s:\n%s" % (name, text[-3000:]))
        for k in known:
            self.assertTrue(any(k in f for f in fails), "the known deviation %r of %s did not show: a fixed defect leaves KNOWN_DEVIATIONS" % (k, name))
        return text


def _make(name):
    def test(self):
        self.check_scenario(name)
    test.__name__ = "test_" + name
    return test


# (test name, scenario, arguments)
SCENARIOS = [(n, n, ()) for n in ("session", "vehicle_values", "vehicle_status", "se_starts_ver_in_time", "ev_ready_in_time", "wire_is_valid", "publishers", "ev_never_sends_headers", "status_signals",
                                  "schedule_frames", "ev_no_headers_s2_closed", "se_no_responses_contactor_closed", "se_no_responses_contactor_open", "se_silent_ev_from_plug_in",
                                  "ev_no_headers_s2_open", "cp_level_12_while_charging", "cp_level_0_while_charging", "identity_arrives", "checksum_faults",
                                  "se_restarts_on_ev_not_available", "se_init_restart_storm", "ev_restarts_on_se_not_available", "closing_times", "ev_stops_and_resumes", "se_stops",
                                  "j3072_times", "no_power_control_offered", "info_code_pages", "cp_glitch_is_ignored", "cp_level_9_stays", "cp_level_glitch", "setting_stays", "old_init_frames", "rcd_trip", "long_fault", "setting_per_contact", "user_stop_outlasts_a_restart", "schedule_repetition", "sleep_ev_wakes", "sleep_vehicle_silent", "sleep_on_pwm", "sleep_se_wakes", "sleep_command_lost", "sleep_without_consent", "sleep_never_let", "sleep_unasked", "sleep_asked_while_supplying", "sleep_unplugged", "id_protocol", "crc_pages", "crc_data_stage", "id_content", "data_values", "data_pages_on_wire", "current_signals", "current_adaptation", "se_ramp_down", "se_resumes_during_ramp_down", "se_fault_stop", "se_keeps_ev_minimum", "ev_ramp_down", "session_end_by_user", "j3068_2_values", "j3072_pages_on_wire", "j3072_protocol", "se_power_outage", "replug", "signal_values", "init_handshake", "op_frames_by_version", "init_values_are_valid",
                                  "driver_counters", "console_commands")]
SCENARIOS += [("cp_held_at_%d_%d_v" % divmod(v, 10), "cp_level_held", (v,)) for v in (0, 15, 20, 30, 43, 55, 60, 65, 78, 90, 102, 105, 120)]   # a CP voltage that stays (tenths of a volt)
SCENARIOS += [("headers_stop_in_init", "headers_stop_s2_open", (0,)), ("headers_stop_in_ver", "headers_stop_s2_open", (1,)), ("headers_stop_in_a_pause", "headers_stop_s2_open", (2,)),
              ("state_passes_in_one_tick_se", "state_passes_in_one_tick", (0,)), ("state_passes_in_one_tick_ev", "state_passes_in_one_tick", (1,)),
              ("setting_of_zero_pause", "setting_of_zero", (0,)), ("setting_of_zero_before_the_plug_in", "setting_of_zero", (1,)), ("setting_of_zero_for_too_long", "setting_of_zero", (2,)),
              ("setting_of_zero_fixed_load", "setting_of_zero", (3,)), ("setting_of_zero_and_a_stop", "setting_of_zero", (4,)), ("zero_as_it_closes", "zero_as_it_closes", ()), ("zero_pause_twice", "zero_pause_again", (0,)), ("zero_pause_then_a_fixed_load", "zero_pause_again", (1,))]
SCENARIOS += [("zero_pause_load_%d" % k, "zero_pause_load", (k,)) for k in range(10)]
SCENARIOS += [("fixed_load_told_before", "fixed_load_told_before", ())]
SCENARIOS += [("safety_limit_of_zero_%d" % k, "safety_limit_of_zero", (k,)) for k in (0, 1, 2, 3, 4, 10, 11, 12, 13, 14, 20, 21)]
SCENARIOS += [("first_code_list_%d" % k, "first_code_list", (k,)) for k in range(3)]
SCENARIOS += [("internal_fault_%s_%s" % (("se", "ev")[k & 1], ("while_charging", "in_ver", "in_init", "after_the_choice")[k >> 1]), "internal_fault", (k,)) for k in range(8)]
SCENARIOS += [("offer_limits_ev_minimum_0", "offer_limits", (0,))]
SCENARIOS += [("sleep_wake_block_lost", "sleep_command_lost", (1,)), ("sleep_command_other_first_byte", "sleep_unasked", (1,)), ("sleep_command_other_data", "sleep_unasked", (2,)),
              ("sleep_unplugged_short", "sleep_unplugged", (700,))]
# another EV's wake-up signal 0, 3 and 10 ms after the command, the command at three places against the SE's 20 ms pass; and the SE's own reason while its command is on the way
SCENARIOS += [("unconfigured_ev_%d" % k, "unconfigured_ev", (k,)) for k in (0, 1, 2, 3, 4, 5, 6, 7, 8, 11, 13, 15, 18, 20, 27, 28, 29)]
SCENARIOS += [("vehicle_wish_blip_%d" % k, "vehicle_wish_blip", (k,)) for k in (900, 1100, 15500, 16500, 20500, 21500)] + [("vehicle_wish_crosses", "vehicle_wish_crosses", ()), ("vehicle_flickers_2_s", "vehicle_flickers", (2000,)), ("vehicle_flickers_12_s", "vehicle_flickers", (12000,)),
              ("identity_missing", "identity_missing", ()), ("sleep_prox_opens", "sleep_prox_opens", (0,)), ("sleep_prox_opens_longer", "sleep_prox_opens", (3000,)), ("vehicle_short_yes_after_a_wake_up", "vehicle_short_yes_after_a_wake_up", ()), ("sleep_prox_opens_wish_at_once", "sleep_prox_opens", (10100,)), ("sleep_prox_opens_wish_later", "sleep_prox_opens", (12500,)), ("a_silent_station", "no_signal_at_a_silent_station", (0,)), ("a_silent_station_after_lin", "no_signal_at_a_silent_station", (1,)), ("a_silent_station_after_a_sleeper", "no_signal_at_a_silent_station", (2,)), ("a_silent_station_and_the_proximity_opens", "no_signal_at_a_silent_station", (3,)), ("vehicle_yes_before_the_request", "vehicle_yes_counts_at_once", (0,)), ("vehicle_yes_before_the_station_wakes", "vehicle_yes_counts_at_once", (1,))]
SCENARIOS += [("first_pages_after_a_restart_%d" % k, "first_pages_after_a_restart", (k,)) for k in range(4)] + [("old_responses_after_a_restart", "old_responses_after_a_restart", ()), ("many_code_changes", "many_code_changes", ()), ("choice_at_tver", "choice_at_tver", ()),
              ("ev_tells_its_current", "ev_tells_its_current", ()), ("ev_stop_taken_back", "ev_stop_taken_back", ()), ("ev_stops_after_the_se", "ev_stops_after_the_se", ())]
SCENARIOS += [("cp_0_for_%d_ms_%s%s" % (d, ("charging", "s2_open", "in_init", "in_ver", "before_the_first_answer")[g], ("", "_unseen_by_the_ev")[e]), "cp_0_for_a_second", (d * 100 + g * 10 + e,))
              for d in (900, 1300) for g in range(5) for e in (0, 1)]
SCENARIOS += [("ev_reads_level_0_%d_ms" % k, "ev_reads_level_0", (k,)) for k in (800, 1500)] + [("dead_bus_%d_ms_%s_then_%d_v" % (d, ("charging", "s2_open", "in_init", "early")[w], (9, 6, 12)[b]), "dead_bus_at_level_0", (d * 100 + w * 10 + b,))
    for d, w, b in [(d, w, 0) for d in (1000, 3000, 10000) for w in range(3)] + [(1750, 3, 0)] + [(3000, w, b) for w in (0, 2) for b in (1, 2)]]
SCENARIOS += [("sleep_se_own_fault", "sleep_se_own_reason", (0,)), ("sleep_se_no_energy", "sleep_se_own_reason", (1,))]
SCENARIOS += [("sleep_s2_toggle_%d" % k, "sleep_s2_toggle", (k,)) for k in (10, 300, 3500)] + [("sleep_power_loss_%d" % k, "sleep_power_loss", (k,)) for k in range(3)]
SCENARIOS += [("sleep_random_%d" % k, "sleep_random", (k,)) for k in range(8)]
SCENARIOS += [("sleep_early_signal_%d" % k, "sleep_early_signal", (k,)) for k in (0, 3, 10, 700, 703, 1400)]
SCENARIOS += [("sleep_supply_returns_%d" % k, "sleep_supply_returns", (k,)) for k in (0, 8, 16, 45)]
# the wish to charge at different moments around the go-to-sleep command (ms after the request; 10000 more: the command is lost)
SCENARIOS += [("sleep_wish_crosses_%d" % k, "sleep_wish_crosses", (k,)) for k in (0, 5, 10, 15, 20, 30, 40, 100, 1100, 2100, 10000, 10010, 10020, 10040, 11100, 12100)]
SCENARIOS += [("crc_wrong", "crc_faults", (1,)), ("crc_page_missing", "crc_faults", (2,)), ("crc_damaged_page", "crc_faults", (3,)), ("crc_never_sent", "crc_faults", (4,)),
              ("current_coding_types_match", "current_coding", (48,)), ("coding_tracks_types_match", "coding_tracks", (48,)), ("plug_codings_reference", "plug_codings", (48,)), ("pwm_duty_cap_reference", "pwm_duty_cap", (32,)), ("ver_outcome_nominal", "ver_outcome", (0,)), ("init_outcome_nominal", "init_outcome", (0,)),
              ("rti_pass_0", "rti_pass_budget", (0,)), ("rti_pass_200", "rti_pass_budget", (200,)), ("rti_pass_400", "rti_pass_budget", (400,)),
              ("bus_fuzz_1", "bus_fuzz", (1,)), ("bus_fuzz_2", "bus_fuzz", (2,)), ("bus_fuzz_3", "bus_fuzz", (3,))]


def _make(label, name, args):
    def test(self):
        self.check_scenario(name, *args)
    test.__name__ = "test_" + label
    return test


@unittest.skipUnless(os.environ.get("PAIR_BENCH_EXE") is None, "the real-driver build is made here")
class PairBenchRealDriver(PairBench):
    """The same scenarios, the same expectations, on the build in which each node has the open core's S12 SCI port (through this board's glue, ports/s12g96/src/lin_driver)
    on its own register-level model (the open LIN stack's tests/ports/s12-sci/sim): the layer over the real byte engine, the engine's interrupts and 500 us tick, the models' own checks
    (ownership of the engine's fields, no register access outside the engine, the engine only entered with the interrupt mask set) running throughout."""
    exe = EXE_REAL
    results = os.path.join(OUT_REAL, "results")

    @classmethod
    def setUpClass(cls):
        build(real=True)

    def test_rti_pass_threshold(self):
        """Where the cliff is: the session still establishes in its first control sequence with a pass of 440 us and does not with 600 us (the engine's byte time is 521 us). The measured threshold goes to
        results/rti_pass_threshold.txt. This is the BUDGET for the application's RTI pass, with the models' latencies; the pass's real length on the HC12 is a bench measurement."""
        def charges(us):
            code, text = run_scenario("rti_pass_budget", us, exe=self.exe, results=self.results)
            m = re.search(r"contactor (\d) EV state (\w) failed sequences (\d+)", text)
            self.assertIsNotNone(m, text[-1500:])
            return m.group(1) == "1" and m.group(2) == "C" and m.group(3) == "0"   # in the first control sequence (the SE restarts after a Ver Error since 2026-12-21)
        self.assertTrue(charges(440), "a pass of 440 us stops the session")
        self.assertFalse(charges(600), "a pass of 600 us (longer than a byte) did not stop the session: the bench no longer shows the cliff")
        threshold = next((us for us in range(440, 601, 20) if not charges(us)), None)
        print("\nRTI pass: the session first fails at %s us (the models' latencies; byte time 521 us)" % threshold)
        with open(os.path.join(self.results, "rti_pass_threshold.txt"), "w", encoding="utf-8") as fh:
            fh.write("first failing pass (us): %s\n" % threshold)


class PairBenchXet256Driver(PairBenchRealDriver):
    """The same scenarios and the RTI-pass cliff on the build whose nodes use the XET256 port's glue (ports/s12xet256/src/lin_driver, s12xet256_lin_config.h) on the
    model of the MC9S12XET256: its PIT tick, its interrupt module's levels (every LIN vector at level 1), its register map. The board's LIN is SCI2; here the SE takes
    SCI0 and the EV SCI1, because the bench numbers its two nodes as hardware instances 0 and 1 (the port code is the same for each SCI)."""
    exe = os.path.join(OUT_REAL_XET, "pair_bench")
    results = os.path.join(OUT_REAL_XET, "results")

    @classmethod
    def setUpClass(cls):
        build(real=True, port="s12xet256")


for _label, _name, _args in SCENARIOS:
    setattr(PairBench, "test_" + _label, _make(_label, _name, _args))
    setattr(PairBenchRealDriver, "test_" + _label, _make(_label, _name, _args))


class PairBenchShifted(PairBench):
    """Every scenario once more, with the EV started 1 to 19 ms later: the two sides' 20 ms passes fall together in the scenarios as written and are shifted here, by another time in each. PAIR_EV_LATER sets one time for all."""
    def check_scenario(self, name, *args):
        label = self.id().rsplit(".", 1)[-1]
        later = os.environ.get("PAIR_EV_LATER") or str(1 + sum(map(ord, label)) % 19)
        before = os.environ.get("PAIR_EV_LATER")
        os.environ["PAIR_EV_LATER"] = later
        try:
            return PairBench.check_scenario(self, name, *args)
        finally:
            if before is None:
                del os.environ["PAIR_EV_LATER"]


class PairBenchSweeps(unittest.TestCase):
    def test_scenario_list_is_complete(self):
        r = subprocess.run([EXE, "list"], capture_output=True, text=True)
        listed = set(r.stdout.split()) - {"bringup"}
        tested = {name for _l, name, _a in SCENARIOS} | {v[2] for v in VARIANTS} | set(WATCHDOG_SCENARIOS) | {w[0] for w in WATCHDOG_BUILDS}
        self.assertEqual(listed, tested, "a scenario of pair_main.c has no test, or a test names none")

    def test_session_completes_at_every_tick_phase(self):
        for ev, se in TICK_PHASES:
            code, text = run_scenario("tick_phases", ev, se)
            self.assertEqual(failures_of(text), [], "EV phase %d us, SE phase %d us:\n%s" % (ev, se, text[-1500:]))

    def test_the_wait_before_opening_over_the_whole_cycle(self):
        """The two TnoLIN measurements again at several points of the Op schedule's cycle: the shortest wait seen and the longest, so a reader sees how
        far from 2 s the early opening gets and that the 3 s limit holds throughout."""
        seen = {}
        for name, offsets in CYCLE_SWEEP.items():
            waits = []
            for off in offsets:
                code, text = run_scenario(name, off)
                m = re.search(r"info: (?:EV opened S2|SE opened the contactor) ([0-9.]+) s after", text)
                self.assertIsNotNone(m, "%s at +%d ms: no opening seen\n%s" % (name, off, text[-1500:]))
                waits.append(float(m.group(1)))
                self.assertFalse([f for f in failures_of(text) if "TEVopen" in f or "TSEopen" in f], "%s at +%d ms: the 3 s limit failed" % (name, off))
            seen[name] = (min(waits), max(waits))
        print("\nTnoLIN waits over the cycle (s): " + ", ".join("%s min %.3f max %.3f" % (k, v[0], v[1]) for k, v in sorted(seen.items())))
        with open(os.path.join(RESULTS, "tnolin_sweep.txt"), "w", encoding="utf-8") as fh:
            for k, v in sorted(seen.items()):
                fh.write("%s min %.3f max %.3f\n" % (k, v[0], v[1]))


# The layer with lines changed, built into its own directory, and the scenario run on it. "fail": the scenario is meant to see the change (a mutation test
# of the bench); "pass": the changed layer plays a peer that behaves in a way the standard has a rule for, and the scenario shows the other node's reaction;
# "known": the same, and the checks listed fail today (known deviations of the layer: each is a finding, and the test fails when one stops failing).
# a socket-outlet SE and an EV, both rated 80 A, with the 63 A coding (the plug's) on both sides: the coding counts (a socket-outlet never rules out an EV cable assembly)
OUTLET_63 = [("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 80"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 80"),
             ("include/config.h", "#define EV_MAX_CURRENT_L 48", "#define EV_MAX_CURRENT_L 80"), ("include/config.h", "#define EV_MAX_CURRENT_N 48", "#define EV_MAX_CURRENT_N 80"),
             ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 63"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_SE_OUTLET ")]
# a three-phase SE build that provides contact 1 only (SeMaxCurrentL2 = L3 = 0; the configuration has no macro for it)
CASE_C_63 = [e for e in OUTLET_63 if "SE_CONNTP" not in e[1]]   # the same ratings and coding, with the SE's J3068 AC6 connector (case C) and matching types
SE_CONTACT_1_ONLY = ("src/lin-cp.c", "SeMaxAmpsL2[ch] = SP(SE_MAX_CURRENT_L,0); SeMaxAmpsL3[ch] = SP(SE_MAX_CURRENT_L,0);", "SeMaxAmpsL2[ch] = 0; SeMaxAmpsL3[ch] = 0;")
# a fault of the EV for the Q3 variants: EvStatusInit = Complete written with the version choice, in schedule Ver
EV_INIT_COMPLETE_IN_VER = ("src/lin-cp.c", "        EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvConnectionType, EV_CONNTP);",
                           "        EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvStatusInit, Complete);\n        LW(ch, l_u8, EvConnectionType, EV_CONNTP);")
# a fault of the EV for a Q3 variant: EvStatusVer = Error written with a valid choice
EV_VER_ERROR_WITH_CHOICE = ("src/lin-cp.c", "        EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvConnectionType, EV_CONNTP);",
                            "        EvStatusVer[ch] = Error2bit;\n        LW(ch, l_u8, EvConnectionType, EV_CONNTP);")
# an SE that takes until 4 s after the start (3.8 s after the plug-in, Tver is 5 s) to complete the version selection; the EV made its choice at once. The EV's limits cannot be met
SE_COMPLETES_VER_LATE = [("src/lin-cp.c", "              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {\n", "              } else if (GetCurrentRTITime() < 4000U) {\n              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {\n"),
                         ("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 60")]
STUCK_REQUEST = ("src/lin_sleep.c", "(ev_sleep[ch].state == EV_LIN_ASKING) ? 0 : 1", "(ev_sleep[ch].state == EV_LIN_ASKING) ? 0 : 0")
CONSENT = ("include/config.h", "//#define EV_VEHICLE_CONSENT_REQD ", "#define EV_VEHICLE_CONSENT_REQD ")
TYPE_1 = ("include/config.h", "//#define TYPE_I_COUPLER ", "#define TYPE_I_COUPLER ")
SE_IGNORES_THE_REQUEST = ("src/lin_sleep.c", "  if (p->asked && (p->seen_awake || idle)) p->cause", "  if (FALSE) p->cause")
VIN = ("include/config.h", "//#define EV_VIN_FROM_VEHICLE ", "#define EV_VIN_FROM_VEHICLE ")
STOP_BUTTON = ("include/config.h", "//#define EV_INLET_STOP_BUTTON", "#define EV_INLET_STOP_BUTTON")
INLET_BY_PORT = ("include/config.h", "#define INLET_LOCK_TYPE NONE", "#define INLET_LOCK_TYPE BY_PORT")
INLET_LOCK = ("include/config.h", "#define INLET_LOCK_TYPE NONE", "#define INLET_LOCK_TYPE FOUR_WIRE")
SE_BLIND_TO_CP_0 = ("src/lin_sleep.c", "(p->cp0 && Pilot_Voltage[ch] == STATE_B)", "(FALSE)")
EV_IGNORES_CP_0 = ("src/pilot.c", "  if (!pilot_check_below_level_6(ch, FILTER_SIZE - FILTER_HIGH_THRESH + 1) ||\n", "  if (TRUE ||\n")   # our EV starts over at CP level 0 and so makes the SE start over too
PWM = [("include/config.h", "//#define PWM_CHARGE_ENABLE", "#define PWM_CHARGE_ENABLE\n#define PWM_FOR_BENCH_TESTS_ONLY")]
PWM_SE_ONLY = [("include/config.h", "//#define PWM_CHARGE_ENABLE", "#ifndef EV_CONFIG\n#define PWM_CHARGE_ENABLE\n#define PWM_FOR_BENCH_TESTS_ONLY\n#endif")]
EV_NEVER_CHOOSES = ("src/protocol_version_handler.c", "    chosen_pver = parse_protocol_versions(ch);", "    chosen_pver = 0xFF;")
EV_CHOOSES_0 = ("src/protocol_version_handler.c", "    chosen_pver = parse_protocol_versions(ch);", "    chosen_pver = PVER_PWM;")
EV_LISTS_2_ONLY = ("src/protocol_version_handler.c", "const uint8_t pversions_list[] = {", "#ifdef EV_CONFIG\n#undef PWM_SUPPORT\n#define PWM_SUPPORT\n#undef SUPPORTED_PVERSIONS\n#define SUPPORTED_PVERSIONS\n#endif\nconst uint8_t pversions_list[] = {")
EV_READS_ONE_ENTRY = ("src/protocol_version_handler.c", "    chosen_pver = parse_protocol_versions(ch);", "    chosen_pver = (LR(ch, l_u8, SeSupportedVersion1) == PVER_BASE) ? PVER_BASE : 0xFF;")
EV_CHOOSES_ANYWAY = ("src/lin-cp.c", "    if ((SeStatusVer[ch] == Incomplete || EvCommVer[ch] != NotAvail_8bit) && SeStatusInit", "    if ((TRUE) && SeStatusInit")
VERSION_0_FIRST = ("src/protocol_version_handler.c", "{ PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF,", "{ PWM_SUPPORT PVER_BASE, SUPPORTED_PVERSIONS 0xFF,")
NOT_CONFIGURED = [("include/config.h", "#define EV_FREQUENCIES FiftyOrSixtyHz", "#define EV_FREQUENCIES 0"), ("include/config.h", "#define EV_MAX_VOLTAGE_LL 4800", "#define EV_MAX_VOLTAGE_LL 0"), ("include/config.h", "#define EV_MAX_VOLTAGE_LN 2770", "#define EV_MAX_VOLTAGE_LN 0"), ("include/config.h", "#define EV_MIN_VOLTAGE_LL 2080", "#define EV_MIN_VOLTAGE_LL 0"), ("include/config.h", "#define EV_MIN_VOLTAGE_LN 1200", "#define EV_MIN_VOLTAGE_LN 0")]
EV_GIVES_UP = ("src/lin-cp.c", "  fail_holding[ch] = TRUE;\n  schedule_and_reset(EV_FAIL_HOLD, fail_hold_end(ch), NULL);\n}\n",
               "  EvStatusVer[ch] = Error2bit;\n  LW(ch, l_u8, EvStatusVer, Error2bit);\n  fail_stopped[ch] = TRUE;\n  ev_sleep_ask_after_failure(ch);\n}\n")   # EvAwake = 0, no hold and no restart
ANOTHER_EV = [EV_LISTS_2_ONLY, EV_READS_ONE_ENTRY, EV_CHOOSES_ANYWAY, EV_GIVES_UP]
EV_80_A = [("include/config.h", "#define EV_MAX_CURRENT_L 48", "#define EV_MAX_CURRENT_L 80"), ("include/config.h", "#define EV_MAX_CURRENT_N 48", "#define EV_MAX_CURRENT_N 80")]
SUPPLY_600_V = ("include/config.h", "#define SE_NOMINAL_VOLTAGE_LL 2080", "#define SE_NOMINAL_VOLTAGE_LL 6000")
NO_PROX = ("include/config.h", "//#define DISABLE_PROX_CHECKING", "#define DISABLE_PROX_CHECKING")
NO_SE_SLEEP = ("src/lin_sleep.c", "return (bool)(!se_contactor_closed_p(ch) && Pilot_Voltage[ch] == STATE_B);", "(void)ch; return FALSE;")
NO_EV_MIN = ("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 0xFF")
EV_MAX_LL_ERROR = [("include/config.h", "#define EV_MAX_VOLTAGE_LL 4800", "#define EV_MAX_VOLTAGE_LL 0xFFFE"), ("src/lin-cp.c", "    if(!((EvMaxVoltsLL[ch] <= MaxValidVoltage) && ", "    if(!((TRUE) && ")]   # an EV of another make that calls that Complete
SMALL_CORD_MIN = ("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 40")          # with a type 1 connector the 32 A coding counts: no Initialization
SMALL_CORD_TYPE = ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")
SE_REFUSES = ("src/lin-cp.c", "        if ((EvFrequencies[ch] == NotAvail_8bit) || (SeFrequency[ch]", "        if (TRUE || (EvFrequencies[ch] == NotAvail_8bit) || (SeFrequency[ch]")
SE_SLOW = ("src/lin-cp.c", "              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {\n",
           "              } else if (GetCurrentRTITime() > 1200U && GetCurrentRTITime() < 5500U) {\n              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {\n")
# an EV that writes its choice, waits until SeSelectedVersion returns it, and only then writes EvStatusVer = Complete, as version 1's EV does; and one that never writes Complete
EV_V1_ORDER = ("src/lin-cp.c", "        EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvConnectionType", "        if (LR(ch, l_u8, SeSelectedVersion_SeVersionList) == EvCommVer[ch]) EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvConnectionType")
EV_NEVER_COMPLETES = ("src/lin-cp.c", "        EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvConnectionType", "        LW(ch, l_u8, EvConnectionType")
# the EV of version 1 as a partner, by its behaviour: that order; a stop without Deny_V; no LIN sleep and no CRC pages; after a time-out Error together with EvAwake = 0 for 2 s, then its start values, without a limit.
# The older one keeps its status and EvAwake = 0 after headers have been missing in Ver or Init, until a go-to-sleep command
SHORT_PAUSE = ("include/config.h", "#ifndef SE_ZERO_PAUSE\n", "#undef SE_ZERO_PAUSE\n#define SE_ZERO_PAUSE 2000UL\n#ifndef SE_ZERO_PAUSE\n")
V1_EV = [EV_V1_ORDER,
         ("src/lin-cp.c", "(ev_permit_p(ch) ? Permit_V : Deny_V);   /* 9.7.2.1", "Permit_V;   /* 9.7.2.1"),
         ("src/pilot.c", "  return (bool)(ev_deny_since[ch] != 0U || ((uint8_t)(ready | EV_READY_FLAG_DESIRE_TO_CHARGE) == _EV_READY && (ready & EV_READY_FLAG_DESIRE_TO_CHARGE) == 0U));", "  (void)ready; return FALSE;"),
         ("src/lin_sleep.c", "bool ev_sleep_service(uint8_t ch, uint16_t word) {\n", "bool ev_sleep_service(uint8_t ch, uint16_t word) {\n  if (v1_ev(ch, word)) return FALSE;\n"),
         ("src/lin_sleep.c", "/* up to EV_WAKE_BLOCKS blocks of three", "static bool v1_ev(uint8_t ch, uint16_t word) { (void)ch; (void)word; return TRUE; }\n/* up to EV_WAKE_BLOCKS blocks of three"),
         ("src/lin-cp.c", "  fail_holding[ch] = TRUE;\n  schedule_and_reset(EV_FAIL_HOLD", "  fail_holding[ch] = TRUE;\n  l_bool_wr_LI0_EvAwake(0);\n  schedule_and_reset(EV_FAIL_HOLD"),
         ("src/lin-cp.c", "  if (fail_retries[ch] < EV_RESTART_RETRIES) {", "  if (TRUE) {"),
         ("include/config.h", "#define SEND_CRC_PAGES ", "#ifndef EV_CONFIG\n#define SEND_CRC_PAGES\n#endif\n#define SEND_CRC_PAGES_OF_THE_SE ")]
V1_EV_OLDER_PART = [
         ("src/lin-cp.c", "void __op_timeout(uint8_t ch)  {\n  if (ev_sleep_no_headers(ch)) return;", "static bool v1_stuck;\nvoid __op_timeout(uint8_t ch)  {\n  if (EvStatusInit[ch] != Complete || SeStatusInit[ch] != Complete) {\n    v1_stuck = TRUE;\n    l_bool_wr_LI0_EvAwake(0);\n"
          "    unschedule(version_timeout(ch)); unschedule(init_timeout(ch)); unschedule(fail_hold_end(ch));\n    return;\n  }\n  if (ev_sleep_no_headers(ch)) return;"),
         ("src/lin-cp.c", "  if (ev_sleep_service(ch, lin_word)) return;   /* 10.1: LIN sleep */\n", "  if (ev_sleep_service(ch, lin_word)) return;\n  if (v1_stuck && !(lin_word & 0x0008U) && ev_s2_closed_p(ch) == FALSE && Pilot_Voltage[ch] == STATE_B) return;\n  if (v1_stuck) { v1_stuck = FALSE; lin_cp_ev_quiet(ch); return; }\n")]
NO_FAULT_SHOWN = ("src/pilot.c", "{ return (bool)((charge_control[ch] & CHARGING_DISABLED_ERROR) != 0); }", "{ (void)ch; return FALSE; }")
V1_EV = V1_EV + [("src/lin-cp.c", "  unschedule(init_timeout(ch));   /* start values: Initialization has not begun", "  enable_desire_to_charge(ch, CHARGING_DISABLED_UNLOCK_REQ);   /* it forgets the user's end when the station starts over */\n  unschedule(init_timeout(ch));   /* start values: Initialization has not begun"),
                 EV_IGNORES_CP_0, NO_FAULT_SHOWN]   # CP level 0 does nothing by itself, a fault is a stop like any other
V1_EV_OLDER = V1_EV + V1_EV_OLDER_PART
# the SE of version 1 as a partner: the choice and Complete go out together; an Error of the Initialization becomes Complete when the limits fit; no LIN sleep, no CRC pages; a pause, a fault or 0 A changes nothing on the bus
V1_SE = [("src/lin-cp.c", "              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {", "              } else if (EvStatusVer[ch] != Error2bit) {"),
         ("src/lin-cp.c", "      } else if (SeStatusInit[ch] == Error2bit) {\n        /* 10.4.2.1: an Error", "      } else if (FALSE) {\n        /* 10.4.2.1: an Error"),
         ("src/lin-cp.c", "(init_restarts[ch] < SE_RESTART_RETRIES) &&", "FALSE &&"),
         ("src/lin-cp.c", "  se_setting_check(ch);\n  if (SchedulePicker", "  if (SchedulePicker"),
         ("src/lin-cp.c", "  if (SchedulePicker[ch] == StartVer && se_cp_level_0_p(ch)) return;\n", ""),
         ("src/lin-cp.c", " && se_sleep_due(ch)) SchedulePicker[ch] = StartSleep;", " && se_sleep_due(ch) && FALSE) SchedulePicker[ch] = StartSleep;"),
         ("src/lin_sleep.c", "  return (bool)(se_sleep[ch].asked && may_sleep(ch));", "  return FALSE;"),
         ("src/pilot.c", "  se_rampdown_update(ch);\n  return desire_to_charge_p(ch) || (rampdown_state[ch] == RAMPDOWN_RUNNING);\n", "  se_rampdown_update(ch);\n  return TRUE;\n"),
         ("src/pilot.c", "  return desire_to_charge_p(ch) || (rampdown_state[ch] == RAMPDOWN_RUNNING) || (rampdown_state[ch] == RAMPDOWN_DENY);\n", "  return desire_to_charge_p(ch);\n"),
         ("src/pilot.c", "  return !desire_to_charge_p(ch);\n}", "  return FALSE;\n}"),
         ("src/pilot.c", "{ return (bool)((charge_control[ch] & CHARGING_DISABLED_ERROR) != 0); }", "{\n#ifdef EV_CONFIG\n  return (bool)((charge_control[ch] & CHARGING_DISABLED_ERROR) != 0);\n#else\n  (void)ch; return FALSE;\n#endif\n}"),
         ("include/config.h", "#define SEND_CRC_PAGES ", "#ifdef EV_CONFIG\n#define SEND_CRC_PAGES\n#endif\n#define SEND_CRC_PAGES_OF_THE_EV ")]
EV_SURE_OF_ITSELF = ("src/lin-cp.c", "!fault_shown[ch]) {\n    schedule_if_unscheduled(T_INIT, init_timeout(ch), NULL);", "FALSE) {\n    schedule_if_unscheduled(T_INIT, init_timeout(ch), NULL);")   # no Tinit: it regards its Initialization as complete
SE_RETURNS_ONLY_WITH_COMPLETE = ("src/lin-cp.c", "(EvStatusVer[ch] == Incomplete && !charging_fault_p(ch)) ? EvCommVer[ch] : NotAvail_8bit;", "NotAvail_8bit;")
VARIANTS = [
    ("a_late_page_moves_the_new_exchange_on", [("src/lin-cp.c", "    if (SchedulePicker[ch] == RunOp) on_id_frame_xmit(ch);", "    on_id_frame_xmit(ch);")], "first_pages_after_a_restart", (0,), ("fail", "without its control page")),
    ("the_pages_of_the_old_exchange_stay", [("src/lin-cp.c", "  if (!pages_wait[ch]) return;", "  return;")], "first_pages_after_a_restart", (0,), ("fail", "without its control page")),
    ("old_responses_count_in_the_new_sequence", [("src/lin-cp.c", "    bool in_op = (bool)(SchedulePicker[ch] == RunOp);", "    bool in_op = TRUE;")], "old_responses_after_a_restart", (), ("fail", "10.7.2.2")),
    ("the_tick_prints_the_identity", [("src/ids_handler.c", "    ids_to_tell[ch][TELL_COMPLETE] = TRUE;", '    PrintConsoleString("====ID COMPLETE!!!!===\\r\\n", 0);')], "session", (), ("fail", "the main loop prints the identity")),
    ("tver_ends_a_selection_that_has_succeeded", [("src/lin-cp.c", "  if (SeStatusVer[A] == Complete) return 0;", "  ")], "choice_at_tver", (), ("fail", "9.5.2.4")),
    ("ev_with_version_1_order_charges", [EV_V1_ORDER], "session", (), ("pass", None)),
    ("ev_with_version_1_order_se_starts_over", [EV_V1_ORDER], "cp_0_for_a_second", (130000,), ("pass", None)),
    ("ev_with_version_1_order_se_starts_over_unseen", [EV_V1_ORDER], "cp_0_for_a_second", (130021,), ("pass", None)),
    ("ev_with_version_1_order_power_loss", [EV_V1_ORDER], "se_power_outage", (), ("pass", None)),
    ("ev_with_version_1_order_dead_bus", [EV_V1_ORDER], "dead_bus_at_level_0", (300000,), ("pass", None)),
    ("ev_with_version_1_order_never_accepted", [EV_V1_ORDER, SE_RETURNS_ONLY_WITH_COMPLETE], "session", (), ("fail", "did not close the contactor")),
    ("v1_ev_session", V1_EV, "v1_ev_session", (), ("pass", None)),
    ("v1_ev_basic_session", V1_EV, "session", (), ("pass", None)),
    ("v1_ev_power_loss_of_the_se", V1_EV, "se_power_outage", (), ("pass", None)),
    ("v1_ev_never_accepted", V1_EV + [SE_RETURNS_ONLY_WITH_COMPLETE], "v1_ev_session", (), ("fail", "no charging within 8 s")),
    ("v1_ev_random_0", V1_EV, "v1_random", (0,), ("pass", None)),
    ("v1_ev_random_1", V1_EV, "v1_random", (1,), ("pass", None)),
    ("v1_ev_random_2", V1_EV, "v1_random", (2,), ("pass", None)),
    ("v1_ev_random_3", V1_EV, "v1_random", (3,), ("pass", None)),
    ("v1_ev_random_4", V1_EV, "v1_random", (4,), ("pass", None)),
    ("v1_ev_random_5", V1_EV, "v1_random", (5,), ("pass", None)),
    ("v1_ev_interrupted_1000_ms_in_ver", V1_EV, "v1_ev_interrupted", (10000,), ("pass", None)),
    ("v1_ev_interrupted_1000_ms_in_init", V1_EV, "v1_ev_interrupted", (10001,), ("pass", None)),
    ("v1_ev_interrupted_3000_ms_in_ver", V1_EV, "v1_ev_interrupted", (30000,), ("pass", None)),
    ("v1_ev_interrupted_3000_ms_in_init", V1_EV, "v1_ev_interrupted", (30001,), ("pass", None)),
    ("v1_ev_interrupted_8000_ms_in_ver", V1_EV, "v1_ev_interrupted", (80000,), ("pass", None)),
    ("v1_ev_interrupted_8000_ms_in_init", V1_EV, "v1_ev_interrupted", (80001,), ("pass", None)),
    ("v1_older_ev_session", V1_EV_OLDER, "v1_ev_session", (), ("pass", None)),
    ("v1_older_ev_random_0", V1_EV_OLDER, "v1_random", (1000,), ("pass", None)),
    ("v1_older_ev_random_1", V1_EV_OLDER, "v1_random", (1001,), ("pass", None)),
    ("v1_older_ev_random_2", V1_EV_OLDER, "v1_random", (1002,), ("pass", None)),
    ("v1_older_ev_interrupted_3000_ms_in_ver", V1_EV_OLDER, "v1_ev_interrupted", (30000,), ("pass", None)),
    ("v1_older_ev_interrupted_3000_ms_in_init", V1_EV_OLDER, "v1_ev_interrupted", (30001,), ("pass", None)),
    ("v1_older_ev_interrupted_8000_ms_in_ver", V1_EV_OLDER, "v1_ev_interrupted", (80000,), ("pass", None)),
    ("v1_older_ev_interrupted_8000_ms_in_init", V1_EV_OLDER, "v1_ev_interrupted", (80001,), ("pass", None)),
    ("v1_se_session", V1_SE, "v1_se_session", (), ("pass", None)),
    ("v1_se_basic_session", V1_SE, "session", (), ("pass", None)),
    ("v1_se_random_0", V1_SE, "v1_random", (2000,), ("pass", None)),
    ("v1_se_random_1", V1_SE, "v1_random", (2001,), ("pass", None)),
    ("v1_se_random_2", V1_SE, "v1_random", (2002,), ("pass", None)),
    ("v1_se_random_3", V1_SE, "v1_random", (2003,), ("pass", None)),
    ("limits_fit_after_the_last_restart", [EV_SURE_OF_ITSELF], "limits_fit_late", (), ("pass", None)),
    ("limits_that_fit_late_do_not_help", [EV_SURE_OF_ITSELF, ("src/lin-cp.c", "limits_did_not_fit[ch] && limits_fit_p(ch) &&", "FALSE && limits_fit_p(ch) &&")], "limits_fit_late", (), ("fail", "the limits fit now")),
    ("ev_never_completes_version_selection", [EV_NEVER_COMPLETES], "choice_without_complete", (0,), ("pass", None)),
    ("ev_changes_its_choice_to_2", [EV_NEVER_COMPLETES], "choice_without_complete", (2,), ("pass", None)),
    ("ev_changes_its_choice_to_3", [EV_NEVER_COMPLETES], "choice_without_complete", (3,), ("pass", None)),
    ("ev_changes_its_choice_to_9", [EV_NEVER_COMPLETES], "choice_without_complete", (9,), ("pass", None)),
    # (name, [(file under lincp/, old text, new text)], scenario, args, ("fail", text of the failing check) or ("pass", None) or ("known", [texts]))
    ("tnolin_4_s", [("include/lin-cp.h", "#define  T_NOLIN       2*RTI_TICKS_PER_SECOND", "#define  T_NOLIN       4*RTI_TICKS_PER_SECOND")],
     "ev_no_headers_s2_closed", (), ("fail", "TEVopen is 3 s")),
    ("se_ignores_cp_12", [("src/pilot.c", "if ((Evse_State[ch] != EVSE_A0) && (Pilot_Voltage[ch] == STATE_A)) {", "if ((Evse_State[ch] != EVSE_A0) && (Pilot_Voltage[ch] == STATE_I)) {")],
     "cp_level_12_while_charging", (), ("fail", "TSE_12 is 100 ms")),
    ("se_starts_not_available", [("src/lin-cp.c", "SeStatusVer[ch] = Incomplete; SeStatusInit[ch] = Incomplete; SeStatusOp[ch] =Incomplete; // 3 = Not Available",
                                  "SeStatusVer[ch] = NotAvail_2bit; SeStatusInit[ch] = Incomplete; SeStatusOp[ch] =Incomplete; // 3 = Not Available")],
     "se_starts_ver_in_time", (), ("fail", "start values are 0 0 0")),
    # the fixes of 2026-12-20 (the semantics model's first check of v2, Q2-Q4), each taken out again; the scenario named shows the deviation
    # Q2, J3068 9.5.2.3 with 10.2.1.2: the EV reads the SE's selection in SeStatus for the first time (a delayed start) and takes it for a change of version
    ("q2_first_se_selection_read_as_a_change", [("src/lin-cp.c", "      } else if (SeCommVer[ch] == NotAvail_8bit && received_ver == EvCommVer[ch]) {", "      } else if (0) {")],
     "schedule_repetition", (), ("fail", "in a start delayed by a silent EV")),
    # Q3, J3068 9.5.2.1: an EV that shows EvStatusInit = Complete in Ver (a fault of the EV, made here); the SE does not complete with it ...
    ("ev_shows_init_complete_in_ver", [EV_INIT_COMPLETE_IN_VER], "ver_outcome", (7,), ("known", ["EvVersionList responses show EvStatusInit"])),
    # J3068 9.5.2.1 with 10.3.2.1 (project decision, 2026-12-20): with that EV the SE waits for Tver; an SE that writes Error at once shows
    ("se_errors_at_once_on_unexpected_ev_statuses", [EV_INIT_COMPLETE_IN_VER, ("src/lin-cp.c", "             10.3.2.1) writes SeStatusVer = Error. The EV may still reach its start values within Tver. */\n",
                                                     "             10.3.2.1) writes SeStatusVer = Error. The EV may still reach its start values within Tver. */\n          SeStatusVer[ch] = Error2bit;\n")],
     "ver_outcome", (7,), ("fail", "before Tver (5 s) ran out: on unexpected EV statuses it waits")),
    # ... unless its precondition tests its own statuses, as before the fix
    ("q3_se_tests_its_own_statuses", [EV_INIT_COMPLETE_IN_VER, ("src/lin-cp.c", "&& EvStatusInit[ch] == Incomplete && EvStatusOp[ch] == Deny_V)) {", "&& SeStatusInit[ch] == Incomplete && SeStatusOp[ch] == Deny_V)) {")],
     "ver_outcome", (3,), ("fail", "the SE wrote SeStatusVer = Complete although the selection failed")),
    # Q3, J3068 9.5.2.3: the SE completes only on EvStatusVer = Complete. An EV that writes EvStatusVer = Error together with a valid choice (a fault, made here):
    # the SE does not complete and writes Error at Tver ...
    ("ev_writes_error_with_its_choice", [EV_VER_ERROR_WITH_CHOICE], "ver_outcome", (7,), ("pass", None)),
    # ... unless it completes on any EvStatusVer, as before the fix
    ("q3_se_completes_on_any_ev_status", [EV_VER_ERROR_WITH_CHOICE, ("src/lin-cp.c", "              } else if (EvStatusVer[ch] == Complete && !charging_fault_p(ch)) {\n                SeCommVer[ch] = EvCommVer[ch];", "              } else if (1) {\n                SeCommVer[ch] = EvCommVer[ch];")],
     "ver_outcome", (7,), ("fail", "the SE wrote SeStatusVer = Complete although the selection failed")),
    # Q4, J3068 10.7.2.2 in every phase once the EV has answered: TnoLIN armed in Op only, as before the fix (no restart when the EV goes silent in Init)
    ("q4_tnolin_only_in_op", [("src/lin-cp.c", "        schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);   /* J3068 10.7.2.2: a response */\n        ev_answered[ch] = TRUE;\n        ReadEvVersionListSignals(ch);", "        ReadEvVersionListSignals(ch);"),
                              ("src/lin-cp.c", "      if (LFT(ch, EvStatus) || LFT(ch, EvMaxVoltages) || LFT(ch, EvMaxMinCurrents) || LFT(ch, EvMinVoltages)) {\n        schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);", "      if (0) {\n        schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);"),
                              ("src/lin-cp.c", "  if (SchedulePicker[ch] == RunVer || SchedulePicker[ch] == RunInit || SchedulePicker[ch] == RunOp) {", "  if (SchedulePicker[ch] == RunOp) {")],
     "se_no_responses_contactor_open", (), ("fail", "the SE did not restart with no response for more than TnoLIN")),
    # J3068 10.7.2.2 only once the EV has answered (project decision, 2026-12-20): TnoLIN armed from the first header, as on 2026-12-20 before the ruling
    ("q4_tnolin_armed_before_any_response", [("src/lin-cp.c", "      unschedule(init_timeout(ch));\n      unschedule(op_timeout(ch));\n", "      unschedule(init_timeout(ch));\n      schedule_and_reset(T_NOLIN, op_timeout(ch), NULL);\n")],
     "se_silent_ev_from_plug_in", (), ("fail", "before Tver: no control sequence has started")),
    # Q4, J3068 10.3.2.1 with 9.5.2.4: an SeStatusVer = Error turned into Complete without a restart
    # (Q4's "no Error turned into Complete" has no variant since 2026-12-20: with the SE waiting on the EV's statuses no scenario has an SE Error followed by a ready EV;
    # audit_sequence still judges it in every scenario. A scenario with an EV whose choice comes after Tver is owed.)
    # Q4: TnoLIN left running when the sequence ends (CP level 12): the SE restarted Ver 2 s after the plug came out
    ("q4_tnolin_left_running_at_cp_12", [("src/lin-cp.c", "      unschedule(op_timeout(ch));   /* no control sequence", "      /* no control sequence")],
     "replug", (), ("fail", "with CP still at 12 V (9.4.1.2")),
    # J3068 10.3.2.1 with 9.4.1.2 (project decision, 2026-12-21): the SE holds its Ver Error for 2 s, then restarts; without that, an EV that answers only
    # after the SE's Error waits on it for ever and the pair never charges
    ("se_holds_ver_error_for_ever", [("src/lin-cp.c", "        schedule_if_unscheduled(T_VER_HOLD, ver_hold(ch), NULL);", "        ;")],
     "se_silent_ev_from_plug_in", (), ("fail", "should hold SeStatusVer = Error for 2 s, then restart")),
    # J3068 9.4.1.2 with 10.4.2.1: a restart from Init back to Ver ends that control sequence's Tinit; left running, it runs out in a later sequence and the SE
    # writes SeStatusInit = Error (seen on 2026-12-21 in another SE, which then latched V:02 I:02 O:00 behind an EV restarting about every 100 ms)
    ("tinit_left_running_across_restarts", [("src/lin-cp.c", "      schedule_and_reset(T_VER, version_timeout(ch), NULL);\n      unschedule(init_timeout(ch));\n",
                                             "      schedule_and_reset(T_VER, version_timeout(ch), NULL);\n")],
     "se_init_restart_storm", (), ("fail", "a Tinit of an earlier control sequence ran out in a later one")),
    # J3068/1 7.2.2.4, 7.2.2.6: a restart sets the page pointer back to the control page (fixed 2026-12-20); without that, the first cycle after it starts part-way
    ("page_pointer_survives_restart", [("src/ids_handler.c", "  xmit_pgs_indx[ch] = 0;   /* the control page preloaded below is page index 0 */\n", ""),
                                       ("src/j3072_handler.c", "  xmit_pgs_indx[ch] = 0;   /* the control page preloaded below is page index 0 */\n", "")],
     "ev_restarts_on_se_not_available", (), ("fail", "paged cycles did not begin with the first page")),
    ("ev_id_pages_out_of_order", [("src/ids_handler.c", "{ 0, 1, 2, 3, 17, 18, 19, 20, 21, 22, 26,", "{ 0, 2, 1, 3, 17, 18, 19, 20, 21, 22, 26,")],
     "id_protocol", (), ("fail", "pages out of order within a cycle")),
    ("ev_vin_one_character_late", [("src/ids_handler.c", "    case 1:\n      source_ptr = (uint8_t * _FAR_ ) (act_ids_xmit[ch]->s).EvVIN;", "    case 1:\n      source_ptr = (uint8_t * _FAR_ ) (act_ids_xmit[ch]->s).EvVIN + 1;")],
     "id_content", (), ("fail", "EvVIN: the pages carry")),
    ("ev_voltage_bytes_swapped", [("src/ids_handler.c", "      buffer[0] = ((act_data_xmit[ch]->v).EvHVESSVoltage) & 0xFF;", "      buffer[0] = ((act_data_xmit[ch]->v).EvHVESSVoltage >> 8) & 0xFF;"),
                                  ("src/ids_handler.c", "      buffer[1] = ((act_data_xmit[ch]->v).EvHVESSVoltage >> 8) & 0xFF;", "      buffer[1] = ((act_data_xmit[ch]->v).EvHVESSVoltage) & 0xFF;")],
     "data_pages_on_wire", (), ("fail", "page 104 EvHVESSVoltage")),
    ("ev_vref_bytes_swapped", [("src/j3072_handler.c", "      buffer[0] = ((act_cert_xmit[ch]->v).EvVRefL1N) & 0xFF;", "      buffer[0] = ((act_cert_xmit[ch]->v).EvVRefL1N >> 8) & 0xFF;"),
                               ("src/j3072_handler.c", "      buffer[1] = ((act_cert_xmit[ch]->v).EvVRefL1N >> 8) & 0xFF;", "      buffer[1] = ((act_cert_xmit[ch]->v).EvVRefL1N) & 0xFF;")],
     "j3072_pages_on_wire", (), ("fail", "page 5 EvVRefL1N")),
    # the value tables of J3068/2 6.1: a reserved mode code, and a start value that is not the standard's
    ("ev_mode_ack_reserved_code", [("src/lin-cp.c", "  LW(ch, l_u8, EvPwrCtrlModeAck, 0xFF);", "  LW(ch, l_u8, EvPwrCtrlModeAck, 0xE8);")],
     "j3068_2_values", (), ("fail", "EvPwrCtrlModeAck = E8")),
    ("ev_grid_code_modified_at_start", [("src/lin-cp.c", "  LW(ch, l_bool, EvGridCodeStatusMod, TRUE);", "  LW(ch, l_bool, EvGridCodeStatusMod, FALSE);")],
     "j3068_2_values", (), ("fail", "does not show the standard's start value")),
    # the single-phase configuration (SINGLE_PHASE in config.h, a configuration option: project decision, 2026-12-02): 8.3.12.3, the contacts the EV does not wire read zero
    # (changed 2026-12-02); before, they showed Not Available
    ("single_phase_configuration", [("include/config.h", "//#define SINGLE_PHASE\n", "#define SINGLE_PHASE\n")], "current_signals", (), ("pass", None)),
    # the CRC page of the paged exchanges: a device that sends none (SEND_CRC_PAGES off in the EV, in the SE, in both); then the CRC made wrong in ways both sides share, so that they
    # agree with each other and only the bench's own CRC shows it; then a receiver that does not look at the result, and a page count that includes the CRC page
    ("ev_sends_no_crc", [("include/config.h", "#define SEND_CRC_PAGES ", "#ifndef EV_CONFIG\n#define SEND_CRC_PAGES\n#endif\n")], "crc_pages", (1,), ("pass", None)),
    ("se_sends_no_crc", [("include/config.h", "#define SEND_CRC_PAGES ", "#ifdef EV_CONFIG\n#define SEND_CRC_PAGES\n#endif\n")], "crc_pages", (2,), ("pass", None)),
    ("no_device_sends_a_crc", [("include/config.h", "#define SEND_CRC_PAGES ", "")], "crc_pages", (3,), ("pass", None)),
    ("crc_without_the_page_number", [("src/paged_crc.c", "c3 = crc[3], b = page;", "c3 = crc[3], b = 0; (void)page;")], "crc_pages", (), ("fail", "do not carry the CRC-32")),
    ("crc_most_significant_byte_first", [("src/paged_crc.c", "bytes[i] = (uint8_t)~p->tx[i];", "bytes[3U - i] = (uint8_t)~p->tx[i];"), ("src/paged_crc.c", "(bytes[i] ^ (uint8_t)~p->rx[i])", "(bytes[3U - i] ^ (uint8_t)~p->rx[i])")],
     "crc_pages", (), ("fail", "do not carry the CRC-32")),
    ("crc_status_of_the_stage_before", [("src/paged_crc.c", "  if (p->peer_sends && p->rx_stage != stage_of(id_status)) found = CRC_STATUS_NO_CYCLE;\n", "  (void)id_status;\n")],
     "crc_pages", (), ("fail", "in the same stage")),
    ("crc_result_not_used", [("src/paged_crc.c", "page == CRC_PAGE && p->rx_status == CRC_STATUS_MATCH &&", "page == CRC_PAGE &&")], "crc_faults", (1,), ("fail", "as complete")),
    ("crc_mismatch_in_the_data_stage_used", [("src/paged_crc.c", "page == CRC_PAGE && p->rx_status == CRC_STATUS_MATCH &&", "page == CRC_PAGE &&")], "crc_data_stage", (), ("fail", "took values from cycles")),
    ("se_counts_the_crc_page", [("src/ids_handler.c", "      buffer[0] = se_id_status[ch];\n      buffer[1] = NUM_ID_PGS2SND - 1U + CONTROL_PAGE_COUNTED;", "      buffer[0] = se_id_status[ch];\n      buffer[1] = NUM_ID_PGS2SND + CONTROL_PAGE_COUNTED;")],
     "id_protocol", (), ("fail", "NumIDPages is not the number")),
    # the offer for every kind of EvMinCurrentX, with connection types that match and that do not (then every coding counts)
    ("offer_ev_minimum_not_available", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 0xFF")], "offer_limits", (255,), ("pass", None)),
    ("offer_ev_minimum_not_available_coding_counts", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 0xFF"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")], "offer_limits", (1255,), ("pass", None)),
    ("offer_ev_minimum_0_coding_counts", [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")], "offer_limits", (1000,), ("pass", None)),
    ("offer_ev_minimum_10_not_available_on_l2_l3", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 "),
                                                    ("src/lin-cp.c", "EvMinAmpsL2[ch] = EV_MIN_CURRENT_L; EvMinAmpsL3[ch] = EV_MIN_CURRENT_L;", "EvMinAmpsL2[ch] = 0xFF; EvMinAmpsL3[ch] = 0xFF;")], "offer_limits", (3010,), ("pass", None)),
    ("offer_to_a_single_phase_ev", [("include/config.h", "//#define SINGLE_PHASE\n", "#ifdef EV_CONFIG\n#define SINGLE_PHASE\n#endif\n")], "offer_limits", (2000,), ("pass", None)),
    # the contactor and the current limit as they were before 2026-12-24, one defect at a time
    ("a_pair_without_a_common_voltage_is_accepted", [("include/config.h", "#define SE_NOMINAL_VOLTAGE_LL 2080", "#define SE_NOMINAL_VOLTAGE_LL 0xFFFF"),
                                                     ("include/config.h", "#define EV_MAX_VOLTAGE_LN 2770", "#define EV_MAX_VOLTAGE_LN 0xFFFF"), ("include/config.h", "#define EV_MIN_VOLTAGE_LN 1200", "#define EV_MIN_VOLTAGE_LN 0xFFFF"),
                                                     ("src/lin-cp.c", "  return (valid_volts(se_ln) && valid_volts(ev_ln)) || (valid_volts(se_ll) && valid_volts(ev_ll));", "  return TRUE || (valid_volts(se_ln) && valid_volts(ev_ln)) || (valid_volts(se_ll) && valid_volts(ev_ll));")],
     "init_outcome", (3,), ("fail", "Complete")),
    ("offer_without_limits_when_the_minimum_is_not_available", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 0xFF"),
                                                                ("src/lin-cp.c", "  uint8_t v = req;\n  if ((ev_min", "  uint8_t v = req;\n  if (ev_min == NotAvail_8bit) return (v > 0U) ? 255U : 0U;\n  if ((ev_min")],
     "offer_limits", (255,), ("fail", "went out as 255")),
    ("contactor_waits_for_a_level_it_knows", [("src/pilot.c", "} else if (!pilot_check_state_C(ch, FILTER_NOM_THRESH)) {   /* 9.7.2.6", "} else if (pilot_check_state_B(ch, FILTER_HIGH_THRESH)) {   /* 9.7.2.6")],
     "cp_level_held", (78,), ("fail", "the contactor stays closed")),
    ("no_restart_after_cp_level_0", [EV_IGNORES_CP_0, ("src/pilot.c", "  if (restart) DetermineLINCPState(ch, startLIN);", "  (void)restart;")], "cp_level_held", (0,), ("fail", "10.8.3.1, 9.4.1.2")),
    ("restart_while_cp_is_at_level_0", [("src/pilot.c", "      if (cp0) { cp0_wait[ch] = TRUE; SetEvseState(ch, EVSE_LN); }", "      if (cp0) { restart = TRUE; SetEvseState(ch, EVSE_LN); }")], "cp_level_held", (20,), ("fail", "CP still at level 0")),
    ("the_old_sequence_goes_on_after_cp_level_0", [EV_IGNORES_CP_0, ("src/pilot.c", "      if (cp0) { cp0_wait[ch] = TRUE; SetEvseState(ch, EVSE_LN); }", "      if (cp0) SetEvseState(ch, EVSE_LN);")], "cp_0_for_a_second", (130001,), ("fail", "9.4.1.2")),
    ("deny_v_follows_the_cp_level_alone", [("src/lin-cp.c", "(se_contactor_closed_p(ch) || Pilot_Voltage[ch] == STATE_B", "(Pilot_Voltage[ch] == STATE_B")], "cp_level_glitch", (), ("fail", "Deny_V on the wire")),
    ("the_setting_goes_back_when_the_contactor_closes", [("src/pilot.c", "    case EVSE_LR:   /* 9.7.3.2: the setting of the energy management stays */\n",
                                                          "    case EVSE_LR:\n      evse_set_c(&(evse_state[ch]), evse_state[ch].default_c);\n")], "setting_stays", (), ("fail", "10 A set before the plug-in")),
    # the control sequence after something has gone wrong: a cord that does not fit, then one that does; an SE that finds the pair incompatible when the EV does not; an SE that is slow
    ("ev_stops_and_gets_a_new_connection", [SMALL_CORD_MIN, SMALL_CORD_TYPE], "new_connection_after_failure", (), ("pass", None)),
    ("se_refuses_what_the_ev_accepts", [SE_REFUSES], "init_fails_at_the_se", (), ("pass", None)),
    ("se_slow_in_the_second_selection", [SE_SLOW], "old_timer_ends_with_the_sequence", (), ("pass", None)),
    # ... and the behaviour from before 2026-12-24, one defect at a time
    ("ev_ignores_cp_level_0", [EV_IGNORES_CP_0], "ev_reads_level_0", (1500,), ("fail", "Table 9")),
    ("se_never_restarts_a_failed_init", [SE_REFUSES, ("include/config.h", "#define SE_RESTART_RETRIES 3 ", "#define SE_RESTART_RETRIES 0 ")], "init_fails_at_the_se", (), ("fail", "10.4.2.1: the SE held its Error for")),
    ("ev_forgets_tinit_when_it_has_completed", [SE_REFUSES, ("src/lin-cp.c", "    EvStatusInit[ch] = Complete;\n    LW(ch, l_u8, EvStatusInit, EvStatusInit[ch]);\n", "    unschedule(init_timeout(ch));\n    EvStatusInit[ch] = Complete;\n    LW(ch, l_u8, EvStatusInit, EvStatusInit[ch]);\n")],
     "init_fails_at_the_se", (), ("fail", "10.4.1.1")),
    ("ev_counts_headers_in_op_only", [("src/lin-cp.c", "  if (lin_word & 0x0003U) schedule_and_reset(", "  if ((lin_word & 0x0003U) && (SeStatusInit[ch] == Complete) && (EvStatusInit[ch] == Complete)) schedule_and_reset(")],
     "headers_stop_s2_open", (0,), ("fail", "10.7.1.2")),
    ("ev_forgets_the_users_request", [("src/pilot.c", "    case EV_B1:\n      hal_ev_state_set(ch, 'B');\n", "    case EV_B1:\n      hal_ev_state_set(ch, 'B');\n      enable_desire_to_charge(ch, CHARGING_DISABLED_UNLOCK_REQ);\n")],
     "user_stop_outlasts_a_restart", (), ("fail", "9.8.2.1")),
    ("se_tglitch_over_at_once_in_a_second_pass", [("src/pilot.c", "(uint32_t)((GetCurrentRTITime() | 1U) - lr_away_since[ch]) >= T_GLITCH) {   /* | 1", "(uint32_t)(GetCurrentRTITime() - lr_away_since[ch]) >= T_GLITCH) {   /* | 1")],
     "state_passes_in_one_tick", (0,), ("fail", "Tglitch: 0.5 s")),
    ("ev_tglitch_over_at_once_in_a_second_pass", [("src/pilot.c", "(uint32_t)((GetCurrentRTITime() | 1U) - ev_cp0_since[ch])", "(uint32_t)(GetCurrentRTITime() - ev_cp0_since[ch])")],
     "state_passes_in_one_tick", (1,), ("fail", "Tglitch: 0.5 s")),
    ("ev_shows_its_fault_in_the_wrong_task", [("src/lin-cp.c", "  } else if (EvStatusVer[ch] == Complete && SeStatusVer[ch] == Complete) {", "  } else if (EvStatusVer[ch] == Complete) {")], "internal_fault", (7,), ("fail", "away from its start value")),
    ("ev_counts_init_frames_of_the_old_sequence", [("src/lin-cp.c", "      LFC(ch, SeNomVoltages);\n      LFC(ch, SeMaxCurrents);\n      SeNomVoltagesRcvd[ch] = FALSE;\n      SeMaxCurrentsRcvd[ch] = FALSE;\n", "")], "old_init_frames", (), ("fail", "Init frames of the old control sequence")),
    ("ev_keeps_the_users_request_after_an_unplug", [("src/pilot.c", "    enable_desire_to_charge(ch, CHARGING_DISABLED_UNLOCK_REQ);\n", "")], "user_stop_outlasts_a_restart", (), ("fail", "9.8: the next session")),
    ("se_restarts_during_the_evs_error", [SMALL_CORD_MIN, SMALL_CORD_TYPE], "se_restart_ends_the_hold", (), ("pass", None)),
    ("ev_goes_on_with_its_error", [SMALL_CORD_MIN, SMALL_CORD_TYPE, ("src/lin-cp.c", "(fail_holding[ch] || fail_stopped[ch]) && EvStatusVer[ch] == Complete) ev_take_part_again(ch);", "FALSE) ev_take_part_again(ch);")],
     "se_restart_ends_the_hold", (), ("fail", "10.2.2.3")),
    ("ev_needs_10_a_on_every_line", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10")], "setting_per_contact", (1,), ("pass", None)),
    ("se_offers_0_a_on_a_contact_the_ev_needs", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10"), ("src/lin-cp.c", "return (bool)(ev_min != 0U && ev_min < Error8bit);", "(void)ev_min; return FALSE;")],
     "setting_per_contact", (1,), ("fail", "9.6.2.5")),
    ("se_forgets_its_stop_in_sleep", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10"), ("src/lin-cp.c", "    return (bool)(setting_0[ch] && SchedulePicker[ch] != StartNull", "    return (bool)(FALSE && setting_0[ch] && SchedulePicker[ch] != StartNull")],
     "setting_per_contact", (1,), ("fail", "the SE woke the EV")),
    ("ev_takes_only_1_v_for_level_0", [("src/pilot.c", "      (!ev_cp0[ch] && !pilot_check_below_level_6(ch, FILTER_HIGH_THRESH))) {", "      (!ev_cp0[ch] && !pilot_check_state_E(ch, FILTER_HIGH_THRESH))) {")], "ev_reads_level_0", (1500,), ("fail", "Table 9")),
    ("ev_built_without_a_configuration", NOT_CONFIGURED, "unconfigured_ev", (30,), ("pass", None)),
    ("se_does_not_wait_for_late_values", [("include/config.h", "#define SE_UNCONFIGURED_TIME 1000U ", "#define SE_UNCONFIGURED_TIME 100U ")], "unconfigured_ev", (20,), ("fail", "0 expected")),
    ("se_starts_over_with_an_unconfigured_ev", [("src/lin-cp.c", "&& !ev_unconfigured[ch] && (init_restarts[ch]", "&& (init_restarts[ch]")], "unconfigured_ev", (0,), ("fail", "10.4.2")),
    ("se_opens_at_once_at_0_v", [("src/pilot.c", "      if (!LINPermitVoltage[ch] || !se_contactor_stays_p(ch) ||", "      if (pilot_check_state_E(ch, FILTER_HIGH_THRESH)) {\n        cp0 = TRUE;\n      } else if (!LINPermitVoltage[ch] || !se_contactor_stays_p(ch) ||")], "cp_level_glitch", (), ("fail", "0.8 s at 0.0 V")),
    ("se_leaves_0_v_to_the_ev_in_init", [("src/pilot.c", "      restart = se_level_0_over(ch);\n      if (cp0_wait[ch] || restart)", "      restart = (bool)(cp0_wait[ch] && se_level_0_over(ch));\n      if (cp0_wait[ch] || restart)")], "cp_0_for_a_second", (130021,), ("fail", "9.4.1.2")),
    ("se_leaves_0_v_to_the_ev_in_version_selection", [("src/pilot.c", "        restart = se_level_0_over(ch);\n#if", "        restart = FALSE;\n#if")], "cp_0_for_a_second", (130041,), ("fail", "9.4.1.2")),
    # PWM charging (both sides built with it, but where the name says otherwise)
    ("pwm_charging_session", PWM, "pwm_session", (), ("pass", None)),
    ("pwm_the_ev_sleeps", PWM, "pwm_sleep", (), ("pass", None)),
    ("pwm_stop_the_ev_leaves_s2_closed", PWM, "pwm_stop", (0,), ("pass", None)),
    ("pwm_stop_of_5_ms", PWM, "pwm_stop", (5,), ("pass", None)),
    ("pwm_stop_of_300_ms", PWM, "pwm_stop", (300,), ("pass", None)),
    ("pwm_stop_of_4000_ms", PWM, "pwm_stop", (4000,), ("pass", None)),
    ("pwm_not_after_lin_gone_for_3000_ms", PWM, "pwm_not_after_lin", (3000,), ("pass", None)),
    ("pwm_not_after_lin_gone_for_8000_ms", PWM, "pwm_not_after_lin", (8000,), ("pass", None)),
    ("pwm_not_after_lin_gone_for_8500_ms", PWM, "pwm_not_after_lin", (8500,), ("pass", None)),
    ("pwm_not_after_lin_gone_for_9000_ms", PWM, "pwm_not_after_lin", (9000,), ("pass", None)),
    ("pwm_after_a_loss_of_lin", PWM + [("src/lin-cp.c", "return (bool)(se_lin_on_trial_p(ch) && ev_answered[ch]", "return (bool)(ev_answered[ch]")], "pwm_not_after_lin", (8500,), ("fail", "5.3.1.4")),
    ("pwm_not_after_900_ms_at_0_v", PWM, "pwm_not_after_a_dip", (900,), ("pass", None)),
    ("pwm_not_after_3000_ms_at_0_v", PWM, "pwm_not_after_a_dip", (3000,), ("pass", None)),
    ("pwm_time_runs_on_at_0_v", PWM + [("src/pilot.c", "        if (se_cp_level_0_p(ch)) {                 /* the time to PWM", "        if (FALSE) {                 /* the time to PWM")], "pwm_not_after_a_dip", (900,), ("fail", "5.3.1.4")),
    ("pwm_no_diode_for_800_ms", PWM, "pwm_diode_lost", (800,), ("pass", None)),
    ("pwm_no_diode_for_3000_ms", PWM, "pwm_diode_lost", (3000,), ("pass", None)),
    ("pwm_cp_held_at_0_tenths_of_a_volt", PWM, "pwm_cp_level_held", (0,), ("pass", None)),
    ("pwm_cp_held_at_15_tenths_of_a_volt", PWM, "pwm_cp_level_held", (15,), ("pass", None)),
    ("pwm_cp_held_at_30_tenths_of_a_volt", PWM, "pwm_cp_level_held", (30,), ("pass", None)),
    ("pwm_cp_held_at_43_tenths_of_a_volt", PWM, "pwm_cp_level_held", (43,), ("pass", None)),
    ("pwm_cp_held_at_60_tenths_of_a_volt", PWM, "pwm_cp_level_held", (60,), ("pass", None)),
    ("pwm_cp_held_at_78_tenths_of_a_volt", PWM, "pwm_cp_level_held", (78,), ("pass", None)),
    ("pwm_cp_held_at_102_tenths_of_a_volt", PWM, "pwm_cp_level_held", (102,), ("pass", None)),
    ("pwm_cp_held_at_120_tenths_of_a_volt", PWM, "pwm_cp_level_held", (120,), ("pass", None)),
    ("pwm_random_0", PWM, "pwm_random", (0,), ("pass", None)),
    ("pwm_random_1", PWM, "pwm_random", (1,), ("pass", None)),
    ("pwm_random_2", PWM, "pwm_random", (2,), ("pass", None)),
    ("pwm_random_3", PWM, "pwm_random", (3,), ("pass", None)),
    ("pwm_random_4", PWM, "pwm_random", (4,), ("pass", None)),
    ("pwm_random_5", PWM, "pwm_random", (5,), ("pass", None)),
    ("pwm_se_and_an_ev_that_lists_no_pwm", PWM_SE_ONLY + [EV_NEVER_CHOOSES], "pwm_and_an_ev_on_lin", (0,), ("pass", None)),
    ("pwm_se_and_an_ev_that_lists_pwm", PWM + [EV_NEVER_CHOOSES], "pwm_and_an_ev_on_lin", (1,), ("pass", None)),
    ("pwm_chosen_by_the_ev", PWM + [EV_CHOOSES_0], "ev_chooses_pwm", (), ("pass", None)),
    ("pwm_not_above_480_v", PWM + [SUPPLY_600_V], "pwm_fallback", (1,), ("pass", None)),
    ("pwm_noise_1030_seed_2", PWM, "pwm_noise", (2001030,), ("pass", None)),
    ("pwm_noise_1030_seed_3", PWM, "pwm_noise", (3001030,), ("pass", None)),
    ("pwm_noise_104020_seed_2", PWM, "pwm_noise", (2104020,), ("pass", None)),
    ("pwm_noise_104020_seed_3", PWM, "pwm_noise", (3104020,), ("pass", None)),
    ("pwm_noise_105200_seed_2", PWM, "pwm_noise", (2105200,), ("pass", None)),
    ("pwm_noise_105200_seed_3", PWM, "pwm_noise", (3105200,), ("pass", None)),
    ("pwm_noise_1030", PWM, "pwm_noise", (1030,), ("pass", None)),
    ("pwm_noise_2200", PWM, "pwm_noise", (2200,), ("pass", None)),
    ("pwm_noise_3400", PWM, "pwm_noise", (3400,), ("pass", None)),
    ("pwm_noise_4014", PWM, "pwm_noise", (4014,), ("pass", None)),
    ("pwm_noise_5200", PWM, "pwm_noise", (5200,), ("pass", None)),
    ("pwm_noise_6010", PWM, "pwm_noise", (6010,), ("pass", None)),
    ("pwm_noise_7010", PWM, "pwm_noise", (7010,), ("pass", None)),
    ("pwm_noise_8010", PWM, "pwm_noise", (8010,), ("pass", None)),
    ("pwm_noise_104020", PWM, "pwm_noise", (104020,), ("pass", None)),
    ("pwm_noise_105200", PWM, "pwm_noise", (105200,), ("pass", None)),
    ("pwm_noise_106015", PWM, "pwm_noise", (106015,), ("pass", None)),
    ("pwm_noise_107015", PWM, "pwm_noise", (107015,), ("pass", None)),
    ("pwm_duty_5_per_cent", PWM + EV_80_A, "pwm_duty_edges", (5,), ("pass", None)),
    ("pwm_duty_8_per_cent", PWM + EV_80_A, "pwm_duty_edges", (8,), ("pass", None)),
    ("pwm_duty_10_per_cent", PWM + EV_80_A, "pwm_duty_edges", (10,), ("pass", None)),
    ("pwm_duty_85_per_cent", PWM + EV_80_A, "pwm_duty_edges", (85,), ("pass", None)),
    ("pwm_duty_96_per_cent", PWM + EV_80_A, "pwm_duty_edges", (96,), ("pass", None)),
    ("pwm_edges_wait_6050", PWM, "pwm_edges_wait", (6050,), ("pass", None)),
    ("pwm_edges_wait_16050", PWM, "pwm_edges_wait", (16050,), ("pass", None)),
    ("pwm_edges_wait_32050", PWM, "pwm_edges_wait", (32050,), ("pass", None)),
    ("pwm_edges_wait_6100", PWM, "pwm_edges_wait", (6100,), ("pass", None)),
    ("pwm_edges_wait_16100", PWM, "pwm_edges_wait", (16100,), ("pass", None)),
    ("pwm_edges_wait_32100", PWM, "pwm_edges_wait", (32100,), ("pass", None)),
    ("pwm_edges_wait_1006050", PWM, "pwm_edges_wait", (1006050,), ("pass", None)),
    ("pwm_edges_wait_1032100", PWM, "pwm_edges_wait", (1032100,), ("pass", None)),
    ("pwm_edges_wait_6130", PWM, "pwm_edges_wait", (6130,), ("pass", None)),
    ("pwm_edges_wait_1006130", PWM, "pwm_edges_wait", (1006130,), ("pass", None)),
    ("pwm_edges_wait_3006130", PWM, "pwm_edges_wait", (3006130,), ("pass", None)),
    ("ev_loses_a_pulse_shorter_than_the_wait", PWM + [("src/lincp.c", "    hal_pilot_window_restart();   /* this may be the edge of the next pulse", "    /* this may be the edge of the next pulse")], "pwm_edges_wait", (6130,), ("fail", "the supply was interrupted")),
    ("pwm_edges_wait_57130", PWM, "pwm_edges_wait", (57130,), ("pass", None)),
    ("pwm_edges_wait_1016130", PWM, "pwm_edges_wait", (1016130,), ("pass", None)),
    ("pwm_edges_wait_1016160", PWM, "pwm_edges_wait", (1016160,), ("pass", None)),
    ("pwm_edges_wait_1057130", PWM, "pwm_edges_wait", (1057130,), ("pass", None)),
    ("pwm_plug_in_phases_6130", PWM, "pwm_plug_in_phases", (6130,), ("pass", None)),
    ("pwm_plug_in_phases_16130", PWM, "pwm_plug_in_phases", (16130,), ("pass", None)),
    ("pwm_plug_in_phases_57130", PWM, "pwm_plug_in_phases", (57130,), ("pass", None)),
    ("pwm_plug_in_phases_80130", PWM, "pwm_plug_in_phases", (80130,), ("pass", None)),
    ("pwm_missed_and_late_2016", PWM, "pwm_missed_and_late", (2016,), ("pass", None)),
    ("pwm_missed_and_late_5016", PWM, "pwm_missed_and_late", (5016,), ("pass", None)),
    ("pwm_missed_and_late_20016", PWM, "pwm_missed_and_late", (20016,), ("pass", None)),
    ("pwm_missed_and_late_20032", PWM, "pwm_missed_and_late", (20032,), ("pass", None)),
    ("pwm_missed_and_late_1020016", PWM, "pwm_missed_and_late", (1020016,), ("pass", None)),
    ("pwm_missed_and_late_2020016", PWM, "pwm_missed_and_late", (2020016,), ("pass", None)),
    ("pwm_missed_and_late_10003016", PWM, "pwm_missed_and_late", (10003016,), ("pass", None)),
    ("pwm_missed_and_late_10003032", PWM, "pwm_missed_and_late", (10003032,), ("pass", None)),
    ("pwm_missed_and_late_20003032", PWM, "pwm_missed_and_late", (20003032,), ("pass", None)),
    ("pwm_missed_and_late_21003032", PWM, "pwm_missed_and_late", (21003032,), ("pass", None)),
    ("pwm_missed_and_late_22003016", PWM, "pwm_missed_and_late", (22003016,), ("pass", None)),
    ("pwm_edges_wait_4016130", PWM, "pwm_edges_wait", (4016130,), ("pass", None)),
    ("pwm_edges_wait_4032130", PWM, "pwm_edges_wait", (4032130,), ("pass", None)),
    ("pwm_plug_in_phases_1016130", PWM, "pwm_plug_in_phases", (1016130,), ("pass", None)),
    ("pwm_plug_in_phases_1057130", PWM, "pwm_plug_in_phases", (1057130,), ("pass", None)),
    ("pwm_plug_in_phases_1006130", PWM, "pwm_plug_in_phases", (1006130,), ("pass", None)),
    ("pwm_all_phases_1130", PWM, "pwm_all_phases", (1130,), ("pass", None)),
    ("pwm_lower_offer_100", PWM, "pwm_lower_offer", (100,), ("pass", None)),
    ("pwm_lower_offer_1130", PWM, "pwm_lower_offer", (1130,), ("pass", None)),
    ("pwm_lower_offer_160", PWM, "pwm_lower_offer", (160,), ("pass", None)),
    ("late_edges_outvote_a_lower_offer", PWM + [("src/pilot.c", "    if (pwm_duty_count[ch] && most + PWM_BAND < 10U * (uint16_t)Majority_Duty_Cycle[ch]) duty_ring_add(ch, most);\n", "    if (pwm_duty_count[ch] && Majority_Duty_Cycle[ch]) duty_ring_add(ch, (most + PWM_BAND < 10U * (uint16_t)Majority_Duty_Cycle[ch]) ? most : (uint16_t)(10U * Majority_Duty_Cycle[ch]));\n"), ("src/pilot.c", "  if (Majority_Duty_Cycle[ch] == 0U || tenths + PWM_BAND >= 10U * (uint16_t)Majority_Duty_Cycle[ch]) pwm_sure_at", "  pwm_sure_at")], "pwm_lower_offer", (1130,), ("fail", "was not followed within 5 s")),
    ("any_good_measurement_starts_the_3_s_again", PWM + [("src/pilot.c", "  if (Majority_Duty_Cycle[ch] == 0U || tenths + PWM_BAND >= 10U * (uint16_t)Majority_Duty_Cycle[ch]) pwm_sure_at", "  pwm_sure_at")], "pwm_lower_offer", (200000000,), ("fail", "was not followed within 5 s")),
    ("pwm_lower_offer_one_short_tick_in_5", PWM, "pwm_lower_offer", (5000000,), ("pass", None)),
    ("pwm_lower_offer_one_short_tick_in_20", PWM, "pwm_lower_offer", (20000000,), ("pass", None)),
    ("pwm_lower_offer_one_short_tick_in_100", PWM, "pwm_lower_offer", (100000000,), ("pass", None)),
    ("pwm_lower_offer_one_short_tick_in_200", PWM, "pwm_lower_offer", (200000000,), ("pass", None)),
    ("pwm_lower_offer_one_short_tick_in_400", PWM, "pwm_lower_offer", (400000000,), ("pass", None)),
    ("pwm_digital_at_the_plug_in", PWM, "pwm_digital", (0,), ("pass", None)),
    ("pwm_digital_after_an_offer", PWM, "pwm_digital", (1,), ("pass", None)),
    ("ev_closes_s2_at_5_per_cent", PWM + [("src/pilot.c", "    if (PWM_OFFER_P(ch)) {  ", "    if (PILOT_PRESENT(ch)) {  ")], "pwm_digital", (0,), ("fail", "S2 closed")),
    ("ev_keeps_s2_closed_at_5_per_cent", PWM + [("src/pilot.c", "    if (PWM_OFFER_P(ch)) {  ", "    if (PILOT_PRESENT(ch)) {  ")], "pwm_digital", (1,), ("fail", "S2 is still closed")),
    ("lock_at_a_pwm_station_without_pwm", [INLET_LOCK], "lock_at_a_pwm_station", (0,), ("pass", None)),
    ("lock_at_a_pwm_offer", PWM + [INLET_LOCK], "lock_at_a_pwm_station", (1,), ("pass", None)),
    ("lock_at_5_per_cent", PWM + [INLET_LOCK], "lock_at_a_pwm_station", (2,), ("pass", None)),
    ("ev_holds_the_connector_for_nothing", [INLET_LOCK, ("src/pilot.c", "#define CAN_CHARGE_ON_PWM_P(ch) FALSE ", "#define CAN_CHARGE_ON_PWM_P(ch) PILOT_PRESENT(ch) ")], "lock_at_a_pwm_station", (0,), ("fail", "holds the connector")),
    ("lock_over_a_restart_by_the_se", [INLET_LOCK], "lock_over_a_restart", (0,), ("pass", None)),
    ("lock_over_4_s_without_headers", [INLET_LOCK], "lock_over_a_restart", (1,), ("pass", None)),
    ("ev_takes_a_doubt_for_no_offer", PWM + [("src/pilot.c", "    if (PWM_present[ch] && most >= PWM_NO_OFFER) least", "    if (FALSE) least")], "pwm_edges_wait", (1006130,), ("fail", "the supply was interrupted")),
    ("ev_takes_a_short_gap_for_a_short_pulse", PWM + [("src/lincp.c", "gap_over[ch] = (bool)(late != 0U && level > PILOT_ABOVE_0_V);", "gap_over[ch] = FALSE;")], "pwm_edges_wait", (1057130,), ("fail", "the limit fell to")),
    ("ev_keeps_an_old_duty_for_ever", PWM + [("src/pilot.c", "  if ((uint32_t)((GetCurrentRTITime() | 1U) - pwm_sure_at[ch]) < PWM_UNSURE) {", "  if (TRUE) {")], "pwm_edges_wait", (2016100,), ("fail", "a lower offer was followed only after")),
    ("ev_takes_a_late_edge_for_the_pulse", PWM + [("src/lincp.c", "if (late == 0U && rise_late[ch] == 0U && fall_late[ch] == 0U) {", "if (TRUE) {")], "pwm_edges_wait", (16100,), ("fail", "more than the station offered")),
    ("pwm_edges_wait_and_a_lower_offer", PWM, "pwm_edges_wait", (2016100,), ("pass", None)),
    ("pwm_all_phases_50", PWM, "pwm_all_phases", (50,), ("pass", None)),
    ("pwm_all_phases_130", PWM, "pwm_all_phases", (130,), ("pass", None)),
    ("pwm_all_phases_200", PWM, "pwm_all_phases", (200,), ("pass", None)),
    ("pwm_all_phases_without_the_bounds", PWM + [("src/lincp.c", "if (late == 0U && rise_late[ch] == 0U && fall_late[ch] == 0U) {", "if (TRUE) {")], "pwm_all_phases", (130,), ("fail", "above the offer")),
    ("pwm_offer_drifts", PWM, "pwm_drift", (), ("pass", None)),
    ("pwm_pilot_gone_for_150_ms", PWM, "pwm_pilot_lost", (150,), ("pass", None)),
    ("pwm_pilot_gone_for_1500_ms", PWM, "pwm_pilot_lost", (1500,), ("pass", None)),
    ("pwm_for_an_unconfigured_ev", PWM, "unconfigured_ev_pwm", (0,), ("pass", None)),
    ("pwm_for_an_unconfigured_ev_of_version_2", PWM + [EV_LISTS_2_ONLY], "unconfigured_ev_pwm", (0,), ("pass", None)),
    ("pwm_for_an_unconfigured_ev_that_reads_one_entry", PWM + [EV_LISTS_2_ONLY, EV_READS_ONE_ENTRY], "unconfigured_ev_pwm", (0,), ("pass", None)),
    ("pwm_version_0_first_in_the_list", PWM + [EV_LISTS_2_ONLY, EV_READS_ONE_ENTRY, VERSION_0_FIRST],
     "unconfigured_ev_pwm", (0,), ("fail", "not configured")),
    ("pwm_not_for_an_unconfigured_ev_that_rules_it_out", PWM_SE_ONLY, "unconfigured_ev_pwm", (1,), ("pass", None)),
    ("pwm_not_for_a_sound_ev_1", PWM, "unconfigured_ev", (1,), ("pass", None)),
    ("pwm_not_for_a_sound_ev_5", PWM, "unconfigured_ev", (5,), ("pass", None)),
    ("pwm_not_for_a_sound_ev_8", PWM, "unconfigured_ev", (8,), ("pass", None)),
    ("pwm_not_for_a_sound_ev_15", PWM, "unconfigured_ev", (15,), ("pass", None)),
    ("pwm_not_for_a_sound_ev_20", PWM, "unconfigured_ev", (20,), ("pass", None)),
    # ... one rule at a time taken out
    ("pwm_for_an_unconfigured_ev_that_rules_it_out", PWM_SE_ONLY + [("src/lin-cp.c", "return (bool)(check_rcvd_pvers(ch, PVER_PWM) || !check_rcvd_pvers(ch, PVER_SLASH_1));", "(void)ch; return TRUE;")], "unconfigured_ev_pwm", (1,), ("fail", "J3068/1 4.2.2.1")),
    ("pwm_for_an_ev_with_late_values", PWM + [("include/config.h", "#define SE_UNCONFIGURED_TIME 1000U ", "#define SE_UNCONFIGURED_TIME 100U ")], "unconfigured_ev", (20,), ("fail", "0 expected")),
    ("ev_drops_its_limit_at_the_first_gap", PWM + [("src/pilot.c", "#define PWM_LOST   200UL", "#define PWM_LOST   0UL")], "pwm_pilot_lost", (150,), ("fail", "a gap of 150 ms")),
    ("ev_believes_every_period", PWM + [("src/lincp.c", "      if (((uint32_t)cycle_time + rise_late[ch] > period_min_ticks) && (cycle_time < (uint32_t)period_max_ticks + late) && (high_time[ch] < cycle_time)) {", "      if (cycle_time != 0) {")], "pwm_noise", (2200,), ("fail", "the EV's limit went")),
    ("ev_takes_the_last_period_for_the_duty", PWM + [("src/pilot.c", "  return (n & 1U) ? v[n >> 1] : (uint16_t)((v[(n >> 1) - 1U] + v[n >> 1]) >> 1);", "  return pwm_duty_ring[ch][(uint8_t)((pwm_duty_index[ch] + PWM_MEDIAN - 1U) % PWM_MEDIAN)];")], "pwm_noise", (1040,), ("fail", "the EV's limit went")),
    ("pwm_above_480_v", PWM + [SUPPLY_600_V, ("include/config.h", "(SE_NOMINAL_VOLTAGE_LL > 4800)", "(SE_NOMINAL_VOLTAGE_LL > 48000)")], "pwm_fallback", (1,), ("fail", "5.3.2.2")),
    ("pwm_at_any_ev_on_lin", PWM_SE_ONLY + [EV_NEVER_CHOOSES, ("src/lin-cp.c", "pvers_rcvd[ch] && check_rcvd_pvers(ch, PVER_PWM)); }", "TRUE); }")], "pwm_and_an_ev_on_lin", (0,), ("fail", "J3068/1 4.2.2.1")),
    ("pwm_choice_refused", PWM + [EV_CHOOSES_0, ("src/protocol_version_handler.c", "  /* PVER_PWM is in the list", "  if (pver == PVER_PWM) return FALSE;\n  /* PVER_PWM is in the list")], "ev_chooses_pwm", (), ("fail", "9.5.2.5")),
    ("pwm_choice_hardly_sent", PWM + [EV_CHOOSES_0, ("src/lin-cp.c", "++pwm_lists[ch] > 3U", "++pwm_lists[ch] > 1U")], "ev_chooses_pwm", (), ("fail", "9.5.4.1")),
    ("pwm_duty_stays_while_charging", PWM + [("src/pilot.c", "          SetPilotDutyCycle(ch, evse_state[ch].duty);             /* 6.2.3.1", "          /* 6.2.3.1")], "pwm_session", (), ("fail", "6.2.3.1")),
    ("pwm_opens_at_once_at_0_v", PWM + [("src/pilot.c", "      if (pilot_check_state_B(ch, FILTER_HIGH_THRESH)) {          /* the EV has opened S2 */", "      if (pilot_check_state_E(ch, FILTER_HIGH_THRESH)) {\n        cp0 = TRUE;\n      } else if (pilot_check_state_B(ch, FILTER_HIGH_THRESH)) {")], "pwm_cp_level_held", (0,), ("fail", "Tglitch")),
    ("pwm_stop_waits_3_s_for_the_ev", PWM + [("src/pilot.c", "c2_stop_since[ch]) >= T_RAMPDOWN) {", "c2_stop_since[ch]) >= T_SEOPEN) {")], "pwm_stop", (0,), ("fail", "9.7.5.3")),
    ("pwm_stop_is_taken_back", PWM + [("src/pilot.c", "        if (se_pwm_offer_p(ch) && !c2_stop_since[ch]) {", "        if (se_pwm_offer_p(ch)) {\n          c2_stop_since[ch] = 0;")], "pwm_stop", (300,), ("fail", "Appendix E")),
    ("pwm_again_after_a_short_pause", PWM + [("include/lin-cp.h", "#define  PWM_PAUSE     3*RTI", "#define  PWM_PAUSE     0*RTI")], "pwm_stop", (1500,), ("fail", "Appendix E")),
    ("pwm_for_a_moment_in_a_stop", PWM + [("src/pilot.c", "        SetEvseState(ch, (c2_stop_since[ch] || !se_pwm_offer_p(ch)) ? EVSE_B1 : EVSE_B2);\n      } else if ((charge", "        SetEvseState(ch, EVSE_B2);\n      } else if ((charge")], "pwm_stop", (4000,), ("fail", "Appendix E")),
    ("pwm_diode_not_checked_while_charging", PWM + [("src/pilot.c", "(!c2_stop_since[ch] && Negative_Pilot_Voltage[ch] != STATE_F)", "FALSE")], "pwm_diode_lost", (3000,), ("fail", "J1772 E.1")),
    ("pwm_for_an_ev_that_has_not_chosen_at_tpwm", PWM + [EV_NEVER_CHOOSES, ("src/lin-cp.c", "{ return (bool)!ev_answered[ch]; }", "{ (void)ch; return TRUE; }")], "pwm_and_an_ev_on_lin", (1,), ("fail", "10.3.2.1")),
    ("pwm_duty_84_for_50_a", [("src/pilot.c", "  if (amp <= 51) return", "  if (amp < 50) return"), ("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 100"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 100"), ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 0")], "pwm_duty_cap", (80,), ("fail", "Table 6")),
    ("pwm_ignores_voltages_between_the_levels", PWM + [("src/pilot.c", "      } else if (!pilot_check_state_C(ch, FILTER_NOM_THRESH) ||   /* anything but CP level 6 opens", "      } else if (   /* anything but CP level 6 opens")], "pwm_cp_level_held", (78,), ("fail", "Tglitch")),
    ("pwm_stop_opens_the_contactor_under_load", PWM + [("src/pilot.c", "          c2_stop_since[ch] = GetCurrentRTITime() | 1U;\n          SetPilotDutyCycle(ch, 100);\n", "          SetEvseState(ch, EVSE_B1);\n")], "pwm_session", (), ("fail", "an ordinary stop")),
    # another maker's EV controller, as its maker describes it
    ("another_makers_ev", ANOTHER_EV, "another_makers_ev", (0,), ("pass", None)),
    ("another_makers_ev_at_an_se_with_pwm", PWM + ANOTHER_EV, "another_makers_ev", (0,), ("pass", None)),
    ("another_makers_ev_not_configured", ANOTHER_EV + NOT_CONFIGURED, "another_makers_ev", (1,), ("pass", None)),
    ("another_makers_ev_not_configured_at_an_se_with_pwm", PWM + ANOTHER_EV + NOT_CONFIGURED, "another_makers_ev", (2,), ("pass", None)),
    ("another_makers_ev_and_version_0_first", PWM + ANOTHER_EV + [VERSION_0_FIRST], "another_makers_ev", (0,), ("fail", "looks at the first version only")),
    ("another_makers_ev_gives_up_before_the_change_to_pwm", PWM + ANOTHER_EV + NOT_CONFIGURED + [("include/config.h", "#define SE_UNCONFIGURED_TIME 1000U ", "#define SE_UNCONFIGURED_TIME 60000U ")], "another_makers_ev", (2,), ("fail", "the EV gave up")),
    ("se_restarts_at_level_0", [("src/lin-cp.c", "  if (SchedulePicker[ch] == StartVer && se_cp_level_0_p(ch)) return;\n", "")], "dead_bus_at_level_0", (300020,), ("fail", "with CP still there")),
    ("ev_without_proximity_at_level_0", [NO_PROX], "ev_reads_level_0", (1500,), ("pass", None)),
    ("ev_chooses_a_version_at_level_0", [NO_PROX, ("src/lin-cp.c", "        !ev_cp_level_0_p(ch)) { ", "        TRUE) { ")], "ev_reads_level_0", (1500,), ("fail", "no charging within 8 s of the end")),
    ("stopped_ev_and_a_silent_station", [NO_SE_SLEEP], "stopped_ev_takes_part_again", (0,), ("pass", None)),
    ("stopped_ev_and_a_power_loss", [NO_SE_SLEEP], "stopped_ev_takes_part_again", (1,), ("pass", None)),
    ("stopped_ev_and_a_restart", [NO_SE_SLEEP], "stopped_ev_takes_part_again", (2,), ("pass", None)),
    ("stopped_ev_stays_stopped", [NO_SE_SLEEP, ("src/lin-cp.c", "(fail_holding[ch] || fail_stopped[ch]) && EvStatusVer[ch] == Complete) ev_take_part_again(ch);", "FALSE) ev_take_part_again(ch);"),
                                  ("src/lin-cp.c", "        ev_take_part_again(ch);\n        InitializeLINvariables(ch);\n", "        InitializeLINvariables(ch);\n")], "stopped_ev_takes_part_again", (2,), ("fail", "does not take part again")),
    ("ev_gives_no_minimum_current", [NO_EV_MIN], "setting_per_contact", (0,), ("pass", None)),
    ("ev_without_a_minimum_draws_nothing", [NO_EV_MIN, ("src/pilot.c", "((EV_MIN_CURRENT_L < 254U) && (cordset_max_c < EV_MIN_CURRENT_L))", "(cordset_max_c < EV_MIN_CURRENT_L)")], "setting_per_contact", (0,), ("fail", "no single-phase supply")),
    ("another_ev_gives_an_error_as_its_maximum_voltage", EV_MAX_LL_ERROR, "init_fails_at_the_se", (), ("pass", None)),
    ("se_accepts_an_error_as_a_maximum_voltage", EV_MAX_LL_ERROR + [("src/lin-cp.c", "((EvMaxVoltsLL[ch] <= MaxValidVoltage) && (EvMaxVoltsLL[ch] >= SeNomVoltsLL[ch]))", "(EvMaxVoltsLL[ch] >= SeNomVoltsLL[ch])")],
     "init_fails_at_the_se", (), ("fail", "10.4.2")),
    ("ev_drops_its_restart_code_too_early", [("src/lin-cp.c", "        clear_info_codes_but_restarts(ch);", "        clear_all_info_codes(ch);")], "dead_bus_at_level_0", (175030,), ("fail", "0x16")),
    ("another_ev_chooses_during_the_ses_error", [EV_CHOOSES_ANYWAY], "late_choice_keeps_the_error", (), ("pass", None)),
    ("a_late_choice_ends_the_error", [EV_CHOOSES_ANYWAY, ("src/lin-cp.c", "              if (SeStatusVer[ch] == Error2bit) {\n", "              if (SeStatusVer[ch] == Error2bit) {\n                if (EvStatusVer[ch] == Complete) SchedulePicker[ch] = StartVer;\n")], "late_choice_keeps_the_error", (), ("fail", "10.3.2.1")),
    ("a_residual_current_trip_counts_as_a_fault", [("src/pilot.c", "(charge_control[ch] & CHARGING_DISABLED_ERROR) != 0", "(charge_control[ch] & CHARGE_CONTROL_FAULTS) != 0")], "rcd_trip", (), ("fail", "residual-current trip")),
    ("se_shows_its_error_before_s2_opens", [("src/lin-cp.c", " && (Pilot_Voltage[ch] == STATE_B || (uint32_t)(GetCurrentRTITime() - fault_deny_at[ch]) >= T_SEOPEN)) {", ") {")], "internal_fault", (0,), ("fail", "before the EV had opened S2")),
    ("se_offers_0_a_for_ever", [("src/lin-cp.c", "  if (zero == setting_0[ch]) return;", "  if (zero || !zero) return;")], "setting_of_zero", (1,), ("fail", "does not say that its energy management")),
    ("the_pause_never_ends", [("src/lin-cp.c", "overcurrent[ch] || (uint32_t)(GetCurrentRTITime() - pause_since[ch]) >= SE_ZERO_PAUSE)", "overcurrent[ch])")], "setting_of_zero", (2,), ("fail", "that is no pause")),
    ("the_pause_stays_when_the_contactor_opens", [("src/lin-cp.c", "return (bool)(se_supplies_on_lin_p(ch) && !check_remote_code(", "return (bool)((pausing[ch] || se_supplies_on_lin_p(ch)) && !check_remote_code("), ("src/pilot.c", "desire_to_charge_p(ch) && !SETTING_0_P(ch) && pilot", "desire_to_charge_p(ch) && pilot"), ("src/pilot.c", " || (!last_contactor_state[ch] && SETTING_0_P(ch))) {", ") {")], "setting_of_zero", (4,), ("fail", "closed the contactor for a pause")),
    ("the_second_pause_has_the_time_of_the_first", [("src/lin-cp.c", "    pause_since[ch] = GetCurrentRTITime();\n", "    if (!pause_since[ch]) pause_since[ch] = GetCurrentRTITime();\n")], "zero_pause_again", (0,), ("fail", "the time of the first")),
    ("a_fixed_load_does_not_end_the_pause", [("src/lin-cp.c", "    if (!may_pause(ch)) {  ", "    if (!se_supplies_on_lin_p(ch)) {  ")], "zero_pause_again", (1,), ("fail", "a fixed load reported in the pause")),
    ("the_code_stays_after_the_pause", [("src/lin-cp.c", "    (void)clear_info_code(ch, SEINFOENTRY_EMS_CHARGING_DELAYED);\n", "")], "setting_of_zero", (0,), ("fail", "still says 0x19")),
    ("the_contactor_closes_on_an_old_setting", [("src/pilot.c", "desire_to_charge_p(ch) && !SETTING_0_P(ch) && pilot", "desire_to_charge_p(ch) && pilot"), ("src/pilot.c", " || (!last_contactor_state[ch] && SETTING_0_P(ch))) {", ") {")], "zero_as_it_closes", (), ("fail", "closed after a setting of 0 A")),
    ("a_load_in_the_pause_is_ignored", [("src/lin-cp.c", "    overcurrent[ch] = TRUE;", "    (void)0;")], "zero_pause_load", (0,), ("fail", "9.7.3.5")),
    ("a_load_of_2_a_ends_the_pause", [("src/lin-cp.c", "#define PAUSE_LOAD_A     3U", "#define PAUSE_LOAD_A     2U")], "zero_pause_load", (2,), ("fail", "without an overcurrent ended")),
    ("not_available_is_a_load", [("src/lin-cp.c", "amps >= PAUSE_LOAD_A && amps <= 250U", "amps >= PAUSE_LOAD_A")], "zero_pause_load", (3,), ("fail", "without an overcurrent ended")),
    ("only_l1_is_looked_at", [("src/lin-cp.c", " || is_load(LR(ch, l_u8, EvPresentCurrentL2)) || is_load(LR(ch, l_u8, EvPresentCurrentL3)))", ")")], "zero_pause_load", (1,), ("fail", "9.7.3.5")),
    ("a_report_without_a_load_changes_nothing", [("src/lin-cp.c", "    load_since[ch] = 0;\n  } else if", "    (void)0;\n  } else if")], "zero_pause_load", (4,), ("fail", "9.7.3.5")),
    ("a_gap_in_the_reports_changes_nothing", [("src/lin-cp.c", "!load_since[ch] || (uint32_t)(now - load_last[ch]) >= T_NOLIN", "!load_since[ch]")], "zero_pause_load", (9,), ("fail", "without an overcurrent ended")),
    ("the_overcurrent_is_forgotten_at_a_restart", [("src/lin-cp.c", "      if (overcurrent[ch]) (void)set_info_code(ch, SEINFOENTRY_OVERCURRENT);\n    }\n  }\n  if (zero ==", "      if (overcurrent[ch]) { (void)set_info_code(ch, SEINFOENTRY_OVERCURRENT); overcurrent[ch] = FALSE; }\n    }\n  }\n  if (zero ==")], "zero_pause_load", (7,), ("fail", "not said again")),
    ("a_fixed_load_is_forgotten_at_the_plug_in", [("src/lin-cp.c", "previous connection\n        say_fixed_load(ch);\n", "previous connection\n")], "fixed_load_told_before", (), ("fail", "Table 15")),
    ("a_safety_limit_of_0_a_stops_nothing", [("src/lin-cp.c", "    disable_desire_to_charge(ch, CHARGING_DISABLED_LIMIT_0);\n", "")], "safety_limit_of_zero", (0,), ("fail", "no ordinary stop")),
    ("a_safety_limit_waits_for_trampdown_again", [("src/lin-cp.c", "    disable_desire_to_charge(ch, CHARGING_DISABLED_LIMIT_0);\n    stop_after_the_zeros(ch);\n", "    disable_desire_to_charge(ch, CHARGING_DISABLED_LIMIT_0);\n")], "safety_limit_of_zero", (1,), ("fail", "had been out for 8 s")),
    ("a_short_disturbance_is_the_0_a_coding", [("src/lin-cp.c", "  else if ((uint32_t)(now - coding_since[ch]) >= T_GLITCH) zero = TRUE;", "  if (se_coding_is_0_p(ch)) zero = TRUE;")], "safety_limit_of_zero", (21,), ("fail", "a disturbance of 0.9 s")),
    ("the_0_a_coding_stops_nothing", [("src/lin-cp.c", "  else if ((uint32_t)(now - coding_since[ch]) >= T_GLITCH) zero = TRUE;\n", "")], "safety_limit_of_zero", (10,), ("fail", "no ordinary stop")),
    ("the_contactor_closes_on_an_old_limit", [("src/lin-cp.c", "return (bool)(setting_is_0(ch) || se_safety_is_0_p(ch) || se_coding_is_0_p(ch));", "return setting_is_0(ch);")], "safety_limit_of_zero", (4,), ("fail", "closed after a safety limit")),
    ("a_pause_of_2_s", [SHORT_PAUSE], "zero_pause_short", (), ("pass", None)),
    ("a_short_pause_without_trampdown", [SHORT_PAUSE, ("src/lin-cp.c", "if (zeros_out_since[ch] && (uint32_t)((GetCurrentRTITime() | 1U) - zeros_out_since[ch]) >= T_RAMPDOWN) se_zeros", "se_zeros")], "zero_pause_short", (), ("fail", "9.7.5.1")),
    ("the_ses_first_list_is_the_old_page", [("src/lin-cp.c", "      info_codes_new_start(ch);\n      StartScheduleVer(ch);", "      StartScheduleVer(ch);")], "zero_pause_load", (8,), ("fail", "the one before")),
    ("the_evs_first_list_is_the_old_page", [("src/lin-cp.c", "static void init_signals(uint8_t ch) {\n  info_codes_new_start(ch);\n", "static void init_signals(uint8_t ch) {\n")], "first_code_list", (0,), ("fail", "9.4.1.3")),
    ("the_next_vehicle_reads_the_overcurrent", [("src/lin-cp.c", "  if (overcurrent[ch]) (void)clear_info_code(ch, SEINFOENTRY_OVERCURRENT);\n  overcurrent[ch] = FALSE;\n}\n#endif", "}\n#endif")], "zero_pause_load", (8,), ("fail", "the one before")),
    ("no_pause_at_0_a", [("src/lin-cp.c", "#if SE_ZERO_PAUSE > 0", "#if 0")], "setting_of_zero", (0,), ("fail", "a pause at 0 A ended the supply")),
    ("a_fixed_load_is_paused", [("src/lin-cp.c", "(se_supplies_on_lin_p(ch) && !check_remote_code(ch, EVINFOENTRY_LOAD_REQUIRES_EVMINCURRENTX))", "se_supplies_on_lin_p(ch)")], "setting_of_zero", (3,), ("fail", "that is no pause")),
    ("one_contact_at_0_a_is_offered_the_others", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10"), ("src/lin-cp.c", "if (se_ramping_down_p(ch) || pausing[ch]) {", "if (se_ramping_down_p(ch)) {")], "setting_per_contact", (1,), ("fail", "no pause at 0 A although")),
    ("se_hides_an_internal_fault", [("src/lin-cp.c", "        SeStatusOp[ch] = Error2bit;                    /* once S2", "        SeStatusOp[ch] = Deny_V;                    /* once S2")], "internal_fault", (0,), ("fail", "no SeStatusOp = Error")),
    # a peer whose answer the standard has a rule for
    ("ev_selects_a_version_the_se_lacks", [("src/protocol_version_handler.c", "      chosen_pver = pversions_list[i];", "      chosen_pver = 7;")],
     "ver_outcome", (3,), ("pass", None)),
    ("ev_shares_no_version_with_the_se", [("src/protocol_version_handler.c", "const uint8_t pversions_list[] = { PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };",
                                           "#ifdef EV_CONFIG\nconst uint8_t pversions_list[] = { 5, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };\n#else\n"
                                           "const uint8_t pversions_list[] = { PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };\n#endif"),
                                          ("src/protocol_version_handler.c", "check_rcvd_pvers(ch, PVER_BASE))  {", "check_rcvd_pvers(ch, 99))  {")],
     "ver_outcome", (3,), ("pass", None)),
    ("se_signals_deny_v", [("src/lin-cp.c", "      SeStatusOp[ch] = (se_supply_permitted_p(ch) && ", "      SeStatusOp[ch] = ((GetCurrentRTITime() <= 4000) && se_supply_permitted_p(ch) && ")],
     "ev_follows_deny_v", (), ("pass", None)),
    # the version handshake (9.5.2.3, 9.5.3.2: the EV writes the choice and Complete together, the SE acts on that): an SE that waits for EvStatusVer = Complete
    # before it writes its own now gets it, and the selection completes
    ("se_waits_for_the_evs_complete", [("src/lin-cp.c", "            if (check_pver_supported(EvCommVer[ch])) // EV picked a supported version",
                                        "            if (check_pver_supported(EvCommVer[ch]) && EvStatusVer[ch] != Complete) {\n            } else if (check_pver_supported(EvCommVer[ch])) // EV picked a supported version")],
     "ver_outcome", (0,), ("pass", None)),
    # 9.5.3.1 read with 9.5.1.1 (project decision, 2026-12-01): an SE whose SeStatusInit reads Error at the start of Ver; the EV waits for Tver instead of writing Error at once
    ("se_shows_init_error_for_2_s", [("src/lin-cp.c", "  LW(ch, l_u8, SeStatusInit, SeStatusInit[ch]);", "  LW(ch, l_u8, SeStatusInit, (GetCurrentRTITime() < 2500) ? Error2bit : SeStatusInit[ch]);")],
     "ev_waits_for_tver", (1,), ("pass", None)),
    ("se_shows_init_error_throughout", [("src/lin-cp.c", "  LW(ch, l_u8, SeStatusInit, SeStatusInit[ch]);", "  LW(ch, l_u8, SeStatusInit, Error2bit);")],
     "ev_waits_for_tver", (2,), ("pass", None)),
    # the page counts (the count leaves the control page out, receivers strict: project decision, 2026-11-29): a peer that still counts the control page never completes
    # the paged stage with this layer, in either direction (its own receiver expects the old count too)
    ("ev_counts_the_control_page", [("src/ids_handler.c", "#define CONTROL_PAGE_COUNTED 0U", "#ifdef EV_CONFIG\n#define CONTROL_PAGE_COUNTED 1U\n#else\n#define CONTROL_PAGE_COUNTED 0U\n#endif")],
     "id_protocol", (), ("fail", "the exchange did not reach the data stage")),
    ("se_counts_the_control_page_in_j3072", [("src/j3072_handler.c", "#define CONTROL_PAGE_COUNTED 0U", "#ifdef EV_CONFIG\n#define CONTROL_PAGE_COUNTED 0U\n#else\n#define CONTROL_PAGE_COUNTED 1U\n#endif")],
     "j3072_protocol", (), ("fail", "the exchange did not complete")),
    # 9.6.2.5: an EV whose smallest current is 10 A; 6 A asked of the SE comes out as 10 A on the wire. And the same without the layer's clamp: the bench sees it
    ("ev_needs_at_least_10_a", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10")],
     "se_keeps_ev_minimum", (), ("pass", None)),
    ("se_without_the_minimum_clamp", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 10"),
                                      ("src/lin-cp.c", "  if ((ev_min <= MaxValidCurrent) && (v > 0U) && (v < ev_min)) v = ev_min;   /* management: never between 0 and the EV's minimum */\n", "")],
     "se_keeps_ev_minimum", (), ("fail", "9.6.2.5: the SE wrote SeAvailableCurrentL1 between 0 and EvMinCurrentL1")),
    # 9.7.3.4, 9.7.3.5 (project decision, 2026-12-02): the coding (32 A on the bench's cord) limits the SE's offer and the EV's load unless the connection types rule out an adapter
    ("current_coding_se_type_1_connector", [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")], "current_coding", (32,), ("pass", None)),
    ("current_coding_ev_sends_no_type", [("include/config.h", "#define EV_CONNTP CONNTP_TYPE_2\n", "#define EV_CONNTP CONNTP_NOTSPECIFIED\n")], "current_coding", (32,), ("pass", None)),
    ("current_coding_se_socket_outlet", [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_SE_OUTLET ")], "current_coding", (32,), ("pass", None)),
    ("current_coding_100_a_types_match", [("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 100"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 100"),
                 ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 63"), ("include/config.h", "#define EV_MAX_CURRENT_L 48", "#define EV_MAX_CURRENT_L 100"),
                 ("include/config.h", "#define EV_MAX_CURRENT_N 48", "#define EV_MAX_CURRENT_N 100")], "current_coding", (100,), ("pass", None)),
    ("current_coding_100_a_type_1_connector", [("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 100"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 100"),
                 ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 63"), ("include/config.h", "#define EV_MAX_CURRENT_L 48", "#define EV_MAX_CURRENT_L 100"),
                 ("include/config.h", "#define EV_MAX_CURRENT_N 48", "#define EV_MAX_CURRENT_N 100"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")], "current_coding", (63,), ("pass", None)),
    # the 63 A coding where it counts (a socket-outlet SE: the plug of an EV cable assembly carries it) is 70 A on two wires, and Init says whether the session is
    # two-wire (project decision, 2026-12-02): the SE provides contact 1 only (SeMaxCurrentL2 = L3 = 0) or the EV draws single-phase only (EvMaxCurrentL2 = L3 = Not Available);
    # three-phase on both sides stays at 63 A. Both nodes are rated 80 A, so only the coding limits. 8.3.21.3: L1 and N above 63 A only with L2 and L3 at 0.
    ("current_coding_outlet_63_a_three_phase", OUTLET_63 , "current_coding", (63,), ("pass", None)),
    ("plug_codings_outlet_80_a", OUTLET_63, "plug_codings", (63,), ("pass", None)),
    ("plug_codings_case_c_80_a", CASE_C_63, "plug_codings", (80,), ("pass", None)),
    ("plug_codings_48_a_exceeded", CASE_C_63 + [("src/pilot.c", "return (coded_amps == 32U) || (coded_amps == 63U);", "return (coded_amps == 32U) || (coded_amps == 48U) || (coded_amps == 63U);")],
     "plug_codings", (80,), ("fail", "SeAvailableCurrentL1 did not become 48 A on the wire")),
    ("plug_codings_0_a_refused", [("src/evse_smarts.c", " ||\n                     (coded_amps == LINCP_CODING_0_A))) return FALSE;", ")) return FALSE;")],
     "plug_codings", (48,), ("fail", "lincp_se_set_connector_coding(0, 254) was refused")),
    ("current_coding_outlet_63_a_ev_single_phase", OUTLET_63 + [("include/config.h", "//#define SINGLE_PHASE\n", "#ifdef EV_CONFIG\n#define SINGLE_PHASE\n#endif\n")],
     "current_coding", (70,), ("pass", None)),
    ("current_coding_outlet_63_a_se_contact_1_only", OUTLET_63 + [SE_CONTACT_1_ONLY], "current_coding", (70,), ("pass", None)),
    ("current_coding_outlet_63_a_both_single_phase", OUTLET_63 + [("include/config.h", "//#define SINGLE_PHASE\n", "#define SINGLE_PHASE\n")], "current_coding", (70,), ("pass", None)),
    ("current_coding_two_wire_from_the_build_only", OUTLET_63 + [("include/config.h", "//#define SINGLE_PHASE\n", "#ifdef EV_CONFIG\n#define SINGLE_PHASE\n#endif\n"),
     ("src/lin-cp.c", "bool lin_cp_two_wire(uint8_t ch) { return two_wire_init[ch] || SP(FALSE, TRUE); }", "bool lin_cp_two_wire(uint8_t ch) { (void)ch; (void)two_wire_init; return SP(FALSE, TRUE); }")],
     "current_coding", (70,), ("fail", "9.7.3.5: the SE offered up to 63 A, expected 70 A")),
    ("current_coding_two_wire_l2_l3_not_zeroed", OUTLET_63 + [SE_CONTACT_1_ONLY,
     ("src/lin-cp.c", "  bool l23_off = (lim23 < lim) && ((l1v > lim23) || (nv > lim23));", "  bool l23_off = FALSE;")],
     "current_coding", (70,), ("fail", "8.3.21.3: the SE offered more than 63 A on L1 or N with L2 or L3 not 0 or Not Available")),
    # the coding changes during the session and the limits follow (project decision, 2026-12-02); where the 32 A coding limits, both sides go back to 32 A, not 48 A
    ("coding_tracks_ev_sends_no_type", [("include/config.h", "#define EV_CONNTP CONNTP_TYPE_2\n", "#define EV_CONNTP CONNTP_NOTSPECIFIED\n")], "coding_tracks", (32,), ("pass", None)),
    # 9.6.2.5 with 9.7.3.5 (project decision, 2026-12-02): an EV whose smallest current is 16 A. Management below it is raised to 16 A; a safety limit (10 A, a cable running
    # hot) or a coding (13 A) below it is offered all the same, unless the EV reports a fixed load (0x25): then the SE stops as in 9.7.5.1 and resumes later.
    # And the same with the SE raising a safety limit to the minimum: the bench sees it
    ("limits_below_ev_minimum_safety_limit", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 16")], "se_limits_below_ev_minimum", (0,), ("pass", None)),
    ("limits_below_ev_minimum_safety_limit_fixed_load", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 16")], "se_limits_below_ev_minimum", (1,), ("pass", None)),
    ("limits_below_ev_minimum_coding", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 16")], "se_limits_below_ev_minimum", (2,), ("pass", None)),
    ("limits_below_ev_minimum_coding_fixed_load", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 16")], "se_limits_below_ev_minimum", (3,), ("pass", None)),
    ("se_raises_a_safety_limit_to_the_minimum", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 16"),
                                                 ("src/lin-cp.c", "  if (v > hard) v = hard;                                                    /* safety: never above the limit */\n",
                                                  "  if (v > hard) v = hard;                                                    /* safety: never above the limit */\n  if ((v > 0U) && (v < ev_min)) v = ev_min;\n")],
     "se_limits_below_ev_minimum", (0,), ("fail", "a safety limit of 10 A (a cable running hot): SeAvailableCurrentL1 should settle at 10 A")),
    ("se_ignores_the_fixed_load", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 16"),
                                   ("src/lin-cp.c", "  bool stop = check_remote_code(ch, EVINFOENTRY_LOAD_REQUIRES_EVMINCURRENTX) &&", "  bool stop = FALSE &&")],
     "se_limits_below_ev_minimum", (1,), ("fail", "with a fixed load (0x25) the SE did not write SeAvailableCurrentL1 = 0")),
    # the SE's PWM duty: at most the coding, at most 80 A (project decision, 2026-12-02); without the 80 A cap a 100 A request gave 100 % (no current)
    ("pwm_duty_100_a_no_coding", [("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 100"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 100"), ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 0")], "pwm_duty_cap", (80,), ("pass", None)),
    ("pwm_duty_100_a_63_a_coding", [("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 100"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 100"), ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 63")], "pwm_duty_cap", (63,), ("pass", None)),
    ("pwm_duty_without_the_80_a_cap", [("include/config.h", "#define SE_MAX_CURRENT_L 48", "#define SE_MAX_CURRENT_L 100"), ("include/config.h", "#define SE_MAX_CURRENT_N 48", "#define SE_MAX_CURRENT_N 100"), ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 0"),
                                       ("src/pilot.c", "  if (amp > PWM_MAX_AMPS) amp = PWM_MAX_AMPS;", "  if (amp > PWM_MAX_AMPS) return 100;"),
                                       ("src/evse_smarts.c", "  if (amps > PWM_MAX_AMPS) amps = PWM_MAX_AMPS;\n", "")], "pwm_duty_cap", (80,), ("fail", "the PWM duty for 100 A / 250 A is 100 / 100 %")),
    # a J1772 connector (no coding resistor, the SE's own) on a J3068 AC6 inlet (project decision, 2026-12-02): the EV takes the SE's pilot as its limit, 0 A while S3 is pressed;
    # without EV_ACCEPT_J1772_PROX it never charges
    ("j1772_proximity_on_a_j3068_inlet", [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 "),
                                          ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 0")], "j1772_proximity", (48,), ("pass", None)),
    ("j1772_proximity_not_accepted", [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 "),
                                      ("include/config.h", "#define SE_CONNECTOR_CODING_A 32", "#define SE_CONNECTOR_CODING_A 0"),
                                      ("include/config.h", "#define EV_ACCEPT_J1772_PROX ", "#undef  EV_ACCEPT_J1772_PROX ")], "j1772_proximity", (48,), ("fail", "no charging within 8 s with a J1772 connector")),
    # 10.4.1.1, 10.4.1 (project decision, 2026-12-02): the EV's Initialization fails (40 A smallest current, 32 A coding, a type 1 connector): Error held, 3 restarts, then sleep
    ("ev_needs_40_a_on_a_32_a_cord", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 40"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")],
     "ev_init_failure_retries", (), ("pass", None)),
    # LIN sleep (J3068 10.1): a pair that cannot agree ends asleep, and nobody wakes anybody without a new reason
    ("sleep_after_the_last_restart", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 40"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")],
     "sleep_after_failure", (), ("pass", None)),
    # ... and the sleep code with one rule taken out at a time
    ("ev_forgets_that_it_failed", [("src/lin_sleep.c", "p->after_failure ? 0 : EV_RESTART_RETRIES", "EV_RESTART_RETRIES"),
                                   ("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 40"), ("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")],
     "sleep_after_failure", (), ("fail", "W8")),
    ("se_sleeps_while_it_supplies", [("src/lin_sleep.c", "return (bool)(!se_contactor_closed_p(ch) && Pilot_Voltage[ch] == STATE_B);", "(void)ch; return TRUE;")],
     "sleep_asked_while_supplying", (), ("fail", "S4")),
    ("ev_sends_one_wake_up_block", [("include/config.h", "#define EV_WAKE_BLOCKS 3 ", "#define EV_WAKE_BLOCKS 1 ")], "sleep_command_lost", (1,), ("fail", "W2")),
    ("ev_waits_for_silence_before_it_wakes_the_se", [("src/lin_sleep.c", "  if (cause == WAKE_WANTS_CHARGE && !p->unconditional && p->may_signal) start_blocks(p);\n", ""),
                                                      ("src/lin_sleep.c", "if (header && since(p->reason_at, EV_REASON_KEPT))", "if (since(p->reason_at, EV_REASON_KEPT))")],
     "sleep_wish_crosses", (200,), ("fail", "L1")),
    ("se_misses_a_signal_right_after_its_command", [("src/lin_sleep.c", "if (!lin_node_asleep(ch) && !(lin_word(ch) & LIN_SLEEP_COMMAND)) {", "if (!lin_node_asleep(ch)) {")],
     "sleep_early_signal", (0,), ("fail", "10.1.2.2")),
    ("se_forgets_a_reason_while_it_goes_to_sleep", [("src/lin_sleep.c", "    case SE_LIN_ASLEEP:\n", "    case SE_LIN_ASLEEP:\n      { static bool seen[2]; if (!seen[ch]) { seen[ch] = TRUE; p->reason = FALSE; } }\n")],
     "sleep_supply_returns", (0,), ("fail", "W3")),
    ("ev_never_sleeps_without_consent", [("src/lin_sleep.c", "since(p->asked_at, EV_SLEEP_GRACE)", "FALSE")], "sleep_without_consent", (), ("fail", "N1")),
    ("ev_wakes_on_headers_that_go_on", [("src/lin_sleep.c", "(was_silent && p->unconditional_n < EV_UNCONDITIONAL_MAX)", "(p->unconditional_n < EV_UNCONDITIONAL_MAX)")], "sleep_without_consent", (), ("fail", "N2")),
    # other peers and builds: an EV that never writes EvAwake = 1; a simulated battery; an inlet lock
    ("another_ev_always_asks_for_sleep", [STUCK_REQUEST], "sleep_stuck_request", (), ("pass", None)),
    ("se_obeys_a_request_left_over", [STUCK_REQUEST, ("src/lin_sleep.c", "if (p->asked && (p->seen_awake || idle))", "if (p->asked)")], "sleep_stuck_request", (), ("fail", "from its first answer on")),
    ("ev_stops_by_itself", [("include/config.h", "//#define EV_BATTERY_SECONDS 3600 ", "#define EV_BATTERY_SECONDS 5 ")], "ev_stops_by_itself", (), ("pass", None)),
    ("ev_says_stop_before_it_begins_to", [("include/config.h", "//#define EV_BATTERY_SECONDS 3600 ", "#define EV_BATTERY_SECONDS 5 "), ("src/pilot.c", "if (ev_s2_closed_p(ch) && !charging_fault_p(ch)) return", "if (ev_s2_closed_p(ch) && ev_stop_since[ch] && !charging_fault_p(ch)) return")], "ev_stops_by_itself", (), ("fail", "9.7.4.1")),
    ("ev_with_a_simulated_battery", [("include/config.h", "//#define EV_BATTERY_SECONDS 3600 ", "#define EV_BATTERY_SECONDS 5 ")], "sleep_battery_full", (), ("pass", None)),
    # the inlet's lock and the stop button
    ("vehicle_lock_state", [INLET_LOCK], "vehicle_lock_state", (), ("pass", None)),
    ("vehicle_consent", [CONSENT], "vehicle_consent", (), ("pass", None)),
    ("consent_never_asked_for", [CONSENT, ("src/vehicle_data.c", "  ev_sleep_vehicle_silent(ch, TRUE);\n  disable_desire_to_charge(ch, CHARGING_DISABLED_J1939);", "  ev_sleep_vehicle_silent(ch, TRUE);")], "vehicle_consent", (), ("fail", "without consent")),
    ("every_yes_is_a_new_wish", [("src/vehicle_data.c", "bool vehicle_wish_p(uint8_t ch) { return (bool)!wish[ch].ended; }", "bool vehicle_wish_p(uint8_t ch) { return vehicle_wants_p(ch); }")], "vehicle_wish_blip", (900,), ("fail", "not 0")),
    ("a_silence_never_ends_the_wish", [("src/vehicle_data.c", "  if (no || long_ago) wish[ch].ended = TRUE;", "  if (no) wish[ch].ended = TRUE;")], "vehicle_wish_blip", (16500,), ("fail", "not 1")),
    ("vin_from_vehicle_300_ms", [VIN], "vin_from_vehicle", (300,), ("pass", None)),
    ("vin_from_vehicle_4_s", [VIN], "vin_from_vehicle", (4000,), ("pass", None)),
    ("vin_from_vehicle_never", [VIN], "vin_from_vehicle", (0,), ("pass", None)),
    ("vin_from_vehicle_none", [VIN], "vin_from_vehicle", (9999,), ("pass", None)),
    ("vin_not_waited_for", [VIN, ("src/ids_handler.c", "vehicle_vin_pending_p(ch) ? ID_NOT_READY : ID_INCOMPLETE;", "ID_INCOMPLETE;")], "vin_from_vehicle", (4000,), ("fail", "7.2.2.5")),
    ("vin_never_given_up", [VIN, ("include/config.h", "#define EV_VIN_WAIT 6000U", "#define EV_VIN_WAIT 60000U")], "vin_from_vehicle", (0,), ("fail", "the identification went on")),
    ("not_ready_with_page_counts", [VIN, ("src/ids_handler.c", "(buffer[0] == ID_NOT_READY) ? 0b0111011 : 0b0000011;", "0b0000011;")], "vin_from_vehicle", (300,), ("fail", "7.2.2.2")),
    ("vin_asked_for_in_every_control_sequence", [VIN, ("src/vehicle_data.c", "  if (st != EV_A && st != EV_E && st != EV_F1) return;\n", "  (void)st;\n"), ("src/lin-cp.c", "  init_signals(ch);\n  pages_wait[ch] = TRUE;", "  vehicle_connection_ended(ch);\n  init_signals(ch);\n  pages_wait[ch] = TRUE;")], "vin_from_vehicle", (300,), ("fail", "asks for the VIN again")),
    ("station_forgotten_while_lin_sleeps", [("src/vehicle_data.c", "  else if (st != EV_B1) station_seen[ch] = FALSE;\n  else if (ev_sleep_station_known_p(ch)) station_seen[ch] = TRUE; ", "  else station_seen[ch] = FALSE; ")], "vehicle_status", (), ("fail", "must still hear of the station")),
    ("ev_stops_when_the_wish_ends", [CONSENT], "ev_stops_by_itself", (1,), ("pass", None)),
    ("vehicle_yes_at_a_station_that_ignores_the_request", [SE_IGNORES_THE_REQUEST], "vehicle_yes_counts_at_once", (2,), ("pass", None)),
    ("a_yes_counts_after_a_second", [("src/lin_sleep.c", "yes = (bool)(nothing_else && vehicle_wants_p(ch))", "yes = (bool)(nothing_else && vehicle_wants_p(ch) && vehicle_wish_p(ch))")], "vehicle_yes_counts_at_once", (0,), ("fail", "8.3.1.1")),
    ("a_yes_of_any_length_is_a_wish", [("src/vehicle_data.c", "(wish[ch].says == LINCP_VEHICLE_WANTS), EV_WISH_STABLE);", "(wish[ch].says == LINCP_VEHICLE_WANTS), 0U);"), ("src/lin_sleep.c", "      if (yes && want && p->reason) {", "      if (want && p->reason) {")], "vehicle_wish_blip", (20500,), ("fail", "said yes for 500 ms")),
    ("a_no_counts_in_the_next_pass", [CONSENT, ("src/vehicle_data.c", "    if (!ev_s2_closed_p(ch))      ", "    if (FALSE)      ")], "vehicle_consent", (), ("fail", "does not want it")),
    ("consent_without_a_wish_is_enough", [CONSENT, ("src/vehicle_data.c", "(long_ago || !ev_s2_closed_p(ch))", "long_ago"), ("src/vehicle_data.c", "  disable_desire_to_charge(ch, CHARGING_DISABLED_J1939);\n  disable_desire_to_charge(ch, CHARGING_DISABLED_VEHICLE);\n", "  disable_desire_to_charge(ch, CHARGING_DISABLED_J1939);\n")], "vehicle_consent", (1,), ("fail", "consent alone")),
    ("vehicle_consent_and_a_fault_of_the_station", [CONSENT], "vehicle_consent", (2,), ("pass", None)),
    ("vehicle_consent_and_a_restart_by_the_station", [CONSENT], "vehicle_consent", (3,), ("pass", None)),
    ("s2_closes_again_on_the_consent_alone", [CONSENT, ("src/vehicle_data.c", "(long_ago || !ev_s2_closed_p(ch))", "long_ago"), ("src/vehicle_data.c", "    if (!ev_s2_closed_p(ch))      ", "    if (FALSE)      ")], "vehicle_consent", (2,), ("fail", "on the consent alone")),
    ("vehicle_consent_before_the_first_word", [CONSENT], "vehicle_consent", (1,), ("pass", None)),
    ("vin_after_the_pilot_contact_60_ms", [VIN], "vin_after_a_slow_unplug", (60,), ("pass", None)),
    ("vin_after_the_pilot_contact_300_ms", [VIN], "vin_after_a_slow_unplug", (300,), ("pass", None)),
    ("vin_after_the_pilot_contact_900_ms", [VIN], "vin_after_a_slow_unplug", (900,), ("pass", None)),
    ("vin_after_the_pilot_contact_after_a_power_loss", [VIN], "vin_after_a_slow_unplug", (9999,), ("pass", None)),
    ("vin_after_a_slow_unplug_without_proximity", [VIN, NO_PROX], "vin_after_a_slow_unplug", (300,), ("pass", None)),
    ("vin_from_vehicle_without_proximity", [VIN, NO_PROX], "vin_from_vehicle", (300,), ("pass", None)),
    ("vin_then_none", [VIN], "vin_from_vehicle", (9998,), ("pass", None)),
    ("vin_of_the_connection_before", [VIN, ("src/vehicle_data.c", "    ids_set_vin(ch, hal_identity_string(HAL_ID_EV_VIN));", "    ")], "vin_from_vehicle", (9998,), ("fail", "7.2.2.5")),
    ("vin_with_control_characters", [VIN, ("src/vehicle_data.c", " || text[n] < 0x20 || text[n] > 0x7E) return FALSE;", ") return FALSE;")], "vin_from_vehicle", (300,), ("fail", "with a control character")),
    ("identification_not_started_afresh", [VIN, ("src/vehicle_data.c", "  ids_init(ch);  ", "  ")], "vin_after_a_slow_unplug", (300,), ("fail", "7.2.2.2")),
    ("vehicle_prox_fails", [VIN], "vehicle_prox_fails", (), ("pass", None)),
    ("a_failed_proximity_circuit_ends_the_connection", [VIN, ("src/vehicle_data.c", "  if (st != EV_A && st != EV_E && st != EV_F1) return;\n", "  (void)st;\n")], "vehicle_prox_fails", (), ("fail", "supply_present changed")),
    ("the_station_stays_without_a_pilot", [VIN, ("src/vehicle_data.c", "  else if (st != EV_B1) station_seen[ch] = FALSE;", "  else if (st == EV_A) station_seen[ch] = FALSE;")], "vehicle_prox_fails", (), ("fail", "still counts as present")),
    ("vehicle_status_pwm", PWM, "vehicle_status_pwm", (), ("pass", None)),
    ("vehicle_never_hears_of_pwm", PWM + [("src/vehicle_data.c", "  out->supply_pwm = (bool)(st == EV_B2 || st == EV_C2);", "  out->supply_pwm = FALSE;")], "vehicle_status_pwm", (), ("fail", "PWM 0")),
    ("a_pwm_station_is_not_seen", PWM + [("src/vehicle_data.c", "  if (st == EV_LN || st == EV_LR || st == EV_B2 || st == EV_C2) station_seen", "  if (st == EV_LN || st == EV_LR) station_seen")], "vehicle_status_pwm", (), ("fail", "present 0")),
    ("no_limit_on_pwm", PWM + [("src/vehicle_data.c", "(st == EV_C2 || st == EV_LR) ? lincp_ev", "(st == EV_LR) ? lincp_ev")], "vehicle_status_pwm", (), ("fail", "permitted 0")),
    ("a_limit_with_s2_open", PWM + [("src/vehicle_data.c", "(st == EV_C2 || st == EV_LR) ? lincp_ev_current_limit(ch, i) : 0;", "lincp_ev_current_limit(ch, i);")], "vehicle_status_pwm", (), ("fail", "S2 open")),
    ("vehicle_latch", [TYPE_1], "vehicle_latch", (), ("pass", None)),
    ("latch_codes_exchanged", [TYPE_1, ("src/vehicle_data.c", "== IEC_J1772_PRESSED) return EVSTATUSINLETLATCH_RELEASED;", "== IEC_J1772_PRESSED) return EVSTATUSINLETLATCH_ENGAGED;"), ("src/vehicle_data.c", "== IEC_J1772_RELEASED) return EVSTATUSINLETLATCH_ENGAGED;", "== IEC_J1772_RELEASED) return EVSTATUSINLETLATCH_RELEASED;")], "vehicle_latch", (), ("fail", "6.1.50")),
    ("vehicle_override", [INLET_LOCK, STOP_BUTTON], "vehicle_override", (), ("pass", None)),
    ("override_never_active", [INLET_LOCK, STOP_BUTTON, ("src/lock.c", "  return inlet[ch].stopped ? 1U : 0U;", "  return 0U;")], "vehicle_override", (), ("fail", "6.1.52")),
    ("a_sleeping_station_is_forgotten", [("src/lin_sleep.c", "  if (!pilot_stayed) ev_sleep_init(ch);", "  (void)pilot_stayed; ev_sleep_init(ch);")], "sleep_prox_opens", (0,), ("fail", "forgotten the station")),
    ("a_wish_while_the_circuit_is_open_is_lost", [("src/lin_sleep.c", "  if (!pilot_stayed) ev_sleep_init(ch);", "  bool known = ev_sleep[ch].may_signal;\n  ev_sleep_init(ch);\n  if (pilot_stayed) ev_sleep[ch].may_signal = known;")], "sleep_prox_opens", (12500,), ("fail", "began while the proximity circuit was open")),
    ("the_next_station_counts_as_a_sleeper", [("src/lin_sleep.c", "  if (!pilot_stayed) ev_sleep_init(ch);", "  (void)ch; (void)pilot_stayed;")], "no_signal_at_a_silent_station", (2,), ("fail", "neither LIN nor PWM")),
    ("every_silent_station_may_sleep", [("src/lin_sleep.c", "  if (!pilot_stayed) ev_sleep_init(ch);", "  if (!pilot_stayed) ev_sleep_init(ch); else ev_sleep[ch].may_signal = TRUE;")], "no_signal_at_a_silent_station", (3,), ("fail", "neither LIN nor PWM")),
    ("a_short_yes_after_a_wake_up_does_not_count", [("src/lin_sleep.c", "      if (yes) p->ask_at_once = FALSE; ", "      ")], "vehicle_short_yes_after_a_wake_up", (), ("fail", "too early")),
    ("no_inverter_text_goes_out_as_zeros", [("src/j3072_handler.c", "ids_rest_of_text(hal_identity_string(HAL_CERT_EV_INVERTER_SMN))", "0x00")], "identity_missing", (), ("fail", "J3068/2 7.3.6")),
    ("no_text_goes_out_as_zeros", [("src/ids_handler.c", "(text == NULL || text[0] == '\\0') ? 0xFFU : 0x00U", "0x00U")], "identity_missing", (), ("fail", "6.1.59")),
    ("vehicle_values_written_in_every_pass", [("src/ids_handler.c", "    if (xmit_pgs_indx[ch] == 0) vehicle_data_fill(", "    vehicle_data_fill(")], "vehicle_values", (), ("fail", "on pages 108 and 110")),
    ("vehicle_values_never_go_away", [("src/vehicle_data.c", "  known[ch] &= (uint16_t)~(uint16_t)(1U << (uint8_t)group);", "")], "vehicle_values", (), ("fail", "the cleared values are still sent")),
    ("ev_fuel_range_not_sent", [("src/ids_handler.c", "      mask = 0b0000001;\n      break;\n    case 102:\n      buffer[0] = ((act_data_xmit[ch]->v).EvDurMin)", "      mask = 0b0011001;\n      break;\n    case 102:\n      buffer[0] = ((act_data_xmit[ch]->v).EvDurMin)")], "vehicle_values", (), ("fail", "EvFuelRange")),
    ("lock_session_300_ms", [INLET_LOCK], "lock_session", (300,), ("pass", None)),
    ("lock_session_450_ms_silent", [INLET_BY_PORT], "lock_session", (1450,), ("pass", None)),
    ("lock_wanted_10_ms_after_it_opens", [INLET_LOCK], "lock_wanted_while_it_opens", (10,), ("pass", None)),
    ("lock_wanted_250_ms_after_it_opens", [INLET_LOCK], "lock_wanted_while_it_opens", (250,), ("pass", None)),
    ("lock_that_opens_counts_as_locked", [INLET_LOCK, ("src/lock.c", "  if (p->driving) { p->reads = 0; return; }", "  if (FALSE) { return; }"), ("src/lock.c", "  p->state = (uint8_t)HAL_LOCK_NOT_KNOWN;\n  p->reads = 0;\n  p->paused = TRUE;", "  p->paused = TRUE;"), ("src/lock.c", " && inlet[ch].last == (uint8_t)HAL_LOCK_LOCK);\n#endif\n}\n#if", ");\n#endif\n}\n#if")], "lock_wanted_while_it_opens", (10,), ("fail", "9.7.2.1")),
    ("lock_that_never_locks", [INLET_LOCK], "lock_jammed", (0,), ("pass", None)),
    ("lock_that_does_not_open", [INLET_LOCK], "lock_jammed", (1,), ("pass", None)),
    ("lock_opened_by_hand_for_500_ms", [INLET_LOCK], "lock_opened_by_hand", (500,), ("pass", None)),
    ("lock_opened_by_hand_for_1500_ms", [INLET_LOCK], "lock_opened_by_hand", (1500,), ("pass", None)),
    ("stop_button_0", [INLET_LOCK, STOP_BUTTON], "stop_button", (0,), ("pass", None)),
    ("stop_button_105", [INLET_LOCK, STOP_BUTTON], "stop_button", (105,), ("pass", None)),
    ("stop_button_140", [INLET_LOCK, STOP_BUTTON], "stop_button", (140,), ("pass", None)),
    ("stop_button_200", [INLET_LOCK, STOP_BUTTON], "stop_button", (200,), ("pass", None)),
    ("stop_button_301", [INLET_LOCK, STOP_BUTTON], "stop_button", (301,), ("pass", None)),
    ("stop_button_303", [INLET_LOCK, STOP_BUTTON], "stop_button", (303,), ("pass", None)),
    ("stop_button_308", [INLET_LOCK, STOP_BUTTON], "stop_button", (308,), ("pass", None)),
    ("stop_button_320", [INLET_LOCK, STOP_BUTTON], "stop_button", (320,), ("pass", None)),
    ("stop_button_344", [INLET_LOCK, STOP_BUTTON], "stop_button", (344,), ("pass", None)),
    ("stop_button_410", [INLET_LOCK, STOP_BUTTON], "stop_button", (410,), ("pass", None)),
    ("stop_button_502", [INLET_LOCK, STOP_BUTTON], "stop_button", (502,), ("pass", None)),
    ("stop_button_520", [INLET_LOCK, STOP_BUTTON], "stop_button", (520,), ("pass", None)),
    ("stop_button_602", [INLET_LOCK, STOP_BUTTON], "stop_button", (602,), ("pass", None)),
    ("stop_button_620", [INLET_LOCK, STOP_BUTTON], "stop_button", (620,), ("pass", None)),
    ("stop_button_702", [INLET_LOCK, STOP_BUTTON], "stop_button", (702,), ("pass", None)),
    ("stop_button_720", [INLET_LOCK, STOP_BUTTON], "stop_button", (720,), ("pass", None)),
    ("stop_button_800", [INLET_LOCK, STOP_BUTTON], "stop_button", (800,), ("pass", None)),
    ("stop_button_900", [INLET_LOCK, STOP_BUTTON], "stop_button", (900,), ("pass", None)),
    # ... one rule at a time taken out
    ("permit_before_the_inlet_is_locked", [INLET_LOCK, ("src/pilot.c", "desire_to_charge_p(ch) && inlet_locked_p(ch));   /* 9.7.2.1", "desire_to_charge_p(ch));   /* 9.7.2.1")], "lock_session", (300,), ("fail", "9.7.2.1")),
    ("inlet_opens_with_s2", [INLET_LOCK, ("src/lock.c", "ev_s2_open_for_p(ch, T_SEOPEN) && (p->tries", "ev_s2_open_for_p(ch, 0) && (p->tries")], "lock_session", (300,), ("fail", "not after TSEopen")),
    ("inlet_opened_by_hand_is_no_news", [INLET_LOCK, ("src/pilot.c", "(ev_s2_closed_p(ch) && !inlet_locked_p(ch))) {   /* 9.7.4.1", "FALSE) {   /* 9.7.4.1")], "lock_opened_by_hand", (1500,), ("fail", "10.8.5.1")),
    ("stop_button_for_ever", [INLET_LOCK, STOP_BUTTON, ("include/config.h", "#define EV_STOP_RECOVERY       (45*", "#define EV_STOP_RECOVERY       (4500*")], "stop_button", (0,), ("fail", "not after 45 s")),
    ("lock_switch_fails_10", [INLET_LOCK, STOP_BUTTON], "lock_switch_fails", (10,), ("pass", None)),
    ("lock_switch_fails_11", [INLET_LOCK, STOP_BUTTON], "lock_switch_fails", (11,), ("pass", None)),
    ("lock_switch_fails_12", [INLET_LOCK, STOP_BUTTON], "lock_switch_fails", (12,), ("pass", None)),
    ("lock_switch_fails_20", [INLET_LOCK, STOP_BUTTON], "lock_switch_fails", (20,), ("pass", None)),
    ("lock_switch_fails_21", [INLET_LOCK, STOP_BUTTON], "lock_switch_fails", (21,), ("pass", None)),
    ("lock_switch_fails_22", [INLET_LOCK, STOP_BUTTON], "lock_switch_fails", (22,), ("pass", None)),
    ("lock_switch_says_locked_4000_ms", [INLET_LOCK], "lock_switch_says_locked", (4000,), ("pass", None)),
    ("lock_switch_says_locked_12000_ms", [INLET_LOCK], "lock_switch_says_locked", (12000,), ("pass", None)),
    ("lock_switch_says_locked_20000_ms", [INLET_LOCK], "lock_switch_says_locked", (20000,), ("pass", None)),
    ("lock_without_a_connector_1", [INLET_LOCK], "lock_without_a_connector", (1,), ("pass", None)),
    ("lock_without_a_connector_2", [INLET_LOCK], "lock_without_a_connector", (2,), ("pass", None)),
    ("lock_without_a_connector_3", [INLET_LOCK], "lock_without_a_connector", (3,), ("pass", None)),
    ("stop_button_and_more_0", [INLET_LOCK, STOP_BUTTON], "stop_button_and_more", (0,), ("pass", None)),
    ("stop_button_and_more_1", [INLET_LOCK, STOP_BUTTON], "stop_button_and_more", (1,), ("pass", None)),
    ("stop_button_and_more_2", [INLET_LOCK, STOP_BUTTON], "stop_button_and_more", (2,), ("pass", None)),
    ("stop_button_1_s_before_the_plug_in", [INLET_LOCK, STOP_BUTTON], "stop_button_before_the_plug_in", (1000,), ("pass", None)),
    ("stop_button_without_a_lock_before_the_plug_in", [STOP_BUTTON], "stop_button_before_the_plug_in", (5000,), ("pass", None)),
    ("stop_button_counts_without_a_connector", [INLET_LOCK, STOP_BUTTON, ("src/lock.c", "  stop_ends(ch);                                         /* in every tick", "  if (!inlet[ch].ended) stop_ends(ch);   /* in every tick")], "stop_button_before_the_plug_in", (1000,), ("fail", "of the plug-in")),
    ("lock_switch_is_believed", [INLET_LOCK, ("src/lock.c", " && inlet[ch].last == (uint8_t)HAL_LOCK_LOCK);\n#endif\n}\n#if", ");\n#endif\n}\n#if")], "lock_switch_says_locked", (12000,), ("fail", "9.7.2.1")),
    ("lock_that_does_not_let_go", [INLET_LOCK, STOP_BUTTON, ("src/lock.c", "        p->let_go = TRUE;\n", "")], "lock_switch_fails", (12,), ("fail", "holds the connector")),
    ("lock_counts_afresh_in_every_tick", [INLET_LOCK, ("src/lock.c", "  if (inlet[ch].ended) return; ", "  ")], "lock_without_a_connector", (1,), ("fail", "without a connector")),
    ("stop_button_locks_in_any_case", [INLET_LOCK, STOP_BUTTON, ("src/lock.c", "p->relock = ev_only_the_button_p(ch);", "p->relock = TRUE;")], "stop_button_and_more", (0,), ("fail", "the inlet moved")),
    ("ev_waits_for_its_current_although_the_se_has_stopped", [("src/pilot.c", "if (!(deny && SeStatusOp[ch] != 1U) && !ev_current_is_down_p", "if (!ev_current_is_down_p")], "ev_stops_after_the_se", (), ("fail", "9.7.4: Deny_V came later")),
    ("ev_forgets_its_stop_when_the_se_is_ready_again", [("src/pilot.c", "  if (Ev_State[ch] == EV_LR) ready |= EV_READY_FLAG_SE_READY | EV_READY_FLAG_SE_AVAILABLE;\n", "")], "ev_stops_after_the_se", (), ("fail", "closed its contactor again")),
    ("ev_stop_can_be_taken_back_after_deny_v", [("src/pilot.c", "return (bool)(ev_deny_since[ch] != 0U || (", "return (bool)((")], "ev_stop_taken_back", (), ("fail", "9.7.4.1")),
    ("ev_does_not_carry_its_current", [("src/lin-cp.c", "    LW(ch, l_u8, EvPresentCurrentL1, ev_present_current(ch, 0U)); ", "    ")], "ev_tells_its_current", (), ("fail", "8.3.12.1")),
    ("limits_that_fit_after_100_ms", [EV_SURE_OF_ITSELF], "limits_fit_late_every_time", (100,), ("pass", None)),
    ("limits_that_fit_after_3_s", [EV_SURE_OF_ITSELF], "limits_fit_late_every_time", (3000,), ("pass", None)),
    ("limits_without_a_limit", [EV_SURE_OF_ITSELF, ("src/lin-cp.c", "(late_restarts[ch] < SE_RESTART_RETRIES) && ", "")], "limits_fit_late_every_time", (100,), ("fail", "10.4.2")),
    ("ev_with_a_lock_sleeping", [INLET_LOCK], "sleep_user_unlocks", (0,), ("pass", None)),
    ("ev_with_a_lock_in_a_power_loss", [INLET_LOCK], "sleep_user_unlocks", (1,), ("pass", None)),
    # ... one rule at a time taken out
    ("se_with_a_fault_never_sleeps", [("src/lin_sleep.c", "  else if (shown) p->cause", "  else if (FALSE) p->cause")], "sleep_se_own_reason", (0,), ("fail", "S5")),
    ("se_without_energy_never_sleeps", [("src/lin_sleep.c", "  else if (empty) p->cause", "  else if (FALSE) p->cause")], "sleep_se_own_reason", (1,), ("fail", "S5")),
    ("se_does_not_see_s2", [("src/lin_sleep.c", "(p->level9_last && Pilot_Voltage[ch] == STATE_C)", "(FALSE)")], "sleep_s2_toggle", (300,), ("fail", "W9")),
    ("se_never_tries_again", [SMALL_CORD_MIN, SMALL_CORD_TYPE, ("src/lin_sleep.c", "(p->retry && since(p->at, SE_RETRY_WAKE))", "(FALSE)")], "sleep_after_failure", (), ("fail", "W7")),
    ("se_tries_again_and_again", [SMALL_CORD_MIN, SMALL_CORD_TYPE, ("src/lin_sleep.c", "        p->retried = TRUE;\n", "")], "sleep_after_failure", (), ("fail", "W7")),
    ("se_wakes_a_vehicle_that_does_not_want_to_charge", [("src/lin_sleep.c", "(se_sleep[ch].failed || SeStatusVer[ch] == STATUS_ERROR || SeStatusInit[ch] == STATUS_ERROR)", "SeStatusInit[ch] != STATUS_COMPLETE")], "sleep_se_wakes", (), ("fail", "W7")),
    ("ev_stays_awake_without_power", [("src/pilot.c", "    if (!ev_connector_out_p(ch)) ev_sleep_power_lost(ch); ", "    ")], "sleep_power_loss", (0,), ("fail", "P1")),
    ("se_does_not_see_cp_level_0", [SE_BLIND_TO_CP_0], "sleep_power_loss", (1,), ("pass", None)),   # the EV's own block of signals helps (as after a reboot) ...
    ("nobody_wakes_after_cp_level_0", [SE_BLIND_TO_CP_0, ("src/lin_sleep.c", "  p->boot = TRUE;\n  p->boot_level9 = TRUE;\n", "")], "sleep_power_loss", (1,), ("fail", "of the pilot's return")),   # ... and without it nobody does
    ("ev_gives_a_silent_vehicle_no_time", [("src/lin_sleep.c", "(cause == WAKE_BY_HEADERS && !p->vehicle_silent)", "(cause == WAKE_BY_HEADERS)")], "sleep_vehicle_silent", (), ("fail", "W5")),
    ("ev_never_sleeps_on_pwm", [("src/lin_sleep.c", "} else if (pwm && silent &&", "} else if (FALSE &&")], "sleep_on_pwm", (), ("fail", "N3")),
    ("ev_does_not_see_the_pwm_begin", [("src/lin_sleep.c", "} else if (pwm_begins && silent) {", "} else if (FALSE) {")], "sleep_on_pwm", (), ("fail", "N4")),
    ("ev_with_a_fault_sleeps_before_its_error", [("src/lin_sleep.c", "if (header && lin_cp_ev_error_sent(ch)) ask(ch);", "fall_asleep(ch, SLEEP_UNASKED);")], "internal_fault", (1,), ("fail", "no EvStatusOp = Error")),
    ("ev_counts_pages_sent_while_asleep", [("src/lin-cp.c", "  LFC(ch, EvID);          /* and", "  /* and"), ("src/lin-cp.c", "    if (EvStatusInit[ch] == Complete) on_id_frame_xmit(ch);", "    on_id_frame_xmit(ch);")], "cp_level_0_while_charging", (), ("fail", "did not begin with the first page")),
    ("ev_wakes_for_every_pause", [("include/config.h", "#define EV_UNCONDITIONAL_MAX 3 ", "#define EV_UNCONDITIONAL_MAX 100 ")], "sleep_never_let", (), ("fail", "N7")),
    ("se_offers_only_version_2", [("src/protocol_version_handler.c", "const uint8_t pversions_list[] = { PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };",
                                   "#ifdef EV_CONFIG\nconst uint8_t pversions_list[] = { PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };\n#else\n"
                                   "const uint8_t pversions_list[] = { PVER_BASE, PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };\n#endif")],
     "op_frames_by_version", (), ("pass", None)),
    ("se_offers_versions_2_and_3", [("src/protocol_version_handler.c", "const uint8_t pversions_list[] = { PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };",
                                     "#ifdef EV_CONFIG\nconst uint8_t pversions_list[] = { PVER_BASE, SUPPORTED_PVERSIONS PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };\n#else\n"
                                     "const uint8_t pversions_list[] = { PVER_BASE, PVER_SLASH_1, PWM_SUPPORT 0xFF, 0xFF, 0xFF, 0xFF };\n#endif")],
     "op_frames_by_version", (), ("pass", None)),
    ("ev_cannot_accept_the_se_voltage", [("include/config.h", "#define EV_MAX_VOLTAGE_LL 4800", "#define EV_MAX_VOLTAGE_LL 1000"),
                                          ("include/config.h", "#define EV_MAX_VOLTAGE_LN 2770", "#define EV_MAX_VOLTAGE_LN 500")],
     "init_outcome", (3,), ("pass", None)),
    ("ev_supports_only_50_hz_se_is_60", [("include/config.h", "#define EV_FREQUENCIES FiftyOrSixtyHz", "#define EV_FREQUENCIES FiftyHz")],
     "init_outcome", (3,), ("pass", None)),
    ("ev_needs_more_current_than_the_se_has", [("include/config.h", "#define EV_MIN_CURRENT_L 0", "#define EV_MIN_CURRENT_L 60")],
     "init_outcome", (3,), ("pass", None)),
    ("ev_needs_more_voltage_than_the_se_has", [("include/config.h", "#define EV_MIN_VOLTAGE_LL 2080", "#define EV_MIN_VOLTAGE_LL 2500"), ("include/config.h", "#define EV_MIN_VOLTAGE_LN 1200", "#define EV_MIN_VOLTAGE_LN 1500")],
     "init_outcome", (3,), ("pass", None)),
    # 10.4.1.1 (project decision, 2026-12-06): the EV's Tinit runs from the first header of schedule Init, however long the SE took over Ver; and with Tinit armed at the EV's
    # choice, as before 2026-12-23, the EV writes its Error too soon
    ("ev_tinit_from_the_first_header_of_init", SE_COMPLETES_VER_LATE, "init_outcome", (3,), ("pass", None)),
    ("ev_tinit_from_the_choice", SE_COMPLETES_VER_LATE + [("src/lin-cp.c", "        EvStatusVer[ch] = Complete;\n        LW(ch, l_u8, EvConnectionType, EV_CONNTP);",
      "        EvStatusVer[ch] = Complete;\n        schedule_if_unscheduled(T_INIT, init_timeout(ch), NULL);\n        LW(ch, l_u8, EvConnectionType, EV_CONNTP);")],
     "init_outcome", (3,), ("fail", "before Tinit (5 s) ran out")),
    # the layer as config.h has it (the bench's build adds SUPPORT_PVERSION_252): both sides offer 3 and 2, and the session runs at 3
    ("default_versions", [("include/config.h", "//#define SUPPORT_PVERSION_252", "#undef SUPPORT_PVERSION_252")], "op_frames_by_version", (3,), ("pass", None)),
    # J3068/2 9.5.2.1: an EV that offers modes it cannot operate
    ("ev_offers_power_modes", [("src/lin-cp.c", "  LW(ch, l_u16, EvPwrCtrlModesAvail, 0x0000); ", "  LW(ch, l_u16, EvPwrCtrlModesAvail, 0x0008); ")],
     "no_power_control_offered", (), ("fail", "offer a mode or a unit scheme")),
    # J3068/2 7.3.2, 7.3.16, 7.3.49: the certification times are numbers; copied as text on the way out or on the way in, a byte FF becomes 00
    ("ev_update_time_sent_as_text", [("src/j3072_handler.c", "copy_buffer_data(source_ptr, dest_ptr, copy_size, FALSE);", "copy_buffer_data(source_ptr, dest_ptr, copy_size, TRUE);")],
     "j3072_times", (), ("fail", "do not carry the port's time")),
    ("se_update_time_received_as_text", [("src/j3072_handler.c", "      dest_ptr = (act_cert_rcv[ch]->t).SeUpdateTimeEVSE;\n      is_string = FALSE;\n", "      dest_ptr = (act_cert_rcv[ch]->t).SeUpdateTimeEVSE;\n")],
     "j3072_times", (), ("fail", "SeUpdateTimeEVSE: the other side holds")),
    # the receiver of the information codes: a page past its buffer is refused, and an empty list clears the codes of the one before
    ("info_code_page_one_past_the_buffer", [("src/info_code_handler.c", "rcv_page >= RCV_BUFFER_SIZE / 6", "rcv_page > RCV_BUFFER_SIZE / 6")],
     "info_code_pages", (), ("fail", "is past its buffer for complete")),
    ("info_code_empty_list_not_compared", [("src/info_code_handler.c", "  mem_copy(new_rcvd_codes, current_rcvd_codes[ch], 32);   /* an empty", "  if (info_codes_rcv_buff[ch][0] == RCV_INFOENTRY_EMPTY) return;\n  mem_copy(new_rcvd_codes, current_rcvd_codes[ch], 32);   /* an empty")],
     "info_code_pages", (), ("fail", "cleared its last code")),
    # J3068 9.5.2.2: PWM after Tpwm_min to Tpwm_max (1.3 s to 1.5 s) without a LIN response; and with the 2 s of before 2026-12-23
    ("pwm_fallback_time", [("include/config.h", "//#define PWM_CHARGE_ENABLE", "#define PWM_CHARGE_ENABLE\n#define PWM_FOR_BENCH_TESTS_ONLY")], "pwm_fallback", (), ("pass", None)),
    ("pwm_fallback_after_2_s", [("include/config.h", "//#define PWM_CHARGE_ENABLE", "#define PWM_CHARGE_ENABLE\n#define PWM_FOR_BENCH_TESTS_ONLY"), ("src/pilot.c", "schedule_and_reset(T_PWM, ", "schedule_and_reset(2*RTI_TICKS_PER_SECOND, ")],
     "pwm_fallback", (), ("fail", "not 1.3 to 1.5 s")),
]


@unittest.skipUnless(os.environ.get("PAIR_BENCH_EXE") is None, "variants build their own bench")
class PairBenchVariants(unittest.TestCase):
    def build_variant(self, tmp, name, edits, ram=False):
        lincp = os.path.join(tmp, "lincp")
        shutil.copytree(os.path.join(ROOT, "lincp"), lincp)
        for rel, old, new in edits:
            path = os.path.join(lincp, rel)
            with open(path, encoding="utf-8") as fh:
                text = fh.read()
            self.assertEqual(text.count(old), 1, "variant %s: the text to change must occur once in %s: %r" % (name, rel, old[:60]))
            with open(path, "w", encoding="utf-8") as fh:
                fh.write(text.replace(old, new))
        out = os.path.join(tmp, "build")
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "build_pair.py"), "--out", out, "--lincp", lincp, "--no-sanitize"] + (["--ram-sections"] if ram else []), cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout[-1500:] + r.stderr[-3000:])
        return os.path.join(out, "pair_bench")

    def test_variants(self):
        import tempfile
        problems, built = [], {}
        with tempfile.TemporaryDirectory() as kept:         # variants with the same edits share one build
            for name, edits, scenario, args, (kind, text) in VARIANTS:
                key = repr(edits)
                if key not in built:
                    tmp = os.path.join(kept, str(len(built)))
                    os.mkdir(tmp)
                    built[key] = self.build_variant(tmp, name, edits)
                exe = built[key]
                r = subprocess.run([exe, scenario] + [str(a) for a in args], cwd=ROOT, capture_output=True, text=True, timeout=SCENARIO_TIMEOUT)
                fails = failures_of(r.stdout)
                with open(os.path.join(RESULTS, "variant_%s.txt" % name), "w", encoding="utf-8") as fh:
                    fh.write(r.stdout)
                if kind == "fail":
                    if not any(text in f for f in fails):
                        problems.append("variant %s: scenario %s did not fail on %r:\n%s" % (name, scenario, text, r.stdout[-1200:]))
                elif kind == "pass":
                    if fails:
                        problems.append("variant %s: scenario %s:\n%s" % (name, scenario, r.stdout[-1500:]))
                else:
                    unexpected = [f for f in fails if not any(k in f for k in text)]
                    missing = [k for k in text if not any(k in f for f in fails)]
                    if unexpected or missing:
                        problems.append("variant %s: scenario %s: unexpected %s, known deviations that did not show %s:\n%s" % (name, scenario, unexpected, missing, r.stdout[-1500:]))
        self.assertEqual(problems, [], "\n\n".join(problems))


# Initialization compatibility matrix: the configuration of the EV (or of the SE) is changed one limit at a time, to the corner of a condition of J3068 9.6.2.3 / 9.6.3.1 and one step beyond;
# whether the session must complete Init comes from oracle/init_compat.py (typed from the clauses), not from this table. The base values are those of include/config.h (asserted below).
INIT_BASE = {"SE_FREQUENCY": "SixtyHz", "SE_NOMINAL_VOLTAGE_LL": 2080, "SE_NOMINAL_VOLTAGE_LN": 1200, "SE_MAX_CURRENT_L": 48, "EV_FREQUENCIES": "FiftyOrSixtyHz", "EV_MAX_VOLTAGE_LL": 4800,
             "EV_MAX_VOLTAGE_LN": 2770, "EV_MIN_VOLTAGE_LL": 2080, "EV_MIN_VOLTAGE_LN": 1200, "EV_MIN_CURRENT_L": 0}
INIT_CASES = [  # (name, the macros that differ from INIT_BASE)
    ("ev_min_ln_equals_se", {}),
    ("ev_min_ln_above_se", {"EV_MIN_VOLTAGE_LN": 1201}),
    ("ev_max_ln_equals_se", {"EV_MAX_VOLTAGE_LN": 1200}),
    ("ev_max_ln_below_se", {"EV_MAX_VOLTAGE_LN": 1199}),
    ("ev_min_ll_above_se", {"EV_MIN_VOLTAGE_LL": 2081}),
    ("ev_max_ll_equals_se", {"EV_MAX_VOLTAGE_LL": 2080}),
    ("ev_max_ll_below_se", {"EV_MAX_VOLTAGE_LL": 2079}),
    ("ev_frequency_60_only", {"EV_FREQUENCIES": "SixtyHz"}),
    ("ev_frequency_50_only", {"EV_FREQUENCIES": "FiftyHz"}),
    # 9.6.2.3, last term: one frequency in common is enough (8.3.3: bit 0 50 Hz, bit 1 60 Hz, bit 2 400 Hz)
    ("ev_frequency_60_and_400", {"EV_FREQUENCIES": 6}),
    ("ev_frequency_50_60_and_400", {"EV_FREQUENCIES": 7}),
    ("ev_frequency_400_only", {"EV_FREQUENCIES": 4}),
    ("ev_frequency_50_and_400", {"EV_FREQUENCIES": 5}),
    ("ev_frequency_60_and_a_reserved_bit", {"EV_FREQUENCIES": 0x82}),
    ("se_50_hz_ev_50_60_and_400", {"SE_FREQUENCY": "FiftyHz", "EV_FREQUENCIES": 7}),
    ("ev_min_current_32_the_cord", {"EV_MIN_CURRENT_L": 32}),
    ("ev_min_current_40_above_the_cord", {"EV_MIN_CURRENT_L": 40}),
    ("ev_min_current_48_the_se_maximum", {"EV_MIN_CURRENT_L": 48}),
    ("ev_min_current_49_above_the_se", {"EV_MIN_CURRENT_L": 49}),
    ("se_50_hz_ev_60_hz_only", {"SE_FREQUENCY": "FiftyHz", "EV_FREQUENCIES": "SixtyHz"}),
    ("se_nominal_ln_above_ev_max", {"SE_NOMINAL_VOLTAGE_LN": 2780}),
    # an SE that provides contact 1 only (SeMaxCurrentL2 = L3 = 0) and a three-phase EV with a smallest current: 9.6.2.3 / 9.6.3.1 skip the contacts the SE does not provide
    ("se_contact_1_only_ev_min_6", {"EV_MIN_CURRENT_L": 6}),
    # the 32 A coding with an SE that has a J1772 (type 1) connector: the types do not rule out an adapter, so the coding limits the EV (9.7.3.4)
    ("ev_min_current_32_type_1_connector", {"EV_MIN_CURRENT_L": 32}),
    ("ev_min_current_40_type_1_connector", {"EV_MIN_CURRENT_L": 40}),
    # Not Available (FFFF, FF) on each signal of the formula, alone and in pairs: a comparison with it passes, but one voltage must be valid on both sides (first term)
    ("ev_without_ln", {"EV_MAX_VOLTAGE_LN": 65535, "EV_MIN_VOLTAGE_LN": 65535}),
    ("ev_without_ll", {"EV_MAX_VOLTAGE_LL": 65535, "EV_MIN_VOLTAGE_LL": 65535}),
    ("ev_without_any_voltage", {"EV_MAX_VOLTAGE_LN": 65535, "EV_MIN_VOLTAGE_LN": 65535, "EV_MAX_VOLTAGE_LL": 65535, "EV_MIN_VOLTAGE_LL": 65535}),
    ("ev_without_any_maximum", {"EV_MAX_VOLTAGE_LN": 65535, "EV_MAX_VOLTAGE_LL": 65535}),
    ("ev_without_max_ln", {"EV_MAX_VOLTAGE_LN": 65535}),
    ("ev_without_min_ln", {"EV_MIN_VOLTAGE_LN": 65535}),
    ("ev_without_any_minimum", {"EV_MIN_VOLTAGE_LN": 65535, "EV_MIN_VOLTAGE_LL": 65535}),
    ("se_without_ln", {"SE_NOMINAL_VOLTAGE_LN": 65535}),
    ("se_without_ll", {"SE_NOMINAL_VOLTAGE_LL": 65535}),
    ("se_ln_only_ev_ll_only", {"SE_NOMINAL_VOLTAGE_LL": 65535, "EV_MAX_VOLTAGE_LN": 65535, "EV_MIN_VOLTAGE_LN": 65535}),
    ("se_ll_only_ev_ln_only", {"SE_NOMINAL_VOLTAGE_LN": 65535, "EV_MAX_VOLTAGE_LL": 65535, "EV_MIN_VOLTAGE_LL": 65535}),
    ("se_ln_only_ev_ln_only", {"SE_NOMINAL_VOLTAGE_LL": 65535, "EV_MAX_VOLTAGE_LL": 65535, "EV_MIN_VOLTAGE_LL": 65535}),
    ("ev_min_ln_1000_v", {"EV_MIN_VOLTAGE_LN": 10000, "EV_MAX_VOLTAGE_LN": 10000}),
    ("ev_min_current_not_available", {"EV_MIN_CURRENT_L": 255}),
    ("se_maximum_250_a", {"SE_MAX_CURRENT_L": 250}),
]
# fixed 2026-11-26: both roles skip a contact the SE does not provide (SeMaxCurrentLx = 0) when they compare the currents, so the case below completes Init
INIT_KNOWN = {}
INIT_EXTRA = {   # cases that also change the layer's source (the SE's contact configuration has no macro of its own)
    "se_contact_1_only_ev_min_6": {"edits": [("src/lin-cp.c", "SeMaxAmpsL2[ch] = SP(SE_MAX_CURRENT_L,0); SeMaxAmpsL3[ch] = SP(SE_MAX_CURRENT_L,0);", "SeMaxAmpsL2[ch] = 0; SeMaxAmpsL3[ch] = 0;")],
                                   "se_max": (48, 0, 0)},
    "ev_min_current_32_type_1_connector": {"edits": [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")], "types_match": False},
    "ev_min_current_40_type_1_connector": {"edits": [("include/config.h", "#define SE_CONNTP CONNTP_TYPE_2 ", "#define SE_CONNTP CONNTP_TYPE_1 ")], "types_match": False},
}
INIT_FREQ = {"FiftyHz": 1, "SixtyHz": 2, "FiftyOrSixtyHz": 3, 4: 4, 5: 5, 6: 6, 7: 7, 0x82: 0x82}
CORD_AMPS = 32      # the rating the bench's proximity pin shows (pair_main.c: prox_sample 0x66, the layer's 32 A band)
# the default configuration: an SE with a J3068 AC6 connector (case C) and an EV with a J3068 AC6 inlet, so the 32 A coding may be exceeded (9.7.3.4, Table 10)
INIT_TYPES_MATCH = True
# fixed 2026-11-26, with the EV's failure path of 2026-12-02: with EvMinCurrentX above what the coding allows the EV refuses, writes EvStatusInit = Error and holds it;
# the SE's own Tinit then runs out too and it writes SeStatusInit = Error. Nothing is left.
INIT_CORD_KNOWN = []


class PairBenchInitMatrix(unittest.TestCase):
    @req("J3068 9.6.2.3", "J3068 9.6.3.1")
    def test_init_matrix(self):
        sys.path.insert(0, os.path.join(ROOT, "oracle"))
        import init_compat
        import tempfile
        with open(os.path.join(ROOT, "lincp", "include", "config.h"), encoding="utf-8") as fh:
            config = fh.read()
        os.makedirs(RESULTS, exist_ok=True)
        for macro, value in INIT_BASE.items():
            self.assertIn("#define %s %s\n" % (macro, value), config, "INIT_BASE is not the default of config.h for %s" % macro)
        problems = []
        for name, over in INIT_CASES:
            v = dict(INIT_BASE)
            v.update(over)
            extra = INIT_EXTRA.get(name, {})
            se = dict(ln=v["SE_NOMINAL_VOLTAGE_LN"], ll=v["SE_NOMINAL_VOLTAGE_LL"], freq=INIT_FREQ[v["SE_FREQUENCY"]], max=extra.get("se_max", (v["SE_MAX_CURRENT_L"],) * 3))
            ev = dict(max_ln=v["EV_MAX_VOLTAGE_LN"], min_ln=v["EV_MIN_VOLTAGE_LN"], max_ll=v["EV_MAX_VOLTAGE_LL"], min_ll=v["EV_MIN_VOLTAGE_LL"], freqs=INIT_FREQ[v["EV_FREQUENCIES"]], min=(v["EV_MIN_CURRENT_L"],) * 3)
            compatible = init_compat.se_accepts(se, ev) and init_compat.ev_accepts(se, ev, CORD_AMPS, types_allow_more=extra.get("types_match", INIT_TYPES_MATCH))
            cord_only = init_compat.ev_accepts(se, ev, None) and not compatible     # incompatible only because the EV's smallest current is above the cord's rating
            edits = [("include/config.h", "#define %s %s\n" % (m, INIT_BASE[m]), "#define %s %s\n" % (m, x)) for m, x in over.items()]
            edits += extra.get("edits", [])
            with tempfile.TemporaryDirectory() as tmp:
                exe = PairBenchVariants.build_variant(self, tmp, name, edits) if edits else EXE
                r = subprocess.run([exe, "init_outcome", "0" if compatible else "3"], cwd=ROOT, capture_output=True, text=True, timeout=SCENARIO_TIMEOUT)
            fails = failures_of(r.stdout)
            os.makedirs(RESULTS, exist_ok=True)
            with open(os.path.join(RESULTS, "init_matrix_%s.txt" % name), "w", encoding="utf-8") as fh:
                fh.write(r.stdout)
            if compatible and name in INIT_KNOWN:   # compatible by the standard, refused by the layer (a known deviation; strict)
                missing = [k for k in INIT_KNOWN[name] if not any(k in f for f in fails)]
                unexpected = [f for f in fails if not any(k in f for k in INIT_KNOWN[name])]
                if missing or unexpected:
                    problems.append("%s: known deviations that did not show %s, unexpected %s (a fixed defect leaves INIT_KNOWN):\n%s" % (name, missing, unexpected, r.stdout[-1200:]))
            elif compatible:
                if fails:
                    problems.append("%s: the limits are compatible but Init did not complete:\n%s" % (name, r.stdout[-1200:]))
            elif cord_only:   # the EV refuses (9.6.3.1); the SE writes no Error of its own (see INIT_CORD_KNOWN)
                missing = [k for k in INIT_CORD_KNOWN if not any(k in f for f in fails)]
                unexpected = [f for f in fails if not any(k in f for k in INIT_CORD_KNOWN)]
                if missing or unexpected:
                    problems.append("%s: incompatible only by the cord's rating: known deviations that did not show %s, unexpected %s (a fixed defect leaves INIT_CORD_KNOWN):\n%s" % (name, missing, unexpected, r.stdout[-1200:]))
            else:   # incompatible: both nodes write Error within Tinit (10.4.1.1, 10.4.2.1) and neither writes Complete
                if fails:
                    problems.append("%s: the limits are incompatible; unexpected %s:\n%s" % (name, fails, r.stdout[-1200:]))
        self.assertEqual(problems, [], "\n\n".join(problems))


# 10.6: a watchdog reset of one node while the other runs needs a build whose roles keep their RAM in sections of their own (tools/build_pair.py --ram-sections, no sanitizers)
WATCHDOG_SCENARIOS = ["watchdog_reset_se", "watchdog_reset_ev", "watchdog_reset_se_nothing_connected", "sleep_reset_ev"]
# the same with a changed layer: (scenario, its arguments, the changes)
WATCHDOG_BUILDS = [
    ("vehicle_first_word_after_a_reset", (500, 5000, 0), [CONSENT]),       # the argument is the time of the vehicle's first yes in ms, 0: never
    ("vehicle_reset_beside_a_sleeper", (0, 1), []),
    ("vehicle_reset_beside_a_sleeper", (2,), [CONSENT]),
]


@unittest.skipUnless(sys.platform == "darwin" and os.environ.get("PAIR_BENCH_EXE") is None, "the RAM-sections build is macOS only")
class PairBenchWatchdog(unittest.TestCase):
    def test_watchdog_resets(self):
        import tempfile
        problems = []
        os.makedirs(RESULTS, exist_ok=True)
        with tempfile.TemporaryDirectory() as tmp:
            out = os.path.join(tmp, "ram")
            r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "build_pair.py"), "--ram-sections", "--out", out], cwd=ROOT, capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stdout[-1500:] + r.stderr[-3000:])
            for name in WATCHDOG_SCENARIOS:
                r = subprocess.run([os.path.join(out, "pair_bench"), name], cwd=ROOT, capture_output=True, text=True, timeout=SCENARIO_TIMEOUT)
                os.makedirs(RESULTS, exist_ok=True)
                with open(os.path.join(RESULTS, "%s.txt" % name), "w", encoding="utf-8") as fh:
                    fh.write(r.stdout)
                fails = failures_of(r.stdout)
                known = KNOWN_DEVIATIONS.get(name, {})
                unexpected = [f for f in fails if not any(k in f for k in known)]
                missing = [k for k in known if not any(k in f for f in fails)]
                if unexpected or missing or r.returncode not in (0, 1):
                    problems.append("%s (exit %d): unexpected %s, known deviations that did not show %s:\n%s" % (name, r.returncode, unexpected, missing, r.stdout[-1500:]))
        self.assertEqual(problems, [], "\n\n".join(problems))

    def test_watchdog_resets_of_other_builds(self):
        import tempfile
        for name, arguments, edits in WATCHDOG_BUILDS:
            with tempfile.TemporaryDirectory() as tmp:
                exe = PairBenchVariants("test_variants").build_variant(tmp, name, edits, ram=True)
                for arg in arguments:
                    with self.subTest(scenario=name, argument=arg):
                        r = subprocess.run([exe, name, str(arg)], cwd=ROOT, capture_output=True, text=True, timeout=SCENARIO_TIMEOUT)
                        self.assertEqual((failures_of(r.stdout), r.returncode), ([], 0), r.stdout[-1500:])


# The workspace's record of the changes made to the ported layer on the bench's findings (proposals/proposals.py; not part of the published tree, so these two
# classes are skipped where it is absent). Waiting ones (PROPOSALS) are built as variants of the layer and must turn the deviations they name into passes with no
# other failure. Applied ones (APPLIED) are in the layer: each is taken out again, and the deviations it removed must come back (so the fix is what makes the
# scenario pass).
try:
    sys.path.insert(0, os.path.join(ROOT, "proposals"))
    import proposals as PROPOSAL_DATA  # noqa: E402
except ImportError:
    PROPOSAL_DATA = None
finally:
    sys.path.remove(os.path.join(ROOT, "proposals"))


@unittest.skipUnless(os.environ.get("PAIR_BENCH_EXE") is None, "proposals build their own bench")
@unittest.skipUnless(PROPOSAL_DATA is not None, "this project's record of each change made to the layer is kept with its working files, not in this tree")
class PairBenchProposals(unittest.TestCase):
    def test_patch_files_are_current(self):
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "make_proposals.py"), "--check"], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, "run tools/make_proposals.py: " + r.stdout + r.stderr)

    def build(self, tmp, name, edits, ram=False, layer=os.path.join(ROOT, "lincp")):
        lincp = os.path.join(tmp, name, "lincp")
        shutil.copytree(layer, lincp)
        for rel, old, new in edits:
            path = os.path.join(lincp, rel)
            with open(path, encoding="utf-8") as fh:
                text = fh.read()
            self.assertEqual(text.count(old), 1, "%s: the text to change must occur once in %s: %r" % (name, rel, old[:60]))
            with open(path, "w", encoding="utf-8") as fh:
                fh.write(text.replace(old, new))
        out = os.path.join(tmp, name, "build")
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "build_pair.py"), "--out", out, "--lincp", lincp] + (["--ram-sections"] if ram else ["--no-sanitize"]),
                           cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout[-1500:] + r.stderr[-3000:])
        return os.path.join(out, "pair_bench")

    def run_check(self, exe, label, scenario, args, expected, others_allowed=False):
        r = subprocess.run([exe, scenario] + [str(a) for a in args], cwd=ROOT, capture_output=True, text=True, timeout=SCENARIO_TIMEOUT)
        os.makedirs(RESULTS, exist_ok=True)
        with open(os.path.join(RESULTS, "proposal_%s_%s.txt" % (label, scenario)), "w", encoding="utf-8") as fh:
            fh.write(r.stdout)
        fails = failures_of(r.stdout)
        unexpected = [] if others_allowed else [f for f in fails if not any(k in f for k in expected)]
        missing = [k for k in expected if not any(k in f for f in fails)]
        if unexpected or missing or r.returncode not in (0, 1):
            return ["%s, %s %s (exit %d): unexpected %s, expected failures that did not show %s:\n%s" % (label, scenario, list(args), r.returncode, unexpected, missing, r.stdout[-1200:])]
        return []

    def test_each_proposal_removes_its_deviations(self):
        import tempfile
        only = os.environ.get("PROPOSAL")
        problems = []
        with tempfile.TemporaryDirectory() as tmp:
            for p in PROPOSAL_DATA.PROPOSALS:
                label = p["file"].split("-")[0]
                if only and only != label:
                    continue
                ram = p.get("build") == "ram"
                exe = self.build(tmp, label, p["edits"], ram)
                for scenario, args, fixed in p["checks"]:
                    known = list(KNOWN_DEVIATIONS.get(scenario, {}))
                    for f in fixed:
                        if f not in known:
                            problems.append("%s: %s names %r, which is not a known deviation of %s" % (label, scenario, f, scenario))
                    problems += self.run_check(exe, label, scenario, args, [k for k in known if k not in fixed])
                for i, (peer, scenario, args, expected) in enumerate(p.get("peer_checks", [])):
                    exe2 = self.build(tmp, "%s-peer%d" % (label, i), p["edits"] + peer["edits"], ram)
                    problems += self.run_check(exe2, "%s-peer%d" % (label, i), scenario, args, expected)
        self.assertEqual(problems, [], "\n\n".join(problems))


@unittest.skipUnless(os.environ.get("PAIR_BENCH_EXE") is None, "the applied fixes build their own bench")
@unittest.skipUnless(PROPOSAL_DATA is not None, "this project's record of each change made to the layer is kept with its working files, not in this tree")
class PairBenchAppliedFixes(PairBenchProposals):
    """Each applied change taken out of the layer again (the others stay): the deviations it removed must come back. And its peer checks on the layer as it is:
    a peer that behaves as the standard says, or a configuration the change was made for."""
    test_patch_files_are_current = None
    test_each_proposal_removes_its_deviations = None

    def test_a_fix_taken_out_shows_its_deviation_again(self):
        import tempfile
        only = os.environ.get("PROPOSAL")
        problems = []
        with tempfile.TemporaryDirectory() as tmp:
            for p in PROPOSAL_DATA.APPLIED:
                label = p["file"].split("-")[0]
                if only and only != label:
                    continue
                ram = p.get("build") == "ram"
                checks = [(s, a, f) for s, a, f in p["checks"] if f]
                without = p.get("without_checks", [])     # (edits made as well: a configuration in which the deviation shows; scenario; arguments; the deviations that come back)
                self.assertTrue(checks or without or p.get("unobservable"), "%s names no deviation that it removes (nor why the bench cannot show one)" % label)
                out = PROPOSAL_DATA.reverse_edits(p["edits"])
                if checks:
                    exe = self.build(tmp, "without-" + label, out, ram, PROPOSAL_DATA.layer_dir(p))
                    for scenario, args, fixed in checks:
                        problems += self.run_check(exe, "without-" + label, scenario, args, fixed, others_allowed=True)
                for i, (extra, scenario, args, fixed) in enumerate(without):
                    exe = self.build(tmp, "without-%s-%d" % (label, i), out + extra["edits"], ram, PROPOSAL_DATA.layer_dir(p))
                    problems += self.run_check(exe, "without-%s-%d" % (label, i), scenario, args, fixed, others_allowed=True)

        self.assertEqual(problems, [], "\n\n".join(problems))

    def test_peer_checks_of_the_applied_fixes(self):
        import tempfile
        only = os.environ.get("PROPOSAL")
        problems = []
        with tempfile.TemporaryDirectory() as tmp:
            for p in PROPOSAL_DATA.APPLIED:
                label = p["file"].split("-")[0]
                if only and only != label:
                    continue
                ram = p.get("build") == "ram"
                for i, (peer, scenario, args, expected) in enumerate(p.get("peer_checks", [])):
                    exe = self.build(tmp, "%s-peer%d" % (label, i), peer["edits"], ram) if (peer["edits"] or ram) else EXE
                    problems += self.run_check(exe, "%s-peer%d" % (label, i), scenario, args, expected)
        self.assertEqual(problems, [], "\n\n".join(problems))


if __name__ == "__main__":
    unittest.main()
