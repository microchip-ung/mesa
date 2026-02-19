// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_MACSEC
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_FA) && defined(VTSS_FEATURE_MAC_SEC)

/* - MAC Security Entity (SecY) management ---------------------------------- */

#define FA_MACSEC_TCAM_CNT 128U

typedef struct {
    // Key fields
    BOOL       enable;
    u8         lport;
    BOOL       dmac_ena;
    vtss_mac_t dmac;
    BOOL       vid_ena;
    u16        vid;
    BOOL       etype_ena;
    u16        etype;

    // Action fields
    u8   vport;
    BOOL control;
    BOOL drop;
} vtss_fa_macsec_tcam_t;

static u16 fa_u16le(u16 v) { return (((v & 0xffU) << 8U) | ((v >> 8U) & 0xffU)); }

u32 vtss_u16_le_get(const u8 *p)
{
    u32 x = p[1];

    x <<= 8;
    x += p[0];
    return x;
}

u32 vtss_u32_le_get(const u8 *p)
{
    u32 x = vtss_u16_le_get(p + 2);

    x <<= 16;
    x += vtss_u16_le_get(p);
    return x;
}

static vtss_rc fa_macsec_tcam_set(vtss_state_t *vtss_state, u16 i, vtss_fa_macsec_tcam_t *e)
{
    u16 j = (i / 32U);
    u32 val = VTSS_BIT(i % 32);
    u8 *p = e->dmac.addr;

    // Enable entry
    if (j == 0U) {
        if (e->enable) {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET1, val);
        } else {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_CLEAR1, val);
        }
    } else if (j == 1U) {
        if (e->enable) {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET2, val);
        } else {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_CLEAR2, val);
        }
    } else if (j == 2U) {
        if (e->enable) {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET3, val);
        } else {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_CLEAR3, val);
        }
    } else {
        if (e->enable) {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET4, val);
        } else {
            REG_WR(VTSS_MS_ICL_TCAM_ENTRY_CLEAR4, val);
        }
    }

    // Set key
    REG_WR(VTSS_MS_ICL_TCAM_KEY0_0(i),
           VTSS_F_MS_ICL_TCAM_KEY0_0_TCAM_KEY0_0_NUM_TAGS(e->vid_ena ? 2U : 0U) |
               VTSS_F_MS_ICL_TCAM_KEY0_0_TCAM_KEY0_0_CH_ID(e->lport));
    REG_WR(VTSS_MS_ICL_TCAM_MASK0_0(i),
           (e->vid_ena ? VTSS_M_MS_ICL_TCAM_MASK0_0_TCAM_MASK0_0_NUM_TAGS : 0U) |
               VTSS_M_MS_ICL_TCAM_MASK0_0_TCAM_MASK0_0_CH_ID);

    REG_WR(VTSS_MS_ICL_TCAM_KEY1_0(i), (p[3] << 24U) | (p[2] << 16U) | (p[1] << 8) | p[0]);
    REG_WR(VTSS_MS_ICL_TCAM_MASK1_0(i), e->dmac_ena ? 0xffffffffU : 0U);
    REG_WR(VTSS_MS_ICL_TCAM_KEY2_0(i), (p[5] << 8) | p[4]);
    REG_WR(VTSS_MS_ICL_TCAM_MASK2_0(i), e->dmac_ena ? 0xffffffffU : 0U);

    REG_WR(VTSS_MS_ICL_TCAM_KEY3_0(i),
           (fa_u16le(e->vid_ena ? e->vid : 0U) << 16U) | (fa_u16le(e->etype_ena ? e->etype : 0U)));
    REG_WR(VTSS_MS_ICL_TCAM_MASK3_0(i),
           (fa_u16le(e->vid_ena ? 0xfffU : 0U) << 16U) | (e->etype_ena ? 0xffffU : 0U));

    // Set action
    REG_WR(VTSS_MS_ICL_TCAM_POLICY0(i),
           VTSS_F_MS_ICL_TCAM_POLICY0_VPORT_INDEX(e->vport) |
               VTSS_F_MS_ICL_TCAM_POLICY0_DROP(e->drop ? 1U : 0U) |
               VTSS_F_MS_ICL_TCAM_POLICY0_CONTROL_PKT(e->control ? 1U : 0U));

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_mac_sec_secy_conf_set(struct vtss_state_s *vtss_state, vtss_mac_sec_secy_t *e)
{
    u32                       port = VTSS_CHIP_PORT(e->port.port_no), val_tag, val_untag;
    u8                        offs, lport = e->lport, vport = e->vport;
    vtss_mac_sec_secy_conf_t *c = &e->conf;
    vtss_fa_macsec_tcam_t     t = {};

    // LPORT mapping
    REG_WRM_CTL(VTSS_MS_IBUF_MACSEC_ENA, e->enable, VTSS_BIT(port));
    REG_WR(VTSS_MS_IBUF_PORT_NUM_TO_CHIDS(port), VTSS_F_MS_IBUF_PORT_NUM_TO_CHIDS_ECHID(lport) |
                                                     VTSS_F_MS_IBUF_PORT_NUM_TO_CHIDS_PCHID(lport));
    REG_WR(VTSS_MS_IBUF_MOBS_CH_MISC(lport), VTSS_F_MS_IBUF_MOBS_CH_MISC_OTHER_CHID(lport));
    REG_WR(VTSS_MS_IBUF_MIBS_CH_FIFO_CFG(lport),
           VTSS_F_MS_IBUF_MIBS_CH_FIFO_CFG_CH_FIFO_BASE_ADDR(0) |
               VTSS_F_MS_IBUF_MIBS_CH_FIFO_CFG_CH_FIFO_LEN(6));
    REG_WR(VTSS_MS_IBUF_MOBS_CH_FIFO_CFG(lport),
           VTSS_F_MS_IBUF_MOBS_CH_FIFO_CFG_CH_FIFO_BASE_ADDR(0) |
               VTSS_F_MS_IBUF_MOBS_CH_FIFO_CFG_CH_FIFO_LEN(3));

    // VPORT mapping
    t.enable = e->enable;
    t.lport = lport;
    t.vport = vport;
    t.drop = !e->ctrl_enable;
    VTSS_RC(fa_macsec_tcam_set(vtss_state, vport, &t));

    // EAPOL control frame detection
    REG_WRM_SET(VTSS_MS_ICL_CP_MATCH_ENABLE_0(lport), VTSS_M_MS_ICL_CP_MATCH_ENABLE_0_E_TYPE_0);

    // ICPHR
    val_untag = 0U;
    if (c->validate_frames == VTSS_MAC_SEC_VF_STRICT) {
        val_tag = 2U;
        val_untag = 1U;
    } else if (c->validate_frames == VTSS_MAC_SEC_VF_CHECK) {
        val_tag = 1U;
    } else {
        val_tag = 0U;
    }
    REG_WR(VTSS_MS_ICPHR_SAM_FLOW_CTRL1_0(vport),
           VTSS_F_MS_ICPHR_SAM_FLOW_CTRL1_0_FLOW_TYPE(e->enable ? 2 : 0) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL1_0_REPLAY_PROTECT(c->replay_protect) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL1_0_ALLOW_TAGGED_DATA(1) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL1_0_ALLOW_UNTAGGED_DATA(1) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL1_0_VALIDATE_FRAMES_TAGGED(val_tag) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL1_0_VALIDATE_FRAMES_UNTAGGED(val_untag));
    offs = c->confidentiality_offset;
    REG_WR(VTSS_MS_ICPHR_SAM_FLOW_CTRL2_0(vport),
           VTSS_F_MS_ICPHR_SAM_FLOW_CTRL2_0_PRE_SECTAG_AUTH_LEN(12) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL2_0_CONFIDENTIALITY_OFFSET(offs) |
               VTSS_F_MS_ICPHR_SAM_FLOW_CTRL2_0_CONFIDENTIALITY_OFFSET_6(offs > 63 ? 1 : 0));

    return VTSS_RC_OK;
}

