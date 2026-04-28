// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"

#if defined(VTSS_FEATURE_ATS)

vtss_rc vtss_ats_inst_create(vtss_state_t *vtss_state) { return VTSS_RC_OK; }

static vtss_rc vtss_ats_id_check(const vtss_ats_id_t ats_id)
{
    if (ats_id >= VTSS_ATS_CNT) {
        VTSS_E("illegal ats_id: %u", ats_id);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_ats_stream_get(const vtss_inst_t      inst,
                            const vtss_ats_id_t    ats_id,
                            vtss_ats_conf_t *const conf)
{
    vtss_rc       rc = VTSS_RC_OK;
    vtss_state_t *vtss_state;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK &&
        (rc = vtss_ats_id_check(ats_id)) == VTSS_RC_OK &&
        (rc = vtss_cil_ats_stream_get(vtss_state, ats_id)) == VTSS_RC_OK) {
        *conf = vtss_state->ats.conf[ats_id];
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ats_stream_add(const vtss_inst_t            inst,
                            const vtss_ats_id_t          ats_id,
                            const vtss_ats_conf_t *const conf)
{
    vtss_rc       rc = VTSS_RC_OK;
    vtss_state_t *vtss_state;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK &&
        (rc = vtss_ats_id_check(ats_id)) == VTSS_RC_OK &&
        (rc = vtss_port_no_check(vtss_state, conf->port_no)) == VTSS_RC_OK) {
        if (vtss_state->hqos.port_conf[conf->port_no].sch_mode == VTSS_HQOS_SCH_MODE_HIERARCHICAL) {
            VTSS_E("ats_id %u: port %u is in HQoS Hierarchical mode. ATS requires Normal mode",
                   ats_id, conf->port_no);
            rc = VTSS_RC_ERROR;
        } else {
            vtss_state->ats.conf[ats_id] = *conf;
            rc = vtss_cil_ats_stream_add(vtss_state, ats_id);
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ats_stream_del(const vtss_inst_t inst, const vtss_ats_id_t ats_id)
{
    vtss_rc       rc = VTSS_RC_OK;
    vtss_state_t *vtss_state;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK &&
        (rc = vtss_ats_id_check(ats_id)) == VTSS_RC_OK) {
        vtss_ats_conf_t empty = {0};
        vtss_state->ats.conf[ats_id] = empty;
        rc = vtss_cil_ats_stream_del(vtss_state, ats_id);
    }
    VTSS_EXIT();
    return rc;
}

#endif /* VTSS_FEATURE_ATS */
