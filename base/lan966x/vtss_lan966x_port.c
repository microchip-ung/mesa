// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_PORT
#include "vtss_lan966x_cil.h"

#if defined(VTSS_ARCH_LAN966X)

#define MULTIPLIER_BIT VTSS_BIT(8)

static u32 wm_enc(u32 value, BOOL bytes)
{
    if (bytes) {
        value /= LAN966X_BUFFER_CELL_SZ;
    }
    if (value >= MULTIPLIER_BIT) {
        value /= 16;
        if (value >= MULTIPLIER_BIT) {
            value = (MULTIPLIER_BIT - 1);
        }
        value |= MULTIPLIER_BIT;
    }
    return value;
}

static u32 wm_enc_bytes(u32 value) { return wm_enc(value, 1); }

#if 0
static u32 wm_enc_frames(u32 value)
{
    return wm_enc(value, 0);
}
#endif

static u32 wm_dec(u32 value, BOOL bytes)
{
    if (value & MULTIPLIER_BIT) {
        value = ((value & (MULTIPLIER_BIT - 1)) * 16);
    }
    if (bytes) {
        value *= LAN966X_BUFFER_CELL_SZ;
    }
    return value;
}

static u32 wm_dec_bytes(u32 value) { return wm_dec(value, 1); }

static u32 wm_dec_frames(u32 value) { return wm_dec(value, 0); }

/* Default ingress (port, prio) reservation, in cells */
#define LAN966X_Q_RSRV_DEFAULT (1700U / LAN966X_BUFFER_CELL_SZ)

/* Cells used by a frame, including the 16 byte header */
#define LAN966X_FRM_CELLS(len)                                                                     \
    (((len) + 16U + LAN966X_BUFFER_CELL_SZ - 1U) / LAN966X_BUFFER_CELL_SZ)

/* Maximum ingress (port, prio) PFC watermark: three 1522 byte frames */
#define LAN966X_PFC_WM_MAX (3U * LAN966X_FRM_CELLS(1522U))

/* Source shared watermark index: prio 0-7, then DP=1 and all frames */
static u32 lan966x_src_shr_idx(u32 i) { return (i < VTSS_PRIOS ? (216U + i) : (246U + i)); }

/* Chip defaults of the source shared watermarks (cells): prio 0-7, DP=1, all */
static const u16 lan966x_src_shr_default[VTSS_PRIOS + 2U] = {1072, 1104, 1136, 1168, 1200,
                                                             1216, 1248, 1280, 1280, 1280};

/* PFC is sent when the ingress (port, prio) reservation is exceeded. The
 * default is crossed by one frame and part of the next, sending PFC without
 * real congestion. PFC prios use three max size frames (capped to save buffer),
 * and the extra reservation is taken from the source shared area. */
static vtss_rc lan966x_pfc_wm_update(vtss_state_t *vtss_state)
{
    vtss_port_no_t    port_no;
    vtss_port_conf_t *conf;
    u32               q, i, pfc_wm, wm, extra = 0U, shr;

    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        conf = &vtss_state->port.conf[port_no];
        pfc_wm = (3U * LAN966X_FRM_CELLS(conf->max_frame_length));
        if (pfc_wm > LAN966X_PFC_WM_MAX) {
            pfc_wm = LAN966X_PFC_WM_MAX;
        }
        if (pfc_wm < LAN966X_Q_RSRV_DEFAULT) {
            pfc_wm = LAN966X_Q_RSRV_DEFAULT;
        }
        for (q = 0U; q < VTSS_PRIOS; q++) {
            wm = (conf->flow_control.pfc[q] ? pfc_wm : LAN966X_Q_RSRV_DEFAULT);
            extra += (wm - LAN966X_Q_RSRV_DEFAULT);
            REG_WR(QSYS_RES_CFG(VTSS_CHIP_PORT(port_no) * VTSS_PRIOS + q), wm_enc(wm, FALSE));
        }
    }
    for (i = 0U; i < (VTSS_PRIOS + 2U); i++) {
        shr = lan966x_src_shr_default[i];
        REG_WR(QSYS_RES_CFG(lan966x_src_shr_idx(i)),
               wm_enc(shr > extra ? (shr - extra) : 0U, FALSE));
    }
    return VTSS_RC_OK;
}

u32 vtss_lan966x_wm_high_get(vtss_state_t *vtss_state, u32 queue)
{
    u32 wm_high;
    REG_RD(QSYS_RES_CFG((queue + 216)), &wm_high); /* Shared ingress high watermark for queue -
                                                      common for all dpls */
    return wm_dec_bytes(wm_high);
}

#if defined(VTSS_FEATURE_QOS)
vtss_rc vtss_lan966x_wm_update(vtss_state_t *vtss_state)
{
    u32 q;

    /* Update BUF_PRIO_SHR_E sharing watermarks according to AN1121 Section 7
     * WRED Operation */
    for (q = 0; q < VTSS_PRIOS; q++) {
        if (vtss_state->qos.conf.red_v2[q][0].enable || vtss_state->qos.conf.red_v2[q][1].enable) {
            REG_WR(QSYS_RES_CFG((q + 216 + 512)),
                   0); /* WRED is enabled for DP0 or DP1 - set watermark to zero
                        */
        } else {
            REG_WR(QSYS_RES_CFG((q + 216 + 512)),
                   vtss_state->port.buf_prio_shr[q]); /* Restore initial value */
        }
    }

    return VTSS_RC_OK;
}
#endif

static BOOL is_internal_cu(vtss_state_t *vtss_state, vtss_port_no_t port)
{
    switch (vtss_state->init_conf.mux_mode) {
    case VTSS_PORT_MUX_MODE_1:
    case VTSS_PORT_MUX_MODE_2:
    case VTSS_PORT_MUX_MODE_3:
    case VTSS_PORT_MUX_MODE_5:
        if (port < 2) {
            // Port 0/1: Cu
            return TRUE;
        }
    default:
        // Empty on purpose
        break;
    }

    return FALSE;
}

