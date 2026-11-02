// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef PHY_LIB_H
#define PHY_LIB_H

#include "phy_defines.h"

struct phy_reg_dbg {
    const char *string;
    u8 mmd;
    u16 reg;
};

struct phy_apb_reg_dbg {
    const char            *string;
    mepa_regacc_apb_idx_t idx;
    uint32_t              reg;
};

typedef struct {
    mepa_bool_t     dis_macsec;
    mepa_bool_t     dis_100;
    mepa_bool_t     dis_1000;
    mepa_bool_t     dis_sgmii;
} phy_t1_otp_t;

mepa_rc phy_reg_rd(mepa_device_t *const phydev,
                   uint32_t const offset, uint16_t *const value);

mepa_rc phy_reg_wr(mepa_device_t *const phydev,
                   uint32_t const offset, uint16_t const value);

mepa_rc phy_reg_modify(mepa_device_t *const phydev,
                       uint32_t const offset, uint16_t const mask,
                       uint16_t const value);

mepa_rc phy_reg_set_bits(mepa_device_t *const phydev,
                         uint32_t const offset, uint16_t const value);

mepa_rc phy_reg_clear_bits(mepa_device_t *const phydev,
                           uint32_t const offset, uint16_t const value);

mepa_rc phy_mmd_reg_rd(mepa_device_t *const phydev,
                       uint32_t const dev, uint32_t const offset,
                       uint16_t *const value);

mepa_rc phy_mmd_reg_wr(mepa_device_t *const phydev,
                       uint32_t const dev, uint32_t const offset,
                       uint16_t const value);

mepa_rc phy_mmd_reg_modify(mepa_device_t *const phydev,
                           uint32_t const dev, uint32_t const offset,
                           uint16_t const mask, uint16_t const value);

mepa_rc phy_mmd_reg_clear_bits(mepa_device_t *const phydev,
                               uint32_t const dev, uint32_t const offset,
                               uint16_t const value);

mepa_rc phy_mmd_reg_set_bits(mepa_device_t *const phydev,
                             uint32_t const dev, uint32_t const offset,
                             uint16_t const value);

mepa_rc phy_mmd_reg_wr32(mepa_device_t *const dev, uint8_t const mmd,
                         uint32_t const offset, uint32_t value);

mepa_rc phy_mmd_reg_rd32(mepa_device_t *const dev, uint8_t const devad,
                         uint32_t const addr,
                         uint32_t *const value);

mepa_rc phy_mmd_reg_poll(mepa_device_t *const dev, uint8_t const devad,
                         uint16_t const addr, uint16_t match, uint16_t mask,
                         uint8_t cond, uint32_t to, uint16_t *val);

mepa_rc phy_mmd_reg_poll32(mepa_device_t *const dev, uint8_t const devad,
                           uint16_t const addr, uint32_t match, uint32_t mask,
                           uint8_t cond, uint32_t to, uint32_t *val);

mepa_rc phy_mmd_reg_mod32(mepa_device_t *const phydev,
                          uint8_t const dev, uint32_t const offset,
                          uint32_t const mask, uint32_t const value);

void phy_reg_dump(struct mepa_device *dev,
                  lmu_ss_t *const ss,
                  const struct phy_reg_dbg *const regs,
                  const uint8_t reglen, const uint8_t is_ms);

void phy_apb_reg_dump(struct mepa_device *dev,
                      lmu_ss_t *const ss,
                      const struct phy_apb_reg_dbg *const regs,
                      const uint8_t reglen);

mepa_rc phy_apb_reg_rd(mepa_device_t *const phydev,
                       mepa_regacc_apb_idx_t const dev,
                       uint32_t const offset,
                       uint32_t *const value);

mepa_rc phy_apb_reg_wr(mepa_device_t *const phydev,
                       mepa_regacc_apb_idx_t const dev,
                       uint32_t const offset,
                       uint32_t const value);

mepa_rc phy_apb_reg_modify(mepa_device_t *const phydev,
                           mepa_regacc_apb_idx_t const dev,
                           uint32_t const offset,
                           uint32_t const mask, uint32_t const value);

mepa_rc phy_apb_reg_clear_bits(mepa_device_t *const phydev,
                               mepa_regacc_apb_idx_t const dev,
                               uint32_t const offset,
                               uint32_t const value);

mepa_rc phy_apb_reg_set_bits(mepa_device_t *const phydev,
                             mepa_regacc_apb_idx_t const dev,
                             uint32_t const offset,
                             uint32_t const value);

mepa_rc phy_apb_reg_poll(mepa_device_t *const dev,
                         mepa_regacc_apb_idx_t const devad,
                         uint32_t const addr, uint32_t match, uint32_t mask,
                         uint8_t cond, uint32_t to, uint32_t *val);

mepa_bool_t phy_interface_rgmii(mesa_port_interface_t mac_if);
#endif //PHY_LIB_H
