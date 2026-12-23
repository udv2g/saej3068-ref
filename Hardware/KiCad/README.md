<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

KiCad port of the hardware design
===

This folder holds a KiCad 10 version of the Pulsonix design in `Hardware/Pulsonix/` (`J3068 LIN EVSE and EV.sch` / `.pcb`).  Open `J3068 LIN EVSE and EV.kicad_pro`.  The symbol and footprint libraries (`J3068.kicad_sym`, `J3068.pretty`) are project libraries and are found through the `sym-lib-table` and `fp-lib-table` in this folder.

The Pulsonix files remain the original design.  The port was made from two Pulsonix exports, the schematic as EDIF 2.0.0 (Pulsonix's "OrCAD EDIF" export) and the PCB as IPC-2581 rev B, and from the four variant BOMs in `Hardware/`.  The schematic PDF in `Hardware/` was used only for the size of the notes and headings, which the EDIF export does not keep.

What was carried over
---
**PCB.**  Footprints, placement (top and bottom), pads and pad sizes, drills, tracks, vias, the four plated mounting holes, board outline, solder mask and paste openings, silkscreen and the documentation layer are taken from the IPC-2581 export.  Layers: `F.Cu` = top, `In1.Cu` = layer 2 (+5V plane), `In2.Cu` = GND plane, `B.Cu` = bottom.  Netclass clearance is 0.1524 mm (6 mil), the smallest spacing used in the design.  The mask opening is pad + 0.127 mm on every pad, and vias are tented, as in Pulsonix's Gerber plots.

**Schematic.**  One sheet, the Pulsonix drawing: the Pulsonix symbols (body graphics, pins, pin names and numbers), every part at its original position and orientation, the wires, the net names where Pulsonix prints them, the GND and +5V ports, and the notes.  The sheet is a custom 860 × 570 mm, because the Pulsonix drawing (828 × 508 mm) is wider than A1's drawing area.

**Variants.**  The four design variants are KiCad variants: `SE`, `SEB`, `EV` and `EVB`, with values, manufacturer part numbers and fitted/DNP status from the corresponding `(... Config).csv`.  The default variant has every part fitted that is fitted in at least one variant.  R12, R14, R56, R75, RS5A and RS5B are fitted in none and are marked DNP.  Export a variant's BOM with, for example, `kicad-cli sch export bom --variant EV ...`.

How it was checked
---
- Every one of the 115 nets of the PCB export is a net of the KiCad schematic with exactly the same pins, and no other pins are joined (netlist exported with `kicad-cli` and compared pin by pin).  The schematic's connections come from its own drawing, so this checks the drawing against the board.
- Every footprint pad lands on the exported pad (position within 0.01 mm, same size, same net); the drill file has the same 162 holes, by size, as the export.
- PCB DRC: 0 unrouted connections and 0 schematic parity issues.
- Gerbers: no Pulsonix Gerbers of this board were at hand, so the KiCad Gerbers were compared with Pulsonix's own geometry from the IPC-2581 export.  The method was first validated on another Pulsonix board of the project (the LIN REV1 daughterboard, ALLPCB order G145674): its IPC-2581 export reproduces the Gerbers Pulsonix sent to fab with zero copper difference, and converting it to KiCad with the same converter gives Gerbers that match those fab Gerbers (identical drills, copper and paste; identical connectivity).
- For this board: drills identical (162 holes); top and bottom copper, silkscreen and paste match to within line-end rounding (under 0.15 mm² per layer, except the paste item below); mask differs only by KiCad rounding the corners of the 0.127 mm mask expansion.  A netlist extracted from the KiCad Gerbers (all four copper layers and the plated holes) has all 115 nets with no shorts and no opens.
- The fitted-part count of each variant matches the Pulsonix BOM (SE 83, SEB 103, EV 83, EVB 101).

Differences and things to know
---
- **Do not re-annotate.**  Several references end in a letter (`DS1A`, `RS1*A`, `SS2B`, ...).  KiCad reports these as annotation errors, but they are the references on the board's silkscreen.
- **Copper pours are refilled by KiCad** (GND plane on `In2.Cu`, +5V on `In1.Cu`, a small GND area on top) from the exported pour outlines, with Pulsonix's settings: 0.254 mm clearance, 0.2032 mm thermal gap, 0.254 mm spokes.  The fill shapes differ in detail from the Pulsonix fill; the connections do not.  KiCad joins vias to a pour solid, where Pulsonix put thermal reliefs on them.
- **No paste on through-hole pads.**  Several Pulsonix footprints (both connectors, the BDM header, C29, the jumper and the GND lugs) carry paste openings on their through-hole pins on both sides.  That is a library error and was not carried over, so the paste layers have 42 fewer openings than Pulsonix would plot.
- **Silkscreen text is graphics.**  Reference designators and other board text are drawn exactly as Pulsonix printed them, as lines on the silkscreen layers.  Each footprint's own Reference field is on the Fab layer.  Footprints carry only the silk lines that are printed at every placement of that footprint.
- **Courtyards** are the Pulsonix placement outlines.  DRC reports 6 courtyard overlaps; they are in the original placement.
- **Expected DRC warnings:** silkscreen overlap and silk over copper (as in the original artwork) and one via on `Pilot_A` that connects to a single layer.  Solder-mask bridges are set to warning: the 0.127 mm openings of fine-pitch pads merge, as in the original.
- **The sheet is not on KiCad's 50 mil grid,** because positions are copied from the Pulsonix sheet.  The ERC off-grid check is set to ignore for this project.  ERC reports 14 wire ends that connect to nothing (bare wire ends in the original drawing), all warnings.
- **Net names.**  Where Pulsonix prints a net name on a wire, the KiCad sheet has a label.  Where it prints the name of GND or +5V away from a port, the sheet has a power port drawn as that name only (`PWR_NAME`).  Pulsonix joins a few wire groups by net name alone, without printing it.  Three labels were added there so KiCad joins them too: `VMU_Wakeup` at IC2 pin 2 and two `+5V`.
- **DNP marks.**  KiCad crosses out parts fitted in no variant (R12, R14, R56, R75, RS5A, RS5B); the Pulsonix sheet shows them plain.
- **Package and Symbol fields.**  Where Pulsonix prints a part's package or symbol name, it is a `Package` or `Symbol` field, also on the footprint.
- **Board thickness and stackup** are not in the export; the board uses KiCad's default 4-layer stackup.
- No 3D models.