vtss_rc vtss_lan966x_port_max_tags_set(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    vtss_port_max_tags_t  max_tags = vtss_state->port.conf[port_no].max_tags;
    vtss_vlan_port_type_t vlan_type = vtss_state->l2.vlan_port_conf[port_no].port_type;
    u32                   port = VTSS_CHIP_PORT(port_no);
    u32                   etype, double_ena, single_ena;

    /* S-ports and VLAN unaware ports both suport 0x88a8 (in addition to 0x8100)
     */
    etype = (vlan_type == VTSS_VLAN_PORT_TYPE_S_CUSTOM ? vtss_state->l2.vlan_conf.s_etype
             : vlan_type == VTSS_VLAN_PORT_TYPE_C      ? VTSS_ETYPE_TAG_C
                                                       : VTSS_ETYPE_TAG_S);
    single_ena = (max_tags == VTSS_PORT_MAX_TAGS_NONE ? 0 : 1);
    double_ena = (max_tags == VTSS_PORT_MAX_TAGS_TWO ? 1 : 0);
    REG_WR(DEV_MAC_TAGS_CFG(port),
           DEV_MAC_TAGS_CFG_TAG_ID(etype) | DEV_MAC_TAGS_CFG_PB_ENA(double_ena) |
               DEV_MAC_TAGS_CFG_VLAN_AWR_ENA(single_ena) | DEV_MAC_TAGS_CFG_VLAN_LEN_AWR_ENA(1));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_clause_37_ctrl_get(vtss_state_t                        *vtss_state,
                                         const vtss_port_no_t                 port_no,
                                         vtss_port_clause_37_control_t *const control)
{
    u32 value, port = VTSS_CHIP_PORT(port_no);

    REG_RD(DEV_PCS1G_ANEG_CFG(port), &value);
    control->enable = VTSS_BOOL(value & DEV_PCS1G_ANEG_CFG_ENA_M);
    value = DEV_PCS1G_ANEG_CFG_ADV_ABILITY_X(control->enable ? value : 0);
    VTSS_RC(vtss_cmn_port_clause_37_adv_get(value, &control->advertisement));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_clause_37_ctrl_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_clause_37_control_t *control = &vtss_state->port.clause_37[port_no];
    u32                            value, port = VTSS_CHIP_PORT(port_no);

    /* Aneg capabilities for this port */
    VTSS_RC(vtss_cmn_port_clause_37_adv_set(&value, &control->advertisement, control->enable));

    /* Set aneg capabilities */
    REG_WR(DEV_PCS1G_ANEG_CFG(port), DEV_PCS1G_ANEG_CFG_ADV_ABILITY(value) |
                                         DEV_PCS1G_ANEG_CFG_RESTART_ONE_SHOT_M |
                                         (control->enable ? DEV_PCS1G_ANEG_CFG_ENA_M : 0));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_clause_37_status_get(vtss_state_t                       *vtss_state,
                                           const vtss_port_no_t                port_no,
                                           vtss_port_clause_37_status_t *const status)
{
    u32                     value, aneg_ena, port = VTSS_CHIP_PORT(port_no);
    vtss_port_sgmii_aneg_t *sgmii_adv = &status->autoneg.partner.sgmii;
    BOOL                    in_sync = FALSE;
    vtss_port_interface_t   if_type = vtss_state->port.conf[port_no].if_type;

    if (vtss_state->port.conf[port_no].power_down) {
        status->link = 0;
        return VTSS_RC_OK;
    }

    /* Get the link state 'down' sticky bit  */
    REG_RD(DEV_PCS1G_STICKY(port), &value);
    status->link = (value & DEV_PCS1G_STICKY_LINK_DOWN_STICKY_M ? 0 : 1);
    if (status->link == 0) {
        /* The link has been down. Clear the sticky bit and return the 'down'
         * value  */
        REG_WR(DEV_PCS1G_STICKY(port),
               DEV_PCS1G_STICKY_LINK_DOWN_STICKY_M | DEV_PCS1G_STICKY_OUT_OF_SYNC_STICKY_M);
    } else {
        /* Get current sync status */
        REG_RD(DEV_PCS1G_LINK_STATUS(port), &value);
        in_sync = (value & DEV_PCS1G_LINK_STATUS_SYNC_STATUS_M);
        status->link = ((value & DEV_PCS1G_LINK_STATUS_LINK_STATUS_M) && in_sync);
    }

    /* Get PCS ANEG status register */
    REG_RD(DEV_PCS1G_ANEG_STATUS(port), &value);
    status->autoneg.complete = (value & DEV_PCS1G_ANEG_STATUS_ANEG_COMPLETE_M ? 1 : 0);

    if (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_SERDES) {
        /* Aneg restart workaround for 1000Base-X  (TN1395)                              */
        /* Case-1: ANEG state machine completes with no capabilities (ignore ACK bit 14) */
        /* Case-2: ANEG state machine does not complete despite being in Sync            */
        REG_RD(DEV_PCS1G_ANEG_CFG(port), &aneg_ena);
        if (aneg_ena & DEV_PCS1G_ANEG_CFG_ENA_M) {
            if ((status->autoneg.complete && (((value >> 16) & 0xbfff) == 0)) ||
                (!status->autoneg.complete && in_sync)) {
                REG_WRM_CLR(DEV_PCS1G_CFG(port), DEV_PCS1G_CFG_PCS_ENA_M);
                REG_WRM_SET(DEV_PCS1G_CFG(port), DEV_PCS1G_CFG_PCS_ENA_M);
                (void)vtss_cil_port_clause_37_ctrl_set(vtss_state, port_no); /* Restart Aneg */
                VTSS_MSLEEP(50);
                REG_RD(DEV_PCS1G_ANEG_STATUS(port), &value);
                status->autoneg.complete = (value & DEV_PCS1G_ANEG_STATUS_ANEG_COMPLETE_M ? 1 : 0);
            }
        }
    } else if (if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
        /* SGMII aneg can hang in sync without completing, restart it */
        REG_RD(DEV_PCS1G_ANEG_CFG(port), &aneg_ena);
        if ((aneg_ena & DEV_PCS1G_ANEG_CFG_ENA_M) && !status->autoneg.complete && in_sync) {
            REG_WRM_SET(DEV_PCS1G_ANEG_CFG(port), DEV_PCS1G_ANEG_CFG_RESTART_ONE_SHOT_M);
            VTSS_MSLEEP(50);
            REG_RD(DEV_PCS1G_ANEG_STATUS(port), &value);
            status->autoneg.complete = (value & DEV_PCS1G_ANEG_STATUS_ANEG_COMPLETE_M ? 1 : 0);
        }
    } else {
        /* No Action Required */
    }

    /* Return partner advertisement ability */
    value = DEV_PCS1G_ANEG_STATUS_LP_ADV_X(value);
    VTSS_N("port:%d, if_type:0x%X", port_no, if_type);
    if (if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
        VTSS_RC(vtss_cmn_port_sgmii_cisco_aneg_get(value, sgmii_adv));
        /* status->link = PCS link. sgmii_adv->link = Phy link */
        status->link = (sgmii_adv->link && status->link);
    } else {
        VTSS_RC(vtss_cmn_port_clause_37_adv_get(value, &status->autoneg.partner.cl37));
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SYNCE)
#define RCVRD_CLK_GPIO_NO 30 // on Maserati the 2 recovered clock outputs are GPIO 30-31
vtss_rc vtss_cil_synce_clock_out_set(vtss_state_t *vtss_state, const u32 clk_port)
{
    u32                     div_mask;
    vtss_synce_clock_out_t *conf;

    if (clk_port > 1) {
        VTSS_E("Invalid clock port no: %d\n", clk_port);
        return VTSS_RC_ERROR;
    }

    conf = &vtss_state->synce.out_conf[clk_port];

    VTSS_D("clk_port %X  enable %u\n", clk_port, conf->enable);

    switch (conf->divider) {
    case VTSS_SYNCE_DIVIDER_1:  div_mask = 6; break;
    case VTSS_SYNCE_DIVIDER_2:  div_mask = 0; break;
    case VTSS_SYNCE_DIVIDER_4:  div_mask = 1; break;
    case VTSS_SYNCE_DIVIDER_5:  div_mask = 4; break;
    case VTSS_SYNCE_DIVIDER_8:  div_mask = 2; break;
    case VTSS_SYNCE_DIVIDER_16: div_mask = 3; break;
    case VTSS_SYNCE_DIVIDER_25: div_mask = 5; break;
    default:                    div_mask = 0; break;
    }
    REG_WRM(HSIO_SYNC_ETH_CFG(clk_port),
            HSIO_SYNC_ETH_CFG_SEL_RECO_CLK_DIV(div_mask) |
                HSIO_SYNC_ETH_CFG_RECO_CLK_ENA(conf->enable),
            HSIO_SYNC_ETH_CFG_SEL_RECO_CLK_DIV_M | HSIO_SYNC_ETH_CFG_RECO_CLK_ENA_M);

    /* To get the best quality of the recovered clocks it is recommended to
     * change the drive strength to 3 */
    REG_WRM(CHIP_TOP_GPIO_CFG(RCVRD_CLK_GPIO_NO + clk_port),
            CHIP_TOP_GPIO_CFG_DS(conf->enable ? 3 : 1), /* 1 is default */
            CHIP_TOP_GPIO_CFG_DS_M);

    if (VTSS_RC_OK != vtss_lan966x_gpio_mode(vtss_state, 0, RCVRD_CLK_GPIO_NO + clk_port,
                                             conf->enable ? VTSS_GPIO_ALT_4 : VTSS_GPIO_IN)) {
        VTSS_E("Failed to set GPIO mode for recovered clock[%d]\n", clk_port);
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_synce_station_clk_out_set(vtss_state_t               *vtss_state,
                                           const vtss_synce_clk_port_t clk_port_par)
{
    return VTSS_RC_OK;
}
#endif

typedef enum { PORT_TYPE_NONE, PORT_TYPE_CUPHY, PORT_TYPE_SD, PORT_TYPE_RGMII } port_type_t;

static vtss_rc lan966x_port_type_calc(vtss_state_t       *vtss_state,
                                      vtss_port_no_t      port_no,
                                      port_type_t        *port_type,
                                      u32                *idx,
                                      vtss_serdes_mode_t *mode_req)
{
    u32  port = VTSS_CHIP_PORT(port_no);
    BOOL lan9668 = (vtss_state->create.target == VTSS_TARGET_LAN9668);

    *port_type = PORT_TYPE_NONE;
    *idx = VTSS_SD6G_40_CNT;
    *mode_req = VTSS_SERDES_MODE_DISABLE;

    VTSS_I("port %u mux_mode %u", port, vtss_state->init_conf.mux_mode);

    switch (vtss_state->init_conf.mux_mode) {
    case VTSS_PORT_MUX_MODE_0:
        // 2xQSGMII
        *port_type = PORT_TYPE_SD;
        if (port < 4) {
            *mode_req = VTSS_SERDES_MODE_QSGMII;
            *idx = 1;
        } else if (lan9668) {
            *mode_req = VTSS_SERDES_MODE_QSGMII;
            *idx = 2;
        }
        break;
    case VTSS_PORT_MUX_MODE_1:
        // 2xCu + 2x2,5G + 1xQSGMII
        *port_type = PORT_TYPE_SD;
        if (port < 2) {
            // Port 0/1: Cu
            *port_type = PORT_TYPE_CUPHY;
            *idx = port;
        } else if (port < 4) {
            // Port 2/3: 2.5G
            *idx = (port - 2);
        } else if (lan9668) {
            // Port 4-7: QSGMII
            *mode_req = VTSS_SERDES_MODE_QSGMII;
            *idx = 2;
        }
        break;
    case VTSS_PORT_MUX_MODE_2:
        // 2xCu/1G + 1x2,5G + 2xRGMII
        *idx = 2;
        if (port < 2) {
            // Port 0/1: Cu/1G
            *port_type = PORT_TYPE_CUPHY;
            *idx = port;
        } else if (port < 4) {
            // Port 2/3: RGMII
            *port_type = PORT_TYPE_RGMII;
            *idx = (port - 2);
        }
        break;
    case VTSS_PORT_MUX_MODE_3:
        // 2xCu/1G + 2xRGMII + 1xQSGMII (LAN9668)
        *idx = 2;
        if (port < 2) {
            // Port 0/1: Cu/1G
            *port_type = PORT_TYPE_CUPHY;
            *idx = port;
        } else if (port < 4) {
            // Port 2/3: RGMII
            *port_type = PORT_TYPE_RGMII;
            *idx = (port - 2);
        } else if (lan9668) {
            // Port 4-7: QSGMII
            *port_type = PORT_TYPE_SD;
            *mode_req = VTSS_SERDES_MODE_QSGMII;
        }
        break;
    case VTSS_PORT_MUX_MODE_4:
        // 2xSGMII 1G + 2xRGMII (LAN9662)
        *port_type = PORT_TYPE_SD;
        if (port < 2) {
            // Port 0/1: SGMII
            *mode_req = VTSS_SERDES_MODE_SGMII;
            *idx = port;
        } else if (port < 4) {
            // Port 2-3: RGMII
            *port_type = PORT_TYPE_RGMII;
            *idx = (port - 2);
        }
        break;
    case VTSS_PORT_MUX_MODE_5:
        // 2xCu + 3x1G
        *port_type = PORT_TYPE_SD;
        if (port < 2) {
            // Port 0/1: Cu
            *port_type = PORT_TYPE_CUPHY;
            *idx = port;
        } else if (port < 5) {
            // Port 2-4: 2.5G
            *idx = (port - 2);
        }
        break;
    default: VTSS_E("unknown mux mode"); return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SYNCE)
vtss_rc vtss_cil_synce_clock_in_set(vtss_state_t *vtss_state, const u32 clk_port)
{
    vtss_synce_clock_in_t *conf;
    u32                    idx = VTSS_SD6G_40_CNT;
    vtss_serdes_mode_t     mode_req = VTSS_SERDES_MODE_DISABLE;
    port_type_t            port_type;
    u32                    clk_src = 0;
    BOOL                   ena;
    u32                    link_stat, clk_div, sd_ena;

    VTSS_D("Enter");

    if (clk_port > 1) {
        VTSS_E("Invalid clock port no: %d\n", clk_port);
        return VTSS_RC_ERROR;
    }
    conf = &vtss_state->synce.in_conf[clk_port];
    if (conf->port_no >= VTSS_PORT_ARRAY_SIZE) {
        VTSS_E("Invalid port no: %d\n", conf->port_no);
        return VTSS_RC_ERROR;
    }
    ena = conf->enable;

    if (lan966x_port_type_calc(vtss_state, conf->port_no, &port_type, &idx, &mode_req) !=
        VTSS_RC_OK) {
        return VTSS_RC_ERROR;
    }

    switch (port_type) {
    case PORT_TYPE_NONE:  VTSS_E("unknown port type"); return VTSS_RC_ERROR;
    case PORT_TYPE_SD:    clk_src = idx; break;
    case PORT_TYPE_RGMII: clk_src = 3 + idx; break;
    case PORT_TYPE_CUPHY: clk_src = 5 + idx; break;
    }

    VTSS_D("clk_port %X, port_no %u, enable %u, squelch %u, clk_src %u\n", clk_port, conf->port_no,
           ena, conf->squelsh, clk_src);

    /* Configure the SerDes to select for recovered clock */
    REG_WRM(HSIO_SYNC_ETH_CFG(clk_port),
            HSIO_SYNC_ETH_CFG_SEL_RECO_CLK_SRC(clk_src) | HSIO_SYNC_ETH_CFG_RECO_CLK_ENA(ena),
            HSIO_SYNC_ETH_CFG_SEL_RECO_CLK_SRC_M | HSIO_SYNC_ETH_CFG_RECO_CLK_ENA_M);

    if (ena && (port_type == PORT_TYPE_SD)) { /* Enable Port type SERDES */
        /* Enable input clock configuration - now configuring the new (or maybe
         * the same) input port */
        /* In the following the SERDES recovered clock divider is calculated. */
        /* Values are chosen that gives frequency closest to 100 MHz or the
         * frequency closest to a whole number - less decimals */
        clk_div = 0; /* Divide by 1 is default */
        link_stat = 1;
        sd_ena = 1;

        REG_WRM(HSIO_SYNC_ETH_SD_CFG(idx),
                HSIO_SYNC_ETH_SD_CFG_SD_RECO_CLK_DIV(clk_div) |
                    HSIO_SYNC_ETH_SD_CFG_SD_LINK_STAT_ENA(link_stat) |
                    HSIO_SYNC_ETH_SD_CFG_SD_AUTO_SQUELCH_ENA(conf->squelsh),
                HSIO_SYNC_ETH_SD_CFG_SD_RECO_CLK_DIV_M |
                    HSIO_SYNC_ETH_SD_CFG_SD_AUTO_SQUELCH_ENA_M |
                    HSIO_SYNC_ETH_SD_CFG_SD_LINK_STAT_ENA_M);

        REG_WR(HSIO_SIGDET_CFG(idx), HSIO_SIGDET_CFG_SD_SEL(1) | HSIO_SIGDET_CFG_SD_POL(0) |
                                         HSIO_SIGDET_CFG_SD_ENA(sd_ena));
    }

    if (ena && (port_type == PORT_TYPE_CUPHY)) { /* Enable Port type Internal PHY */
        REG_WRM(CHIP_TOP_CUPHY_PORT_CFG(idx),
                CHIP_TOP_CUPHY_PORT_CFG_AUTO_SQUELCH_ENA(conf->squelsh),
                CHIP_TOP_CUPHY_PORT_CFG_AUTO_SQUELCH_ENA_M);
    }

    return VTSS_RC_OK;
}
#endif

static vtss_rc lan966x_miim_read_write(vtss_state_t *vtss_state,
                                       BOOL          read,
                                       u32           miim_controller,
                                       u8            miim_addr,
                                       u8            addr,
                                       u16          *value,
                                       BOOL          report_errors)
{
    u32 data;

    /* Enqueue MIIM operation to be executed */
    REG_WR(GCB_MII_CMD(miim_controller),
           GCB_MII_CMD_CMD_VLD_M | GCB_MII_CMD_CMD_PHYAD(miim_addr) | GCB_MII_CMD_CMD_REGAD(addr) |
               GCB_MII_CMD_CMD_WRDATA(*value) | GCB_MII_CMD_CMD_OPR_FIELD(read ? 2 : 1));

    /* Wait for MIIM operation to finish */
    do {
        REG_RD(GCB_MII_STATUS(miim_controller), &data);
    } while (data & GCB_MII_STATUS_STAT_BUSY_M);

    if (read) {
        REG_RD(GCB_MII_DATA(miim_controller), &data);
        if (data & GCB_MII_DATA_DATA_SUCCESS(3))
            return VTSS_RC_ERROR;
        *value = GCB_MII_DATA_DATA_RDDATA_X(data);
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_miim_read(vtss_state_t          *vtss_state,
                           vtss_miim_controller_t miim_controller,
                           u8                     miim_addr,
                           u8                     addr,
                           u16                   *value,
                           BOOL                   report_errors)
{
    return lan966x_miim_read_write(vtss_state, TRUE, miim_controller, miim_addr, addr, value,
                                   report_errors);
}

vtss_rc vtss_cil_miim_write(vtss_state_t          *vtss_state,
                            vtss_miim_controller_t miim_controller,
                            u8                     miim_addr,
                            u8                     addr,
                            u16                    value,
                            BOOL                   report_errors)
{
    return lan966x_miim_read_write(vtss_state, FALSE, miim_controller, miim_addr, addr, &value,
                                   report_errors);
}

/* Clause 45 operations */
#define PHY_CMD_WRITE    1 /* Write */
#define PHY_CMD_READ_INC 2 /* Read and increment */
#define PHY_CMD_READ     3 /* 10G: Read */

static vtss_rc lan966x_mmd_cmd(vtss_state_t *vtss_state,
                               u32           cmd,
                               u32           miim_controller,
                               u8            miim_addr,
                               u8            mmd,
                               u16           addr,
                               u16          *value,
                               BOOL          report_errors)
{
    vtss_rc rc = VTSS_RC_OK;
    u32     data;

    /* Switch to clause 45 */
    REG_WRM(GCB_MII_CFG(miim_controller), GCB_MII_CFG_ST_CFG_FIELD(0), GCB_MII_CFG_ST_CFG_FIELD_M);

    /* Enqueue address set operation */
    REG_WR(GCB_MII_CMD(miim_controller),
           GCB_MII_CMD_CMD_VLD_M | GCB_MII_CMD_CMD_PHYAD(miim_addr) | GCB_MII_CMD_CMD_REGAD(mmd) |
               GCB_MII_CMD_CMD_WRDATA(addr) | GCB_MII_CMD_CMD_OPR_FIELD(0));

    /* Wait for MIIM operation to finish */
    do {
        REG_RD(GCB_MII_STATUS(miim_controller), &data);
    } while (data & GCB_MII_STATUS_STAT_BUSY_M);

    /* Enqueue read or write operation */
    REG_WR(GCB_MII_CMD(miim_controller),
           GCB_MII_CMD_CMD_VLD_M | GCB_MII_CMD_CMD_PHYAD(miim_addr) | GCB_MII_CMD_CMD_REGAD(mmd) |
               GCB_MII_CMD_CMD_WRDATA(*value) | GCB_MII_CMD_CMD_OPR_FIELD(cmd));

    /* Wait for MIIM operation to finish */
    do {
        REG_RD(GCB_MII_STATUS(miim_controller), &data);
    } while (data & GCB_MII_STATUS_STAT_BUSY_M);

    if (cmd == PHY_CMD_READ || cmd == PHY_CMD_READ_INC) {
        REG_RD(GCB_MII_DATA(miim_controller), &data);
        if (data & GCB_MII_DATA_DATA_SUCCESS(3)) {
            rc = VTSS_RC_ERROR;
        } else {
            *value = GCB_MII_DATA_DATA_RDDATA_X(data);
        }
    }

    /* Switch back to clause 22 */
    REG_WRM(GCB_MII_CFG(miim_controller), GCB_MII_CFG_ST_CFG_FIELD(1), GCB_MII_CFG_ST_CFG_FIELD_M);

    return rc;
}

vtss_rc vtss_cil_mmd_read(vtss_state_t          *vtss_state,
                          vtss_miim_controller_t miim_controller,
                          u8                     miim_addr,
                          u8                     mmd,
                          u16                    addr,
                          u16                   *value,
                          BOOL                   report_errors)
{
    return lan966x_mmd_cmd(vtss_state, PHY_CMD_READ, miim_controller, miim_addr, mmd, addr, value,
                           report_errors);
}

vtss_rc vtss_cil_mmd_write(vtss_state_t          *vtss_state,
                           vtss_miim_controller_t miim_controller,
                           u8                     miim_addr,
                           u8                     mmd,
                           u16                    addr,
                           u16                    value,
                           BOOL                   report_errors)
{
    return lan966x_mmd_cmd(vtss_state, PHY_CMD_WRITE, miim_controller, miim_addr, mmd, addr, &value,
                           report_errors);
}

vtss_rc vtss_cil_mmd_read_inc(vtss_state_t          *vtss_state,
                              vtss_miim_controller_t miim_controller,
                              u8                     miim_addr,
                              u8                     mmd,
                              u16                    addr,
                              u16                   *buf,
                              u8                     count,
                              BOOL                   report_errors)
{
    while (count > 1) {
        VTSS_RC(lan966x_mmd_cmd(vtss_state, PHY_CMD_READ_INC, miim_controller, miim_addr, mmd, addr,
                                buf, report_errors));
        buf++;
        count--;
    }
    return VTSS_RC_OK;
}

vtss_rc lan966x_rgmii_setup(vtss_state_t         *vtss_state,
                            vtss_port_no_t        port_no,
                            vtss_port_interface_t mode,
                            int                   speed)
{
    bool tx_delay = FALSE;
    bool rx_delay = FALSE;
    int  inst;
    u32  port = VTSS_CHIP_PORT(port_no);

    if (port == 2 || port == 5) {
        inst = 0;
    } else if (port == 3 || port == 6) {
        inst = 1;
    } else {
        VTSS_E("illegal rgmii port %d", port);
        return VTSS_RC_ERROR;
    }

    REG_WRM(HSIO_RGMII_CFG(inst),
            HSIO_RGMII_CFG_RGMII_RX_RST(0) | HSIO_RGMII_CFG_RGMII_TX_RST(0) |
                HSIO_RGMII_CFG_TX_CLK_CFG(speed),
            HSIO_RGMII_CFG_RGMII_RX_RST_M | HSIO_RGMII_CFG_RGMII_TX_RST_M |
                HSIO_RGMII_CFG_TX_CLK_CFG_M);

    if (vtss_state->port.current_if_type[port_no] == mode) {
        return VTSS_RC_OK; // Delay already set
    }

    if (mode == VTSS_PORT_INTERFACE_RGMII_ID || mode == VTSS_PORT_INTERFACE_RGMII_TXID) {
        tx_delay = TRUE;
    }

    if (mode == VTSS_PORT_INTERFACE_RGMII_ID || mode == VTSS_PORT_INTERFACE_RGMII_RXID) {
        rx_delay = TRUE;
    }

    // Setup DLL configuration
    // HSIO_DLL_CFG 0: RGMII0_RXC (RX clock)
    // HSIO_DLL_CFG 1: RGMII0_TXC (TX clock)
    // HSIO_DLL_CFG 2: RGMII1_RXC (RX clock)
    // HSIO_DLL_CFG 3: RGMII1_TXC (TX clock)

    REG_WRM(HSIO_DLL_CFG(inst == 0 ? 0x0 : 0x2),
            HSIO_DLL_CFG_DLL_RST(!rx_delay) | HSIO_DLL_CFG_DLL_ENA(rx_delay),
            HSIO_DLL_CFG_DLL_RST_M | HSIO_DLL_CFG_DLL_ENA_M);

    REG_WRM(HSIO_DLL_CFG(inst == 0 ? 0x0 : 0x2), HSIO_DLL_CFG_DELAY_ENA(rx_delay),
            HSIO_DLL_CFG_DELAY_ENA_M);

    REG_WRM(HSIO_DLL_CFG(inst == 0 ? 0x1 : 0x3),
            HSIO_DLL_CFG_DLL_RST(!tx_delay) | HSIO_DLL_CFG_DLL_ENA(tx_delay),
            HSIO_DLL_CFG_DLL_RST_M | HSIO_DLL_CFG_DLL_ENA_M);

    REG_WRM(HSIO_DLL_CFG(inst == 0 ? 0x1 : 0x3), HSIO_DLL_CFG_DELAY_ENA(tx_delay),
            HSIO_DLL_CFG_DELAY_ENA_M);

    return VTSS_RC_OK;
}

static u32 lan966x_pfc_mask(vtss_port_conf_t *conf)
{
    u32 q, mask = 0;

    for (q = 0; q < VTSS_PRIOS; q++) {
        mask |= (conf->flow_control.pfc[q] ? VTSS_BIT(q) : 0);
    }
    return mask;
}

static vtss_rc lan966x_port_pfc(vtss_state_t *vtss_state, u32 port, vtss_port_conf_t *conf)
{
    u32 pfc_mask = lan966x_pfc_mask(conf);
    u32 spd = (conf->speed == VTSS_SPEED_10M    ? 3
               : conf->speed == VTSS_SPEED_100M ? 2
               : conf->speed == VTSS_SPEED_1G   ? 1
                                                : 0);

    /* Rx enable/disable */
    REG_WR(ANA_PFC_CFG(port), ANA_PFC_CFG_RX_PFC_ENA(pfc_mask) | ANA_PFC_CFG_FC_LINK_SPEED(spd));

    /* Forward 802.1Qbb pause frames to analyzer */
    REG_WRM(DEV_PORT_MISC(port), DEV_PORT_MISC_FWD_CTRL_ENA(pfc_mask ? 1 : 0),
            DEV_PORT_MISC_FWD_CTRL_ENA_M);

    /* PFC Tx enable is done after the core is enabled */

    return VTSS_RC_OK;
}

static vtss_rc lan966x_port_fc_setup(vtss_state_t *vtss_state, u32 port, vtss_port_conf_t *conf)
{
    u8               *mac;
    u32               pfc_mask = lan966x_pfc_mask(conf);
    BOOL              fc_gen = conf->flow_control.generate, fc_obey = conf->flow_control.obey;
    vtss_port_speed_t speed = conf->speed;
    vtss_port_no_t    port_no;
    u32               rsrv_raw, rsrv_total = 0, atop_wm;
    u32               pause_stop = 1;
    u32               rsrv_raw_fc_jumbo = 40000;
    u32               rsrv_raw_no_fc_jumbo = 12000;
    u32               rsrv_raw_fc_no_jumbo = (9 * 1518);
    u32               link_speed = (speed == VTSS_SPEED_10M    ? 3
                                    : speed == VTSS_SPEED_100M ? 2
                                    : speed == VTSS_SPEED_1G   ? 1
                                                               : 0);

    if (pfc_mask && (fc_gen || fc_obey)) {
        VTSS_E("802.3X FC and 802.1Qbb PFC cannot both be enabled, chip port %u", port);
        return VTSS_RC_ERROR;
    }

    /* Configure 802.1Qbb PFC */
    VTSS_RC(lan966x_port_pfc(vtss_state, port, conf));

    if (pfc_mask) {
        // Each port can use this as max before tail dropping starts
        rsrv_raw = rsrv_raw_fc_no_jumbo;
    } else {
        /* Standard Flowcontrol */
        if (conf->max_frame_length > VTSS_MAX_FRAME_LENGTH_STANDARD) {
            if (fc_gen) { /* FC and jumbo enabled*/
                pause_stop = 7;
                rsrv_raw = rsrv_raw_fc_jumbo;
            } else { /* FC disabled, jumbo enabled */
                rsrv_raw = rsrv_raw_no_fc_jumbo;
            }
        } else {
            if (fc_gen) { /* FC enabled, jumbo disabled */
                pause_stop = 4;
                rsrv_raw = rsrv_raw_fc_no_jumbo;
            } else {
                rsrv_raw = 0;
            }
        }
    }

    /* Set Pause WM hysteresis, start/stop are in 1518 byte units */
    REG_WR(SYS_PAUSE_CFG(port), SYS_PAUSE_CFG_PAUSE_START(wm_enc_bytes((pause_stop + 2) * 1518)) |
                                    SYS_PAUSE_CFG_PAUSE_STOP(wm_enc_bytes(pause_stop * 1518)) |
                                    SYS_PAUSE_CFG_PAUSE_ENA(fc_gen ? 1 : 0));

    /* Set SMAC of Pause frame */
    mac = &conf->flow_control.smac.addr[0];
    REG_WR(DEV_FC_MAC_HIGH_CFG(port), (mac[0] << 16) | (mac[1] << 8) | mac[2]);
    REG_WR(DEV_FC_MAC_LOW_CFG(port), (mac[3] << 16) | (mac[4] << 8) | mac[5]);

    /* Enable/disable FC incl. pause value and zero pause */
    REG_WR(SYS_MAC_FC_CFG(port),
           SYS_MAC_FC_CFG_FC_LINK_SPEED(link_speed) | SYS_MAC_FC_CFG_FC_LATENCY_CFG(7) |
               SYS_MAC_FC_CFG_ZERO_PAUSE_ENA(1) | SYS_MAC_FC_CFG_RX_FC_ENA(fc_obey ? 1 : 0) |
               SYS_MAC_FC_CFG_PAUSE_VAL_CFG(pfc_mask ? 0xff : 0xffff));
    REG_WRM(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_INGRESS_DROP_MODE(fc_gen ? 0 : 1),
            QSYS_SW_PORT_MODE_INGRESS_DROP_MODE_M);

    /* Calculate the total reserved space for all ports */
    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        conf = &vtss_state->port.conf[port_no];
        fc_gen = conf->flow_control.generate;
        if (lan966x_pfc_mask(conf)) {
            rsrv_total += rsrv_raw_no_fc_jumbo;
        } else if (conf->max_frame_length > VTSS_MAX_FRAME_LENGTH_STANDARD) {
            if (fc_gen) {
                rsrv_total += rsrv_raw_fc_jumbo;
            } else {
                rsrv_total += rsrv_raw_no_fc_jumbo;
            }
        } else if (fc_gen) {
            rsrv_total += rsrv_raw_fc_no_jumbo;
        }
    }
    atop_wm = (LAN966X_BUFFER_MEMORY - rsrv_total);

    /* When 'port ATOP' and 'common ATOP_TOT' are exceeded, tail dropping is
     * activated on port */
    REG_WR(SYS_ATOP_TOT_CFG, wm_enc_bytes(atop_wm));
    REG_WR(SYS_ATOP(port), wm_enc_bytes(rsrv_raw));

    return lan966x_pfc_wm_update(vtss_state);
}

vtss_rc vtss_cil_port_conf_get(vtss_state_t           *vtss_state,
                               const vtss_port_no_t    port_no,
                               vtss_port_conf_t *const conf)
{
    return VTSS_RC_OK;
}

/* Apply board-specific TX tap settings from MEBA (mirrors vtss_fa_sd_board_settings) */
static vtss_rc lan966x_sd_board_settings(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 idx)
{
    vtss_port_speed_t speed = vtss_state->port.conf[port_no].speed;
    u32               value;

    if (vtss_state->init_conf.serdes_tap_get == NULL) {
        return VTSS_RC_OK; /* Not available */
    }

    /* Write each parameter independently — only if provided by MEBA */
    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, VTSS_SERDES_MAIN_CURSOR,
                                             &value) == VTSS_RC_OK) {
        REG_WRM(HSIO_SD_CFG2(idx), HSIO_SD_CFG2_TX_AMPLITUDE(value), HSIO_SD_CFG2_TX_AMPLITUDE_M);
    }
    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, VTSS_SERDES_PRE_CURSOR,
                                             &value) == VTSS_RC_OK) {
        REG_WRM(HSIO_SD_CFG2(idx), HSIO_SD_CFG2_TX_PREEMPH(value), HSIO_SD_CFG2_TX_PREEMPH_M);
    }
    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, VTSS_SERDES_POST_CURSOR,
                                             &value) == VTSS_RC_OK) {
        REG_WRM(HSIO_SD_CFG2(idx), HSIO_SD_CFG2_TX_VBOOST_LVL(value), HSIO_SD_CFG2_TX_VBOOST_LVL_M);
        REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_TX_VBOOST_EN(value != 0U ? 1 : 0),
                HSIO_SD_CFG_TX_VBOOST_EN_M);
    }

    return VTSS_RC_OK;
}

