// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_MACSEC
#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"
#include "vtss_util.h"

#if defined(VTSS_FEATURE_MAC_SEC)

/* - MAC Security Entity (SecY) management ---------------------------------- */

// Add/update SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_add(const vtss_inst_t               inst,
                                   vtss_mac_sec_port_t             port,
                                   const vtss_mac_sec_secy_conf_t *conf)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    u8                    i, lport_old = VTSS_MAC_SEC_LPORT_CNT;
    BOOL                  lport_free[VTSS_MAC_SEC_LPORT_CNT];
    BOOL                  vport_free[VTSS_MAC_SEC_SECY_CNT];
    BOOL                  sa_free[VTSS_MAC_SEC_RX_SA_CNT];
    vtss_mac_sec_lport_t *l;
    vtss_mac_sec_secy_t  *e, *f = NULL;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        for (i = 0; i < VTSS_MAC_SEC_LPORT_CNT; i++) {
            lport_free[i] = TRUE;
        }
        for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
            vport_free[i] = TRUE;
        }
        for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
            sa_free[i] = !vtss_state->mac_sec.rx_sa_table[i].enable;
        }
        for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
            e = &vtss_state->mac_sec.secy_table[i];
            if (e->enable) {
                lport_free[e->lport] = FALSE;
                vport_free[e->vport] = FALSE;
                sa_free[e->sa] = FALSE;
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
                f->sy = i;
            } else {
                // Empty on purpose
            }
        }
        e = f;
        if (e == NULL) {
            VTSS_E("no free secy");
        } else if (e->enable) {
            // Changing existing SecY
            if (conf->ptp_ctrl != e->conf.ptp_ctrl) {
                l = &vtss_state->mac_sec.lport_table[e->lport];
                if (conf->ptp_ctrl) {
                    l->ptp_cnt++;
                } else {
                    l->ptp_cnt--;
                }
            }
        } else {
            // New SecY, allocate lport
            e->ctrl_enable = FALSE;
            if (lport_old < VTSS_MAC_SEC_LPORT_CNT) {
                e->lport = lport_old;
            } else {
                f = e;
                e = NULL;
                for (i = 0; i < VTSS_MAC_SEC_LPORT_CNT; i++) {
                    if (lport_free[i]) {
                        e = f;
                        e->lport = i;
                        break;
                    }
                }
                if (e == NULL) {
                    VTSS_E("no free lport");
                }
            }
            if (e != NULL) {
                // Allocate vport
                f = e;
                e = NULL;
                for (i = 0; i < VTSS_MAC_SEC_SECY_CNT; i++) {
                    if (vport_free[i]) {
                        e = f;
                        e->vport = i;
                        break;
                    }
                }
                if (e == NULL) {
                    VTSS_E("no free vport");
                }
            }
            if (e != NULL) {
                // Allocate SA
                f = e;
                e = NULL;
                for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
                    if (sa_free[i]) {
                        e = f;
                        e->sa = i;
                        break;
                    }
                }
                if (e == NULL) {
                    VTSS_E("no free rx sa");
                }
            }
            if (e != NULL) {
                // Allocations ok, update lport table
                l = &vtss_state->mac_sec.lport_table[e->lport];
                l->secy_cnt++;
                if (conf->ptp_ctrl) {
                    l->ptp_cnt++;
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
    u8                   i;
    vtss_mac_sec_secy_t *e;

    for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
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

// Delete Rx SA
static vtss_rc vtss_mac_sec_rx_sa_clr(vtss_state_t *vtss_state, vtss_mac_sec_rx_sa_t *e)
{
    e->enable = FALSE;
    return vtss_cil_mac_sec_rx_sa_set(vtss_state, e);
}

// Delete Rx SC, clearing counters
static vtss_rc vtss_mac_sec_rx_sc_clr(vtss_state_t *vtss_state, vtss_mac_sec_rx_sc_t *e)
{
    vtss_rc rc1, rc2;

    e->enable = FALSE;
    rc1 = vtss_cil_mac_sec_rx_sc_set(vtss_state, e);
    rc2 = vtss_cil_mac_sec_rx_sc_counters_get(vtss_state, e, NULL);
    return (rc1 == VTSS_RC_OK ? rc2 : rc1);
}

// Delete Tx SA
static vtss_rc vtss_mac_sec_tx_sa_clr(vtss_state_t *vtss_state, vtss_mac_sec_tx_sa_t *e)
{
    e->enable = FALSE;
    return vtss_cil_mac_sec_tx_sa_set(vtss_state, e, TRUE);
}

// Delete Tx SC, clearing counters
static vtss_rc vtss_mac_sec_tx_sc_clr(vtss_state_t *vtss_state, vtss_mac_sec_tx_sc_t *e)
{
    vtss_rc rc1, rc2;

    e->enable = FALSE;
    rc1 = vtss_cil_mac_sec_tx_sc_set(vtss_state, e);
    rc2 = vtss_cil_mac_sec_tx_sc_counters_get(vtss_state, e, NULL);
    return (rc1 == VTSS_RC_OK ? rc2 : rc1);
}

// Delete SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_del(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc, rc2;
    vtss_mac_sec_secy_t  *e;
    vtss_mac_sec_lport_t *l;
    u8                    i;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_secy_lookup(vtss_state, port);
        if (e == NULL) {
            rc = VTSS_RC_ERROR;
        } else {
            // Delete Rx SAs
            for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
                vtss_mac_sec_rx_sa_t *d = &vtss_state->mac_sec.rx_sa_table[i];
                if (d->enable && d->sy == e->sy) {
                    rc2 = vtss_mac_sec_rx_sa_clr(vtss_state, d);
                    if (rc2 != VTSS_RC_OK) {
                        rc = rc2;
                    }
                }
            }

            // Delete Rx SCs
            for (i = 0; i < VTSS_SCALE(mac_sec_rx_sc_cnt); i++) {
                vtss_mac_sec_rx_sc_t *d = &vtss_state->mac_sec.rx_sc_table[i];
                if (d->enable && d->sy == e->sy) {
                    rc2 = vtss_mac_sec_rx_sc_clr(vtss_state, d);
                    if (rc2 != VTSS_RC_OK) {
                        rc = rc2;
                    }
                }
            }

            // Delete Tx SAs
            for (i = 0; i < VTSS_SCALE(mac_sec_tx_sa_cnt); i++) {
                vtss_mac_sec_tx_sa_t *d = &vtss_state->mac_sec.tx_sa_table[i];
                if (d->enable && d->sy == e->sy) {
                    rc2 = vtss_mac_sec_tx_sa_clr(vtss_state, d);
                    if (rc2 != VTSS_RC_OK) {
                        rc = rc2;
                    }
                }
            }

            // Delete Tx SCs
            for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
                vtss_mac_sec_tx_sc_t *d = &vtss_state->mac_sec.tx_sc_table[i];
                if (d->enable && d->sy == e->sy) {
                    rc2 = vtss_mac_sec_tx_sc_clr(vtss_state, d);
                    if (rc2 != VTSS_RC_OK) {
                        rc = rc2;
                    }
                }
            }

            // Delete SecY
            l = &vtss_state->mac_sec.lport_table[e->lport];
            l->secy_cnt--;
            if (e->conf.ptp_ctrl) {
                l->ptp_cnt--;
            }
            e->enable = FALSE;
            rc2 = vtss_cil_mac_sec_secy_conf_set(vtss_state, e);
            if (rc2 != VTSS_RC_OK) {
                rc = rc2;
            }

            // Clear counters after disabling the SecY, so frames received meanwhile are not counted
            rc2 = vtss_cil_mac_sec_secy_port_counters_get(vtss_state, e, NULL);
            if (rc2 != VTSS_RC_OK) {
                rc = rc2;
            }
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
    vtss_state_t               *vtss_state;
    vtss_rc                     rc;
    vtss_mac_sec_secy_t        *e;
    vtss_mac_sec_port_status_t *u, *c;
    vtss_mac_sec_tx_sc_t       *t;
    vtss_mac_sec_tx_sc_status_t ts;
    vtss_mac_sec_rx_sc_t       *r;
    vtss_mac_sec_rx_sc_status_t rs;
    u16                         i;
    BOOL                        ena = FALSE;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_secy_lookup(vtss_state, port);
        if (e == NULL) {
            rc = VTSS_RC_ERROR;
        } else {
            // Uncontrolled status (10.7.2)
            u = &status->uncontrolled;
            u->mac_enabled = !vtss_state->port.conf[port.port_no].power_down;
            u->mac_operational = vtss_state->l2.port_state[port.port_no];

            // Controlled port status (10.7.4)
            c = &status->controlled;
            if (e->ctrl_enable && u->mac_enabled) {
                // Look for transmitting SC
                for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
                    t = &vtss_state->mac_sec.tx_sc_table[i];
                    if (t->enable && t->sy == e->sy) {
                        if (vtss_cil_mac_sec_tx_sc_status_get(vtss_state, t, &ts) == VTSS_RC_OK) {
                            ena = ts.transmitting;
                        }
                        break;
                    }
                }
            }
            if (ena) {
                // Look for receiving SC
                ena = FALSE;
                for (i = 0; i < VTSS_SCALE(mac_sec_rx_sc_cnt); i++) {
                    r = &vtss_state->mac_sec.rx_sc_table[i];
                    if (r->enable && r->sy == e->sy) {
                        if (vtss_cil_mac_sec_rx_sc_status_get(vtss_state, r, &rs) == VTSS_RC_OK) {
                            if (rs.receiving) {
                                ena = TRUE;
                                break;
                            }
                        }
                    }
                }
            }
            c->mac_enabled = ena;
            c->mac_operational = (ena && u->mac_operational);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get SecY counters
vtss_rc vtss_mac_sec_secy_counters_get(const vtss_inst_t                  inst,
                                       vtss_mac_sec_port_t                port,
                                       vtss_mac_sec_secy_port_counters_t *cnt)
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
            rc = vtss_cil_mac_sec_secy_port_counters_get(vtss_state, e, cnt);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Clear SecY counters
vtss_rc vtss_mac_sec_secy_counters_clr(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    return vtss_mac_sec_secy_counters_get(inst, port, NULL);
}

/* - Secure Channel (SC) management ----------------------------------------- */

static vtss_mac_sec_rx_sc_t *vtss_mac_sec_rx_sc_lookup(vtss_state_t             *vtss_state,
                                                       vtss_mac_sec_port_t       port,
                                                       const vtss_mac_sec_sci_t *sci,
                                                       BOOL                      add)
{
    u16                   i, j;
    vtss_mac_sec_secy_t  *s;
    vtss_mac_sec_rx_sc_t *e, *f = NULL;
    vtss_mac_sec_port_t  *p;
    BOOL                  match;

    // Check that SecY exists
    s = vtss_mac_sec_secy_lookup(vtss_state, port);
    if (s == NULL) {
        return NULL;
    }

    // Add/lookup Rx SC
    for (i = 0; i < VTSS_SCALE(mac_sec_rx_sc_cnt); i++) {
        e = &vtss_state->mac_sec.rx_sc_table[i];
        if (e->enable) {
            p = &vtss_state->mac_sec.secy_table[e->sy].port;
            match = (p->port_no == port.port_no && p->port_id == port.port_id &&
                     e->sci.port_id == sci->port_id);
            for (j = 0; j < 6; j++) {
                if (e->sci.mac_addr.addr[j] != sci->mac_addr.addr[j]) {
                    match = FALSE;
                }
            }
            if (match) {
                f = e;
                break;
            }
        } else if (f == NULL && add) {
            // First free entry found
            f = e;
            f->sy = s->sy;
            f->sc = i;
            f->sci = *sci;
        } else {
            // Empty on purpose
        }
    }
    if (f != NULL) {
        f->enable = TRUE;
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
    vtss_mac_sec_rx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, TRUE);
        if (e == NULL) {
            VTSS_E("no free rx sc");
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_rx_sc_set(vtss_state, e);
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
    vtss_state_t         *vtss_state;
    vtss_rc               rc, rc2;
    vtss_mac_sec_rx_sc_t *e;
    u8                    i;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            // Delete Rx SAs
            for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
                vtss_mac_sec_rx_sa_t *d = &vtss_state->mac_sec.rx_sa_table[i];
                if (d->enable && d->sc == e->sc) {
                    rc2 = vtss_mac_sec_rx_sa_clr(vtss_state, d);
                    if (rc2 != VTSS_RC_OK) {
                        rc = rc2;
                    }
                }
            }

            // Delete Rx SC
            rc2 = vtss_mac_sec_rx_sc_clr(vtss_state, e);
            if (rc2 != VTSS_RC_OK) {
                rc = rc2;
            }
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Rx SC status
vtss_rc vtss_mac_sec_rx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_rx_sc_status_t *status)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_rx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_rx_sc_status_get(vtss_state, e, status);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Rx SC counters
vtss_rc vtss_mac_sec_rx_sc_counters_get(const vtss_inst_t              inst,
                                        vtss_mac_sec_port_t            port,
                                        const vtss_mac_sec_sci_t      *sci,
                                        vtss_mac_sec_rx_sc_counters_t *cnt)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_rx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_rx_sc_counters_get(vtss_state, e, cnt);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Clear Rx SC counters
vtss_rc vtss_mac_sec_rx_sc_counters_clr(const vtss_inst_t         inst,
                                        vtss_mac_sec_port_t       port,
                                        const vtss_mac_sec_sci_t *sci)
{
    return vtss_mac_sec_rx_sc_counters_get(inst, port, sci, NULL);
}

static vtss_mac_sec_tx_sc_t *vtss_mac_sec_tx_sc_lookup(vtss_state_t       *vtss_state,
                                                       vtss_mac_sec_port_t port,
                                                       BOOL                add)
{
    u16                   i;
    vtss_mac_sec_secy_t  *s;
    vtss_mac_sec_tx_sc_t *e, *f = NULL;
    vtss_mac_sec_port_t  *p;

    // Check that SecY exists
    s = vtss_mac_sec_secy_lookup(vtss_state, port);
    if (s == NULL) {
        return NULL;
    }

    // Add/lookup Tx SC
    for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
        e = &vtss_state->mac_sec.tx_sc_table[i];
        if (e->enable) {
            p = &vtss_state->mac_sec.secy_table[e->sy].port;
            if (p->port_no == port.port_no && p->port_id == port.port_id) {
                f = e;
                break;
            }
        } else if (f == NULL && add) {
            // First free entry found
            f = e;
            f->sy = s->sy;
            f->sc = i;
        } else {
            // Empty on purpose
        }
    }
    if (f != NULL) {
        f->enable = TRUE;
    }
    return f;
}

