// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdbool.h>

#include <microchip/ethernet/phy/api.h>
#include <mepa_driver.h>
#include <mepa_ts_driver.h>

#include "ksz9031_private.h"
#include <phy_lib.h>

#define KSZ9031_PHY_CHIPID 0x00221622U
#define KSZ9131_PHY_CHIPID 0x00221642U
#define KSZ8061_PHY_CHIPID 0x00221570U
#define KSZ8051_PHY_CHIPID 0x00221550U
/* The automotive KSZ8051MNL/RNL(V) reports model 0x16 in register 3h */
#define KSZ8051_AUTO_PHY_CHIPID 0x00221560U

#define AUTONEG_ENABLE      0x01U

#define MII_KSZ9031RN_FLP_BURST_TX_LO   3
#define MII_KSZ9031RN_FLP_BURST_TX_HI   4

/* PHY control register, with the speed and duplex resolved by the PHY */
#define MII_KSZ_CTRL                    0x1FU
#define KSZ_CTRL_SPEED_1000             0x0040U
#define KSZ_CTRL_SPEED_100              0x0020U
#define KSZ_CTRL_SPEED_10               0x0010U
#define KSZ_CTRL_DUPLEX                 0x0008U

typedef struct {
    /* The most recently read link state */
    mepa_bool_t       link;
    mepa_port_speed_t speed;
    mepa_bool_t       duplex;
} ksz_device_t;

typedef struct {
    ksz_device_t             phydev;
    mepa_conf_t              conf;
    uint8_t                  rev;
    mesa_port_rmii_ref_clk_t rmii_ref_clk;
} ksz_data_t;

/* Center KSZ9031RNX FLP timing at 16ms. */
static mepa_rc ksz_restart_aneg(mepa_device_t *dev)
{
    return phy_reg_modify(dev, MII_BMCR, BMCR_ISOLATE | BMCR_ANENABLE | BMCR_ANRESTART,
                          BMCR_ANENABLE | BMCR_ANRESTART);
}

static mepa_rc ksz_center_flp_timing(mepa_device_t  *dev, mepa_bool_t restart)
{
    uint16_t hi, lo;
    mepa_rc rc;

    rc = phy_mmd_reg_rd(dev, 0, MII_KSZ9031RN_FLP_BURST_TX_HI, &hi);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = phy_mmd_reg_rd(dev, 0, MII_KSZ9031RN_FLP_BURST_TX_LO, &lo);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    // Already centered, restarting aneg would only drop the link
    if (hi == 0x0006U && lo == 0x1A80U) {
        return MEPA_RC_OK;
    }

    rc = phy_mmd_reg_wr(dev, 0, MII_KSZ9031RN_FLP_BURST_TX_HI, 0x0006);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = phy_mmd_reg_wr(dev, 0, MII_KSZ9031RN_FLP_BURST_TX_LO, 0x1A80);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    return restart ? ksz_restart_aneg(dev) : MEPA_RC_OK;
}

