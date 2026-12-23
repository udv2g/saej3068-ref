# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Wire-fact oracle, part 2: where the signals sit in the frames of the base standard, and the values of the status signals.

Typed by hand from the standard, like oracle/j3068_frames.py (same rule: this table is the oracle; no LDF, no generated file and no header of
this project is its source, those are what it is compared with).

Sources (clause numbers only, standards text paraphrased):
  J3068 SEP2024  clause 8.4.1, Table 12 (frames 0..12: the byte and bit of every signal)
  J3068 SEP2024  clauses 8.3.15..8.3.18 (EV status signals), 8.3.30..8.3.32 (SE status signals): values and start values
  J3068 SEP2024  clauses 9.5.1.3, 9.6.1.3, 9.7.1.3 and Table 13: the frames each schedule carries
  J3068/1 DEC2023 clause 5.2, Table 1 (frames 15 and 16); J3068/2 JAN2024 clause 6.2, Table 2 (frames 15, 16 again and 21..25)
  J3068/2 JAN2024 clauses 6.1.1 to 6.1.3, 6.1.6 to 6.1.10, 6.1.13 to 6.1.17 (the values of the signals of frames 21, 22 and 25), Table 2 (their reserved bits)
  J3068/1 DEC2023 clauses 6.2.3 and 6.2.6, Tables 5 and 8 (the data pages 97 to 110 of the EV and 97 to 99 of the SE: the byte and bits of every field)
The content of the paged identification and certification frames (15, 16, 23, 24) is not typed: only where their bytes lie.

Facts used:
  * A multi-byte signal lies in consecutive bytes, least significant byte first (LIN 2.2A 2.3.1.4; Table 12 "Bytes 1-2").
  * The status signals have two bits: 0 Incomplete / Deny_V, 1 Complete / Permit_V, 2 Error, 3 Not Available. The start value of each of the
    node's own status signals is 0 (Incomplete for Ver and Init, Deny_V for Op); Not Available is the OTHER node's start value (it is what a node
    reads before the first frame of its peer arrives).
  * Bits 0 and 7 of byte 1 of SeVersionList (0) and SeStatus (2) are reserved and are 1. In EvVersionList (1) and EvStatus (3) bit 0 is
    EvResponseError and bit 7 is EvAwake.