// Add Tx SC to SecY (maximum one)
vtss_rc vtss_mac_sec_tx_sc_add(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sc_lookup(vtss_state, port, TRUE);
        if (e == NULL) {
            VTSS_E("no free tx sc");
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_tx_sc_set(vtss_state, e);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Delete Tx SC from SecY
vtss_rc vtss_mac_sec_tx_sc_del(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc, rc2;
    vtss_mac_sec_tx_sc_t *e;
    u8                    i;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sc_lookup(vtss_state, port, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            // Delete Tx SAs
            for (i = 0; i < VTSS_SCALE(mac_sec_tx_sa_cnt); i++) {
                vtss_mac_sec_tx_sa_t *d = &vtss_state->mac_sec.tx_sa_table[i];
                if (d->enable && d->sc == e->sc) {
                    rc2 = vtss_mac_sec_tx_sa_clr(vtss_state, d);
                    if (rc2 != VTSS_RC_OK) {
                        rc = rc2;
                    }
                }
            }

            // Delete Rx SC
            rc2 = vtss_mac_sec_tx_sc_clr(vtss_state, e);
            if (rc2 != VTSS_RC_OK) {
                rc = rc2;
            }
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Tx SC status
vtss_rc vtss_mac_sec_tx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_tx_sc_status_t *status)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sc_lookup(vtss_state, port, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_tx_sc_status_get(vtss_state, e, status);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Tx SC counters
vtss_rc vtss_mac_sec_tx_sc_counters_get(const vtss_inst_t              inst,
                                        vtss_mac_sec_port_t            port,
                                        vtss_mac_sec_tx_sc_counters_t *cnt)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sc_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sc_lookup(vtss_state, port, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_tx_sc_counters_get(vtss_state, e, cnt);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Clear Tx SC counters
vtss_rc vtss_mac_sec_tx_sc_counters_clr(const vtss_inst_t inst, vtss_mac_sec_port_t port)
{
    return vtss_mac_sec_tx_sc_counters_get(inst, port, NULL);
}

/* - Secure Association (SA) management ------------------------------------- */

static vtss_mac_sec_rx_sa_t *vtss_mac_sec_rx_sa_lookup(vtss_state_t             *vtss_state,
                                                       vtss_mac_sec_port_t       port,
                                                       const vtss_mac_sec_sci_t *sci,
                                                       vtss_mac_sec_an_t         an,
                                                       BOOL                      add)
{
    u16                   i, j;
    vtss_mac_sec_rx_sc_t *c;
    vtss_mac_sec_rx_sa_t *e, *f = NULL;
    vtss_mac_sec_port_t  *p;
    vtss_mac_sec_sci_t   *s;
    vtss_mac_sec_secy_t  *y;
    BOOL                  sa_free[VTSS_MAC_SEC_RX_SA_CNT], match;

    // Check AN range
    if (an >= VTSS_MAC_SEC_SA_AN_CNT) {
        return NULL;
    }

    // Check that Rx SC exists
    c = vtss_mac_sec_rx_sc_lookup(vtss_state, port, sci, FALSE);
    if (c == NULL) {
        return NULL;
    }

    // Check if Rx SAs are used by SecYs
    for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
        sa_free[i] = TRUE;
    }
    for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
        y = &vtss_state->mac_sec.secy_table[i];
        if (y->enable) {
            sa_free[y->sa] = FALSE;
        }
    }

    // Add/lookup Rx SA
    for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
        e = &vtss_state->mac_sec.rx_sa_table[i];
        if (e->enable) {
            p = &vtss_state->mac_sec.secy_table[e->sy].port;
            s = &vtss_state->mac_sec.rx_sc_table[e->sc].sci;
            match = (p->port_no == port.port_no && p->port_id == port.port_id &&
                     s->port_id == sci->port_id && e->an == an);
            for (j = 0; j < 6; j++) {
                if (s->mac_addr.addr[j] != sci->mac_addr.addr[j]) {
                    match = FALSE;
                }
            }
            if (match) {
                f = e;
                break;
            }
        } else if (f == NULL && sa_free[i] && add) {
            // First free entry found
            f = e;
            f->sy = c->sy;
            f->sc = c->sc;
            f->sa = i;
            f->an = an;
        } else {
            // Empty on purpose
        }
    }
    if (f != NULL) {
        f->enable = TRUE;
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
    vtss_mac_sec_rx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sa_lookup(vtss_state, port, sci, an, TRUE);
        if (e == NULL) {
            VTSS_E("no free rx sa");
            rc = LM_RC_ERROR;
        } else {
            e->conf = *conf;
            rc = vtss_cil_mac_sec_rx_sa_set(vtss_state, e);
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
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_rx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sa_lookup(vtss_state, port, sci, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            *conf = e->conf;
        }
    }
    VTSS_EXIT();
    return rc;
}

// Delete Rx SA from Rx SC
vtss_rc vtss_mac_sec_rx_sa_del(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci,
                               vtss_mac_sec_an_t         an)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_rx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sa_lookup(vtss_state, port, sci, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_mac_sec_rx_sa_clr(vtss_state, e);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Set Rx SA control
vtss_rc vtss_mac_sec_rx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    const vtss_mac_sec_sci_t        *sci,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_rx_sa_ctrl_t *ctrl)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_rx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sa_lookup(vtss_state, port, sci, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_rx_sa_ctrl_set(vtss_state, e, ctrl);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Rx SA status
vtss_rc vtss_mac_sec_rx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_rx_sa_status_t *status)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_rx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_rx_sa_lookup(vtss_state, port, sci, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_rx_sa_status_get(vtss_state, e, status);
        }
    }
    VTSS_EXIT();
    return rc;
}

static vtss_mac_sec_tx_sa_t *vtss_mac_sec_tx_sa_lookup(vtss_state_t       *vtss_state,
                                                       vtss_mac_sec_port_t port,
                                                       vtss_mac_sec_an_t   an,
                                                       BOOL                add)
{
    u16                   i;
    vtss_mac_sec_tx_sc_t *c;
    vtss_mac_sec_tx_sa_t *e, *f = NULL;
    vtss_mac_sec_port_t  *p;

    // Check AN range
    if (an >= VTSS_MAC_SEC_SA_AN_CNT) {
        return NULL;
    }

    // Check that Rx SC exists
    c = vtss_mac_sec_tx_sc_lookup(vtss_state, port, FALSE);
    if (c == NULL) {
        return NULL;
    }

    // Add/lookup Tx SA
    for (i = 0; i < VTSS_SCALE(mac_sec_tx_sa_cnt); i++) {
        e = &vtss_state->mac_sec.tx_sa_table[i];
        if (e->enable) {
            p = &vtss_state->mac_sec.secy_table[e->sy].port;
            if (p->port_no == port.port_no && p->port_id == port.port_id && e->an == an) {
                f = e;
                break;
            }
        } else if (f == NULL && add) {
            // First free entry found
            f = e;
            f->sy = c->sy;
            f->sc = c->sc;
            f->sa = i;
            f->an = an;
        } else {
            // Empty on purpose
        }
    }
    if (f != NULL) {
        f->enable = TRUE;
    }
    return f;
}

// Add Tx SA to Tx SC
vtss_rc vtss_mac_sec_tx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_tx_sa_conf_t *conf)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sa_t *e;
    BOOL                  changed;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sa_lookup(vtss_state, port, an, TRUE);
        if (e == NULL) {
            VTSS_E("no free tx sa");
            rc = LM_RC_ERROR;
        } else {
            changed = (e->conf.confidentiality != conf->confidentiality);
            e->conf = *conf;
            rc = vtss_cil_mac_sec_tx_sa_set(vtss_state, e, changed);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Tx SA from Tx SC
vtss_rc vtss_mac_sec_tx_sa_get(const vtss_inst_t          inst,
                               vtss_mac_sec_port_t        port,
                               vtss_mac_sec_an_t          an,
                               vtss_mac_sec_tx_sa_conf_t *conf)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sa_lookup(vtss_state, port, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            *conf = e->conf;
        }
    }
    VTSS_EXIT();
    return rc;
}

