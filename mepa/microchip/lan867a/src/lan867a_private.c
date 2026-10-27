// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <string.h>
#include <stdbool.h>

#include <mepa_driver.h>
#include <lan867a_registers.h>
#include <lan8679_registers.h>
#include <lan867a_private.h>

// Private APIs
mepa_rc lan867a_miim_reg_read(mepa_device_t *const dev, uint8_t const addr, uint16_t *const value)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev->callout->apb_read != NULL) {
        uint32_t val;

        rc = dev->callout->apb_read(dev->callout_ctx, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX, APB_PHY_STDR_OFST(addr), &val);
        *value = val;

        return rc;
    }

    if (dev->callout->miim_read != NULL) {
        rc = dev->callout->miim_read(dev->callout_ctx, addr, value);
    }

    return rc;
}

mepa_rc lan867a_miim_reg_write(mepa_device_t *const dev, uint8_t const addr, uint16_t const value)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev->callout->apb_write != NULL) {
        uint32_t val = value;

        rc = dev->callout->apb_write(dev->callout_ctx, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX, APB_PHY_STDR_OFST(addr), val);
        return rc;
    }

    if (dev->callout->miim_write != NULL) {
        rc = dev->callout->miim_write(dev->callout_ctx, addr, value);
    }

    return rc;
}

static mepa_rc lan867a_miim_reg_rmw(mepa_device_t *const dev, uint8_t const addr, uint16_t const mask, uint16_t const value)
{
    mepa_rc rc;
    uint16_t val;

    MEPA_RC_GOTO(rc, lan867a_miim_reg_read(dev, addr, &val));
    val = ((val & ~mask) | value);
    rc = lan867a_miim_reg_write(dev, addr, val);

error:
    return rc;
}

mepa_rc lan867a_mmd_reg_read(mepa_device_t *const dev, uint8_t const devaddr, uint16_t const addr, uint16_t *const value)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev->callout->apb_read != NULL) {
        uint32_t val;

        rc = dev->callout->apb_read(dev->callout_ctx, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX, APB_MMD_OFST(devaddr, addr), &val);
        *value = val;

        return rc;
    }

    if ((dev->callout->miim_read != NULL) && (dev->callout->miim_write != NULL)) {
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDCTRL_REG, (MMDCTRL_ADDRESS | devaddr)));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDAD_REG, addr));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDCTRL_REG, (MMDCTRL_NO_POST_INC | devaddr)));
        rc = dev->callout->miim_read(dev->callout_ctx, LAN867A_MMDAD_REG, value);
    } else {
        // misra_c_2023_rule_15_6_violation
        // taken care by > rc = MEPA_RC_ERROR;
    }

error:
    return rc;
}

mepa_rc lan867a_mmd_reg_write(mepa_device_t *const dev, uint8_t const devaddr, uint16_t const addr, uint16_t const value)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev->callout->apb_write != NULL) {
        uint32_t val = value;

        rc = dev->callout->apb_write(dev->callout_ctx, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX, APB_MMD_OFST(devaddr, addr), val);
        return rc;
    }

    if ((dev->callout->miim_read != NULL) && (dev->callout->miim_write != NULL)) {
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDCTRL_REG, (MMDCTRL_ADDRESS | devaddr)));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDAD_REG, addr));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDCTRL_REG, (MMDCTRL_NO_POST_INC | devaddr)));
        rc = dev->callout->miim_write(dev->callout_ctx, LAN867A_MMDAD_REG, value);
    } else {
        // misra_c_2023_rule_15_6_violation
        // taken care by > rc = MEPA_RC_ERROR;
    }

error:
    return rc;
}

mepa_rc lan867a_xrcv_clause22_read(struct mepa_device *dev, uint32_t address, uint16_t *const value)
{
    return lan867a_mmd_reg_read(dev, PHY_VENDOR, XRCV_OFST(address), value);
}

mepa_rc lan867a_xrcv_clause22_write(struct mepa_device *dev, uint32_t address, uint16_t const value)
{
    return lan867a_mmd_reg_write(dev, PHY_VENDOR, XRCV_OFST(address), value);
}

