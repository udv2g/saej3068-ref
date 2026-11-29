/******************************************************************************
*
* Freescale Semiconductor Inc.
* (c) Copyright 2013-2016 Freescale Semiconductor, Inc.
* Copyright 2016-2026 NXP
* ALL RIGHTS RESERVED.
*
****************************************************************************//*!
*
* @file      lin_cfg.h
*
* @author    FPT Software
*
* @version   1.0
*
* @date      Sat Aug 01 12:55:06 EDT 2026
*
* @brief     Hardware configuration file
*
******************************************************************************/
#ifndef    _LIN_CFG_H_
#define    _LIN_CFG_H_
#include "lin_hw_cfg.h"
/* Define operating mode */
#define _MASTER_MODE_     0
#define _SLAVE_MODE_      1
#define LIN_MODE   _MASTER_MODE_
/* Define protocol version */
#define PROTOCOL_21       0
#define PROTOCOL_J2602    1
#define PROTOCOL_20       2
#define LIN_PROTOCOL    PROTOCOL_21
#define LIN_NUM_OF_IFCS  2     /* For master */
/**********************************************************************/
/***************          Diagnostic class selection  *****************/
/**********************************************************************/
#define _DIAG_CLASS_I_          0
#define _DIAG_CLASS_II_         1
#define _DIAG_CLASS_III_        2

#define _DIAG_CLASS_SUPPORT_    _DIAG_CLASS_I_

#define MAX_LENGTH_SERVICE 8

#define MAX_QUEUE_SIZE 2

#define _LI0_DIAG_NUMBER_OF_SERVICES_    5
#define LI0_DIAGSRV_READ_BY_IDENTIFIER_ORDER    0
#define LI0_DIAGSRV_ASSIGN_FRAME_ID_RANGE_ORDER    1
#define LI0_DIAGSRV_ASSIGN_NAD_ORDER    2
#define LI0_DIAGSRV_CONDITIONAL_CHANGE_NAD_ORDER    3
#define LI0_DIAGSRV_SAVE_CONFIGURATION_ORDER    4

#define _LI1_DIAG_NUMBER_OF_SERVICES_    5
#define LI1_DIAGSRV_READ_BY_IDENTIFIER_ORDER    0
#define LI1_DIAGSRV_ASSIGN_FRAME_ID_RANGE_ORDER    1
#define LI1_DIAGSRV_ASSIGN_NAD_ORDER    2
#define LI1_DIAGSRV_CONDITIONAL_CHANGE_NAD_ORDER    3
#define LI1_DIAGSRV_SAVE_CONFIGURATION_ORDER    4


/**************** FRAME SUPPORT DEFINITION ******************/
#define _TL_SINGLE_FRAME_       0
#define _TL_MULTI_FRAME_        1

#define _TL_FRAME_SUPPORT_      _TL_SINGLE_FRAME_

/* frame buffer size */
#define LIN_FRAME_BUF_SIZE          352
#define LIN_FLAG_BUF_SIZE           50

/**********************************************************************/
/***************               Interfaces           *******************/
/**********************************************************************/
typedef enum {
   LI0, LI1
}l_ifc_handle;

/**********************************************************************/
/***************               Signals              *******************/
/**********************************************************************/
/* Number of signals */
#define LIN_NUM_OF_SIGS  276
/* List of signals */
typedef enum {
   /* Interface_name = LI0 */
   LI0_EvSelectedVersion
   , LI0_EvResponseError
    , LI0_EvStatusVer
    , LI0_EvStatusInit
    , LI0_EvStatusOp
    , LI0_EvAwake
    , LI0_EvVersionPageNumber
    , LI0_EvSupportedVersion1
    , LI0_EvSupportedVersion2
    , LI0_EvSupportedVersion3
    , LI0_EvSupportedVersion4
    , LI0_EvSupportedVersion5
    , LI0_EvRequestedCurrentL1
    , LI0_EvRequestedCurrentL2
    , LI0_EvRequestedCurrentL3
    , LI0_EvRequestedCurrentN
    , LI0_SeSelectedVersion
    , LI0_SeStatusVer
    , LI0_SeStatusInit
    , LI0_SeStatusOp
    , LI0_SeVersionPageNumber
    , LI0_SeSupportedVersion1
    , LI0_SeSupportedVersion2
    , LI0_SeSupportedVersion3
    , LI0_SeSupportedVersion4
    , LI0_SeSupportedVersion5
    , LI0_SeAvailableCurrentL1
    , LI0_SeAvailableCurrentL2
    , LI0_SeAvailableCurrentL3
    , LI0_SeAvailableCurrentN
    , LI0_EvPresentCurrentL1
    , LI0_EvPresentCurrentL2
    , LI0_EvPresentCurrentL3
    , LI0_EvPresentCurrentN
    , LI0_SeNomVoltageL1N
    , LI0_SeNomVoltageLL
    , LI0_SeFrequency
    , LI0_SeMaxCurrentL1
    , LI0_SeMaxCurrentL2
    , LI0_SeMaxCurrentL3
    , LI0_SeMaxCurrentN
    , LI0_SeConnectionType
    , LI0_EvMaxVoltageL1N
    , LI0_EvMaxVoltageLL
    , LI0_EvFrequencies
    , LI0_EvMinVoltageL1N
    , LI0_EvMinVoltageLL
    , LI0_EvConnectionType
    , LI0_EvMaxCurrentL1
    , LI0_EvMaxCurrentL2
    , LI0_EvMaxCurrentL3
    , LI0_EvMaxCurrentN
    , LI0_EvMinCurrentL1
    , LI0_EvMinCurrentL2
    , LI0_EvMinCurrentL3
    , LI0_EvInfoEntry1
    , LI0_EvInfoEntry2
    , LI0_EvInfoEntry3
    , LI0_EvInfoEntry4
    , LI0_EvInfoEntry5
    , LI0_EvInfoEntry6
    , LI0_SeInfoEntry1
    , LI0_SeInfoEntry2
    , LI0_SeInfoEntry3
    , LI0_SeInfoEntry4
    , LI0_SeInfoEntry5
    , LI0_SeInfoEntry6
    , LI0_EvInfoPageNumber
    , LI0_SeInfoPageNumber
    , LI0_CaVersion
    , LI0_CaResponseError
    , LI0_CaMaxVoltage
    , LI0_CaMaxCurrentL1
    , LI0_CaMaxCurrentL2
    , LI0_CaMaxCurrentL3
    , LI0_CaMaxCurrentN
    , LI0_StErrorPageNumber
    , LI0_StErrorCode1
    , LI0_StErrorCode2
    , LI0_StErrorCode3
    , LI0_StErrorCode4
    , LI0_StErrorCode5
    , LI0_StErrorCode6
    , LI0_EvErrorPageNumber
    , LI0_EvErrorCode1
    , LI0_EvErrorCode2
    , LI0_EvErrorCode3
    , LI0_EvErrorCode4
    , LI0_EvErrorCode5
    , LI0_EvErrorCode6
    , LI0_SeIDPage
    , LI0_SeIDByteA
    , LI0_SeIDByteB
    , LI0_SeIDByteC
    , LI0_SeIDByteD
    , LI0_SeIDByteE
    , LI0_SeIDByteF
    , LI0_SeIDByteG
    , LI0_EvIDPage
    , LI0_EvIDByteA
    , LI0_EvIDByteB
    , LI0_EvIDByteC
    , LI0_EvIDByteD
    , LI0_EvIDByteE
    , LI0_EvIDByteF
    , LI0_EvIDByteG
    , LI0_EvGridCodeStatus
    , LI0_EvGridCodeStatusMod
    , LI0_EvPwrCtrlUnitsAvail
    , LI0_EvPwrCtrlModesAvail
    , LI0_EvPwrCtrlModeAck
    , LI0_EvInverterState
    , LI0_EvJ3072ByteA
    , LI0_EvJ3072ByteB
    , LI0_EvJ3072ByteC
    , LI0_EvJ3072ByteD
    , LI0_EvJ3072ByteE
    , LI0_EvJ3072ByteF
    , LI0_EvJ3072ByteG
    , LI0_EvJ3072Page
    , LI0_SeGridCodeRequest
    , LI0_SePwrCtrlMode
    , LI0_SePwrCtrlAuth
    , LI0_SeInverterRequest
    , LI0_SeJ3072ByteA
    , LI0_SeJ3072ByteB
    , LI0_SeJ3072ByteC
    , LI0_SeJ3072ByteD
    , LI0_SeJ3072ByteE
    , LI0_SeJ3072ByteF
    , LI0_SeJ3072ByteG
    , LI0_SeJ3072Page
    , LI0_SePwrCtrlUnits
    , LI0_SeTargets1ElementA
    , LI0_SeTargets1ElementB
    , LI0_SeTargets1ElementC
    , LI0_SeTargets1ElementD
    , LI0_SeTimeStamp
  
   /* Interface_name = LI1 */
   , LI1_EvSelectedVersion
    , LI1_EvResponseError
    , LI1_EvStatusVer
    , LI1_EvStatusInit
    , LI1_EvStatusOp
    , LI1_EvAwake
    , LI1_EvVersionPageNumber
    , LI1_EvSupportedVersion1
    , LI1_EvSupportedVersion2
    , LI1_EvSupportedVersion3
    , LI1_EvSupportedVersion4
    , LI1_EvSupportedVersion5
    , LI1_EvRequestedCurrentL1
    , LI1_EvRequestedCurrentL2
    , LI1_EvRequestedCurrentL3
    , LI1_EvRequestedCurrentN
    , LI1_SeSelectedVersion
    , LI1_SeStatusVer
    , LI1_SeStatusInit
    , LI1_SeStatusOp
    , LI1_SeVersionPageNumber
    , LI1_SeSupportedVersion1
    , LI1_SeSupportedVersion2
    , LI1_SeSupportedVersion3
    , LI1_SeSupportedVersion4
    , LI1_SeSupportedVersion5
    , LI1_SeAvailableCurrentL1
    , LI1_SeAvailableCurrentL2
    , LI1_SeAvailableCurrentL3
    , LI1_SeAvailableCurrentN
    , LI1_EvPresentCurrentL1
    , LI1_EvPresentCurrentL2
    , LI1_EvPresentCurrentL3
    , LI1_EvPresentCurrentN
    , LI1_SeNomVoltageL1N
    , LI1_SeNomVoltageLL
    , LI1_SeFrequency
    , LI1_SeMaxCurrentL1
    , LI1_SeMaxCurrentL2
    , LI1_SeMaxCurrentL3
    , LI1_SeMaxCurrentN
    , LI1_SeConnectionType
    , LI1_EvMaxVoltageL1N
    , LI1_EvMaxVoltageLL
    , LI1_EvFrequencies
    , LI1_EvMinVoltageL1N
    , LI1_EvMinVoltageLL
    , LI1_EvConnectionType
    , LI1_EvMaxCurrentL1
    , LI1_EvMaxCurrentL2
    , LI1_EvMaxCurrentL3
    , LI1_EvMaxCurrentN
    , LI1_EvMinCurrentL1
    , LI1_EvMinCurrentL2
    , LI1_EvMinCurrentL3
    , LI1_EvInfoEntry1
    , LI1_EvInfoEntry2
    , LI1_EvInfoEntry3
    , LI1_EvInfoEntry4
    , LI1_EvInfoEntry5
    , LI1_EvInfoEntry6
    , LI1_SeInfoEntry1
    , LI1_SeInfoEntry2
    , LI1_SeInfoEntry3
    , LI1_SeInfoEntry4
    , LI1_SeInfoEntry5
    , LI1_SeInfoEntry6
    , LI1_EvInfoPageNumber
    , LI1_SeInfoPageNumber
    , LI1_CaVersion
    , LI1_CaResponseError
    , LI1_CaMaxVoltage
    , LI1_CaMaxCurrentL1
    , LI1_CaMaxCurrentL2
    , LI1_CaMaxCurrentL3
    , LI1_CaMaxCurrentN
    , LI1_StErrorPageNumber
    , LI1_StErrorCode1
    , LI1_StErrorCode2
    , LI1_StErrorCode3
    , LI1_StErrorCode4
    , LI1_StErrorCode5
    , LI1_StErrorCode6
    , LI1_EvErrorPageNumber
    , LI1_EvErrorCode1
    , LI1_EvErrorCode2
    , LI1_EvErrorCode3
    , LI1_EvErrorCode4
    , LI1_EvErrorCode5
    , LI1_EvErrorCode6
    , LI1_SeIDPage
    , LI1_SeIDByteA
    , LI1_SeIDByteB
    , LI1_SeIDByteC
    , LI1_SeIDByteD
    , LI1_SeIDByteE
    , LI1_SeIDByteF
    , LI1_SeIDByteG
    , LI1_EvIDPage
    , LI1_EvIDByteA
    , LI1_EvIDByteB
    , LI1_EvIDByteC
    , LI1_EvIDByteD
    , LI1_EvIDByteE
    , LI1_EvIDByteF
    , LI1_EvIDByteG
    , LI1_EvGridCodeStatus
    , LI1_EvGridCodeStatusMod
    , LI1_EvPwrCtrlUnitsAvail
    , LI1_EvPwrCtrlModesAvail
    , LI1_EvPwrCtrlModeAck
    , LI1_EvInverterState
    , LI1_EvJ3072ByteA
    , LI1_EvJ3072ByteB
    , LI1_EvJ3072ByteC
    , LI1_EvJ3072ByteD
    , LI1_EvJ3072ByteE
    , LI1_EvJ3072ByteF
    , LI1_EvJ3072ByteG
    , LI1_EvJ3072Page
    , LI1_SeGridCodeRequest
    , LI1_SePwrCtrlMode
    , LI1_SePwrCtrlAuth
    , LI1_SeInverterRequest
    , LI1_SeJ3072ByteA
    , LI1_SeJ3072ByteB
    , LI1_SeJ3072ByteC
    , LI1_SeJ3072ByteD
    , LI1_SeJ3072ByteE
    , LI1_SeJ3072ByteF
    , LI1_SeJ3072ByteG
    , LI1_SeJ3072Page
    , LI1_SePwrCtrlUnits
    , LI1_SeTargets1ElementA
    , LI1_SeTargets1ElementB
    , LI1_SeTargets1ElementC
    , LI1_SeTargets1ElementD
    , LI1_SeTimeStamp
  
} l_signal_handle;
/**********************************************************************/
/*****************               Frame             ********************/
/**********************************************************************/
/* Number of frames */
#define LIN_NUM_OF_FRMS  48
/* List of frames */
typedef enum {
/* All frames for master node */
   /* Interface_name = LI0 */
   LI0_SeVersionList
   , LI0_EvVersionList
    , LI0_SeStatus
    , LI0_EvStatus
    , LI0_EvPresentCurrents
    , LI0_SeNomVoltages
    , LI0_SeMaxCurrents
    , LI0_EvMaxVoltages
    , LI0_EvMinVoltages
    , LI0_EvMaxMinCurrents
    , LI0_CaProperties
    , LI0_SeInfoList
    , LI0_EvInfoList
    , LI0_StErrorList
    , LI0_EvErrorList
    , LI0_EvID
    , LI0_SeID
    , LI0_EvModeCtrl
    , LI0_SeModeCtrl
    , LI0_EvJ3072
    , LI0_SeJ3072
    , LI0_SeTargets1
    , LI0_MasterReq
    , LI0_SlaveResp
  
   /* Interface_name = LI1 */
   , LI1_SeVersionList
    , LI1_EvVersionList
    , LI1_SeStatus
    , LI1_EvStatus
    , LI1_EvPresentCurrents
    , LI1_SeNomVoltages
    , LI1_SeMaxCurrents
    , LI1_EvMaxVoltages
    , LI1_EvMinVoltages
    , LI1_EvMaxMinCurrents
    , LI1_CaProperties
    , LI1_SeInfoList
    , LI1_EvInfoList
    , LI1_StErrorList
    , LI1_EvErrorList
    , LI1_EvID
    , LI1_SeID
    , LI1_EvModeCtrl
    , LI1_SeModeCtrl
    , LI1_EvJ3072
    , LI1_SeJ3072
    , LI1_SeTargets1
    , LI1_MasterReq
    , LI1_SlaveResp
  
} l_frame_handle;
/**********************************************************************/
/***************        schedule table       *******************/
/**********************************************************************/
/* Number of schedule tables */
#define  LIN_NUM_OF_SCHD_TBL   18
/* List of schedules */
typedef enum {
   /* Interface_name = LI0 */
   LI0_LIN_NULL_SCHEDULE
   ,LI0_GOTO_SLEEP_SCHEDULE
     ,LI0_MasterReqTable
     ,LI0_SlaveRespTable
     ,LI0_Ver
     ,LI0_Init
     ,LI0_Op
     ,LI0_Op3
     ,LI0_Op252
   
   /* Interface_name = LI1 */
   ,LI1_LIN_NULL_SCHEDULE
     ,LI1_GOTO_SLEEP_SCHEDULE
     ,LI1_MasterReqTable
     ,LI1_SlaveRespTable
     ,LI1_Ver
     ,LI1_Init
     ,LI1_Op
     ,LI1_Op3
     ,LI1_Op252
   
}l_schedule_handle;/**********************************************************************/
/***************             Configuration          *******************/
/**********************************************************************/
/* Size of configuration in ROM and RAM used for interface: LI0 */
#define LI0_LIN_SIZE_OF_CFG  26
/* Size of configuration in ROM and RAM used for interface: LI1 */
#define LI1_LIN_SIZE_OF_CFG  26

/*********************************************************************
 * global macros
 *********************************************************************/
#define l_bool_rd(SIGNAL) l_bool_rd_##SIGNAL()
#define l_bool_wr(SIGNAL, A) l_bool_wr_##SIGNAL(A)
#define l_u8_rd(SIGNAL) l_u8_rd_##SIGNAL()
#define l_u8_wr(SIGNAL, A) l_u8_wr_##SIGNAL(A)
#define l_u16_rd(SIGNAL) l_u16_rd_##SIGNAL()
#define l_u16_wr(SIGNAL, A) l_u16_wr_##SIGNAL(A)
#define l_bytes_rd(SIGNAL, start, count, data)  l_bytes_rd_##SIGNAL(start, count, data)
#define l_bytes_wr(SIGNAL, start, count, data) l_bytes_wr_##SIGNAL(start, count, data)
#define l_flg_tst(FLAG) l_flg_tst_##FLAG()
#define l_flg_clr(FLAG) l_flg_clr_##FLAG()
#define LIN_TEST_BIT(A,B) ((l_bool)((((A) & (1U << (B))) != 0U) ? 1U : 0U))
#define LIN_SET_BIT(A,B)                      ((A) |= (l_u8) (1U << (B)))
#define LIN_CLEAR_BIT(A,B)               ((A) &= ((l_u8) (~(1U << (B)))))
#define LIN_BYTE_MASK  ((l_u16)(((l_u16)((l_u16)1 << CHAR_BIT)) - (l_u16)1))
#define LIN_FRAME_LEN_MAX                                             10U

/* Returns the low byte of the 32-bit value    */
#define BYTE_0(n)                              ((l_u8)((n) & (l_u8)0xFF))
/* Returns the second byte of the 32-bit value */
#define BYTE_1(n)                        ((l_u8)(BYTE_0((n) >> (l_u8)8)))
/* Returns the third byte of the 32-bit value  */
#define BYTE_2(n)                       ((l_u8)(BYTE_0((n) >> (l_u8)16)))
/* Returns high byte of the 32-bit value       */
#define BYTE_3(n)                       ((l_u8)(BYTE_0((n) >> (l_u8)24)))

