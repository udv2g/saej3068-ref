#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The XET256 board's loader image: S-records in the one form its resident serial loader accepts (ports/s12xet256/data/loader.json).

    python3 -I tools/s12x_loader_image.py make IN.s19 OUT.s19 [--s0 TEXT] [--no-end] [--windows]
    python3 -I tools/s12x_loader_image.py check IMAGE.s19 [--windows]

make   reads the linker's S-records in any of the address forms a banked S12X build writes (S2 at global addresses 0x400000-0x7FFFFF; S2 at PPAGE:offset,
       0xPP8000-0xPPBFFF; S1 or S2 at local addresses 0x4000-0x7FFF, 0x8000-0xBFFF and 0xC000-0xFFFF, pages 0xFD, 0xFE and 0xFF), turns every byte into its
       global address (global = 0x400000 + 0x4000 x page + the offset in the page, S12XE manual chapter 3), and writes S2 records of exactly 32 data bytes at
       32-byte aligned global addresses. A block the program fills only in part is padded with 0xFF, the erased state, which the loader writes as it is.
       An S8 end record follows unless --no-end; an S0 header only with --s0.
check  reads an image and holds it to the loader's rules: S2 data records only, 32 bytes, aligned; every byte inside the application range (with --windows:
       anywhere in the loader's two windows) and none in the loader's own area; the marker word 0xABCD at 0xE7DE; the entry word at 0x7FFE set; every
       word of the vector table 0x7F10-0x7FFF set. Exit status 1 with every violation listed.

The loader skips any other record silently and still reports success, so a wrong form would load nothing and look fine: that is why both commands check.
Its success message proves little in any case (overlapping records and failed verifies are reported as success too): read the flash back another way.
The rest of its rules, as its maintainers describe them: hexadecimal in upper case only (this tool writes nothing else); S0 ignored; S7, S8 or S9 ends the file.
A record at global 0x7FFFE0 is never written: the loader would put its last 8 bytes into its own data at 0x7FEFF8 (check refuses it by name).
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
LOADER = os.path.join(os.path.dirname(HERE), "ports", "s12xet256", "data", "loader.json")


def rules():
    with open(LOADER, encoding="utf-8") as fh:
        j = json.load(fh)
    h = lambda v: int(v, 16)  # noqa: E731
    return {"loader": tuple(h(v) for v in j["loader_area_global"]), "windows": [tuple(h(v) for v in w) for w in j["app_windows_global"]],
            "use": tuple(h(v) for v in j["app_use_global"]), "marker": global_of_local(h(j["marker_local"])), "marker_value": h(j["marker_value"]),
            "entry": global_of_local(h(j["reset_entry_local"])), "table": tuple(global_of_local(h(v)) for v in j["vector_table_local"]),
            "record": j["record_bytes"]}


def global_of_local(addr, ppage=0xFE):
    """A local (CPU) address of the flash: 0x4000-0x7FFF is page 0xFD, 0xC000-0xFFFF page 0xFF, the window 0x8000-0xBFFF the page in PPAGE (0xFE out of reset)."""
    if 0x4000 <= addr <= 0x7FFF:
        return 0x400000 + 0x4000 * 0xFD + (addr - 0x4000)
    if 0x8000 <= addr <= 0xBFFF:
        return 0x400000 + 0x4000 * ppage + (addr - 0x8000)
    if 0xC000 <= addr <= 0xFFFF:
        return 0x400000 + 0x4000 * 0xFF + (addr - 0xC000)
    raise ValueError("local address 0x%04X is not flash" % addr)


def to_global(kind, addr):
    if kind == "S1":
        return global_of_local(addr)
    if 0x400000 <= addr <= 0x7FFFFF:
        return addr                                   # already global (the flash is the top quarter of the global map)
    page, low = addr >> 16, addr & 0xFFFF             # PPAGE:offset: page 0xE0 and up is above the global map, so the two forms cannot be confused
    if page and 0x8000 <= low <= 0xBFFF:
        return 0x400000 + 0x4000 * page + (low - 0x8000)   # PPAGE:offset, the banked form
    if page == 0:
        return global_of_local(low)
    raise ValueError("S2 address 0x%06X is in no form this tool knows" % addr)


def parse(text):
    """(kind, address, data bytes) for every record; the checksum of each is verified."""
    recs = []
    for n, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line:
            continue
        if not line.startswith("S") or len(line) < 4:
            raise ValueError("line %d is not an S-record" % n)
        kind = line[:2]
        raw = bytes.fromhex(line[2:])
        if raw[0] != len(raw) - 1:
            raise ValueError("line %d: the count is wrong" % n)
        if (sum(raw[:-1]) + raw[-1]) & 0xFF != 0xFF:
            raise ValueError("line %d: the checksum is wrong" % n)
        alen = {"S0": 2, "S1": 2, "S2": 3, "S3": 4, "S5": 2, "S6": 3, "S7": 4, "S8": 3, "S9": 2}.get(kind)
        if alen is None:
            raise ValueError("line %d: record type %s" % (n, kind))
        recs.append((kind, int.from_bytes(raw[1:1 + alen], "big"), raw[1 + alen:-1]))
    return recs


