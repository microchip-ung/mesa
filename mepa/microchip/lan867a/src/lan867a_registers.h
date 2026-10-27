// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef LAN867A_REGISTERS_H
#define LAN867A_REGISTERS_H

#ifndef BIT
#define BIT(x)  ((uint16_t)0x1U << (x))
#endif

// PCS Registers
#define PHY_PCS                             (uint16_t)0x03U

// PMA PMD Registers
#define PHY_PMA_PMD                         (uint16_t)0x01U

// Vendor Registers
#define PHY_VENDOR                          (uint16_t)0x1FU

#define PHY_VENDOR_PLCA_CONTROL_0_REG       (uint16_t)0xCA01U
#define PLCA_CONTROL_0_PLCA_ENABLE          (uint16_t)(0x8000U)

#define PHY_VENDOR_PLCA_CONTROL_1_REG       (uint16_t)0xCA02U
#define PLCA_CONTROL_1_NODE_COUNT(x)        ((uint16_t)(x << 8) & 0xFF00U)

#define PHY_VENDOR_PLCA_TO_TIMER_REG        (uint16_t)0xCA04U

#define PHY_VENDOR_PLCA_BURST_MODE_REG      (uint16_t)0xCA05U
#define PLCA_BURST_MODE_MAC_BC(x)           ((uint16_t)(x << 8) & 0xFF00U)


#define APB_OFST(x, y)                      ((x + y) * 4U)
#define XRCV_OFST(x)                        (uint16_t)(0xD200U + x)

#define APB_PHY_PCS_OFST(x)                 APB_OFST(0x00000U, x)
#define APB_PHY_PMA_PMD_OFST(x)             APB_OFST(0x10000U, x)
#define APB_PHY_VENDOR_OFST(x)              APB_OFST(0x20000U, x)
#define APB_PHY_STDR_OFST(x)                APB_OFST(0x30000U, x)
#define APB_XRCV_OFST(x)                    APB_OFST(XRCV_OFST, x)

#define APB_MMD_OFST(x, y)                  ((x == PHY_PMA_PMD ? APB_PHY_PMA_PMD_OFST(y) : \
                                            (x == PHY_PCS ? APB_PHY_PCS_OFST(y) : \
                                            (x == PHY_VENDOR ? APB_PHY_VENDOR_OFST(y) : 0x0))))

/* SMI Basic Constrol and Status Registers */
#define LAN867A_BASIC_CONTROL_REG               (uint8_t)0x00U
#define LAN867A_BASIC_CONTROL_RESET             (uint16_t)0x8000U
#define LAN867A_BASIC_CONTROL_LOOBPACK          (uint16_t)0x4000U
#define LAN867A_BASIC_CONTROL_SPEED_SEL_LSB     (uint16_t)0x2000U
#define LAN867A_BASIC_CONTROL_AUTONEG_EN        (uint16_t)0x1000U
#define LAN867A_BASIC_CONTROL_POWER_DOWN        (uint16_t)0x0800U
#define LAN867A_BASIC_CONTROL_ISOLATE_EN        (uint16_t)0x0400U
#define LAN867A_BASIC_CONTROL_AUTONEG_RESTART   (uint16_t)0x0200U
#define LAN867A_BASIC_CONTROL_DUPLEX_MODE       (uint16_t)0x0100U
#define LAN867A_BASIC_CONTROL_SPEED_SEL_MSB     (uint16_t)0x0040U


#define LAN867A_BASIC_STATUS_REG            (uint8_t)0x01U

#define LAN867A_PHY_ID0_REG                 (uint8_t)0x02U

#define LAN867A_PHY_ID1_REG                 (uint8_t)0x03U

#define LAN867A_MMDCTRL_REG                 (uint8_t)0x0DU
#define MMDCTRL_ADDRESS                     ((uint16_t)0x0U << 14U)
#define MMDCTRL_NO_POST_INC                 ((uint16_t)0x1U << 14U)
#define MMDCTRL_POST_INC_RW                 ((uint16_t)0x2U << 14U)
#define MMDCTRL_POST_INC_W                  ((uint16_t)0x3U << 14U)

#define LAN867A_MMDAD_REG                   (uint8_t)0x0EU

#define LAN867A_LINK_STATUS_CTRL_REG        (uint8_t)0x15U
#define LAN867A_LINK_STATUS_CTRL_SRC        (uint8_t)0x7U
#define LAN867A_LINK_STATUS_CTRL_FW_LINK    (uint8_t)0x8U
#define LAN867A_LINK_STATUS_CTRL_SRC_PLCA   (uint8_t)0x1U
#define LAN867A_LINK_STATUS_CTRL_SRC_SEM    (uint8_t)0x2U
#define LAN867A_LINK_STATUS_CTRL_SRC_PKT    (uint8_t)0x3U

#define LAN867A_REV(x)                      ((x) & 0xFU)
#define LAN867A_MODEL(x)                    (((x) & 0x03F0U) >> 4U)
#define LAN867A_OUI(x, y)                   (((x) << 2U) & 0x0003FFFCU) | (((y) & 0x0000FC00U) << 18U)


/* Vendor Registers */
#define LAN867A_HDD_REG                                 (uint16_t)0xCC01U
#define LAN867A_HDD_CTRL                                BIT(15)
#define LAN867A_HDD_READY                               BIT(14)
#define LAN867A_HDD_START_CTRL                          BIT(13)
#define LAN867A_HDD_VALID                               BIT(2)
#define LAN867A_HDD_SHORT_OPEN_ST_MASK                  (0x03U)
#define LAN867A_HDD_SHORT_OPEN_ST(x)                    ((x) & LAN867A_HDD_SHORT_OPEN_ST_MASK)
#define LAN867A_HDD_STATUS_OK                           (0x00U)
#define LAN867A_HDD_STATUS_OPEN                         (0x01U)
#define LAN867A_HDD_STATUS_SHORT                        (0x02U)
#define LAN867A_HDD_STATUS_UNKNOWN                      (0x03U)

#define LAN867A_DCQ_SQI_REG                             (uint16_t)0xCC03U
#define LAN867A_DCQ_SQI_UPDATE                          BIT(15)
#define LAN867A_DCQ_SQI_MASK                            (0x07U)
#define LAN867A_DCQ_SQI_VALUE(x)                        ((x) & LAN867A_DCQ_SQI_MASK)

#define LAN867A_DCQ_SQI_PLUS_REG                        (uint16_t)0xCC04U
#define LAN867A_DCQ_SQI_PLUS_UPDATE                     BIT(15)
#define LAN867A_DCQ_SQI_PLUS_MASK                       (0x1FU << 3U)
#define LAN867A_DCQ_SQI_PLUS_VALUE(x)                   (((x) >> 3U) & 0x1FU)

#define LAN867A_OASQI_JITTER_CONTROL0_REG               (uint16_t)0xCD1CU
#define LAN867A_SQI_STATISTIC_AUTO_MODE                 BIT(8)
#define LAN867A_SQI_JITTER_CAL_PERIOD_MASK              (0x03U << 6U)
#define LAN867A_SQI_JITTER_CAL_PERIOD(x)                (((x) & 0x03U) << 6U)
#define LAN867A_SQI_SCR_SEL_MASK                        (0x07U << 3U)
#define LAN867A_SQI_SCR_SEL(x)                          (((x) & 0x07U) << 3U)
#define LAN867A_SQI_STATISTIC_AUTO                      BIT(1)
#define LAN867A_SQI_STATISTIC_EN                        BIT(0)

#endif // LAN867A_REGISTERS_H
