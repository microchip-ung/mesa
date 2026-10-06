// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <microchip/ethernet/phy/api.h>
#include <mepa_driver.h>
#include <mepa_utils.h>
#include "lan8x8x_registers_apb.h"
#include "lan8x8x_private.h"

/**********************************
 * Internal APIs
 *********************************/
static mepa_rc lan8x8x_tc10_reg_wr(mepa_device_t *const dev,
                                   mepa_regacc_apb_idx_t const apb_idx,
                                   uint32_t const apb_offset,
                                   uint8_t const mmd,
                                   uint16_t const mmd_offset,
                                   uint32_t const value)
{
    mepa_rc rc;

    if ((IS_LAN932X(dev->drv->id) == ONE) &&
        (apb_idx < MEPA_REGACC_APB_BASE_ADDR_IDX_MAX)) {
        rc = phy_apb_reg_wr(dev, apb_idx, APB_BYTE_OFST(apb_offset), value);
    } else {
        rc = phy_mmd_reg_wr(dev, mmd, mmd_offset, (uint16_t)value);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_reg_rd(mepa_device_t *const dev,
                                   mepa_regacc_apb_idx_t const apb_idx,
                                   uint32_t const apb_offset,
                                   uint8_t const mmd,
                                   uint16_t const mmd_offset,
                                   uint32_t *const value)
{
    mepa_rc rc;

    if ((IS_LAN932X(dev->drv->id) == ONE) &&
        (apb_idx < MEPA_REGACC_APB_BASE_ADDR_IDX_MAX)) {
        rc = phy_apb_reg_rd(dev, apb_idx, APB_BYTE_OFST(apb_offset), value);
    } else {
        uint16_t val = 0;

        rc = phy_mmd_reg_rd(dev, mmd, mmd_offset, &val);
        *value = val;
    }

    return rc;
}

// LAN8X8X Driver MEPA TC10 APIs
static mepa_rc lan8x8x_phy_tc10_set_sleep_support(struct mepa_device        *dev,
                                                  const mepa_bool_t         enable)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;
    uint32_t reg_data;
    mepa_rc rc;

    rc = lan8x8x_tc10_reg_rd(dev, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX,
                             T1_APB_1G_TOP_CTRL_TC10_EN_SLEEP_CAP,
                             MDIO_MMD_PMAPMD,
                             T1_TOP_TC10_ENABLE_SLEEP_CAP, &reg_data);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    if (enable) {
        reg_data |= T1_TOP_TC10_ENABLE_SLEEP_CAP_EN;
    } else {
        reg_data &= (~(T1_TOP_TC10_ENABLE_SLEEP_CAP_EN)) & GENMASK32(0, 16);
    }

    rc = lan8x8x_tc10_reg_wr(dev, MEPA_REGACC_APB_PORT_BASE_ADDR_IDX,
                             T1_APB_1G_TOP_CTRL_TC10_EN_SLEEP_CAP,
                             MDIO_MMD_PMAPMD,
                             T1_TOP_TC10_ENABLE_SLEEP_CAP, reg_data);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    data->tc10_cfg.sleep_enable = enable;

    return MEPA_RC_OK;
}

static mepa_rc lan8x8x_phy_tc10_get_sleep_support(struct mepa_device    *dev,
                                                  mepa_bool_t           *const enable)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;

    *enable = data->tc10_cfg.sleep_enable;

    return MEPA_RC_OK;
}

