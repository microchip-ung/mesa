// Copyright (c) 2004-2025 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <string.h>

#include <mepa_driver.h>
#include <lan867a_private.h>
#include <lan867a_registers.h>

// LAN867A Driver MEPA T1S APIs.

static mepa_rc lan867a_t1s_set_plca_config(struct mepa_device *dev,
                                                 const mepa_t1s_plca_cfg_t cfg)
{
    mepa_rc rc;

    MEPA_ENTER(dev);

    rc = lan867a_phy_t1s_set_plca_config(dev, cfg);

    MEPA_EXIT(dev);

    return rc;
}

static mepa_rc lan867a_t1s_get_plca_config(struct mepa_device *dev,
                                                 mepa_t1s_plca_cfg_t *const cfg)
{
    phy_data_t *pdata = dev->data;

    MEPA_ENTER(dev);

    (void)memcpy(cfg, &pdata->t1s_cfg.plca_cfg, sizeof(mepa_t1s_plca_cfg_t));

    MEPA_EXIT(dev);

    return MEPA_RC_OK;
}

mepa_t1s_driver_t lan867a_t1s_driver = {
    .mepa_driver_t1s_set_plca_config = lan867a_t1s_set_plca_config,
    .mepa_driver_t1s_get_plca_config = lan867a_t1s_get_plca_config,
};
