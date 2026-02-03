// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_MACSEC
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_FA) && defined(VTSS_FEATURE_MAC_SEC)

/* - CIL functions ------------------------------------------------- */

#define FA_MACSEC_CH_CNT    15U
#define FA_MACSEC_TCAM_CNT  128U
#define FA_MACSEC_VPORT_CNT 64U

typedef struct {
    // Key fields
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

static vtss_rc fa_macsec_tcam_add(vtss_state_t *vtss_state, u16 i, vtss_fa_macsec_tcam_t *e)
{
    u16 j = (i / 32U);
    u32 val = VTSS_BIT(i % 32);
    u8 *p = e->dmac.addr;

    // Enable entry
    if (j == 0U) {
        REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET1, val);
    } else if (j == 1U) {
        REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET2, val);
    } else if (j == 2U) {
        REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET3, val);
    } else {
        REG_WR(VTSS_MS_ICL_TCAM_ENTRY_SET4, val);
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
    u32                   port = VTSS_CHIP_PORT(e->port.port_no);
    vtss_fa_macsec_tcam_t t = {};

    // LPORT mapping
    REG_WRM_CTL(VTSS_MS_IBUF_MACSEC_ENA, e->enable, VTSS_BIT(port));
    REG_WR(VTSS_MS_IBUF_PORT_NUM_TO_CHIDS(port),
           VTSS_F_MS_IBUF_PORT_NUM_TO_CHIDS_ECHID(e->lport) |
               VTSS_F_MS_IBUF_PORT_NUM_TO_CHIDS_PCHID(e->lport));
    REG_WR(VTSS_MS_IBUF_MOBS_CH_MISC(e->lport), VTSS_F_MS_IBUF_MOBS_CH_MISC_OTHER_CHID(e->lport));
    REG_WR(VTSS_MS_IBUF_MIBS_CH_FIFO_CFG(e->lport),
           VTSS_F_MS_IBUF_MIBS_CH_FIFO_CFG_CH_FIFO_BASE_ADDR(0) |
               VTSS_F_MS_IBUF_MIBS_CH_FIFO_CFG_CH_FIFO_LEN(6U));
    REG_WR(VTSS_MS_IBUF_MOBS_CH_FIFO_CFG(e->lport),
           VTSS_F_MS_IBUF_MOBS_CH_FIFO_CFG_CH_FIFO_BASE_ADDR(0) |
               VTSS_F_MS_IBUF_MOBS_CH_FIFO_CFG_CH_FIFO_LEN(3));

    // VPORT mapping
    t.lport = e->lport;
#if 0
    t.vid_ena = TRUE;
    t.vid = 0x123;
    t.etype_ena = TRUE;
    t.etype = 0x4567;
#endif
    t.vport = e->vport;
    VTSS_RC(fa_macsec_tcam_add(vtss_state, 0, &t));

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
    for (i = 0U; i < FA_MACSEC_CH_CNT; i++) {
        FA_DEBUG_REGX_NAME(ss, MS_IBUF, MIBS_CH_FIFO_CFG, i, "MIBS_CH_FIFO_CFG");
    }
    pr("\n");

    vtss_fa_debug_reg_header(ss, "MS_IBUF:MOBS");
    for (i = 0U; i < FA_MACSEC_CH_CNT; i++) {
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
    for (i = 0U; i < FA_MACSEC_CH_CNT; i++) {
        FA_DEBUG_REGX_NAME(ss, MS_ICL, CP_MATCH_MODE_0, i, "CP_MATCH_MODE_0");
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
    u32            i;

    t.vs = vtss_state;
    t.ss = ss;
    t.full = info->full;
    for (i = 0U; i < FA_MACSEC_VPORT_CNT; i++) {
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

    return VTSS_RC_OK;
}

static vtss_rc fa_debug_macsec(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
    VTSS_RC(fa_debug_macsec_ibuf(vtss_state, ss, info));
    VTSS_RC(fa_debug_macsec_icl(vtss_state, ss, info));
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

static vtss_rc fa_macsec_init(vtss_state_t *vtss_state) { return VTSS_RC_OK; }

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