static mepa_rc ksz_poll(mepa_device_t *dev, mepa_status_t *status)
{
    uint16_t val, val2 = 0;
    ksz_data_t *data = (ksz_data_t *) dev->data;
    mepa_rc rc;

    rc = phy_reg_rd(dev, MII_BMSR, &val);
    if (rc != MEPA_RC_OK) {
        goto end;
    }
    status->link = ((val & BMSR_LSTATUS) != 0U);

    if (data->conf.speed == MEPA_SPEED_AUTO || data->conf.speed == MEPA_SPEED_1G) {
        uint16_t lp_sym_pause = 0, lp_asym_pause = 0;
        // Default values
        status->speed = MEPA_SPEED_UNDEFINED;
        status->fdx = true;
        // check if auto-negotiation is completed or not.
        if (status->link && ((val & BMSR_ANEGCOMPLETE) == 0U)) {
            status->link = false;
        }

        if (!status->link) {
            // No need to read aneg values when link is down.
            goto end;
        }

        // Obtain speed and duplex as resolved by the PHY. They can not be derived from the
        // configured advertisement, as with no_restart_aneg the link may have been negotiated
        // with a previous one.
        rc = phy_reg_rd(dev, MII_KSZ_CTRL, &val2);
        if (rc != MEPA_RC_OK) {
            goto end;
        }

        if ((val2 & KSZ_CTRL_SPEED_1000) != 0U) {
            status->speed = MEPA_SPEED_1G;
        } else if ((val2 & KSZ_CTRL_SPEED_100) != 0U) {
            status->speed = MEPA_SPEED_100M;
        } else if ((val2 & KSZ_CTRL_SPEED_10) != 0U) {
            status->speed = MEPA_SPEED_10M;
        } else {
            // speed not resolved
        }
        status->fdx = ((val2 & KSZ_CTRL_DUPLEX) != 0U);

        rc = phy_reg_rd(dev, MII_LPA, &val);
        if (rc != MEPA_RC_OK) {
            goto end;
        }
        // Get flow control status
        lp_sym_pause = ((val & LPA_PAUSE_CAP) != 0U) ? 1U : 0U;
        lp_asym_pause = ((val & LPA_PAUSE_ASYM) != 0U) ? 1U : 0U;
        status->aneg.obey_pause = data->conf.flow_control && ((lp_sym_pause != 0U) || (lp_asym_pause != 0U));
        status->aneg.generate_pause = data->conf.flow_control && (lp_sym_pause != 0U);
    } else {
        uint8_t speed;
        uint8_t bit0;
        uint8_t bit1;
        // Forced speed
        rc = phy_reg_rd(dev, MII_BMCR, &val2);
        if (rc != MEPA_RC_OK) {
            goto end;
        }
        bit0 = ((val2 & BMCR_SPEED100) != 0U) ? 1U : 0U;
        bit1 = ((val2 & BMCR_SPEED1000) != 0U) ? 1U : 0U;
        speed = (uint8_t)(bit0 | (uint8_t)(bit1 << 1U));
        status->speed = (speed == 0U) ? MEPA_SPEED_10M :
                        (speed == 1U) ? MEPA_SPEED_100M :
                        (speed == 2U) ? MEPA_SPEED_1G : MEPA_SPEED_UNDEFINED;
        status->fdx = ((val2 & BMCR_FULLDPLX) != 0U);
    }

end:
    return rc;
}

static mepa_rc ksz_conf_set(mepa_device_t *dev, const mepa_conf_t *config)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;
    uint16_t old_adv, new_adv;
    uint16_t val;
    mepa_bool_t restart_aneg = false;
    mepa_rc rc = MEPA_RC_OK;

    if (!config->admin.enable) {
        rc = phy_reg_modify(dev, MII_BMCR, BMCR_PDOWN, BMCR_PDOWN);
    } else {
        if (config->speed == MEPA_SPEED_AUTO || config->speed == MEPA_SPEED_1G) {
            /* Coming out of power down, isolate or forced mode needs a new aneg */
            rc = phy_reg_rd(dev, MII_BMCR, &val);
            if (rc != MEPA_RC_OK) {
                goto out;
            }

            if ((val & (BMCR_PDOWN | BMCR_ISOLATE)) || !(val & BMCR_ANENABLE)) {
                restart_aneg = true;
            }

            /* Check the 1000 advertise */
            rc = phy_reg_rd(dev, MII_CTRL1000, &old_adv);
            if (rc != MEPA_RC_OK) {
                goto out;
            }

            new_adv = config->aneg.speed_1g_fdx ? CTRL1000_1000FULL : 0U;
            if (config->man_neg != MEPA_MANUAL_NEG_DISABLED) {
                new_adv |= (config->man_neg == MEPA_MANUAL_NEG_REF) ? CTRL1000_AS_MASTER : 0U;
                new_adv |= CTRL1000_ENABLE_MASTER;
            }

            if (old_adv != new_adv) {
                restart_aneg = true;

                rc = phy_reg_wr(dev, MII_CTRL1000, new_adv);
                if (rc != MEPA_RC_OK) {
                    goto out;
                }
            }

            /* Check the 10/100 advertise */
            rc = phy_reg_rd(dev, MII_ADVERTISE, &old_adv);
            if (rc != MEPA_RC_OK) {
                goto out;
            }

            new_adv = (config->aneg.tx_remote_fault ? ADVERTISE_RFAULT : 0U) |
                      (config->flow_control ? ADVERTISE_PAUSE_ASYM : 0U) |
                      (config->flow_control ? ADVERTISE_PAUSE_CAP : 0U) |
                      (config->aneg.speed_100m_fdx ? ADVERTISE_100FULL : 0U) |
                      (config->aneg.speed_100m_hdx ? ADVERTISE_100HALF : 0U) |
                      (config->aneg.speed_10m_fdx ? ADVERTISE_10FULL : 0U) |
                      (config->aneg.speed_10m_hdx ? ADVERTISE_10HALF : 0U) |
                      ADVERTISE_CSMA;

            if (old_adv != new_adv) {
                restart_aneg = true;

                rc = phy_reg_wr(dev, MII_ADVERTISE, new_adv);
                if (rc != MEPA_RC_OK) {
                    goto out;
                }
            }

            rc = phy_reg_modify(dev, MII_BMCR, BMCR_PDOWN | BMCR_ISOLATE | BMCR_ANENABLE,
                                BMCR_ANENABLE);
            if (rc != MEPA_RC_OK) {
                goto out;
            }

            if (restart_aneg && !config->aneg.no_restart_aneg) {
                rc = phy_reg_modify(dev, MII_BMCR, BMCR_ANRESTART, BMCR_ANRESTART);
            }
        } else {
            if (config->speed == MEPA_SPEED_UNDEFINED) {
                goto out;
            }

            val = (config->speed == MEPA_SPEED_100M ? BMCR_SPEED100 : 0U) |
                  (config->fdx ? BMCR_FULLDPLX : 0U);
            rc = phy_reg_modify(dev, MII_BMCR, BMCR_PDOWN | BMCR_ANENABLE | BMCR_SPEED1000 |
                                BMCR_SPEED100 | BMCR_FULLDPLX, val);
        }
    }

    data->conf = *config;

