// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <string.h>
#include <stdbool.h>

#include <mepa_driver.h>
#include <lan866x_private.h>
#include <lan866x_registers.h>
#include <lan8679_registers.h>

/* LAN866X is a Single-Port 10BASE-T1S Ethernet Phy */

#ifdef MEPA_LAN866X_STATIC_MEM
static mepa_device_t lan866x_device[MAX_LAN866X_PHY];
static phy_data_t lan866x_data[MAX_LAN866X_PHY];
#endif

// MEPA APIs
static mepa_rc lan866x_mmd_reg_rd(mepa_device_t *dev, uint32_t addr, uint16_t *const value)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_mmd_reg_read(dev, (uint8_t)LAN866X_PHY_MMD_DEVAD(addr), (uint16_t)LAN866X_PHY_REG_ADDR(addr), value);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_mmd_reg_wr(mepa_device_t *dev, uint32_t addr, uint16_t value)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_mmd_reg_write(dev, (uint8_t)LAN866X_PHY_MMD_DEVAD(addr), (uint16_t)LAN866X_PHY_REG_ADDR(addr), value);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_reg_read(mepa_device_t *dev, uint32_t addr, uint16_t *const value)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_miim_reg_read(dev, (uint16_t)addr, value);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_reg_write(mepa_device_t *dev, uint32_t addr, uint16_t value)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_miim_reg_write(dev, (uint16_t)addr, value);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_delete(mepa_device_t *dev)
{
    mepa_rc rc = MEPA_RC_OK;

    if (dev == NULL || dev->data == NULL)
    {
        return MEPA_RC_ERR_PARM;
    }
#ifdef MEPA_LAN866X_STATIC_MEM
    memset(dev, 0, sizeof(mepa_device_t));
    memset(dev->data, 0, sizeof(phy_data_t));
#else
    rc = mepa_delete_int(dev);
#endif

    return rc;
}

static mepa_device_t *lan866x_probe(mepa_driver_t *drv,
                                    const mepa_callout_t    MEPA_SHARED_PTR *callout,
                                    struct mepa_callout_ctx MEPA_SHARED_PTR *callout_ctx,
                                    struct mepa_board_conf                  *conf)
{
    mepa_rc rc;
    uint32_t xrcv_phy_id;
    phy_data_t *pdata = NULL;
    mepa_device_t *pdev = NULL;
    uint16_t val1 = 0, val2 = 0;

#ifdef MEPA_LAN866X_STATIC_MEM
    uint8_t pidx = 0;

    for (pidx = 0; pidx < MAX_LAN866X_PHY; pidx++)
    {
        if (lan866x_data[pidx].ctx_status)
        {
            continue;
        }
        pdata = &lan866x_data[pidx];
        pdev = &lan866x_device[pidx];
        pdata->t1s_cfg.plca_cfg.node_id = 0U;
        pdev->data = (void *)pdata;
        break;
    }
    if (pidx == MAX_LAN866X_PHY) {
        return NULL;
    }
#else
    pdev = mepa_create_int(drv, callout, callout_ctx, conf, (int32_t)(sizeof(phy_data_t)));
    if (pdev == NULL) {
        return NULL;
    }
    pdata = pdev->data;
    pdata->t1s_cfg.plca_cfg.node_id = 0U;
#endif

    pdev->drv = drv;
    pdev->callout = callout;
    pdev->callout_ctx = callout_ctx;

    pdata->port_no = conf->numeric_handle;
    pdata->mac_if = MESA_PORT_INTERFACE_MII;
    pdata->media_intf = MESA_PHY_MEDIA_IF_T1S_10FX;
    pdata->conf.man_neg = MEPA_MANUAL_NEG_REF;
    pdata->conf.admin.enable = true;
    pdata->conf.speed = MESA_SPEED_10M;
    pdata->conf.fdx = false;
    pdata->t1s_cfg.plca_cfg.node_count = 8;
    pdata->t1s_cfg.plca_cfg.plca_enable = true;
    pdata->t1s_cfg.plca_cfg.tx_oppr_timer = 32;
    pdata->t1s_cfg.plca_cfg.max_burst_cnt = 0;
    pdata->t1s_cfg.plca_cfg.burst_timer = 128;
    pdata->ctx_status = true;
    pdata->cdiags_result.status[0] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    pdata->cdiags_result.status[1] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    pdata->cdiags_result.status[2] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;
    pdata->cdiags_result.status[3] = MEPA_CABLE_DIAG_STATUS_UNKNOWN;

    MEPA_RC_GOTO(rc, lan866x_miim_reg_read(pdev, LAN866X_PHY_ID1_REG, (uint16_t *)&val2));

    pdata->dev.part_number = (uint8_t)LAN866X_MODEL(val2);
    pdata->dev.revision = (uint8_t)LAN866X_REV(val2);