mepa_rc lan867a_xrcv_clause22_rmw(struct mepa_device *dev, uint32_t address, uint16_t const mask, uint16_t const value)
{
    mepa_rc rc;
    uint16_t val;

    MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, XRCV_OFST(address), &val));
    val = ((val & ~mask) | value);
    rc = lan867a_mmd_reg_write(dev, PHY_VENDOR, XRCV_OFST(address), val);

error:
    return rc;
}

mepa_rc lan867a_phy_conf_set(mepa_device_t *dev, const mepa_conf_t *config)
{
    mepa_rc rc;
    uint16_t bmcr, val;
    phy_data_t *data = (phy_data_t *) dev->data;

    if ((config->fdx == true) || (config->speed != MESA_SPEED_10M)) {
        return MEPA_RC_ERR_PARM;
    }

    MEPA_RC_GOTO(rc, lan867a_miim_reg_read(dev, LAN867A_BASIC_CONTROL_REG, &bmcr));

    if (config->admin.enable) {
        bmcr = (bmcr & ((uint16_t)(~LAN867A_BASIC_CONTROL_POWER_DOWN)));
    } else {
        bmcr = (bmcr | ((uint16_t)LAN867A_BASIC_CONTROL_POWER_DOWN));
    }

    MEPA_RC_GOTO(rc, lan867a_miim_reg_write(dev, LAN867A_BASIC_CONTROL_REG, bmcr));

    data->conf.admin.enable = config->admin.enable;

    if (!data->t1s_cfg.plca_cfg.plca_enable) {
        val = (data->conf.admin.enable ? LAN867A_LINK_STATUS_CTRL_FW_LINK : 0U);
        MEPA_RC_GOTO(rc, lan867a_miim_reg_rmw(dev, LAN867A_LINK_STATUS_CTRL_REG, LAN867A_LINK_STATUS_CTRL_FW_LINK, val));
    }

error:
    return rc;
}

mepa_rc lan867a_get_link_status(mepa_device_t *const dev, mepa_status_t *const status)
{
    mepa_rc rc;
    uint16_t bmsr;
    phy_data_t *data = (phy_data_t *)dev->data;

    MEPA_RC_GOTO(rc, lan867a_miim_reg_read(dev, LAN867A_BASIC_STATUS_REG, &bmsr));

    status->link = ((bmsr & BIT(2)) != 0U) ? true : false;

    status->speed = MESA_SPEED_10M;
    status->fdx = false;

    if (data->t1s_cfg.plca_cfg.plca_enable && data->t1s_cfg.plca_cfg.node_id == 0U) {
        status->link = (data->conf.admin.enable ? true : false);
    }

error:
    return rc;
}

mepa_rc lan867a_phy_t1s_set_plca_config(struct mepa_device *dev,
                                        const mepa_t1s_plca_cfg_t cfg)
{
    mepa_rc rc;
    uint16_t val;
    phy_data_t *data = (phy_data_t *)dev->data;

    val = (data->t1s_cfg.plca_cfg.plca_enable ? PLCA_CONTROL_0_PLCA_ENABLE : 0x0);
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_CONTROL_0_REG, val));

    val = (PLCA_CONTROL_1_NODE_COUNT(data->t1s_cfg.plca_cfg.node_count) | data->t1s_cfg.plca_cfg.node_id);
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_CONTROL_1_REG, val));

    val = data->t1s_cfg.plca_cfg.tx_oppr_timer;
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_TO_TIMER_REG, val));

    val = (PLCA_BURST_MODE_MAC_BC(data->t1s_cfg.plca_cfg.max_burst_cnt) | data->t1s_cfg.plca_cfg.burst_timer);
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_BURST_MODE_REG, val));

    if (data->t1s_cfg.plca_cfg.plca_enable) {
        val = LAN867A_LINK_STATUS_CTRL_SRC_PKT;
    } else {
        (val = LAN867A_LINK_STATUS_CTRL_SRC_SEM | LAN867A_LINK_STATUS_CTRL_FW_LINK);
    }
    MEPA_RC_GOTO(rc, lan867a_miim_reg_rmw(dev, LAN867A_LINK_STATUS_CTRL_REG,
                                            (LAN867A_LINK_STATUS_CTRL_SRC | LAN867A_LINK_STATUS_CTRL_FW_LINK), val));

    (void)memcpy(&data->t1s_cfg.plca_cfg, &cfg, sizeof(mepa_t1s_plca_cfg_t));

