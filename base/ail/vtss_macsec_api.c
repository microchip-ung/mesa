// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_MACSEC
#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"
#include "vtss_util.h"

#if defined(VTSS_FEATURE_MACSEC)

/* - Instance create and initialization ---------------------------- */

vtss_rc vtss_macsec_inst_create(struct vtss_state_s *vtss_state)
{
    if (vtss_state->create_pre) {
        // Preprocessing
        return VTSS_RC_OK;
    }

    return VTSS_RC_OK;
}

void vtss_macsec_debug_print(struct vtss_state_s           *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info)
{
    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_MACSEC)) {
        return;
    }

    pr("MACsec AIL coming up...\n");
    pr("\n");
}
#endif /* VTSS_FEATURE_MACSEC */
