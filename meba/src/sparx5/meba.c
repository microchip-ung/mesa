// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/ioctl.h>

#include <microchip/ethernet/board/api.h>

#include "meba_aux.h"
#include "meba_generic.h"
#include "meba_common.h"

#define STATUSLED_G_GPIO      12
#define STATUSLED_R_GPIO      13
#define AQR_RESET             19
#define PHY_ID_GPY241         0xDC00
#define INDY_COMA_GPIO        16
#define VTSS_TS_IO_ARRAY_SIZE 4

static mesa_rc fa_sfp_i2c_xfer(meba_inst_t    inst,
                               mesa_port_no_t port_no,
                               mesa_bool_t    write,
                               uint8_t        i2c_addr,
                               uint8_t        addr,
                               uint8_t       *data,
                               uint8_t        cnt,
                               mesa_bool_t    word_access);

/* LED colors */
typedef enum { LED_GREEN, LED_YELLOW, LED_MAX } led_color_t;

typedef enum { SFP_DETECT, SFP_FAULT, SFP_LOS } sfp_signal_t;

/* Local mapping table */
typedef struct {
    int32_t                chip_port;
    uint8_t                miim_addr;
    mesa_miim_controller_t miim_controller;
    mesa_port_interface_t  mac_if;
    mesa_internal_bw_t     max_bw;
    meba_port_cap_t        cap;
    mesa_port_no_t         phy_base_port;
    uint8_t                board_port;
    mesa_bool_t            npi_port;
} port_map_t;

#define VTSS_MSLEEP(m) usleep((m) * 1000)

static const mesa_fan_conf_t fan_spec = {
    .fan_pwm_freq = MESA_FAN_PWM_FREQ_20HZ, // 20Hz
    .fan_low_pol = 0,                       // active low
    .fan_open_col = true,                   // Open collector
    .type = MESA_FAN_3_WIRE_TYPE,           // 3-wire
    .ppr = 2,                               // 2 PPR
};

static const meba_ptp_rs422_conf_t pcb134_rs422_conf = {
    .gpio_rs422_1588_mstoen = 49,
    .gpio_rs422_1588_slvoen = 48,
    .ptp_pin_ldst = 2,
    .ptp_pin_ppso = 3,
    .ptp_rs422_pps_int_id = MEBA_EVENT_PTP_PIN_2,
    .ptp_rs422_ldsv_int_id = MEBA_EVENT_PTP_PIN_3};

static const meba_ptp_rs422_conf_t other_rs422_conf = {.gpio_rs422_1588_mstoen = -1,
                                                       .gpio_rs422_1588_slvoen = -1,
                                                       .ptp_pin_ldst = 2,
                                                       .ptp_pin_ppso = 3,
                                                       .ptp_rs422_pps_int_id = MEBA_EVENT_PTP_PIN_2,
                                                       .ptp_rs422_ldsv_int_id =
                                                           MEBA_EVENT_PTP_PIN_3};

static const meba_event_t init_int_source_id[VTSS_TS_IO_ARRAY_SIZE] = {
    MEBA_EVENT_PTP_PIN_0, MEBA_EVENT_PTP_PIN_1, MEBA_EVENT_PTP_PIN_2, MEBA_EVENT_PTP_PIN_3};

static const uint32_t pin_conf_pcb134[VTSS_TS_IO_ARRAY_SIZE] = {
    (MEBA_PTP_IO_CAP_UNUSED),  // enabling as PIN_IN is causing continuous
                               // interrupt generation.
    (MEBA_PTP_IO_CAP_PIN_OUT), // used by MEBA_CAP_ONE_PPS_INT_ID
    (MEBA_PTP_IO_CAP_TIME_IF_IN | MEBA_PTP_IO_CAP_PIN_IN), (MEBA_PTP_IO_CAP_TIME_IF_OUT)};

// PCB8415 (EDSx): PTP0 (GPIO 8) and PTP3 (GPIO 25) carry the 1PPS to the PHYs
// on the plugin modules (LAN80xx) in slot 1 and slot 2, so they must output a
// 1PPS for the PHY time synchronization.
static const uint32_t pin_conf_pcb8415[VTSS_TS_IO_ARRAY_SIZE] = {
    (MEBA_PTP_IO_CAP_PHY_SYNC), // slot 1, used by MEBA_CAP_ONE_PPS_INT_ID
    (MEBA_PTP_IO_CAP_PIN_OUT), (MEBA_PTP_IO_CAP_TIME_IF_IN | MEBA_PTP_IO_CAP_PIN_IN),
    (MEBA_PTP_IO_CAP_PHY_SYNC)}; // slot 2

static const uint32_t pin_conf_pcb135[VTSS_TS_IO_ARRAY_SIZE] = {
    (MEBA_PTP_IO_CAP_UNUSED),  // Need to validate PIN_IN
    (MEBA_PTP_IO_CAP_PIN_OUT), // used by MEBA_CAP_ONE_PPS_INT_ID
    (MEBA_PTP_IO_CAP_TIME_IF_IN | MEBA_PTP_IO_CAP_PIN_IN), (MEBA_PTP_IO_CAP_TIME_IF_OUT)};

static const uint32_t *fa_pin_conf_get(const meba_board_state_t *board)
{
    if (board->type == BOARD_TYPE_SPARX5_PCB135) {
        return pin_conf_pcb135;
    } else if (board->type == BOARD_TYPE_SPARX5_PCB8415) {
        return pin_conf_pcb8415;
    }
    return pin_conf_pcb134; // default
}

// The 1PPS interrupt (MEBA_CAP_ONE_PPS_INT_ID) paces e.g. the PHY time
// synchronization, which compares the PHY time with the time of clock domain 0.
// The external clock pin (PTP pin 1) does not always output that 1PPS, because
// the external clock output can be disabled, set to another frequency, or set
// to another clock domain. A pin carrying the 1PPS to the PHYs always outputs
// the 1PPS of clock domain 0, so use that if the board has one.
static meba_event_t fa_one_pps_int_id(const meba_board_state_t *board)
{
    const uint32_t *pin_conf = fa_pin_conf_get(board);

    for (uint32_t pin = 0; pin < VTSS_TS_IO_ARRAY_SIZE; pin++) {
        if (pin_conf[pin] & MEBA_PTP_IO_CAP_PHY_SYNC) {
            return init_int_source_id[pin];
        }
    }
    return MEBA_EVENT_PTP_PIN_1;
}

#define PCB134_GPIO_FUNC_INFO_SIZE 4
static const mesa_gpio_func_info_t pcb134_gpio_func_info[PCB134_GPIO_FUNC_INFO_SIZE] = {
    {.gpio_no = 8,  //                          MESA_GPIO_FUNC_PTP_0
     .alt = MESA_GPIO_FUNC_ALT_0 },
    {.gpio_no = 9,  // MESA_GPIO_FUNC_PTP_1
     .alt = MESA_GPIO_FUNC_ALT_0 },
    {.gpio_no = 24, // MESA_GPIO_FUNC_PTP_2
     .alt = MESA_GPIO_FUNC_ALT_0},
    {.gpio_no = 25, // MESA_GPIO_FUNC_PTP_3
     .alt = MESA_GPIO_FUNC_ALT_0},
};

#define PCB135_GPIO_FUNC_INFO_SIZE 4
static const mesa_gpio_func_info_t pcb135_gpio_func_info[PCB135_GPIO_FUNC_INFO_SIZE] = {
    {.gpio_no = 8,  //                          MESA_GPIO_FUNC_PTP_0
     .alt = MESA_GPIO_FUNC_ALT_0 },
    {.gpio_no = 9,  // MESA_GPIO_FUNC_PTP_1
     .alt = MESA_GPIO_FUNC_ALT_0 },
    {.gpio_no = 54, // MESA_GPIO_FUNC_PTP_2
     .alt = MESA_GPIO_FUNC_ALT_1},
    {.gpio_no = 25, // MESA_GPIO_FUNC_PTP_3
     .alt = MESA_GPIO_FUNC_ALT_0},
};

typedef struct {
    vtss_gpio_10g_no_t gpio_tx_dis;      /* Tx Disable GPIO number */
    vtss_gpio_10g_no_t gpio_aggr_int;    /* Aggregated Interrupt-0 GPIO number */
    vtss_gpio_10g_no_t gpio_i2c_clk;     /* GPIO Pin selection as I2C_CLK for I2C
                                            communication with SFP  */
    vtss_gpio_10g_no_t gpio_i2c_dat;     /* GPIO Pin selection as I2C_DATA for I2C
                                            communication with SFP */
    vtss_gpio_10g_no_t gpio_virtual;     /* Per port Virtual GPIO number,for internal GPIO usage */
    vtss_gpio_10g_no_t gpio_sfp_mod_det; /* GPIO Pin selection as SFP module detect */
    uint32_t           aggr_intrpt;      /* Channel interrupt bitmask */
} fa_malibu_gpio_port_map_t;

static const fa_malibu_gpio_port_map_t malibu_gpio_map[] = {
    /* P49: CH3 */
    {
     28,  34,
     26,   27,
     0,  25,
     ((1 << VTSS_10G_GPIO_AGGR_INTRPT_CH3_INTR0_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_0_INTR3_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_1_INTR3_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_GPIO_INTR_EN)),
     },
    /* P50: CH2 */
    {
     20,   34,
     18,   19,
     0, 17,
     ((1 << VTSS_10G_GPIO_AGGR_INTRPT_CH2_INTR0_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_0_INTR2_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_1_INTR2_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_GPIO_INTR_EN)),
     },
    /* P51: CH1 */
    {
     12, 34,
     10,    11,
     0, 9,
     ((1 << VTSS_10G_GPIO_AGGR_INTRPT_CH1_INTR0_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_0_INTR1_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_1_INTR1_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_GPIO_INTR_EN)),
     },
    /* P52: CH0 */
    {
     4, 34,
     2, 3,
     0,  1,
     ((1 << VTSS_10G_GPIO_AGGR_INTRPT_CH0_INTR0_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_0_INTR0_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_IP1588_1_INTR0_EN) |
         (1 << VTSS_10G_GPIO_AGGR_INTRPT_GPIO_INTR_EN)),
     },
};

meba_inst_t lan969x_initialize(meba_inst_t inst, const meba_board_interface_t *callouts);

static const meba_aux_rawio_t rawio = {
    .base = 0x4000000,
    .gcb = 0x1,
    .miim =
        {
               .status = 0xAC + 0,
               .cmd = 0xAC + 2,
               .data = 0xAC + 3,
               .cfg = 0xAC + 4,
               },
    .gpio = {
               .alt_0 = 0x10,
               .alt1_0 = 0x12,
               }
};

/* malibu connected to fireant pcb 135 */
static const meba_aux_rawio_t rawio_mdio3 = {
    .base = 0x4000000,
    .gcb = 0x1,
    .miim =
        {
               .status = 0xC7 + 0,
               .cmd = 0xC7 + 2,
               .data = 0xC7 + 3,
               .cfg = 0xC7 + 4,
               },
    .gpio = {
               .alt_0 = 0x10,
               .alt1_0 = 0x12,
               }
};

typedef struct {
    mepa_phy_channel_id_t channel_id;    /* Channel Id of the PHY */
    uint16_t              gpio_i2c_clk;  /* GPIO No of I2C Clk */
    uint16_t              gpio_i2c_data; /* GPIO No of I2C Data */
} edsx_phy_config_map_t;

static const edsx_phy_config_map_t lan80xx_phy_map[] = {
    /* Channel 3 */
    {
     MEPA_CHANNELID_3, 26,
     27, },
    /* Channel 2 */
    {
     MEPA_CHANNELID_2,               18,
     19, },
    /* Channel 1 */
    {
     MEPA_CHANNELID_1,10,
     11, },
    /* Channel 0 */
    {
     MEPA_CHANNELID_0,                 2,
     3, },
};

static const edsx_phy_config_map_t vsc825x_gpio_map[] = {
    /* P49: CH3 */
    {
     MEPA_CHANNELID_3, 27,
     26, },
    /* P50: CH2 */
    {
     MEPA_CHANNELID_2,               19,
     18, },
    /* P51: CH1 */
    {
     MEPA_CHANNELID_1,11,
     10, },
    /* P52: CH0 */
    {
     MEPA_CHANNELID_0,                 3,
     2, },
};

/* --------------------------- Board specific ------------------------------- */
static void fa_gpy241_detect(meba_inst_t inst)
{
    meba_board_state_t *board = INST2BOARD(inst);
    u16                 id = 0, id2 = 0;

    mebaux_miim_rd(inst, &rawio, 0, 0, 0x3, &id);
    mebaux_miim_rd(inst, &rawio, 0, 1, 0x3, &id2);

    if (id == 0x0670 || id2 == 0x0670) {
        // Found Elise Phy which means PCB135 version 1-2
        board->gpy241_present = FALSE;
    } else {
        // Did not find Elise Phy which means PCB135 version 3
        // Note Indy / Maxlinear phy's are in reset at this point
        board->gpy241_present = TRUE;

        // If QXGMII mode is wanted then change port_cnt to 45
        // (UBOOT PCB_VAR=45) or manually change
        // it below.  Default 2.5G SGMII mode is enabled
        if (board->port_cfg == VTSS_BOARD_CONF_36x1G_4x2G5_4x25G_NPI) {
            board->gpy241_usxgmii_mode = TRUE;
        } else {
            board->gpy241_usxgmii_mode = FALSE;
        }
    }
}

static void update_entry(meba_inst_t           inst,
                         meba_port_entry_t    *entry,
                         mesa_port_interface_t if_type,
                         mesa_internal_bw_t    bw,
                         uint32_t              chip_port)
{
    meba_board_state_t *board = INST2BOARD(inst);

    if (if_type == MESA_PORT_INTERFACE_QSGMII) {
        entry->map.chip_port = chip_port;
        entry->map.miim_addr = chip_port % 24;
        entry->map.miim_controller =
            chip_port < 24 ? MESA_MIIM_CONTROLLER_0 : MESA_MIIM_CONTROLLER_1;
        entry->map.max_bw = MESA_BW_1G;
        entry->mac_if = MESA_PORT_INTERFACE_QSGMII;
        entry->cap = MEBA_PORT_CAP_TRI_SPEED_COPPER;
    } else if (if_type == MESA_PORT_INTERFACE_SFI || if_type == MESA_PORT_INTERFACE_SGMII_CISCO) {
        entry->map.chip_port = chip_port;
        if ((board->type == BOARD_TYPE_SPARX5_PCB135) &&
            (entry->map.chip_port >= 56 && entry->map.chip_port < 60)) {
            // Aquantia Phy
            entry->map.miim_addr = chip_port - 56;
            entry->map.miim_controller = MESA_MIIM_CONTROLLER_3;
            entry->cap = (MEBA_PORT_CAP_COPPER_10G | MEBA_PORT_CAP_5G_FDX |
                          MEBA_PORT_CAP_2_5G_TRI_SPEED_FDX | MEBA_PORT_CAP_FLOW_CTRL |
                          MEBA_PORT_CAP_NO_FORCE);
            entry->cap &= ~MEBA_PORT_CAP_SD_ENABLE; // Signal detect is disabled when
                                                    // connected to AQR phys
        } else {
            entry->map.miim_controller = MESA_MIIM_CONTROLLER_NONE;
            entry->cap = (MEBA_PORT_CAP_10G_FDX | MEBA_PORT_CAP_5G_FDX | MEBA_PORT_CAP_SFP_2_5G |
                          MEBA_PORT_CAP_FLOW_CTRL | MEBA_PORT_CAP_SFP_SD_HIGH);
            if (entry->map.chip_port >= 56 && entry->map.chip_port < 64) {
                // 100-FX mode not supported on 25G SerDes, so removing the
                // capability.
                entry->cap &= ~MEBA_PORT_CAP_100M_FDX;
            }
            if (bw == MESA_BW_25G) {
                entry->cap |= MEBA_PORT_CAP_25G_FDX;
            }
        }
        entry->map.max_bw = bw;
        entry->mac_if = if_type;
        if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB8415) {
            // Due to a hardware bug in PCB134, the SFP SD is connected to the
            // wrong SGPIO bit. The 'SD to SGPIO' needs remapping as follows
            // (for dev12-15, dev48-63): dev12 --> [SGPIO2, port 11, bit 1],
            // ...
            // dev63 --> [SGPIO2, port 30, bit 1]
            entry->map.sd_map.action = MESA_SD_SGPIO_MAP_ENABLE;
            entry->map.sd_map.group = 2;
            entry->map.sd_map.port =
                chip_port < 16 ? (11 + (chip_port - 12)) : 11 + (chip_port - 48 + 4);
            entry->map.sd_map.bit = 1;
        } else if (board->type == BOARD_TYPE_SPARX5_PCB135) {
            // Per default the device SD is mapped to SGPIO1
            // On PCB135 the SFP SD is connected to SGPIO2.
            // Therefore a new mapping is needed (for dev12-15, dev48-63):
            // dev12 --> [SGPIO2, port 12, bit 0],
            // ...
            // dev63 --> [SGPIO2, port 31, bit 0]
            entry->map.sd_map.action = MESA_SD_SGPIO_MAP_ENABLE;
            entry->map.sd_map.group = 2;
            entry->map.sd_map.port =
                chip_port < 16 ? (12 + (chip_port - 12)) : 12 + (chip_port - 48 + 4);
            entry->map.sd_map.bit = 0;
        }
    } else if (if_type == MESA_PORT_INTERFACE_QXGMII) {
        // GPY-241 Phy strapped into QXGMII mode connected to S25 (Serdes25G_0)
        entry->map.chip_port = chip_port;
        entry->mac_if = if_type;
        entry->map.miim_controller = MESA_MIIM_CONTROLLER_3; // 4xGPY-241 on PCB-135v4
        entry->map.miim_addr = chip_port == 8 ? 1 : chip_port == 24 ? 2 : chip_port == 40 ? 3 : 0;
        entry->map.max_bw = bw;
        entry->cap = (MEBA_PORT_CAP_2_5G_TRI_SPEED_COPPER | MEBA_PORT_CAP_FLOW_CTRL |
                      MEBA_PORT_CAP_NO_FORCE | MEBA_PORT_CAP_10M_FDX);
        entry->cap &= ~MEBA_PORT_CAP_SD_ENABLE; // Signal detect is disabled
                                                // when connected to GPY phys
    } else if (if_type == MESA_PORT_INTERFACE_SGMII || if_type == MESA_PORT_INTERFACE_SGMII_2G5) {
        entry->map.chip_port = chip_port;
        entry->map.miim_controller = MESA_MIIM_CONTROLLER_3;
        entry->map.miim_addr = chip_port == 64 ? 28 : (chip_port - 56); // NPI or GPY-241 x 4
        entry->map.max_bw = bw;
        entry->mac_if = if_type;
        // PCB135 rev 5 has 4 x 2.5G CU Phys that do not support forced mode
        entry->cap = chip_port == 64 ? MEBA_PORT_CAP_TRI_SPEED_COPPER
                                     : (MEBA_PORT_CAP_2_5G_TRI_SPEED_COPPER |
                                        MEBA_PORT_CAP_10M_FDX | MEBA_PORT_CAP_NO_FORCE);
    }
    entry->cap &= ~MEBA_PORT_CAP_SD_INTERNAL; // Signal detect (LOS) comes from SFP module
                                              // (and not from Serdes)
    entry->cap &= ~MEBA_PORT_CAP_SD_HIGH;     // The polarity is inversed
}

static void fa_init_port_table(meba_inst_t inst, int start_port, int port_cnt, const port_map_t *map)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;

    // Fill out port mapping table
    for (port_no = 0; port_no < port_cnt; port_no++) {
        board->port[port_no + start_port].map.map.chip_port = map[port_no].chip_port;
        board->port[port_no + start_port].map.map.miim_addr = map[port_no].miim_addr;
        board->port[port_no + start_port].map.map.miim_controller = map[port_no].miim_controller;
        board->port[port_no + start_port].map.map.max_bw = map[port_no].max_bw;
        board->port[port_no + start_port].map.mac_if = map[port_no].mac_if;
        board->port[port_no + start_port].map.cap = map[port_no].cap;
        board->port[port_no + start_port].map.phy_base_port = map[port_no].phy_base_port;
        if (map->npi_port) {
            board->port[port_no + start_port].board_port = 20;
            board->port[port_no + start_port].sgpio_port = 32;
        } else {
            board->port[port_no + start_port].board_port = start_port + port_no + 12;
            board->port[port_no + start_port].sgpio_port = start_port + port_no + 24;
        }
        board->port[port_no + start_port].activity = true;
    }
}

