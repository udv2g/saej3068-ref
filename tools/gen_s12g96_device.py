#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Device data of the S12G96 from the family reference manual (as text: `pdftotext -layout MC9S12GRMV1.pdf`), and what is made from it:

    ports/s12g96/data/s12g96_device.json   memory map, reset/interrupt vector table, register blocks (parsed, with the manual's table ids)
    ports/s12g96/include/s12g96_device.h   the same as constants (memory limits, vector addresses under our own names)
    ports/s12g96/link/s12g96.prm           linker parameter file: SEGMENTS, PLACEMENT, STACKSIZE, VECTOR entries

    python3 -I tools/gen_s12g96_device.py MC9S12GRMV1.txt ports/s12g96

Everything numeric is parsed from the manual's tables; the one typed table is the map from a vector's offset to our identifier, and each
row of it is checked against the text the manual gives for that offset (so a mis-typed offset fails the run). Written from the public
reference manual only (Table 1-3 device register map, Table 1-4 memory parameters, Figure 1-2 global memory map, Tables 1-34 and 1-35
vectors) and the linker file syntax of the compiler's reference manual (SEGMENTS, PLACEMENT, STACKSIZE, VECTOR).
"""
import json
import os
import re
import sys

PART_COLUMN = 4  # S12G96: the fifth value of the eight-column rows of Table 1-4 (GN16, GN32, G48/GN48, G64, G96, G128, G192, G240)
VECTOR_BASE = 0xFF00  # default interrupt vector base (IVBR reset value 0xFF; the manual's "Vector base")

# our identifier -> (vector offset from the vector base, text the manual's row must contain)
VECTORS = {
    "UNIMPLEMENTED": (0xF8, "Unimplemented instruction"), "SWI": (0xF6, "SWI"), "XIRQ": (0xF4, "XIRQ"), "IRQ": (0xF2, "IRQ"),
    "RTI": (0xF0, "RTI time-out"),
    "TIM_CH0": (0xEE, "channel 0"), "TIM_CH1": (0xEC, "channel 1"), "TIM_CH2": (0xEA, "channel 2"), "TIM_CH3": (0xE8, "channel 3"),
    "TIM_CH4": (0xE6, "channel 4"), "TIM_CH5": (0xE4, "channel 5"), "TIM_CH6": (0xE2, "channel 6"), "TIM_CH7": (0xE0, "channel 7"),
    "TIM_OVERFLOW": (0xDE, "timer overflow"), "TIM_PA_OVERFLOW": (0xDC, "Pulse accumulator A overflow"),
    "TIM_PA_EDGE": (0xDA, "Pulse accumulator input edge"),
    "SPI0": (0xD8, "SPI0"), "SCI0": (0xD6, "SCI0"), "SCI1": (0xD4, "SCI1"), "ADC": (0xD2, "ADC"), "PORT_J": (0xCE, "Port J"),
    "ACMP": (0xCC, "ACMP"), "OSC_STATUS": (0xC8, "Oscillator status"), "PLL_LOCK": (0xC6, "PLL lock"), "SCI2": (0xC2, "SCI2"),
    "SPI1": (0xBE, "SPI1"), "SPI2": (0xBC, "SPI2"), "FLASH_ERROR": (0xBA, "FLASH error"), "FLASH_COMMAND": (0xB8, "FLASH command"),
    "CAN_WAKEUP": (0xB6, "CAN wake-up"), "CAN_ERROR": (0xB4, "CAN errors"), "CAN_RX": (0xB2, "CAN receive"), "CAN_TX": (0xB0, "CAN transmit"),
    "PORT_P": (0x8E, "Port P"), "LVI": (0x8A, "Low-voltage"), "API": (0x88, "Autonomous periodical"), "ADC_COMPARE": (0x84, "ADC compare"),
    "PORT_AD": (0x82, "Port AD"), "SPURIOUS": (0x80, "Spurious"),
}
# reset vectors (Table 1-34): fixed addresses
RESETS = {"RESET": (0xFFFE, "Power-On Reset"), "CLOCK_MONITOR": (0xFFFC, "Clock monitor reset"), "COP": (0xFFFA, "COP watchdog reset")}


def fail(msg):
    sys.stderr.write("gen_s12g96_device: %s\n" % msg)
    sys.exit(1)


def parse_vectors(lines):
    start = next(i for i, l in enumerate(lines) if "Table 1-35. Interrupt Vector Locations (Sheet 1 of 2)" in l)
    rows = {}
    for l in lines[start:start + 120]:
        m = re.match(r"^\s*Vector base\s*\+\s*\$([0-9A-F]{2})\s*(.*)$", l)
        if m:
            rows[int(m.group(1), 16)] = re.split(r"\s{2,}", m.group(2).strip())[0] if m.group(2).strip() else ""
    return rows


def parse_reset_vectors(lines):
    start = next(i for i, l in enumerate(lines) if "Table 1-34. Reset Sources and Vector Locations" in l)
    rows = {}
    for l in lines[start:start + 20]:
        m = re.match(r"^\s*\$([0-9A-F]{4})\s+(.*?)\s{2,}", l)
        if m:
            rows.setdefault(int(m.group(1), 16), []).append(m.group(2).strip())
    return rows


def parse_register_blocks(lines):
    start = next(i for i, l in enumerate(lines) if "Table 1-3. Device Register Memory Map" in l)
    blocks = []
    for l in lines[start:start + 80]:
        m = re.match(r"^\s*0x([0-9A-F]{4})(?:\s*[–-]\s*0x([0-9A-F]{4}))?\s+(\S.*?)\s{2,}(\d+)\s*$", l)
        if m:
            lo = int(m.group(1), 16)
            hi = int(m.group(2), 16) if m.group(2) else lo
            name = re.sub(r"\s*\d\s*$", "", m.group(3)).strip()  # a trailing footnote mark
            blocks.append({"first": lo, "last": hi, "module": name, "bytes": int(m.group(4))})
    return blocks


def parse_memory(lines):
    start = next(i for i, l in enumerate(lines) if "Table 1-4. MC9S12G-Family Memory Parameters" in l)
    text = lines[start:start + 80]
    out = {}

    def row(label, conv):
        for l in text:
            m = re.match(r"^\s*%s\b(.*)$" % re.escape(label), l)
            if m:
                vals = re.findall(r"0x[0-9A-Fa-f]+|\d+(?:KB)?", m.group(1))
                if len(vals) >= 8:
                    return conv(vals[PART_COLUMN])
        fail("row %r of Table 1-4 not found with eight values" % label)

    def kb(v):
        return int(v[:-2]) * 1024 if v.endswith("KB") else int(v, 0)

    out["pflash_bytes"] = row("P-Flash size", kb)
    out["pflash_low_global"] = row("PF_LOW", lambda v: int(v, 0))
    out["eeprom_bytes"] = row("EEPROM", lambda v: int(v, 0))
    out["eeprom_high_local"] = row("EEPROM_HI", lambda v: int(v, 0))
    out["ram_bytes"] = row("RAM", lambda v: int(v, 0))
    out["ram_low_local"] = row("RAM_LOW", lambda v: int(v, 0))
    return out


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    lines = open(argv[1], encoding="utf-8").read().split("\n")
    out = argv[2]
    mem = parse_memory(lines)
    vec = parse_vectors(lines)
    rst = parse_reset_vectors(lines)
    blocks = parse_register_blocks(lines)

    # ---- checks of the parsed memory against each other and against the global map (Figure 1-2) ----
    if mem["ram_low_local"] + mem["ram_bytes"] != 0x4000:
        fail("RAM does not end at 0x3FFF: %r" % mem)
    if mem["pflash_low_global"] + mem["pflash_bytes"] != 0x40000:
        fail("P-Flash does not end at the top of the 256 KB global space: %r" % mem)
    if mem["eeprom_high_local"] != 0x400 + mem["eeprom_bytes"] - 1:
        fail("EEPROM limits disagree: %r" % mem)
    first_page = mem["pflash_low_global"] >> 14
    pages = list(range(first_page, 0x10))  # global 0x3_x000 pages continue to 0xF
    # local windows (Figure 1-2): 0x4000 = page 0xD, 0xC000 = page 0xF, the paging window 0x8000-0xBFFF reaches every page; 0xC and 0xE only through it
    unpaged = {0x0D: (0x4000, 0x7FFF), 0x0F: (0xC000, 0xFFFF)}
    banked_only = [p for p in pages if p not in unpaged]

    # ---- vectors: parsed rows against the typed identifiers ----
    vectors = {}
    for ident, (off, expect) in VECTORS.items():
        got = vec.get(off)
        if got is None or expect.lower() not in got.lower():
            fail("vector offset 0x%02X: the manual says %r, expected a row containing %r" % (off, got, expect))
        vectors[ident] = {"offset": off, "address": VECTOR_BASE + off, "manual_text": got}
    for ident, (addr, expect) in RESETS.items():
        got = rst.get(addr, [])
        if not any(expect.lower() in g.lower() for g in got):
            fail("reset vector 0x%04X: the manual says %r, expected %r" % (addr, got, expect))
        vectors[ident] = {"offset": addr - VECTOR_BASE, "address": addr, "manual_text": got[0]}

    device = {
        "part": "S12G96", "source": "MC9S12G Family Reference Manual (Table 1-3, 1-4, 1-34, 1-35, Figure 1-2)",
        "memory": {**mem, "ppages": ["0x%02X" % p for p in pages], "unpaged": {"0x%02X" % k: ["0x%04X" % v[0], "0x%04X" % v[1]] for k, v in unpaged.items()},
                   "banked_only_pages": ["0x%02X" % p for p in banked_only]},
        "vector_base": VECTOR_BASE, "vectors": vectors, "register_blocks": blocks,
    }
    os.makedirs(os.path.join(out, "data"), exist_ok=True)
    os.makedirs(os.path.join(out, "include"), exist_ok=True)
    os.makedirs(os.path.join(out, "link"), exist_ok=True)
    with open(os.path.join(out, "data", "s12g96_device.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump(device, fh, indent=1, sort_keys=True)
        fh.write("\n")

    # ---- header ----
    h = ["/* SPDX-License-Identifier: BSD-3-Clause */",
         "/* Generated by tools/gen_s12g96_device.py from the S12G reference manual (Table 1-3, 1-4, 1-34, 1-35, Figure 1-2). Do not edit. */",
         "#ifndef S12G96_DEVICE_H", "#define S12G96_DEVICE_H", "",
         "/* local (CPU) memory map */",
         "#define S12G96_RAM_START      0x%04XU" % mem["ram_low_local"], "#define S12G96_RAM_END        0x3FFFU",
         "#define S12G96_RAM_BYTES      %dU" % mem["ram_bytes"],
         "#define S12G96_EEPROM_START   0x0400U", "#define S12G96_EEPROM_END     0x%04XU" % mem["eeprom_high_local"],
         "#define S12G96_PFLASH_BYTES   %dUL" % mem["pflash_bytes"],
         "#define S12G96_PPAGE_FIRST    0x%02XU" % pages[0], "#define S12G96_PPAGE_LAST     0x0FU",
         "#define S12G96_PAGE_WINDOW    0x8000U", "#define S12G96_PAGE_WINDOW_END 0xBFFFU", "",
         "/* interrupt and reset vector addresses (interrupt vector base 0xFF00 at reset) */"]
    for ident, v in sorted(vectors.items(), key=lambda kv: -kv[1]["address"]):
        h.append("#define S12G96_VECTOR_%-16s 0x%04XU" % (ident, v["address"]))
    h += ["", "#endif /* S12G96_DEVICE_H */", ""]
    with open(os.path.join(out, "include", "s12g96_device.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(h))

    # ---- linker parameter file ----
    seg = ["/* SPDX-License-Identifier: BSD-3-Clause */",
           "/* Generated by tools/gen_s12g96_device.py from the S12G reference manual: do not edit. tools/gen_s12g96_prm.py composes the",
           "   linker parameter file from it (placement, stack, vectors). */",
           "SEGMENTS",
           "  RAM       = READ_WRITE 0x%04X TO 0x3FFF;" % mem["ram_low_local"],
           "  /* unpaged flash: page 0xD at 0x4000, page 0xF at 0xC000 (the flash configuration field 0xFF00-0xFF0F and the vectors from 0xFF80 are kept clear) */",
           "  ROM_4000  = READ_ONLY  0x4000 TO 0x7FFF;",
           "  ROM_C000  = READ_ONLY  0xC000 TO 0xFEFF;",
           "  /* banked flash, reached through the window 0x8000-0xBFFF by PPAGE (page number in the top byte) */"]
    for p in banked_only:
        seg.append("  PAGE_%02X   = READ_ONLY  0x%02X8000 TO 0x%02XBFFF;" % (p, p, p))
    seg += ["END", ""]
    open(os.path.join(out, "link", "s12g96_segments.prm.inc"), "w", encoding="utf-8", newline="\n").write("\n".join(seg))
    print("wrote %s/{data,include,link}: RAM 0x%04X-0x3FFF (%d B), EEPROM %d B, P-Flash %d KB pages %s, %d vectors, %d register blocks" % (
        out, mem["ram_low_local"], mem["ram_bytes"], mem["eeprom_bytes"], mem["pflash_bytes"] // 1024,
        ",".join("%02X" % p for p in pages), len(vectors), len(blocks)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