/* - Secure Channel (SC) management ----------------------------------------- */

// Little-endian encoding of SCI
static u32 fa_sci_get(vtss_mac_sec_sci_t *sci, u8 idx)
{
    u8 *p = sci->mac_addr.addr;
    u32 val;

    if (idx == 0U) {
        val = vtss_u32_le_get(p);
    } else if (idx == 1U) {
        val = fa_u16le(sci->port_id);
        val = (val << 16);
        val += vtss_u16_le_get(p + 4);
    } else {
        val = 0;
    }
    return val;
}

static u32 fa_mac_sec_uptime(void)
{
    vtss_mtimer_t t;

    VTSS_MTIMER_START(&t, 0);
    return t.timeout.tv_sec;
}

typedef struct {
    u32 msb;
    u32 lsb;
} fa_macsec_pn_t;

static vtss_mac_sec_pkt_num_t fa_macsec_pn_get(fa_macsec_pn_t pn)
{
    vtss_mac_sec_pkt_num_t r;

    r = pn.msb;
    r <<= 32U;
    r += pn.lsb;
    return r;
}

static fa_macsec_pn_t fa_macsec_pn_put(vtss_mac_sec_pkt_num_t pn)
{
    fa_macsec_pn_t r;

    r.lsb = (u32)pn;
    pn >>= 32U;
    r.msb = (u32)pn;
    return r;
}