static const port_map_t port_table_npi_port[] = {
    {
     .chip_port = 64,
     .miim_addr = 28,
     .miim_controller = MESA_MIIM_CONTROLLER_3,
     .mac_if = MESA_PORT_INTERFACE_SGMII,
     .max_bw = MESA_BW_1G,
     .cap = MEBA_PORT_CAP_TRI_SPEED_COPPER,
     .npi_port = true,
     },
};

#define MEBA_CAP_EV57U67A                                                                          \
    (MEBA_PORT_CAP_25G_PHY | MEBA_PORT_CAP_10G_FDX | MEBA_PORT_CAP_FLOW_CTRL |                     \
     MEBA_PORT_CAP_1G_FDX | MEBA_PORT_CAP_25G_FDX | MEBA_PORT_CAP_AUTONEG |                        \
     MEBA_PORT_CAP_SFP_DETECT)

#define EV57U67A_PORT_MAP_ROW(chip, miim, base)                                                    \
    {.chip_port = (chip),                                                                          \
     .miim_addr = (miim),                                                                          \
     .miim_controller = MESA_MIIM_CONTROLLER_0,                                                    \
     .mac_if = MESA_PORT_INTERFACE_SFI,                                                            \
     .max_bw = MESA_BW_25G,                                                                        \
     .cap = MEBA_CAP_EV57U67A,                                                                     \
     .phy_base_port = (base)}

static const port_map_t port_table_ev57u67a_slot_1[] = {
    EV57U67A_PORT_MAP_ROW(56, 27, 0),
    EV57U67A_PORT_MAP_ROW(57, 26, 0),
    EV57U67A_PORT_MAP_ROW(58, 25, 0),
    EV57U67A_PORT_MAP_ROW(59, 24, 0),
};

static const port_map_t port_table_ev57u67a_slot_2[] = {
    EV57U67A_PORT_MAP_ROW(60, 31, 4),
    EV57U67A_PORT_MAP_ROW(61, 30, 4),
    EV57U67A_PORT_MAP_ROW(62, 29, 4),
    EV57U67A_PORT_MAP_ROW(63, 28, 4),
};

#define MEBA_CAP_ev96d50a                                                                          \
    (MEBA_PORT_CAP_VTSS_10G_PHY | MEBA_PORT_CAP_10G_FDX | MEBA_PORT_CAP_FLOW_CTRL |                \
     MEBA_PORT_CAP_1G_FDX | MEBA_PORT_CAP_AUTONEG | MEBA_PORT_CAP_SFP_DETECT)

#define EV96D50A_PORT_MAP_ROW(chip, miim, base)                                                    \
    {.chip_port = (chip),                                                                          \
     .miim_addr = (miim),                                                                          \
     .miim_controller = MESA_MIIM_CONTROLLER_0,                                                    \
     .mac_if = MESA_PORT_INTERFACE_SFI,                                                            \
     .max_bw = MESA_BW_10G,                                                                        \
     .cap = MEBA_CAP_ev96d50a,                                                                     \
     .phy_base_port = (base)}

static const port_map_t port_table_ev96d50a_slot_1[] = {
    EV96D50A_PORT_MAP_ROW(56, 27, 0),
    EV96D50A_PORT_MAP_ROW(57, 26, 0),
    EV96D50A_PORT_MAP_ROW(58, 25, 0),
    EV96D50A_PORT_MAP_ROW(59, 24, 0),
};

static const port_map_t port_table_ev96d50a_slot_2[] = {
    EV96D50A_PORT_MAP_ROW(60, 31, 4),
    EV96D50A_PORT_MAP_ROW(61, 30, 4),
    EV96D50A_PORT_MAP_ROW(62, 29, 4),
    EV96D50A_PORT_MAP_ROW(63, 28, 4),
};

/* On the EV96D50A (Malibu-10) and EV57U68A (LAN80xx) plugin modules, the SFP
 * status GPIOs live on the PHY. Both PHYs have 4 channels x 8 GPIOs, with
 * MOD_DET / TX_FAULT / LOS at the same fixed offsets within each channel's GPIO
 * block, and channels numbered reverse to port_no. */
#define EDSX_PHY_PORTS_PER_SLOT       4
#define EDSX_PHY_CHANNELS_PER_CHIP    4
#define EDSX_PHY_GPIOS_PER_CHANNEL    8
#define EDSX_PHY_GPIO_OFFSET_MOD_DET  1
#define EDSX_PHY_GPIO_OFFSET_TX_FAULT 5
#define EDSX_PHY_GPIO_OFFSET_LOS      6

static mesa_rc edsx_phy_sfp_status_read(meba_inst_t        inst,
                                        mesa_port_no_t     port_no,
                                        meba_sfp_status_t *sfp_status)
{
    const uint32_t     ch = (EDSX_PHY_CHANNELS_PER_CHIP - 1) - (port_no % EDSX_PHY_PORTS_PER_SLOT);
    const uint32_t     gpio_base = ch * EDSX_PHY_GPIOS_PER_CHANNEL;
    vtss_gpio_10g_no_t det = gpio_base + EDSX_PHY_GPIO_OFFSET_MOD_DET;
    vtss_gpio_10g_no_t tx_fault = gpio_base + EDSX_PHY_GPIO_OFFSET_TX_FAULT;
    vtss_gpio_10g_no_t los = gpio_base + EDSX_PHY_GPIO_OFFSET_LOS;
    mepa_device_t     *mepa_dev = inst->phy_devices[port_no];
    mesa_bool_t        raw;

    if (sfp_status == NULL) {
        return MESA_RC_ERR_PARM;
    }

    if (mepa_gpio_in_get(mepa_dev, det, &raw) != VTSS_RC_OK) {
        return MESA_RC_ERROR;
    }
    sfp_status->present = !raw; /* active low */

    if (mepa_gpio_in_get(mepa_dev, tx_fault, &sfp_status->tx_fault) != VTSS_RC_OK) {
        return MESA_RC_ERROR;
    }

    if (mepa_gpio_in_get(mepa_dev, los, &sfp_status->los) != VTSS_RC_OK) {
        return MESA_RC_ERROR;
    }

    return MESA_RC_OK;
}

#define MEBA_CAP_AIS21010                                                                          \
    (MEBA_PORT_CAP_COPPER_10G | MEBA_PORT_CAP_100M_FDX | MEBA_PORT_CAP_1G_FDX |                    \
     MEBA_PORT_CAP_2_5G_FDX | MEBA_PORT_CAP_5G_FDX | MEBA_PORT_CAP_10G_FDX |                       \
     MEBA_PORT_CAP_FLOW_CTRL | MEBA_PORT_CAP_OUT_BAND_STATUS | MEBA_PORT_CAP_NO_FORCE |            \
     MEBA_PORT_CAP_AUTONEG)

static port_map_t port_table_ais21010_slot_1[] = {
    {56, 24, MESA_MIIM_CONTROLLER_0, MESA_PORT_INTERFACE_SFI, MESA_BW_10G, MEBA_CAP_AIS21010, 0,
     false},
};

static port_map_t port_table_ais21010_slot_2[] = {
    {60, 28, MESA_MIIM_CONTROLLER_0, MESA_PORT_INTERFACE_SFI, MESA_BW_10G, MEBA_CAP_AIS21010, 0,
     false},
};

typedef struct {
    const plugin_module_t plugin_module;
    const port_map_t     *port_table[2]; /* [0] = slot 1, [1] = slot 2 */
    uint32_t              port_count;    /* number of ports contributed per slot */
    mesa_bool_t           mcp9902;       /* MCP9902 with ALERT on SFP_IRQ */
    mesa_bool_t           ts_phy;        /* The PHY does the timestamping */
} edsx_module_t;

static const edsx_module_t edsx_modules[] = {
    {.port_table = {port_table_ev57u67a_slot_1, port_table_ev57u67a_slot_2},
     .port_count = 4,
     .mcp9902 = true,
     .ts_phy = true,
     .plugin_module = {.name = "EV57U68A", .sfp_status_read = edsx_phy_sfp_status_read}},
    {.port_table = {port_table_ev96d50a_slot_1, port_table_ev96d50a_slot_2},
     .port_count = 4,
     .mcp9902 = false,
     .plugin_module = {.name = "EV96D50A", .sfp_status_read = edsx_phy_sfp_status_read}},
    {.port_table = {port_table_ais21010_slot_1, port_table_ais21010_slot_2},
     .port_count = 1,
     .mcp9902 = false,
     .plugin_module = {.name = "AIS21010", .sfp_status_read = NULL}},
};

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof(arr[0]))

static const edsx_module_t *edsx_module_find_in(const char *buf)
{
    if (!buf) {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_SIZE(edsx_modules); i++) {
        if (strstr(buf, edsx_modules[i].plugin_module.name)) {
            return &edsx_modules[i];
        }
    }

    return NULL;
}

// On the EDSx, the SFP_IRQ line (GPIO 7) is a wired-OR of the plugin module
// interrupts (LAN8044 INTA_N/INTB_N and the MCP9902 ALERT on EV57U68A), the
// EMC1812 ALERT and the VSC8221 MDINT. The MCP9902 detects a remote diode fault
// at power-up and latches its ALERT, which holds SFP_IRQ low. Masking does not
// release an ALERT that is already latched, so mask the temperature sensor
// alerts and then release them with SMBus Alert Response Address reads.
#define TEMP_SENSOR_REG_STATUS    0x02
#define TEMP_SENSOR_REG_CONFIG    0x03
#define TEMP_SENSOR_REG_CONFIG_WR 0x09
#define TEMP_SENSOR_REG_PRODUCT   0xfd
#define TEMP_SENSOR_REG_MANUF     0xfe
#define TEMP_SENSOR_CONFIG_MASK   0x80
#define SMBUS_ARA_I2C_ADDR        0x0c
#define EDSX_TWI2_OF_NODE         "i2c@600103000"

typedef struct {
    const char *name;
    uint8_t     manuf_id;
    uint8_t     product_id;
} temp_sensor_t;

static const temp_sensor_t temp_sensor_mcp9902 = {"MCP9902", 0x5d, 0x20};
static const temp_sensor_t temp_sensor_emc1812 = {"EMC1812", 0x54, 0x81};

// Raw I2C access on /dev/i2c-<bus>. wr_len bytes are written, then rd_len bytes
// are read (either may be zero).
static mesa_rc fa_i2c_dev_xfer(int      bus,
                               uint8_t  i2c_addr,
                               uint8_t *wr,
                               uint16_t wr_len,
                               uint8_t *rd,
                               uint16_t rd_len)
{
    char                       name[32];
    struct i2c_msg             msg[2];
    struct i2c_rdwr_ioctl_data pkt = {.msgs = msg, .nmsgs = 0};
    int                        fd, rc;

    snprintf(name, sizeof(name), "/dev/i2c-%d", bus);
    if ((fd = open(name, O_RDWR)) < 0) {
        return MESA_RC_ERROR;
    }
    if (wr_len) {
        msg[pkt.nmsgs].addr = i2c_addr;
        msg[pkt.nmsgs].flags = 0;
        msg[pkt.nmsgs].len = wr_len;
        msg[pkt.nmsgs].buf = wr;
        pkt.nmsgs++;
    }
    if (rd_len) {
        msg[pkt.nmsgs].addr = i2c_addr;
        msg[pkt.nmsgs].flags = I2C_M_RD;
        msg[pkt.nmsgs].len = rd_len;
        msg[pkt.nmsgs].buf = rd;
        pkt.nmsgs++;
    }
    rc = ioctl(fd, I2C_RDWR, &pkt);
    close(fd);
    return rc < 0 ? MESA_RC_ERROR : MESA_RC_OK;
}

static mesa_rc fa_i2c_dev_reg_read(int bus, uint8_t i2c_addr, uint8_t reg, uint8_t *value)
{
    return fa_i2c_dev_xfer(bus, i2c_addr, &reg, 1, value, 1);
}

static mesa_rc fa_i2c_dev_reg_write(int bus, uint8_t i2c_addr, uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = {reg, value};

    return fa_i2c_dev_xfer(bus, i2c_addr, buf, 2, NULL, 0);
}

// Mask the ALERT output of a temperature sensor, if it is present
static mesa_bool_t fa_temp_sensor_alert_mask(meba_inst_t          inst,
                                             int                  bus,
                                             uint8_t              i2c_addr,
                                             const temp_sensor_t *sensor)
{
    uint8_t manuf, product, config, status;

    if (fa_i2c_dev_reg_read(bus, i2c_addr, TEMP_SENSOR_REG_MANUF, &manuf) != MESA_RC_OK ||
        fa_i2c_dev_reg_read(bus, i2c_addr, TEMP_SENSOR_REG_PRODUCT, &product) != MESA_RC_OK ||
        manuf != sensor->manuf_id || product != sensor->product_id) {
        return FALSE;
    }

    if (fa_i2c_dev_reg_read(bus, i2c_addr, TEMP_SENSOR_REG_CONFIG, &config) != MESA_RC_OK ||
        fa_i2c_dev_reg_write(bus, i2c_addr, TEMP_SENSOR_REG_CONFIG_WR,
                             config | TEMP_SENSOR_CONFIG_MASK) != MESA_RC_OK ||
        fa_i2c_dev_reg_read(bus, i2c_addr, TEMP_SENSOR_REG_CONFIG, &config) != MESA_RC_OK ||
        !(config & TEMP_SENSOR_CONFIG_MASK)) {
        T_E(inst, "i2c-%d 0x%02x: Failed to mask the %s ALERT", bus, i2c_addr, sensor->name);
        return FALSE;
    }

    (void)fa_i2c_dev_reg_read(bus, i2c_addr, TEMP_SENSOR_REG_STATUS, &status);
    T_I(inst, "i2c-%d 0x%02x: %s ALERT masked (status 0x%02x)", bus, i2c_addr, sensor->name,
        status);
    return TRUE;
}

// Release latched ALERTs on a bus with SMBus Alert Response Address reads. Each
// read releases one device, so read until no device responds.
static void fa_smbus_alert_release(meba_inst_t inst, int bus)
{
    uint8_t addr;

    for (int i = 0; i < 8; i++) {
        if (fa_i2c_dev_xfer(bus, SMBUS_ARA_I2C_ADDR, NULL, 0, &addr, 1) != MESA_RC_OK) {
            return;
        }
        T_I(inst, "i2c-%d: ALERT released (ARA response 0x%02x)", bus, addr);
    }
}

// Find the I2C bus of the TWI2 controller. It is only present if the device
// tree enables it.
static int fa_i2c_bus_find(const char *of_node)
{
    char    path[64], link[PATH_MAX];
    ssize_t len;
    size_t  node_len = strlen(of_node);

    for (int bus = 0; bus < 16; bus++) {
        snprintf(path, sizeof(path), "/sys/bus/i2c/devices/i2c-%d/of_node", bus);
        if ((len = readlink(path, link, sizeof(link) - 1)) < 0) {
            continue;
        }
        link[len] = 0;
        if (len > node_len && link[len - node_len - 1] == '/' &&
            strcmp(&link[len - node_len], of_node) == 0) {
            return bus;
        }
    }
    return -1;
}

static void fa_pcb8415_alert_init(meba_inst_t          inst,
                                  const edsx_module_t *slot1_module,
                                  const edsx_module_t *slot2_module)
{
    const edsx_module_t *slots[] = {slot1_module, slot2_module};
    int                  bus;

    // The plugin modules are on i2c-1 (slot 1) and i2c-2 (slot 2), see
    // read_sfp_plugin_module()
    for (int i = 0; i < ARRAY_SIZE(slots); i++) {
        if (slots[i] && slots[i]->mcp9902) {
            bus = i + 1;
            if (fa_temp_sensor_alert_mask(inst, bus, 0x4c, &temp_sensor_mcp9902)) {
                fa_smbus_alert_release(inst, bus);
            }
        }
    }

    // The EMC1812 is on TWI2. Its address depends on the THERM/ADDR strap, which
    // has been seen as both 0x3c and 0x1c.
    if ((bus = fa_i2c_bus_find(EDSX_TWI2_OF_NODE)) < 0) {
        T_I(inst, "No TWI2 bus, cannot mask the EMC1812 ALERT");
        return;
    }
    if (fa_temp_sensor_alert_mask(inst, bus, 0x3c, &temp_sensor_emc1812) ||
        fa_temp_sensor_alert_mask(inst, bus, 0x1c, &temp_sensor_emc1812)) {
        fa_smbus_alert_release(inst, bus);
    }
}

static void fa_pcb8415_init_port(meba_inst_t          inst,
                                 const edsx_module_t *slot1_module,
                                 const edsx_module_t *slot2_module)
{
    meba_board_state_t  *board = INST2BOARD(inst);
    const edsx_module_t *slots[] = {slot1_module, slot2_module};
    int                  port_cnt = 0;

    for (int i = 0; i < ARRAY_SIZE(slots); i++) {
        if (!slots[i]) {
            continue;
        }

        fa_init_port_table(inst, port_cnt, slots[i]->port_count, slots[i]->port_table[i]);
        for (uint32_t p = 0; p < slots[i]->port_count; p++) {
            board->port[port_cnt + p].plugin_module = &slots[i]->plugin_module;
            board->port[port_cnt + p].ts_phy = slots[i]->ts_phy;
        }
        port_cnt += slots[i]->port_count;
    }
    fa_init_port_table(inst, port_cnt, 1, port_table_npi_port);
    fa_pcb8415_alert_init(inst, slot1_module, slot2_module);
    // NPI port must reference itself as phy_base_port. The default (0) would
    // incorrectly link it to a plugin-module PHY (e.g. AQR-based AIS21010)
    // whose private data is not phy_data_t, causing a type-punning crash in
    // phy_1g_link_base_port when it reads the device pointer as port_no.
    board->port[port_cnt].map.phy_base_port = port_cnt;
}

static void fa_pcb134_init_port(meba_inst_t inst, mesa_port_no_t port_no, meba_port_entry_t *entry)
{
    meba_board_state_t *board = INST2BOARD(inst);

    switch (board->port_cfg) {
    case VTSS_BOARD_CONF_6x10G_NPI:
    case VTSS_BOARD_CONF_9x10G_NPI:
    case VTSS_BOARD_CONF_12x10G_NPI:
    case VTSS_BOARD_CONF_16x10G_NPI:
    case VTSS_BOARD_CONF_20x10G_NPI:
        if (port_no < board->port_cnt - 1) {
            mesa_port_interface_t mac_if = MESA_PORT_INTERFACE_SFI;
            if (board->beaglebone) {
                // Hardcode some ports to support CuSFP as we are missing I2C
                // support
                mac_if = port_no < 8 ? MESA_PORT_INTERFACE_SGMII_CISCO : MESA_PORT_INTERFACE_SFI;
            }
            update_entry(inst, entry, mac_if, MESA_BW_10G,
                         port_no < 4 ? port_no + 12 : port_no + 44); // 56-63(25G)
        } else if (port_no == board->port_cnt - 1) {
            if (board->ls1046) {
                entry->map.chip_port = CHIP_PORT_UNUSED;
                entry->cap = MEBA_PORT_CAP_CPU | MEBA_PORT_CAP_AUTONEG;
            } else {
                // NPI port
                update_entry(inst, entry, MESA_PORT_INTERFACE_SGMII, MESA_BW_1G, 64);
            }
        } else {
            entry->map.chip_port = CHIP_PORT_UNUSED;
        }
        break;
    case VTSS_BOARD_CONF_8x25G_NPI:
        if (port_no < board->port_cnt - 1) {
            // 25G ports
            update_entry(inst, entry, MESA_PORT_INTERFACE_SFI, MESA_BW_25G,
                         56 + port_no); // 56-63(25G)
        } else if (port_no == board->port_cnt - 1) {
            if (board->ls1046) {
                entry->map.chip_port = CHIP_PORT_UNUSED;
                entry->cap = MEBA_PORT_CAP_CPU | MEBA_PORT_CAP_AUTONEG;
            } else {
                // NPI port
                update_entry(inst, entry, MESA_PORT_INTERFACE_SGMII, MESA_BW_1G, 64);
            }
        } else {
            entry->map.chip_port = CHIP_PORT_UNUSED;
        }
        break;
    case VTSS_BOARD_CONF_10x10G_4x25G_NPI:
        if (port_no < 10) {
            // 10G ports, chip ports: 12-15,48-53.
            update_entry(inst, entry, MESA_PORT_INTERFACE_SFI, MESA_BW_10G,
                         port_no < 4 ? port_no + 12 : port_no + 44);
        } else if (port_no < 14) {
            // 25G ports, chip ports: 56-59.
            update_entry(inst, entry, MESA_PORT_INTERFACE_SFI, MESA_BW_25G, 56 + port_no - 10);
        } else if (port_no == 14) {
            // NPI port, chip port: 64.
            update_entry(inst, entry, MESA_PORT_INTERFACE_SGMII, MESA_BW_1G, 64);
        } else {
            entry->map.chip_port = CHIP_PORT_UNUSED;
        }
        break;

    default: T_E(inst, "Board type (%d) not supported!", board->type);
    }
}