// Delete Tx SA from Tx SC
vtss_rc vtss_mac_sec_tx_sa_del(const vtss_inst_t   inst,
                               vtss_mac_sec_port_t port,
                               vtss_mac_sec_an_t   an)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sa_lookup(vtss_state, port, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            e->enable = FALSE;
            rc = vtss_cil_mac_sec_tx_sa_set(vtss_state, e, TRUE);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Set Tx SA control
vtss_rc vtss_mac_sec_tx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_tx_sa_ctrl_t *ctrl)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sa_lookup(vtss_state, port, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_tx_sa_ctrl_set(vtss_state, e, ctrl);
        }
    }
    VTSS_EXIT();
    return rc;
}

// Get Tx SA status
vtss_rc vtss_mac_sec_tx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_tx_sa_status_t *status)
{
    vtss_state_t         *vtss_state;
    vtss_rc               rc;
    vtss_mac_sec_tx_sa_t *e;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port.port_no)) == VTSS_RC_OK) {
        e = vtss_mac_sec_tx_sa_lookup(vtss_state, port, an, FALSE);
        if (e == NULL) {
            rc = LM_RC_ERROR;
        } else {
            rc = vtss_cil_mac_sec_tx_sa_status_get(vtss_state, e, status);
        }
    }
    VTSS_EXIT();
    return rc;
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

