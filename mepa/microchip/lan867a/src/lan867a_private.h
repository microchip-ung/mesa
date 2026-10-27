// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef LAN867A_PRIVATE_H
#define LAN867A_PRIVATE_H

#include <stdbool.h>
#include <mepa_utils.h>

#define LAN867A_PHY_ID_MAX      1U
#define LAN867A_PHY_ID          0x0007c270U
#define LAN867A_PHY_ID_MASK     0xFFFFFFF0U

#define LAN867A_PHY_MMD_DEVAD(addr)     (((addr) >> 16U) & 0x001FU)
#define LAN867A_PHY_REG_ADDR(addr)      ((addr) & 0xFFFFU)

#ifdef MEPA_LAN867A_PHY_MAX
#define MAX_LAN867A_PHY MEPA_LAN867A_PHY_MAX
#else
#define MAX_LAN867A_PHY 1U
#endif

#define LAN867A_CDIAGS_IDLE     0U
#define LAN867A_CDIAGS_INIT     1U
#define LAN867A_CDIAGS_START    2U
#define LAN867A_CDIAGS_RESULT   3U

typedef struct phy_t1s_config_t {
    mepa_t1s_plca_cfg_t plca_cfg;
} phy_t1s_cfg_t;

typedef struct {
    mepa_bool_t             init_done;
    mepa_port_no_t          port_no;
    mepa_port_interface_t   mac_if;
    mepa_media_interface_t  media_intf;
    mepa_conf_t             conf;
    mepa_loopback_t         loopback;
    mepa_phy_info_t         dev;
    mepa_cable_diag_result_t cdiags_result;
    uint8_t                 cdiags_state;
    uint16_t                cdiags_pcnt;
    mepa_bool_t             ctx_status;
    phy_t1s_cfg_t           t1s_cfg;
} phy_data_t;

extern mepa_t1s_driver_t lan867a_t1s_driver;

mepa_rc lan867a_miim_reg_read(mepa_device_t *const dev, uint8_t const offset, uint16_t *const value);
mepa_rc lan867a_miim_reg_write(mepa_device_t *const dev, uint8_t const offset, uint16_t const value);
mepa_rc lan867a_mmd_reg_read(mepa_device_t *const dev, uint8_t const devaddr, uint16_t const offset, uint16_t *const value);
mepa_rc lan867a_mmd_reg_write(mepa_device_t *const dev, uint8_t const devaddr, uint16_t const offset, uint16_t const value);
mepa_rc lan867a_xrcv_clause22_read(struct mepa_device *dev, uint32_t address, uint16_t *const value);
mepa_rc lan867a_xrcv_clause22_write(struct mepa_device *dev, uint32_t address, uint16_t const value);
mepa_rc lan867a_xrcv_clause22_rmw(struct mepa_device *dev, uint32_t address, uint16_t const mask, uint16_t const value);
mepa_rc lan867a_phy_conf_set(mepa_device_t *dev, const mepa_conf_t *config);
mepa_rc lan867a_get_link_status(mepa_device_t *const dev, mepa_status_t *const status);
mepa_rc lan867a_phy_t1s_set_plca_config(struct mepa_device *dev, const mepa_t1s_plca_cfg_t cfg);
mepa_rc lan867a_phy_sqi_read(mepa_device_t *dev, uint32_t *const value);
mepa_rc lan867a_phy_cable_diag_start(mepa_device_t *dev, int32_t mode, mepa_bool_t async);
mepa_rc lan867a_phy_cable_diag_get(mepa_device_t *dev, mepa_cable_diag_result_t *result);
mepa_rc lan867a_phy_cable_diag_stop_async(mepa_device_t *dev);
mepa_rc lan867a_phy_cable_diag_poll(mepa_device_t *dev);
mepa_rc lan867a_phy_loopback_set(mepa_device_t *dev, const mepa_loopback_t *loopback);

#endif //LAN867A_PRIVATE_H