error:
    return rc;
}

mepa_rc lan867a_phy_loopback_set(mepa_device_t *dev, const mepa_loopback_t *loopback)
{
    mepa_rc rc;
    phy_data_t *data = (phy_data_t *)dev->data;

    if (loopback->far_end_ena || loopback->connector_ena || loopback->mac_serdes_input_ena ||
        loopback->mac_serdes_facility_ena || loopback->mac_serdes_equip_ena || loopback->media_serdes_input_ena ||
        loopback->media_serdes_facility_ena || loopback->media_serdes_equip_ena || loopback->qsgmii_pcs_tbi_ena ||
        loopback->qsgmii_pcs_gmii_ena || loopback->qsgmii_serdes_ena)
    {
        return MEPA_RC_ERROR;
    }

    if (loopback->near_end_ena) {
        MEPA_RC_GOTO(rc, lan867a_miim_reg_rmw(dev, LAN867A_BASIC_CONTROL_REG, LAN867A_BASIC_CONTROL_LOOBPACK,
                                                LAN867A_BASIC_CONTROL_LOOBPACK));
        data->loopback.near_end_ena = true;
    } else {
        MEPA_RC_GOTO(rc, lan867a_miim_reg_rmw(dev, LAN867A_BASIC_CONTROL_REG, LAN867A_BASIC_CONTROL_LOOBPACK, 0));
        data->loopback.near_end_ena = false;
    }

error:
    return rc;
}

mepa_rc lan867a_phy_sqi_read(mepa_device_t *dev, uint32_t *const value)
{
    mepa_rc rc;
    mepa_status_t link;
    uint16_t val, count = 0;
    phy_data_t *data = (phy_data_t *)dev->data;

    if (value == NULL) {
        return MEPA_RC_ERR_PARM;
    }

    MEPA_RC_GOTO(rc, lan867a_get_link_status(dev, &link));

    if (!data->conf.admin.enable || !link.link) {
        return MEPA_RC_ERROR;
    }

    MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_OASQI_JITTER_CONTROL0_REG, &val));

    val &= ~(LAN867A_SQI_STATISTIC_EN | LAN867A_SQI_STATISTIC_AUTO_MODE | LAN867A_SQI_STATISTIC_AUTO);
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_OASQI_JITTER_CONTROL0_REG, val));

    val |= LAN867A_SQI_STATISTIC_AUTO_MODE;
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_OASQI_JITTER_CONTROL0_REG, val));

    val |= LAN867A_SQI_STATISTIC_AUTO;
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_OASQI_JITTER_CONTROL0_REG, val));

    val |= LAN867A_SQI_STATISTIC_EN;
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_OASQI_JITTER_CONTROL0_REG, val));

    /* Wait for SQI measurement to complete by polling DCQ_SQI_PLUS_UPDATE */
    do {
        MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_DCQ_SQI_PLUS_REG, &val));
        if ((val & LAN867A_DCQ_SQI_PLUS_UPDATE) != 0) {
            break;
        }
        MEPA_MSLEEP(10);
    } while (++count < 100U);

    if (count >= 100U) {
        T_D(MEPA_TRACE_GRP_GEN, "SQI: timeout waiting for update");
        return MEPA_RC_ERROR;
    }

    MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_DCQ_SQI_REG, &val));

    *value = LAN867A_DCQ_SQI_VALUE(val);

error:
    return rc;
}