out:
    return rc;

}

static mepa_rc ksz9031_conf_set(mepa_device_t      *dev,
                                const mepa_conf_t  *config)
{
    mepa_rc rc;

    rc = ksz_center_flp_timing(dev, !config->aneg.no_restart_aneg);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    return ksz_conf_set(dev, config);
}

static mepa_rc ksz9131_conf_set(mepa_device_t      *dev,
                                const mepa_conf_t  *config)
{
    return ksz_conf_set(dev, config);
}

static mepa_rc ksz_aneg_restart(mepa_device_t *dev)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;

    if (!data->conf.admin.enable ||
        (data->conf.speed != MEPA_SPEED_AUTO && data->conf.speed != MEPA_SPEED_1G)) {
        return MEPA_RC_ERR_PARM;
    }

    return phy_reg_modify(dev, MII_BMCR, BMCR_ANRESTART, BMCR_ANRESTART);
}

/* KSZ8061 is a 10/100 RMII PHY. The resolved speed and duplex, both for
 * auto-negotiation and forced mode, are read from PHY Control 1. */
static mepa_rc ksz8061_poll(mepa_device_t *dev, mepa_status_t *status)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;
    uint16_t    val, lpa;
    mepa_rc     rc;

    status->speed = MEPA_SPEED_UNDEFINED;
    status->fdx = true;
    status->aneg.obey_pause = false;
    status->aneg.generate_pause = false;

    rc = phy_reg_rd(dev, KSZ8061_PHY_CTRL1, &val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    status->link = ((val & KSZ8061_PHY_CTRL1_LINK) != 0U);
    if (!status->link) {
        return MEPA_RC_OK;
    }

    switch (val & KSZ8061_PHY_CTRL1_OP_MODE_M) {
    case KSZ8061_OP_MODE_10_HDX:
        status->speed = MEPA_SPEED_10M;
        status->fdx = false;
        break;
    case KSZ8061_OP_MODE_100_HDX:
        status->speed = MEPA_SPEED_100M;
        status->fdx = false;
        break;
    case KSZ8061_OP_MODE_10_FDX:
        status->speed = MEPA_SPEED_10M;
        break;
    case KSZ8061_OP_MODE_100_FDX:
        status->speed = MEPA_SPEED_100M;
        break;
    default:
        // Still in auto-negotiation
        status->link = false;
        return MEPA_RC_OK;
    }

    if (data->conf.speed == MEPA_SPEED_AUTO && data->conf.flow_control) {
        rc = phy_reg_rd(dev, MII_LPA, &lpa);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
        status->aneg.obey_pause = ((lpa & (LPA_PAUSE_CAP | LPA_PAUSE_ASYM)) != 0U);
        status->aneg.generate_pause = ((lpa & LPA_PAUSE_CAP) != 0U);
    }

    return MEPA_RC_OK;
}