static void fa_pcb135_init_port(meba_inst_t inst, mesa_port_no_t port_no, meba_port_entry_t *entry)
{
    meba_board_state_t   *board = INST2BOARD(inst);
    mesa_port_interface_t if_type;
    uint32_t              chip_port;
    mesa_internal_bw_t    bw;

    switch (board->port_cfg) {
    case VTSS_BOARD_CONF_24x1G_4x10G_NPI:
        if (port_no < 24) {
            update_entry(inst, entry, MESA_PORT_INTERFACE_QSGMII, MESA_BW_1G, port_no);
            entry->poe_port =
                entry->map.chip_port % 24; // Each PD69200 controller controls 24 ports.
            entry->poe_support = true;
            if (board->gpy241_present) {
                // PCB135 rev 4,5 with Indy Phy. Each Phy covers 4 ports
                entry->phy_base_port = (port_no / 4) * 4;
            }
        } else if (port_no < 28) {
            chip_port = 56 + port_no - 24;
            if (board->gpy241_present && board->gpy241_usxgmii_mode && (chip_port % 16 == 8)) {
                if_type = MESA_PORT_INTERFACE_QXGMII; // chip_ports 8,24,40,56 -> SD25
                bw = MESA_BW_2G5;
            } else if (board->gpy241_present && board->gpy241_usxgmii_mode) {
                if_type = MESA_PORT_INTERFACE_NO_CONNECTION;
                bw = MESA_BW_1G;
            } else if (board->gpy241_present) {
                if_type = MESA_PORT_INTERFACE_SGMII_2G5;
                bw = MESA_BW_2G5;
            } else {
                if_type = MESA_PORT_INTERFACE_SFI;
                bw = MESA_BW_10G;
            }
            update_entry(inst, entry, if_type, bw, chip_port); // 10G: 56-59
        } else if (port_no == 28) {
            update_entry(inst, entry, MESA_PORT_INTERFACE_SGMII, MESA_BW_1G, 64);
        } else {
            entry->map.chip_port = CHIP_PORT_UNUSED;
        }
        break;
    case VTSS_BOARD_CONF_48x1G_4x10G_NPI:
        if (port_no < 48) {
            update_entry(inst, entry, MESA_PORT_INTERFACE_QSGMII, MESA_BW_1G, port_no);
            entry->poe_port =
                entry->map.chip_port % 24; // Each PD69200 controller controls 24 ports.
            entry->poe_support = true;
            if (board->gpy241_present) {
                // PCB135 rev 4,5 with Indy Phy. Each Phy covers 4 ports
                entry->phy_base_port = (port_no / 4) * 4;
            }
        } else if (port_no < 52) {
            chip_port = 56 + port_no - 48;
            if (board->gpy241_present && board->gpy241_usxgmii_mode && (chip_port % 16 == 8)) {
                if_type = MESA_PORT_INTERFACE_QXGMII; // chip_ports 8,24,40,56 -> SD25
                bw = MESA_BW_2G5;
            } else if (board->gpy241_present && board->gpy241_usxgmii_mode) {
                if_type = MESA_PORT_INTERFACE_NO_CONNECTION;
                bw = MESA_BW_1G;
            } else if (board->gpy241_present) {
                if_type = MESA_PORT_INTERFACE_SGMII_2G5;
                bw = MESA_BW_2G5;
            } else {
                if_type = MESA_PORT_INTERFACE_SFI;
                bw = MESA_BW_10G;
            }
            update_entry(inst, entry, if_type, bw, chip_port); // 10G: 56-59
        } else if (port_no == 52) {
            update_entry(inst, entry, MESA_PORT_INTERFACE_SGMII, MESA_BW_1G, 64);
        } else {
            entry->map.chip_port = CHIP_PORT_UNUSED;
        }
        break;
    case VTSS_BOARD_CONF_48x1G_4x10G_4x25G_NPI:
    case VTSS_BOARD_CONF_48x1G_8x10G_NPI:
        if (port_no < 48) {
            if (board->gpy241_present) {
                board->port[port_no].ts_phy = true;
            }
            if (board->gpy241_present && board->gpy241_usxgmii_mode && (port_no % 16 == 8)) {
                // QXGMII Test mode, this will disable QSGMII ports
                if_type = MESA_PORT_INTERFACE_QXGMII; // chip_ports 8,24,40,56 -> SD25
                bw = MESA_BW_2G5;
            } else {
                if_type = MESA_PORT_INTERFACE_QSGMII;
                bw = MESA_BW_1G;
            }
            update_entry(inst, entry, if_type, bw, port_no);
            if (entry->map.chip_port == 0) { // MESA-1022
                entry->phy_base_port = port_no;
            } else {
                entry->phy_base_port = (port_no / 4) * 4;
            }
            entry->poe_port =
                entry->map.chip_port % 24; // Each PD69200 controller controls 24 ports.
            entry->poe_support = true;
        } else if (port_no < 52) {
            chip_port = 56 + port_no - 48;
            if (board->gpy241_present && board->gpy241_usxgmii_mode && (chip_port % 16 == 8)) {
                if_type = MESA_PORT_INTERFACE_QXGMII; // chip_ports 8,24,40,56 -> SD25
                bw = MESA_BW_2G5;
            } else if (board->gpy241_present && board->gpy241_usxgmii_mode) {
                if_type = MESA_PORT_INTERFACE_NO_CONNECTION;
                bw = MESA_BW_1G;
            } else if (board->gpy241_present) {
                if_type = MESA_PORT_INTERFACE_SGMII_2G5;
                bw = MESA_BW_2G5;
            } else {
                if_type = MESA_PORT_INTERFACE_SFI;
                bw = MESA_BW_10G;
            }
            update_entry(inst, entry, if_type, bw, chip_port); // 10G: 56-59
        } else if (port_no < 56) {
            mesa_internal_bw_t bw = board->port_cfg == VTSS_BOARD_CONF_48x1G_4x10G_4x25G_NPI
                                        ? MESA_BW_25G
                                        : MESA_BW_10G;
            update_entry(inst, entry, MESA_PORT_INTERFACE_SFI, bw,
                         56 + port_no - 48); // 25G: 60-63
        } else if (port_no == 56) {
            // Make sure that this PHY doesn't mess with other PHYs.
            entry->phy_base_port = port_no;
            update_entry(inst, entry, MESA_PORT_INTERFACE_SGMII, MESA_BW_1G, 64);
        } else {
            entry->map.chip_port = CHIP_PORT_UNUSED;
        }
        break;
    case VTSS_BOARD_CONF_36x1G_4x2G5_4x25G_NPI:
        uint32_t map[] = {0,  1,  2,  3,  4,  5,  6,  7,  12, 13, 14, 15, 16, 17, 18,
                          19, 20, 21, 22, 23, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37,
                          38, 39, 44, 45, 46, 47, 56, 8,  24, 40, 60, 61, 62, 63, 64};
        chip_port = map[port_no];
        if (port_no < 36) {
            entry->phy_base_port = (port_no / 4) * 4;
            board->port[port_no].ts_phy = true;
            if_type = MESA_PORT_INTERFACE_QSGMII;
            bw = MESA_BW_1G;
        } else if (port_no < 40) {
            if_type = MESA_PORT_INTERFACE_QXGMII; // chip_ports 8,24,40,56 -> SD25
            bw = MESA_BW_2G5;
        } else if (port_no < 44) {
            if_type = MESA_PORT_INTERFACE_SFI;
            bw = MESA_BW_25G;
        } else {
            bw = MESA_BW_1G;
            entry->phy_base_port = port_no;
            if_type = MESA_PORT_INTERFACE_SGMII;
        }
        update_entry(inst, entry, if_type, bw, chip_port);
        break;
    default: T_E(inst, "Board type (%d) not supported!", board->type);
    }
    if (entry->map.chip_port >= 56 && entry->map.chip_port <= 59) {
        entry->cap &= ~MEBA_PORT_CAP_SFP_DETECT; // No SFP detection on Aquantia
                                                 // connected ports
    }
}

static void fa_pcb135_board_init(meba_inst_t inst)
{
    mesa_sgpio_conf_t   conf;
    uint32_t            port, gpio_no;
    meba_board_state_t *board = INST2BOARD(inst);

    /* Configure GPIOs for MIIM/MDIO bus 0-1, QSGMII ports */
    for (gpio_no = 56; gpio_no < 60; gpio_no++) {
        (void)mesa_gpio_mode_set(NULL, 0, gpio_no, MESA_GPIO_ALT_0);
    }
    /* Configure GPIOs for MIIM/MDIO bus 3, NPI port */
    (void)mesa_gpio_mode_set(NULL, 0, 52, MESA_GPIO_ALT_1);
    (void)mesa_gpio_mode_set(NULL, 0, 53, MESA_GPIO_ALT_1);

    /* GPIOs for SGPIO Group 1: LEDs for 10/25G ports  */
    (void)mesa_gpio_mode_set(NULL, 0, 4, MESA_GPIO_ALT_0);  // SGPIO Grp 1 / CLK
    (void)mesa_gpio_mode_set(NULL, 0, 5, MESA_GPIO_ALT_0);  // SGPIO Grp 1 / DO
    (void)mesa_gpio_mode_set(NULL, 0, 12, MESA_GPIO_ALT_0); // SGPIO Grp 1 / DI
    (void)mesa_gpio_mode_set(NULL, 0, 13, MESA_GPIO_ALT_0); // SGPIO Grp 1 / LD

    /* GPIOs for SGPIO Group 2: SFP signals for 10/25G ports   */
    (void)mesa_gpio_mode_set(NULL, 0, 30, MESA_GPIO_ALT_0); // SGPIO Grp 2 / Clk
    (void)mesa_gpio_mode_set(NULL, 0, 31, MESA_GPIO_ALT_0); // SGPIO Grp 2 / LD
    (void)mesa_gpio_mode_set(NULL, 0, 32, MESA_GPIO_ALT_0); // SGPIO Grp 2 / DO
    (void)mesa_gpio_mode_set(NULL, 0, 33, MESA_GPIO_ALT_0); // SGPIO Grp 2 / DI

    /* SGPIO group 1 controls Port LEDs for D60-D63  */
    /* and Port LED function indicator (p24-p27)  */
    if (mesa_sgpio_conf_get(NULL, 0, 1, &conf) == MESA_RC_OK) {
        /* The blink mode 0 is 5 HZ for link activity and collision in half
         * duplex. */
        conf.bmode[0] = MESA_SGPIO_BMODE_5;
        conf.bit_count = 2;

        for (port = 24; port < 32; port++) {
            conf.port_conf[port].enabled = 1;
            conf.port_conf[port].mode[0] = MESA_SGPIO_MODE_ON; // Turn on LEDs while booting
            conf.port_conf[port].mode[1] = MESA_SGPIO_MODE_OFF;
        }
        (void)mesa_sgpio_conf_set(NULL, 0, 1, &conf);
    }

    /* SGPIO group 2 controls SFP signals for the 4x25G ports */
    if (mesa_sgpio_conf_get(NULL, 0, 2, &conf) == MESA_RC_OK) {
        conf.bmode[0] = MESA_SGPIO_BMODE_5;
        conf.bit_count = 3;
        for (port = 28; port < 32; port++) {
            conf.port_conf[port].enabled = 1;
            conf.port_conf[port].int_pol_high[0] = true; // LOS interrupt is active high (input)
            conf.port_conf[port].int_pol_high[2] =
                true; // TX_FAULT interrupt is active high (input)
            conf.port_conf[port].mode[0] =
                MESA_SGPIO_MODE_OFF;                           // TXDisable is enabled through
                                                               // fa_port_admin_state_set() (output)
            conf.port_conf[port].mode[1] = MESA_SGPIO_MODE_ON; // Ratesel0 always eanbled (output)
            conf.port_conf[port].mode[2] = MESA_SGPIO_MODE_ON; // Ratesel1 always eanbled (output)
        }
        conf.port_conf[0].enabled = true;           // I2C
        conf.port_conf[16].enabled = true;          // I2C
        conf.port_conf[17].enabled = true;          // Elise Phy
        conf.port_conf[18].enabled = true;          // Elise Phy
        conf.port_conf[17].int_pol_high[0] = false; // INTR for QSGMII Elise Phy 0-1 (8 instances)
        conf.port_conf[17].int_pol_high[1] = false; // INTR for QSGMII Elise Phy 2-3 (8 instances)
        conf.port_conf[17].int_pol_high[2] = false; // INTR for QSGMII Elise Phy 4-5 (8 instances)
        conf.port_conf[18].int_pol_high[0] = false; // INTR for QSGMII Elise Phy 6-7 (8 instances)
        conf.port_conf[18].int_pol_high[1] = false; // INTR for QSGMII Elise Phy 8-9 (8 instances)
        conf.port_conf[18].int_pol_high[2] = false; // INTR for QSGMII Elise Phy 10-11 (8 instances)
        (void)mesa_sgpio_conf_set(NULL, 0, 2, &conf);
    }
    /* Turn on the Status LED to Red */
    mesa_gpio_direction_set(NULL, 0, STATUSLED_G_GPIO, true);
    mesa_gpio_direction_set(NULL, 0, STATUSLED_R_GPIO, true);
    inst->api.meba_status_led_set(inst, MEBA_LED_TYPE_FRONT, MEBA_LED_COLOR_RED);

    /* Aquantia (or Board) Reset GPIO */
    mesa_gpio_direction_set(NULL, 0, AQR_RESET, true);

    (void)mesa_gpio_write(NULL, 0, AQR_RESET, false);
    VTSS_MSLEEP(1);
    // Take Aquantia (or Board) Phy out of reset
    (void)mesa_gpio_write(NULL, 0, AQR_RESET, true);

    if (board->gpy241_present) {
        // Reset Indy phy (GPIO 19)
        gpio_no = 19;
        (void)mesa_gpio_mode_set(NULL, 0, gpio_no, MESA_GPIO_OUT);
        (void)mesa_gpio_write(NULL, 0, gpio_no, 0);
        VTSS_MSLEEP(10);
        (void)mesa_gpio_write(NULL, 0, gpio_no, 1);

        // Delay for gpy241 phy coming out of reset
        VTSS_MSLEEP(1000);
    } else {
        // Delay for AQR phy coming out of reset
        VTSS_MSLEEP(50);
    }

    /* We must increase the drive strength for MIIM/MDIO bus 3  */
    /* with HSIOWRAP:GPIO_CFG:G_DS[52-53] = 2.                  */
    /* Currently unsupported in the API therefore direct write  */
    mesa_reg_write(NULL, 0, 0x4142038, 0xE);
    mesa_reg_write(NULL, 0, 0x4142039, 0xE);
}

static void fa_pcb134_board_init(meba_inst_t inst)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_sgpio_conf_t   conf;
    uint32_t            port;

    if (!board->ls1046) { // ls1046 has it own MIIM bus to the phy
        // Configure GPIOs for MIIM/MDIO bus 3
        (void)mesa_gpio_mode_set(NULL, 0, 52, MESA_GPIO_ALT_1);
        (void)mesa_gpio_mode_set(NULL, 0, 53, MESA_GPIO_ALT_1);
    }
    /* GPIOs for SGPIO Group 0. */
    (void)mesa_gpio_mode_set(NULL, 0, 0, MESA_GPIO_ALT_0); // SGPIO Grp 0 / CLK
    (void)mesa_gpio_mode_set(NULL, 0, 1, MESA_GPIO_ALT_0); // SGPIO Grp 0 / DO
    (void)mesa_gpio_mode_set(NULL, 0, 2, MESA_GPIO_ALT_0); // SGPIO Grp 0 / DI
    (void)mesa_gpio_mode_set(NULL, 0, 3, MESA_GPIO_ALT_0); // SGPIO Grp 0 / LD
    /* GPIOs for SGPIO Group 1. */
    (void)mesa_gpio_mode_set(NULL, 0, 4, MESA_GPIO_ALT_0); // SGPIO Grp 1 / CLK
    (void)mesa_gpio_mode_set(NULL, 0, 5, MESA_GPIO_ALT_0); // SGPIO Grp 1 / DO
    /* GPIOs for SGPIO Group 2. */
    (void)mesa_gpio_mode_set(NULL, 0, 30, MESA_GPIO_ALT_0); // SGPIO Grp 2 / Clk
    (void)mesa_gpio_mode_set(NULL, 0, 31, MESA_GPIO_ALT_0); // SGPIO Grp 2 / LD
    (void)mesa_gpio_mode_set(NULL, 0, 32, MESA_GPIO_ALT_0); // SGPIO Grp 2 / DO
    (void)mesa_gpio_mode_set(NULL, 0, 33, MESA_GPIO_ALT_0); // SGPIO Grp 2 / DI

    /* SGPIO group 0 controls Port LEDs for DEV64, D12-D15  */
    /* p0 -> D64, 8-11 -> Led-tower, p12-15 -> D12-D15  */
    if (mesa_sgpio_conf_get(NULL, 0, 0, &conf) == MESA_RC_OK) {
        /* The blink mode 0 is 5 HZ for link activity and collision in half
         * duplex. */
        conf.bmode[0] = MESA_SGPIO_BMODE_5;
        conf.bit_count = 2;
        for (port = 8; port < 16; port++) {
            conf.port_conf[port].enabled = 1;
            conf.port_conf[port].mode[0] = MESA_SGPIO_MODE_ON; // Turn on LEDs while booting
            conf.port_conf[port].mode[1] = MESA_SGPIO_MODE_OFF;
        }
        (void)mesa_sgpio_conf_set(NULL, 0, 0, &conf);
    }

    /* SGPIO group 1 controls Port LEDs for DEV48-DEV63  */
    /* p16-31 -> D48-D63 */
    if (mesa_sgpio_conf_get(NULL, 0, 1, &conf) == MESA_RC_OK) {
        /* The blink mode 0 is 5 HZ for link activity and collision in half
         * duplex. */
        conf.bmode[0] = MESA_SGPIO_BMODE_5;
        conf.bit_count = 2;
        for (port = 16; port < 32; port++) {
            conf.port_conf[port].enabled = 1;
            conf.port_conf[port].mode[0] = MESA_SGPIO_MODE_ON; // Turn on LEDs while booting
            conf.port_conf[port].mode[1] = MESA_SGPIO_MODE_OFF;
        }
        (void)mesa_sgpio_conf_set(NULL, 0, 1, &conf);
    }

    /* Setup SGPIO group 2 controls SFP signals */
    if (mesa_sgpio_conf_get(NULL, 0, 2, &conf) == MESA_RC_OK) {
        conf.bmode[0] = MESA_SGPIO_BMODE_5;
        conf.bit_count = 3;
        // Setup p0 for S0
        // p0 has to be enabled in order for the bit shifting
        // to work as expected and p12-31 end up being mapped
        // to the front ports (SFP1-20), but it is not used for
        // anything else, so no additional conf is applied.
        conf.port_conf[0].enabled = 1;
        /* conf.port_conf[0].mode[0] = MESA_SGPIO_MODE_OFF; */
        /* conf.port_conf[31].mode[1] = MESA_SGPIO_MODE_OFF; */
        // SW_WA_PCB134
        // Due to a hardware bug in PCB134, all SGPIOs in group 2
        // are shifted to the left by 1 bit, so p31b0 is p31b1,
        // p31b1 is p31b2 and p31b2 is p32b0.
        // Since there is no p32, we are enabling one more port
        // in the SGPIO port map, thus shifting all SGPIOs by 3 bits
        // to the right and p32b0 is now accessible at p31b0.
        conf.port_conf[11].enabled = 1;
        // Setup p12-31 for S13-32 (SFPs 1-20)
        for (port = 12; port < 32; port++) {
            // SW_WA_PCB134
            // Due to a hardware bug in PCB134, all SGPIOs in group 2
            // are shifted to the left by 1 bit, so p31b0 is p31b1,
            // p31b1 is p31b2 and p31b2 is p32b0.
            // Since there is no p32, we are enabling one more port
            // in the SGPIO port map, thus shifting all SGPIOs by 3 bits
            // to the right and p32b0 is now accessible at p31b0.
            conf.port_conf[port].enabled = 1;
            conf.port_conf[port - 1].int_pol_high[1] = true; // LOS interrupt is active high (input)
            conf.port_conf[port].int_pol_high[0] =
                true; // TX_FAULT interrupt is active high (input)
            conf.port_conf[port - 1].mode[1] =
                MESA_SGPIO_MODE_OFF; // TXDisable is enabled through
                                     // fa_port_admin_state_set() (output)
            conf.port_conf[port - 1].mode[2] =
                MESA_SGPIO_MODE_ON;                            // Ratesel0 always enabled (output)
            conf.port_conf[port].mode[0] = MESA_SGPIO_MODE_ON; // Ratesel1 always enabled (output)
        }
        (void)mesa_sgpio_conf_set(NULL, 0, 2, &conf);
    }

    /* Turn on the Status LED to RED */
    mesa_gpio_direction_set(NULL, 0, STATUSLED_G_GPIO, true);
    mesa_gpio_direction_set(NULL, 0, STATUSLED_R_GPIO, true);
    inst->api.meba_status_led_set(inst, MEBA_LED_TYPE_FRONT, MEBA_LED_COLOR_RED);
}

