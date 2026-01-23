// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_MACSEC
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_FA) && defined(VTSS_FEATURE_MACSEC)

/* - CIL functions ------------------------------------------------- */

/* - Debug print --------------------------------------------------- */

static vtss_rc fa_debug_macsec(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
    pr("MACsec CIL coming up...\n");
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_macsec_debug_print(vtss_state_t                  *vtss_state,
                                   lmu_ss_t                      *ss,
                                   const vtss_debug_info_t *const info)
{
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_MACSEC, fa_debug_macsec, vtss_state, ss, info));
    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

static vtss_rc fa_macsec_port_map_set(vtss_state_t *vtss_state) { return VTSS_RC_OK; }

static vtss_rc fa_macsec_init(vtss_state_t *vtss_state) { return VTSS_RC_OK; }

vtss_rc vtss_fa_macsec_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    switch (cmd) {
    case VTSS_INIT_CMD_CREATE: break;
    case VTSS_INIT_CMD_INIT:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_INIT, 90);
        VTSS_RC(fa_macsec_init(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_INIT, 90);
        break;
    case VTSS_INIT_CMD_PORT_MAP:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_PMAP, 90);
        VTSS_RC(fa_macsec_port_map_set(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_PMAP, 90);
        break;
    case VTSS_INIT_CMD_POLL:
    default:
        // Empty on purpose
        break;
    }
    return VTSS_RC_OK;
}
#endif // VTSS_ARCH_FA