static vtss_rc fa_macsec_rx_sa_state_get(vtss_state_t *vtss_state, u8 sc, u8 an, BOOL *in_use)
{
    u32 val;

    if (an < 2U) {
        REG_RD(VTSS_MS_ICPHR_SAM_SC_SA_MAP1_0(sc), &val);
        if (an == 0U) {
            val = VTSS_X_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE0(val);
        } else {
            val = VTSS_X_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE1(val);
        }
    } else {
        REG_RD(VTSS_MS_ICPHR_SAM_SC_SA_MAP2_0(sc), &val);
        if (an == 2U) {
            val = VTSS_X_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE2(val);
        } else {
            val = VTSS_X_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE3(val);
        }
    }
    *in_use = (val > 0U);
    return VTSS_RC_OK;
}

static vtss_rc fa_macsec_rx_sc_state_get(vtss_state_t *vtss_state, u8 sc, BOOL *rx)
{
    u8   an;
    BOOL in_use;

    // Channel is receiving if at least one SA is used
    *rx = FALSE;
    for (an = 0; an < 4U; an++) {
        if (fa_macsec_rx_sa_state_get(vtss_state, sc, an, &in_use) == VTSS_RC_OK && in_use) {
            *rx = TRUE;
            break;
        }
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_mac_sec_rx_sc_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sc_t *e)
{
    u8  sc = e->sc;
    u32 val, msk = VTSS_BIT(sc % 32);
    u8  vport = vtss_state->mac_sec.secy_table[e->sy].vport;

    // Enable/disable channel mapping
    if (sc < 32) {
        REG_RD(VTSS_MS_ICPHR_RXSC_ENTRY_ENABLE1, &val);
        REG_WRM_CTL(VTSS_MS_ICPHR_RXSC_ENTRY_ENABLE1, e->enable, msk);
    } else {
        REG_RD(VTSS_MS_ICPHR_RXSC_ENTRY_ENABLE2, &val);
        REG_WRM_CTL(VTSS_MS_ICPHR_RXSC_ENTRY_ENABLE2, e->enable, msk);
    }

    // Save timestamps when creating channel
    if ((val & msk) == 0U && e->enable) {
        e->created = fa_mac_sec_uptime();
        e->started = e->created;
        e->stopped = e->created;
    }

    REG_WR(VTSS_MS_ICPHR_RXSC_CAM_SCI_LO_0(sc), fa_sci_get(&e->sci, 0));
    REG_WR(VTSS_MS_ICPHR_RXSC_CAM_SCI_HI_0(sc), fa_sci_get(&e->sci, 1));
    REG_WR(VTSS_MS_ICPHR_RXSC_CAM_CTRL_0(sc), VTSS_F_MS_ICPHR_RXSC_CAM_CTRL_0_VPORT_INDEX(vport));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_mac_sec_rx_sc_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_rx_sc_t        *e,
                                          vtss_mac_sec_rx_sc_status_t *s)
{
    // State
    VTSS_RC(fa_macsec_rx_sc_state_get(vtss_state, e->sc, &s->receiving));

    // Timestamps
    s->created_time = e->created;
    s->started_time = e->started;
    s->stopped_time = e->stopped;

    return VTSS_RC_OK;
}

/* - Secure Association (SA) management ------------------------------------- */

vtss_rc vtss_cil_mac_sec_rx_sa_ctrl_set(struct vtss_state_s             *vtss_state,
                                        vtss_mac_sec_rx_sa_t            *e,
                                        const vtss_mac_sec_rx_sa_ctrl_t *c)
{
    u32                   val, ena = (c->enable ? 1U : 0U);
    u8                    sc = e->sc, sa = e->sa, an = e->an;
    BOOL                  rx_pre, rx_post, in_use_pre, in_use_post;
    vtss_mac_sec_rx_sc_t *s;
    fa_macsec_pn_t        pn;

    // SC to SA mapping
    VTSS_RC(fa_macsec_rx_sa_state_get(vtss_state, sc, an, &in_use_pre));
    VTSS_RC(fa_macsec_rx_sc_state_get(vtss_state, sc, &rx_pre));
    if (an == 0U) {
        REG_WRM(VTSS_MS_ICPHR_SAM_SC_SA_MAP1_0(sc),
                VTSS_F_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_INDEX0(sa) |
                    VTSS_F_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE0(ena),
                VTSS_M_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_INDEX0 |
                    VTSS_M_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE0);
    } else if (an == 1U) {
        REG_WRM(VTSS_MS_ICPHR_SAM_SC_SA_MAP1_0(sc),
                VTSS_F_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_INDEX1(sa) |
                    VTSS_F_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE1(ena),
                VTSS_M_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_INDEX1 |
                    VTSS_M_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE1);
    } else if (an == 2U) {
        REG_WRM(VTSS_MS_ICPHR_SAM_SC_SA_MAP2_0(sc),
                VTSS_F_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_INDEX2(sa) |
                    VTSS_F_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE2(ena),
                VTSS_M_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_INDEX2 |
                    VTSS_M_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE2);
    } else {
        REG_WRM(VTSS_MS_ICPHR_SAM_SC_SA_MAP2_0(sc),
                VTSS_F_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_INDEX3(sa) |
                    VTSS_F_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE3(ena),
                VTSS_M_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_INDEX3 |
                    VTSS_M_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE3);
    }
    VTSS_RC(fa_macsec_rx_sa_state_get(vtss_state, sc, an, &in_use_post));
    VTSS_RC(fa_macsec_rx_sc_state_get(vtss_state, sc, &rx_post));

    // Update SA timestamps if inUse changed
    if (in_use_post != in_use_pre) {
        if (in_use_post) {
            e->started = fa_mac_sec_uptime();
        } else {
            e->stopped = fa_mac_sec_uptime();
        }
    }

    // Update SC timestamps if Rx state changed
    if (rx_post != rx_pre) {
        s = &vtss_state->mac_sec.rx_sc_table[sc];
        if (rx_post) {
            s->started = fa_mac_sec_uptime();
        } else {
            s->stopped = fa_mac_sec_uptime();
        }
    }

    // Update nextPN
    if (c->upd_next_pn) {
        REG_RD(VTSS_MS_ICPHR_EIP66_NEXTPN_CTRL, &val);
        if (VTSS_X_MS_ICPHR_EIP66_NEXTPN_CTRL_ENABLE_UPDATE(val) == 0U) {
            pn = fa_macsec_pn_put(c->next_pn);
            REG_WR(VTSS_MS_ICPHR_EIP66_NEXTPN_LO, pn.lsb);
            REG_WR(VTSS_MS_ICPHR_EIP66_NEXTPN_HI, pn.msb);
            REG_WR(VTSS_MS_ICPHR_EIP66_NEXTPN_CTX_ADDR, sa);
            REG_WR(VTSS_MS_ICPHR_EIP66_NEXTPN_CTRL,
                   VTSS_F_MS_ICPHR_EIP66_NEXTPN_CTRL_ENABLE_UPDATE(1));
        }
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_mac_sec_rx_sa_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sa_t *e)
{
    u32                       val, upd_seq, iv[3], sa = e->sa;
    vtss_mac_sec_sak_t       *sak = &e->conf.sak;
    BOOL                      xpn, ext = (sak->len == 32);
    u8                       *p, sc = e->sc, an = e->an;
    vtss_mac_sec_secy_conf_t *c = &vtss_state->mac_sec.secy_table[e->sy].conf;
    vtss_mac_sec_rx_sa_ctrl_t ctrl = {};
    fa_macsec_pn_t            pn;

    if (e->enable) {
        // Save timestamps when creating SA
        REG_RD(VTSS_MS_ICPHR_XFORM_REC0_W0(sa), &val);
        if (VTSS_X_MS_ICPHR_XFORM_REC0_W0_TOP(val) == 0U) {
            e->created = fa_mac_sec_uptime();
            e->started = 0;
            e->stopped = 0;
        }
    } else {
        // Delete by disabling SA
        VTSS_RC(vtss_cil_mac_sec_rx_sa_ctrl_set(vtss_state, e, &ctrl));
    }

    switch (c->cipher_suite) {
    case VTSS_MAC_SEC_CS_GCM_AES_128:
        val = 5;
        xpn = FALSE;
        break;
    case VTSS_MAC_SEC_CS_GCM_AES_256:
        val = 7;
        xpn = FALSE;
        break;
    case VTSS_MAC_SEC_CS_GCM_AES_XPN_128:
        val = 5;
        xpn = TRUE;
        break;
    default:
        val = 7;
        xpn = TRUE;
        break;
    }
    upd_seq = (c->validate_frames == VTSS_MAC_SEC_VF_DISABLED ? 0 : 1);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W0(sa),
           VTSS_F_MS_ICPHR_XFORM_REC0_W0_TOP(e->enable ? 15 : 0) |
               VTSS_F_MS_ICPHR_XFORM_REC0_W0_ROLLOVER_MODE(1) |
               VTSS_F_MS_ICPHR_XFORM_REC0_W0_UPDATE_SEQ(upd_seq) |
               VTSS_F_MS_ICPHR_XFORM_REC0_W0_ENCR_AUTH(1) |
               VTSS_F_MS_ICPHR_XFORM_REC0_W0_CRYPTO_ALG(val) |
               VTSS_F_MS_ICPHR_XFORM_REC0_W0_SEQ_TYPE(xpn ? 2 : 1));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W1(sa),
           VTSS_F_MS_ICPHR_XFORM_REC0_W1_SC_INDEX(sc) | VTSS_F_MS_ICPHR_XFORM_REC0_W1_SA_AN(an));

    // SA key
    p = sak->key;
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W2(sa), vtss_u32_le_get(p + 0U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W3(sa), vtss_u32_le_get(p + 4U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W4(sa), vtss_u32_le_get(p + 8U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W5(sa), vtss_u32_le_get(p + 12U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W6(sa), ext ? vtss_u32_le_get(p + 16U) : 0);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W7(sa), ext ? vtss_u32_le_get(p + 20U) : 0);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W8(sa), ext ? vtss_u32_le_get(p + 24U) : 0);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W9(sa), ext ? vtss_u32_le_get(p + 28U) : 0);

    // SA hash
    p = sak->hash;
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W10(sa), vtss_u32_le_get(p + 0U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W11(sa), vtss_u32_le_get(p + 4U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W12(sa), vtss_u32_le_get(p + 8U));
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W13(sa), vtss_u32_le_get(p + 12U));

    // Sequence number
    pn = fa_macsec_pn_put(e->conf.next_pn);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W14(sa), pn.lsb);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W15(sa), pn.msb);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W16(sa), c->replay_window);

    // Initialization Vector (IV)
    p = sak->salt;
    if (xpn) {
        iv[0] = (vtss_u32_le_get(p) ^ vtss_u32_le_get(e->conf.ssci.buf));
        iv[1] = vtss_u32_le_get(p + 4U);
        iv[2] = vtss_u32_le_get(p + 8U);
    } else {
        vtss_mac_sec_sci_t *s = &vtss_state->mac_sec.rx_sc_table[e->sc].sci;
        iv[0] = fa_sci_get(s, 0);
        iv[1] = fa_sci_get(s, 1);
        if (iv[0] == 0xffffffffU && iv[1] == 0xffffffffU) {
            // Experimental SCI, IV zero used
            iv[0] = 0;
            iv[1] = 0;
        }
        iv[2] = 0;
    }
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W17(sa), iv[0]);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W18(sa), iv[1]);
    REG_WR(VTSS_MS_ICPHR_XFORM_REC0_W19(sa), iv[2]);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_mac_sec_rx_sa_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_rx_sa_t        *e,
                                          vtss_mac_sec_rx_sa_status_t *s)
{
    u8                     sa = e->sa;
    fa_macsec_pn_t         pn;
    vtss_mac_sec_pkt_num_t window;

    // State/inUse
    VTSS_RC(fa_macsec_rx_sa_state_get(vtss_state, e->sc, sa, &s->in_use));

    // Find nextPN and lowestPN
    REG_RD(VTSS_MS_ICPHR_XFORM_REC0_W14(sa), &pn.lsb);
    REG_RD(VTSS_MS_ICPHR_XFORM_REC0_W15(sa), &pn.msb);
    s->next_pn = fa_macsec_pn_get(pn);
    window = vtss_state->mac_sec.secy_table[e->sy].conf.replay_window;
    s->lowest_pn = (s->next_pn > window ? (s->next_pn - window) : 0);

    // Timestamps
    s->created_time = e->created;
    s->started_time = e->started;
    s->stopped_time = e->stopped;

    return VTSS_RC_OK;
}

