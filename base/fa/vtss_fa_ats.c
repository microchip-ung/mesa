// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_QOS
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_FA) && defined(VTSS_FEATURE_ATS)

#define DEBUG_BREAK_LINE ("----------------------------------\n")

#define MIN_CIR_BPS 250000 // To ensure it can fit inside LRDC register 23 bits (~244 kbit/s)
#define MAX_E2FD_NS ((1 << 29) - 1) // E2FD register is 29 bits (~536 ms)

#define ATS_VPORT(cp) (160U + (cp) + ((cp) / 3U))

static vtss_rc fa_ats_stream_del(vtss_state_t *vtss_state, const vtss_ats_id_t ats_id)
{
    REG_WR(VTSS_ANA_AC_ATS_ATS_CFG(FA_ATS_HW_ID(ats_id)), VTSS_F_ANA_AC_ATS_ATS_CFG_RESET(1));
    REG_WR(VTSS_ANA_AC_ATS_ATS_LRDC_CFG(FA_ATS_HW_ID(ats_id)), 0);
    REG_WR(VTSS_ANA_AC_ATS_ATS_E2FD_CFG(FA_ATS_HW_ID(ats_id)), 0);
    REG_WR(VTSS_ANA_AC_ATS_ATS_MAX_RES_CFG(FA_ATS_HW_ID(ats_id)), 0);
    return VTSS_RC_OK;
}

static vtss_rc fa_ats_stream_set(vtss_state_t *vtss_state, const vtss_ats_id_t ats_id)
{
    vtss_ats_conf_t *conf = &vtss_state->ats.conf[ats_id];
    uint64_t         lengthRecoveryDuration = 0ULL;
    uint64_t         emptyToFullDuration = 0ULL;
    u32              value;

    if (!conf->enable) {
        fa_ats_stream_del(vtss_state, ats_id);
        return VTSS_RC_OK;
    }

    if (conf->cir && conf->cir < MIN_CIR_BPS) {
        VTSS_E("CIR %u bps is below minimum 250 kbps", conf->cir);
        return VTSS_RC_ERROR;
    }

    lengthRecoveryDuration = conf->cir ? (256ULL * 8 * 1000000000ULL / conf->cir) : 0ULL;
    emptyToFullDuration = conf->cir ? (1000000000ULL * conf->cbs / conf->cir) : 0ULL;

    if (emptyToFullDuration > MAX_E2FD_NS) {
        VTSS_E("E2FD %llu ns exceeds register max %llu ns (CBS too large for CIR)",
               emptyToFullDuration, MAX_E2FD_NS);
        return VTSS_RC_ERROR;
    }

    if (conf->max_residence_time > VTSS_M_ANA_AC_ATS_ATS_MAX_RES_CFG_MAX_RES) {
        VTSS_E("max_residence_time %u ns exceeds register max %u ns", conf->max_residence_time,
               VTSS_M_ANA_AC_ATS_ATS_MAX_RES_CFG_MAX_RES);
        return VTSS_RC_ERROR;
    }

    REG_RD(VTSS_ANA_AC_ATS_ATS_CFG(FA_ATS_HW_ID(ats_id)), &value);
    REG_WRM(VTSS_ANA_AC_ATS_ATS_CFG(FA_ATS_HW_ID(ats_id)),
            VTSS_F_ANA_AC_ATS_ATS_CFG_ENABLE(1) |
                VTSS_F_ANA_AC_ATS_ATS_CFG_RESET(VTSS_X_ANA_AC_ATS_ATS_CFG_ENABLE(value) ? 0 : 1) |
                VTSS_F_ANA_AC_ATS_ATS_CFG_GAP_VAL(conf->gap_val),
            VTSS_M_ANA_AC_ATS_ATS_CFG_ENABLE | VTSS_M_ANA_AC_ATS_ATS_CFG_RESET |
                VTSS_M_ANA_AC_ATS_ATS_CFG_GAP_VAL);

    REG_WRM(VTSS_ANA_AC_ATS_ATS_LRDC_CFG(FA_ATS_HW_ID(ats_id)),
            VTSS_F_ANA_AC_ATS_ATS_LRDC_CFG_LRDC(lengthRecoveryDuration),
            VTSS_M_ANA_AC_ATS_ATS_LRDC_CFG_LRDC);

    REG_WRM(VTSS_ANA_AC_ATS_ATS_E2FD_CFG(FA_ATS_HW_ID(ats_id)),
            VTSS_F_ANA_AC_ATS_ATS_E2FD_CFG_E2FD(emptyToFullDuration),
            VTSS_M_ANA_AC_ATS_ATS_E2FD_CFG_E2FD);

    REG_WRM(VTSS_ANA_AC_ATS_ATS_MAX_RES_CFG(FA_ATS_HW_ID(ats_id)),
            VTSS_F_ANA_AC_ATS_ATS_MAX_RES_CFG_MAX_RES(conf->max_residence_time),
            VTSS_M_ANA_AC_ATS_ATS_MAX_RES_CFG_MAX_RES);

    VTSS_D("ats_id = %u, enable = %u, cir = %u, cbs = %u, mrt = %u", ats_id, conf->enable,
           conf->cir, conf->cbs, conf->max_residence_time);

    uint32_t lrdc_readback;
    REG_RD(VTSS_ANA_AC_ATS_ATS_LRDC_CFG(FA_ATS_HW_ID(ats_id)), &lrdc_readback);
    lrdc_readback = VTSS_X_ANA_AC_ATS_ATS_LRDC_CFG_LRDC(lrdc_readback);

    uint32_t e2fd_readback;
    REG_RD(VTSS_ANA_AC_ATS_ATS_E2FD_CFG(FA_ATS_HW_ID(ats_id)), &e2fd_readback);
    e2fd_readback = VTSS_X_ANA_AC_ATS_ATS_E2FD_CFG_E2FD(e2fd_readback);

    VTSS_D("LRDC = %llu, LRDC (reg) = %u", lengthRecoveryDuration, lrdc_readback);
    VTSS_D("E2FD = %llu, E2FD (reg) = %u", emptyToFullDuration, e2fd_readback);

    return VTSS_RC_OK;
}