static mesa_bool_t port_activity(meba_inst_t               inst,
                                 mesa_port_no_t            port_no,
                                 const mesa_port_status_t *status)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_status_t *old_status = &board->port[port_no].status;
    mesa_bool_t         link_activity = false;

    if (old_status->link != status->link || old_status->speed != status->speed ||
        old_status->fdx != status->fdx || old_status->fiber != status->fiber) {
        link_activity = true;
        *old_status = *status;
    }
    if (!link_activity && !board->port[port_no].activity) {
        return false; // No Activity
    }
    board->port[port_no].activity = link_activity;
    return true; // Activity
}

static const board_func_t board_funcs[] = {
    [BOARD_TYPE_SPARX5_PCB134] =
        {
                                    .board_init = fa_pcb134_board_init,
                                    .init_port = fa_pcb134_init_port,
                                    },
    [BOARD_TYPE_SPARX5_PCB135] =
        {
                                    .board_init = fa_pcb135_board_init,
                                    .init_port = fa_pcb135_init_port,
                                    },
    [BOARD_TYPE_SPARX5_PCB8415] =
        {
                                    .board_init = fa_pcb134_board_init,
                                    .init_port = NULL,
                                    },
};

static mesa_bool_t get_sfp_status(meba_inst_t             inst,
                                  mesa_port_no_t          port_no,
                                  mesa_sgpio_port_data_t *data,
                                  sfp_signal_t            sfp)
{
    meba_board_state_t *board = INST2BOARD(inst);
    uint32_t            sgpio_port = PORT_2_SGPIO_PORT(board, port_no);

    if (sgpio_port >= MESA_SGPIO_PORTS) {
        T_E(inst, "Invalid port %d, sgpio_port %d", port_no, sgpio_port);
        return false;
    }

    /* For now the pcb8415 doesn't have support for sfp */
    if (board->type == BOARD_TYPE_SPARX5_PCB8415) {
        return false;
    }

    // SW_WA_PCB134
    // Due to a hardware bug in PCB134, all SGPIOs in group 2
    // are shifted to the left by 1 bit, so p31b0 is p31b1,
    // p31b1 is p31b2 and p31b2 is p32b0.
    // Since there is no p32, we are enabling one more port
    // in the SGPIO port map, thus shifting all SGPIOs by 3 bits
    // to the right and p32b0 is now accessible at p31b0.
    if (sfp == SFP_DETECT) {
        if (board->type == BOARD_TYPE_SPARX5_PCB134) {
            return !data[sgpio_port - 1].value[2]; // The SFP detect signal is inverted
        } else {
            return !data[sgpio_port].value[1]; // The SFP detect signal is inverted
        }
    } else if (sfp == SFP_FAULT) {
        if (board->type == BOARD_TYPE_SPARX5_PCB134) {
            return data[sgpio_port].value[0];
        } else {
            return data[sgpio_port].value[2];
        }
    } else if (sfp == SFP_LOS) {
        if (board->type == BOARD_TYPE_SPARX5_PCB134) {
            return data[sgpio_port - 1].value[1];
        } else {
            return data[sgpio_port].value[0];
        }
    } else {
        T_E(inst, "Unknown signal");
    }
    return false;
}

static mesa_rc gpio_handler(meba_inst_t         inst,
                            meba_board_state_t *board,
                            meba_event_signal_t signal_notifier)
{
    uint32_t    gpio;
    int         gpio_cnt = MESA_CAP(MESA_CAP_MISC_GPIO_CNT);
    mesa_bool_t gpio_events[gpio_cnt], gpio_state[gpio_cnt];
    mesa_rc     rc;
    int         handled = 0;

    if ((rc = mesa_gpio_event_poll(NULL, 0, gpio_events)) != MESA_RC_OK) {
        T_E(inst, "mesa_gpio_event_poll: %d", rc);
        return rc;
    }

    // Disable the interrupt while handling the event
    memset(gpio_state, 0, sizeof(gpio_state));
    for (gpio = 0; gpio < gpio_cnt; gpio++) {
        if (gpio_events[gpio]) {
            T_D(inst, "Got interrupt from gpio #%u", gpio);
            (void)mesa_gpio_read(NULL, 0, gpio, &gpio_state[gpio]);
        }
    }

    switch (board->type) {
    case BOARD_TYPE_SPARX5_PCB134:
    case BOARD_TYPE_SPARX5_PCB135:
    case BOARD_TYPE_SPARX5_PCB8415:
        if (gpio_events[2]) {
            if ((rc = mesa_gpio_event_enable(NULL, 0, 2, false)) != MESA_RC_OK) {
                T_E(inst, "mesa_gpio_event_enable = %d", rc);
            }
            signal_notifier(MEBA_EVENT_PUSH_BUTTON, 0);
            handled++;
        }
        break;

    default: T_E(inst, "Board type (%d) not supported!", board->type); return MESA_RC_ERROR;
    }

    return handled ? MESA_RC_OK : MESA_RC_ERROR;
}

static mesa_rc kr_irq2port(meba_inst_t inst, mesa_irq_t chip_irq, mesa_port_no_t *port_no)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_rc             rc = MESA_RC_ERROR;
    uint32_t            chip_port;

    // Convert chip IRQs to to chip ports
    // and check if the chip port exists in the port map.
    switch (chip_irq) {
    case MESA_IRQ_KR_SD10G_0:  chip_port = 12; break;
    case MESA_IRQ_KR_SD10G_1:  chip_port = 13; break;
    case MESA_IRQ_KR_SD10G_2:  chip_port = 14; break;
    case MESA_IRQ_KR_SD10G_3:  chip_port = 15; break;
    case MESA_IRQ_KR_SD10G_4:  chip_port = 48; break;
    case MESA_IRQ_KR_SD10G_5:  chip_port = 49; break;
    case MESA_IRQ_KR_SD10G_6:  chip_port = 50; break;
    case MESA_IRQ_KR_SD10G_7:  chip_port = 51; break;
    case MESA_IRQ_KR_SD10G_8:  chip_port = 52; break;
    case MESA_IRQ_KR_SD10G_9:  chip_port = 53; break;
    case MESA_IRQ_KR_SD10G_10: chip_port = 54; break;
    case MESA_IRQ_KR_SD10G_11: chip_port = 55; break;
    case MESA_IRQ_KR_SD10G_12: chip_port = 56; break;
    case MESA_IRQ_KR_SD10G_13: chip_port = 57; break;
    case MESA_IRQ_KR_SD10G_14: chip_port = 58; break;
    case MESA_IRQ_KR_SD10G_15: chip_port = 59; break;
    case MESA_IRQ_KR_SD10G_16: chip_port = 60; break;
    case MESA_IRQ_KR_SD10G_17: chip_port = 61; break;
    case MESA_IRQ_KR_SD10G_18: chip_port = 62; break;
    case MESA_IRQ_KR_SD10G_19: chip_port = 63; break;
    default:                   rc = MESA_RC_ERROR;
    }

    for (mesa_port_no_t p = 0; p < board->port_cnt; p++) {
        if (board->port[p].map.map.chip_port == chip_port) {
            *port_no = p;
            return MESA_RC_OK;
        }
    }

    return rc;
}

/* ---------------------------   Exposed API  ------------------------------- */

static uint32_t fa_capability(meba_inst_t inst, int cap)
{
    meba_board_state_t *board = INST2BOARD(inst);
    T_N(inst, "Called - %d", cap);
    switch (cap) {
    case MEBA_CAP_POE:                  return board->type == BOARD_TYPE_SPARX5_PCB135; // Only PCB135
    case MEBA_CAP_1588_CLK_ADJ_DAC:     return 0;
    case MEBA_CAP_1588_REF_CLK_SEL:     return 0;
    case MEBA_CAP_TEMP_SENSORS:         return 1;
    case MEBA_CAP_BOARD_PORT_COUNT:
    case MEBA_CAP_BOARD_PORT_MAP_COUNT: return board->port_cnt;
    case MEBA_CAP_LED_MODES:            return 0;
    case MEBA_CAP_DYING_GASP:           return 0;
    case MEBA_CAP_FAN_SUPPORT:          return board->type != BOARD_TYPE_SPARX5_EMULATION;
    case MEBA_CAP_LED_DIM_SUPPORT:
        return (board->type == BOARD_TYPE_SPARX5_PCB135) && (!board->gpy241_present);
    case MEBA_CAP_BOARD_HAS_PCB107_CPLD:  return 0;
    case MEBA_CAP_PCB107_CPLD_CS_VIA_MUX: return 0;
    case MEBA_CAP_BOARD_HAS_PCB135_CPLD:
        return (board->type == BOARD_TYPE_SPARX5_PCB135) && (!board->gpy241_present);
    case MEBA_CAP_SYNCE_PTP_CLOCK_OUTPUT:     return -1;
    case MEBA_CAP_SYNCE_HO_POST_FILTERING_BW: return 0;
    case MEBA_CAP_SYNCE_CLOCK_DPLL:           return -1;
    case MEBA_CAP_SYNCE_CLOCK_OUTPUT_CNT:     return 0;
    case MEBA_CAP_SYNCE_CLOCK_EEC_OPTION_CNT: return 0;
    case MEBA_CAP_ONE_PPS_INT_ID:             return fa_one_pps_int_id(board);
    case MEBA_CAP_SYNCE_DPLL_MODE_SINGLE:     return 0;
    case MEBA_CAP_SYNCE_DPLL_MODE_DUAL:
        if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB135 ||
            board->type == BOARD_TYPE_SPARX5_PCB8415) {
            meba_synce_clock_hw_id_t dpll_type;

            if ((meba_synce_spi_if_get_dpll_type(inst, &dpll_type) == MESA_RC_OK) &&
                (dpll_type == MEBA_SYNCE_CLOCK_HW_ZL_30772)) {
                return 1;
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    case MEBA_CAP_SYNCE_STATION_CLOCK_MUX_SET: return false;
    case MEBA_CAP_POE_BT:                      return board->type == BOARD_TYPE_SPARX5_PCB135; // Only PCB135
    case MEBA_CAP_CPU_PORTS_COUNT:             return board->ls1046 ? 1 : 0;
    case MEBA_CAP_RECOMMENDED_MTU_SIZE:        return 0;
    case MEBA_CAP_TS_PTP_RS422:                return MESA_CAP(MESA_CAP_TS_PTP_RS422);
    default:                                   T_E(inst, "Unknown capability %d", cap); MEBA_ASSERT(0);
    }
    return 0;
}

static mesa_rc fa_port_entry_get(meba_inst_t inst, mesa_port_no_t port_no, meba_port_entry_t *entry)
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

static mesa_rc fa_sensor_get(meba_inst_t inst, meba_sensor_t type, int six, int *value)
{
    mesa_rc rc = MESA_RC_ERROR;
    int16_t temp = 0;

    T_N(inst, "Called %d:%d", type, six);
    if (type == MEBA_SENSOR_BOARD_TEMP) {
        rc = mesa_temp_sensor_get(NULL, &temp);
        // EMC1182 needs more debug
        /* rc = inst->iface.i2c_read(0, 0x4C, 0, data, 10); */
        /* printf("data: %d, %d, %d \n",data[0],data[1],data[2]); */
    } else if (type == MEBA_SENSOR_PORT_TEMP) {
        rc = meba_phy_chip_temp_get(inst, six, &temp);
        if (rc != MESA_RC_OK) {
            rc = mesa_temp_sensor_get(NULL, &temp);
        }
    }

    if (rc == MESA_RC_OK) {
        T_N(inst, "Temp %d:%d = %d", type, six, temp);
        *value = temp;
    } else {
        T_N(inst, "Temp %d:%d = [not read:%d]", type, six, rc);
    }
    return rc;
}

/* EDSX SFP cages reached via the Malibu-10 PHY's I2C master have no external
 * I2C mux on the path — pass 0 for the mux-select argument. */
#define PHY_I2C_NO_MUX 0

static mesa_rc fa_sfp_i2c_xfer(meba_inst_t    inst,
                               mesa_port_no_t port_no,
                               mesa_bool_t    write,
                               uint8_t        i2c_addr,
                               uint8_t        addr,
                               uint8_t       *data,
                               uint8_t        cnt,
                               mesa_bool_t    word_access)
{
    mesa_rc                rc = MESA_RC_ERROR;
    meba_board_state_t    *board = INST2BOARD(inst);
    uint32_t               board_port = PORT_2_BOARD_PORT(board, port_no);
    const plugin_module_t *pm = board->port[port_no].plugin_module;

    T_N(inst, "Called");

    if (write) { // cnt ignored
        if (pm) {
            rc = mepa_i2c_write(board->phy_devices[port_no], PHY_I2C_NO_MUX, addr, i2c_addr,
                                word_access, cnt, data);
        } else {
            uint8_t i2c_data[3];
            i2c_data[0] = addr;
            memcpy(&i2c_data[1], data, 2);
            rc = inst->iface.i2c_write(board_port, i2c_addr, i2c_data, 3);
        }

    } else {
        if (pm) {
            rc = mepa_i2c_read(board->phy_devices[port_no], PHY_I2C_NO_MUX, addr, i2c_addr,
                               word_access, cnt, data);
        } else {
            rc = inst->iface.i2c_read(board_port, i2c_addr, addr, data, cnt);
        }
    }

    T_D(inst, "i2c %s port %d - address 0x%02x:0x%02x, %d bytes return %d",
        write ? "write" : "read", board_port, i2c_addr, addr, cnt, rc);
    return rc;
}

static mesa_rc fa_sfp_insertion_status_get(meba_inst_t inst, mesa_port_list_t *present)
{
    mesa_rc                rc = MESA_RC_OK;
    meba_board_state_t    *board = INST2BOARD(inst);
    mesa_sgpio_port_data_t data[MESA_SGPIO_PORTS];

    T_N(inst, "Called");
    mesa_port_list_clear(present);

    if ((rc = mesa_sgpio_read(NULL, 0, 2, data)) == MESA_RC_OK) {
        mesa_port_no_t port_no;
        /* The 'Module Detect' is inverted i.e. '0' means detected */
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if (is_sfp_port(board->port[port_no].map.cap)) {
                const plugin_module_t *pm = board->port[port_no].plugin_module;
                mesa_bool_t            detect = false;
                if (pm) {
                    // SFP status of plugin module cages is not on the SGPIO
                    meba_sfp_status_t status = {};
                    if (pm->sfp_status_read &&
                        pm->sfp_status_read(inst, port_no, &status) == MESA_RC_OK) {
                        detect = status.present;
                    }
                } else {
                    detect = get_sfp_status(inst, port_no, data, SFP_DETECT);
                }
                mesa_port_list_set(present, port_no, detect);
                T_N(inst, "port:%d, status:%d", port_no, detect);
            }
        }
    }
    return rc;
}

static mesa_rc fa_sfp_status_get(meba_inst_t        inst,
                                 mesa_port_no_t     port_no,
                                 meba_sfp_status_t *status)
{
    mesa_rc                rc = MESA_RC_OK;
    meba_board_state_t    *board = INST2BOARD(inst);
    const plugin_module_t *pm = board->port[port_no].plugin_module;

    if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB135 ||
        board->type == BOARD_TYPE_SPARX5_PCB8415) {
        if (port_no < board->port_cnt) {
            status->present = false;
            status->los = false;
            status->tx_fault = false;
            if (is_sfp_port(board->port[port_no].map.cap)) {
                if (pm) {
                    if (pm->sfp_status_read) {
                        rc = pm->sfp_status_read(inst, port_no, status);
                    }
                } else {
                    mesa_sgpio_port_data_t data[MESA_SGPIO_PORTS];
                    rc = mesa_sgpio_read(NULL, 0, 2, data); // SGPIO group 2
                    if (rc == MESA_RC_OK) {
                        status->present = get_sfp_status(inst, port_no, data, SFP_DETECT);
                        status->tx_fault = get_sfp_status(inst, port_no, data, SFP_FAULT);
                        status->los = get_sfp_status(inst, port_no, data, SFP_LOS);
                    }
                }
            }
            T_N(inst, "port(%d): rc %d, present:%d los:%d tx_fault:%d", port_no, rc,
                status->present, status->los, status->tx_fault);
        }
    }
    return rc;
}

#define DEVICE_ID_REG_GLB_MMD 0x1E
#define DEVICE_ID_REG_ADDR    0x0

static mesa_rc fa_spi_read_write(meba_inst_t     inst,
                                 mesa_port_no_t  port_no,
                                 mepa_bool_t     read,
                                 uint8_t         dev,
                                 uint16_t        reg_num,
                                 uint32_t *const data)
{
    uint32_t addr = 0, dummy_addr = 0, ch_no = 0;
    uint32_t slot1_start = 0;
    uint32_t slot1_end = 3;
    uint32_t slot2_start = 4;
    uint32_t slot2_end = 7;

    /* SFP Slots Port Numbers when EDSX Port Count is 9 */
    if ((port_no >= slot1_start && port_no <= slot1_end)) {
        ch_no = (slot1_end - port_no);
        if (read) {
            addr = ch_no << 21 | dev << 16 | reg_num;
            dummy_addr = ch_no << 21 | DEVICE_ID_REG_GLB_MMD << 16 | DEVICE_ID_REG_ADDR;
            inst->iface.spi_read(port_no, 0, 1, addr, data);
            inst->iface.spi_read(port_no, 0, 1, dummy_addr, data);
        } else if (data != NULL) {
            addr = 1 << 23 | ch_no << 21 | dev << 16 | reg_num;
            inst->iface.spi_write(port_no, 0, 1, addr, data);
        }
    }
    if ((port_no >= slot2_start && port_no <= slot2_end)) {
        ch_no = (slot2_end - port_no);
        if (read) {
            addr = ch_no << 21 | dev << 16 | reg_num;
            dummy_addr = ch_no << 21 | DEVICE_ID_REG_GLB_MMD << 16 | DEVICE_ID_REG_ADDR;
            inst->iface.spi_read(port_no, 0, 2, addr, data);
            inst->iface.spi_read(port_no, 0, 2, dummy_addr, data);
        } else {
            addr = 1 << 23 | ch_no << 21 | dev << 16 | reg_num;
            inst->iface.spi_write(port_no, 0, 2, addr, data);
        }
    }
    return MESA_RC_OK;
}

static mesa_rc fa_phy_spi_read(meba_inst_t     inst,
                               mesa_port_no_t  port_no,
                               uint8_t         dev,
                               uint16_t        reg_num,
                               uint32_t *const data)
{

    return fa_spi_read_write(inst, port_no, 1, dev, reg_num, data);
}

static mesa_rc fa_phy_spi_write(meba_inst_t     inst,
                                mesa_port_no_t  port_no,
                                uint8_t         dev,
                                uint16_t        reg_num,
                                uint32_t *const data)
{
    return fa_spi_read_write(inst, port_no, 0, dev, reg_num, data);
}

// Applies only to SFPs where TxDisable is enabled/disabled
static mesa_rc fa_port_admin_state_set(meba_inst_t                    inst,
                                       mesa_port_no_t                 port_no,
                                       const meba_port_admin_state_t *state)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);

    if (board->port[port_no].map.map.miim_controller == MESA_MIIM_CONTROLLER_NONE) {
        mesa_sgpio_conf_t conf;
        mesa_sgpio_mode_t sgpio_mode = (state->enable ? MESA_SGPIO_MODE_ON : MESA_SGPIO_MODE_OFF);
        uint32_t          sgpio_port = PORT_2_SGPIO_PORT(board, port_no);

        if (sgpio_port >= MESA_SGPIO_PORTS) {
            T_E(inst, "Invalid port %d, sgpio_port %d", port_no, sgpio_port);
            return MESA_RC_ERROR;
        }
        if ((rc = mesa_sgpio_conf_get(NULL, 0, 2, &conf)) == MESA_RC_OK) {
            // SW_WA_PCB134
            // Due to a hardware bug in PCB134, all SGPIOs in group 2
            // are shifted to the left by 1 bit, so p31b0 is p31b1,
            // p31b1 is p31b2 and p31b2 is p32b0.
            // Since there is no p32, we are enabling one more port
            // in the SGPIO port map, thus shifting all SGPIOs by 3 bits
            // to the right and p32b0 is now accessible at p31b0.
            if (board->type == BOARD_TYPE_SPARX5_PCB134 ||
                board->type == BOARD_TYPE_SPARX5_PCB8415) {
                conf.port_conf[sgpio_port - 1].mode[1] =
                    sgpio_mode; // TxDisable maps to bit 0, SGPIO group 2
            } else {
                conf.port_conf[sgpio_port].mode[0] =
                    sgpio_mode; // TxDisable maps to bit 0, SGPIO group 2
            }
            rc = mesa_sgpio_conf_set(NULL, 0, 2, &conf);
        }
    }

    return rc;
}

