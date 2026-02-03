// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_MACSEC
#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"
#include "vtss_util.h"

#if defined(VTSS_FEATURE_MAC_SEC)

/* - MAC Security Entity (SecY) management ---------------------------------- */

vtss_rc vtss_mac_sec_secy_conf_add(const vtss_inst_t               inst,
                                   vtss_mac_sec_port_t             port,
                                   const vtss_mac_sec_secy_conf_t *conf)
{
    vtss_state_t        *vtss_state;
    vtss_rc              rc;
    u16                  i;
    u8                   lport_old = VTSS_MAC_SEC_PORT_CNT;
    BOOL                 lport_free[VTSS_MAC_SEC_PORT_CNT];
    BOOL                 vport_free[VTSS_MAC_SEC_SECY_CNT];
    vtss_mac_sec_secy_t *e, *f = NULL;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        for (i = 0; i < VTSS_MAC_SEC_PORT_CNT; i++) {
            lport_free[i] = TRUE;
        }
        for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
            vport_free[i] = TRUE;
        }
        for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
            e = &vtss_state->mac_sec.secy_table[i];
            if (e->enable) {
                lport_free[e->lport] = FALSE;
                vport_free[e->vport] = FALSE;
                if (e->port.port_no == port.port_no) {
                    lport_old = e->lport;
                    if (e->port.port_id == port.port_id) {
                        f = e;
                        break;
                    }
                }
            } else if (f == NULL) {
                // First free entry found
                f = e;
            } else {
                // Empty on purpose
            }
        }
        if (f != NULL && !f->enable) {
            // New SecY, allocate lport/vport
            if (lport_old < VTSS_MAC_SEC_PORT_CNT) {
                f->lport = lport_old;
            } else {
                e = f;
                f = NULL;
                for (i = 0; i < VTSS_MAC_SEC_PORT_CNT; i++) {
                    if (lport_free[i]) {
                        f = e;
                        f->lport = i;
                        break;
                    }
                }
            }
            if (f != NULL) {
                e = f;
                f = NULL;
                for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
                    if (vport_free[i]) {
                        f = e;
                        f->vport = i;
                        break;
                    }
                }
            }
        }
        if (f == NULL) {
            // No more resources
            rc = VTSS_RC_ERROR;
        } else {
            // Update SecY
            f->enable = TRUE;
            f->port = port;
            f->conf = *conf;
            rc = vtss_cil_mac_sec_secy_conf_set(vtss_state, f);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_get(const vtss_inst_t         inst,
                                   vtss_mac_sec_port_t       port,
                                   vtss_mac_sec_secy_conf_t *conf)
{
    return VTSS_RC_OK;
}

// Delete SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_del(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    return VTSS_RC_OK;
}

// Set SecY controlled port state
vtss_rc vtss_mac_sec_secy_ctrl_set(const vtss_inst_t               inst,
                                   vtss_mac_sec_port_t             port,
                                   const vtss_mac_sec_secy_ctrl_t *ctrl)
{
    return VTSS_RC_OK;
}

// Get SecY controlled port state
vtss_rc vtss_mac_sec_secy_ctrl_get(const vtss_inst_t         inst,
                                   vtss_mac_sec_port_t       port,
                                   vtss_mac_sec_secy_ctrl_t *ctrl)
{
    return VTSS_RC_OK;
}

// Get SecY port status
vtss_rc vtss_mac_sec_secy_port_status_get(const vtss_inst_t                inst,
                                          vtss_mac_sec_port_t              port,
                                          vtss_mac_sec_secy_port_status_t *status)
{
    return VTSS_RC_OK;
}

/* - Secure Channel (SC) management ----------------------------------------- */

// Add Rx SC to SecY
vtss_rc vtss_mac_sec_rx_sc_add(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci)
{
    return VTSS_RC_OK;
}

// Delete Rx SC from SecY
vtss_rc vtss_mac_sec_rx_sc_del(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci)
{
    return VTSS_RC_OK;
}

// Get Rx SC status
vtss_rc vtss_mac_sec_rx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_rx_sc_status_t *status)
{
    return VTSS_RC_OK;
}

// Add Tx SC to SecY (maximum one)
vtss_rc vtss_mac_sec_tx_sc_add(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    return VTSS_RC_OK;
}

// Delete Tx SC from SecY
vtss_rc vtss_mac_sec_tx_sc_del(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    return VTSS_RC_OK;
}

// Get Tx SC status
vtss_rc vtss_mac_sec_tx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_tx_sc_status_t *status)
{
    return VTSS_RC_OK;
}

