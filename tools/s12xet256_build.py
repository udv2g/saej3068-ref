#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Build helper of the XET256 firmware: the inputs a build needs, the gate its result must pass, and the image the board's loader takes.

    python3 -I tools/s12xet256_build.py prepare se|ev OUTDIR [--pilot-detect pp1|pp2] [--pe3-high] [--charge-led N] [--prox-pullup on|off]
                                            [--analog-raw] [--disable-prox-checking] [--no-start-guard] [--version-252] [--bench]
                                            [--open-stack DIR] [--stack 0x400]
    python3 -I tools/s12xet256_build.py gate --log BUILD.log --map PROJECT.map [--manifest OUTDIR/manifest.json]
    python3 -I tools/s12xet256_build.py image LINKER.s19 OUT.s19          (tools/s12x_loader_image.py make, with its checks)

prepare  writes, for the role (one LIN interface, CH_A_ONLY, on SCI2):
           lin/         the role's lingen input: lin/ref-<role>.toml with the interface on hardware instance 2 (the SCI number: the board's LIN is SCI2)
           gen/         lin_cfg.c/.h, lin_app_names.h, frames.json, lincp_frame_ids_gen.h (as for the S12G96)
           LIN_Open/    the open LIN core with its patches applied and the S12 SCI port (tools/open_stack.py assemble)
           fw.prm       the linker parameter file (tools/gen_s12xet256_prm.py): placement, stack, marker word, entry, every vector of the table at IVBR 0x7F
           s12xet256_layout.h   the stack's size and top
           manifest.json    compiler-neutral: sources, include directories, defines, the parameter file, the expectations (the part's compiler option: HCS12XE,
                            banked memory model, as the open stack's INTEGRATION.md section 2 says)
         --pilot-detect pp2 is the reworked board (the first bench's EV board); --pe3-high drives the companion computer's rail high (default: as the loader set it);
         --charge-led N lights LED N (1-4, port K bit 4 - N) while charging (default: none); --prox-pullup overrides the role's default (EV on, SE off);
         --analog-raw hands the layer the converter's readings unscaled; --disable-prox-checking builds the EV to ignore proximity (a bench with nothing on PP).
         --no-start-guard leaves out the start guard (the port's README: after 3 failed starts in a row the next start goes back to the loader).
         --version-252 also offers Protocol Version 252 (SUPPORT_PVERSION_252 in lincp/include/config.h; default: 3 and 2 only).
         --bench is the configuration of the first two-board bench (project decision, 2026-12-19): prox checking off in both roles (only the EV checks
         prox; nothing is on either board's PP pad), and the pilot detector of that bench's boards (SE board PP1, EV board PP2) unless --pilot-detect says
         otherwise, and Protocol Version 252, as --version-252. Everything else stays at its default: PE3 as the loader set it, no charge LED, the start guard on.
gate     judges a finished build: as the S12G96's gate (no error, no initialised writable data, no unexplained warning, no diagnostic from the port's own files,
         the budget) and this board's placement: every section inside its segment, the marker word at 0xE7DE, every vector of the table 0x7F10-0x7FFE where
         the list puts it and pointing into unpaged ROM, the entry at 0x7FFE, the hardware's reset vectors untouched.
"""
import argparse
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PORT = os.path.join(ROOT, "ports", "s12xet256")
sys.path.insert(0, HERE)
import cw_check_log  # noqa: E402
import open_stack  # noqa: E402
import s12x_loader_image  # noqa: E402
from s12g96_build import _json, extract_map, parse_map, run, slurp, write  # noqa: E402,F401  (the map reader and helpers are the S12G96's)

OWN_NAMES = ["hal_s12xet256.c", "s12xet256_isr.c", "s12xet256_reset.c", "s12xet256_marker.c", "identity_ref.c", "main.c", "hal_lin_diag.c",
             "lin_drv_cpu.c", "lin_drv_engine.c", "lin_drv_seam.c", "lin_drv_hal.c", "lin_drv_isr.c"]
UNPAGED_ROM = ("ROM_C000", "ROM_4000")
LIN_HARDWARE = 2


def device():
    return _json(os.path.join(PORT, "data", "s12xet256_device.json"))


def vector_list():
    return _json(os.path.join(PORT, "link", "vectors.json"))


def full_vector_table():
    """Every word of the table at IVBR: table address -> routine (the named routines, the trap for the rest, the entry in the three reset slots)."""
    d, v = device(), vector_list()
    ivbr = d["application"]["ivbr"]
    table = {}
    for name, vec in d["vectors"].items():
        if vec.get("fixed"):
            table[(ivbr << 8) + (vec["address"] & 0xFF)] = "lincp_reset"
        else:
            table[(ivbr << 8) + vec["offset"]] = v["common"].get(name, v["default"])
    return table


def lin_toml(role, outdir):
    """The role's lingen input with the LIN interface on the board's SCI (hardware instance 2) and the LDF paths made absolute."""
    src = os.path.join(ROOT, "lin", "ref-%s.toml" % role)
    text = slurp(src)
    text, n = re.subn(r"(?m)^hardware = 0$", "hardware = %d" % LIN_HARDWARE, text)
    if n != 1:
        raise SystemExit("%s: expected one 'hardware = 0' line, found %d" % (src, n))
    text = re.sub(r'(?m)^(ldf\s*=\s*)"(ldf/[^"]+)"', lambda m: '%s"%s"' % (m.group(1), os.path.join(ROOT, "lin", m.group(2)).replace("\\", "/")), text)
    text = "# Generated by tools/s12xet256_build.py from lin/ref-%s.toml: the interface on hardware instance %d (SCI2). Do not edit.\n" % (role, LIN_HARDWARE) + text
    path = os.path.join(outdir, "lin", "ref-%s-sci2.toml" % role)
    write(path, text)
    return path


def prepare(role, outdir, stack_src, stack, pilot_detect=None, pe3_high=False, charge_led=None, prox_pullup=None, analog_raw=False, disable_prox_checking=False,
            bench=False, no_start_guard=False, version_252=False):
    if bench:
        disable_prox_checking = True
        version_252 = True
        pilot_detect = pilot_detect or ("pp2" if role == "ev" else "pp1")
    pilot_detect = pilot_detect or "pp1"
    outdir = os.path.abspath(outdir)
    stack_src = open_stack.require(stack_src)
    gen = os.path.join(outdir, "gen")
    shutil.rmtree(gen, True)
    lin_open = open_stack.assemble(outdir, stack_src)
    core = os.path.join(lin_open, "core")
    os.makedirs(gen)
    toml = lin_toml(role, outdir)
    run([sys.executable, "-m", "lingen", "--config", toml, "--out", gen], env=dict(os.environ, PYTHONPATH=os.path.join(stack_src, "src")), cwd=ROOT)
    run([sys.executable, "-I", os.path.join(HERE, "frames_json_to_ids_h.py"), os.path.join(gen, "frames.json"), os.path.join(gen, "lincp_frame_ids_gen.h")])
    run([sys.executable, "-I", os.path.join(HERE, "lin_cfg_split_init.py"), gen])

    v = vector_list()
    cmd = [sys.executable, "-I", os.path.join(HERE, "gen_s12xet256_prm.py"), "--reset", "lincp_reset", "--stack", stack, "--default-vector", v["default"],
           "--layout-header", os.path.join(outdir, "s12xet256_layout.h")]
    for name, fn in sorted(v["common"].items()):
        cmd += ["--vector", "%s=%s" % (name, fn)]
    write(os.path.join(outdir, "fw.prm"), run(cmd).stdout)

    def srcs(directory):
        d = os.path.join(ROOT, directory)
        return [os.path.join(directory, f) for f in sorted(os.listdir(d)) if f.endswith(".c")]

    core_srcs = []
    for d in ("coreapi", "transport", "diagnostic", "lowlevel"):
        for f in sorted(os.listdir(os.path.join(core, d))):
            if f.endswith(".c") and f != "lin_driver.c":
                core_srcs.append(os.path.join("LIN_Open", "core", d, f))
    defines = ["CH_A_ONLY"] + (["EV_CONFIG"] if role == "ev" else []) + (["BOARD_PILOT_DETECT_PP2"] if pilot_detect == "pp2" else []) + \
              (["BOARD_PE3_DRIVE_HIGH"] if pe3_high else []) + (["BOARD_CHARGE_LED=%d" % (4 - charge_led)] if charge_led else []) + \
              (["BOARD_PROX_PULLUP_%s" % prox_pullup.upper()] if prox_pullup else []) + (["BOARD_ANALOG_RAW"] if analog_raw else []) + \
              (["DISABLE_PROX_CHECKING"] if disable_prox_checking else []) + (["BOARD_START_GUARD_OFF"] if no_start_guard else []) + \
              (["SUPPORT_PVERSION_252"] if version_252 else [])
    table = full_vector_table()
    manifest = {
        "role": role, "channels": 1, "stack": int(stack, 0), "entry": "lincp_reset", "pilot_detect": pilot_detect, "pe3_high": pe3_high,
        "cpu": "HCS12XE", "memory_model": "banked", "lin_hardware_instance": LIN_HARDWARE, "configuration": "bench" if bench else "custom",
        "defines": defines,
        "sources_repo": srcs("lincp/src") + srcs("ports/s12xet256/src") + srcs("ports/s12xet256/src/lin_driver"),
        "sources_outdir": [os.path.join("gen", "lin_cfg.c")] + core_srcs,
        "include_repo": ["lincp/include", "ports/s12xet256/include"],
        "include_outdir": ["LIN_Open/port/" + d for d in open_stack.PORT_INCLUDES] + ["gen", "LIN_Open/core/include"],
        "open_stack": {"repository": open_stack.REPO, "commit": open_stack.REV}, "parameter_file": "fw.prm", "layout_header": "s12xet256_layout.h",
        "vector_table": {"0x%04X" % a: fn for a, fn in sorted(table.items())}, "default_vector": v["default"],
        "image": "tools/s12xet256_build.py image <the linker's S-records> <image>: the loader's form (tools/s12x_loader_image.py)",
    }
    write(os.path.join(outdir, "manifest.json"), json.dumps(manifest, indent=1, sort_keys=True) + "\n")
    print("prepared %s in %s: %d sources, %d vector words, stack %s, pilot detect %s" % (role, outdir, len(manifest["sources_repo"]) + len(manifest["sources_outdir"]),
                                                                                      len(table), stack, pilot_detect.upper()))
    return 0


def segment_ranges():
    """name -> (low, high) of every segment the parameter file defines (local addresses; banked pages as 0xPP8000)."""
    seg = slurp(os.path.join(PORT, "link", "s12xet256_segments.prm.inc"))
    return {m.group(1): (int(m.group(2), 16), int(m.group(3), 16)) for m in re.finditer(r"^\s*(\w+)\s*=\s*READ_\w+\s+0x([0-9A-F]+)\s+TO\s+0x([0-9A-F]+);", seg, re.M)}


def gate(log_text, map_text, manifest=None, own_names=None, budget=None):
    """Every violation as a string; an empty list is a pass. Also returns the sizes it measured."""
    problems = []
    p, _initialised = cw_check_log.judge(log_text, 0)
    problems += p
    own = set(own_names or OWN_NAMES)
    for line in log_text.splitlines():
        m = re.match(r"\s+(ERROR|WARNING|INFORMATION)\s+(\S+?):(-?\d+):", line)
        if m and os.path.basename(m.group(2).replace("\\", "/")) in own:
            problems.append("diagnostic from the port's own file: " + line.strip()[:160])
    budget = budget or _json(os.path.join(PORT, "data", "budget.json"))
    m = parse_map(map_text)
    if not m["sections"]:
        problems.append("the map has no section allocation")
        return problems, {}
    sec = m["sections"]
    segs = segment_ranges()
    ram_bytes = sum(hi - lo + 1 for name, (lo, hi) in segs.items() if name.startswith("RAM"))
    ram = sum(s["size"] for s in sec if s["segment"].startswith("RAM"))
    rom = sum(s["size"] for s in sec if s["segment"] in UNPAGED_ROM)
    code = sum(s["size"] for s in sec if s["segment"].startswith("PAGE_"))
    stack = sum(s["size"] for s in sec if s["name"] == ".stack")
    sizes = {"ram": ram, "ram_free": ram_bytes - ram, "unpaged_rom": rom, "banked_code": code, "stack": stack}
    if any(s["name"] in (".data", ".copy") for s in sec) or m["copydown"]:
        problems.append("the image has initialised writable data (a .data section or a copy-down table)")
    if ram_bytes - ram < budget["ram_free_min"]:
        problems.append("RAM left %d B, budget at least %d B" % (ram_bytes - ram, budget["ram_free_min"]))
    if rom > budget["unpaged_rom_max"]:
        problems.append("unpaged ROM %d B, budget at most %d B" % (rom, budget["unpaged_rom_max"]))
    if code > budget["banked_code_max"]:
        problems.append("banked code %d B, budget at most %d B" % (code, budget["banked_code_max"]))
    if stack < budget["stack_min"]:
        problems.append("stack %d B, budget at least %d B" % (stack, budget["stack_min"]))
    if manifest and stack != manifest["stack"]:
        problems.append("stack %d B, the manifest says %d B" % (stack, manifest["stack"]))
    d = device()
    table = ((d["application"]["ivbr"] << 8) + 0x10, (d["application"]["ivbr"] << 8) + 0xFF)
    for s in sec:
        rng = segs.get(s["segment"])
        if rng is None and re.fullmatch(r"\.vectSeg\d+", s["segment"]):
            rng = table                          # the linker's own segment for the VECTOR ADDRESS lines: only the table at IVBR may be one
        if rng is None:
            problems.append("section %s is in segment %s, which the parameter file does not define" % (s["name"], s["segment"]))
        elif s["size"] and not (rng[0] <= s["from"] and s["to"] <= rng[1]):
            problems.append("section %s lies outside its segment %s: 0x%X..0x%X" % (s["name"], s["segment"], s["from"], s["to"]))
    marker = [s for s in sec if s["segment"] == "APP_MARKER_SEG"]
    if not marker or marker[0]["from"] != d["application"]["marker_local"] or marker[0]["size"] != 2:
        problems.append("the loader's marker word is not placed at 0x%04X: %s" % (d["application"]["marker_local"], marker))

    expected = {int(a, 16): fn for a, fn in manifest["vector_table"].items()} if manifest else full_vector_table()
    placed = {addr: (init, fn) for addr, init, fn in m["vectors"]}
    for addr, fn in sorted(expected.items()):
        got = placed.get(addr)
        if got is None:
            problems.append("vector word 0x%04X is not set; expected %s" % (addr, fn))
        elif got[1] != fn:
            problems.append("vector word 0x%04X points at %s, expected %s" % (addr, got[1], fn))
        elif not (0x4000 <= got[0] <= 0x7EFF or 0xC000 <= got[0] <= d["application"]["marker_local"] - 1):
            problems.append("vector word 0x%04X: the routine %s is at 0x%04X, which is not unpaged ROM" % (addr, fn, got[0]))
    for addr, _init, fn in m["vectors"]:
        if addr not in expected:
            problems.append("a vector the table does not have is set: 0x%04X -> %s (the hardware's reset vectors are the loader's)" % (addr, fn))
    entry = manifest["entry"] if manifest else "lincp_reset"
    if m["entry"] is None or m["entry"][1] != entry:
        problems.append("the image's entry point is not %s: %s" % (entry, m["entry"]))
    sizes["vectors_set"] = len(m["vectors"])
    return problems, sizes


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("prepare")
    p.add_argument("role", choices=["se", "ev"])
    p.add_argument("outdir")
    p.add_argument("--pilot-detect", choices=["pp1", "pp2"], default=None, help="default pp1 (with --bench: pp1 for se, pp2 for ev)")
    p.add_argument("--pe3-high", action="store_true")
    p.add_argument("--charge-led", type=int, choices=[1, 2, 3, 4], default=None)
    p.add_argument("--prox-pullup", choices=["on", "off"], default=None)
    p.add_argument("--analog-raw", action="store_true")
    p.add_argument("--disable-prox-checking", action="store_true")
    p.add_argument("--no-start-guard", action="store_true")
    p.add_argument("--version-252", action="store_true")
    p.add_argument("--bench", action="store_true", help="the first two-board bench's configuration")
    p.add_argument("--open-stack", default=None)
    p.add_argument("--stack", default="0x400")
    g = sub.add_parser("gate")
    g.add_argument("--log", required=True)
    g.add_argument("--map", required=True)
    g.add_argument("--manifest")
    i = sub.add_parser("image")
    i.add_argument("input")
    i.add_argument("output")
    e = sub.add_parser("extract-map")
    e.add_argument("map")
    e.add_argument("out")
    a = ap.parse_args(argv)
    if a.cmd == "prepare":
        return prepare(a.role, a.outdir, a.open_stack, a.stack, a.pilot_detect, a.pe3_high, a.charge_led, a.prox_pullup, a.analog_raw, a.disable_prox_checking,
                       a.bench, a.no_start_guard, a.version_252)
    if a.cmd == "image":
        return s12x_loader_image.main(["make", a.input, a.output])
    if a.cmd == "extract-map":
        write(a.out, extract_map(slurp(a.map)))
        return 0
    manifest = _json(a.manifest) if a.manifest else None
    problems, sizes = gate(slurp(a.log), slurp(a.map), manifest)
    for k in ("banked_code", "unpaged_rom", "ram", "ram_free", "stack", "vectors_set"):
        if k in sizes:
            print("%-14s %d" % (k, sizes[k]))
    for pr in problems:
        print("VIOLATION: " + pr)
    print("gate: %s" % ("FAILED, %d violation(s)" % len(problems) if problems else "passed"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
