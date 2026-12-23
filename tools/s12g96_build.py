#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Build helper of the S12G96 firmware: the inputs a build needs, and the gate its result must pass.

    python3 -I tools/s12g96_build.py prepare se|ev OUTDIR [--version-252] [--open-stack DIR] [--stack 0x400]
    python3 -I tools/s12g96_build.py gate --log BUILD.log --map PROJECT.map [--manifest OUTDIR/manifest.json] [--own-names a.c,b.c]
    python3 -I tools/s12g96_build.py extract-map PROJECT.map OUT.txt          (the three parts of a map a test or a review needs, no paths)

prepare  writes, for the role (the build is one LIN interface, CH_A_ONLY):
           gen/         lin_cfg.c/.h, lin_app_names.h, frames.json, lincp_frame_ids_gen.h (lingen, then the frame-ID header, then lin_cfg_split_init)
           LIN_Open/    the open LIN core with its patches applied and the S12 SCI port (tools/open_stack.py assemble: LIN_Open/core, LIN_Open/port,
                        the stack's licence, SOURCE.json with the commit and every file's sha256)
           fw.prm       the linker parameter file: placement, stack, the reset entry, every interrupt vector of ports/s12g96/link/vectors.json
           s12g96_layout.h   the stack's size and top, from the same numbers as the parameter file (the reset entry includes it)
           manifest.json    compiler-neutral: the sources in order, include directories in order, defines, the parameter file, the expectations
         --version-252 also offers Protocol Version 252 (SUPPORT_PVERSION_252 in lincp/include/config.h; default: 3 and 2 only).
         The compiler and project are the integrator's: nothing here names one. The manifest is what a project file is made from.
gate     judges a finished build: no error, no initialised writable data (L1981, an empty copy-down), no warning that is not understood, no
         diagnostic at all from the port's own files, every vector where the manual puts it and pointing into unpaged ROM, the reset entry in
         place, the stack as configured, and the sizes within ports/s12g96/data/budget.json. Exit status 1 with every violation listed.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PORT = os.path.join(ROOT, "ports", "s12g96")
sys.path.insert(0, HERE)
import cw_check_log  # noqa: E402  (the log judge: errors, L1981, warnings that are not understood)
import open_stack  # noqa: E402  (the pinned open LIN stack)


def _text(path, **kw):
    """The whole text of a file, closed again (no ResourceWarning)."""
    with open(path, encoding="utf-8", **kw) as fh:
        return fh.read()


def _json(path):
    with open(path, encoding="utf-8") as fh:
        return json.load(fh)

# the port's own files: a diagnostic from any of them, of any severity, fails the gate
OWN_NAMES = ["hal_s12g96.c", "s12g96_isr.c", "identity_ref.c", "main.c", "s12g96_reset.c", "hal_lin_diag.c",
             "lin_drv_cpu.c", "lin_drv_engine.c", "lin_drv_seam.c", "lin_drv_hal.c", "lin_drv_isr.c"]
UNPAGED_ROM = ("ROM_C000", "ROM_4000")


def slurp(path):
    with open(path, encoding="utf-8", errors="replace") as fh:
        return fh.read()


def write(path, text):
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise SystemExit("failed: %s\n%s%s" % (" ".join(cmd[:5]), r.stdout[-800:], r.stderr[-1500:]))
    return r


def vector_table(channels=1):
    """The routines the port names in the vector table (ours and the driver's)."""
    v = _json(os.path.join(PORT, "link", "vectors.json"))
    table = dict(v["common"])
    if channels == 2:
        table.update(v["dual_channel"])
    return table


def default_vector():
    return _json(os.path.join(PORT, "link", "vectors.json")).get("default")