BOOL vtss_fa_ats_port_list_empty(const vtss_ats_conf_t *conf)
{
    u32 i;

    for (i = 0U; i < VTSS_PORT_ARRAY_SIZE; i++) {
        if (conf->port_list[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL fa_ats_on_port(const vtss_ats_conf_t *conf, vtss_port_no_t port_no)
{
    return conf->enable && (conf->port_list[port_no] || vtss_fa_ats_port_list_empty(conf));
}

static BOOL fa_ats_port_used(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 i;

    for (i = 0U; i < VTSS_ATS_CNT; i++) {
        if (fa_ats_on_port(&vtss_state->ats.conf[i], port_no)) {
            return TRUE;
        }
    }
    return FALSE;
}

vtss_rc vtss_fa_ats_port_update(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_shaper_t    shapers[8] = {};
    vtss_ats_conf_t *conf;
    u32              cp = VTSS_CHIP_PORT(port_no);
    u32              i, value, se = FA_HSCH_L0_OT_SE(cp), vport = ATS_VPORT(cp);
    BOOL             used = fa_ats_port_used(vtss_state, port_no);

    if (cp >= RT_CHIP_PORT_CPU || vtss_state->ats.qgrp == 0U ||
        vtss_state->hqos.port_conf[port_no].sch_mode == VTSS_HQOS_SCH_MODE_HIERARCHICAL) {
        return VTSS_RC_OK;
    }

    REG_RD(VTSS_HSCH_QSHP_ALLOC_CFG(se), &value);
    if (!used &&
        VTSS_X_HSCH_QSHP_ALLOC_CFG_QSHP_MAX(value) < VTSS_X_HSCH_QSHP_ALLOC_CFG_QSHP_MIN(value)) {
        REG_WR(VTSS_XQS_MAP_CFG_CFG, VTSS_F_XQS_MAP_CFG_CFG_MAP_CFG_CFG(vtss_state->ats.qgrp));
        REG_WR(VTSS_XQS_QMAP_VPORT_TBL(0, cp), VTSS_F_XQS_QMAP_VPORT_TBL_QMAP_VPORT_VAL(cp * 8U));
        return VTSS_RC_OK;
    }

    REG_WR(VTSS_XQS_MAP_CFG_CFG, VTSS_F_XQS_MAP_CFG_CFG_MAP_CFG_CFG(vtss_state->ats.qgrp));
    REG_WR(VTSS_XQS_QMAP_VPORT_TBL(0, cp),
           VTSS_F_XQS_QMAP_VPORT_TBL_QMAP_VPORT_VAL(used ? vport : (cp * 8U)));

    if (used) {
        REG_WRM(VTSS_XQS_QMAP_PORT_MODE(cp), VTSS_F_XQS_QMAP_PORT_MODE_QMAP_MODE_SERVICE(3),
                VTSS_M_XQS_QMAP_PORT_MODE_QMAP_MODE_SERVICE);
        REG_WR(VTSS_XQS_MAP_CFG_CFG, VTSS_F_XQS_MAP_CFG_CFG_MAP_CFG_CFG(vport));
        REG_WR(VTSS_XQS_QMAP_SE_TBL(0), VTSS_F_XQS_QMAP_SE_TBL_QMAP_SE_VAL(se));
        REG_WR(VTSS_XQS_QMAP_QOS_TBL(0), VTSS_F_XQS_QMAP_QOS_TBL_QMAP_QOS_SEL(1));
        REG_WR(VTSS_XQS_QMAP_QOS_SIZE(0), VTSS_F_XQS_QMAP_QOS_SIZE_QMAP_QOS_SIZE(0));
        REG_WR(VTSS_HSCH_QSHP_ALLOC_CFG(se), VTSS_F_HSCH_QSHP_ALLOC_CFG_QSHP_MIN(0) |
                                                 VTSS_F_HSCH_QSHP_ALLOC_CFG_QSHP_MAX(7) |
                                                 VTSS_F_HSCH_QSHP_ALLOC_CFG_QSHP_BASE(8U * cp));
    }

    for (i = 0U; i < 8U; i++) {
        shapers[i].rate = VTSS_BITRATE_DISABLED;
    }
    for (i = 0U; i < VTSS_ATS_CNT; i++) {
        conf = &vtss_state->ats.conf[i];
        if (used && fa_ats_on_port(conf, port_no) && conf->cir != 0U) {
            shapers[i % 8U].rate = (vtss_bitrate_t)VTSS_DIV64_ROUND_UP(conf->cir, 1000U);
            shapers[i % 8U].level = MAX(1U, conf->cbs / 8U);
            shapers[i % 8U].mode =
                (conf->gap_val == 0U ? VTSS_SHAPER_MODE_DATA : VTSS_SHAPER_MODE_LINE);
        }
    }
    VTSS_RC(vtss_fa_qos_se_queue_shaper_conf_set(vtss_state, port_no, se, shapers));

    if (!used) {
        REG_WR(VTSS_HSCH_QSHP_ALLOC_CFG(se), VTSS_F_HSCH_QSHP_ALLOC_CFG_QSHP_MIN(1) |
                                                 VTSS_F_HSCH_QSHP_ALLOC_CFG_QSHP_MAX(0) |
                                                 VTSS_F_HSCH_QSHP_ALLOC_CFG_QSHP_BASE(0));
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_ats_hsch_update(vtss_state_t *vtss_state)
{
    vtss_port_no_t port_no;
    BOOL           any = FALSE;
    u32            i;

    for (i = 0U; i < VTSS_ATS_CNT; i++) {
        any = (any || vtss_state->ats.conf[i].enable);
    }

    if (any && vtss_state->ats.qgrp == 0U) {
        vtss_state->ats.qgrp = vtss_cil_l2_qgrp_ref(vtss_state, FA_QGRP_OWNER_ATS, 0U);
        if (vtss_state->ats.qgrp == 0U) {
            return VTSS_RC_ERROR;
        }
    }

    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        VTSS_RC(vtss_fa_ats_port_update(vtss_state, port_no));
    }

    if (!any && vtss_state->ats.qgrp != 0U) {
        VTSS_RC(vtss_cil_l2_qgrp_unref(vtss_state, FA_QGRP_OWNER_ATS, 0U));
        vtss_state->ats.qgrp = 0U;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_ats_stream_set(vtss_state_t *vtss_state, const vtss_ats_id_t ats_id)
{
    if (ats_id >= 8U) {
        VTSS_E("ats_id %u: a maximum of 8 ATS streams is supported", ats_id);
        return VTSS_RC_ERROR;
    }
    VTSS_RC(fa_ats_stream_set(vtss_state, ats_id));
    VTSS_RC(fa_ats_hsch_update(vtss_state));
    return vtss_fa_ats_iflow_update(vtss_state, ats_id);
}

static vtss_rc fa_ats_stream_get(vtss_state_t *vtss_state, const vtss_ats_id_t ats_id)
{
    vtss_ats_conf_t *conf = &vtss_state->ats.conf[ats_id];
    uint32_t         value = 0U;

    REG_RD(VTSS_ANA_AC_ATS_ATS_CFG(FA_ATS_HW_ID(ats_id)), &value);
    conf->enable = VTSS_X_ANA_AC_ATS_ATS_CFG_ENABLE(value);
    conf->gap_val = VTSS_X_ANA_AC_ATS_ATS_CFG_GAP_VAL(value);

    REG_RD(VTSS_ANA_AC_ATS_ATS_LRDC_CFG(FA_ATS_HW_ID(ats_id)), &value);
    uint32_t lrdc = VTSS_X_ANA_AC_ATS_ATS_LRDC_CFG_LRDC(value);
    conf->cir = lrdc ? (256ULL * 8 * 1000000000ULL / lrdc) : 0U;

    REG_RD(VTSS_ANA_AC_ATS_ATS_E2FD_CFG(FA_ATS_HW_ID(ats_id)), &value);
    uint32_t e2fd = VTSS_X_ANA_AC_ATS_ATS_E2FD_CFG_E2FD(value);
    conf->cbs = e2fd ? (e2fd * conf->cir / 1000000000ULL) : 0U;

    REG_RD(VTSS_ANA_AC_ATS_ATS_MAX_RES_CFG(FA_ATS_HW_ID(ats_id)), &value);
    conf->max_residence_time = VTSS_X_ANA_AC_ATS_ATS_MAX_RES_CFG_MAX_RES(value);

    VTSS_D("enable = %u, cir = %u, cbs = %u, LRDC = %u, E2FD = %u", conf->enable, conf->cir,
           conf->cbs, lrdc, e2fd);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_ats_stream_get(vtss_state_t *vtss_state, const vtss_ats_id_t ats_id)
{
    return fa_ats_stream_get(vtss_state, ats_id);
}

vtss_rc vtss_cil_ats_port_counters_get(vtss_state_t                   *vtss_state,
                                       const vtss_port_no_t            port_no,
                                       vtss_ats_port_counters_t *const counters)
{
    u64 value = 0U;

    VTSS_RC(vtss_fa_ats_port_drops(vtss_state, port_no, VTSS_COUNTER_CMD_UPDATE, &value));
    counters->discarded_frames = value;
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_ats_port_counters_clear(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u64 value = 0U;

    return vtss_fa_ats_port_drops(vtss_state, port_no, VTSS_COUNTER_CMD_CLEAR, &value);
}

vtss_rc vtss_fa_ats_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    switch (cmd) {
    case VTSS_INIT_CMD_CREATE:   break;
    case VTSS_INIT_CMD_INIT:     break;
    case VTSS_INIT_CMD_PORT_MAP: break;
    case VTSS_INIT_CMD_POLL:     break;
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_debug_ats(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    BOOL show_act = FALSE, ail_act = FALSE, cil_act = FALSE, common_act = FALSE, tsn_act = FALSE;
    BOOL hsch_act = FALSE;
    u32  i, value;

    if (info->has_action) {
        show_act = (info->action == 0U);
        ail_act = (info->action == 1U);
        cil_act = (info->action == 2U);
        common_act = (info->action == 3U);
        tsn_act = (info->action == 4U);
        hsch_act = (info->action == 5U);
    }

    if (show_act) {
        pr("ATS Debug Group action:\n");
        pr("    0:  Show possible actions\n");
        pr("    1:  Print AIL configuration\n");
        pr("    2:  Print per-ATS-ID registers\n");
        pr("    3:  Print ATS common registers\n");
        pr("    4:  Print per-ISDX ATS/QGRP mapping (use 'full' to show all entries)\n");
        pr("    5:  Print ATS QMAP and HSCH L0 SE mapping per port\n");
        pr("\n");
        return VTSS_RC_OK;
    }

    if (!info->has_action || ail_act) {
        vtss_debug_print_header(ss, "ATS AIL configuration");
        pr("%-6s  %-6s  %-20s  %-12s  %-8s  %-6s\n", "ID", "ENABLE", "PORTS", "CIR (bps)",
           "CBS (B)", "MRT");
        for (i = 0; i < VTSS_ATS_CNT; i++) {
            vtss_ats_conf_t *c = &vtss_state->ats.conf[i];
            lmu_fmt_buf_t    port_buf;
            u32              p, printed = 0U;
            const char      *delim = "";

            lmu_fmt_buf_init(&port_buf);
            for (p = 0U; p < VTSS_PORT_ARRAY_SIZE; p++) {
                if (!c->port_list[p]) {
                    continue;
                }
                LMU_SS_FMT(&port_buf.ss, "%s%u", delim, p);
                delim = ",";
                printed++;
            }
            if (printed == 0U) {
                LMU_SS_FMT(&port_buf.ss, "all");
            }
            pr("%-6u  %-6u  %-20s  %-12u  %-8u  %-6u\n", i, c->enable, &port_buf.s[0], c->cir,
               c->cbs, c->max_residence_time);
        }
        pr(DEBUG_BREAK_LINE);
    }

    if (!info->has_action || cil_act) {
        vtss_debug_print_header(ss, "ATS per-ID registers");
        for (i = 0; i < VTSS_ATS_CNT; i++) {
            u32 hw = FA_ATS_HW_ID(i);
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_ATS_CFG(hw)), i,
                                   "ATS_CFG");
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_ATS_LRDC_CFG(hw)), i,
                                   "ATS_LRDC_CFG");
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_ATS_E2FD_CFG(hw)), i,
                                   "ATS_E2FD_CFG");
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_ATS_MAX_RES_CFG(hw)), i,
                                   "ATS_MAX_RES_CFG");
            pr("\n");
        }
        pr(DEBUG_BREAK_LINE);
    }

    if (!info->has_action || common_act) {
        vtss_debug_print_header(ss, "ATS common registers");
        vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_ACCESS_ATS_COMMON_CFG),
                          "ATS_COMMON_CFG");
        vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_ACCESS_ATS_ACCESS_CFG),
                          "ATS_ACCESS_CFG");
        vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_STATE_ATS_STATE_NSEC),
                          "ATS_STATE_NSEC");
        vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_ANA_AC_ATS_STATE_ATS_STATE_SEC),
                          "ATS_STATE_SEC");
        pr(DEBUG_BREAK_LINE);
    }

    if (!info->has_action || tsn_act) {
#if defined(VTSS_OPT_FPGA)
        const u32 tsn_cnt = 32;
#else
        const u32 tsn_cnt = 256;
#endif
        uint16_t ats_qgrp = vtss_cil_l2_qgrp_find(vtss_state, FA_QGRP_OWNER_ATS, 0U);

        vtss_debug_print_header(ss, "Per-ISDX ATS / QGRP mapping");
        pr("%-6s  %-8s  %-9s  %-9s  %-6s  %-9s  %-10s\n", "ISDX", "ATS_ID", "QGRP_ENA", "QGRP_IDX",
           "COSID", "OAM_TYPE", "CLASSIFIER");
        for (i = 0; i < tsn_cnt; i++) {
            u32           ats_id, qgrp_ena, qgrp_idx, oam_type, qgrp_val, cos_val, cos_off;
            const char   *classifier;
            lmu_fmt_buf_t ats_buf, cos_buf;
            REG_RD(VTSS_ANA_L2_TSN_ATS_CFG(i), &value);
            ats_id = VTSS_X_ANA_L2_TSN_ATS_CFG_TSN_ATSID(value);
            REG_RD(VTSS_ANA_L2_QGRP_CFG(i), &qgrp_val);
            qgrp_ena = VTSS_X_ANA_L2_QGRP_CFG_QGRP_ENA(qgrp_val);
            qgrp_idx = VTSS_X_ANA_L2_QGRP_CFG_QGRP_IDX(qgrp_val);
            oam_type = VTSS_X_ANA_L2_QGRP_CFG_QGRP_OAM_TYPE(qgrp_val);
            REG_RD(VTSS_ANA_L2_ISDX_COS_CFG(i, 0U), &cos_val);
            cos_off = VTSS_X_ANA_L2_ISDX_COS_CFG_ISDX_COS_OFFSET(cos_val);
            if (qgrp_ena == 0U) {
                classifier = "-";
            } else if (ats_qgrp != 0U && qgrp_idx == ats_qgrp) {
                classifier = "ATS";
            } else {
                classifier = "HQOS/OT";
            }
            if (qgrp_ena != 0U || ats_id != 0U || info->full) {
                if (qgrp_ena != 0U && ats_qgrp != 0U && qgrp_idx == ats_qgrp && ats_id != 0U) {
                    VTSS_FMT(ats_buf, "%u", ats_id - 1U);
                    VTSS_FMT(cos_buf, "%u", cos_off);
                } else {
                    VTSS_FMT(ats_buf, "-");
                    VTSS_FMT(cos_buf, "-");
                }
                pr("%-6u  %-8s  %-9u  %-9u  %-6s  %-9u  %-10s\n", i, &ats_buf.s[0], qgrp_ena,
                   qgrp_idx, &cos_buf.s[0], oam_type, classifier);
            }
        }
        pr(DEBUG_BREAK_LINE);
    }

    if (!info->has_action || hsch_act) {
        vtss_port_no_t port_no;
        uint16_t       qgrp = vtss_cil_l2_qgrp_find(vtss_state, FA_QGRP_OWNER_ATS, 0U);

        vtss_debug_print_header(ss, "ATS QMAP and HSCH L0 SE mapping");
        pr("ATS QGRP: %u\n", qgrp);
        pr("%-5s %-5s %-5s %-5s %-6s %-7s %-8s %-8s %-8s %-10s %-8s %-8s\n", "PORT", "CPORT", "SE",
           "VPORT", "QVPORT", "QOS_SEL", "QOS_SIZE", "QSHP_MIN", "QSHP_MAX", "NEXT_LAYER",
           "NEXT_IDX", "NEXT_INP");
        for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
            u32 cp = VTSS_CHIP_PORT(port_no);
            u32 se = FA_HSCH_L0_OT_SE(cp), vport = ATS_VPORT(cp), qvport = 0U, qsel, qsize, qmin,
                qmax;
            if (cp >= RT_CHIP_PORT_CPU) {
                continue;
            }
            if (qgrp != 0U) {
                REG_WR(VTSS_XQS_MAP_CFG_CFG, VTSS_F_XQS_MAP_CFG_CFG_MAP_CFG_CFG(qgrp));
                REG_RD(VTSS_XQS_QMAP_VPORT_TBL(0, cp), &qvport);
            }
            REG_WR(VTSS_XQS_MAP_CFG_CFG, VTSS_F_XQS_MAP_CFG_CFG_MAP_CFG_CFG(vport));
            REG_RD(VTSS_XQS_QMAP_QOS_TBL(0), &value);
            qsel = VTSS_X_XQS_QMAP_QOS_TBL_QMAP_QOS_SEL(value);
            REG_RD(VTSS_XQS_QMAP_QOS_SIZE(0), &value);
            qsize = VTSS_X_XQS_QMAP_QOS_SIZE_QMAP_QOS_SIZE(value);
            REG_RD(VTSS_HSCH_QSHP_ALLOC_CFG(se), &value);
            qmin = VTSS_X_HSCH_QSHP_ALLOC_CFG_QSHP_MIN(value);
            qmax = VTSS_X_HSCH_QSHP_ALLOC_CFG_QSHP_MAX(value);
            REG_RD(VTSS_HSCH_HSCH_L0_CFG(se), &value);
            pr("%-5u %-5u %-5u %-5u %-6u %-7u %-8u %-8u %-8u %-10u %-8u %-8u\n", port_no, cp, se,
               vport, VTSS_X_XQS_QMAP_VPORT_TBL_QMAP_VPORT_VAL(qvport), qsel, qsize, qmin, qmax,
               VTSS_X_HSCH_HSCH_L0_CFG_NEXT_LAYER(value), VTSS_X_HSCH_HSCH_L0_CFG_NEXT_IDX(value),
               VTSS_X_HSCH_HSCH_L0_CFG_NEXT_INP(value));
        }
        pr(DEBUG_BREAK_LINE);
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_fa_ats_debug_print(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info)
{
    return vtss_debug_print_group(VTSS_DEBUG_GROUP_ATS, fa_debug_ats, vtss_state, ss, info);
}

#endif /* VTSS_ARCH_FA && VTSS_FEATURE_ATS */