def record(kind, addr, data=b""):
    alen = {"S0": 2, "S2": 3, "S8": 3}[kind]
    body = bytes([alen + len(data) + 1]) + addr.to_bytes(alen, "big") + data
    return kind + (body + bytes([0xFF - (sum(body) & 0xFF)])).hex().upper()


def memory_of(recs):
    mem = {}
    for kind, addr, data in recs:
        if kind not in ("S1", "S2", "S3"):
            continue
        if kind == "S3":
            raise ValueError("an S3 record: the loader takes S2 only")
        for i, b in enumerate(data):
            g = to_global(kind, addr + i)
            if g in mem and mem[g] != b:
                raise ValueError("global address 0x%06X is given twice with different values" % g)
            mem[g] = b
    return mem


def make(text, s0=None, end=True):
    r = rules()
    mem = memory_of(parse(text))
    size = r["record"]
    out = [record("S0", 0, s0.encode("ascii"))] if s0 else []
    for block in sorted({g - (g % size) for g in mem}):
        data = bytes(mem.get(block + i, 0xFF) for i in range(size))
        out.append(record("S2", block, data))
    if end:
        out.append(record("S8", 0))
    return "\n".join(out) + "\n", mem


def check(text, windows=False):
    r = rules()
    problems = []
    recs = parse(text)
    mem = {}
    for kind, addr, data in recs:
        if kind in ("S0", "S8"):
            continue
        if kind != "S2":
            problems.append("a %s record at 0x%X: the loader skips it silently" % (kind, addr))
            continue
        if len(data) != r["record"] or addr % r["record"]:
            problems.append("S2 record at 0x%06X with %d bytes: the loader wants %d bytes at a %d-byte aligned address" % (addr, len(data), r["record"], r["record"]))
        if not 0x400000 <= addr <= 0x7FFFFF:
            problems.append("S2 record at 0x%06X: not a global address" % addr)
        for i, b in enumerate(data):
            mem[addr + i] = b
    allowed = r["windows"] if windows else [r["use"]]
    outside = sorted(g for g in mem if not any(lo <= g <= hi for lo, hi in allowed))
    if outside:
        problems.append("%d bytes outside the %s, the first at 0x%06X" % (len(outside), "loader's windows" if windows else "application range", outside[0]))
    if any(0x7FFFE0 <= g <= 0x7FFFFF for g in mem):
        problems.append("bytes at global 0x7FFFE0-0x7FFFFF: the loader would write them into its own data at 0x7FEFF8 (it does not move them to the vector table)")
    if any(c in "abcdef" for line in text.splitlines() for c in line[2:]):
        problems.append("lower-case hexadecimal: the loader decodes only upper case")
    lo, hi = r["loader"]
    own = [g for g in mem if lo <= g <= hi]
    if own:
        problems.append("%d bytes in the loader's own area 0x%06X-0x%06X" % (len(own), lo, hi))
    word = lambda g: (mem[g] << 8) | mem[g + 1] if g in mem and g + 1 in mem else None  # noqa: E731
    if word(r["marker"]) != r["marker_value"]:
        problems.append("the marker word at 0x%06X is %s, not 0x%04X" % (r["marker"], None if word(r["marker"]) is None else "0x%04X" % word(r["marker"]), r["marker_value"]))
    if word(r["entry"]) in (None, 0xFFFF):
        problems.append("the entry word at 0x%06X is not set" % r["entry"])
    t_lo, t_hi = r["table"]
    unset = [g for g in range(t_lo, t_hi + 1, 2) if word(g) in (None, 0xFFFF)]
    if unset:
        problems.append("%d words of the vector table are not set, the first at 0x%06X" % (len(unset), unset[0]))
    return problems, mem


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    m = sub.add_parser("make")
    m.add_argument("input")
    m.add_argument("output")
    m.add_argument("--s0", default=None, help="an S0 header with this text (none by default)")
    m.add_argument("--no-end", action="store_true", help="no S8 end record")
    m.add_argument("--windows", action="store_true", help="check against the loader's two windows instead of the application range")
    c = sub.add_parser("check")
    c.add_argument("image")
    c.add_argument("--windows", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "make":
        with open(a.input, encoding="ascii") as fh:
            text, mem = make(fh.read(), a.s0, not a.no_end)
        problems, _ = check(text, a.windows)
        if problems:
            for p in problems:
                print("VIOLATION: " + p)
            print("make: refused, %d violation(s); nothing written" % len(problems))
            return 1
        with open(a.output, "w", encoding="ascii", newline="\n") as fh:
            fh.write(text)
        print("make: %d bytes in %d records of %d bytes" % (len(mem), text.count("\nS2") + text.startswith("S2"), rules()["record"]))
        return 0
    with open(a.image, encoding="ascii") as fh:
        problems, mem = check(fh.read(), a.windows)
    for p in problems:
        print("VIOLATION: " + p)
    print("check: %s (%d bytes)" % ("FAILED, %d violation(s)" % len(problems) if problems else "passed", len(mem)))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
