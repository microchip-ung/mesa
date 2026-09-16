// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef _MICROCHIP_ETHERNET_BOARD_POE_DRIVER_H_
#define _MICROCHIP_ETHERNET_BOARD_POE_DRIVER_H_

#include <microchip/ethernet/board/api/poe_ctrl.h>

typedef struct {
    const char   *i2c_device;
    const uint8_t i2c_address;
} i2c_config_t;

typedef void (*pointer_to_meba_poe_io_reset_t)(mesa_bool_t);

typedef struct {

    // the type of the firmware: GEN6_BT, GEN7_BT or PreBT
    uint8_t eMeba_poe_firmware_type; // meba_poe_firmware_type_t

    // PD692x0 family detection method
    uint8_t ePoE_gen6_controller_detection_type;

    // number of active PoE controllers
    uint8_t poe_controllers_count;

    // BT complient port operation Mode
    uint8_t bt_operation_mode_compliant_15w_default;
    uint8_t bt_operation_mode_compliant_30w_default;
    uint8_t bt_operation_mode_compliant_60w_default;
    uint8_t bt_operation_mode_compliant_90w_default;

    // BT none complient port operation Mode
    uint8_t bt_operation_mode_none_compliant_15w_default;
    uint8_t bt_operation_mode_none_compliant_30w_default;
    uint8_t bt_operation_mode_none_compliant_60w_default;
    uint8_t bt_operation_mode_none_compliant_90w_default;

    // BT special modes Port Operations Mode for legacy
    uint8_t bt_operation_mode_legacy_90W_poh_default;
    uint8_t bt_operation_mode_legacy_60W_ignore_pd_class_default;
    uint8_t bt_operation_mode_legacy_90W_ignore_pd_class_default;

    // gpio number used to reset poe ports
    uint8_t reset_poe_gpio_number;

    // prebt - power higher priority port.
    uint8_t indv_mask_prebt_ignore_higher_priority_default;

    // prebt - En/Dis support of legacy detection.
    uint8_t indv_mask_prebt_supports_legact_detection_default;

    // prebt - En/Dis supports backoff
    uint8_t indv_mask_prebt_supports_backoff_default;

    // prebt - en/Dis MESSAGE_READY pin notification.
    uint8_t indv_mask_prebt_message_ready_notify_default;

    // prebt - led stream type
    uint8_t indv_mask_prebt_led_stream_type_default;

    // prebt - En/Dis Layer 2 PD commands.
    uint8_t indv_mask_prebt_layer2_lldp_enable_default;

    // prebt - accept/ignored Port Priority recived from the PD
    uint8_t indv_mask_prebt_layer2_priority_by_PD_default;

    // prebt - use 4-pair matrix commands.
    uint8_t indv_mask_prebt_matrix_support_4P_default;

    // bt - power higher priority port.
    uint8_t indv_mask_BT_ignore_higher_priority_default;

    // bt - expand Resistor detection range up to range to 55 K.
    uint8_t indv_mask_BT_support_high_res_detection_default;

    // bt - Initialization of the I2C module system after 10 seconds of
    // inactivity.
    uint8_t indv_mask_BT_i2c_restart_enable_default;

    // gen6 bt - led stream type
    uint8_t indv_mask_BT_led_stream_type_default;

    // bt - HOCPP - high_over Current Pulse Protection
    uint8_t indv_mask_BT_HOCPP_default;

    // bt - single_detection_fail_event
    uint8_t indv_mask_BT_bt_single_detection_fail_event_default;

    // bt - PSE powering PSE checking
    uint8_t indv_mask_BT_PSE_powering_PSE_checking_default;

    // bt - Layer2 Power Allocation Limit
    uint8_t indv_mask_BT_layer2_power_allocation_limit_default;

    // bt - Port LED Blinks at invalid signature or connection-check error
    uint8_t indv_mask_BT_Port_LED_blinks_at_invalid_signature_or_connection_check_error_default;

    // bt - Support adding lldp half priority
    uint8_t indv_mask_BT_support_adding_lldp_half_priority_default;

    // ----- PREBT Power Management mode of operation -----//

    // Selects the method of calculating total power consumption.
    uint8_t prebt_pm1_default;

    // Selects the power limit at the port (maximum or according to class or
    // predefined).
    uint8_t prebt_pm2_default;

    // Selects the start condition. (Not recommended for new designs, keep 0x00).
    uint8_t prebt_pm3_default;

    // extra information
    uint8_t max_poe_ports;
} meba_poe_parameters_t;

