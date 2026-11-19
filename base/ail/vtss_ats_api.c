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
        (rc = vtss_ats_id_check(ats_id)) == VTSS_RC_OK) {
        *conf = vtss_state->ats.conf[ats_id];
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ats_stream_set(const vtss_inst_t            inst,
                            const vtss_ats_id_t          ats_id,
                            const vtss_ats_conf_t *const conf)
{
    vtss_rc       rc = VTSS_RC_OK;
    vtss_state_t *vtss_state;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK &&
        (rc = vtss_ats_id_check(ats_id)) == VTSS_RC_OK) {
        vtss_port_no_t  port_no;
        vtss_ats_conf_t old_conf = vtss_state->ats.conf[ats_id];
        BOOL            empty = TRUE;

        for (port_no = VTSS_PORT_NO_START; port_no < VTSS_PORT_ARRAY_SIZE; port_no++) {
            empty = (empty && !conf->port_list[port_no]);
        }
        for (port_no = VTSS_PORT_NO_START; port_no < VTSS_PORT_ARRAY_SIZE; port_no++) {
            if (!conf->port_list[port_no] && !(empty && port_no < vtss_state->port_count)) {
                continue;
            }
            if ((rc = vtss_port_no_check(vtss_state, port_no)) != VTSS_RC_OK) {
                break;
            }
            if (conf->enable &&
                vtss_state->hqos.port_conf[port_no].sch_mode == VTSS_HQOS_SCH_MODE_HIERARCHICAL) {
                VTSS_E("ats_id %u: port %u is in HQoS Hierarchical mode. ATS requires Normal mode",
                       ats_id, port_no);
                rc = VTSS_RC_ERROR;
                break;
            }
        }
        if (rc == VTSS_RC_OK) {
            vtss_state->ats.conf[ats_id] = *conf;
            if ((rc = vtss_cil_ats_stream_set(vtss_state, ats_id)) != VTSS_RC_OK) {
                vtss_state->ats.conf[ats_id] = old_conf;
                (void)vtss_cil_ats_stream_set(vtss_state, ats_id);
            }
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ats_port_counters_get(const vtss_inst_t               inst,
                                   const vtss_port_no_t            port_no,
                                   vtss_ats_port_counters_t *const counters)
{
    vtss_rc       rc;
    vtss_state_t *vtss_state;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        rc = vtss_cil_ats_port_counters_get(vtss_state, port_no, counters);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ats_port_counters_clear(const vtss_inst_t inst, const vtss_port_no_t port_no)
{
    vtss_rc       rc;
    vtss_state_t *vtss_state;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        rc = vtss_cil_ats_port_counters_clear(vtss_state, port_no);
    }
    VTSS_EXIT();
    return rc;
}

#endif /* VTSS_FEATURE_ATS */
