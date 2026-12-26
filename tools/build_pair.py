#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Build the pair bench: the SE role and the EV role of lincp, each with its own copy of the open LIN core, its generated tables and the host HAL,
in ONE process on one virtual LIN bus (the bus model of the open LIN stack, its tests/bench/vbus.c; tools/open_stack.py).

    python3 -I tools/build_pair.py [--out DIR] [--cc cc] [--no-sanitize]       (from the root of this tree; prints the path of the program)

Why renamed symbols: both roles are the same sources with different configuration, so their global names clash. Each source is compiled to
assembly; the global names the role's files define (`.globl`) get the role's prefix wherever they appear as a whole symbol token in the
assembly, and the result is assembled. (A C-level `#define` rename does not work: the layer builds the LIN signal accessors by token pasting,
`l_u8_rd_LI0_EvFrequencies`, and a global of the same name as a signal would be renamed inside them.) What a role calls and does not define itself
(the driver functions LIN_DRV_*, the libc, the sanitizer runtime) stays shared: the bus model defines the driver functions for both, told apart by
the hardware instance (SE: 0, EV: 1, set in tests/pair/bench-ev.toml).
The core, the tables and lincp are the same sources as the host seam build (tools/build_host.sh), compiled with the same flags.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402  (the pinned open LIN stack)
STACK = open_stack.stack_dir()
CORE = os.path.join(ROOT, "host", "core")
SIM = os.path.join(STACK, "tests", "ports", "s12-sci", "sim")
# with the real driver the EV's LIN interface is on SCI1 (hardware instance 1, as bench-ev.toml says); the SE's is on SCI0, as on the S12G96 board
# the scenarios run at Protocol Version 252, which the layer offers only when built with SUPPORT_PVERSION_252
V252 = "-DSUPPORT_PVERSION_252"
# the 60 s waits of LIN sleep (config.h) are 6, 10 and 12 s on the bench: the bus model logs 4096 frames, about 45 s of a session
SLEEP = ["-DEV_SLEEP_DELAY=6000UL", "-DEV_WAKE_PAUSE=6000UL", "-DSE_SLEEP_DELAY=10000UL", "-DSE_RETRY_WAKE=12000UL"]
SLEEP += ["-DSE_ZERO_PAUSE=15000UL"]    # and the 15 min for which an SE pauses at 0 A are 15 s
ROLES = {"se": {"toml": os.path.join(ROOT, "lin", "ref-se.toml"), "flags": ["-DCH_A_ONLY"] + SLEEP},
         "ev": {"toml": os.path.join(ROOT, "tests", "pair", "bench-ev.toml"), "flags": ["-DCH_A_ONLY", "-DEV_CONFIG", "-DROLE_EV"] + SLEEP,
                "real_flags": ["-DLINP_SCI0_ENABLED=0", "-DLINP_SCI1_ENABLED=1"]}}
# the port whose LIN glue (src/lin_driver, its configuration header) the real driver is built with. The XET256 board's LIN is SCI2, but the bench numbers its
# two nodes as hardware instances 0 and 1, so there the SE takes SCI0 and the EV SCI1 as well: the same port code, the part's own register model and tick.
PORTS = {"s12g96": {"dir": os.path.join(ROOT, "ports", "s12g96"), "config": "s12g96_lin_config.h", "se": [], "ev": []},
         "s12xet256": {"dir": os.path.join(ROOT, "ports", "s12xet256"), "config": "s12xet256_lin_config.h",
                       "se": ["-DLINP_SCI0_ENABLED=1", "-DLINP_SCI2_ENABLED=0"], "ev": ["-DLINP_SCI2_ENABLED=0"]}}


def run(cmd, **kw):
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True, **kw)
    if r.returncode != 0:
        sys.exit("command failed: %s\n%s%s" % (" ".join(cmd), r.stdout[-2000:], r.stderr[-4000:]))
    return r


def ensure_core():
    """The open core with the stack's patches applied, in a copy (same as tools/build_host.sh); rebuilt when the pin moved."""
    open_stack.core(CORE)


def generate(role, gen):
    os.makedirs(gen, exist_ok=True)
    env = dict(os.environ, PYTHONPATH=os.path.join(STACK, "src"))
    run([sys.executable, "-m", "lingen", "--config", ROLES[role]["toml"], "--out", gen], env=env)
    run([sys.executable, "-I", os.path.join(ROOT, "tools", "frames_json_to_ids_h.py"), os.path.join(gen, "frames.json"), os.path.join(gen, "lincp_frame_ids_gen.h")])
    run([sys.executable, "-I", os.path.join(ROOT, "tools", "lin_cfg_split_init.py"), gen])


def sources():
    out = []
    for sub in ("coreapi", "transport", "diagnostic"):
        d = os.path.join(CORE, sub)
        out += [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(".c")]
    out.append(os.path.join(CORE, "lowlevel", "lin.c"))
    return out


SYM_PREFIX = "_" if sys.platform == "darwin" else ""