/*
 * defines for signal access
 */
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList    8U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvVersionList    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvVersionList   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvVersionList    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus    24U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvStatus    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvStatus   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvStatus    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents    32U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvPresentCurrents   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents    7U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages    56U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvMaxVoltages   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages    10U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages    64U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvMinVoltages    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvMinVoltages   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages    11U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMinVoltages    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents    72U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvMaxMinCurrents   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList    96U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvInfoList    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvInfoList   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvInfoList    0U
#define LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList    112U
#define LIN_BIT_OFFSET_LI0_EvSelectedVersion_EvErrorList    0U
#define LIN_SIGNAL_SIZE_LI0_EvSelectedVersion_EvErrorList   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvErrorList    0U
#define LIN_BYTE_OFFSET_LI0_EvResponseError_EvVersionList    9U
#define LIN_BIT_OFFSET_LI0_EvResponseError_EvVersionList    0U
#define LIN_SIGNAL_SIZE_LI0_EvResponseError_EvVersionList   1U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvVersionList    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvVersionList    1U
#define LIN_BYTE_OFFSET_LI0_EvResponseError_EvStatus    25U
#define LIN_BIT_OFFSET_LI0_EvResponseError_EvStatus    0U
#define LIN_SIGNAL_SIZE_LI0_EvResponseError_EvStatus   1U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvStatus    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvStatus    1U
#define LIN_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList    9U
#define LIN_BIT_OFFSET_LI0_EvStatusVer_EvVersionList    1U
#define LIN_SIGNAL_SIZE_LI0_EvStatusVer_EvVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvVersionList    2U
#define LIN_BYTE_OFFSET_LI0_EvStatusVer_EvStatus    25U
#define LIN_BIT_OFFSET_LI0_EvStatusVer_EvStatus    1U
#define LIN_SIGNAL_SIZE_LI0_EvStatusVer_EvStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvStatus    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvStatus    2U
#define LIN_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList    9U
#define LIN_BIT_OFFSET_LI0_EvStatusInit_EvVersionList    3U
#define LIN_SIGNAL_SIZE_LI0_EvStatusInit_EvVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvVersionList    3U
#define LIN_BYTE_OFFSET_LI0_EvStatusInit_EvStatus    25U
#define LIN_BIT_OFFSET_LI0_EvStatusInit_EvStatus    3U
#define LIN_SIGNAL_SIZE_LI0_EvStatusInit_EvStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvStatus    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvStatus    3U
#define LIN_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList    9U
#define LIN_BIT_OFFSET_LI0_EvStatusOp_EvVersionList    5U
#define LIN_SIGNAL_SIZE_LI0_EvStatusOp_EvVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvVersionList    4U
#define LIN_BYTE_OFFSET_LI0_EvStatusOp_EvStatus    25U
#define LIN_BIT_OFFSET_LI0_EvStatusOp_EvStatus    5U
#define LIN_SIGNAL_SIZE_LI0_EvStatusOp_EvStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvStatus    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvStatus    4U
#define LIN_BYTE_OFFSET_LI0_EvAwake_EvVersionList    9U
#define LIN_BIT_OFFSET_LI0_EvAwake_EvVersionList    7U
#define LIN_SIGNAL_SIZE_LI0_EvAwake_EvVersionList   1U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvVersionList    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvVersionList    5U
#define LIN_BYTE_OFFSET_LI0_EvAwake_EvStatus    25U
#define LIN_BIT_OFFSET_LI0_EvAwake_EvStatus    7U
#define LIN_SIGNAL_SIZE_LI0_EvAwake_EvStatus   1U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvStatus    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvStatus    5U
#define LIN_BYTE_OFFSET_LI0_EvVersionPageNumber    10U
#define LIN_BIT_OFFSET_LI0_EvVersionPageNumber    0U
#define LIN_SIGNAL_SIZE_LI0_EvVersionPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvVersionPageNumber    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvVersionPageNumber    6U
#define LIN_BYTE_OFFSET_LI0_EvSupportedVersion1    11U
#define LIN_BIT_OFFSET_LI0_EvSupportedVersion1    0U
#define LIN_SIGNAL_SIZE_LI0_EvSupportedVersion1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion1    2U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion1    7U
#define LIN_BYTE_OFFSET_LI0_EvSupportedVersion2    12U
#define LIN_BIT_OFFSET_LI0_EvSupportedVersion2    0U
#define LIN_SIGNAL_SIZE_LI0_EvSupportedVersion2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion2    3U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion2    0U
#define LIN_BYTE_OFFSET_LI0_EvSupportedVersion3    13U
#define LIN_BIT_OFFSET_LI0_EvSupportedVersion3    0U
#define LIN_SIGNAL_SIZE_LI0_EvSupportedVersion3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion3    3U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion3    1U
#define LIN_BYTE_OFFSET_LI0_EvSupportedVersion4    14U
#define LIN_BIT_OFFSET_LI0_EvSupportedVersion4    0U
#define LIN_SIGNAL_SIZE_LI0_EvSupportedVersion4    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion4    3U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion4    2U
#define LIN_BYTE_OFFSET_LI0_EvSupportedVersion5    15U
#define LIN_BIT_OFFSET_LI0_EvSupportedVersion5    0U
#define LIN_SIGNAL_SIZE_LI0_EvSupportedVersion5    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion5    3U
#define LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion5    3U
#define LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL1    26U
#define LIN_BIT_OFFSET_LI0_EvRequestedCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_EvRequestedCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL1    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL1    6U
#define LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL2    27U
#define LIN_BIT_OFFSET_LI0_EvRequestedCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_EvRequestedCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL2    5U
#define LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL2    7U
#define LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL3    28U
#define LIN_BIT_OFFSET_LI0_EvRequestedCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_EvRequestedCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL3    6U
#define LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL3    0U
#define LIN_BYTE_OFFSET_LI0_EvRequestedCurrentN    29U
#define LIN_BIT_OFFSET_LI0_EvRequestedCurrentN    0U
#define LIN_SIGNAL_SIZE_LI0_EvRequestedCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentN    6U
#define LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentN    1U
#define LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList    0U
#define LIN_BIT_OFFSET_LI0_SeSelectedVersion_SeVersionList    0U
#define LIN_SIGNAL_SIZE_LI0_SeSelectedVersion_SeVersionList   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeVersionList    0U
#define LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus    16U
#define LIN_BIT_OFFSET_LI0_SeSelectedVersion_SeStatus    0U
#define LIN_SIGNAL_SIZE_LI0_SeSelectedVersion_SeStatus   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeStatus    0U
#define LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages    40U
#define LIN_BIT_OFFSET_LI0_SeSelectedVersion_SeNomVoltages    0U
#define LIN_SIGNAL_SIZE_LI0_SeSelectedVersion_SeNomVoltages   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages    8U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeNomVoltages    0U
#define LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents    48U
#define LIN_BIT_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents    0U
#define LIN_SIGNAL_SIZE_LI0_SeSelectedVersion_SeMaxCurrents   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents    9U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents    0U
#define LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList    88U
#define LIN_BIT_OFFSET_LI0_SeSelectedVersion_SeInfoList    0U
#define LIN_SIGNAL_SIZE_LI0_SeSelectedVersion_SeInfoList   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeInfoList    0U
#define LIN_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList    104U
#define LIN_BIT_OFFSET_LI0_SeSelectedVersion_StErrorList    0U
#define LIN_SIGNAL_SIZE_LI0_SeSelectedVersion_StErrorList   8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList    16U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_StErrorList    0U
#define LIN_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList    1U
#define LIN_BIT_OFFSET_LI0_SeStatusVer_SeVersionList    1U
#define LIN_SIGNAL_SIZE_LI0_SeStatusVer_SeVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeVersionList    1U
#define LIN_BYTE_OFFSET_LI0_SeStatusVer_SeStatus    17U
#define LIN_BIT_OFFSET_LI0_SeStatusVer_SeStatus    1U
#define LIN_SIGNAL_SIZE_LI0_SeStatusVer_SeStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeStatus    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeStatus    1U
#define LIN_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList    1U
#define LIN_BIT_OFFSET_LI0_SeStatusInit_SeVersionList    3U
#define LIN_SIGNAL_SIZE_LI0_SeStatusInit_SeVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeVersionList    2U
#define LIN_BYTE_OFFSET_LI0_SeStatusInit_SeStatus    17U
#define LIN_BIT_OFFSET_LI0_SeStatusInit_SeStatus    3U
#define LIN_SIGNAL_SIZE_LI0_SeStatusInit_SeStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeStatus    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeStatus    2U
#define LIN_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList    1U
#define LIN_BIT_OFFSET_LI0_SeStatusOp_SeVersionList    5U
#define LIN_SIGNAL_SIZE_LI0_SeStatusOp_SeVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeVersionList    3U
#define LIN_BYTE_OFFSET_LI0_SeStatusOp_SeStatus    17U
#define LIN_BIT_OFFSET_LI0_SeStatusOp_SeStatus    5U
#define LIN_SIGNAL_SIZE_LI0_SeStatusOp_SeStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeStatus    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeStatus    3U
#define LIN_BYTE_OFFSET_LI0_SeVersionPageNumber    2U
#define LIN_BIT_OFFSET_LI0_SeVersionPageNumber    0U
#define LIN_SIGNAL_SIZE_LI0_SeVersionPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeVersionPageNumber    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeVersionPageNumber    4U
#define LIN_BYTE_OFFSET_LI0_SeSupportedVersion1    3U
#define LIN_BIT_OFFSET_LI0_SeSupportedVersion1    0U
#define LIN_SIGNAL_SIZE_LI0_SeSupportedVersion1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion1    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion1    5U
#define LIN_BYTE_OFFSET_LI0_SeSupportedVersion2    4U
#define LIN_BIT_OFFSET_LI0_SeSupportedVersion2    0U
#define LIN_SIGNAL_SIZE_LI0_SeSupportedVersion2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion2    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion2    6U
#define LIN_BYTE_OFFSET_LI0_SeSupportedVersion3    5U
#define LIN_BIT_OFFSET_LI0_SeSupportedVersion3    0U
#define LIN_SIGNAL_SIZE_LI0_SeSupportedVersion3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion3    0U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion3    7U
#define LIN_BYTE_OFFSET_LI0_SeSupportedVersion4    6U
#define LIN_BIT_OFFSET_LI0_SeSupportedVersion4    0U
#define LIN_SIGNAL_SIZE_LI0_SeSupportedVersion4    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion4    1U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion4    0U
#define LIN_BYTE_OFFSET_LI0_SeSupportedVersion5    7U
#define LIN_BIT_OFFSET_LI0_SeSupportedVersion5    0U
#define LIN_SIGNAL_SIZE_LI0_SeSupportedVersion5    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion5    1U
#define LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion5    1U
#define LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL1    18U
#define LIN_BIT_OFFSET_LI0_SeAvailableCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_SeAvailableCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL1    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL1    4U
#define LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL2    19U
#define LIN_BIT_OFFSET_LI0_SeAvailableCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_SeAvailableCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL2    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL2    5U
#define LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL3    20U
#define LIN_BIT_OFFSET_LI0_SeAvailableCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_SeAvailableCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL3    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL3    6U
#define LIN_BYTE_OFFSET_LI0_SeAvailableCurrentN    21U
#define LIN_BIT_OFFSET_LI0_SeAvailableCurrentN    0U
#define LIN_SIGNAL_SIZE_LI0_SeAvailableCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentN    4U
#define LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentN    7U
#define LIN_BYTE_OFFSET_LI0_EvPresentCurrentL1    33U
#define LIN_BIT_OFFSET_LI0_EvPresentCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_EvPresentCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL1    7U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL1    1U
#define LIN_BYTE_OFFSET_LI0_EvPresentCurrentL2    34U
#define LIN_BIT_OFFSET_LI0_EvPresentCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_EvPresentCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL2    7U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL2    2U
#define LIN_BYTE_OFFSET_LI0_EvPresentCurrentL3    35U
#define LIN_BIT_OFFSET_LI0_EvPresentCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_EvPresentCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL3    7U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL3    3U
#define LIN_BYTE_OFFSET_LI0_EvPresentCurrentN    36U
#define LIN_BIT_OFFSET_LI0_EvPresentCurrentN    0U
#define LIN_SIGNAL_SIZE_LI0_EvPresentCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentN    7U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentN    4U
#define LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N    41U
#define LIN_BIT_OFFSET_LI0_SeNomVoltageL1N    0U
#define LIN_SIGNAL_SIZE_LI0_SeNomVoltageL1N    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageL1N    8U
#define LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageL1N    1U
#define LIN_BYTE_OFFSET_LI0_SeNomVoltageLL    43U
#define LIN_BIT_OFFSET_LI0_SeNomVoltageLL    0U
#define LIN_SIGNAL_SIZE_LI0_SeNomVoltageLL    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageLL    8U
#define LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageLL    2U
#define LIN_BYTE_OFFSET_LI0_SeFrequency    45U
#define LIN_BIT_OFFSET_LI0_SeFrequency    0U
#define LIN_SIGNAL_SIZE_LI0_SeFrequency    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeFrequency    8U
#define LIN_FLAG_BIT_OFFSET_LI0_SeFrequency    3U
#define LIN_BYTE_OFFSET_LI0_SeMaxCurrentL1    49U
#define LIN_BIT_OFFSET_LI0_SeMaxCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_SeMaxCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL1    9U
#define LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL1    1U
#define LIN_BYTE_OFFSET_LI0_SeMaxCurrentL2    50U
#define LIN_BIT_OFFSET_LI0_SeMaxCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_SeMaxCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL2    9U
#define LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL2    2U
#define LIN_BYTE_OFFSET_LI0_SeMaxCurrentL3    51U
#define LIN_BIT_OFFSET_LI0_SeMaxCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_SeMaxCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL3    9U
#define LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL3    3U
#define LIN_BYTE_OFFSET_LI0_SeMaxCurrentN    52U
#define LIN_BIT_OFFSET_LI0_SeMaxCurrentN    0U
#define LIN_SIGNAL_SIZE_LI0_SeMaxCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentN    9U
#define LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentN    4U
#define LIN_BYTE_OFFSET_LI0_SeConnectionType    53U
#define LIN_BIT_OFFSET_LI0_SeConnectionType    0U
#define LIN_SIGNAL_SIZE_LI0_SeConnectionType    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeConnectionType    9U
#define LIN_FLAG_BIT_OFFSET_LI0_SeConnectionType    5U
#define LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N    57U
#define LIN_BIT_OFFSET_LI0_EvMaxVoltageL1N    0U
#define LIN_SIGNAL_SIZE_LI0_EvMaxVoltageL1N    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageL1N    10U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageL1N    1U
#define LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL    59U
#define LIN_BIT_OFFSET_LI0_EvMaxVoltageLL    0U
#define LIN_SIGNAL_SIZE_LI0_EvMaxVoltageLL    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageLL    10U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageLL    2U
#define LIN_BYTE_OFFSET_LI0_EvFrequencies    61U
#define LIN_BIT_OFFSET_LI0_EvFrequencies    0U
#define LIN_SIGNAL_SIZE_LI0_EvFrequencies    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvFrequencies    10U
#define LIN_FLAG_BIT_OFFSET_LI0_EvFrequencies    3U
#define LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N    65U
#define LIN_BIT_OFFSET_LI0_EvMinVoltageL1N    0U
#define LIN_SIGNAL_SIZE_LI0_EvMinVoltageL1N    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageL1N    11U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageL1N    1U
#define LIN_BYTE_OFFSET_LI0_EvMinVoltageLL    67U
#define LIN_BIT_OFFSET_LI0_EvMinVoltageLL    0U
#define LIN_SIGNAL_SIZE_LI0_EvMinVoltageLL    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageLL    11U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageLL    2U
#define LIN_BYTE_OFFSET_LI0_EvConnectionType    69U
#define LIN_BIT_OFFSET_LI0_EvConnectionType    0U
#define LIN_SIGNAL_SIZE_LI0_EvConnectionType    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvConnectionType    11U
#define LIN_FLAG_BIT_OFFSET_LI0_EvConnectionType    3U
#define LIN_BYTE_OFFSET_LI0_EvMaxCurrentL1    73U
#define LIN_BIT_OFFSET_LI0_EvMaxCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_EvMaxCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL1    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL1    1U
#define LIN_BYTE_OFFSET_LI0_EvMaxCurrentL2    74U
#define LIN_BIT_OFFSET_LI0_EvMaxCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_EvMaxCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL2    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL2    2U
#define LIN_BYTE_OFFSET_LI0_EvMaxCurrentL3    75U
#define LIN_BIT_OFFSET_LI0_EvMaxCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_EvMaxCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL3    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL3    3U
#define LIN_BYTE_OFFSET_LI0_EvMaxCurrentN    76U
#define LIN_BIT_OFFSET_LI0_EvMaxCurrentN    0U
#define LIN_SIGNAL_SIZE_LI0_EvMaxCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentN    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentN    4U
#define LIN_BYTE_OFFSET_LI0_EvMinCurrentL1    77U
#define LIN_BIT_OFFSET_LI0_EvMinCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_EvMinCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL1    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL1    5U
#define LIN_BYTE_OFFSET_LI0_EvMinCurrentL2    78U
#define LIN_BIT_OFFSET_LI0_EvMinCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_EvMinCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL2    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL2    6U
#define LIN_BYTE_OFFSET_LI0_EvMinCurrentL3    79U
#define LIN_BIT_OFFSET_LI0_EvMinCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_EvMinCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL3    12U
#define LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL3    7U
#define LIN_BYTE_OFFSET_LI0_EvInfoEntry1    98U
#define LIN_BIT_OFFSET_LI0_EvInfoEntry1    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoEntry1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry1    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry1    2U
#define LIN_BYTE_OFFSET_LI0_EvInfoEntry2    99U
#define LIN_BIT_OFFSET_LI0_EvInfoEntry2    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoEntry2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry2    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry2    3U
#define LIN_BYTE_OFFSET_LI0_EvInfoEntry3    100U
#define LIN_BIT_OFFSET_LI0_EvInfoEntry3    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoEntry3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry3    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry3    4U
#define LIN_BYTE_OFFSET_LI0_EvInfoEntry4    101U
#define LIN_BIT_OFFSET_LI0_EvInfoEntry4    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoEntry4    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry4    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry4    5U
#define LIN_BYTE_OFFSET_LI0_EvInfoEntry5    102U
#define LIN_BIT_OFFSET_LI0_EvInfoEntry5    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoEntry5    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry5    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry5    6U
#define LIN_BYTE_OFFSET_LI0_EvInfoEntry6    103U
#define LIN_BIT_OFFSET_LI0_EvInfoEntry6    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoEntry6    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry6    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry6    7U
#define LIN_BYTE_OFFSET_LI0_SeInfoEntry1    90U
#define LIN_BIT_OFFSET_LI0_SeInfoEntry1    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoEntry1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry1    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry1    2U
#define LIN_BYTE_OFFSET_LI0_SeInfoEntry2    91U
#define LIN_BIT_OFFSET_LI0_SeInfoEntry2    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoEntry2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry2    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry2    3U
#define LIN_BYTE_OFFSET_LI0_SeInfoEntry3    92U
#define LIN_BIT_OFFSET_LI0_SeInfoEntry3    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoEntry3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry3    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry3    4U
#define LIN_BYTE_OFFSET_LI0_SeInfoEntry4    93U
#define LIN_BIT_OFFSET_LI0_SeInfoEntry4    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoEntry4    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry4    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry4    5U
#define LIN_BYTE_OFFSET_LI0_SeInfoEntry5    94U
#define LIN_BIT_OFFSET_LI0_SeInfoEntry5    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoEntry5    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry5    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry5    6U
#define LIN_BYTE_OFFSET_LI0_SeInfoEntry6    95U
#define LIN_BIT_OFFSET_LI0_SeInfoEntry6    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoEntry6    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry6    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry6    7U
#define LIN_BYTE_OFFSET_LI0_EvInfoPageNumber    97U
#define LIN_BIT_OFFSET_LI0_EvInfoPageNumber    0U
#define LIN_SIGNAL_SIZE_LI0_EvInfoPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoPageNumber    15U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoPageNumber    1U
#define LIN_BYTE_OFFSET_LI0_SeInfoPageNumber    89U
#define LIN_BIT_OFFSET_LI0_SeInfoPageNumber    0U
#define LIN_SIGNAL_SIZE_LI0_SeInfoPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoPageNumber    14U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoPageNumber    1U
#define LIN_BYTE_OFFSET_LI0_CaVersion    80U
#define LIN_BIT_OFFSET_LI0_CaVersion    0U
#define LIN_SIGNAL_SIZE_LI0_CaVersion    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaVersion    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaVersion    0U
#define LIN_BYTE_OFFSET_LI0_CaResponseError    81U
#define LIN_BIT_OFFSET_LI0_CaResponseError    0U
#define LIN_SIGNAL_SIZE_LI0_CaResponseError    1U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaResponseError    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaResponseError    1U
#define LIN_BYTE_OFFSET_LI0_CaMaxVoltage    82U
#define LIN_BIT_OFFSET_LI0_CaMaxVoltage    0U
#define LIN_SIGNAL_SIZE_LI0_CaMaxVoltage    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaMaxVoltage    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaMaxVoltage    2U
#define LIN_BYTE_OFFSET_LI0_CaMaxCurrentL1    84U
#define LIN_BIT_OFFSET_LI0_CaMaxCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI0_CaMaxCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL1    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL1    3U
#define LIN_BYTE_OFFSET_LI0_CaMaxCurrentL2    85U
#define LIN_BIT_OFFSET_LI0_CaMaxCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI0_CaMaxCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL2    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL2    4U
#define LIN_BYTE_OFFSET_LI0_CaMaxCurrentL3    86U
#define LIN_BIT_OFFSET_LI0_CaMaxCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI0_CaMaxCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL3    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL3    5U
#define LIN_BYTE_OFFSET_LI0_CaMaxCurrentN    87U
#define LIN_BIT_OFFSET_LI0_CaMaxCurrentN    0U
#define LIN_SIGNAL_SIZE_LI0_CaMaxCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentN    13U
#define LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentN    6U
#define LIN_BYTE_OFFSET_LI0_StErrorPageNumber    105U
#define LIN_BIT_OFFSET_LI0_StErrorPageNumber    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorPageNumber    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorPageNumber    1U
#define LIN_BYTE_OFFSET_LI0_StErrorCode1    106U
#define LIN_BIT_OFFSET_LI0_StErrorCode1    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorCode1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode1    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorCode1    2U
#define LIN_BYTE_OFFSET_LI0_StErrorCode2    107U
#define LIN_BIT_OFFSET_LI0_StErrorCode2    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorCode2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode2    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorCode2    3U
#define LIN_BYTE_OFFSET_LI0_StErrorCode3    108U
#define LIN_BIT_OFFSET_LI0_StErrorCode3    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorCode3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode3    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorCode3    4U
#define LIN_BYTE_OFFSET_LI0_StErrorCode4    109U
#define LIN_BIT_OFFSET_LI0_StErrorCode4    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorCode4    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode4    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorCode4    5U
#define LIN_BYTE_OFFSET_LI0_StErrorCode5    110U
#define LIN_BIT_OFFSET_LI0_StErrorCode5    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorCode5    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode5    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorCode5    6U
#define LIN_BYTE_OFFSET_LI0_StErrorCode6    111U
#define LIN_BIT_OFFSET_LI0_StErrorCode6    0U
#define LIN_SIGNAL_SIZE_LI0_StErrorCode6    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode6    16U
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorCode6    7U
#define LIN_BYTE_OFFSET_LI0_EvErrorPageNumber    113U
#define LIN_BIT_OFFSET_LI0_EvErrorPageNumber    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorPageNumber    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorPageNumber    1U
#define LIN_BYTE_OFFSET_LI0_EvErrorCode1    114U
#define LIN_BIT_OFFSET_LI0_EvErrorCode1    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorCode1    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode1    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode1    2U
#define LIN_BYTE_OFFSET_LI0_EvErrorCode2    115U
#define LIN_BIT_OFFSET_LI0_EvErrorCode2    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorCode2    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode2    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode2    3U
#define LIN_BYTE_OFFSET_LI0_EvErrorCode3    116U
#define LIN_BIT_OFFSET_LI0_EvErrorCode3    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorCode3    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode3    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode3    4U
#define LIN_BYTE_OFFSET_LI0_EvErrorCode4    117U
#define LIN_BIT_OFFSET_LI0_EvErrorCode4    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorCode4    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode4    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode4    5U
#define LIN_BYTE_OFFSET_LI0_EvErrorCode5    118U
#define LIN_BIT_OFFSET_LI0_EvErrorCode5    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorCode5    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode5    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode5    6U
#define LIN_BYTE_OFFSET_LI0_EvErrorCode6    119U
#define LIN_BIT_OFFSET_LI0_EvErrorCode6    0U
#define LIN_SIGNAL_SIZE_LI0_EvErrorCode6    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode6    17U
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode6    7U
#define LIN_BYTE_OFFSET_LI0_SeIDPage    128U
#define LIN_BIT_OFFSET_LI0_SeIDPage    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDPage    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDPage    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDPage    0U
#define LIN_BYTE_OFFSET_LI0_SeIDByteA    129U
#define LIN_BIT_OFFSET_LI0_SeIDByteA    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteA    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteA    1U
#define LIN_BYTE_OFFSET_LI0_SeIDByteB    130U
#define LIN_BIT_OFFSET_LI0_SeIDByteB    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteB    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteB    2U
#define LIN_BYTE_OFFSET_LI0_SeIDByteC    131U
#define LIN_BIT_OFFSET_LI0_SeIDByteC    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteC    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteC    3U
#define LIN_BYTE_OFFSET_LI0_SeIDByteD    132U
#define LIN_BIT_OFFSET_LI0_SeIDByteD    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteD    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteD    4U
#define LIN_BYTE_OFFSET_LI0_SeIDByteE    133U
#define LIN_BIT_OFFSET_LI0_SeIDByteE    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteE    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteE    5U
#define LIN_BYTE_OFFSET_LI0_SeIDByteF    134U
#define LIN_BIT_OFFSET_LI0_SeIDByteF    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteF    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteF    6U
#define LIN_BYTE_OFFSET_LI0_SeIDByteG    135U
#define LIN_BIT_OFFSET_LI0_SeIDByteG    0U
#define LIN_SIGNAL_SIZE_LI0_SeIDByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteG    19U
#define LIN_FLAG_BIT_OFFSET_LI0_SeIDByteG    7U
#define LIN_BYTE_OFFSET_LI0_EvIDPage    120U
#define LIN_BIT_OFFSET_LI0_EvIDPage    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDPage    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDPage    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDPage    0U
#define LIN_BYTE_OFFSET_LI0_EvIDByteA    121U
#define LIN_BIT_OFFSET_LI0_EvIDByteA    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteA    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteA    1U
#define LIN_BYTE_OFFSET_LI0_EvIDByteB    122U
#define LIN_BIT_OFFSET_LI0_EvIDByteB    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteB    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteB    2U
#define LIN_BYTE_OFFSET_LI0_EvIDByteC    123U
#define LIN_BIT_OFFSET_LI0_EvIDByteC    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteC    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteC    3U
#define LIN_BYTE_OFFSET_LI0_EvIDByteD    124U
#define LIN_BIT_OFFSET_LI0_EvIDByteD    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteD    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteD    4U
#define LIN_BYTE_OFFSET_LI0_EvIDByteE    125U
#define LIN_BIT_OFFSET_LI0_EvIDByteE    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteE    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteE    5U
#define LIN_BYTE_OFFSET_LI0_EvIDByteF    126U
#define LIN_BIT_OFFSET_LI0_EvIDByteF    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteF    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteF    6U
#define LIN_BYTE_OFFSET_LI0_EvIDByteG    127U
#define LIN_BIT_OFFSET_LI0_EvIDByteG    0U
#define LIN_SIGNAL_SIZE_LI0_EvIDByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteG    18U
#define LIN_FLAG_BIT_OFFSET_LI0_EvIDByteG    7U
#define LIN_BYTE_OFFSET_LI0_EvGridCodeStatus    136U
#define LIN_BIT_OFFSET_LI0_EvGridCodeStatus    1U
#define LIN_SIGNAL_SIZE_LI0_EvGridCodeStatus    15U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatus    20U
#define LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatus    1U
#define LIN_BYTE_OFFSET_LI0_EvGridCodeStatusMod    136U
#define LIN_BIT_OFFSET_LI0_EvGridCodeStatusMod    0U
#define LIN_SIGNAL_SIZE_LI0_EvGridCodeStatusMod    1U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatusMod    20U
#define LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatusMod    0U
#define LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail    140U
#define LIN_BIT_OFFSET_LI0_EvPwrCtrlUnitsAvail    0U
#define LIN_SIGNAL_SIZE_LI0_EvPwrCtrlUnitsAvail    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail    20U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlUnitsAvail    4U
#define LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail    142U
#define LIN_BIT_OFFSET_LI0_EvPwrCtrlModesAvail    0U
#define LIN_SIGNAL_SIZE_LI0_EvPwrCtrlModesAvail    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail    20U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModesAvail    5U
#define LIN_BYTE_OFFSET_LI0_EvPwrCtrlModeAck    139U
#define LIN_BIT_OFFSET_LI0_EvPwrCtrlModeAck    0U
#define LIN_SIGNAL_SIZE_LI0_EvPwrCtrlModeAck    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModeAck    20U
#define LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModeAck    3U
#define LIN_BYTE_OFFSET_LI0_EvInverterState    138U
#define LIN_BIT_OFFSET_LI0_EvInverterState    0U
#define LIN_SIGNAL_SIZE_LI0_EvInverterState    4U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInverterState    20U
#define LIN_FLAG_BIT_OFFSET_LI0_EvInverterState    2U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteA    153U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteA    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteA    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteA    1U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteB    154U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteB    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteB    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteB    2U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteC    155U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteC    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteC    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteC    3U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteD    156U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteD    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteD    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteD    4U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteE    157U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteE    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteE    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteE    5U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteF    158U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteF    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteF    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteF    6U
#define LIN_BYTE_OFFSET_LI0_EvJ3072ByteG    159U
#define LIN_BIT_OFFSET_LI0_EvJ3072ByteG    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072ByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteG    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteG    7U
#define LIN_BYTE_OFFSET_LI0_EvJ3072Page    152U
#define LIN_BIT_OFFSET_LI0_EvJ3072Page    0U
#define LIN_SIGNAL_SIZE_LI0_EvJ3072Page    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072Page    22U
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072Page    0U
#define LIN_BYTE_OFFSET_LI0_SeGridCodeRequest    144U
#define LIN_BIT_OFFSET_LI0_SeGridCodeRequest    1U
#define LIN_SIGNAL_SIZE_LI0_SeGridCodeRequest    15U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeGridCodeRequest    21U
#define LIN_FLAG_BIT_OFFSET_LI0_SeGridCodeRequest    0U
#define LIN_BYTE_OFFSET_LI0_SePwrCtrlMode    147U
#define LIN_BIT_OFFSET_LI0_SePwrCtrlMode    0U
#define LIN_SIGNAL_SIZE_LI0_SePwrCtrlMode    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlMode    21U
#define LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlMode    2U
#define LIN_BYTE_OFFSET_LI0_SePwrCtrlAuth    148U
#define LIN_BIT_OFFSET_LI0_SePwrCtrlAuth    4U
#define LIN_SIGNAL_SIZE_LI0_SePwrCtrlAuth    4U
#define LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlAuth    21U
#define LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlAuth    4U
#define LIN_BYTE_OFFSET_LI0_SeInverterRequest    146U
#define LIN_BIT_OFFSET_LI0_SeInverterRequest    0U
#define LIN_SIGNAL_SIZE_LI0_SeInverterRequest    4U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInverterRequest    21U
#define LIN_FLAG_BIT_OFFSET_LI0_SeInverterRequest    1U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteA    161U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteA    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteA    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteA    1U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteB    162U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteB    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteB    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteB    2U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteC    163U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteC    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteC    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteC    3U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteD    164U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteD    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteD    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteD    4U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteE    165U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteE    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteE    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteE    5U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteF    166U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteF    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteF    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteF    6U
#define LIN_BYTE_OFFSET_LI0_SeJ3072ByteG    167U
#define LIN_BIT_OFFSET_LI0_SeJ3072ByteG    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072ByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteG    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteG    7U
#define LIN_BYTE_OFFSET_LI0_SeJ3072Page    160U
#define LIN_BIT_OFFSET_LI0_SeJ3072Page    0U
#define LIN_SIGNAL_SIZE_LI0_SeJ3072Page    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072Page    23U
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072Page    0U
#define LIN_BYTE_OFFSET_LI0_SePwrCtrlUnits    148U
#define LIN_BIT_OFFSET_LI0_SePwrCtrlUnits    0U
#define LIN_SIGNAL_SIZE_LI0_SePwrCtrlUnits    4U
#define LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlUnits    21U
#define LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlUnits    3U
#define LIN_BYTE_OFFSET_LI0_SeTargets1ElementA    168U
#define LIN_BIT_OFFSET_LI0_SeTargets1ElementA    0U
#define LIN_SIGNAL_SIZE_LI0_SeTargets1ElementA    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementA    24U
#define LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementA    0U
#define LIN_BYTE_OFFSET_LI0_SeTargets1ElementB    170U
#define LIN_BIT_OFFSET_LI0_SeTargets1ElementB    0U
#define LIN_SIGNAL_SIZE_LI0_SeTargets1ElementB    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementB    24U
#define LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementB    1U
#define LIN_BYTE_OFFSET_LI0_SeTargets1ElementC    172U
#define LIN_BIT_OFFSET_LI0_SeTargets1ElementC    0U
#define LIN_SIGNAL_SIZE_LI0_SeTargets1ElementC    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementC    24U
#define LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementC    2U
#define LIN_BYTE_OFFSET_LI0_SeTargets1ElementD    174U
#define LIN_BIT_OFFSET_LI0_SeTargets1ElementD    0U
#define LIN_SIGNAL_SIZE_LI0_SeTargets1ElementD    16U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementD    24U
#define LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementD    3U
#define LIN_BYTE_OFFSET_LI0_SeTimeStamp    151U
#define LIN_BIT_OFFSET_LI0_SeTimeStamp    0U
#define LIN_SIGNAL_SIZE_LI0_SeTimeStamp    8U
#define LIN_FLAG_BYTE_OFFSET_LI0_SeTimeStamp    21U
#define LIN_FLAG_BIT_OFFSET_LI0_SeTimeStamp    5U

