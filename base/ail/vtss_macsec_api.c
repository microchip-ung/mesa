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
        e = f;
        if (e != NULL && !e->enable) {
            // New SecY, allocate lport/vport
            e->ctrl_enable = FALSE;
            if (lport_old < VTSS_MAC_SEC_PORT_CNT) {
                e->lport = lport_old;
            } else {
                f = e;
                e = NULL;
                for (i = 0; i < VTSS_MAC_SEC_PORT_CNT; i++) {
                    if (lport_free[i]) {
                        e = f;
                        e->lport = i;
                        break;
                    }
                }
            }
            if (e != NULL) {
                f = e;
                e = NULL;
                for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
                    if (vport_free[i]) {
                        e = f;
                        e->vport = i;
                        break;
                    }
                }
            }
        }
        if (e == NULL) {
            // No more resources
            rc = VTSS_RC_ERROR;
        } else {
            // Update SecY
            e->enable = TRUE;
            e->port = port;
            e->conf = *conf;
            rc = vtss_cil_mac_sec_secy_conf_set(vtss_state, e);
        }
    }
    VTSS_EXIT();
    return rc;
}

static vtss_mac_sec_secy_t *vtss_mac_sec_secy_lookup(vtss_state_t       *vtss_state,
                                                     vtss_mac_sec_port_t port)
{
    u16                  i;
    vtss_mac_sec_secy_t *e;

    for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
        e = &vtss_state->mac_sec.secy_table[i];
        if (e->enable && e->port.port_no == port.port_no && e->port.port_id == port.port_id) {
            return e;
        }
    }
    return NULL;
}

// Get SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_get(const vtss_inst_t         inst,
                                   vtss_mac_sec_port_t       port,
                                   vtss_mac_sec_secy_conf_t *conf)
{
    vtss_state_t        *vtss_state;
    vtss_rc              rc;
    vtss_mac_sec_secy_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_secy_lookup(vtss_state, port);
        if (e == NULL) {
            rc = VTSS_RC_ERROR;
        } else {
            *conf = e->conf;
        }
    }
    VTSS_EXIT();
    return rc;
}