def full_vector_table(channels=1):
    """Every vector of the part but the reset: the named routines, the trap for every other interrupt, the reset entry for the clock monitor and COP resets."""
    table = vector_table(channels)
    trap = default_vector()
    if trap:
        device = _json(os.path.join(PORT, "data", "s12g96_device.json"))
        for name in device["vectors"]:
            if name != "RESET" and name not in table:
                table[name] = "lincp_reset" if name in ("CLOCK_MONITOR", "COP") else trap
    return table


# ---- prepare ------------------------------------------------------------------------------------------------------------------------------------

def prepare(role, outdir, stack_src, stack, version_252=False):
    outdir = os.path.abspath(outdir)
    stack_src = open_stack.require(stack_src)
    gen = os.path.join(outdir, "gen")
    shutil.rmtree(gen, True)
    lin_open = open_stack.assemble(outdir, stack_src)
    core = os.path.join(lin_open, "core")
    os.makedirs(gen)
    run([sys.executable, "-m", "lingen", "--config", os.path.join(ROOT, "lin", "ref-%s.toml" % role), "--out", gen],
        env=dict(os.environ, PYTHONPATH=os.path.join(stack_src, "src")), cwd=ROOT)
    run([sys.executable, "-I", os.path.join(HERE, "frames_json_to_ids_h.py"), os.path.join(gen, "frames.json"), os.path.join(gen, "lincp_frame_ids_gen.h")])
    run([sys.executable, "-I", os.path.join(HERE, "lin_cfg_split_init.py"), gen])

    vectors = full_vector_table(1)
    cmd = [sys.executable, "-I", os.path.join(HERE, "gen_s12g96_prm.py"), "--reset", "lincp_reset", "--stack", stack,
           "--layout-header", os.path.join(outdir, "s12g96_layout.h")]
    for name, fn in sorted(vector_table(1).items()):
        cmd += ["--vector", "%s=%s" % (name, fn)]
    if default_vector():
        cmd += ["--default-vector", default_vector()]
    write(os.path.join(outdir, "fw.prm"), run(cmd).stdout)

    def srcs(directory, skip=()):
        d = os.path.join(ROOT, directory)
        return [os.path.join(directory, f) for f in sorted(os.listdir(d)) if f.endswith(".c") and f not in skip]

    core_srcs = []
    for d in ("coreapi", "transport", "diagnostic", "lowlevel"):
        for f in sorted(os.listdir(os.path.join(core, d))):
            if f.endswith(".c") and f != "lin_driver.c":   # the vendor's UART wrapper: the open S12 SCI driver replaces it
                core_srcs.append(os.path.join("LIN_Open", "core", d, f))
    manifest = {
        "role": role, "channels": 1, "stack": int(stack, 0), "entry": "lincp_reset",
        "defines": ["CH_A_ONLY"] + (["EV_CONFIG"] if role == "ev" else []) + (["SUPPORT_PVERSION_252"] if version_252 else []),
        "sources_repo": srcs("lincp/src") + srcs("ports/s12g96/src") + srcs("ports/s12g96/src/lin_driver"),
        "sources_outdir": [os.path.join("gen", "lin_cfg.c")] + core_srcs,
        "include_repo": ["lincp/include", "ports/s12g96/include"],
        # contract v1 P4 of the open LIN stack (its docs/PORT-CONTRACT.md and ports/s12-sci/INTEGRATION.md section 1): the port's include/, the shared
        # engine's include/, the shared S12SCIV5 sequences, then the source directories the wrappers include from (the port's src/ for ours in
        # ports/s12g96/src/lin_driver, the shared engine's src/ for the port's); no other port's directory. The shims stand in for the two standard headers.
        "include_outdir": ["LIN_Open/port/" + d for d in open_stack.PORT_INCLUDES] + ["gen", "LIN_Open/core/include"],
        "open_stack": {"repository": open_stack.REPO, "commit": open_stack.REV}, "parameter_file": "fw.prm", "layout_header": "s12g96_layout.h",
        "vectors": vectors, "default_vector": default_vector(),
    }
    write(os.path.join(outdir, "manifest.json"), json.dumps(manifest, indent=1, sort_keys=True) + "\n")
    print("prepared %s in %s: %d sources, %d vectors, stack %s" % (role, outdir, len(manifest["sources_repo"]) + len(manifest["sources_outdir"]), len(vectors), stack))
    return 0