static mesa_rc fa_status_led_set(meba_inst_t inst, meba_led_type_t type, meba_led_color_t color)
{
    mesa_rc rc = MESA_RC_ERROR;
    if (type == MEBA_LED_TYPE_FRONT && color < MEBA_LED_COLOR_COUNT) {
        T_D(inst, "LED:%d, color=%d", type, color);
        switch (color) {
        case MEBA_LED_COLOR_OFF:
            (void)mesa_gpio_write(NULL, 0, STATUSLED_R_GPIO, false);
            rc = mesa_gpio_write(NULL, 0, STATUSLED_G_GPIO, false);
            break;
        case MEBA_LED_COLOR_GREEN:
            (void)mesa_gpio_write(NULL, 0, STATUSLED_R_GPIO, false);
            rc = mesa_gpio_write(NULL, 0, STATUSLED_G_GPIO, true);
            break;
        case MEBA_LED_COLOR_RED:
            (void)mesa_gpio_write(NULL, 0, STATUSLED_R_GPIO, true);
            rc = mesa_gpio_write(NULL, 0, STATUSLED_G_GPIO, false);
            break;
        case MEBA_LED_COLOR_YELLOW:
            (void)mesa_gpio_write(NULL, 0, STATUSLED_R_GPIO, true);
            rc = mesa_gpio_write(NULL, 0, STATUSLED_G_GPIO, true);
            break;
        default: rc = MESA_RC_ERROR;
        }
    }
    return rc;
}

static void fa_aqr_led_update(meba_inst_t               inst,
                              mesa_port_no_t            port_no,
                              const mesa_port_status_t *status)
{
#define AQR_LED_OFF             0x0000
#define AQR_LED_5G_LINK_ON      0x8000
#define AQR_LED_2G5_LINK_ON     0x4000
#define AQR_LED_ON              0x0100
#define AQR_LED_10G_LINK_ON     0x0080
#define AQR_LED_1G_LINK_ON      0x0040
#define AQR_LED_100M_LINK_ON    0x0020
#define AQR_LED_CONNECTING      0x0010
#define AQR_LED_RX_ACT          0x0008
#define AQR_LED_TX_ACT          0x0004
#define AQR_LED_ACT_STRETCH_100 0x0003
#define AQR_LED_ACT_STRETCH_60  0x0002
#define AQR_LED_ACT_STRETCH_28  0x0001
#define AQR_LED_ACT_STRETCH_0   AQR_LED_OFF

    meba_board_state_t *board = INST2BOARD(inst);
    meba_port_entry_t  *entry = &board->port[port_no].map;
    uint16_t led0_value = AQR_LED_OFF, led1_value = AQR_LED_OFF, led2_value = AQR_LED_OFF;

    if (entry->map.chip_port >= 56 && entry->map.chip_port < 60) {
        if (status->link) {
            /* LED0/LED2: Right
               LED1: Left

               If LED1 is HIGH, then left LED will lit GREEN.
               If LED0 is LOW & LED2 is HIGH, then right LED will lit GREEN.
               If LED0 is HIGH & LED2 is LOW, then right LED will lit YELLOW.

               L_LED   R_RED(Active)
               100M   GREEN   OFF
               1G     OFF     GREEN
               2.5G   GREEN   GREEN
               5G     OFF     YELLOW
               10G    GREEN   YELLOW
            */

            switch (status->speed) {
            case MESA_SPEED_100M:
                led0_value = AQR_LED_OFF;
                led1_value = AQR_LED_ON | AQR_LED_RX_ACT | AQR_LED_TX_ACT | AQR_LED_ACT_STRETCH_60;
                led2_value = AQR_LED_OFF;
                break;
            case MESA_SPEED_1G:
            case MESA_SPEED_2500M:
            case MESA_SPEED_5G:
            case MESA_SPEED_10G:
                led0_value = AQR_LED_ON | AQR_LED_RX_ACT | AQR_LED_TX_ACT | AQR_LED_ACT_STRETCH_60;
                led1_value = AQR_LED_OFF;
                led2_value = AQR_LED_OFF;
                break;
            default:
                led0_value = AQR_LED_OFF;
                led1_value = AQR_LED_OFF;
                led2_value = AQR_LED_OFF;
                break;
            }
        }
        mesa_mmd_write(NULL, 0, entry->map.miim_controller, entry->map.miim_addr, 0x1e, 0xc430,
                       led0_value);
        mesa_mmd_write(NULL, 0, entry->map.miim_controller, entry->map.miim_addr, 0x1e, 0xc431,
                       led1_value);
        mesa_mmd_write(NULL, 0, entry->map.miim_controller, entry->map.miim_addr, 0x1e, 0xc432,
                       led2_value);
    }
}

static mesa_rc fa_port_led_update(meba_inst_t                    inst,
                                  mesa_port_no_t                 port_no,
                                  const mesa_port_status_t      *status,
                                  const mesa_port_counters_t    *counters,
                                  const meba_port_admin_state_t *state)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);
    uint32_t            sgpio_group = 0;
    uint32_t            sgpio_port = PORT_2_SGPIO_PORT(board, port_no);
    uint32_t            board_port = PORT_2_BOARD_PORT(board, port_no);
    uint32_t            led_tower = 0;
    mesa_sgpio_conf_t   conf;
    mesa_sgpio_mode_t   mode_green = MESA_SGPIO_MODE_OFF, mode_yellow = MESA_SGPIO_MODE_OFF,
                      mode_green_tower = MESA_SGPIO_MODE_OFF;
    mesa_sgpio_mode_t mode_yellow_tower = MESA_SGPIO_MODE_OFF;

    T_N(inst, "port(%d): Link - %d", port_no, status->link);

    if (!port_activity(inst, port_no, status)) {
        return rc;
    }

    switch (board->type) {
    case BOARD_TYPE_SPARX5_PCB134:
    case BOARD_TYPE_SPARX5_PCB8415:
        if (sgpio_port >= 12 && sgpio_port <= 15) {
            sgpio_group = 0;
        } else if (sgpio_port >= 16 && sgpio_port <= 31) {
            sgpio_group = 1;
        } else {
            // NPI LED is controlled through the PHY
            return MESA_RC_OK;
        }
        break;
    case BOARD_TYPE_SPARX5_PCB135:
        if (!board->gpy241_present && (board_port >= 48) && (board_port <= 51)) {
            // 4x10G Cu ports
            // If AQR then update AQR LED
            (void)fa_aqr_led_update(inst, port_no, status);
            return MESA_RC_OK;
        } else if (board->gpy241_present && (board_port >= 48) && (board_port <= 51)) {
            // gpy241 LEDs controlled from gpy241 phy:
            // Left Green     : 10m/100M speed
            // Right Orange   : 2G5 speed
            // Right Green    : 1G speed
            return MESA_RC_OK;
        }
        if (sgpio_port >= 28 && sgpio_port <= 31) {
            // Only LED update for the 4x25G ports
            sgpio_group = 1;
            mode_green = MESA_SGPIO_MODE_ON;  // Turn off default
            mode_yellow = MESA_SGPIO_MODE_ON; // Turn off default
            led_tower = sgpio_port - 4;       // The Front end LED tower is offset by 4
        } else {
            // PHY LEDs are controlled through the PHYs
            return MESA_RC_OK;
        }
        break;
    default: return MESA_RC_NOT_IMPLEMENTED;
    }

    /* If link then auto update LED */
    if (status->link && state->enable) {
        if (status->speed >= MESA_SPEED_1G) {
            mode_yellow = MESA_SGPIO_MODE_OFF;
            mode_green = MESA_SGPIO_MODE_0_ACTIVITY_INV;
            mode_green_tower = MESA_SGPIO_MODE_ON; // Auto update does not apply to tower
        } else {
            mode_green = MESA_SGPIO_MODE_OFF;
            mode_yellow = MESA_SGPIO_MODE_0_ACTIVITY_INV;
        }
        mode_yellow_tower = mode_yellow;
    }
    if ((rc = mesa_sgpio_conf_get(NULL, 0, sgpio_group, &conf)) == MESA_RC_OK) {
        conf.port_conf[sgpio_port].mode[LED_GREEN] = mode_green;
        conf.port_conf[sgpio_port].mode[LED_YELLOW] = mode_yellow;
        if (led_tower > 0) {
            // Copy the port LED to front end LED tower
            conf.port_conf[led_tower].mode[LED_GREEN] = mode_green_tower;
            conf.port_conf[led_tower].mode[LED_YELLOW] = mode_yellow_tower;
        }
        rc = mesa_sgpio_conf_set(NULL, 0, sgpio_group, &conf);
    }

    return rc;
}

static mesa_rc fa_led_intensity_set(meba_inst_t inst, vtss_phy_led_intensity intensity)
{
    mesa_rc             rc = MESA_RC_NOT_IMPLEMENTED;
    meba_board_state_t *board = INST2BOARD(inst);

    if (fa_capability(inst, MEBA_CAP_LED_DIM_SUPPORT)) {
        for (uint32_t port_no = 0; port_no < board->port_cnt; port_no++) {
            if (board->port[port_no].map.mac_if == MESA_PORT_INTERFACE_QSGMII) {
                rc = vtss_phy_led_intensity_set(PHY_INST, port_no, intensity);
            }
        }
    }
    return rc;
}

static mesa_rc fa_fan_param_get(meba_inst_t inst, meba_fan_param_t *param)
{
    T_N(inst, "Called");
    param->start_time = 5;
    param->start_level = 60;
    param->min_pwm = 30;
    return MESA_RC_OK;
}

static mesa_rc fa_fan_conf_get(meba_inst_t inst, mesa_fan_conf_t *conf)
{
    T_N(inst, "Called");
    meba_board_state_t *board = INST2BOARD(inst);
    *conf = *board->fan_spec;
    return MESA_RC_OK;
}

static mesa_rc fa_ptp_rs422_conf_get(meba_inst_t inst, meba_ptp_rs422_conf_t *conf)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);
    T_N(inst, "Called");
    if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB135 ||
        board->type == BOARD_TYPE_SPARX5_PCB8415) {
        *conf = pcb134_rs422_conf;
    } else {
        *conf = other_rs422_conf;
    }
    return rc;
}

static mesa_rc fa_ptp_external_io_conf_get(meba_inst_t              inst,
                                           uint32_t                 io_pin,
                                           meba_ptp_io_cap_t *const board_assignment,
                                           meba_event_t *const      source_id)
{
    meba_board_state_t *board = INST2BOARD(inst);

    if (io_pin >= VTSS_TS_IO_ARRAY_SIZE) {
        return MESA_RC_ERROR;
    }
    *board_assignment = fa_pin_conf_get(board)[io_pin];
    *source_id = init_int_source_id[io_pin];
    return MESA_RC_OK;
}

// The Serdes Tx equalizer settings depends on the board layout and can vary
// from port to port. The API calls this function after applying general Serdes
// settings and updates the Tx equalizer.
static mesa_rc fa_serdes_tap_get(meba_inst_t                 inst,
                                 mesa_port_no_t              port_no,
                                 mesa_port_speed_t           speed,
                                 mesa_port_serdes_tap_enum_t tap,
                                 uint32_t *const             ret_val)
{
    meba_board_state_t *board = INST2BOARD(inst);
    uint32_t            chip_port = board->port[port_no].map.map.chip_port;
    mesa_rc             rc = MESA_RC_NOT_IMPLEMENTED;

    if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB8415) {
        if (speed == MESA_SPEED_10G && tap == MESA_SERDES_POST_CURSOR) {
            if ((chip_port >= 12) && (chip_port <= 15)) {
                *ret_val = 0x14; // 10G Serdes, chip ports 12-15.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 49) && (chip_port <= 51)) {
                *ret_val = 0xD; // 10G Serdes, chip ports 49-51.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 52) && (chip_port <= 55)) {
                *ret_val = 0xA; // 10G Serdes, chip ports 52-55.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 56) && (chip_port <= 63)) {
                *ret_val = 0x66; // 25G Serdes, chip ports 56-63.
                rc = MESA_RC_OK;
            }
        } else if (speed == MESA_SPEED_5G && tap == MESA_SERDES_POST_CURSOR) {
            if ((chip_port >= 12) && (chip_port <= 15)) {
                *ret_val = 0x14; // 10G Serdes, chip ports 12-15.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 49) && (chip_port <= 51)) {
                *ret_val = 0xD; // 10G Serdes, chip ports 49-51.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 52) && (chip_port <= 55)) {
                *ret_val = 0xA; // 10G Serdes, chip ports 52-55.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 56) && (chip_port <= 63)) {
                *ret_val = 0x6; // 25G Serdes, chip ports 56-63.
                rc = MESA_RC_OK;
            }
        } else if (speed == MESA_SPEED_2500M && tap == MESA_SERDES_POST_CURSOR) {
            if ((chip_port >= 12) && (chip_port <= 15)) {
                *ret_val = 0x8; // 10G Serdes, chip ports 12-15.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 49) && (chip_port <= 55)) {
                *ret_val = 0x4; // 10G Serdes, chip ports 49-55.
                rc = MESA_RC_OK;
            } else if ((chip_port >= 56) && (chip_port <= 63)) {
                *ret_val = 0; // 25G Serdes, chip ports 56-63.
                rc = MESA_RC_OK;
            }
        }
    } else if (board->type == BOARD_TYPE_SPARX5_PCB135) {
        // TX EQ settings not needed
    }

    return rc;
}

static mesa_rc fa_gpio_func_info_get(meba_inst_t            inst,
                                     mesa_gpio_func_t       gpio_func,
                                     mesa_gpio_func_info_t *info)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);
    T_N(inst, "Called");
    if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB8415) {
        if (gpio_func < PCB134_GPIO_FUNC_INFO_SIZE) {
            *info = pcb134_gpio_func_info[gpio_func];
        } else {
            T_E(inst, "Invalid gpio_func %u", gpio_func);
            rc = MESA_RC_ERROR;
        }
    } else if (board->type == BOARD_TYPE_SPARX5_PCB135) {
        if (gpio_func < PCB135_GPIO_FUNC_INFO_SIZE) {
            *info = pcb135_gpio_func_info[gpio_func];
        } else {
            T_E(inst, "Invalid gpio_func %u", gpio_func);
            rc = MESA_RC_ERROR;
        }
    } else {
        memset(info, 0, sizeof(*info));
        T_E(inst, "Unknown Board Type %u", board->type);
        rc = MESA_RC_ERROR;
    }
    return rc;
}

static mesa_bool_t fa_10g_malibu_detect(const meba_inst_t inst)
{
    uint16_t            model = 0;
    meba_board_state_t *board = INST2BOARD(inst);
    if (mebaux_mmd_rd(inst, (board->type == BOARD_TYPE_SPARX5_PCB134) ? &rawio : &rawio_mdio3, 0,
                      0x4, 30, 0, &model) == MESA_RC_OK) {
        if (model == 0x8254 || model == 0x8256 || model == 0x8257 || model == 0x8258) {
            return true;
        }
    }
    return false;
}

static mesa_bool_t fa_1g_viper_detect(const meba_inst_t inst)
{
    uint32_t phy_id = 0;
    uint16_t reg2 = 0;
    uint16_t reg3 = 0;
    uint16_t model = 0;

    mebaux_miim_rd(inst, &rawio, MESA_MIIM_CONTROLLER_0, 0, 2, &reg2);
    mebaux_miim_rd(inst, &rawio, MESA_MIIM_CONTROLLER_0, 0, 3, &reg3);

    phy_id = ((uint32_t)reg2) << 16 | reg3;
    model = ((phy_id & 0xffff0) >> 4);
    if ((model == 0x707c) || (model == 0x707b) ||
        (model == 0x707d)) { // Viper driver ID, masking Rev
        return true;
    }
    return false;
}

static mesa_bool_t fa_1g_tesla_detect(const meba_inst_t inst)
{
    uint32_t phy_id = 0;
    uint16_t reg2 = 0;
    uint16_t reg3 = 0;
    uint16_t model = 0;

    mebaux_miim_rd(inst, &rawio, MESA_MIIM_CONTROLLER_0, 0, 2, &reg2);
    mebaux_miim_rd(inst, &rawio, MESA_MIIM_CONTROLLER_0, 0, 3, &reg3);

    phy_id = ((uint32_t)reg2) << 16 | reg3;
    model = ((phy_id & 0xffff0) >> 4);
    if ((model == 0x704a) || (model == 0x704d) || (model == 0x704e) ||
        (model == 0x704c)) { // Tesla driver ID, masking Rev
        return true;
    }
    return false;
}

static mesa_rc malibu_mode_conf(const meba_inst_t inst)
{
    T_D(inst, "MALIBU CONFIGURING\n");
    mesa_rc             rc = MESA_RC_OK;
    int                 port_start, port_end;
    meba_board_state_t *board = INST2BOARD(inst);
    uint32_t            loop = 0;
    while (!(board->malibu_present = fa_10g_malibu_detect(inst)) && loop < 50) {
        // After power up malibu is slow to respond
        loop++;
    }
    if (!board->malibu_present) {
        return MESA_RC_OK;
    }
    port_start = (board->type == BOARD_TYPE_SPARX5_PCB134) ? 16 : 52;
    port_end = port_start + 4;
    /* Malibu phy addr 4,5,6,7 */
    int port_malibu_start = 4;
    for (mesa_port_no_t iport = port_start; iport < port_end; iport++) {
        board->port[iport].map.mac_if = MESA_PORT_INTERFACE_SFI;
        board->port[iport].map.map.miim_controller = (board->type == BOARD_TYPE_SPARX5_PCB134)
                                                         ? MESA_MIIM_CONTROLLER_0
                                                         : MESA_MIIM_CONTROLLER_3;
        board->port[iport].map.map.miim_addr = port_malibu_start++;
        board->port[iport].map.cap =
            (MEBA_PORT_CAP_VTSS_10G_PHY | MEBA_PORT_CAP_10G_FDX | MEBA_PORT_CAP_FLOW_CTRL |
             MEBA_PORT_CAP_1G_FDX | MEBA_PORT_CAP_SFP_DETECT);
    }
    return rc;
}

static mesa_rc phy_1g_mode_conf(const meba_inst_t inst)
{
    mesa_rc rc = MESA_RC_OK;
    int     port_start, port_end;

    meba_board_state_t *board = INST2BOARD(inst);
    board->viper_present = fa_1g_viper_detect(inst);
    board->tesla_present = fa_1g_tesla_detect(inst);

    if (!board->viper_present && !board->tesla_present) {
        return MESA_RC_OK;
    }

    port_start =
        (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB8415) ? 0
                                                                                              : 52;
    port_end = port_start + 4;
    /* Viper and Tesla phy addr 0,1,2,3 */
    int phy_port_start = 0;

    for (mesa_port_no_t iport = port_start; iport < port_end; iport++) {
        board->port[iport].map.mac_if = MESA_PORT_INTERFACE_QSGMII;
        board->port[iport].map.map.miim_controller = MESA_MIIM_CONTROLLER_0;
        board->port[iport].map.map.miim_addr = phy_port_start++;
        board->port[iport].map.cap =
            (MEBA_PORT_CAP_1G_PHY | MEBA_PORT_CAP_1G_FDX | MEBA_PORT_CAP_FLOW_CTRL |
             MEBA_PORT_CAP_SFP_DETECT | MEBA_PORT_CAP_SFP_1G | MEBA_PORT_CAP_DUAL_FIBER_1000X |
             MEBA_PORT_CAP_10M_HDX | MEBA_PORT_CAP_10M_FDX | MEBA_PORT_CAP_100M_HDX |
             MEBA_PORT_CAP_100M_FDX);
    }
    return rc;
}

