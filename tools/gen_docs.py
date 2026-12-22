#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Write the parts of the documentation that are read from the code, so that they cannot drift from it.

    python3 -I tools/gen_docs.py            rewrite every generated section in place
    python3 -I tools/gen_docs.py --check    exit status 1, and the sections named, if any is not what the code gives (tests/test_docs.py runs this)

A generated section sits between two comment lines of a Markdown file:

    <!-- BEGIN GENERATED name (tools/gen_docs.py): do not edit by hand -->
    ...
    <!-- END GENERATED name -->

Sections and where their content comes from:

    scenarios     docs/TESTING.md          the SCENARIOS table and the REQ lines of tests/pair/pair_main.c, with tests/pair/scenario_notes.json
    requirements  docs/CONFORMANCE.md      oracle/requirements.py and the REQ tags of the tests (tools/req_coverage.py)
    deviations    docs/CONFORMANCE.md      KNOWN_DEVIATIONS of tests/test_pair_bench.py
    hal           docs/HAL.md              the declarations of lincp/include/hal_core.h and hal_j3068.h
    entry-points  docs/HAL.md              the declarations of lincp/include/lincp.h
    timers        docs/TIMING.md           the T_ constants of lincp/include/lin-cp.h (the standard's timers as the layer uses them)
    pins          ports/s12g96/README.md   ports/s12g96/include/board_ref.h
    vectors       ports/s12g96/README.md   ports/s12g96/link/vectors.json
    budget        ports/s12g96/README.md   ports/s12g96/data/budget.json
    xe-pins       ports/s12xet256/README.md   ports/s12xet256/include/board_xet256.h
    xe-vectors    ports/s12xet256/README.md   ports/s12xet256/link/vectors.json, data/s12xet256_device.json
    xe-budget     ports/s12xet256/README.md   ports/s12xet256/data/budget.json
"""
import importlib.util
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BEGIN = "<!-- BEGIN GENERATED %s (tools/gen_docs.py): do not edit by hand -->"
END = "<!-- END GENERATED %s -->"
SECTION = re.compile(r"<!-- BEGIN GENERATED ([a-z-]+) \(tools/gen_docs\.py\): do not edit by hand -->\n(.*?)<!-- END GENERATED \1 -->", re.S)


def _read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as fh:
        return fh.read()


def _cell(text):
    return text.replace("|", "\\|").replace("\n", " ")


# ---- the pair bench's scenarios -----------------------------------------------------------------------------------------------

def scenarios():
    """[(name, [requirement ids], note)] in the order of the SCENARIOS table, then the scenarios main() dispatches by name."""
    src = _read("tests/pair/pair_main.c")
    table = re.search(r"static const scenario_t SCENARIOS\[\] = \{(.*?)\n\};", src, re.S).group(1)
    pairs = re.findall(r'\{\s*"(\w+)",\s*(\w+)\s*\}', table)
    reqs = {}
    for m in re.finditer(r"/\*\s*REQ:\s*([^*]+?)\s*\*/\s*\n\s*static void (\w+)", src):
        reqs[m.group(2)] = [r.strip() for r in m.group(1).split(",")]
    extra = [n for n in re.findall(r'strcmp\(which, "(\w+)"\) == 0 && argc', src)]
    notes = json.loads(_read("tests/pair/scenario_notes.json"))["scenarios"]
    out = [(name, reqs.get(fn, []), notes.get(name)) for name, fn in pairs]
    out += [(name, reqs.get("sc_" + name, []), notes.get(name)) for name in extra if name not in dict(pairs)]
    return out


def _bench_plan():
    """How tests/test_pair_bench.py runs each scenario: {name: what runs it}."""
    sys.path.insert(0, os.path.join(ROOT, "tests"))
    try:
        tpb = _load("tests/test_pair_bench.py", "test_pair_bench_for_docs")
    finally:
        sys.path.remove(os.path.join(ROOT, "tests"))
    plan = {}
    for _label, name, _args in tpb.SCENARIOS:
        plan.setdefault(name, "both drivers")
    for v in tpb.VARIANTS:
        plan.setdefault(v[2], "layer variants")
    for name in tpb.WATCHDOG_SCENARIOS:
        plan.setdefault(name, "watchdog resets (macOS)")
    plan.setdefault("tick_phases", "tick-phase sweep")
    return plan


def gen_scenarios():
    rows = scenarios()
    plan = _bench_plan()
    counts = {}
    for name, _r, _n in rows:
        counts[plan.get(name, "no test")] = counts.get(plan.get(name, "no test"), 0) + 1
    lines = ["%d scenarios. %s. Run one with `host/build/pair/pair_bench NAME` (or `host/build/pair_real/pair_bench NAME` for the real driver). "
             "Requirements are the scenario's `REQ:` line in `tests/pair/pair_main.c`; a scenario without one describes what the layer does. "
             "\"Run by\" is how `tests/test_pair_bench.py` runs it: on both drivers (the bus model, and the real S12 SCI port: once with the S12G96 port's glue, once "
             "with the XET256 port's on the XET256's model), through layer variants (the layer or a peer "
             "built with one change), in the watchdog-reset class, in the tick-phase sweep, or not at all (a diagnostic printout)."
             % (len(rows), ", ".join("%d %s" % (counts[k], k) for k in sorted(counts, key=lambda k: -counts[k]))), "",
             "| Scenario | What it sets up and checks | Requirements it shows | Run by |", "|---|---|---|---|"]
    for name, reqs, note in rows:
        lines.append("| `%s` | %s | %s | %s |" % (name, _cell(note or "(no note)"), ", ".join(reqs) if reqs else "none", plan.get(name, "no test")))
    return "\n".join(lines) + "\n"


# ---- requirements and deviations ------------------------------------------------------------------------------------------------

def _load(rel, name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(ROOT, rel))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def _short_test(tid):
    """'test_pair_bench.PairBench.test_session' -> 'test_pair_bench: PairBench.test_session'; C tags stay as they are."""
    parts = tid.split(".")
    if len(parts) >= 3 and parts[0].startswith("test_"):
        return "%s: %s" % (parts[0], ".".join(parts[1:]))
    return tid


def gen_requirements():
    cov = _load("tools/req_coverage.py", "req_coverage")
    tags = cov.python_tags()
    for k, v in cov.c_tags().items():
        tags.setdefault(k, []).extend(v)
    reqs = _load("oracle/requirements.py", "requirements").REQS
    covered = sum(1 for r in reqs if tags.get(r[0]))
    lines = ["%d requirements are typed in `oracle/requirements.py`; %d of them have at least one test. Statements are this project's paraphrase, "
             "never the standard's text: read the clause itself." % (len(reqs), covered), "",
             "| Requirement | Kind | Statement (paraphrased) | Tests that show it |", "|---|---|---|---|"]
    for rid, statement, strength in reqs:
        tests = sorted(set(_short_test(t) for t in tags.get(rid, [])))
        shown = "; ".join("`%s`" % t for t in tests) if tests else "**none yet**"
        lines.append("| %s | %s | %s | %s |" % (rid, strength, _cell(statement), shown))
    return "\n".join(lines) + "\n"


def gen_deviations():
    src = _read("tests/test_pair_bench.py")
    body = re.search(r"^KNOWN_DEVIATIONS = (\{.*?^\})", src, re.S | re.M).group(1)
    known = eval(compile(body, "KNOWN_DEVIATIONS", "eval"), {"__builtins__": {}})   # a literal of strings: nothing to run
    if not known:
        return "None: every scenario passes in full.\n"
    lines = ["| Scenario | The check that fails | Why |", "|---|---|---|"]
    for scen in sorted(known):
        for check, why in known[scen].items():
            lines.append("| `%s` | %s | %s |" % (scen, _cell(check), _cell(why)))
    return "\n".join(lines) + "\n"


# ---- the seam --------------------------------------------------------------------------------------------------------------------

DECL = re.compile(r"^((?:const )?[a-z_0-9]+(?: \*)?\s*\*?)\s*(\w+)\(([^)]*)\);", re.M)


def declarations(rel):
    out = []
    for m in DECL.finditer(_read(rel)):
        ret, name, args = m.group(1).strip(), m.group(2), m.group(3).strip()
        out.append((name, "%s %s(%s)" % (ret, name, args)))
    return out


def hal_functions():
    return [("core", n, s) for n, s in declarations("lincp/include/hal_core.h")] + [("J3068", n, s) for n, s in declarations("lincp/include/hal_j3068.h")]


def gen_hal():
    rows = hal_functions()
    lines = ["%d functions: %d in `hal_core.h` (the machine), %d in `hal_j3068.h` (the board's J3068 hardware and the product). A port implements every one."
             % (len(rows), sum(1 for r in rows if r[0] == "core"), sum(1 for r in rows if r[0] == "J3068")), "",
             "| Half | Declaration |", "|---|---|"]
    for half, name, sig in rows:
        lines.append("| %s | [`%s`](#%s) |" % (half, sig, name))
    return "\n".join(lines) + "\n"


def gen_entry_points():
    rows = declarations("lincp/include/lincp.h")
    lines = ["%d functions in `lincp/include/lincp.h`:" % len(rows), ""]
    lines += ["* `%s`" % sig for _, sig in rows]
    return "\n".join(lines) + "\n"


# ---- the standard's timers ------------------------------------------------------------------------------------------------------

TIMER = re.compile(r"^#define\s+(T_\w+)\s+((?:[^/\n\\]|/(?!/)|\\\n)+?)\s*//\s*((?:R#:[\d.]+\s*)+)(.*)$", re.M)


def timers():
    """[(name, milliseconds, [clauses], description)] from lin-cp.h; a value is ticks of 1 ms (RTI_TICKS_PER_SECOND is 1000)."""
    src = _read("lincp/include/lin-cp.h")
    out = []
    for name, expr, clauses, desc in TIMER.findall(src):
        expr = expr.replace("\\\n", " ").replace("\n", " ").replace("RTI_TICKS_PER_SECOND", "1000")
        if not re.fullmatch(r"[\d\s*/+()]+", expr):
            raise SystemExit("lin-cp.h: %s is not a plain expression: %r" % (name, expr))
        ms = eval(expr, {"__builtins__": {}})
        out.append((name, ms, re.findall(r"R#:([\d.]+)", clauses), desc.strip()))
    return out


def gen_timers():
    lines = ["| Constant | Value | Clauses (J3068) | What it bounds |", "|---|---|---|---|"]
    for name, ms, clauses, desc in timers():
        value = ("%g s" % (ms / 1000.0)) if ms >= 1000 else ("%g ms" % ms)
        lines.append("| `%s` | %s | %s | %s |" % (name, value, ", ".join(clauses), _cell(desc)))
    return "\n".join(lines) + "\n"


# ---- the S12G96 port -------------------------------------------------------------------------------------------------------------

PIN = re.compile(r"^#define BOARD_(PTT|PTP|PTJ|PT0AD|ATD)_(\w+?)[ \t]+(\d+)U(?:[ \t]*/\*[ \t]*(.*?)[ \t]*\*/)?[ \t]*$", re.M)
PORT_NAME = {"PTT": "T", "PTP": "P", "PTJ": "J", "PT0AD": "AD (0AD half)", "ATD": "ADC input AN"}


def gen_pins():
    lines = ["| Port | Bit | Name in `board_ref.h` | Note |", "|---|---|---|---|"]
    for port, name, bit, note in PIN.findall(_read("ports/s12g96/include/board_ref.h")):
        lines.append("| %s | %s | `BOARD_%s_%s` | %s |" % (PORT_NAME[port], bit, port, name, _cell(note or "")))
    return "\n".join(lines) + "\n"


def gen_vectors():
    v = json.loads(_read("ports/s12g96/link/vectors.json"))
    lines = ["| Vector | Routine | Build |", "|---|---|---|"]
    for name, fn in v["common"].items():
        lines.append("| %s | `%s` | every |" % (name, fn))
    for name, fn in v.get("dual_channel", {}).items():
        lines.append("| %s | `%s` | two LIN interfaces (without `CH_A_ONLY`) |" % (name, fn))
    lines.append("| reset, COP reset, clock-monitor reset | `lincp_reset` | every |")
    lines.append("| every other vector of the part | `%s` | every |" % v["default"])
    return "\n".join(lines) + "\n"


def gen_budget():
    b = json.loads(_read("ports/s12g96/data/budget.json"))
    names = {"ram_free_min": "RAM left free, at least", "stack_min": "stack, at least", "unpaged_rom_max": "unpaged ROM, at most",
             "banked_code_max": "banked code, at most"}
    lines = ["| Limit | Bytes |", "|---|---|"]
    for k, label in names.items():
        lines.append("| %s | %d |" % (label, b[k]))
    return "\n".join(lines) + "\n"


# ---- the XET256 port ------------------------------------------------------------------------------------------------------------

XE_PIN = re.compile(r"^#define BOARD_(PORTK|PORTE|PORTA|PTP|PTH|PTJ|PT0AD0|ATD)_(\w+?)[ \t]+(\d+)U[ \t]*/\*[ \t]*(.*?)[ \t]*\*/[ \t]*$", re.M)
XE_PORT_NAME = {"PORTK": "K", "PORTE": "E", "PORTA": "A", "PTP": "P", "PTH": "H", "PTJ": "J", "PT0AD0": "AD0 (PT0AD0: PAD15..PAD08)", "ATD": "ATD0 input AN"}


def gen_xe_pins():
    lines = ["| Port | Bit | Name in `board_xet256.h` | Pin and use |", "|---|---|---|---|"]
    for port, name, bit, note in XE_PIN.findall(_read("ports/s12xet256/include/board_xet256.h")):
        lines.append("| %s | %s | `BOARD_%s_%s` | %s |" % (XE_PORT_NAME[port], bit, port, name, _cell(note)))
    return "\n".join(lines) + "\n"


def gen_xe_vectors():
    v = json.loads(_read("ports/s12xet256/link/vectors.json"))
    d = json.loads(_read("ports/s12xet256/data/s12xet256_device.json"))
    base = d["application"]["ivbr"] << 8
    lines = ["| Vector | Word in the table | Routine |", "|---|---|---|"]
    for name, fn in v["common"].items():
        lines.append("| %s | 0x%04X | `%s` |" % (name, base + d["vectors"][name]["offset"], fn))
    lines.append("| the table's reset slots (the loader starts the program through 0x%04X) | 0x%04X, 0x%04X, 0x%04X | `lincp_reset` |" % (base + 0xFE, base + 0xFA, base + 0xFC, base + 0xFE))
    lines.append("| every other vector of the part (0x%04X-0x%04X) | | `%s` |" % (base + 0x10, base + 0xF8, v["default"]))
    lines.append("| the hardware's reset, COP and clock-monitor vectors (0xFFFA-0xFFFE) | | the loader's: never written |")
    return "\n".join(lines) + "\n"


def gen_xe_budget():
    b = json.loads(_read("ports/s12xet256/data/budget.json"))
    names = {"ram_free_min": "RAM left free, at least", "stack_min": "stack, at least", "unpaged_rom_max": "unpaged ROM, at most",
             "banked_code_max": "banked code, at most"}
    lines = ["| Limit | Bytes |", "|---|---|"]
    for k, label in names.items():
        lines.append("| %s | %d |" % (label, b[k]))
    return "\n".join(lines) + "\n"


GENERATORS = {
    "scenarios": ("docs/TESTING.md", gen_scenarios),
    "requirements": ("docs/CONFORMANCE.md", gen_requirements),
    "deviations": ("docs/CONFORMANCE.md", gen_deviations),
    "hal": ("docs/HAL.md", gen_hal),
    "entry-points": ("docs/HAL.md", gen_entry_points),
    "timers": ("docs/TIMING.md", gen_timers),
    "pins": ("ports/s12g96/README.md", gen_pins),
    "vectors": ("ports/s12g96/README.md", gen_vectors),
    "budget": ("ports/s12g96/README.md", gen_budget),
    "xe-pins": ("ports/s12xet256/README.md", gen_xe_pins),
    "xe-vectors": ("ports/s12xet256/README.md", gen_xe_vectors),
    "xe-budget": ("ports/s12xet256/README.md", gen_xe_budget),
}


def render(text, path):
    """text with every generated section of path made fresh; raises if a section has no generator or one is missing."""
    want = {n for n, (p, _) in GENERATORS.items() if p == path}
    seen = set()

    def fresh(m):
        name = m.group(1)
        if name not in want:
            raise SystemExit("%s: section %s has no generator for this file" % (path, name))
        seen.add(name)
        return BEGIN % name + "\n" + GENERATORS[name][1]() + END % name
    out = SECTION.sub(fresh, text)
    if want - seen:
        raise SystemExit("%s: missing generated section(s) %s" % (path, ", ".join(sorted(want - seen))))
    return out


def main(argv):
    check = "--check" in argv
    stale = []
    for path in sorted({p for p, _ in GENERATORS.values()}):
        text = _read(path)
        new = render(text, path)
        if new != text:
            stale.append(path)
            if not check:
                with open(os.path.join(ROOT, path), "w", encoding="utf-8") as fh:
                    fh.write(new)
    if check and stale:
        print("not current: %s (python3 -I tools/gen_docs.py)" % ", ".join(stale))
        return 1
    if not check:
        print("rewrote %d file(s)%s" % (len(stale), (": " + ", ".join(stale)) if stale else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
