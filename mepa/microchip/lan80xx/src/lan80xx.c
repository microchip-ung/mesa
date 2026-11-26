// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <microchip/ethernet/phy/api.h>
#include <mepa_driver.h>
#include "lan80xx_types.h"
#include "lan80xx_private.h"
#include "lan80xx_regs_util.h"
#include "regs_lan80xx.h"

////////  MEPA API Implementation  /////

static uint32_t lan80xx_ids[] = {LAN80XX_DEV_ID_8044, LAN80XX_DEV_ID_8043, LAN80XX_DEV_ID_8042, LAN80XX_DEV_ID_8024, LAN80XX_DEV_ID_8023,
                                 LAN80XX_DEV_ID_8022, LAN80XX_DEV_ID_8268, LAN80XX_DEV_ID_8267, LAN80XX_DEV_ID_8264, LAN80XX_DEV_ID_8263,
                                 LAN80XX_DEV_ID_8262
                                };

#define LAN80XX_DRIVERS_COUNT (sizeof(lan80xx_ids)/(sizeof(lan80xx_ids[0])))

static mepa_rc lan80xx_delete(mepa_device_t *dev)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_device_t *base_dev;
    phy25g_phy_state_t *base_data;
    LAN80XX_BASE_DEV(data, base_dev, base_data);

    for (u8 i = 0; i < base_data->max_port_cnt; i++) {
        if (base_data->chip_ports[i] == data->port_no) {
            base_data->other_port_dev[i] = NULL;
            break;
        }
    }
    lan80xx_mamcsec_mem_free(dev);

    T_I(MEPA_TRACE_GRP_GEN, "Port Instance to be Deleted\n");
    return mepa_delete_int(dev);
}

static mepa_device_t *lan80xx_probe(mepa_driver_t *drv,
                                    const mepa_callout_t *callout,
                                    struct mepa_callout_ctx *callout_ctx,
                                    struct mepa_board_conf *board_conf)
{
    mepa_device_t *dev;
    phy25g_phy_state_t *data;
    dev = mepa_create_int(drv, callout, callout_ctx, board_conf, sizeof(phy25g_phy_state_t));
    if (dev == NULL) {
        return 0;
    }
    data = dev->data;
    memset(data, 0, sizeof(phy25g_phy_state_t));
    data->port_no = board_conf->numeric_handle;
    data->events = 0;

    T_I(MEPA_TRACE_GRP_GEN, "Malibu25G driver probed for port %d\n", data->port_no);
    return dev;
}

static mepa_rc lan80xx_conf_get(mepa_device_t *const dev, mepa_conf_t *const config)
{

    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL && config != NULL) {
        phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;
        mepa_bool_t host_rs = FALSE, line_rs = FALSE, host_br = FALSE, line_br = FALSE;
        mepa_adv_side_t fec_side;
        MEPA_ENTER(dev);
        /* Capture the caller-requested side before *config is overwritten. conf.conf_25g.rs_fec_25g /
         * base_r_25gfec / base_r_10gfec are single shared flags that only reflect the last-configured
         * side when the two sides use different FEC (e.g. host RS-FEC + line Base-R). To report the
         * true per-side state, the caller selects the side via aneg.advertise_dir on the passed-in
         * config (MEPA_ADV_SIDE_HOST -> host, anything else -> line) and we read that side's FEC back
         * from the PCS. Base-R (FEC74) uses the same PCS register at 10G and 25G. */
        fec_side = config->aneg.advertise_dir;
        *config = data->conf;
        config->conf_25g.channel_id = data->channel_id + 1;
        config->flow_control = data->flow_control_ena;
        if ((data->port_state.speed == SPEED_25G || data->port_state.speed == SPEED_10G) &&
            lan80xx_25g_fec_hw_get(dev, data->port_no, &host_rs, &line_rs, &host_br, &line_br) == MEPA_RC_OK) {
            mepa_bool_t sel_rs = (fec_side == MEPA_ADV_SIDE_HOST) ? host_rs : line_rs;
            mepa_bool_t sel_br = (fec_side == MEPA_ADV_SIDE_HOST) ? host_br : line_br;
            if (data->port_state.speed == SPEED_25G) {
                config->conf_25g.rs_fec_25g    = sel_rs;
                config->conf_25g.base_r_25gfec = sel_br;
            } else {
                config->conf_25g.base_r_10gfec = sel_br;
            }
        }
        MEPA_EXIT(dev);
        rc = MEPA_RC_OK;
    }
    return rc;
}