    // Temp workaround by adding 2-dummy reads as first two xrcv access are failing after POR
    (void)lan866x_xrcv_clause22_read(pdev, LAN8679_PHY_ID1_REG, &val1);
    (void)lan866x_xrcv_clause22_read(pdev, LAN8679_PHY_ID1_REG, &val1);

    // Get Tranceiver PHY ID
    MEPA_RC_GOTO(rc, lan866x_xrcv_clause22_read(pdev, LAN8679_PHY_ID1_REG, &val1));
    MEPA_RC_GOTO(rc, lan866x_xrcv_clause22_read(pdev, LAN8679_PHY_ID2_REG, &val2));

    xrcv_phy_id = ((uint32_t)val1 << 16) | val2;

    if ((xrcv_phy_id & LAN8679_PHY_ID_MASK) != LAN8679_PHY_ID) {
        MEPA_RC_GOTO(rc, lan866x_delete(pdev));
        return NULL;
    }

    pdata->init_done = true;

    T_I(MEPA_TRACE_GRP_GEN, "LAN866X driver probed for port %u  \r\n", pdata->port_no);

    return pdev;

error:
    return NULL;
}

static mepa_rc lan866x_conf_get(mepa_device_t *dev, mepa_conf_t *const config)
{
    phy_data_t *data = (phy_data_t *)dev->data;

    MEPA_ENTER(dev);

    (void)memcpy(config, &(data->conf), sizeof(mepa_conf_t));

    MEPA_EXIT(dev);

    return MEPA_RC_OK;
}

static mepa_rc lan866x_media_get(struct mepa_device *dev, mepa_media_interface_t *media_if)
{
   phy_data_t *data = (phy_data_t *)dev->data;

   MEPA_ENTER(dev);

   *media_if = data->media_intf;

   MEPA_EXIT(dev);

   return MEPA_RC_OK;
}

static mepa_rc lan866x_if_get(struct mepa_device *dev, mepa_port_speed_t speed,
                                    mepa_port_interface_t *mac_if)
{
   phy_data_t *data = (phy_data_t *)dev->data;

   MEPA_ENTER(dev);

   *mac_if = data->mac_if;

   MEPA_EXIT(dev);

   return MEPA_RC_OK;
}

static mepa_rc lan866x_conf_set(mepa_device_t *dev, const mepa_conf_t *config)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_conf_set(dev, config);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_reset(mepa_device_t *dev, const mepa_reset_param_t *rst_conf)
{
    uint16_t val = 0;
    mepa_rc rc;
    phy_data_t *data = (phy_data_t *) dev->data;

    MEPA_ENTER(dev);

    T_I( MEPA_TRACE_GRP_GEN, "Initializing PHY! \r\n");

    MEPA_RC_GOTO(rc, lan866x_miim_reg_read(dev, LAN866X_BASIC_CONTROL_REG, &val));
    MEPA_RC_GOTO(rc, lan866x_miim_reg_write(dev, LAN866X_BASIC_CONTROL_REG, (val | LAN866X_BASIC_CONTROL_RESET)));

    // Reconfigure the phy after reset
    MEPA_RC_GOTO(rc, lan866x_phy_t1s_set_plca_config(dev, data->t1s_cfg.plca_cfg));
    MEPA_RC_GOTO(rc, lan866x_phy_conf_set(dev, &data->conf));

error:
    MEPA_EXIT(dev);
    return rc;
}

static mepa_rc lan866x_poll(mepa_device_t *dev, mepa_status_t *status)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_get_link_status(dev, status);

    MEPA_EXIT(dev);

    return rc;
}

static uint32_t lan866x_capability(mepa_device_t *dev, uint32_t capability)
{
    uint32_t c;

    switch (capability) {
        case MEPA_CAP_TS_NONE:
            c = 1;
            break;
        default:
            c = 0;
            break;
    }

    return c;
}

static mepa_rc lan866x_info_get(mepa_device_t *dev, mepa_phy_info_t *const phy_info)
{
    mepa_rc rc = MEPA_RC_ERROR;

    phy_data_t *data = (phy_data_t *)(dev->data);

    if (data->init_done)
    {
        MEPA_ENTER(dev);
        phy_info->part_number = data->dev.part_number;
        phy_info->revision = data->dev.revision;
        phy_info->manufactor_name = "Microchip";
        phy_info->model_name = "LAN866x";
        /* This is just to support backwards compatibility */
        if (lan866x_capability(dev, MEPA_CAP_TS_NONE)) {
            phy_info->cap = MEPA_CAP_TS_MASK_NONE;
        }

        MEPA_EXIT(dev);
        rc = MEPA_RC_OK;
    }

    return rc;
}