static mepa_rc lan8x8x_phy_tc10_set_wakeup_support(struct mepa_device               *dev,
                                                   const mepa_tc10_wakeup_mode_t    mode)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;
    uint16_t com_ctl0 = 0U;
    uint32_t port_ctl0;
    mepa_rc rc;

    if (IS_LAN932X(dev->drv->id) != ONE) {
        rc = phy_mmd_reg_rd(dev, MDIO_MMD_VEND1,
                            (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_CTL0),
                            &com_ctl0);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    rc = lan8x8x_tc10_reg_rd(dev, MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                             (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL0),
                             MDIO_MMD_VEND1,
                             (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL0),
                             &port_ctl0);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    switch (mode) {
    case MEPA_TC10_WAKEUP_DISABLE: {
        port_ctl0 &= (~(TC10_PORT_CTL0_WK_MDI_EN)) & GENMASK32(0, 16);
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_ctl0 &= (uint16_t)((~(TC10_COM_CTL0_WK_IN_EN)) & GENMASK32(0, 16));
        }
    }
    break;
    case MEPA_TC10_WAKEUP_WUP_ENABLE: {
        port_ctl0 |= TC10_PORT_CTL0_WK_MDI_EN;
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_ctl0 &= (uint16_t)((~(TC10_COM_CTL0_WK_IN_EN)) & GENMASK32(0, 16));
        }
    }
    break;
    case MEPA_TC10_WAKEUP_WAKEIN_ENABLE: {
        port_ctl0 &= (~(TC10_PORT_CTL0_WK_MDI_EN)) & GENMASK32(0, 16);
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_ctl0 |= TC10_COM_CTL0_WK_IN_EN;
        }
    }
    break;
    default: {
        port_ctl0 |= TC10_PORT_CTL0_WK_MDI_EN;
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_ctl0 |= TC10_COM_CTL0_WK_IN_EN;
        }
    }
    break;
    }

    if (IS_LAN932X(dev->drv->id) != ONE) {
        com_ctl0 |= TC10_COM_CTL0_LFO_EN;

        rc = phy_mmd_reg_wr(dev, MDIO_MMD_VEND1,
                            (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_CTL0),
                            com_ctl0);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    rc = lan8x8x_tc10_reg_wr(dev, MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                             (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL0),
                             MDIO_MMD_VEND1,
                             (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL0),
                             port_ctl0);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    data->tc10_cfg.wakeup_mode = mode;

    return MEPA_RC_OK;
}

static mepa_rc lan8x8x_phy_tc10_get_wakeup_support(struct mepa_device           *dev,
                                                   mepa_tc10_wakeup_mode_t      *const mode)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;

    *mode = data->tc10_cfg.wakeup_mode;

    return MEPA_RC_OK;
}

