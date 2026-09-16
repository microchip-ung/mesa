// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef LAN8679_REGISTERS_H
#define LAN8679_REGISTERS_H

#define LAN8679_PHY_ID_MASK         (0xFFFFF0U)
#define LAN8679_PHY_ID              (0x7C210U)

#define LAN8679_MIIMCTL_REG         (uint8_t)0x00U
#define LAN8679_MIIMCTL_RESET       (uint16_t)0x8000U
#define LAN8679_MIIMCTL_LOOPBACK    (uint16_t)0x4000U

#define LAN8679_PHY_ID1_REG         (uint8_t)0x02U
#define LAN8679_PHY_ID2_REG         (uint8_t)0x03U
#define LAN8679_PHY_ID2_MODEL(x)    (uint16_t)((x & ((uint16_t)0x03F0U)) >> 4U)
#define LAN8679_PHY_ID2_REV(x)      (uint16_t)(x & 0x000FU)

#define LAN8679_PMDCTL_REG          (uint8_t)0x10U
#define LAN8679_PMDCTL_TPREFN       (uint16_t)0x0002U
#define LAN8679_PMDCTL_TPEN         (uint16_t)0x0001U

#define LAN8679_XCVRCTLSTS_REG      (uint8_t)0x11U
#define LAN8679_XCVRCTLSTS_WIPOL    (uint16_t)0x0100U
#define LAN8679_XCVRCTLSTS_WKINEN   (uint16_t)0x0080U
#define LAN8679_XCVRCTLSTS_TXWKEN   (uint16_t)0x0040U
#define LAN8679_XCVRCTLSTS_MDIWKEN  (uint16_t)0x0020U


#define LAN8679_XCVR_CTRL_STS_REG       (uint8_t)0x11U
#define LAN8679_CFGPTRCTL_REG           (uint8_t)0x13U
#define LAN8679_XCVR_ANALOG_SET_0_REG   (uint8_t)0x16U
#define LAN8679_SIG_DET_IDAD_TX_MASK    (uint16_t)0x0003U

#define LAN8679_XCVR_ANALOG_SET_2_REG   (uint8_t)0x18U
#define LAN8679_XCVR_ANALOG_SET_4_REG   (uint8_t)0x1AU
#define LAN8679_XCVR_ANALOG_SET_6_REG   (uint8_t)0x1CU
#define LAN8679_THLD_DEFAULT_1_MASK     (uint16_t)0x003FU

#define LAN8679_XCVR_ANALOG_SET_7_REG   (uint8_t)0x1DU

#endif //LAN8679_REGISTERS_H