def globals_defined_in(asm_text):
    names = set()
    # .globl / .private_extern: defined globals; .comm: a tentative definition (no .globl line: the object is common)
    for m in re.finditer(r"^\s*\.(?:globl|global|private_extern|comm)\s+([^\s,]+)", asm_text, re.M):
        n = m.group(1)
        if SYM_PREFIX and not n.startswith(SYM_PREFIX):
            continue
        names.add(n[len(SYM_PREFIX):])
    return names


def rename_asm(asm_text, names, prefix):
    """Every whole-symbol occurrence of a name in `names` gets `prefix_` (a symbol is not part of a longer identifier, a section name or a string)."""
    if not names:
        return asm_text
    alt = "|".join(re.escape(n) for n in sorted(names, key=len, reverse=True))
    rx = re.compile(r'(?<![\w$.@"/])' + re.escape(SYM_PREFIX) + r"(" + alt + r')(?![\w$"])')
    return rx.sub(lambda m: "%s%s_%s" % (SYM_PREFIX, prefix, m.group(1)), asm_text)


def ram_sections(asm_text, role):
    """The role's writable data into __DATA,__<role>data (initialised) and __DATA,__<role>bss (zero): what a reset of that node's MCU clears."""
    t = re.sub(r"^(\s*\.section\s+)__DATA,__data\b", r"\g<1>__DATA,__%sdata" % role, asm_text, flags=re.M)
    t = re.sub(r"^(\s*\.zerofill\s+)__DATA,__(?:bss|common),", r"\g<1>__DATA,__%sbss," % role, t, flags=re.M)
    if re.search(r"^\s*\.(?:comm|lcomm)\b", t, re.M):
        sys.exit("--ram-sections: a .comm/.lcomm object is left (compile with -fno-common)")
    return t


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "host", "build", "pair"))
    ap.add_argument("--cc", default=os.environ.get("CC", "cc"))
    ap.add_argument("--no-sanitize", action="store_true")
    ap.add_argument("--main", default=os.path.join(ROOT, "tests", "pair", "pair_main.c"))
    ap.add_argument("--lincp", default=os.path.join(ROOT, "lincp"), help="the layer's directory (a mutated copy for the mutation tests)")
    ap.add_argument("--exe", default="pair_bench")
    ap.add_argument("--ram-sections", action="store_true", help="put each role's writable data (its MCU's RAM: the layer, the core, the generated tables, the host HAL) in sections of its own, "
                    "so that the bench can clear one node's RAM as a watchdog reset does (macOS only; implies --no-sanitize: the sanitizer's red zones live in the same sections)")
    ap.add_argument("--driver", choices=["model", "real"], default="model", help="model: the bus model's own LIN_DRV_* functions (default); real: the open core's S12 SCI port "
                    "(the open LIN stack's ports/s12-sci, through the glue of ports/s12g96/src/lin_driver) on the register-level models of tests/ports/s12-sci/sim, one model per node")
    ap.add_argument("--port", choices=sorted(PORTS), default="s12g96", help="with --driver real: whose glue and part (default s12g96; s12xet256: the XET256 port's glue on the part's model)")
    a = ap.parse_args()
    real = a.driver == "real"
    if a.ram_sections:
        if sys.platform != "darwin" or real:
            sys.exit("--ram-sections: macOS and the model driver only")
        a.no_sanitize = True
    if a.port != "s12g96" and not real:
        sys.exit("--port: with --driver real only")
    if real and a.out == os.path.join(ROOT, "host", "build", "pair"):
        a.out = os.path.join(ROOT, "host", "build", "pair_real" + ("" if a.port == "s12g96" else "_" + a.port.replace("s12", "")))
    port = PORTS[a.port]
    cc = a.cc
    out = a.out
    san = [] if a.no_sanitize else ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
    if a.ram_sections:
        san = ["-fno-common", "-DPAIR_RAM_SECTIONS"]   # no tentative definitions: every object is a .zerofill or a __data definition the section rewrite sees
    ensure_core()
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    sys.path.insert(0, os.path.join(ROOT, "oracle"))
    import j3068_layouts
    with open(os.path.join(out, "pair_oracle.h"), "w", encoding="utf-8") as fh:
        fh.write(j3068_layouts.c_header())
    objs_all = []
    stubs = os.path.join(STACK, "tests", "stubs")
    bench = os.path.join(STACK, "tests", "bench")
    for role, spec in ROLES.items():
        spec = dict(spec, flags=spec["flags"] + [V252])
        gen = os.path.join(out, role, "gen")
        generate(role, gen)
        core_inc = [os.path.join(CORE, s) for s in ("include", "coreapi", "transport")]
        inc = ["-I" + p for p in [os.path.join(a.lincp, "include"), os.path.join(ROOT, "ports", "host"), gen] + core_inc + [stubs]]
        if real:   # the port's own headers (its linp_hal.h before the shared one), the glue's configuration, the register models' header, the bus model's
            inc += ["-I" + p for p in [os.path.join(port["dir"], "include"), os.path.join(STACK, "ports", "s12-sci", "include"),
                                      os.path.join(STACK, "ports", "common", "engine", "include"), os.path.join(STACK, "ports", "common", "hal"),
                                      os.path.join(STACK, "ports", "s12-sci", "src"), os.path.join(STACK, "ports", "common", "engine", "src"), SIM, bench]]
        srcs = [(f, ["-std=c99", "-w"]) for f in sources()] + [(os.path.join(gen, "lin_cfg.c"), ["-std=c99", "-w"])]
        lincp = [os.path.join(a.lincp, "src", f) for f in sorted(os.listdir(os.path.join(a.lincp, "src"))) if f.endswith(".c")]
        srcs += [(f, ["-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wdeclaration-after-statement"] + spec["flags"]) for f in lincp]
        srcs.append((os.path.join(ROOT, "ports", "host", "hal_host.c"), ["-std=c99", "-Wall", "-Wextra"] + (["-DPAIR_REAL_DRIVER", "-DLINP_TARGET_HOST=1"] if real else [])))
        if real:
            rflags = ["-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unknown-pragmas", "-DLINP_TARGET_HOST=1", "-DPAIR_REAL_DRIVER"] + spec["flags"] + \
                     spec.get("real_flags", []) + port[role]
            for w in ("cpu", "engine", "seam", "hal", "isr"):
                srcs.append((os.path.join(port["dir"], "src", "lin_driver", "lin_drv_%s.c" % w), rflags))
            srcs.append((os.path.join(port["dir"], "src", "lin_driver", "hal_lin_diag.c"), rflags))
            srcs.append((os.path.join(SIM, "sim.c"), rflags + ["-include", port["config"]]))   # the model sees the configuration the glue units see
        # pass 1: every source to assembly (the sanitizer's instrumentation included), to learn the global names the role defines
        d1 = os.path.join(out, role, "asm")
        os.makedirs(d1)
        asm = []
        for i, (f, fl) in enumerate(srcs):
            sfile = os.path.join(d1, "%02d_%s.s" % (i, os.path.basename(f)))
            run([cc] + san + fl + inc + ["-S", f, "-o", sfile])
            asm.append(sfile)
        names = set()
        for sfile in asm:
            names |= globals_defined_in(open(sfile, encoding="utf-8").read())
        if real:   # the register model installs its hooks into the one bus model: each node's goes to the bench program, which calls them both
            names |= {"vb_ext_set_reset_hook", "vb_ext_set_tick_hook"}
        names = sorted(names)
        with open(os.path.join(out, role, "renamed.txt"), "w", encoding="utf-8") as fh:
            fh.write("\n".join(names) + "\n")
        # the node harness is compiled the same way, but its own entry point is not renamed (it is not in `names`)
        hsrc = os.path.join(d1, "pair_node.s")
        run([cc, "-std=gnu99", "-Wall", "-Wextra"] + san + spec["flags"] + (["-DPAIR_REAL_DRIVER"] if real else []) + inc + ["-I" + os.path.join(ROOT, "tests", "pair"),
            "-DPAIR_NODE_GETTER=%s_pair_node" % role, "-S", os.path.join(ROOT, "tests", "pair", "pair_node.c"), "-o", hsrc])
        asm.append(hsrc)
        # pass 2: rename, assemble
        d2 = os.path.join(out, role, "objs")
        os.makedirs(d2)
        for sfile in asm:
            text = rename_asm(open(sfile, encoding="utf-8").read(), set(names), role)
            if a.ram_sections and sfile != hsrc:
                text = ram_sections(text, role)
            rfile = os.path.join(d2, os.path.basename(sfile))
            with open(rfile, "w", encoding="utf-8") as fh:
                fh.write(text)
            o = rfile[:-2] + ".o"
            run([cc, "-c", rfile, "-o", o])
            objs_all.append(o)
        print("%s: %d global names renamed" % (role, len(names)), file=sys.stderr)
    # the shared part: the bus model (against the EV tables: two hardware instances, no commander) and the bench program
    evgen = os.path.join(out, "ev", "gen")
    core_inc = [os.path.join(CORE, s) for s in ("include", "coreapi", "transport")]
    inc = ["-I" + p for p in [evgen, out, stubs, bench, os.path.join(ROOT, "tests", "pair"), os.path.join(ROOT, "ports", "host"), os.path.join(a.lincp, "include")] + core_inc]
    for src, fl in ((os.path.join(bench, "vbus.c"), ["-std=c99", "-Wall", "-Wextra", "-O1"] + (["-DVB_EXTERNAL_DRIVER"] if real else [])),
                    (a.main, ["-std=gnu99", "-Wall", "-Wextra", "-O1"] + (["-DPAIR_REAL_DRIVER"] if real else []))):
        o = os.path.join(out, os.path.basename(src) + ".o")
        r = run([cc] + san + fl + inc + ["-c", src, "-o", o])
        warn = [l for l in r.stderr.splitlines() if "warning" in l and os.path.join("tests", "pair") in l]
        if warn:
            sys.exit("warnings in our files:\n" + "\n".join(warn))
        objs_all.append(o)
    exe = os.path.join(out, a.exe)
    run([cc] + san + objs_all + ["-o", exe])
    print(exe)


if __name__ == "__main__":
    main()