static vtss_rc lan966x_serdes_conf_set(vtss_state_t            *vtss_state,
                                       vtss_port_no_t           port_no,
                                       u32                      idx,
                                       vtss_serdes_mode_t       mode,
                                       vtss_port_serdes_conf_t *conf)
{
    u32  val, lane_sel, rate, mpll_multi;
    BOOL ref125M;

    // PLL determines whether 125MHz or 25MHz is used
    REG_RD(GCB_HW_STAT, &val);
    val = GCB_HW_STAT_PLL_CONF_X(val);
    ref125M = (val == 1 || val == 2);

    if (mode == VTSS_SERDES_MODE_QSGMII) {
        lane_sel = 0;
        mpll_multi = (ref125M ? 40 : 100);
        rate = 0;
    } else if (mode == VTSS_SERDES_MODE_2G5) {
        lane_sel = 1;
        mpll_multi = (ref125M ? 50 : 125);
        rate = 1;
    } else {
        lane_sel = 1;
        mpll_multi = (ref125M ? 40 : 100);
        rate = 2;
    }

    REG_WR(HSIO_SD_CFG(idx), HSIO_SD_CFG_RX_LOS_EN(1) | HSIO_SD_CFG_PHY_RESET(1) |
                                 HSIO_SD_CFG_LANE_10BIT_SEL(lane_sel) |
                                 HSIO_SD_CFG_TX_INVERT(conf->tx_invert ? 1 : 0) |
                                 HSIO_SD_CFG_RX_INVERT(conf->rx_invert ? 1 : 0) |
                                 HSIO_SD_CFG_RX_RATE(rate) | HSIO_SD_CFG_TX_RATE(rate));

    REG_WR(HSIO_MPLL_CFG(idx), HSIO_MPLL_CFG_REF_SSP_EN(1) |
                                   HSIO_MPLL_CFG_MPLL_MULTIPLIER(mpll_multi) |
                                   HSIO_MPLL_CFG_REF_CLKDIV2(ref125M ? 1 : 0));
    VTSS_MSLEEP(1);

    if (mode == VTSS_SERDES_MODE_DISABLE) {
        // Leave SerDes disabled
        return VTSS_RC_OK;
    }

    /* Apply board-specific TX tap settings while PHY is still in reset */
    VTSS_RC(lan966x_sd_board_settings(vtss_state, port_no, idx));

    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_PHY_RESET(0), HSIO_SD_CFG_PHY_RESET_M);
    VTSS_MSLEEP(1);

    // Enable PLL
    REG_WRM(HSIO_MPLL_CFG(idx), HSIO_MPLL_CFG_MPLL_EN(1), HSIO_MPLL_CFG_MPLL_EN_M);
    VTSS_MSLEEP(1);

    // Wait for PLL to lock
    REG_RD(HSIO_SD_STAT(idx), &val);
    val = HSIO_SD_STAT_MPLL_STATE_X(val);
    if (val != 1) {
        VTSS_E("sd_stat[%u].mpll_state is %u, expected 1", idx, val);
        return VTSS_RC_ERROR;
    }
    VTSS_D("sd_stat[%u].mpll_state is %u", idx, val);

    // Enable Tx common mode
    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_TX_CM_EN(1), HSIO_SD_CFG_TX_CM_EN_M);
    VTSS_MSLEEP(1);

    // Wait for Tx common state
    REG_RD(HSIO_SD_STAT(idx), &val);
    val = HSIO_SD_STAT_TX_CM_STATE_X(val);
    if (val != 1) {
        VTSS_E("sd_stat[%u].tx_cm_state is %u, expected 1", idx, val);
        return VTSS_RC_ERROR;
    }
    VTSS_D("sd_stat[%u].tx_cm_state is %u", idx, val);

    // Enable Rx PLL
    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_RX_PLL_EN(1) | HSIO_SD_CFG_TX_EN(1),
            HSIO_SD_CFG_RX_PLL_EN_M | HSIO_SD_CFG_TX_EN_M);
    VTSS_MSLEEP(1);

    // Wait for Rx DPLL to lock
    REG_RD(HSIO_SD_STAT(idx), &val);
    val = HSIO_SD_STAT_RX_PLL_STATE_X(val);
    if (val != 1) {
        VTSS_E("sd_stat[%u].rx_pll_state is %u, expected 1", idx, val);
        return VTSS_RC_ERROR;
    }
    VTSS_D("sd_stat[%u].rx_pll_state is %u", idx, val);

    // Wait for Tx operational
    REG_RD(HSIO_SD_STAT(idx), &val);
    val = HSIO_SD_STAT_TX_STATE_X(val);
    if (val != 1) {
        VTSS_E("sd_stat[%u].tx_state is %u, expected 1", idx, val);
        return VTSS_RC_ERROR;
    }
    VTSS_D("sd_stat[%u].tx_state is %u", idx, val);

    // Enable Rx/Tx
    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_TX_DATA_EN(1) | HSIO_SD_CFG_RX_DATA_EN(1),
            HSIO_SD_CFG_TX_DATA_EN_M | HSIO_SD_CFG_RX_DATA_EN_M);
    return VTSS_RC_OK;
}

static vtss_rc lan966x_sd_pol_update(vtss_state_t  *vtss_state,
                                     vtss_port_no_t port_no,
                                     u32            idx,
                                     BOOL           tx_inv,
                                     BOOL           rx_inv)
{
    REG_WRM(HSIO_SD_CFG(idx),
            HSIO_SD_CFG_TX_INVERT(tx_inv ? 1 : 0) | HSIO_SD_CFG_RX_INVERT(rx_inv ? 1 : 0),
            HSIO_SD_CFG_TX_INVERT_M | HSIO_SD_CFG_RX_INVERT_M);

    return VTSS_RC_OK;
}

static vtss_rc lan966x_serdes_cfg(vtss_state_t      *vtss_state,
                                  vtss_port_no_t     port_no,
                                  vtss_serdes_mode_t mode)
{
    vtss_rc rc = VTSS_RC_OK;
#if VTSS_OPT_TRACE
    u32 port = VTSS_CHIP_PORT(port_no);
#endif
    u32                      idx = VTSS_SD6G_40_CNT;
    vtss_serdes_mode_t       mode_req = VTSS_SERDES_MODE_DISABLE;
    port_type_t              port_type = PORT_TYPE_NONE;
    vtss_port_serdes_conf_t *conf = &vtss_state->port.conf[port_no].serdes;

    if ((rc = lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode_req)) !=
        VTSS_RC_OK) {
        return rc;
    }

    if (port_type != PORT_TYPE_SD) {
        VTSS_I("port %u port_type %u is not a SERDES port", port, port_type);
        vtss_state->port.serdes_mode[port_no] = VTSS_SERDES_MODE_NONE;
        return VTSS_RC_OK;
    }

    if (mode_req != VTSS_SERDES_MODE_DISABLE && mode != mode_req) {
        VTSS_E("port %u must be %s", port, vtss_serdes_if_txt(mode_req));
        return VTSS_RC_ERROR;
    }
    if (idx < VTSS_SD6G_40_CNT && vtss_state->port.sd6g40_mode[idx] != mode) {
        vtss_state->port.sd6g40_mode[idx] = mode;
        rc = lan966x_serdes_conf_set(vtss_state, port_no, idx, mode, conf);
    }
    vtss_state->port.serdes_mode[port_no] = mode;
    return rc;
}

