#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Bytes of every object of lincp that has (or had, in the reference port) a non-zero initial value, for one role.

    python3 -I tools/dump_initial_values.py se|ev [--no-init] [--out file.json]

Compiles the host build of the role with the data-holding source files replaced by tests/host/initdump/dump_<file>.c (each includes
the source, so its static objects are visible), runs it and prints {"file.c:object": "hex bytes"}.

  --no-init   report the bytes as the program starts (the reference port's initialised data: how tests/data/initial_values_<role>.json
              was made, from the source before the conversion to explicit initialisation; the objects changed since then are
              re-made with the default form, tests/test_init_values.py names them)
  default     call lincp_data_init() first, over zeroed data (what the S12G96 start-up does: it clears RAM and has no copy-down), and
              report what the objects then hold

tests/test_init_values.py compares the second with the first.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
# source files replaced by their dump unit (the unit includes the source)
DATA_FILES = {"globals.c": "dump_globals.c", "lin-cp.c": "dump_lin_cp.c", "ids_handler.c": "dump_ids_handler.c",
              "j3072_handler.c": "dump_j3072_handler.c", "info_code_handler.c": "dump_info_code_handler.c", "pilot.c": "dump_pilot.c",
              "protocol_version_handler.c": "dump_protocol_version_handler.c"}


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise SystemExit("failed: %s\n%s%s" % (" ".join(cmd[:6]), r.stdout[-800:], r.stderr[-1500:]))
    return r


class Dumper:
    """The host build of one role, compiled once; run() reports the objects for a given set of identity strings and certification times.
    identity: {NAME: text} replaces those of the host port (tests/host/initdump/dump_main.c has the names; "@null" = no string; a time is 14 hexadecimal digits)."""

    def __init__(self, role, init):
        core = os.path.join(ROOT, "host", "core")
        if not os.path.exists(os.path.join(core, ".patched")):
            raise SystemExit("the patched core is missing: run tools/build_host.sh %s once" % role)
        self.work = tempfile.mkdtemp(prefix="initdump-")
        try:
            self._build(role, init, core)
        except BaseException:
            self.close()
            raise

    def _build(self, role, init, core):
        work = self.work
        gen = os.path.join(work, "gen")
        os.makedirs(gen)
        run([sys.executable, "-m", "lingen", "--config", os.path.join(ROOT, "lin", "ref-%s.toml" % role), "--out", gen],
            env=dict(os.environ, PYTHONPATH=os.path.join(ROOT, "open-lincp-stack", "src")), cwd=ROOT)
        run([sys.executable, "-I", os.path.join(HERE, "frames_json_to_ids_h.py"), os.path.join(gen, "frames.json"), os.path.join(gen, "lincp_frame_ids_gen.h")])
        splitter = os.path.join(HERE, "lin_cfg_split_init.py")
        if os.path.exists(splitter):
            run([sys.executable, "-I", splitter, gen])
        stubs = os.path.join(ROOT, "open-lincp-stack", "tests", "stubs")
        inc = ["-I" + os.path.join(ROOT, d) for d in ("lincp/include", "ports/host", "host/core/include", "host/core/coreapi", "host/core/transport")] + ["-I" + gen, "-I" + stubs,
               "-I" + os.path.join(ROOT, "tests", "host", "initdump")]
        roleflags = ["-DEV_CONFIG", "-DROLE_EV"] if role == "ev" else []
        flags = ["-std=gnu99", "-w", "-O0", "-DCH_A_ONLY"] + roleflags + ([] if init else ["-DDUMP_NO_INIT"])
        objs = []

        def comp(src, tag):
            o = os.path.join(work, "%s.o" % tag)
            run([CC] + flags + inc + ["-c", src, "-o", o])
            objs.append(o)

        for d in ("coreapi", "transport", "diagnostic"):
            for f in sorted(os.listdir(os.path.join(core, d))):
                if f.endswith(".c"):
                    comp(os.path.join(core, d, f), "core_" + d + "_" + f)
        comp(os.path.join(core, "lowlevel", "lin.c"), "core_lin")
        comp(os.path.join(stubs, "lin_port_stub.c"), "core_stub")
        for f in sorted(os.listdir(os.path.join(ROOT, "lincp", "src"))):
            if f not in DATA_FILES:
                comp(os.path.join(ROOT, "lincp", "src", f), "lincp_" + f)
        for f, unit in DATA_FILES.items():
            comp(os.path.join(ROOT, "tests", "host", "initdump", unit), "dump_" + f)
        comp(os.path.join(ROOT, "tests", "host", "initdump", "dump_lin_cfg.c"), "dump_lin_cfg")
        comp(os.path.join(ROOT, "tests", "host", "initdump", "dump_main.c"), "dump_main")
        comp(os.path.join(ROOT, "ports", "host", "hal_host.c"), "hal_host")
        self.exe = os.path.join(work, "dump")
        run([CC] + objs + ["-o", self.exe])

    def run(self, identity=None):
        out = run([self.exe] + ["%s=%s" % kv for kv in sorted((identity or {}).items())]).stdout
        return {line.split(" ", 1)[0]: line.split(" ", 1)[1].strip() for line in out.splitlines() if " " in line}

    def close(self):
        shutil.rmtree(self.work, True)


def dump(role, init, identity=None):
    d = Dumper(role, init)
    try:
        return d.run(identity)
    finally:
        d.close()


def main(argv):
    if len(argv) < 2 or argv[1] not in ("se", "ev") or not CC:
        sys.stderr.write(__doc__)
        return 2
    init = "--no-init" not in argv
    result = dump(argv[1], init)
    text = json.dumps(result, indent=1, sort_keys=True) + "\n"
    if "--out" in argv:
        with open(argv[argv.index("--out") + 1], "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