static mepa_rc ksz8061_conf_set(mepa_device_t *dev, const mepa_conf_t *config)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;
    uint16_t    val;
    mepa_rc     rc;

    if (!config->admin.enable) {
        rc = phy_reg_modify(dev, MII_BMCR, BMCR_PDOWN, BMCR_PDOWN);
    } else if (config->speed == MEPA_SPEED_AUTO) {
        val = (config->aneg.tx_remote_fault ? ADVERTISE_RFAULT : 0U) |
              (config->flow_control ? ADVERTISE_PAUSE_ASYM : 0U) |
              (config->flow_control ? ADVERTISE_PAUSE_CAP : 0U) |
              (config->aneg.speed_100m_fdx ? ADVERTISE_100FULL : 0U) |
              (config->aneg.speed_100m_hdx ? ADVERTISE_100HALF : 0U) |
              (config->aneg.speed_10m_fdx ? ADVERTISE_10FULL : 0U) |
              (config->aneg.speed_10m_hdx ? ADVERTISE_10HALF : 0U) |
              ADVERTISE_CSMA;

        rc = phy_reg_wr(dev, MII_ADVERTISE, val);
        if (rc != MEPA_RC_OK) {
            return rc;
        }

        rc = phy_reg_modify(dev, MII_BMCR, BMCR_PDOWN | BMCR_ISOLATE | BMCR_ANENABLE |
                            BMCR_ANRESTART, BMCR_ANENABLE | BMCR_ANRESTART);
    } else if (config->speed == MEPA_SPEED_100M || config->speed == MEPA_SPEED_10M) {
        val = (config->speed == MEPA_SPEED_100M ? BMCR_SPEED100 : 0U) |
              (config->fdx ? BMCR_FULLDPLX : 0U);
        rc = phy_reg_modify(dev, MII_BMCR, BMCR_PDOWN | BMCR_ISOLATE | BMCR_ANENABLE |
                            BMCR_SPEED100 | BMCR_FULLDPLX, val);
    } else {
        return MEPA_RC_ERR_PARM;
    }

    if (rc == MEPA_RC_OK) {
        data->conf = *config;
    }

    return rc;
}

static mepa_rc ksz8061_if_get(mepa_device_t *dev, mesa_port_speed_t speed,
                              mesa_port_interface_t *mac_if)
{
    *mac_if = MESA_PORT_INTERFACE_RMII;

    return MEPA_RC_OK;
}

static mepa_rc ksz8061_if_set(mepa_device_t *dev, mepa_port_interface_t mac_if)
{
    return (mac_if == MESA_PORT_INTERFACE_RMII) ? MEPA_RC_OK : MEPA_RC_ERROR;
}

