// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef LAN887X_PRIVATE_H
#define LAN887X_PRIVATE_H

#include <mepa_utils.h>

#include <phy_lib.h>
#include "lan887x_registers.h"

#define LAN887X_NSLEEP(ns)           MEPA_NSLEEP((ns))
#define LAN887X_MTIMER_START(t, ms) MEPA_MTIMER_START((t), (ms))

#ifdef MEPA_lan887x_static_mem
#ifdef MAX_LAN887X_PHY
#define LAN887X_PHY_MAX                        MAX_LAN887X_PHY
#else
#define LAN887X_PHY_MAX                        (MEPA_lan887x_phy_max)
#endif
#else // MEPA_lan887x_static_mem
#ifdef MAX_LAN887X_PHY
#define LAN887X_PHY_MAX                        MAX_LAN887X_PHY
#else
#define LAN887X_PHY_MAX                        (1U)
#endif
#endif //MEPA_lan887x_static_mem
#define LAN887X_PHY_ID_MAX      (LAN887X_PHY_MAX)

// Number of pair entries in the cable diagnostics result, the PHY uses only pair A
#define LAN887X_CD_MAX_PAIRS    (4U)

#define LAN8870_PHY_ID          (0x7C1F2U)
#define LAN887X_PHY_ID_MASK     (0xFFFF2U)

#define LAN887X_PHY_ID_PRTO         (0x7C002U)
#define LAN887X_PHY_ID_PRTO_MSK     (0xFFF002U)
#define LAN887X_PHY_ID_EXACT        (0xFFFFF2U)

#define IS_LAN887X_B0_PROTOS(id) (((id) & LAN887X_PHY_ID_EXACT) == LAN887X_PHY_ID_PRTO)

#define INTR_BIT_LEN    (16U)

//Retrieve PHY_ID
#define GET_PHY_ID1(x)      (((x) << 2U) & 0x03FFFCU)
#define GET_PHY_ID2(x)      ((EXTRACT_BITS(x, 10U, 6U) << 18U) & 0xFFFFFFFFU)
#define GET_PHY_REV(x)      EXTRACT_BITS(x, 0U, 4U)
#define GET_PHY_MODEL(x)    EXTRACT_BITS(x, 4U, 6U)

/*
 * Data structures
 */
typedef struct {
    uint32_t id;
    uint16_t  model;
    uint16_t  rev;
    uint16_t  devid;
    mepa_bool_t is_master;
    mepa_bool_t is_master_fault;
} lan887x_dev_info_t;

typedef struct {
    mepa_bool_t                     sleep_enable;
    mepa_tc10_wakeup_mode_t         wakeup_mode;
    mepa_tc10_wakeup_fwd_mode_t     wakeup_fwd_mode;
    mepa_gpio_mode_t                wake_in_pol;
    mepa_gpio_mode_t                wake_out_pol;
    mepa_gpio_mode_t                wake_out_mode;
    mepa_gpio_mode_t                inh_mode;
} lan887x_tc10_data_t;

typedef struct {
    phy_t1_otp_t    cap;
} lan887x_t1_cap_t;

typedef struct {
    mepa_bool_t             init_done;
    mepa_bool_t             link_status;
    mepa_port_no_t          port_no;
    mepa_port_interface_t   mac_if;
    mepa_media_interface_t  media_intf;
    mepa_conf_t             conf;
    mepa_event_t            events;
    mepa_loopback_t         loopback;
    lan887x_dev_info_t          dev;
    mepa_bool_t             ctx_status;
    mepa_cable_diag_result_t cd_res;
    lan887x_tc10_data_t         tc10_cfg;
    mepa_gpio_conf_t        led_conf[4];
    lan887x_t1_cap_t        t1_cap;
    /* Pointer to the device of base port on the phy chip */
    //mepa_device_t           *base_dev;
} lan887x_data_t;

struct phy_reg_map {
    uint8_t  mmd;
    uint16_t offset;
    uint16_t val;
};

typedef enum  {
    LAN887X_RST_SOFT,           // soft-reset and re-configure
    LAN887X_RST_SOFT_MAC,       // mac change, soft-reset and re-configure
    LAN887X_RST_SOFT_EXT,       // external soft-reset and re-configure
    LAN887X_RST_HARD_ONLY,      // hard-reset only
    LAN887X_RST_HARD,           // hard-reset, phy_setup and re-configure
    LAN887X_RST_SKIP_TO_CONF,   // no reset. proceed to re-configure
    //Anything new above this line
    LAN887X_RST_MAX
} lan887x_reset_typ;

typedef enum {
    LAN87XX_CABLE_TEST_OK,
    LAN87XX_CABLE_TEST_OPEN,
    LAN87XX_CABLE_TEST_SHORT,
} lan887x_cd_status_t;

extern mepa_tc10_driver_t lan887x_tc10_drivers;
mepa_rc lan887x_phy_tc10_set_config(struct mepa_device *dev, lan887x_tc10_data_t *cfg);

#endif //LAN887X_PRIVATE_H
