#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Device data of the MC9S12XET256 from the S12XE family reference manual (as text: `pdftotext -layout MC9S12XEP100RMV1.pdf`), the loader's
placement rules of ports/s12xet256/data/loader.json, and what is made from them:

    ports/s12xet256/data/s12xet256_device.json    memory map, part ids, reset and interrupt vectors, register blocks (parsed, with the manual's table ids)
    ports/s12xet256/include/s12xet256_device.h    the same as constants (memory limits, vector offsets under our own names)
    ports/s12xet256/link/s12xet256_segments.prm.inc   linker segments: the application's part of the flash and RAM, the marker word

    python3 -I tools/gen_s12xet256_device.py std/MC9S12XEP100RMV1.txt ports/s12xet256

Parsed from the manual: Table 1-1 (register blocks), Table 1-4 and its notes (flash and RAM of the XET256), Table 1-6 (part ids), Table 1-13 (reset
vectors), Table 1-14 (interrupt vectors: every offset from 0x10 to 0xF8), and the memory-mapping chapter's sentences on the fixed pages (3.3.2). The
one typed table is the map from a vector's offset to our identifier for the vectors the port names; each row of it is checked against the text the
manual gives for that offset, and every other offset gets a name made from the manual's own text. The linker segment syntax is the compiler
reference manual's (SEGMENTS).
"""
import json
import os
import re
import sys

PART = "9S12XET256"
# our identifier -> (vector offset from the vector base, text the manual's row must contain)
VECTORS = {
    "SPURIOUS": (0x10, "Spurious interrupt"), "SYS": (0x12, "System Call"), "MPU": (0x14, "MPU Access Error"), "XGATE_ERROR": (0x16, "XGATE software error"),
    "UNIMPLEMENTED": (0xF8, "Unimplemented instruction trap"), "SWI": (0xF6, "SWI"), "XIRQ": (0xF4, "XIRQ"), "IRQ": (0xF2, "IRQ"),
    "RTI": (0xF0, "Real time interrupt"),
    **{"ECT_CH%d" % n: (0xEE - 2 * n, "Enhanced capture timer channel %d" % n) for n in range(8)},
    "SCI0": (0xD6, "SCI0"), "SCI1": (0xD4, "SCI1"), "ATD0": (0xD2, "ATD0"), "PORT_J": (0xCE, "Port J"), "PORT_H": (0xCC, "Port H"),
    "PORT_P": (0x8E, "Port P Interrupt"), "SCI2": (0x8A, "SCI2"), "SCI3": (0x88, "SCI3"), "SCI4": (0x86, "SCI4"), "SCI5": (0x84, "SCI5"),
    "PIT_CH0": (0x7A, "Periodic interrupt timer channel 0"), "PIT_CH1": (0x78, "Periodic interrupt timer channel 1"),
}
# reset vectors (Table 1-13): fixed addresses, never moved by IVBR (6.3.2.1)
GUARD_BYTES = 8   # the port's start guard (ports/s12xet256/README.md, "The start guard"): a count that survives a reset, so it lies outside the application's RAM
RESETS = {"RESET": (0xFFFE, "Power-On Reset"), "CLOCK_MONITOR": (0xFFFC, "Clock monitor reset"), "COP": (0xFFFA, "COP watchdog reset")}
# the memory-mapping chapter's sentences the local map below rests on (3.3.2.x): checked to be in the text
MAP_SENTENCES = [
    "The fixed 16K page from 0x4000–0x7FFF (when ROMHM = 0) is the page number 0xFD.",
    "The fixed 16K page from 0xC000-0xFFFF is the page number 0xFF.",
    "The fixed 4K page from 0x2000–0x2FFF of RAM is equivalent to page 254 (page number 0xFE).",
    "The fixed 4K page from 0x3000–0x3FFF of RAM is equivalent to page 255 (page number 0xFF).",
    "changing the IVBR has no effect on the location of the three reset",
]


def fail(msg):
    sys.stderr.write("gen_s12xet256_device: %s\n" % msg)
    sys.exit(1)


def find(lines, text, start=0):
    i = next((i for i in range(start, len(lines)) if text in lines[i]), None)
    if i is None:
        fail("%r not found in the manual text" % text)
    return i


def parse_vectors(lines):
    """Every row of Table 1-14: offset -> the interrupt source's text; reserved ranges ('$18 to $3A') expand to every offset in them."""
    start = find(lines, "Table 1-14. Interrupt Vector Locations (Sheet 1 of 4)")
    end = find(lines, "1.6.3", start)
    rows, ranges = {}, []
    pending_range = None
    for l in lines[start:end]:
        m = re.match(r"^\s*Vector base\s*\+?\s*\$([0-9A-F]{2})\s*(.*)$", l)
        if m:
            off = int(m.group(1), 16)
            if pending_range is not None:
                ranges.append((pending_range, off))
                pending_range = None
                continue
            rest = m.group(2).strip()
            rest = re.sub(r"^(\$[0-9A-F]{2}|—)\s+", "", rest)   # the XGATE channel id column
            rows[off] = re.split(r"\s{2,}", rest)[0] if rest else ""
        elif re.match(r"^\s*to\s*$", l) and rows:
            pending_range = list(rows)[-1]          # "Vector base + $18 ... Reserved / to / Vector base + $3A": a range of reserved offsets
    return rows, ranges


def parse_reset_vectors(lines):
    start = find(lines, "Table 1-13. Reset Sources and Vector Locations")
    rows = {}
    for l in lines[start:start + 20]:
        m = re.match(r"^\s*\$([0-9A-F]{4})\s+(.*?)\s{2,}", l)
        if m:
            rows.setdefault(int(m.group(1), 16), []).append(m.group(2).strip())
    return rows


def parse_register_blocks(lines):
    blocks = []
    for heading in ("Table 1-1. Device Register Memory Map", "Table 1-1. Device Register Memory Map (continued)"):
        start = find(lines, heading)
        for l in lines[start:start + 45]:
            m = re.match(r"^\s*0x([0-9A-F]{4})(?:\s*[–-]\s*0x([0-9A-F]{4}))?\s+(\S.*?)\s{2,}(\d+)\s*$", l)
            if m:
                lo = int(m.group(1), 16)
                hi = int(m.group(2), 16) if m.group(2) else lo
                blocks.append({"first": lo, "last": hi, "module": m.group(3).strip(), "bytes": int(m.group(4))})
    seen = {}
    for b in blocks:
        seen[b["first"]] = b
    return [seen[k] for k in sorted(seen)]


def parse_memory(lines):
    """Table 1-4's row of the XET256 (its label is on the line above the numbers) and the note on its split flash."""
    start = find(lines, "Table 1-4. Derivative Dependent Memory Parameters")
    i = find(lines, PART, start)
    row = next((lines[j] for j in range(i, i + 4) if "0x78_0000" in lines[j]), None)
    if row is None:
        fail("Table 1-4: no numbers for %s" % PART)
    vals = re.findall(r"0x[0-9A-F]{2}_[0-9A-F]{4}|\b\d+\b", re.sub(r"\(\d\)", " ", row))
    hexes = [v for v in vals if v.startswith("0x")]
    nums = [int(v) for v in vals if not v.startswith("0x")]
    if len(hexes) < 3 or len(nums) < 2:
        fail("Table 1-4 row of %s not understood: %r" % (PART, row))
    note = re.search(r"The 256K memory map is split into a 128K block from (0x[0-9A-F_]+) to (0x[0-9A-F_]+) and a 128K block from\s+(0x[0-9A-F_]+) to (0x[0-9A-F_]+)",
                     "\n".join(lines[start:start + 40]).replace("\n", " "))
    if not note:
        fail("Table 1-4, note 7 (the split of the 256K flash) not found")
    h = lambda v: int(v.replace("_", ""), 16)  # noqa: E731
    return {"flash_low_global": h(hexes[0]), "ppages": nums[0], "ram_low_global": h(hexes[1]), "rpages": nums[1],
            "flash_blocks_global": [[h(note.group(1)), h(note.group(2))], [h(note.group(3)), h(note.group(4))]]}


def parse_part_ids(lines):
    start = find(lines, "Table 1-6. Assigned Part ID Numbers")
    ids = {}
    for l in lines[start:start + 40]:
        m = re.search(r"MC9S12XET256.*?\s(\w{5})\s+(0xC0[0-9A-F]{2})\s", l)
        if m:
            ids.setdefault(m.group(2), []).append(m.group(1))
    return ids


def vector_name(text, off):
    t = re.sub(r"[^A-Za-z0-9]+", "_", text).strip("_").upper()
    return ("V%02X_" % off) + (t[:28] if t else "RESERVED")


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    lines = open(argv[1], encoding="utf-8").read().split("\n")
    out = argv[2]
    loader = json.load(open(os.path.join(out, "data", "loader.json"), encoding="utf-8"))
    text = "\n".join(lines)
    for s in MAP_SENTENCES:
        if " ".join(s.split()) not in " ".join(text.split()):
            fail("the manual does not say: %r" % s)
    mem = parse_memory(lines)
    vec, ranges = parse_vectors(lines)
    rst = parse_reset_vectors(lines)
    blocks = parse_register_blocks(lines)
    ids = parse_part_ids(lines)

    # ---- memory: the 256K flash is pages 0xE0-0xE7 and 0xF8-0xFF (global = 0x400000 + 0x4000 * page), RAM 0x0F_C000-0x0F_FFFF ----
    if mem["flash_low_global"] != 0x780000 or mem["ppages"] != 16 or mem["ram_low_global"] != 0x0FC000 or mem["rpages"] != 4:
        fail("Table 1-4 says something else for %s: %r" % (PART, mem))
    page = lambda g: (g - 0x400000) >> 14  # noqa: E731
    pages = sorted({page(g) for lo, hi in mem["flash_blocks_global"] for g in range(lo, hi + 1, 0x4000)})
    if len(pages) != mem["ppages"]:
        fail("the flash blocks give %d pages, Table 1-4 says %d" % (len(pages), mem["ppages"]))

    # ---- vectors ----
    for lo, hi in ranges:
        for off in range(lo, hi + 1, 2):
            vec.setdefault(off, "Reserved")
    missing = [off for off in range(0x10, 0xFA, 2) if off not in vec]
    if missing:
        fail("Table 1-14 has no row for offsets %s" % ", ".join("0x%02X" % o for o in missing))
    vectors = {}
    typed = {off: ident for ident, (off, _e) in VECTORS.items()}
    for ident, (off, expect) in VECTORS.items():
        got = vec.get(off)
        if got is None or expect.lower() not in got.lower():
            fail("vector offset 0x%02X: the manual says %r, expected a row containing %r" % (off, got, expect))
    for off in range(0x10, 0xFA, 2):
        ident = typed.get(off) or vector_name(vec[off], off)
        vectors[ident] = {"offset": off, "manual_text": vec[off]}
    for ident, (addr, expect) in RESETS.items():
        got = rst.get(addr, [])
        if not any(expect.lower() in g.lower() for g in got):
            fail("reset vector 0x%04X: the manual says %r, expected %r" % (addr, got, expect))
        vectors[ident] = {"address": addr, "fixed": True, "manual_text": got[0]}

    # ---- the application's part (loader.json), within the part's flash ----
    h = lambda v: int(v, 16)  # noqa: E731
    use_lo, use_hi = (h(v) for v in loader["app_use_global"])
    windows = [(h(a), h(b)) for a, b in loader["app_windows_global"]]
    if not any(lo <= use_lo and use_hi <= hi for lo, hi in windows):
        fail("the application range lies outside the loader's windows")
    if not any(lo <= use_lo and use_hi <= hi for lo, hi in mem["flash_blocks_global"]):
        fail("the application range lies outside the part's flash")
    ivbr = h(loader["ivbr"])
    vt_lo, vt_hi = (h(v) for v in loader["vector_table_local"])
    if vt_lo != (ivbr << 8) + 0x10 or vt_hi != (ivbr << 8) + 0xFF:
        fail("the vector table range does not follow from IVBR")
    marker = h(loader["marker_local"])
    hs_lo, hs_hi = (h(v) for v in loader["handshake_ram_local"])
    gd_lo, gd_hi = hs_lo - GUARD_BYTES, hs_lo - 1   # the port's own start guard, just below the handshake: kept out of the application's RAM, never cleared
    use_pages = sorted({page(g) for g in range(use_lo & ~0x3FFF, use_hi + 1, 0x4000)})
    banked = [p for p in use_pages if p not in (0xFD, 0xFF)]   # 0xFD and 0xFF are the fixed pages; 0xFE is the window's reset page, banked here
    if 0xFD not in use_pages or 0xFF not in use_pages:
        fail("the application range must include the fixed pages 0xFD and 0xFF")
    top_ff = 0xC000 + (use_hi - 0x7FC000)          # local address of the last application byte in page 0xFF
    if top_ff != marker + 1:
        fail("the marker word is not the application's last word")

    device = {
        "part": "MC9S12XET256", "source": "MC9S12XE-Family Reference Manual Rev. 1.25 (Tables 1-1, 1-4, 1-6, 1-13, 1-14; 3.3.2; 6.3.2.1)",
        "part_ids": ids,
        "memory": {"flash_blocks_global": [["0x%06X" % lo, "0x%06X" % hi] for lo, hi in mem["flash_blocks_global"]],
                   "ppages": ["0x%02X" % p for p in pages], "ram_global": ["0x%06X" % mem["ram_low_global"], "0x0FFFFF"],
                   "rpages": mem["rpages"], "local": {"ram_fixed": ["0x2000", "0x3FFF"], "flash_fixed_fd": ["0x4000", "0x7FFF"],
                                                      "page_window": ["0x8000", "0xBFFF"], "flash_fixed_ff": ["0xC000", "0xFFFF"]}},
        "application": {"banked_pages": ["0x%02X" % p for p in banked], "ivbr": ivbr, "marker_local": marker,
                        "unpaged": [["0x4000", "0x%04X" % ((ivbr << 8) - 1)], ["0xC000", "0x%04X" % (marker - 1)]],
                        "ram": [["0x2000", "0x%04X" % (gd_lo - 1)], ["0x%04X" % (hs_hi + 1), "0x3FFF"]],
                        "start_guard": ["0x%04X" % gd_lo, "0x%04X" % gd_hi]},
        "vectors": vectors, "register_blocks": blocks,
    }
    for sub in ("data", "include", "link"):
        os.makedirs(os.path.join(out, sub), exist_ok=True)
    with open(os.path.join(out, "data", "s12xet256_device.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump(device, fh, indent=1, sort_keys=True)
        fh.write("\n")

    hdr = ["/* SPDX-License-Identifier: BSD-3-Clause */",
           "/* Generated by tools/gen_s12xet256_device.py from the S12XE reference manual (Tables 1-4, 1-13, 1-14) and data/loader.json. Do not edit. */",
           "#ifndef S12XET256_DEVICE_H", "#define S12XET256_DEVICE_H", "",
           "/* local (CPU) memory map: fixed RAM pages 0xFE and 0xFF, fixed flash pages 0xFD and 0xFF, the PPAGE window */",
           "#define S12XET256_RAM_START        0x2000U", "#define S12XET256_RAM_END          0x3FFFU",
           "#define S12XET256_HANDSHAKE_START  0x%04XU   /* the loader's: never part of the application's RAM, never cleared */" % hs_lo,
           "#define S12XET256_HANDSHAKE_END    0x%04XU" % hs_hi,
           "#define S12XET256_GUARD_START      0x%04XU   /* the port's start guard: outside the application's RAM, never cleared */" % gd_lo,
           "#define S12XET256_GUARD_END        0x%04XU" % gd_hi,
           "#define S12XET256_PAGE_WINDOW      0x8000U", "#define S12XET256_PAGE_WINDOW_END  0xBFFFU", "",
           "/* the application's vectors (IVBR) and the loader's marker */",
           "#define S12XET256_IVBR             0x%02XU" % ivbr,
           "#define S12XET256_APP_ENTRY        0x%04XU   /* the loader starts the application through this word */" % h(loader["reset_entry_local"]),
           "#define S12XET256_MARKER_ADDR      0x%04XU" % marker, "#define S12XET256_MARKER_VALUE     %sU" % loader["marker_value"], "",
           "/* interrupt vector offsets from the vector base (Table 1-14); the address is (IVBR << 8) + offset */"]
    for ident, v in sorted(vectors.items(), key=lambda kv: -kv[1].get("offset", 0x100)):
        if ident in VECTORS:
            hdr.append("#define S12XET256_VEC_%-16s 0x%02XU" % (ident, v["offset"]))
    hdr += ["", "/* reset vectors: fixed, the loader's (Table 1-13; IVBR does not move them, 6.3.2.1) */"]
    for ident in RESETS:
        hdr.append("#define S12XET256_RESET_VEC_%-13s 0x%04XU" % (ident, vectors[ident]["address"]))
    hdr += ["", "#endif /* S12XET256_DEVICE_H */", ""]
    with open(os.path.join(out, "include", "s12xet256_device.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(hdr))

    seg = ["/* SPDX-License-Identifier: BSD-3-Clause */",
           "/* Generated by tools/gen_s12xet256_device.py from the S12XE reference manual and data/loader.json: do not edit. tools/gen_s12xet256_prm.py",
           "   composes the linker parameter file from it (placement, stack, vectors). */",
           "SEGMENTS",
           "  /* near RAM (pages 0xFE, 0xFF) without the port's start guard 0x%04X-0x%04X and the loader's handshake bytes 0x%04X-0x%04X */" % (gd_lo, gd_hi, hs_lo, hs_hi),
           "  RAM       = READ_WRITE 0x2000 TO 0x%04X;" % (gd_lo - 1),
           "  RAM_HI    = READ_WRITE 0x%04X TO 0x3FFF;" % (hs_hi + 1),
           "  /* unpaged flash: page 0xFD below the vector table (0x%04X-0x%04X), page 0xFF below the loader's marker word */" % (vt_lo, vt_hi),
           "  ROM_4000  = READ_ONLY  0x4000 TO 0x%04X;" % ((ivbr << 8) - 1),
           "  ROM_C000  = READ_ONLY  0xC000 TO 0x%04X;" % (marker - 1),
           "  APP_MARKER_SEG = READ_ONLY 0x%04X TO 0x%04X;" % (marker, marker + 1),
           "  /* banked flash of the application range, reached through the window 0x8000-0xBFFF by PPAGE (page number in the top byte) */"]
    for p in banked:
        seg.append("  PAGE_%02X   = READ_ONLY  0x%02X8000 TO 0x%02XBFFF;" % (p, p, p))
    seg += ["END", ""]
    with open(os.path.join(out, "link", "s12xet256_segments.prm.inc"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(seg))
    print("wrote %s/{data,include,link}: flash pages %s (application: banked %s, unpaged 0x4000-0x%04X and 0xC000-0x%04X), RAM 0x2000-0x3FFF less 0x%04X-0x%04X (guard, handshake), "
          "%d vectors, %d register blocks, part ids %s" % (out, ",".join("%02X" % p for p in pages), ",".join("%02X" % p for p in banked), (ivbr << 8) - 1, marker - 1,
                                                          gd_lo, hs_hi, len(vectors), len(blocks), ",".join(sorted(ids))))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