#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList    184U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvVersionList    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvVersionList   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvVersionList    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus    200U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvStatus    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvStatus   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvStatus    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents    208U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvPresentCurrents   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents    32U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages    232U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvMaxVoltages   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages    35U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages    240U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvMinVoltages    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvMinVoltages   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages    36U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMinVoltages    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents    248U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvMaxMinCurrents   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList    272U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvInfoList    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvInfoList   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvInfoList    0U
#define LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList    288U
#define LIN_BIT_OFFSET_LI1_EvSelectedVersion_EvErrorList    0U
#define LIN_SIGNAL_SIZE_LI1_EvSelectedVersion_EvErrorList   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvErrorList    0U
#define LIN_BYTE_OFFSET_LI1_EvResponseError_EvVersionList    185U
#define LIN_BIT_OFFSET_LI1_EvResponseError_EvVersionList    0U
#define LIN_SIGNAL_SIZE_LI1_EvResponseError_EvVersionList   1U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvVersionList    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvVersionList    1U
#define LIN_BYTE_OFFSET_LI1_EvResponseError_EvStatus    201U
#define LIN_BIT_OFFSET_LI1_EvResponseError_EvStatus    0U
#define LIN_SIGNAL_SIZE_LI1_EvResponseError_EvStatus   1U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvStatus    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvStatus    1U
#define LIN_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList    185U
#define LIN_BIT_OFFSET_LI1_EvStatusVer_EvVersionList    1U
#define LIN_SIGNAL_SIZE_LI1_EvStatusVer_EvVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvVersionList    2U
#define LIN_BYTE_OFFSET_LI1_EvStatusVer_EvStatus    201U
#define LIN_BIT_OFFSET_LI1_EvStatusVer_EvStatus    1U
#define LIN_SIGNAL_SIZE_LI1_EvStatusVer_EvStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvStatus    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvStatus    2U
#define LIN_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList    185U
#define LIN_BIT_OFFSET_LI1_EvStatusInit_EvVersionList    3U
#define LIN_SIGNAL_SIZE_LI1_EvStatusInit_EvVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvVersionList    3U
#define LIN_BYTE_OFFSET_LI1_EvStatusInit_EvStatus    201U
#define LIN_BIT_OFFSET_LI1_EvStatusInit_EvStatus    3U
#define LIN_SIGNAL_SIZE_LI1_EvStatusInit_EvStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvStatus    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvStatus    3U
#define LIN_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList    185U
#define LIN_BIT_OFFSET_LI1_EvStatusOp_EvVersionList    5U
#define LIN_SIGNAL_SIZE_LI1_EvStatusOp_EvVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvVersionList    4U
#define LIN_BYTE_OFFSET_LI1_EvStatusOp_EvStatus    201U
#define LIN_BIT_OFFSET_LI1_EvStatusOp_EvStatus    5U
#define LIN_SIGNAL_SIZE_LI1_EvStatusOp_EvStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvStatus    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvStatus    4U
#define LIN_BYTE_OFFSET_LI1_EvAwake_EvVersionList    185U
#define LIN_BIT_OFFSET_LI1_EvAwake_EvVersionList    7U
#define LIN_SIGNAL_SIZE_LI1_EvAwake_EvVersionList   1U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvVersionList    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvVersionList    5U
#define LIN_BYTE_OFFSET_LI1_EvAwake_EvStatus    201U
#define LIN_BIT_OFFSET_LI1_EvAwake_EvStatus    7U
#define LIN_SIGNAL_SIZE_LI1_EvAwake_EvStatus   1U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvStatus    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvStatus    5U
#define LIN_BYTE_OFFSET_LI1_EvVersionPageNumber    186U
#define LIN_BIT_OFFSET_LI1_EvVersionPageNumber    0U
#define LIN_SIGNAL_SIZE_LI1_EvVersionPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvVersionPageNumber    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvVersionPageNumber    6U
#define LIN_BYTE_OFFSET_LI1_EvSupportedVersion1    187U
#define LIN_BIT_OFFSET_LI1_EvSupportedVersion1    0U
#define LIN_SIGNAL_SIZE_LI1_EvSupportedVersion1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion1    27U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion1    7U
#define LIN_BYTE_OFFSET_LI1_EvSupportedVersion2    188U
#define LIN_BIT_OFFSET_LI1_EvSupportedVersion2    0U
#define LIN_SIGNAL_SIZE_LI1_EvSupportedVersion2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion2    28U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion2    0U
#define LIN_BYTE_OFFSET_LI1_EvSupportedVersion3    189U
#define LIN_BIT_OFFSET_LI1_EvSupportedVersion3    0U
#define LIN_SIGNAL_SIZE_LI1_EvSupportedVersion3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion3    28U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion3    1U
#define LIN_BYTE_OFFSET_LI1_EvSupportedVersion4    190U
#define LIN_BIT_OFFSET_LI1_EvSupportedVersion4    0U
#define LIN_SIGNAL_SIZE_LI1_EvSupportedVersion4    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion4    28U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion4    2U
#define LIN_BYTE_OFFSET_LI1_EvSupportedVersion5    191U
#define LIN_BIT_OFFSET_LI1_EvSupportedVersion5    0U
#define LIN_SIGNAL_SIZE_LI1_EvSupportedVersion5    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion5    28U
#define LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion5    3U
#define LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL1    202U
#define LIN_BIT_OFFSET_LI1_EvRequestedCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_EvRequestedCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL1    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL1    6U
#define LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL2    203U
#define LIN_BIT_OFFSET_LI1_EvRequestedCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_EvRequestedCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL2    30U
#define LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL2    7U
#define LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL3    204U
#define LIN_BIT_OFFSET_LI1_EvRequestedCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_EvRequestedCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL3    31U
#define LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL3    0U
#define LIN_BYTE_OFFSET_LI1_EvRequestedCurrentN    205U
#define LIN_BIT_OFFSET_LI1_EvRequestedCurrentN    0U
#define LIN_SIGNAL_SIZE_LI1_EvRequestedCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentN    31U
#define LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentN    1U
#define LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList    176U
#define LIN_BIT_OFFSET_LI1_SeSelectedVersion_SeVersionList    0U
#define LIN_SIGNAL_SIZE_LI1_SeSelectedVersion_SeVersionList   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeVersionList    0U
#define LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus    192U
#define LIN_BIT_OFFSET_LI1_SeSelectedVersion_SeStatus    0U
#define LIN_SIGNAL_SIZE_LI1_SeSelectedVersion_SeStatus   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeStatus    0U
#define LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages    216U
#define LIN_BIT_OFFSET_LI1_SeSelectedVersion_SeNomVoltages    0U
#define LIN_SIGNAL_SIZE_LI1_SeSelectedVersion_SeNomVoltages   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages    33U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeNomVoltages    0U
#define LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents    224U
#define LIN_BIT_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents    0U
#define LIN_SIGNAL_SIZE_LI1_SeSelectedVersion_SeMaxCurrents   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents    34U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents    0U
#define LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList    264U
#define LIN_BIT_OFFSET_LI1_SeSelectedVersion_SeInfoList    0U
#define LIN_SIGNAL_SIZE_LI1_SeSelectedVersion_SeInfoList   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeInfoList    0U
#define LIN_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList    280U
#define LIN_BIT_OFFSET_LI1_SeSelectedVersion_StErrorList    0U
#define LIN_SIGNAL_SIZE_LI1_SeSelectedVersion_StErrorList   8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList    41U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_StErrorList    0U
#define LIN_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList    177U
#define LIN_BIT_OFFSET_LI1_SeStatusVer_SeVersionList    1U
#define LIN_SIGNAL_SIZE_LI1_SeStatusVer_SeVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeVersionList    1U
#define LIN_BYTE_OFFSET_LI1_SeStatusVer_SeStatus    193U
#define LIN_BIT_OFFSET_LI1_SeStatusVer_SeStatus    1U
#define LIN_SIGNAL_SIZE_LI1_SeStatusVer_SeStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeStatus    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeStatus    1U
#define LIN_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList    177U
#define LIN_BIT_OFFSET_LI1_SeStatusInit_SeVersionList    3U
#define LIN_SIGNAL_SIZE_LI1_SeStatusInit_SeVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeVersionList    2U
#define LIN_BYTE_OFFSET_LI1_SeStatusInit_SeStatus    193U
#define LIN_BIT_OFFSET_LI1_SeStatusInit_SeStatus    3U
#define LIN_SIGNAL_SIZE_LI1_SeStatusInit_SeStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeStatus    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeStatus    2U
#define LIN_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList    177U
#define LIN_BIT_OFFSET_LI1_SeStatusOp_SeVersionList    5U
#define LIN_SIGNAL_SIZE_LI1_SeStatusOp_SeVersionList   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeVersionList    3U
#define LIN_BYTE_OFFSET_LI1_SeStatusOp_SeStatus    193U
#define LIN_BIT_OFFSET_LI1_SeStatusOp_SeStatus    5U
#define LIN_SIGNAL_SIZE_LI1_SeStatusOp_SeStatus   2U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeStatus    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeStatus    3U
#define LIN_BYTE_OFFSET_LI1_SeVersionPageNumber    178U
#define LIN_BIT_OFFSET_LI1_SeVersionPageNumber    0U
#define LIN_SIGNAL_SIZE_LI1_SeVersionPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeVersionPageNumber    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeVersionPageNumber    4U
#define LIN_BYTE_OFFSET_LI1_SeSupportedVersion1    179U
#define LIN_BIT_OFFSET_LI1_SeSupportedVersion1    0U
#define LIN_SIGNAL_SIZE_LI1_SeSupportedVersion1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion1    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion1    5U
#define LIN_BYTE_OFFSET_LI1_SeSupportedVersion2    180U
#define LIN_BIT_OFFSET_LI1_SeSupportedVersion2    0U
#define LIN_SIGNAL_SIZE_LI1_SeSupportedVersion2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion2    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion2    6U
#define LIN_BYTE_OFFSET_LI1_SeSupportedVersion3    181U
#define LIN_BIT_OFFSET_LI1_SeSupportedVersion3    0U
#define LIN_SIGNAL_SIZE_LI1_SeSupportedVersion3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion3    25U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion3    7U
#define LIN_BYTE_OFFSET_LI1_SeSupportedVersion4    182U
#define LIN_BIT_OFFSET_LI1_SeSupportedVersion4    0U
#define LIN_SIGNAL_SIZE_LI1_SeSupportedVersion4    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion4    26U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion4    0U
#define LIN_BYTE_OFFSET_LI1_SeSupportedVersion5    183U
#define LIN_BIT_OFFSET_LI1_SeSupportedVersion5    0U
#define LIN_SIGNAL_SIZE_LI1_SeSupportedVersion5    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion5    26U
#define LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion5    1U
#define LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL1    194U
#define LIN_BIT_OFFSET_LI1_SeAvailableCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_SeAvailableCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL1    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL1    4U
#define LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL2    195U
#define LIN_BIT_OFFSET_LI1_SeAvailableCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_SeAvailableCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL2    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL2    5U
#define LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL3    196U
#define LIN_BIT_OFFSET_LI1_SeAvailableCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_SeAvailableCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL3    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL3    6U
#define LIN_BYTE_OFFSET_LI1_SeAvailableCurrentN    197U
#define LIN_BIT_OFFSET_LI1_SeAvailableCurrentN    0U
#define LIN_SIGNAL_SIZE_LI1_SeAvailableCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentN    29U
#define LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentN    7U
#define LIN_BYTE_OFFSET_LI1_EvPresentCurrentL1    209U
#define LIN_BIT_OFFSET_LI1_EvPresentCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_EvPresentCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL1    32U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL1    1U
#define LIN_BYTE_OFFSET_LI1_EvPresentCurrentL2    210U
#define LIN_BIT_OFFSET_LI1_EvPresentCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_EvPresentCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL2    32U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL2    2U
#define LIN_BYTE_OFFSET_LI1_EvPresentCurrentL3    211U
#define LIN_BIT_OFFSET_LI1_EvPresentCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_EvPresentCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL3    32U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL3    3U
#define LIN_BYTE_OFFSET_LI1_EvPresentCurrentN    212U
#define LIN_BIT_OFFSET_LI1_EvPresentCurrentN    0U
#define LIN_SIGNAL_SIZE_LI1_EvPresentCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentN    32U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentN    4U
#define LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N    217U
#define LIN_BIT_OFFSET_LI1_SeNomVoltageL1N    0U
#define LIN_SIGNAL_SIZE_LI1_SeNomVoltageL1N    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageL1N    33U
#define LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageL1N    1U
#define LIN_BYTE_OFFSET_LI1_SeNomVoltageLL    219U
#define LIN_BIT_OFFSET_LI1_SeNomVoltageLL    0U
#define LIN_SIGNAL_SIZE_LI1_SeNomVoltageLL    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageLL    33U
#define LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageLL    2U
#define LIN_BYTE_OFFSET_LI1_SeFrequency    221U
#define LIN_BIT_OFFSET_LI1_SeFrequency    0U
#define LIN_SIGNAL_SIZE_LI1_SeFrequency    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeFrequency    33U
#define LIN_FLAG_BIT_OFFSET_LI1_SeFrequency    3U
#define LIN_BYTE_OFFSET_LI1_SeMaxCurrentL1    225U
#define LIN_BIT_OFFSET_LI1_SeMaxCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_SeMaxCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL1    34U
#define LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL1    1U
#define LIN_BYTE_OFFSET_LI1_SeMaxCurrentL2    226U
#define LIN_BIT_OFFSET_LI1_SeMaxCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_SeMaxCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL2    34U
#define LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL2    2U
#define LIN_BYTE_OFFSET_LI1_SeMaxCurrentL3    227U
#define LIN_BIT_OFFSET_LI1_SeMaxCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_SeMaxCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL3    34U
#define LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL3    3U
#define LIN_BYTE_OFFSET_LI1_SeMaxCurrentN    228U
#define LIN_BIT_OFFSET_LI1_SeMaxCurrentN    0U
#define LIN_SIGNAL_SIZE_LI1_SeMaxCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentN    34U
#define LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentN    4U
#define LIN_BYTE_OFFSET_LI1_SeConnectionType    229U
#define LIN_BIT_OFFSET_LI1_SeConnectionType    0U
#define LIN_SIGNAL_SIZE_LI1_SeConnectionType    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeConnectionType    34U
#define LIN_FLAG_BIT_OFFSET_LI1_SeConnectionType    5U
#define LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N    233U
#define LIN_BIT_OFFSET_LI1_EvMaxVoltageL1N    0U
#define LIN_SIGNAL_SIZE_LI1_EvMaxVoltageL1N    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageL1N    35U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageL1N    1U
#define LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL    235U
#define LIN_BIT_OFFSET_LI1_EvMaxVoltageLL    0U
#define LIN_SIGNAL_SIZE_LI1_EvMaxVoltageLL    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageLL    35U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageLL    2U
#define LIN_BYTE_OFFSET_LI1_EvFrequencies    237U
#define LIN_BIT_OFFSET_LI1_EvFrequencies    0U
#define LIN_SIGNAL_SIZE_LI1_EvFrequencies    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvFrequencies    35U
#define LIN_FLAG_BIT_OFFSET_LI1_EvFrequencies    3U
#define LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N    241U
#define LIN_BIT_OFFSET_LI1_EvMinVoltageL1N    0U
#define LIN_SIGNAL_SIZE_LI1_EvMinVoltageL1N    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageL1N    36U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageL1N    1U
#define LIN_BYTE_OFFSET_LI1_EvMinVoltageLL    243U
#define LIN_BIT_OFFSET_LI1_EvMinVoltageLL    0U
#define LIN_SIGNAL_SIZE_LI1_EvMinVoltageLL    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageLL    36U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageLL    2U
#define LIN_BYTE_OFFSET_LI1_EvConnectionType    245U
#define LIN_BIT_OFFSET_LI1_EvConnectionType    0U
#define LIN_SIGNAL_SIZE_LI1_EvConnectionType    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvConnectionType    36U
#define LIN_FLAG_BIT_OFFSET_LI1_EvConnectionType    3U
#define LIN_BYTE_OFFSET_LI1_EvMaxCurrentL1    249U
#define LIN_BIT_OFFSET_LI1_EvMaxCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_EvMaxCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL1    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL1    1U
#define LIN_BYTE_OFFSET_LI1_EvMaxCurrentL2    250U
#define LIN_BIT_OFFSET_LI1_EvMaxCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_EvMaxCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL2    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL2    2U
#define LIN_BYTE_OFFSET_LI1_EvMaxCurrentL3    251U
#define LIN_BIT_OFFSET_LI1_EvMaxCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_EvMaxCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL3    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL3    3U
#define LIN_BYTE_OFFSET_LI1_EvMaxCurrentN    252U
#define LIN_BIT_OFFSET_LI1_EvMaxCurrentN    0U
#define LIN_SIGNAL_SIZE_LI1_EvMaxCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentN    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentN    4U
#define LIN_BYTE_OFFSET_LI1_EvMinCurrentL1    253U
#define LIN_BIT_OFFSET_LI1_EvMinCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_EvMinCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL1    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL1    5U
#define LIN_BYTE_OFFSET_LI1_EvMinCurrentL2    254U
#define LIN_BIT_OFFSET_LI1_EvMinCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_EvMinCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL2    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL2    6U
#define LIN_BYTE_OFFSET_LI1_EvMinCurrentL3    255U
#define LIN_BIT_OFFSET_LI1_EvMinCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_EvMinCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL3    37U
#define LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL3    7U
#define LIN_BYTE_OFFSET_LI1_EvInfoEntry1    274U
#define LIN_BIT_OFFSET_LI1_EvInfoEntry1    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoEntry1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry1    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry1    2U
#define LIN_BYTE_OFFSET_LI1_EvInfoEntry2    275U
#define LIN_BIT_OFFSET_LI1_EvInfoEntry2    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoEntry2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry2    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry2    3U
#define LIN_BYTE_OFFSET_LI1_EvInfoEntry3    276U
#define LIN_BIT_OFFSET_LI1_EvInfoEntry3    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoEntry3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry3    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry3    4U
#define LIN_BYTE_OFFSET_LI1_EvInfoEntry4    277U
#define LIN_BIT_OFFSET_LI1_EvInfoEntry4    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoEntry4    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry4    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry4    5U
#define LIN_BYTE_OFFSET_LI1_EvInfoEntry5    278U
#define LIN_BIT_OFFSET_LI1_EvInfoEntry5    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoEntry5    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry5    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry5    6U
#define LIN_BYTE_OFFSET_LI1_EvInfoEntry6    279U
#define LIN_BIT_OFFSET_LI1_EvInfoEntry6    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoEntry6    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry6    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry6    7U
#define LIN_BYTE_OFFSET_LI1_SeInfoEntry1    266U
#define LIN_BIT_OFFSET_LI1_SeInfoEntry1    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoEntry1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry1    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry1    2U
#define LIN_BYTE_OFFSET_LI1_SeInfoEntry2    267U
#define LIN_BIT_OFFSET_LI1_SeInfoEntry2    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoEntry2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry2    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry2    3U
#define LIN_BYTE_OFFSET_LI1_SeInfoEntry3    268U
#define LIN_BIT_OFFSET_LI1_SeInfoEntry3    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoEntry3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry3    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry3    4U
#define LIN_BYTE_OFFSET_LI1_SeInfoEntry4    269U
#define LIN_BIT_OFFSET_LI1_SeInfoEntry4    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoEntry4    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry4    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry4    5U
#define LIN_BYTE_OFFSET_LI1_SeInfoEntry5    270U
#define LIN_BIT_OFFSET_LI1_SeInfoEntry5    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoEntry5    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry5    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry5    6U
#define LIN_BYTE_OFFSET_LI1_SeInfoEntry6    271U
#define LIN_BIT_OFFSET_LI1_SeInfoEntry6    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoEntry6    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry6    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry6    7U
#define LIN_BYTE_OFFSET_LI1_EvInfoPageNumber    273U
#define LIN_BIT_OFFSET_LI1_EvInfoPageNumber    0U
#define LIN_SIGNAL_SIZE_LI1_EvInfoPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoPageNumber    40U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoPageNumber    1U
#define LIN_BYTE_OFFSET_LI1_SeInfoPageNumber    265U
#define LIN_BIT_OFFSET_LI1_SeInfoPageNumber    0U
#define LIN_SIGNAL_SIZE_LI1_SeInfoPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoPageNumber    39U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoPageNumber    1U
#define LIN_BYTE_OFFSET_LI1_CaVersion    256U
#define LIN_BIT_OFFSET_LI1_CaVersion    0U
#define LIN_SIGNAL_SIZE_LI1_CaVersion    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaVersion    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaVersion    0U
#define LIN_BYTE_OFFSET_LI1_CaResponseError    257U
#define LIN_BIT_OFFSET_LI1_CaResponseError    0U
#define LIN_SIGNAL_SIZE_LI1_CaResponseError    1U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaResponseError    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaResponseError    1U
#define LIN_BYTE_OFFSET_LI1_CaMaxVoltage    258U
#define LIN_BIT_OFFSET_LI1_CaMaxVoltage    0U
#define LIN_SIGNAL_SIZE_LI1_CaMaxVoltage    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaMaxVoltage    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaMaxVoltage    2U
#define LIN_BYTE_OFFSET_LI1_CaMaxCurrentL1    260U
#define LIN_BIT_OFFSET_LI1_CaMaxCurrentL1    0U
#define LIN_SIGNAL_SIZE_LI1_CaMaxCurrentL1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL1    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL1    3U
#define LIN_BYTE_OFFSET_LI1_CaMaxCurrentL2    261U
#define LIN_BIT_OFFSET_LI1_CaMaxCurrentL2    0U
#define LIN_SIGNAL_SIZE_LI1_CaMaxCurrentL2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL2    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL2    4U
#define LIN_BYTE_OFFSET_LI1_CaMaxCurrentL3    262U
#define LIN_BIT_OFFSET_LI1_CaMaxCurrentL3    0U
#define LIN_SIGNAL_SIZE_LI1_CaMaxCurrentL3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL3    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL3    5U
#define LIN_BYTE_OFFSET_LI1_CaMaxCurrentN    263U
#define LIN_BIT_OFFSET_LI1_CaMaxCurrentN    0U
#define LIN_SIGNAL_SIZE_LI1_CaMaxCurrentN    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentN    38U
#define LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentN    6U
#define LIN_BYTE_OFFSET_LI1_StErrorPageNumber    281U
#define LIN_BIT_OFFSET_LI1_StErrorPageNumber    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorPageNumber    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorPageNumber    1U
#define LIN_BYTE_OFFSET_LI1_StErrorCode1    282U
#define LIN_BIT_OFFSET_LI1_StErrorCode1    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorCode1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode1    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorCode1    2U
#define LIN_BYTE_OFFSET_LI1_StErrorCode2    283U
#define LIN_BIT_OFFSET_LI1_StErrorCode2    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorCode2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode2    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorCode2    3U
#define LIN_BYTE_OFFSET_LI1_StErrorCode3    284U
#define LIN_BIT_OFFSET_LI1_StErrorCode3    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorCode3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode3    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorCode3    4U
#define LIN_BYTE_OFFSET_LI1_StErrorCode4    285U
#define LIN_BIT_OFFSET_LI1_StErrorCode4    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorCode4    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode4    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorCode4    5U
#define LIN_BYTE_OFFSET_LI1_StErrorCode5    286U
#define LIN_BIT_OFFSET_LI1_StErrorCode5    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorCode5    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode5    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorCode5    6U
#define LIN_BYTE_OFFSET_LI1_StErrorCode6    287U
#define LIN_BIT_OFFSET_LI1_StErrorCode6    0U
#define LIN_SIGNAL_SIZE_LI1_StErrorCode6    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode6    41U
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorCode6    7U
#define LIN_BYTE_OFFSET_LI1_EvErrorPageNumber    289U
#define LIN_BIT_OFFSET_LI1_EvErrorPageNumber    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorPageNumber    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorPageNumber    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorPageNumber    1U
#define LIN_BYTE_OFFSET_LI1_EvErrorCode1    290U
#define LIN_BIT_OFFSET_LI1_EvErrorCode1    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorCode1    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode1    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode1    2U
#define LIN_BYTE_OFFSET_LI1_EvErrorCode2    291U
#define LIN_BIT_OFFSET_LI1_EvErrorCode2    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorCode2    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode2    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode2    3U
#define LIN_BYTE_OFFSET_LI1_EvErrorCode3    292U
#define LIN_BIT_OFFSET_LI1_EvErrorCode3    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorCode3    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode3    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode3    4U
#define LIN_BYTE_OFFSET_LI1_EvErrorCode4    293U
#define LIN_BIT_OFFSET_LI1_EvErrorCode4    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorCode4    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode4    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode4    5U
#define LIN_BYTE_OFFSET_LI1_EvErrorCode5    294U
#define LIN_BIT_OFFSET_LI1_EvErrorCode5    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorCode5    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode5    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode5    6U
#define LIN_BYTE_OFFSET_LI1_EvErrorCode6    295U
#define LIN_BIT_OFFSET_LI1_EvErrorCode6    0U
#define LIN_SIGNAL_SIZE_LI1_EvErrorCode6    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode6    42U
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode6    7U
#define LIN_BYTE_OFFSET_LI1_SeIDPage    304U
#define LIN_BIT_OFFSET_LI1_SeIDPage    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDPage    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDPage    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDPage    0U
#define LIN_BYTE_OFFSET_LI1_SeIDByteA    305U
#define LIN_BIT_OFFSET_LI1_SeIDByteA    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteA    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteA    1U
#define LIN_BYTE_OFFSET_LI1_SeIDByteB    306U
#define LIN_BIT_OFFSET_LI1_SeIDByteB    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteB    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteB    2U
#define LIN_BYTE_OFFSET_LI1_SeIDByteC    307U
#define LIN_BIT_OFFSET_LI1_SeIDByteC    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteC    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteC    3U
#define LIN_BYTE_OFFSET_LI1_SeIDByteD    308U
#define LIN_BIT_OFFSET_LI1_SeIDByteD    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteD    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteD    4U
#define LIN_BYTE_OFFSET_LI1_SeIDByteE    309U
#define LIN_BIT_OFFSET_LI1_SeIDByteE    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteE    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteE    5U
#define LIN_BYTE_OFFSET_LI1_SeIDByteF    310U
#define LIN_BIT_OFFSET_LI1_SeIDByteF    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteF    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteF    6U
#define LIN_BYTE_OFFSET_LI1_SeIDByteG    311U
#define LIN_BIT_OFFSET_LI1_SeIDByteG    0U
#define LIN_SIGNAL_SIZE_LI1_SeIDByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteG    44U
#define LIN_FLAG_BIT_OFFSET_LI1_SeIDByteG    7U
#define LIN_BYTE_OFFSET_LI1_EvIDPage    296U
#define LIN_BIT_OFFSET_LI1_EvIDPage    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDPage    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDPage    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDPage    0U
#define LIN_BYTE_OFFSET_LI1_EvIDByteA    297U
#define LIN_BIT_OFFSET_LI1_EvIDByteA    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteA    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteA    1U
#define LIN_BYTE_OFFSET_LI1_EvIDByteB    298U
#define LIN_BIT_OFFSET_LI1_EvIDByteB    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteB    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteB    2U
#define LIN_BYTE_OFFSET_LI1_EvIDByteC    299U
#define LIN_BIT_OFFSET_LI1_EvIDByteC    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteC    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteC    3U
#define LIN_BYTE_OFFSET_LI1_EvIDByteD    300U
#define LIN_BIT_OFFSET_LI1_EvIDByteD    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteD    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteD    4U
#define LIN_BYTE_OFFSET_LI1_EvIDByteE    301U
#define LIN_BIT_OFFSET_LI1_EvIDByteE    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteE    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteE    5U
#define LIN_BYTE_OFFSET_LI1_EvIDByteF    302U
#define LIN_BIT_OFFSET_LI1_EvIDByteF    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteF    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteF    6U
#define LIN_BYTE_OFFSET_LI1_EvIDByteG    303U
#define LIN_BIT_OFFSET_LI1_EvIDByteG    0U
#define LIN_SIGNAL_SIZE_LI1_EvIDByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteG    43U
#define LIN_FLAG_BIT_OFFSET_LI1_EvIDByteG    7U
#define LIN_BYTE_OFFSET_LI1_EvGridCodeStatus    312U
#define LIN_BIT_OFFSET_LI1_EvGridCodeStatus    1U
#define LIN_SIGNAL_SIZE_LI1_EvGridCodeStatus    15U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatus    45U
#define LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatus    1U
#define LIN_BYTE_OFFSET_LI1_EvGridCodeStatusMod    312U
#define LIN_BIT_OFFSET_LI1_EvGridCodeStatusMod    0U
#define LIN_SIGNAL_SIZE_LI1_EvGridCodeStatusMod    1U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatusMod    45U
#define LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatusMod    0U
#define LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail    316U
#define LIN_BIT_OFFSET_LI1_EvPwrCtrlUnitsAvail    0U
#define LIN_SIGNAL_SIZE_LI1_EvPwrCtrlUnitsAvail    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail    45U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlUnitsAvail    4U
#define LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail    318U
#define LIN_BIT_OFFSET_LI1_EvPwrCtrlModesAvail    0U
#define LIN_SIGNAL_SIZE_LI1_EvPwrCtrlModesAvail    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail    45U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModesAvail    5U
#define LIN_BYTE_OFFSET_LI1_EvPwrCtrlModeAck    315U
#define LIN_BIT_OFFSET_LI1_EvPwrCtrlModeAck    0U
#define LIN_SIGNAL_SIZE_LI1_EvPwrCtrlModeAck    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModeAck    45U
#define LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModeAck    3U
#define LIN_BYTE_OFFSET_LI1_EvInverterState    314U
#define LIN_BIT_OFFSET_LI1_EvInverterState    0U
#define LIN_SIGNAL_SIZE_LI1_EvInverterState    4U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInverterState    45U
#define LIN_FLAG_BIT_OFFSET_LI1_EvInverterState    2U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteA    329U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteA    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteA    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteA    1U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteB    330U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteB    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteB    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteB    2U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteC    331U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteC    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteC    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteC    3U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteD    332U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteD    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteD    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteD    4U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteE    333U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteE    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteE    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteE    5U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteF    334U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteF    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteF    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteF    6U
#define LIN_BYTE_OFFSET_LI1_EvJ3072ByteG    335U
#define LIN_BIT_OFFSET_LI1_EvJ3072ByteG    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072ByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteG    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteG    7U
#define LIN_BYTE_OFFSET_LI1_EvJ3072Page    328U
#define LIN_BIT_OFFSET_LI1_EvJ3072Page    0U
#define LIN_SIGNAL_SIZE_LI1_EvJ3072Page    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072Page    47U
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072Page    0U
#define LIN_BYTE_OFFSET_LI1_SeGridCodeRequest    320U
#define LIN_BIT_OFFSET_LI1_SeGridCodeRequest    1U
#define LIN_SIGNAL_SIZE_LI1_SeGridCodeRequest    15U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeGridCodeRequest    46U
#define LIN_FLAG_BIT_OFFSET_LI1_SeGridCodeRequest    0U
#define LIN_BYTE_OFFSET_LI1_SePwrCtrlMode    323U
#define LIN_BIT_OFFSET_LI1_SePwrCtrlMode    0U
#define LIN_SIGNAL_SIZE_LI1_SePwrCtrlMode    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlMode    46U
#define LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlMode    2U
#define LIN_BYTE_OFFSET_LI1_SePwrCtrlAuth    324U
#define LIN_BIT_OFFSET_LI1_SePwrCtrlAuth    4U
#define LIN_SIGNAL_SIZE_LI1_SePwrCtrlAuth    4U
#define LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlAuth    46U
#define LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlAuth    4U
#define LIN_BYTE_OFFSET_LI1_SeInverterRequest    322U
#define LIN_BIT_OFFSET_LI1_SeInverterRequest    0U
#define LIN_SIGNAL_SIZE_LI1_SeInverterRequest    4U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInverterRequest    46U
#define LIN_FLAG_BIT_OFFSET_LI1_SeInverterRequest    1U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteA    337U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteA    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteA    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteA    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteA    1U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteB    338U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteB    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteB    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteB    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteB    2U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteC    339U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteC    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteC    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteC    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteC    3U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteD    340U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteD    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteD    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteD    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteD    4U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteE    341U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteE    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteE    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteE    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteE    5U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteF    342U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteF    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteF    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteF    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteF    6U
#define LIN_BYTE_OFFSET_LI1_SeJ3072ByteG    343U
#define LIN_BIT_OFFSET_LI1_SeJ3072ByteG    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072ByteG    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteG    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteG    7U
#define LIN_BYTE_OFFSET_LI1_SeJ3072Page    336U
#define LIN_BIT_OFFSET_LI1_SeJ3072Page    0U
#define LIN_SIGNAL_SIZE_LI1_SeJ3072Page    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072Page    48U
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072Page    0U
#define LIN_BYTE_OFFSET_LI1_SePwrCtrlUnits    324U
#define LIN_BIT_OFFSET_LI1_SePwrCtrlUnits    0U
#define LIN_SIGNAL_SIZE_LI1_SePwrCtrlUnits    4U
#define LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlUnits    46U
#define LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlUnits    3U
#define LIN_BYTE_OFFSET_LI1_SeTargets1ElementA    344U
#define LIN_BIT_OFFSET_LI1_SeTargets1ElementA    0U
#define LIN_SIGNAL_SIZE_LI1_SeTargets1ElementA    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementA    49U
#define LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementA    0U
#define LIN_BYTE_OFFSET_LI1_SeTargets1ElementB    346U
#define LIN_BIT_OFFSET_LI1_SeTargets1ElementB    0U
#define LIN_SIGNAL_SIZE_LI1_SeTargets1ElementB    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementB    49U
#define LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementB    1U
#define LIN_BYTE_OFFSET_LI1_SeTargets1ElementC    348U
#define LIN_BIT_OFFSET_LI1_SeTargets1ElementC    0U
#define LIN_SIGNAL_SIZE_LI1_SeTargets1ElementC    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementC    49U
#define LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementC    2U
#define LIN_BYTE_OFFSET_LI1_SeTargets1ElementD    350U
#define LIN_BIT_OFFSET_LI1_SeTargets1ElementD    0U
#define LIN_SIGNAL_SIZE_LI1_SeTargets1ElementD    16U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementD    49U
#define LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementD    3U
#define LIN_BYTE_OFFSET_LI1_SeTimeStamp    327U
#define LIN_BIT_OFFSET_LI1_SeTimeStamp    0U
#define LIN_SIGNAL_SIZE_LI1_SeTimeStamp    8U
#define LIN_FLAG_BYTE_OFFSET_LI1_SeTimeStamp    46U
#define LIN_FLAG_BIT_OFFSET_LI1_SeTimeStamp    5U