static vtss_rc fa_port_flush(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u32     port = VTSS_CHIP_PORT(port_no);
    u32     delay = 0, value;
    vtss_rc rc = VTSS_RC_OK;

    if (!(is_internal_cu(vtss_state, port) &&
          vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_SGMII)) {
        /* 1: Reset the PCS Rx clock domain (but not for dual port)  */
        REG_WRM_SET(DEV_CLOCK_CFG(port), DEV_CLOCK_CFG_PCS_RX_RST_M);
    }

    /* 2: Disable MAC frame reception */
    REG_WRM_CLR(DEV_MAC_ENA_CFG(port), DEV_MAC_ENA_CFG_RX_ENA_M);

    /* 3: Disable traffic being sent to or from switch port */
    REG_WRM_CLR(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_PORT_ENA_M);

    /* 4: Disable dequeuing from the egress queues  */
    REG_WRM_SET(QSYS_PORT_MODE(port), QSYS_PORT_MODE_DEQUEUE_DIS_M);

    /* 5: Disable Flowcontrol */
    REG_WRM_CLR(SYS_PAUSE_CFG(port), SYS_PAUSE_CFG_PAUSE_ENA_M);

    /* 5.1: Disable PFC */
    REG_WRM(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_TX_PFC_ENA(0),
            QSYS_SW_PORT_MODE_TX_PFC_ENA_M);

    /* 6: Wait a worst case time 8ms (jumbo/10Mbit) */
    VTSS_MSLEEP(8);

    /* 7: Disable HDX backpressure (Bugzilla 3203) */
    REG_WRM_CLR(SYS_FRONT_PORT_MODE(port), SYS_FRONT_PORT_MODE_HDX_MODE_M);

    /* 8: Flush the queues accociated with the port */
    REG_WRM(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_AGING_MODE(3),
            QSYS_SW_PORT_MODE_AGING_MODE_M);

    /* 9: Enable dequeuing from the egress queues */
    REG_WRM_CLR(QSYS_PORT_MODE(port), QSYS_PORT_MODE_DEQUEUE_DIS_M);

    /* 10: Wait until flushing is complete */
    do {
#if defined(VTSS_FEATURE_QOS_TAS)
        /* Frames behind a closed TAS gate are not dequeued and thus not flushed */
        VTSS_RC(vtss_lan966x_qos_tas_port_flush_gates(vtss_state, port_no, TRUE));
#endif
        REG_RD(QSYS_SW_STATUS(port), &value);
        VTSS_MSLEEP(1);
        delay++;
        if (delay == 2000) {
            VTSS_E("Flush timeout chip port %u", port);
            rc = VTSS_RC_ERROR;
            break;
        }
    } while (value & QSYS_SW_STATUS_EQ_AVAIL_M);

    /* 11: Reset the Port and MAC clock domains */
    REG_WRM_CLR(DEV_MAC_ENA_CFG(port), DEV_MAC_ENA_CFG_TX_ENA_M); /* Bugzilla#19076 */
    REG_WRM_SET(DEV_CLOCK_CFG(port), DEV_CLOCK_CFG_PORT_RST_M);
    VTSS_MSLEEP(1);
    REG_WRM_SET(DEV_CLOCK_CFG(port),
                DEV_CLOCK_CFG_MAC_TX_RST_M | DEV_CLOCK_CFG_MAC_RX_RST_M | DEV_CLOCK_CFG_PORT_RST_M);

    /* 12: Clear flushing */
    REG_WRM(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_AGING_MODE(0),
            QSYS_SW_PORT_MODE_AGING_MODE_M);

#if defined(VTSS_FEATURE_QOS_TAS)
    /* 13: Give the gates back to the TAS list */
    VTSS_RC(vtss_lan966x_qos_tas_port_flush_gates(vtss_state, port_no, FALSE));
#endif

    return rc;

    /* The port is disabled and flushed, now set up the port in the new
     * operating mode */
}

vtss_rc vtss_cil_port_conf_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_rc                rc = VTSS_RC_OK;
    vtss_port_conf_t      *conf = &vtss_state->port.conf[port_no];
    u32                    port = VTSS_CHIP_PORT(port_no), i, p;
    u32                    value, link_speed = 1, pfc_mask;
    BOOL                   disable = conf->power_down, disable_serdes = 0, giga = 1, rgmii = 0;
    BOOL                   loop = (conf->loop == VTSS_PORT_LOOP_PCS_HOST), skip_port_flush = 0;
    vtss_port_speed_t      speed = conf->speed, sgmii = 0;
    vtss_port_frame_gaps_t gaps;
    vtss_serdes_mode_t     mode = VTSS_SERDES_MODE_SGMII;
    BOOL                   sgmii_mode_ena;
    u32                    idx = VTSS_SD6G_40_CNT;
    vtss_serdes_mode_t     mode_req = VTSS_SERDES_MODE_DISABLE;
    port_type_t            port_type = PORT_TYPE_NONE;

    /* Verify speed and interface type */
    switch (speed) {
    case VTSS_SPEED_10M:  link_speed = 3; break;
    case VTSS_SPEED_100M: link_speed = 2; break;
    case VTSS_SPEED_1G:   break;
    case VTSS_SPEED_2500M:
        if (conf->if_type == VTSS_PORT_INTERFACE_SERDES ||
            conf->if_type == VTSS_PORT_INTERFACE_VAUI ||
            conf->if_type == VTSS_PORT_INTERFACE_SGMII_2G5) {
            break;
        }
        // Fall through
    default: VTSS_E("illegal speed: %u, port %u", speed, port); return VTSS_RC_ERROR;
    }

    switch (conf->if_type) {
    case VTSS_PORT_INTERFACE_NO_CONNECTION: disable = 1; break;
    case VTSS_PORT_INTERFACE_SGMII:
        sgmii = 1;
        if (is_internal_cu(vtss_state, port) && vtss_state->port.current_pd[port_no]) {
            // ports with internal phys are not flushed
            skip_port_flush = 1;
        }
        break;
    case VTSS_PORT_INTERFACE_RGMII:
    case VTSS_PORT_INTERFACE_RGMII_RXID:
    case VTSS_PORT_INTERFACE_RGMII_TXID:
    case VTSS_PORT_INTERFACE_RGMII_ID:
        if (port != 2 && port != 3 && port != 5 && port != 6) {
            VTSS_E("Port %u does not support RGMII", port);
            return VTSS_RC_ERROR;
        }
        rgmii = 1;
        break;
    case VTSS_PORT_INTERFACE_SGMII_CISCO:
        disable_serdes = 1;
        sgmii = 1;
        break;
    case VTSS_PORT_INTERFACE_SGMII_2G5:
        if (speed == VTSS_SPEED_2500M) {
            mode = VTSS_SERDES_MODE_2G5;
        } else {
            sgmii = 1;
        }
        break;
    case VTSS_PORT_INTERFACE_QSGMII: mode = VTSS_SERDES_MODE_QSGMII; break;
    case VTSS_PORT_INTERFACE_SERDES:
    case VTSS_PORT_INTERFACE_VAUI:
        disable_serdes = 1;
        if (speed == VTSS_SPEED_2500M) {
            mode = VTSS_SERDES_MODE_2G5;
        } else if (speed != VTSS_SPEED_1G) {
            VTSS_E("illegal speed 10/100, port %u", port);
            return VTSS_RC_ERROR;
        }
        break;
    default: VTSS_E("illegal interface, port %u", port); return VTSS_RC_ERROR;
    }

    if (sgmii && disable && !disable_serdes) {
        // power-down a port connected to a phy. Port flush/disable not needed.
        skip_port_flush = 1;
    }

    if (disable && disable_serdes) {
        // Disable SerDes to cause link down at the other end
        mode = VTSS_SERDES_MODE_DISABLE;
    }
    if (!skip_port_flush) {
        // Flush and disable the port
        VTSS_RC(fa_port_flush(vtss_state, port_no));
    }
    // Setup SerDes
    VTSS_RC(lan966x_serdes_cfg(vtss_state, port_no, mode));

    /* Configure framelength check (from ethertype / length field) */
    REG_WRM_CTL(DEV_MAC_ADV_CHK_CFG(port), conf->frame_length_chk,
                DEV_MAC_ADV_CHK_CFG_LEN_DROP_ENA_M);

    /* GIG/FDX mode */
    if (conf->fdx) {
        value = DEV_MAC_MODE_CFG_FDX_ENA_M;
    } else {
        REG_WRM_SET(SYS_FRONT_PORT_MODE(port), SYS_FRONT_PORT_MODE_HDX_MODE_M);
        value = (conf->flow_control.obey ? DEV_MAC_MODE_CFG_FC_WORD_SYNC_ENA_M : 0);
    }

    VTSS_RC(lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode_req));
    if (port_type != PORT_TYPE_SD && link_speed != 1) {
        /* RGMII or Internal phy in 10/100 mode = GIG mode disabled */
        giga = 0;
    }
    if (giga) {
        value |= DEV_MAC_MODE_CFG_GIGA_MODE_ENA_M;
    }
    REG_WR(DEV_MAC_MODE_CFG(port), value);
    // Internal PHYs
    if (port < 2) {
        REG_WRM_CTL(CHIP_TOP_CUPHY_PORT_CFG(port), giga, CHIP_TOP_CUPHY_PORT_CFG_GTX_CLK_ENA_M);
    }
    if (is_internal_cu(vtss_state, port)) {
        // Dual media selection
        REG_WRM_CTL(HSIO_HW_CFG, conf->if_type == VTSS_PORT_INTERFACE_SGMII,
                    HSIO_HW_CFG_GMII_ENA(VTSS_BIT(port)));
    }

    /* Default gaps */
    gaps.fdx_gap = (conf->fdx ? 6 : 5);
    gaps.hdx_gap_1 = (speed == VTSS_SPEED_10M ? 2 : 1);
    gaps.hdx_gap_2 = 2;

    /* Non default gaps */
    if (conf->frame_gaps.fdx_gap != VTSS_FRAME_GAP_DEFAULT)
        gaps.fdx_gap = conf->frame_gaps.fdx_gap;
    if (conf->frame_gaps.hdx_gap_1 != VTSS_FRAME_GAP_DEFAULT)
        gaps.hdx_gap_1 = conf->frame_gaps.hdx_gap_1;
    if (conf->frame_gaps.hdx_gap_2 != VTSS_FRAME_GAP_DEFAULT)
        gaps.hdx_gap_2 = conf->frame_gaps.hdx_gap_2;

    /* Set MAC IFG Gaps */
    REG_WR(DEV_MAC_IFG_CFG(port), DEV_MAC_IFG_CFG_TX_IFG(gaps.fdx_gap) |
                                      DEV_MAC_IFG_CFG_RX_IFG1(gaps.hdx_gap_1) |
                                      DEV_MAC_IFG_CFG_RX_IFG2(gaps.hdx_gap_2));

    /* Load seed and set MAC HDX late collision */
    value = (DEV_MAC_HDX_CFG_RETRY_EXC_COL_ENA(conf->exc_col_cont ? 1 : 0) |
             DEV_MAC_HDX_CFG_LATE_COL_POS(67));
    REG_WR(DEV_MAC_HDX_CFG(port), DEV_MAC_HDX_CFG_SEED_LOAD_M | value);
    VTSS_NSLEEP(1000);
    REG_WR(DEV_MAC_HDX_CFG(port), value);

    // Choose SGMII or SerDes PCS mode
    sgmii_mode_ena = is_internal_cu(vtss_state, port) ? 0 : sgmii;
    REG_WR(DEV_PCS1G_MODE_CFG(port), DEV_PCS1G_MODE_CFG_SGMII_MODE_ENA(sgmii_mode_ena));

    // PCS setup
    if (sgmii) {
        // Set whole register
        if (!is_internal_cu(vtss_state, port)) {
            REG_WR(DEV_PCS1G_ANEG_CFG(port), DEV_PCS1G_ANEG_CFG_SW_RESOLVE_ENA(1));
        }
    } else {
        // Clear specific bit only
        REG_WRM_CLR(DEV_PCS1G_ANEG_CFG(port), DEV_PCS1G_ANEG_CFG_SW_RESOLVE_ENA_M);
    }

    REG_WR(DEV_PCS1G_SD_CFG(port), DEV_PCS1G_SD_CFG_SD_SEL(conf->sd_internal ? 0 : 1) |
                                       DEV_PCS1G_SD_CFG_SD_POL(conf->sd_active_high) |
                                       DEV_PCS1G_SD_CFG_SD_ENA(conf->sd_enable));

    // Enable/disable PCS
    REG_WR(DEV_PCS1G_CFG(port), DEV_PCS1G_CFG_PCS_ENA(disable ? 0 : 1));

    if (conf->if_type == VTSS_PORT_INTERFACE_SGMII ||
        conf->if_type == VTSS_PORT_INTERFACE_SGMII_2G5) {
        if (!is_internal_cu(vtss_state, port)) {
            REG_WR(DEV_PCS1G_ANEG_CFG(port), 0);
        }
    } else if (conf->if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
        // Complete SGMII aneg
        REG_WR(DEV_PCS1G_ANEG_CFG(port),
               DEV_PCS1G_ANEG_CFG_ADV_ABILITY(0x0001) | DEV_PCS1G_ANEG_CFG_SW_RESOLVE_ENA(1) |
                   DEV_PCS1G_ANEG_CFG_RESTART_ONE_SHOT(1) | DEV_PCS1G_ANEG_CFG_ENA(1));
        REG_WR(DEV_PCS1G_STICKY(port), 0xffffffff);
    }

    // Update vtss_state database accordingly
    vtss_cil_port_clause_37_ctrl_get(vtss_state, port_no, &vtss_state->port.clause_37[port_no]);

    // Loopback mode
    REG_WR(DEV_PCS1G_LB_CFG(port), DEV_PCS1G_LB_CFG_TBI_HOST_LB_ENA(loop));

    /* Set Max Length and maximum tags allowed */
    REG_WR(DEV_MAC_MAXLEN_CFG(port), conf->max_frame_length);
    VTSS_RC(vtss_lan966x_port_max_tags_set(vtss_state, port_no));

#if defined(VTSS_FEATURE_QOS)
    // Setup QoS - in reset
    VTSS_RC(vtss_lan966x_qos_port_change(vtss_state, port_no, TRUE));
#endif

    if (conf->if_type == VTSS_PORT_INTERFACE_NO_CONNECTION) {
        /* Core: Enable port for frame transfer */
        REG_WRM_SET(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_PORT_ENA_M);
    } else if (!disable) {
        /* Enable MAC module */
        REG_WR(DEV_MAC_ENA_CFG(port), DEV_MAC_ENA_CFG_RX_ENA_M | DEV_MAC_ENA_CFG_TX_ENA_M);

        if (rgmii) {
            VTSS_RC(lan966x_rgmii_setup(vtss_state, port_no, conf->if_type, link_speed));

            REG_WRM(DEV_CLOCK_CFG(port),
                    DEV_CLOCK_CFG_LINK_SPEED(link_speed) | DEV_CLOCK_CFG_PORT_RST(0) |
                        DEV_CLOCK_CFG_MAC_RX_RST(0) | DEV_CLOCK_CFG_MAC_TX_RST(0),
                    DEV_CLOCK_CFG_LINK_SPEED_M | DEV_CLOCK_CFG_PORT_RST_M |
                        DEV_CLOCK_CFG_MAC_RX_RST_M | DEV_CLOCK_CFG_MAC_TX_RST_M);
        } else {
            /* Take MAC, Port, Phy (intern) and PCS (SGMII/Serdes) clock out of
             * reset */
            REG_WR(DEV_CLOCK_CFG(port), DEV_CLOCK_CFG_LINK_SPEED(link_speed));
        }

        /* Configure flow control */
        VTSS_RC(lan966x_port_fc_setup(vtss_state, port, conf));

        /* Core: Enable port for frame transfer */
        REG_WRM_SET(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_PORT_ENA_M);

        /* Enable flowcontrol - must be done after flushing */
        if (conf->flow_control.generate) {
            REG_WRM_SET(SYS_MAC_FC_CFG(port), SYS_MAC_FC_CFG_TX_FC_ENA_M);
        }

        if ((pfc_mask = lan966x_pfc_mask(conf)) != 0) {
            /*  Enable PFC Tx enable */
            REG_WRM(QSYS_SW_PORT_MODE(port), QSYS_SW_PORT_MODE_TX_PFC_ENA(pfc_mask),
                    QSYS_SW_PORT_MODE_TX_PFC_ENA_M);
        }
    }

    // For QSGMII, make sure PCS Tx is out of reset with valid speed for all 4
    // ports
    if (mode == VTSS_SERDES_MODE_QSGMII) {
        for (i = 0; i < 4; i++) {
            p = ((port & 4) + i);
            REG_RD(DEV_CLOCK_CFG(p), &value);
            if (DEV_CLOCK_CFG_PCS_TX_RST_X(value)) {
                value &= ~DEV_CLOCK_CFG_PCS_TX_RST_M;
                if (DEV_CLOCK_CFG_LINK_SPEED_X(value) == 0) {
                    value |= DEV_CLOCK_CFG_LINK_SPEED(1);
                }
                REG_WR(DEV_CLOCK_CFG(p), value);
            }
        }
    }

    vtss_state->port.current_speed[port_no] = vtss_state->port.conf[port_no].speed;
    vtss_state->port.current_if_type[port_no] = vtss_state->port.conf[port_no].if_type;
    vtss_state->port.current_mt[port_no] = vtss_state->port.conf[port_no].serdes.media_type;
    vtss_state->port.current_pd[port_no] = vtss_state->port.conf[port_no].power_down;
