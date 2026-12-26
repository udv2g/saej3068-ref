# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The options of the J1939 interface (the J1939 section of lincp/include/config.h), and that a build without it is not changed by it.

    python3 -I -m unittest discover -s tests -p "test_j1939_build.py"
    python3 -I tests/test_j1939_build.py COMMIT       compare the lincp objects of this tree, J1939 off, with those of another commit (needs git)
"""
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
READY = bool(CC and shutil.which("patch") and not open_stack.problems())
ROLES = {"se": [], "ev": ["-DEV_CONFIG"]}
ON = ["-DEV_CONFIG", "-DJ1939_ENABLE", "-DJ1939_MANUFACTURER_CODE=0x555", "-DJ1939_CHARGER_SA_B=74"]     # any 11 bits; it stands for nobody
BLOCK = re.compile(r"(?ms)^#ifdef J1939_ENABLE$.*?^#endif$\n")


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise AssertionError("failed: %s\n%s" % (" ".join(cmd[:6]), r.stderr[-2500:]))
    return r


def generate(role, out):
    """The generated LIN configuration the lincp sources include."""
    run([sys.executable, "-m", "lingen", "--config", os.path.join(ROOT, "lin", "ref-%s.toml" % role), "--out", out],
        env=dict(os.environ, PYTHONPATH=os.path.join(ROOT, "open-lincp-stack", "src")), cwd=ROOT)
    run([sys.executable, "-I", os.path.join(ROOT, "tools", "frames_json_to_ids_h.py"), os.path.join(out, "frames.json"), os.path.join(out, "lincp_frame_ids_gen.h")])
    run([sys.executable, "-I", os.path.join(ROOT, "tools", "lin_cfg_split_init.py"), out])


def objects(lincp, work, roles=ROLES):
    """{(role, options, source): bytes of the object} of the lincp directory `lincp`, which is copied to one place first, so that no path differs.
    `roles`: the options of each role."""
    place = os.path.join(work, "lincp")
    shutil.rmtree(place, True)
    shutil.copytree(lincp, place)
    core = os.path.join(ROOT, "host", "core")
    out = {}
    for role, flags in roles.items():
        inc = [os.path.join(place, "include"), os.path.join(work, role)] + [os.path.join(core, d) for d in ("include", "coreapi", "transport")]
        inc.append(os.path.join(ROOT, "open-lincp-stack", "tests", "stubs"))
        for channels in ([], ["-DCH_A_ONLY"]):
            for f in sorted(os.listdir(os.path.join(place, "src"))):
                o = os.path.join(work, "object.o")
                run([CC, "-std=gnu99", "-O1", "-w"] + flags + channels + ["-I" + i for i in inc] + ["-c", os.path.join(place, "src", f), "-o", o])
                with open(o, "rb") as fh:
                    out[(role, " ".join(channels), f)] = fh.read()
    return out


def prepare(work):
    open_stack.core(os.path.join(ROOT, "host", "core"))
    for role in ROLES:
        os.mkdir(os.path.join(work, role))
        generate(role, os.path.join(work, role))


def compile_net(options, source="j1939/j1939_net.c"):
    return subprocess.run([CC, "-std=c99", "-Wall", "-Wextra", "-Werror", "-Wdeclaration-after-statement", "-fsyntax-only",
                           "-I" + os.path.join(ROOT, "lincp", "include"), "-I" + os.path.join(ROOT, "j1939")] + options + [os.path.join(ROOT, source)],
                          capture_output=True, text=True)


@unittest.skipUnless(CC, "needs a C compiler")
class Options(unittest.TestCase):
    def refused(self, options, text):
        r = compile_net(options)
        self.assertNotEqual(r.returncode, 0, "%s was accepted" % options)
        self.assertIn(text, r.stderr)

    def test_every_source_compiles_without_a_warning(self):
        variants = [[], ["-DCH_A_ONLY"], ["-DJ1939_VIN=J1939_VIN_NONE", "-DJ1939_SEND_ENERGY_SOURCE=0"], ["-DJ1939_VIN=J1939_VIN_FULL"]]
        for f in sorted(os.listdir(os.path.join(ROOT, "j1939"))):
            for options in variants:
                if f.endswith(".c"):
                    r = compile_net(ON + options, "j1939/" + f)
                    self.assertEqual((f, r.returncode, r.stderr), (f, 0, ""))

    def test_the_se_has_no_can_interface(self):
        self.refused(ON[1:], "for the EV role only")

    def test_the_manufacturer_code_has_no_default(self):
        self.refused(ON[:2], "needs J1939_MANUFACTURER_CODE")
        self.refused(ON[:2] + ["-DJ1939_MANUFACTURER_CODE=2048"], "has 11 bits")

    def test_wrong_values_are_refused(self):
        self.refused(ON + ["-DJ1939_BIT_RATE=125000"], "250000 or 500000")
        for bad in (["-DJ1939_PREFERRED_SA_A=127"], ["-DJ1939_PREFERRED_SA_B=248"], ["-DJ1939_PREFERRED_SA_A=131"]):
            self.refused(ON + bad, "two different addresses from 128 to 247")
        self.refused(ON + ["-DJ1939_CAN=256"], "number of a CAN controller")
        self.refused(ON + ["-DJ1939_CONTROLLER_SA=255"], "the address of one unit")
        self.refused(ON + ["-DJ1939_CHARGER_SA_A=255"], "the address of one unit")
        self.refused(ON + ["-DJ1939_CHARGER_SA_A=74"], "not that of the charger at inlet A")
        self.refused([o for o in ON if "CHARGER_SA_B" not in o], "needs J1939_CHARGER_SA_B")
        self.refused(ON + ["-DJ1939_VIN=3"], "J1939_VIN is")
        self.refused(["-DEV_CONFIG"], "belongs to a build with J1939_ENABLE")
        self.refused(["-DEV_CONFIG", "-DJ1939_REQD_FOR_CHARGE"], "nobody would give the consent")
        self.assertEqual(compile_net(ON + ["-DJ1939_BIT_RATE=500000", "-DJ1939_PREFERRED_SA_A=247"]).returncode, 0)

    def test_the_vin_comes_from_the_vehicle(self):
        """J1939_ENABLE switches EV_VIN_FROM_VEHICLE on, unless the VIN is never asked for; who has defined it already keeps it."""
        def macros(options):
            r = run([CC, "-std=c99", "-Wall", "-Wextra", "-Werror", "-E", "-dM", "-I" + os.path.join(ROOT, "lincp", "include")] + options +
                    [os.path.join(ROOT, "lincp", "include", "config.h")])
            return re.findall(r"(?m)^#define EV_VIN_FROM_VEHICLE\b", r.stdout)
        none = ["-DJ1939_VIN=J1939_VIN_NONE"]
        for options, there in ((["-DEV_CONFIG"], 0), (ON, 1), (ON + ["-DJ1939_VIN=J1939_VIN_FULL"], 1), (ON + none, 0),
                               (ON + ["-DEV_VIN_FROM_VEHICLE"], 1), (ON + none + ["-DEV_VIN_FROM_VEHICLE"], 1)):
            self.assertEqual((options, len(macros(options))), (options, there))


@unittest.skipUnless(READY, "needs a C compiler, patch and the open LIN stack (tools/open_stack.py fetch)")
class OffMeansOff(unittest.TestCase):
    def test_no_object_depends_on_the_options(self):
        """Every lincp object, both roles, one and two channels, is the same byte for byte when the J1939_ENABLE blocks are cut out of the sources."""
        with tempfile.TemporaryDirectory() as work:
            prepare(work)
            bare = os.path.join(work, "bare")
            shutil.copytree(os.path.join(ROOT, "lincp"), bare)
            cut = 0
            for folder, _dirs, files in os.walk(bare):
                for f in files:
                    path = os.path.join(folder, f)
                    with open(path, encoding="utf-8") as fh:
                        text, n = BLOCK.subn("", fh.read())
                    cut += n
                    with open(path, "w", encoding="utf-8") as fh:
                        fh.write(text)
            self.assertGreaterEqual(cut, 1, "the block of config.h was not found")
            here, without = objects(os.path.join(ROOT, "lincp"), work), objects(bare, work)
            self.assertEqual(sorted(here), sorted(without))
            self.assertEqual([k for k in here if here[k] != without[k]], [])

    def test_what_it_changes_in_lincp(self):
        """With J1939_ENABLE every lincp object is that of a build with EV_VIN_FROM_VEHICLE, and with J1939_VIN_NONE that of a build without either."""
        lincp = os.path.join(ROOT, "lincp")
        with tempfile.TemporaryDirectory() as work:
            prepare(work)
            plain, vin, on, none = (objects(lincp, work, {"ev": o}) for o in (ON[:1], ON[:1] + ["-DEV_VIN_FROM_VEHICLE"], ON, ON + ["-DJ1939_VIN=J1939_VIN_NONE"]))
            self.assertEqual([k for k in on if on[k] != vin[k]], [])
            self.assertEqual([k for k in none if none[k] != plain[k]], [])
            self.assertNotEqual([k for k in on if on[k] != plain[k]], [])


def main(argv):
    if len(argv) != 1:
        print(__doc__)
        return 2
    tar = subprocess.run(["git", "archive", "--format=tar", argv[0], "lincp"], cwd=ROOT, capture_output=True, check=True).stdout
    with tempfile.TemporaryDirectory() as work:
        prepare(work)
        with tarfile.open(fileobj=io.BytesIO(tar)) as tf:
            tf.extractall(os.path.join(work, "other"), filter="data")
        here, other = objects(os.path.join(ROOT, "lincp"), work), objects(os.path.join(work, "other", "lincp"), work)
    differ = sorted(k for k in set(here) | set(other) if here.get(k) != other.get(k))
    print("%d objects, %d differ from %s" % (len(here), len(differ), argv[0]))
    for k in differ:
        print("  %s %s %s" % k)
    return 1 if differ else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