#define LIN_FLAG_BYTE_OFFSET_LI0_SeVersionList             0
#define LIN_FLAG_BIT_OFFSET_LI0_SeVersionList              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvVersionList             2
#define LIN_FLAG_BIT_OFFSET_LI0_EvVersionList              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeStatus             4
#define LIN_FLAG_BIT_OFFSET_LI0_SeStatus              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvStatus             5
#define LIN_FLAG_BIT_OFFSET_LI0_EvStatus              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrents             7
#define LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrents              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltages             8
#define LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltages              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrents             9
#define LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrents              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltages             10
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltages              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltages             11
#define LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltages              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvMaxMinCurrents             12
#define LIN_FLAG_BIT_OFFSET_LI0_EvMaxMinCurrents              0
#define LIN_FLAG_BYTE_OFFSET_LI0_CaProperties             13
#define LIN_FLAG_BIT_OFFSET_LI0_CaProperties              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeInfoList             14
#define LIN_FLAG_BIT_OFFSET_LI0_SeInfoList              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvInfoList             15
#define LIN_FLAG_BIT_OFFSET_LI0_EvInfoList              0
#define LIN_FLAG_BYTE_OFFSET_LI0_StErrorList             16
#define LIN_FLAG_BIT_OFFSET_LI0_StErrorList              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvErrorList             17
#define LIN_FLAG_BIT_OFFSET_LI0_EvErrorList              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvID             18
#define LIN_FLAG_BIT_OFFSET_LI0_EvID              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeID             19
#define LIN_FLAG_BIT_OFFSET_LI0_SeID              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvModeCtrl             20
#define LIN_FLAG_BIT_OFFSET_LI0_EvModeCtrl              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeModeCtrl             21
#define LIN_FLAG_BIT_OFFSET_LI0_SeModeCtrl              0
#define LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072             22
#define LIN_FLAG_BIT_OFFSET_LI0_EvJ3072              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072             23
#define LIN_FLAG_BIT_OFFSET_LI0_SeJ3072              0
#define LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1             24
#define LIN_FLAG_BIT_OFFSET_LI0_SeTargets1              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeVersionList             25
#define LIN_FLAG_BIT_OFFSET_LI1_SeVersionList              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvVersionList             27
#define LIN_FLAG_BIT_OFFSET_LI1_EvVersionList              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeStatus             29
#define LIN_FLAG_BIT_OFFSET_LI1_SeStatus              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvStatus             30
#define LIN_FLAG_BIT_OFFSET_LI1_EvStatus              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrents             32
#define LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrents              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltages             33
#define LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltages              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrents             34
#define LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrents              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltages             35
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltages              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltages             36
#define LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltages              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvMaxMinCurrents             37
#define LIN_FLAG_BIT_OFFSET_LI1_EvMaxMinCurrents              0
#define LIN_FLAG_BYTE_OFFSET_LI1_CaProperties             38
#define LIN_FLAG_BIT_OFFSET_LI1_CaProperties              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeInfoList             39
#define LIN_FLAG_BIT_OFFSET_LI1_SeInfoList              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvInfoList             40
#define LIN_FLAG_BIT_OFFSET_LI1_EvInfoList              0
#define LIN_FLAG_BYTE_OFFSET_LI1_StErrorList             41
#define LIN_FLAG_BIT_OFFSET_LI1_StErrorList              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvErrorList             42
#define LIN_FLAG_BIT_OFFSET_LI1_EvErrorList              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvID             43
#define LIN_FLAG_BIT_OFFSET_LI1_EvID              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeID             44
#define LIN_FLAG_BIT_OFFSET_LI1_SeID              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvModeCtrl             45
#define LIN_FLAG_BIT_OFFSET_LI1_EvModeCtrl              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeModeCtrl             46
#define LIN_FLAG_BIT_OFFSET_LI1_SeModeCtrl              0
#define LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072             47
#define LIN_FLAG_BIT_OFFSET_LI1_EvJ3072              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072             48
#define LIN_FLAG_BIT_OFFSET_LI1_SeJ3072              0
#define LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1             49
#define LIN_FLAG_BIT_OFFSET_LI1_SeTargets1              0


/**********************************************************************/
/***************        Static API Functions        *******************/
/**********************************************************************/
/*
 * the static signal access macros
 */
 
/* static access macros for signal LI0_EvSelectedVersion */
 #define l_u8_rd_LI0_EvSelectedVersion_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvPresentCurrents() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvMaxVoltages() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvMinVoltages() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvMaxMinCurrents() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvInfoList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_EvSelectedVersion_EvErrorList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvSelectedVersion(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvStatus); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMinVoltages); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvInfoList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvErrorList); \
    } \

/* static access macros for signal LI0_EvResponseError */

 #define l_bool_rd_LI0_EvResponseError_EvVersionList() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvResponseError_EvVersionList], \
    LIN_BIT_OFFSET_LI0_EvResponseError_EvVersionList))
#define l_bool_rd_LI0_EvResponseError_EvStatus() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvResponseError_EvStatus], \
    LIN_BIT_OFFSET_LI0_EvResponseError_EvStatus))

#define l_bool_wr_LI0_EvResponseError(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvResponseError_EvVersionList], \
    LIN_BIT_OFFSET_LI0_EvResponseError_EvVersionList)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvResponseError_EvVersionList], \
    LIN_BIT_OFFSET_LI0_EvResponseError_EvVersionList));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvVersionList);}\
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvResponseError_EvStatus], \
    LIN_BIT_OFFSET_LI0_EvResponseError_EvStatus)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvResponseError_EvStatus], \
    LIN_BIT_OFFSET_LI0_EvResponseError_EvStatus));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvStatus);}\
 
/* static access macros for signal LI0_EvStatusVer */
 #define l_u8_rd_LI0_EvStatusVer_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList]) >> 1U) & 0x03U))

#define l_u8_rd_LI0_EvStatusVer_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusVer_EvStatus]) >> 1U) & 0x03U))


#define l_u8_wr_LI0_EvStatusVer(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusVer_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusVer_EvStatus] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvStatus); \
    } \

 
/* static access macros for signal LI0_EvStatusInit */
 #define l_u8_rd_LI0_EvStatusInit_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList]) >> 3U) & 0x03U))

#define l_u8_rd_LI0_EvStatusInit_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusInit_EvStatus]) >> 3U) & 0x03U))


#define l_u8_wr_LI0_EvStatusInit(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusInit_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusInit_EvStatus] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvStatus); \
    } \

 
/* static access macros for signal LI0_EvStatusOp */
 #define l_u8_rd_LI0_EvStatusOp_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList]) >> 5U) & 0x03U))

#define l_u8_rd_LI0_EvStatusOp_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusOp_EvStatus]) >> 5U) & 0x03U))


#define l_u8_wr_LI0_EvStatusOp(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusOp_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvStatusOp_EvStatus] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvStatus); \
    } \

/* static access macros for signal LI0_EvAwake */

 #define l_bool_rd_LI0_EvAwake_EvVersionList() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvAwake_EvVersionList], \
    LIN_BIT_OFFSET_LI0_EvAwake_EvVersionList))
#define l_bool_rd_LI0_EvAwake_EvStatus() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvAwake_EvStatus], \
    LIN_BIT_OFFSET_LI0_EvAwake_EvStatus))

#define l_bool_wr_LI0_EvAwake(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvAwake_EvVersionList], \
    LIN_BIT_OFFSET_LI0_EvAwake_EvVersionList)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvAwake_EvVersionList], \
    LIN_BIT_OFFSET_LI0_EvAwake_EvVersionList));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvVersionList);}\
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvAwake_EvStatus], \
    LIN_BIT_OFFSET_LI0_EvAwake_EvStatus)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvAwake_EvStatus], \
    LIN_BIT_OFFSET_LI0_EvAwake_EvStatus));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvStatus);}\
 
/* static access macros for signal LI0_EvVersionPageNumber */
 #define l_u8_rd_LI0_EvVersionPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvVersionPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvVersionPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvVersionPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvVersionPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvVersionPageNumber); \
    }

 
/* static access macros for signal LI0_EvSupportedVersion1 */
 #define l_u8_rd_LI0_EvSupportedVersion1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvSupportedVersion1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion1); \
    }

 
/* static access macros for signal LI0_EvSupportedVersion2 */
 #define l_u8_rd_LI0_EvSupportedVersion2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvSupportedVersion2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion2); \
    }

 
/* static access macros for signal LI0_EvSupportedVersion3 */
 #define l_u8_rd_LI0_EvSupportedVersion3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvSupportedVersion3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion3); \
    }

 
/* static access macros for signal LI0_EvSupportedVersion4 */
 #define l_u8_rd_LI0_EvSupportedVersion4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion4]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvSupportedVersion4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion4); \
    }

 
/* static access macros for signal LI0_EvSupportedVersion5 */
 #define l_u8_rd_LI0_EvSupportedVersion5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion5]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvSupportedVersion5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvSupportedVersion5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion5); \
    }

 
/* static access macros for signal LI0_EvRequestedCurrentL1 */
 #define l_u8_rd_LI0_EvRequestedCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvRequestedCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL1); \
    }

 
/* static access macros for signal LI0_EvRequestedCurrentL2 */
 #define l_u8_rd_LI0_EvRequestedCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvRequestedCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL2); \
    }

 
/* static access macros for signal LI0_EvRequestedCurrentL3 */
 #define l_u8_rd_LI0_EvRequestedCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvRequestedCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL3); \
    }

 
/* static access macros for signal LI0_EvRequestedCurrentN */
 #define l_u8_rd_LI0_EvRequestedCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvRequestedCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvRequestedCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentN); \
    }

 
/* static access macros for signal LI0_SeSelectedVersion */
 #define l_u8_rd_LI0_SeSelectedVersion_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_SeSelectedVersion_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_SeSelectedVersion_SeNomVoltages() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_SeSelectedVersion_SeMaxCurrents() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_SeSelectedVersion_SeInfoList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList]) >> 0U) & 0xffU))

#define l_u8_rd_LI0_SeSelectedVersion_StErrorList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeSelectedVersion(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeStatus); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeNomVoltages); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeInfoList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_StErrorList); \
    } \

 
/* static access macros for signal LI0_SeStatusVer */
 #define l_u8_rd_LI0_SeStatusVer_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList]) >> 1U) & 0x03U))

#define l_u8_rd_LI0_SeStatusVer_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusVer_SeStatus]) >> 1U) & 0x03U))


#define l_u8_wr_LI0_SeStatusVer(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusVer_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusVer_SeStatus] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeStatus); \
    } \

 
/* static access macros for signal LI0_SeStatusInit */
 #define l_u8_rd_LI0_SeStatusInit_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList]) >> 3U) & 0x03U))

#define l_u8_rd_LI0_SeStatusInit_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusInit_SeStatus]) >> 3U) & 0x03U))


#define l_u8_wr_LI0_SeStatusInit(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusInit_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusInit_SeStatus] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeStatus); \
    } \

 
/* static access macros for signal LI0_SeStatusOp */
 #define l_u8_rd_LI0_SeStatusOp_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList]) >> 5U) & 0x03U))

#define l_u8_rd_LI0_SeStatusOp_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusOp_SeStatus]) >> 5U) & 0x03U))


#define l_u8_wr_LI0_SeStatusOp(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusOp_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeStatusOp_SeStatus] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeStatus); \
    } \

 
/* static access macros for signal LI0_SeVersionPageNumber */
 #define l_u8_rd_LI0_SeVersionPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeVersionPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeVersionPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeVersionPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeVersionPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_SeVersionPageNumber); \
    }

 
/* static access macros for signal LI0_SeSupportedVersion1 */
 #define l_u8_rd_LI0_SeSupportedVersion1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeSupportedVersion1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion1); \
    }

 
/* static access macros for signal LI0_SeSupportedVersion2 */
 #define l_u8_rd_LI0_SeSupportedVersion2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeSupportedVersion2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion2); \
    }

 
/* static access macros for signal LI0_SeSupportedVersion3 */
 #define l_u8_rd_LI0_SeSupportedVersion3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeSupportedVersion3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion3); \
    }

 
/* static access macros for signal LI0_SeSupportedVersion4 */
 #define l_u8_rd_LI0_SeSupportedVersion4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion4]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeSupportedVersion4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion4); \
    }

 
/* static access macros for signal LI0_SeSupportedVersion5 */
 #define l_u8_rd_LI0_SeSupportedVersion5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion5]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeSupportedVersion5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeSupportedVersion5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion5); \
    }

 
/* static access macros for signal LI0_SeAvailableCurrentL1 */
 #define l_u8_rd_LI0_SeAvailableCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeAvailableCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL1); \
    }

 
/* static access macros for signal LI0_SeAvailableCurrentL2 */
 #define l_u8_rd_LI0_SeAvailableCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeAvailableCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL2); \
    }

 
/* static access macros for signal LI0_SeAvailableCurrentL3 */
 #define l_u8_rd_LI0_SeAvailableCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeAvailableCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL3); \
    }

 
/* static access macros for signal LI0_SeAvailableCurrentN */
 #define l_u8_rd_LI0_SeAvailableCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeAvailableCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeAvailableCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentN); \
    }

 
/* static access macros for signal LI0_EvPresentCurrentL1 */
 #define l_u8_rd_LI0_EvPresentCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvPresentCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL1); \
    }

 
/* static access macros for signal LI0_EvPresentCurrentL2 */
 #define l_u8_rd_LI0_EvPresentCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvPresentCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL2); \
    }

 
/* static access macros for signal LI0_EvPresentCurrentL3 */
 #define l_u8_rd_LI0_EvPresentCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvPresentCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL3); \
    }

 
/* static access macros for signal LI0_EvPresentCurrentN */
 #define l_u8_rd_LI0_EvPresentCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvPresentCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPresentCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentN); \
    }

 
/* static access macros for signal LI0_SeNomVoltageL1N */
 #define l_u16_rd_LI0_SeNomVoltageL1N() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_SeNomVoltageL1N(A) \
    { \
    buffer_backup_data[1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N]; \
    lin_frame_updating_flag_tbl[LI0_SeNomVoltages] |= (1U << 1); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[1U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeNomVoltages] |= (1U << (1 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageL1N + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeNomVoltages] &= (~(0x03 << 1)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageL1N); \
    }

 
/* static access macros for signal LI0_SeNomVoltageLL */
 #define l_u16_rd_LI0_SeNomVoltageLL() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_SeNomVoltageLL(A) \
    { \
    buffer_backup_data[3U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL]; \
    lin_frame_updating_flag_tbl[LI0_SeNomVoltages] |= (1U << 3); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[3U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeNomVoltages] |= (1U << (3 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeNomVoltageLL + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeNomVoltages] &= (~(0x03 << 3)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageLL); \
    }

 
/* static access macros for signal LI0_SeFrequency */
 #define l_u8_rd_LI0_SeFrequency() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeFrequency]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeFrequency(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeFrequency] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeFrequency] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeFrequency],\
         LIN_FLAG_BIT_OFFSET_LI0_SeFrequency); \
    }

 
/* static access macros for signal LI0_SeMaxCurrentL1 */
 #define l_u8_rd_LI0_SeMaxCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeMaxCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL1); \
    }

 
/* static access macros for signal LI0_SeMaxCurrentL2 */
 #define l_u8_rd_LI0_SeMaxCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeMaxCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL2); \
    }

 
/* static access macros for signal LI0_SeMaxCurrentL3 */
 #define l_u8_rd_LI0_SeMaxCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeMaxCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL3); \
    }

 
/* static access macros for signal LI0_SeMaxCurrentN */
 #define l_u8_rd_LI0_SeMaxCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeMaxCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeMaxCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentN); \
    }

 
/* static access macros for signal LI0_SeConnectionType */
 #define l_u8_rd_LI0_SeConnectionType() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeConnectionType]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeConnectionType(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeConnectionType] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeConnectionType] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI0_SeConnectionType); \
    }

 
/* static access macros for signal LI0_EvMaxVoltageL1N */
 #define l_u16_rd_LI0_EvMaxVoltageL1N() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_EvMaxVoltageL1N(A) \
    { \
    buffer_backup_data[1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N]; \
    lin_frame_updating_flag_tbl[LI0_EvMaxVoltages] |= (1U << 1); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[1U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvMaxVoltages] |= (1U << (1 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageL1N + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvMaxVoltages] &= (~(0x03 << 1)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageL1N); \
    }

 
/* static access macros for signal LI0_EvMaxVoltageLL */
 #define l_u16_rd_LI0_EvMaxVoltageLL() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_EvMaxVoltageLL(A) \
    { \
    buffer_backup_data[3U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL]; \
    lin_frame_updating_flag_tbl[LI0_EvMaxVoltages] |= (1U << 3); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[3U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvMaxVoltages] |= (1U << (3 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxVoltageLL + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvMaxVoltages] &= (~(0x03 << 3)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageLL); \
    }

 
/* static access macros for signal LI0_EvFrequencies */
 #define l_u8_rd_LI0_EvFrequencies() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvFrequencies]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvFrequencies(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvFrequencies] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvFrequencies] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvFrequencies],\
         LIN_FLAG_BIT_OFFSET_LI0_EvFrequencies); \
    }

 
/* static access macros for signal LI0_EvMinVoltageL1N */
 #define l_u16_rd_LI0_EvMinVoltageL1N() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_EvMinVoltageL1N(A) \
    { \
    buffer_backup_data[1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N]; \
    lin_frame_updating_flag_tbl[LI0_EvMinVoltages] |= (1U << 1); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[1U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvMinVoltages] |= (1U << (1 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageL1N + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvMinVoltages] &= (~(0x03 << 1)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageL1N); \
    }

 
/* static access macros for signal LI0_EvMinVoltageLL */
 #define l_u16_rd_LI0_EvMinVoltageLL() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_EvMinVoltageLL(A) \
    { \
    buffer_backup_data[3U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL]; \
    lin_frame_updating_flag_tbl[LI0_EvMinVoltages] |= (1U << 3); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[3U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvMinVoltages] |= (1U << (3 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinVoltageLL + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvMinVoltages] &= (~(0x03 << 3)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageLL); \
    }

 
/* static access macros for signal LI0_EvConnectionType */
 #define l_u8_rd_LI0_EvConnectionType() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvConnectionType]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvConnectionType(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvConnectionType] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvConnectionType] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI0_EvConnectionType); \
    }

 
/* static access macros for signal LI0_EvMaxCurrentL1 */
 #define l_u8_rd_LI0_EvMaxCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMaxCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL1); \
    }

 
/* static access macros for signal LI0_EvMaxCurrentL2 */
 #define l_u8_rd_LI0_EvMaxCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMaxCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL2); \
    }

 
/* static access macros for signal LI0_EvMaxCurrentL3 */
 #define l_u8_rd_LI0_EvMaxCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMaxCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL3); \
    }

 
/* static access macros for signal LI0_EvMaxCurrentN */
 #define l_u8_rd_LI0_EvMaxCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMaxCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMaxCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentN); \
    }

 
/* static access macros for signal LI0_EvMinCurrentL1 */
 #define l_u8_rd_LI0_EvMinCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMinCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL1); \
    }

 
/* static access macros for signal LI0_EvMinCurrentL2 */
 #define l_u8_rd_LI0_EvMinCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMinCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL2); \
    }

 
/* static access macros for signal LI0_EvMinCurrentL3 */
 #define l_u8_rd_LI0_EvMinCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvMinCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvMinCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL3); \
    }

 
/* static access macros for signal LI0_EvInfoEntry1 */
 #define l_u8_rd_LI0_EvInfoEntry1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoEntry1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry1); \
    }

 
/* static access macros for signal LI0_EvInfoEntry2 */
 #define l_u8_rd_LI0_EvInfoEntry2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoEntry2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry2); \
    }

 
/* static access macros for signal LI0_EvInfoEntry3 */
 #define l_u8_rd_LI0_EvInfoEntry3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoEntry3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry3); \
    }

 
/* static access macros for signal LI0_EvInfoEntry4 */
 #define l_u8_rd_LI0_EvInfoEntry4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry4]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoEntry4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry4); \
    }

 
/* static access macros for signal LI0_EvInfoEntry5 */
 #define l_u8_rd_LI0_EvInfoEntry5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry5]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoEntry5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry5); \
    }

 
/* static access macros for signal LI0_EvInfoEntry6 */
 #define l_u8_rd_LI0_EvInfoEntry6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry6]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoEntry6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoEntry6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry6); \
    }

 
/* static access macros for signal LI0_SeInfoEntry1 */
 #define l_u8_rd_LI0_SeInfoEntry1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoEntry1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry1); \
    }

 
/* static access macros for signal LI0_SeInfoEntry2 */
 #define l_u8_rd_LI0_SeInfoEntry2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoEntry2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry2); \
    }

 
/* static access macros for signal LI0_SeInfoEntry3 */
 #define l_u8_rd_LI0_SeInfoEntry3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoEntry3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry3); \
    }

 
/* static access macros for signal LI0_SeInfoEntry4 */
 #define l_u8_rd_LI0_SeInfoEntry4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry4]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoEntry4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry4); \
    }

 
/* static access macros for signal LI0_SeInfoEntry5 */
 #define l_u8_rd_LI0_SeInfoEntry5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry5]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoEntry5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry5); \
    }

 
/* static access macros for signal LI0_SeInfoEntry6 */
 #define l_u8_rd_LI0_SeInfoEntry6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry6]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoEntry6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoEntry6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry6); \
    }

 
/* static access macros for signal LI0_EvInfoPageNumber */
 #define l_u8_rd_LI0_EvInfoPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvInfoPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInfoPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoPageNumber); \
    }

 
/* static access macros for signal LI0_SeInfoPageNumber */
 #define l_u8_rd_LI0_SeInfoPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeInfoPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInfoPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoPageNumber); \
    }

 
/* static access macros for signal LI0_CaVersion */
 #define l_u8_rd_LI0_CaVersion() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaVersion]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_CaVersion(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaVersion] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaVersion] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaVersion],\
         LIN_FLAG_BIT_OFFSET_LI0_CaVersion); \
    }

/* static access macros for signal LI0_CaResponseError */

 #define l_bool_rd_LI0_CaResponseError() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaResponseError], \
    LIN_BIT_OFFSET_LI0_CaResponseError))

