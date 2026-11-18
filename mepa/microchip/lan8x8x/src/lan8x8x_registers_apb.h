// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef PHY_DEFINES_APB_H
#define PHY_DEFINES_APB_H

#include <phy_defines.h>

#define T1_APB_1G_IEEE_PMA_PMD                 (uint16_t)(0x0U)
#define T1_APB_1G_IEEE_PMA_PMD_CTRL_1          (uint16_t)(T1_APB_1G_IEEE_PMA_PMD)
#define T1_APB_1G_IEEE_PMA_PMD_STS_1           (uint16_t)(T1_APB_1G_IEEE_PMA_PMD + 0x1U)
#define T1_APB_1G_IEEE_PMA_PMD_BT1_CTRL        (uint16_t)(T1_APB_1G_IEEE_PMA_PMD + 0x234U)
#define T1_APB_1G_IEEE_PMA_PMD_BT1_STAT        (uint16_t)(T1_APB_1G_IEEE_PMA_PMD + 0x241U)

#define T1_APB_1G_E100T1_PMD                   (uint16_t)(0x420U)
#define T1_APB_1G_E100T1_PMD_ADPLL_CFG_0       T1_APB_1G_E100T1_PMD

#define T1_APB_1G_E1000T1_PMD                  (uint16_t)(0x440U)
#define T1_APB_1G_E1000T1_PMD_LCPLL_CFG_0      T1_APB_1G_E1000T1_PMD

#define T1_APB_1G_E100T1_PMA                   (uint16_t)(0x480U)
#define T1_APB_1G_E100T1_PMA_SQI               (uint16_t)(T1_APB_1G_E100T1_PMA + 0xCU)
#define T1_APB_1G_E100T1_PMA_ADFE_CFG2         (uint16_t)(T1_APB_1G_E100T1_PMA + 0x15U)
#define T1_APB_1G_E100T1_PMA_ADFE_CFG3         (uint16_t)(T1_APB_1G_E100T1_PMA + 0x16U)

#define T1_APB_1G_IRQ                          (uint16_t)(0x540U)
#define T1_APB_1G_IRQ_FUNC_STS                  T1_APB_1G_IRQ
#define T1_APB_1G_IRQ_FUNC_MSK                  (uint16_t)(T1_APB_1G_IRQ + 0x1U)
#define T1_APB_1G_IRQ_FUNC_CLR                  (uint16_t)(T1_APB_1G_IRQ + 0x2U)

#define T1_APB_1G_E1000T1_PMA                  (uint16_t)(0x600U)
#define T1_APB_1G_E1000T1_PMA_SQI              (uint16_t)(T1_APB_1G_E1000T1_PMA + 0x10U)
#define T1_APB_1G_E1000T1_PMA_ADFE_CFG3        (uint16_t)(T1_APB_1G_E1000T1_PMA + 0x1AU)

#define T1_APB_1G_TOP_CTRL                     (uint16_t)(0x640U)
#define T1_APB_1G_TOP_CTRL_CONFIG              (uint16_t)(T1_APB_1G_TOP_CTRL + 0x1U)
#define T1_APB_1G_TOP_CTRL_TC10_EN_SLEEP_CAP   (uint16_t)(T1_APB_1G_TOP_CTRL + 0xAU)

#define T1_APB_CD_CFG                          (uint16_t)(T1_APB_1G_TOP_CTRL + 0x18U)
#define T1_APB_100T1_CABLE_DIAG                (uint16_t)(T1_APB_1G_TOP_CTRL + 0xCU)

#define T1_APB_1G_IEEE_PCS                     (uint16_t)(0x800U)
#define T1_APB_1G_IEEE_PCS_CTRL1               T1_APB_1G_IEEE_PCS
#define T1_APB_1G_IEEE_PCS_STS1                (uint16_t)(T1_APB_1G_IEEE_PCS + 0x1U)
#define T1_APB_1G_E100T1_PCS                   (uint16_t)(0xC00U)
#define T1_APB_1G_E100T1_REMOTE_LPBK           T1_APB_1G_E100T1_PCS

#define T1_APB_1G_E1000T1_PCS                  (uint16_t)(0xCC0U)
#define T1_APB_1G_E1000T1_PCS_EN_REG           T1_APB_1G_E1000T1_PCS
#define T1_APB_1G_E1000T1_PCS_E1000M_STS       (uint16_t)(T1_APB_1G_E1000T1_PCS + 0x8U)
#define T1_APB_1G_E1000T1_REMOTE_LPBK          (T1_APB_1G_E1000T1_PCS + 0x11U)
#define T1_APB_REMOTE_LPBK_EN                  0x1U // Remote loopback enable, in both REMOTE_LPBK registers

#define T1_APB_1G_IEEE_ANEG                     (uint16_t)(0x1800U)
#define T1_APB_1G_IEEE_ANEG_CTL                 (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x80U)
#define T1_APB_1G_IEEE_ANEG_STS                 (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x81U)
#define T1_APB_1G_IEEE_ANEG_ADV_L               (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x82U)
#define T1_APB_1G_IEEE_ANEG_ADV_M               (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x83U)
#define T1_APB_1G_IEEE_ANEG_LP_L                (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x85U)
#define T1_APB_1G_IEEE_ANEG_LP_M                (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x86U)
#define T1_APB_1G_IEEE_ANEG_LP_H                (uint16_t)(T1_APB_1G_IEEE_ANEG + 0x87U)

#define T1_APB_AUTONEG_STATUS                   (uint16_t)(0x1C01U)
#define T1_APB_AUTONEG_STS_RESOL_1000M          BIT(4)
#define T1_APB_AUTONEG_STS_RESOL_100M           BIT(3)
#define T1_APB_AUTONEG_STS_MS_CFG_FAULT         BIT(2)
#define T1_APB_AUTONEG_STS_CFG_AS_MASTER        BIT(1)
#define T1_APB_AUTONEG_STS_RESOL_DONE           BIT(0)

#define T1_APB_TC10_PORT_REG                    (uint16_t)(0x1AU)

#define T1_APB_TC10_WKP_PORT_CTL0               (uint16_t)(0x0000U)
#define TC10_APB_PORT_CTL0_SLEEP_AUTO_ABORT     BIT(5)
#define TC10_APB_PORT_CTL0_WUP_AUTO_FWD_EN      BIT(2)

#define T1_APB_TC10_WKP_PORT_CTL3               (uint16_t)(0x0003U)
#define T1_APB_TC10_WKP_PORT_INT_STS            (uint16_t)(0x0005U)

#endif //PHY_DEFINES_APB_H