static mepa_rc lan8x8x_phy_tc10_set_wakeup_fwd_support(struct mepa_device                       *dev,
                                                       const mepa_tc10_wakeup_fwd_mode_t        mode)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;
    mepa_rc rc;
    uint16_t com_fwd_ctl0 = 0U;
    uint16_t com_fwd_ctl1 = 0U;
    uint32_t port_ctl0;
    uint32_t const wup_auto_fwd_en = (IS_LAN932X(dev->drv->id) == ONE) ?
                                     TC10_APB_PORT_CTL0_WUP_AUTO_FWD_EN :
                                     TC10_PORT_CTL0_WUP_AUTO_FWD_EN;

    if (IS_LAN932X(dev->drv->id) != ONE) {
        rc = phy_mmd_reg_rd(dev, MDIO_MMD_VEND1,
                            (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_FWD_CTL0),
                            &com_fwd_ctl0);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        rc = phy_mmd_reg_rd(dev, MDIO_MMD_VEND1,
                            (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_FWD_CTL1),
                            &com_fwd_ctl1);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    rc = lan8x8x_tc10_reg_rd(dev,
                             MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                             (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL0),
                             MDIO_MMD_VEND1,
                             (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL0),
                             &port_ctl0);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    switch (mode) {
    case MEPA_TC10_WAKEUP_FWD_DISABLE: {
        port_ctl0 &= (~(wup_auto_fwd_en) & GENMASK32(0, 16));
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_fwd_ctl0 &= (uint16_t)((~(TC10_COM_FWD_CTL0_WK_IN_AUTO_FWD_EN)) & GENMASK32(0, 16));
            com_fwd_ctl1 &= (uint16_t)((~(TC10_COM_FWD_CTL1_WK_OUT_AUTO_FWD_EN)) & GENMASK32(0, 16));
        }
    }
    break;
    case MEPA_TC10_WAKEUP_FWD_WUP_ENABLE: {
        port_ctl0 |= wup_auto_fwd_en;
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_fwd_ctl0 &= (uint16_t)((~(TC10_COM_FWD_CTL0_WK_IN_AUTO_FWD_EN)) & GENMASK32(0, 16));
            com_fwd_ctl1 &= (uint16_t)((~(TC10_COM_FWD_CTL1_WK_OUT_AUTO_FWD_EN)) & GENMASK32(0, 16));
        }
    }
    break;
    case MEPA_TC10_WAKEUP_FWD_WAKEOUT_ENABLE: {
        port_ctl0 &= (~(wup_auto_fwd_en) & GENMASK32(0, 16));
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_fwd_ctl0 |= TC10_COM_FWD_CTL0_WK_IN_AUTO_FWD_EN;
            com_fwd_ctl1 |= TC10_COM_FWD_CTL1_WK_OUT_AUTO_FWD_EN;
        }
    }
    break;
    default: {
        port_ctl0 |= wup_auto_fwd_en;
        if (IS_LAN932X(dev->drv->id) != ONE) {
            com_fwd_ctl0 |= TC10_COM_FWD_CTL0_WK_IN_AUTO_FWD_EN;
            com_fwd_ctl1 |= TC10_COM_FWD_CTL1_WK_OUT_AUTO_FWD_EN;
        }
    }
    break;
    }

    if (IS_LAN932X(dev->drv->id) != ONE) {
        rc = phy_mmd_reg_wr(dev, MDIO_MMD_VEND1,
                            (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_FWD_CTL0),
                            com_fwd_ctl0);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        rc = phy_mmd_reg_wr(dev, MDIO_MMD_VEND1,
                            (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_FWD_CTL1),
                            com_fwd_ctl1);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    rc = lan8x8x_tc10_reg_wr(dev,
                             MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                             (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL0),
                             MDIO_MMD_VEND1,
                             (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL0),
                             port_ctl0);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    data->tc10_cfg.wakeup_fwd_mode = mode;

    return MEPA_RC_OK;
}

static mepa_rc lan8x8x_phy_tc10_get_wakeup_fwd_support(struct mepa_device              *dev,
                                                       mepa_tc10_wakeup_fwd_mode_t     *const mode)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;

    *mode = data->tc10_cfg.wakeup_fwd_mode;

    return MEPA_RC_OK;
}

static mepa_rc lan8x8x_phy_tc10_send_sleep_request(struct mepa_device *dev,
                                                   const mepa_tc10_sleep_request_t req)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;
    mepa_rc rc = MEPA_RC_ERR_KR_CONF_NOT_SUPPORTED;
    uint32_t const sleep_auto_abort = (IS_LAN932X(dev->drv->id) == ONE) ?
                                      TC10_APB_PORT_CTL0_SLEEP_AUTO_ABORT :
                                      TC10_PORT_CTL0_SLEEP_AUTO_ABORT;

    if ((data->tc10_cfg.sleep_enable == PHY_TRUE) &&
        (data->conf.admin.enable == PHY_TRUE)) {
        uint32_t port_ctl3, port_ctl0;

        rc = lan8x8x_tc10_reg_rd(dev,
                                 MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                                 (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL0),
                                 MDIO_MMD_VEND1,
                                 (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL0),
                                 &port_ctl0);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        rc = lan8x8x_tc10_reg_rd(dev,
                                 MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                                 (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL3),
                                 MDIO_MMD_VEND1,
                                 (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL3),
                                 &port_ctl3);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        if (req == MEPA_TC10_LPS) {
            port_ctl3 |= TC10_PORT_CTL3_SLEEP_REQ;
        } else if ((req == MEPA_TC10_SLEEP_ABORT) ||
                   (req == MEPA_TC10_SLEEP_REJECT)) {
            port_ctl0 |= sleep_auto_abort;
            port_ctl3 |= TC10_PORT_CTL3_SLEEP_ABORT_REQ;
        } else if (req == MEPA_TC10_ABORT_CLEAR) {
            port_ctl0 &= ~sleep_auto_abort;
            port_ctl3 &= ~TC10_PORT_CTL3_SLEEP_ABORT_REQ;
        } else {
            return MEPA_RC_ERR_PARM;
        }

        rc = lan8x8x_tc10_reg_wr(dev,
                                 MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                                 (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL0),
                                 MDIO_MMD_VEND1,
                                 (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL0),
                                 port_ctl0);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        rc = lan8x8x_tc10_reg_wr(dev,
                                 MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                                 (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL3),
                                 MDIO_MMD_VEND1,
                                 (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL3),
                                 port_ctl3);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    return rc;
}