#define l_bool_wr_LI0_CaResponseError(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaResponseError], \
    LIN_BIT_OFFSET_LI0_CaResponseError)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaResponseError], \
    LIN_BIT_OFFSET_LI0_CaResponseError));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaResponseError],\
         LIN_FLAG_BIT_OFFSET_LI0_CaResponseError);} 
/* static access macros for signal LI0_CaMaxVoltage */
 #define l_u16_rd_LI0_CaMaxVoltage() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_CaMaxVoltage(A) \
    { \
    buffer_backup_data[2U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage]; \
    lin_frame_updating_flag_tbl[LI0_CaProperties] |= (1U << 2); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[2U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage + 1U]; \
    lin_frame_updating_flag_tbl[LI0_CaProperties] |= (1U << (2 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxVoltage + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_CaProperties] &= (~(0x03 << 2)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxVoltage],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxVoltage); \
    }

 
/* static access macros for signal LI0_CaMaxCurrentL1 */
 #define l_u8_rd_LI0_CaMaxCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_CaMaxCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL1); \
    }

 
/* static access macros for signal LI0_CaMaxCurrentL2 */
 #define l_u8_rd_LI0_CaMaxCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_CaMaxCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL2); \
    }

 
/* static access macros for signal LI0_CaMaxCurrentL3 */
 #define l_u8_rd_LI0_CaMaxCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_CaMaxCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL3); \
    }

 
/* static access macros for signal LI0_CaMaxCurrentN */
 #define l_u8_rd_LI0_CaMaxCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_CaMaxCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_CaMaxCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentN); \
    }

 
/* static access macros for signal LI0_StErrorPageNumber */
 #define l_u8_rd_LI0_StErrorPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorPageNumber); \
    }

 
/* static access macros for signal LI0_StErrorCode1 */
 #define l_u8_rd_LI0_StErrorCode1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorCode1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode1); \
    }

 
/* static access macros for signal LI0_StErrorCode2 */
 #define l_u8_rd_LI0_StErrorCode2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorCode2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode2); \
    }

 
/* static access macros for signal LI0_StErrorCode3 */
 #define l_u8_rd_LI0_StErrorCode3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorCode3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode3); \
    }

 
/* static access macros for signal LI0_StErrorCode4 */
 #define l_u8_rd_LI0_StErrorCode4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode4]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorCode4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode4); \
    }

 
/* static access macros for signal LI0_StErrorCode5 */
 #define l_u8_rd_LI0_StErrorCode5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode5]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorCode5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode5); \
    }

 
/* static access macros for signal LI0_StErrorCode6 */
 #define l_u8_rd_LI0_StErrorCode6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode6]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_StErrorCode6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_StErrorCode6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode6); \
    }

 
/* static access macros for signal LI0_EvErrorPageNumber */
 #define l_u8_rd_LI0_EvErrorPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorPageNumber); \
    }

 
/* static access macros for signal LI0_EvErrorCode1 */
 #define l_u8_rd_LI0_EvErrorCode1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode1]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorCode1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode1); \
    }

 
/* static access macros for signal LI0_EvErrorCode2 */
 #define l_u8_rd_LI0_EvErrorCode2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode2]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorCode2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode2); \
    }

 
/* static access macros for signal LI0_EvErrorCode3 */
 #define l_u8_rd_LI0_EvErrorCode3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode3]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorCode3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode3); \
    }

 
/* static access macros for signal LI0_EvErrorCode4 */
 #define l_u8_rd_LI0_EvErrorCode4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode4]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorCode4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode4); \
    }

 
/* static access macros for signal LI0_EvErrorCode5 */
 #define l_u8_rd_LI0_EvErrorCode5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode5]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorCode5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode5); \
    }

 
/* static access macros for signal LI0_EvErrorCode6 */
 #define l_u8_rd_LI0_EvErrorCode6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode6]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvErrorCode6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvErrorCode6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode6); \
    }

 
/* static access macros for signal LI0_SeIDPage */
 #define l_u8_rd_LI0_SeIDPage() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDPage]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDPage(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDPage] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDPage] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDPage],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDPage); \
    }

 
/* static access macros for signal LI0_SeIDByteA */
 #define l_u8_rd_LI0_SeIDByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteA); \
    }

 
/* static access macros for signal LI0_SeIDByteB */
 #define l_u8_rd_LI0_SeIDByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteB); \
    }

 
/* static access macros for signal LI0_SeIDByteC */
 #define l_u8_rd_LI0_SeIDByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteC); \
    }

 
/* static access macros for signal LI0_SeIDByteD */
 #define l_u8_rd_LI0_SeIDByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteD); \
    }

 
/* static access macros for signal LI0_SeIDByteE */
 #define l_u8_rd_LI0_SeIDByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteE); \
    }

 
/* static access macros for signal LI0_SeIDByteF */
 #define l_u8_rd_LI0_SeIDByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteF); \
    }

 
/* static access macros for signal LI0_SeIDByteG */
 #define l_u8_rd_LI0_SeIDByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeIDByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeIDByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteG); \
    }

 
/* static access macros for signal LI0_EvIDPage */
 #define l_u8_rd_LI0_EvIDPage() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDPage]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDPage(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDPage] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDPage] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDPage],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDPage); \
    }

 
/* static access macros for signal LI0_EvIDByteA */
 #define l_u8_rd_LI0_EvIDByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteA); \
    }

 
/* static access macros for signal LI0_EvIDByteB */
 #define l_u8_rd_LI0_EvIDByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteB); \
    }

 
/* static access macros for signal LI0_EvIDByteC */
 #define l_u8_rd_LI0_EvIDByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteC); \
    }

 
/* static access macros for signal LI0_EvIDByteD */
 #define l_u8_rd_LI0_EvIDByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteD); \
    }

 
/* static access macros for signal LI0_EvIDByteE */
 #define l_u8_rd_LI0_EvIDByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteE); \
    }

 
/* static access macros for signal LI0_EvIDByteF */
 #define l_u8_rd_LI0_EvIDByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteF); \
    }

 
/* static access macros for signal LI0_EvIDByteG */
 #define l_u8_rd_LI0_EvIDByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvIDByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvIDByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteG); \
    }

 
/* static access macros for signal LI0_EvGridCodeStatus */
 #define l_u16_rd_LI0_EvGridCodeStatus() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus + 1U] << 8U)) >> 1U) & 0x7fffU))


#define l_u16_wr_LI0_EvGridCodeStatus(A) \
    { \
    buffer_backup_data[0U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus]; \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] |= (1U << 0); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus] & 0x01U) | \
    (((A) << 1U) & 0xfeU)); \
    buffer_backup_data[0U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] |= (1U << (0 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatus + 1U] & 0x00U) | \
    (((A) >> 7U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] &= (~(0x03 << 0)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatus); \
    }

/* static access macros for signal LI0_EvGridCodeStatusMod */

 #define l_bool_rd_LI0_EvGridCodeStatusMod() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatusMod], \
    LIN_BIT_OFFSET_LI0_EvGridCodeStatusMod))

#define l_bool_wr_LI0_EvGridCodeStatusMod(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatusMod], \
    LIN_BIT_OFFSET_LI0_EvGridCodeStatusMod)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvGridCodeStatusMod], \
    LIN_BIT_OFFSET_LI0_EvGridCodeStatusMod));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatusMod],\
         LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatusMod);} 
/* static access macros for signal LI0_EvPwrCtrlUnitsAvail */
 #define l_u16_rd_LI0_EvPwrCtrlUnitsAvail() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_EvPwrCtrlUnitsAvail(A) \
    { \
    buffer_backup_data[4U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail]; \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] |= (1U << 4); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[4U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] |= (1U << (4 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] &= (~(0x03 << 4)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlUnitsAvail); \
    }

 
/* static access macros for signal LI0_EvPwrCtrlModesAvail */
 #define l_u16_rd_LI0_EvPwrCtrlModesAvail() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_EvPwrCtrlModesAvail(A) \
    { \
    buffer_backup_data[6U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail]; \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] |= (1U << 6); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[6U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail + 1U]; \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] |= (1U << (6 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_EvModeCtrl] &= (~(0x03 << 6)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModesAvail); \
    }

 
/* static access macros for signal LI0_EvPwrCtrlModeAck */
 #define l_u8_rd_LI0_EvPwrCtrlModeAck() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModeAck]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvPwrCtrlModeAck(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModeAck] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvPwrCtrlModeAck] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModeAck],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModeAck); \
    }

 
/* static access macros for signal LI0_EvInverterState */
 #define l_u8_rd_LI0_EvInverterState() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInverterState]) >> 0U) & 0x0fU))


#define l_u8_wr_LI0_EvInverterState(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInverterState] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvInverterState] & 0xf0U) | \
    (((A) << 0U) & 0x0fU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInverterState],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInverterState); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteA */
 #define l_u8_rd_LI0_EvJ3072ByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteA); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteB */
 #define l_u8_rd_LI0_EvJ3072ByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteB); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteC */
 #define l_u8_rd_LI0_EvJ3072ByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteC); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteD */
 #define l_u8_rd_LI0_EvJ3072ByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteD); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteE */
 #define l_u8_rd_LI0_EvJ3072ByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteE); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteF */
 #define l_u8_rd_LI0_EvJ3072ByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteF); \
    }

 
/* static access macros for signal LI0_EvJ3072ByteG */
 #define l_u8_rd_LI0_EvJ3072ByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072ByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072ByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteG); \
    }

 
/* static access macros for signal LI0_EvJ3072Page */
 #define l_u8_rd_LI0_EvJ3072Page() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072Page]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_EvJ3072Page(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072Page] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_EvJ3072Page] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072Page); \
    }

 
/* static access macros for signal LI0_SeGridCodeRequest */
 #define l_u16_rd_LI0_SeGridCodeRequest() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest + 1U] << 8U)) >> 1U) & 0x7fffU))


#define l_u16_wr_LI0_SeGridCodeRequest(A) \
    { \
    buffer_backup_data[0U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest]; \
    lin_frame_updating_flag_tbl[LI0_SeModeCtrl] |= (1U << 0); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest] & 0x01U) | \
    (((A) << 1U) & 0xfeU)); \
    buffer_backup_data[0U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeModeCtrl] |= (1U << (0 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeGridCodeRequest + 1U] & 0x00U) | \
    (((A) >> 7U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeModeCtrl] &= (~(0x03 << 0)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeGridCodeRequest],\
         LIN_FLAG_BIT_OFFSET_LI0_SeGridCodeRequest); \
    }

 
/* static access macros for signal LI0_SePwrCtrlMode */
 #define l_u8_rd_LI0_SePwrCtrlMode() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlMode]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SePwrCtrlMode(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlMode] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlMode] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlMode],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlMode); \
    }

 
/* static access macros for signal LI0_SePwrCtrlAuth */
 #define l_u8_rd_LI0_SePwrCtrlAuth() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlAuth]) >> 4U) & 0x0fU))


#define l_u8_wr_LI0_SePwrCtrlAuth(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlAuth] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlAuth] & 0x0fU) | \
    (((A) << 4U) & 0xf0U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlAuth],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlAuth); \
    }

 
/* static access macros for signal LI0_SeInverterRequest */
 #define l_u8_rd_LI0_SeInverterRequest() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInverterRequest]) >> 0U) & 0x0fU))


#define l_u8_wr_LI0_SeInverterRequest(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInverterRequest] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeInverterRequest] & 0xf0U) | \
    (((A) << 0U) & 0x0fU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInverterRequest],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInverterRequest); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteA */
 #define l_u8_rd_LI0_SeJ3072ByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteA); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteB */
 #define l_u8_rd_LI0_SeJ3072ByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteB); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteC */
 #define l_u8_rd_LI0_SeJ3072ByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteC); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteD */
 #define l_u8_rd_LI0_SeJ3072ByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteD); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteE */
 #define l_u8_rd_LI0_SeJ3072ByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteE); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteF */
 #define l_u8_rd_LI0_SeJ3072ByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteF); \
    }

 
/* static access macros for signal LI0_SeJ3072ByteG */
 #define l_u8_rd_LI0_SeJ3072ByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072ByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072ByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteG); \
    }

 
/* static access macros for signal LI0_SeJ3072Page */
 #define l_u8_rd_LI0_SeJ3072Page() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072Page]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeJ3072Page(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072Page] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeJ3072Page] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072Page); \
    }

 
/* static access macros for signal LI0_SePwrCtrlUnits */
 #define l_u8_rd_LI0_SePwrCtrlUnits() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlUnits]) >> 0U) & 0x0fU))


#define l_u8_wr_LI0_SePwrCtrlUnits(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlUnits] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SePwrCtrlUnits] & 0xf0U) | \
    (((A) << 0U) & 0x0fU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlUnits],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlUnits); \
    }

 
/* static access macros for signal LI0_SeTargets1ElementA */
 #define l_u16_rd_LI0_SeTargets1ElementA() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_SeTargets1ElementA(A) \
    { \
    buffer_backup_data[0U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << 0); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[0U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << (0 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementA + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] &= (~(0x03 << 0)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementA); \
    }

 
/* static access macros for signal LI0_SeTargets1ElementB */
 #define l_u16_rd_LI0_SeTargets1ElementB() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_SeTargets1ElementB(A) \
    { \
    buffer_backup_data[2U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << 2); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[2U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << (2 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementB + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] &= (~(0x03 << 2)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementB); \
    }

 
/* static access macros for signal LI0_SeTargets1ElementC */
 #define l_u16_rd_LI0_SeTargets1ElementC() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_SeTargets1ElementC(A) \
    { \
    buffer_backup_data[4U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << 4); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[4U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << (4 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementC + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] &= (~(0x03 << 4)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementC); \
    }

 
/* static access macros for signal LI0_SeTargets1ElementD */
 #define l_u16_rd_LI0_SeTargets1ElementD() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI0_SeTargets1ElementD(A) \
    { \
    buffer_backup_data[6U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << 6); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[6U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD + 1U]; \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] |= (1U << (6 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTargets1ElementD + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI0_SeTargets1] &= (~(0x03 << 6)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementD); \
    }

 
/* static access macros for signal LI0_SeTimeStamp */
 #define l_u8_rd_LI0_SeTimeStamp() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTimeStamp]) >> 0U) & 0xffU))


#define l_u8_wr_LI0_SeTimeStamp(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTimeStamp] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI0_SeTimeStamp] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTimeStamp],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTimeStamp); \
    }


 
/* static access macros for signal LI1_EvSelectedVersion */
 #define l_u8_rd_LI1_EvSelectedVersion_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvPresentCurrents() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvMaxVoltages() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvMinVoltages() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvMaxMinCurrents() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvInfoList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_EvSelectedVersion_EvErrorList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvSelectedVersion(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvStatus); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMinVoltages); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvInfoList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvErrorList); \
    } \

/* static access macros for signal LI1_EvResponseError */

 #define l_bool_rd_LI1_EvResponseError_EvVersionList() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvResponseError_EvVersionList], \
    LIN_BIT_OFFSET_LI1_EvResponseError_EvVersionList))
#define l_bool_rd_LI1_EvResponseError_EvStatus() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvResponseError_EvStatus], \
    LIN_BIT_OFFSET_LI1_EvResponseError_EvStatus))

#define l_bool_wr_LI1_EvResponseError(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvResponseError_EvVersionList], \
    LIN_BIT_OFFSET_LI1_EvResponseError_EvVersionList)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvResponseError_EvVersionList], \
    LIN_BIT_OFFSET_LI1_EvResponseError_EvVersionList));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvVersionList);}\
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvResponseError_EvStatus], \
    LIN_BIT_OFFSET_LI1_EvResponseError_EvStatus)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvResponseError_EvStatus], \
    LIN_BIT_OFFSET_LI1_EvResponseError_EvStatus));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvStatus);}\
 
/* static access macros for signal LI1_EvStatusVer */
 #define l_u8_rd_LI1_EvStatusVer_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList]) >> 1U) & 0x03U))

#define l_u8_rd_LI1_EvStatusVer_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusVer_EvStatus]) >> 1U) & 0x03U))


#define l_u8_wr_LI1_EvStatusVer(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusVer_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusVer_EvStatus] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvStatus); \
    } \

 
/* static access macros for signal LI1_EvStatusInit */
 #define l_u8_rd_LI1_EvStatusInit_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList]) >> 3U) & 0x03U))

#define l_u8_rd_LI1_EvStatusInit_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusInit_EvStatus]) >> 3U) & 0x03U))


#define l_u8_wr_LI1_EvStatusInit(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusInit_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusInit_EvStatus] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvStatus); \
    } \

 
/* static access macros for signal LI1_EvStatusOp */
 #define l_u8_rd_LI1_EvStatusOp_EvVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList]) >> 5U) & 0x03U))

#define l_u8_rd_LI1_EvStatusOp_EvStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusOp_EvStatus]) >> 5U) & 0x03U))


#define l_u8_wr_LI1_EvStatusOp(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusOp_EvStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvStatusOp_EvStatus] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvStatus); \
    } \

/* static access macros for signal LI1_EvAwake */

 #define l_bool_rd_LI1_EvAwake_EvVersionList() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvAwake_EvVersionList], \
    LIN_BIT_OFFSET_LI1_EvAwake_EvVersionList))
#define l_bool_rd_LI1_EvAwake_EvStatus() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvAwake_EvStatus], \
    LIN_BIT_OFFSET_LI1_EvAwake_EvStatus))

#define l_bool_wr_LI1_EvAwake(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvAwake_EvVersionList], \
    LIN_BIT_OFFSET_LI1_EvAwake_EvVersionList)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvAwake_EvVersionList], \
    LIN_BIT_OFFSET_LI1_EvAwake_EvVersionList));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvVersionList);}\
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvAwake_EvStatus], \
    LIN_BIT_OFFSET_LI1_EvAwake_EvStatus)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvAwake_EvStatus], \
    LIN_BIT_OFFSET_LI1_EvAwake_EvStatus));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvStatus);}\
 
/* static access macros for signal LI1_EvVersionPageNumber */
 #define l_u8_rd_LI1_EvVersionPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvVersionPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvVersionPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvVersionPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvVersionPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvVersionPageNumber); \
    }

 
/* static access macros for signal LI1_EvSupportedVersion1 */
 #define l_u8_rd_LI1_EvSupportedVersion1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvSupportedVersion1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion1); \
    }

 
/* static access macros for signal LI1_EvSupportedVersion2 */
 #define l_u8_rd_LI1_EvSupportedVersion2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvSupportedVersion2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion2); \
    }

 
/* static access macros for signal LI1_EvSupportedVersion3 */
 #define l_u8_rd_LI1_EvSupportedVersion3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvSupportedVersion3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion3); \
    }

 
/* static access macros for signal LI1_EvSupportedVersion4 */
 #define l_u8_rd_LI1_EvSupportedVersion4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion4]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvSupportedVersion4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion4); \
    }

 
/* static access macros for signal LI1_EvSupportedVersion5 */
 #define l_u8_rd_LI1_EvSupportedVersion5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion5]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvSupportedVersion5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvSupportedVersion5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion5); \
    }

 
/* static access macros for signal LI1_EvRequestedCurrentL1 */
 #define l_u8_rd_LI1_EvRequestedCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvRequestedCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL1); \
    }

 
/* static access macros for signal LI1_EvRequestedCurrentL2 */
 #define l_u8_rd_LI1_EvRequestedCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvRequestedCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL2); \
    }

 
/* static access macros for signal LI1_EvRequestedCurrentL3 */
 #define l_u8_rd_LI1_EvRequestedCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvRequestedCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL3); \
    }

 
/* static access macros for signal LI1_EvRequestedCurrentN */
 #define l_u8_rd_LI1_EvRequestedCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvRequestedCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvRequestedCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentN); \
    }

 
/* static access macros for signal LI1_SeSelectedVersion */
 #define l_u8_rd_LI1_SeSelectedVersion_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_SeSelectedVersion_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_SeSelectedVersion_SeNomVoltages() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_SeSelectedVersion_SeMaxCurrents() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_SeSelectedVersion_SeInfoList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList]) >> 0U) & 0xffU))

#define l_u8_rd_LI1_SeSelectedVersion_StErrorList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeSelectedVersion(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeStatus); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeNomVoltages); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeInfoList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_StErrorList); \
    } \

 
/* static access macros for signal LI1_SeStatusVer */
 #define l_u8_rd_LI1_SeStatusVer_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList]) >> 1U) & 0x03U))

#define l_u8_rd_LI1_SeStatusVer_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusVer_SeStatus]) >> 1U) & 0x03U))


#define l_u8_wr_LI1_SeStatusVer(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusVer_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusVer_SeStatus] & 0xf9U) | \
    (((A) << 1U) & 0x06U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeStatus); \
    } \

 
/* static access macros for signal LI1_SeStatusInit */
 #define l_u8_rd_LI1_SeStatusInit_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList]) >> 3U) & 0x03U))

#define l_u8_rd_LI1_SeStatusInit_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusInit_SeStatus]) >> 3U) & 0x03U))


#define l_u8_wr_LI1_SeStatusInit(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusInit_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusInit_SeStatus] & 0xe7U) | \
    (((A) << 3U) & 0x18U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeStatus); \
    } \

 
/* static access macros for signal LI1_SeStatusOp */
 #define l_u8_rd_LI1_SeStatusOp_SeVersionList() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList]) >> 5U) & 0x03U))

#define l_u8_rd_LI1_SeStatusOp_SeStatus() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusOp_SeStatus]) >> 5U) & 0x03U))


#define l_u8_wr_LI1_SeStatusOp(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeVersionList); \
    } \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusOp_SeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeStatusOp_SeStatus] & 0x9fU) | \
    (((A) << 5U) & 0x60U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeStatus); \
    } \

 
/* static access macros for signal LI1_SeVersionPageNumber */
 #define l_u8_rd_LI1_SeVersionPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeVersionPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeVersionPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeVersionPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeVersionPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_SeVersionPageNumber); \
    }

 
/* static access macros for signal LI1_SeSupportedVersion1 */
 #define l_u8_rd_LI1_SeSupportedVersion1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeSupportedVersion1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion1); \
    }

 
/* static access macros for signal LI1_SeSupportedVersion2 */
 #define l_u8_rd_LI1_SeSupportedVersion2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeSupportedVersion2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion2); \
    }

 
/* static access macros for signal LI1_SeSupportedVersion3 */
 #define l_u8_rd_LI1_SeSupportedVersion3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeSupportedVersion3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion3); \
    }

 
/* static access macros for signal LI1_SeSupportedVersion4 */
 #define l_u8_rd_LI1_SeSupportedVersion4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion4]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeSupportedVersion4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion4); \
    }

 
/* static access macros for signal LI1_SeSupportedVersion5 */
 #define l_u8_rd_LI1_SeSupportedVersion5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion5]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeSupportedVersion5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeSupportedVersion5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion5); \
    }

 
/* static access macros for signal LI1_SeAvailableCurrentL1 */
 #define l_u8_rd_LI1_SeAvailableCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeAvailableCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL1); \
    }

 
/* static access macros for signal LI1_SeAvailableCurrentL2 */
 #define l_u8_rd_LI1_SeAvailableCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeAvailableCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL2); \
    }

 
/* static access macros for signal LI1_SeAvailableCurrentL3 */
 #define l_u8_rd_LI1_SeAvailableCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeAvailableCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL3); \
    }

 
/* static access macros for signal LI1_SeAvailableCurrentN */
 #define l_u8_rd_LI1_SeAvailableCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeAvailableCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeAvailableCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentN); \
    }

 
/* static access macros for signal LI1_EvPresentCurrentL1 */
 #define l_u8_rd_LI1_EvPresentCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvPresentCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL1); \
    }

 
/* static access macros for signal LI1_EvPresentCurrentL2 */
 #define l_u8_rd_LI1_EvPresentCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvPresentCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL2); \
    }

 
/* static access macros for signal LI1_EvPresentCurrentL3 */
 #define l_u8_rd_LI1_EvPresentCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvPresentCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL3); \
    }

 
/* static access macros for signal LI1_EvPresentCurrentN */
 #define l_u8_rd_LI1_EvPresentCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvPresentCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPresentCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentN); \
    }

 
/* static access macros for signal LI1_SeNomVoltageL1N */
 #define l_u16_rd_LI1_SeNomVoltageL1N() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_SeNomVoltageL1N(A) \
    { \
    buffer_backup_data[1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N]; \
    lin_frame_updating_flag_tbl[LI1_SeNomVoltages] |= (1U << 1); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[1U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeNomVoltages] |= (1U << (1 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageL1N + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeNomVoltages] &= (~(0x03 << 1)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageL1N); \
    }

 
/* static access macros for signal LI1_SeNomVoltageLL */
 #define l_u16_rd_LI1_SeNomVoltageLL() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_SeNomVoltageLL(A) \
    { \
    buffer_backup_data[3U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL]; \
    lin_frame_updating_flag_tbl[LI1_SeNomVoltages] |= (1U << 3); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[3U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeNomVoltages] |= (1U << (3 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeNomVoltageLL + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeNomVoltages] &= (~(0x03 << 3)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageLL); \
    }

 
/* static access macros for signal LI1_SeFrequency */
 #define l_u8_rd_LI1_SeFrequency() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeFrequency]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeFrequency(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeFrequency] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeFrequency] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeFrequency],\
         LIN_FLAG_BIT_OFFSET_LI1_SeFrequency); \
    }

 
/* static access macros for signal LI1_SeMaxCurrentL1 */
 #define l_u8_rd_LI1_SeMaxCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeMaxCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL1); \
    }

 
/* static access macros for signal LI1_SeMaxCurrentL2 */
 #define l_u8_rd_LI1_SeMaxCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeMaxCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL2); \
    }

 
/* static access macros for signal LI1_SeMaxCurrentL3 */
 #define l_u8_rd_LI1_SeMaxCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeMaxCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL3); \
    }

 
/* static access macros for signal LI1_SeMaxCurrentN */
 #define l_u8_rd_LI1_SeMaxCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeMaxCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeMaxCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentN); \
    }

 
/* static access macros for signal LI1_SeConnectionType */
 #define l_u8_rd_LI1_SeConnectionType() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeConnectionType]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeConnectionType(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeConnectionType] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeConnectionType] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI1_SeConnectionType); \
    }

 
/* static access macros for signal LI1_EvMaxVoltageL1N */
 #define l_u16_rd_LI1_EvMaxVoltageL1N() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_EvMaxVoltageL1N(A) \
    { \
    buffer_backup_data[1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N]; \
    lin_frame_updating_flag_tbl[LI1_EvMaxVoltages] |= (1U << 1); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[1U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvMaxVoltages] |= (1U << (1 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageL1N + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvMaxVoltages] &= (~(0x03 << 1)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageL1N); \
    }

 
/* static access macros for signal LI1_EvMaxVoltageLL */
 #define l_u16_rd_LI1_EvMaxVoltageLL() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_EvMaxVoltageLL(A) \
    { \
    buffer_backup_data[3U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL]; \
    lin_frame_updating_flag_tbl[LI1_EvMaxVoltages] |= (1U << 3); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[3U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvMaxVoltages] |= (1U << (3 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxVoltageLL + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvMaxVoltages] &= (~(0x03 << 3)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageLL); \
    }

 
/* static access macros for signal LI1_EvFrequencies */
 #define l_u8_rd_LI1_EvFrequencies() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvFrequencies]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvFrequencies(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvFrequencies] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvFrequencies] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvFrequencies],\
         LIN_FLAG_BIT_OFFSET_LI1_EvFrequencies); \
    }

 