/* - Debug print --------------------------------------------------- */

static vtss_rc fa_debug_macsec_ibuf(vtss_state_t                  *vtss_state,
                                    lmu_ss_t                      *ss,
                                    const vtss_debug_info_t *const info)
{
    u32 i;

    vtss_fa_debug_reg_header(ss, "MS_IBUF:MXBS");
    FA_DEBUG_REG_NAME(ss, MS_IBUF, MACSEC_ENA, "MACSEC_ENA");
    for (i = 0U; i < RT_CHIP_PORTS; i++) {
        FA_DEBUG_REGX_NAME(ss, MS_IBUF, PORT_NUM_TO_CHIDS, i, "PNUM_TO_CHIDS");
    }
    pr("\n");

    vtss_fa_debug_reg_header(ss, "MS_IBUF:MIBS");
    for (i = 0U; i < VTSS_MAC_SEC_PORT_CNT; i++) {
        FA_DEBUG_REGX_NAME(ss, MS_IBUF, MIBS_CH_FIFO_CFG, i, "MIBS_CH_FIFO_CFG");
    }
    pr("\n");

    vtss_fa_debug_reg_header(ss, "MS_IBUF:MOBS");
    for (i = 0U; i < VTSS_MAC_SEC_PORT_CNT; i++) {
        FA_DEBUG_REGX_NAME(ss, MS_IBUF, MOBS_CH_FIFO_CFG, i, "MOBS_CH_FIFO_CFG");
        FA_DEBUG_REGX_NAME(ss, MS_IBUF, MOBS_CH_MISC, i, "MOBS_CH_MISC");
    }
    pr("\n");

    return VTSS_RC_OK;
}

