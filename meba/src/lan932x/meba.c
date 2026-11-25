// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <microchip/ethernet/board/api.h>

#include "meba_aux.h"
#include "meba_generic.h"

#define MAX_PORTS 18
typedef struct {
    meba_port_entry_t  map;
    uint32_t           board_port;
    uint32_t           sgpio_port;
    uint32_t           sgpio_bit;
    mesa_port_status_t status;
    mesa_bool_t        activity;
    mesa_bool_t        ts_phy;
} lan932x_port_info_t;

// The PCB type
typedef enum {
    BOARD_TYPE_LAN932X_FPGA,
    BOARD_TYPE_LAN932X_SVB_SETUP1,
    BOARD_TYPE_LAN932X_SVB_SETUP2,
    BOARD_TYPE_LAN932X_SVB_SETUP3,
    BOARD_TYPE_LAN932X_SVB_SETUP4,
    BOARD_TYPE_LAN932X_SVB_SETUP5,
    BOARD_TYPE_LAN932X_SVB_SETUP6,
    BOARD_TYPE_LAN932X_SVB_SETUP7,
    BOARD_TYPE_LAN932X_EVB_NCS26017, // Traktor
    BOARD_TYPE_LAN932X_EVB_NCS26004,
    BOARD_TYPE_LAN932X_EVB_NCS26003,
} board_type_t;

typedef struct meba_board_state {
    board_type_t         type;
    uint32_t             port_cnt;
    lan932x_port_info_t *port;
    mepa_device_t       *phy_devices[MAX_PORTS];
} meba_board_state_t;

/* Local mapping table */
typedef struct {
    int32_t                  chip_port;
    mesa_miim_controller_t   miim_controller;
    uint8_t                  miim_addr;
    mesa_port_interface_t    mac_if;
    meba_port_cap_t          cap;
    mesa_internal_bw_t       max_bw;
    uint8_t                  sgpio_port;
    uint8_t                  i2c_port;
    uint32_t                 apb_offsets[MEPA_REGACC_APB_BASE_ADDR_IDX_MAX];
    mesa_port_pin_mux_t      pin_mux;      // Pad group, if the port has more than one
    mesa_port_rmii_ref_clk_t rmii_ref_clk; // Source of the RMII REF_CLK
} port_map_t;

static port_map_t *meba_port_map = NULL;

// The boards have no SFP signal detect (LOS) input to the chip, so signal
// detect is not enabled and the PCS links up on its own lock
#define LAN932X_CAP_10G_FDX                                                                        \
    (MEBA_PORT_CAP_10G_FDX | MEBA_PORT_CAP_5G_FDX | MEBA_PORT_CAP_SFP_2_5G |                       \
     MEBA_PORT_CAP_FLOW_CTRL | MEBA_PORT_CAP_SFP_DETECT | MEBA_PORT_CAP_SFP_ONLY)

#define LAN932x_CAP_100M                                                                           \
    (MEBA_PORT_CAP_AUTONEG | MEBA_PORT_CAP_100M_FDX | MEBA_PORT_CAP_10M_FDX |                      \
     MEBA_PORT_CAP_10M_HDX | MEBA_PORT_CAP_100M_HDX | MEBA_PORT_CAP_FLOW_CTRL |                    \
     MEBA_PORT_CAP_COPPER)

// Internal 100/1000BASE-T1 PHY (Etna): full duplex only, no flow control
#define LAN932x_CAP_ETNA                                                                           \
    (MEBA_PORT_CAP_AUTONEG | MEBA_PORT_CAP_1G_FDX | MEBA_PORT_CAP_100M_FDX | MEBA_PORT_CAP_COPPER)

// Etna limited to 100BASE-T1 (PHY2/3 on LAN93220, PHY3 on LAN93221)
#define LAN932x_CAP_ETNA_100M                                                                      \
    (MEBA_PORT_CAP_AUTONEG | MEBA_PORT_CAP_100M_FDX | MEBA_PORT_CAP_COPPER)

// Internal 100BASE-T1 PHY (Gramos): full duplex only, no flow control
#define LAN932x_CAP_GRAMOS (MEBA_PORT_CAP_AUTONEG | MEBA_PORT_CAP_100M_FDX | MEBA_PORT_CAP_COPPER)

// Internal 10BASE-T1S PHY (OA3P): 10M half duplex only, no autoneg, no flow control
#define LAN932x_CAP_10M (MEBA_PORT_CAP_10M_HDX | MEBA_PORT_CAP_COPPER)

/* clang-format off */
static port_map_t port_table_fpga[] = {
    {0, MESA_MIIM_CONTROLLER_0, 7,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0, {0}},
    {1, MESA_MIIM_CONTROLLER_0, 8,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0, {0}},
    {2, MESA_MIIM_CONTROLLER_0, 9,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0, {0}},
    {3, MESA_MIIM_CONTROLLER_0, 10, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0, {0}},
};

static port_map_t port_table_svb_setup1[] = {
    {8,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {9,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02030000, 0x020e0030}}, // PHY1
    {10, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02040000, 0x020e0060}}, // PHY2
    {11, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02050000, 0x020e0090}}, // PHY4

    {16,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02060000, 0x020e00c0}}, // PHY5
    {17,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02070000, 0x020e00f0}}, // PHY6

    {0,  MESA_MIIM_CONTROLLER_0,   7,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER | MEBA_PORT_CAP_SERDES_TX_INVERT, MESA_BW_1G, 0, 0, {0}},
    {1,  MESA_MIIM_CONTROLLER_0,   8,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER | MEBA_PORT_CAP_SERDES_TX_INVERT, MESA_BW_1G, 0, 0, {0}},
    {2,  MESA_MIIM_CONTROLLER_0,   9,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER | MEBA_PORT_CAP_SERDES_TX_INVERT, MESA_BW_1G, 0, 0, {0}},
    {3,  MESA_MIIM_CONTROLLER_0,   10, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER | MEBA_PORT_CAP_SERDES_TX_INVERT, MESA_BW_1G, 0, 0, {0}},
};