/* static access macros for signal LI1_EvMinVoltageL1N */
 #define l_u16_rd_LI1_EvMinVoltageL1N() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_EvMinVoltageL1N(A) \
    { \
    buffer_backup_data[1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N]; \
    lin_frame_updating_flag_tbl[LI1_EvMinVoltages] |= (1U << 1); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[1U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvMinVoltages] |= (1U << (1 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageL1N + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvMinVoltages] &= (~(0x03 << 1)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageL1N); \
    }

 
/* static access macros for signal LI1_EvMinVoltageLL */
 #define l_u16_rd_LI1_EvMinVoltageLL() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_EvMinVoltageLL(A) \
    { \
    buffer_backup_data[3U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL]; \
    lin_frame_updating_flag_tbl[LI1_EvMinVoltages] |= (1U << 3); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[3U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvMinVoltages] |= (1U << (3 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinVoltageLL + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvMinVoltages] &= (~(0x03 << 3)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageLL); \
    }

 
/* static access macros for signal LI1_EvConnectionType */
 #define l_u8_rd_LI1_EvConnectionType() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvConnectionType]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvConnectionType(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvConnectionType] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvConnectionType] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI1_EvConnectionType); \
    }

 
/* static access macros for signal LI1_EvMaxCurrentL1 */
 #define l_u8_rd_LI1_EvMaxCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMaxCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL1); \
    }

 
/* static access macros for signal LI1_EvMaxCurrentL2 */
 #define l_u8_rd_LI1_EvMaxCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMaxCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL2); \
    }

 
/* static access macros for signal LI1_EvMaxCurrentL3 */
 #define l_u8_rd_LI1_EvMaxCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMaxCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL3); \
    }

 
/* static access macros for signal LI1_EvMaxCurrentN */
 #define l_u8_rd_LI1_EvMaxCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMaxCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMaxCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentN); \
    }

 
/* static access macros for signal LI1_EvMinCurrentL1 */
 #define l_u8_rd_LI1_EvMinCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMinCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL1); \
    }

 
/* static access macros for signal LI1_EvMinCurrentL2 */
 #define l_u8_rd_LI1_EvMinCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMinCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL2); \
    }

 
/* static access macros for signal LI1_EvMinCurrentL3 */
 #define l_u8_rd_LI1_EvMinCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvMinCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvMinCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL3); \
    }

 
/* static access macros for signal LI1_EvInfoEntry1 */
 #define l_u8_rd_LI1_EvInfoEntry1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoEntry1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry1); \
    }

 
/* static access macros for signal LI1_EvInfoEntry2 */
 #define l_u8_rd_LI1_EvInfoEntry2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoEntry2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry2); \
    }

 
/* static access macros for signal LI1_EvInfoEntry3 */
 #define l_u8_rd_LI1_EvInfoEntry3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoEntry3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry3); \
    }

 
/* static access macros for signal LI1_EvInfoEntry4 */
 #define l_u8_rd_LI1_EvInfoEntry4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry4]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoEntry4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry4); \
    }

 
/* static access macros for signal LI1_EvInfoEntry5 */
 #define l_u8_rd_LI1_EvInfoEntry5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry5]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoEntry5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry5); \
    }

 
/* static access macros for signal LI1_EvInfoEntry6 */
 #define l_u8_rd_LI1_EvInfoEntry6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry6]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoEntry6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoEntry6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry6); \
    }

 
/* static access macros for signal LI1_SeInfoEntry1 */
 #define l_u8_rd_LI1_SeInfoEntry1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoEntry1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry1); \
    }

 
/* static access macros for signal LI1_SeInfoEntry2 */
 #define l_u8_rd_LI1_SeInfoEntry2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoEntry2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry2); \
    }

 
/* static access macros for signal LI1_SeInfoEntry3 */
 #define l_u8_rd_LI1_SeInfoEntry3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoEntry3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry3); \
    }

 
/* static access macros for signal LI1_SeInfoEntry4 */
 #define l_u8_rd_LI1_SeInfoEntry4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry4]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoEntry4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry4); \
    }

 
/* static access macros for signal LI1_SeInfoEntry5 */
 #define l_u8_rd_LI1_SeInfoEntry5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry5]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoEntry5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry5); \
    }

 
/* static access macros for signal LI1_SeInfoEntry6 */
 #define l_u8_rd_LI1_SeInfoEntry6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry6]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoEntry6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoEntry6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry6); \
    }

 
/* static access macros for signal LI1_EvInfoPageNumber */
 #define l_u8_rd_LI1_EvInfoPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvInfoPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInfoPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoPageNumber); \
    }

 
/* static access macros for signal LI1_SeInfoPageNumber */
 #define l_u8_rd_LI1_SeInfoPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeInfoPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInfoPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoPageNumber); \
    }

 
/* static access macros for signal LI1_CaVersion */
 #define l_u8_rd_LI1_CaVersion() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaVersion]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_CaVersion(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaVersion] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaVersion] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaVersion],\
         LIN_FLAG_BIT_OFFSET_LI1_CaVersion); \
    }

/* static access macros for signal LI1_CaResponseError */

 #define l_bool_rd_LI1_CaResponseError() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaResponseError], \
    LIN_BIT_OFFSET_LI1_CaResponseError))

#define l_bool_wr_LI1_CaResponseError(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaResponseError], \
    LIN_BIT_OFFSET_LI1_CaResponseError)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaResponseError], \
    LIN_BIT_OFFSET_LI1_CaResponseError));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaResponseError],\
         LIN_FLAG_BIT_OFFSET_LI1_CaResponseError);} 
/* static access macros for signal LI1_CaMaxVoltage */
 #define l_u16_rd_LI1_CaMaxVoltage() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_CaMaxVoltage(A) \
    { \
    buffer_backup_data[2U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage]; \
    lin_frame_updating_flag_tbl[LI1_CaProperties] |= (1U << 2); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[2U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage + 1U]; \
    lin_frame_updating_flag_tbl[LI1_CaProperties] |= (1U << (2 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxVoltage + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_CaProperties] &= (~(0x03 << 2)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxVoltage],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxVoltage); \
    }

 
/* static access macros for signal LI1_CaMaxCurrentL1 */
 #define l_u8_rd_LI1_CaMaxCurrentL1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_CaMaxCurrentL1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL1); \
    }

 
/* static access macros for signal LI1_CaMaxCurrentL2 */
 #define l_u8_rd_LI1_CaMaxCurrentL2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_CaMaxCurrentL2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL2); \
    }

 
/* static access macros for signal LI1_CaMaxCurrentL3 */
 #define l_u8_rd_LI1_CaMaxCurrentL3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_CaMaxCurrentL3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentL3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL3); \
    }

 
/* static access macros for signal LI1_CaMaxCurrentN */
 #define l_u8_rd_LI1_CaMaxCurrentN() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentN]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_CaMaxCurrentN(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentN] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_CaMaxCurrentN] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentN); \
    }

 
/* static access macros for signal LI1_StErrorPageNumber */
 #define l_u8_rd_LI1_StErrorPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorPageNumber); \
    }

 
/* static access macros for signal LI1_StErrorCode1 */
 #define l_u8_rd_LI1_StErrorCode1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorCode1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode1); \
    }

 
/* static access macros for signal LI1_StErrorCode2 */
 #define l_u8_rd_LI1_StErrorCode2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorCode2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode2); \
    }

 
/* static access macros for signal LI1_StErrorCode3 */
 #define l_u8_rd_LI1_StErrorCode3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorCode3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode3); \
    }

 
/* static access macros for signal LI1_StErrorCode4 */
 #define l_u8_rd_LI1_StErrorCode4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode4]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorCode4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode4); \
    }

 
/* static access macros for signal LI1_StErrorCode5 */
 #define l_u8_rd_LI1_StErrorCode5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode5]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorCode5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode5); \
    }

 
/* static access macros for signal LI1_StErrorCode6 */
 #define l_u8_rd_LI1_StErrorCode6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode6]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_StErrorCode6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_StErrorCode6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode6); \
    }

 
/* static access macros for signal LI1_EvErrorPageNumber */
 #define l_u8_rd_LI1_EvErrorPageNumber() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorPageNumber]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorPageNumber(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorPageNumber] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorPageNumber] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorPageNumber); \
    }

 
/* static access macros for signal LI1_EvErrorCode1 */
 #define l_u8_rd_LI1_EvErrorCode1() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode1]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorCode1(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode1] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode1] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode1); \
    }

 
/* static access macros for signal LI1_EvErrorCode2 */
 #define l_u8_rd_LI1_EvErrorCode2() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode2]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorCode2(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode2] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode2] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode2); \
    }

 
/* static access macros for signal LI1_EvErrorCode3 */
 #define l_u8_rd_LI1_EvErrorCode3() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode3]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorCode3(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode3] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode3] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode3); \
    }

 
/* static access macros for signal LI1_EvErrorCode4 */
 #define l_u8_rd_LI1_EvErrorCode4() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode4]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorCode4(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode4] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode4] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode4); \
    }

 
/* static access macros for signal LI1_EvErrorCode5 */
 #define l_u8_rd_LI1_EvErrorCode5() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode5]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorCode5(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode5] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode5] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode5); \
    }

 
/* static access macros for signal LI1_EvErrorCode6 */
 #define l_u8_rd_LI1_EvErrorCode6() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode6]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvErrorCode6(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode6] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvErrorCode6] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode6); \
    }

 
/* static access macros for signal LI1_SeIDPage */
 #define l_u8_rd_LI1_SeIDPage() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDPage]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDPage(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDPage] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDPage] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDPage],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDPage); \
    }

 
/* static access macros for signal LI1_SeIDByteA */
 #define l_u8_rd_LI1_SeIDByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteA); \
    }

 
/* static access macros for signal LI1_SeIDByteB */
 #define l_u8_rd_LI1_SeIDByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteB); \
    }

 
/* static access macros for signal LI1_SeIDByteC */
 #define l_u8_rd_LI1_SeIDByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteC); \
    }

 
/* static access macros for signal LI1_SeIDByteD */
 #define l_u8_rd_LI1_SeIDByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteD); \
    }

 
/* static access macros for signal LI1_SeIDByteE */
 #define l_u8_rd_LI1_SeIDByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteE); \
    }

 
/* static access macros for signal LI1_SeIDByteF */
 #define l_u8_rd_LI1_SeIDByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteF); \
    }

 
/* static access macros for signal LI1_SeIDByteG */
 #define l_u8_rd_LI1_SeIDByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeIDByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeIDByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteG); \
    }

 
/* static access macros for signal LI1_EvIDPage */
 #define l_u8_rd_LI1_EvIDPage() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDPage]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDPage(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDPage] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDPage] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDPage],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDPage); \
    }

 
/* static access macros for signal LI1_EvIDByteA */
 #define l_u8_rd_LI1_EvIDByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteA); \
    }

 
/* static access macros for signal LI1_EvIDByteB */
 #define l_u8_rd_LI1_EvIDByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteB); \
    }

 
/* static access macros for signal LI1_EvIDByteC */
 #define l_u8_rd_LI1_EvIDByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteC); \
    }

 
/* static access macros for signal LI1_EvIDByteD */
 #define l_u8_rd_LI1_EvIDByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteD); \
    }

 
/* static access macros for signal LI1_EvIDByteE */
 #define l_u8_rd_LI1_EvIDByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteE); \
    }

 
/* static access macros for signal LI1_EvIDByteF */
 #define l_u8_rd_LI1_EvIDByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteF); \
    }

 
/* static access macros for signal LI1_EvIDByteG */
 #define l_u8_rd_LI1_EvIDByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvIDByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvIDByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteG); \
    }

 
/* static access macros for signal LI1_EvGridCodeStatus */
 #define l_u16_rd_LI1_EvGridCodeStatus() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus + 1U] << 8U)) >> 1U) & 0x7fffU))


#define l_u16_wr_LI1_EvGridCodeStatus(A) \
    { \
    buffer_backup_data[0U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus]; \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] |= (1U << 0); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus] & 0x01U) | \
    (((A) << 1U) & 0xfeU)); \
    buffer_backup_data[0U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] |= (1U << (0 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatus + 1U] & 0x00U) | \
    (((A) >> 7U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] &= (~(0x03 << 0)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatus); \
    }

/* static access macros for signal LI1_EvGridCodeStatusMod */

 #define l_bool_rd_LI1_EvGridCodeStatusMod() \
    (LIN_TEST_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatusMod], \
    LIN_BIT_OFFSET_LI1_EvGridCodeStatusMod))

#define l_bool_wr_LI1_EvGridCodeStatusMod(A) \
    {(A) ? \
    (LIN_SET_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatusMod], \
    LIN_BIT_OFFSET_LI1_EvGridCodeStatusMod)):\
    (LIN_CLEAR_BIT(lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvGridCodeStatusMod], \
    LIN_BIT_OFFSET_LI1_EvGridCodeStatusMod));\
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatusMod],\
         LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatusMod);} 
/* static access macros for signal LI1_EvPwrCtrlUnitsAvail */
 #define l_u16_rd_LI1_EvPwrCtrlUnitsAvail() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_EvPwrCtrlUnitsAvail(A) \
    { \
    buffer_backup_data[4U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail]; \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] |= (1U << 4); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[4U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] |= (1U << (4 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] &= (~(0x03 << 4)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlUnitsAvail); \
    }

 
/* static access macros for signal LI1_EvPwrCtrlModesAvail */
 #define l_u16_rd_LI1_EvPwrCtrlModesAvail() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_EvPwrCtrlModesAvail(A) \
    { \
    buffer_backup_data[6U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail]; \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] |= (1U << 6); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[6U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail + 1U]; \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] |= (1U << (6 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_EvModeCtrl] &= (~(0x03 << 6)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModesAvail); \
    }

 
/* static access macros for signal LI1_EvPwrCtrlModeAck */
 #define l_u8_rd_LI1_EvPwrCtrlModeAck() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModeAck]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvPwrCtrlModeAck(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModeAck] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvPwrCtrlModeAck] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModeAck],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModeAck); \
    }

 
/* static access macros for signal LI1_EvInverterState */
 #define l_u8_rd_LI1_EvInverterState() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInverterState]) >> 0U) & 0x0fU))


#define l_u8_wr_LI1_EvInverterState(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInverterState] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvInverterState] & 0xf0U) | \
    (((A) << 0U) & 0x0fU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInverterState],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInverterState); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteA */
 #define l_u8_rd_LI1_EvJ3072ByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteA); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteB */
 #define l_u8_rd_LI1_EvJ3072ByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteB); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteC */
 #define l_u8_rd_LI1_EvJ3072ByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteC); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteD */
 #define l_u8_rd_LI1_EvJ3072ByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteD); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteE */
 #define l_u8_rd_LI1_EvJ3072ByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteE); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteF */
 #define l_u8_rd_LI1_EvJ3072ByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteF); \
    }

 
/* static access macros for signal LI1_EvJ3072ByteG */
 #define l_u8_rd_LI1_EvJ3072ByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072ByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072ByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteG); \
    }

 
/* static access macros for signal LI1_EvJ3072Page */
 #define l_u8_rd_LI1_EvJ3072Page() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072Page]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_EvJ3072Page(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072Page] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_EvJ3072Page] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072Page); \
    }

 
/* static access macros for signal LI1_SeGridCodeRequest */
 #define l_u16_rd_LI1_SeGridCodeRequest() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest + 1U] << 8U)) >> 1U) & 0x7fffU))


#define l_u16_wr_LI1_SeGridCodeRequest(A) \
    { \
    buffer_backup_data[0U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest]; \
    lin_frame_updating_flag_tbl[LI1_SeModeCtrl] |= (1U << 0); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest] & 0x01U) | \
    (((A) << 1U) & 0xfeU)); \
    buffer_backup_data[0U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeModeCtrl] |= (1U << (0 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeGridCodeRequest + 1U] & 0x00U) | \
    (((A) >> 7U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeModeCtrl] &= (~(0x03 << 0)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeGridCodeRequest],\
         LIN_FLAG_BIT_OFFSET_LI1_SeGridCodeRequest); \
    }

 
/* static access macros for signal LI1_SePwrCtrlMode */
 #define l_u8_rd_LI1_SePwrCtrlMode() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlMode]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SePwrCtrlMode(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlMode] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlMode] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlMode],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlMode); \
    }

 
/* static access macros for signal LI1_SePwrCtrlAuth */
 #define l_u8_rd_LI1_SePwrCtrlAuth() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlAuth]) >> 4U) & 0x0fU))


#define l_u8_wr_LI1_SePwrCtrlAuth(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlAuth] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlAuth] & 0x0fU) | \
    (((A) << 4U) & 0xf0U)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlAuth],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlAuth); \
    }

 
/* static access macros for signal LI1_SeInverterRequest */
 #define l_u8_rd_LI1_SeInverterRequest() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInverterRequest]) >> 0U) & 0x0fU))


#define l_u8_wr_LI1_SeInverterRequest(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInverterRequest] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeInverterRequest] & 0xf0U) | \
    (((A) << 0U) & 0x0fU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInverterRequest],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInverterRequest); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteA */
 #define l_u8_rd_LI1_SeJ3072ByteA() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteA]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteA(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteA); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteB */
 #define l_u8_rd_LI1_SeJ3072ByteB() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteB]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteB(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteB); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteC */
 #define l_u8_rd_LI1_SeJ3072ByteC() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteC]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteC(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteC); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteD */
 #define l_u8_rd_LI1_SeJ3072ByteD() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteD]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteD(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteD); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteE */
 #define l_u8_rd_LI1_SeJ3072ByteE() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteE]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteE(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteE] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteE] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteE); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteF */
 #define l_u8_rd_LI1_SeJ3072ByteF() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteF]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteF(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteF] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteF] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteF); \
    }

 
/* static access macros for signal LI1_SeJ3072ByteG */
 #define l_u8_rd_LI1_SeJ3072ByteG() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteG]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072ByteG(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteG] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072ByteG] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteG); \
    }

 
/* static access macros for signal LI1_SeJ3072Page */
 #define l_u8_rd_LI1_SeJ3072Page() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072Page]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeJ3072Page(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072Page] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeJ3072Page] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072Page); \
    }

 
/* static access macros for signal LI1_SePwrCtrlUnits */
 #define l_u8_rd_LI1_SePwrCtrlUnits() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlUnits]) >> 0U) & 0x0fU))


#define l_u8_wr_LI1_SePwrCtrlUnits(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlUnits] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SePwrCtrlUnits] & 0xf0U) | \
    (((A) << 0U) & 0x0fU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlUnits],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlUnits); \
    }

 
/* static access macros for signal LI1_SeTargets1ElementA */
 #define l_u16_rd_LI1_SeTargets1ElementA() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_SeTargets1ElementA(A) \
    { \
    buffer_backup_data[0U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << 0); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[0U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << (0 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementA + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] &= (~(0x03 << 0)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementA); \
    }

 
/* static access macros for signal LI1_SeTargets1ElementB */
 #define l_u16_rd_LI1_SeTargets1ElementB() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_SeTargets1ElementB(A) \
    { \
    buffer_backup_data[2U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << 2); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[2U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << (2 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementB + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] &= (~(0x03 << 2)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementB); \
    }

 
/* static access macros for signal LI1_SeTargets1ElementC */
 #define l_u16_rd_LI1_SeTargets1ElementC() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_SeTargets1ElementC(A) \
    { \
    buffer_backup_data[4U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << 4); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[4U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << (4 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementC + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] &= (~(0x03 << 4)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementC); \
    }

 
/* static access macros for signal LI1_SeTargets1ElementD */
 #define l_u16_rd_LI1_SeTargets1ElementD() \
    ((l_u16)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD] + (lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD + 1U] << 8U)) >> 0U) & 0xffffU))


#define l_u16_wr_LI1_SeTargets1ElementD(A) \
    { \
    buffer_backup_data[6U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << 6); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    buffer_backup_data[6U + 1U] =  lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD + 1U]; \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] |= (1U << (6 + 1U)); \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD + 1U] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTargets1ElementD + 1U] & 0x00U) | \
    (((A) >> 8U) & 0xffU)); \
    lin_frame_updating_flag_tbl[LI1_SeTargets1] &= (~(0x03 << 6)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementD); \
    }

 
/* static access macros for signal LI1_SeTimeStamp */
 #define l_u8_rd_LI1_SeTimeStamp() \
    ((l_u8)  (((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTimeStamp]) >> 0U) & 0xffU))


#define l_u8_wr_LI1_SeTimeStamp(A) \
    { \
    lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTimeStamp] = \
    (l_u8)((lin_pFrameBuf[LIN_BYTE_OFFSET_LI1_SeTimeStamp] & 0x00U) | \
    (((A) << 0U) & 0xffU)); \
    LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTimeStamp],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTimeStamp); \
    }




/* Signal flag APIs */
 #define l_flg_tst_LI0_EvSelectedVersion_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvVersionList)
#define l_flg_tst_LI0_EvSelectedVersion_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvStatus)
#define l_flg_tst_LI0_EvSelectedVersion_EvPresentCurrents_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents)
#define l_flg_tst_LI0_EvSelectedVersion_EvMaxVoltages_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages)
#define l_flg_tst_LI0_EvSelectedVersion_EvMinVoltages_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMinVoltages)
#define l_flg_tst_LI0_EvSelectedVersion_EvMaxMinCurrents_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents)
#define l_flg_tst_LI0_EvSelectedVersion_EvInfoList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvInfoList)
#define l_flg_tst_LI0_EvSelectedVersion_EvErrorList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvErrorList)

#define l_flg_clr_LI0_EvSelectedVersion_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvStatus);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvPresentCurrents);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxVoltages);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMinVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMinVoltages);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvMaxMinCurrents);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvInfoList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvInfoList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSelectedVersion_EvErrorList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSelectedVersion_EvErrorList);}\
 #define l_flg_tst_LI0_EvResponseError_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvVersionList)
#define l_flg_tst_LI0_EvResponseError_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvStatus)

#define l_flg_clr_LI0_EvResponseError_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvResponseError_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvResponseError_EvStatus);}\
 #define l_flg_tst_LI0_EvStatusVer_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvVersionList)
#define l_flg_tst_LI0_EvStatusVer_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvStatus)

#define l_flg_clr_LI0_EvStatusVer_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusVer_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusVer_EvStatus);}\
 #define l_flg_tst_LI0_EvStatusInit_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvVersionList)
#define l_flg_tst_LI0_EvStatusInit_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvStatus)

#define l_flg_clr_LI0_EvStatusInit_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusInit_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusInit_EvStatus);}\
 #define l_flg_tst_LI0_EvStatusOp_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvVersionList)
#define l_flg_tst_LI0_EvStatusOp_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvStatus)

#define l_flg_clr_LI0_EvStatusOp_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvStatusOp_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvStatusOp_EvStatus);}\
 #define l_flg_tst_LI0_EvAwake_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvVersionList)
#define l_flg_tst_LI0_EvAwake_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvStatus)

#define l_flg_clr_LI0_EvAwake_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvAwake_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvAwake_EvStatus);}\
#define l_flg_tst_LI0_EvVersionPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvVersionPageNumber)
#define l_flg_clr_LI0_EvVersionPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvVersionPageNumber)
#define l_flg_tst_LI0_EvSupportedVersion1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion1)
#define l_flg_clr_LI0_EvSupportedVersion1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion1)
#define l_flg_tst_LI0_EvSupportedVersion2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion2)
#define l_flg_clr_LI0_EvSupportedVersion2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion2)
#define l_flg_tst_LI0_EvSupportedVersion3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion3)
#define l_flg_clr_LI0_EvSupportedVersion3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion3)
#define l_flg_tst_LI0_EvSupportedVersion4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion4)
#define l_flg_clr_LI0_EvSupportedVersion4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion4)
#define l_flg_tst_LI0_EvSupportedVersion5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion5)
#define l_flg_clr_LI0_EvSupportedVersion5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvSupportedVersion5)
#define l_flg_tst_LI0_EvRequestedCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL1)
#define l_flg_clr_LI0_EvRequestedCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL1)
#define l_flg_tst_LI0_EvRequestedCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL2)
#define l_flg_clr_LI0_EvRequestedCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL2)
#define l_flg_tst_LI0_EvRequestedCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL3)
#define l_flg_clr_LI0_EvRequestedCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentL3)
#define l_flg_tst_LI0_EvRequestedCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentN)
#define l_flg_clr_LI0_EvRequestedCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvRequestedCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvRequestedCurrentN)
 #define l_flg_tst_LI0_SeSelectedVersion_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeVersionList)
#define l_flg_tst_LI0_SeSelectedVersion_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeStatus)
#define l_flg_tst_LI0_SeSelectedVersion_SeNomVoltages_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeNomVoltages)
#define l_flg_tst_LI0_SeSelectedVersion_SeMaxCurrents_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents)
#define l_flg_tst_LI0_SeSelectedVersion_SeInfoList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeInfoList)
#define l_flg_tst_LI0_SeSelectedVersion_StErrorList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_StErrorList)

#define l_flg_clr_LI0_SeSelectedVersion_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeStatus);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeNomVoltages],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeNomVoltages);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeMaxCurrents);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_SeInfoList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_SeInfoList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSelectedVersion_StErrorList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSelectedVersion_StErrorList);}\
 #define l_flg_tst_LI0_SeStatusVer_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeVersionList)
#define l_flg_tst_LI0_SeStatusVer_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeStatus)

#define l_flg_clr_LI0_SeStatusVer_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusVer_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusVer_SeStatus);}\
 #define l_flg_tst_LI0_SeStatusInit_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeVersionList)
#define l_flg_tst_LI0_SeStatusInit_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeStatus)

#define l_flg_clr_LI0_SeStatusInit_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusInit_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusInit_SeStatus);}\
 #define l_flg_tst_LI0_SeStatusOp_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeVersionList)
#define l_flg_tst_LI0_SeStatusOp_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeStatus)

#define l_flg_clr_LI0_SeStatusOp_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeStatusOp_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_SeStatusOp_SeStatus);}\
#define l_flg_tst_LI0_SeVersionPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_SeVersionPageNumber)
#define l_flg_clr_LI0_SeVersionPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_SeVersionPageNumber)
#define l_flg_tst_LI0_SeSupportedVersion1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion1)
#define l_flg_clr_LI0_SeSupportedVersion1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion1)
#define l_flg_tst_LI0_SeSupportedVersion2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion2)
#define l_flg_clr_LI0_SeSupportedVersion2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion2)
#define l_flg_tst_LI0_SeSupportedVersion3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion3)
#define l_flg_clr_LI0_SeSupportedVersion3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion3)
#define l_flg_tst_LI0_SeSupportedVersion4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion4)
#define l_flg_clr_LI0_SeSupportedVersion4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion4)
#define l_flg_tst_LI0_SeSupportedVersion5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion5)
#define l_flg_clr_LI0_SeSupportedVersion5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI0_SeSupportedVersion5)
#define l_flg_tst_LI0_SeAvailableCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL1)
#define l_flg_clr_LI0_SeAvailableCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL1)
#define l_flg_tst_LI0_SeAvailableCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL2)
#define l_flg_clr_LI0_SeAvailableCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL2)
#define l_flg_tst_LI0_SeAvailableCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL3)
#define l_flg_clr_LI0_SeAvailableCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentL3)
#define l_flg_tst_LI0_SeAvailableCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentN)
#define l_flg_clr_LI0_SeAvailableCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeAvailableCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_SeAvailableCurrentN)
#define l_flg_tst_LI0_EvPresentCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL1)
#define l_flg_clr_LI0_EvPresentCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL1)
#define l_flg_tst_LI0_EvPresentCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL2)
#define l_flg_clr_LI0_EvPresentCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL2)
#define l_flg_tst_LI0_EvPresentCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL3)
#define l_flg_clr_LI0_EvPresentCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentL3)
#define l_flg_tst_LI0_EvPresentCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentN)
#define l_flg_clr_LI0_EvPresentCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPresentCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPresentCurrentN)
#define l_flg_tst_LI0_SeNomVoltageL1N_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageL1N)
#define l_flg_clr_LI0_SeNomVoltageL1N_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageL1N)
#define l_flg_tst_LI0_SeNomVoltageLL_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageLL)
#define l_flg_clr_LI0_SeNomVoltageLL_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeNomVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_SeNomVoltageLL)
#define l_flg_tst_LI0_SeFrequency_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeFrequency],\
         LIN_FLAG_BIT_OFFSET_LI0_SeFrequency)