/* KSZ8051MNL is MII and KSZ8051RNL is RMII, the strap status tells them apart */
static mepa_rc ksz8051_if_get(mepa_device_t *dev, mesa_port_speed_t speed,
                              mesa_port_interface_t *mac_if)
{
    uint16_t val;
    mepa_rc  rc;

    rc = phy_reg_rd(dev, KSZ8051_STRAP_STATUS, &val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    *mac_if = ((val & KSZ8051_STRAP_STATUS_RMII) != 0U) ?
              MESA_PORT_INTERFACE_RMII : MESA_PORT_INTERFACE_MII;

    return MEPA_RC_OK;
}

static mepa_rc ksz8051_if_set(mepa_device_t *dev, mepa_port_interface_t mac_if)
{
    mesa_port_interface_t cur_if;
    mepa_rc               rc;

    rc = ksz8051_if_get(dev, MESA_SPEED_100M, &cur_if);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    return (mac_if == cur_if) ? MEPA_RC_OK : MEPA_RC_ERROR;
}

/* The KSZ8051RNL either generates REF_CLK from a 25 MHz crystal or takes a
 * 50 MHz REF_CLK on XI. The mode only takes effect after a soft reset. */
static mepa_rc ksz8051_reset(mepa_device_t *dev, const mepa_reset_param_t *rst_conf)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;
    uint16_t    val, clk_50m;
    uint32_t    i;
    mepa_rc     rc;

    if (rst_conf->reset_point != MEPA_RESET_POINT_PRE ||
        data->rmii_ref_clk == MESA_PORT_RMII_REF_CLK_DEFAULT) {
        return MEPA_RC_OK;
    }

    clk_50m = (data->rmii_ref_clk == MESA_PORT_RMII_REF_CLK_PHY) ? 0U :
              KSZ8051_PHY_CTRL2_RMII_50M;

    rc = phy_reg_rd(dev, KSZ8051_PHY_CTRL2, &val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }
    if ((val & KSZ8051_PHY_CTRL2_RMII_50M) == clk_50m) {
        return MEPA_RC_OK;
    }

    rc = phy_reg_modify(dev, KSZ8051_PHY_CTRL2, KSZ8051_PHY_CTRL2_RMII_50M, clk_50m);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = phy_reg_modify(dev, MII_BMCR, BMCR_RESET, BMCR_RESET);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    /* The reset bit is self-clearing */
    for (i = 0; i < 10U; i++) {
        MEPA_MSLEEP(1);
        rc = phy_reg_rd(dev, MII_BMCR, &val);
        if (rc != MEPA_RC_OK) {
            return rc;
        }
        if ((val & BMCR_RESET) == 0U) {
            return MEPA_RC_OK;
        }
    }

    return MEPA_RC_ERROR;
}

static uint32_t ksz8061_capability(mepa_device_t *dev, uint32_t capability)
{
    return (capability == (uint32_t)MEPA_CAP_TS_NONE) ? 1U : 0U;
}

static mepa_rc ksz_conf_get(mepa_device_t *dev,
                            mepa_conf_t *const config)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;

    *config = data->conf;

    return MEPA_RC_OK;
}

static mepa_device_t *ksz_probe(mepa_driver_t                       *drv,
                                const mepa_callout_t    MEPA_SHARED_PTR *callout,
                                struct mepa_callout_ctx MEPA_SHARED_PTR *callout_ctx,
                                struct mepa_board_conf              *board_conf)
{
    ksz_data_t   *data;
    uint16_t       rev;
    mepa_rc        rc;
    mepa_device_t *dev;

    dev = mepa_create_int(drv, callout, callout_ctx, board_conf, (int)sizeof(ksz_data_t));
    if (dev == NULL) {
        return NULL;
    }

    rc = phy_reg_rd(dev, MII_PHYSID2, &rev);
    if (rc != MEPA_RC_OK) {
        return NULL;
    }

    data = (ksz_data_t *)dev->data;
    data->rev = (uint8_t)rev;
    data->rmii_ref_clk = board_conf->rmii_ref_clk;

    return dev;
}

static mepa_rc ksz_status_1g_get(mepa_device_t *dev, mesa_phy_status_1g_t *status)
{
    return MEPA_RC_OK;
}

static mepa_rc ksz_1g_if_get(mepa_device_t *dev, mesa_port_speed_t speed,
                             mesa_port_interface_t *mac_if)
{

    *mac_if = MESA_PORT_INTERFACE_GMII;

    return MEPA_RC_OK;
}


static mepa_rc ksz_delete(mepa_device_t *dev)
{
    return mepa_delete_int(dev);
}

static uint32_t ksz_capability(mepa_device_t *dev, uint32_t capability)
{
    uint32_t c;

    switch (capability) {
    case (uint32_t)MEPA_CAP_SPEED_1G:
        c = 1U;
        break;
    case (uint32_t)MEPA_CAP_TS_NONE:
        c = 1U;
        break;
    default:
        c = 0U;
        break;
    }
    return c;
}