"""

# frame id -> [(signal, byte, bit within the byte, width in bits)]; a signal wider than 8 bits starts at (byte, 0) and goes on in the next bytes
LAYOUT = {}


def _status(prefix):
    return [(prefix + "StatusVer", 1, 1, 2), (prefix + "StatusInit", 1, 3, 2), (prefix + "StatusOp", 1, 5, 2)]


def _bytes(prefix_names, first_byte):
    return [(n, first_byte + i, 0, 8) for i, n in enumerate(prefix_names)]


LAYOUT[0] = ([("SeSelectedVersion", 0, 0, 8), ("reserved_0_0", 1, 0, 1)] + _status("Se") + [("reserved_1_7", 1, 7, 1), ("SeVersionPageNumber", 2, 0, 8)]
             + _bytes(["SeSupportedVersion%d" % i for i in range(1, 6)], 3))
LAYOUT[1] = ([("EvSelectedVersion", 0, 0, 8), ("EvResponseError", 1, 0, 1)] + _status("Ev") + [("EvAwake", 1, 7, 1), ("EvVersionPageNumber", 2, 0, 8)]
             + _bytes(["EvSupportedVersion%d" % i for i in range(1, 6)], 3))
LAYOUT[2] = ([("SeSelectedVersion", 0, 0, 8), ("reserved_0_0", 1, 0, 1)] + _status("Se") + [("reserved_1_7", 1, 7, 1)]
             + _bytes(["SeAvailableCurrentL1", "SeAvailableCurrentL2", "SeAvailableCurrentL3", "SeAvailableCurrentN"], 2))
LAYOUT[3] = ([("EvSelectedVersion", 0, 0, 8), ("EvResponseError", 1, 0, 1)] + _status("Ev") + [("EvAwake", 1, 7, 1)]
             + _bytes(["EvRequestedCurrentL1", "EvRequestedCurrentL2", "EvRequestedCurrentL3", "EvRequestedCurrentN"], 2))
LAYOUT[4] = [("EvSelectedVersion", 0, 0, 8)] + _bytes(["EvPresentCurrentL1", "EvPresentCurrentL2", "EvPresentCurrentL3", "EvPresentCurrentN"], 1)
LAYOUT[5] = [("SeSelectedVersion", 0, 0, 8), ("SeNomVoltageL1N", 1, 0, 16), ("SeNomVoltageLL", 3, 0, 16), ("SeFrequency", 5, 0, 8)]
LAYOUT[6] = [("SeSelectedVersion", 0, 0, 8)] + _bytes(["SeMaxCurrentL1", "SeMaxCurrentL2", "SeMaxCurrentL3", "SeMaxCurrentN", "SeConnectionType"], 1)
LAYOUT[7] = [("EvSelectedVersion", 0, 0, 8), ("EvMaxVoltageL1N", 1, 0, 16), ("EvMaxVoltageLL", 3, 0, 16), ("EvFrequencies", 5, 0, 8)]
LAYOUT[8] = [("EvSelectedVersion", 0, 0, 8), ("EvMinVoltageL1N", 1, 0, 16), ("EvMinVoltageLL", 3, 0, 16), ("EvConnectionType", 5, 0, 8)]
LAYOUT[9] = [("EvSelectedVersion", 0, 0, 8)] + _bytes(["EvMaxCurrentL1", "EvMaxCurrentL2", "EvMaxCurrentL3", "EvMaxCurrentN",
                                                      "EvMinCurrentL1", "EvMinCurrentL2", "EvMinCurrentL3"], 1)
LAYOUT[11] = [("SeSelectedVersion", 0, 0, 8), ("SeInfoPageNumber", 1, 0, 8)] + _bytes(["SeInfoEntry%d" % i for i in range(1, 7)], 2)
LAYOUT[12] = [("EvSelectedVersion", 0, 0, 8), ("EvInfoPageNumber", 1, 0, 8)] + _bytes(["EvInfoEntry%d" % i for i in range(1, 7)], 2)

# J3068/1 Table 1 and J3068/2 Table 2: the paged ID frames, the certification frames and the /2 control frames
LAYOUT[15] = [("EvIDPage", 0, 0, 8)] + _bytes(["EvIDByte%s" % c for c in "ABCDEFG"], 1)
LAYOUT[16] = [("SeIDPage", 0, 0, 8)] + _bytes(["SeIDByte%s" % c for c in "ABCDEFG"], 1)
LAYOUT[21] = [("EvGridCodeStatusMod", 0, 0, 1), ("EvGridCodeStatus", 0, 1, 15), ("EvInverterState", 2, 0, 4), ("reserved_2_4", 2, 4, 4),
              ("EvPwrCtrlModeAck", 3, 0, 8), ("EvPwrCtrlUnitsAvail", 4, 0, 16), ("EvPwrCtrlModesAvail", 6, 0, 16)]
# frame 22: J3068/2 Table 2 prints "Bits 2-15: SeGridCodeRequest" (14 bits), but the signal is 15 bits wide (6.1.9, the table of its values: 7FFF16 is its largest) and frame 21's
# EvGridCodeStatus, its counterpart, is bits 1-15: the frame table's "2" is a misprint and the signal sits at bits 1-15. (Recorded as a finding about the standard.)
LAYOUT[22] = [("reserved_0_0", 0, 0, 1), ("SeGridCodeRequest", 0, 1, 15), ("SeInverterRequest", 2, 0, 4), ("reserved_2_4", 2, 4, 4), ("SePwrCtrlMode", 3, 0, 8),
              ("SePwrCtrlUnits", 4, 0, 4), ("SePwrCtrlAuth", 4, 4, 4), ("reserved_5_0", 5, 0, 8), ("reserved_6_0", 6, 0, 8), ("SeTimeStamp", 7, 0, 8)]
LAYOUT[23] = [("EvJ3072Page", 0, 0, 8)] + _bytes(["EvJ3072Byte%s" % c for c in "ABCDEFG"], 1)
LAYOUT[24] = [("SeJ3072Page", 0, 0, 8)] + _bytes(["SeJ3072Byte%s" % c for c in "ABCDEFG"], 1)
LAYOUT[25] = [("SeTargets1ElementA", 0, 0, 16), ("SeTargets1ElementB", 2, 0, 16), ("SeTargets1ElementC", 4, 0, 16), ("SeTargets1ElementD", 6, 0, 16)]

# the two-bit values of the status signals
INCOMPLETE = DENY_V = 0
COMPLETE = PERMIT_V = 1
ERROR = 2
NOT_AVAILABLE = 3

# the frames each schedule carries (Table 13, 9.5.1.3, 9.6.1.3, 9.7.1.3)
SCHEDULE_FRAMES = {
    "Ver": {0, 1, 11, 12},
    "Init": {2, 3, 5, 6, 7, 8, 9, 11, 12},
    "Op": {2, 3, 4, 11, 12},
}

# who publishes which frame of the family (the table of oracle/j3068_frames.py), for the C bench: 'S' SE, 'E' EV, 'C' cable assembly
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import j3068_frames as _F  # noqa: E402

# J3068/1 Tables 5 and 8: the fields of the data pages. role -> page -> [(field, data byte A=0 .. G=6, bit within the byte, width in bits)]; a field wider than 8 bits starts at (byte, 0) and goes on in the
# next bytes, least significant byte first (the same rule as for the frames above). Table 5 lists the three status fields of page 109 in byte F bits 0-7, where EvNumHVESSCellBalancing (bytes E-F, 16 bits) already
# lies: the table's "F" is a misprint for "G" (the only free byte of the page; the field order and widths are those of the table). Recorded as a finding about the standard.
def _f(name, first, last, bit=0, width=None):
    """A field of whole bytes (first..last given as letters) or of `width` bits at `bit` of one byte."""
    b0, b1 = "ABCDEFG".index(first), "ABCDEFG".index(last)
    return (name, b0, bit, width if width is not None else 8 * (b1 - b0 + 1))


DATA_PAGES = {
    "Ev": {
        97: [_f("EvOdometer", "A", "D"), _f("EvStatusInletLatch", "E", "E", 0, 2), _f("EvStatusInletOverride", "E", "E", 2, 2), _f("EvStatusInletLock", "E", "E", 4, 3)],
        98: [_f("EvNumberJ2012Dtcs", "A", "A"), _f("EvJ2012Dtc", "B", "F"), _f("EvJ2012DtcStatus", "G", "G", 0, 1), _f("EvJ2012DtcCount", "G", "G", 1, 7)],
        99: [_f("EvHVESSDschCapacity", "A", "C"), _f("EvHVESSChargeCapacity", "D", "F")],
        100: [_f("EvEnergyForDeparture", "A", "C"), _f("EvTimeToDeparture", "D", "E")],
        101: [_f("EvHVESSRange", "A", "B"), _f("EvFuelRange", "C", "D"), _f("EVTimeToEnergyForDept", "E", "F")],
        102: [_f("EvDurMin", "A", "B"), _f("EvChaDurMax", "C", "D"), _f("EvDschDurMax", "E", "F")],
        103: [_f("EvTimeReqNum", "A", "A"), _f("EVTimeToRange", "B", "C"), _f("EVTimeToEnergy", "D", "E")],
        104: [_f("EvHVESSVoltage", "A", "B"), _f("EvHVESSCurrent", "C", "D"), _f("EvHVESSHealth", "E", "E"), _f("EvHVESSUserSOC", "F", "F")],
        105: [_f("EvACActivePower", "A", "B"), _f("EvACReactivePower", "C", "D"), _f("EvACFrequency", "E", "E")],
        106: [_f("EvL1NVolts", "A", "B"), _f("EvL2NVolts", "C", "D"), _f("EvL3NVolts", "E", "F")],
        107: [_f("EvAmbientTemp", "A", "B"), _f("EvCabinTemp", "C", "D")],
        108: [_f("EvHVESSCellTemp", "A", "B"), _f("EvMaxHVESSTemp", "C", "D"), _f("EvMinHVESSTemp", "E", "F"), _f("EvHVESSElecTemp", "G", "G")],
        109: [_f("EvMaxHVESSCellVolt", "A", "B"), _f("EvMinHVESSCellVolt", "C", "D"), _f("EvNumHVESSCellBalancing", "E", "F"), _f("EvStatusCellVoltDiff", "G", "G", 0, 4),
              _f("EvStatusCellBal", "G", "G", 4, 2), _f("EvActiveCellBal", "G", "G", 6, 2)],
        110: [_f("EvChargerTemp", "A", "B"), _f("EvMaxChargerTemp", "C", "D"), _f("EvInletTemp", "E", "E"), _f("EvHVESSTemp", "F", "F")],
    },
    "Se": {
        97: [_f("SeAmbientTemp", "A", "B"), _f("SeConnectorTemp", "C", "C"), _f("SeOutletTemp", "D", "D"), _f("SeStatusOutletOverride", "E", "E", 0, 2), _f("SeStatusOutletLock", "E", "E", 2, 3)],
        98: [_f("SeRmtMgmtStatus", "A", "A"), _f("SeEvTripStatus", "B", "B"), _f("SeSeTripStatus", "C", "C"), _f("SeExptTripPerct", "D", "D")],
        99: [_f("SeTimeReqNum", "A", "A"), _f("SeHVESSRangeCalc", "B", "C"), _f("SeHVESSEnergyCalc", "D", "F")],
    },
}


# J3068/2 clause 6.1: the values the signals of frames 21, 22 and 25 may take (a signal not listed has no value table typed). All numbers are the values of the tables of 6.1.x; "Reserved" values are not
# listed, so they are not allowed. A signal in VALUE_MASKS may also be any bitwise "or" of the single-bit values (the allowed bits are the mask).
_MODE_CODES = [(0x00, 0x00), (0x17, 0x17), (0x39, 0x39), (0x72, 0x72), (0x8D, 0x8D), (0x9A, 0x9A), (0xA3, 0xA3), (0xB4, 0xB4), (0xFF, 0xFF)]
VALUE_RANGES = {
    "EvGridCodeStatus": [(0x0000, 0x0004), (0x7000, 0x7FFA), (0x7FFE, 0x7FFF)],          # 6.1.1
    "EvGridCodeStatusMod": [(0, 1)],                                                      # 6.1.2
    "EvInverterState": [(0, 5), (0xE, 0xF)],                                              # 6.1.3
    "EvPwrCtrlModeAck": _MODE_CODES,                                                      # 6.1.7
    "EvPwrCtrlUnitsAvail": [(0xFFFF, 0xFFFF)],                                            # 6.1.8 (and the "or" of the bits, below)
    "SeGridCodeRequest": [(0x0001, 0x0004), (0x7000, 0x7FFA), (0x7FFE, 0x7FFF)],          # 6.1.9
    "SeInverterRequest": [(0, 4), (0xF, 0xF)],                                            # 6.1.10
    "SePwrCtrlAuth": [(0x0, 0x0), (0x5, 0x5), (0xA, 0xA), (0xF, 0xF)],                    # 6.1.13
    "SePwrCtrlMode": _MODE_CODES,                                                         # 6.1.14
    "SePwrCtrlUnits": [(0, 2), (8, 0xB), (0xF, 0xF)],                                     # 6.1.15
    "SeTimeStamp": [(0, 240), (0xFF, 0xFF)],                                              # 6.1.17
}
for _e in "ABCD":
    VALUE_RANGES["SeTargets1Element" + _e] = [(0x0000, 0xFAFF), (0xFFFF, 0xFFFF)]         # 6.1.16
VALUE_MASKS = {
    "EvPwrCtrlModesAvail": 0x0800 | 0x0400 | 0x0200 | 0x0100 | 0x0080 | 0x0008 | 0x0002,  # 6.1.6 (0 is "no SE control of power")
    "EvPwrCtrlUnitsAvail": 0x0001 | 0x0002 | 0x0004 | 0x0100 | 0x0200 | 0x0400 | 0x0800,  # 6.1.8
}
# J3068 Table 16 (11.1): the SeInfoEntryX value "SE needs to restart the control sequence after an MCU reset"; with an asterisk: it may be sent during schedule Ver after it
# occurred within the connection session
SE_INFO_MCU_RESET_RESTART = 0x15

# the values the standard calls the publisher's own start value (the other "start value" labels are the value the RECEIVER assumes before the first frame)
START_VALUES = {"EvGridCodeStatus": 0x7FFF, "EvGridCodeStatusMod": 1, "EvPwrCtrlModeAck": 0xFF, "SePwrCtrlUnits": 0xF, "SePwrCtrlAuth": 0xF}


# J3068/2 Tables 7 and 10: the fields of the J3072 certification pages (page 0, the control page, and the CRC page 251 are not listed: the paged-exchange audit covers them). role -> page -> [(field, byte A=0, bit, width)];
# a string field is (name, byte, 0, 8 * characters) with its first character in J3072_STRINGS. Table 7 prints the characters of EvInverterSMN on page 11 as "21-28" (eight characters in seven bytes) and
# on page 12 as "29-32": the "21" is a misprint for "22", so that the pages carry characters 1-7, 8-14, 15-21, 22-28 and 29-32. Recorded as a finding about the standard.
J3072_PAGES = {
    "Ev": {
        1: [_f("EvPwrCtrlModesSpt", "A", "B"), _f("EvSupGridCode1", "C", "D"), _f("EvSupGridCode2", "E", "F")],
        2: [_f("EvSupGridCode3", "A", "B"), _f("EvSupGridCode4", "C", "D"), _f("EvSupGridCode5", "E", "F")],
        3: [_f("EvSupGridCode6", "A", "B"), _f("EvSupGridCode7", "C", "D"), _f("EvSupGridCode8", "E", "F")],
        4: [_f("EvSupGridCode9", "A", "B"), _f("EvSupGridCode10", "C", "D"), _f("EvSupGridCode11", "E", "F"), _f("EvRemGridCode", "G", "G")],
        5: [_f("EvVRefL1N", "A", "B"), _f("EvVRefLL", "C", "D")],
        6: [_f("EvWMaxRtg", "A", "B"), _f("EvVAMaxRtg", "C", "D"), _f("EvIvarMaxRtg", "E", "F")],
        7: [_f("EvAvarMaxRtg", "A", "B"), _f("EvChaWMaxRtg", "C", "D"), _f("EvChaVAMaxRtg", "E", "F")],
        8: [_f("EvInverterSMN", "A", "G")], 9: [_f("EvInverterSMN", "A", "G")], 10: [_f("EvInverterSMN", "A", "G")], 11: [_f("EvInverterSMN", "A", "G")], 12: [_f("EvInverterSMN", "A", "D")],
        13: [_f("EvCertificationDate", "A", "G")], 14: [_f("EvUpdateTime", "A", "G")],
    },
    "Se": {
        1: [_f("SePwrCtrlModesSpt", "A", "B"), _f("SeWMaxEVSE", "C", "D"), _f("SeChaWMaxEVSE", "E", "F")],
        2: [_f("SeIvarMaxEVSE", "A", "B"), _f("SeAvarMaxEVSE", "C", "D")],
        3: [_f("SeUpdateTimeEVSE", "A", "G")],
    },
}
for _set, _pages in (("A", (4, 5, 6, 7, 8, 9)), ("B", (10, 11, 12, 13, 14, 15))):
    _p0 = _pages[0]
    J3072_PAGES["Se"][_pages[0]] = [_f("SeFreqOver1Freq" + _set, "A", "A"), _f("SeFreqOver1Time" + _set, "B", "C"), _f("SeFreqOver2Freq" + _set, "D", "D"), _f("SeFreqOver2Time" + _set, "E", "F")]
    J3072_PAGES["Se"][_pages[1]] = [_f("SeFreqUnder1Freq" + _set, "A", "A"), _f("SeFreqUnder1Time" + _set, "B", "C"), _f("SeFreqUnder2Freq" + _set, "D", "D"), _f("SeFreqUnder2Time" + _set, "E", "F")]
    J3072_PAGES["Se"][_pages[2]] = [_f("SeLV3hLV2lNL" + _set, "A", "B"), _f("SeLV3Time" + _set, "C", "D"), _f("SeLV2hLV1lNL" + _set, "E", "F")]
    J3072_PAGES["Se"][_pages[3]] = [_f("SeLV2Time" + _set, "A", "B"), _f("SeLV1hNL" + _set, "C", "D"), _f("SeLV1Time" + _set, "E", "F")]
    J3072_PAGES["Se"][_pages[4]] = [_f("SeHV1lLN" + _set, "A", "B"), _f("SeHV1Time" + _set, "C", "D")]
    J3072_PAGES["Se"][_pages[5]] = [_f("SeHV1hHV2lLN" + _set, "A", "B"), _f("SeHV2Time" + _set, "C", "D")]
# the first character (0-based) of a string field that a page carries, by page. The times (EvCertificationDate, EvUpdateTime, SeUpdateTimeEVSE) are no strings: J3068/2 7.3.2, 7.3.16 and 7.3.49
# make each a 56-bit number of seconds. J3068/2 states no byte order for them; byte A is taken as the least significant, as J3068/1 has it for the ID pages and LIN 2.2A for signals.
J3072_STRINGS = {"Ev": {8: ("EvInverterSMN", 0), 9: ("EvInverterSMN", 7), 10: ("EvInverterSMN", 14), 11: ("EvInverterSMN", 21), 12: ("EvInverterSMN", 28)},
                 "Se": {}}


FRAME_PUBLISHERS = {fid: row[1] for fid, row in _F.FRAMES.items()}
PUBLISHER = {fid: FRAME_PUBLISHERS[fid] for fid in LAYOUT}


def signal(frame_id, name):
    for n, byte, bit, width in LAYOUT[frame_id]:
        if n == name:
            return byte, bit, width
    raise KeyError((frame_id, name))


def extract(frame_id, name, data):
    """The value of a signal in the 8 data bytes of a frame."""
    byte, bit, width = signal(frame_id, name)
    raw = 0
    for i in range((bit + width + 7) // 8):
        raw |= data[byte + i] << (8 * i)
    return (raw >> bit) & ((1 << width) - 1)


def c_header():
    """The same facts as a C header for the pair bench (tools/build_pair.py writes it next to the program)."""
    out = ["/* generated from oracle/j3068_layouts.py by tools/build_pair.py: do not edit */",
           "#ifndef PAIR_ORACLE_H", "#define PAIR_ORACLE_H", "",
           "typedef struct { unsigned frame; const char *name; unsigned byte, bit, width; } oracle_signal_t;",
           "static const oracle_signal_t ORACLE_SIGNALS[] = {"]
    for fid in sorted(LAYOUT):
        for n, byte, bit, width in LAYOUT[fid]:
            out.append('    { %d, "%s", %d, %d, %d },' % (fid, n, byte, bit, width))
    out.append("};")
    out.append("#define ORACLE_SIGNAL_COUNT (sizeof ORACLE_SIGNALS / sizeof ORACLE_SIGNALS[0])")
    out.append("")
    out.append("/* the fields of the data pages (J3068/1 Tables 5 and 8): publisher 'E' (EvID, frame 15) or 'S' (SeID, frame 16), page, name, data byte A=0, bit, width */")
    out.append("typedef struct { char role; unsigned page; const char *name; unsigned byte, bit, width; } oracle_datafield_t;")
    out.append("static const oracle_datafield_t ORACLE_DATA_FIELDS[] = {")
    for role in ("Ev", "Se"):
        for page in sorted(DATA_PAGES[role]):
            for n, byte, bit, width in DATA_PAGES[role][page]:
                out.append('    { \'%s\', %d, "%s", %d, %d, %d },' % (role[0], page, n, byte, bit, width))
    out.append("};")
    out.append("#define ORACLE_DATA_FIELD_COUNT (sizeof ORACLE_DATA_FIELDS / sizeof ORACLE_DATA_FIELDS[0])")
    out.append("")
    out.append("/* J3068/2 clause 6.1: the values a signal may take, the bits of those that may be or-ed, and the publisher's own start values */")
    out.append("typedef struct { const char *name; unsigned long lo, hi; } oracle_range_t;")
    out.append("static const oracle_range_t ORACLE_VALUE_RANGES[] = {")
    for n in sorted(VALUE_RANGES):
        for lo, hi in VALUE_RANGES[n]:
            out.append('    { "%s", 0x%X, 0x%X },' % (n, lo, hi))
    out.append("};")
    out.append("#define ORACLE_VALUE_RANGE_COUNT (sizeof ORACLE_VALUE_RANGES / sizeof ORACLE_VALUE_RANGES[0])")
    out.append("typedef struct { const char *name; unsigned long v; } oracle_value_t;   /* a mask of allowed bits, or a start value */")
    out.append("static const oracle_value_t ORACLE_VALUE_MASKS[] = {")
    for n in sorted(VALUE_MASKS):
        out.append('    { "%s", 0x%X },' % (n, VALUE_MASKS[n]))
    out.append("};")
    out.append("#define ORACLE_VALUE_MASK_COUNT (sizeof ORACLE_VALUE_MASKS / sizeof ORACLE_VALUE_MASKS[0])")
    out.append("static const oracle_value_t ORACLE_START_VALUES[] = {")
    for n in sorted(START_VALUES):
        out.append('    { "%s", 0x%X },' % (n, START_VALUES[n]))
    out.append("};")
    out.append("#define ORACLE_START_VALUE_COUNT (sizeof ORACLE_START_VALUES / sizeof ORACLE_START_VALUES[0])")
    out.append("#define ORACLE_SE_INFO_MCU_RESET_RESTART 0x%02X   /* J3068 Table 16 */" % SE_INFO_MCU_RESET_RESTART)
    out.append("")
    out.append("/* J3068/2 Tables 7 and 10: the fields of the J3072 certification pages; str_first is the first character of a string field the page carries, -1 for a number */")
    out.append("typedef struct { char role; unsigned page; const char *name; unsigned byte, bit, width; int str_first; } oracle_certfield_t;")
    out.append("static const oracle_certfield_t ORACLE_CERT_FIELDS[] = {")
    for role in ("Ev", "Se"):
        for page in sorted(J3072_PAGES[role]):
            for n, byte, bit, width in J3072_PAGES[role][page]:
                sf = J3072_STRINGS[role].get(page)
                out.append('    { \'%s\', %d, "%s", %d, %d, %d, %d },' % (role[0], page, n, byte, bit, width, sf[1] if sf and sf[0] == n else -1))
    out.append("};")
    out.append("#define ORACLE_CERT_FIELD_COUNT (sizeof ORACLE_CERT_FIELDS / sizeof ORACLE_CERT_FIELDS[0])")
    out.append("")
    for sched, ids in sorted(SCHEDULE_FRAMES.items()):
        out.append("static const unsigned ORACLE_SCHEDULE_%s[] = { %s };" % (sched.upper(), ", ".join(str(i) for i in sorted(ids))))
        out.append("#define ORACLE_SCHEDULE_%s_COUNT %d" % (sched.upper(), len(ids)))
    out.append("")
    out.append("typedef struct { unsigned frame; char publisher; } oracle_publisher_t;")
    out.append("static const oracle_publisher_t ORACLE_PUBLISHERS[] = {")
    for fid in sorted(FRAME_PUBLISHERS):
        out.append("    { %d, '%s' }," % (fid, FRAME_PUBLISHERS[fid][0]))
    out.append("};")
    out.append("#define ORACLE_PUBLISHER_COUNT (sizeof ORACLE_PUBLISHERS / sizeof ORACLE_PUBLISHERS[0])")
    out.append("")
    out.append("#endif")
    return "\n".join(out) + "\n"