/* Chip port for malibu is same in pcb 134 and pcb 135 */
#define MALIBU_PORT_START 60
#define MALIBU_PORT_END   63
static mesa_rc malibu_gpio_conf(const meba_inst_t inst)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;
    if (board->malibu_present == false)
        return MESA_RC_OK; // Return all well if no Malibu
    for (port_no = 0; port_no < board->port_cnt; port_no++) {
        uint32_t chip_port = board->port[port_no].map.map.chip_port;
        if (chip_port >= MALIBU_PORT_START && chip_port <= MALIBU_PORT_END) {
            const fa_malibu_gpio_port_map_t *gmap = &malibu_gpio_map[chip_port - MALIBU_PORT_START];
            vtss_gpio_10g_gpio_mode_t        gpio_conf;
            if ((rc = vtss_phy_10g_gpio_mode_get(PHY_INST, port_no, gmap->gpio_tx_dis,
                                                 &gpio_conf)) == MESA_RC_OK) {
                gpio_conf.mode = VTSS_10G_PHY_GPIO_DRIVE_LOW;
                rc = vtss_phy_10g_gpio_mode_set(PHY_INST, port_no, gmap->gpio_tx_dis, &gpio_conf);
            }
            if (rc != MESA_RC_OK) {
                return rc;
            }
            /* configure interrupt */
            if ((rc = vtss_phy_10g_gpio_mode_get(PHY_INST, port_no, gmap->gpio_aggr_int,
                                                 &gpio_conf)) == MESA_RC_OK) {
                gpio_conf.mode = VTSS_10G_PHY_GPIO_AGG_INT_0;
                gpio_conf.c_intrpt = VTSS_10G_GPIO_INTRPT_HPMA;
                gpio_conf.aggr_intrpt = gmap->aggr_intrpt;
                rc = vtss_phy_10g_gpio_mode_set(PHY_INST, port_no, gmap->gpio_aggr_int, &gpio_conf);
            }
            if (rc != MESA_RC_OK) {
                return rc;
            }
            /* Configure I2c Slave pins clk,data(for SFP access on line)  */
            if ((rc = vtss_phy_10g_gpio_mode_get(PHY_INST, port_no, gmap->gpio_i2c_clk,
                                                 &gpio_conf)) == MESA_RC_OK) {
                gpio_conf.mode = VTSS_10G_PHY_GPIO_OUT;
                gpio_conf.p_gpio = gmap->gpio_virtual;
                gpio_conf.in_sig = VTSS_10G_GPIO_INTR_SGNL_I2C_MSTR_CLK_OUT;
                rc = vtss_phy_10g_gpio_mode_set(PHY_INST, port_no, gmap->gpio_i2c_clk, &gpio_conf);
            }
            if (rc != MESA_RC_OK) {
                return rc;
            }
            if ((rc = vtss_phy_10g_gpio_mode_get(PHY_INST, port_no, gmap->gpio_sfp_mod_det,
                                                 &gpio_conf)) == MESA_RC_OK) {
                gpio_conf.mode = VTSS_10G_PHY_GPIO_IN;
                gpio_conf.input = VTSS_10G_GPIO_INPUT_SFP_MOD_DET;
                gpio_conf.p_gpio_intrpt = 1;
                rc = vtss_phy_10g_gpio_mode_set(PHY_INST, port_no, gmap->gpio_sfp_mod_det,
                                                &gpio_conf);
            }
            if (rc != MESA_RC_OK) {
                return rc;
            }
        }
    }
    return rc;
}

/* reseting the malibu */
static void malibu_init(meba_inst_t inst)
{
    int                 port_start, port_end;
    meba_board_state_t *board = INST2BOARD(inst);
    port_start = (board->type == BOARD_TYPE_SPARX5_PCB134) ? 16 : 52;
    port_end = port_start + 4;
    vtss_phy_10g_mode_t oper_mode = {};
    oper_mode.oper_mode = VTSS_PHY_LAN_MODE;
    oper_mode.xfi_pol_invert = 1;
    oper_mode.polarity.host_rx = false;
    oper_mode.polarity.line_rx = false;
    oper_mode.polarity.host_tx = false;
    oper_mode.polarity.line_tx = false;
    oper_mode.is_host_wan = false;
    oper_mode.lref_for_host = false;
    oper_mode.h_clk_src.is_high_amp = true;
    oper_mode.l_clk_src.is_high_amp = true;
    oper_mode.h_media = VTSS_MEDIA_TYPE_DAC;
    oper_mode.l_media = VTSS_MEDIA_TYPE_DAC;
    oper_mode.serdes_conf.l_offset_guard = true;
    oper_mode.serdes_conf.h_offset_guard = true;
    port_start = (board->type == BOARD_TYPE_SPARX5_PCB134) ? 16 : 52;
    /* Malibu is connected with fireant via mdio3 in pcb 135 and mdio0 in pcb 134
     * and the malibu phy addresses are 4,5,6,7
     * Port mappings are given below
     * pcp 134
     * 16,17,18,19  mapped to malibu host side
     * pcb 135
     * 52,53,54,55 mapped to malibu host side */
    for (mesa_port_no_t iport = port_start; iport < port_end; iport++) {
        if ((board->type == BOARD_TYPE_SPARX5_PCB134 && (iport == 18 || iport == 19)) ||
            (board->type == BOARD_TYPE_SPARX5_PCB135 && (iport == 54 || iport == 55))) {
            oper_mode.polarity.line_tx = true;
        }
        if (vtss_phy_10g_mode_set(PHY_INST, iport, &oper_mode) != MESA_RC_OK) {
            T_E(inst, "vtss_phy_10g_mode_set failed, port_no %u", iport);
        }
        meba_phy_reset(inst, iport, NULL);
    }
}

/* Resetting the lan malibu */
static void lan80xx_phy_conf(meba_inst_t inst, mepa_port_no_t port_no, mesa_port_speed_t speed)
{
    mepa_rc                      rc = MEPA_RC_ERROR;
    const edsx_phy_config_map_t *map = &lan80xx_phy_map[port_no % 4];
    mepa_conf_t                  conf = {0};
    mepa_gpio_conf_t             gpio_conf = {0};
    conf.fdx = 1;

    /* Polarity configurations in M25G EVB */
    conf.conf_25g.polarity.line_tx = 0;
    conf.conf_25g.polarity.line_rx = 0;
    conf.conf_25g.polarity.host_tx = 0;
    conf.conf_25g.polarity.host_rx = 0;

    /* Speed Config based on SKU */
    switch (speed) {
    case MESA_SPEED_25G:
        conf.speed = MESA_SPEED_25G;
        conf.conf_25g.host_media = MEPA_MEDIA_TYPE_SFP28_25G_DAC1M;
        conf.conf_25g.line_media = MEPA_MEDIA_TYPE_SFP28_25G_SR;
        break;
    case MESA_SPEED_10G:
        conf.speed = MESA_SPEED_10G;
        conf.conf_25g.host_media = MEPA_MEDIA_TYPE_DAC;
        conf.conf_25g.line_media = MEPA_MEDIA_TYPE_SR;
        break;
    default: conf.speed = MESA_SPEED_UNDEFINED; break;
    }
    conf.conf_25g.channel_id = map->channel_id;
    if ((rc = mepa_conf_set(inst->phy_devices[port_no], &conf)) != MESA_RC_OK) {
        return;
    }
    /* GPIO Pins are Configured to Alternate Mode to perform SFP I2C Read */
    gpio_conf.pp_enable = 0;
    gpio_conf.gpio_no = map->gpio_i2c_clk;
    gpio_conf.mode = MEPA_GPIO_MODE_ALT;
    if ((rc = mepa_gpio_mode_set(inst->phy_devices[port_no], &gpio_conf)) != MESA_RC_OK) {
        return;
    }

    gpio_conf.gpio_no = map->gpio_i2c_data;
    gpio_conf.mode = MEPA_GPIO_MODE_ALT;
    if ((rc = mepa_gpio_mode_set(inst->phy_devices[port_no], &gpio_conf)) != MESA_RC_OK) {
        return;
    }

    /* The aggregate interrupts INTR_A (GPIO 34) and INTR_B (GPIO 35) are chip
     * level, so configure them once per chip. They are active high, but drive the
     * SFP_IRQ line (GPIO 7), which is an active low wired-OR, so they must be
     * inverted and open drain. Selecting the alternate function also disables the
     * chip level interrupt sources (e.g. the MCU mailbox). */
    if (map->channel_id == MEPA_CHANNELID_0) {
        gpio_conf.pp_enable = 0;
        gpio_conf.alt_inv = 1;
        gpio_conf.mode = MEPA_GPIO_MODE_ALT;
        for (gpio_conf.gpio_no = 34; gpio_conf.gpio_no <= 35; gpio_conf.gpio_no++) {
            if ((rc = mepa_gpio_mode_set(inst->phy_devices[port_no], &gpio_conf)) != MESA_RC_OK) {
                T_E(inst, "port %u: Failed to configure GPIO %u as interrupt output", port_no,
                    gpio_conf.gpio_no);
                return;
            }
        }
    }
    return;
}

/* Reseting the vtss malibu */
static void m10g_mode_conf(meba_inst_t meba_inst, mepa_port_no_t iport, mepa_port_no_t slot_port)
{

    mesa_rc                      rc = MESA_RC_OK;
    vtss_gpio_10g_gpio_mode_t    gpio_conf;
    const edsx_phy_config_map_t *gmap =
        &vsc825x_gpio_map[iport - slot_port]; /*have to be changed to respective slot */
    mepa_conf_t conf = {0};

    if ((rc = mepa_conf_get(meba_inst->phy_devices[iport], &conf)) != MESA_RC_OK) {
        return;
    }
    conf.speed = MESA_SPEED_10G;
    conf.conf_10g.oper_mode = MEPA_PHY_LAN_MODE;
    conf.conf_10g.interface_mode = MEPA_PHY_SFI_XFI;
    conf.conf_10g.channel_id = gmap->channel_id;
    conf.conf_10g.h_media = MEPA_MEDIA_TYPE_SR;
    conf.conf_10g.l_media = MEPA_MEDIA_TYPE_SR;
    conf.conf_10g.channel_high_to_low =
        true; /* Change this to "false" if Connecting the M10G PHY with increasing Channel ID */
    if (conf.conf_10g.channel_high_to_low == false) {
        conf.conf_10g.channel_id = VTSS_CHANNEL_AUTO;
    }
    conf.conf_10g.polarity.host_rx = false;
    conf.conf_10g.polarity.line_rx = false;
    conf.conf_10g.polarity.host_tx = false;
    conf.conf_10g.polarity.line_tx = false;
    conf.conf_10g.h_clk_src_is_high_amp = true;
    conf.conf_10g.l_clk_src_is_high_amp = true;
    if ((rc = mepa_conf_set(meba_inst->phy_devices[iport], &conf)) != MESA_RC_OK) {
        return;
    }
    /* Configure I2c Slave pins clk,data(for SFP access on line)  */
    if ((vtss_phy_10g_gpio_mode_get(PHY_INST, iport, gmap->gpio_i2c_clk, &gpio_conf)) ==
        MESA_RC_OK) {
        gpio_conf.mode = VTSS_10G_PHY_GPIO_OUT;
        gpio_conf.p_gpio = 2;
        gpio_conf.in_sig = VTSS_10G_GPIO_INTR_SGNL_I2C_MSTR_CLK_OUT;

        if (vtss_phy_10g_gpio_mode_set(PHY_INST, iport, gmap->gpio_i2c_clk, &gpio_conf) !=
            MESA_RC_OK) {
            return;
        }
        gpio_conf.mode = VTSS_10G_PHY_GPIO_OUT;
        gpio_conf.p_gpio = 3;
        gpio_conf.in_sig = VTSS_10G_GPIO_INTR_SGNL_I2C_MSTR_DATA_OUT;
        if (vtss_phy_10g_gpio_mode_set(PHY_INST, iport, gmap->gpio_i2c_data, &gpio_conf) !=
            MESA_RC_OK) {
            return;
        }
    }

    /* In VSC825X PHYs, by default the GPIO Pins 34, 35, 36, 37 are used for LINE side LOPC signal
     * but as per the EVB Hardware, these signals are not handled, so disable the LOPC detection from
     * GPIO PIN and invert the coresponding GPIO PIN to High state The LOPC register of each channel
     * should be configured with 0x13F, where the base address for channel 0 register is 0xf234
     */
    uint32_t lopc_reg_addr = 0xf234 + (gmap->channel_id - 1);
    uint32_t reg_mmd = 0x1e;
    vtss_phy_10g_csr_write(PHY_INST, iport, reg_mmd, lopc_reg_addr, 0x13f);
}

static mesa_bool_t fa_phy_is_vtss_malibu(mepa_phy_info_t *phy_info)
{
    if (phy_info->part_number == 0x8258) {
        return 1;
    }

    return 0;
}

static void fa_phy_reset(meba_inst_t inst)
{
    mesa_port_no_t port_no;
    mesa_port_no_t base_port_no = 0;

    for (port_no = 0; port_no < inst->phy_device_cnt; ++port_no) {
        mepa_reset_param_t phy_reset = {};
        mepa_phy_info_t    phy_info = {};
        meba_port_entry_t  entry = {};
        mepa_device_t     *phy_dev;

        fa_port_entry_get(inst, port_no, &entry);
        phy_dev = inst->phy_devices[port_no];

        if (phy_dev && inst->phy_devices[entry.phy_base_port]) {
            base_port_no = entry.phy_base_port;
        }

        /* Pre Reset Point */
        phy_reset.reset_point = MEPA_RESET_POINT_PRE;
        meba_phy_reset(inst, port_no, &phy_reset);

        meba_phy_info_get(inst, port_no, &phy_info);

        if (fa_phy_is_vtss_malibu(&phy_info)) {
            phy_reset.media_intf = MESA_PHY_MEDIA_IF_FI_10G_LAN;
        }

        /* Default Reset Point */
        phy_reset.reset_point = MEPA_RESET_POINT_DEFAULT;
        meba_phy_reset(inst, port_no, &phy_reset);

        /* Post Reset Point */
        phy_reset.reset_point = MEPA_RESET_POINT_POST;
        meba_phy_reset(inst, port_no, &phy_reset);

        if (fa_phy_is_vtss_malibu(&phy_info)) {
            m10g_mode_conf(inst, port_no, base_port_no);
            continue;
        }

        if (mepa_capability(inst->phy_devices[port_no], MEPA_CAP_SPEED_25G)) {
            lan80xx_phy_conf(inst, port_no, MESA_SPEED_25G);
        } else if (mepa_capability(inst->phy_devices[port_no], MEPA_CAP_SPEED_10G)) {
            lan80xx_phy_conf(inst, port_no, MESA_SPEED_10G);
        }
    }
}

static mesa_rc fa_reset(meba_inst_t inst, meba_reset_point_t reset)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_rc             rc = MESA_RC_OK;
    mesa_sgpio_conf_t   conf;
    mepa_reset_param_t  rst_conf = {};

    T_D(inst, "Called - %d", reset);
    switch (reset) {
    case MEBA_BOARD_INITIALIZE:
        board->func->board_init(inst);
        if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB135) {
            malibu_mode_conf(inst);
            phy_1g_mode_conf(inst);
        }
        break;
    case MEBA_PORT_RESET:
        if (((board->viper_present || board->tesla_present) ||
             board->type == BOARD_TYPE_SPARX5_PCB135) &&
            !board->gpy241_present) {
            for (uint32_t port_no = 0; port_no < board->port_cnt; port_no++) {
                if (board->port[port_no].map.map.chip_port % 4 == 0 &&
                    (board->port[port_no].map.mac_if == MESA_PORT_INTERFACE_QSGMII)) {
                    rst_conf.media_intf = MESA_PHY_MEDIA_IF_CU;
                    rst_conf.reset_point = MEPA_RESET_POINT_PRE;
                    if ((rc = meba_phy_reset(inst, port_no, &rst_conf)) != MESA_RC_OK) {
                        T_E(inst, "Could not pre reset phy %d", port_no);
                    }
                }
            }
        }
        if (board->malibu_present) {
            /* Initlize the 10G Malibu Phy */
            malibu_init(inst);
        }

        if (board->type == BOARD_TYPE_SPARX5_PCB8415) {
            fa_phy_reset(inst);
        }
        break;
    case MEBA_PORT_RESET_POST:
        if (board->type == BOARD_TYPE_SPARX5_PCB135 && !board->gpy241_present) {
            // Release COMA mode (activate Elise phys)
            for (uint32_t port_no = 0; port_no < board->port_cnt; port_no++) {
                if ((board->port[port_no].map.map.chip_port % 4 == 0) &&
                    (board->port[port_no].map.mac_if == MESA_PORT_INTERFACE_QSGMII)) {
                    rst_conf.media_intf = MESA_PHY_MEDIA_IF_CU;
                    rst_conf.reset_point = MEPA_RESET_POINT_POST;
                    if ((rc = meba_phy_reset(inst, port_no, &rst_conf)) != MESA_RC_OK) {
                        T_E(inst, "Could not post reset phy %d", port_no);
                    }
                    break;
                }
            }

            // PCB135 does not use reversed MDI pair for AQR as the driver
            // defaults to.
            for (uint32_t port_no = 0; port_no < board->port_cnt; port_no++) {
                if (board->port[port_no].map.map.chip_port >= 56 &&
                    board->port[port_no].map.map.chip_port < 60) {
                    mesa_mmd_write(NULL, 0, board->port[port_no].map.map.miim_controller,
                                   board->port[port_no].map.map.miim_addr, 0x1, 0xe400, 6);
                }
            }
        } else if (board->gpy241_present) {
            mepa_conf_t      phy_conf;
            mesa_port_conf_t pconf;

            // Release COMA mode (activate Indy phys)
            mesa_gpio_direction_set(NULL, 0, INDY_COMA_GPIO, true);
            mesa_gpio_write(NULL, 0, INDY_COMA_GPIO, false);

            /* The switch SerDes must be power-up when the phy trace length is applied
             * In QXGMII the 4 channels share one SerDes lane (chip-side) and
             * one XPCS in the GPY245 (PHY-side), i.e. enough with one channel settings (p % 4). */
            for (mesa_port_no_t p = 0; p < board->port_cnt; p++) {
                if (board->port[p].map.mac_if != MESA_PORT_INTERFACE_QXGMII || (p % 4) != 0) {
                    continue;
                }
                if (mesa_port_conf_get(NULL, p, &pconf) == MESA_RC_OK) {
                    pconf.power_down = 0;
                    (void)mesa_port_conf_set(NULL, p, &pconf);
                }
                if (meba_phy_conf_get(inst, p, &phy_conf) == MESA_RC_OK) {
                    phy_conf.conf_10g.h_media = MEPA_MEDIA_TYPE_DAC; // Converts to GPY SHORT trace
                    if (meba_phy_conf_set(inst, p, &phy_conf) != MESA_RC_OK) {
                        T_E(inst, "Could not set Phy trace length %d", p);
                    }
                }
            }
            break;
        }
        if (board->malibu_present) {
            /* Initlize the 10G Malibu Phy */
            malibu_gpio_conf(inst);
        }
        break;
    case MEBA_STATUS_LED_INITIALIZE:
        (void)fa_status_led_set(inst, MEBA_LED_TYPE_FRONT, MEBA_LED_COLOR_YELLOW);
        break;
    case MEBA_PORT_LED_INITIALIZE:
        if (board->type == BOARD_TYPE_SPARX5_PCB134 || board->type == BOARD_TYPE_SPARX5_PCB8415) {
            // Turn off the Port LEDs
            if (mesa_sgpio_conf_get(NULL, 0, 0, &conf) == MESA_RC_OK) {
                for (uint32_t port = 8; port < 16; port++) {
                    conf.port_conf[port].enabled = 1;
                    conf.port_conf[port].mode[0] = MESA_SGPIO_MODE_OFF;
                    conf.port_conf[port].mode[1] = MESA_SGPIO_MODE_OFF;
                }
                (void)mesa_sgpio_conf_set(NULL, 0, 0, &conf);
            }
            if (mesa_sgpio_conf_get(NULL, 0, 1, &conf) == MESA_RC_OK) {
                for (uint32_t port = 16; port < 32; port++) {
                    conf.port_conf[port].enabled = 1;
                    conf.port_conf[port].mode[0] = MESA_SGPIO_MODE_OFF;
                    conf.port_conf[port].mode[1] = MESA_SGPIO_MODE_OFF;
                }
                (void)mesa_sgpio_conf_set(NULL, 0, 1, &conf);
            }
        }

        if (board->type == BOARD_TYPE_SPARX5_PCB135 && board->gpy241_present) {
            // Indy LED setup to fix a board layout issue
            mepa_gpio_conf_t gpio_conf;
            gpio_conf.mode = MEPA_GPIO_MODE_LED_LINK1000_ACTIVITY;
            gpio_conf.led_num = MEPA_LED0;
            for (uint32_t port_no = 0; port_no < 48; port_no++) {
                gpio_conf.gpio_no = 12;
                meba_phy_gpio_mode_set(inst, port_no, &gpio_conf);
                gpio_conf.gpio_no = 14;
                meba_phy_gpio_mode_set(inst, ++port_no, &gpio_conf);
                gpio_conf.gpio_no = 18;
                meba_phy_gpio_mode_set(inst, ++port_no, &gpio_conf);
                gpio_conf.gpio_no = 20;
                meba_phy_gpio_mode_set(inst, ++port_no, &gpio_conf);
            }

            gpio_conf.mode = MEPA_GPIO_MODE_LED_LINK10_100_ACTIVITY;
            gpio_conf.led_num = MEPA_LED1;
            for (uint32_t port_no = 0; port_no < 48; port_no++) {
                gpio_conf.gpio_no = 11;
                meba_phy_gpio_mode_set(inst, port_no, &gpio_conf);
                gpio_conf.gpio_no = 13;
                meba_phy_gpio_mode_set(inst, ++port_no, &gpio_conf);
                gpio_conf.gpio_no = 17;
                meba_phy_gpio_mode_set(inst, ++port_no, &gpio_conf);
                gpio_conf.gpio_no = 19;
                meba_phy_gpio_mode_set(inst, ++port_no, &gpio_conf);
            }
        }
        break;
    case MEBA_FAN_INITIALIZE:
        rc = mesa_fan_controller_init(NULL, board->fan_spec);
        if (rc == MESA_RC_OK) {
            mesa_sgpio_conf_t conf;
            if ((rc = mesa_sgpio_conf_get(NULL, 0, 2, &conf)) == MESA_RC_OK) {
                if (board->type == BOARD_TYPE_SPARX5_PCB134 ||
                    board->type == BOARD_TYPE_SPARX5_PCB8415) {
                    conf.port_conf[0].enabled = true;
                    conf.port_conf[0].mode[1] = MESA_SGPIO_MODE_OFF; // Note - FAN1_ENA is active
                                                                     // low - See schematic.
                    conf.port_conf[0].mode[2] = MESA_SGPIO_MODE_OFF; // Note - FAN2_ENA is active
                                                                     // low - See schematic.
                } else {
                    conf.port_conf[18].enabled = true;
                    conf.port_conf[18].mode[0] = MESA_SGPIO_MODE_OFF; // Note - FAN1_ENA is active
                                                                      // low - See schematic.
                    conf.port_conf[18].mode[1] = MESA_SGPIO_MODE_OFF; // Note - FAN2_ENA is active
                                                                      // low - See schematic.
                }
                rc = mesa_sgpio_conf_set(NULL, 0, 2, &conf);
            }
        }
        mesa_fan_cool_lvl_set(NULL, 0xFF); // Set default level to maximum
        break;
    case MEBA_SENSOR_INITIALIZE:     (void)mesa_temp_sensor_init(NULL, true); break;
    case MEBA_INTERRUPT_INITIALIZE:  break;
    case MEBA_SYNCE_DPLL_INITIALIZE: break;
    case MEBA_POE_INITIALIZE:
        if (board->type == BOARD_TYPE_SPARX5_PCB135) {
            mesa_sgpio_conf_t conf;
            if ((rc = mesa_sgpio_conf_get(NULL, 0, 2, &conf)) == MESA_RC_OK) {
                conf.port_conf[16].enabled = true;
                conf.port_conf[16].mode[0] = MESA_SGPIO_MODE_ON;
                conf.port_conf[16].mode[1] = MESA_SGPIO_MODE_ON;
                rc = mesa_sgpio_conf_set(NULL, 0, 2, &conf);
            }
        }
        break;
    case MEBA_PHY_INITIALIZE:
        inst->phy_devices = (mepa_device_t **)&board->phy_devices;
        inst->phy_device_cnt = board->port_cnt;
        meba_phy_driver_init(inst);
        break;
    case MEBA_ENTRY_PHY_SET: break;
    }
    T_D(inst, "Called - %d - Done", reset);
    return rc;
}