#define l_flg_clr_LI0_SeFrequency_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeFrequency],\
         LIN_FLAG_BIT_OFFSET_LI0_SeFrequency)
#define l_flg_tst_LI0_SeMaxCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL1)
#define l_flg_clr_LI0_SeMaxCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL1)
#define l_flg_tst_LI0_SeMaxCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL2)
#define l_flg_clr_LI0_SeMaxCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL2)
#define l_flg_tst_LI0_SeMaxCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL3)
#define l_flg_clr_LI0_SeMaxCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentL3)
#define l_flg_tst_LI0_SeMaxCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentN)
#define l_flg_clr_LI0_SeMaxCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_SeMaxCurrentN)
#define l_flg_tst_LI0_SeConnectionType_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI0_SeConnectionType)
#define l_flg_clr_LI0_SeConnectionType_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI0_SeConnectionType)
#define l_flg_tst_LI0_EvMaxVoltageL1N_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageL1N)
#define l_flg_clr_LI0_EvMaxVoltageL1N_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageL1N)
#define l_flg_tst_LI0_EvMaxVoltageLL_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageLL)
#define l_flg_clr_LI0_EvMaxVoltageLL_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxVoltageLL)
#define l_flg_tst_LI0_EvFrequencies_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvFrequencies],\
         LIN_FLAG_BIT_OFFSET_LI0_EvFrequencies)
#define l_flg_clr_LI0_EvFrequencies_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvFrequencies],\
         LIN_FLAG_BIT_OFFSET_LI0_EvFrequencies)
#define l_flg_tst_LI0_EvMinVoltageL1N_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageL1N)
#define l_flg_clr_LI0_EvMinVoltageL1N_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageL1N)
#define l_flg_tst_LI0_EvMinVoltageLL_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageLL)
#define l_flg_clr_LI0_EvMinVoltageLL_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinVoltageLL)
#define l_flg_tst_LI0_EvConnectionType_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI0_EvConnectionType)
#define l_flg_clr_LI0_EvConnectionType_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI0_EvConnectionType)
#define l_flg_tst_LI0_EvMaxCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL1)
#define l_flg_clr_LI0_EvMaxCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL1)
#define l_flg_tst_LI0_EvMaxCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL2)
#define l_flg_clr_LI0_EvMaxCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL2)
#define l_flg_tst_LI0_EvMaxCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL3)
#define l_flg_clr_LI0_EvMaxCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentL3)
#define l_flg_tst_LI0_EvMaxCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentN)
#define l_flg_clr_LI0_EvMaxCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMaxCurrentN)
#define l_flg_tst_LI0_EvMinCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL1)
#define l_flg_clr_LI0_EvMinCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL1)
#define l_flg_tst_LI0_EvMinCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL2)
#define l_flg_clr_LI0_EvMinCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL2)
#define l_flg_tst_LI0_EvMinCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL3)
#define l_flg_clr_LI0_EvMinCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvMinCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvMinCurrentL3)
#define l_flg_tst_LI0_EvInfoEntry1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry1)
#define l_flg_clr_LI0_EvInfoEntry1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry1)
#define l_flg_tst_LI0_EvInfoEntry2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry2)
#define l_flg_clr_LI0_EvInfoEntry2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry2)
#define l_flg_tst_LI0_EvInfoEntry3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry3)
#define l_flg_clr_LI0_EvInfoEntry3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry3)
#define l_flg_tst_LI0_EvInfoEntry4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry4)
#define l_flg_clr_LI0_EvInfoEntry4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry4)
#define l_flg_tst_LI0_EvInfoEntry5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry5)
#define l_flg_clr_LI0_EvInfoEntry5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry5)
#define l_flg_tst_LI0_EvInfoEntry6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry6)
#define l_flg_clr_LI0_EvInfoEntry6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoEntry6)
#define l_flg_tst_LI0_SeInfoEntry1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry1)
#define l_flg_clr_LI0_SeInfoEntry1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry1)
#define l_flg_tst_LI0_SeInfoEntry2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry2)
#define l_flg_clr_LI0_SeInfoEntry2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry2)
#define l_flg_tst_LI0_SeInfoEntry3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry3)
#define l_flg_clr_LI0_SeInfoEntry3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry3)
#define l_flg_tst_LI0_SeInfoEntry4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry4)
#define l_flg_clr_LI0_SeInfoEntry4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry4)
#define l_flg_tst_LI0_SeInfoEntry5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry5)
#define l_flg_clr_LI0_SeInfoEntry5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry5)
#define l_flg_tst_LI0_SeInfoEntry6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry6)
#define l_flg_clr_LI0_SeInfoEntry6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoEntry6)
#define l_flg_tst_LI0_EvInfoPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoPageNumber)
#define l_flg_clr_LI0_EvInfoPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInfoPageNumber)
#define l_flg_tst_LI0_SeInfoPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoPageNumber)
#define l_flg_clr_LI0_SeInfoPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInfoPageNumber)
#define l_flg_tst_LI0_CaVersion_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaVersion],\
         LIN_FLAG_BIT_OFFSET_LI0_CaVersion)
#define l_flg_clr_LI0_CaVersion_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaVersion],\
         LIN_FLAG_BIT_OFFSET_LI0_CaVersion)
#define l_flg_tst_LI0_CaResponseError_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaResponseError],\
         LIN_FLAG_BIT_OFFSET_LI0_CaResponseError)
#define l_flg_clr_LI0_CaResponseError_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaResponseError],\
         LIN_FLAG_BIT_OFFSET_LI0_CaResponseError)
#define l_flg_tst_LI0_CaMaxVoltage_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxVoltage],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxVoltage)
#define l_flg_clr_LI0_CaMaxVoltage_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxVoltage],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxVoltage)
#define l_flg_tst_LI0_CaMaxCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL1)
#define l_flg_clr_LI0_CaMaxCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL1)
#define l_flg_tst_LI0_CaMaxCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL2)
#define l_flg_clr_LI0_CaMaxCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL2)
#define l_flg_tst_LI0_CaMaxCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL3)
#define l_flg_clr_LI0_CaMaxCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentL3)
#define l_flg_tst_LI0_CaMaxCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentN)
#define l_flg_clr_LI0_CaMaxCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_CaMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI0_CaMaxCurrentN)
#define l_flg_tst_LI0_StErrorPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorPageNumber)
#define l_flg_clr_LI0_StErrorPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorPageNumber)
#define l_flg_tst_LI0_StErrorCode1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode1)
#define l_flg_clr_LI0_StErrorCode1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode1)
#define l_flg_tst_LI0_StErrorCode2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode2)
#define l_flg_clr_LI0_StErrorCode2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode2)
#define l_flg_tst_LI0_StErrorCode3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode3)
#define l_flg_clr_LI0_StErrorCode3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode3)
#define l_flg_tst_LI0_StErrorCode4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode4)
#define l_flg_clr_LI0_StErrorCode4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode4)
#define l_flg_tst_LI0_StErrorCode5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode5)
#define l_flg_clr_LI0_StErrorCode5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode5)
#define l_flg_tst_LI0_StErrorCode6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode6)
#define l_flg_clr_LI0_StErrorCode6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_StErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI0_StErrorCode6)
#define l_flg_tst_LI0_EvErrorPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorPageNumber)
#define l_flg_clr_LI0_EvErrorPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorPageNumber)
#define l_flg_tst_LI0_EvErrorCode1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode1)
#define l_flg_clr_LI0_EvErrorCode1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode1)
#define l_flg_tst_LI0_EvErrorCode2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode2)
#define l_flg_clr_LI0_EvErrorCode2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode2)
#define l_flg_tst_LI0_EvErrorCode3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode3)
#define l_flg_clr_LI0_EvErrorCode3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode3)
#define l_flg_tst_LI0_EvErrorCode4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode4)
#define l_flg_clr_LI0_EvErrorCode4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode4)
#define l_flg_tst_LI0_EvErrorCode5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode5)
#define l_flg_clr_LI0_EvErrorCode5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode5)
#define l_flg_tst_LI0_EvErrorCode6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode6)
#define l_flg_clr_LI0_EvErrorCode6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI0_EvErrorCode6)
#define l_flg_tst_LI0_SeIDPage_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDPage],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDPage)
#define l_flg_clr_LI0_SeIDPage_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDPage],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDPage)
#define l_flg_tst_LI0_SeIDByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteA)
#define l_flg_clr_LI0_SeIDByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteA)
#define l_flg_tst_LI0_SeIDByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteB)
#define l_flg_clr_LI0_SeIDByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteB)
#define l_flg_tst_LI0_SeIDByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteC)
#define l_flg_clr_LI0_SeIDByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteC)
#define l_flg_tst_LI0_SeIDByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteD)
#define l_flg_clr_LI0_SeIDByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteD)
#define l_flg_tst_LI0_SeIDByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteE)
#define l_flg_clr_LI0_SeIDByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteE)
#define l_flg_tst_LI0_SeIDByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteF)
#define l_flg_clr_LI0_SeIDByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteF)
#define l_flg_tst_LI0_SeIDByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteG)
#define l_flg_clr_LI0_SeIDByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_SeIDByteG)
#define l_flg_tst_LI0_EvIDPage_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDPage],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDPage)
#define l_flg_clr_LI0_EvIDPage_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDPage],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDPage)
#define l_flg_tst_LI0_EvIDByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteA)
#define l_flg_clr_LI0_EvIDByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteA)
#define l_flg_tst_LI0_EvIDByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteB)
#define l_flg_clr_LI0_EvIDByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteB)
#define l_flg_tst_LI0_EvIDByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteC)
#define l_flg_clr_LI0_EvIDByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteC)
#define l_flg_tst_LI0_EvIDByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteD)
#define l_flg_clr_LI0_EvIDByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteD)
#define l_flg_tst_LI0_EvIDByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteE)
#define l_flg_clr_LI0_EvIDByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteE)
#define l_flg_tst_LI0_EvIDByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteF)
#define l_flg_clr_LI0_EvIDByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteF)
#define l_flg_tst_LI0_EvIDByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteG)
#define l_flg_clr_LI0_EvIDByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_EvIDByteG)
#define l_flg_tst_LI0_EvGridCodeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatus)
#define l_flg_clr_LI0_EvGridCodeStatus_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatus],\
         LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatus)
#define l_flg_tst_LI0_EvGridCodeStatusMod_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatusMod],\
         LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatusMod)
#define l_flg_clr_LI0_EvGridCodeStatusMod_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvGridCodeStatusMod],\
         LIN_FLAG_BIT_OFFSET_LI0_EvGridCodeStatusMod)
#define l_flg_tst_LI0_EvPwrCtrlUnitsAvail_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlUnitsAvail)
#define l_flg_clr_LI0_EvPwrCtrlUnitsAvail_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlUnitsAvail],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlUnitsAvail)
#define l_flg_tst_LI0_EvPwrCtrlModesAvail_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModesAvail)
#define l_flg_clr_LI0_EvPwrCtrlModesAvail_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModesAvail],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModesAvail)
#define l_flg_tst_LI0_EvPwrCtrlModeAck_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModeAck],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModeAck)
#define l_flg_clr_LI0_EvPwrCtrlModeAck_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvPwrCtrlModeAck],\
         LIN_FLAG_BIT_OFFSET_LI0_EvPwrCtrlModeAck)
#define l_flg_tst_LI0_EvInverterState_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInverterState],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInverterState)
#define l_flg_clr_LI0_EvInverterState_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvInverterState],\
         LIN_FLAG_BIT_OFFSET_LI0_EvInverterState)
#define l_flg_tst_LI0_EvJ3072ByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteA)
#define l_flg_clr_LI0_EvJ3072ByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteA)
#define l_flg_tst_LI0_EvJ3072ByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteB)
#define l_flg_clr_LI0_EvJ3072ByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteB)
#define l_flg_tst_LI0_EvJ3072ByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteC)
#define l_flg_clr_LI0_EvJ3072ByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteC)
#define l_flg_tst_LI0_EvJ3072ByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteD)
#define l_flg_clr_LI0_EvJ3072ByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteD)
#define l_flg_tst_LI0_EvJ3072ByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteE)
#define l_flg_clr_LI0_EvJ3072ByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteE)
#define l_flg_tst_LI0_EvJ3072ByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteF)
#define l_flg_clr_LI0_EvJ3072ByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteF)
#define l_flg_tst_LI0_EvJ3072ByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteG)
#define l_flg_clr_LI0_EvJ3072ByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072ByteG)
#define l_flg_tst_LI0_EvJ3072Page_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072Page)
#define l_flg_clr_LI0_EvJ3072Page_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_EvJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI0_EvJ3072Page)
#define l_flg_tst_LI0_SeGridCodeRequest_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeGridCodeRequest],\
         LIN_FLAG_BIT_OFFSET_LI0_SeGridCodeRequest)
#define l_flg_clr_LI0_SeGridCodeRequest_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeGridCodeRequest],\
         LIN_FLAG_BIT_OFFSET_LI0_SeGridCodeRequest)
#define l_flg_tst_LI0_SePwrCtrlMode_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlMode],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlMode)
#define l_flg_clr_LI0_SePwrCtrlMode_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlMode],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlMode)
#define l_flg_tst_LI0_SePwrCtrlAuth_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlAuth],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlAuth)
#define l_flg_clr_LI0_SePwrCtrlAuth_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlAuth],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlAuth)
#define l_flg_tst_LI0_SeInverterRequest_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInverterRequest],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInverterRequest)
#define l_flg_clr_LI0_SeInverterRequest_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeInverterRequest],\
         LIN_FLAG_BIT_OFFSET_LI0_SeInverterRequest)
#define l_flg_tst_LI0_SeJ3072ByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteA)
#define l_flg_clr_LI0_SeJ3072ByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteA)
#define l_flg_tst_LI0_SeJ3072ByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteB)
#define l_flg_clr_LI0_SeJ3072ByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteB)
#define l_flg_tst_LI0_SeJ3072ByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteC)
#define l_flg_clr_LI0_SeJ3072ByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteC)
#define l_flg_tst_LI0_SeJ3072ByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteD)
#define l_flg_clr_LI0_SeJ3072ByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteD)
#define l_flg_tst_LI0_SeJ3072ByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteE)
#define l_flg_clr_LI0_SeJ3072ByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteE)
#define l_flg_tst_LI0_SeJ3072ByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteF)
#define l_flg_clr_LI0_SeJ3072ByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteF)
#define l_flg_tst_LI0_SeJ3072ByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteG)
#define l_flg_clr_LI0_SeJ3072ByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072ByteG)
#define l_flg_tst_LI0_SeJ3072Page_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072Page)
#define l_flg_clr_LI0_SeJ3072Page_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI0_SeJ3072Page)
#define l_flg_tst_LI0_SePwrCtrlUnits_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlUnits],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlUnits)
#define l_flg_clr_LI0_SePwrCtrlUnits_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SePwrCtrlUnits],\
         LIN_FLAG_BIT_OFFSET_LI0_SePwrCtrlUnits)
#define l_flg_tst_LI0_SeTargets1ElementA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementA)
#define l_flg_clr_LI0_SeTargets1ElementA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementA],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementA)
#define l_flg_tst_LI0_SeTargets1ElementB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementB)
#define l_flg_clr_LI0_SeTargets1ElementB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementB],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementB)
#define l_flg_tst_LI0_SeTargets1ElementC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementC)
#define l_flg_clr_LI0_SeTargets1ElementC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementC],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementC)
#define l_flg_tst_LI0_SeTargets1ElementD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementD)
#define l_flg_clr_LI0_SeTargets1ElementD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTargets1ElementD],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTargets1ElementD)
#define l_flg_tst_LI0_SeTimeStamp_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTimeStamp],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTimeStamp)
#define l_flg_clr_LI0_SeTimeStamp_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI0_SeTimeStamp],\
         LIN_FLAG_BIT_OFFSET_LI0_SeTimeStamp)

 #define l_flg_tst_LI1_EvSelectedVersion_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvVersionList)
#define l_flg_tst_LI1_EvSelectedVersion_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvStatus)
#define l_flg_tst_LI1_EvSelectedVersion_EvPresentCurrents_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents)
#define l_flg_tst_LI1_EvSelectedVersion_EvMaxVoltages_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages)
#define l_flg_tst_LI1_EvSelectedVersion_EvMinVoltages_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMinVoltages)
#define l_flg_tst_LI1_EvSelectedVersion_EvMaxMinCurrents_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents)
#define l_flg_tst_LI1_EvSelectedVersion_EvInfoList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvInfoList)
#define l_flg_tst_LI1_EvSelectedVersion_EvErrorList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvErrorList)

#define l_flg_clr_LI1_EvSelectedVersion_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvStatus);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvPresentCurrents);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxVoltages);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMinVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMinVoltages);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvMaxMinCurrents);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvInfoList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvInfoList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSelectedVersion_EvErrorList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSelectedVersion_EvErrorList);}\
 #define l_flg_tst_LI1_EvResponseError_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvVersionList)
#define l_flg_tst_LI1_EvResponseError_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvStatus)

#define l_flg_clr_LI1_EvResponseError_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvResponseError_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvResponseError_EvStatus);}\
 #define l_flg_tst_LI1_EvStatusVer_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvVersionList)
#define l_flg_tst_LI1_EvStatusVer_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvStatus)

#define l_flg_clr_LI1_EvStatusVer_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusVer_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusVer_EvStatus);}\
 #define l_flg_tst_LI1_EvStatusInit_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvVersionList)
#define l_flg_tst_LI1_EvStatusInit_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvStatus)

#define l_flg_clr_LI1_EvStatusInit_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusInit_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusInit_EvStatus);}\
 #define l_flg_tst_LI1_EvStatusOp_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvVersionList)
#define l_flg_tst_LI1_EvStatusOp_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvStatus)

#define l_flg_clr_LI1_EvStatusOp_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvStatusOp_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvStatusOp_EvStatus);}\
 #define l_flg_tst_LI1_EvAwake_EvVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvVersionList)
#define l_flg_tst_LI1_EvAwake_EvStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvStatus)

#define l_flg_clr_LI1_EvAwake_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvAwake_EvStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvAwake_EvStatus);}\
#define l_flg_tst_LI1_EvVersionPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvVersionPageNumber)
#define l_flg_clr_LI1_EvVersionPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvVersionPageNumber)
#define l_flg_tst_LI1_EvSupportedVersion1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion1)
#define l_flg_clr_LI1_EvSupportedVersion1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion1)
#define l_flg_tst_LI1_EvSupportedVersion2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion2)
#define l_flg_clr_LI1_EvSupportedVersion2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion2)
#define l_flg_tst_LI1_EvSupportedVersion3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion3)
#define l_flg_clr_LI1_EvSupportedVersion3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion3)
#define l_flg_tst_LI1_EvSupportedVersion4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion4)
#define l_flg_clr_LI1_EvSupportedVersion4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion4)
#define l_flg_tst_LI1_EvSupportedVersion5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion5)
#define l_flg_clr_LI1_EvSupportedVersion5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvSupportedVersion5)
#define l_flg_tst_LI1_EvRequestedCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL1)
#define l_flg_clr_LI1_EvRequestedCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL1)
#define l_flg_tst_LI1_EvRequestedCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL2)
#define l_flg_clr_LI1_EvRequestedCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL2)
#define l_flg_tst_LI1_EvRequestedCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL3)
#define l_flg_clr_LI1_EvRequestedCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentL3)
#define l_flg_tst_LI1_EvRequestedCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentN)
#define l_flg_clr_LI1_EvRequestedCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvRequestedCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvRequestedCurrentN)
 #define l_flg_tst_LI1_SeSelectedVersion_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeVersionList)
#define l_flg_tst_LI1_SeSelectedVersion_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeStatus)
#define l_flg_tst_LI1_SeSelectedVersion_SeNomVoltages_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeNomVoltages)
#define l_flg_tst_LI1_SeSelectedVersion_SeMaxCurrents_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents)
#define l_flg_tst_LI1_SeSelectedVersion_SeInfoList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeInfoList)
#define l_flg_tst_LI1_SeSelectedVersion_StErrorList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_StErrorList)

#define l_flg_clr_LI1_SeSelectedVersion_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeStatus);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeNomVoltages],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeNomVoltages);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeMaxCurrents);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_SeInfoList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_SeInfoList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSelectedVersion_StErrorList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSelectedVersion_StErrorList);}\
 #define l_flg_tst_LI1_SeStatusVer_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeVersionList)
#define l_flg_tst_LI1_SeStatusVer_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeStatus)

#define l_flg_clr_LI1_SeStatusVer_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusVer_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusVer_SeStatus);}\
 #define l_flg_tst_LI1_SeStatusInit_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeVersionList)
#define l_flg_tst_LI1_SeStatusInit_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeStatus)

#define l_flg_clr_LI1_SeStatusInit_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusInit_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusInit_SeStatus);}\
 #define l_flg_tst_LI1_SeStatusOp_SeVersionList_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeVersionList)
#define l_flg_tst_LI1_SeStatusOp_SeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeStatus)

#define l_flg_clr_LI1_SeStatusOp_flag() \
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeVersionList],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeVersionList);}\
        {LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeStatusOp_SeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_SeStatusOp_SeStatus);}\
#define l_flg_tst_LI1_SeVersionPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_SeVersionPageNumber)
#define l_flg_clr_LI1_SeVersionPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeVersionPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_SeVersionPageNumber)
#define l_flg_tst_LI1_SeSupportedVersion1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion1)
#define l_flg_clr_LI1_SeSupportedVersion1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion1)
#define l_flg_tst_LI1_SeSupportedVersion2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion2)
#define l_flg_clr_LI1_SeSupportedVersion2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion2)
#define l_flg_tst_LI1_SeSupportedVersion3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion3)
#define l_flg_clr_LI1_SeSupportedVersion3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion3)
#define l_flg_tst_LI1_SeSupportedVersion4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion4)
#define l_flg_clr_LI1_SeSupportedVersion4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion4],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion4)
#define l_flg_tst_LI1_SeSupportedVersion5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion5)
#define l_flg_clr_LI1_SeSupportedVersion5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeSupportedVersion5],\
         LIN_FLAG_BIT_OFFSET_LI1_SeSupportedVersion5)
#define l_flg_tst_LI1_SeAvailableCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL1)
#define l_flg_clr_LI1_SeAvailableCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL1)
#define l_flg_tst_LI1_SeAvailableCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL2)
#define l_flg_clr_LI1_SeAvailableCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL2)
#define l_flg_tst_LI1_SeAvailableCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL3)
#define l_flg_clr_LI1_SeAvailableCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentL3)
#define l_flg_tst_LI1_SeAvailableCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentN)
#define l_flg_clr_LI1_SeAvailableCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeAvailableCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_SeAvailableCurrentN)
#define l_flg_tst_LI1_EvPresentCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL1)
#define l_flg_clr_LI1_EvPresentCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL1)
#define l_flg_tst_LI1_EvPresentCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL2)
#define l_flg_clr_LI1_EvPresentCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL2)
#define l_flg_tst_LI1_EvPresentCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL3)
#define l_flg_clr_LI1_EvPresentCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentL3)
#define l_flg_tst_LI1_EvPresentCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentN)
#define l_flg_clr_LI1_EvPresentCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPresentCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPresentCurrentN)
#define l_flg_tst_LI1_SeNomVoltageL1N_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageL1N)
#define l_flg_clr_LI1_SeNomVoltageL1N_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageL1N)
#define l_flg_tst_LI1_SeNomVoltageLL_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageLL)
#define l_flg_clr_LI1_SeNomVoltageLL_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeNomVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_SeNomVoltageLL)
#define l_flg_tst_LI1_SeFrequency_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeFrequency],\
         LIN_FLAG_BIT_OFFSET_LI1_SeFrequency)
#define l_flg_clr_LI1_SeFrequency_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeFrequency],\
         LIN_FLAG_BIT_OFFSET_LI1_SeFrequency)
#define l_flg_tst_LI1_SeMaxCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL1)
#define l_flg_clr_LI1_SeMaxCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL1)
#define l_flg_tst_LI1_SeMaxCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL2)
#define l_flg_clr_LI1_SeMaxCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL2)
#define l_flg_tst_LI1_SeMaxCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL3)
#define l_flg_clr_LI1_SeMaxCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentL3)
#define l_flg_tst_LI1_SeMaxCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentN)
#define l_flg_clr_LI1_SeMaxCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_SeMaxCurrentN)
#define l_flg_tst_LI1_SeConnectionType_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI1_SeConnectionType)
#define l_flg_clr_LI1_SeConnectionType_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI1_SeConnectionType)
#define l_flg_tst_LI1_EvMaxVoltageL1N_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageL1N)
#define l_flg_clr_LI1_EvMaxVoltageL1N_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageL1N)
#define l_flg_tst_LI1_EvMaxVoltageLL_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageLL)
#define l_flg_clr_LI1_EvMaxVoltageLL_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxVoltageLL)
#define l_flg_tst_LI1_EvFrequencies_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvFrequencies],\
         LIN_FLAG_BIT_OFFSET_LI1_EvFrequencies)
#define l_flg_clr_LI1_EvFrequencies_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvFrequencies],\
         LIN_FLAG_BIT_OFFSET_LI1_EvFrequencies)
#define l_flg_tst_LI1_EvMinVoltageL1N_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageL1N)
#define l_flg_clr_LI1_EvMinVoltageL1N_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageL1N],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageL1N)
#define l_flg_tst_LI1_EvMinVoltageLL_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageLL)
#define l_flg_clr_LI1_EvMinVoltageLL_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinVoltageLL],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinVoltageLL)
#define l_flg_tst_LI1_EvConnectionType_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI1_EvConnectionType)
#define l_flg_clr_LI1_EvConnectionType_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvConnectionType],\
         LIN_FLAG_BIT_OFFSET_LI1_EvConnectionType)