void vtss_mac_sec_scale_init(struct vtss_state_s *vtss_state, vtss_scale_mem_t *mem)
{
    vtss_mac_sec_state_t *ms = &vtss_state->mac_sec;
    u32                   sy = VTSS_SCALE(mac_sec_secy_cnt), sc = VTSS_SCALE(mac_sec_rx_sc_cnt);
    u32                   tx = VTSS_SCALE(mac_sec_tx_sa_cnt), rx = VTSS_SCALE(mac_sec_rx_sa_cnt);

    // One Tx SC per SecY
    ms->secy_table = vtss_scale_mem_get(mem, sy, sizeof(vtss_mac_sec_secy_t));
    ms->rx_sc_table = vtss_scale_mem_get(mem, sc, sizeof(vtss_mac_sec_rx_sc_t));
    ms->rx_sa_table = vtss_scale_mem_get(mem, rx, sizeof(vtss_mac_sec_rx_sa_t));
    ms->tx_sc_table = vtss_scale_mem_get(mem, sy, sizeof(vtss_mac_sec_tx_sc_t));
    ms->tx_sa_table = vtss_scale_mem_get(mem, tx, sizeof(vtss_mac_sec_tx_sa_t));
}

const char *vtss_yn_txt(BOOL enabled) { return (enabled ? "Yes" : "No"); }