#if defined(VTSS_FEATURE_QOS)
    // Setup QoS - out of reset
    VTSS_RC(vtss_lan966x_qos_port_change(vtss_state, port_no, FALSE));
#endif
#if defined(VTSS_FEATURE_QOS_TAS)
    /* Time Aware Scheduling setup depends on link speed */
    VTSS_RC(vtss_lan966x_qos_tas_port_conf_update(vtss_state, port_no));
#endif

    return rc;
}

vtss_rc vtss_cil_port_ifh_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_ifh_t *ifh = &vtss_state->port.ifh_conf[port_no];
    u32              port = VTSS_CHIP_PORT(port_no), inj = 0, xtr = 0;

    if (ifh->ena_inj_header) {
        inj = (ifh->inj_pfx == VTSS_IFH_PFX_NONE ? 1 : 3);
    }
    if (ifh->ena_xtr_header) {
        xtr = (ifh->xtr_pfx == VTSS_IFH_PFX_NONE ? 1 : 3);
    }
    REG_WRM(SYS_PORT_MODE(port), SYS_PORT_MODE_INCL_INJ_HDR(inj) | SYS_PORT_MODE_INCL_XTR_HDR(xtr),
            SYS_PORT_MODE_INCL_INJ_HDR_M | SYS_PORT_MODE_INCL_XTR_HDR_M);
    return VTSS_RC_OK;
}

static vtss_rc lan966x_sd_rx_rst(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    port_type_t        pt;
    u32                id;
    vtss_serdes_mode_t m = 0;

    if (lan966x_port_type_calc(vtss_state, port_no, &pt, &id, &m) != VTSS_RC_OK) {
        return VTSS_RC_ERROR;
    }

    REG_WRM(HSIO_SD_CFG(id), HSIO_SD_CFG_RX_RESET(1), HSIO_SD_CFG_RX_RESET_M);
    VTSS_MSLEEP(3); // reset time
    REG_WRM(HSIO_SD_CFG(id), HSIO_SD_CFG_RX_RESET(0), HSIO_SD_CFG_RX_RESET_M);
    VTSS_MSLEEP(3); // wait to clear the stickies
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_status_get(vtss_state_t             *vtss_state,
                                 const vtss_port_no_t      port_no,
                                 vtss_port_status_t *const status)
{
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];
    u32               val, sticky, port = VTSS_CHIP_PORT(port_no);

    if (conf->if_type == VTSS_PORT_INTERFACE_VAUI) {
        REG_RD(DEV_PCS1G_LINK_STATUS(port), &val);
        status->link = DEV_PCS1G_LINK_STATUS_LINK_STATUS_X(val);
        REG_RD(DEV_PCS1G_STICKY(port), &sticky);
        status->link_down = DEV_PCS1G_STICKY_LINK_DOWN_STICKY_X(sticky);
        if (status->link_down || DEV_PCS1G_STICKY_OUT_OF_SYNC_STICKY_X(sticky)) {
            if (DEV_PCS1G_LINK_STATUS_SIGNAL_DETECT_X(val) &&
                DEV_PCS1G_STICKY_OUT_OF_SYNC_STICKY_X(sticky)) {
                if (lan966x_sd_rx_rst(vtss_state, port_no) != VTSS_RC_OK) {
                    VTSS_E("Could reset serdesfor port %d\n", port_no);
                }
            }

            REG_WR(DEV_PCS1G_STICKY(port),
                   DEV_PCS1G_STICKY_LINK_DOWN_STICKY_M | DEV_PCS1G_STICKY_OUT_OF_SYNC_STICKY_M);
        }
        status->speed = VTSS_SPEED_2500M;
        status->fdx = 1;
    }
    return VTSS_RC_OK;
}

// Used for DUAL mode when the PCS is active even though GMII is used
vtss_rc vtss_cil_pcs_status_get(vtss_state_t            *vtss_state,
                                const vtss_port_no_t     port_no,
                                vtss_pcs_status_t *const status)
{
    vtss_port_interface_t        if_type = vtss_state->port.conf[port_no].if_type;
    vtss_port_clause_37_status_t cl37;
    vtss_port_status_t           vaui;
    u32                          val, port = VTSS_CHIP_PORT(port_no);

    // Expecting to see in status->if_type:
    // VTSS_PORT_INTERFACE_VAUI        : (2G5, no-aneg)
    // VTSS_PORT_INTERFACE_SERDES      : (1G, aneg enabled/disabled)
    // VTSS_PORT_INTERFACE_SGMII_CISCO : (1G, aneg enbled)
    // 100FX and >2G5 are not supported by Maserati.

    // 1. Store and change the 'if_type' temporarily to locate the PCS
    // 2. Check the Serdes config and change if needed
    // 3. Check the PCS and enable if needed

    vtss_state->port.conf[port_no].if_type = status->if_type;
    if (status->if_type == VTSS_PORT_INTERFACE_VAUI) {
        // 2G5 - no aneg
        if (vtss_state->port.serdes_mode[port_no] != VTSS_SERDES_MODE_2G5) {
            VTSS_RC(lan966x_serdes_cfg(vtss_state, port_no, VTSS_SERDES_MODE_2G5));
            REG_WR(DEV_PCS1G_ANEG_CFG(port), 0);
        }
        vtss_cil_port_status_get(vtss_state, port_no, &vaui);
        status->link = vaui.link;
    } else if (status->if_type == VTSS_PORT_INTERFACE_SERDES) {
        // 1000BaseX (aneg/no-aneg is set by the application).
        if (vtss_state->port.serdes_mode[port_no] != VTSS_SERDES_MODE_SGMII) {
            VTSS_RC(lan966x_serdes_cfg(vtss_state, port_no, VTSS_SERDES_MODE_SGMII));
        }
        vtss_cil_port_clause_37_status_get(vtss_state, port_no, &cl37);
        status->link = cl37.link;
    } else if (status->if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
        // Copper SFP  (aneg only)
        if (vtss_state->port.serdes_mode[port_no] != VTSS_SERDES_MODE_SGMII) {
            VTSS_RC(lan966x_serdes_cfg(vtss_state, port_no, VTSS_SERDES_MODE_SGMII));
        }
        REG_RD(DEV_PCS1G_ANEG_CFG(port), &val);
        if ((DEV_PCS1G_ANEG_CFG_ADV_ABILITY_X(val) != 1) || (DEV_PCS1G_ANEG_CFG_ENA_X(val) != 1)) {
            REG_WR(DEV_PCS1G_ANEG_CFG(port),
                   DEV_PCS1G_ANEG_CFG_ADV_ABILITY(1) | DEV_PCS1G_ANEG_CFG_SW_RESOLVE_ENA(1) |
                       DEV_PCS1G_ANEG_CFG_RESTART_ONE_SHOT(1) | DEV_PCS1G_ANEG_CFG_ENA(1));
        }
        vtss_cil_port_clause_37_status_get(vtss_state, port_no, &cl37);
        status->link = cl37.link;
    } else {
        VTSS_E("Interface '%d' not supported\n", status->if_type);
    }
    vtss_state->port.conf[port_no].if_type = if_type;

    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
static vtss_rc vtss_lan966x_dual_cnt_update(vtss_state_t        *vtss_state,
                                            u32                 *addr,
                                            vtss_dual_counter_t *counter,
                                            BOOL                 clear)
{
    u32 emac, pmac, base = *addr;

    // E-MAC counters
    REG_RD(SYS_CNT(*addr), &emac);
    // P-MAC counters, offset depends on Rx/Tx
    *addr = (base + (base < 0x80 ? 0x30 : base < 0x84 ? 0x23 : 0x21));
    REG_RD(SYS_CNT(*addr), &pmac);
    *addr = (base + 1); // Next E-MAC counter address
    vtss_cmn_counter_dual_cmd(emac, pmac, counter,
                              clear ? VTSS_COUNTER_CMD_CLEAR : VTSS_COUNTER_CMD_UPDATE);
    return VTSS_RC_OK;
}
#define CNT_SUM(cnt) (cnt.value)
#else
static vtss_rc vtss_lan966x_dual_cnt_update(vtss_state_t        *vtss_state,
                                            u32                 *addr,
                                            vtss_chip_counter_t *counter,
                                            BOOL                 clear)
{
    // E-MAC counters
    return vtss_lan966x_counter_update(vtss_state, addr, counter, clear);
}
#define CNT_SUM(cnt) (cnt.value)
#endif

static vtss_rc lan966x_port_counters_read(vtss_state_t                 *vtss_state,
                                          vtss_port_no_t                port_no,
                                          u32                           port,
                                          vtss_port_luton26_counters_t *c,
                                          vtss_port_counters_t *const   counters,
                                          BOOL                          clear)
{
    u32                                 i, base, *p = &base;
    vtss_port_rmon_counters_t          *rmon;
    vtss_port_if_group_counters_t      *if_group;
    vtss_port_ethernet_like_counters_t *elike;
    vtss_port_proprietary_counters_t   *prop;
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
    vtss_port_dot3br_counters_t *dot3br;
#endif

    /* Setup counter view */
    REG_WR(SYS_STAT_CFG, SYS_STAT_CFG_STAT_VIEW(port));

    base = 0x00;
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_octets, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_unicast, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_multicast, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_broadcast, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_shorts, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_fragments, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_jabbers, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_crc_align_errors, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_symbol_errors, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_64, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_65_127, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_128_255, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_256_511, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_512_1023, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_1024_1526, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_1527_max, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_pause, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_control, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_longs, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_classified_drops, clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_red_class[i], clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_yellow_class[i], clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_green_class[i], clear));
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_mm_assembly_errors, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_mm_smd_errors, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_mm_assembly_ok, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->rx_mm_fragments, clear));
#endif

    base = 0x80;
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_octets, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_unicast, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_multicast, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_broadcast, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_collision, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_drops, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_pause, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_64, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_65_127, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_128_255, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_256_511, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_512_1023, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_1024_1526, clear));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_1527_max, clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_yellow_class[i], clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_green_class[i], clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_aging, clear));
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_llct, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_ct, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_mm_hold, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->tx_mm_fragments, clear));
#endif

    /* 32-bit Drop chip counters */
    base = 0x100;
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->dr_local, clear));
    VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->dr_tail, clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->dr_yellow_class[i], clear));
    for (i = 0; i < VTSS_PRIOS; i++)
        VTSS_RC(vtss_lan966x_counter_update(vtss_state, p, &c->dr_green_class[i], clear));

    if (counters == NULL) {
        return VTSS_RC_OK;
    }

    /* Calculate API counters based on chip counters */
    rmon = &counters->rmon;
    if_group = &counters->if_group;
    elike = &counters->ethernet_like;
    prop = &counters->prop;

    /* Proprietary counters */
    for (i = 0; i < VTSS_PRIOS; i++) {
        prop->rx_prio[i] =
            (c->rx_red_class[i].value + c->rx_yellow_class[i].value + c->rx_green_class[i].value);
        prop->tx_prio[i] = (c->tx_yellow_class[i].value + c->tx_green_class[i].value);
    }

    /* RMON Rx counters */
    rmon->rx_etherStatsDropEvents = c->dr_tail.value;
    rmon->rx_etherStatsOctets = CNT_SUM(c->rx_octets);
    rmon->rx_etherStatsPkts =
        (CNT_SUM(c->rx_shorts) + CNT_SUM(c->rx_fragments) + CNT_SUM(c->rx_jabbers) +
         CNT_SUM(c->rx_longs) + CNT_SUM(c->rx_64) + CNT_SUM(c->rx_65_127) + CNT_SUM(c->rx_128_255) +
         CNT_SUM(c->rx_256_511) + CNT_SUM(c->rx_512_1023) + CNT_SUM(c->rx_1024_1526) +
         CNT_SUM(c->rx_1527_max));
    rmon->rx_etherStatsBroadcastPkts = CNT_SUM(c->rx_broadcast);
    rmon->rx_etherStatsMulticastPkts = CNT_SUM(c->rx_multicast);
    rmon->rx_etherStatsCRCAlignErrors = CNT_SUM(c->rx_crc_align_errors);
    rmon->rx_etherStatsUndersizePkts = CNT_SUM(c->rx_shorts);
    rmon->rx_etherStatsOversizePkts = CNT_SUM(c->rx_longs);
    rmon->rx_etherStatsFragments = CNT_SUM(c->rx_fragments);
    rmon->rx_etherStatsJabbers = CNT_SUM(c->rx_jabbers);
    rmon->rx_etherStatsPkts64Octets = CNT_SUM(c->rx_64);
    rmon->rx_etherStatsPkts65to127Octets = CNT_SUM(c->rx_65_127);
    rmon->rx_etherStatsPkts128to255Octets = CNT_SUM(c->rx_128_255);
    rmon->rx_etherStatsPkts256to511Octets = CNT_SUM(c->rx_256_511);
    rmon->rx_etherStatsPkts512to1023Octets = CNT_SUM(c->rx_512_1023);
    rmon->rx_etherStatsPkts1024to1518Octets = CNT_SUM(c->rx_1024_1526);
    rmon->rx_etherStatsPkts1519toMaxOctets = CNT_SUM(c->rx_1527_max);

    /* RMON Tx counters */
    rmon->tx_etherStatsDropEvents = (c->tx_drops.value + c->tx_aging.value);
    for (i = 0; i < VTSS_PRIOS; i++) {
        rmon->tx_etherStatsDropEvents += (c->dr_yellow_class[i].value + c->dr_green_class[i].value);
    }

    rmon->tx_etherStatsOctets = CNT_SUM(c->tx_octets);
    rmon->tx_etherStatsPkts = (CNT_SUM(c->tx_64) + CNT_SUM(c->tx_65_127) + CNT_SUM(c->tx_128_255) +
                               CNT_SUM(c->tx_256_511) + CNT_SUM(c->tx_512_1023) +
                               CNT_SUM(c->tx_1024_1526) + CNT_SUM(c->tx_1527_max));
    rmon->tx_etherStatsBroadcastPkts = CNT_SUM(c->tx_broadcast);
    rmon->tx_etherStatsMulticastPkts = CNT_SUM(c->tx_multicast);
    rmon->tx_etherStatsCollisions = c->tx_collision.value;
    rmon->tx_etherStatsPkts64Octets = CNT_SUM(c->tx_64);
    rmon->tx_etherStatsPkts65to127Octets = CNT_SUM(c->tx_65_127);
    rmon->tx_etherStatsPkts128to255Octets = CNT_SUM(c->tx_128_255);
    rmon->tx_etherStatsPkts256to511Octets = CNT_SUM(c->tx_256_511);
    rmon->tx_etherStatsPkts512to1023Octets = CNT_SUM(c->tx_512_1023);
    rmon->tx_etherStatsPkts1024to1518Octets = CNT_SUM(c->tx_1024_1526);
    rmon->tx_etherStatsPkts1519toMaxOctets = CNT_SUM(c->tx_1527_max);

    /* Interfaces Group Rx counters */
    if_group->ifInOctets = CNT_SUM(c->rx_octets);
    if_group->ifInUcastPkts = CNT_SUM(c->rx_unicast);
    if_group->ifInMulticastPkts = CNT_SUM(c->rx_multicast);
    if_group->ifInBroadcastPkts = CNT_SUM(c->rx_broadcast);
    if_group->ifInNUcastPkts = CNT_SUM(c->rx_multicast) + CNT_SUM(c->rx_broadcast);
    if_group->ifInDiscards = rmon->rx_etherStatsDropEvents;
    if_group->ifInErrors =
        (CNT_SUM(c->rx_crc_align_errors) + CNT_SUM(c->rx_shorts) + CNT_SUM(c->rx_fragments) +
         CNT_SUM(c->rx_jabbers) + CNT_SUM(c->rx_longs));

    /* Interfaces Group Tx counters */
    if_group->ifOutOctets = CNT_SUM(c->tx_octets);
    if_group->ifOutUcastPkts = CNT_SUM(c->tx_unicast);
    if_group->ifOutMulticastPkts = CNT_SUM(c->tx_multicast);
    if_group->ifOutBroadcastPkts = CNT_SUM(c->tx_broadcast);
    if_group->ifOutNUcastPkts = (CNT_SUM(c->tx_multicast) + CNT_SUM(c->tx_broadcast));
    if_group->ifOutDiscards = rmon->tx_etherStatsDropEvents;
    if_group->ifOutErrors = (c->tx_drops.value + c->tx_aging.value);

    /* Ethernet-like counters */
    elike->dot3InPauseFrames = CNT_SUM(c->rx_pause) + CNT_SUM(c->rx_control);
    elike->dot3OutPauseFrames = CNT_SUM(c->tx_pause);

    /* Bridge counters */
    counters->bridge.dot1dTpPortInDiscards = (c->rx_classified_drops.value + c->dr_local.value);
    for (i = 0; i < VTSS_PRIOS; i++) {
        counters->bridge.dot1dTpPortInDiscards += c->rx_red_class[i].value;
    }