static mepa_rc lan8x8x_phy_tc10_send_wake_request(struct mepa_device *dev)
{
    mepa_rc rc = MEPA_RC_ERR_KR_CONF_NOT_SUPPORTED;
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;
    uint32_t reg_data;

    //WUP feature enabled & admin is enabled
    if ((data->conf.admin.enable == PHY_TRUE) &&
        ((data->tc10_cfg.wakeup_mode == MEPA_TC10_WAKEUP_WUP_ENABLE) ||
         (data->tc10_cfg.wakeup_mode == MEPA_TC10_WAKEUP_WUP_WAKEIN_ENABLE))) {
        rc = lan8x8x_tc10_reg_rd(dev,
                                 MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                                 (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL3),
                                 MDIO_MMD_VEND1,
                                 (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL3),
                                 &reg_data);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        reg_data |= TC10_PORT_CTL3_WAKE_REQ;

        rc = lan8x8x_tc10_reg_wr(dev,
                                 MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                                 (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_CTL3),
                                 MDIO_MMD_VEND1,
                                 (uint16_t)(data->tc10_cfg.port_offset + TC10_PORT_CTL3),
                                 reg_data);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    return rc;
}

static mepa_rc lan8x8x_phy_tc10_get_state_priv(struct mepa_device     *dev,
                                               mepa_tc10_state_t      *const state,
                                               uint16_t               *const indication)
{
    lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;
    uint32_t sts;
    uint16_t mask;
    mepa_rc rc;

    rc = lan8x8x_tc10_reg_rd(dev,
                             MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                             (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_INT_STS),
                             MDIO_MMD_VEND1,
                             (uint16_t)(data->tc10_cfg.port_offset +
                                        TC10_PORT_INT_STS), &sts);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    if (sts == DEF_MASK) {
        return MEPA_RC_INV_STATE;
    }

    rc = lan8x8x_tc10_reg_wr(dev,
                             MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,
                             (uint32_t)(data->tc10_cfg.port_offset + T1_APB_TC10_WKP_PORT_INT_STS),
                             MDIO_MMD_VEND1,
                             (uint16_t)(data->tc10_cfg.port_offset +
                                        TC10_PORT_INT_STS), sts);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    mask = (TC10_PORT_INT_RCV_LPS |
            TC10_PORT_INT_WAKE |
            TC10_PORT_INT_WUR_RECEIVED);

    *indication = (uint16_t)(sts & mask);

    *state = MEPA_TC10_NORMAL;

    if ((sts & TC10_PORT_INT_DIS_ENTERED) != ZERO) {
        *state = MEPA_TC10_START;
    } else if ((sts & TC10_PORT_INT_SLEEP_ENTERED) != ZERO) {
        *state = MEPA_TC10_SLEEP;
    } else if ((sts & TC10_PORT_INT_SLEEP_FAIL) != ZERO) {
        *state = MEPA_TC10_SLEEP_FAIL;
    } else {
        /* misra_c_2023_rule_15_7_violation */
    }

    return rc;
}

/**********************************
 * Internal APIs must be above this
 *********************************/

/**********************************
 * External driver callbacks
 *********************************/
// LAN8X8X Driver MEPA TC10 APIs
static mepa_rc lan8x8x_tc10_set_sleep_support(struct mepa_device        *dev,
                                              const mepa_bool_t         enable)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_set_sleep_support(dev, enable);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_get_sleep_support(struct mepa_device    *dev,
                                              mepa_bool_t           *const enable)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if ((dev != NULL) && (enable != NULL)) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_get_sleep_support(dev, enable);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_set_wakeup_support(struct mepa_device               *dev,
                                               const mepa_tc10_wakeup_mode_t    mode)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_set_wakeup_support(dev, mode);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_get_wakeup_support(struct mepa_device           *dev,
                                               mepa_tc10_wakeup_mode_t      *const mode)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if ((dev != NULL) && (mode != NULL)) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_get_wakeup_support(dev, mode);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_set_wakeup_fwd_support(struct mepa_device                       *dev,
                                                   const mepa_tc10_wakeup_fwd_mode_t        mode)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_set_wakeup_fwd_support(dev, mode);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_get_wakeup_fwd_support(struct mepa_device              *dev,
                                                   mepa_tc10_wakeup_fwd_mode_t     *const mode)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if ((dev != NULL) && (mode != NULL)) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_get_wakeup_fwd_support(dev, mode);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_send_sleep_request(struct mepa_device *dev,
                                               const mepa_tc10_sleep_request_t req)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_send_sleep_request(dev, req);
        MEPA_EXIT(dev);
    }
    return rc;
}