# ---- the map ------------------------------------------------------------------------------------------------------------------------------------

def block(text, heading):
    """The text of one section of the linker's map, from its heading to the line of asterisks (or the end)."""
    i = text.find(heading)
    if i < 0:
        return ""
    j = text.find("\n*****", i)
    return text[i:j if j >= 0 else len(text)]


def parse_map(text):
    sections = []
    for line in block(text, "SECTION-ALLOCATION SECTION").splitlines()[3:]:
        m = re.match(r"(\S+)\s+(\d+)\s+(R/W|R|N/I)\s+0x([0-9A-F]+)\s+0x([0-9A-F]+)\s+(\S+)", line)
        if m and not m.group(1).startswith(".abs"):
            sections.append({"name": m.group(1), "size": int(m.group(2)), "type": m.group(3), "from": int(m.group(4), 16), "to": int(m.group(5), 16), "segment": m.group(6)})
    vectors = [(int(m.group(1), 16), int(m.group(2), 16), m.group(3)) for m in re.finditer(r"^\s*0x([0-9A-F]{4})\s+0x([0-9A-F]+)\s+(\S+)\s*$", block(text, "VECTOR-ALLOCATION SECTION"), re.M)]
    entry = re.search(r"Entry point:\s*0x([0-9A-F]+)\s*\((\S+)\)", text)
    copydown = [l for l in block(text, "COPYDOWN SECTION").splitlines()[1:] if l.strip() and not l.startswith("---")]
    return {"sections": sections, "vectors": vectors, "entry": (int(entry.group(1), 16), entry.group(2)) if entry else None, "copydown": copydown}


def extract_map(text):
    parts = [block(text, "STARTUP SECTION"), block(text, "SECTION-ALLOCATION SECTION"), block(text, "COPYDOWN SECTION"), block(text, "MODULE STATISTIC")]
    # SECTION-ALLOCATION and VECTOR-ALLOCATION share one block in the real map when no asterisk line separates them: keep through the vectors
    i = text.find("SECTION-ALLOCATION SECTION")
    ends = [k for k in (text.find(h, i + 1) for h in ("OBJECT-ALLOCATION SECTION", "COPYDOWN SECTION", "MODULE STATISTIC")) if k > i]
    if i >= 0 and ends:   # a full map goes on to the object allocation; an extract of one goes on to the next kept part
        parts[1] = text[i:min(ends)].rstrip() + "\n"
    clean = [p.rstrip().rstrip("*").rstrip() for p in parts if p]   # canonical: each part without its trailing rule, one rule between parts
    return "\n\n*****\n".join(clean) + "\n"


# ---- the gate -------------------------------------------------------------------------------------------------------------------------------------