#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
    /* 802.3br counters */
    dot3br = &counters->dot3br;
    dot3br->aMACMergeFrameAssErrorCount = c->rx_mm_assembly_errors.value;
    dot3br->aMACMergeFrameSmdErrorCount = c->rx_mm_smd_errors.value;
    dot3br->aMACMergeFrameAssOkCount = c->rx_mm_assembly_ok.value;
    dot3br->aMACMergeFragCountRx = c->rx_mm_fragments.value;
    dot3br->aMACMergeFragCountTx = c->tx_mm_fragments.value;
    dot3br->aMACMergeHoldCount = c->tx_mm_hold.value;
#endif

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_basic_counters_get(vtss_state_t                *vtss_state,
                                         const vtss_port_no_t         port_no,
                                         vtss_basic_counters_t *const counters)
{
    u32                           base, *p = &base, port = VTSS_CHIP_PORT(port_no);
    vtss_port_luton26_counters_t *c = &vtss_state->port.counters[port_no].counter.luton26;

    /* Setup counter view */
    REG_WR(SYS_STAT_CFG, SYS_STAT_CFG_STAT_VIEW(port));

    /* Rx Counters */
    base = 0x09; /* rx_64 */
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_64, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_65_127, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_128_255, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_256_511, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_512_1023, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_1024_1526, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->rx_1527_max, 0));

    /* Tx Counters */
    base = 0x87; /* tx_64 */
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_64, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_65_127, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_128_255, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_256_511, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_512_1023, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_1024_1526, 0));
    VTSS_RC(vtss_lan966x_dual_cnt_update(vtss_state, p, &c->tx_1527_max, 0));

    /* Rx frames */
    counters->rx_frames = (CNT_SUM(c->rx_64) + CNT_SUM(c->rx_65_127) + CNT_SUM(c->rx_128_255) +
                           CNT_SUM(c->rx_256_511) + CNT_SUM(c->rx_512_1023) +
                           CNT_SUM(c->rx_1024_1526) + CNT_SUM(c->rx_1527_max));

    /* Tx frames */
    counters->tx_frames = (CNT_SUM(c->tx_64) + CNT_SUM(c->tx_65_127) + CNT_SUM(c->tx_128_255) +
                           CNT_SUM(c->tx_256_511) + CNT_SUM(c->tx_512_1023) +
                           CNT_SUM(c->tx_1024_1526) + CNT_SUM(c->tx_1527_max));

    return VTSS_RC_OK;
}

static vtss_rc lan966x_port_counters_cmd(vtss_state_t               *vtss_state,
                                         const vtss_port_no_t        port_no,
                                         vtss_port_counters_t *const counters,
                                         BOOL                        clear)
{
    return lan966x_port_counters_read(vtss_state, port_no, VTSS_CHIP_PORT(port_no),
                                      &vtss_state->port.counters[port_no].counter.luton26, counters,
                                      clear);
}

vtss_rc vtss_cil_port_counters_update(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    return lan966x_port_counters_cmd(vtss_state, port_no, NULL, 0);
}

vtss_rc vtss_cil_port_counters_clear(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    return lan966x_port_counters_cmd(vtss_state, port_no, NULL, 1);
}

vtss_rc vtss_cil_port_counters_get(vtss_state_t               *vtss_state,
                                   const vtss_port_no_t        port_no,
                                   vtss_port_counters_t *const counters)
{
    VTSS_MEMSET(counters, 0, sizeof(*counters));
    return lan966x_port_counters_cmd(vtss_state, port_no, counters, 0);
}

vtss_rc vtss_cil_port_forward_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    return VTSS_RC_OK;
}

/* CR bus write to internal SerDes register */
static vtss_rc lan966x_cr_wr(vtss_state_t *vtss_state, u32 g, u32 addr, u32 data)
{
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_CAP_ADDR(1) | HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(data));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_CAP_DATA(1) | HSIO_CR_ACCESS_DATA_IN(data));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(data));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_WRITE(1) | HSIO_CR_ACCESS_DATA_IN(data));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(data));
    return VTSS_RC_OK;
}

/* CR bus read from internal SerDes register */
static vtss_rc lan966x_cr_rd(vtss_state_t *vtss_state, u32 g, u32 addr, u32 *data)
{
    u32 val;

    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_CAP_ADDR(1) | HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_READ(1) | HSIO_CR_ACCESS_DATA_IN(addr));
    REG_WR(HSIO_CR_ACCESS(g), HSIO_CR_ACCESS_DATA_IN(addr));
    REG_RD(HSIO_CR_OUTPUT(g), &val);
    *data = HSIO_CR_OUTPUT_DATA_OUT_X(val);
    return VTSS_RC_OK;
}

/* Internal SerDes CR bus register addresses (LANE_N_DIG_TX/RX_LBERT_CTL/ERR).
 * These are accessed via the HSIO CR bus (HSIO_CR_ACCESS/HSIO_CR_OUTPUT) and are
 * NOT present in vtss_lan966x_regs.h which only covers AHB-mapped registers. */
#define LAN966X_CR_PRBS_GEN 0x1015 /**< LANE_N_DIG_TX_LBERT_CTL: bits[3:0]=MODE, bit4=TRIGGER_ERR */
#define LAN966X_CR_PRBS_CHK 0x1016 /**< LANE_N_DIG_RX_LBERT_CTL: bits[3:0]=MODE, bit4=SYNC */
#define LAN966X_CR_PRBS_ERR                                                                        \
    0x1017 /**< LANE_N_DIG_RX_LBERT_ERR: bits[14:0]=ERROR_COUNT, bit15=OVERFLOW */

/* LBERT MODE field encoding (bits[3:0] in both TX and RX LBERT_CTL).
 * Note: this encoding is inverted relative to the vtss_port_serdes_prbs_pattern_t enum. */
#define LAN966X_LBERT_MODE_DIS    0 /**< Disabled */
#define LAN966X_LBERT_MODE_PRBS31 1 /**< PRBS31: X^31 + X^28 + 1 */
#define LAN966X_LBERT_MODE_PRBS23 2 /**< PRBS23: X^23 + X^18 + 1 */
#define LAN966X_LBERT_MODE_PRBS15 3 /**< PRBS15: X^15 + X^14 + 1 */
#define LAN966X_LBERT_MODE_PRBS7  4 /**< PRBS7:  X^7  + X^6  + 1 */

#define LAN966X_CR_PRBS_CHK_SYNC                                                                   \
    (1 << 4) /**< RX LBERT_CTL bit4: resets error counter and resyncs */

#if defined(VTSS_FEATURE_SERDES_PRBS_TEST)
vtss_rc vtss_cil_port_serdes_prbs_conf_set(struct vtss_state_s                      *vtss_state,
                                           const vtss_port_no_t                      port_no,
                                           const vtss_port_serdes_prbs_conf_t *const conf)
{
    port_type_t        port_type;
    u32                idx;
    vtss_serdes_mode_t mode_req;

    if (lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode_req) != VTSS_RC_OK ||
        port_type != PORT_TYPE_SD || idx >= VTSS_SD6G_40_CNT) {
        return VTSS_RC_ERROR;
    }

    if (conf->enable) {
        u32 mode;

        switch (conf->prbs_test_pattern) {
        case VTSS_PORT_SERDES_PATTERN_PRBS31: mode = LAN966X_LBERT_MODE_PRBS31; break;
        case VTSS_PORT_SERDES_PATTERN_PRBS23: mode = LAN966X_LBERT_MODE_PRBS23; break;
        case VTSS_PORT_SERDES_PATTERN_PRBS15: mode = LAN966X_LBERT_MODE_PRBS15; break;
        default:                              /* PRBS7 is the default, matching Ocelot behaviour */
        case VTSS_PORT_SERDES_PATTERN_PRBS7:  mode = LAN966X_LBERT_MODE_PRBS7; break;
        }

        /* Disable checker first to reset error counter, then enable TX and RX */
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_CHK, LAN966X_LBERT_MODE_DIS));
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_GEN, mode));
        /* Set RX mode, then pulse SYNC to reset error counter and synchronize pattern matcher */
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_CHK, mode));
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_CHK,
                              mode | LAN966X_CR_PRBS_CHK_SYNC));
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_CHK, mode));
    } else {
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_GEN, LAN966X_LBERT_MODE_DIS));
        VTSS_RC(lan966x_cr_wr(vtss_state, idx, LAN966X_CR_PRBS_CHK, LAN966X_LBERT_MODE_DIS));
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_status_get(struct vtss_state_s                  *vtss_state,
                                             const vtss_port_no_t                  port_no,
                                             vtss_port_serdes_prbs_status_t *const status)
{
    port_type_t        port_type;
    u32                idx, gen, chk, err;
    vtss_serdes_mode_t mode_req;

    if (lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode_req) != VTSS_RC_OK ||
        port_type != PORT_TYPE_SD || idx >= VTSS_SD6G_40_CNT) {
        return VTSS_RC_ERROR;
    }

    VTSS_RC(lan966x_cr_rd(vtss_state, idx, LAN966X_CR_PRBS_GEN, &gen));
    VTSS_RC(lan966x_cr_rd(vtss_state, idx, LAN966X_CR_PRBS_CHK, &chk));
    VTSS_RC(lan966x_cr_rd(vtss_state, idx, LAN966X_CR_PRBS_ERR, &err));

    /* Bit 15 = OVERFLOW: actual count = (err[14:0] << 7) | err2[6:0], saturate at u16 max */
    if (err & 0x8000U) {
        u32 err2, full;
        VTSS_RC(lan966x_cr_rd(vtss_state, idx, LAN966X_CR_PRBS_ERR, &err2));
        full = ((err & 0x7FFFU) << 7) | (err2 & 0x7FU);
        status->prbs_err_cnt = (full > 0xFFFFU) ? (u16)0xFFFFU : (u16)full;
    } else {
        status->prbs_err_cnt = (u16)(err & 0x7FFFU);
    }
    /* Active when both TX and RX have a non-zero (enabled) MODE */
    status->is_active = VTSS_BOOL(((gen & 0xFU) != LAN966X_LBERT_MODE_DIS) &&
                                  ((chk & 0xFU) != LAN966X_LBERT_MODE_DIS));
    status->is_error = VTSS_BOOL(status->prbs_err_cnt != 0U);
    status->is_sync = VTSS_BOOL(status->is_active && !status->is_error);

    switch (gen & 0xFU) {
    case LAN966X_LBERT_MODE_PRBS31:
        status->prbs_test_pattern = VTSS_PORT_SERDES_PATTERN_PRBS31;
        break;
    case LAN966X_LBERT_MODE_PRBS23:
        status->prbs_test_pattern = VTSS_PORT_SERDES_PATTERN_PRBS23;
        break;
    case LAN966X_LBERT_MODE_PRBS15:
        status->prbs_test_pattern = VTSS_PORT_SERDES_PATTERN_PRBS15;
        break;
    default: status->prbs_test_pattern = VTSS_PORT_SERDES_PATTERN_PRBS7; break;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_error_inject(struct vtss_state_s *vtss_state,
                                               const vtss_port_no_t port_no)
{
    /* Supported but not yet implemented */
    return VTSS_RC_NOT_IMPLEMENTED;
}
#endif /* VTSS_FEATURE_SERDES_PRBS_TEST */

vtss_rc vtss_cil_port_test_conf_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    port_type_t           port_type;
    u32                   idx;
    vtss_serdes_mode_t    mode;
    vtss_port_lb_t        lb = vtss_state->port.test_conf[port_no].loopback;
    vtss_port_interface_t if_type = vtss_state->port.conf[port_no].if_type;
    BOOL                  ne_en, fe_en;
    u32                   port = VTSS_CHIP_PORT(port_no);

    VTSS_RC(lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode));
    if (port_type != PORT_TYPE_SD) {
        return VTSS_RC_OK;
    }
    ne_en = (lb == VTSS_PORT_LB_NEAR_END || lb == VTSS_PORT_LB_EQUIPMENT);
    fe_en = (lb == VTSS_PORT_LB_FAR_END || lb == VTSS_PORT_LB_FACILITY);
    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_LANE_LOOPBK_EN(ne_en ? 1U : 0U),
            HSIO_SD_CFG_LANE_LOOPBK_EN_M);
    if (if_type != VTSS_PORT_INTERFACE_NO_CONNECTION && if_type != VTSS_PORT_INTERFACE_RGMII &&
        if_type != VTSS_PORT_INTERFACE_RGMII_RXID && if_type != VTSS_PORT_INTERFACE_RGMII_TXID &&
        if_type != VTSS_PORT_INTERFACE_RGMII_ID) {
        REG_WRM(DEV_PCS1G_LB_CFG(port), DEV_PCS1G_LB_CFG_GMII_PHY_LB_ENA(fe_en ? 1U : 0U),
                DEV_PCS1G_LB_CFG_GMII_PHY_LB_ENA_M);
    } else if (fe_en) {
        VTSS_E("Far-end loopback not supported for port %u (if_type %u)", port, if_type);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_debug(vtss_state_t                         *vtss_state,
                                   const vtss_port_no_t                  port_no,
                                   const vtss_port_serdes_debug_t *const conf)
{
    port_type_t        port_type;
    u32                idx;
    vtss_serdes_mode_t mode_req;

    if (lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode_req) != VTSS_RC_OK ||
        port_type != PORT_TYPE_SD || idx >= VTSS_SD6G_40_CNT) {
        return VTSS_RC_OK;
    }

    if (conf->debug_type == VTSS_SERDES_POL_INV) {
        /* Direct bit flip via CLI debug path: serdes_prm[0]=tx_inv, [1]=rx_inv */
        return lan966x_sd_pol_update(vtss_state, port_no, idx, (conf->serdes_prm[0] != 0U),
                                     (conf->serdes_prm[1] != 0U));
    }

    /* SD_CFG2 parameters must only be changed while PHY is in reset */
    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_PHY_RESET(1), HSIO_SD_CFG_PHY_RESET_M);

    if (conf->debug_type == VTSS_SERDES_TXEQ_PRM) {
        /* prm[0]=post->TX_VBOOST_LVL, prm[1]=pre->TX_PREEMPH, prm[2]=main->TX_AMPLITUDE */
        REG_WRM(HSIO_SD_CFG2(idx),
                HSIO_SD_CFG2_TX_AMPLITUDE(conf->serdes_prm[2]) |
                    HSIO_SD_CFG2_TX_PREEMPH(conf->serdes_prm[1]) |
                    HSIO_SD_CFG2_TX_VBOOST_LVL(conf->serdes_prm[0]),
                HSIO_SD_CFG2_TX_AMPLITUDE_M | HSIO_SD_CFG2_TX_PREEMPH_M |
                    HSIO_SD_CFG2_TX_VBOOST_LVL_M);
        REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_TX_VBOOST_EN(conf->serdes_prm[0] != 0U ? 1 : 0),
                HSIO_SD_CFG_TX_VBOOST_EN_M);
    } else if (conf->debug_type == VTSS_SERDES_CTLE_PRM) {
        /* prm[0]=rx_eq */
        REG_WRM(HSIO_SD_CFG2(idx), HSIO_SD_CFG2_RX_EQ(conf->serdes_prm[0]), HSIO_SD_CFG2_RX_EQ_M);
    }

    REG_WRM(HSIO_SD_CFG(idx), HSIO_SD_CFG_PHY_RESET(0), HSIO_SD_CFG_PHY_RESET_M);
    /* Allow PHY to re-lock without full status polling */
    VTSS_MSLEEP(5);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_debug_get(vtss_state_t                   *vtss_state,
                                       const vtss_port_no_t            port_no,
                                       vtss_port_serdes_debug_t *const conf)
{
    port_type_t        port_type;
    u32                idx, val;
    vtss_serdes_mode_t mode_req;

    if (lan966x_port_type_calc(vtss_state, port_no, &port_type, &idx, &mode_req) != VTSS_RC_OK ||
        port_type != PORT_TYPE_SD || idx >= VTSS_SD6G_40_CNT) {
        return VTSS_RC_OK;
    }

    REG_RD(HSIO_SD_CFG2(idx), &val);
    if (conf->debug_type == VTSS_SERDES_TXEQ_PRM) {
        conf->serdes_prm[2] = HSIO_SD_CFG2_TX_AMPLITUDE_X(val);
        conf->serdes_prm[1] = HSIO_SD_CFG2_TX_PREEMPH_X(val);
        conf->serdes_prm[0] = HSIO_SD_CFG2_TX_VBOOST_LVL_X(val);
    } else if (conf->debug_type == VTSS_SERDES_CTLE_PRM) {
        conf->serdes_prm[0] = HSIO_SD_CFG2_RX_EQ_X(val);
    }

    return VTSS_RC_OK;
}