#define l_flg_tst_LI1_EvMaxCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL1)
#define l_flg_clr_LI1_EvMaxCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL1)
#define l_flg_tst_LI1_EvMaxCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL2)
#define l_flg_clr_LI1_EvMaxCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL2)
#define l_flg_tst_LI1_EvMaxCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL3)
#define l_flg_clr_LI1_EvMaxCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentL3)
#define l_flg_tst_LI1_EvMaxCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentN)
#define l_flg_clr_LI1_EvMaxCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMaxCurrentN)
#define l_flg_tst_LI1_EvMinCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL1)
#define l_flg_clr_LI1_EvMinCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL1)
#define l_flg_tst_LI1_EvMinCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL2)
#define l_flg_clr_LI1_EvMinCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL2)
#define l_flg_tst_LI1_EvMinCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL3)
#define l_flg_clr_LI1_EvMinCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvMinCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvMinCurrentL3)
#define l_flg_tst_LI1_EvInfoEntry1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry1)
#define l_flg_clr_LI1_EvInfoEntry1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry1)
#define l_flg_tst_LI1_EvInfoEntry2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry2)
#define l_flg_clr_LI1_EvInfoEntry2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry2)
#define l_flg_tst_LI1_EvInfoEntry3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry3)
#define l_flg_clr_LI1_EvInfoEntry3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry3)
#define l_flg_tst_LI1_EvInfoEntry4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry4)
#define l_flg_clr_LI1_EvInfoEntry4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry4)
#define l_flg_tst_LI1_EvInfoEntry5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry5)
#define l_flg_clr_LI1_EvInfoEntry5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry5)
#define l_flg_tst_LI1_EvInfoEntry6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry6)
#define l_flg_clr_LI1_EvInfoEntry6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoEntry6)
#define l_flg_tst_LI1_SeInfoEntry1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry1)
#define l_flg_clr_LI1_SeInfoEntry1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry1],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry1)
#define l_flg_tst_LI1_SeInfoEntry2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry2)
#define l_flg_clr_LI1_SeInfoEntry2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry2],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry2)
#define l_flg_tst_LI1_SeInfoEntry3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry3)
#define l_flg_clr_LI1_SeInfoEntry3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry3],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry3)
#define l_flg_tst_LI1_SeInfoEntry4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry4)
#define l_flg_clr_LI1_SeInfoEntry4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry4],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry4)
#define l_flg_tst_LI1_SeInfoEntry5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry5)
#define l_flg_clr_LI1_SeInfoEntry5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry5],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry5)
#define l_flg_tst_LI1_SeInfoEntry6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry6)
#define l_flg_clr_LI1_SeInfoEntry6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoEntry6],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoEntry6)
#define l_flg_tst_LI1_EvInfoPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoPageNumber)
#define l_flg_clr_LI1_EvInfoPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInfoPageNumber)
#define l_flg_tst_LI1_SeInfoPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoPageNumber)
#define l_flg_clr_LI1_SeInfoPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInfoPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInfoPageNumber)
#define l_flg_tst_LI1_CaVersion_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaVersion],\
         LIN_FLAG_BIT_OFFSET_LI1_CaVersion)
#define l_flg_clr_LI1_CaVersion_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaVersion],\
         LIN_FLAG_BIT_OFFSET_LI1_CaVersion)
#define l_flg_tst_LI1_CaResponseError_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaResponseError],\
         LIN_FLAG_BIT_OFFSET_LI1_CaResponseError)
#define l_flg_clr_LI1_CaResponseError_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaResponseError],\
         LIN_FLAG_BIT_OFFSET_LI1_CaResponseError)
#define l_flg_tst_LI1_CaMaxVoltage_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxVoltage],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxVoltage)
#define l_flg_clr_LI1_CaMaxVoltage_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxVoltage],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxVoltage)
#define l_flg_tst_LI1_CaMaxCurrentL1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL1)
#define l_flg_clr_LI1_CaMaxCurrentL1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL1],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL1)
#define l_flg_tst_LI1_CaMaxCurrentL2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL2)
#define l_flg_clr_LI1_CaMaxCurrentL2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL2],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL2)
#define l_flg_tst_LI1_CaMaxCurrentL3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL3)
#define l_flg_clr_LI1_CaMaxCurrentL3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentL3],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentL3)
#define l_flg_tst_LI1_CaMaxCurrentN_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentN)
#define l_flg_clr_LI1_CaMaxCurrentN_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_CaMaxCurrentN],\
         LIN_FLAG_BIT_OFFSET_LI1_CaMaxCurrentN)
#define l_flg_tst_LI1_StErrorPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorPageNumber)
#define l_flg_clr_LI1_StErrorPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorPageNumber)
#define l_flg_tst_LI1_StErrorCode1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode1)
#define l_flg_clr_LI1_StErrorCode1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode1)
#define l_flg_tst_LI1_StErrorCode2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode2)
#define l_flg_clr_LI1_StErrorCode2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode2)
#define l_flg_tst_LI1_StErrorCode3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode3)
#define l_flg_clr_LI1_StErrorCode3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode3)
#define l_flg_tst_LI1_StErrorCode4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode4)
#define l_flg_clr_LI1_StErrorCode4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode4)
#define l_flg_tst_LI1_StErrorCode5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode5)
#define l_flg_clr_LI1_StErrorCode5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode5)
#define l_flg_tst_LI1_StErrorCode6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode6)
#define l_flg_clr_LI1_StErrorCode6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_StErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI1_StErrorCode6)
#define l_flg_tst_LI1_EvErrorPageNumber_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorPageNumber)
#define l_flg_clr_LI1_EvErrorPageNumber_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorPageNumber],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorPageNumber)
#define l_flg_tst_LI1_EvErrorCode1_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode1)
#define l_flg_clr_LI1_EvErrorCode1_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode1],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode1)
#define l_flg_tst_LI1_EvErrorCode2_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode2)
#define l_flg_clr_LI1_EvErrorCode2_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode2],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode2)
#define l_flg_tst_LI1_EvErrorCode3_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode3)
#define l_flg_clr_LI1_EvErrorCode3_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode3],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode3)
#define l_flg_tst_LI1_EvErrorCode4_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode4)
#define l_flg_clr_LI1_EvErrorCode4_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode4],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode4)
#define l_flg_tst_LI1_EvErrorCode5_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode5)
#define l_flg_clr_LI1_EvErrorCode5_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode5],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode5)
#define l_flg_tst_LI1_EvErrorCode6_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode6)
#define l_flg_clr_LI1_EvErrorCode6_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvErrorCode6],\
         LIN_FLAG_BIT_OFFSET_LI1_EvErrorCode6)
#define l_flg_tst_LI1_SeIDPage_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDPage],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDPage)
#define l_flg_clr_LI1_SeIDPage_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDPage],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDPage)
#define l_flg_tst_LI1_SeIDByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteA)
#define l_flg_clr_LI1_SeIDByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteA)
#define l_flg_tst_LI1_SeIDByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteB)
#define l_flg_clr_LI1_SeIDByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteB)
#define l_flg_tst_LI1_SeIDByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteC)
#define l_flg_clr_LI1_SeIDByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteC)
#define l_flg_tst_LI1_SeIDByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteD)
#define l_flg_clr_LI1_SeIDByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteD)
#define l_flg_tst_LI1_SeIDByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteE)
#define l_flg_clr_LI1_SeIDByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteE)
#define l_flg_tst_LI1_SeIDByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteF)
#define l_flg_clr_LI1_SeIDByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteF)
#define l_flg_tst_LI1_SeIDByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteG)
#define l_flg_clr_LI1_SeIDByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_SeIDByteG)
#define l_flg_tst_LI1_EvIDPage_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDPage],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDPage)
#define l_flg_clr_LI1_EvIDPage_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDPage],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDPage)
#define l_flg_tst_LI1_EvIDByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteA)
#define l_flg_clr_LI1_EvIDByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteA)
#define l_flg_tst_LI1_EvIDByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteB)
#define l_flg_clr_LI1_EvIDByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteB)
#define l_flg_tst_LI1_EvIDByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteC)
#define l_flg_clr_LI1_EvIDByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteC)
#define l_flg_tst_LI1_EvIDByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteD)
#define l_flg_clr_LI1_EvIDByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteD)
#define l_flg_tst_LI1_EvIDByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteE)
#define l_flg_clr_LI1_EvIDByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteE)
#define l_flg_tst_LI1_EvIDByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteF)
#define l_flg_clr_LI1_EvIDByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteF)
#define l_flg_tst_LI1_EvIDByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteG)
#define l_flg_clr_LI1_EvIDByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvIDByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_EvIDByteG)
#define l_flg_tst_LI1_EvGridCodeStatus_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatus)
#define l_flg_clr_LI1_EvGridCodeStatus_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatus],\
         LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatus)
#define l_flg_tst_LI1_EvGridCodeStatusMod_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatusMod],\
         LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatusMod)
#define l_flg_clr_LI1_EvGridCodeStatusMod_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvGridCodeStatusMod],\
         LIN_FLAG_BIT_OFFSET_LI1_EvGridCodeStatusMod)
#define l_flg_tst_LI1_EvPwrCtrlUnitsAvail_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlUnitsAvail)
#define l_flg_clr_LI1_EvPwrCtrlUnitsAvail_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlUnitsAvail],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlUnitsAvail)
#define l_flg_tst_LI1_EvPwrCtrlModesAvail_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModesAvail)
#define l_flg_clr_LI1_EvPwrCtrlModesAvail_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModesAvail],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModesAvail)
#define l_flg_tst_LI1_EvPwrCtrlModeAck_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModeAck],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModeAck)
#define l_flg_clr_LI1_EvPwrCtrlModeAck_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvPwrCtrlModeAck],\
         LIN_FLAG_BIT_OFFSET_LI1_EvPwrCtrlModeAck)
#define l_flg_tst_LI1_EvInverterState_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInverterState],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInverterState)
#define l_flg_clr_LI1_EvInverterState_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvInverterState],\
         LIN_FLAG_BIT_OFFSET_LI1_EvInverterState)
#define l_flg_tst_LI1_EvJ3072ByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteA)
#define l_flg_clr_LI1_EvJ3072ByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteA)
#define l_flg_tst_LI1_EvJ3072ByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteB)
#define l_flg_clr_LI1_EvJ3072ByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteB)
#define l_flg_tst_LI1_EvJ3072ByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteC)
#define l_flg_clr_LI1_EvJ3072ByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteC)
#define l_flg_tst_LI1_EvJ3072ByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteD)
#define l_flg_clr_LI1_EvJ3072ByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteD)
#define l_flg_tst_LI1_EvJ3072ByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteE)
#define l_flg_clr_LI1_EvJ3072ByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteE)
#define l_flg_tst_LI1_EvJ3072ByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteF)
#define l_flg_clr_LI1_EvJ3072ByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteF)
#define l_flg_tst_LI1_EvJ3072ByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteG)
#define l_flg_clr_LI1_EvJ3072ByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072ByteG)
#define l_flg_tst_LI1_EvJ3072Page_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072Page)
#define l_flg_clr_LI1_EvJ3072Page_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_EvJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI1_EvJ3072Page)
#define l_flg_tst_LI1_SeGridCodeRequest_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeGridCodeRequest],\
         LIN_FLAG_BIT_OFFSET_LI1_SeGridCodeRequest)
#define l_flg_clr_LI1_SeGridCodeRequest_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeGridCodeRequest],\
         LIN_FLAG_BIT_OFFSET_LI1_SeGridCodeRequest)
#define l_flg_tst_LI1_SePwrCtrlMode_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlMode],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlMode)
#define l_flg_clr_LI1_SePwrCtrlMode_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlMode],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlMode)
#define l_flg_tst_LI1_SePwrCtrlAuth_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlAuth],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlAuth)
#define l_flg_clr_LI1_SePwrCtrlAuth_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlAuth],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlAuth)
#define l_flg_tst_LI1_SeInverterRequest_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInverterRequest],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInverterRequest)
#define l_flg_clr_LI1_SeInverterRequest_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeInverterRequest],\
         LIN_FLAG_BIT_OFFSET_LI1_SeInverterRequest)
#define l_flg_tst_LI1_SeJ3072ByteA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteA)
#define l_flg_clr_LI1_SeJ3072ByteA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteA)
#define l_flg_tst_LI1_SeJ3072ByteB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteB)
#define l_flg_clr_LI1_SeJ3072ByteB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteB)
#define l_flg_tst_LI1_SeJ3072ByteC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteC)
#define l_flg_clr_LI1_SeJ3072ByteC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteC)
#define l_flg_tst_LI1_SeJ3072ByteD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteD)
#define l_flg_clr_LI1_SeJ3072ByteD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteD)
#define l_flg_tst_LI1_SeJ3072ByteE_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteE)
#define l_flg_clr_LI1_SeJ3072ByteE_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteE],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteE)
#define l_flg_tst_LI1_SeJ3072ByteF_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteF)
#define l_flg_clr_LI1_SeJ3072ByteF_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteF],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteF)
#define l_flg_tst_LI1_SeJ3072ByteG_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteG)
#define l_flg_clr_LI1_SeJ3072ByteG_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072ByteG],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072ByteG)
#define l_flg_tst_LI1_SeJ3072Page_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072Page)
#define l_flg_clr_LI1_SeJ3072Page_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeJ3072Page],\
         LIN_FLAG_BIT_OFFSET_LI1_SeJ3072Page)
#define l_flg_tst_LI1_SePwrCtrlUnits_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlUnits],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlUnits)
#define l_flg_clr_LI1_SePwrCtrlUnits_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SePwrCtrlUnits],\
         LIN_FLAG_BIT_OFFSET_LI1_SePwrCtrlUnits)
#define l_flg_tst_LI1_SeTargets1ElementA_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementA)
#define l_flg_clr_LI1_SeTargets1ElementA_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementA],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementA)
#define l_flg_tst_LI1_SeTargets1ElementB_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementB)
#define l_flg_clr_LI1_SeTargets1ElementB_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementB],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementB)
#define l_flg_tst_LI1_SeTargets1ElementC_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementC)
#define l_flg_clr_LI1_SeTargets1ElementC_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementC],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementC)
#define l_flg_tst_LI1_SeTargets1ElementD_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementD)
#define l_flg_clr_LI1_SeTargets1ElementD_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTargets1ElementD],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTargets1ElementD)
#define l_flg_tst_LI1_SeTimeStamp_flag() \
         LIN_TEST_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTimeStamp],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTimeStamp)
#define l_flg_clr_LI1_SeTimeStamp_flag() \
         LIN_CLEAR_BIT(lin_flag_handle_tbl[LIN_FLAG_BYTE_OFFSET_LI1_SeTimeStamp],\
         LIN_FLAG_BIT_OFFSET_LI1_SeTimeStamp)



/* Frame flag APIs */
   /* Interface_name = LI0 */
 #define l_flg_tst_LI0_SeVersionList_flag() \
          lin_frame_flag_tbl[LI0_SeVersionList]
 #define l_flg_clr_LI0_SeVersionList_flag() \
          lin_frame_flag_tbl[LI0_SeVersionList] = 0
 #define l_flg_tst_LI0_EvVersionList_flag() \
          lin_frame_flag_tbl[LI0_EvVersionList]
 #define l_flg_clr_LI0_EvVersionList_flag() \
          lin_frame_flag_tbl[LI0_EvVersionList] = 0
 #define l_flg_tst_LI0_SeStatus_flag() \
          lin_frame_flag_tbl[LI0_SeStatus]
 #define l_flg_clr_LI0_SeStatus_flag() \
          lin_frame_flag_tbl[LI0_SeStatus] = 0
 #define l_flg_tst_LI0_EvStatus_flag() \
          lin_frame_flag_tbl[LI0_EvStatus]
 #define l_flg_clr_LI0_EvStatus_flag() \
          lin_frame_flag_tbl[LI0_EvStatus] = 0
 #define l_flg_tst_LI0_EvPresentCurrents_flag() \
          lin_frame_flag_tbl[LI0_EvPresentCurrents]
 #define l_flg_clr_LI0_EvPresentCurrents_flag() \
          lin_frame_flag_tbl[LI0_EvPresentCurrents] = 0
 #define l_flg_tst_LI0_SeNomVoltages_flag() \
          lin_frame_flag_tbl[LI0_SeNomVoltages]
 #define l_flg_clr_LI0_SeNomVoltages_flag() \
          lin_frame_flag_tbl[LI0_SeNomVoltages] = 0
 #define l_flg_tst_LI0_SeMaxCurrents_flag() \
          lin_frame_flag_tbl[LI0_SeMaxCurrents]
 #define l_flg_clr_LI0_SeMaxCurrents_flag() \
          lin_frame_flag_tbl[LI0_SeMaxCurrents] = 0
 #define l_flg_tst_LI0_EvMaxVoltages_flag() \
          lin_frame_flag_tbl[LI0_EvMaxVoltages]
 #define l_flg_clr_LI0_EvMaxVoltages_flag() \
          lin_frame_flag_tbl[LI0_EvMaxVoltages] = 0
 #define l_flg_tst_LI0_EvMinVoltages_flag() \
          lin_frame_flag_tbl[LI0_EvMinVoltages]
 #define l_flg_clr_LI0_EvMinVoltages_flag() \
          lin_frame_flag_tbl[LI0_EvMinVoltages] = 0
 #define l_flg_tst_LI0_EvMaxMinCurrents_flag() \
          lin_frame_flag_tbl[LI0_EvMaxMinCurrents]
 #define l_flg_clr_LI0_EvMaxMinCurrents_flag() \
          lin_frame_flag_tbl[LI0_EvMaxMinCurrents] = 0
 #define l_flg_tst_LI0_CaProperties_flag() \
          lin_frame_flag_tbl[LI0_CaProperties]
 #define l_flg_clr_LI0_CaProperties_flag() \
          lin_frame_flag_tbl[LI0_CaProperties] = 0
 #define l_flg_tst_LI0_SeInfoList_flag() \
          lin_frame_flag_tbl[LI0_SeInfoList]
 #define l_flg_clr_LI0_SeInfoList_flag() \
          lin_frame_flag_tbl[LI0_SeInfoList] = 0
 #define l_flg_tst_LI0_EvInfoList_flag() \
          lin_frame_flag_tbl[LI0_EvInfoList]
 #define l_flg_clr_LI0_EvInfoList_flag() \
          lin_frame_flag_tbl[LI0_EvInfoList] = 0
 #define l_flg_tst_LI0_StErrorList_flag() \
          lin_frame_flag_tbl[LI0_StErrorList]
 #define l_flg_clr_LI0_StErrorList_flag() \
          lin_frame_flag_tbl[LI0_StErrorList] = 0
 #define l_flg_tst_LI0_EvErrorList_flag() \
          lin_frame_flag_tbl[LI0_EvErrorList]
 #define l_flg_clr_LI0_EvErrorList_flag() \
          lin_frame_flag_tbl[LI0_EvErrorList] = 0
 #define l_flg_tst_LI0_EvID_flag() \
          lin_frame_flag_tbl[LI0_EvID]
 #define l_flg_clr_LI0_EvID_flag() \
          lin_frame_flag_tbl[LI0_EvID] = 0
 #define l_flg_tst_LI0_SeID_flag() \
          lin_frame_flag_tbl[LI0_SeID]
 #define l_flg_clr_LI0_SeID_flag() \
          lin_frame_flag_tbl[LI0_SeID] = 0
 #define l_flg_tst_LI0_EvModeCtrl_flag() \
          lin_frame_flag_tbl[LI0_EvModeCtrl]
 #define l_flg_clr_LI0_EvModeCtrl_flag() \
          lin_frame_flag_tbl[LI0_EvModeCtrl] = 0
 #define l_flg_tst_LI0_SeModeCtrl_flag() \
          lin_frame_flag_tbl[LI0_SeModeCtrl]
 #define l_flg_clr_LI0_SeModeCtrl_flag() \
          lin_frame_flag_tbl[LI0_SeModeCtrl] = 0
 #define l_flg_tst_LI0_EvJ3072_flag() \
          lin_frame_flag_tbl[LI0_EvJ3072]
 #define l_flg_clr_LI0_EvJ3072_flag() \
          lin_frame_flag_tbl[LI0_EvJ3072] = 0
 #define l_flg_tst_LI0_SeJ3072_flag() \
          lin_frame_flag_tbl[LI0_SeJ3072]
 #define l_flg_clr_LI0_SeJ3072_flag() \
          lin_frame_flag_tbl[LI0_SeJ3072] = 0
 #define l_flg_tst_LI0_SeTargets1_flag() \
          lin_frame_flag_tbl[LI0_SeTargets1]
 #define l_flg_clr_LI0_SeTargets1_flag() \
          lin_frame_flag_tbl[LI0_SeTargets1] = 0
 #define l_flg_tst_LI0_MasterReq_flag() \
          lin_frame_flag_tbl[LI0_MasterReq]
 #define l_flg_clr_LI0_MasterReq_flag() \
          lin_frame_flag_tbl[LI0_MasterReq] = 0
 #define l_flg_tst_LI0_SlaveResp_flag() \
          lin_frame_flag_tbl[LI0_SlaveResp]
 #define l_flg_clr_LI0_SlaveResp_flag() \
          lin_frame_flag_tbl[LI0_SlaveResp] = 0
   /* Interface_name = LI1 */
 #define l_flg_tst_LI1_SeVersionList_flag() \
          lin_frame_flag_tbl[LI1_SeVersionList]
 #define l_flg_clr_LI1_SeVersionList_flag() \
          lin_frame_flag_tbl[LI1_SeVersionList] = 0
 #define l_flg_tst_LI1_EvVersionList_flag() \
          lin_frame_flag_tbl[LI1_EvVersionList]
 #define l_flg_clr_LI1_EvVersionList_flag() \
          lin_frame_flag_tbl[LI1_EvVersionList] = 0
 #define l_flg_tst_LI1_SeStatus_flag() \
          lin_frame_flag_tbl[LI1_SeStatus]
 #define l_flg_clr_LI1_SeStatus_flag() \
          lin_frame_flag_tbl[LI1_SeStatus] = 0
 #define l_flg_tst_LI1_EvStatus_flag() \
          lin_frame_flag_tbl[LI1_EvStatus]
 #define l_flg_clr_LI1_EvStatus_flag() \
          lin_frame_flag_tbl[LI1_EvStatus] = 0
 #define l_flg_tst_LI1_EvPresentCurrents_flag() \
          lin_frame_flag_tbl[LI1_EvPresentCurrents]
 #define l_flg_clr_LI1_EvPresentCurrents_flag() \
          lin_frame_flag_tbl[LI1_EvPresentCurrents] = 0
 #define l_flg_tst_LI1_SeNomVoltages_flag() \
          lin_frame_flag_tbl[LI1_SeNomVoltages]
 #define l_flg_clr_LI1_SeNomVoltages_flag() \
          lin_frame_flag_tbl[LI1_SeNomVoltages] = 0
 #define l_flg_tst_LI1_SeMaxCurrents_flag() \
          lin_frame_flag_tbl[LI1_SeMaxCurrents]
 #define l_flg_clr_LI1_SeMaxCurrents_flag() \
          lin_frame_flag_tbl[LI1_SeMaxCurrents] = 0
 #define l_flg_tst_LI1_EvMaxVoltages_flag() \
          lin_frame_flag_tbl[LI1_EvMaxVoltages]
 #define l_flg_clr_LI1_EvMaxVoltages_flag() \
          lin_frame_flag_tbl[LI1_EvMaxVoltages] = 0
 #define l_flg_tst_LI1_EvMinVoltages_flag() \
          lin_frame_flag_tbl[LI1_EvMinVoltages]
 #define l_flg_clr_LI1_EvMinVoltages_flag() \
          lin_frame_flag_tbl[LI1_EvMinVoltages] = 0
 #define l_flg_tst_LI1_EvMaxMinCurrents_flag() \
          lin_frame_flag_tbl[LI1_EvMaxMinCurrents]
 #define l_flg_clr_LI1_EvMaxMinCurrents_flag() \
          lin_frame_flag_tbl[LI1_EvMaxMinCurrents] = 0
 #define l_flg_tst_LI1_CaProperties_flag() \
          lin_frame_flag_tbl[LI1_CaProperties]
 #define l_flg_clr_LI1_CaProperties_flag() \
          lin_frame_flag_tbl[LI1_CaProperties] = 0
 #define l_flg_tst_LI1_SeInfoList_flag() \
          lin_frame_flag_tbl[LI1_SeInfoList]
 #define l_flg_clr_LI1_SeInfoList_flag() \
          lin_frame_flag_tbl[LI1_SeInfoList] = 0
 #define l_flg_tst_LI1_EvInfoList_flag() \
          lin_frame_flag_tbl[LI1_EvInfoList]
 #define l_flg_clr_LI1_EvInfoList_flag() \
          lin_frame_flag_tbl[LI1_EvInfoList] = 0
 #define l_flg_tst_LI1_StErrorList_flag() \
          lin_frame_flag_tbl[LI1_StErrorList]
 #define l_flg_clr_LI1_StErrorList_flag() \
          lin_frame_flag_tbl[LI1_StErrorList] = 0
 #define l_flg_tst_LI1_EvErrorList_flag() \
          lin_frame_flag_tbl[LI1_EvErrorList]
 #define l_flg_clr_LI1_EvErrorList_flag() \
          lin_frame_flag_tbl[LI1_EvErrorList] = 0
 #define l_flg_tst_LI1_EvID_flag() \
          lin_frame_flag_tbl[LI1_EvID]
 #define l_flg_clr_LI1_EvID_flag() \
          lin_frame_flag_tbl[LI1_EvID] = 0
 #define l_flg_tst_LI1_SeID_flag() \
          lin_frame_flag_tbl[LI1_SeID]
 #define l_flg_clr_LI1_SeID_flag() \
          lin_frame_flag_tbl[LI1_SeID] = 0
 #define l_flg_tst_LI1_EvModeCtrl_flag() \
          lin_frame_flag_tbl[LI1_EvModeCtrl]
 #define l_flg_clr_LI1_EvModeCtrl_flag() \
          lin_frame_flag_tbl[LI1_EvModeCtrl] = 0
 #define l_flg_tst_LI1_SeModeCtrl_flag() \
          lin_frame_flag_tbl[LI1_SeModeCtrl]
 #define l_flg_clr_LI1_SeModeCtrl_flag() \
          lin_frame_flag_tbl[LI1_SeModeCtrl] = 0
 #define l_flg_tst_LI1_EvJ3072_flag() \
          lin_frame_flag_tbl[LI1_EvJ3072]
 #define l_flg_clr_LI1_EvJ3072_flag() \
          lin_frame_flag_tbl[LI1_EvJ3072] = 0
 #define l_flg_tst_LI1_SeJ3072_flag() \
          lin_frame_flag_tbl[LI1_SeJ3072]
 #define l_flg_clr_LI1_SeJ3072_flag() \
          lin_frame_flag_tbl[LI1_SeJ3072] = 0
 #define l_flg_tst_LI1_SeTargets1_flag() \
          lin_frame_flag_tbl[LI1_SeTargets1]
 #define l_flg_clr_LI1_SeTargets1_flag() \
          lin_frame_flag_tbl[LI1_SeTargets1] = 0
 #define l_flg_tst_LI1_MasterReq_flag() \
          lin_frame_flag_tbl[LI1_MasterReq]
 #define l_flg_clr_LI1_MasterReq_flag() \
          lin_frame_flag_tbl[LI1_MasterReq] = 0
 #define l_flg_tst_LI1_SlaveResp_flag() \
          lin_frame_flag_tbl[LI1_SlaveResp]
 #define l_flg_clr_LI1_SlaveResp_flag() \
          lin_frame_flag_tbl[LI1_SlaveResp] = 0



/* SCHEDULE MANAGEMENT */
#define l_sch_tick_LI0() l_sch_tick(LI0)
#define l_sch_tick_LI1() l_sch_tick(LI1)


#define l_sch_set_LI0(schedule, entry) l_sch_set(LI0, schedule, entry)
#define l_sch_set_LI1(schedule, entry) l_sch_set(LI1, schedule, entry)

/* INTERFACE MANAGEMENT */
#define l_ifc_init_LI0() l_ifc_init(LI0)
#define l_ifc_init_LI1() l_ifc_init(LI1)


#define l_ifc_goto_sleep_LI0() l_ifc_goto_sleep(LI0)
#define l_ifc_goto_sleep_LI1() l_ifc_goto_sleep(LI1)

#define l_ifc_wake_up_LI0() l_ifc_wake_up(LI0)
#define l_ifc_wake_up_LI1() l_ifc_wake_up(LI1)


#define l_ifc_rx_LI0() l_ifc_rx(LI0)
#define l_ifc_rx_LI1() l_ifc_rx(LI1)


#define l_ifc_tx_LI0() l_ifc_tx(LI0)
#define l_ifc_tx_LI1() l_ifc_tx(LI1)


#define l_ifc_aux_LI0() l_ifc_aux(LI0)
#define l_ifc_aux_LI1() l_ifc_aux(LI1)


#define l_ifc_read_status_LI0() l_ifc_read_status(LI0)
#define l_ifc_read_status_LI1() l_ifc_read_status(LI1)


#endif    /* _LIN_CFG_H_ */