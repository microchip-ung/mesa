// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef MEPA_KSZ9031_PRIVATE_H
#define MEPA_KSZ9031_PRIVATE_H

#include <microchip/ethernet/phy/api.h>

#define KSZ9131RN_MMD_COMMON_CTRL_REG   2
#define KSZ9131RN_RXC_DLL_CTRL          76
#define KSZ9131RN_TXC_DLL_CTRL          77
#define KSZ9131RN_DLL_DISABLE_DELAY     BIT(12)
#define KSZ9131RN_DLL_ENABLE_DELAY      0U
#define KSZ9131RN_DLL_MASK              BIT(12)

/* KSZ8061 PHY Control 1 register */
#define KSZ8061_PHY_CTRL1               0x1EU
#define KSZ8061_PHY_CTRL1_LINK          BIT(8)
#define KSZ8061_PHY_CTRL1_OP_MODE_M     0x7U
#define KSZ8061_OP_MODE_10_HDX          0x1U
#define KSZ8061_OP_MODE_100_HDX         0x2U
#define KSZ8061_OP_MODE_10_FDX          0x5U
#define KSZ8061_OP_MODE_100_FDX         0x6U

/* KSZ8051 Operation Mode Strap Status register */
#define KSZ8051_STRAP_STATUS            0x17U
#define KSZ8051_STRAP_STATUS_RMII       BIT(1)

/* KSZ8051 PHY Control 2 register */
#define KSZ8051_PHY_CTRL2               0x1FU
#define KSZ8051_PHY_CTRL2_RMII_50M      BIT(7) /* 1 = 50 MHz on XI, 0 = 25 MHz and REF_CLK out */

#endif
