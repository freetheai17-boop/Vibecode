#pragma once

// GoldSrc / cs16-client types. Include dirs are expected to match cl_dll CMake:
// common, engine, pm_shared, public, cl_dll/include.
// Relative fallbacks keep this header usable before CMake is wired.

#include "internal/platform.h"

#ifndef VECTOR_H
#define VECTOR_H
#endif

typedef int (*pfnUserMsgHook)(const char *pszName, int iSize, void *pbuf);

#if defined(__has_include)
#  if __has_include("mathlib.h")
#    include "mathlib.h"
#    include "const.h"
#    include "wrect.h"
// Ensure netsrc_s is visible before cdll_int.h / APIProxy.h (Windows used to skip it).
#    include "enums.h"
#    include "cdll_int.h"
#    include "entity_types.h"
#    include "pmtrace.h"
#    include "pm_defs.h"
#    include "pm_movevars.h"
#    include "studio.h"
#    include "triangleapi.h"
#    include "cvardef.h"
#    include "com_model.h"
#    include "event_api.h"
#    include "screenfade.h"
#    include "net_api.h"
#    include "con_nprint.h"
#    include "r_studioint.h"
#    include "cl_entity.h"
#    include "usercmd.h"
#  else
#    include "../../../common/mathlib.h"
#    include "../../../common/const.h"
#    include "../../../common/wrect.h"
#    include "../../../common/enums.h"
#    include "../../../engine/cdll_int.h"
#    include "../../../common/entity_types.h"
#    include "../../../common/pmtrace.h"
#    include "../../../pm_shared/pm_defs.h"
#    include "../../../pm_shared/pm_movevars.h"
#    include "../../../engine/studio.h"
#    include "../../../common/triangleapi.h"
#    include "../../../common/cvardef.h"
#    include "../../../common/com_model.h"
#    include "../../../common/event_api.h"
#    include "../../../common/screenfade.h"
#    include "../../../common/net_api.h"
#    include "../../../common/con_nprint.h"
#    include "../../../common/r_studioint.h"
#    include "../../../common/cl_entity.h"
#    include "../../../common/usercmd.h"
#  endif
#else
#  include "../../../common/mathlib.h"
#  include "../../../common/const.h"
#  include "../../../common/wrect.h"
#  include "../../../common/enums.h"
#  include "../../../engine/cdll_int.h"
#  include "../../../common/entity_types.h"
#  include "../../../common/pmtrace.h"
#  include "../../../pm_shared/pm_defs.h"
#  include "../../../pm_shared/pm_movevars.h"
#  include "../../../engine/studio.h"
#  include "../../../common/triangleapi.h"
#  include "../../../common/cvardef.h"
#  include "../../../common/com_model.h"
#  include "../../../common/event_api.h"
#  include "../../../common/screenfade.h"
#  include "../../../common/net_api.h"
#  include "../../../common/con_nprint.h"
#  include "../../../common/r_studioint.h"
#  include "../../../common/cl_entity.h"
#  include "../../../common/usercmd.h"
#endif

extern cl_enginefunc_t gEngfuncs;