static mepa_rc lan867a_xrcv_cable_diag_config1(mepa_device_t *dev)
{
    mepa_rc rc;

    /* Keep bit 15, set bits 14:0 to 0x6000 */
    MEPA_RC_GOTO(rc, lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_ANALOG_SET_7_REG, 0x7FFFU, 0x6000U));

    /* txd_init_ph = 2 in XCVR_CTRL_STS (bits 13:11) */
    MEPA_RC_GOTO(rc, lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_CTRL_STS_REG, 0x3800U, (2 << 11U)));

    /* ed_seld = 2 in XCVR_ANALOG_SET_4 (bits 14:13) */
    MEPA_RC_GOTO(rc, lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_ANALOG_SET_4_REG, 0x6000U, (2 << 13U)));

    /* sig_det_idad_tx = 2 in XCVR_ANALOG_SET_2 (bits 1:0) */
    MEPA_RC_GOTO(rc, lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_ANALOG_SET_2_REG, 0x0003U, 0x0002U));

    /* thld_default_1 = 46 in XCVR_ANALOG_SET_6 (bits 5:0) */
    rc = lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_ANALOG_SET_6_REG, 0x003FU, 46U);

error:
    return rc;
}

static mepa_rc lan867a_xrcv_cable_diag_config2(mepa_device_t *dev)
{
    mepa_rc rc;

    /* Configure sig_det_idad_tx = 0 in XCVR_ANALOG_SET_2 (bits 1:0) */
    MEPA_RC_GOTO(rc, lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_ANALOG_SET_2_REG, LAN8679_SIG_DET_IDAD_TX_MASK, 0U));

    /* Configure thld_default_1 = 56 in XCVR_ANALOG_SET_6 (bits 5:0) */
    rc = lan867a_xrcv_clause22_rmw(dev, LAN8679_XCVR_ANALOG_SET_6_REG, LAN8679_THLD_DEFAULT_1_MASK, (56 & LAN8679_THLD_DEFAULT_1_MASK));

error:
    return rc;
}

static mepa_rc lan867a_phy_diags_result_update(mepa_device_t *dev)
{
    mepa_rc rc;
    uint16_t val;
    mepa_status_t link;
    phy_data_t *data = (phy_data_t *)dev->data;
    mepa_cable_diag_result_t *result = &data->cdiags_result;

    MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_HDD_REG, &val));

    MEPA_RC_GOTO(rc, lan867a_get_link_status(dev, &link));

    result->link = link.link;

    /* Extract short/open status */
    switch (LAN867A_HDD_SHORT_OPEN_ST(val)) {
        case LAN867A_HDD_STATUS_OK:
            result->status[0] = MEPA_CABLE_DIAG_STATUS_OK;
            break;

        case LAN867A_HDD_STATUS_OPEN:
            result->status[0] = MEPA_CABLE_DIAG_STATUS_OPEN;
            break;

        case LAN867A_HDD_STATUS_SHORT:
            result->status[0] = MEPA_CABLE_DIAG_STATUS_SHORT;
            break;

        case LAN867A_HDD_STATUS_UNKNOWN:
        default:
            result->status[0] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
            break;
    }

    /* Length not available mark as '0' */
    result->length[0] = 0;

    /* T1S is single pair, mark other pairs as not available */
    result->status[1] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    result->status[2] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    result->status[3] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;

error:
    return rc;
}

mepa_rc lan867a_phy_cable_diag_stop_async(mepa_device_t *dev)
{
    phy_data_t *data = (phy_data_t *)dev->data;

    data->cdiags_state = LAN867A_CDIAGS_IDLE;
    data->cdiags_pcnt = 0U;

    return lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_HDD_REG, 0U);
}