// IRQ Support
static mesa_rc fa_event_enable(meba_inst_t inst, meba_event_t event_id, mesa_bool_t enable)
{
    mesa_rc               rc = MESA_RC_OK;
    meba_board_state_t   *board = INST2BOARD(inst);
    int                   gpio;
    mesa_port_no_t        port_no;
    mesa_ptp_event_type_t ptp_event;

    T_D(inst, "%sable event %d", enable ? "en" : "dis", event_id);

    switch (event_id) {
    case MEBA_EVENT_SYNC:
    case MEBA_EVENT_EXT_SYNC:
    case MEBA_EVENT_EXT_1_SYNC:
    case MEBA_EVENT_CLK_ADJ:
    case MEBA_EVENT_VOE:        return rc; // Dummy for now

    case MEBA_EVENT_LOS:
        // Loss Of Signal (SFP)
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if (is_sfp_port(board->port[port_no].map.cap)) {
                uint32_t sgpio_port = PORT_2_SGPIO_PORT(board, port_no);
                uint32_t hack_bit = 0;
                if (sgpio_port >= MESA_SGPIO_PORTS) {
                    continue;
                }
                T_D(inst, "%sable LOS on port %d GPIO %d", enable ? "en" : "dis", port_no,
                    sgpio_port);
                // Enable LOS events, bit 0
                // SW_WA_PCB134
                // Due to a hardware bug in PCB134, all SGPIOs in group 2
                // are shifted to the left by 1 bit, so p31b0 is p31b1,
                // p31b1 is p31b2 and p31b2 is p32b0.
                // Since there is no p32, we are enabling one more port
                // in the SGPIO port map, thus shifting all SGPIOs by 3 bits
                // to the right and p32b0 is now accessible at p31b0.
                if (board->type == BOARD_TYPE_SPARX5_PCB134 ||
                    board->type == BOARD_TYPE_SPARX5_PCB8415) {
                    sgpio_port--;
                    hack_bit = 1;
                }
                if ((rc = mesa_sgpio_event_enable(NULL, 0, 2, sgpio_port, hack_bit, enable)) !=
                    MESA_RC_OK) {
                    T_E(inst, "Could not enable event for sgpio #%d", sgpio_port);
                }
            } else if (is_phy_port(board->port[port_no].map.cap)) {
                uint32_t sgpio_port = PORT_2_SGPIO_PORT(board, port_no);
                uint32_t sgpio_bit = PORT_2_SGPIO_BIT(board, port_no);
                if (sgpio_port < MESA_SGPIO_PORTS) {
                    rc = mesa_sgpio_event_enable(NULL, 0, 2, sgpio_port, sgpio_bit, enable);
                    if (rc != MESA_RC_OK) {
                        T_E(inst, "Failed mesa_sgpio_event_enable. port_no = %d", port_no);
                    }
                    rc = meba_phy_event_enable_set(inst, port_no, MEPA_LINK_LOS, enable);
                    if (rc != MESA_RC_OK) {
                        T_E(inst, "Failed meba_phy_event_enable_set. port_no = %d", port_no);
                    }
                }
            }
        }
        break;

    case MEBA_EVENT_FLNK: // Phy link down event
        if (board->type == BOARD_TYPE_SPARX5_PCB135) {
            for (port_no = 0; port_no < board->port_cnt; port_no++) {
                if (is_phy_port(board->port[port_no].map.cap)) {
                    uint32_t sgpio_port = PORT_2_SGPIO_PORT(board, port_no);
                    uint32_t sgpio_bit = PORT_2_SGPIO_BIT(board, port_no);
                    if (sgpio_port >= MESA_SGPIO_PORTS) {
                        continue;
                    }
                    if ((rc += mesa_sgpio_event_enable(NULL, 0, 2, sgpio_port, sgpio_bit,
                                                       enable)) != MESA_RC_OK) {
                        T_E(inst, "Could not enable event for sgpio #%d", sgpio_port);
                    }
                    if ((rc += meba_phy_event_enable_set(inst, port_no, MEPA_FAST_LINK_FAIL,
                                                         enable)) != MESA_RC_OK) {
                        T_E(inst, "Could not enable FLNK for port %d", port_no);
                    }
                }
            }
        }
        break;

    case MEBA_EVENT_PUSH_BUTTON:
        switch (board->type) {
        case BOARD_TYPE_SPARX5_PCB134:
        case BOARD_TYPE_SPARX5_PCB135: gpio = 2; break;

        default: gpio = -1;
        }

        if (gpio >= 0) {
            T_D(inst, "%sable Push_button(GPIO_%d) interrupt", enable ? "en" : "dis", gpio);
            // TBD_FA_IRQ
            if (mesa_gpio_event_enable(NULL, 0, gpio, enable) != MESA_RC_OK) {
                T_E(inst, "Could not control event for gpio #%d", gpio);
            }
        }
        break;
    case MEBA_EVENT_PTP_PIN_0:
    case MEBA_EVENT_PTP_PIN_1:
    case MEBA_EVENT_PTP_PIN_2:
    case MEBA_EVENT_PTP_PIN_3:
    case MEBA_EVENT_CLK_TSTAMP:
        ptp_event = meba_generic_ptp_source_to_event(inst, event_id);
        if ((rc = mesa_ptp_event_enable(NULL, ptp_event, enable)) != MESA_RC_OK) {
            T_E(inst, "mesa_ptp_event_enable = %d", rc);
        }
        break;

    case MEBA_EVENT_INGR_ENGINE_ERR:
    case MEBA_EVENT_INGR_RW_PREAM_ERR:
    case MEBA_EVENT_INGR_RW_FCS_ERR:
    case MEBA_EVENT_EGR_ENGINE_ERR:
    case MEBA_EVENT_EGR_RW_FCS_ERR:
    case MEBA_EVENT_EGR_TIMESTAMP_CAPTURED:
    case MEBA_EVENT_EGR_FIFO_OVERFLOW:
        if (board->type == BOARD_TYPE_SPARX5_PCB135 || board->type == BOARD_TYPE_SPARX5_PCB8415) {
            mepa_ts_event_t event = meba_generic_phy_ts_source_to_event(inst, event_id);
            for (port_no = 0; port_no < board->port_cnt; port_no++) {
                if (board->port[port_no].ts_phy &&
                    (rc = meba_phy_ts_event_set(inst, port_no, enable, event)) != MESA_RC_OK) {
                    T_E(inst, "vtss_phy_ts_event_enable_set(%d, %d, %d) = %d", port_no, enable,
                        event, rc);
                }
            }
        }
        break;

    case MEBA_EVENT_KR:
        // Handled in kr application
        break;
    default: return MESA_RC_NOT_IMPLEMENTED; // Will occur as part of probing
    }

    T_D(inst, "%sable event %d", enable ? "en" : "dis", event_id);
    return rc;
}

static mesa_rc sgpio2_handler(meba_inst_t         inst,
                              meba_board_state_t *board,
                              meba_event_signal_t signal_notifier)
{
    mesa_rc                rc;
    mesa_port_no_t         port_no;
    uint32_t               bit;
    mesa_bool_t            sgpio_events_bit[3][MESA_SGPIO_PORTS];
    mesa_bool_t            activeEvent = false;
    mesa_sgpio_port_data_t data[MESA_SGPIO_PORTS];
    int                    handled = 0;

    // Getting SGPIO bit 0 - 2
    for (bit = 0; bit <= 2; bit++) {
        if ((rc = mesa_sgpio_event_poll(NULL, 0, 2, bit, sgpio_events_bit[bit])) != MESA_RC_OK) {
            T_E(inst, "mesa_sgpio_event_poll = %d", rc);
            return rc; // Don't even re-enable SGPIO2 interrupt
        }
    }
repeat_handler:
    for (port_no = 0; port_no < board->port_cnt; port_no++) {
        if (is_sfp_port(board->port[port_no].map.cap)) {
            mesa_bool_t event_detected = false;
            uint32_t    sgpio_port = PORT_2_SGPIO_PORT(board, port_no);

            if (sgpio_port >= MESA_SGPIO_PORTS) {
                continue;
            }

            for (bit = 0; bit <= 2; bit++) {
                // Check for SFP/SFP+ LOS - bit 0
                // Check MODDET           - bit 1
                // Check TXFAULT          - bit 2
                // SW_WA_PCB134
                // Due to a hardware bug in PCB134, all SGPIOs in group 2
                // are shifted to the left by 1 bit, so p31b0 is p31b1,
                // p31b1 is p31b2 and p31b2 is p32b0.
                // Since there is no p32, we are enabling one more port
                // in the SGPIO port map, thus shifting all SGPIOs by 3 bits
                // to the right and p32b0 is now accessible at p31b0.
                uint32_t hack_bit = bit;
                if (board->type == BOARD_TYPE_SPARX5_PCB134) {
                    if (bit == 2) {
                        hack_bit = 0;
                    } else {
                        sgpio_port--;
                        hack_bit = bit + 1;
                    }
                }
                if (sgpio_events_bit[hack_bit][sgpio_port]) {
                    T_D(inst, "%s IRQ port %d gpio %d",
                        (bit == 0) ? "LOS" : ((bit == 1) ? "MODDET" : "TXFAULT"), port_no,
                        sgpio_port);
                    // Disable the interrupt while handling the event
                    if ((rc = mesa_sgpio_event_enable(NULL, 0, 2, sgpio_port, hack_bit, false)) !=
                        MESA_RC_OK) {
                        T_E(inst, "mesa_sgpio_event_enable = %d", rc);
                        // Go on anyway
                    }
                    event_detected = true;
                }
            }

            if (event_detected) {
                // LOS, MODDET and TX_FAULT all share the same interrupt,
                // so some signal notifier needs to be called to ensure
                // that interrupts are re-enabled.
                signal_notifier(MEBA_EVENT_LOS, port_no);
                handled++;
            }
        } else if (is_phy_port(board->port[port_no].map.cap)) {
            uint32_t sgpio_port = PORT_2_SGPIO_PORT(board, port_no);
            uint32_t sgpio_bit = PORT_2_SGPIO_BIT(board, port_no);
            if (sgpio_port >= MESA_SGPIO_PORTS) {
                continue;
            }
            if (sgpio_events_bit[sgpio_bit][sgpio_port]) {
                // Check for Cu Phy events
                if (meba_generic_phy_event_check(inst, port_no, signal_notifier) == MESA_RC_OK) {
                    handled++;
                }
                if (meba_generic_phy_timestamp_check(inst, port_no, signal_notifier) ==
                    MESA_RC_OK) {
                    handled++;
                }
            }
        }
    }
    // As SGPIO2 is edge triggered, a new interrupt will only be seen when all
    // PHY interrups have been handled and cleared. Therefore,
    // continue to call SGPIO2 handler until all these have been handled and
    // cleared.
    mesa_sgpio_read(NULL, 0, 2, data);
    for (bit = 0; bit <= 2; bit++) {
        // Data is inverted, 0 equals an active event
        // Check for event on SGPIO2 port 17 and 18
        activeEvent |= !data[17].value[bit] && sgpio_events_bit[bit][17];
        activeEvent |= !data[18].value[bit] && sgpio_events_bit[bit][18];
    }
    if (activeEvent) {
        activeEvent = false;
        goto repeat_handler;
    }
    return handled ? MESA_RC_OK : MESA_RC_ERROR;
}

static mesa_rc ext0_handler(meba_inst_t         inst,
                            meba_board_state_t *board,
                            meba_event_signal_t signal_notifier)
{
    // Check NPI phy
    int            handled = 0;
    mesa_port_no_t port_no;
    for (port_no = 0; port_no < board->port_cnt; port_no++) {
        if (is_phy_port(board->port[port_no].map.cap)) {
            if (meba_generic_phy_event_check(inst, port_no, signal_notifier) == MESA_RC_OK) {
                T_D(inst, "port(%d) PHY IRQ handled", port_no);
                handled++;
            }
        }
    }
    return handled ? MESA_RC_OK : MESA_RC_ERROR;
}

static mesa_rc kr_handler(meba_inst_t         inst,
                          meba_board_state_t *board,
                          mesa_irq_t          chip_irq,
                          meba_event_signal_t signal_notifier)
{
    mesa_port_no_t port_no = 0;
    if (kr_irq2port(inst, chip_irq, &port_no) != MESA_RC_OK) {
        return MESA_RC_OK; // Not used in the current board config
    }

    signal_notifier(MEBA_EVENT_KR, port_no);
    return MESA_RC_OK;
}

// The SFP_IRQ line (GPIO 7) of the EDSx, which is a level interrupt. Of its
// sources, only the LAN8044 timestamp events are enabled, see
// fa_pcb8415_alert_init() and lan80xx_phy_conf(). Polling the events clears
// them, so the line is released before the interrupt is enabled again.
static mesa_rc pcb8415_sfp_irq_handler(meba_inst_t         inst,
                                       meba_board_state_t *board,
                                       meba_event_signal_t signal_notifier)
{
    int handled = 0;

    for (mesa_port_no_t port_no = 0; port_no < board->port_cnt; port_no++) {
        if (board->port[port_no].ts_phy &&
            meba_generic_phy_timestamp_check(inst, port_no, signal_notifier) == MESA_RC_OK) {
            handled++;
        }
    }

    // If nothing was handled, the application disables the interrupt after a
    // few attempts, so an unexpected source cannot cause an interrupt storm
    return handled ? MESA_RC_OK : MESA_RC_ERROR;
}

static mesa_rc fa_irq_handler(meba_inst_t         inst,
                              mesa_irq_t          chip_irq,
                              meba_event_signal_t signal_notifier)
{
    meba_board_state_t *board = INST2BOARD(inst);
    T_D(inst, "Called - irq %d", chip_irq);

    switch (chip_irq) {
    case MESA_IRQ_PTP_SYNC:    return meba_generic_ptp_handler(inst, signal_notifier);
    case MESA_IRQ_PTP_RDY:     signal_notifier(MEBA_EVENT_CLK_TSTAMP, 0); return MESA_RC_OK;
    case MESA_IRQ_OAM:         signal_notifier(MEBA_EVENT_VOE, 0); return MESA_RC_OK;
    case MESA_IRQ_GPIO:        return gpio_handler(inst, board, signal_notifier);
    case MESA_IRQ_PUSH_BUTTON: signal_notifier(MEBA_EVENT_PUSH_BUTTON, 0); return MESA_RC_OK;
    case MESA_IRQ_SGPIO2:      return sgpio2_handler(inst, board, signal_notifier);
    case MESA_IRQ_EXT0:        return ext0_handler(inst, board, signal_notifier);
    case MESA_IRQ_CU_PHY_0:
        if (board->type == BOARD_TYPE_SPARX5_PCB8415) {
            return pcb8415_sfp_irq_handler(inst, board, signal_notifier);
        }
        break;
    case MESA_IRQ_KR_SD10G_0:
    case MESA_IRQ_KR_SD10G_1:
    case MESA_IRQ_KR_SD10G_2:
    case MESA_IRQ_KR_SD10G_3:
    case MESA_IRQ_KR_SD10G_4:
    case MESA_IRQ_KR_SD10G_5:
    case MESA_IRQ_KR_SD10G_6:
    case MESA_IRQ_KR_SD10G_7:
    case MESA_IRQ_KR_SD10G_8:
    case MESA_IRQ_KR_SD10G_9:
    case MESA_IRQ_KR_SD10G_10:
    case MESA_IRQ_KR_SD10G_11:
    case MESA_IRQ_KR_SD10G_12:
    case MESA_IRQ_KR_SD10G_13:
    case MESA_IRQ_KR_SD10G_14:
    case MESA_IRQ_KR_SD10G_15:
    case MESA_IRQ_KR_SD10G_16:
    case MESA_IRQ_KR_SD10G_17:
    case MESA_IRQ_KR_SD10G_18:
    case MESA_IRQ_KR_SD10G_19: return kr_handler(inst, board, chip_irq, signal_notifier);
    default:                   ;
    }

    return MESA_RC_NOT_IMPLEMENTED;
}