static port_map_t port_table_svb_setup2[] = {
    {0,  MESA_MIIM_CONTROLLER_0,   7,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {1,  MESA_MIIM_CONTROLLER_0,   8,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {2,  MESA_MIIM_CONTROLLER_0,   9,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {3,  MESA_MIIM_CONTROLLER_0,   10, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},

    {4,  MESA_MIIM_CONTROLLER_0,   11, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {5,  MESA_MIIM_CONTROLLER_0,   12, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {6,  MESA_MIIM_CONTROLLER_0,   13, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {7,  MESA_MIIM_CONTROLLER_0,   14, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},

    {8,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {11, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02050000, 0x020e0090}}, // PHY3

    {12, MESA_MIIM_CONTROLLER_1,    0, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}},
    {13, MESA_MIIM_CONTROLLER_2,    0, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}},
    {14, MESA_MIIM_CONTROLLER_4,    0, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}},
    {15, MESA_MIIM_CONTROLLER_3,    0, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}},
};

static port_map_t port_table_svb_setup3[] = {
    {9,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02030000, 0x020e0030}}, // PHY1

    {4,  MESA_MIIM_CONTROLLER_6,     1, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-0
    {5,  MESA_MIIM_CONTROLLER_6,     2, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-1
    {6,  MESA_MIIM_CONTROLLER_6,     3, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT1}, // OA3P-2
    {7,  MESA_MIIM_CONTROLLER_6,     4, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT1}, // OA3P-3
    {14, MESA_MIIM_CONTROLLER_6,     5, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-4
    {15, MESA_MIIM_CONTROLLER_6,     6, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-5
    {16, MESA_MIIM_CONTROLLER_6,     7, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-6
    {17, MESA_MIIM_CONTROLLER_6,     8, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-7

    {12, MESA_MIIM_CONTROLLER_1,     31, MESA_PORT_INTERFACE_RGMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}},
};

static port_map_t port_table_svb_setup4[] = {
    {0,  MESA_MIIM_CONTROLLER_0,   20, MESA_PORT_INTERFACE_SGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {4,  MESA_MIIM_CONTROLLER_0,   31, MESA_PORT_INTERFACE_SGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},

    {6,  MESA_MIIM_CONTROLLER_6,    3, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT5}, // OA3P-2
    {7,  MESA_MIIM_CONTROLLER_6,    4, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT5}, // OA3P-3

    {8,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {9,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02030000, 0x020e0030}}, // PHY1
    {10, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02040000, 0x020e0060}}, // PHY2
    {11, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02050000, 0x020e0090}}, // PHY3

    {14, MESA_MIIM_CONTROLLER_6,    5, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-4
    {15, MESA_MIIM_CONTROLLER_6,    6, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-5
};

static port_map_t port_table_svb_setup5[] = {
    {0,  MESA_MIIM_CONTROLLER_0,    1,  MESA_PORT_INTERFACE_USXGMII, LAN932X_CAP_10G_FDX, MESA_BW_10G, 0, 0, {0}},
    {4,  MESA_MIIM_CONTROLLER_0,    2,  MESA_PORT_INTERFACE_USXGMII, LAN932X_CAP_10G_FDX, MESA_BW_10G, 0, 0, {0}},

    {13, MESA_MIIM_CONTROLLER_1,    0, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT4},
    {14, MESA_MIIM_CONTROLLER_3,    0, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT4},

    {16, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02060000, 0x020e00c0}}, // PHY4
    {17, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02070000, 0x020e00f0}}, // PHY5
};

static port_map_t port_table_svb_setup6[] = {
    {8,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {9,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02030000, 0x020e0030}}, // PHY1
    {10, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02040000, 0x020e0060}}, // PHY2
    {11, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02050000, 0x020e0090}}, // PHY3
    {16, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02060000, 0x020e00c0}}, // PHY4
    {17, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02070000, 0x020e00f0}}, // PHY5

    {0,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_SFI, LAN932X_CAP_10G_FDX, MESA_BW_10G, 0, 0, {0}},
    {4,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_SFI, LAN932X_CAP_10G_FDX, MESA_BW_10G, 4, 0, {0}},
};

static port_map_t port_table_svb_setup7[] = {
    {12, MESA_MIIM_CONTROLLER_1, 1, MESA_PORT_INTERFACE_RGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {13, MESA_MIIM_CONTROLLER_2, 1, MESA_PORT_INTERFACE_RGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},

    {0,  MESA_MIIM_CONTROLLER_0, 0, MESA_PORT_INTERFACE_SGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {4,  MESA_MIIM_CONTROLLER_0, 2, MESA_PORT_INTERFACE_SGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},

    {11, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G, 0, 0, {0x02050000, 0x020e0090}}, // PHY3
    {16, MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02060000, 0x020e00c0}}, // PHY4

    {6,  MESA_MIIM_CONTROLLER_6, 3, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT1}, // OA3P-2
    {7,  MESA_MIIM_CONTROLLER_6, 4, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT1}, // OA3P-3
};

static port_map_t port_table_evb_ncs26017[] = {
    {0,   MESA_MIIM_CONTROLLER_1,    2, MESA_PORT_INTERFACE_SGMII,       MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G,   0, 0, {0}},
    {4,   MESA_MIIM_CONTROLLER_2,    3, MESA_PORT_INTERFACE_SGMII,       MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G,   0, 0, {0}},

    {8,   MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA,   MESA_BW_1G,   0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {9,   MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA,   MESA_BW_1G,   0, 0, {0x02030000, 0x020e0030}}, // PHY1
    {10,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA,   MESA_BW_1G,   0, 0, {0x02040000, 0x020e0060}}, // PHY2
    {11,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA,   MESA_BW_1G,   0, 0, {0x02050000, 0x020e0090}}, // PHY3
    {16,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02060000, 0x020e00c0}}, // PHY4
    {17,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS, MESA_BW_1G, 0, 0, {0x02070000, 0x020e00f0}}, // PHY5

    {12, MESA_MIIM_CONTROLLER_3,    2, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_DEFAULT, MESA_PORT_RMII_REF_CLK_PHY}, // LAN8781_1
    {13, MESA_MIIM_CONTROLLER_3,    3, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT3, MESA_PORT_RMII_REF_CLK_PHY}, // LAN8781_2
    {14, MESA_MIIM_CONTROLLER_4,    4, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_ALT3, MESA_PORT_RMII_REF_CLK_PHY}, // LAN8781_3
    {15, MESA_MIIM_CONTROLLER_4,    5, MESA_PORT_INTERFACE_RMII, LAN932x_CAP_100M, MESA_BW_1G, 0, 0, {0}, MESA_PORT_PIN_MUX_DEFAULT, MESA_PORT_RMII_REF_CLK_PHY}, // KSZ8051, 25 MHz crystal

    {6,  MESA_MIIM_CONTROLLER_6,    3, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-2
};

static port_map_t port_table_evb_ncs26004[] = {
    {0,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_SFI, LAN932X_CAP_10G_FDX, MESA_BW_10G, 0, 0, {0}},
    {4,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_SFI, LAN932X_CAP_10G_FDX, MESA_BW_10G, 4, 0, {0}},

    {8,   MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G,   0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {9,   MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G,   0, 0, {0x02030000, 0x020e0030}}, // PHY1
    {10,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G,   0, 0, {0x02040000, 0x020e0060}}, // PHY2
    {11,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G,   0, 0, {0x02050000, 0x020e0090}}, // PHY3
    {16,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS,               MESA_BW_1G, 0, 0, {0x02060000, 0x020e00c0}}, // PHY4
    {17,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_GRAMOS,               MESA_BW_1G, 0, 0, {0x02070000, 0x020e00f0}}, // PHY5

    {6,  MESA_MIIM_CONTROLLER_6,     3, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-2
    {7,  MESA_MIIM_CONTROLLER_6,     4, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-3
    {14, MESA_MIIM_CONTROLLER_6,     5, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-4
    {15, MESA_MIIM_CONTROLLER_6,     6, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-5

    {12, MESA_MIIM_CONTROLLER_1,    1, MESA_PORT_INTERFACE_RGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
    {13, MESA_MIIM_CONTROLLER_0,    7, MESA_PORT_INTERFACE_RGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
};

static port_map_t port_table_evb_ncs26003[] = {
    {0,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_SFI, LAN932X_CAP_10G_FDX, MESA_BW_10G, 0, 0, {0}},
    {4,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_SFI, LAN932X_CAP_10G_FDX, MESA_BW_10G, 4, 0, {0}},

    {8,   MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G,   0, 0, {0x02020000, 0x020e0000}}, // PHY0
    {9,   MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA, MESA_BW_1G,   0, 0, {0x02030000, 0x020e0030}}, // PHY1
    {10,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA_100M, MESA_BW_1G, 0, 0, {0x02040000, 0x020e0060}}, // PHY2
    {11,  MESA_MIIM_CONTROLLER_NONE, 0, MESA_PORT_INTERFACE_INTERNAL_T1, LAN932x_CAP_ETNA_100M, MESA_BW_1G, 0, 0, {0x02050000, 0x020e0090}}, // PHY3

    {6,  MESA_MIIM_CONTROLLER_6,     3, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-2
    {7,  MESA_MIIM_CONTROLLER_6,     4, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-3
    {14, MESA_MIIM_CONTROLLER_6,     5, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-4
    {15, MESA_MIIM_CONTROLLER_6,     6, MESA_PORT_INTERFACE_OA3P, LAN932x_CAP_10M, MESA_BW_1G, 0, 0, {0}}, // OA3P-5

    {13, MESA_MIIM_CONTROLLER_0,    7, MESA_PORT_INTERFACE_RGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER, MESA_BW_1G, 0, 0, {0}},
};
/* clang-format on */

static void port_entry_map(meba_port_entry_t *entry, port_map_t *map)
{
    entry->map.chip_port = map->chip_port;
    entry->map.miim_controller = map->miim_controller;
    entry->map.miim_addr = map->miim_addr;
    entry->apb_offsets = map->apb_offsets;
    entry->mac_if = map->mac_if;
    entry->cap = map->cap;
    entry->rmii_ref_clk = map->rmii_ref_clk;
    entry->map.max_bw = map->max_bw;
    entry->poe_support = 0;
    entry->poe_port = 0;
}

// The PHYs of a QSGMII quad share the QSGMII block, which is accessed through
// the PHY of the first port of the quad. Other ports are their own base port.
static mesa_port_no_t lan932x_phy_base_port(port_map_t *map, mesa_port_no_t port_no)
{
    mesa_port_no_t base;

    if (map[port_no].mac_if != MESA_PORT_INTERFACE_QSGMII) {
        return port_no;
    }
    for (base = 0; base < port_no; base++) {
        if (map[base].mac_if == MESA_PORT_INTERFACE_QSGMII &&
            map[base].chip_port / 4 == map[port_no].chip_port / 4) {
            break;
        }
    }
    return base;
}

static void lan932x_init_port_table(meba_inst_t inst, int port_cnt, port_map_t *map)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;

    /* Fill out port mapping table */
    board->port_cnt = port_cnt;
    for (port_no = 0; port_no < port_cnt; port_no++) {
        port_entry_map(&board->port[port_no].map, &map[port_no]);
        board->port[port_no].map.phy_base_port = lan932x_phy_base_port(map, port_no);
    }
}

static uint32_t lan932x_capability(meba_inst_t inst, int cap)
{
    meba_board_state_t *board = INST2BOARD(inst);
    T_N(inst, "Called - %d", cap);
    switch (cap) {
    case MEBA_CAP_POE:                         return 0;
    case MEBA_CAP_1588_CLK_ADJ_DAC:
    case MEBA_CAP_1588_REF_CLK_SEL:            return 0;
    case MEBA_CAP_TEMP_SENSORS:                return 1;
    case MEBA_CAP_BOARD_PORT_COUNT:
    case MEBA_CAP_BOARD_PORT_MAP_COUNT:        return board->port_cnt;
    case MEBA_CAP_LED_MODES:
    case MEBA_CAP_DYING_GASP:
    case MEBA_CAP_FAN_SUPPORT:                 return 0;
    case MEBA_CAP_LED_DIM_SUPPORT:
    case MEBA_CAP_BOARD_HAS_PCB107_CPLD:
    case MEBA_CAP_PCB107_CPLD_CS_VIA_MUX:
    case MEBA_CAP_BOARD_HAS_PCB135_CPLD:
    case MEBA_CAP_SYNCE_CLOCK_DPLL:
    case MEBA_CAP_SYNCE_CLOCK_OUTPUT_CNT:
    case MEBA_CAP_SYNCE_PTP_CLOCK_OUTPUT:
    case MEBA_CAP_SYNCE_HO_POST_FILTERING_BW:
    case MEBA_CAP_SYNCE_CLOCK_EEC_OPTION_CNT:  return 0;
    case MEBA_CAP_ONE_PPS_INT_ID:              return MEBA_EVENT_PTP_PIN_3;
    case MEBA_CAP_SYNCE_DPLL_MODE_SINGLE:
    case MEBA_CAP_SYNCE_STATION_CLOCK_MUX_SET:
    case MEBA_CAP_POE_BT:                      return 0;
    case MEBA_CAP_CPU_PORTS_COUNT:             return 0;
    case MEBA_CAP_RECOMMENDED_MTU_SIZE:        return 0;
    case MEBA_CAP_SYNCE_DPLL_MODE_DUAL:        return 0;
    default:                                   T_E(inst, "Unknown capability %d", cap); MEBA_ASSERT(0);
    }
    return 0;
}

static mesa_rc lan932x_port_entry_get(meba_inst_t        inst,
                                      mesa_port_no_t     port_no,
                                      meba_port_entry_t *entry)
{
    mesa_rc             rc;
    meba_board_state_t *board = INST2BOARD(inst);

    T_N(inst, "Called");
    if (port_no < board->port_cnt) {
        *entry = board->port[port_no].map;
        rc = MESA_RC_OK;
    } else {
        rc = MESA_RC_ERROR;
    }
    T_N(inst, "Called(%d): rc %d - chip %d, miim bus %d, addr: %d", port_no, rc,
        entry->map.chip_port, entry->map.miim_controller, entry->map.miim_addr);
    return rc;
}

static mesa_rc lan932x_sfp_i2c_xfer(meba_inst_t    inst,
                                    mesa_port_no_t port_no,
                                    mesa_bool_t    write,
                                    uint8_t        i2c_addr,
                                    uint8_t        addr,
                                    uint8_t       *data,
                                    uint8_t        cnt,
                                    mesa_bool_t    word_access)
{
    mesa_rc rc = MESA_RC_ERROR;
    uint8_t i2c_port = meba_port_map[port_no].i2c_port;

    T_N(inst, "Called");

    if (write) { // cnt ignored
        uint8_t i2c_data[3];
        i2c_data[0] = addr;
        memcpy(&i2c_data[1], data, 2);
        rc = inst->iface.i2c_write(i2c_port, i2c_addr, i2c_data, 3);
    } else {
        rc = inst->iface.i2c_read(i2c_port, i2c_addr, addr, data, cnt);
    }

    T_D(inst, "i2c %s port %d - address 0x%02x:0x%02x, %d bytes return %d",
        write ? "write" : "read", i2c_port, i2c_addr, addr, cnt, rc);
    return rc;
}

// For backwards compatibility (use lan932x_sfp_status_get())
static mesa_rc lan932x_sfp_insertion_status_get(meba_inst_t inst, mesa_port_list_t *present)
{
    return MESA_RC_OK;
}

static mesa_rc lan932x_sfp_status_get(meba_inst_t        inst,
                                      mesa_port_no_t     port_no,
                                      meba_sfp_status_t *status)
{
    return MESA_RC_OK;
}

// Applies only to SFPs where TxDisable is enabled/disabled
static mesa_rc lan932x_port_admin_state_set(meba_inst_t                    inst,
                                            mesa_port_no_t                 port_no,
                                            const meba_port_admin_state_t *state)
{
    return MESA_RC_OK;
}

static mesa_rc lan932x_port_led_update(meba_inst_t                    inst,
                                       mesa_port_no_t                 port_no,
                                       const mesa_port_status_t      *status,
                                       const mesa_port_counters_t    *counters,
                                       const meba_port_admin_state_t *state)
{
    return MESA_RC_OK;
}

static mesa_rc lan932x_status_led_set(meba_inst_t      inst,
                                      meba_led_type_t  type,
                                      meba_led_color_t color)
{
    return MESA_RC_OK;
}

// MDC/MDIO pins of a MIIM controller
typedef struct {
    mesa_miim_controller_t ctrl;
    mesa_gpio_no_t         mdc;
    mesa_gpio_mode_t       mdc_mode;
    mesa_gpio_no_t         mdio;
    mesa_gpio_mode_t       mdio_mode;
} lan932x_miim_pins_t;

static const lan932x_miim_pins_t lan932x_svb_miim_pins[] = {
    {MESA_MIIM_CONTROLLER_0, 14, MESA_GPIO_ALT_3, 15, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_1, 16, MESA_GPIO_ALT_3, 17, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_2, 18, MESA_GPIO_ALT_3, 19, MESA_GPIO_ALT_4},
    {MESA_MIIM_CONTROLLER_3, 20, MESA_GPIO_ALT_4, 21, MESA_GPIO_ALT_4},
    {MESA_MIIM_CONTROLLER_4, 22, MESA_GPIO_ALT_4, 23, MESA_GPIO_ALT_4},
};

// SVB2 (TQFP) Setup-5, where GPIO18/21 do not exist
static const lan932x_miim_pins_t lan932x_svb_setup5_miim_pins[] = {
    {MESA_MIIM_CONTROLLER_0, 14, MESA_GPIO_ALT_3, 15, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_1, 16, MESA_GPIO_ALT_3, 17, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_3, 22, MESA_GPIO_ALT_3, 23, MESA_GPIO_ALT_3},
};

static const lan932x_miim_pins_t lan932x_ncs26017_miim_pins[] = {
    {MESA_MIIM_CONTROLLER_1, 25, MESA_GPIO_ALT_2, 26, MESA_GPIO_ALT_2},
    {MESA_MIIM_CONTROLLER_2, 38, MESA_GPIO_ALT_3, 39, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_3, 22, MESA_GPIO_ALT_3, 23, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_4, 27, MESA_GPIO_ALT_3, 28, MESA_GPIO_ALT_3},
};

static const lan932x_miim_pins_t lan932x_ncs26004_miim_pins[] = {
    {MESA_MIIM_CONTROLLER_0, 14, MESA_GPIO_ALT_3, 15, MESA_GPIO_ALT_3},
    {MESA_MIIM_CONTROLLER_1, 16, MESA_GPIO_ALT_3, 17, MESA_GPIO_ALT_3},
};

static const lan932x_miim_pins_t lan932x_ncs26003_miim_pins[] = {
    {MESA_MIIM_CONTROLLER_0, 14, MESA_GPIO_ALT_3, 15, MESA_GPIO_ALT_3},
};

// Mux the MDC/MDIO pins of the MIIM controllers used by the port table
static mesa_rc lan932x_miim_pins_set(meba_inst_t                inst,
                                     const lan932x_miim_pins_t *pins,
                                     uint32_t                   cnt)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;
    mesa_rc             rc = MESA_RC_OK;
    uint32_t            i;

    for (i = 0; i < cnt; i++) {
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if (meba_port_map[port_no].miim_controller == pins[i].ctrl) {
                break;
            }
        }
        if (port_no == board->port_cnt) {
            continue; // Controller not used by the port table
        }
        if (mesa_gpio_mode_set(NULL, 0, pins[i].mdc, pins[i].mdc_mode) != MESA_RC_OK ||
            mesa_gpio_mode_set(NULL, 0, pins[i].mdio, pins[i].mdio_mode) != MESA_RC_OK) {
            T_E(inst, "Could not mux GPIO %u/%u for MIIM %d", pins[i].mdc, pins[i].mdio,
                pins[i].ctrl);
            rc = MESA_RC_ERROR;
        }
    }

    return rc;
}

#define LAN932X_MIIM_PINS_SET(inst, pins)                                                          \
    lan932x_miim_pins_set(inst, pins, sizeof(pins) / sizeof(pins[0]))

// NCS26017: nPHYRESET of the external PHYs is driven by GPIO13 (PROG_13)
#define LAN932X_NCS26017_PHY_RESET_GPIO 13

// Reset the external PHYs by pulsing the reset GPIO low. The system reset
// does not reach nPHYRESET, so the PHYs would otherwise keep their state
// from before the reboot.
static mesa_rc lan932x_phy_reset_pulse(meba_inst_t inst, mesa_gpio_no_t gpio_no)
{
    // Assert the reset
    if (mesa_gpio_write(NULL, 0, gpio_no, false) != MESA_RC_OK ||
        mesa_gpio_mode_set(NULL, 0, gpio_no, MESA_GPIO_OUT) != MESA_RC_OK) {
        T_E(inst, "Could not assert the PHY reset on GPIO %u", gpio_no);
        return MESA_RC_ERROR;
    }

    // Hold the PHYs in reset
    usleep(10000);

    // Release the reset
    if (mesa_gpio_write(NULL, 0, gpio_no, true) != MESA_RC_OK) {
        T_E(inst, "Could not release the PHY reset on GPIO %u", gpio_no);
        return MESA_RC_ERROR;
    }

    // Give the PHYs time to come out of reset before they are probed
    usleep(100000);

    return MESA_RC_OK;
}

// RGMII RX clock (RXC) pad skew of an external PHY. The value is the raw
// RX_CLK_RXC_pad_oskew field of the PHY, where 7 is the PHY default.
typedef struct {
    mesa_port_no_t port_no;
    uint32_t       rx_clk_skew;
} lan932x_rgmii_skew_t;

// SVB Setup-7: the LAN8841 PHYs on the two RGMII ports
static const lan932x_rgmii_skew_t lan932x_svb_setup7_rgmii_skew[] = {
    {0, 2}, // Chip port 12, MIIM 1
    {1, 7}, // Chip port 13, MIIM 2
};

static mesa_rc lan932x_rgmii_skew_set(meba_inst_t                 inst,
                                      const lan932x_rgmii_skew_t *skew,
                                      uint32_t                    cnt)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mepa_tunable_t      tunable = {};
    mesa_port_no_t      port_no;
    mesa_rc             rc = MESA_RC_OK;
    uint32_t            i;

    tunable.link_id = MESA_LINK_ID_PHY_HOST;
    tunable.type = MESA_TUNABLE_RGMII_RX_CLK_SKEW;

    for (i = 0; i < cnt; i++) {
        port_no = skew[i].port_no;
        if (port_no >= board->port_cnt || board->phy_devices[port_no] == NULL) {
            T_E(inst, "No PHY on port %u to set the RX clock skew", port_no);
            rc = MESA_RC_ERROR;
            continue;
        }
        tunable.val = skew[i].rx_clk_skew;
        if (mepa_tunable_bulk_set(board->phy_devices[port_no], 1, &tunable) != MESA_RC_OK) {
            T_E(inst, "Could not set the RX clock skew %u on port %u", tunable.val, port_no);
            rc = MESA_RC_ERROR;
        }
    }

    return rc;
}

#define LAN932X_RGMII_SKEW_SET(inst, skew)                                                         \
    lan932x_rgmii_skew_set(inst, skew, sizeof(skew) / sizeof(skew[0]))

// Board specific PHY settings, applied once the PHYs have been reset
static mesa_rc lan932x_phy_board_conf(meba_inst_t inst)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_rc             rc = MESA_RC_OK;

    switch (board->type) {
    case BOARD_TYPE_LAN932X_SVB_SETUP7:
        rc = LAN932X_RGMII_SKEW_SET(inst, lan932x_svb_setup7_rgmii_skew);
        break;
    default: break;
    }

    return rc;
}

static mesa_rc lan932x_board_init(meba_inst_t inst)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_rc             rc = MESA_RC_OK;

    switch (board->type) {
    case BOARD_TYPE_LAN932X_FPGA: break;
    case BOARD_TYPE_LAN932X_SVB_SETUP1:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_svb_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP2:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_svb_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP3:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_svb_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP4:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_svb_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP5:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_svb_setup5_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP6:
        // In this setup there is no external PHY and the internal PHYs are all
        // accessed over direct memory, therefore there is not needed any MDIO
        // bus configuration
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP7:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_svb_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_EVB_NCS26017:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_ncs26017_miim_pins);
        if (lan932x_phy_reset_pulse(inst, LAN932X_NCS26017_PHY_RESET_GPIO) != MESA_RC_OK) {
            rc = MESA_RC_ERROR;
        }
        break;
    case BOARD_TYPE_LAN932X_EVB_NCS26004:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_ncs26004_miim_pins);
        break;
    case BOARD_TYPE_LAN932X_EVB_NCS26003:
        rc = LAN932X_MIIM_PINS_SET(inst, lan932x_ncs26003_miim_pins);
        break;
    default: break;
    }

    return rc;
}

// Mux the EIO pads of the ports for their interface, and select the pad group
// and the RMII REF_CLK direction. This needs the port map, so it cannot be done
// at board init, and it must be done before the PHY is probed and the port
// configured.
static mesa_rc lan932x_port_hw_conf_set(meba_inst_t inst)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_hw_conf_t hw_conf;
    mesa_port_no_t      port_no;
    mesa_rc             rc = MESA_RC_OK;

    for (port_no = 0; port_no < board->port_cnt; port_no++) {
        if (mesa_port_hw_conf_get(NULL, port_no, &hw_conf) != MESA_RC_OK) {
            T_E(inst, "Could not get hw conf for port %u", port_no);
            rc = MESA_RC_ERROR;
            continue;
        }
        hw_conf.if_type = meba_port_map[port_no].mac_if;
        hw_conf.pin_mux = meba_port_map[port_no].pin_mux;
        hw_conf.rmii_ref_clk = meba_port_map[port_no].rmii_ref_clk;
        if (mesa_port_hw_conf_set(NULL, port_no, &hw_conf) != MESA_RC_OK) {
            T_E(inst, "Could not set if %d / pin mux %d / REF_CLK %d for port %u", hw_conf.if_type,
                hw_conf.pin_mux, hw_conf.rmii_ref_clk, port_no);
            rc = MESA_RC_ERROR;
        }
    }

    return rc;
}

static mesa_rc lan932x_reset(meba_inst_t inst, meba_reset_point_t reset)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;
    mepa_reset_param_t  rst_conf = {};

    switch (reset) {
    case MEBA_BOARD_INITIALIZE: rc = lan932x_board_init(inst); break;
    case MEBA_PORT_RESET:
        rst_conf.media_intf = MESA_PHY_MEDIA_IF_CU;
        rst_conf.reset_point = MEPA_RESET_POINT_PRE;
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if (board->phy_devices[port_no] == NULL) {
                continue; // No PHY on this port, e.g. SFP
            }
            if ((rc = meba_phy_reset(inst, port_no, &rst_conf)) != MESA_RC_OK) {
                T_E(inst, "Could not pre reset phy %d", port_no);
            }
        }
        break;
    case MEBA_PORT_RESET_POST:
        rst_conf.media_intf = MESA_PHY_MEDIA_IF_CU;
        rst_conf.reset_point = MEPA_RESET_POINT_POST;
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if (board->phy_devices[port_no] == NULL) {
                continue; // No PHY on this port, e.g. SFP
            }
            if ((rc = meba_phy_reset(inst, port_no, &rst_conf)) != MESA_RC_OK) {
                T_E(inst, "Could not post reset phy %d", port_no);
            }
        }
        if (lan932x_phy_board_conf(inst) != MESA_RC_OK) {
            rc = MESA_RC_ERROR;
        }
        break;
    case MEBA_STATUS_LED_INITIALIZE:
    case MEBA_PORT_LED_INITIALIZE:
    case MEBA_FAN_INITIALIZE:
    case MEBA_SENSOR_INITIALIZE:     (void)mesa_temp_sensor_init(NULL, true); break;
    case MEBA_INTERRUPT_INITIALIZE:  break;
    case MEBA_SYNCE_DPLL_INITIALIZE: break;
    case MEBA_POE_INITIALIZE:        break;
    case MEBA_PHY_INITIALIZE:
        rc = lan932x_port_hw_conf_set(inst);
        inst->phy_devices = (mepa_device_t **)&board->phy_devices;
        inst->phy_device_cnt = board->port_cnt;
        meba_phy_driver_init(inst);
        break;
    case MEBA_ENTRY_PHY_SET: break;
    }
    return rc;
}

// IRQ Support
static mesa_rc lan932x_event_enable(meba_inst_t inst, meba_event_t event_id, mesa_bool_t enable)
{
    return MESA_RC_OK;
}

static mesa_rc lan932x_irq_handler(meba_inst_t         inst,
                                   mesa_irq_t          chip_irq,
                                   meba_event_signal_t signal_notifier)
{
    return MESA_RC_NOT_IMPLEMENTED;
}

static mesa_rc lan932x_irq_requested(meba_inst_t inst, mesa_irq_t chip_irq)
{
    return MESA_RC_NOT_IMPLEMENTED;
}

static mesa_rc lan932x_ptp_rs422_conf_get(meba_inst_t inst, meba_ptp_rs422_conf_t *conf)
{
    return VTSS_RC_OK;
}

static mesa_rc lan932x_ptp_external_io_conf_get(meba_inst_t              inst,
                                                uint32_t                 io_pin,
                                                meba_ptp_io_cap_t *const board_assignment,
                                                meba_event_t *const      source_id)
{
    return MESA_RC_OK;
}

static mesa_rc lan932x_gpio_func_info_get(meba_inst_t            inst,
                                          mesa_gpio_func_t       gpio_func,
                                          mesa_gpio_func_info_t *info)
{
    return MESA_RC_OK;
}

static mesa_rc lan932x_sensor_get(meba_inst_t inst, meba_sensor_t type, int six, int *value)
{
    return MESA_RC_ERROR;
}

// Public Initialize
static const struct {
    const char        *name;
    board_type_t       type;
    mesa_target_type_t target;
} lan932x_boards[] = {
    {"svb_setup1", BOARD_TYPE_LAN932X_SVB_SETUP1,   MESA_TARGET_LAN93240},
    {"svb_setup2", BOARD_TYPE_LAN932X_SVB_SETUP2,   MESA_TARGET_LAN93240},
    {"svb_setup3", BOARD_TYPE_LAN932X_SVB_SETUP3,   MESA_TARGET_LAN93240},
    {"svb_setup4", BOARD_TYPE_LAN932X_SVB_SETUP4,   MESA_TARGET_LAN93241},
    {"svb_setup5", BOARD_TYPE_LAN932X_SVB_SETUP5,   MESA_TARGET_LAN93241},
    {"svb_setup6", BOARD_TYPE_LAN932X_SVB_SETUP6,   MESA_TARGET_LAN93240},
    {"svb_setup7", BOARD_TYPE_LAN932X_SVB_SETUP7,   MESA_TARGET_LAN93240},
    {"ncs26017",   BOARD_TYPE_LAN932X_EVB_NCS26017, MESA_TARGET_LAN93240},
    {"ncs26004",   BOARD_TYPE_LAN932X_EVB_NCS26004, MESA_TARGET_LAN93240},
    {"ncs26003",   BOARD_TYPE_LAN932X_EVB_NCS26003, MESA_TARGET_LAN93220},
};

// Detect the board, and from it the target, from the 'lan932x_board' u-boot
// environment variable. If the variable is not present, defaults to the FPGA
// for the FPGA build of the API, otherwise to the first SVB setup.
static void lan932x_board_detect(meba_inst_t inst, meba_board_state_t *board)
{
    char        buf[32] = {};
    size_t      i, len;
    const char *def;

    if (mesa_capability(NULL, MESA_CAP_MISC_FPGA)) {
        board->type = BOARD_TYPE_LAN932X_FPGA;
        def = "FPGA";
    } else {
        board->type = BOARD_TYPE_LAN932X_SVB_SETUP1;
        def = "svb_setup1";
    }
    inst->props.target = MESA_TARGET_LAN93240;

    if (inst->iface.conf_get("lan932x_board", buf, sizeof(buf) - 1, NULL) != MESA_RC_OK) {
        T_I(inst, "lan932x_board not set, assuming %s", def);
        return;
    }

    // Strip the trailing newline from the u-boot environment value
    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r' || buf[len - 1] == ' ')) {
        buf[--len] = '\0';
    }

    for (i = 0; i < sizeof(lan932x_boards) / sizeof(lan932x_boards[0]); i++) {
        if (strcmp(buf, lan932x_boards[i].name) == 0) {
            T_I(inst, "lan932x_board: %s", buf);
            board->type = lan932x_boards[i].type;
            inst->props.target = lan932x_boards[i].target;
            return;
        }
    }

    T_E(inst, "Unknown lan932x_board '%s', assuming %s", buf, def);
}