static vtss_rc fa_debug_macsec_icl(vtss_state_t                  *vtss_state,
                                   lmu_ss_t                      *ss,
                                   const vtss_debug_info_t *const info)

{
    u32 i, j, val;

    vtss_fa_debug_reg_header(ss, "MS_ICL:TCAM");
    FA_DEBUG_REG_NAME(ss, MS_ICL, TCAM_ENTRY_ENABLE1, "ENABLE1");
    FA_DEBUG_REG_NAME(ss, MS_ICL, TCAM_ENTRY_ENABLE2, "ENABLE2");
    FA_DEBUG_REG_NAME(ss, MS_ICL, TCAM_ENTRY_ENABLE3, "ENABLE3");
    FA_DEBUG_REG_NAME(ss, MS_ICL, TCAM_ENTRY_ENABLE4, "ENABLE4");
    pr("\n");

    for (i = 0U; i < FA_MACSEC_TCAM_CNT; i++) {
        j = (i / 32U);
        if (j == 0U) {
            REG_RD(VTSS_MS_ICL_TCAM_ENTRY_ENABLE1, &val);
        } else if (j == 1U) {
            REG_RD(VTSS_MS_ICL_TCAM_ENTRY_ENABLE2, &val);
        } else if (j == 2U) {
            REG_RD(VTSS_MS_ICL_TCAM_ENTRY_ENABLE3, &val);
        } else {
            REG_RD(VTSS_MS_ICL_TCAM_ENTRY_ENABLE4, &val);
        }
        if ((val & VTSS_BIT(i % 32)) == 0U) {
            // Skip disabled entry
            continue;
        }
        vtss_fa_debug_reg_header(ss, "MS_ICL:TCAM");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_KEY0_0, i, "KEY0");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_MASK0_0, i, "MASK0");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_KEY1_0, i, "KEY1");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_MASK1_0, i, "MASK1");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_KEY2_0, i, "KEY2");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_MASK2_0, i, "MASK2");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_KEY3_0, i, "KEY3");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_MASK3_0, i, "MASK3");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_KEY4_0, i, "KEY4");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_MASK4_0, i, "MASK4");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, TCAM_POLICY0, i, "POLICY0");
        pr("\n");
    }

    vtss_fa_debug_reg_header(ss, "MS_ICL:CONTROL_PACKET");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_0, "DA_MATCH_0");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_0, "DA_ET_MATCH_0");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_1, "DA_MATCH_1");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_1, "DA_ET_MATCH_1");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_2, "DA_MATCH_2");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_2, "DA_ET_MATCH_2");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_3, "DA_MATCH_3");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_3, "DA_ET_MATCH_3");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_4, "DA_MATCH_4");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_4, "DA_ET_MATCH_4");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_5, "DA_MATCH_5");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_5, "DA_ET_MATCH_5");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_6, "DA_MATCH_6");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_6, "DA_ET_MATCH_6");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_MATCH_7, "DA_MATCH_7");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_ET_MATCH_7, "DA_ET_MATCH_7");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_44_BITS_HI, "DA_44_BITS_HI");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_44_BITS_LO, "DA_44_BITS_LO");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_48_BITS_HI, "DA_48_BITS_HI");
    FA_DEBUG_REG_NAME(ss, MS_ICL, CP_MAC_DA_48_BITS_LO, "DA_48_BITS_LO");
    pr("\n");

    vtss_fa_debug_reg_header(ss, "MS_ICL:CH_SET_PAGE0");
    for (i = 0U; i < VTSS_MAC_SEC_PORT_CNT; i++) {
        FA_DEBUG_REGX_NAME(ss, MS_ICL, CP_MATCH_MODE_0, i, "CP_MATCH_MODE_0");
        FA_DEBUG_REGX_NAME(ss, MS_ICL, CP_MATCH_ENABLE_0, i, "CP_MATCH_ENABLE_0");
    }
    pr("\n");

    return VTSS_RC_OK;
}