static vtss_rc lan966x_port_buf_conf_set(vtss_state_t *vtss_state)
{
    int q, i;
    u32 port, value;

    // Default watermarks are used
    for (q = 0; q < VTSS_PRIOS; q++) {
        /* Save initial encoded value of shared area for later use by WRED */
        REG_RD(QSYS_RES_CFG((q + 216 + 512)), &vtss_state->port.buf_prio_shr[q]);
    }
    // Set source buffer size for each priority and each port to 1500 bytes */
    for (i = 0; i <= 95; i++) {
        REG_WR(QSYS_RES_CFG((i)), LAN966X_Q_RSRV_DEFAULT);
        REG_WR(QSYS_RES_CFG((512 + i)), LAN966X_Q_RSRV_DEFAULT);
    }

    // The CPU will only use its reserved buffer in the shared queue system and
    // none of the shared buffer space, therefore we disable resource sharing in
    // egress direction. We must not disable resource sharing in the ingress
    // direction, because some traffic test scenarios require loads of buffer
    // memory for frames initiated by the CPU.
    port = VTSS_CHIP_PORT_CPU;

    // Egress
    REG_RD(QSYS_EGR_NO_SHARING, &value);
    value = QSYS_EGR_NO_SHARING_EGR_NO_SHARING_X(value);
    value |= VTSS_BIT(port);
    REG_WRM(QSYS_EGR_NO_SHARING, QSYS_EGR_NO_SHARING_EGR_NO_SHARING(value),
            QSYS_EGR_NO_SHARING_EGR_NO_SHARING_M);

    // The CPU should also discard frames forwarded to it if it has run
    // out of the reserved buffer space. Otherwise they will be held back
    // in the ingress queues with potential head-of-line blocking effects.
    REG_RD(QSYS_EGR_DROP_MODE, &value);
    value = QSYS_EGR_DROP_MODE_EGRESS_DROP_MODE_X(value);
    value |= VTSS_BIT(port);
    REG_WRM(QSYS_EGR_DROP_MODE, QSYS_EGR_DROP_MODE_EGRESS_DROP_MODE(value),
            QSYS_EGR_DROP_MODE_EGRESS_DROP_MODE_M);

    return VTSS_RC_OK;
}

/* - Debug print --------------------------------------------------- */

static vtss_rc lan966x_debug_port(vtss_state_t                  *vtss_state,
                                  lmu_ss_t                      *ss,
                                  const vtss_debug_info_t *const info)
{
    vtss_port_no_t port_no;
    u32            port;
    lmu_fmt_buf_t  buf;
    u32            i;

    VTSS_FMT(buf, "Mux Mode %u", vtss_state->init_conf.mux_mode);
    vtss_lan966x_debug_reg_header(ss, buf.s);
    vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(HSIO_HW_CFG), "HW_CFG");
    pr("\n");

    for (i = 0; i < VTSS_SD6G_40_CNT; i++) {
        VTSS_FMT(buf, "SD6G[%u]: %s", i, vtss_serdes_if_txt(vtss_state->port.sd6g40_mode[i]));
        vtss_lan966x_debug_reg_header(ss, buf.s);
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(HSIO_SD_CFG(i)), "SD_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(HSIO_SD_CFG2(i)), "SD_CFG2");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(HSIO_MPLL_CFG(i)), "MPLL_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(HSIO_SD_STAT(i)), "SD_STAT");
        pr("\n");
    }
    for (port = 0; port < VTSS_CHIP_PORTS; port++) {
        port_no = vtss_cmn_port2port_no(vtss_state, info, port);
        if (port_no == VTSS_PORT_NO_NONE) {
            continue;
        }
        VTSS_FMT(buf, "Port %u (%u)", port, port_no);
        vtss_lan966x_debug_reg_header(ss, buf.s);
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_CLOCK_CFG(port)), "CLOCK_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_MAC_ENA_CFG(port)), "MAC_ENA_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_MAC_MODE_CFG(port)), "MAC_MODE_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_MAC_ADV_CHK_CFG(port)),
                               "MAC_ADV_CHK_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_MAC_IFG_CFG(port)), "MAC_IFG_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_MAC_HDX_CFG(port)), "MAC_HDX_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_MAC_MAXLEN_CFG(port)),
                               "MAC_MAXLEN_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(QSYS_SW_PORT_MODE(port)), "SW_PORT_MODE");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(QSYS_PORT_MODE(port)), "PORT_MODE");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(SYS_FRONT_PORT_MODE(port)), "SW_PORT_MODE");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(SYS_PAUSE_CFG(port)), "SYS_PAUSE_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(ANA_PFC_CFG(port)), "ANA_PFC_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_PORT_MISC(port)), "PORT_MISC");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_PCS1G_CFG(port)), "PCS1G_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_PCS1G_SD_CFG(port)), "PCS1G_SD_CFG");
        vtss_lan966x_debug_reg(vtss_state, ss, REG_ADDR(DEV_PCS1G_ANEG_CFG(port)),
                               "PCS1G_ANEG_CFG");
        pr("\n");
    }
    return VTSS_RC_OK;
}

static void lan966x_debug_cnt_inst(lmu_ss_t            *ss,
                                   u32                  i,
                                   const char          *col1,
                                   const char          *col2,
                                   vtss_chip_counter_t *c1,
                                   vtss_chip_counter_t *c2)
{
    lmu_fmt_buf_t buf1, buf2;

    VTSS_FMT(buf1, "%s_%u", col1 && VTSS_STRLEN(col1) ? col1 : col2, i);
    VTSS_FMT(buf2, "%s_%u", col2 && VTSS_STRLEN(col2) ? col2 : col1, i);
    vtss_lan966x_debug_cnt(ss, col1 ? buf1.s : col1, col2 ? buf2.s : col2, c1, c2);
}

#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
static void lan966x_debug_cnt(lmu_ss_t            *ss,
                              const char          *col1,
                              const char          *col2,
                              vtss_dual_counter_t *c1,
                              vtss_dual_counter_t *c2)
{
    u32                 i;
    lmu_fmt_buf_t       buf1, buf2;
    const char         *name;
    vtss_chip_counter_t ca, cb;

    for (i = 0; i < 2; i++) {
        if (i) {
            name = "pmac";
            ca.prev = c1->pmac;
        } else {
            name = "emac";
            ca.prev = c1->emac;
        }
        VTSS_FMT(buf1, "%s_%s", name, col1);
        if (col2 == NULL) {
            vtss_lan966x_debug_cnt(ss, buf1.s, NULL, &ca, NULL);
        } else {
            if (VTSS_STRLEN(col2) != 0) {
                VTSS_FMT(buf2, "%s_%s", name, col2);
            } else {
                VTSS_FMT(buf2, "");
            }
            cb.prev = (i ? c2->pmac : c2->emac);
            vtss_lan966x_debug_cnt(ss, buf1.s, buf2.s, &ca, &cb);
        }
    }
}
#else
static void lan966x_debug_cnt(lmu_ss_t            *ss,
                              const char          *col1,
                              const char          *col2,
                              vtss_chip_counter_t *c1,
                              vtss_chip_counter_t *c2)
{
    vtss_lan966x_debug_cnt(ss, col1, col2, c1, c2);
}
#endif

static vtss_rc lan966x_debug_port_cnt(vtss_state_t                  *vtss_state,
                                      lmu_ss_t                      *ss,
                                      const vtss_debug_info_t *const info)
{
    vtss_port_no_t                port_no = 0;
    u32                           i, port;
    vtss_port_luton26_counters_t *cnt;
    BOOL                          cpu_port = (info->action == 1);

    if (info->has_action && info->action == 0) {
        pr("Port counter actions:\n");
        pr("0: Show actions\n");
        pr("1: Show CPU counters only\n");
        pr("2: Show MAC counters only\n");
        pr("3: Show QS counters only\n");
        return VTSS_RC_OK;
    }

    for (port = 0; port <= VTSS_CHIP_PORTS; port++) {
        if (info->clear) {
            REG_WR(SYS_STAT_CFG, SYS_STAT_CFG_STAT_CLEAR_SHOT(0x7) | SYS_STAT_CFG_STAT_VIEW(port));
        }
        if (port < VTSS_CHIP_PORTS) {
            // Normal port
            if ((port_no = vtss_cmn_port2port_no(vtss_state, info, port)) == VTSS_PORT_NO_NONE ||
                cpu_port)
                continue;
            cnt = &vtss_state->port.counters[port_no].counter.luton26;
            pr("Counters for chip port: %u (port_no %u):\n\n", port, port_no);
        } else {
            // CPU port
            if (!cpu_port)
                continue;
            cnt = &vtss_state->port.cpu_counters.counter.luton26;
            port_no = VTSS_PORT_NO_NONE;
            pr("Counters CPU port: %u\n\n", port);
        }
        VTSS_RC(lan966x_port_counters_read(vtss_state, port_no, port, cnt, NULL, 0));
        VTSS_EXIT_ENTER();

        // Basic MAC counters
        if (port < VTSS_CHIP_PORTS && (info->full || info->action != 3)) {
            lan966x_debug_cnt(ss, "oct", "", &cnt->rx_octets, &cnt->tx_octets);
            lan966x_debug_cnt(ss, "uc", "", &cnt->rx_unicast, &cnt->tx_unicast);
            lan966x_debug_cnt(ss, "mc", "", &cnt->rx_multicast, &cnt->tx_multicast);
            lan966x_debug_cnt(ss, "bc", "", &cnt->rx_broadcast, &cnt->tx_broadcast);
        }

        // Detailed MAC counters
        if (port < VTSS_CHIP_PORTS && (info->full || info->action == 2)) {
            lan966x_debug_cnt(ss, "pause", "", &cnt->rx_pause, &cnt->tx_pause);
            lan966x_debug_cnt(ss, "64", "", &cnt->rx_64, &cnt->tx_64);
            lan966x_debug_cnt(ss, "65_127", "", &cnt->rx_65_127, &cnt->tx_65_127);
            lan966x_debug_cnt(ss, "128_255", "", &cnt->rx_128_255, &cnt->tx_128_255);
            lan966x_debug_cnt(ss, "256_511", "", &cnt->rx_256_511, &cnt->tx_256_511);
            lan966x_debug_cnt(ss, "512_1023", "", &cnt->rx_512_1023, &cnt->tx_512_1023);
            lan966x_debug_cnt(ss, "1024_1526", "", &cnt->rx_1024_1526, &cnt->tx_1024_1526);
            lan966x_debug_cnt(ss, "jumbo", "", &cnt->rx_1527_max, &cnt->tx_1527_max);
            lan966x_debug_cnt(ss, "crc", NULL, &cnt->rx_crc_align_errors, NULL);
            lan966x_debug_cnt(ss, "symbol", NULL, &cnt->rx_symbol_errors, NULL);
            lan966x_debug_cnt(ss, "short", NULL, &cnt->rx_shorts, NULL);
            lan966x_debug_cnt(ss, "long", NULL, &cnt->rx_longs, NULL);
            lan966x_debug_cnt(ss, "frag", NULL, &cnt->rx_fragments, NULL);
            lan966x_debug_cnt(ss, "jabber", NULL, &cnt->rx_jabbers, NULL);
            lan966x_debug_cnt(ss, "control", NULL, &cnt->rx_control, NULL);
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
            vtss_lan966x_debug_cnt(ss, "mm_ass_err", NULL, &cnt->rx_mm_assembly_errors, NULL);
            vtss_lan966x_debug_cnt(ss, "mm_smd_err", NULL, &cnt->rx_mm_smd_errors, NULL);
            vtss_lan966x_debug_cnt(ss, "mm_ass_ok", "mm_hold", &cnt->rx_mm_assembly_ok,
                                   &cnt->tx_mm_hold);
            vtss_lan966x_debug_cnt(ss, "mm_frag", "", &cnt->rx_mm_fragments, &cnt->tx_mm_fragments);
#endif
        }

        // QS counters
        if (info->full || cpu_port || info->action == 3) {
            vtss_lan966x_debug_cnt(ss, "cat_drop", cpu_port ? NULL : "drops",
                                   &cnt->rx_classified_drops, &cnt->tx_drops);
            vtss_lan966x_debug_cnt(ss, "dr_local", cpu_port ? NULL : "aged", &cnt->dr_local,
                                   &cnt->tx_aging);
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
            vtss_lan966x_debug_cnt(ss, "dr_tail", cpu_port ? NULL : "ct", &cnt->dr_tail,
                                   &cnt->tx_ct);
            if (!cpu_port) {
                vtss_lan966x_debug_cnt(ss, NULL, "llct", NULL, &cnt->tx_llct);
            }
#else
            vtss_lan966x_debug_cnt(ss, "dr_tail", NULL, &cnt->dr_tail, NULL);
#endif
            for (i = 0; i < VTSS_PRIOS; i++)
                lan966x_debug_cnt_inst(ss, i, "green", "", &cnt->rx_green_class[i],
                                       &cnt->tx_green_class[i]);
            for (i = 0; i < VTSS_PRIOS; i++)
                lan966x_debug_cnt_inst(ss, i, "yellow", "", &cnt->rx_yellow_class[i],
                                       &cnt->tx_yellow_class[i]);
            for (i = 0; i < VTSS_PRIOS; i++)
                lan966x_debug_cnt_inst(ss, i, "red", "dr_green", &cnt->rx_red_class[i],
                                       &cnt->dr_green_class[i]);
            for (i = 0; i < VTSS_PRIOS; i++)
                lan966x_debug_cnt_inst(ss, i, NULL, "dr_yellow", NULL, &cnt->dr_yellow_class[i]);
        }
        pr("\n");
    }
    return VTSS_RC_OK;
}

static char *lan966x_chip_port_to_str(vtss_state_t       *vtss_state,
                                      vtss_phys_port_no_t chip_port,
                                      char               *str)
{
    vtss_port_no_t port_no;
    lmu_fmt_buf_t  buf;

    switch (chip_port) {
    case -1:
        // Special case just to get the print function print something special
        VTSS_FMT(buf, "SHARED");
        break;

    case VTSS_CHIP_PORT_CPU_0: VTSS_FMT(buf, "CPU0"); break;

    case VTSS_CHIP_PORT_CPU_1: VTSS_FMT(buf, "CPU1"); break;

    default:
        port_no = vtss_cmn_chip_to_logical_port(vtss_state, vtss_state->chip_no, chip_port);
        if (port_no != VTSS_PORT_NO_NONE) {
            VTSS_FMT(buf, "%u", port_no);
        } else {
            // Port is not in port map. Odd.
            VTSS_E("chip_port = %u not in port map", chip_port);
            VTSS_FMT(buf, "N/A");
        }

        break;
    }
    VTSS_STRCPY(str, buf.s);
    return str;
}