meba_inst_t meba_initialize(size_t callouts_size, const meba_board_interface_t *callouts)
{
    meba_inst_t         inst;
    meba_board_state_t *board;
    int                 port_cnt;

    if (callouts_size < sizeof(*callouts)) {
        fprintf(stderr, "Callouts size problem, expected %zd, got %zd\n", sizeof(*callouts),
                callouts_size);
        return NULL;
    }
    // Allocate public state and set the board name and target.
    // The name and target are fetched from the application (through MESA
    // capabilities)
    if ((inst = meba_state_alloc(callouts,
                                 "LAN932X",            // Default name
                                 MESA_TARGET_LAN93240, // Default target
                                 sizeof(*board))) == NULL) {
        return NULL;
    }
    // Initialize our state. 'board' provides the private info from this file.
    MEBA_ASSERT(inst->private_data != NULL);
    board = INST2BOARD(inst);

    lan932x_board_detect(inst, board);
    inst->props.board_type = board->type;
    board->port = (lan932x_port_info_t *)calloc(18, sizeof(lan932x_port_info_t));
    if (board->port == NULL) {
        fprintf(stderr, "Port table malloc failure\n");
        goto error_out;
    }

    switch (board->type) {
    case BOARD_TYPE_LAN932X_FPGA:
        port_cnt = sizeof(port_table_fpga) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_fpga);
        meba_port_map = port_table_fpga;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP1:
        port_cnt = sizeof(port_table_svb_setup1) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup1);
        meba_port_map = port_table_svb_setup1;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP2:
        port_cnt = sizeof(port_table_svb_setup2) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup2);
        meba_port_map = port_table_svb_setup2;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP3:
        port_cnt = sizeof(port_table_svb_setup3) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup3);
        meba_port_map = port_table_svb_setup3;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP4:
        port_cnt = sizeof(port_table_svb_setup4) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup4);
        meba_port_map = port_table_svb_setup4;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP5:
        port_cnt = sizeof(port_table_svb_setup5) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup5);
        meba_port_map = port_table_svb_setup5;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP6:
        port_cnt = sizeof(port_table_svb_setup6) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup6);
        meba_port_map = port_table_svb_setup6;
        break;
    case BOARD_TYPE_LAN932X_SVB_SETUP7:
        port_cnt = sizeof(port_table_svb_setup7) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_svb_setup7);
        meba_port_map = port_table_svb_setup7;
        break;
    case BOARD_TYPE_LAN932X_EVB_NCS26017:
        port_cnt = sizeof(port_table_evb_ncs26017) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_evb_ncs26017);
        meba_port_map = port_table_evb_ncs26017;
        break;
    case BOARD_TYPE_LAN932X_EVB_NCS26004:
        port_cnt = sizeof(port_table_evb_ncs26004) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_evb_ncs26004);
        meba_port_map = port_table_evb_ncs26004;
        break;
    case BOARD_TYPE_LAN932X_EVB_NCS26003:
        port_cnt = sizeof(port_table_evb_ncs26003) / sizeof(port_map_t);
        lan932x_init_port_table(inst, port_cnt, port_table_evb_ncs26003);
        meba_port_map = port_table_evb_ncs26003;
        break;
    default: break;
    }

    T_I(inst, "Board: %s, type %d, target %4x, mux %d, %d ports", inst->props.name, board->type,
        inst->props.target, inst->props.mux_mode, board->port_cnt);

    // Hook up board API functions
    T_D(inst, "Hooking up board API");
    inst->api.meba_deinitialize = NULL;
    inst->api.meba_capability = lan932x_capability;
    inst->api.meba_port_entry_get = lan932x_port_entry_get;
    inst->api.meba_reset = lan932x_reset;
    inst->api.meba_sensor_get = lan932x_sensor_get;
    inst->api.meba_sfp_i2c_xfer = lan932x_sfp_i2c_xfer;
    inst->api.meba_sfp_insertion_status_get = lan932x_sfp_insertion_status_get;
    inst->api.meba_sfp_status_get = lan932x_sfp_status_get;
    inst->api.meba_port_admin_state_set = lan932x_port_admin_state_set;
    inst->api.meba_status_led_set = lan932x_status_led_set;
    inst->api.meba_port_led_update = lan932x_port_led_update;
    inst->api.meba_led_mode_set = NULL;
    inst->api.meba_led_intensity_set = NULL;
    inst->api.meba_fan_param_get = NULL;
    inst->api.meba_fan_conf_get = NULL;
    inst->api.meba_irq_enable = NULL;
    inst->api.meba_irq_handler = lan932x_irq_handler;
    inst->api.meba_irq_requested = lan932x_irq_requested;
    inst->api.meba_event_enable = lan932x_event_enable;
    inst->api.meba_ptp_rs422_conf_get = lan932x_ptp_rs422_conf_get;
    inst->api.meba_gpio_func_info_get = lan932x_gpio_func_info_get;
    inst->api.meba_serdes_tap_get = NULL;
    inst->api.meba_ptp_external_io_conf_get = lan932x_ptp_external_io_conf_get;
    inst->api.meba_poll = NULL;
    return inst;

error_out:
    free(inst);
    return NULL;
}
