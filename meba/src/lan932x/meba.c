// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdint.h>
#include <stdio.h>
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
} board_type_t;

typedef struct meba_board_state {
    board_type_t         type;
    uint32_t             port_cnt;
    lan932x_port_info_t *port;
    mepa_device_t       *phy_devices[MAX_PORTS];
} meba_board_state_t;

/* Local mapping table */
typedef struct {
    int32_t                chip_port;
    mesa_miim_controller_t miim_controller;
    uint8_t                miim_addr;
    mesa_port_interface_t  mac_if;
    meba_port_cap_t        cap;
    mesa_internal_bw_t     max_bw;
    uint8_t                sgpio_port;
    uint8_t                i2c_port;
} port_map_t;

static port_map_t *meba_port_map = NULL;

static port_map_t port_table_fpga[] = {
    {0, MESA_MIIM_CONTROLLER_0, 7,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0},
    {1, MESA_MIIM_CONTROLLER_0, 8,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0},
    {2, MESA_MIIM_CONTROLLER_0, 9,  MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0},
    {3, MESA_MIIM_CONTROLLER_0, 10, MESA_PORT_INTERFACE_QSGMII, MEBA_PORT_CAP_TRI_SPEED_COPPER,
     MESA_BW_1G, 0, 0},
};

static void port_entry_map(meba_port_entry_t *entry, port_map_t *map)
{
    entry->map.chip_port = map->chip_port;
    entry->map.miim_controller = map->miim_controller;
    entry->map.miim_addr = map->miim_addr;
    entry->mac_if = map->mac_if;
    entry->cap = map->cap;
    entry->map.max_bw = map->max_bw;
    entry->poe_support = 0;
    entry->poe_port = 0;
}

static void lan932x_init_port_table(meba_inst_t inst, int port_cnt, port_map_t *map)
{
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;

    /* Fill out port mapping table */
    board->port_cnt = port_cnt;
    for (port_no = 0; port_no < port_cnt; port_no++) {
        port_entry_map(&board->port[port_no].map, &map[port_no]);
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

static mesa_rc lan932x_reset(meba_inst_t inst, meba_reset_point_t reset)
{
    mesa_rc             rc = MESA_RC_OK;
    meba_board_state_t *board = INST2BOARD(inst);
    mesa_port_no_t      port_no;
    mepa_reset_param_t  rst_conf = {};

    switch (reset) {
    case MEBA_BOARD_INITIALIZE: break;
    case MEBA_PORT_RESET:
        rst_conf.media_intf = MESA_PHY_MEDIA_IF_CU;
        rst_conf.reset_point = MEPA_RESET_POINT_PRE;
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if ((rc = meba_phy_reset(inst, port_no, &rst_conf)) != MESA_RC_OK) {
                T_E(inst, "Could not pre reset phy %d", port_no);
            }
        }
        break;
    case MEBA_PORT_RESET_POST:
        rst_conf.media_intf = MESA_PHY_MEDIA_IF_CU;
        rst_conf.reset_point = MEPA_RESET_POINT_POST;
        for (port_no = 0; port_no < board->port_cnt; port_no++) {
            if ((rc = meba_phy_reset(inst, port_no, &rst_conf)) != MESA_RC_OK) {
                T_E(inst, "Could not post reset phy %d", port_no);
            }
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

    board->type = BOARD_TYPE_LAN932X_FPGA;
    inst->props.board_type = board->type;
    inst->props.target = MESA_TARGET_LAN93240;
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