def gate(log_text, map_text, manifest=None, own_names=None, budget=None, device=None):
    """Every violation as a string; an empty list is a pass. Also returns the sizes it measured."""
    problems = []
    max_init = 0
    p, initialised = cw_check_log.judge(log_text, max_init)
    problems += p
    own = set(own_names or OWN_NAMES)
    for line in log_text.splitlines():
        m = re.match(r"\s+(ERROR|WARNING|INFORMATION)\s+(\S+?):(-?\d+):", line)
        if m and os.path.basename(m.group(2).replace("\\", "/")) in own:
            problems.append("diagnostic from the port's own file: " + line.strip()[:160])

    budget = budget or _json(os.path.join(PORT, "data", "budget.json"))
    device = device or _json(os.path.join(PORT, "data", "s12g96_device.json"))
    m = parse_map(map_text)
    if not m["sections"]:
        problems.append("the map has no section allocation")
        return problems, {}
    sec = m["sections"]
    ram = sum(s["size"] for s in sec if s["segment"] == "RAM")
    ram_bytes = 8192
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
    for s in sec:
        if s["segment"] in UNPAGED_ROM and (s["from"] < 0x4000 or s["to"] > 0xFEFF):
            problems.append("section %s lies outside the unpaged ROM it names: 0x%X..0x%X" % (s["name"], s["from"], s["to"]))

    expected = dict(manifest["vectors"]) if manifest else full_vector_table(1)
    trapped = bool(manifest.get("default_vector")) if manifest else default_vector() is not None
    placed = {addr: (init, fn) for addr, init, fn in m["vectors"]}
    for name, fn in sorted(expected.items()):
        addr = device["vectors"][name]["address"]
        got = placed.get(addr)
        if got is None:
            problems.append("vector %s (0x%04X) is not set; expected %s" % (name, addr, fn))
        elif got[1] != fn:
            problems.append("vector %s (0x%04X) points at %s, expected %s" % (name, addr, got[1], fn))
        elif not (0x4000 <= got[0] < 0x8000 or 0xC000 <= got[0] <= 0xFEFF):
            problems.append("vector %s: the routine %s is at 0x%04X, which is not unpaged ROM" % (name, fn, got[0]))
    reset_addr = device["vectors"]["RESET"]["address"]
    reset = placed.get(reset_addr)
    entry = manifest["entry"] if manifest else "lincp_reset"
    if reset is None or reset[1] != entry:
        problems.append("the reset vector is not %s: %s" % (entry, reset))
    if m["entry"] is None or m["entry"][1] != entry:
        problems.append("the image's entry point is not %s: %s" % (entry, m["entry"]))
    known = {device["vectors"][n]["address"] for n in expected} | {reset_addr}
    for addr, init, fn in m["vectors"]:
        if addr not in known:
            problems.append("an unexpected vector is set: 0x%04X -> %s" % (addr, fn))
    sizes["vectors_set"] = len(m["vectors"])
    sizes["vectors_unset"] = len(device["vectors"]) - len(m["vectors"])
    if trapped and sizes["vectors_unset"]:   # with a trap routine in the port no vector may be left erased
        problems.append("%d vectors are unset: with the trap routine every vector of the part must be set" % sizes["vectors_unset"])
    return problems, sizes


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("prepare")
    p.add_argument("role", choices=["se", "ev"])
    p.add_argument("outdir")
    p.add_argument("--open-stack", default=None, help="the export of the open LIN stack (default open-lincp-stack/; tools/open_stack.py fetch)")
    p.add_argument("--stack", default="0x400")
    p.add_argument("--version-252", action="store_true")
    g = sub.add_parser("gate")
    g.add_argument("--log", required=True)
    g.add_argument("--map", required=True)
    g.add_argument("--manifest")
    g.add_argument("--own-names", help="comma-separated file names to hold to 'no diagnostic at all' (default: the port's own files)")
    e = sub.add_parser("extract-map")
    e.add_argument("map")
    e.add_argument("out")
    a = ap.parse_args(argv)
    if a.cmd == "prepare":
        return prepare(a.role, a.outdir, a.open_stack, a.stack, a.version_252)
    if a.cmd == "extract-map":
        write(a.out, extract_map(slurp(a.map)))
        return 0
    manifest = _json(a.manifest) if a.manifest else None
    problems, sizes = gate(slurp(a.log), slurp(a.map), manifest, a.own_names.split(",") if a.own_names else None)
    for k in ("banked_code", "unpaged_rom", "ram", "ram_free", "stack", "vectors_set", "vectors_unset"):
        if k in sizes:
            print("%-14s %d" % (k, sizes[k]))
    for pr in problems:
        print("VIOLATION: " + pr)
    print("gate: %s" % ("FAILED, %d violation(s)" % len(problems) if problems else "passed"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
