/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * lincp_frame_ids.h - the LIN frame identifiers as the J3068 family defines them, and a compile-time guard.
 *
 * Hand-written from the standards. Nothing here is read from an LDF, a generated file or another project header. The only
 * thing it takes from the build is lincp_frame_ids_gen.h (what the generated configuration says), which it compares with the
 * standard and refuses to compile on a mismatch. Including this header from any translation unit of the application enforces
 * the guard for the whole build.
 *
 * Clause cites (numbers only; the standards' text is not reproduced):
 *   J3068   SEP2024  8.4.1, Table 12      frames 0..14; the go-to-sleep command 60 (see 10.1)
 *   J3068/1 DEC2023  5.2,   Table 1       adds EvID and SeID
 *   J3068/2 JAN2024  6.2,   Table 2       adds EvModeCtrl, SeModeCtrl, EvJ3072, SeJ3072, SeTargets1
 *   LIN 2.2A         2.3.1.3, Table 2.4   protected identifier = identifier + two parity bits
 *
 * The case this guard exists for: EvID is 0x0F (15) and SeID is 0x10 (16). An earlier description file carried them
 * the other way round, and a pair built from it talked to nothing but itself.
 *
 * C90: no declarations after statements, no inline, no C99 types (an array-size trick stands in for a static assertion).
 */
#ifndef LINCP_FRAME_IDS_H
#define LINCP_FRAME_IDS_H

/* ---- the standard's identifiers (one macro per frame the application uses) ------------------------------------------- */

#define LINCP_STD_FRAME_ID_SeVersionList   0U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvVersionList   1U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_SeStatus        2U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvStatus        3U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvPresentCurrents 4U /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_SeNomVoltages   5U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_SeMaxCurrents   6U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvMaxVoltages   7U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvMinVoltages   8U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvMaxMinCurrents 9U  /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_CaProperties   10U   /* J3068 8.4.1 Table 12 (cable assembly node: reserved for the future, 6.2.4) */
#define LINCP_STD_FRAME_ID_SeInfoList     11U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvInfoList     12U   /* J3068 8.4.1 Table 12 */
#define LINCP_STD_FRAME_ID_EvID           15U   /* J3068/1 5.2 Table 1; J3068/2 6.2 Table 2: 0x0F */
#define LINCP_STD_FRAME_ID_SeID           16U   /* J3068/1 5.2 Table 1; J3068/2 6.2 Table 2: 0x10 */
#define LINCP_STD_FRAME_ID_EvModeCtrl     21U   /* J3068/2 6.2 Table 2 */
#define LINCP_STD_FRAME_ID_SeModeCtrl     22U   /* J3068/2 6.2 Table 2 */
#define LINCP_STD_FRAME_ID_EvJ3072        23U   /* J3068/2 6.2 Table 2 */
#define LINCP_STD_FRAME_ID_SeJ3072        24U   /* J3068/2 6.2 Table 2 */
#define LINCP_STD_FRAME_ID_SeTargets1     25U   /* J3068/2 6.2 Table 2 */
#define LINCP_STD_FRAME_ID_GO_TO_SLEEP    60U   /* J3068 8.4.1 Table 12, 10.1 */

/* Frames 13 (SeErrorList) and 14 (EvErrorList) are reserved (used by Protocol Version 1 only) and are not guarded. */

/* ---- protected identifiers, typed from LIN 2.2A Table 2.4 (a second fact, from a second document) --------------------- */

#define LINCP_STD_FRAME_PID_EvID          0xCFU /* identifier 0x0F */
#define LINCP_STD_FRAME_PID_SeID          0x50U /* identifier 0x10 */

/* The parity equations of LIN 2.2A 2.3.1.3 as a preprocessor-safe constant expression (no casts: usable in #if): P0 = ID0^ID1^ID2^ID4, P1 = ~(ID1^ID3^ID4^ID5). */
#define LINCP_BIT(id, n) ((((id) >> (n)) & 1U))
#define LINCP_PID(id)                                                                                     \
    (((id) & 0x3FU) |                                                                           \
     ((LINCP_BIT(id, 0) ^ LINCP_BIT(id, 1) ^ LINCP_BIT(id, 2) ^ LINCP_BIT(id, 4)) << 6) |                \
     ((1U ^ (LINCP_BIT(id, 1) ^ LINCP_BIT(id, 3) ^ LINCP_BIT(id, 4) ^ LINCP_BIT(id, 5))) << 7))

/* ---- guard: the standard against itself ----------------------------------------------------------------------------- */

#if LINCP_STD_FRAME_ID_EvID != 0x0FU
#error "lincp_frame_ids.h: EvID must be 0x0F (J3068/1 5.2 Table 1, J3068/2 6.2 Table 2)"
#endif
#if LINCP_STD_FRAME_ID_SeID != 0x10U
#error "lincp_frame_ids.h: SeID must be 0x10 (J3068/1 5.2 Table 1, J3068/2 6.2 Table 2)"
#endif
#if LINCP_PID(LINCP_STD_FRAME_ID_EvID) != LINCP_STD_FRAME_PID_EvID
#error "lincp_frame_ids.h: the protected identifier of EvID does not match LIN 2.2A Table 2.4 (0xCF)"
#endif
#if LINCP_PID(LINCP_STD_FRAME_ID_SeID) != LINCP_STD_FRAME_PID_SeID
#error "lincp_frame_ids.h: the protected identifier of SeID does not match LIN 2.2A Table 2.4 (0x50)"
#endif

/* ---- guard: the generated configuration against the standard ------------------------------------------------------- */

#include "lincp_frame_ids_gen.h"

/* A negative array size is a compile error in every C compiler; the type name carries the frame that failed. */
#define LINCP_GUARD_ID(name) \
    typedef char lincp_frame_id_mismatch_##name[(LINCP_GEN_FRAME_ID_##name == LINCP_STD_FRAME_ID_##name) ? 1 : -1]
#define LINCP_GUARD_PID(name) \
    typedef char lincp_frame_pid_mismatch_##name[(LINCP_GEN_FRAME_PID_##name == LINCP_PID(LINCP_STD_FRAME_ID_##name)) ? 1 : -1]

/* The two frames the guard exists for come first, with a message that says what is wrong. */
#ifndef LINCP_GEN_FRAME_ID_EvID
#error "the generated configuration has no frame EvID: a node of this reference must carry EvID (0x0F)"
#endif
#ifndef LINCP_GEN_FRAME_ID_SeID
#error "the generated configuration has no frame SeID: a node of this reference must carry SeID (0x10)"
#endif
#if LINCP_GEN_FRAME_ID_EvID != 0x0FU
#error "the generated configuration gives EvID an identifier other than 0x0F (J3068/1 5.2 Table 1): EvID and SeID swapped?"
#endif
#if LINCP_GEN_FRAME_ID_SeID != 0x10U
#error "the generated configuration gives SeID an identifier other than 0x10 (J3068/1 5.2 Table 1): EvID and SeID swapped?"
#endif

/* Every frame both nodes of the reference carry. */
LINCP_GUARD_ID(SeVersionList);
LINCP_GUARD_ID(EvVersionList);
LINCP_GUARD_ID(SeStatus);
LINCP_GUARD_ID(EvStatus);
LINCP_GUARD_ID(EvPresentCurrents);
LINCP_GUARD_ID(SeNomVoltages);
LINCP_GUARD_ID(SeMaxCurrents);
LINCP_GUARD_ID(EvMaxVoltages);
LINCP_GUARD_ID(EvMinVoltages);
LINCP_GUARD_ID(EvMaxMinCurrents);
LINCP_GUARD_ID(SeInfoList);
LINCP_GUARD_ID(EvInfoList);
LINCP_GUARD_ID(EvID);
LINCP_GUARD_ID(SeID);
LINCP_GUARD_ID(EvModeCtrl);
LINCP_GUARD_ID(SeModeCtrl);
LINCP_GUARD_ID(EvJ3072);
LINCP_GUARD_ID(SeJ3072);
LINCP_GUARD_ID(SeTargets1);
LINCP_GUARD_ID(GO_TO_SLEEP);
LINCP_GUARD_PID(SeVersionList);
LINCP_GUARD_PID(EvVersionList);
LINCP_GUARD_PID(SeStatus);
LINCP_GUARD_PID(EvStatus);
LINCP_GUARD_PID(EvPresentCurrents);
LINCP_GUARD_PID(SeNomVoltages);
LINCP_GUARD_PID(SeMaxCurrents);
LINCP_GUARD_PID(EvMaxVoltages);
LINCP_GUARD_PID(EvMinVoltages);
LINCP_GUARD_PID(EvMaxMinCurrents);
LINCP_GUARD_PID(SeInfoList);
LINCP_GUARD_PID(EvInfoList);
LINCP_GUARD_PID(EvID);
LINCP_GUARD_PID(SeID);
LINCP_GUARD_PID(EvModeCtrl);
LINCP_GUARD_PID(SeModeCtrl);
LINCP_GUARD_PID(EvJ3072);
LINCP_GUARD_PID(SeJ3072);
LINCP_GUARD_PID(SeTargets1);
LINCP_GUARD_PID(GO_TO_SLEEP);

/* The cable assembly frame exists only in the node that models the cable (the SE's description lists it; the EV's does not). */
#ifdef LINCP_GEN_FRAME_ID_CaProperties
LINCP_GUARD_ID(CaProperties);
LINCP_GUARD_PID(CaProperties);
#endif

#endif /* LINCP_FRAME_IDS_H */
