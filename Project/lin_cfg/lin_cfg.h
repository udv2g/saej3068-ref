#include "config.h"

#ifdef EV_CONFIG

#include "lin_cfg_ev.h"

#else //SE_CONFIG 

#include "lin_cfg_evse.h"

#endif

#ifndef _LIN_CFG_FRAME_ID_GUARD_
#define _LIN_CFG_FRAME_ID_GUARD_
/* EvID is frame 15 and SeID is frame 16 (J3068/1 Table 1, J3068/2 Table 2), so EvID
   must precede SeID in l_frame_handle.  Fails the build if lin_cfg regeneration
   transposes them again. */
typedef char j3068_evid_must_precede_seid[
  ((int)LI0_SeID == (int)LI0_EvID + 1 && (int)LI1_SeID == (int)LI1_EvID + 1) ? 1 : -1];
#endif