static mepa_rc lan80xx_restart_conf_set(struct mepa_device *dev, const mepa_restart_t restart)
{
    mepa_rc rc;
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;
    MEPA_ENTER(dev);
    data->restart_cur = restart;
    rc = lan80xx_restart_type_set(dev);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_restart_conf_end(struct mepa_device *dev)
{
    phy25g_phy_state_t *data      = (phy25g_phy_state_t *)dev->data;
    mepa_device_t      *base_dev  = (data->base_dev != NULL) ? (mepa_device_t *)data->base_dev : dev;
    phy25g_phy_state_t *base_data = (phy25g_phy_state_t *)base_dev->data;
    uint32_t i;

    MEPA_ENTER(dev);
    for (i = 0; i < base_data->port_cnt; i++) {
        mepa_device_t *port_dev = (mepa_device_t *)base_data->other_port_dev[i];
        if (port_dev != NULL) {
            phy25g_phy_state_t *port_data = (phy25g_phy_state_t *)port_dev->data;
            port_data->warm_start_cur       = FALSE;
            port_data->sync_calling_private = FALSE;
            port_data->restart_cur          = MEPA_RESTART_COLD;
        }
    }
    data->warm_start_cur       = FALSE;
    data->sync_calling_private = FALSE;
    data->restart_cur          = MEPA_RESTART_COLD;
    (void)lan80xx_restart_type_set(dev);
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_restart_conf_get(struct mepa_device *dev, mepa_restart_t *const restart)
{

    mepa_rc rc = MEPA_RC_OK;
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;
    MEPA_ENTER(dev);
    rc = lan80xx_warmrestart_conf_get_priv(dev);
    if (rc != MEPA_RC_ERROR) {
        *restart = data->restart_cur;
    }
    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan80xx_conf_set(struct mepa_device *dev, const mepa_conf_t *config)
{
    mepa_rc     rc = MEPA_RC_ERROR;
    mepa_conf_t conf;

    if (config == NULL) {
        return MEPA_RC_ERROR;
    }

    /* KR aneg (speed auto) requires an advertise direction. Default to the line
     * side, which is the side towards the link partner. */
    if (config->speed == MESA_SPEED_AUTO && config->aneg.advertise_dir == MEPA_ADV_SIDE_NONE) {
        conf = *config;
        conf.aneg.advertise_dir = MEPA_ADV_SIDE_LINE;
        config = &conf;
    }

    MEPA_ENTER(dev);
    rc = lan80xx_conf_set_priv(dev, config);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_aneg_restart(mepa_device_t *dev)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc;

    MEPA_ENTER(dev);
    // KR aneg is only enabled with speed auto, and adv_dis == TRUE disables it
    if (data->conf.speed != MESA_SPEED_AUTO || data->conf.adv_dis == TRUE) {
        rc = MEPA_RC_ERR_PARM;
    } else {
        rc = lan80xx_kr_aneg_restart(dev, data->port_no, data->conf.aneg.advertise_dir);
    }
    MEPA_EXIT(dev);
    return rc;
}

/* Like LAN80XX_CSR_RD(), but without returning from the caller on error, so
 * that the caller can release the MEPA lock. */
static mepa_rc lan80xx_reg_rd(mepa_device_t *dev, const ioreg_blk *reg, uint32_t *const value)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;

    return lan80xx_csr_rd(dev, data->port_no, reg->mmd, reg->is32, reg->addr, value);
}

static mepa_rc lan80xx_line_status_get(mepa_device_t *dev, mepa_line_status_t *const status)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;
    mepa_bool_t         line_rs_fec = FALSE, line_base_r = FALSE;
    mepa_bool_t         fec_valid;
    uint32_t            val = 0;
    mepa_rc             rc = MEPA_RC_OK;

    if (status == NULL) {
        return MEPA_RC_ERROR;
    }

    memset(status, 0, sizeof(*status));
    status->aneg_speed = MESA_SPEED_UNDEFINED;

    MEPA_ENTER(dev);

    // KR aneg is only enabled with speed auto, and adv_dis == TRUE disables it
    status->aneg_enabled = data->conf.speed == MESA_SPEED_AUTO && data->conf.adv_dis != TRUE;

    if (status->aneg_enabled) {
        if ((rc = lan80xx_reg_rd(dev, LAN80XX_LINE_KR_AN_STS0, &val)) != MEPA_RC_OK) {
            goto out;
        }

        status->aneg_complete = (val & LAN80XX_M_LINE_KR_AN_STS0_AN_COMPLETE) != 0;

        if (status->aneg_complete) {
            if ((rc = lan80xx_reg_rd(dev, LAN80XX_LINE_KR_BP_ETH_STS, &val)) != MEPA_RC_OK) {
                goto out;
            }

            if (val & (LAN80XX_M_LINE_KR_BP_ETH_STS_AN_NEG_25G_KR | LAN80XX_M_LINE_KR_BP_ETH_STS_AN_NEG_25G_KR_S)) {
                status->aneg_speed = MESA_SPEED_25G;
            } else if (val & LAN80XX_M_LINE_KR_BP_ETH_STS_AN_NEG_10G_KR) {
                status->aneg_speed = MESA_SPEED_10G;
            } else if (val & LAN80XX_M_LINE_KR_BP_ETH_STS_AN_NEG_1G_KX) {
                status->aneg_speed = MESA_SPEED_1G;
            }
        }

        // The FEC is resolved by the aneg
        fec_valid = status->aneg_speed == MESA_SPEED_25G || status->aneg_speed == MESA_SPEED_10G;
    } else {
        fec_valid = data->port_state.speed == SPEED_25G || data->port_state.speed == SPEED_10G;
    }

    if (fec_valid &&
        (rc = lan80xx_25g_fec_hw_get(dev, data->port_no, NULL, &line_rs_fec, NULL, &line_base_r)) == MEPA_RC_OK) {
        status->rs_fec = line_rs_fec;
        status->r_fec  = line_base_r;
    }

out:
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_poll(mepa_device_t *dev, mepa_status_t *status)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    phy25g_status_t status_25g = {0};
    MEPA_ENTER(dev);
    if (lan80xx_status_get_priv(dev, data->port_no, &status_25g) != MEPA_RC_OK) {
        T_E(MEPA_TRACE_GRP_GEN, "Error in Getting PHY status");
        MEPA_EXIT(dev);
        return MEPA_RC_ERROR;
    }
    memset(status, 0, sizeof(*status));
    status->link = status_25g.phy_status;
    status->speed = (data->port_state.speed == SPEED_1G) ? MESA_SPEED_1G : (data->port_state.speed == SPEED_10G) ? MESA_SPEED_10G : MESA_SPEED_25G;
    status->fdx = 1;
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}


static mepa_rc lan80xx_if_set(mepa_device_t *dev, mepa_port_interface_t mac_if)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    MEPA_ENTER(dev);
    data->mac_if = mac_if;
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_if_get(mepa_device_t *dev, mepa_port_speed_t speed, mepa_port_interface_t *mac_if)
{
    // The host side runs at the line side speed (see lan80xx_mode_conf_set()):
    // 1000BASE-X at 1G, and SFI at 10G and 25G. Speed auto (KR aneg) uses SFI.
    switch (speed) {
    case MESA_SPEED_1G:
        *mac_if = MESA_PORT_INTERFACE_SERDES;
        break;
    case MESA_SPEED_10G:
    case MESA_SPEED_25G:
    case MESA_SPEED_AUTO:
        *mac_if = MESA_PORT_INTERFACE_SFI;
        break;
    default:
        T_D(MEPA_TRACE_GRP_GEN, "Speed %d not supported", speed);
        return MEPA_RC_ERROR;
    }
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_reset(mepa_device_t *dev, const mepa_reset_param_t *rst_conf)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc = MEPA_RC_OK;

    if (!data->base_dev) {
        T_E(MEPA_TRACE_GRP_GEN, "base dev not assigned for port number %u\n", data->port_no);
        return MEPA_RC_ERROR;
    }

    MEPA_ENTER(dev);
    rc = lan80xx_reset_point(dev, rst_conf);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_prbs_set(mepa_device_t *dev, mepa_phy_prbs_type_t type, mepa_phy_prbs_direction_t direction,
                                const mepa_phy_prbs_generator_conf_t *const prbs_conf)
{
    mepa_rc rc;

    if (prbs_conf == NULL) {
        return MEPA_RC_ERROR;
    }
    if (type >= MEPA_PHY_PRBS_TYPE_CNT || direction >= MEPA_PHY_DIRECTION_CNT) {
        T_E(MEPA_TRACE_GRP_GEN, "\n Invalid PRBS Input \n");
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    rc = lan80xx_prbs_generator_conf_set(dev, prbs_conf->enable, type, direction, prbs_conf);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_prbs_get(mepa_device_t *dev, mepa_phy_prbs_type_t type, mepa_phy_prbs_direction_t direction, mepa_phy_prbs_generator_conf_t *const prbs_conf)

{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;

    if (type >= MEPA_PHY_PRBS_TYPE_CNT || direction >= MEPA_PHY_DIRECTION_CNT) {
        T_E(MEPA_TRACE_GRP_GEN, "\n Invalid PRBS Input \n");
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    if (type == MEPA_PHY_PRBS_TYPE_SERDES) {
        *prbs_conf = (direction == MEPA_PHY_DIRECTION_HOST) ? data->host_prbs_conf : data->line_prbs_conf;
    } else {
        *prbs_conf = (direction == MEPA_PHY_DIRECTION_HOST) ? data->host_pcs_prbs_conf : data->line_pcs_prbs_conf;
    }
    MEPA_EXIT(dev);
    return MEPA_RC_OK;

}

static mepa_rc lan80xx_prbs_monitor_set(mepa_device_t *dev,  const mepa_phy_prbs_monitor_conf_t *const value)
{
    mepa_rc rc;

    if (value == NULL) {
        return MEPA_RC_ERROR;
    }
    if (value->prbs_type == MEPA_PHY_PRBS_TYPE_CNT || value->prbs_direction == MEPA_PHY_DIRECTION_CNT) {
        T_E(MEPA_TRACE_GRP_GEN, "\n Invalid PRBS Input \n");
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    rc = lan80xx_prbs_monitor_conf_set(dev, value->prbs_type, value->prbs_direction, value);
    MEPA_EXIT(dev);
    return rc;
}


static mepa_rc lan80xx_prbs_monitor_get(mepa_device_t *dev, mepa_phy_prbs_monitor_conf_t *const value)
{
    mepa_rc rc;

    if (value == NULL) {
        return MEPA_RC_ERROR;
    }
    if (value->prbs_type == MEPA_PHY_PRBS_TYPE_CNT || value->prbs_direction == MEPA_PHY_DIRECTION_CNT) {
        T_E(MEPA_TRACE_GRP_GEN, "\n Invalid PRBS Input \n");
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    rc = lan80xx_prbs_monitor_status_get(dev, value->prbs_type, value->prbs_direction, value);
    MEPA_EXIT(dev);
    return rc;
}

/*
Address is in this format
[15:0] -> Register address
[20:16] -> Device ID (MMD device id)
[22:21] -> Port ID
[23] -> Read/Write
*/

static mepa_rc lan80xx_clause45_read(struct mepa_device *dev,
                                     uint32_t address,
                                     uint16_t *const value)
{
    mepa_rc rc = MEPA_RC_OK;
    MEPA_ENTER(dev);
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;
    uint16_t page_add = (address >> 16U) & 0xffff;
    uint16_t mmd = (page_add & 0x1f);
    uint16_t addr = address & 0xffff;
    uint32_t data_val;

    if (mmd) {
        rc = lan80xx_csr_rd(dev, data->port_no, mmd, 0U, addr, &data_val);
        *value = (uint16_t)data_val;
    }
    MEPA_EXIT(dev);
    return rc;

}

/*
Address is in this format
[15:0] -> Register address
[20:16] -> Device ID (MMD device id)
[22:21] -> Port ID
[23] -> Read/Write
*/
static mepa_rc lan80xx_clause45_write(struct mepa_device *dev,
                                      uint32_t address, uint16_t value)
{
    mepa_rc rc = MEPA_RC_OK;
    MEPA_ENTER(dev);
    phy25g_phy_state_t *data = (phy25g_phy_state_t *)dev->data;
    uint16_t page_add = (address >> 16U) & 0xffff;
    uint16_t mmd = (page_add & 0x1f);
    uint16_t addr = address & 0xffff;

    if (mmd) {
        rc = lan80xx_csr_wr(dev, data->port_no, mmd, 0U, addr, value);
    }
    MEPA_EXIT(dev);
    return rc;

}

static uint32_t lan80xx_phy_capability(struct mepa_device *dev, uint32_t capability)
{
    uint32_t c = 0;
    MEPA_ENTER(dev);
    switch (capability) {
    case MEPA_CAP_LINE_ANEG:
        // Speed auto runs KR aneg (LAN80XX_PHY_ANEG) on the line side
        c = MEPA_LINE_ANEG_CLAUSE_73;
        break;
    case MEPA_CAP_LINE_FEC:
        // RS-FEC is only supported at 25G
        c = MEPA_LINE_FEC_R_FEC;
        if (lan80xx_phy_capability_priv(dev, MEPA_CAP_SPEED_25G)) {
            c |= MEPA_LINE_FEC_RS_FEC;
        }
        break;
    case MEPA_CAP_LINE_PARALLEL_DETECT:
        c = 0;
        break;
    default:
        c = lan80xx_phy_capability_priv(dev, capability);
        break;
    }
    MEPA_EXIT(dev);
    return c;
}

static mepa_rc lan80xx_gpio_mode_set(mepa_device_t *dev, const mepa_gpio_conf_t *gpio_conf)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    if (gpio_conf->gpio_no >= LAN80XX_GPIO_COUNT) {
        T_E(MEPA_TRACE_GRP_GEN, "\nGPIO Pin Not Supported on port %d , expected (0 - 39)\n", data->port_no);
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    mepa_rc rc = MEPA_RC_ERROR;
    rc = lan80xx_gpio_mode_set_priv(dev, data->port_no, gpio_conf);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_gpio_read(mepa_device_t *dev, uint8_t gpio_no, mepa_bool_t *const value)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc;
    if (gpio_no >=  LAN80XX_GPIO_COUNT) {
        T_E(MEPA_TRACE_GRP_GEN, "Invalid GPIO number");
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    rc = lan80xx_gpio_read_priv(dev, data->port_no, gpio_no, value);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_gpio_write(mepa_device_t *dev, uint8_t gpio_no, mepa_bool_t value)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc;
    if (gpio_no >= LAN80XX_GPIO_COUNT) {
        T_E(MEPA_TRACE_GRP_GEN, "Invalid GPIO number");
        return MEPA_RC_ERROR;
    }
    MEPA_ENTER(dev);
    rc = lan80xx_gpio_write_priv(dev, data->port_no, gpio_no, value);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_phy_i2c_write(mepa_device_t *dev,
                                     const uint8_t      i2c_mux,
                                     const uint8_t      i2c_reg_addr,
                                     const uint8_t      i2c_dev_addr,
                                     const mepa_bool_t  word_access,
                                     uint8_t      cnt,
                                     const uint8_t      *const value)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc;
    MEPA_ENTER(dev);
    rc = LAN80XX_RC_COLD(lan80xx_phy_i2c_write_priv(dev, data->port_no, i2c_reg_addr, cnt, value));
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_phy_i2c_read(mepa_device_t  *dev,
                                    const uint8_t      i2c_mux,
                                    const uint8_t      i2c_reg_addr,
                                    const uint8_t      i2c_dev_addr,
                                    const mepa_bool_t  word_access,
                                    uint8_t      cnt,
                                    uint8_t *const value)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc;
    MEPA_ENTER(dev);
    rc = LAN80XX_RC_COLD(lan80xx_phy_i2c_read_priv(dev, data->port_no, i2c_reg_addr, cnt, value));
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_link_base_port(mepa_device_t *dev, mepa_device_t *base_dev, uint8_t packet_idx)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    phy25g_phy_state_t *base_data = (phy25g_phy_state_t *)base_dev->data;
    MEPA_ENTER(dev);
    T_I(MEPA_TRACE_GRP_GEN, "Linking port %d with base-port %d", data->port_no, base_data->port_no);
    data->base_dev = base_dev;
    data->packet_idx = packet_idx;
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_phy_info_get(mepa_device_t *dev, mepa_phy_info_t *const phy_info)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    phy25g_phy_state_t *base_data = data->base_dev ? ((phy25g_phy_state_t *)(data->base_dev->data)) : NULL;
    MEPA_ENTER(dev);
    phy_info->part_number = data->dev.devid;
    phy_info->revision = data->dev.rev;

    if (base_data == NULL) {
        T_E(MEPA_TRACE_GRP_GEN, "\n Base Port not linked for port : %d\n", data->port_no);
        MEPA_EXIT(dev);
        return MEPA_RC_ERROR;
    }

    /* This is just to support backwards compatibility.
     * It is required to use the lan80xx_phy_capability_priv and not
     * mepa_capability functionc because that will take also the MEPA lock
     */
    phy_info->cap = 0;
    if (lan80xx_phy_capability_priv(dev, MEPA_CAP_TS_NONE)) {
        phy_info->cap |= MEPA_CAP_TS_MASK_NONE;
    }
    if (lan80xx_phy_capability_priv(dev, MEPA_CAP_TS_GEN_2)) {
        phy_info->cap |= MEPA_CAP_TS_MASK_GEN_2;
    }
    if (lan80xx_phy_capability_priv(dev, MEPA_CAP_SPEED_10G)) {
        phy_info->cap |= MEPA_CAP_SPEED_MASK_10G;
    }
    if (lan80xx_phy_capability_priv(dev, MEPA_CAP_SPEED_25G)) {
        phy_info->cap |= MEPA_CAP_SPEED_MASK_25G;
    }
    phy_info->ts_base_port = base_data->port_no;
    T_I(MEPA_TRACE_GRP_GEN, "Port no : %d Part number : %x Revision : %d Capability : %d ts_base_port : %d", data->port_no, phy_info->part_number, phy_info->revision,
        phy_info->cap, phy_info->ts_base_port);
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_loopback_set(mepa_device_t *dev, const mepa_loopback_t *loopback)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc = MEPA_RC_ERROR;
    MEPA_ENTER(dev);
    rc = lan80xx_loopback_set_priv(dev, data->port_no, loopback);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_loopback_get(mepa_device_t *dev, mepa_loopback_t *const loopback)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    MEPA_ENTER(dev);
    memset(loopback, 0, sizeof(mepa_loopback_t));
    loopback->far_end_ena = data->port_state.loopback_conf.l2_lp;
    loopback->near_end_ena = data->port_state.loopback_conf.h3p_lp;
    loopback->mac_serdes_equip_ena = data->port_state.loopback_conf.h1_lp;
    loopback->media_serdes_equip_ena = data->port_state.loopback_conf.l1_lp;
    loopback->media_serdes_facility_ena = data->port_state.loopback_conf.l5_lp;
    loopback->mac_serdes_facility_ena = data->port_state.loopback_conf.h5_lp;
    loopback->media_serdes_input_ena = data->port_state.loopback_conf.l6_lp;
    loopback->mac_serdes_input_ena = data->port_state.loopback_conf.h6_lp;
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}


static mepa_rc lan80xx_power_set(mepa_device_t *dev, mepa_power_mode_t power)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc = MEPA_RC_ERROR;
    phy25g_power_t power_status = {0};
    MEPA_ENTER(dev);
    switch (power) {
    case MESA_PHY_POWER_NOMINAL:
        power_status = LAN80XX_PHY_POWER_DISABLE;
        break;
    case MESA_PHY_POWER_ACTIPHY:
    case MESA_PHY_POWER_DYNAMIC:
    case MESA_PHY_POWER_ENABLED:
        power_status = LAN80XX_PHY_POWER_ENABLE;
        break;
    }
    T_I(MEPA_TRACE_GRP_GEN, "Port no : %d Power configuration : %d", data->port_no, power_status);
    rc = lan80xx_power_set_priv(dev, data->port_no, power_status);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_chip_temp_get(mepa_device_t *dev, i16 *const temp)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc = MEPA_RC_ERROR;
    MEPA_ENTER(dev);
    /* Get Current Temeprature*/
    rc = lan80xx_temp_sensor_get_priv(dev, data->port_no, temp);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_debug_info_dump(mepa_device_t *dev,
                                       lmu_ss_t *const ss,
                                       const mepa_debug_info_t   *const info)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    MEPA_ENTER(dev);
    lan80xx_pma_reg_dump(dev, data->port_no, ss);
    lan80xx_pcs_reg_dump(dev, data->port_no, ss);
    lan80xx_kr_reg_dump(dev, data->port_no, ss);
    lan80xx_gpio_glb_slice_reg_dump(dev, data->port_no, ss);
    lan80xx_mac_reg_dump(dev, data->port_no, ss);
    lan80xx_ptp_reg_dump(dev, data->port_no, ss);
#ifdef MEPA_LAN80XX_MSEC
    lan80xx_macsec_dbg_conf_dump_priv(dev, data->port_no, ss);
    lan80xx_macsec_dbg_reg_dump_priv(dev, data->port_no, ss);
#endif
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_framepreempt_set(mepa_device_t *dev, const mepa_bool_t enable)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc = MEPA_RC_ERROR;
    MEPA_ENTER(dev);
    if (data->port_state.port_mode.oper_mode == MAC_RETIMER) {
        rc = lan80xx_pmac_config(dev, data->port_no, enable);
        if (rc != MEPA_RC_OK) {
            T_E(MEPA_TRACE_GRP_GEN, "\n Error in Config PMAC on Port : %d \n", data->port_no);
            MEPA_EXIT(dev);
            return MEPA_RC_ERROR;
        }
    }
    data->frame_preempt_ena = enable;
    rc = lan80xx_ptp_block_preempt_conf(dev, data->port_no, enable);
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan80xx_framepreempt_get(mepa_device_t *dev, mepa_bool_t *const enable)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    MEPA_ENTER(dev);
    *enable = data->frame_preempt_ena;
    MEPA_EXIT(dev);
    return MEPA_RC_OK;
}

static mepa_rc lan80xx_synce_clk_conf_set(mepa_device_t *dev, const mepa_synce_clock_conf_t *conf)
{
    phy25g_phy_state_t *data = (phy25g_phy_state_t *) dev->data;
    mepa_rc rc = MEPA_RC_OK;
    MEPA_ENTER(dev);
    rc = lan80xx_rckout_conf_set(dev, data->port_no, conf);
    MEPA_EXIT(dev);
    return rc;
}

//  //////////////  MEPA driver_init_structure//////
mepa_bool_t lan80xx_driver_check(const mepa_device_t   *dev)
{
    for (uint8_t indx = 0; indx < LAN80XX_DRIVERS_COUNT; indx++) {
        if (dev->drv->id == lan80xx_ids[indx]) {
            return TRUE;
        }
    }
    return FALSE;
}

static void lan80xx_driver_create(uint32_t id, mepa_driver_t *drv)
{
    T_D(MEPA_TRACE_GRP_GEN, "\n Driver assign for phy id : 0x%x", id);
    mepa_bool_t ts_supported = TRUE;

    if (id == LAN80XX_DEV_ID_8262 || id == LAN80XX_DEV_ID_8022 || id == LAN80XX_DEV_ID_8042) {
        ts_supported = FALSE;
    }
    memset(drv, 0, sizeof(mepa_driver_t));

    drv->id                               = id;
    drv->mask                             = 0x00FFFF;
    drv->mepa_driver_delete               = lan80xx_delete;
    drv->mepa_driver_reset                = lan80xx_reset;
    drv->mepa_driver_poll                 = lan80xx_poll;
    drv->mepa_driver_probe                = lan80xx_probe;
    drv->mepa_driver_conf_set             = lan80xx_conf_set;
    drv->mepa_driver_conf_get             = lan80xx_conf_get;
    drv->mepa_driver_aneg_restart         = lan80xx_aneg_restart;
    drv->mepa_driver_line_status_get      = lan80xx_line_status_get;
    drv->mepa_driver_if_get               = lan80xx_if_get;
    drv->mepa_driver_if_set               = lan80xx_if_set;
    drv->mepa_driver_power_set            = lan80xx_power_set;
    drv->mepa_driver_clause45_read        = lan80xx_clause45_read;
    drv->mepa_driver_clause45_write       = lan80xx_clause45_write;
    drv->mepa_driver_loopback_set         = lan80xx_loopback_set;
    drv->mepa_driver_loopback_get         = lan80xx_loopback_get;
    drv->mepa_driver_gpio_mode_set        = lan80xx_gpio_mode_set;
    drv->mepa_driver_gpio_out_set         = lan80xx_gpio_write;
    drv->mepa_driver_gpio_in_get          = lan80xx_gpio_read;
    drv->mepa_driver_link_base_port       = lan80xx_link_base_port;
    drv->mepa_driver_phy_i2c_read         = lan80xx_phy_i2c_read;
    drv->mepa_driver_phy_i2c_write        = lan80xx_phy_i2c_write;
    drv->mepa_driver_phy_info_get         = lan80xx_phy_info_get;
    drv->mepa_driver_prbs_set             = lan80xx_prbs_set;
    drv->mepa_driver_prbs_get             = lan80xx_prbs_get;
    drv->mepa_driver_prbs_monitor_set     = lan80xx_prbs_monitor_set;
    drv->mepa_driver_prbs_monitor_get     = lan80xx_prbs_monitor_get;
    drv->mepa_driver_chip_temp_get        = lan80xx_chip_temp_get;
    drv->mepa_driver_warmrestart_conf_get = lan80xx_restart_conf_get;
    drv->mepa_driver_warmrestart_conf_set = lan80xx_restart_conf_set;
    drv->mepa_driver_warmrestart_conf_end = lan80xx_restart_conf_end;
    drv->mepa_driver_capability           = lan80xx_phy_capability;
    drv->mepa_driver_debug_info_dump      = lan80xx_debug_info_dump;
    drv->mepa_driver_synce_clock_conf_set = lan80xx_synce_clk_conf_set;
    drv->mepa_driver_framepreempt_set     = lan80xx_framepreempt_set;
    drv->mepa_driver_framepreempt_get     = lan80xx_framepreempt_get;

    if (ts_supported == TRUE) {
        drv->mepa_ts                      = &lan80xx_ts_drivers;
    }

#ifdef MEPA_LAN80XX_MSEC
    if (id == LAN80XX_DEV_ID_8044 ||
        id == LAN80XX_DEV_ID_8042 ||
        id == LAN80XX_DEV_ID_8024 ||
        id == LAN80XX_DEV_ID_8022 ||
        id == LAN80XX_DEV_ID_8268 ||
        id == LAN80XX_DEV_ID_8264 ||
        id == LAN80XX_DEV_ID_8262) {
        drv->mepa_macsec = &lan80xx_macsec_drivers;
    }
#endif
}


mepa_drivers_t mepa_lan80xx_driver_init(void)
{
    static mepa_driver_t lan80xx_drivers[LAN80XX_DRIVERS_COUNT];
    uint8_t index = 0;

    for (index = 0; index < LAN80XX_DRIVERS_COUNT; index++) {
        lan80xx_driver_create(lan80xx_ids[index], &lan80xx_drivers[index]);
    }

    mepa_drivers_t result;
    result.phy_drv = lan80xx_drivers;
    result.count = LAN80XX_DRIVERS_COUNT;

    return result;
}