void vtss_mac_sec_debug_print(struct vtss_state_s           *vtss_state,
                              lmu_ss_t                      *ss,
                              const vtss_debug_info_t *const info)
{
    u32                       i, a = info->action;
    BOOL                      hdr;
    vtss_mac_sec_port_t      *p;
    vtss_mac_sec_secy_conf_t *c;
    vtss_mac_sec_sci_t       *sci;
    lmu_fmt_buf_t             buf;
    const char               *txt;

    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_MACSEC)) {
        return;
    }

    if (a == 0) {
        if (info->has_action) {
            pr("MACSec debug group actions:\n");
            pr("0x%02x: Rx SecY\n", VTSS_MAC_SEC_DBG_RX_SECY);
            pr("0x%02x: Rx SC\n", VTSS_MAC_SEC_DBG_RX_SC);
            pr("0x%02x: Rx SA\n", VTSS_MAC_SEC_DBG_RX_SA);
            pr("0x%02x: Tx SecY\n", VTSS_MAC_SEC_DBG_TX_SECY);
            pr("0x%02x: Tx SC\n", VTSS_MAC_SEC_DBG_TX_SC);
            pr("0x%02x: Tx SA\n", VTSS_MAC_SEC_DBG_TX_SA);
            return;
        }
        a = VTSS_MAC_SEC_DBG_ALL;
    }

    // Lports
    hdr = TRUE;
    for (i = 0; i < VTSS_MAC_SEC_LPORT_CNT; i++) {
        vtss_mac_sec_lport_t *e = &vtss_state->mac_sec.lport_table[i];
        if ((a & (VTSS_MAC_SEC_DBG_RX_SECY | VTSS_MAC_SEC_DBG_TX_SECY)) == 0U) {
            break;
        }
        if (e->secy_cnt == 0) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("LP  SECY_CNT  PTP_CNT\n");
        }
        pr("%-4u%-10u%u\n", i, e->secy_cnt, e->ptp_cnt);
    }
    if (!hdr) {
        pr("\n");
    }

    // SecYs
    hdr = TRUE;
    for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
        vtss_mac_sec_secy_t *e = &vtss_state->mac_sec.secy_table[i];
        if ((a & (VTSS_MAC_SEC_DBG_RX_SECY | VTSS_MAC_SEC_DBG_TX_SECY)) == 0U) {
            break;
        }
        if (!e->enable) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("%-72s%-23s%s\n", "SecY", "Verification", "Generation");
            pr("SY  Port  ID      LP/VP/SA  Cipher  Offs  MAC                VID/EAPOL  ");
            pr("ValFrm/RepProt/RepWin  Prot/UseSci/UseEs/UseScb\n");
        }
        p = &e->port;
        VTSS_FMT(buf, "%u/%u/%u", e->lport, e->vport, e->sa);
        pr("%-4u%-6u0x%04x  %-10s", e->sy, p->port_no, p->port_id, &buf);
        c = &e->conf;
        if (c->cipher_suite == VTSS_MAC_SEC_CS_GCM_AES_128) {
            txt = "128";
        } else if (c->cipher_suite == VTSS_MAC_SEC_CS_GCM_AES_256) {
            txt = "256";
        } else if (c->cipher_suite == VTSS_MAC_SEC_CS_GCM_AES_XPN_128) {
            txt = "XPN128";
        } else {
            txt = "XPN256";
        }
        pr("%-8s%-6u%-19s", txt, c->confidentiality_offset, vtss_mac_txt(&c->mac_addr));
        VTSS_FMT(buf, "%u/%s", c->vid, vtss_yn_txt(c->eapol_tagged));
        pr("%-11s", &buf);
        if (c->validate_frames == VTSS_MAC_SEC_VF_STRICT) {
            txt = "Strict";
        } else if (c->validate_frames == VTSS_MAC_SEC_VF_CHECK) {
            txt = "Check";
        } else if (c->validate_frames == VTSS_MAC_SEC_VF_NULL) {
            txt = "Null";
        } else {
            txt = "None";
        }
        VTSS_FMT(buf, "%s/%s/%u", txt, vtss_yn_txt(c->replay_protect), c->replay_window);
        pr("%-23s", &buf);
        pr("%s/%s/%s/%s", vtss_yn_txt(c->protect_frames), vtss_yn_txt(c->use_sci),
           vtss_yn_txt(c->use_es), vtss_yn_txt(c->use_scb));
        pr("\n");
    }
    if (!hdr) {
        pr("\n");
    }

    // Rx SCs
    hdr = TRUE;
    for (i = 0; i < VTSS_SCALE(mac_sec_rx_sc_cnt); i++) {
        vtss_mac_sec_rx_sc_t       *e = &vtss_state->mac_sec.rx_sc_table[i];
        vtss_mac_sec_rx_sc_status_t s;
        if ((a & VTSS_MAC_SEC_DBG_RX_SC) == 0U) {
            break;
        }
        if (!e->enable || vtss_cil_mac_sec_rx_sc_status_get(vtss_state, e, &s) != VTSS_RC_OK) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("RxSC    SecY  SecY    SCI                SCI     Status\n");
            pr("SY  SC  Port  ID      MAC                ID      Rx   Time\n");
        }
        p = &vtss_state->mac_sec.secy_table[e->sy].port;
        sci = &e->sci;
        pr("%-4u%-4u%-6u0x%04x  ", e->sy, e->sc, p->port_no, p->port_id);
        pr("%s  0x%04x  %-5s", vtss_mac_txt(&sci->mac_addr), sci->port_id,
           vtss_yn_txt(s.receiving));
        pr("%u/%u/%u\n", s.created_time, s.started_time, s.stopped_time);
    }
    if (!hdr) {
        pr("\n");
    }

    // Rx SAs
    hdr = TRUE;
    for (i = 0; i < VTSS_SCALE(mac_sec_rx_sa_cnt); i++) {
        vtss_mac_sec_rx_sa_t       *e = &vtss_state->mac_sec.rx_sa_table[i];
        vtss_mac_sec_rx_sa_status_t s;
        if ((a & VTSS_MAC_SEC_DBG_RX_SA) == 0U) {
            break;
        }
        if (!e->enable || vtss_cil_mac_sec_rx_sa_status_get(vtss_state, e, &s) != VTSS_RC_OK) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("RxSA        SecY  SecY    SCI                SCI                     Status\n");
            pr("SY  SC  SA  Port  ID      MAC                ID      AN  NextPN      InUse  NextPN/LowestPN        Time\n");
        }
        p = &vtss_state->mac_sec.secy_table[e->sy].port;
        sci = &vtss_state->mac_sec.rx_sc_table[e->sc].sci;
        pr("%-4u%-4u%-4u%-6u0x%04x  ", e->sy, e->sc, e->sa, p->port_no, p->port_id);
        pr("%s  0x%04x  %-4u%-12" PRIu64, vtss_mac_txt(&sci->mac_addr), sci->port_id, e->an,
           e->conf.next_pn);
        VTSS_FMT(buf, "%" PRIu64 "/%" PRIu64, s.next_pn, s.lowest_pn);
        pr("%-7s%-23s", vtss_yn_txt(s.in_use), &buf);
        pr("%u/%u/%u\n", s.created_time, s.started_time, s.stopped_time);
    }
    if (!hdr) {
        pr("\n");
    }

    // Tx SCs
    hdr = TRUE;
    for (i = 0; i < VTSS_SCALE(mac_sec_secy_cnt); i++) {
        vtss_mac_sec_tx_sc_t       *e = &vtss_state->mac_sec.tx_sc_table[i];
        vtss_mac_sec_tx_sc_status_t s;
        if ((a & VTSS_MAC_SEC_DBG_TX_SC) == 0U) {
            break;
        }
        if (!e->enable || vtss_cil_mac_sec_tx_sc_status_get(vtss_state, e, &s) != VTSS_RC_OK) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("TxSC    SecY  SecY    SCI                Status\n");
            pr("SY  SC  Port  ID      MAC                Tx   AN  Time\n");
        }
        p = &vtss_state->mac_sec.secy_table[e->sy].port;
        c = &vtss_state->mac_sec.secy_table[e->sy].conf;
        pr("%-4u%-4u%-6u0x%04x  ", e->sy, e->sc, p->port_no, p->port_id);
        pr("%s  %-5s%4u", vtss_mac_txt(&c->mac_addr), vtss_yn_txt(s.transmitting), s.encoding_sa);
        pr("%u/%u/%u\n", s.created_time, s.started_time, s.stopped_time);
    }
    if (!hdr) {
        pr("\n");
    }

    // Tx SAs
    hdr = TRUE;
    for (i = 0; i < VTSS_SCALE(mac_sec_tx_sa_cnt); i++) {
        vtss_mac_sec_tx_sa_t       *e = &vtss_state->mac_sec.tx_sa_table[i];
        vtss_mac_sec_tx_sa_status_t s;
        if ((a & VTSS_MAC_SEC_DBG_TX_SA) == 0U) {
            break;
        }
        if (!e->enable || vtss_cil_mac_sec_tx_sa_status_get(vtss_state, e, &s) != VTSS_RC_OK) {
            continue;
        }
        if (hdr) {
            hdr = FALSE;
            pr("TxSA        SecY  SecY    SCI                    Status\n");
            pr("SY  SC  SA  Port  ID      MAC                AN  InUse  NextPN      Time\n");
        }
        p = &vtss_state->mac_sec.secy_table[e->sy].port;
        c = &vtss_state->mac_sec.secy_table[e->sy].conf;
        pr("%-4u%-4u%-4u%-6u0x%04x  ", e->sy, e->sc, e->sa, p->port_no, p->port_id);
        pr("%s  %-4u", vtss_mac_txt(&c->mac_addr), e->an);
        pr("%-7s%-12" PRIu64, vtss_yn_txt(s.in_use), s.next_pn);
        pr("%u/%u/%u\n", s.created_time, s.started_time, s.stopped_time);
    }
    if (!hdr) {
        pr("\n");
    }
}
#endif // VTSS_FEATURE_MAC_SEC