static mepa_rc lan8x8x_tc10_get_state(struct mepa_device        *dev,
                                      mepa_tc10_state_t         *const state,
                                      uint16_t                  *const indication)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if ((dev != NULL) && (state != NULL)) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_get_state_priv(dev, state, indication);
        MEPA_EXIT(dev);
    }

    return rc;
}

static mepa_rc lan8x8x_tc10_send_wake_request(struct mepa_device *dev)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL) {
        MEPA_ENTER(dev);
        rc = lan8x8x_phy_tc10_send_wake_request(dev);
        MEPA_EXIT(dev);
    }

    return rc;
}

mepa_rc lan8x8x_phy_tc10_set_config(struct mepa_device *dev, lan8x8x_tc10_data_t *cfg)
{
    mepa_rc rc;

    if (IS_LAN932X(dev->drv->id) != ONE) {
        lan8x8x_data_t *data = (lan8x8x_data_t *)dev->data;

        rc = phy_mmd_reg_modify(dev, MDIO_MMD_VEND1,
                                (uint32_t)(data->tc10_cfg.com_offset + TC10_COM_CTL0),
                                TC10_COM_CTL0_M, TC10_COM_CTL0_VAL);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
    }

    rc = lan8x8x_phy_tc10_set_sleep_support(dev, cfg->sleep_enable);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = lan8x8x_phy_tc10_set_wakeup_support(dev, cfg->wakeup_mode);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = lan8x8x_phy_tc10_set_wakeup_fwd_support(dev, cfg->wakeup_fwd_mode);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    return MEPA_RC_OK;
}

// Pin polarity and mode are not supported in lan8x8x
mepa_tc10_driver_t lan8x8x_tc10_drivers = {
    .mepa_driver_tc10_set_sleep_support           = &lan8x8x_tc10_set_sleep_support,
    .mepa_driver_tc10_get_sleep_support           = &lan8x8x_tc10_get_sleep_support,
    .mepa_driver_tc10_set_wakeup_support          = &lan8x8x_tc10_set_wakeup_support,
    .mepa_driver_tc10_get_wakeup_support          = &lan8x8x_tc10_get_wakeup_support,
    .mepa_driver_tc10_set_wakeup_fwd_support      = &lan8x8x_tc10_set_wakeup_fwd_support,
    .mepa_driver_tc10_get_wakeup_fwd_support      = &lan8x8x_tc10_get_wakeup_fwd_support,
    .mepa_driver_tc10_send_sleep_request          = &lan8x8x_tc10_send_sleep_request,
    .mepa_driver_tc10_get_state                   = &lan8x8x_tc10_get_state,
    .mepa_driver_tc10_send_wake_request           = &lan8x8x_tc10_send_wake_request,
};