static mesa_rc fa_irq_requested(meba_inst_t inst, mesa_irq_t chip_irq)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_rc             rc = MESA_RC_NOT_IMPLEMENTED;
    switch (chip_irq) {
    case MESA_IRQ_CU_PHY_0:
        if (board->type == BOARD_TYPE_SPARX5_PCB8415) {
            rc = MESA_RC_OK;
        }
        break;
    case MESA_IRQ_PTP_SYNC:
    case MESA_IRQ_PTP_RDY:
    case MESA_IRQ_OAM:
    case MESA_IRQ_GPIO:
    case MESA_IRQ_PUSH_BUTTON:
    case MESA_IRQ_SGPIO2:
    case MESA_IRQ_EXT0:
    case MESA_IRQ_KR_SD10G_0:
    case MESA_IRQ_KR_SD10G_1:
    case MESA_IRQ_KR_SD10G_2:
    case MESA_IRQ_KR_SD10G_3:
    case MESA_IRQ_KR_SD10G_4:
    case MESA_IRQ_KR_SD10G_5:
    case MESA_IRQ_KR_SD10G_6:
    case MESA_IRQ_KR_SD10G_7:
    case MESA_IRQ_KR_SD10G_8:
    case MESA_IRQ_KR_SD10G_9:
    case MESA_IRQ_KR_SD10G_10:
    case MESA_IRQ_KR_SD10G_11:
    case MESA_IRQ_KR_SD10G_12:
    case MESA_IRQ_KR_SD10G_13:
    case MESA_IRQ_KR_SD10G_14:
    case MESA_IRQ_KR_SD10G_15:
    case MESA_IRQ_KR_SD10G_16:
    case MESA_IRQ_KR_SD10G_17:
    case MESA_IRQ_KR_SD10G_18:
    case MESA_IRQ_KR_SD10G_19: rc = MESA_RC_OK;
    default:                   ;
    }
    return rc;
}

static meba_api_cpu_port_t fa_ls1046_cpu_ports[] = {
    {21, "eth0"},
};

mesa_rc read_sfp_plugin_module(meba_inst_t inst, int address, const edsx_module_t **plugin_module)
{
    char                 eeprom_name[128];
    char                 eeprom[128];
    char                 buf[64];
    char                *uboot_env = NULL;
    const edsx_module_t *m;

    *plugin_module = NULL; // No plugin module found yet;

    sprintf(eeprom_name, "/sys/bus/i2c/devices/%d-0057/eeprom", address);

    FILE *f = fopen(eeprom_name, "r");
    if (!f) {
        T_I(inst, "No EEPROM at %s, using U-Boot env for SFP slot %d\n", eeprom_name, address);
        goto use_uboot;
    }

    int i;
    for (i = 0; i < sizeof(eeprom) - 1; ++i) {
        int c = fgetc(f);
        if (c < 0) {
            break;
        }
        eeprom[i] = c;
    }
    eeprom[i] = 0;
    fclose(f);

    char *p = eeprom;
    while (p < eeprom + sizeof(eeprom) - 1) {
        m = edsx_module_find_in(p);
        if (m) {
            T_I(inst, "Found plugin module %s in SFP slot %d\n", m->plugin_module.name, address);
            *plugin_module = m;
            return MESA_RC_OK;
        }
        p += strlen(p) + 1;
    }

    // Unrecognized pluging module
    T_W(inst, "Unrecognized plugin module in SFP slot %d\n", address);

use_uboot:
    if (address == 1) {
        uboot_env = "plugin_module";
    } else {
        uboot_env = "plugin_module2";
    }

    if (inst->iface.conf_get(uboot_env, buf, sizeof(buf), NULL) == MESA_RC_OK) {
        m = edsx_module_find_in(buf);
        if (m) {
            *plugin_module = m;
            T_W(inst, "Assume %s\n", m->plugin_module.name);
            return MESA_RC_OK;
        }
    }
    return MESA_RC_OK;
}

// Public Initialize
meba_inst_t meba_initialize(size_t callouts_size, const meba_board_interface_t *callouts)
{
    meba_inst_t          inst;
    meba_board_state_t  *board;
    mesa_port_no_t       port_no;
    char                 buf[32];
    uint32_t             u;
    int                  i, pcb;
    FILE                *fp;
    const edsx_module_t *sfp_plugin_module1 = NULL;
    const edsx_module_t *sfp_plugin_module2 = NULL;

    if (callouts_size < sizeof(*callouts)) {
        fprintf(stderr, "Callouts size problem, expected %zd, got %zd\n", sizeof(*callouts),
                callouts_size);
        return NULL;
    }
    // Allocate public state and set the board name and target.
    // The name and target are fetched from the application (through MESA
    // capabilities)
    if ((inst = meba_state_alloc(callouts,
                                 "SparX-5",           // Default name
                                 MESA_TARGET_7558TSN, // Default target
                                 sizeof(*board))) == NULL) {
        return NULL;
    }
    // Initialize our state. 'board' provides the private info from this file.
    MEBA_ASSERT(inst->private_data != NULL);
    board = INST2BOARD(inst);
    // Get the chip ID
    if (meba_conf_get_hex(inst, "chip_id", &i) == MESA_RC_OK) {
        inst->props.target = (mesa_target_type_t)i;
    }
    // Get the board pcb type (134/135/Sunrise/..) from the application
    if (meba_conf_get_hex(inst, "pcb", &pcb) != MESA_RC_OK) {
        fprintf(stderr, "Could not read pcb type\n");
        goto error_out;
    }
    if (pcb == BOARD_TYPE_SUNRISE || pcb == BOARD_TYPE_LAGUNA_PCB8398 ||
        pcb == BOARD_TYPE_LAGUNA_PCB8422) {
        // Laguna design
        return lan969x_initialize(inst, callouts);
    }

    if (inst->iface.conf_get("pcb", buf, sizeof(buf), NULL) != MESA_RC_OK) {
        fprintf(stderr, "Could not read pcb id\n");
        goto error_out;
    }
    mesa_switch_bw_t bw = mesa_capability(NULL, MESA_CAP_MISC_SWITCH_BW);
    T_D(inst, "Board Type is %s", buf);

    // Assign the board type to the board name
    // as we do not have a separate variable to store the board name.
    strncpy(inst->props.name, buf, sizeof(inst->props.name));
    if (strstr(buf, "134")) {
        board->type = BOARD_TYPE_SPARX5_PCB134;
        // Default port count, in case it cannot be read out
        // in the next step
        switch (bw) {
        case MESA_SWITCH_BW_64:  board->port_cnt = 7; break;
        case MESA_SWITCH_BW_90:  board->port_cnt = 10; break;
        case MESA_SWITCH_BW_128: board->port_cnt = 13; break;
        case MESA_SWITCH_BW_160: board->port_cnt = 17; break;
        default:                 board->port_cnt = 21;
        }

    } else if (strstr(buf, "135")) {
        board->type = BOARD_TYPE_SPARX5_PCB135;
        // Default port count, in case it cannot be read out
        // in the next step
        switch (bw) {
        case MESA_SWITCH_BW_64: board->port_cnt = 29; break;
        case MESA_SWITCH_BW_90: board->port_cnt = 53; break;
        default:                board->port_cnt = 57; break;
        }
    } else if (strstr(buf, "8415")) {
        board->type = BOARD_TYPE_SPARX5_PCB8415;

        read_sfp_plugin_module(inst, 1, &sfp_plugin_module1);
        read_sfp_plugin_module(inst, 2, &sfp_plugin_module2);

        // We can't configure at this point the meba_port_entry beucase this is
        // not allocated because this gets allocated at later point. So here we
        // just figure out how many ports are in used. By default we always use
        // the NPI port.
        board->port_cnt = 1;
        if (sfp_plugin_module1 != NULL) {
            board->port_cnt += sfp_plugin_module1->port_count;
        }
        if (sfp_plugin_module2 != NULL) {
            board->port_cnt += sfp_plugin_module2->port_count;
        }
    }

    // On the pcb8415 we calculate the number of ports by looking at which
    // modules are pluged in. So in this case we don't need to try to get the
    // number of ports from the meba.
    if (board->type != BOARD_TYPE_SPARX5_PCB8415) {
        // Get the board port count
        if (meba_conf_get_u32(inst, "pcb_var", &u) == MESA_RC_OK) {
            T_D(inst, "Board port count is %d", u);
            board->port_cnt = u;
        }
    }

    // Check for Beaglbone platform
    if ((fp = fopen("/sys/firmware/devicetree/base/model", "r"))) {
        char        model[128];
        const char *m = fgets(model, sizeof(model), fp);
        fclose(fp);
        if (m && strstr(model, "BeagleBone")) {
            board->beaglebone = true;
        }
        if (m && strstr(model, "LS1046")) {
            board->ls1046 = true;
        }
    }

    switch (board->type) {
    case BOARD_TYPE_SPARX5_PCB134:
        if (board->port_cnt == 7) {
            board->port_cfg = VTSS_BOARD_CONF_6x10G_NPI;
        } else if (board->port_cnt == 9) {
            board->port_cfg = VTSS_BOARD_CONF_8x25G_NPI;
        } else if (board->port_cnt == 10) {
            board->port_cfg = VTSS_BOARD_CONF_9x10G_NPI;
        } else if (board->port_cnt == 17) {
            board->port_cfg = VTSS_BOARD_CONF_16x10G_NPI;
        } else if (board->port_cnt == 13) {
            board->port_cfg = VTSS_BOARD_CONF_12x10G_NPI;
        } else if (board->port_cnt == 15) {
            board->port_cfg = VTSS_BOARD_CONF_10x10G_4x25G_NPI;
        } else if (board->port_cnt == 21) {
            board->port_cfg = VTSS_BOARD_CONF_20x10G_NPI;
        } else {
            T_E(inst, "Unknown board (%d) / port count (%d)", board->type, board->port_cnt);
        }
        break;
    case BOARD_TYPE_SPARX5_PCB135:
        if (board->port_cnt == 29) {
            board->port_cfg = VTSS_BOARD_CONF_24x1G_4x10G_NPI;
        } else if (board->port_cnt == 45) {
            board->port_cfg = VTSS_BOARD_CONF_36x1G_4x2G5_4x25G_NPI;
            board->gpy241_usxgmii_mode = 1;
        } else if (board->port_cnt == 53) {
            board->port_cfg = VTSS_BOARD_CONF_48x1G_4x10G_NPI;
        } else if (board->port_cnt == 57) {
            if (inst->props.target == MESA_TARGET_7552TSN ||
                inst->props.target == MESA_TARGET_7552) {
                board->port_cfg = VTSS_BOARD_CONF_48x1G_8x10G_NPI;
            } else {
                board->port_cfg = VTSS_BOARD_CONF_48x1G_4x10G_4x25G_NPI;
            }
        } else {
            T_E(inst, "Unknown board (%d) / port count (%d)", board->type, board->port_cnt);
        }
        // Configure GPIOs for MIIM/MDI
        for (i = 56; i < 60; i++) {
            mebaux_gpio_mode_set(inst, &rawio, i, MESA_GPIO_ALT_0);
        }
        for (i = 52; i < 54; i++) {
            mebaux_gpio_mode_set(inst, &rawio, i, MESA_GPIO_ALT_1);
        }
        // Detect gpy241 / PCB135v4 board
        fa_gpy241_detect(inst);
        if (board->gpy241_usxgmii_mode) {
            board->port_cfg = VTSS_BOARD_CONF_36x1G_4x2G5_4x25G_NPI;
            board->port_cnt = 45; // 36xQSGMII + 4xQXGMII + 4x25G + NPI
        }

        break;
    case BOARD_TYPE_SPARX5_PCB8415: board->port_cfg = VTSS_BOARD_CONF_8x25G_NPI; break;
    default:                        T_E(inst, "Unknown PCB type"); goto error_out;
    }

    // Hook up the local functions in this file
    board->func = &board_funcs[board->type];

    board->port = (fa_port_info_t *)calloc(board->port_cnt, sizeof(fa_port_info_t));
    if (board->port == NULL) {
        fprintf(stderr, "Port table malloc failure\n");
        goto error_out;
    }

    inst->props.board_type = board->type;

    if (board->type == BOARD_TYPE_SPARX5_PCB8415) {
        fa_pcb8415_init_port(inst, sfp_plugin_module1, sfp_plugin_module2);
        goto init_done;
    }

    // Fill out port mapping table
    for (port_no = 0; port_no < board->port_cnt; port_no++) {
        board->func->init_port(inst, port_no, &board->port[port_no].map);
        switch (board->type) {
        case BOARD_TYPE_SPARX5_PCB134:
            if ((board->port_cfg == VTSS_BOARD_CONF_6x10G_NPI) ||
                (board->port_cfg == VTSS_BOARD_CONF_9x10G_NPI) ||
                (board->port_cfg == VTSS_BOARD_CONF_12x10G_NPI) ||
                (board->port_cfg == VTSS_BOARD_CONF_16x10G_NPI) ||
                (board->port_cfg == VTSS_BOARD_CONF_20x10G_NPI)) {
                if (port_no < board->port_cnt - 1) {
                    board->port[port_no].board_port = port_no;
                    board->port[port_no].sgpio_port = port_no + 12;
                } else {
                    // NPI port is always board port 20,
                    // the last port in the physical board map.
                    board->port[port_no].board_port = 20;
                    // NPI port has no SPGIO, so assigning an out-of-range value.
                    board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                }
            } else if (board->port_cfg == VTSS_BOARD_CONF_8x25G_NPI) {
                if (port_no < board->port_cnt - 1) {
                    board->port[port_no].board_port = port_no + 12;
                    board->port[port_no].sgpio_port = port_no + 24;
                } else {
                    // NPI port is always board port 20,
                    // the last port in the physical board map.
                    board->port[port_no].board_port = 20;
                    // NPI port has no SPGIO, so assigning an out-of-range value.
                    board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                }
            } else if (board->port_cfg == VTSS_BOARD_CONF_10x10G_4x25G_NPI) {
                if (port_no < 10) {
                    board->port[port_no].board_port = port_no;
                    board->port[port_no].sgpio_port = port_no + 12;
                } else if (port_no < 14) {
                    board->port[port_no].board_port = port_no + 2;
                    board->port[port_no].sgpio_port = port_no + 14;
                } else {
                    // NPI port is always board port 20,
                    // the last port in the physical board map.
                    board->port[port_no].board_port = 20;
                    // NPI port has no SPGIO, so assigning an out-of-range value.
                    board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                }

            } else {
                T_E(inst, "Board type (%d) and port_cfg (%d) not supported!", board->type,
                    board->port_cfg);
                goto error_out;
            }
            break;
        case BOARD_TYPE_SPARX5_PCB135:
            if ((board->port_cfg == VTSS_BOARD_CONF_24x1G_4x10G_NPI) ||
                (board->port_cfg == VTSS_BOARD_CONF_48x1G_4x10G_NPI)) {
                if (port_no < board->port_cnt - 5) {
                    // 1G Cu ports, either 24x or 48x
                    board->port[port_no].board_port = port_no;
                    // 1 SGPIO interrupt is assigned to 2 phys (8 ports)
                    if (port_no < 8) {
                        board->port[port_no].sgpio_port = 17;
                        board->port[port_no].sgpio_bit = 0;
                    } else if (port_no < 16) {
                        board->port[port_no].sgpio_port = 17;
                        board->port[port_no].sgpio_bit = 1;
                    } else if (port_no < 24) {
                        board->port[port_no].sgpio_port = 17;
                        board->port[port_no].sgpio_bit = 2;
                    } else if (port_no < 32) {
                        board->port[port_no].sgpio_port = 18;
                        board->port[port_no].sgpio_bit = 0;
                    } else if (port_no < 40) {
                        board->port[port_no].sgpio_port = 18;
                        board->port[port_no].sgpio_bit = 1;
                    } else if (port_no < 48) {
                        board->port[port_no].sgpio_port = 18;
                        board->port[port_no].sgpio_bit = 2;
                    } else {
                        board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                    }
                } else if (port_no < board->port_cnt - 1) {
                    // 4x10G Cu ports
                    // These are physical ports 48-51
                    board->port[port_no].board_port = 48 + port_no - (board->port_cnt - 5);
                    // No SGPIO port available, so assigning an out-of-range
                    // value.
                    board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                } else {
                    // NPI port is always board port 56,
                    // the last port in the physical board map.
                    board->port[port_no].board_port = 56;
                    // NPI port has no SPGIO, so assigning an out-of-range value.
                    board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                }
            } else if ((board->port_cfg == VTSS_BOARD_CONF_48x1G_8x10G_NPI) ||
                       (board->port_cfg == VTSS_BOARD_CONF_48x1G_4x10G_4x25G_NPI)) {
                board->port[port_no].board_port = port_no;
                if ((port_no >= board->port_cnt - 5) && (port_no < board->port_cnt - 1)) {
                    // 4x25G SFP ports
                    // These are physical ports 52-55
                    board->port[port_no].sgpio_port = board->port[port_no].map.map.chip_port - 32;
                } else {
                    // 1 SGPIO interrupt is assigned to 2 vtss/microchip phys (8
                    // port)
                    if (port_no < 8) {
                        board->port[port_no].sgpio_port = 17;
                        board->port[port_no].sgpio_bit = 0;
                    } else if (port_no < 16) {
                        board->port[port_no].sgpio_port = 17;
                        board->port[port_no].sgpio_bit = 1;
                    } else if (port_no < 24) {
                        board->port[port_no].sgpio_port = 17;
                        board->port[port_no].sgpio_bit = 2;
                    } else if (port_no < 32) {
                        board->port[port_no].sgpio_port = 18;
                        board->port[port_no].sgpio_bit = 0;
                    } else if (port_no < 40) {
                        board->port[port_no].sgpio_port = 18;
                        board->port[port_no].sgpio_bit = 1;
                    } else if (port_no < 48) {
                        board->port[port_no].sgpio_port = 18;
                        board->port[port_no].sgpio_bit = 2;
                    } else if (port_no < 52 && is_phy_port(board->port[port_no].map.cap) &&
                               board->gpy241_present) {
                        // SGPIO interrupt is assigned to the GPY241 Phy (note
                        // that the PCB135 needs to be ECO'ed for this)
                        board->port[port_no].sgpio_port = 16;
                        board->port[port_no].sgpio_bit = 2;
                    } else {
                        board->port[port_no].sgpio_port = MESA_SGPIO_PORTS;
                    }
                }
            } else if (board->port_cfg == VTSS_BOARD_CONF_36x1G_4x2G5_4x25G_NPI) {
                board->port[port_no].board_port = port_no;
                if ((port_no >= board->port_cnt - 5) && (port_no < board->port_cnt - 1)) {
                    // 4x25G SFP ports
                    board->port[port_no].sgpio_port = board->port[port_no].map.map.chip_port - 32;
                    // board_port is the i2c port which are always 52,53,54,55
                    board->port[port_no].board_port = 52 + port_no - (board->port_cnt - 5);
                }
            } else {
                T_E(inst, "Board type (%d) and port_cfg (%d) not supported!", board->type,
                    board->port_cfg);
                goto error_out;
            }
            break;
        default: T_E(inst, "Board type (%d) not supported!", board->type); goto error_out;
        }
        board->port[port_no].activity = true; // Force an LED update
    }

init_done:
    board->fan_spec = &fan_spec;
    T_D(inst, "Board: %s, type %d, target %4x, mux %d, %d ports", inst->props.name, board->type,
        inst->props.target, inst->props.mux_mode, board->port_cnt);

    // Hook up board API functions
    T_D(inst, "Hooking up board API");
    inst->api.meba_capability = fa_capability;
    inst->api.meba_port_entry_get = fa_port_entry_get;
    inst->api.meba_reset = fa_reset;
    inst->api.meba_sensor_get = fa_sensor_get;
    inst->api.meba_sfp_i2c_xfer = fa_sfp_i2c_xfer;
    inst->api.meba_sfp_insertion_status_get = fa_sfp_insertion_status_get;
    inst->api.meba_sfp_status_get = fa_sfp_status_get;
    inst->api.meba_phy_spi_read = fa_phy_spi_read;
    inst->api.meba_phy_spi_write = fa_phy_spi_write;
    inst->api.meba_port_admin_state_set = fa_port_admin_state_set;
    inst->api.meba_status_led_set = fa_status_led_set;
    inst->api.meba_port_led_update = fa_port_led_update;
    inst->api.meba_led_intensity_set = fa_led_intensity_set;
    inst->api.meba_fan_param_get = fa_fan_param_get;
    inst->api.meba_fan_conf_get = fa_fan_conf_get;
    inst->api.meba_irq_handler = fa_irq_handler;
    inst->api.meba_irq_requested = fa_irq_requested;
    inst->api.meba_event_enable = fa_event_enable;
    inst->api.meba_deinitialize = meba_deinitialize;
    inst->api.meba_ptp_rs422_conf_get = fa_ptp_rs422_conf_get;
    inst->api.meba_gpio_func_info_get = fa_gpio_func_info_get;
    inst->api_synce = meba_synce_get();
    inst->api_tod = meba_tod_get();
    inst->api_poe = meba_poe_get();
    inst->api_cpu_port = board->ls1046 ? fa_ls1046_cpu_ports : NULL;
    inst->api.meba_serdes_tap_get = fa_serdes_tap_get;
    inst->api.meba_ptp_external_io_conf_get = fa_ptp_external_io_conf_get;
    return inst;

error_out:
    free(inst);
    return NULL;
}