typedef struct {
    vtss_state_t *vs;
    lmu_ss_t     *ss;
    BOOL          full;
    BOOL          hdr;
    lmu_fmt_buf_t buf;
} fa_macsec_pr_t;

#define FA_DEBUG_MACSEC_CNT(buf, tgt, addr, name)                                                  \
    fa_debug_macsec_cnt(buf, REG_ADDR(VTSS_##tgt##_##addr), name)

static void fa_debug_macsec_cnt(fa_macsec_pr_t *t, u32 addr, const char *name)
{
    lmu_ss_t *ss = t->ss;
    u32       val;

    if (vtss_fa_rd(t->vs, addr, &val) == VTSS_RC_OK && (t->full || val > 0U)) {
        if (t->hdr) {
            t->hdr = FALSE;
            pr("%s\n", &t->buf);
        }
        pr("%-20s: %10u\n", name, val);
    }
}

static vtss_rc fa_debug_macsec_icphr(vtss_state_t                  *vtss_state,
                                     lmu_ss_t                      *ss,
                                     const vtss_debug_info_t *const info)

{
    fa_macsec_pr_t t;
    u32            i, val, map1, map2, a = info->action;

    if (a == 0) {
        a = VTSS_MAC_SEC_DBG_ALL;
    }

    // SecY table
    for (i = 0U; i < VTSS_MAC_SEC_SECY_CNT; i++) {
        if ((a & VTSS_MAC_SEC_DBG_SECY) == 0U) {
            break;
        }
        REG_RD(VTSS_MS_ICPHR_SAM_FLOW_CTRL1_0(i), &val);
        if (VTSS_X_MS_ICPHR_SAM_FLOW_CTRL1_0_FLOW_TYPE(val) == 0U) {
            continue;
        }
        vtss_fa_debug_reg_header(ss, "MS_ICPHR:FLOW_CONTROL_PAGE");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, SAM_FLOW_CTRL1_0, i, "SAM_FLOW_CTRL1");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, SAM_FLOW_CTRL2_0, i, "SAM_FLOW_CTRL2");
        pr("\n");
    }

    // SecY counters
    t.vs = vtss_state;
    t.ss = ss;
    t.full = info->full;
    for (i = 0U; i < VTSS_MAC_SEC_SECY_CNT; i++) {
        if ((a & VTSS_MAC_SEC_DBG_SECY) == 0U) {
            break;
        }
        VTSS_FMT(t.buf, "MS_ICPHR:SECY_COUNTERS[%u]", i);
        t.hdr = TRUE;
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_TRANSFORMERRPKTS_LO(i), "TransErrPkts");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSCTRL_LO(i), "InPktsCtrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSUNTAGGED_LO(i), "InPktsUntagged");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSNOTAG_LO(i), "InPktsNoTag");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSBADTAG_LO(i), "InPktsBadTag");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSNOSCI_LO(i), "InPktsNoSCI");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSUNKNOWNSCI_LO(i), "InPktsUnknownSCI");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSTAGGEDCTRL_LO(i), "InPktsTaggedCtrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SECY_0_INPKTSSANOTINUSE_LO(i), "InPktsSANotInUse");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC0_0_IFINOCTETSUNCONTROLLED_LO(i), "InOctsUnctrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC0_0_IFINUCASTPKTSUNCONTROLLED_LO(i), "InUcUnctrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC0_0_IFINMULTICASTPKTSUNCONTROLLED_LO(i), "InMcUnctrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC0_0_IFINBROADCASTPKTSUNCONTROLLED_LO(i), "InBcUnctrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC1_0_IFINOCTETSCONTROLLED_LO(i), "InOctsCtrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC1_0_IFINUCASTPKTSCONTROLLED_LO(i), "InUcCtrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC1_0_IFINMULTICASTPKTSCONTROLLED_LO(i), "InMcCtrl");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, IFC1_0_IFINBROADCASTPKTSCONTROLLED_LO(i), "InBcCtrl");
        if (!t.hdr) {
            pr("\n");
        }
    }

    // SC table
    for (i = 0U; i < VTSS_MAC_SEC_RX_SC_CNT; i++) {
        if ((a & VTSS_MAC_SEC_DBG_RX_SC) == 0U) {
            break;
        }
        if (i < 32) {
            REG_RD(VTSS_MS_ICPHR_RXSC_ENTRY_ENABLE1, &val);
        } else {
            REG_RD(VTSS_MS_ICPHR_RXSC_ENTRY_ENABLE2, &val);
        }
        if ((val & VTSS_BIT(i % 32)) == 0) {
            continue;
        }
        vtss_fa_debug_reg_header(ss, "MS_ICPHR:RXSC_CAM_KEY_PAGE");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, RXSC_CAM_SCI_LO_0, i, "RXSC_CAM_SCI_LO");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, RXSC_CAM_SCI_HI_0, i, "RXSC_CAM_SCI_HI");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, RXSC_CAM_CTRL_0, i, "RXSC_CAM_CTRL");
        pr("\n");
    }

    // SA mappings
    for (i = 0U; i < VTSS_MAC_SEC_RX_SC_CNT; i++) {
        if ((a & VTSS_MAC_SEC_DBG_RX_SC) == 0U) {
            break;
        }
        REG_RD(VTSS_MS_ICPHR_SAM_SC_SA_MAP1_0(i), &map1);
        REG_RD(VTSS_MS_ICPHR_SAM_SC_SA_MAP2_0(i), &map2);
        if (VTSS_X_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE0(map1) == 0 &&
            VTSS_X_MS_ICPHR_SAM_SC_SA_MAP1_0_SA_IN_USE1(map1) == 0 &&
            VTSS_X_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE2(map2) == 0 &&
            VTSS_X_MS_ICPHR_SAM_SC_SA_MAP2_0_SA_IN_USE3(map2) == 0) {
            continue;
        }
        vtss_fa_debug_reg_header(ss, "MS_ICPHR:SAM_SC_MAP");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, SAM_SC_SA_MAP1_0, i, "MAP1");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, SAM_SC_SA_MAP2_0, i, "MAP2");
        pr("\n");
    }

    // SA keys
    for (i = 0U; i < VTSS_MAC_SEC_RX_SA_CNT; i++) {
        if ((a & VTSS_MAC_SEC_DBG_RX_SA) == 0U) {
            break;
        }
        REG_RD(VTSS_MS_ICPHR_XFORM_REC0_W0(i), &val);
        if (VTSS_X_MS_ICPHR_XFORM_REC0_W0_TOP(val) == 0) {
            continue;
        }
        vtss_fa_debug_reg_header(ss, "MS_ICPHR:TRANSFORM_RECORDS_PAGE");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W0, i, "W0");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W1, i, "W1");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W2, i, "W2");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W3, i, "W3");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W4, i, "W4");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W5, i, "W5");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W6, i, "W6");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W7, i, "W7");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W8, i, "W8");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W9, i, "W9");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W10, i, "W10");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W11, i, "W11");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W12, i, "W12");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W13, i, "W13");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W14, i, "W14");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W15, i, "W15");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W16, i, "W16");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W17, i, "W17");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W18, i, "W18");
        FA_DEBUG_REGX_NAME(ss, MS_ICPHR, XFORM_REC0_W19, i, "W19");
        pr("\n");
    }

    // SA counters
    for (i = 0U; i < VTSS_MAC_SEC_RX_SA_CNT; i++) {
        if ((a & VTSS_MAC_SEC_DBG_RX_SA) == 0U) {
            break;
        }
        VTSS_FMT(t.buf, "MS_ICPHR:SA_COUNTERS[%u]", i);
        t.hdr = TRUE;
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INOCTETSDECRYPTED_LO(i), "InOctsDecrypt");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INOCTETSVALIDATED_LO(i), "InOctsValidated");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSUNCHECKED_LO(i), "InPktsUnchecked");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSDELAYED_LO(i), "InPktsDelayed");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSLATE_LO(i), "InPktsLate");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSOK_LO(i), "InPktsOk");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSINVALID_LO(i), "InPktsInvalid");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSNOTVALID_LO(i), "InPktsNotvalid");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSNOTUSINGSA_LO(i), "InPktsNotUsingSA");
        FA_DEBUG_MACSEC_CNT(&t, MS_ICPHR, SA_0_INPKTSUNUSEDSA_LO(i), "InPktsUnUsedSA");
        if (!t.hdr) {
            pr("\n");
        }
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_debug_macsec(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
    u32 a = info->action;

    if (a == 0 || (a & VTSS_MAC_SEC_DBG_SECY) > 0U) {
        VTSS_RC(fa_debug_macsec_ibuf(vtss_state, ss, info));
        VTSS_RC(fa_debug_macsec_icl(vtss_state, ss, info));
    }
    VTSS_RC(fa_debug_macsec_icphr(vtss_state, ss, info));
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_mac_sec_debug_print(vtss_state_t                  *vtss_state,
                                    lmu_ss_t                      *ss,
                                    const vtss_debug_info_t *const info)
{
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_MACSEC, fa_debug_macsec, vtss_state, ss, info));
    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

static vtss_rc fa_macsec_port_map_set(vtss_state_t *vtss_state) { return VTSS_RC_OK; }

static vtss_rc fa_macsec_init(vtss_state_t *vtss_state)
{
    u16 et = fa_u16le(0x888e);

    // Register 0 is used for FA_ICL_IDX_EAPOL
    REG_WR(VTSS_MS_ICL_CP_MAC_DA_ET_MATCH_0,
           VTSS_F_MS_ICL_CP_MAC_DA_ET_MATCH_0_CP_MAC_DA_ET_MATCH_0_ETHER_TYPE_MATCH(et));
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_mac_sec_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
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