/**
 * \brief Open an I2C device and configure I2C address
 *
 * \param filename       [IN] Filename for the I2C device
 * \param i2c_addr       [IN] i2c address to communicate with
 *
 * \return File descriptor for I2C driver
 */
int meba_pd_i2c_adapter_open(const meba_poe_ctrl_inst_t *const inst,
                             const char                       *filename,
                             uint8_t                           i2c_addr);

/**
 * \brief Open a socket for communication with the PoE controller
 *
 * \param filename       [IN] Filename for the socket
 * \param max_attempts   [IN] Number of connect attempts, 5 seconds apart. Zero means keep
 *                            trying forever, for use at board initialization where the
 *                            controller process may not have created the socket yet.
 *
 * \return File descriptor for the socket, or -1 if it could not be connected
 */
int meba_pd_socket_adapter_open(const meba_poe_ctrl_inst_t *const inst,
                                const char                       *filename,
                                uint32_t                          max_attempts);

/**
 * \brief Initialize driver
 *
 * \param inst              [IN] MEBA instance.
 * \param driver_name       [IN] Driver name.
 * \param capabilities      [IN] Capabilities.
 * \param port_map          [IN] Port map.
 * \param port_map_length   [IN] Number of elements in port map.
 * \param psu_map           [IN] Psu map.
 * \param psu_map_length    [IN] Number of elements in psu_map.
 * \param read_function     [IN] Read function.
 * \param write_function    [IN] Write function.
 * \param debug             [OUT] Board debug output.
 *
 * \return meba_poe_ctrl_inst
 */
void meba_pd69200_driver_init(meba_poe_ctrl_inst_t       *inst,
                              char const                 *driver_name,
                              int                         adapter_fd,
                              const char                 *adapter_path,
                              uint8_t                     i2c_addr,
                              meba_poe_ctrl_cap_t         capabilities,
                              meba_poe_port_properties_t *port_map,
                              uint32_t                    port_map_length,
                              meba_poe_psu_input_prob_t  *psu_map,
                              uint32_t                    psu_map_length,
                              meba_debug_t                debug,
                              meba_poe_parameters_t       tMeba_poe_parameters);

/**
 * \brief Initialize driver
 *
 * \param inst              [IN] MEBA instance.
 * \param driver_name       [IN] Driver name.
 * \param capabilities      [IN] Capabilities.
 * \param port_map          [IN] Port map.
 * \param port_map_length   [IN] Number of elements in port map.
 * \param psu_map           [IN] Psu map.
 * \param psu_map_length    [IN] Number of elements in psu_map.
 * \param read_function     [IN] Read function.
 * \param write_function    [IN] Write function.
 * \param debug             [OUT] Board debug output.
 *
 * \return meba_poe_ctrl_inst
 */
void meba_pd_bt_driver_init(meba_poe_ctrl_inst_t       *inst,
                            char const                 *driver_name,
                            int                         adapter_fd,
                            const char                 *adapter_path,
                            uint8_t                     i2c_addr,
                            meba_poe_ctrl_cap_t         capabilities,
                            meba_poe_port_properties_t *port_map,
                            uint32_t                    port_map_length,
                            meba_poe_psu_input_prob_t  *psu_map,
                            uint32_t                    psu_map_length,
                            meba_debug_t                debug,
                            meba_poe_parameters_t       tMeba_poe_parameters);

/**
 * \brief Perform hardware GPIO reset of the PoE MCU.
 *
 * Drives the MCU reset pin low for 5 seconds then releases it.
 * If no GPIO is configured (reset_poe_gpio_number == 0xFF) just waits.
 */
void meba_poe_ctrl_hw_gpio_reset(const meba_poe_ctrl_inst_t *const inst);

#endif // _MICROCHIP_ETHERNET_BOARD_POE_DRIVER_H_