// Delete SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_del(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    vtss_state_t        *vtss_state;
    vtss_rc              rc;
    vtss_mac_sec_secy_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_secy_lookup(vtss_state, port);
        if (e == NULL) {
            rc = VTSS_RC_ERROR;
        } else {
            e->enable = FALSE;
            rc = vtss_cil_mac_sec_secy_conf_set(vtss_state, e);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Set SecY controlled port state
vtss_rc vtss_mac_sec_secy_ctrl_set(const vtss_inst_t               inst,
                                   vtss_mac_sec_port_t             port,
                                   const vtss_mac_sec_secy_ctrl_t *ctrl)
{
    vtss_state_t        *vtss_state;
    vtss_rc              rc;
    vtss_mac_sec_secy_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_secy_lookup(vtss_state, port);
        if (e == NULL) {
            rc = VTSS_RC_ERROR;
        } else {
            e->ctrl_enable = ctrl->enable;
            rc = vtss_cil_mac_sec_secy_conf_set(vtss_state, e);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get SecY controlled port state
vtss_rc vtss_mac_sec_secy_ctrl_get(const vtss_inst_t         inst,
                                   vtss_mac_sec_port_t       port,
                                   vtss_mac_sec_secy_ctrl_t *ctrl)
{
    vtss_state_t        *vtss_state;
    vtss_rc              rc;
    vtss_mac_sec_secy_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_secy_lookup(vtss_state, port);
        if (e == NULL) {
            rc = VTSS_RC_ERROR;
        } else {
            ctrl->enable = e->ctrl_enable;
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get SecY port status
vtss_rc vtss_mac_sec_secy_port_status_get(const vtss_inst_t                inst,
                                          vtss_mac_sec_port_t              port,
                                          vtss_mac_sec_secy_port_status_t *status)
{
    return VTSS_RC_OK;
}

/* - Secure Channel (SC) management ----------------------------------------- */

static vtss_mac_sec_rx_sc_t *vtss_mac_sec_rx_sc_lookup(vtss_state_t             *vtss_state,
                                                       vtss_mac_sec_port_t       port,
                                                       const vtss_mac_sec_sci_t *sci,
                                                       u8                       *vport)
{
    u16                   i, j;
    vtss_mac_sec_secy_t  *s;
    vtss_mac_sec_rx_sc_t *e, *f = NULL;

    // Check that SecY exists
    s = vtss_mac_sec_secy_lookup(vtss_state, port);
    if (s == NULL) {
        return NULL;
    }

    // Add/lookup Rx SC
    for (i = 0; i < VTSS_MAC_SEC_RX_SC_CNT; i++) {
        e = &vtss_state->mac_sec.rx_sc_table[i];
        if (e->enable) {
            if (e->port.port_no == port.port_no && e->port.port_id == port.port_id &&
                e->sci.port_id == sci->port_id) {
                f = e;
                for (j = 0; j < 6; j++) {
                    if (e->sci.mac_addr.addr[j] != sci->mac_addr.addr[j]) {
                        f = NULL;
                    }
                }
            }
            if (f != NULL) {
                break;
            }
        } else if (f == NULL && vport != NULL) {
            // First free entry found
            f = e;
            f->sc = i;
            f->port = port;
            f->sci = *sci;
        } else {
            // Empty on purpose
        }
    }
    if (f != NULL) {
        f->enable = TRUE;
        if (vport != NULL) {
            *vport = s->vport;
        }
    }
    return f;
}

// Add Rx SC to SecY
vtss_rc vtss_mac_sec_rx_sc_add(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    u8                    vport;
    vtss_mac_sec_rx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, &vport);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_rx_sc_set(vtss_state, e, vport);
        }
    }
    VTSS_EXIT();
    return rc;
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

static vtss_mac_sec_rx_sa_t *vtss_mac_sec_rx_sa_lookup(vtss_state_t             *vtss_state,
                                                       vtss_mac_sec_port_t       port,
                                                       const vtss_mac_sec_sci_t *sci,
                                                       vtss_mac_sec_an_t         an,
                                                       u8                       *sc)
{
    u16                   i, j;
    vtss_mac_sec_rx_sc_t *c;
    vtss_mac_sec_rx_sa_t *e, *f = NULL;

    // Check AN range
    if (an > 3U) {
        return NULL;
    }

    // Check that Rx SC exists
    c = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, NULL);
    if (c == NULL) {
        return NULL;
    }

    // Add/lookup Rx SA
    for (i = 0; i < VTSS_MAC_SEC_RX_SA_CNT; i++) {
        e = &vtss_state->mac_sec.rx_sa_table[i];
        if (e->enable) {
            if (e->port.port_no == port.port_no && e->port.port_id == port.port_id &&
                e->sci.port_id == sci->port_id && e->an == an) {
                f = e;
                for (j = 0; j < 6; j++) {
                    if (e->sci.mac_addr.addr[j] != sci->mac_addr.addr[j]) {
                        f = NULL;
                    }
                }
            }
            if (f != NULL) {
                break;
            }
        } else if (f == NULL && sc != NULL) {
            // First free entry found
            f = e;
            f->sa = i;
            f->port = port;
            f->sci = *sci;
            f->an = an;
        } else {
            // Empty on purpose
        }
    }
    if (f != NULL) {
        f->enable = TRUE;
        if (sc != NULL) {
            *sc = c->sc;
        }
    }
    return f;
}

// Add Rx SA to Rx SC
vtss_rc vtss_mac_sec_rx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               const vtss_mac_sec_sci_t        *sci,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_rx_sa_conf_t *conf)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    u8                    sc;
    vtss_mac_sec_rx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sa_lookup(vtss_state, port, sci, an, &sc);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            e->conf = *conf;
            rc = vtss_cil_mac_sec_rx_sa_set(vtss_state, e, sc);
        }
    }
    VTSS_EXIT();
    return rc;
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
    vtss_mac_sec_rx_sc_t     *sc;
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
            pr("SecY\n");
            pr("Idx  Port  ID      LPORT  VPORT  MAC\n");
        }
        c = &e->conf;
        pr("%-5u%-6u0x%04x  %-7u%-7u", i, e->port.port_no, e->port.port_id, e->lport, e->vport);
        pr("%s\n", vtss_mac_txt(&c->mac_addr));
    }
    if (!hdr) {
        hdr = TRUE;
        pr("\n");
    }

    for (i = 0; i < VTSS_MAC_SEC_RX_SC_CNT; i++) {
        sc = &vtss_state->mac_sec.rx_sc_table[i];
        if (!sc->enable) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("RxSC\n");
            pr("CH  Port  ID      MAC                ID\n");
        }
        pr("%-4u%-6u0x%04x  ", sc->sc, sc->port.port_no, sc->port.port_id);
        pr("%s  0x%04x\n", vtss_mac_txt(&sc->sci.mac_addr), sc->sci.port_id);
    }
    if (!hdr) {
        hdr = TRUE;
        pr("\n");
    }
}
#endif // VTSS_FEATURE_MAC_SEC
