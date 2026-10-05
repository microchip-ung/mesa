// Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef LAN8X8X_TC10_H
#define LAN8X8X_TC10_H

/* TC10 Common registers */
#define TC10_COM_REG_OFFSET    (0xC20U)
#define TC10_PORT_REG_OFFSET   (0xC30U)

#define T1_TOP_TC10_ENABLE_SLEEP_CAP        (0x8914U)
#define T1_TOP_TC10_ENABLE_SLEEP_CAP_EN     BIT(0)

#define TC10_COM_CTL0               (0x0U)
#define TC10_COM_CTL0_M             (BIT(0) | GENMASK(1, 2))
#define TC10_COM_CTL0_LFO_EN        BIT(6)
#define TC10_COM_CTL0_INH_EN_EN     BIT(1)
#define TC10_COM_CTL0_WK_IN_EN      BIT(0)
#define TC10_COM_CTL0_VAL   \
            (TC10_COM_CTL0_LFO_EN | \
             TC10_COM_CTL0_INH_EN_EN)

#define TC10_COM_FWD_CTL0                       (0x6U)
#define TC10_COM_FWD_CTL0_WK_IN_AUTO_FWD_EN     BIT(0)

#define TC10_COM_FWD_CTL1                       (0x7U)
#define TC10_COM_FWD_CTL1_WK_OUT_AUTO_FWD_EN    BIT(0)

/* TC10 Port specific registers */
#define TC10_PORT_CTL0                  (0x0U)
#define TC10_PORT_CTL0_SLEEP_AUTO_ABORT BIT(6)
#define TC10_PORT_CTL0_WUP_AUTO_FWD_EN  BIT(3)
#define TC10_PORT_CTL0_WK_MDI_EN        BIT(0)

#define TC10_PORT_CTL3                  (0x3U)
#define TC10_PORT_CTL3_WAKE_REQ         BIT(2)
#define TC10_PORT_CTL3_SLEEP_ABORT_REQ  BIT(1)
#define TC10_PORT_CTL3_SLEEP_REQ        BIT(0)

#define TC10_PORT_INT_STS               (0x8U)
#define TC10_PORT_INT_SLEEP_ENTERED     BIT(5)
#define TC10_PORT_INT_WUR_RECEIVED      BIT(4)
#define TC10_PORT_INT_DIS_ENTERED       BIT(3)
#define TC10_PORT_INT_WAKE              BIT(2)
#define TC10_PORT_INT_RCV_LPS           BIT(1)
#define TC10_PORT_INT_SLEEP_FAIL        BIT(0)

typedef struct {
    uint32_t                        com_offset;
    uint32_t                        port_offset;
    mepa_bool_t                     sleep_enable;
    mepa_tc10_wakeup_mode_t         wakeup_mode;
    mepa_tc10_wakeup_fwd_mode_t     wakeup_fwd_mode;
} lan8x8x_tc10_data_t;

extern mepa_tc10_driver_t lan8x8x_tc10_drivers;

mepa_rc lan8x8x_phy_tc10_set_config(struct mepa_device *dev,
                                    lan8x8x_tc10_data_t *cfg);

#endif // LAN8X8X_TC10_H