static mepa_rc lan866x_debug_info(struct mepa_device *dev,
                                  lmu_ss_t *const ss,
                                  const mepa_debug_info_t   *const info)
{
    mepa_rc rc = MEPA_RC_ERROR;

    if (dev != NULL && ss != NULL && info != NULL) {
        phy_data_t *data = (phy_data_t *)dev->data;
        mepa_t1s_plca_cfg_t *p;

        if (data == NULL) {
            goto out;
        }

        // PHY Debugging
        switch (info->group) {
        case MEPA_DEBUG_GROUP_ALL:
        case MEPA_DEBUG_GROUP_PHY:
            MEPA_ENTER(dev);
            data = (phy_data_t *)dev->data;
            p = &data->t1s_cfg.plca_cfg;
            pr("PLCA mode  : %s\n", p->plca_enable ? "Enabled" : "Disabled");
            pr("Node count : %u\n", p->node_count);
            pr("Node id    : %u\n", p->node_id);
            pr("TO timer   : %u\n", p->tx_oppr_timer);
            pr("Max burst  : %u\n", p->max_burst_cnt);
            pr("Burst timer: %u\n", p->burst_timer);
            MEPA_EXIT(dev);
            rc = MEPA_RC_OK;
            break;
        default:
            rc = MEPA_RC_OK;
            break;
        }
    }

out:
    return rc;
}

mepa_rc lan866x_sqi_read(mepa_device_t *dev, uint32_t *const value)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_sqi_read(dev, value);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_cable_diag_start(mepa_device_t *dev, int32_t mode)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_cable_diag_start(dev, mode, false);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_cable_diag_get(mepa_device_t *dev, mepa_cable_diag_result_t *result)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_cable_diag_get(dev, result);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_cable_diag_start_async(mepa_device_t *dev, int32_t mode)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_cable_diag_start(dev, mode, true);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_cable_diag_stop_async(mepa_device_t *dev)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_cable_diag_stop_async(dev);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_cable_diag_poll(mepa_device_t *dev)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_cable_diag_poll(dev);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_loopback_set(mepa_device_t *dev, const mepa_loopback_t *loopback)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan866x_phy_loopback_set(dev, loopback);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan866x_loopback_get(mepa_device_t *dev, mepa_loopback_t *loopback)
{
    phy_data_t *data = (phy_data_t *)dev->data;

    MEPA_ENTER(dev);

    (void)memcpy(loopback, &data->loopback, sizeof(mepa_loopback_t));

    MEPA_EXIT(dev);

    return MEPA_RC_OK;
}

mepa_drivers_t mepa_lan866x_driver_init(void)
{
    mepa_drivers_t result;
    static mepa_driver_t lan866x_driver[LAN866X_PHY_ID_MAX] = {
        {
            // Device ID and Mask
            .id = LAN866X_PHY_ID,
            .mask = LAN866X_PHY_ID_MASK,

            // Driver APIs
            .mepa_driver_probe              = lan866x_probe,
            .mepa_driver_delete             = lan866x_delete,
            .mepa_driver_reset              = lan866x_reset,
            .mepa_driver_poll               = lan866x_poll,
            .mepa_driver_conf_set           = lan866x_conf_set,
            .mepa_driver_conf_get           = lan866x_conf_get,
            .mepa_driver_if_get             = lan866x_if_get,
            .mepa_driver_media_get          = lan866x_media_get,
            .mepa_driver_clause22_read      = lan866x_reg_read,
            .mepa_driver_clause22_write     = lan866x_reg_write,
            .mepa_driver_clause45_read      = lan866x_mmd_reg_rd,
            .mepa_driver_clause45_write     = lan866x_mmd_reg_wr,
            .mepa_driver_capability         = lan866x_capability,
            .mepa_driver_phy_info_get       = lan866x_info_get,
            .mepa_driver_debug_info_dump    = lan866x_debug_info,
            .mepa_driver_sqi_read           = lan866x_sqi_read,
            .mepa_driver_cable_diag_start   = lan866x_cable_diag_start,
            .mepa_driver_cable_diag_get     = lan866x_cable_diag_get,
            .mepa_driver_cable_diag_start_async = &lan866x_cable_diag_start_async,
            .mepa_driver_cable_diag_stop_async  = &lan866x_cable_diag_stop_async,
            .mepa_driver_cable_diag_poll    = &lan866x_cable_diag_poll,
            .mepa_driver_loopback_set       = lan866x_loopback_set,
            .mepa_driver_loopback_get       = lan866x_loopback_get,
            .mepa_t1s                       = &lan866x_t1s_driver,
        },
    };
    result.phy_drv = &lan866x_driver[0];
    result.count = LAN866X_PHY_ID_MAX;

    return result;
}
