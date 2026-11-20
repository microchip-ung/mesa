// Copyright (c) 2004-2024 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef LAN8X8X_PRIVATE_H
#define LAN8X8X_PRIVATE_H

#include <phy_lib.h>
#include "lan8x8x_registers.h"
#include "lan8x8x_tc10.h"

static inline void LAN8X8X_NSLEEP(uint32_t ns)
{
    MEPA_NSLEEP((ns));
}

#ifdef MEPA_lan8x8x_static_mem
#ifdef MAX_LAN8X8X_PHY
#define LAN8X8X_PHY_MAX                        MAX_LAN8X8X_PHY
#else
#define LAN8X8X_PHY_MAX                        (MEPA_lan8x8x_phy_max)
#endif
#else // MEPA_lan8x8x_static_mem
#ifdef MAX_LAN8X8X_PHY
#define LAN8X8X_PHY_MAX                        MAX_LAN8X8X_PHY
#else
#define LAN8X8X_PHY_MAX                        (1U)
#endif
#endif //MEPA_lan8x8x_static_mem

//External PHY_IDs
#define PHY_ID_LAN878X          (0x002216A0U)
#define PHY_ID_LAN888X          (0x002216B0U)
#define PHY_ID_MASK     (0xFFFFFFF0U)

//Internal PHY_IDs
#define PHY_ID_LAN878X_I      (0x002216E0U)
#define PHY_ID_LAN888X_I      (0x002216F0U)

static inline uint8_t IS_LAN888X(uint32_t id)
{
    return ((((id) & PHY_ID_MASK) == PHY_ID_LAN888X) ? 1U : 0U);
}
static inline uint8_t IS_LAN878X(uint32_t id)
{
    return ((((id) & PHY_ID_MASK) == PHY_ID_LAN878X) ? 1U : 0U);
}

static inline uint8_t IS_LAN888X_I(uint32_t id)
{
    return ((((id) & PHY_ID_MASK) == PHY_ID_LAN888X_I) ? 1U : 0U);
}
static inline uint8_t IS_LAN878X_I(uint32_t id)
{
    return ((((id) & PHY_ID_MASK) == PHY_ID_LAN878X_I) ? 1U : 0U);
}
static inline uint8_t IS_LAN932X(uint32_t id)
{
    return (IS_LAN878X_I(id) | IS_LAN888X_I(id));
}

/* The APB register defines are 32-bit word offsets while the APB callouts
 * take byte offsets */
#define APB_BYTE_OFST(x) ((uint32_t)(x) * 4U)

#define PHY_LINKUP                  (PHY_TRUE)
#define PHY_LINKDOWN                (PHY_FALSE)

static inline uint16_t GET_PHY_REV(uint16_t x)
{
    return EXTRACT_BITS(x, 0U, 4U);
}
static inline uint8_t IS_REV_A(uint32_t x)
{
    return ((x <= 1U) ? 1U : 0U);
}

static inline uint8_t IS_SPEED_VALID(mesa_port_speed_t s)
{
    return (((s != MESA_SPEED_AUTO) &&
             (s != MESA_SPEED_100M) &&
             (s != MESA_SPEED_1G)) ? 0U : 1U);
}

/*
 * Data structures
 */
typedef struct {
    uint16_t  part_id;
    uint16_t  rev;
    mepa_bool_t is_master;
    mepa_bool_t is_master_fault;
} lan8x8x_dev_info_t;

typedef enum {
    LAN8X8X_CD_IDLE,    // No async cable diag started.
    LAN8X8X_CD_RUNNING, // Async cable diag in progress.
    LAN8X8X_CD_DONE,    // Async cable diag finished.
} lan8x8x_cd_state_t;

typedef struct {
    phy_t1_otp_t    cap;
    mepa_bool_t     is_sgmii;
} lan8x8x_t1_cap_t;

typedef struct {
    lan8x8x_t1_cap_t        t1_cap;
    mepa_regacc_apb_idx_t   apb_idx;
    mepa_bool_t             init_done;
    mepa_bool_t             link_status;
    // Speed the speed specific settings were last configured for after
    // auto-negotiation, MESA_SPEED_UNDEFINED until aneg has resolved one
    mepa_port_speed_t       aneg_speed;
    mepa_port_no_t          port_no;
    mepa_port_interface_t   mac_if;
    mepa_media_interface_t  media_intf;
    mepa_conf_t             conf;
    mepa_event_t            events;
    mepa_loopback_t         loopback;
    lan8x8x_dev_info_t       dev;
    mepa_bool_t             ctx_status;
    mepa_cable_diag_result_t cd_res;
    lan8x8x_cd_state_t      cd_state;
    lan8x8x_tc10_data_t     tc10_cfg;
    mepa_gpio_conf_t        led_conf[4];
} lan8x8x_data_t;

#endif //LAN8X8X_PRIVATE_H