/* - Secure Association (SA) management ------------------------------------- */

// Add Rx SA to Rx SC
vtss_rc vtss_mac_sec_rx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               const vtss_mac_sec_sci_t        *sci,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_rx_sa_conf_t *conf)
{
    return VTSS_RC_OK;
}

// Get Rx SA from Rx SC
vtss_rc vtss_mac_sec_rx_sa_get(const vtss_inst_t          inst,
                               vtss_mac_sec_port_t        port,
                               const vtss_mac_sec_sci_t  *sci,
                               vtss_mac_sec_an_t          an,
                               vtss_mac_sec_rx_sa_conf_t *conf)
{
    return VTSS_RC_OK;
}

// Delete Rx SA from Rx SC
vtss_rc vtss_mac_sec_rx_sa_del(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci,
                               vtss_mac_sec_an_t         an)
{
    return VTSS_RC_OK;
}

// Set Rx SA control
vtss_rc vtss_mac_sec_rx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    const vtss_mac_sec_sci_t        *sci,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_rx_sa_ctrl_t *ctrl)
{
    return VTSS_RC_OK;
}

// Get Rx SA control
vtss_rc vtss_mac_sec_rx_sa_ctrl_get(const vtss_inst_t          inst,
                                    vtss_mac_sec_port_t        port,
                                    const vtss_mac_sec_sci_t  *sci,
                                    vtss_mac_sec_an_t          an,
                                    vtss_mac_sec_rx_sa_ctrl_t *ctrl)
{
    return VTSS_RC_OK;
}

// Get Rx SA status
vtss_rc vtss_mac_sec_rx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_rx_sa_status_t *status)
{
    return VTSS_RC_OK;
}

// Add Tx SA to Rx SC
vtss_rc vtss_mac_sec_tx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_tx_sa_conf_t *conf)
{
    return VTSS_RC_OK;
}

// Get Tx SA from Rx SC
vtss_rc vtss_mac_sec_tx_sa_get(const vtss_inst_t          inst,
                               vtss_mac_sec_port_t        port,
                               vtss_mac_sec_an_t          an,
                               vtss_mac_sec_tx_sa_conf_t *conf)
{
    return VTSS_RC_OK;
}

// Delete Tx SA from Rx SC
vtss_rc vtss_mac_sec_tx_sa_del(const vtss_inst_t   inst,
                               vtss_mac_sec_port_t port,
                               vtss_mac_sec_an_t   an)
{
    return VTSS_RC_OK;
}

// Set Tx SA control
vtss_rc vtss_mac_sec_tx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_tx_sa_ctrl_t *ctrl)
{
    return VTSS_RC_OK;
}

// Get Tx SA control
vtss_rc vtss_mac_sec_tx_sa_ctrl_get(const vtss_inst_t          inst,
                                    vtss_mac_sec_port_t        port,
                                    vtss_mac_sec_an_t          an,
                                    vtss_mac_sec_tx_sa_ctrl_t *ctrl)
{
    return VTSS_RC_OK;
}

// Get Tx SA status
vtss_rc vtss_mac_sec_tx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_tx_sa_status_t *status)
{
    return VTSS_RC_OK;
}

/* - Instance create and initialization ---------------------------- */

vtss_rc vtss_mac_sec_inst_create(struct vtss_state_s *vtss_state)
{
    if (vtss_state->create_pre) {
        // Preprocessing
        return VTSS_RC_OK;
    }

    return VTSS_RC_OK;
}

void vtss_mac_sec_debug_print(struct vtss_state_s           *vtss_state,
                              lmu_ss_t                      *ss,
                              const vtss_debug_info_t *const info)
{
    u32                       i;
    vtss_mac_sec_secy_t      *e;
    vtss_mac_sec_secy_conf_t *c;
    u8                       *m;
    BOOL                      hdr = TRUE;

    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_MACSEC)) {
        return;
    }

    for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
        e = &vtss_state->mac_sec.secy_table[i];
        if (!e->enable) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("Idx  Port  ID  LPORT  VPORT  MAC\n");
        }
        c = &e->conf;
        m = c->mac.addr;
        pr("%-5u%-6u%-4u%-7u%-7u", i, e->port.port_no, e->port.port_id, e->lport, e->vport);
        pr("%02x-%02x-%02x-%02x-%02x-%02x", m[0], m[1], m[2], m[3], m[4], m[5]);
        pr("\n");
    }
    if (!hdr) {
        pr("\n");
    }
}
#endif // VTSS_FEATURE_MAC_SEC
