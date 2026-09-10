// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <string.h>
#include <stdbool.h>

#include <mepa_driver.h>
#include <lan866x_registers.h>
#include <lan866x_private.h>

// Private APIs
mepa_rc lan866x_miim_reg_read(mepa_device_t *const dev, uint8_t const addr, uint16_t *const value)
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

mepa_rc lan866x_miim_reg_write(mepa_device_t *const dev, uint8_t const addr, uint16_t const value)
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

mepa_rc lan866x_mmd_reg_read(mepa_device_t *const dev, uint8_t const devaddr, uint16_t const addr, uint16_t *const value)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev->callout->apb_read != NULL) {
        uint32_t val;

        rc = dev->callout->apb_read(dev->callout_ctx, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX, APB_MMD_OFST(devaddr, addr), &val);
        *value = val;

        return rc;
    }

    if ((dev->callout->miim_read != NULL) && (dev->callout->miim_write != NULL)) {
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDCTRL_REG, (MMDCTRL_ADDRESS | devaddr)));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDAD_REG, addr));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDCTRL_REG, (MMDCTRL_NO_POST_INC | devaddr)));
        rc = dev->callout->miim_read(dev->callout_ctx, LAN866X_MMDAD_REG, value);
    } else {
        // misra_c_2023_rule_15_6_violation
        // taken care by > rc = MEPA_RC_ERROR;
    }

error:
    return rc;
}

mepa_rc lan866x_mmd_reg_write(mepa_device_t *const dev, uint8_t const devaddr, uint16_t const addr, uint16_t const value)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev->callout->apb_write != NULL) {
        uint32_t val = value;

        rc = dev->callout->apb_write(dev->callout_ctx, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX, APB_MMD_OFST(devaddr, addr), val);
        return rc;
    }

    if ((dev->callout->miim_read != NULL) && (dev->callout->miim_write != NULL)) {
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDCTRL_REG, (MMDCTRL_ADDRESS | devaddr)));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDAD_REG, addr));
        MEPA_RC_GOTO(rc, dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDCTRL_REG, (MMDCTRL_NO_POST_INC | devaddr)));
        rc = dev->callout->miim_write(dev->callout_ctx, LAN866X_MMDAD_REG, value);
    } else {
        // misra_c_2023_rule_15_6_violation
        // taken care by > rc = MEPA_RC_ERROR;
    }

error:
    return rc;
}

mepa_rc lan866x_phy_conf_set(mepa_device_t *dev, const mepa_conf_t *config)
{
    mepa_rc rc;
    uint16_t bmcr;
    phy_data_t *data = (phy_data_t *) dev->data;

    if ((config->fdx == true) || (config->speed != MESA_SPEED_10M)) {
        return MEPA_RC_ERR_PARM;
    }

    MEPA_RC_GOTO(rc, lan866x_miim_reg_read(dev, LAN866X_BASIC_CONTROL_REG, &bmcr));

    if (config->admin.enable) {
        bmcr = (bmcr & ((uint16_t)(~LAN866X_BASIC_CONTROL_POWER_DOWN)));
    } else {
        bmcr = (bmcr | ((uint16_t)LAN866X_BASIC_CONTROL_POWER_DOWN));
    }

    MEPA_RC_GOTO(rc, lan866x_miim_reg_write(dev, LAN866X_BASIC_CONTROL_REG, bmcr));

    data->conf.admin.enable = config->admin.enable;

error:
    return rc;
}

mepa_rc lan866x_get_link_status(mepa_device_t *const dev, mepa_status_t *const status)
{
    mepa_rc rc;
    uint16_t bmsr;

    MEPA_RC_GOTO(rc, lan866x_miim_reg_read(dev, LAN866X_BASIC_STATUS_REG, &bmsr));

    status->link = ((bmsr & BIT(2)) != 0U) ? true : false;

    status->speed = MESA_SPEED_10M;
    status->fdx = false;

error:
    return rc;
}

mepa_rc lan866x_phy_t1s_set_plca_config(struct mepa_device *dev,
                                        const mepa_t1s_plca_cfg_t cfg)
{
    mepa_rc rc;
    uint16_t val;
    phy_data_t *data = (phy_data_t *)dev->data;

    val = (data->t1s_cfg.plca_cfg.plca_enable ? PLCA_CONTROL_0_PLCA_ENABLE : 0x0);
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_CONTROL_0_REG, val));

    val = (PLCA_CONTROL_1_NODE_COUNT(data->t1s_cfg.plca_cfg.node_count) | data->t1s_cfg.plca_cfg.node_id);
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_CONTROL_1_REG, val));

    val = data->t1s_cfg.plca_cfg.tx_oppr_timer;
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_TO_TIMER_REG, val));

    val = (PLCA_BURST_MODE_MAC_BC(data->t1s_cfg.plca_cfg.max_burst_cnt) | data->t1s_cfg.plca_cfg.burst_timer);
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, PHY_VENDOR_PLCA_BURST_MODE_REG, val));

    (void)memcpy(&data->t1s_cfg.plca_cfg, &cfg, sizeof(mepa_t1s_plca_cfg_t));

error:
    return rc;
}

mepa_rc lan866x_phy_sqi_read(mepa_device_t *dev, uint32_t *const value)
{
    mepa_rc rc;
    mepa_status_t link;
    uint16_t val, count = 0;
    phy_data_t *data = (phy_data_t *)dev->data;

    if (value == NULL) {
        return MEPA_RC_ERR_PARM;
    }

    MEPA_RC_GOTO(rc, lan866x_get_link_status(dev, &link));

    if (!data->conf.admin.enable || !link.link) {
        return MEPA_RC_ERROR;
    }

    MEPA_RC_GOTO(rc, lan866x_mmd_reg_read(dev, PHY_VENDOR, LAN866X_OASQI_JITTER_CONTROL0_REG, &val));

    val &= ~(LAN866X_SQI_STATISTIC_EN | LAN866X_SQI_STATISTIC_AUTO_MODE | LAN866X_SQI_STATISTIC_AUTO);
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, LAN866X_OASQI_JITTER_CONTROL0_REG, val));

    val |= LAN866X_SQI_STATISTIC_AUTO_MODE;
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, LAN866X_OASQI_JITTER_CONTROL0_REG, val));

    val |= LAN866X_SQI_STATISTIC_AUTO;
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, LAN866X_OASQI_JITTER_CONTROL0_REG, val));

    val |= LAN866X_SQI_STATISTIC_EN;
    MEPA_RC_GOTO(rc, lan866x_mmd_reg_write(dev, PHY_VENDOR, LAN866X_OASQI_JITTER_CONTROL0_REG, val));

    /* Wait for SQI measurement to complete by polling DCQ_SQI_PLUS_UPDATE */
    do {
        MEPA_RC_GOTO(rc, lan866x_mmd_reg_read(dev, PHY_VENDOR, LAN866X_DCQ_SQI_PLUS_REG, &val));
        if ((val & LAN866X_DCQ_SQI_PLUS_UPDATE) != 0) {
            break;
        }
        MEPA_MSLEEP(10);
    } while (++count < 100U);

    if (count >= 100U) {
        T_D(MEPA_TRACE_GRP_GEN, "SQI: timeout waiting for update");
        return MEPA_RC_ERROR;
    }

    MEPA_RC_GOTO(rc, lan866x_mmd_reg_read(dev, PHY_VENDOR, LAN866X_DCQ_SQI_REG, &val));

    *value = LAN866X_DCQ_SQI_VALUE(val);

error:
    return rc;
}