mepa_rc lan867a_phy_cable_diag_poll(mepa_device_t *dev)
{
    mepa_rc rc;
    uint16_t val;
    phy_data_t *data = (phy_data_t *)dev->data;

    switch(data->cdiags_state) {
        case LAN867A_CDIAGS_INIT:
            MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_HDD_REG, &val));
            // Check for HDD Ready
            if ((val & LAN867A_HDD_READY) != 0U) {
                // XRCV config phase 1
                MEPA_RC_GOTO(rc, lan867a_xrcv_cable_diag_config1(dev));
                // Start Phase1 Diags
                val |= LAN867A_HDD_START_CTRL;
                MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_HDD_REG, val));
                // Switch State
                data->cdiags_pcnt = 0U;
                data->cdiags_state = LAN867A_CDIAGS_START;
            }
            break;
        case LAN867A_CDIAGS_START:
            MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_HDD_REG, &val));
            /* Check progress */
            if ((val & LAN867A_HDD_START_CTRL) == 0U) {
                /* Check VALID is not set */
                if ((val & LAN867A_HDD_VALID) != 0U) {
                    rc = MEPA_RC_ERROR;
                    goto error;
                }
                // XRCV config phase 2
                MEPA_RC_GOTO(rc, lan867a_xrcv_cable_diag_config2(dev));
                // Start Phase2 Diags
                val |= LAN867A_HDD_START_CTRL;
                rc = lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_HDD_REG, val);
                // Switch State
                data->cdiags_pcnt = 0U;
                data->cdiags_state = LAN867A_CDIAGS_RESULT;
            }
            break;
        case LAN867A_CDIAGS_RESULT:
            MEPA_RC_GOTO(rc, lan867a_mmd_reg_read(dev, PHY_VENDOR, LAN867A_HDD_REG, &val));
            /* Check progress */
            if ((val & LAN867A_HDD_START_CTRL) == 0U) {
                /* Check VALID is set */
                if ((val & LAN867A_HDD_VALID) == 0U) {
                    rc = MEPA_RC_ERROR;
                    goto error;
                }
                MEPA_RC_GOTO(rc, lan867a_phy_diags_result_update(dev));
                return lan867a_phy_cable_diag_stop_async(dev);
            }
            break;
        default:
            return MEPA_RC_OK;
    }

    if (++data->cdiags_pcnt > 100U) {
        rc = MEPA_RC_ERROR;
        goto error;
    }
    return MEPA_RC_OK;

error:
    data->cdiags_result.status[0] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    (void)lan867a_phy_cable_diag_stop_async(dev);
    return rc;
}

mepa_rc lan867a_phy_cable_diag_start(mepa_device_t *dev, int32_t mode, mepa_bool_t async)
{
    mepa_rc rc;
    mepa_status_t link;
    uint16_t val;
    phy_data_t *data = (phy_data_t *)dev->data;

    MEPA_RC_GOTO(rc, lan867a_get_link_status(dev, &link));

    if (link.link) {
        T_W(MEPA_TRACE_GRP_GEN, "Link is up, Cable diagnostics can't be performed.");
        return MEPA_RC_ERROR;
    }

    memset(&data->cdiags_result, 0, sizeof(mepa_cable_diag_result_t));

    data->cdiags_result.link = link.link;
    data->cdiags_result.status[0] = MEPA_CABLE_DIAG_STATUS_RUNNING;
    data->cdiags_result.status[1] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    data->cdiags_result.status[2] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    data->cdiags_result.status[3] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;

    /* Clear first to start fresh */
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_HDD_REG, 0));

    /* Start HDD */
    val = LAN867A_HDD_CTRL;
    MEPA_RC_GOTO(rc, lan867a_mmd_reg_write(dev, PHY_VENDOR, LAN867A_HDD_REG, val));

    data->cdiags_state = LAN867A_CDIAGS_INIT;
    data->cdiags_pcnt = 0U;

    if (async) {
        return MEPA_RC_OK;
    }

    /* Wait for Diags Complete */
    do {
        MEPA_RC_GOTO(rc, lan867a_phy_cable_diag_poll(dev));
        MEPA_MSLEEP(1);
    } while (data->cdiags_state != LAN867A_CDIAGS_IDLE);

error:
    return rc;
}

mepa_rc lan867a_phy_cable_diag_get(mepa_device_t *dev, mepa_cable_diag_result_t *result)
{
    phy_data_t *data = (phy_data_t *)dev->data;

    memcpy(result, &data->cdiags_result, sizeof(mepa_cable_diag_result_t));

    return MEPA_RC_OK;
}