static mepa_rc ksz9131_rgmii_if_get(mepa_device_t *dev, mesa_port_speed_t speed,
                                    mesa_port_interface_t *mac_if)
{
    u16 rxcdll_val, txcdll_val;
    mepa_rc rc;

    rc = phy_mmd_reg_rd(dev, KSZ9131RN_MMD_COMMON_CTRL_REG, KSZ9131RN_RXC_DLL_CTRL,
                        &rxcdll_val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = phy_mmd_reg_rd(dev, KSZ9131RN_MMD_COMMON_CTRL_REG, KSZ9131RN_TXC_DLL_CTRL,
                        &txcdll_val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    if (((rxcdll_val & KSZ9131RN_DLL_DISABLE_DELAY) != 0U) &&
        ((txcdll_val & KSZ9131RN_DLL_DISABLE_DELAY) != 0U)) {
        *mac_if = MESA_PORT_INTERFACE_RGMII;
    } else if (((rxcdll_val & KSZ9131RN_DLL_DISABLE_DELAY) == 0U) &&
               ((txcdll_val & KSZ9131RN_DLL_DISABLE_DELAY) != 0U)) {
        *mac_if = MESA_PORT_INTERFACE_RGMII_RXID;
    } else if (((rxcdll_val & KSZ9131RN_DLL_DISABLE_DELAY) != 0U) &&
               ((txcdll_val & KSZ9131RN_DLL_DISABLE_DELAY) == 0U)) {
        *mac_if = MESA_PORT_INTERFACE_RGMII_TXID;
    } else {
        *mac_if = MESA_PORT_INTERFACE_RGMII_ID;
    }

    return MEPA_RC_OK;
}

static mepa_rc ksz_config_rgmii_delay(mepa_device_t *dev, mesa_port_interface_t mac_if)
{
    u16 rxcdll_val = 0U;
    u16 txcdll_val = 0U;
    mepa_rc rc;

    switch (mac_if) {
    case MESA_PORT_INTERFACE_RGMII:
        rxcdll_val = KSZ9131RN_DLL_DISABLE_DELAY;
        txcdll_val = KSZ9131RN_DLL_DISABLE_DELAY;
        rc = MEPA_RC_OK;
        break;
    case MESA_PORT_INTERFACE_RGMII_ID:
        rxcdll_val = KSZ9131RN_DLL_ENABLE_DELAY;
        txcdll_val = KSZ9131RN_DLL_ENABLE_DELAY;
        rc = MEPA_RC_OK;
        break;
    case MESA_PORT_INTERFACE_RGMII_RXID:
        rxcdll_val = KSZ9131RN_DLL_ENABLE_DELAY;
        txcdll_val = KSZ9131RN_DLL_DISABLE_DELAY;
        rc = MEPA_RC_OK;
        break;
    case MESA_PORT_INTERFACE_RGMII_TXID:
        rxcdll_val = KSZ9131RN_DLL_DISABLE_DELAY;
        txcdll_val = KSZ9131RN_DLL_ENABLE_DELAY;
        rc = MEPA_RC_OK;
        break;
    default:
        rc = MEPA_RC_ERROR;
        break;
    }

    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = phy_mmd_reg_modify(dev, KSZ9131RN_MMD_COMMON_CTRL_REG,
                            KSZ9131RN_RXC_DLL_CTRL,
                            KSZ9131RN_DLL_MASK, rxcdll_val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    rc = phy_mmd_reg_modify(dev, KSZ9131RN_MMD_COMMON_CTRL_REG,
                            KSZ9131RN_TXC_DLL_CTRL,
                            KSZ9131RN_DLL_MASK, txcdll_val);
    if (rc != MEPA_RC_OK) {
        return rc;
    }

    return MEPA_RC_OK;
}

static mepa_rc ksz9131_rgmii_if_set(mepa_device_t *dev, mepa_port_interface_t mac_if)
{
    if (mac_if != MESA_PORT_INTERFACE_RGMII &&
        mac_if != MESA_PORT_INTERFACE_RGMII_ID &&
        mac_if != MESA_PORT_INTERFACE_RGMII_RXID &&
        mac_if != MESA_PORT_INTERFACE_RGMII_TXID) {
        return MEPA_RC_ERROR;
    }

    return ksz_config_rgmii_delay(dev, mac_if);
}

static mepa_rc ksz_phy_info_get(mepa_device_t *dev, mepa_phy_info_t *const phy_info)
{
    ksz_data_t *data = (ksz_data_t *)dev->data;
    uint32_t    cap_value = 0U;

    phy_info->manufactor_name = "Microchip";

    if (dev->drv->id == KSZ9031_PHY_CHIPID) {
        phy_info->part_number = 9031;
        phy_info->model_name = "KSZ9031";
    }
    if (dev->drv->id == KSZ9131_PHY_CHIPID) {
        phy_info->part_number = 9131;
        phy_info->model_name = "KSZ9131";
    }
    if (dev->drv->id == KSZ8061_PHY_CHIPID) {
        phy_info->part_number = 8061;
        phy_info->model_name = "KSZ8061";
    }
    if ((dev->drv->id == KSZ8051_PHY_CHIPID) || (dev->drv->id == KSZ8051_AUTO_PHY_CHIPID)) {
        phy_info->part_number = 8051;
        phy_info->model_name = "KSZ8051";
    }

    phy_info->revision = data->rev;

    if (dev->drv->mepa_driver_capability(dev, (uint32_t)MEPA_CAP_TS_NONE) != 0U) {
        cap_value |= (uint32_t)MEPA_CAP_TS_MASK_NONE;
    }
    if (dev->drv->mepa_driver_capability(dev, (uint32_t)MEPA_CAP_SPEED_1G) != 0U) {
        cap_value |= (uint32_t)MEPA_CAP_SPEED_MASK_1G;
    }
    phy_info->cap = (mepa_phy_cap_t)cap_value;

    return MEPA_RC_OK;
}

static mepa_rc ksz_clause22_read(mepa_device_t *dev, uint32_t address, uint16_t *const value)
{
    return phy_reg_rd(dev, address, value);
}

static mepa_rc ksz_clause22_write(mepa_device_t *dev, uint32_t address, uint16_t value)
{
    return phy_reg_wr(dev, address, value);
}

mepa_drivers_t mepa_ksz9031_driver_init(void)
{
    mepa_drivers_t res;
    static mepa_driver_t ksz_drivers[5] = {};

    ksz_drivers[0].id = KSZ9031_PHY_CHIPID;
    ksz_drivers[0].mask = 0xfffffff0U;
    ksz_drivers[0].mepa_driver_delete = ksz_delete;
    ksz_drivers[0].mepa_driver_reset = NULL;
    ksz_drivers[0].mepa_driver_poll = ksz_poll;
    ksz_drivers[0].mepa_driver_conf_set = ksz9031_conf_set;
    ksz_drivers[0].mepa_driver_conf_get = ksz_conf_get;
    ksz_drivers[0].mepa_driver_if_get = ksz_1g_if_get;
    ksz_drivers[0].mepa_driver_power_set = NULL;
    ksz_drivers[0].mepa_driver_cable_diag_start = NULL;
    ksz_drivers[0].mepa_driver_cable_diag_get = NULL;
    ksz_drivers[0].mepa_driver_media_set = NULL;
    ksz_drivers[0].mepa_driver_probe = ksz_probe;
    ksz_drivers[0].mepa_driver_aneg_status_get = ksz_status_1g_get;
    ksz_drivers[0].mepa_driver_capability = ksz_capability;
    ksz_drivers[0].mepa_driver_phy_info_get = ksz_phy_info_get;
    ksz_drivers[0].mepa_driver_clause22_read = ksz_clause22_read;
    ksz_drivers[0].mepa_driver_clause22_write = ksz_clause22_write;
    ksz_drivers[0].mepa_driver_aneg_restart = ksz_aneg_restart;

    ksz_drivers[1].id = KSZ9131_PHY_CHIPID;
    ksz_drivers[1].mask = 0xfffffff0U;
    ksz_drivers[1].mepa_driver_delete = ksz_delete;
    ksz_drivers[1].mepa_driver_reset = NULL;
    ksz_drivers[1].mepa_driver_poll = ksz_poll;
    ksz_drivers[1].mepa_driver_conf_set = ksz9131_conf_set;
    ksz_drivers[1].mepa_driver_conf_get = ksz_conf_get;
    ksz_drivers[1].mepa_driver_if_set = ksz9131_rgmii_if_set;
    ksz_drivers[1].mepa_driver_if_get = ksz9131_rgmii_if_get;
    ksz_drivers[1].mepa_driver_power_set = NULL;
    ksz_drivers[1].mepa_driver_cable_diag_start = NULL;
    ksz_drivers[1].mepa_driver_cable_diag_get = NULL;
    ksz_drivers[1].mepa_driver_media_set = NULL;
    ksz_drivers[1].mepa_driver_probe = ksz_probe;
    ksz_drivers[1].mepa_driver_aneg_status_get = ksz_status_1g_get;
    ksz_drivers[1].mepa_driver_capability = ksz_capability;
    ksz_drivers[1].mepa_driver_phy_info_get = ksz_phy_info_get;
    ksz_drivers[1].mepa_driver_clause22_read = ksz_clause22_read;
    ksz_drivers[1].mepa_driver_clause22_write = ksz_clause22_write;
    ksz_drivers[1].mepa_driver_aneg_restart = ksz_aneg_restart;

    ksz_drivers[2].id = KSZ8061_PHY_CHIPID;
    ksz_drivers[2].mask = 0xfffffff0U;
    ksz_drivers[2].mepa_driver_delete = ksz_delete;
    ksz_drivers[2].mepa_driver_reset = NULL;
    ksz_drivers[2].mepa_driver_poll = ksz8061_poll;
    ksz_drivers[2].mepa_driver_conf_set = ksz8061_conf_set;
    ksz_drivers[2].mepa_driver_conf_get = ksz_conf_get;
    ksz_drivers[2].mepa_driver_if_set = ksz8061_if_set;
    ksz_drivers[2].mepa_driver_if_get = ksz8061_if_get;
    ksz_drivers[2].mepa_driver_power_set = NULL;
    ksz_drivers[2].mepa_driver_cable_diag_start = NULL;
    ksz_drivers[2].mepa_driver_cable_diag_get = NULL;
    ksz_drivers[2].mepa_driver_media_set = NULL;
    ksz_drivers[2].mepa_driver_probe = ksz_probe;
    ksz_drivers[2].mepa_driver_aneg_status_get = ksz_status_1g_get;
    ksz_drivers[2].mepa_driver_capability = ksz8061_capability;
    ksz_drivers[2].mepa_driver_phy_info_get = ksz_phy_info_get;

    /* KSZ8051 has the same PHY Control 1 layout as KSZ8061 */
    ksz_drivers[3].id = KSZ8051_PHY_CHIPID;
    ksz_drivers[3].mask = 0xfffffff0U;
    ksz_drivers[3].mepa_driver_delete = ksz_delete;
    ksz_drivers[3].mepa_driver_reset = ksz8051_reset;
    ksz_drivers[3].mepa_driver_poll = ksz8061_poll;
    ksz_drivers[3].mepa_driver_conf_set = ksz8061_conf_set;
    ksz_drivers[3].mepa_driver_conf_get = ksz_conf_get;
    ksz_drivers[3].mepa_driver_if_set = ksz8051_if_set;
    ksz_drivers[3].mepa_driver_if_get = ksz8051_if_get;
    ksz_drivers[3].mepa_driver_power_set = NULL;
    ksz_drivers[3].mepa_driver_cable_diag_start = NULL;
    ksz_drivers[3].mepa_driver_cable_diag_get = NULL;
    ksz_drivers[3].mepa_driver_media_set = NULL;
    ksz_drivers[3].mepa_driver_probe = ksz_probe;
    ksz_drivers[3].mepa_driver_aneg_status_get = ksz_status_1g_get;
    ksz_drivers[3].mepa_driver_capability = ksz8061_capability;
    ksz_drivers[3].mepa_driver_phy_info_get = ksz_phy_info_get;

    /* Same driver as KSZ8051 above (copies all the function pointers), only
     * the PHY ID of the automotive variant differs */
    ksz_drivers[4] = ksz_drivers[3];
    ksz_drivers[4].id = KSZ8051_AUTO_PHY_CHIPID;

    res.phy_drv = ksz_drivers;
    res.count = 5;

    return res;
}