static const char *lan966x_qsys_resource_to_str(u32 resource)
{
    switch (resource) {
    case 0: return "SRC-MEM";

    case 1: return "SRC-REF";

    case 2: return "DST-MEM";

    case 3: return "DST-REF";

    default: VTSS_E("Invalid resource (%u)", resource); break;
    }

    return "INVALID";
}

static void lan966x_debug_qres_print(vtss_state_t       *vtss_state,
                                     lmu_ss_t           *ss,
                                     u32                 idx,
                                     vtss_phys_port_no_t chip_port,
                                     u32                 resource,
                                     u32                 prio,
                                     u32                 val)
{
    char buf[20];

    pr("%4u %-8s %7s %9d %4u %10u\n", idx, lan966x_qsys_resource_to_str(resource),
       lan966x_chip_port_to_str(vtss_state, chip_port, buf), chip_port, prio, val);
}

vtss_rc vtss_lan966x_port_debug_qres(vtss_state_t *vtss_state, lmu_ss_t *ss, BOOL res_stat_cur)
{
    vtss_phys_port_no_t chip_port;
    u32                 resource, resource_base, port_base, idx, prio, val;

    pr("\nQSYS Resource table (QSYS:RES_CTRL[idx]:RES_STAT.%s)\n",
       res_stat_cur ? "INUSE" : "MAXUSE");
    pr("Idx  Resource Port No Chip Port Prio Value\n");
    pr("---- -------- ------- --------- ---- ----------\n");

    // Print shared SRC-MEM, because up-flows with CL_DP == 1 are counted here
    // and not in the masquerade port counters.
    REG_RD(QSYS_RES_STAT(255), &val);
    val = res_stat_cur ? QSYS_RES_STAT_INUSE_X(val) : QSYS_RES_STAT_MAXUSE_X(val);
    lan966x_debug_qres_print(vtss_state, ss, 255, -1, 0, 7, val);

    for (resource = 0; resource < 4; resource++) {
        resource_base = resource * 256;
        for (chip_port = 0; chip_port < VTSS_CHIP_PORTS_ALL; chip_port++) {
            port_base = resource_base + chip_port * VTSS_PRIOS;
            for (prio = 0; prio < VTSS_PRIOS; prio++) {
                idx = port_base + prio;
                REG_RD(QSYS_RES_STAT(idx), &val);
                val = res_stat_cur ? QSYS_RES_STAT_INUSE_X(val) : QSYS_RES_STAT_MAXUSE_X(val);
                if (val) {
                    // Only print non-zero values or we will be flooded.
                    lan966x_debug_qres_print(vtss_state, ss, idx, chip_port, resource, prio, val);
                }
            }
        }
    }

    pr("\n");

    if (res_stat_cur) {
        // Also print current number of (about-to-be) free words
        REG_RD(SYS_MMGT, &val);
        pr("MMGT.RELCNT  = %u\n", SYS_MMGT_RELCNT_X(val));
        pr("MMGT.FREECNT = %u\n\n", SYS_MMGT_FREECNT_X(val));
    }

    return VTSS_RC_OK;
}

static void lan966x_debug_wm_dump(lmu_ss_t *ss, const char *reg_name, u32 *value, u32 i, BOOL bytes)
{
    u32 q;
    pr("%-26s", reg_name);
    for (q = 0; q < i; q++) {
        pr("%6u ", wm_dec(value[q], bytes));
    }
    pr("\n");
}

static vtss_rc lan966x_debug_wm(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info)

{
    u32 port_no, value, q, dp, cpu_port, port;
    u32 id[8] = {0}, val1[8] = {0}, val2[8] = {0}, val3[8] = {0}, val4[8] = {0}, val5[8] = {0};
    const char *txt;

    pr("Global configuration:\n");
    pr("---------------------\n");
    pr("Total buffer memory     : %d bytes\n", LAN966X_BUFFER_MEMORY);
    pr("Total frame references  : %d frames\n", LAN966X_BUFFER_REFERENCE);
    pr("\n");
    REG_RD(SYS_PAUSE_TOT_CFG, &value);
    pr("FC Pause TOT_START WM   : %d bytes\n",
       wm_dec_bytes(SYS_PAUSE_TOT_CFG_PAUSE_TOT_START_X(value)));
    pr("FC Pause TOT_STOP WM    : %d bytes\n",
       wm_dec_bytes(SYS_PAUSE_TOT_CFG_PAUSE_TOT_STOP_X(value)));
    REG_RD(SYS_ATOP_TOT_CFG, &value);
    pr("FC TailDrop ATOP_TOT WM : %d bytes\n", wm_dec_bytes(SYS_ATOP_TOT_CFG_ATOP_TOT_X(value)));
    pr("\n");

    for (port_no = VTSS_PORT_NO_START; port_no <= vtss_state->port_count; port_no++) {
        cpu_port = (port_no == vtss_state->port_count);
        if (cpu_port) {
            /* CPU port */
            if (!info->full) {
                continue;
            }
            port = VTSS_CHIP_PORT_CPU;
            pr("CPU Port : %u\n", port);
            pr("-------------\n");
        } else {
            if (!info->port_list[port_no]) {
                continue;
            }
            port = VTSS_CHIP_PORT(port_no);
            pr("Port : %u (%u)\n", port, port_no);
            pr("---------\n");
        }
        if (!cpu_port) {
            REG_RD(SYS_MAC_FC_CFG(port), &value);
            pr("FC Pause Tx ena     : %d\n", SYS_MAC_FC_CFG_TX_FC_ENA_X(value));
            pr("FC Pause Rx ena     : %d\n", SYS_MAC_FC_CFG_RX_FC_ENA_X(value));
            pr("FC Pause Time Value : 0x%x\n", SYS_MAC_FC_CFG_PAUSE_VAL_CFG_X(value));
            pr("FC Zero pause       : %d\n", SYS_MAC_FC_CFG_ZERO_PAUSE_ENA_X(value));
            REG_RD(SYS_PAUSE_CFG(port), &value);
            pr("FC Pause Ena        : %d\n", SYS_PAUSE_CFG_PAUSE_ENA_X(value));
            pr("FC Pause Start WM   : %d bytes\n",
               wm_dec_bytes(SYS_PAUSE_CFG_PAUSE_START_X(value)));
            pr("FC Pause Stop WM    : %d bytes\n", wm_dec_bytes(SYS_PAUSE_CFG_PAUSE_STOP_X(value)));
            REG_RD(ANA_PFC_CFG(port), &value);
            value = ANA_PFC_CFG_RX_PFC_ENA_X(value);
            pr("PFC Enable [0-7]    : ");
            for (q = 0; q < VTSS_PRIOS; q++) {
                pr("%u", value & VTSS_BIT(q) ? 1 : 0);
            }
            pr("\n\n");
        }

        REG_RD(SYS_ATOP(port), &value);
        pr("FC TailDrop ATOP WM : %d bytes\n", wm_dec_bytes(SYS_ATOP_ATOP_X(value)));
        REG_RD(QSYS_SW_PORT_MODE(port), &value);
        pr("Ingress Drop Mode   : %d\n", QSYS_SW_PORT_MODE_INGRESS_DROP_MODE_X(value));
        REG_RD(QSYS_EGR_DROP_MODE, &value);
        pr("Egress Drop Mode    : %d\n",
           QSYS_EGR_DROP_MODE_EGRESS_DROP_MODE_X(value) & VTSS_BIT(port) ? 1 : 0);
        REG_RD(QSYS_IGR_NO_SHARING, &value);
        pr("Ingress No Sharing  : %d\n",
           QSYS_IGR_NO_SHARING_IGR_NO_SHARING_X(value) & VTSS_BIT(port) ? 1 : 0);
        REG_RD(QSYS_EGR_NO_SHARING, &value);
        pr("Egress No Sharing   : %d\n",
           QSYS_EGR_NO_SHARING_EGR_NO_SHARING_X(value) & VTSS_BIT(port) ? 1 : 0);
        REG_RD(QSYS_PORT_MODE(port), &value);
        pr("Dequeuing disabled  : %d\n", QSYS_PORT_MODE_DEQUEUE_DIS_X(value));
        pr("\n");

        for (q = 0; q < VTSS_PRIOS; q++) {
            id[q] = q;
            REG_RD(QSYS_RES_CFG(port * VTSS_PRIOS + q + 0), &val1[q]);
            REG_RD(QSYS_RES_CFG(port * VTSS_PRIOS + q + 256), &val2[q]);
            REG_RD(QSYS_RES_CFG(port * VTSS_PRIOS + q + 512), &val3[q]);
            REG_RD(QSYS_RES_CFG(port * VTSS_PRIOS + q + 768), &val4[q]);
        }
        lan966x_debug_wm_dump(ss, "Queue level rsrv WMs:", id, 8, FALSE);
        lan966x_debug_wm_dump(ss, "Qu Ingr Buf Rsrv (Bytes) :", val1, 8, TRUE);
        lan966x_debug_wm_dump(ss, "Qu Ingr Ref Rsrv (Frames):", val2, 8, FALSE);
        lan966x_debug_wm_dump(ss, "Qu Egr Buf Rsrv  (Bytes) :", val3, 8, TRUE);
        lan966x_debug_wm_dump(ss, "Qu Egr Ref Rsrv  (Frames):", val4, 8, FALSE);
        pr("\n");

        /* Configure reserved space for port */
        REG_RD(QSYS_RES_CFG(port + 224 + 0), &val1[0]);
        REG_RD(QSYS_RES_CFG(port + 224 + 256), &val2[0]);
        REG_RD(QSYS_RES_CFG(port + 224 + 512), &val3[0]);
        REG_RD(QSYS_RES_CFG(port + 224 + 768), &val4[0]);
        pr("Port level rsrv WMs:\n");
        pr("Port Ingress Buf Rsrv: %u Bytes\n", wm_dec_bytes(val1[0]));
        pr("Port Ingress Ref Rsrv: %u Frames\n", wm_dec_frames(val2[0]));
        pr("Port Egress  Buf Rsrv: %u Bytes\n", wm_dec_bytes(val3[0]));
        pr("Port Egress  Ref Rsrv: %u Frames\n", wm_dec_frames(val4[0]));
        pr("\n");
    }

    pr("Shared :\n");
    pr("--------\n");
    /* Shared space for all QoS classes */
    REG_RD(QSYS_RES_QOS_MODE, &value);
    value = QSYS_RES_QOS_MODE_RES_QOS_RSRVD_X(value);
    for (q = 0; q < VTSS_PRIOS; q++) {
        REG_RD(QSYS_RES_CFG(q + 216 + 0), &val1[q]);
        REG_RD(QSYS_RES_CFG(q + 216 + 256), &val2[q]);
        REG_RD(QSYS_RES_CFG(q + 216 + 512), &val3[q]);
        REG_RD(QSYS_RES_CFG(q + 216 + 768), &val4[q]);
        val5[q] = (value & VTSS_BIT(q) ? 1 : 0);
    }
    lan966x_debug_wm_dump(ss, "QoS level:", id, 8, FALSE);
    lan966x_debug_wm_dump(ss, "QoS Ingr Buf (Bytes) :", val1, 8, TRUE);
    lan966x_debug_wm_dump(ss, "QoS Ingr Ref (Frames):", val2, 8, FALSE);
    lan966x_debug_wm_dump(ss, "QoS Egr Buf  (Bytes) :", val3, 8, TRUE);
    lan966x_debug_wm_dump(ss, "QoS Egr Ref  (Frames):", val4, 8, FALSE);
    lan966x_debug_wm_dump(ss, "QoS Reservation Mode :", val5, 8, FALSE);
    pr("\n");

    pr("Color level:\n");
    /* Configure shared space for both DP levels         */
    /* In this context dp:0 is yellow and dp:1 is green */
    for (dp = 0; dp < 2; dp++) {
        REG_RD(QSYS_RES_CFG(dp + 254 + 0), &val1[0]);
        REG_RD(QSYS_RES_CFG(dp + 254 + 256), &val2[0]);
        REG_RD(QSYS_RES_CFG(dp + 254 + 512), &val3[0]);
        REG_RD(QSYS_RES_CFG(dp + 254 + 768), &val4[0]);
        txt = (dp ? "Green " : "Yellow");
        pr("Port DP:%s Ingress Buf : %u Bytes\n", txt, wm_dec_bytes(val1[0]));
        pr("Port DP:%s Ingress Ref : %u Frames\n", txt, wm_dec_frames(val2[0]));
        pr("Port DP:%s Egress  Buf : %u Bytes\n", txt, wm_dec_bytes(val3[0]));
        pr("Port DP:%s Egress  Ref : %u Frames\n", txt, wm_dec_frames(val4[0]));
    }
    pr("\n");

    pr("WRED config:\n");
    pr("Queue Dpl WM_HIGH  bytes RED_LOW  bytes RED_HIGH  bytes\n");
    //  xxxxx xxx 0xxxxx xxxxxxx 0xxxxx xxxxxxx 0xxxxx  xxxxxxx
    for (q = VTSS_QUEUE_START; q < VTSS_QUEUE_END; q++) {
        u32 wm_high, red_profile, wm_red_low, wm_red_high;
        REG_RD(QSYS_RES_CFG(q + 216), &wm_high); /* Shared ingress high watermark for queue */
        for (dp = 0; dp < 2; dp++) {
            REG_RD(QSYS_RED_PROFILE(q + (8 * dp)), &red_profile); /* Red profile for queue, dpl */
            wm_red_low = QSYS_RED_PROFILE_WM_RED_LOW_X(red_profile);
            wm_red_high = QSYS_RED_PROFILE_WM_RED_HIGH_X(red_profile);
            pr("%5u %3u  0x%04x %6u  0x%04x %6u   0x%04x %6u\n", q, dp, wm_high,
               wm_dec_bytes(wm_high), wm_red_low, wm_red_low * 1024, wm_red_high,
               wm_red_high * 1024);
        }
    }
    pr("\n");

    for (port_no = VTSS_PORT_NO_START; port_no <= vtss_state->port_count; port_no++) {
        for (q = 0; q < VTSS_PRIOS; q++) {
            port =
                (port_no == vtss_state->port_count) ? VTSS_CHIP_PORT_CPU : VTSS_CHIP_PORT(port_no);
            REG_RD(QSYS_RES_STAT(port * VTSS_PRIOS + q + 0), &value);
            if (value > 0) {
                pr("API port %u (%u), ingress qu %u: Inuse:%u bytes, Maxuse:%u bytes\n", port_no,
                   port, q, wm_dec_bytes(QSYS_RES_STAT_INUSE_X(value)),
                   wm_dec_bytes(QSYS_RES_STAT_MAXUSE_X(value)));
            }
        }
    }

    VTSS_RC(vtss_lan966x_port_debug_qres(vtss_state, ss, FALSE));
    VTSS_RC(vtss_lan966x_port_debug_qres(vtss_state, ss, TRUE));

    return VTSS_RC_OK;
}

vtss_rc vtss_lan966x_port_debug_print(vtss_state_t                  *vtss_state,
                                      lmu_ss_t                      *ss,
                                      const vtss_debug_info_t *const info)
{
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_PORT, lan966x_debug_port, vtss_state, ss,
                                   info));
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_PORT_CNT, lan966x_debug_port_cnt, vtss_state,
                                   ss, info));
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_WM, lan966x_debug_wm, vtss_state, ss, info));
    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

vtss_rc vtss_lan966x_port_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    u32 port;

    switch (cmd) {
    case VTSS_INIT_CMD_CREATE: break;

    case VTSS_INIT_CMD_INIT:
        /* Clear port counters */
        for (port = 0; port <= VTSS_CHIP_PORTS; port++) {
            REG_WR(SYS_STAT_CFG, SYS_STAT_CFG_STAT_CLEAR_SHOT(0x7) | SYS_STAT_CFG_STAT_VIEW(port));
        }

        // Count QS drops at egress port
        REG_WRM_SET(QSYS_STAT_CFG, QSYS_STAT_CFG_DROP_COUNT_EGRESS(1));
        break;

    case VTSS_INIT_CMD_PORT_MAP: VTSS_RC(lan966x_port_buf_conf_set(vtss_state)); break;

    default:
        // Empty on purpose
        break;
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_ARCH_LAN966X */
