// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <linux/i2c-dev.h> // I2C support
#include <errno.h>
#include <microchip/ethernet/board/api.h>
#include "../meba_aux.h"
#include "../meba_generic.h"
#include "../meba_poe_generic.h"
#include "poe_driver.h"

// Get array size
#define VTSS_ARRSZ(t) (sizeof(t) / sizeof(t[0]))

#define VTSS_MSLEEP(m) usleep((m) * 1000)

#define GEN6_I2C_OPERATION_DELAY_MS 50
#define GEN7_I2C_OPERATION_DELAY_MS 100

static int I2C_OPERATION_DELAY_MS = GEN6_I2C_OPERATION_DELAY_MS;

// for how many ms to turn off all poe ports and turn on only the cfg enabled poe ports
#define INTERUPTIBLE_POE_OFF_TIME 5000

#define PD_BUFFER_SIZE 15 // PoE 15bytes message length is 15 bytes
#define MAX_STR_SIZE   100
#define POE_MAX_PORTS  48
#define POE_MAX_ICS    12

// poe adc pin reading - appllicable only on poe firmware version 3.57 and above
// #define POE_READ_ADC_PIN

// The sequence number is updated by the transmit function, but we have to
// insert a dummy seq number when building the data structure.
#define DUMMY_SEQ_NUM                 0x00
#define SEQ_NUM_TELEMETRY_AFTER_RESET 0xFF
#define SEQ_NUM_DO_NOT_CHK            0xFF
#define DUMMY_BYTE                    0x4E

// BT individual masks - individual mask configure by user defaults
#define INDV_MASK_BT_IGNORE_HIGHER_PRIORITY_0x00                                         0x00
#define INDV_MASK_BT_SUPPORT_HIGH_RES_DETECTION_0x10                                     0x10
#define INDV_MASK_BT_I2C_RESTART_ENABLE_0x1B                                             0x1B
#define INDV_MASK_BT_PSE_POWERING_PSE_CHECKING_0x1F                                      0x1F
#define INDV_MASK_BT_LED_STREAM_TYPE_0x20                                                0x20
#define INDV_MASK_BT_LAYER2_POWER_ALLOCATION_LIMIT_0x2C                                  0x2C
#define INDV_MASK_BT_PORT_LED_BLINKS_AT_INVALID_SIGNATURE_OR_CONNECTION_CHECK_ERROR_0x30 0x30
#define INDV_MASK_BT_SUPPORT_ADDING_LLDP_HALF_PRIORITY_0x4F                              0x4F
#define INDV_MASK_BT_HOCPP_0x50                                                          0x50

// BT individual masks - static configuration value
#define INDV_MASK_BT_SINGLE_DETECTION_FAIL_EVENT_0x46 0x46

// PREBT individual masks - individual mask configure by user defaults
#define INDV_MASK_PREBT_IGNORE_HIGHER_PRIORITY_0x00    0x00
#define INDV_MASK_PREBT_SUPPORTS_LEGACY_DETECTION_0x01 0x01
#define INDV_MASK_PREBT_SUPPORTS_BACKOFF_0x11          0x11
#define INDV_MASK_PREBT_LED_STREAM_TYPE_0x16           0x16
#define INDV_MASK_PREBT_MESSAGE_READY_NOTIFY_0x1E      0x1E
#define INDV_MASK_PREBT_LAYER2_LLDP_ENABLE_0x2E        0x2E
#define INDV_MASK_PREBT_LAYER2_PRIORITY_BY_PD_0x2F     0x2F
#define INDV_MASK_PREBT_MATRIX_SUPPORT_4P_0x34         0x34

// PREBT individual masks - static configuration value
#define INDV_MASK_PREBT_CLASS4AT_AF_REPORTED_AS_CLASS4_0x12 0x12
#define INDV_MASK_PREBT_CLASS_0_EQUAL_AF_0x38               0x38
#define INDV_MASK_PREBT_SINGLE_DETECTION_FAIL_EVENT_0x46    0x46
#define INDV_MASK_PREBT_INVALID_SIG_COUNT_ONCE_0x55         0x55

// PREBT individual masks - print value only
#define INDV_MASK_PREBT_PSE_POWERING_PSE_CHECKING_0x1F                0x1F
#define INDV_MASK_PREBT_ENABLE_ASIC_REFRESH_0x2A                      0x2A
#define INDV_MASK_PREBT_CLASS_1_2_3_EQUAL_AF_0x39                     0x39
#define INDV_MASK_PREBT_LLDP_BEST_EFFORT_0x47                         0x47
#define INDV_MASK_PREBT_AUTO_ZONE2_PORT_ACTIVATION_0x49               0x49
#define INDV_MASK_PREBT_HOCPP_HIGH_OVER_CURRENT_PULSE_PROTECTION_0x50 0x50

#define LINE_SIZE_MAX 100 // PoE firmware file line max size in bytes
#define MAX_POE_TYPES 4   // 4 types - BT (15W,30W,60W,90W)

#define MESA_RC(EXPR)                                                                              \
    {                                                                                              \
        mesa_rc rc = EXPR;                                                                         \
        if (rc != MESA_RC_OK) {                                                                    \
            return rc;                                                                             \
        }                                                                                          \
    }

#define DEBUG(_inst, _lvl, _fmt, ...)                                                              \
    do {                                                                                           \
        poe_driver_private_t *priv = (poe_driver_private_t *)((_inst)->private_data);              \
        if (priv && priv->debug) {                                                                 \
            char _debug_buf[512];                                                                  \
            memset(_debug_buf, 0, 512);                                                            \
            int _debug_len = snprintf(_debug_buf, sizeof(_debug_buf), "(%s) " _fmt,                \
                                      (_inst)->adapter_name, ##__VA_ARGS__);                       \
            if (_debug_len >= 0 && _debug_len < (int)sizeof(_debug_buf)) {                         \
                priv->debug((_lvl), __FILE__, __LINE__, "%s", _debug_buf);                         \
            } else {                                                                               \
                priv->debug(MEBA_TRACE_LVL_WARNING, __FILE__, __LINE__,                            \
                            "printed line length %d error", _debug_len);                           \
            }                                                                                      \
        }                                                                                          \
    } while (0)

#define POE_UNDETERMINED_CLASS 0xC

//--- BT individual masks default values ---//

// 0x46 Single detection fail event
// '0' When port detection consecutively fails, counter related event (Get BT
//     Port Status, Port Event field bit 2) and the correlated invalid
//     signature counter advances on every unsuccessful detection cycle.
// '1' When port detection consecutively fails, counter related event bit
//     (section Get BT Port Status, Port Event field bit 2) is set only at the
//     first failure. The correlated invalid signature counter continues to
//     advance on every unsuccessful detection cycle.
static u8 bt_individual_mask__single_detection_fail_event_default = 1;

//--- preBT individual masks default values ---//

// 0x12	Class4at_AF_Reported_as_class4
// '0' When the port is set to AF mode, class4 will be reported and treated as
//     class0. (According to IEEE802.3AF).
// '1' When the port is set to AF mode, class4 will be reported as class4,
//     with class power limit of class0.
static u8 prebt_individual_mask__class4at_AF_reported_as_class4_default = 1;

// 0x38	Class 0 equal AF
// '0' Port that was detected as class 0 will behave based on port type
//     configuration (see section ?4.3.5 field 6).
// '1' Class 0 will make the port
//     behaves as AF, regardless of configured port type.
static u8 prebt_individual_mask__Class_0_equal_AF_default = 0;

// 0x46	Single detection fail event
// '0' When port detection constantly fails, Detection unsuccessful event
//     (bit 2) in the interrupt register will be set on each failure.
// '1' When port detection constantly fails, Detection unsuccessful event
//     (bit 2) in the interrupt register will be set only at the 1st failure.
static u8 prebt_individual_mask__single_detection_fail_event_default = 1;

// 0x55  Invalid_Sig_count_once
// '0' Invalid signature counter counts regularly (Every invalid signature
//     error will increment the counter once).
// '1' Invalid signature counter counts once when consecutive invalid
//     detection conditions are detected.
static u8 prebt_individual_mask__invalid_sig_count_once_default = 1;

// Section 4.1. in PD69200 user guide - key definitions
enum globals_keys_t {
    COMMAND_KEY = 0x00,
    PROGRAM_KEY = 0x01,
    REQUEST_KEY = 0x02,
    TELEMETRY_KEY = 0x03,
    CHANNEL_KEY = 0x05,
    E2_KEY = 0x06,
    GLOBAL_KEY = 0x07,
    PRIORITY_KEY = 0x0A,
    SUPPLY_KEY = 0x0B,
    SAVE_CONFIG_KEY = 0x0F,
    PRDCTINFO_KEY = 0x13,
    MAIN_KEY = 0x17,
    VERSIONZ_KEY = 0x1E,
    SW_VERSION_KEY = 0x21,
    RESTORE_FACT_KEY = 0x2D,
    TMP_MATRIX_KEY = 0x43,
    CHANNEL_MATRIX_KEY = 0x44,
    REPORT_KEY = 0x52,
    RESET_KEY = 0x55,
    INDIV_MASK_KEY = 0x56,
    POWER_BUDGET_KEY = 0x57,
    TOTAL_POWER_KEY = 0x60,
    SYSTEM_STATUS_ECHO_KEY = 0xFF,
};

// Section 4.1. in PD69200 user guide - key definitions
enum bt_keys_t {
    GEN7_BT_CODE_KEY = 0x15,
    GEN7_BT_TMP_MATRIX_KEY = 0x43,
    BT_LAYER2_LLDP_PD_KEY = 0x50,
    BT_LAYER2_LLDP_PSE_KEY = 0x51,
    BT_IRQ_MASK_KEY = 0x64,
    GEN7_BT_FIRMWARE_KEY = 0x88,
    BT_ADC_KEY = 0xAE,
    BT_PORT_CONFIG1_KEY = 0xC0,
    BT_PORT_STATUS_KEY = 0xC1,
    BT_PORT_COUNTERS_KEY = 0xC2,
    BT_PORT_CLASS_KEY = 0xC4,
    BT_PORT_MEASE_KEY = 0xC5,
    BT_SYSTEM_STATUS_KEY = 0xD0,
    BT_EVENT_KEY = 0xD1,
    GEN7_BT_DEVICES_KEY = 0xEE,
    GEN7_BT_FLASH_KEY = 0xFF,
};

// Section 4.1. in PD69200 user guide - key definitions
enum prebt_keys_t {
    PREBT_ENABLE_DISABLE_KEY = 0x0C,
    PREBT_PORT_STATUS_KEY = 0x0E,
    PREBT_MEASUREMENTS_KEY = 0x1A,
    PREBT_PARAMZ_KEY = 0x25,
    PREBT_SYSTEM_STATUS_KEY = 0x3D,
    PREBT_POWER_MANAGE_MODE_KEY = 0x5F,
    PREBT_LAYER2_LLDP_PD_KEY = 0xA6,
    PREBT_LLDP_PSE_KEY = 0xA8,
    PREBT_PortFullInit4Pair_KEY = 0xAF,
    PREBT_NEW_PORT_STATUS_KEY = 0xB0,
    PREBT_EVENT_KEY = 0xC1,
};

enum bt_port_status_t {
    //--- Port off ---//
    BT_0x06_OFF_Main_supply_voltage_is_high = 0x06,
    BT_0x07_OFF_Main_supply_voltage_is_low = 0x07,
    BT_0x08_OFF_Disable_all_ports_pin_is_active = 0x08,
    BT_0x0C_OFF_Non_existing_port_number = 0x0C,
    BT_0x11_OFF_Port_is_yet_undefined = 0x11,
    BT_0x12_OFF_Internal_hardware_fault = 0x12,
    BT_0x1A_OFF_User_setting = 0x1A,
    BT_0x1B_OFF_Detection_is_in_process = 0x1B,
    BT_0x1C_OFF_Non_802_3AF_AT_powered_device = 0x1C,
    BT_0x1E_OFF_Underload_state = 0x1E,
    BT_0x1F_OFF_Overload_state = 0x1F,
    BT_0x20_OFF_Power_budget_exceeded = 0x20,
    BT_0x21_OFF_Internal_hardware_routing_error = 0x21,
    BT_0x22_OFF_Configuration_change = 0x22,
    BT_0x24_OFF_Voltage_injection_into_the_port = 0x24,
    BT_0x25_OFF_Improper_Cap_Det_results_or_Det_val_indicating_short = 0x25,
    BT_0x26_OFF_Discharged_load = 0x26,
    BT_0x34_OFF_Short_condition = 0x34,
    BT_0x35_OFF_Over_temperature_at_the_port = 0x35,
    BT_0x36_OFF_Device_is_too_hot = 0x36,
    BT_0x37_Unknown_device_port_status = 0x37,
    BT_0x3C_OFF_Power_Mng_Static_calc_pwr_exceed_pwr_limit = 0x3C,
    BT_0x3D_OFF_Power_Management_Static_ovl = 0x3D,
    BT_0x41_OFF_Power_denied_Hardware_power_limit = 0x41,
    BT_0x43_OFF_Class_Error = 0x43,
    BT_0x44_OFF_Port_turn_off_during_host_crash = 0x44,
    BT_0x45_OFF_Delivering_power_forced_off_during_host_crash = 0x45,
    BT_0x46_OFF_Enabled_port_forced_off_during_host_crash = 0x46,
    BT_0x47_OFF_Forced_power_crash_error = 0x47,
    BT_0x48_OFF_recovery_UDL = 0x48,
    BT_0x49_OFF_recovery_PG = 0x49,
    BT_0x4A_OFF_recovery_OVL = 0x4A,
    BT_0x4B_OFF_recovery_SC = 0x4B,
    BT_0x4C_OFF_recovery_voltage_injection = 0x4C,

    //--- Port delivering ---//
    BT_0x80_ON_2P_Port_delivering_non_IEEE = 0x80,
    BT_0x81_ON_2P_Port_delivering_IEEE = 0x81,
    BT_0x82_ON_4P_Port_that_deliver_only_2_Pair_non_IEEE = 0x82,
    BT_0x83_ON_4P_Port_delivering_2P_non_IEEE = 0x83,
    BT_0x84_ON_4P_Port_delivering_4P_non_IEEE = 0x84,
    BT_0x85_ON_4P_Port_delivering_2P_IEEE_SSPD = 0x85,
    BT_0x86_ON_4P_Port_delivering_4P_IEEE_SSPD = 0x86,
    BT_0x87_ON_4P_Port_delivering_4P_IEEE_DSPD_1st_phase = 0x87,
    BT_0x88_ON_4P_Port_delivering_2P_IEEE_DSPD = 0x88,
    BT_0x89_ON_4P_Port_delivering_4P_IEEE_DSPD = 0x89,
    BT_0x90_ON_Force_Power_BT_2P = 0x90,
    BT_0x91_ON_Force_Power_BT_4P = 0x91,

    //--- Port error ---//
    BT_0xA0_OFF_Force_Power_BT_Error = 0xA0,

    //--- Port noral searching ---//
    BT_0xA7_OFF_Connection_Check_error = 0xA7,     // normal Ethernet none PD device is connected
    BT_0xA8_OFF_Open_Port_is_not_connected = 0xA8, // Nopthing is conencted to teh Etehrnet port

    BT_0xFF_PORT_STATUS_ONKNOWN = 255 // internal soft state which mark that
                                      // port status was never read and updated
};

// possible values rec by 'GET_SINGLE_PORT_STATUS' or 'GET_ALL_PORTS_STATUS'
enum internal_poe_port_status_t {
    // eDELIVERINGPOWER, Legacy PD was detected
    PREBT_0x00_ON__LEGACY_PD_DET = 0,

    // eDELIVERINGPOWER, Valid PD which comply to 802.3AF spec was detected,
    // or only two pair out of 4 pair are ON (Midspan 95xxG)
    PREBT_0x01_ON__802_2PAIR_3AF_DET = 1,

    // eDELIVERINGPOWER, 95xxG Midspan apply power to both pairs (data+spare)
    PREBT_0x02_ON__802_4PAIR_DET = 2,

    // eDELIVERINGPOWER, PD is powered as ALT_A in CDP mode. ALT_B is waiting for turn on command.
    PREBT_0x03_ON__802_2PAIR_POWER_SEQUENCE = 3,

    // eDELIVERINGPOWER, ALT_A and ALT_B are powered in CDP Mode.
    PREBT_0x04_ON__802_4PAIR_POWER_SEQUENCE = 4,

    // Main voltage is higher then limit - cause all ports to be shut down
    PREBT_0x06_OFF_MAIN_PS_TO_HIGH = 6,

    // Main voltage is lower then limit - cause all ports to be shut down
    PREBT_0x07_OFF_MAIN_PS_TO_LOW = 7,

    // eDISABLED, HW pin disable all ports
    PREBT_0x08_OFF_DIS_ALL_PORTS_PIN_ACT = 8,

    // Port number that doesn't exist
    PREBT_0x0C_OFF_NON_EXIST_PORT_NUM = 0x0C,

    // eOTHERFAULT, Interium state during power-up. State will be changed.
    PREBT_0x11_OFF_PWR_UP_IN_PROCESS = 0x11,

    // Port doesn't responed, or HW failure
    PREBT_0x12_OFF_INTERNAL_HW_FAULT = 0x12,

    // eDISABLED, Set to off by user
    PREBT_0x1A_OFF_USER_SETTING = 0x1A,

    // eSEARCHING, Interium state during line detection. State will be changed.
    PREBT_0x1B_OFF_DET_IN_PROCESS = 0x1B,

    // Non standart PD is connected
    PREBT_0x1C_OFF_NON_802_3AF_PD = 0x1C,

    // eOTHERFAULT, PD consume more or less then - cause port to be shut down
    PREBT_0x1D_OFF_SUCCESION_OF_OVL_AND_UDL = 0x1D,

    // eFAULT, underload according to 802.3AF, or capacitor is bellow 22uf
    PREBT_0x1E_OFF_UNDERLOAD_OR_CAP_TO_SMALL = 0x1E,

    // eFAULT, Overload according to 802.3AF, or capacitor is above 1000uf
    PREBT_0x1F_OFF_OVERLOAD_OR_CAP_TO_BIG = 0x1F,

    // eOTHERFAULT, Power Management shut down the port due to lack of power
    PREBT_0x20_OFF_PWR_BUDGET_EXCEDDED = 0x20,

    // eOTHERFAULT, HW problems prevent port operation
    PREBT_0x21_OFF_INTERNAL_HW_ROUTING_ERROR = 0x21,

    // Port fails cap det due to voltage being applied to the port
    PREBT_0x24_OFF_EXT_VOLT_INJ_CAP_DET_MODE = 0x24,

    // Port fails Capacitor detection due to out-of-range cap value
    PREBT_0x25_OFF_IMPROPER_CAP_DET_MODE = 0x25,

    // Port fails Cap Det due to discharged capacitor
    PREBT_0x26_OFF_DISCHARGED_LOAD_CAP_DET_MODE = 0x26,

    // eTEST, Port was forced to turn on
    PREBT_0x2B_ON__FORCE = 0x2B,

    // eOTHERFAULT, Port was forced to ON, and shut down due to other error was shut down
    PREBT_0x2C_OFF_FORCE_ERROR = 0x2C,

    // eOTHERFAULT, Port was forced to ON, and detected that power supply is to high
    PREBT_0x2D_OFF_FORCE_PS_TOO_HIGH = 0x2D,

    // eOTHERFAULT, Port was forced to ON, and detected that power supply is to low
    PREBT_0x2E_OFF_FORCE_PS_TOO_LOW = 0x2E,

    // eOTHERFAULT, Port was forced to ON, and Disable PDU flag was raise
    PREBT_0x2F_OFF_FORCE_DIS_PDU_FLAG_WAS_RAISE = 0x2F,

    // eFAULT, 802.3AF overload condition during force on
    PREBT_0x31_OFF_FORCE_802_3AF_OVERLOAD = 0x31,

    // eOTHERFAULT, Power management det out of power. Port is down or denied.
    PREBT_0x32_OFF_FORCE_OUT_OF_PWR_BUDGET = 0x32,

    // eOTHERFAULT, Port was forced ON, and comm with ASIC occure
    PREBT_0x33_UNKNOWN_FORCE_COMMUNICATION_ERR = 0x33,

    // eFAULT, Short condition was detected at a port delivering power
    PREBT_0x34_OFF_SHORT_CONDITION = 0x34,

    // Port temperature protection was activated
    PREBT_0x35_OFF_OVER_TEMP_AT_PORT = 0x35,

    // DIE temp is above safe operation value
    PREBT_0x36_OFF_DEVICE_TOO_HOT = 0x36,

    // eOTHERFAULT, The device returns an unknown port status for the software
    PREBT_0x37_OFF_UNKNOWN_DEVICE_PORT_STATUS = 0x37,

    // eFAULT, Short in the port during force On
    PREBT_0x38_OFF_FORCE_PWR_ERR_SHORT_CIRCUIT = 0x38,

    // eOTHERFAULT, Channel over temperature during Force-ON
    PREBT_0x39_OFF_FORCE_PWR_ERR_CH_OVER_TEMP = 0x39,

    // eOTHERFAULT, Device over temperature during force-ON
    PREBT_0x3A_OFF_FORCE_PWR_ERR_CHIP_OVER_TEMP = 0x3A,

    // eOTHERFAULT, Calculated power > power limit
    PREBT_0x3C_OFF_PWR_MANAGEMENT_STATIC = 0x3C,

    // eOTHERFAULT, PD class report > user predefined power value
    PREBT_0x3D_OFF_PWR_MANAGEMENT_STATIC_OV = 0x3D,

    // eOTHERFAULT, Calculated power > power limit during Force-ON
    PREBT_0x3E_OFF_FORCE_PWR_ERR_MNGMNT_STAT = 0x3E,

    // eOTHERFAULT, PD class report > user predefined power value during force ON
    PREBT_0x3F_OFF_FORCE_PWR_ERR_MNGMNT_STAT_OV = 0x3F,

    // eOTHERFAULT, 90xxG Midspan Rotem based - Invalid Class signature, don't power PD.
    PREBT_0x43_OFF_CLASS_ERROR = 0x43,

    // eOTHERFAULT, This status appears due to OVL,UDL or Short events during host crash.
    PREBT_0x44_OFF_DURING_HOST_CRASH = 0x44,

    // eOTHERFAULT, Port is off - The port was delivering power before host crash but was configured
    // to be forced shut when host crashes.
    PREBT_0x45_OFF_FROM_DELIVERED_TO_HOST_SHUTDOWN = 0x45,

    // eOTHERFAULT, Port is off - The port was enabled and not delivering power before host crash and
    // was configured to be forced shut when host crashes.
    PREBT_0x46_OFF_FROM_ENABLED_TO_HOST_SHUTDOWN = 0x46,

    // eOTHERFAULT, Port is off - Port is at force power error, according to IEEE test mode error.
    // The port was forced power and host crash occurred.
    PREBT_0x47_OFF_FORCE_POWER_CRASH_ERROR = 0x47,

    // eOTHERFAULT, During crash a recovery port delivering power was disconnected due to UDL.
    PREBT_0x48_OFF_RECOVERY_UDL = 0x48,

    // eOTHERFAULT, During crash a recovery port delivering power was disconnected due to PG event.
    PREBT_0x49_OFF_RECOVERY_PG_EVENT = 0x49,

    // eOTHERFAULT, During crash a recovery port delivering power was disconnected due to OVL.
    PREBT_0x4A_OFF_RECOVERY_OVL = 0x4A,

    // eOTHERFAULT, During crash a recovery port delivering power was disconnected due to SC.
    PREBT_0x4B_OFF_RECOVERY_SC = 0x4B,

    // eOTHERFAULT, Voltage was applied to the port from external source, during or before crash.
    PREBT_0x4C_OFF_RECOVERY_VOLTAGE_INJECTION = 0x4C,

    // eOTHERFAULT, DVDT algorithm that checks power up sequence failed to power up the port.
    PREBT_0x4D_OFF_DVDT_FAIL_DURING_STARTUP = 0x4D,

    // internal NMS soft state which mark that port status was never read and updated.
    PREBT_PORT_STATUS_ONKNOWN_0xFF = 255
};

enum poe_controller_type_prod_t {
    ePD77010_BT_SW = 0x00,
    ePD69200_PREBT = 22,
    ePD69200_BT = 24,
    ePD69210_PREBT = 27,
    ePD69210_BT = 26,
    ePD69220_PREBT = 28,
    ePD69220_BT = 29,
    ePD69200M_PREBT = 23,
    ePD69200M_BT = 25,
    ePD77010_BT = 0x77
};

enum cfg1_0_3_port_EnDis_modes_t {
    ePort_Disable = 0,
    ePort_Enable = 1,
    ePort_Enable_with_ignored_inrush_check = 2,
    ePort_Force_Power_4P_60w__2P_30w = 3,
    ePort_Force_Power_4P_90w__2P_45w = 4,
    ePort_EnDis_No_change = 0xF
};

enum special_port_configuration_bits_t {
    eIgnore_PD_Auto_Class_Request_bit1 = 1,
    eSpecial_Port_Configuration_Bits_No_change = 0xF
};

// bits[3..0] ? BT port PM mode
enum cfg2_0_3_pm_mode_t {
    BT_port_PM_mode_dynamic_Iport_x_Vmain = 0,                             // 0
    BT_port_PM_mode_TPPL_BT,                                               // 1
    BT_port_PM_mode_Dynamic_for_non_LLDP_ports_and_TPPL_BT_for_LLDP_ports, // 2
    BT_port_PM_mode_Do_not_change_settings = 0xF                           // 0xF
};

// bits[7..4] ? Class Error Operation Select
enum cfg2_4_7_class_error_operation_select_t {
    eClass_error_configuration_is_disabled = 0,
    eClass_error_Request_class_SSPD_3_DSPD_3, // 0x1
    eClass_error_Request_class_SSPD_4_DSPD_3, // 0x2
    eClass_error_Request_class_SSPD_6_DSPD_4, // 0x3
    eClass_error_Request_class_SSPD_8_DSPD_5, // 0x4
    // 0x5 to 0xE ? Reserved for future usage
    eClass_error_Do_not_change_settings = 0xF
};

enum BT_enabled_t { BT_Disable = 0, BT_Enable = 1, BT_State_No_change = 0xF };

enum port_operation_mode_e {
    // 4Pair/2Pair BT Compliant Modes
    BT_Compliant_4P_90w_2P_30w = 0,
    BT_Compliant_4P_60w_2P_30w = 1,
    BT_Compliant_4P_30w_2P_30w = 2,
    BT_Compliant_4P_15w_2P_15w = 3,

    // 4Pair/2Pair AF/AT Compliant Mode
    BT_AFAT_Compliant_30w = 9,

    // 4Pair/2Pair Non Compliant Modes
    BT_Non_Compliant_4P_90w_2P_30w_Legacy = 0x10,
    BT_Non_Compliant_4P_60w_2P_30w_Legacy = 0x11,
    BT_Non_Compliant_4P_30w_2P_30w_Legacy = 0x12,
    BT_Non_Compliant_4P_15w_2P_15w_Legacy = 0x13,

    // 4Pair/2Pair Non Compliant Special Modes
    BT_Non_Compliant_4P_BT_90w_2P_BT_45w_PoH_Like_On_class_4_Legacy = 0x20,
    BT_Non_Compliant_4P_PreBT_2P_PreBT_30w_60w_Legacy = 0x21,
    BT_Non_Compliant_4P_BT_90w_2P_BT_Special_45w_Legacy = 0x30,

    BT_Mode_No_change = 0xFF,
};

enum port_power_priority_e {
    ePORT_PRIORITY_CRITICAL = 1, // Highest port power priority
    ePORT_PRIORITY_HIGH = 2,     // Medium port power priority
    ePORT_PRIORITY_LOW = 3,      // Least port power priority
    ePORT_PRIORITY_NoChange = 0xFF
};

typedef enum {
    eBoot_bt_gen6__No_error = 0,
    eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69200,
    eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69210_PD69220,
    eBoot_bt_gen6__hw_error_from_Boot_try_to_program_a_PD69200_firmware_into_PD69210_PD69220_device,
    eBoot_bt_gen6__hW_error_from_Boot_try_to_program_a_PD69210_PD69220_firmware_into_PD69200_device,
    eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69220_firmware_into_PD69210_device,
    eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69210_firmware_into_PD69220_device,
    eBoot_bt_gen6__Unknown_error
} telemetry_bt_gen6_boot_up_error_e;

const char *telemetry_bt_gen6_boot_up_error_txt[] = {
    "eBoot_bt_gen6__No_error",
    "eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69200",
    "eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69210_PD69220",
    "eBoot_bt_gen6__hw_error_from_Boot_try_to_program_a_PD69200_firmware_into_PD69210_PD69220_device",
    "eBoot_bt_gen6__hW_error_from_Boot_try_to_program_a_PD69210_PD69220_firmware_into_PD69200_device",
    "eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69220_firmware_into_PD69210_device",
    "eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69210_firmware_into_PD69220_device",
    "eBoot_bt_gen6__Unknown_error"};

typedef enum {
    eBoot_bt_gen7_0_no_error = 0,
    eBoot_bt_gen7_error_1__Download_was_requested,
    eBoot_bt_gen7_error_2__Boot_Hardware_Type_in_the_Boot_Header,
    eBoot_bt_gen7_error_3__Boot_App_Matching_Number_in_the_Boot_Header,
    eBoot_bt_gen7_error_4__Boot_delay_after_reset,
    eBoot_bt_gen7_error_5__Boot_During_Erase,
    eBoot_bt_gen7_error_6__Boot_During_Download,
    eBoot_bt_gen7_error_7__NVM_Erase_Error,
    eBoot_bt_gen7_error_8__NVM_Program_Error,
    eBoot_bt_gen7_error_9__Wrong_NVM_User_Row_Value,
    eBoot_bt_gen7_error_10__Application_CRC_error,
    eBoot_bt_gen7_unknown_error_value
} telemetry_bt_gen7_boot_up_error_e;

const char *telemetry_bt_gen7_boot_up_error_txt[] = {
    "eBoot_bt_gen7_0_no_error",
    "eBoot_bt_gen7_error_1__Download_was_requested",
    "eBoot_bt_gen7_error_2__Boot_Hardware_Type_in_the_Boot_Header",
    "eBoot_bt_gen7_error_3__Boot_App_Matching_Number_in_the_Boot_Header",
    "eBoot_bt_gen7_error_4__Boot_delay_after_reset",
    "eBoot_bt_gen7_error_5__Boot_During_Erase",
    "eBoot_bt_gen7_error_6__Boot_During_Download",
    "eBoot_bt_gen7_error_7__NVM_Erase_Error",
    "eBoot_bt_gen7_error_8__NVM_Program_Error",
    "eBoot_bt_gen7_error_9__Wrong_NVM_User_Row_Value",
    "eBoot_bt_gen7_error_10__Application_CRC_error",
    "eBoot_bt_gen7_unknown_error_value"};

typedef struct {
    mesa_bool_t bit0_reset_or_restore;
    mesa_bool_t vmain_fault;
} System_Event_t;

typedef struct {
    mesa_bool_t bit0_Vmain_in_range;
    mesa_bool_t bit1_over_power_indication;
    mesa_bool_t bit2_over_power_indication_in_watts;
} system_ok_reg_t;

typedef struct {
    mesa_bool_t     all_ports_event_cause[POE_MAX_PORTS];
    System_Event_t  tSystem_event;
    system_ok_reg_t tSystem_ok_reg;
    mesa_bool_t     device_event[POE_MAX_ICS];
} BT_Event_Cause_t;

typedef struct {
    uint32_t udl_count;
    uint32_t ovl_count;
    uint32_t sc_count;
    uint32_t invalid_signature_count;
    uint32_t power_denied_count;
} bt_port_counters_t;

typedef struct {
    meba_poe_global_cfg_t global;
    meba_poe_port_cfg_t  *ports;
} poe_private_cfg_data_t;

typedef struct {
    mesa_poe_milliwatt_t requested_power_single_mw;
    mesa_poe_milliwatt_t requested_power_mode_a_mw;
    mesa_poe_milliwatt_t requested_power_mode_b_mw;

    meba_poe_port_status_t port_status;
} meba_poe_port_private_status_t;

typedef struct {
    meba_poe_status_t               global;
    meba_poe_port_private_status_t *ports;
} poe_private_status_data_t;

typedef struct {
    poe_private_status_data_t status;
    poe_private_cfg_data_t    cfg;
    poe_private_cfg_data_t    cfg_POEMCU;
    meba_debug_t              debug;            // Board debug output
    const char               *builtin_firmware; // Path to file with builtin firmware
    mesa_bool_t               is_bt;            // poe mode user config
    meba_poe_parameters_t     tPoE_parameters;

    uint8_t                           buf_rx[PD_BUFFER_SIZE];
    mesa_bool_t                       IsBootError;
    telemetry_bt_gen6_boot_up_error_e eTelemetry_bt_gen6_boot_up_error;
    telemetry_bt_gen7_boot_up_error_e eTelemetry_bt_gen7_boot_up_error;

    int iFF_byte_counter; // no i2c response
    int i00_byte_counter; // poe data buffer empty

    // Transport to the PoE controller, kept so it can be reopened after a failure. The path
    // is an I2C device node (e.g. "/dev/i2c-0"), or the IPC socket of the controller
    // process when the controller is embedded.
    char    adapter_path[64];
    uint8_t i2c_addr; // I2C slave address, unused for an embedded controller

    int         adapter_consecutive_errors; // consecutive transport errors, both directions
    mesa_bool_t adapter_unreachable;        // set once the controller stopped answering
} poe_driver_private_t;

uint8_t prod_class_error_selection[4][2] = {
    {0x1, 0}, // index 0: legacy = 0x1, BT = 0
    {0x2, 0}, // index 1: legacy = 0x2, BT = 0
    {0x3, 0}, // index 2: legacy = 0x3, BT = 0
    {0x4, 0}  // index 3: legacy = 0x4, BT = 0
};

// columne0: pse_type and 0=Legacy,1=BT columne1:
// 0-BT ,1-legacy org ,2-poh ,3-Ignore-PD-Class
uint8_t prod_port_type_operation_mode[MAX_POE_TYPES][4];

static uint8_t MAX_ADDED_CLASS_POWER_dW = 0; // Extra power per class in DeciWatt (25=2.5W)

typedef struct {
    BT_Event_Cause_t tBT_event_cause;
    mesa_bool_t      conf_all_ports_event_cause[POE_MAX_PORTS];

    BOOL        lldp_ports_event[POE_MAX_PORTS];
    mesa_bool_t poe_delivering_pwr[POE_MAX_PORTS];

    mesa_bool_t save_poe_param_once;
    mesa_bool_t save_poe_param_flag;
} poe_controller_t;

typedef struct {
    telemetry_bt_gen7_boot_up_error_e eGen7_bt_boot_up_error;
    telemetry_bt_gen6_boot_up_error_e eGen6_bt_boot_up_error;

    uint8_t     cpu_status1;   // (byte2)
    mesa_bool_t boot_up_error; // <>0 => boot up error
    mesa_bool_t is_boot_mode;

    uint8_t cpu_status2_err_codes; // (byte3) gen6: <>0 => cpu error, gen7: 0-boot, 1-app

    uint8_t     fctory_default;        // (byte4)
    mesa_bool_t fact_def_param_in_use; // PoE MCU use soft default param

    uint8_t     err_code;          // (byte5)
    mesa_bool_t application_error; // <>0 => application error

    uint8_t ram_private_label; // (byte6) Saved in the RAM.  Equals 0x00 after reset
    uint8_t nvm_user_byte; // (byte7) Saved in nonvolatile memory.  Equals 0xFF at factory default
    uint8_t
        found_devices; // (byte8) The number of found devices after boot up (Range from 0x0 to 0xB)

    uint8_t active_devices_found; // (byte9) The number of active devices (Range from 0x0 to 0xB)
    uint8_t cycle_sync_counter;   // (byte9)

    uint8_t event_exist; // (byte12) event was raised
} bt_system_status_t;

// define the function pointer type
typedef mesa_bool_t (*is_firmware_version_identical_fn)(const meba_poe_ctrl_inst_t *const inst,
                                                        const char *microsemi_firmware);
is_firmware_version_identical_fn is_firmware_version_identical;

poe_controller_t poe_controller[2];

//------------------------//
//  Local Functions       //
//------------------------//

uint8_t get_class_error_selection(const meba_poe_ctrl_inst_t *const inst,
                                  uint8_t     bt_pse_port_power_index, // 0=15W ...3=90W
                                  mesa_bool_t bt_en                    // 0 -prebt 1-Bt gen6/7
)
{
    if ((bt_pse_port_power_index < 0) || (bt_pse_port_power_index > 3)) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "port_power_index value out of range= %d",
              bt_pse_port_power_index);
        return 0;
    }
    return prod_class_error_selection[bt_pse_port_power_index][bt_en];
}

//----------------------------------------------------------------------
// description: read legal 15 bytes prtocol message from PoE device buffer.
// includes sunc mechnism and message checksum test. in case of message system
// status telemetry with echo 255 - it checks for any firmware damage. if no
// legal 15bytes command found - buffer with be empty at the end of function.
//
// input:
//   bI2C_Address                 - device I2C address
//   U8 byEcho                    - messgae Echo
// output:
//   byArrRxBuffer[]              - pointer to recieve data byte
//   array *pePOE_BOOL_Is_system_status - parameter to inform calling function if
//   special system status (with echo 255) message was detected.
// return:
//   MESA_RC_OK - operation succeed MESA_RC_ERR_POE_RX_BUF_EMPTY - rx buffer empty
//   MESA_RC_ERROR  - i2c device error
//   MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED - poe firmware update needed
//----------------------------------------------------------------------
mesa_rc get_15_bytes_comm_protocol_reply(const meba_poe_ctrl_inst_t *const inst,
                                         uint8_t                          *data,
                                         uint8_t                           byTxEcho,
                                         mesa_bool_t        *pePOE_BOOL_Is_system_status,
                                         bt_system_status_t *ptBT_System_Status);

static char *print_as_hex_string(uint8_t *in, int in_size, char *out, int out_size)
{
    int   i, s, size_old = out_size;
    char *tmp = out;

    for (i = 0; i < in_size; ++i) {
        s = snprintf(tmp, out_size, "%02hhX ", in[i]);
        if (s <= 0 || s >= out_size)
            goto OUT;
        tmp += s;
        out_size -= s;
    }

OUT:
    out[size_old - 1] = 0;

    return out;
}

int meba_pd_i2c_adapter_open(const meba_poe_ctrl_inst_t *const inst,
                             const char                       *filename,
                             uint8_t                           i2c_addr)
{
    int file;
    if ((file = open(filename, O_RDWR)) >= 0) {
        if (ioctl(file, I2C_SLAVE, i2c_addr) < 0) {
            DEBUG(inst, MEBA_TRACE_LVL_WARNING, "cannot specify i2c slave at 0x%02X [%s]", i2c_addr,
                  strerror(errno));
        }
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "cannot open %s! [%s]\n", filename, strerror(errno));
    }
    return file;
}

/**
 * \brief Open a socket for communication with the PoE controller
 *
 * \param filename       [IN] Filename for the socket
 * \param max_attempts   [IN] Number of connect attempts, 5 seconds apart. Zero means keep
 *                            trying forever, which is what the board initialization wants:
 *                            the controller process may not have created the socket yet.
 *                            A reconnect after a failure passes a bound instead, so that it
 *                            cannot block the PoE thread.
 *
 * \return File descriptor for the socket, or -1 if it could not be connected
 */
int meba_pd_socket_adapter_open(const meba_poe_ctrl_inst_t *const inst,
                                const char                       *filename,
                                uint32_t                          max_attempts)
{
    struct sockaddr_un remote;

    if ((filename == NULL) || (filename[0] == 0)) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "No socket path for PoE controller");
        return -1;
    }

    memset(&remote, 0, sizeof(remote));
    remote.sun_family = AF_UNIX;
    strncpy(remote.sun_path, filename, sizeof(remote.sun_path) - 1);

    int s = socket(AF_UNIX, SOCK_STREAM, 0); // create socket
    if (s < 0) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Cannot create socket for PoE controller: %s",
              strerror(errno));
        return -1;
    }

    for (uint32_t attempt = 1; connect(s, (struct sockaddr *)&remote, sizeof(remote)) < 0;
         attempt++) {
        if ((max_attempts != 0) && (attempt >= max_attempts)) {
            DEBUG(inst, MEBA_TRACE_LVL_WARNING,
                  "Cannot open socket to PoE controller after %u attempt(s): %s", attempt,
                  strerror(errno));
            close(s);
            return -1;
        }

        // Only the first attempt is reported as an error: an error level trace costs a
        // syslog flash write, a crash file write and a thread backtrace, so repeating it
        // every 5 seconds would be worse than the condition it reports.
        DEBUG(inst, (attempt == 1) ? MEBA_TRACE_LVL_ERROR : MEBA_TRACE_LVL_DEBUG,
              "Cannot open socket to PoE controller: %s", strerror(errno));
        sleep(5);
    }

    /* Ensure that read operations always are replied to */
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);
    return s;
}

// Number of connect attempts when reconnecting to an embedded PoE controller. The
// application polls the controller every few seconds, so there is no reason to wait here:
// if the controller process is restarting, the next poll reconnects.
#define POE_ADAPTER_RECONNECT_ATTEMPTS 1

// Number of consecutive transport errors before the transport is reopened. A single
// transient error does not justify a reset which disrupts all ongoing PoE traffic.
#define POE_ADAPTER_RECOVERY_THRESHOLD 10

// Reopen the transport to the PoE controller, using the same kind of adapter the controller
// was created with: the IPC socket of the controller process when it is embedded, the I2C
// device node otherwise.
//
// returns: the new file descriptor, or -1 when the transport could not be reopened.
static int poe_adapter_reopen(const meba_poe_ctrl_inst_t *const inst)
{
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);
    int                   new_fd;

    if (inst->adapter_fd >= 0) {
        close(inst->adapter_fd);
    }

    if (inst->capabilities & MEBA_POE_CTRL_EMBEDDED) {
        new_fd = meba_pd_socket_adapter_open(inst, private_data->adapter_path,
                                             POE_ADAPTER_RECONNECT_ATTEMPTS);
    } else {
        new_fd = meba_pd_i2c_adapter_open(inst, private_data->adapter_path, private_data->i2c_addr);
    }

    ((meba_poe_ctrl_inst_t *)inst)->adapter_fd = new_fd;
    return new_fd;
}

// Report that the PoE controller cannot be reached. Only the transition into that state is
// an error: the caller is reached on every poll, and an error level trace sets the front
// error LED, writes the syslog to flash, writes the crash file and prints a thread
// backtrace, so repeating it makes the switch unresponsive.
static void poe_adapter_unreachable(const meba_poe_ctrl_inst_t *const inst, const char *reason)
{
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    if (private_data->adapter_unreachable) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s: still unreachable: %s", inst->adapter_name, reason);
        return;
    }

    private_data->adapter_unreachable = true;
    DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s: PoE controller unreachable: %s", inst->adapter_name,
          reason);
}

// Note that the transport is working, clearing any failure state. Reported once, so that the
// log says when the controller came back.
static void poe_adapter_comm_ok(const meba_poe_ctrl_inst_t *const inst)
{
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    private_data->adapter_consecutive_errors = 0;

    if (private_data->adapter_unreachable) {
        private_data->adapter_unreachable = false;
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s: PoE controller is answering again",
              inst->adapter_name);
    }
}

// Send a message to the PoE controller over whichever transport it uses.
//
// An embedded controller is reached through a socket, where MSG_NOSIGNAL matters: if its
// process died, a plain write() raises SIGPIPE, whose default action terminates the
// application before the transport can be reopened. With MSG_NOSIGNAL the same condition
// arrives as EPIPE and can be recovered from. An I2C device node never raises it.
//
// returns: the number of bytes accepted, or -1 with errno set.
static ssize_t poe_adapter_write(const meba_poe_ctrl_inst_t *const inst, uint8_t *data, char size)
{
    if (inst->capabilities & MEBA_POE_CTRL_EMBEDDED) {
        return send(inst->adapter_fd, data, size, MSG_NOSIGNAL);
    }

    return write(inst->adapter_fd, data, size);
}

// Report which PoE configuration is in use, once per controller at startup. Which controller
// family and which transport are in play is the first thing needed when reading a PoE report,
// and afterwards it can only be guessed from the adapter name in each trace line.
static void poe_log_running_configuration(const meba_poe_ctrl_inst_t *const inst)
{
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);
    const char           *firmware;

    switch (private_data->tPoE_parameters.eMeba_poe_firmware_type) {
    case MEBA_FIRMWARE_TYPE_PREBT:   firmware = "preBT"; break;
    case MEBA_FIRMWARE_TYPE_GEN6_BT: firmware = "gen6 BT"; break;
    case MEBA_FIRMWARE_TYPE_GEN7_BT: firmware = "gen7 BT"; break;
    default:                         firmware = "unknown"; break;
    }

    if (inst->capabilities & MEBA_POE_CTRL_EMBEDDED) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "PoE configuration: %s firmware, embedded controller, socket %s, %u ports, fd=%d",
              firmware, private_data->adapter_path, inst->port_poe_length, inst->adapter_fd);
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "PoE configuration: %s firmware, dedicated MCU, i2c %s addr 0x%02X, %u ports, fd=%d",
              firmware, private_data->adapter_path, private_data->i2c_addr, inst->port_poe_length,
              inst->adapter_fd);
    }
}

// Trace level for a repeated transport failure: detailed while the controller is believed to
// be alive, quiet once it has been reported as unreachable.
static meba_trace_level_t poe_adapter_failure_lvl(const meba_poe_ctrl_inst_t *const inst)
{
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    return private_data->adapter_unreachable ? MEBA_TRACE_LVL_DEBUG : MEBA_TRACE_LVL_WARNING;
}

// Function for reading data from the MicroSemi micro-controller.
// IN/OUT : Data - Pointer to where to put the read data
// IN     : Size - Number of bytes to read.
static mesa_rc pd_rd(const meba_poe_ctrl_inst_t *const inst, uint8_t *data, uint8_t size)
{
    char                  buf[size * 3 + 1];
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    memset(data, 0, size);
    int cnt = read(inst->adapter_fd, data, size);
    DEBUG(inst, MEBA_TRACE_LVL_NOISE, "%s: Read(%d/%d)  %s ", inst->adapter_name, size, cnt,
          print_as_hex_string(data, size, buf, sizeof(buf)));

    if (cnt == size) {
        poe_adapter_comm_ok(inst);
        return MESA_RC_OK;
    } else {
        // Reads share the transport with writes, so let them count towards the failure
        // streak. Reopening is left to pd_wr(): a read runs inside a retry loop, where
        // replacing the file descriptor under the caller would be surprising.
        private_data->adapter_consecutive_errors++;

        DEBUG(inst, poe_adapter_failure_lvl(inst), "RX error, requested=%d , actual =%d", size,
              cnt);
        return MESA_RC_ERROR;
    }
}

static mesa_rc pd_rd_ex(const meba_poe_ctrl_inst_t *const inst,
                        uint8_t                          *data,
                        uint8_t                           size,
                        uint32_t                          wait_before_reading)
{
    VTSS_MSLEEP(wait_before_reading); // Wait before reading
    return pd_rd(inst, data, size);
}

void check_reading_byte(uint8_t data, poe_driver_private_t *private_data)
{
    if (data == 0)
        private_data->i00_byte_counter++;
    else
        private_data->i00_byte_counter = 0;

    if (data == 0xFF)
        private_data->iFF_byte_counter++;
    else
        private_data->iFF_byte_counter = 0;
}

// declaration
static void meba_poe_io_reset(const meba_poe_ctrl_inst_t *const inst);

// Function for writing data from the MicroSemi micro-controller.
// IN  : Data - Pointer to data to write
//     : Size - Number of bytes to write.
// returns:
//  MESA_RC_OK    - i2c operation succeed
//  MESA_RC_ERROR - failed
static mesa_rc pd_wr(const meba_poe_ctrl_inst_t *const inst,
                     uint8_t                          *data,
                     char                              size,
                     char                             *data_description)
{
    char                  buf[size * 3 + 1];
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    // A previous failure left the transport closed. Reopening it here is what lets a
    // controller that comes back be picked up on one of the following polls, instead of
    // staying unreachable until the switch is restarted.
    if (inst->adapter_fd < 0) {
        if (poe_adapter_reopen(inst) < 0) {
            poe_adapter_unreachable(inst, "the transport is closed and cannot be reopened");
            return MESA_RC_ERROR;
        }

        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s: transport to PoE controller reopened",
              inst->adapter_name);
    }

    int cnt = poe_adapter_write(inst, data, size);
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s: %s Wrote(%d/%d) %s ", inst->adapter_name,
          data_description, size, cnt, print_as_hex_string(data, size, buf, sizeof(buf)));

    if (cnt == size) {
        poe_adapter_comm_ok(inst);
        return MESA_RC_OK;
    }

    // Write failed - capture errno before any other call clears it
    int write_errno = errno;
    private_data->status.global.i2c_tx_error_counter++;
    private_data->adapter_consecutive_errors++;

    DEBUG(inst, poe_adapter_failure_lvl(inst),
          "%s: %s write failed cnt=%d/%d errno=%d (%s) TxErrCnt=%u ConsecErr=%d/%d",
          inst->adapter_name, data_description, cnt, size, write_errno, strerror(write_errno),
          private_data->status.global.i2c_tx_error_counter,
          private_data->adapter_consecutive_errors, POE_ADAPTER_RECOVERY_THRESHOLD);

    if (private_data->adapter_consecutive_errors < POE_ADAPTER_RECOVERY_THRESHOLD) {
        return MESA_RC_ERROR;
    }

    DEBUG(inst, poe_adapter_failure_lvl(inst),
          "%s: %d consecutive transport errors reached - reopening the transport",
          inst->adapter_name, POE_ADAPTER_RECOVERY_THRESHOLD);

    private_data->adapter_consecutive_errors = 0; // reset before recovery attempt

    // Recover: reopen the transport, which unsticks a hung I2C bus or reconnects to the
    // controller process.
    int new_fd = poe_adapter_reopen(inst);
    if (new_fd < 0) {
        poe_adapter_unreachable(inst, "reopening the transport failed");
        return MESA_RC_ERROR;
    }

    // Retry the write once after recovery
    cnt = poe_adapter_write(inst, data, size);
    if (cnt == size) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s: %s write succeeded after reopening the transport",
              inst->adapter_name, data_description);
        poe_adapter_comm_ok(inst);
        return MESA_RC_OK;
    }

    // An embedded controller is reached through a process on this host, so there is no bus to
    // unstick and no MCU of ours to reset. Its process is supervised separately, and the
    // reconnect above is retried on the following polls.
    if (inst->capabilities & MEBA_POE_CTRL_EMBEDDED) {
        poe_adapter_unreachable(inst, "writing failed after reconnecting to the controller");
        return MESA_RC_ERROR;
    }

    // Stage 2: soft I2C recovery was not enough - perform a hardware GPIO reset.
    DEBUG(inst, poe_adapter_failure_lvl(inst),
          "%s: %s write still failed after I2C recovery cnt=%d/%d errno=%d (%s) - attempting PoE MCU GPIO reset",
          inst->adapter_name, data_description, cnt, size, errno, strerror(errno));

    meba_poe_io_reset(inst); // asserts reset GPIO, waits 5s, releases - MCU is now rebooting

    // Reopen the fd after the MCU has rebooted
    new_fd = poe_adapter_reopen(inst);
    if (new_fd < 0) {
        poe_adapter_unreachable(inst, "reopening the transport after the GPIO reset failed");
        return MESA_RC_ERROR;
    }

    cnt = poe_adapter_write(inst, data, size);
    if (cnt == size) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s: %s write succeeded after PoE MCU GPIO reset",
              inst->adapter_name, data_description);
        poe_adapter_comm_ok(inst);
        return MESA_RC_OK;
    }

    DEBUG(inst, poe_adapter_failure_lvl(inst),
          "%s: %s write failed even after GPIO reset cnt=%d/%d errno=%d (%s)", inst->adapter_name,
          data_description, cnt, size, errno, strerror(errno));
    poe_adapter_unreachable(inst, "writing failed even after the PoE MCU GPIO reset");
    return MESA_RC_ERROR;
}

// Function for reading data from the MicroSemi micro-controller.
// read amount of bytes and remove the leading zero bytes.
// IN/OUT : Data - Pointer to where to put the read data
// IN     : Size - Number of bytes to read.
mesa_rc pd69200_firm_update_rd(const meba_poe_ctrl_inst_t *const inst, uint8_t *data, char size)
{
    mesa_rc rc = MESA_RC_OK;
    int     loop_number = 0;
    do {
        rc = read(inst->adapter_fd, data, 1);

        if (rc == MESA_RC_ERROR) {
            DEBUG(inst, MEBA_TRACE_LVL_NOISE, "read error: %d", rc);
            return rc;
        }

        if (data[0] == 0) {
            VTSS_MSLEEP(5);
            DEBUG(inst, MEBA_TRACE_LVL_NOISE, "read again:%d", loop_number);
        }
        loop_number++;
    } while ((data[0] == 0) && (loop_number < 40));

    if (data[0] == 0)
        return rc;

    rc = read(inst->adapter_fd, &(data[1]), size - 1);

    if (rc == MESA_RC_ERROR) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "error2:%d", rc);
    }

    return rc;
}

static void meba_poe_pd_set_chipset(const meba_poe_ctrl_inst_t *const inst,
                                    meba_poe_chip_state_t             chip_state)
{
    meba_poe_status_t *current_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.global);

    current_status->chip_state = chip_state;
}

static meba_poe_chip_state_t meba_poe_pd_get_chipset(const meba_poe_ctrl_inst_t *const inst)
{
    if (inst == NULL || inst->private_data == NULL) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s: no poe chipset was found, chip_state=%d",
              __FUNCTION__, MEBA_POE_NO_CHIPSET_FOUND);
        return MEBA_POE_NO_CHIPSET_FOUND;
    }

    meba_poe_status_t *current_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.global);

    return current_status->chip_state;
}

// Something went wrong, we should do synchronization. We do not do as described
// in section 7 in the userguide. Instead we simply wait more than 10 sec.
// After 10 sec - the I2C buffer is flushed, and we do not
// have to do a reset of the PoE chip, which microSemi didn't like. We only do
// the wait once. The above suggestion from microsemi didn't work, so the
// workaround below is used instead.
static mesa_rc meba_poe_ctrl_pd_sync(const meba_poe_ctrl_inst_t *const inst)
{
    uint8_t buf[PD_BUFFER_SIZE];
    uint8_t timeout;
    char    charbuf[PD_BUFFER_SIZE * 4];

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Driver instance %s not found, chip_state=%d",
              inst->adapter_name, chip_state);
        return MESA_RC_OK;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Syncing driver instance: %s", inst->adapter_name);

    // Wait at least 10 sec in order to reset i2c system.
    // See Section 8.2 MASK Registers list in "PD69200
    // Serial Communication Protocol User Guide"
    VTSS_MSLEEP(10000);

    // Do dummy reads to insure that the i2c is in fact empty now.
    for (timeout = PD_BUFFER_SIZE * 2; timeout > 0; timeout--) {
        if (pd_rd(inst, buf, PD_BUFFER_SIZE) == MESA_RC_OK) {
            uint8_t zero_buf[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
            if (memcmp(zero_buf, buf, PD_BUFFER_SIZE) == 0) {
                // Empty I2C buffer in controller, just continue
                return MESA_RC_OK;
            }
        }
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "No sync found: %s",
              print_as_hex_string(buf, PD_BUFFER_SIZE, charbuf, sizeof(charbuf)));
        VTSS_MSLEEP(1000);
    }
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Did not find and Report or Telemetry Key");
    return MESA_RC_ERROR;
}

// The sequence number is also named ECHO in the user guide. Two consecutive
// messages must not contain the same sequunce number. See section 4.1 - ECHO
// in the user guide.
// In : reset_seq_num - Set to TRUE in order to reset the sequence number to 0.
static char get_seq_num(mesa_bool_t reset_seq_num)
{
    static uint8_t seq_num = 0;

    if (reset_seq_num) {
        seq_num = 0;
    } else if (seq_num >= (SEQ_NUM_DO_NOT_CHK - 1)) {
        seq_num = 0;
    } else {
        seq_num++;
    }

    return seq_num;
}

// Updates the check sum for the command. See section 4.1-CHECKSUM in the user
// guide In : buf - pointer to the I2C data
static void pd_update_check_sum(uint8_t *buf)
{
    int          buf_index = 0;
    unsigned int sum = 0;

    // Find the check for the data (skip the last 2 bytes - They are the check
    // sum bytes going to be replaced.
    for (buf_index = 0; buf_index < PD_BUFFER_SIZE - 2; buf_index++) {
        sum += buf[buf_index]; // Sum up the checksum
    }

    // Convert from integer to 2 bytes.
    buf[13] = (sum >> 8) & 0xFF;
    buf[14] = sum & 0xFF;
}

// Do the real I2C transmitting. Returns FALSE is the trasmit went wrong.
static mesa_bool_t is_tx_ok(const meba_poe_ctrl_inst_t *const inst,
                            uint8_t                          *buf,
                            char                             *data_description)
{
    buf[1] = get_seq_num(false);

    // Update the checksum
    pd_update_check_sum(buf);

    return MESA_RC_OK == pd_wr(inst, buf, PD_BUFFER_SIZE, data_description);
}

// Check if the check sum is correct. See Section 4.1 - CHECKSUM in the user
// guide In : buf - pointer to the I2C data
static mesa_bool_t pd_check_sum_ok(uint8_t *buf)
{
    uint16_t sum = 0;

    // -2 because the Sum bytes shall not be part of the checksum
    for (int i = 0; i < PD_BUFFER_SIZE - 2; ++i) {
        sum += buf[i]; // Sum up the checksum
    }

    // Do the check of the checksum
    return (buf[13] == ((sum >> 8) & 0xFF)) && (buf[14] == (sum & 0xFF));
}

// Report key - See section 4.6 in the user guide
// expected_seq_num - The expected sequence number for the report
// returnes:
//   true    - checksum and report OK
//   false   - checksum or report ERROR
static mesa_bool_t report_key_ok(const meba_poe_ctrl_inst_t *const inst,
                                 uint8_t                           expected_seq_num,
                                 uint8_t                          *buf)
{
    mesa_bool_t report_key_ok_v = true;

    // First make sure that the checksum is correct
    if (pd_check_sum_ok(&buf[0])) {
        uint16_t buf2_3 = (buf[2] << 8) + buf[3];

        if (buf[0] != REPORT_KEY) {
            report_key_ok_v = false;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, report key value error", __FUNCTION__);
        } else if (buf[2] == 0x00 && buf[3] == 0x00) {
            report_key_ok_v = true;
            // DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Command
            // received/correctly executed \n", __FUNCTION__);
        } else if (buf[2] == 0xFF && buf[3] == 0xFF && buf[4] == 0xFF && buf[5] == 0xFF) {
            report_key_ok_v = false;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Command Received/Wrong Checksum",
                  __FUNCTION__);
        } else if (buf2_3 >= 0x1 && buf2_3 <= 0x7FFF) {
            report_key_ok_v = false;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s Failed, Failed Execution/Conflict in Subject Bytes", __FUNCTION__);
            // S_I("PoE-Control: poe software module use unsupported
            // communication message");
        } else if (buf2_3 >= 0x8001 && buf2_3 <= 0x8FFF) {
            report_key_ok_v = false;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Failed Execution/Wrong Data Byte Value",
                  __FUNCTION__);
        } else if (buf[2] == 0xFF && buf[3] == 0xFF) {
            report_key_ok_v = false;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Failed Execution/Undefined Key Value",
                  __FUNCTION__);
        } else {
            report_key_ok_v = false;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Undefined reply code Key Value",
                  __FUNCTION__);
        }
    } else {
        report_key_ok_v = false;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Rx packet checksum error", __FUNCTION__);
    }

    return report_key_ok_v;
}

// Function that reads controller response ( reponds upon request ), and check
// the key and checksum. Returns:
//   MESA_RC_OK                    - rx message OK
//   MESA_RC_ERR_POE_COMM_PROT_ERR - checksum or KEY error
static mesa_rc get_controller_request_response(const meba_poe_ctrl_inst_t *const inst,
                                               uint8_t                          *buf_rx,
                                               uint8_t                          *buf_tx)
{
    // Check checksum
    if (!pd_check_sum_ok(buf_rx)) {
        char dbg_txt[PD_BUFFER_SIZE * 4];
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s Failed, Invalid checksum: %s", __FUNCTION__,
              print_as_hex_string(buf_rx, PD_BUFFER_SIZE, dbg_txt, sizeof(dbg_txt)));
        return MESA_RC_ERR_POE_COMM_PROT_ERR;
    }

    if (buf_rx[0] != TELEMETRY_KEY) {
        char dbg_txt[PD_BUFFER_SIZE * 4];
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s Failed, Invalid key (%d), TX: %s ,Rx: %s",
              __FUNCTION__, buf_rx[0],
              print_as_hex_string(buf_tx, PD_BUFFER_SIZE, dbg_txt, sizeof(dbg_txt)),
              print_as_hex_string(buf_rx, PD_BUFFER_SIZE, dbg_txt, sizeof(dbg_txt)));
        return MESA_RC_ERR_POE_COMM_PROT_ERR;
    }

    return MESA_RC_OK;
}

//---------------------------------------------------------------------
//   description: Transmit the command,
//                 in case operation failed - clear the buffer
//   return: MESA_RC_OK
//           MESA_RC_ERROR
//--------------------------------------------------------------------
static mesa_rc pd_tx(const meba_poe_ctrl_inst_t *const inst,
                     uint8_t                          *buf_tx,
                     char                             *data_description)
{
    mesa_rc rc = MESA_RC_ERROR;

    // write i2c data
    if (!is_tx_ok(inst, buf_tx, data_description)) {
        uint8_t bRxMsg[PD_BUFFER_SIZE];
        // Read the 15 to clear i2c rx buffer
        MESA_RC(pd_rd(inst, bRxMsg, PD_BUFFER_SIZE));

        return MESA_RC_ERROR;
    }

    return rc;
}

//------------------------------------------------------------------------------
// description: Transmit the command - and read telemetr/reply (byte after
// *byte...) if no legal 15bytes command found - buffer with be empty at the end
// of function.
//
//  input :
//   bI2C_Address    - device I2C address
//   U8 byEcho       - messgae Echo
//
//  output:
//   byArrRxBuffer[] - pointer to recieve data byte array
//   *pePOE_BOOL_Is_system_status - parameter to inform calling function if
//                                  special system status (with echo 255) message was detected
// return:
//  MESA_RC_OK - operation succeed
//  MESA_RC_ERR_POE_RX_BUF_EMPTY - rx buffer empty
//  MESA_RC_ERROR - i2c device error
//  MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED - poe firmware update needed
//  MESA_RC_ERR_POE_COMM_PROT_ERR - communication protocol error (checksum or key)
//------------------------------------------------------------------------------
static mesa_rc pd_tx_rx(const meba_poe_ctrl_inst_t *const inst,
                        const char                       *file,
                        int                               line,
                        uint8_t                          *buf_rx,
                        char                             *data_description)
{
    uint8_t buf_tx[PD_BUFFER_SIZE] = {0};
    memcpy(buf_tx, buf_rx, PD_BUFFER_SIZE);
    mesa_rc rc1 = MESA_RC_ERROR, rc2 = MESA_RC_ERROR;

    // write i2c data
    if (!is_tx_ok(inst, buf_tx, data_description)) {
        uint8_t bRxMsg[PD_BUFFER_SIZE];

        // Read the 15 to clear i2c rx buffer
        MESA_RC(pd_rd_ex(inst, bRxMsg, PD_BUFFER_SIZE, I2C_OPERATION_DELAY_MS));

        return MESA_RC_ERROR;
    }

    if (strcmp(data_description, "RESTORE_FACTORY_DEFAULT") == 0) {
        VTSS_MSLEEP(50); // Wait 100ms (4.1.2 note 1)
    }

    mesa_bool_t        ePOE_BOOL_Is_system_status = false;
    bt_system_status_t tBT_System_Status;

    memset(buf_rx, 0, PD_BUFFER_SIZE);
    rc1 = get_15_bytes_comm_protocol_reply(inst, buf_rx, buf_tx[1], &ePOE_BOOL_Is_system_status,
                                           &tBT_System_Status);

    // Do the I2C transmission and check report key.
    if (rc1 == MESA_RC_OK) {
        // Section 4.6 in PD69200/G user guide - check report in case of command
        // or program
        if ((buf_tx[0] == COMMAND_KEY || buf_tx[0] == PROGRAM_KEY)) {
            if (report_key_ok(inst, buf_tx[1], buf_rx)) {
                rc2 = MESA_RC_OK;
            } else {
                DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s called from %s(%d) failed", __FUNCTION__,
                      file, line);
            }
        } else if (buf_tx[0] == REQUEST_KEY) {
            rc2 = get_controller_request_response(inst, buf_rx, buf_tx);
        }
    } else {
        char dbg_txt[sizeof(buf_tx) * 4];
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s called from %s(%d), Invalid response: %s",
              __FUNCTION__, file, line,
              print_as_hex_string(buf_rx, PD_BUFFER_SIZE, dbg_txt, sizeof(dbg_txt)));
    }

    return rc2;
}

// Get serial number
mesa_rc pd_gen6_bt_get_serial_number(const meba_poe_ctrl_inst_t *const inst,
                                     meba_poe_serial_number_t         *ptSN)
{
    // Send request to get serial number
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, PRDCTINFO_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    // T_DG(VTSS_TRACE_POEBT_GRP_CUSTOM, "pd_gen6_bt_get_serial_number");
    char *fname = "GET SERIAL NUMBER";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    ptSN->NumOfCh_HC08_Sprt = buf[2];
    ptSN->SubContractor = buf[3];
    ptSN->Year = buf[4];
    ptSN->Week = buf[5];
    ptSN->PN = ((uint16_t)buf[6] << 8) | (uint16_t)buf[7];
    ptSN->UN = ((uint32_t)buf[8] << 16) | ((uint32_t)buf[9] << 8) | (uint32_t)buf[10];

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] CH=%d ,Year=%d ,Week=%d ,PN=%d ,UN=%d", fname,
          ptSN->NumOfCh_HC08_Sprt, ptSN->Year, ptSN->Week, ptSN->PN, ptSN->UN);

    return MESA_RC_OK;
}

mesa_rc meba_poe_pd_get_individual_mask(const meba_poe_ctrl_inst_t *const inst,
                                        uint8_t                           mask_key_number,
                                        uint8_t                          *indv_mask_value,
                                        char                             *indv_desc)
{
    // Send request to get status
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY,     DUMMY_SEQ_NUM, GLOBAL_KEY, INDIV_MASK_KEY,
                                   mask_key_number, DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,      DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,      DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET INDIVIDUAL MASK";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));
    *indv_mask_value = buf[2];

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] %s ,mask_key_number=0x%X ,indv_mask_value=%d", fname,
          indv_desc, mask_key_number, *indv_mask_value);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_set_individual_mask(const meba_poe_ctrl_inst_t *const inst,
                                               uint8_t                           mask,
                                               uint8_t                           val)
{
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, INDIV_MASK_KEY,
                                   mask,        val,           DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "SET INDIVIDUAL MASK";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname))

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] setting mask=0x%X ,val=%d", fname, mask, val);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_prebt_get_pm_method(const meba_poe_ctrl_inst_t *const inst,
                                                    uint8_t                          *pm1,
                                                    uint8_t                          *pm2,
                                                    uint8_t                          *pm3)
{
    uint8_t buf[PD_BUFFER_SIZE] = {
        REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, SUPPLY_KEY, PREBT_POWER_MANAGE_MODE_KEY,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "GET PM METHOD";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *pm1 = buf[2];
    *pm2 = buf[3];
    *pm3 = buf[4];

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] pm1=%d ,pm2=%d ,pm3=%d", fname, *pm1, *pm2, *pm3);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_prebt_set_pm_method(const meba_poe_ctrl_inst_t *const inst,
                                                    uint8_t                           pm1,
                                                    uint8_t                           pm2,
                                                    uint8_t                           pm3)
{
    uint8_t buf[PD_BUFFER_SIZE] = {
        COMMAND_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, SUPPLY_KEY, PREBT_POWER_MANAGE_MODE_KEY,
        pm1,         pm2,           pm3,        DUMMY_BYTE, DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "SET PM METHOD";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname))

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] pm1=%d ,pm2=%d ,pm3=%d", fname, pm1, pm2, pm3);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_set_power_banks(const meba_poe_ctrl_inst_t *const inst,
                                           uint8_t                           bank,
                                           uint16_t                          power_limit_w,
                                           uint16_t max_shutdown_voltage_dv,
                                           uint16_t min_shutdown_voltage_dv,
                                           uint8_t  guard_band)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY,
                                   DUMMY_SEQ_NUM,
                                   GLOBAL_KEY,
                                   SUPPLY_KEY,
                                   POWER_BUDGET_KEY,
                                   bank,
                                   power_limit_w >> 8 & 0xFF,
                                   power_limit_w & 0xFF,
                                   max_shutdown_voltage_dv >> 8 & 0xFF,
                                   max_shutdown_voltage_dv & 0xFF,
                                   min_shutdown_voltage_dv >> 8 & 0xFF,
                                   min_shutdown_voltage_dv & 0xFF,
                                   guard_band,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE};

    char *fname = "SET POWER BANKS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] bank=%d ,power_limit_w=%u ,max_shutdown_voltage_dv=%u ,min_shutdown_voltage_dv=%u ,guard_band=%d",
          fname, bank, power_limit_w, max_shutdown_voltage_dv, min_shutdown_voltage_dv, guard_band);

    return MESA_RC_OK;
}

// Section 4.7.7
static mesa_rc pd_get_power_supply_parameters(const meba_poe_ctrl_inst_t *const inst,
                                              uint16_t                         *power_consumption_w,
                                              uint16_t *max_shutdown_voltage_dv,
                                              uint16_t *min_shutdown_voltage_dv,
                                              uint8_t  *guard_band,
                                              uint8_t  *bank,
                                              uint16_t *power_limit_w)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, SUPPLY_KEY, MAIN_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "GET POWER SUPPLY PARAMETERS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *power_consumption_w = (buf[2] << 8) + buf[3];
    *max_shutdown_voltage_dv = (buf[4] << 8) + buf[5];
    *min_shutdown_voltage_dv = (buf[6] << 8) + buf[7];
    *guard_band = buf[8];
    *bank = buf[9];
    *power_limit_w = (buf[10] << 8) + buf[11];

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] pwr_consumption=%u[w] ,max_shutdown_voltage_dv=%u ,min_shutdown_voltage_dv=%u ,guard_band=%d ,bank=%d ,power_limit_w=%u",
          fname, *power_consumption_w, *max_shutdown_voltage_dv, *min_shutdown_voltage_dv,
          *guard_band, *bank, *power_limit_w);
    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_prebt_get_port_power_limit(const meba_poe_ctrl_inst_t *const inst,
                                                           uint8_t   channel,
                                                           uint16_t *ppl,
                                                           uint16_t *tppl)
{
    // Transmit the command

    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, SUPPLY_KEY, channel,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "GET PORT POWER LIMIT";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *ppl = (buf[2] << 8) + buf[3];
    *tppl = (buf[4] << 8) + buf[5];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "[%s] CH=%d ,ppl=%u ,tppl=%u", fname, channel, *ppl, *tppl);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_prebt_set_enable_disable_channels(const meba_poe_ctrl_inst_t
                                                                      *const inst,
                                                                  uint8_t    channel,
                                                                  uint8_t    enabled,
                                                                  uint8_t    disable_legacy_support,
                                                                  uint8_t    port_type)
{

    // Bit0: This bit enables or disables the channel: '0' - Disable; '1'
    // (default) ? Enable. Bit1: This bit disables cap support per channel: When
    // this bit is set to '0' cap support enabled (default) Set high nibble to
    // 0xF will configure all features, according to the corresponding value in
    // the command nibble

    uint8_t cmd = enabled + (disable_legacy_support << 1) + 0xF0;

    uint8_t buf[PD_BUFFER_SIZE] = {
        COMMAND_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PREBT_ENABLE_DISABLE_KEY,
        channel,     cmd,           port_type,   DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "SET ENABLE DISABLE CHANNELS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] CH=%d ,cmd=0x%X ,port_type=%d", fname, channel, cmd,
          port_type);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_prebt_set_port_priority(const meba_poe_ctrl_inst_t *const inst,
                                                        uint8_t                           channel,
                                                        uint8_t                           priority)
{
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PRIORITY_KEY,
                                   channel,     priority,      DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "SET PORT PRIORITY";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] CH=%d ,priority=%d", fname, channel, priority);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_prebt_set_port_layer2_lldp_pd_data(const meba_poe_ctrl_inst_t
                                                                       *const             inst,
                                                                   meba_poe_port_handle_t channel,
                                                                   uint8_t  layer2_pd_type,
                                                                   uint16_t requested_power_dw,
                                                                   uint16_t allocated_power_dw,
                                                                   uint8_t  cable_len,
                                                                   uint8_t  execute_lldp)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY,
                                   DUMMY_SEQ_NUM,
                                   CHANNEL_KEY,
                                   PREBT_LAYER2_LLDP_PD_KEY,
                                   channel,
                                   layer2_pd_type,
                                   (uint8_t)((requested_power_dw >> 8) & 0xFF),
                                   (uint8_t)(requested_power_dw & 0xFF),
                                   (uint8_t)((allocated_power_dw >> 8) & 0xFF),
                                   (uint8_t)(allocated_power_dw & 0xFF),
                                   cable_len,
                                   execute_lldp,
                                   DUMMY_BYTE};

    char *fname = "SET PORT LAYER2 LLDP PD DATA";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] CH=%d ,layer2_pd_type=%d ,requested_power_dw=%u ,allocated_power_dw=%u ,cable_len=%d ,execute_lldp=%d",
          fname, channel, layer2_pd_type, requested_power_dw, allocated_power_dw, cable_len,
          execute_lldp);

    return MESA_RC_OK;
}

typedef struct {
    uint16_t pse_allocated_power_dw;
    uint16_t pd_requested_power_dw;
    uint8_t  pse_power_type;
    uint8_t  power_class;
    uint8_t  pse_power_pair;
    uint8_t  mdi_power_status;
    uint8_t  cable_len;
    uint8_t  power_reserve_mode_active;
    uint8_t  layer2_request_pending;
    uint8_t  port_delivering_power_type;
    uint16_t port_power_consumption;
} prebt_port_lldp_pse_data_t;

// Get Port Layer2 LLDP PSE Data
static mesa_rc meba_poe_pd69200_prebt_get_port_layer2_lldp_pse_data(const meba_poe_ctrl_inst_t
                                                                        *const             inst,
                                                                    meba_poe_port_handle_t channel,
                                                                    prebt_port_lldp_pse_data_t
                                                                        *ptPse_data)
{
    // Transmit the command

    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PREBT_LLDP_PSE_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET PORT LAYER2 LLDP PSE DATA";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    ptPse_data->pse_allocated_power_dw = (buf[2] << 8) + buf[3];
    ptPse_data->pd_requested_power_dw = (buf[4] << 8) + buf[5];
    ptPse_data->pse_power_type = buf[6];
    ptPse_data->power_class = buf[7];
    ptPse_data->pse_power_pair = buf[8];
    ptPse_data->mdi_power_status = buf[9];
    ptPse_data->cable_len = buf[10];
    uint16_t power_indicator = (buf[11] << 8) + buf[12];

    ptPse_data->power_reserve_mode_active =
        (power_indicator >> 15) & 1; // Bit 15 - Power reserve mode active
    ptPse_data->layer2_request_pending =
        (power_indicator >> 14) & 1; // Bit 14 - Layer2 request Pending, 0= The layer 2 request was
                                     // executed, 1= The layer 2 request is in process
    ptPse_data->port_delivering_power_type =
        (power_indicator >> 12) & 3; // Bits 12-13 - port delivering power type
    ptPse_data->port_power_consumption = power_indicator & 0xFFF; // Port Power Consumption

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d ,pse allocated pwr=%u ,pd requested pwr=%u ,pse pwr type=%d ,pwr class=%d ,pse pwr pair=%d ,mdi pwr status=%d ,cable len=%d ,pwr reserve=%d ,l2 req pend=%d ,del pwr type=%d ,pwr cons=%u",
          fname, channel, ptPse_data->pse_allocated_power_dw, ptPse_data->pd_requested_power_dw,
          ptPse_data->pse_power_type, ptPse_data->power_class, ptPse_data->pse_power_pair,
          ptPse_data->mdi_power_status, ptPse_data->cable_len,
          ptPse_data->power_reserve_mode_active, ptPse_data->layer2_request_pending,
          ptPse_data->port_delivering_power_type, ptPse_data->port_power_consumption);

    return MESA_RC_OK;
}

typedef struct {
    uint8_t enable;
    uint8_t port_status;
    uint8_t force_power_enable;
    uint8_t latch;
    uint8_t class_num;
    uint8_t af_at_poh;
    uint8_t four_pair_enable;
} prebt_single_port_status_t;

typedef struct {
    uint8_t hw_version;
    uint8_t product_number;

    uint8_t sw_version_H;
    uint8_t sw_version_L;

    uint8_t  param_number;
    uint8_t  build_L;
    uint8_t  build_H;
    uint16_t internal_sw_number;
    uint16_t boot_version;

    // uint16_t build;
} software_version_t;

static mesa_rc meba_poe_pd69200_prebt_get_single_port_status(const meba_poe_ctrl_inst_t *const inst,
                                                             uint8_t channel,
                                                             prebt_single_port_status_t
                                                                 *pPrebt_single_port_status)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PREBT_PORT_STATUS_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET SINGLE PORT STATUS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    pPrebt_single_port_status->enable = buf[2] & 1;
    pPrebt_single_port_status->port_status = buf[3];
    pPrebt_single_port_status->force_power_enable = buf[4];
    pPrebt_single_port_status->latch = buf[5];
    pPrebt_single_port_status->class_num = buf[6];
    pPrebt_single_port_status->af_at_poh = buf[10];
    pPrebt_single_port_status->four_pair_enable = buf[11];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d ,enable=%d ,port status=%d ,force pwr enable=%d ,latch=%d ,class=%d ,af_at_poh=%d ,4pair enable=%d",
          fname, channel, pPrebt_single_port_status->enable, pPrebt_single_port_status->port_status,
          pPrebt_single_port_status->force_power_enable, pPrebt_single_port_status->latch,
          pPrebt_single_port_status->class_num, pPrebt_single_port_status->af_at_poh,
          pPrebt_single_port_status->four_pair_enable);

    return MESA_RC_OK;
}

typedef struct {
    uint32_t defined_port_config;
    uint32_t actual_port_config;
    uint32_t port_status;
    uint32_t class_num;
    uint32_t udl_count;
    uint32_t ovl_count;
    uint32_t sc_count;
    uint32_t invalid_signature_count;
    uint32_t power_denied_count;
} prebt_extended_port_status_t;

static mesa_rc meba_poe_pd69200_prebt_get_extended_port_status(const meba_poe_ctrl_inst_t
                                                                   *const inst,
                                                               uint8_t    channel,
                                                               prebt_extended_port_status_t
                                                                   *pPrebt_extended_port_status)
{
    uint8_t buf[PD_BUFFER_SIZE] = {
        REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PREBT_NEW_PORT_STATUS_KEY,
        channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET EXTENDED PORT STATUS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    pPrebt_extended_port_status->defined_port_config = buf[2];
    pPrebt_extended_port_status->actual_port_config = buf[3];
    pPrebt_extended_port_status->port_status = buf[4];
    pPrebt_extended_port_status->class_num = buf[5];
    pPrebt_extended_port_status->udl_count = buf[6];
    pPrebt_extended_port_status->ovl_count = buf[7];
    pPrebt_extended_port_status->sc_count = buf[8];
    pPrebt_extended_port_status->invalid_signature_count = buf[9];
    pPrebt_extended_port_status->power_denied_count = buf[10];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d, defined_port_config=%d, actual_port_config=%d, port_status=%d, class=%d, udl_count=%d, ovl_count=%d, sc_count=%d, invalid_signature_count=%d, power_denied_count=%d",
          fname, channel, pPrebt_extended_port_status->defined_port_config,
          pPrebt_extended_port_status->actual_port_config, pPrebt_extended_port_status->port_status,
          pPrebt_extended_port_status->class_num, pPrebt_extended_port_status->udl_count,
          pPrebt_extended_port_status->ovl_count, pPrebt_extended_port_status->sc_count,
          pPrebt_extended_port_status->invalid_signature_count,
          pPrebt_extended_port_status->power_denied_count);

    return MESA_RC_OK;
}

mesa_rc meba_poe_pd69200_prebt_get_power_supply_measurements(const meba_poe_ctrl_inst_t *const inst,
                                                             uint16_t *vmain_voltage_dv,
                                                             uint16_t *imain_current_ma)
{
    // Send request to get status
    uint8_t buf[PD_BUFFER_SIZE] = {
        REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, SUPPLY_KEY, PREBT_MEASUREMENTS_KEY,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "GET_POWER_SUPPLY_MEASUREMENTS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *vmain_voltage_dv = (buf[2] << 8) + buf[3];
    *imain_current_ma = (buf[7] << 8) + buf[8];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "[%s] vmain_voltage_dv=%u ,imain_current_ma=%u [W]", fname,
          *vmain_voltage_dv, *imain_current_ma);

    return MESA_RC_OK;
}

mesa_rc meba_poe_pd69200_get_total_power(const meba_poe_ctrl_inst_t *const inst,
                                         mesa_bool_t                       is_bt_command,
                                         uint16_t                         *power_consumption_w,
                                         uint16_t                         *calculated_power_w,
                                         uint16_t                         *available_power_w,
                                         uint16_t                         *power_limit_w,
                                         uint8_t                          *power_bank,
                                         uint16_t                         *vmain_voltage_dv)
{
    // Send request to get status
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY,     DUMMY_SEQ_NUM, GLOBAL_KEY, SUPPLY_KEY,
                                   TOTAL_POWER_KEY, DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,      DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,      DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET TOTAL PWR";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *power_consumption_w = (buf[2] << 8) + buf[3];
    *calculated_power_w = (buf[4] << 8) + buf[5];
    *available_power_w = (buf[6] << 8) + buf[7];
    *power_limit_w = (buf[8] << 8) + buf[9];
    *power_bank = buf[10];

    if (is_bt_command) {
        *vmain_voltage_dv = (buf[11] << 8) + buf[12];
    }

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] power_consumption_w=%u ,calculated_power=%u [W] ,available_power=%u [W] ,power_limit_w=%u ,power_bank=%d ,vmain_voltage=%u [dV]",
          fname, *power_consumption_w, *calculated_power_w, *available_power_w, *power_limit_w,
          *power_bank, *vmain_voltage_dv);

    return MESA_RC_OK;
}

mesa_rc meba_poe_pd69200_prebt_get_port_4Pair_Port_Parameters(const meba_poe_ctrl_inst_t *const inst,
                                                              uint8_t  channel,
                                                              uint8_t *port_type_prebt_af_at_poh)
{
    // Send request to get status
    uint8_t buf[PD_BUFFER_SIZE] = {
        REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PREBT_PortFullInit4Pair_KEY,
        channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET PORT 4PAIR_PORT_PARAMS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *port_type_prebt_af_at_poh = buf[6];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "[%s] CH=%d ,port_type_prebt_af_at_poh=%d", fname, channel,
          *port_type_prebt_af_at_poh);

    return MESA_RC_OK;
}

mesa_rc meba_poe_pd69200_prebt_get_port_measurements(const meba_poe_ctrl_inst_t *const inst,
                                                     uint8_t                           channel,
                                                     uint16_t                         *main_voltage,
                                                     uint16_t *calculated_current,
                                                     uint16_t *port_power_consumption,
                                                     uint16_t *port_voltage)
{

    // Send request to get status
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, PREBT_PARAMZ_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET PORT MEASUREMENTS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *main_voltage = (buf[2] << 8) + buf[3];
    *calculated_current = (buf[4] << 8) + buf[5];
    *port_power_consumption = (buf[6] << 8) + buf[7];
    *port_voltage = (buf[9] << 8) + buf[10];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d ,main voltage=%u ,calc current=%u ,port pwr consumption=%u ,port voltage=%u",
          fname, channel, *main_voltage, *calculated_current, *port_power_consumption,
          *port_voltage);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_ctrl_pd_reset_command(const meba_poe_ctrl_inst_t *const inst)
{
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, RESET_KEY,  0x00,
                                   RESET_KEY,   0x00,          RESET_KEY,  DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "RESET COMMAND";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s]", fname);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_ctrl_pd_save_command(const meba_poe_ctrl_inst_t *const inst)
{
    uint8_t buf[PD_BUFFER_SIZE] = {PROGRAM_KEY, DUMMY_SEQ_NUM, E2_KEY,     SAVE_CONFIG_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    if (inst->capabilities & MEBA_POE_CTRL_EMBEDDED) {
        return MESA_RC_OK;
    }
    char *fname = "SAVE COMMAND";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s]", fname);

    return MESA_RC_OK;
}

/*
static
mesa_rc meba_poe_pd69200_get_temporary_matrix(
    const meba_poe_ctrl_inst_t* const inst,
    meba_poe_port_handle_t      handle,
    uint8_t* phys_numb_a,
    uint8_t* phys_numb_b)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {
        REQUEST_KEY,
        DUMMY_SEQ_NUM,
        CHANNEL_KEY,
        TMP_MATRIX_KEY,
        handle,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE,
        DUMMY_BYTE
    };

    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *phys_numb_a = buf[2];
    *phys_numb_b = buf[3];

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[GET TEMPORARY MATRIX] CH=%d ,phys numb
a=%d ,phys_numb_b=%d", handle, *phys_numb_a, *phys_numb_b);


    return MESA_RC_OK;
}
*/

static mesa_rc meba_poe_pd_get_active_matrix(const meba_poe_ctrl_inst_t *const inst,
                                             meba_poe_port_handle_t            handle,
                                             uint8_t                          *phys_numb_a,
                                             uint8_t                          *phys_numb_b)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, CHANNEL_MATRIX_KEY,
                                   handle,      DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET ACTIVE MATRIX";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *phys_numb_a = buf[2];
    *phys_numb_b = buf[3];

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] CH=%d ,phys#_a=%d ,phys#_b=%d", fname, handle,
          *phys_numb_a, *phys_numb_b);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_set_temporary_matrix(const meba_poe_ctrl_inst_t *const inst,
                                                meba_poe_port_handle_t            handle,
                                                uint8_t                           phys_numb_a,
                                                uint8_t                           phys_numb_b)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, TMP_MATRIX_KEY,
                                   handle,      phys_numb_a,   phys_numb_b, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "SET TEMPORARY MATRIX";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s] CH=%d ,phys#_a=%d ,phys#_b=%d", fname, handle,
          phys_numb_a, phys_numb_b);

    return MESA_RC_OK;
}

// Apply the port mapping
static mesa_rc pd_program_global_matrix(const meba_poe_ctrl_inst_t *const inst)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {
        COMMAND_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, TMP_MATRIX_KEY, DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,     DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "PROGRAM GLOBAL MATRIX";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "[%s]", fname);

    return MESA_RC_OK;
}

//-------------------------------------------------------------------
// description: analyze BT Gen 6 system status info.
//
// input : uint8_t *buf
// output:
// return:
//   MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED - poe firmware update needed
//   MESA_RC_ERROR  - i2c device error
//   MESA_RC_OK     - operation succeed
//-------------------------------------------------------------------
mesa_rc check_for_poe_BT_gen6_firmware_errors(const meba_poe_ctrl_inst_t *const inst,
                                              uint8_t                          *buf,
                                              telemetry_bt_gen6_boot_up_error_e
                                                  *peTelemetry_bt_gen6_boot_up_error)
{
    char boot_up_error_1 = buf[2];
    // char cpu_status2_error_codes = buf[3];
    // char factory_default         = buf[4];
    char boot_up_error_2 = buf[5];
    // char ram_private_label       = buf[6];
    // char nvm_private_label       = buf[7];
    // char found_devices           = buf[8];
    // char event_exist             = buf[12];

    *peTelemetry_bt_gen6_boot_up_error = eBoot_bt_gen6__Unknown_error;

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "%s: [0]=0x%X ,[1]=0x%X ,[2]=0x%X ,[3]=0x%X ,[4]=0x%X ,[5]=0x%X ,[6]=0x%X ,[7]=0x%X ,[8]=0x%X ,[9]=0x%X ,[10]=0x%X ,[11]=0x%X ,[12]=0x%X",
          __FUNCTION__, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], buf[8],
          buf[9], buf[10], buf[11], buf[12]);

    // Telemetry at Boot Up Error
    if ((boot_up_error_1 != 0) || (boot_up_error_2 != 0)) {
        char err_code = buf[5];
        char err_info1 = buf[6];
        char err_info2 = buf[7];
        char download_type = buf[8];

        if ((err_code == 0x4E) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
            (download_type == 0x4E)) {
            *peTelemetry_bt_gen6_boot_up_error =
                eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69200;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s: Application CRC error Download is required for PD69200", __FUNCTION__);
        } else if ((err_code == 0x4E) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
                   (download_type == 0x33)) {
            *peTelemetry_bt_gen6_boot_up_error =
                eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69210_PD69220;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s: Application CRC error Download is required for PD69210_PD69220",
                  __FUNCTION__);
        } else if ((err_code == 0x02) && (err_info1 == 0x33) && (err_info2 == 0x2C) &&
                   (download_type == 0x33)) {
            *peTelemetry_bt_gen6_boot_up_error =
                eBoot_bt_gen6__hw_error_from_Boot_try_to_program_a_PD69200_firmware_into_PD69210_PD69220_device;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s: HW error from Boot Try to program a PD69200 firmware into PD69210_PD69220 device",
                  __FUNCTION__);
        } else if ((err_code == 0x02) && (err_info1 == 0x2C) && (err_info2 == 0x33) &&
                   (download_type == 0x4E)) {
            *peTelemetry_bt_gen6_boot_up_error =
                eBoot_bt_gen6__hW_error_from_Boot_try_to_program_a_PD69210_PD69220_firmware_into_PD69200_device;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s: HW error from Boot Try to program a PD69210_PD69220 firmware into PD69200 device",
                  __FUNCTION__);
        } else if ((err_code == 0x03) && (err_info1 == 0x40) && (err_info2 == 0x41) &&
                   (download_type == 0x4E)) {
            *peTelemetry_bt_gen6_boot_up_error =
                eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69220_firmware_into_PD69210_device;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s: Sys Type error from APP Try to program a PD69220 firmware into PD69210 device",
                  __FUNCTION__);
        } else if ((err_code == 0x03) && (err_info1 == 0x41) && (err_info2 == 0x40) &&
                   (download_type == 0x4E)) {
            *peTelemetry_bt_gen6_boot_up_error =
                eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69210_firmware_into_PD69220_device;
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s: Sys Type error from APP Try to program a PD69210 firmware into PD69220 device",
                  __FUNCTION__);
        } else {
            *peTelemetry_bt_gen6_boot_up_error = eBoot_bt_gen6__Unknown_error;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: unknown boot error", __FUNCTION__);
        }

        return MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: Telemetry at Boot Up OK", __FUNCTION__);

    //  if ((cpu_status2_error_codes != 0)) {
    //	DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: cpu error=%d", __FUNCTION__, cpu_status2_error_codes);
    //	return MESA_RC_ERROR;
    //  }

    // if we are here we have valid message

    return MESA_RC_OK;
}

//-----------------------------------------------------------------------
// description: analyze BT Gen7 system status info.
// input :   uint8_t *buf
// output:
// return:
//   MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED - poe firmware update needed
//   MESA_RC_ERROR - values error
//   MESA_RC_OK - operation succeed
//-----------------------------------------------------------------------
mesa_rc check_for_poe_BT_Gen7_firmware_errors(const meba_poe_ctrl_inst_t *const inst,
                                              uint8_t                          *buf,
                                              bt_system_status_t               *ptBT_System_Status)
{
    uint8_t cpu_status1 = buf[2];
    uint8_t err_code = buf[5];
    uint8_t err_info1 = buf[6];
    uint8_t err_info2 = buf[7];
    uint8_t download_type = buf[8];

    ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_unknown_error_value;

    // that is was returned after reset when app is up and OK
    if ((buf[2] == 0) && (buf[3] == 0) && (buf[4] == 0) && (buf[5] == 0) && (buf[6] == 0) &&
        (buf[7] == 0xFF) && (buf[8] == 0) && (buf[9] == 0) && (buf[10] == 0x4E) && (buf[11] == 0) &&
        (buf[12] == 0) && (buf[13] == 0x02) && (buf[14] == 0x9D)) {
        return MESA_RC_OK;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "%s: [0]=0x%X ,[1]=0x%X ,[2]=0x%X ,[3]=0x%X ,[4]=0x%X ,[5]=0x%X ,[6]=0x%X ,[7]=0x%X ,[8]=0x%X ,[9]=0x%X ,[10]=0x%X ,[11]=0x%X ,[12]=0x%X",
          __FUNCTION__, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], buf[8],
          buf[9], buf[10], buf[11], buf[12]);

    if (cpu_status1 == 0) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: APP", __FUNCTION__);
        ptBT_System_Status->is_boot_mode = FALSE;
    } else if (cpu_status1 == 1) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: BOOT", __FUNCTION__);
        ptBT_System_Status->is_boot_mode = TRUE;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: CPU status value error=%d", __FUNCTION__,
              cpu_status1);
        return MESA_RC_ERROR;
    }

    uint8_t PD210_DN_TYPE = 0x10;
    uint8_t PD210_PROD_NUM = 0x77;

    // Telemetry at Boot Up Error
    if (err_code == 0) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: Telemetry at Boot Up OK", __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_0_no_error;
        return MESA_RC_OK;
    } else if ((err_code == 0x1) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_1__Download_was_requested",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_1__Download_was_requested;
    } else if ((err_code == 0x2) && (err_info1 == PD210_DN_TYPE) && (err_info2 != PD210_DN_TYPE) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "%s: eBoot_bt_gen7_error_2__Boot_Hardware_Type_in_the_Boot_Header", __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error =
            eBoot_bt_gen7_error_2__Boot_Hardware_Type_in_the_Boot_Header;
    } else if ((err_code == 0x3) && (err_info1 == PD210_PROD_NUM) &&
               (err_info2 != PD210_PROD_NUM) && (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "%s: eBoot_bt_gen7_error_3__Boot_App_Matching_Number_in_the_Boot_Header",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error =
            eBoot_bt_gen7_error_3__Boot_App_Matching_Number_in_the_Boot_Header;
    } else if ((err_code == 0x4) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_4__Boot_delay_after_reset",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_4__Boot_delay_after_reset;
    } else if ((err_code == 0x5) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_5__Boot_During_Erase",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_5__Boot_During_Erase;
    } else if ((err_code == 0x6) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_6__Boot_During_Download",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_6__Boot_During_Download;
    } else if ((err_code == 0x7) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_7__NVM_Erase_Error",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_7__NVM_Erase_Error;
    } else if ((err_code == 0x8) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_8__NVM_Program_Error",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_8__NVM_Program_Error;
    } else if ((err_code == 0x9) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_9__Wrong_NVM_User_Row_Value",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error =
            eBoot_bt_gen7_error_9__Wrong_NVM_User_Row_Value;
    } else if ((err_code == 0x4E) && (err_info1 == 0x4E) && (err_info2 == 0x4E) &&
               (download_type == PD210_DN_TYPE)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_error_10__Application_CRC_error",
              __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_error_10__Application_CRC_error;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: eBoot_bt_gen7_unknown_error_value", __FUNCTION__);
        ptBT_System_Status->eGen7_bt_boot_up_error = eBoot_bt_gen7_unknown_error_value;
        // return MESA_RC_ERROR;
    }

    return MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED;
}

//-----------------------------------------------------------------------
// description: read legal 15 bytes prtocol message from PoE device buffer.
// includes sunc mechnism and message checksum test. in case of message system
// status telemetry with echo 255 - it checks for any firmware damage. if no
// legal 15bytes command found - buffer with be empty at the end of function.
//
// input :   bI2C_Address - device I2C address
//              U8 byEcho - messgae Echo
// output:
//     byArrRxBuffer[] - pointer to recieve data byte array
//     pePOE_BOOL_Is_system_status - parameter to inform calling function if
//                  special system status (with echo 255) message was detected.
// return:
//  MESA_RC_OK - operation succeed
//  MESA_RC_ERR_POE_RX_BUF_EMPTY - rx buffer empty
//  MESA_RC_ERROR - i2c device error
//  MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED - poe firmware update needed
//-----------------------------------------------------------------------
mesa_rc get_15_bytes_comm_protocol_reply(const meba_poe_ctrl_inst_t *const inst,
                                         uint8_t                          *rx_data,
                                         uint8_t                           byTxEcho,
                                         mesa_bool_t        *pePOE_BOOL_Is_system_status,
                                         bt_system_status_t *ptBT_System_Status)
{
    uint8_t               bRxMsg[PD_BUFFER_SIZE];
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    private_data->iFF_byte_counter = 0; // no i2c response
    private_data->i00_byte_counter = 0; // poe data buffer empty

    memset(rx_data, 0, PD_BUFFER_SIZE);

    // 30 bytes with value 0 means that I2C driver has no data to send
    while ((private_data->iFF_byte_counter < 30) && (private_data->i00_byte_counter < 30)) {
        // Read the 1 first byte from PoE Device
        MESA_RC(pd_rd_ex(inst, bRxMsg, 1, I2C_OPERATION_DELAY_MS));

        check_reading_byte(bRxMsg[0], private_data);

        if (bRxMsg[0] == TELEMETRY_KEY ||
            bRxMsg[0] == REPORT_KEY) // first msg byte - telemetry or response
        {
            rx_data[0] = bRxMsg[0]; // store telemetry/response

            // Read the last 13 bytes from PoE Device
            char size = PD_BUFFER_SIZE - 1;

            MESA_RC(pd_rd_ex(inst, bRxMsg, size, I2C_OPERATION_DELAY_MS));

            for (int i = 0; i < PD_BUFFER_SIZE - 1; i++)
                check_reading_byte(bRxMsg[i], private_data);

            memcpy(rx_data + 1, bRxMsg, PD_BUFFER_SIZE - 1);

            // checksum check
            if (!pd_check_sum_ok(rx_data)) {
                DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "RX checksum is not valid");
                // see if we have other valid data bytes in the buffer
                continue;
            }

            if (rx_data[1] == 0xFF) // it's a system status telemetry with echo 255 -
                                    // system status on startup or firmware damage...
            {
                if (pePOE_BOOL_Is_system_status)
                    *pePOE_BOOL_Is_system_status = true;

                poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

                DEBUG(inst, MEBA_TRACE_LVL_INFO,
                      "%s: private_data->tPoE_parameters.tMeba_poe_firmware_type=%d", __FUNCTION__,
                      private_data->tPoE_parameters.eMeba_poe_firmware_type);

                if (private_data->tPoE_parameters.eMeba_poe_firmware_type ==
                    MEBA_POE_FIRMWARE_TYPE_GEN7_BT) {
                    return check_for_poe_BT_Gen7_firmware_errors(inst, rx_data, ptBT_System_Status);
                } else {

                    return check_for_poe_BT_gen6_firmware_errors(inst, rx_data,
                                                                 &(ptBT_System_Status
                                                                       ->eGen6_bt_boot_up_error));
                }
            }

            if ((rx_data[1] == byTxEcho) || // original messsage - ECHO ok
                ((rx_data[0] == TELEMETRY_KEY) && (bRxMsg[0] == SYSTEM_STATUS_ECHO_KEY))) {
                return MESA_RC_OK;
            }
        }
    }

    if (private_data->i00_byte_counter >= 15) {
        // Empty I2C buffer in controller, just continue
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s i2c buffer empty", __FUNCTION__);
        return MESA_RC_ERR_POE_RX_BUF_EMPTY;
    } else if (private_data->iFF_byte_counter >= 15) {
        // No I2C response
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Reading all 0xFF", __FUNCTION__);
        return MESA_RC_ERROR;
    }

    return MESA_RC_ERROR;
}

//-----------------------------------------------------------------------
// return:
//  MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED - poe firmware update needed
//  MESA_RC_ERROR - i2c device error
//  MESA_RC_OK - operation succeed
//-----------------------------------------------------------------------
static mesa_rc meba_poe_pd69200_prebt_get_system_status(const meba_poe_ctrl_inst_t *const inst,
                                                        uint16_t *pInterrupt_register)
{
    // Send request to get system status
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, PREBT_SYSTEM_STATUS_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    *pInterrupt_register = 0;

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d\r", __FUNCTION__, __LINE__);

    char   *fname = "PREBT GET SYSTEM STATUS";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d ,rc=%d", __FUNCTION__, __LINE__, rc);
        return rc;
    }

    *pInterrupt_register = (buf[11] << 8) + buf[12];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "[%s] pInterrupt_register=%d", fname, *pInterrupt_register);

    return MESA_RC_OK;
}

//---------------------------------------------------------------------
// extarct ulData bits data to uint8_t array
// return:   void
//---------------------------------------------------------------------
void GetDataPerBit(uint8_t byArr_Ports[], uint8_t startIndex, uint16_t ulData, int8_t iNumberOfBits)
{
    if (iNumberOfBits > POE_MAX_PORTS)
        return;

    if ((int)startIndex + iNumberOfBits > POE_MAX_PORTS)
        return;

    for (int i = 0; i < iNumberOfBits; i++) {
        byArr_Ports[startIndex + i] = (ulData >> i) & 1;
    }
}

//-----------------------------------------------------------------------
// return:
//  MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED : poe firmware update needed
//  MESA_RC_ERROR : i2c device error
//  MESA_RC_OK    : operation succeed
//-----------------------------------------------------------------------
static mesa_rc meba_poe_pd_bt_event_cause_get(const meba_poe_ctrl_inst_t *const inst,
                                              BT_Event_Cause_t                 *ptBT_Event_Cause)
{
    // Send request to get bt event cause
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, BT_EVENT_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    ptBT_Event_Cause->tSystem_event.vmain_fault = 0;

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d", __FUNCTION__, __LINE__);

    char   *fname = "GET BT EVENT CAUSE";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d ,rc=%d", __FUNCTION__, __LINE__, rc);
        return rc;
    }

    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 0, buf[2], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 8, buf[3], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 16, buf[4], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 24, buf[5], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 32, buf[6], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 40, buf[7], 8);

    // Vmain Fault Bit 1
    ptBT_Event_Cause->tSystem_event.vmain_fault =
        (buf[8] >> 1) & 1; // 1 = When Vmain is out of range

    ptBT_Event_Cause->tSystem_ok_reg.bit0_Vmain_in_range =
        buf[10] & 1; // 1 = Vmain is in the defined PoE operational voltage range
    ptBT_Event_Cause->tSystem_ok_reg.bit1_over_power_indication = (buf[10] >> 1) & 1;
    ptBT_Event_Cause->tSystem_ok_reg.bit2_over_power_indication_in_watts = (buf[10] >> 2) & 1;

    uint16_t usDeviceEvent = ((buf[11] << 8) + buf[12]);

    for (int i = 0; i < POE_MAX_ICS; i++) {
        ptBT_Event_Cause->device_event[i] = usDeviceEvent & 1;
        usDeviceEvent >>= 1;
    }

    // for printing purpose: check if any port has event
    mesa_bool_t has_port_events = FALSE;
    if ((buf[2] != 0) || (buf[3] != 0) || (buf[4] != 0) || (buf[5] != 0) || (buf[6] != 0) ||
        (buf[7] != 0)) {
        has_port_events = TRUE;
    }

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] vmain_fault=%d, bit0_Vmain_in_range=%d, bit1_over_power_indication=%d, bit2_over_power_indication_in_watts=%d, has_port_event=%d",
          fname, ptBT_Event_Cause->tSystem_event.vmain_fault,
          ptBT_Event_Cause->tSystem_ok_reg.bit0_Vmain_in_range,
          ptBT_Event_Cause->tSystem_ok_reg.bit1_over_power_indication,
          ptBT_Event_Cause->tSystem_ok_reg.bit2_over_power_indication_in_watts, has_port_events);

    char buffer[500];

    int offset = 0;
    offset += sprintf(buffer + offset, "port event: ");
    for (int i = 0; i < POE_MAX_PORTS; i++) {
        offset +=
            sprintf(buffer + offset, "[%d]=%d", i, ptBT_Event_Cause->all_ports_event_cause[i]);
        if (i < 47) {
            offset += sprintf(buffer + offset, ", ");
        }
    }

    // Print all_ports_event_cause
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s", buffer);

    /*
    offset = 0;
    offset += sprintf(buffer + offset, "device event: ");
    for (int i = 0; i < POE_MAX_ICS; i++) {
        offset += sprintf(buffer + offset, "IC[%d]=%d", i,
    ptBT_Event_Cause->device_event[i]); if (i < 47) { offset += sprintf(buffer +
    offset, ", ");
        }
    }

    // Print ICs device_event
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,"%s", buffer);
    */
    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd69200_gen6_bt_get_bt_system_status(const meba_poe_ctrl_inst_t *const inst,
                                                             bt_system_status_t *ptBT_System_Status)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, BT_SYSTEM_STATUS_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called", __FUNCTION__);
    char   *fname = "GET_BT_SYSTEM_STATUS";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s called pd_tx_rx error, rc=%d", __FUNCTION__, rc);
        return rc;
    }

    ptBT_System_Status->boot_up_error = buf[2];               // <>0 => boot up error
    ptBT_System_Status->cpu_status2_err_codes = (buf[3] & 3); // 1 = CPU error - must be 0
    ptBT_System_Status->fact_def_param_in_use = (buf[4] & 1); // 1 = HC08 use soft default param
    ptBT_System_Status->ram_private_label = buf[6]; // Saved in the RAM.  Equals 0x00 after reset

    // Saved in nonvolatile memory.  Equals 0xFF at factory default
    ptBT_System_Status->nvm_user_byte = buf[7];

    // The number of found devices after boot up (Range from 0x0 to 0xB)
    ptBT_System_Status->found_devices = (buf[8] & 0xF);
    // ptBT_System_Status->active_devices_found = ((buf[8] >> 4) & 0xF); // The number of active
    // devices (Range from 0x0 to 0xB)

    // Bit [0] = When set to 1 indicates that an event occurred. The Host must
    // continue and read section 3.1.7 Get BT Event Cause. This bit is cleared
    // when all events are cleared.
    ptBT_System_Status->event_exist = buf[12] & 1;

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] Boot_up_Error=%d, CPU_Status2_Err_Codes=%d, fact_def_param_in_use=%d, ram_private_label=%d, nvm_user_byte=%d, found_devices=%d, event_exist=%d",
          fname, ptBT_System_Status->boot_up_error, ptBT_System_Status->cpu_status2_err_codes,
          ptBT_System_Status->fact_def_param_in_use, ptBT_System_Status->ram_private_label,
          ptBT_System_Status->nvm_user_byte, ptBT_System_Status->found_devices,
          // ptBT_System_Status->active_devices_found,
          ptBT_System_Status->event_exist);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd77010_gen7_bt_get_bt_system_status(const meba_poe_ctrl_inst_t *const inst,
                                                             bt_system_status_t *ptBT_System_Status)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY,
                                   DUMMY_SEQ_NUM,
                                   GLOBAL_KEY,
                                   BT_SYSTEM_STATUS_KEY,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   0,
                                   0};

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called", __FUNCTION__);
    char   *fname = "GET_BT_SYSTEM_STATUS";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s called pd_tx_rx error, rc=%d", __FUNCTION__, rc);
        return rc;
    }

    ptBT_System_Status->is_boot_mode = buf[2];

    if (buf[2] == 0) // app up
    {
        ptBT_System_Status->cpu_status1 = buf[2];   // 0 = app up, <>0 boot up
        ptBT_System_Status->boot_up_error = buf[2]; // <>0 => boot up

        ptBT_System_Status->cpu_status2_err_codes = buf[3];
        ptBT_System_Status->fact_def_param_in_use = buf[4]; // Reserved
        ptBT_System_Status->err_code = buf[5];
        ptBT_System_Status->ram_private_label =
            buf[6]; // Saved in the RAM.  Equals 0x00 after reset

        // Saved in nonvolatile memory.  Equals 0xFF at factory default
        ptBT_System_Status->nvm_user_byte = buf[7];

        // The number of found devices after boot up (Range from 0x0 to 0xB)
        ptBT_System_Status->found_devices = (buf[8] & 0xF);
        // ptBT_System_Status->active_devices_found = ((buf[8] >> 4) & 0xF); // The number of active
        // devices (Range from 0x0 to 0xB)

        ptBT_System_Status->cycle_sync_counter = buf[9];

        // Bit [0] = When set to 1 indicates that an event occurred. The Host must
        // continue and read section 3.1.7 Get BT Event Cause. This bit is cleared
        // when all events are cleared.
        ptBT_System_Status->event_exist = buf[12] & 1;

        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "[%s] Boot_up_Error=%d, CPU_Status2_Err_Codes=%d, fact_def_param_in_use=%d, ram_private_label=%d, nvm_user_byte=%d, found_devices=%d, cycle_sync_counter=%d, event_exist=%d",
              fname, ptBT_System_Status->boot_up_error, ptBT_System_Status->cpu_status2_err_codes,
              ptBT_System_Status->fact_def_param_in_use, ptBT_System_Status->ram_private_label,
              ptBT_System_Status->nvm_user_byte, ptBT_System_Status->found_devices,
              ptBT_System_Status->cycle_sync_counter, ptBT_System_Status->event_exist);
    } else if (buf[2] == 1) { // boot up

        check_for_poe_BT_Gen7_firmware_errors(inst, buf, ptBT_System_Status);
    }

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_get_software_version(const meba_poe_ctrl_inst_t *const inst,
                                                software_version_t *ptSoftware_version)
{
    // Send request to get sw version
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY,    DUMMY_SEQ_NUM, GLOBAL_KEY, VERSIONZ_KEY,
                                   SW_VERSION_KEY, DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,     DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,     DUMMY_BYTE,    DUMMY_BYTE};

    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    memset(ptSoftware_version, 0, sizeof(software_version_t));

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d", __FUNCTION__, __LINE__);

    char   *fname = "GET SOFTWARE VERSION";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d ,rc=%d", __FUNCTION__, __LINE__, rc);
        return rc;
    }

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "%s called line %d, rc=%d, b0:%d b1:%d b2:%d b3:%d b4:%d b5:%d b6:%d b7:%d b8:%d b9:%d b10:%d b11:%d b12:%d b13:%d b14:%d",
          __FUNCTION__, __LINE__, rc, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6],
          buf[7], buf[8], buf[9], buf[10], buf[11], buf[12], buf[13], buf[14]);

    ptSoftware_version->hw_version = buf[2];
    ptSoftware_version->build_H = buf[3];        // Gen7 - Build_H #
    ptSoftware_version->product_number = buf[4]; // Prod#

    if (private_data->tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN7_BT) {
        // Major version is the hundreds digit (3)
        ptSoftware_version->sw_version_H = buf[5];

        // Minor version is the remainder (55)
        ptSoftware_version->sw_version_L = buf[6];
    } else { // GEN6
        // Combine the bytes into a single hexadecimal representation
        int combined = ((unsigned int)buf[5] << 8) | buf[6];

        // Major version is the hundreds digit (3)
        ptSoftware_version->sw_version_H = combined / 100;

        // Minor version is the remainder (55)
        ptSoftware_version->sw_version_L = combined % 100;
    }

    ptSoftware_version->param_number = buf[7];
    ptSoftware_version->build_L = buf[8];
    ptSoftware_version->internal_sw_number = (buf[9] << 8) + buf[10];
    ptSoftware_version->boot_version = (buf[11] << 8) + buf[12];

    // ptSoftware_version->build = ptSoftware_version->build_L + (ptSoftware_version->build_H << 8);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] HW ver=%d, poe mcu type#=%d, SW ver=%d.%02d, param#=%d, build_L#=%d, internal SW#=%d, boot_version or asic patch#=%u",
          fname, ptSoftware_version->hw_version, ptSoftware_version->product_number,
          ptSoftware_version->sw_version_H, ptSoftware_version->sw_version_L,
          ptSoftware_version->param_number, ptSoftware_version->build_L,
          ptSoftware_version->internal_sw_number, ptSoftware_version->boot_version);

    return MESA_RC_OK;
}

mesa_rc meba_poe_pd69200_restore_factory_default(const meba_poe_ctrl_inst_t *const inst)
{
    // "pd69200_restore_factory_default - Section 4.1.2"

    uint8_t buf[PD_BUFFER_SIZE] = {PROGRAM_KEY, DUMMY_SEQ_NUM, RESTORE_FACT_KEY, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,       DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,       DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "RESTORE_FACTORY_DEFAULT";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    return MESA_RC_OK;
}

//----------------------------------------------------------------------
//  Code below is used to update the PoE chipset firmware. It is based upon
//  microSemi TN-140_06-0024-081 document
// Send the enter command as described in sw conf guide section 5.2
//----------------------------------------------------------------------
static mesa_rc pd69200_sendEnter(const meba_poe_ctrl_inst_t *const inst)
{
    const uint8_t enter[] = {(uint8_t)'E', (uint8_t)'N', (uint8_t)'T', (uint8_t)'R'};

    // T_IG(VTSS_TRACE_GRP_CUSTOM, "Sending ENTR");

    (void)pd_wr(inst, (uint8_t *)&enter[0], 1, "E");

    // Section 5.2 - Keep at least 10 ms delay between each transmitted character.
    VTSS_MSLEEP(10);

    (void)pd_wr(inst, (uint8_t *)&enter[1], 1, "N");

    // Section 5.2 - Keep at least 10 ms delay between each transmitted character.
    VTSS_MSLEEP(10);

    (void)pd_wr(inst, (uint8_t *)&enter[2], 1, "T");

    // Section 5.2 - Keep at least 10 ms delay between each transmitted character.
    VTSS_MSLEEP(10);

    (void)pd_wr(inst, (uint8_t *)&enter[3], 1, "R");

    // Section 5.2 - Keep at least 10 ms delay between each transmitted character.
    VTSS_MSLEEP(10);

    return MESA_RC_OK;
}

/*
static mesa_rc meba_poe_pd69200_bt_get_adc_value(const meba_poe_ctrl_inst_t *const inst,
                                                 uint16_t *sensor_reading)
{
#ifndef POE_READ_ADC_PIN
    *sensor_reading = 0;
    return MESA_RC_OK;
#endif

    // Send request to get adc value
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, SUPPLY_KEY, BT_ADC_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE};

    char *fname = "GET_ADC_VALUE";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *sensor_reading = ((buf[2] << 8) + buf[3]) & 0xFFF;
    return MESA_RC_OK;
}
*/

char *get_port_max_power_string(const meba_poe_ctrl_inst_t *const inst,
                                meba_poe_port_max_power_t         ePOE_PORT_MAX_POWER)
{
    switch (ePOE_PORT_MAX_POWER) {
    case MEBA_POE_PORT_MAX_POWER_15W: {
        return "15W";
    }

    case MEBA_POE_PORT_MAX_POWER_30W: {
        return "30W";
    }

    case MEBA_POE_PORT_MAX_POWER_60W: {
        return "60W";
    }

    case MEBA_POE_PORT_MAX_POWER_90W: {
        return "90W";
    }

    default: {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR,
              "Unable to determine port max power string. ePOE_PORT_MAX_POWER: %d",
              ePOE_PORT_MAX_POWER);
        return "";
    }
    }
}

static void meba_poe_io_reset(const meba_poe_ctrl_inst_t *const inst)
{
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    // no gpio for reseting poe mcu
    if (private_data->tPoE_parameters.reset_poe_gpio_number == 0xFF) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "No GPIO defined for Reset PoE MCU");
        sleep(5); // wait 5 seconds and return without GPIO reset
        return;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Reseting PoE MCU - clear poe reset io pin - low state");

    // set poe io (pin_level) to '0' - reset mcu poe
    (void)mesa_gpio_write(NULL, 0, private_data->tPoE_parameters.reset_poe_gpio_number, FALSE);

    sleep(5); // reset poe and wait 5 seconds

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Release PoE MCU from reset - set poe reset io pin - high state");

    // set poe io (pin_level) to '1'  - release poe mcu from reset
    (void)mesa_gpio_write(NULL, 0, private_data->tPoE_parameters.reset_poe_gpio_number, TRUE);
}

void meba_poe_ctrl_hw_gpio_reset(const meba_poe_ctrl_inst_t *const inst)
{
    meba_poe_io_reset(inst);
}

//----------------- Gen7 ---------------------//

// 4.1.25	Devices Firmware Download
mesa_rc meba_poe_gen7_bt_devices_firmware_download(const meba_poe_ctrl_inst_t *const inst)
{
    uint8_t buf[PD_BUFFER_SIZE] = {
        PROGRAM_KEY, DUMMY_SEQ_NUM, GEN7_BT_DEVICES_KEY, GEN7_BT_FIRMWARE_KEY, GEN7_BT_CODE_KEY,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,          DUMMY_BYTE,           DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,          DUMMY_BYTE,           DUMMY_BYTE};

    char *fname = "Devices Firmware Download";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    return MESA_RC_OK;
}

// 5.1.1	Download Restart / Download Abort Command
mesa_rc meba_poe_gen7_bt_download_restart_or_download_abort_command(const meba_poe_ctrl_inst_t
                                                                        *const inst)
{
    uint8_t buf[PD_BUFFER_SIZE] = {
        PROGRAM_KEY, DUMMY_SEQ_NUM, GEN7_BT_FLASH_KEY, 0x99,       0x15,       0x16,
        0x16,        0x99,          DUMMY_BYTE,        DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE,
        DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "download_restart_download_abort_command";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    return MESA_RC_OK;
}

// 5.1.2	NVM Download Erase Command
mesa_rc meba_poe_gen7_bt_nvm_download_erase_command(const meba_poe_ctrl_inst_t *const inst)
{
    uint8_t buf[PD_BUFFER_SIZE] = {PROGRAM_KEY, DUMMY_SEQ_NUM, GEN7_BT_FLASH_KEY, 0x90,
                                   0x02,        DUMMY_BYTE,    DUMMY_BYTE,        DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,        DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "NVM_Download_Erase_Command";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    return MESA_RC_OK;
}

// 5.1.3	NVM Download and program page DATA
mesa_rc meba_poe_gen7_bt_nvm_download_and_program_page_data(const meba_poe_ctrl_inst_t *const inst,
                                                            const uint8_t                    *data,
                                                            BOOL is_wait_for_flash)
{
    uint8_t buf[PD_BUFFER_SIZE] = {PROGRAM_KEY, DUMMY_SEQ_NUM, GEN7_BT_FLASH_KEY, 0x92,
                                   0x92,        data[0],       data[1],           data[2],
                                   data[3],     data[4],       data[5],           data[6],
                                   data[7],     DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "NVM_Download_and_program_page_DATA";
    MESA_RC(pd_tx(inst, buf, fname));

    if (is_wait_for_flash) {
        VTSS_MSLEEP(2);
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    return MESA_RC_OK;
}

//--------------  5.1.5	Reset Telemetry after 5.1.1 Abort Command / Reset Input (Wake after Reset)
//-----------------//

// 5.1.5.1	Reset BT System Status Telemetry (When Boot is active) - already handled in
// get_gen7_bt_system_status
// mesa_rc meba_poe_gen7_bt_reset_bt_system_status_telemetry_boot(const meba_poe_ctrl_inst_t *const
// inst) {

// 5.1.5.2	Reset BT System Status Telemetry (When Application is active)
mesa_rc meba_poe_gen7_bt_reset_bt_system_status_telemetry_app(const meba_poe_ctrl_inst_t *const inst)
{
    //    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, 0x00, 0x00, 0x00, 0x00, 0x00,
    //    0xFF, 0x00, 0x4E, 0x4E, 0x4E, 0x00};

    //    char *fname = "Reset_BT_System_Status_Telemetry_App";
    //    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    return MESA_RC_OK;
}

#define BIN_BUFFER_SIZE (300 * 1024) // 256 KB, adjust as needed

static uint8_t bin_buffer[BIN_BUFFER_SIZE];

// Helper: Convert two hex chars to a byte
static uint8_t hex2byte(const char *hex)
{
    uint8_t val = 0;
    for (int i = 0; i < 2; ++i) {
        val <<= 4;
        if (hex[i] >= '0' && hex[i] <= '9')
            val |= (hex[i] - '0');
        else if (hex[i] >= 'A' && hex[i] <= 'F')
            val |= (hex[i] - 'A' + 10);
        else if (hex[i] >= 'a' && hex[i] <= 'f')
            val |= (hex[i] - 'a' + 10);
    }
    return val;
}

// Returns 0 on success, -1 on error (e.g., out of range)
// bin_len_out: output, length of binary data written
// min_addr_out, max_addr_out: output, address range written
int intel_hex_to_bin_static(const char *hexdata,
                            size_t     *bin_len_out,
                            size_t     *min_addr_out,
                            size_t     *max_addr_out)
{
    // Fill buffer with 0xFF (common for unused flash)
    memset(bin_buffer, 0xFF, BIN_BUFFER_SIZE);

    size_t      min_addr = BIN_BUFFER_SIZE, max_addr = 0;
    uint32_t    ext_addr = 0;
    const char *line = hexdata;
    while (*line) {
        // Find end of line
        const char *eol = strchr(line, '\n');
        size_t      linelen = eol ? (size_t)(eol - line) : strlen(line);

        // Skip empty or invalid lines
        if (linelen < 11 || line[0] != ':') {
            if (!eol)
                break;
            line = eol ? eol + 1 : line + linelen;
            continue;
        }

        uint8_t  byte_count = hex2byte(line + 1);
        uint16_t address = (hex2byte(line + 3) << 8) | hex2byte(line + 5);
        uint8_t  record_type = hex2byte(line + 7);

        if (record_type == 0x00) { // Data record
            size_t abs_addr = ((size_t)ext_addr << 16) + address;
            if (abs_addr + byte_count > BIN_BUFFER_SIZE) {
                // Out of static buffer range
                return -1;
            }
            if (abs_addr < min_addr)
                min_addr = abs_addr;
            if (abs_addr + byte_count > max_addr)
                max_addr = abs_addr + byte_count;
            for (uint8_t i = 0; i < byte_count; ++i) {
                bin_buffer[abs_addr + i] = hex2byte(line + 9 + i * 2);
            }
        } else if (record_type == 0x04) { // Extended linear address
            ext_addr = (hex2byte(line + 9) << 8) | hex2byte(line + 11);
        } else if (record_type == 0x01) { // End of file
            break;
        }
        if (!eol)
            break;
        line = eol + 1;
    }
    if (min_addr == BIN_BUFFER_SIZE || max_addr <= min_addr)
        return -1;
    if (bin_len_out)
        *bin_len_out = max_addr - min_addr;
    if (min_addr_out)
        *min_addr_out = min_addr;
    if (max_addr_out)
        *max_addr_out = max_addr;
    return 0;
}

mesa_rc Burn_gen7(const meba_poe_ctrl_inst_t *const inst, const char *hexdata, size_t firmware_size)
{
    const int iNUMBER_OF_BYTES = 8;
    // Telemetry_at_Boot_Up_Error_t tTelemetry_at_Boot_Up_Error;
    bt_system_status_t tBT_System_Status;

    size_t bin_len, min_addr, max_addr;
    int    result = intel_hex_to_bin_static(hexdata, &bin_len, &min_addr, &max_addr);
    if (result != 0) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "HEX parse error or out of buffer range");
        return MESA_RC_ERROR;
    }

    // Declare the 0-based binary data array with the correct size
    uint8_t bin_data[bin_len];

    // Copy the valid data to a 0-based array
    memcpy(bin_data, &bin_buffer[min_addr], bin_len);

    /*
        // Now you can use bin_data[0] to bin_data[bin_len-1]
        for (size_t i = 0; i < bin_len; i++) {
            printf("%02X ", bin_data[i]);
            if ((i + 1) % 16 == 0)
                printf("\n");
        }
        if (bin_len % 16 != 0)
            printf("\n");
    */

    // return 0;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d Boot_Get_BT_System_Status 1", __LINE__);

    meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, Boot_Get_BT_System_Status 1, is_boot_mode: %d",
          __LINE__, tBT_System_Status.is_boot_mode);

    meba_poe_gen7_bt_download_restart_or_download_abort_command(inst);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d Download_Restart_Abort_Command 1 OK", __LINE__);

    VTSS_MSLEEP(600);

    meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, Boot_Get_BT_System_Status 2, is_boot_mode= %d",
          __LINE__, tBT_System_Status.is_boot_mode);

    if (!tBT_System_Status.is_boot_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING,
              "is_boot_mode= %d ,requsted = 1, Reset device and try again !!!",
              tBT_System_Status.is_boot_mode);
        return MESA_RC_ERROR;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, NVM_Download_Erase_Command", __LINE__);

    meba_poe_gen7_bt_nvm_download_erase_command(inst);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "NVM_Download_Erase_Command OK");

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "sleep 2 seconds");
    VTSS_MSLEEP(2000);

    meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, Boot_Get_BT_System_Status 3, is_boot_mode: %d, %s",
          __LINE__, tBT_System_Status.is_boot_mode,
          telemetry_bt_gen7_boot_up_error_txt[tBT_System_Status.eGen7_bt_boot_up_error]);

    if (tBT_System_Status.eGen7_bt_boot_up_error != eBoot_bt_gen7_error_6__Boot_During_Download) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "boot status error: %d ,requsted = 6",
              tBT_System_Status.eGen7_bt_boot_up_error);
        return MESA_RC_ERROR;
    }

    uint8_t bytesToSend[8];
    int     bytesCounter = 0;
    int     last_percent = -1;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Starting firmware download");

    int i;
    for (i = 0; i < bin_len; i++) {
        bytesToSend[bytesCounter++] = bin_data[i];

        int IsWaitForFlash = 0;

        if ((i + 1) % 64 == 0) {
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "flashing. sending sync command");
            IsWaitForFlash = 1;
        }

        if ((i + 1) % 8 == 0) {
            char byteGroup[3 * iNUMBER_OF_BYTES + 1];
            byteGroup[0] = '\0';

            for (int j = 0; j < iNUMBER_OF_BYTES; j++) {
                char byteStr[4];
                snprintf(byteStr, sizeof(byteStr), "%02X ", bytesToSend[j]);
                strncat(byteGroup, byteStr, sizeof(byteGroup) - strlen(byteGroup) - 1);
            }

            DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Sending %d bytes: %s", iNUMBER_OF_BYTES, byteGroup);

            meba_poe_gen7_bt_nvm_download_and_program_page_data(inst, bytesToSend, IsWaitForFlash);
            bytesCounter = 0;

            int percent = (int)(((i + 1) * 100.0) / bin_len);
            if (percent != last_percent) {
                printf("\rProgress: %3d%%", percent);
                fflush(stdout);
                last_percent = percent;
            }
        }
    }

    if ((last_percent > 0) && (last_percent != 100)) {
        printf("\rProgress: 100%%");
    }

    printf("\r\n");

    VTSS_MSLEEP(1000);

    meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, Boot_Get_BT_System_Status 4, is_boot_mode: %d, %s",
          __LINE__, tBT_System_Status.is_boot_mode,
          telemetry_bt_gen7_boot_up_error_txt[tBT_System_Status.eGen7_bt_boot_up_error]);

    meba_poe_gen7_bt_download_restart_or_download_abort_command(inst);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, Download_Restart_Abort_Command 2 OK", __LINE__);

    VTSS_MSLEEP(600);

    meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d, Boot_Get_BT_System_Status 5, is_boot_mode: %d, %s",
          __LINE__, tBT_System_Status.is_boot_mode,
          telemetry_bt_gen7_boot_up_error_txt[tBT_System_Status.eGen7_bt_boot_up_error]);

    if ((tBT_System_Status.is_boot_mode) &&
        (tBT_System_Status.eGen7_bt_boot_up_error != eBoot_bt_gen7_0_no_error)) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "boot status error: %s ,requsted != 0",
              telemetry_bt_gen7_boot_up_error_txt[tBT_System_Status.eGen7_bt_boot_up_error]);
        return MESA_RC_ERROR;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Updating Devices Firmware if needed");
    meba_poe_gen7_bt_devices_firmware_download(inst);

    printf("\n\rPoE firmware programmed successfully\n\r");
    return MESA_RC_OK;
}

typedef struct {
    unsigned short header_check_sum;
    unsigned char  firmware_H;
    unsigned char  firmware_L;
    unsigned char  firmware_build_H;
    unsigned char  firmware_build_L;
    unsigned char  app_hardware_type;
    unsigned char  param;
} HexFileInfo_t;

HexFileInfo_t extract_hex_data(const char *hexData)
{
    HexFileInfo_t fileInfo;
    memset(&fileInfo, 0, sizeof(HexFileInfo_t)); // Initialize the structure to zero
    sscanf(hexData + 16, "%4hx", &fileInfo.header_check_sum);
    fileInfo.header_check_sum = (fileInfo.header_check_sum >> 8) |
                                (fileInfo.header_check_sum << 8); // Convert to little-endian
    sscanf(hexData + 54, "%2hhx", &fileInfo.firmware_H);
    sscanf(hexData + 56, "%2hhx", &fileInfo.firmware_L);
    sscanf(hexData + 58, "%2hhx", &fileInfo.firmware_build_H);
    sscanf(hexData + 60, "%2hhx", &fileInfo.firmware_build_L);
    sscanf(hexData + 106, "%2hhx", &fileInfo.app_hardware_type);
    sscanf(hexData + 112, "%2hhx", &fileInfo.param);
    return fileInfo;
}

void print_file_info_with_description(const meba_poe_ctrl_inst_t *const inst,
                                      HexFileInfo_t                     fileInfo)
{
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Field Name\t\t\tValue\t\t\tDescription");
    DEBUG(
        inst, MEBA_TRACE_LVL_INFO,
        "---------------------------------------------------------------------------------------------------------");
    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Header_Check_Sum\t\t0x%04X\t\t\tCalculated Header checksum should start from offset 10 till 63",
          fileInfo.header_check_sum);
    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Firmware_H\t\t\t0x%02X\t\t\tFirmware revision number high byte (Major internal use)",
          fileInfo.firmware_H);
    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Firmware_L\t\t\t0x%02X\t\t\tFirmware revision number low byte (Incremental)",
          fileInfo.firmware_L);
    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Firmware_Build_H\t\t0x%02X\t\t\tIncremental Build number starts from 0",
          fileInfo.firmware_build_H);
    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Firmware_Build_L\t\t0x%02X\t\t\tIncremental Build number starts from 1",
          fileInfo.firmware_build_L);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "APP_Hardware_Type\t\t0x%02X", fileInfo.app_hardware_type);
    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Param#\t\t\t0x%02X\t\t\t0x00 - Resistor and Legacy (No parameters management)",
          fileInfo.param);
}

BOOL view_firmware_text_file_header(const meba_poe_ctrl_inst_t *const inst,
                                    const char                       *extractedData,
                                    HexFileInfo_t                    *pFileInfo)
{
    if (!extractedData) {
        return false;
    }

    *pFileInfo = extract_hex_data(extractedData);
    print_file_info_with_description(inst, *pFileInfo);
    return true;
}

// result buffer is 200 bytes (caller: get_firmware_file_info).
// Two 64-char lines = 128 chars total + null fits in 200 bytes.
#define STRIP_CONCAT_RESULT_SIZE 200
BOOL stripAndConcatHexLines(const char *input, char *result)
{
    const char *line = input;
    int         foundFirstLine = 0;
    int         foundSecondLine = 0;
    int         lines_count = 0;

    while (*line && (!foundFirstLine || !foundSecondLine)) {
        lines_count++;

        if (!foundFirstLine && strncmp(line, ":20200000", 9) == 0) {
            char temp[65];
            strncpy(temp, line + 9,
                    64);     // Skip the ':' and address part and take 64 characters of data
            temp[64] = '\0'; // Null terminate the string
            strncat(result, temp, STRIP_CONCAT_RESULT_SIZE - strlen(result) - 1);
            foundFirstLine = 1;
        } else if (!foundSecondLine && strncmp(line, ":20202000", 9) == 0) {
            char temp[65];
            strncpy(temp, line + 9,
                    64);     // Skip the ':' and address part and take 64 characters of data
            temp[64] = '\0'; // Null terminate the string
            strncat(result, temp, STRIP_CONCAT_RESULT_SIZE - strlen(result) - 1);
            foundSecondLine = 1;
        }

        // Move to the next line
        line = strchr(line, '\n');
        if (line) {
            line++; // Skip the newline character
        } else {
            break;
        }

        // the header is the first two lines so we should not reach to the third line
        if (lines_count >= 3) {
            return FALSE;
        }
    }

    if (foundFirstLine && foundSecondLine) {
        return TRUE;
    }

    return FALSE;
}

// Function to convert a hex string to a byte array
void hex_string_to_byte_array(const char *hex_string, uint8_t *byte_array, size_t byte_array_size)
{
    for (size_t i = 0; i < byte_array_size; i++) {
        unsigned int byte;
        sscanf(&hex_string[2 * i], "%2x", &byte);
        byte_array[i] = (uint8_t)byte;
    }
}

// Function to calculate the checksum of a byte array from a specified range
uint16_t calculate_checksum(const uint8_t *byte_array, size_t start, size_t end)
{
    uint16_t checksum = 0;
    for (size_t i = start; i <= end; i++) {
        checksum += byte_array[i];
    }
    return checksum;
}

// Function to validate the firmware checksum
mesa_bool_t validate_firmware_checksum(const meba_poe_ctrl_inst_t *const inst,
                                       const char                       *firmware,
                                       uint16_t                          expected_checksum)
{

    // Calculate the number of bytes in the hex string
    size_t hex_length = strlen(firmware);
    size_t byte_array_size = hex_length / 2;

    // Ensure the byte array size does not exceed the fixed array size
    if (byte_array_size > 256) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "Cannot find poe firmware header");
        return EXIT_FAILURE;
    }

    // Define a fixed-size array to hold the byte array
    uint8_t byte_array[256];

    // Convert the hex string to a byte array
    hex_string_to_byte_array(firmware, byte_array, byte_array_size);

    // Calculate the checksum from byte 10 to byte 63
    uint16_t calculated_checksum = calculate_checksum(byte_array, 10, 63);
    // printf("calculated checksum from byte 10 to byte 63: %u\n", calculated_checksum);

    // Check if the calculated checksum matches the expected checksum
    return (calculated_checksum == expected_checksum);
}

mesa_bool_t get_firmware_file_info(const meba_poe_ctrl_inst_t *const inst,
                                   const char                       *inputLines,
                                   HexFileInfo_t                    *pFileInfo)
{
    char result[200]; // 64 bytes from each line + null terminator
    memset(result, 0, 200);
    BOOL bRes = stripAndConcatHexLines(inputLines, result);

    if (!bRes) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "Cannot find poe firmware header");
        return FALSE;
    }

    // DEBUG(inst, MEBA_TRACE_LVL_INFO, "header Data: %s", result);
    view_firmware_text_file_header(inst, result, pFileInfo);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Header_Check_Sum=0x%04X", pFileInfo->header_check_sum);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Firmware_H=0x%02X", pFileInfo->firmware_H);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Firmware_L=0x%02X", pFileInfo->firmware_L);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Firmware_Build_H=0x%02X", pFileInfo->firmware_build_H);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Firmware_Build_L=0x%02X", pFileInfo->firmware_build_L);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "APP_Hardware_Type=0x%02X", pFileInfo->app_hardware_type);
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Param#0x%02X", pFileInfo->param);

    if (validate_firmware_checksum(inst, result, pFileInfo->header_check_sum)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Firmware checksum is valid");
        return TRUE;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Firmware checksum is invalid");
        return FALSE;
    }
}

// Checking if version of Gen6 PoE firmware update candidate is identical to the
// current if identical returns true , otherwise returns false
static mesa_bool_t is_gen6_firmware_version_identical(const meba_poe_ctrl_inst_t *const inst,
                                                      const char *microsemi_firmware)
{
#define MAX_FIRMWARE_HEADER_LEN 300
    software_version_t tSoftware_version;

    const char *swNum = "Software Number:";
    const char *param = "Param Number:";
    const char *build = "Build:";
    char       *swNum_ptr, *param_ptr, *build_ptr;

    size_t  mapped_memory_size = 0;
    char   *mapped_memory = NULL;
    mesa_rc rc = MESA_RC_OK;

    poe_driver_private_t      *private_data = (poe_driver_private_t *)(inst->private_data);
    meba_poe_controller_type_t ePoE_detected_controller_type =
        MEBA_POE_PD692X0_CONTROLLER_TYPE_AUTO_DETECTION;

    int fd = -1;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

    private_data->status.global.prod_number_detected = 0;
    private_data->status.global.sw_version_H_detected = 0;
    private_data->status.global.sw_version_L_detected = 0;
    private_data->status.global.param_number_detected = 0;

    private_data->status.global.poe_file.prod_number = 0;
    private_data->status.global.poe_file.param_number = 0;
    // private_data->status.global.build_number = 0;
    private_data->status.global.internal_sw_number = 0;
    private_data->status.global.asic_patch_number = 0;

    VTSS_MSLEEP(500);

    uint8_t     buf_rx[PD_BUFFER_SIZE];
    mesa_bool_t ePOE_BOOL_Is_system_status = false;

    bt_system_status_t tBT_System_Status;
    tBT_System_Status.eGen6_bt_boot_up_error = eBoot_bt_gen6__Unknown_error;

    // on startup we got single system status from boot with detailed boot error
    if ((private_data->eTelemetry_bt_gen6_boot_up_error != eBoot_bt_gen6__Unknown_error) &&
        (private_data->IsBootError == true)) {
        // memcpy(private_data->buf_rx , buf_rx , PD_BUFFER_SIZE);
        tBT_System_Status.eGen6_bt_boot_up_error = private_data->eTelemetry_bt_gen6_boot_up_error;

        private_data->eTelemetry_bt_gen6_boot_up_error = eBoot_bt_gen6__Unknown_error;
        private_data->IsBootError = false;

        rc = MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED;
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BootError deteceted on startup");
    } else { // no error from boot - lets try to read PoE MCU RX buffer
        // check for valid communication with PoE MCU
        rc = get_15_bytes_comm_protocol_reply(inst, buf_rx, 255, &ePOE_BOOL_Is_system_status,
                                              &tBT_System_Status);

        // no answer from poe
        if ((rc != MESA_RC_OK) && (rc != MESA_RC_ERR_POE_RX_BUF_EMPTY)) {
            // reset poe mcu by io so we can read the sent once telemetry - get
            // system status on startup and by this to know the status ot the boot
            meba_poe_io_reset(inst);

            VTSS_MSLEEP(5000);

            rc = get_15_bytes_comm_protocol_reply(inst, buf_rx, 255, &ePOE_BOOL_Is_system_status,
                                                  &tBT_System_Status);
        }

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Normal firmware flow");
    }

    if (rc == MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED) {
        switch (tBT_System_Status.eGen6_bt_boot_up_error) {
        case eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69200:
        case eBoot_bt_gen6__hW_error_from_Boot_try_to_program_a_PD69210_PD69220_firmware_into_PD69200_device: {
            ePoE_detected_controller_type = MEBA_POE_PD69200_CONTROLLER_TYPE;
            break;
        }

        case eBoot_bt_gen6__Application_CRC_error_Download_is_required_for_PD69210_PD69220:
        case eBoot_bt_gen6__hw_error_from_Boot_try_to_program_a_PD69200_firmware_into_PD69210_PD69220_device:
        case eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69220_firmware_into_PD69210_device:    {
            ePoE_detected_controller_type = MEBA_POE_PD69210_CONTROLLER_TYPE;
            break;
        }

        case eBoot_bt_gen6__sys_type_error_from_APP_try_to_program_a_PD69210_firmware_into_PD69220_device: {
            ePoE_detected_controller_type = MEBA_POE_PD69220_CONTROLLER_TYPE;
            break;
        }

        default: {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Unable to determine poe firmware");
            break;
        }
        }

        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Detected PoE controller: %d, USER selection: %d",
              ePoE_detected_controller_type,
              private_data->tPoE_parameters.ePoE_gen6_controller_detection_type);

        // in case user select specific PoE controller - use it instead of the
        // auto detected PoE controller and warn if different
        if ((ePoE_detected_controller_type !=
             private_data->tPoE_parameters.ePoE_gen6_controller_detection_type) &&
            (private_data->tPoE_parameters.ePoE_gen6_controller_detection_type !=
             MEBA_POE_PD692X0_CONTROLLER_TYPE_AUTO_DETECTION)) {
            DEBUG(inst, MEBA_TRACE_LVL_WARNING,
                  "Detected PoE controller: %d is different than USER selection: %d",
                  ePoE_detected_controller_type,
                  private_data->tPoE_parameters.ePoE_gen6_controller_detection_type);
            ePoE_detected_controller_type =
                private_data->tPoE_parameters.ePoE_gen6_controller_detection_type;
        }
    } else { // RC timeout or OK - try to read the product number
        rc = meba_poe_pd_get_software_version(inst, &tSoftware_version);

        // check if read firmware version from chip succeed
        if (rc != MESA_RC_OK) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Not able to read firmware version from chip");
            return false;
        }

        private_data->status.global.prod_number_detected = tSoftware_version.product_number;
        private_data->status.global.sw_version_H_detected = tSoftware_version.sw_version_H;
        private_data->status.global.sw_version_L_detected = tSoftware_version.sw_version_L;
        private_data->status.global.param_number_detected = tSoftware_version.param_number;
        private_data->status.global.build_L = tSoftware_version.build_L;
        private_data->status.global.build_H = tSoftware_version.build_H;
        private_data->status.global.internal_sw_number = tSoftware_version.internal_sw_number;
        private_data->status.global.asic_patch_number = tSoftware_version.boot_version;

        // extract the assembled PoE Controller from product number - 4 PoE
        // controllers: PD69200, PD69210, PD69220 (, PD69200M)
        switch (tSoftware_version.product_number) {
        case ePD69200_PREBT: {
            ePoE_detected_controller_type = MEBA_POE_PD69200_CONTROLLER_TYPE;
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_PREBT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69200 PREBT firmware");
            break;
        }
        case ePD69200_BT: {
            ePoE_detected_controller_type = MEBA_POE_PD69200_CONTROLLER_TYPE;
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_BT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69200 BT firmware");
            break;
        }
        case ePD69210_PREBT: {
            ePoE_detected_controller_type = MEBA_POE_PD69210_CONTROLLER_TYPE;
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_PREBT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69210 PREBT firmware");
            break;
        }
        case ePD69210_BT: {
            ePoE_detected_controller_type = MEBA_POE_PD69210_CONTROLLER_TYPE;
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_BT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69210 BT firmware");
            break;
        }
        case ePD69220_PREBT: {
            ePoE_detected_controller_type = MEBA_POE_PD69220_CONTROLLER_TYPE;
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_PREBT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69220 PREBT firmware");
            break;
        }
        case ePD69220_BT: {
            ePoE_detected_controller_type = MEBA_POE_PD69220_CONTROLLER_TYPE;
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_BT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69220 BT firmware");
            break;
        }
        case ePD69200M_PREBT: {
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_PREBT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69200M PREBT firmware");
            break;
        }
        case ePD69200M_BT: {
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_BT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69200M BT firmware");
            break;
        }
        default: {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Unknown detected poe firmware: %d",
                  tSoftware_version.product_number);
            break;
        }
        }

        // if detected controller type is unknown - exit with error message
        if (ePoE_detected_controller_type == MEBA_POE_PD692X0_CONTROLLER_TYPE_AUTO_DETECTION) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "poe mcu type error: %d",
                  tSoftware_version.product_number);
            private_data->status.global.prod_number_detected = tSoftware_version.product_number;

            private_data->status.global.sw_version_H_detected = tSoftware_version.sw_version_H;
            private_data->status.global.sw_version_L_detected = tSoftware_version.sw_version_L;

            private_data->status.global.param_number_detected = tSoftware_version.param_number;
            private_data->status.global.build_H = tSoftware_version.build_H;
            private_data->status.global.build_L = tSoftware_version.build_L;
            private_data->status.global.internal_sw_number = tSoftware_version.internal_sw_number;
            private_data->status.global.asic_patch_number = tSoftware_version.boot_version;
            return false;
        }
    }

    // set poe firmware file depend on controller type (PD69200, PD69210, PD69220) and software
    // required BT/Legacy
    if (private_data->is_bt) {
        if (ePoE_detected_controller_type == MEBA_POE_PD69200_CONTROLLER_TYPE) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd69200 BT firmware");
            private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd69200_bt_firmware.s19";
            private_data->status.global.poe_file.prod_number = ePD69200_BT;
        } else if (ePoE_detected_controller_type == MEBA_POE_PD69220_CONTROLLER_TYPE) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd69220 BT firmware");
            private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd69220_bt_firmware.s19";
            private_data->status.global.poe_file.prod_number = ePD69220_BT;
        } else { // if (ePoE_detected_controller_type == MEBA_POE_PD69210_CONTROLLER_TYPE) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe type: %d",
                  ePoE_detected_controller_type);
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd69210 BT firmware");
            private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd69210_bt_firmware.s19";
            private_data->status.global.poe_file.prod_number = ePD69210_BT;
        }
    } else { // PREBT mode
        if (ePoE_detected_controller_type == MEBA_POE_PD69200_CONTROLLER_TYPE) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd69200 PREBT firmware");
            private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd69200_at_firmware.s19";
            private_data->status.global.poe_file.prod_number = ePD69200_PREBT;
        } else if (ePoE_detected_controller_type == MEBA_POE_GEN6_PD69220_CONTROLLER_TYPE) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd69220 PREBT firmware");
            private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd69220_at_firmware.s19";
            private_data->status.global.poe_file.prod_number = ePD69220_PREBT;
        } else { // if (ePoE_detected_controller_type == MEBA_POE_PD69210_CONTROLLER_TYPE) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe type: %d",
                  ePoE_detected_controller_type);
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd69210 PREBT firmware");
            private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd69210_at_firmware.s19";
            private_data->status.global.poe_file.prod_number = ePD69210_PREBT;
        }
    }

    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Not able to read firmware version from chip");
        return false;
    }

    if (!microsemi_firmware) {
        struct stat st;

        // check valid builtin_firmware file
        if (private_data->builtin_firmware == NULL) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Error: builtin_firmware is null");
            return MESA_RC_ERROR;
        }

        if ((fd = open(private_data->builtin_firmware, O_RDONLY)) < 0) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not open %s for reading",
                  private_data->builtin_firmware);
            return MESA_RC_ERROR;
        }

        if (fstat(fd, &st) < 0) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not determine size of %s",
                  private_data->builtin_firmware);
            close(fd);
            return MESA_RC_ERROR;
        }
        mapped_memory_size = (((st.st_size - 1) / getpagesize()) + 1) * getpagesize(); // Round up

        if ((mapped_memory = mmap(NULL, mapped_memory_size, PROT_READ, MAP_PRIVATE, fd, 0)) ==
            MAP_FAILED) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not map %s", private_data->builtin_firmware);
        }
        microsemi_firmware = mapped_memory;
    }

    swNum_ptr = strstr(microsemi_firmware, swNum);

    if (swNum_ptr && (swNum_ptr - microsemi_firmware) < MAX_FIRMWARE_HEADER_LEN) {
        swNum_ptr += strlen(swNum) + 1;
        uint16_t sw_version = atoi(swNum_ptr);
        // Extract version_high (hundreds digit)
        private_data->status.global.poe_file.sw_version_H = sw_version / 100;
        // Extract version_low (last two digits)
        private_data->status.global.poe_file.sw_version_L = sw_version % 100;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Not able to read %s from upgrade image", swNum);
        if (fd >= 0) {
            if (mapped_memory) {
                munmap(mapped_memory, mapped_memory_size);
            }
            close(fd);
        }
        return false;
    }

    param_ptr = strstr(microsemi_firmware, param);

    if (param_ptr && (param_ptr - microsemi_firmware) < MAX_FIRMWARE_HEADER_LEN) {
        param_ptr += strlen(param) + 1;
        private_data->status.global.poe_file.param_number = atoi(param_ptr);
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Not able to read %s from upgrade image", param);
        if (fd >= 0) {
            if (mapped_memory) {
                munmap(mapped_memory, mapped_memory_size);
            }
            close(fd);
        }
        return false;
    }

    build_ptr = strstr(microsemi_firmware, build);

    if (build_ptr && (build_ptr - microsemi_firmware) < MAX_FIRMWARE_HEADER_LEN) {
        build_ptr += strlen(build) + 1;
        private_data->status.global.poe_file.build_L = atoi(build_ptr);
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Not able to read %s from upgrade image", build);
        if (fd >= 0) {
            if (mapped_memory) {
                munmap(mapped_memory, mapped_memory_size);
            }
            close(fd);
        }
        return false;
    }

    if (fd >= 0) {
        if (mapped_memory) {
            munmap(mapped_memory, mapped_memory_size);
        }
        close(fd);
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "detected: %d - %d.%d.%d build %d, from_file: %d - %d.%d.%d build %d",
          tSoftware_version.product_number, tSoftware_version.sw_version_H,
          tSoftware_version.sw_version_L, tSoftware_version.param_number, tSoftware_version.build_L,
          private_data->status.global.poe_file.prod_number,
          private_data->status.global.poe_file.sw_version_H,
          private_data->status.global.poe_file.sw_version_L,
          private_data->status.global.poe_file.param_number,
          private_data->status.global.poe_file.build_L);

    if ((private_data->status.global.poe_file.prod_number == tSoftware_version.product_number) &&
        (private_data->status.global.poe_file.sw_version_H == tSoftware_version.sw_version_H) &&
        (private_data->status.global.poe_file.sw_version_L == tSoftware_version.sw_version_L) &&
        (private_data->status.global.poe_file.build_L == tSoftware_version.build_L) &&
        (private_data->status.global.poe_file.param_number == tSoftware_version.param_number)) {
        return true;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Different PoE MCU firmware versions, found %d - %d.%d.%d.%d ,expecting (file) %d - %d.%d.%d.%d",
              tSoftware_version.product_number, tSoftware_version.sw_version_H,
              tSoftware_version.sw_version_L, tSoftware_version.param_number,
              tSoftware_version.build_L, private_data->status.global.poe_file.prod_number,
              private_data->status.global.poe_file.sw_version_H,
              private_data->status.global.poe_file.sw_version_L,
              private_data->status.global.poe_file.param_number,
              private_data->status.global.poe_file.build_L);
        return false;
    }
}

// Checking if version of gen7 PoE firmware update candidate is identical to the
// current if identical returns true , otherwise returns false
static mesa_bool_t is_gen7_firmware_version_identical(const meba_poe_ctrl_inst_t *const inst,
                                                      const char *microsemi_firmware)
{
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d", __FUNCTION__, __LINE__);

#define MAX_FIRMWARE_HEADER_LEN 300

    software_version_t tSoftware_version;
    bt_system_status_t tBT_System_Status;

    size_t  mapped_memory_size = 0;
    char   *mapped_memory = NULL;
    mesa_rc rc = MESA_RC_OK;

    poe_driver_private_t      *private_data = (poe_driver_private_t *)(inst->private_data);
    meba_poe_controller_type_t ePoE_detected_controller_type = MEBA_POE_PD77010_CONTROLLER_TYPE;

    int fd = -1;

    private_data->status.global.prod_number_detected = 0;
    private_data->status.global.sw_version_H_detected = 0;
    private_data->status.global.sw_version_L_detected = 0;
    private_data->status.global.param_number_detected = 0;

    private_data->status.global.poe_file.prod_number = 0;
    private_data->status.global.poe_file.param_number = 0;
    // private_data->status.global.build_number = 0;
    private_data->status.global.internal_sw_number = 0;
    private_data->status.global.asic_patch_number = 0;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd77010 BT firmware");
    private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd77010_bt_firmware.hex";

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69210 GEN7 BT firmware");
    private_data->status.global.eDetected_poe_firmware_type = MEBA_POE_FIRMWARE_TYPE_GEN7_BT;

    int         iCount_up = 0;
    mesa_bool_t bApp_state = FALSE;

    do {
        MESA_RC(meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status));

        if (tBT_System_Status.is_boot_mode) {
            if (tBT_System_Status.eGen7_bt_boot_up_error == eBoot_bt_gen7_0_no_error) {
                // we are in app - nothing to do
                bApp_state = TRUE;
            } else if ((tBT_System_Status.eGen7_bt_boot_up_error ==
                        eBoot_bt_gen7_error_2__Boot_Hardware_Type_in_the_Boot_Header) ||
                       (tBT_System_Status.eGen7_bt_boot_up_error ==
                        eBoot_bt_gen7_error_3__Boot_App_Matching_Number_in_the_Boot_Header) ||
                       (tBT_System_Status.eGen7_bt_boot_up_error ==
                        eBoot_bt_gen7_error_10__Application_CRC_error)) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "APP curropted - operate Downlaod");
                return FALSE;
            } else { // resetart and startup from app
                meba_poe_gen7_bt_download_restart_or_download_abort_command(inst);
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d Download_Restart_Abort_Command 1",
                      __LINE__);
                VTSS_MSLEEP(600);
            }
        } else { // app mode
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "APP mode");
            bApp_state = TRUE;
        }
    } while ((iCount_up++ < 3) && !bApp_state);

    if (!bApp_state) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "boot status error=%d",
              tBT_System_Status.eGen7_bt_boot_up_error);
        return MESA_RC_ERROR;
    }

    MESA_RC(meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status));
    if (tBT_System_Status.is_boot_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "poe error mode = %d",
              tBT_System_Status.eGen7_bt_boot_up_error);
        return FALSE;
    }

    // read the product number
    rc = meba_poe_pd_get_software_version(inst, &tSoftware_version);

    // check if read firmware version from chip succeed
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Not able to read firmware version from chip");
        return false;
    }

    private_data->status.global.prod_number_detected = tSoftware_version.product_number;
    private_data->status.global.sw_version_H_detected = tSoftware_version.sw_version_H;
    private_data->status.global.sw_version_L_detected = tSoftware_version.sw_version_L;
    private_data->status.global.param_number_detected = tSoftware_version.param_number;
    private_data->status.global.build_H = tSoftware_version.build_H;
    private_data->status.global.build_L = tSoftware_version.build_L;
    private_data->status.global.internal_sw_number = tSoftware_version.internal_sw_number;
    private_data->status.global.asic_patch_number = tSoftware_version.boot_version;

    switch (tSoftware_version.product_number) {
    case ePD77010_BT_SW:
    case ePD77010_BT:    {
        ePoE_detected_controller_type = MEBA_POE_PD77010_CONTROLLER_TYPE;
        private_data->status.global.eDetected_poe_firmware_type = MEBA_POE_FIRMWARE_TYPE_GEN7_BT;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "detected poe firmware: pd69210 GEN7 BT firmware");
        break;
    }
    default: {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Unknown detected poe firmware: %d",
              tSoftware_version.product_number);
        break;
    }
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "private_data->is_bt=%d, ePoE_detected_controller_type=%d",
          private_data->is_bt, ePoE_detected_controller_type);

    // set poe firmware file depend on controller type (PD69200, PD69210, PD69220) and software
    // required BT/Legacy

    if (ePoE_detected_controller_type == MEBA_POE_PD77010_CONTROLLER_TYPE) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "loaded poe firmware: pd77010 BT firmware");
        private_data->builtin_firmware = "/etc/mscc/poe/firmware/pd77010_bt_firmware.hex";
        private_data->status.global.poe_file.prod_number = ePD77010_BT;
    }

    if (!microsemi_firmware) {
        struct stat st;

        // check valid builtin_firmware file
        if (private_data->builtin_firmware == NULL) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Error: builtin_firmware is null");
            return MESA_RC_ERROR;
        }

        if ((fd = open(private_data->builtin_firmware, O_RDONLY)) < 0) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not open %s for reading",
                  private_data->builtin_firmware);
            return MESA_RC_ERROR;
        }

        if (fstat(fd, &st) < 0) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not determine size of %s",
                  private_data->builtin_firmware);
            close(fd);
            return MESA_RC_ERROR;
        }
        mapped_memory_size = (((st.st_size - 1) / getpagesize()) + 1) * getpagesize(); // Round up

        if ((mapped_memory = mmap(NULL, mapped_memory_size, PROT_READ, MAP_PRIVATE, fd, 0)) ==
            MAP_FAILED) {
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not map %s", private_data->builtin_firmware);
        }
        microsemi_firmware = mapped_memory;
    }

    HexFileInfo_t tFileInfo;
    if (!get_firmware_file_info(inst, microsemi_firmware, &tFileInfo))
        return FALSE;

    private_data->status.global.poe_file.sw_version_H = tFileInfo.firmware_H;
    private_data->status.global.poe_file.sw_version_L = tFileInfo.firmware_L;

    private_data->status.global.poe_file.build_H = tFileInfo.firmware_build_H;
    private_data->status.global.poe_file.build_L = tFileInfo.firmware_build_L;

    private_data->status.global.poe_file.param_number = tFileInfo.param;
    private_data->status.global.poe_file.app_hw_type_number = tFileInfo.app_hardware_type;

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "detected: 0x%X - %d.%d.%d build: %d.%d, file: 0x%X - %d.%d.%d build: %d.%d",
          tSoftware_version.product_number, tSoftware_version.sw_version_H,
          tSoftware_version.sw_version_L, tSoftware_version.param_number, tSoftware_version.build_H,
          tSoftware_version.build_L, private_data->status.global.poe_file.prod_number,
          private_data->status.global.poe_file.sw_version_H,
          private_data->status.global.poe_file.sw_version_L,
          private_data->status.global.poe_file.param_number,
          private_data->status.global.poe_file.build_H,
          private_data->status.global.poe_file.build_L);

    if (inst->capabilities & MEBA_POE_CTRL_EMBEDDED) {
        // Controller software is part of IStaX, so version match by definition
        return true;
    }

    if ((private_data->status.global.poe_file.sw_version_H == tSoftware_version.sw_version_H) &&
        (private_data->status.global.poe_file.sw_version_L == tSoftware_version.sw_version_L) &&
        (private_data->status.global.poe_file.param_number == tSoftware_version.param_number) &&
        (private_data->status.global.poe_file.build_H == tSoftware_version.build_H) &&
        (private_data->status.global.poe_file.build_L == tSoftware_version.build_L)) {
        return true;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Different PoE MCU firmware versions, found 0x%X - %d.%d.%d ,expecting (file) 0x%X - %d.%d.%d",
              tSoftware_version.product_number, tSoftware_version.sw_version_H,
              tSoftware_version.sw_version_L, tSoftware_version.param_number,
              private_data->status.global.poe_file.prod_number,
              private_data->status.global.poe_file.sw_version_H,
              private_data->status.global.poe_file.sw_version_L,
              private_data->status.global.poe_file.param_number);
        return false;
    }
}

// return values:
// - MESA_RC_OK                             : No PD69200 chip found, don't do
// anything
// - MESA_RC_ERR_POE_FIRMWARE_IS_UP_TO_DATE : firmware is up to date
// - MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED     : firmware update needed
static mesa_rc meba_poe_pd_prepare_firmware_upgrade(const meba_poe_ctrl_inst_t *const inst,
                                                    mesa_bool_t                       version_check,
                                                    size_t                            firmware_size,
                                                    const char *microsemi_firmware)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "%s: Enter for instance %s chip_state= %d , version_check= %d", __FUNCTION__,
          inst->adapter_name, chip_state, version_check);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING,
              "%s: No PD chip found, don't do anything, chip_state=%d", inst->adapter_name,
              chip_state);
        return MESA_RC_OK; // No PD69200 chip found, don't do anything
    }

    if (version_check) {
        if (is_firmware_version_identical(inst, microsemi_firmware)) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: Firmware upgrade not needed - versions identical",
                  inst->adapter_name);
            return MESA_RC_ERR_POE_FIRMWARE_IS_UP_TO_DATE;
        }
    }

    meba_poe_pd_set_chipset(inst, MEBA_POE_FIRMWARE_UPGRADE);
    return MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED;
}

// return values:
// MESA_RC_OK : No PD69200 chip found, don't do anything
// MESA_RC_ERROR : firmware file or driver error
static mesa_rc meba_poe_pd_firmware_upgrade(const meba_poe_ctrl_inst_t *const inst,
                                            mesa_bool_t                       reset,
                                            size_t                            firmware_size,
                                            const char                       *microsemi_firmware)
{
    mesa_rc     rc = MESA_RC_ERROR;
    uint8_t     buf[PD_BUFFER_SIZE];
    uint32_t    byte_cnt = 0;
    uint8_t     progress = 0;
    uint8_t     prev_progress = 255;
    const char *byteArr;
    uint8_t     line[LINE_SIZE_MAX];
    uint8_t     line_index;
    int         fd = -1;
    size_t      mapped_memory_size = 0;
    char       *mapped_memory = NULL;

    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: Enter %d", __FUNCTION__, meba_poe_pd_get_chipset(inst));

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_FIRMWARE_UPGRADE) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "No PoE chip was found, %s(): val: %d", __func__,
              chip_state);
        return MESA_RC_OK; // No PD69200 chip found, don't do anything
    }

    // send get software version telemetry to check whether we have a valid
    // firmware
    software_version_t tSoftware_version;
    mesa_rc            valid = meba_poe_pd_get_software_version(inst, &tSoftware_version);

    if (private_data->tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN7_BT) {
        if (!microsemi_firmware) { // Use built-in firmware
            struct stat st;

            // check valid builtin_firmware file
            if (private_data->builtin_firmware == NULL) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Error: builtin_firmware is null");
                return MESA_RC_ERROR;
            }

            if ((fd = open(private_data->builtin_firmware, O_RDONLY)) < 0) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not open %s for reading",
                      private_data->builtin_firmware);
                return MESA_RC_ERROR;
            }

            if (fstat(fd, &st) < 0) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not determine size of %s",
                      private_data->builtin_firmware);
                close(fd);
                return MESA_RC_ERROR;
            }

            firmware_size = st.st_size;

            mapped_memory_size =
                (((st.st_size - 1) / getpagesize()) + 1) * getpagesize(); // Round up

            if ((mapped_memory = mmap(NULL, mapped_memory_size, PROT_READ, MAP_PRIVATE, fd, 0)) ==
                MAP_FAILED) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not map %s",
                      private_data->builtin_firmware);
                close(fd);
                return MESA_RC_ERROR;
            }
            microsemi_firmware = mapped_memory;
        }

        rc = Burn_gen7(inst, microsemi_firmware, firmware_size);
        if (rc == MESA_RC_OK) {
            DEBUG(inst, MEBA_TRACE_LVL_WARNING, "OK");
        } else {
            DEBUG(inst, MEBA_TRACE_LVL_WARNING, "FAILED");
            return MESA_RC_ERROR;
        }

    } else {
        if (valid == MESA_RC_OK) { // Valid firmware exists
            // Section 5.1
            uint8_t download[] = {0x01,       0x01,       0xFF,       0x99,       0x15,
                                  0x16,       0x16,       0x99,       DUMMY_BYTE, DUMMY_BYTE,
                                  DUMMY_BYTE, DUMMY_BYTE, DUMMY_BYTE, 0x03,       0xFA};
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Valid firmware - start download");
            char *fname = "DOWNLOAD_COMMAND";
            if (MESA_RC_OK != pd_tx_rx(inst, __FUNCTION__, __LINE__, download, fname)) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "TX failed");
                return MESA_RC_ERROR;
            }
        } else {                              // Invalid or non-existing firmware
            pd_rd(inst, buf, PD_BUFFER_SIZE); // clear RX buffer
            pd_rd(inst, buf, PD_BUFFER_SIZE); // clear RX buffer
            // Section 5.2
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Invalid firmware - start download");
            pd69200_sendEnter(inst);
        }

        VTSS_MSLEEP(2000);                    // Take a good long nap, otherwise the PoE module can
                                              // cause the entire system to reset
        pd69200_firm_update_rd(inst, buf, 5); // read TPE\r\n - Section 5.1 - step 2
        if ((buf[0] != 'T') || (buf[1] != 'P') || (buf[2] != 'E')) {
            DEBUG(inst, MEBA_TRACE_LVL_WARNING, "No TPE!");
            // Reset - Section 5.1 - step 9
            goto error_out;
        }

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Sending 'E' - erasing memory - Section 5.1 - step 3");
        buf[0] = 'E';
        (void)pd_wr(inst, buf, 1, "E");
        VTSS_MSLEEP(100);
        pd69200_firm_update_rd(inst, buf, 5); // read TOE\r\n - Section 5.1 - step 3;
        if ((buf[0] != 'T') || (buf[1] != 'O') || (buf[2] != 'E')) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "No TOE!");
            goto error_out;
        }

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
              "Erasure may last up to 5 seconds. - Section 5.1 - step 4");
        VTSS_MSLEEP(5000);

        pd69200_firm_update_rd(inst, buf, 4); // read TE\r\n - Section 5.1 - step 4
        if ((buf[0] != 'T') || (buf[1] != 'E')) {
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "No TE!");
            goto error_out;
        }
        VTSS_MSLEEP(100);

        pd69200_firm_update_rd(inst, buf, 5); // read TPE\r\n - Section 5.1 - step 4
        if ((buf[0] != 'T') || (buf[1] != 'P') || (buf[2] != 'E')) {
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "No TPE!");
            goto error_out;
        }

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Sending 'P' - program memory - Section 5.1 - step 5");
        buf[0] = 'P';
        (void)pd_wr(inst, buf, 1, "P");
        VTSS_MSLEEP(100);
        pd69200_firm_update_rd(inst, buf, 5); // read TOP\r\n - Section 5.1 - step 5
        if ((buf[0] != 'T') || (buf[1] != 'O') || (buf[2] != 'P')) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "No TOP");
            goto error_out;
        }

        if (!microsemi_firmware) { // Use built-in firmware
            struct stat st;

            // check valid builtin_firmware file
            if (private_data->builtin_firmware == NULL) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Error: builtin_firmware is null");
                return MESA_RC_ERROR;
            }

            if ((fd = open(private_data->builtin_firmware, O_RDONLY)) < 0) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not open %s for reading",
                      private_data->builtin_firmware);
                return MESA_RC_ERROR;
            }

            if (fstat(fd, &st) < 0) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not determine size of %s",
                      private_data->builtin_firmware);
                close(fd);
                return MESA_RC_ERROR;
            }
            firmware_size = st.st_size;

            mapped_memory_size =
                (((st.st_size - 1) / getpagesize()) + 1) * getpagesize(); // Round up

            if ((mapped_memory = mmap(NULL, mapped_memory_size, PROT_READ, MAP_PRIVATE, fd, 0)) ==
                MAP_FAILED) {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Could not map %s",
                      private_data->builtin_firmware);
                close(fd);
                return MESA_RC_ERROR;
            }
            microsemi_firmware = mapped_memory;
        }

        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Updating PoE firmware");

        // If greater than 127 then we have reached end of file
        while ((byte_cnt < firmware_size) && (*microsemi_firmware <= 127)) {

            byteArr = microsemi_firmware;

            // Print out progress
            progress = (byte_cnt * 10) / firmware_size;
            if (progress != prev_progress) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "PoE Firmware update progress:%d %%",
                      progress * 10);
                prev_progress = progress;
            }

            if (byteArr[0] == 10) {
                DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Skipping LF (Line Feed)");
                microsemi_firmware++;
                byte_cnt++;
                byteArr = microsemi_firmware;
            }

            if (byteArr[0] != 'S') {
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Line should start with S byteArr[0]:0x%X",
                      byteArr[0]);
                break;
            }

            if (byteArr[1] == '0') { // skip line that starts with "S0"
                DEBUG(inst, MEBA_TRACE_LVL_NOISE, "Skipping lines starting with S0");

                // If greater than 127 then we have reached end of file
                while (*microsemi_firmware != '\n' && *microsemi_firmware < 127 &&
                       byte_cnt <= firmware_size) {
                    byte_cnt++;
                    DEBUG(inst, MEBA_TRACE_LVL_NOISE,
                          "Skipping S0 lines microsemi_firmware:0x%X, byte_cnt:%u",
                          *microsemi_firmware, byte_cnt);
                    microsemi_firmware++;
                }

                // Lines Starting with S3 or S7
            } else if (byteArr[1] == '3' || byteArr[1] == '7') {
                DEBUG(inst, MEBA_TRACE_LVL_NOISE,
                      "Lines Starting with S3 or S7 - Section 5.1 - step 6");

                line_index = 0;
                // If greater than 127 then we have reached end of file
                while (*microsemi_firmware != '\n' && *microsemi_firmware < 127 &&
                       byte_cnt <= firmware_size) {
                    line[line_index++] = *microsemi_firmware;
                    microsemi_firmware++;
                    byte_cnt++;
                }
                microsemi_firmware++; // For the "\n"
                byte_cnt++;

                DEBUG(inst, MEBA_TRACE_LVL_NOISE, "Writing new line - byte_cnt=%u", byte_cnt);
                line[line_index++] = '\n';
                line[line_index] = 0;

                (void)pd_wr(inst, line, line_index,
                            "line"); // Write the line - Section 5.1 - step 6
                // T_NG_HEX(VTSS_TRACE_GRP_CUSTOM, line, line_index);

                pd69200_firm_update_rd(inst, buf, 4); // reading T*\r\n or TP\r\n -
                                                      // Section 5.1 - step 6

                if (buf[0] == 'T' && buf[1] == '*') { // if read T*\r\n
                    DEBUG(inst, MEBA_TRACE_LVL_NOISE, "NOT END of File");
                } else if (buf[0] == 'T' && buf[1] == 'P') { // if read TP\r\n
                    DEBUG(inst, MEBA_TRACE_LVL_NOISE,
                          "END of File"); // Reset - Section 5.1 - step 7
                    DEBUG(inst, MEBA_TRACE_LVL_INFO, "PoE Firmware update progress:100 %%");
                    break; // end of file
                } else {
                    DEBUG(inst, MEBA_TRACE_LVL_ERROR, "No Ack");
                    rc = MESA_RC_ERROR;
                    goto error_out;
                }

            } else {
                // Unknown Sx number
                DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Unknown start value S=%d", byteArr[1]);
                break;
            }
        }

        // Wait 400ms - Section 5.1 - step 8
        VTSS_MSLEEP(2000); // Take a good long nap, otherwise the PoE module can
                           // cause the entire system to reset

        // Reset - Section 5.1 - step 9
        buf[0] = 'R';
        buf[1] = 'S';
        buf[2] = 'T';
        MESA_RC(pd_wr(inst, buf, 3, "RST"));

        VTSS_MSLEEP(10000);
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "Download succeeded");
    }

    uint8_t     buf_rx[PD_BUFFER_SIZE];
    mesa_bool_t ePOE_BOOL_Is_system_status = false;

    bt_system_status_t tBT_System_Status;
    tBT_System_Status.eGen6_bt_boot_up_error = eBoot_bt_gen6__Unknown_error;

    // check for emerging system status
    rc = get_15_bytes_comm_protocol_reply(inst, buf_rx, 255, &ePOE_BOOL_Is_system_status,
                                          &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "POE_BOOL_Is_system_status=%d ,Telemetry_gen6_bt_Boot_Up_Error=%s",
          ePOE_BOOL_Is_system_status,
          telemetry_bt_gen6_boot_up_error_txt[tBT_System_Status.eGen6_bt_boot_up_error]);

    if (ePOE_BOOL_Is_system_status == true) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "System status emerging detected");

        if (tBT_System_Status.eGen6_bt_boot_up_error != eBoot_bt_gen6__Unknown_error) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Boot_Up_Error detected");

            private_data->IsBootError = true;
            private_data->eTelemetry_bt_gen6_boot_up_error =
                tBT_System_Status.eGen6_bt_boot_up_error;
            memcpy(private_data->buf_rx, buf_rx, PD_BUFFER_SIZE);
        }
    }

    // check for error in case of missing poe chipset
    if (rc == MESA_RC_ERROR) {
        // This is where we end if there are no PoE board detected.
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 No PoE chipset detected. rc=MESA_RC_ERROR");
        return MESA_RC_ERROR;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 PoE chipset detected");

    meba_poe_pd_set_chipset(inst, MEBA_POE_CHIPSET_FOUND);

error_out:
    if (fd >= 0) {
        if (mapped_memory) {
            munmap(mapped_memory, mapped_memory_size);
        }
        close(fd);
    }

    return rc;
}

//--------------------
// Public Functions
//-------------------

mesa_rc meba_poe_ctrl_pd69200_prebt_globals_cfg_set(const meba_poe_ctrl_inst_t *const inst,
                                                    meba_poe_global_cfg_t            *cfg_global)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_global_cfg_t *current_global_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.global);

    current_global_cfg->global_ignore_pd_auto_class_request =
        cfg_global->global_ignore_pd_auto_class_request;
    current_global_cfg->global_legacy_pd_class_mode = cfg_global->global_legacy_pd_class_mode;

    if ( // cfg_global->power_supply_poe_limit_w       != 0 &&
        current_global_cfg->power_supply_poe_limit_w == cfg_global->power_supply_poe_limit_w &&
        current_global_cfg->legacy_detect == cfg_global->legacy_detect) {
        return MESA_RC_OK;
    }

    current_global_cfg->power_supply_poe_limit_w = cfg_global->power_supply_poe_limit_w;
    current_global_cfg->legacy_detect = cfg_global->legacy_detect;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "PREBT Update configuration for controller");

    uint8_t supports_legacy_detection;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SUPPORTS_LEGACY_DETECTION_0x01,
                                            &supports_legacy_detection,
                                            "supports_legacy_detection")); // Supports Legacy
                                                                           // detection.
    if (supports_legacy_detection != cfg_global->legacy_detect) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst,
                                                INDV_MASK_PREBT_SUPPORTS_LEGACY_DETECTION_0x01,
                                                cfg_global->legacy_detect));
    }

    uint16_t power_consumption_w;
    uint16_t max_shutdown_voltage_dv;
    uint16_t min_shutdown_voltage_dv;
    uint8_t  guard_band;
    uint8_t  bank;
    uint16_t power_limit_w;

    MESA_RC(pd_get_power_supply_parameters(inst, &power_consumption_w, &max_shutdown_voltage_dv,
                                           &min_shutdown_voltage_dv, &guard_band, &bank,
                                           &power_limit_w));

    if ((guard_band != 0x2) || (power_limit_w != cfg_global->power_supply_poe_limit_w)) {
        power_limit_w = cfg_global->power_supply_poe_limit_w;
        guard_band = 0x2; // We set guard to 2W in order to get priority to take
                          // over as soon as possible.

        MESA_RC(meba_poe_pd_set_power_banks(inst, bank, power_limit_w, max_shutdown_voltage_dv,
                                            min_shutdown_voltage_dv, guard_band));
    }

    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd69200_prebt_port_cfg_set(const meba_poe_ctrl_inst_t *const inst,
                                                 meba_poe_port_handle_t            handle,
                                                 meba_poe_port_cfg_t              *req_port_cfg)
{
    uint8_t channel = handle;

    meba_poe_port_private_status_t *current_port_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.ports[handle]);

    // handle cases when poe configuration was changes during sync process on
    // first run on startup where poe conf is different from the poe mcu
    // configuration
    if (poe_controller[inst->index].save_poe_param_once && (handle == 0) &&
        poe_controller[inst->index].save_poe_param_flag) {
        poe_controller[inst->index].save_poe_param_once = FALSE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s, port=%d, save synced poe prebt parameters on startup",
              __FUNCTION__, handle);
        meba_poe_ctrl_pd_save_command(inst);
    }

    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    // check port index < port_map_length
    if (handle >= inst->port_map_length) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid handle=%d", __FUNCTION__, handle);
        return MESA_RC_ERROR;
    }

    // check port < max poe ports
    if (handle >= inst->port_poe_length) {
        DEBUG(inst, MEBA_TRACE_LVL_NOISE, "%s Failed", __FUNCTION__);
        return MESA_RC_OK;
    }

    // not a poe port
    if (!(inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_POE)) {
        DEBUG(inst, MEBA_TRACE_LVL_NOISE, "%s Not PoE port=%d", __FUNCTION__, handle);
        return MESA_RC_ERR_PARM;
    }

    if ((port_cfg->enable == req_port_cfg->enable) &&
        (port_cfg->priority == req_port_cfg->priority) &&
        (port_cfg->bPoe_legacy_mode == req_port_cfg->bPoe_legacy_mode)) {
        return MESA_RC_OK;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "Update PREBT configuration for controller port %2d , EnDis(%d->%d): %8s -> %8s , priority(%d->%d): %4s -> %4s , bPoe_plus_mode(%d->%d): %8s -> %8s",
          handle, port_cfg->enable, req_port_cfg->enable, port_cfg->enable ? "Enabled" : "Disabled",
          req_port_cfg->enable ? "Enabled" : "Disabled", port_cfg->priority, req_port_cfg->priority,
          (port_cfg->priority == MEBA_POE_PORT_PD_POWER_PRIORITY_CRITICAL) ? "crit"
          : (port_cfg->priority == MEBA_POE_PORT_PD_POWER_PRIORITY_HIGH)   ? "high"
                                                                           : "low",
          (req_port_cfg->priority == MEBA_POE_PORT_PD_POWER_PRIORITY_CRITICAL) ? "crit"
          : (req_port_cfg->priority == MEBA_POE_PORT_PD_POWER_PRIORITY_HIGH)   ? "high"
                                                                               : "low",
          port_cfg->bPoe_legacy_mode, req_port_cfg->bPoe_legacy_mode,
          (port_cfg->bPoe_legacy_mode) ? "Enabled" : "Disabled",
          (req_port_cfg->bPoe_legacy_mode) ? "Enabled" : "Disabled");

    // set flag to read status form this port
    poe_controller[inst->index].conf_all_ports_event_cause[handle] = true;

    uint8_t enable = 0; // Disable
    if (req_port_cfg->enable) {
        enable = 1; // Enable
    }

    // port legacy should be enabled and the legacy feature will be enabled and
    // disabled by the global legacy individual mask
    uint8_t disable_legacy_support = 0; // port legacy enabled

    // Port Type -  standard= AT complient(1), Plus= POH(2)
    //  0 - IEEE802.3AF operation;
    //  1 - IEEE802.3AF/AT operation;
    //  2 - POH operation.
    uint8_t port_type = (req_port_cfg->bPoe_legacy_mode ? 2 : 1); // 2= POH, 1= AT

    if ((current_port_status->port_status.port_type_prebt_af_at_poh != port_type) ||
        (current_port_status->port_status.enable != enable)) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Update PREBT configuration for controller port %2d, bPoe_plus_mode(%d->%d), EnDis(%d->%d)",
              handle, current_port_status->port_status.port_type_prebt_af_at_poh, port_type,
              current_port_status->port_status.enable, enable);

        // if we get here - we have to set parameters, lets sign the flag to
        // operate once save poe command
        poe_controller[inst->index].save_poe_param_flag = TRUE;

        MESA_RC(meba_poe_pd69200_prebt_set_enable_disable_channels(inst, channel, enable,
                                                                   disable_legacy_support,
                                                                   port_type));
    }

    uint8_t pd69200_priority = 3; // Default to low priority

    // Type conversion -- See section 4.5.16 in PD69200 user guide
    switch (req_port_cfg->priority) {
    case MEBA_POE_PORT_PD_POWER_PRIORITY_LOW:      pd69200_priority = 3; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_HIGH:     pd69200_priority = 2; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_CRITICAL: pd69200_priority = 1; break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Unknown priority: %d", __FUNCTION__,
              req_port_cfg->priority);
    }

    MESA_RC(meba_poe_pd69200_prebt_set_port_priority(inst, channel, pd69200_priority));

    *port_cfg = *req_port_cfg;
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_do_reset(const meba_poe_ctrl_inst_t *const inst)
{
    uint8_t            buf_rx[PD_BUFFER_SIZE];
    mesa_bool_t        bIs_poe_system_status = false;
    bt_system_status_t tBT_System_Status;

    // Empty i2c buffer.
    uint8_t dummy;
    int     i = 30;
    while (i--) {
        pd_rd(inst, &dummy, 1);
    }

    MESA_RC(meba_poe_ctrl_pd_reset_command(inst));

    // wait for system status telemetry on startup
    VTSS_MSLEEP(4000);

    // check for emerging system status
    mesa_rc rc = get_15_bytes_comm_protocol_reply(inst, buf_rx, 255, &bIs_poe_system_status,
                                                  &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "POE_BOOL_Is_system_status=%d", bIs_poe_system_status);

    if (bIs_poe_system_status == true) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "System status emerging detected");
    }

    // check for error in case of missing poe chipset
    if (rc == MESA_RC_ERROR) {
        // This is where we end if there are no PoE board detected.
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 No PoE chipset detected. rc=MESA_RC_ERROR");
        return MESA_RC_ERROR;
    }

    (void)get_seq_num(true); // Reset the sequence number
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_version_get(const meba_poe_ctrl_inst_t *const inst,
                                     uint32_t                          max_size,
                                     char                             *value)
{
    software_version_t    tSoftware_version;
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    MESA_RC(meba_poe_pd_get_software_version(inst, &tSoftware_version));

    if (private_data->tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN7_BT) {
        snprintf(
            value, max_size,
            "HW Version:%d, poe mcu type:%d, sw ver:%02d.%d, param#:%d, build=%d.%d, internal sw#=%d, boot version=%d",
            tSoftware_version.hw_version, tSoftware_version.product_number,
            tSoftware_version.sw_version_H, tSoftware_version.sw_version_L,
            tSoftware_version.param_number, tSoftware_version.build_H, tSoftware_version.build_L,
            tSoftware_version.internal_sw_number, tSoftware_version.boot_version);
    } else { // GEN6
        snprintf(
            value, max_size,
            "HW Version:%d, poe mcu type:%d, sw ver:%02d.%d, param#:%d, build=%d, internal sw#=%d, Asic Patch#=%d",
            tSoftware_version.hw_version, tSoftware_version.product_number,
            tSoftware_version.sw_version_H, tSoftware_version.sw_version_L,
            tSoftware_version.param_number, tSoftware_version.build_L,
            tSoftware_version.internal_sw_number, tSoftware_version.boot_version);
    }

    return MESA_RC_OK;
}

mesa_rc print_indv_masks_prebt(const meba_poe_ctrl_inst_t *const inst,
                               meba_poe_indv_mask_prebt_t       *im_prebt)
{
    //-- PREBT individual masks - individual mask configure by user defaults

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "PREBT individual masks - individual mask configure by user defaults:");

    // Turn off lowest priority port, when a higher priority has a PD connected,
    // see section 4.5.10
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_IGNORE_HIGHER_PRIORITY_0x00,
                                            &im_prebt->prebt_ignore_higher_priority,
                                            "PREBT- ignore_higher_priority"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- ignore_higher_priority=%d",
          im_prebt->prebt_ignore_higher_priority);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SUPPORTS_LEGACY_DETECTION_0x01,
                                            &im_prebt->prebt_supports_legacy_detection,
                                            "PREBT- supports_legacy_detection"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- supports_legacy_detection=%d",
          im_prebt->prebt_supports_legacy_detection);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SUPPORTS_BACKOFF_0x11,
                                            &im_prebt->prebt_supports_backoff,
                                            "PREBT- supports_backoff"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- supports_backoff=%d",
          im_prebt->prebt_supports_backoff);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_LED_STREAM_TYPE_0x16,
                                            &im_prebt->prebt_led_stream_type,
                                            "PREBT- LED_stream_type"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- LED_stream_type=%d", im_prebt->prebt_led_stream_type);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_MESSAGE_READY_NOTIFY_0x1E,
                                            &im_prebt->prebt_message_ready_notify,
                                            "PREBT- message_ready_notify"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- message_ready_notify=%d",
          im_prebt->prebt_message_ready_notify);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_LAYER2_LLDP_ENABLE_0x2E,
                                            &im_prebt->prebt_layer2_lldp_enable,
                                            "PREBT- Layer2_LLDP_enable"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- Layer2_LLDP_enable=%d",
          im_prebt->prebt_layer2_lldp_enable);

    // Allow the priority to be fetched from lldp
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_LAYER2_PRIORITY_BY_PD_0x2F,
                                            &im_prebt->prebt_layer2_priority_by_PD,
                                            "PREBT- layer2_priority_by_PD"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- layer2_priority_by_PD=%d",
          im_prebt->prebt_layer2_priority_by_PD);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_MATRIX_SUPPORT_4P_0x34,
                                            &im_prebt->prebt_matrix_support_4p,
                                            "PREBT- matrix_support_4p"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- matrix_support_4p=%d",
          im_prebt->prebt_matrix_support_4p);

    //----- PREBT individual masks - static configuration

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT individual masks - static configuration:");

    MESA_RC(meba_poe_pd_get_individual_mask(inst,
                                            INDV_MASK_PREBT_CLASS4AT_AF_REPORTED_AS_CLASS4_0x12,
                                            &im_prebt->prebt_class4at_af_reported_as_class4,
                                            "PREBT- class4at_AF_reported_as_class4"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- class4at_AF_reported_as_class4=%d",
          im_prebt->prebt_class4at_af_reported_as_class4);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_CLASS_0_EQUAL_AF_0x38,
                                            &im_prebt->prebt_class_0_equal_af,
                                            "PREBT- Class_0_equal_AF"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- Class_0_equal_AF=%d",
          im_prebt->prebt_class_0_equal_af);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SINGLE_DETECTION_FAIL_EVENT_0x46,
                                            &im_prebt->prebt_single_detection_fail_event,
                                            "PREBT- single_detection_fail_event"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- single_detection_fail_event=%d",
          im_prebt->prebt_single_detection_fail_event);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_INVALID_SIG_COUNT_ONCE_0x55,
                                            &im_prebt->prebt_invalid_sig_count_once,
                                            "PREBT- invalid_sig_count_once"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- invalid_sig_count_once=%d",
          im_prebt->prebt_invalid_sig_count_once);

    //----- PREBT individual masks - print value only ------//
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT individual masks - print value only:");

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_PSE_POWERING_PSE_CHECKING_0x1F,
                                            &im_prebt->prebt_pse_powering_pse_checking,
                                            "PREBT- PSE_powering_PSE_checking"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- PSE_powering_PSE_checking=%d",
          im_prebt->prebt_pse_powering_pse_checking);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_ENABLE_ASIC_REFRESH_0x2A,
                                            &im_prebt->prebt_enable_asic_refresh,
                                            "PREBT- Enable_ASIC_Refresh"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- Enable_ASIC_Refresh=%d",
          im_prebt->prebt_enable_asic_refresh);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_CLASS_1_2_3_EQUAL_AF_0x39,
                                            &im_prebt->prebt_class_1_2_3_equal_af,
                                            "PREBT- Class_1_2_3_equal_AF"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- Class_1_2_3_equal_AF=%d",
          im_prebt->prebt_class_1_2_3_equal_af);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_LLDP_BEST_EFFORT_0x47,
                                            &im_prebt->prebt_lldp_best_effort,
                                            "PREBT- LLDP_best_effort"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- LLDP_best_effort=%d",
          im_prebt->prebt_lldp_best_effort);

    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_AUTO_ZONE2_PORT_ACTIVATION_0x49,
                                            &im_prebt->prebt_auto_zone2_port_activation,
                                            "PREBT- Auto_Zone2_port_activation"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- Auto_Zone2_port_activation=%d",
          im_prebt->prebt_auto_zone2_port_activation);

    MESA_RC(meba_poe_pd_get_individual_mask(
        inst, INDV_MASK_PREBT_HOCPP_HIGH_OVER_CURRENT_PULSE_PROTECTION_0x50,
        &im_prebt->prebt_hocpp_high_over_current_pulse_protection,
        "PREBT- HOCPP_high_over_current_pulse_protection"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PREBT- HOCPP_high_over_current_pulse_protection=%d",
          im_prebt->prebt_hocpp_high_over_current_pulse_protection);

    return MESA_RC_OK;
}

mesa_rc print_indv_masks_bt(const meba_poe_ctrl_inst_t *const inst, meba_poe_indv_mask_bt_t *im_BT)
{
    // --------------------- // BT individual masks - individual mask configure
    // by user defaults -------------------- //
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "BT individual masks - individual mask configure by user defaults:");
    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: private_data->tPoE_parameters.tMeba_poe_firmware_type=%d",
          __FUNCTION__, private_data->tPoE_parameters.eMeba_poe_firmware_type);

    if (private_data->tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN6_BT) {
        // Turn off lowest priority port, when a higher priority has a PD connected.
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_IGNORE_HIGHER_PRIORITY_0x00,
                                                &im_BT->bt_ignore_high_priority,
                                                "BT- ignore_high_priority"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- ignore_high_priority=%d",
              im_BT->bt_ignore_high_priority);

        // Support High res detection.
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_SUPPORT_HIGH_RES_DETECTION_0x10,
                                                &im_BT->bt_support_high_res_detection,
                                                "BT- support_high_res_detection"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- support_high_res_detection=%d",
              im_BT->bt_support_high_res_detection);

        // I2C restart enable - Initializes the I2C module system after 10 seconds
        // of inactivity.
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_I2C_RESTART_ENABLE_0x1B,
                                                &im_BT->bt_i2c_restart_enable,
                                                "BT- i2c_restart_enable"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- i2c_restart_enable=%d",
              im_BT->bt_i2c_restart_enable);

        // PSE powering PSE checking
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_PSE_POWERING_PSE_CHECKING_0x1F,
                                                &im_BT->bt_pse_powering_pse_checking,
                                                "BT- pse_powering_pse_checking"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- pse_powering_pse_checking=%d",
              im_BT->bt_pse_powering_pse_checking);
    }

    // Enable port poe led.
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_LED_STREAM_TYPE_0x20,
                                            &im_BT->bt_led_stream_type, "BT- led_stream_type"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- led_stream_type=%d", im_BT->bt_led_stream_type);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: private_data->tPoE_parameters.tMeba_poe_firmware_type=%d",
          __FUNCTION__, private_data->tPoE_parameters.eMeba_poe_firmware_type);

    if (private_data->tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN6_BT) {
        // Layer2 Power Allocation Limit.
        MESA_RC(meba_poe_pd_get_individual_mask(inst,
                                                INDV_MASK_BT_LAYER2_POWER_ALLOCATION_LIMIT_0x2C,
                                                &im_BT->bt_layer2_power_allocation_limit,
                                                "BT- layer2_power_allocation_limit"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- layer2_power_allocation_limit=%d",
              im_BT->bt_layer2_power_allocation_limit);

        // Port LED Blinks at invalid signature or connection-check error.
        MESA_RC(meba_poe_pd_get_individual_mask(
            inst, INDV_MASK_BT_PORT_LED_BLINKS_AT_INVALID_SIGNATURE_OR_CONNECTION_CHECK_ERROR_0x30,
            &im_BT->bt_blinks_at_invalid_signature, "BT- blinks_at_invalid_signature"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- blinks_at_invalid_signature=%d",
              im_BT->bt_blinks_at_invalid_signature);
    }

    // Support adding lldp half priority.
    MESA_RC(meba_poe_pd_get_individual_mask(inst,
                                            INDV_MASK_BT_SUPPORT_ADDING_LLDP_HALF_PRIORITY_0x4F,
                                            &im_BT->bt_support_lldp_half_priority,
                                            "BT- support_lldp_half_priority"));
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- support_lldp_half_priority=%d",
          im_BT->bt_support_lldp_half_priority);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: private_data->tPoE_parameters.tMeba_poe_firmware_type=%d",
          __FUNCTION__, private_data->tPoE_parameters.eMeba_poe_firmware_type);

    if (private_data->tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN6_BT) {
        // HOCPP - high_over Current Pulse Protection
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_HOCPP_0x50, &im_BT->bt_hocpp,
                                                "BT- hocpp"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- hocpp=%d", im_BT->bt_hocpp);

        // BT individual masks - static configuration
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT individual masks - static configuration:");

        // Single detection fail event
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_SINGLE_DETECTION_FAIL_EVENT_0x46,
                                                &im_BT->bt_single_detection_fail_event,
                                                "BT- single detection fail event"));
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT- single_detection_fail_event=%d",
              im_BT->bt_single_detection_fail_event);
    }

    return MESA_RC_OK;
}

//-----------------------------------------------------------------------
// return:
// MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED : poe firmware update
// needed MESA_RC_ERROR : i2c device error MESA_RC_OK - operation succeed
//-----------------------------------------------------------------------
static mesa_rc meba_poe_pd69200_prebt_event_cause_get(const meba_poe_ctrl_inst_t *const inst,
                                                      BT_Event_Cause_t *ptBT_Event_Cause)
{
    // Send request to get bt event cause
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, PREBT_EVENT_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    ptBT_Event_Cause->tSystem_event.vmain_fault = 0;

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d", __FUNCTION__, __LINE__);

    char   *fname = "GET PORT EVENT CAUSE";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s called line %d ,rc=%d", __FUNCTION__, __LINE__, rc);
        return rc;
    }

    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 0, buf[2], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 8, buf[3], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 16, buf[4], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 24, buf[5], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 32, buf[6], 8);
    GetDataPerBit(ptBT_Event_Cause->all_ports_event_cause, 40, buf[7], 8);

    char buffer[500];

    int offset = 0;
    offset += sprintf(buffer + offset, "port event: ");
    for (int i = 0; i < POE_MAX_PORTS; i++) {
        offset +=
            sprintf(buffer + offset, "[%d]=%d", i, ptBT_Event_Cause->all_ports_event_cause[i]);
        if (i < 47) {
            offset += sprintf(buffer + offset, ", ");
        }
    }

    // Print all_ports_event_cause
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s", buffer);

    ptBT_Event_Cause->tSystem_event.vmain_fault = buf[8] & 1;

    ptBT_Event_Cause->tSystem_ok_reg.bit0_Vmain_in_range = buf[10] & 1;
    ptBT_Event_Cause->tSystem_ok_reg.bit1_over_power_indication = (buf[10] >> 1) & 1;
    ptBT_Event_Cause->tSystem_ok_reg.bit2_over_power_indication_in_watts = (buf[10] >> 2) & 1;

    return MESA_RC_OK;
}

mesa_bool_t run_all_individual_masks_once_on_startup = true;
int         read_all_ports_once_at_startup = 0;

static mesa_rc meba_poe_ctrl_pd_globals_status_get(const meba_poe_ctrl_inst_t *const inst,
                                                   meba_poe_status_t                *status)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);
    meba_poe_status_t    *current_status = &(private_data->status.global);

    current_status->poe_power_source = MEBA_POE_POWER_SOURCE_PRIMARY;
    current_status->i2c_tx_error_counter = private_data->status.global.i2c_tx_error_counter;

    current_status->prod_number_detected = private_data->status.global.prod_number_detected;

    current_status->sw_version_H_detected = private_data->status.global.sw_version_H_detected;
    current_status->sw_version_L_detected = private_data->status.global.sw_version_L_detected;

    current_status->poe_file = private_data->status.global.poe_file;

    current_status->param_number_detected = private_data->status.global.param_number_detected;

    current_status->build_L = private_data->status.global.build_L;
    current_status->build_H = private_data->status.global.build_H;

    current_status->internal_sw_number = private_data->status.global.internal_sw_number;
    current_status->asic_patch_number = private_data->status.global.asic_patch_number;

    current_status->ePoE_controller_type = private_data->status.global.ePoE_controller_type;
    current_status->is_bt = private_data->is_bt;

    current_status->adc_value = 0;

    current_status->max_number_of_poe_ports = inst->port_poe_length;
    // adc value supported only on PoE BT mode in versions above 3.55
    if ((private_data->status.global.eDetected_poe_firmware_type ==
         MEBA_POE_FIRMWARE_TYPE_GEN6_BT) ||
        (private_data->status.global.eDetected_poe_firmware_type ==
         MEBA_POE_FIRMWARE_TYPE_GEN7_BT)) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s ,get BT globals_status info", __FUNCTION__);

        MESA_RC(meba_poe_pd_bt_event_cause_get(inst,
                                               &(poe_controller[inst->index].tBT_event_cause)));
        current_status->vmain_out_of_range =
            poe_controller[inst->index].tBT_event_cause.tSystem_event.vmain_fault;

        if (read_all_ports_once_at_startup < 3) {
            read_all_ports_once_at_startup++;
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
                  "%s called line %d, force reading from all ports cycle: %d", __FUNCTION__,
                  __LINE__, read_all_ports_once_at_startup);
            // Set all elements to TRUE
            for (int i = 0; i < POE_MAX_PORTS; i++) {
                poe_controller[inst->index].tBT_event_cause.all_ports_event_cause[i] = TRUE;
            }
        }
        /*
                uint16_t adc_value = 0;

                // reading poe controller adc IO voltage
                mesa_rc rc = meba_poe_pd69200_bt_get_adc_value(inst, &adc_value);
                if (rc == MESA_RC_OK)
                    current_status->adc_value = adc_value;
        */
        MESA_RC(meba_poe_pd69200_get_total_power(inst, true, &(current_status->power_consumption_w),
                                                 &(current_status->calculated_power_w),
                                                 &(current_status->available_power_w),
                                                 &(current_status->power_limit_w),
                                                 &(current_status->power_bank),
                                                 &(current_status->vmain_voltage_dv)));

        if (run_all_individual_masks_once_on_startup) {
            run_all_individual_masks_once_on_startup = false;
            MESA_RC(print_indv_masks_bt(inst, &(current_status->tPoe_individual_mask_info.im_BT)));
        }
    } else if (private_data->status.global.eDetected_poe_firmware_type ==
               MEBA_POE_FIRMWARE_TYPE_GEN6_PREBT) { // PREBT
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s ,get PREBT globals_status info", __FUNCTION__);

        // lets check in which port
        MESA_RC(meba_poe_pd69200_prebt_event_cause_get(inst, &(poe_controller[inst->index]
                                                                   .tBT_event_cause)));
        current_status->vmain_out_of_range =
            poe_controller[inst->index]
                .tBT_event_cause.tSystem_event.vmain_fault; // this bit is set to '1' when Vmain
                                                            // is out of range

        if (read_all_ports_once_at_startup < 3) {
            read_all_ports_once_at_startup++;
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
                  "%s called line %d, force reading from all ports cycle: %d", __FUNCTION__,
                  __LINE__, read_all_ports_once_at_startup);
            // Set all elements to TRUE
            for (int i = 0; i < POE_MAX_PORTS; i++) {
                poe_controller[inst->index].tBT_event_cause.all_ports_event_cause[i] = TRUE;
            }
        }

        // get_total_power
        MESA_RC(meba_poe_pd69200_get_total_power(inst, false,
                                                 &(current_status->power_consumption_w),
                                                 &(current_status->calculated_power_w),
                                                 &(current_status->available_power_w),
                                                 &(current_status->power_limit_w),
                                                 &(current_status->power_bank),
                                                 &(current_status->vmain_voltage_dv)));

        MESA_RC(meba_poe_pd69200_prebt_get_power_supply_measurements(
            inst, &(current_status->vmain_voltage_dv), &(current_status->imain_current_ma)));

        if (run_all_individual_masks_once_on_startup) {
            run_all_individual_masks_once_on_startup = false;
            MESA_RC(print_indv_masks_prebt(inst,
                                           &(current_status->tPoe_individual_mask_info.im_prebt)));
        }
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s ,Unknown poe firmware type (PREBT/BT)",
              __FUNCTION__);
    }

    *status = *current_status;
    return MESA_RC_OK;
}

// true  - matrix is updated
// false - should update matrix
static mesa_rc pd_active_matrix_verify(const meba_poe_ctrl_inst_t *const inst,
                                       uint8_t                           prod_max_poe_ports)
{
    BOOL bNeedToSaveMatrix = FALSE;
    BOOL bMatrixUpdateNeeded = FALSE;

    BOOL continue_to_update = TRUE; // detect the first unsigned port and stop the loop

    for (uint8_t i = 0; (i < POE_MAX_PORTS) && continue_to_update; i++) {
        uint8_t port_a, port_b;
        MESA_RC(meba_poe_pd_get_active_matrix(inst, i, &port_a, &port_b));

        // in case of 2pair port - the port_b which not in use returns the value
        // 78
        if (port_b == 78)
            port_b = 255;

        // check if actual ports matrix configure matches the ports map table -
        // if not return error
        if (i < prod_max_poe_ports) {
            if (inst->port_map[i].poe_capabilities & MEBA_POE_PORT_CAP_POE) {
                // if any of them are not matching - print it's index and return
                // error
                if ((port_a != inst->port_map[i].phys_port_a) ||
                    (port_b != inst->port_map[i].phys_port_b)) {
                    DEBUG(inst, MEBA_TRACE_LVL_INFO,
                          "%s ,matrix param mismatch at logical port index=%d ,port_a(exist=%d ,required=%d) ,port_b(exist=%d ,required=%d)",
                          __FUNCTION__, i, port_a, inst->port_map[i].phys_port_a, port_b,
                          inst->port_map[i].phys_port_b);
                    bMatrixUpdateNeeded = TRUE;
                    port_a = inst->port_map[i].phys_port_a;
                    port_b = inst->port_map[i].phys_port_b;
                }
            } else { // not PoE port - should be 255
                // if any of them are in use - print it's index and return error
                if ((port_a != 255) || (port_b != 255)) {
                    DEBUG(inst, MEBA_TRACE_LVL_INFO,
                          "%s ,matrix param mismatch at logical port index=%d ,not a poe port, port_a(exist=%d, table=%d ,required=255) ,port_b(exist=%d, table=%d, required=255)",
                          __FUNCTION__, i, port_a, inst->port_map[i].phys_port_a, port_b,
                          inst->port_map[i].phys_port_b);
                    bMatrixUpdateNeeded = TRUE;
                    port_a = 255;
                    port_b = 255;
                }
            }
        }
        // check that the rest of the logical ports (max_prod_ports < iPort <
        // POE_MAX_PORTS , covers all PoE firmware logical ports: 48) are
        // ignores (255,255) all of the them shuold be marked as not used
        else //  from prod_max_poe_ports to POE_MAX_PORTS
        {
            // if any of them are in use - print it's index and return error
            if (port_a != 255 || (port_b != 255)) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO,
                      "%s ,matrix param mismatch at logical port index=%d ,not a poe port, port_a(exist=%d, required=255) ,port_b(exist=%d, required=255)",
                      __FUNCTION__, i, port_a, port_b);

                bMatrixUpdateNeeded = TRUE;
                port_a = 255;
                port_b = 255;
            } else if (port_a == 255 && (port_b == 255)) {
                continue_to_update = FALSE;
            }
        }

        if (bMatrixUpdateNeeded) {
            bNeedToSaveMatrix = TRUE;
            bMatrixUpdateNeeded = FALSE;

            // DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): setting matrix, CH=%d
            // ,port_a=%d ,port_b=%d", __FUNCTION__, inst->adapter_name, i
            // ,port_a, port_b);
            MESA_RC(meba_poe_pd_set_temporary_matrix(inst, i, port_a, port_b));
        }
    }

    if (bNeedToSaveMatrix) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s ,matrix needs to be updated", __FUNCTION__);
        return MESA_RC_ERROR;
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s ,matrix is updated", __FUNCTION__);
        return MESA_RC_OK;
    }
}

mesa_rc meba_poe_ctrl_pd_gen6_do_detection(const meba_poe_ctrl_inst_t *const inst)
{
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s) called line %d", __FUNCTION__, inst->adapter_name,
          __LINE__);
    meba_poe_pd_set_chipset(inst, MEBA_POE_NO_CHIPSET_FOUND);

    uint8_t            buf_rx[PD_BUFFER_SIZE];
    mesa_bool_t        ePOE_BOOL_Is_system_status = false;
    bt_system_status_t tBT_System_Status;

    tBT_System_Status.eGen6_bt_boot_up_error = eBoot_bt_gen6__Unknown_error;

    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    // check for emerging system status
    mesa_rc rc = get_15_bytes_comm_protocol_reply(inst, buf_rx, 255, &ePOE_BOOL_Is_system_status,
                                                  &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "POE_BOOL_Is_system_status=%d ,Telemetry_gen6_bt_Boot_Up_Error=%s ,rc=%d",
          ePOE_BOOL_Is_system_status,
          telemetry_bt_gen6_boot_up_error_txt[tBT_System_Status.eGen6_bt_boot_up_error], rc);

    if (ePOE_BOOL_Is_system_status == true) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "System status on startup from app detected");

        // if poe boot sent error message - keep it for later use
        if (tBT_System_Status.eGen6_bt_boot_up_error != eBoot_bt_gen6__Unknown_error) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Boot_Up_Error detected");

            private_data->IsBootError = true;
            private_data->eTelemetry_bt_gen6_boot_up_error =
                tBT_System_Status.eGen6_bt_boot_up_error;
            memcpy(private_data->buf_rx, buf_rx, PD_BUFFER_SIZE);
        }
    }

    // check for error in case of missing poe chipset
    if (rc == MESA_RC_ERROR) {
        // This is where we end if there are no PoE board detected.
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 No PoE chipset detected. Reason: rc: %d", rc);
        return rc;
    }

    // now it can be on of the followed states:
    // - ok
    // - firmware update needed
    // - rx buffer is not empty
    // - communication error - MESA_RC_ERR_POE_COMM_PROT_ERR

    meba_poe_pd_set_chipset(inst, MEBA_POE_CHIPSET_FOUND);

    if (rc == MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 Firmware update required");
        return rc;
    }

    software_version_t tSoftware_version;
    rc = meba_poe_pd_get_software_version(inst, &tSoftware_version);

    // check for error
    if (rc == MESA_RC_ERROR) {
        // This is where we end if there are no PoE board detected.
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "I2C driver error. Reason: rc: %d", rc);
        return rc;
    }

    // extract the assembled PoE Controller from product number - 4 PoE
    // controllers: PD69200, PD69210, PD69220 (, PD69200M)
    if (rc == MESA_RC_OK) {

        switch (tSoftware_version.product_number) {
        case ePD69200_PREBT:
        case ePD69210_PREBT:
        case ePD69220_PREBT:
        case ePD69200M_PREBT: {
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_PREBT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "poe mcu type detected: PREBT firmware=%d",
                  tSoftware_version.product_number);

            uint16_t pInterrupt_register;
            MESA_RC(meba_poe_pd69200_prebt_get_system_status(inst, &pInterrupt_register));

            break;
        }
        case ePD69200_BT:
        case ePD69210_BT:
        case ePD69220_BT:
        case ePD69200M_BT: {
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN6_BT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "poe mcu type detected: BT firmware=%d",
                  tSoftware_version.product_number);

            bt_system_status_t tBT_System_Status;
            MESA_RC(meba_poe_pd69200_gen6_bt_get_bt_system_status(inst, &tBT_System_Status));

            break;
        }
        case ePD77010_BT_SW:
        case ePD77010_BT:    {
            private_data->status.global.eDetected_poe_firmware_type =
                MEBA_POE_FIRMWARE_TYPE_GEN7_BT;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "poe mcu type detected: GEN7 BT firmware=%d",
                  tSoftware_version.product_number);

            bt_system_status_t tBT_System_Status;
            MESA_RC(meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status));

            break;
        }
        default: {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Unknown detected poe mcu type=%d",
                  tSoftware_version.product_number);
            return MESA_RC_ERROR;
        }
        }

        switch (tSoftware_version.product_number) {
        case ePD69200_PREBT:
        case ePD69200_BT:    {
            private_data->status.global.ePoE_controller_type = MEBA_POE_PD69200_CONTROLLER_TYPE;
            break;
        }
        case ePD69210_PREBT:
        case ePD69210_BT:    {
            private_data->status.global.ePoE_controller_type = MEBA_POE_PD69210_CONTROLLER_TYPE;
            break;
        }
        case ePD69220_PREBT:
        case ePD69220_BT:    {
            private_data->status.global.ePoE_controller_type = MEBA_POE_PD69220_CONTROLLER_TYPE;
            break;
        }
        case ePD69200M_PREBT:
        case ePD69200M_BT:    {
            private_data->status.global.ePoE_controller_type = MEBA_POE_PD69200M_CONTROLLER_TYPE;
            break;
        }
        case ePD77010_BT_SW:
        case ePD77010_BT:    {
            private_data->status.global.ePoE_controller_type = MEBA_POE_PD77010_CONTROLLER_TYPE;
            break;
        }
        default: {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "Unknown detected poe firmware=%d",
                  tSoftware_version.product_number);
            return MESA_RC_ERROR;
        }
        }
    }

    // check return code from 'get system status'
    if (rc == MESA_RC_ERROR) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "I2C device driver error");
        return rc;
    } else if (rc == MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 Firmware update required");
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): STATUS OK", __FUNCTION__, inst->adapter_name);
        meba_poe_status_t *current_status =
            &(((poe_driver_private_t *)(inst->private_data))->status.global);
        MESA_RC(meba_poe_ctrl_pd_version_get(inst, MEBA_POE_VERSION_STRING_SIZE,
                                             current_status->version));
        MESA_RC(pd_gen6_bt_get_serial_number(inst, &current_status->tSN));
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): exit", __FUNCTION__, inst->adapter_name);
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_gen7_do_detection(const meba_poe_ctrl_inst_t *const inst)
{
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s) called line %d", __FUNCTION__, inst->adapter_name,
          __LINE__);
    meba_poe_pd_set_chipset(inst, MEBA_POE_NO_CHIPSET_FOUND);

    uint8_t            buf_rx[PD_BUFFER_SIZE];
    mesa_bool_t        ePOE_BOOL_Is_system_status = false;
    bt_system_status_t tBT_System_Status;

    // tBT_System_Status.eGen6_bt_boot_up_error = eBoot_bt_gen6__Unknown_error;
    tBT_System_Status.eGen7_bt_boot_up_error = eBoot_bt_gen7_0_no_error;

    poe_driver_private_t *private_data = (poe_driver_private_t *)(inst->private_data);

    // check for emerging system status
    mesa_rc rc = get_15_bytes_comm_protocol_reply(inst, buf_rx, 255, &ePOE_BOOL_Is_system_status,
                                                  &tBT_System_Status);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "POE_BOOL_Is_system_status=%d ,Telemetry_gen7_bt_Boot_Up_Error=%d ,rc=%d",
          ePOE_BOOL_Is_system_status, tBT_System_Status.eGen7_bt_boot_up_error, rc);

    // check for error in case of missing poe chipset
    if (rc == MESA_RC_ERROR) {
        // This is where we end if there are no PoE board detected.
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "No PoE chipset detected. Reason: rc: %d", rc);
        MESA_RC(meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status));
    }

    // now it can be on of the followed states:
    // - ok
    // - firmware update needed
    // - rx buffer is not empty
    // - communication error - MESA_RC_ERR_POE_COMM_PROT_ERR

    meba_poe_pd_set_chipset(inst, MEBA_POE_CHIPSET_FOUND);

    if (rc == MESA_RC_ERR_POE_FIRM_UPDATE_NEEDED) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "PD69200 Firmware update required");
        return rc;
    }

    int         iCount_up = 0;
    mesa_bool_t bApp_state = FALSE;

    do // make sure we are in app mode
    {
        MESA_RC(meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status));

        if (tBT_System_Status.is_boot_mode) {
            if (tBT_System_Status.eGen7_bt_boot_up_error == eBoot_bt_gen7_0_no_error) {
                // we are in app - nothing to do
                bApp_state = TRUE;
            } else if ((tBT_System_Status.eGen7_bt_boot_up_error ==
                        eBoot_bt_gen7_error_2__Boot_Hardware_Type_in_the_Boot_Header) ||
                       (tBT_System_Status.eGen7_bt_boot_up_error ==
                        eBoot_bt_gen7_error_3__Boot_App_Matching_Number_in_the_Boot_Header) ||
                       (tBT_System_Status.eGen7_bt_boot_up_error ==
                        eBoot_bt_gen7_error_10__Application_CRC_error)) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "APP curropted - operate Downlaod");
                return FALSE;
            } else { // resetart and startup from app
                meba_poe_gen7_bt_download_restart_or_download_abort_command(inst);
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "Line %d Download_Restart_Abort_Command 1",
                      __LINE__);
                VTSS_MSLEEP(600);
            }
        } else { // app mode
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "APP mode");
            bApp_state = TRUE;
        }
    } while ((iCount_up++ < 3) && !bApp_state);

    if (!bApp_state) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "boot status error=%s",
              telemetry_bt_gen7_boot_up_error_txt[tBT_System_Status.eGen7_bt_boot_up_error]);
        return MESA_RC_ERROR;
    }

    software_version_t tSoftware_version;
    rc = meba_poe_pd_get_software_version(inst, &tSoftware_version);

    // check for error
    if (rc == MESA_RC_ERROR) {
        // This is where we end if there are no PoE board detected.
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "I2C driver error. Reason: rc: %d", rc);
        return rc;
    }

    switch (tSoftware_version.product_number) {
    case ePD77010_BT_SW:
    case ePD77010_BT:    {
        private_data->status.global.eDetected_poe_firmware_type = MEBA_POE_FIRMWARE_TYPE_GEN7_BT;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "poe mcu type detected: GEN7 BT firmware=0x%X",
              tSoftware_version.product_number);
        break;
    }
    default: {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Unknown detected poe mcu type= %d",
              tSoftware_version.product_number);
        return MESA_RC_ERROR;
    }
    }

    switch (tSoftware_version.product_number) {
    case ePD77010_BT_SW:
    case ePD77010_BT:    {
        private_data->status.global.ePoE_controller_type = MEBA_POE_PD77010_CONTROLLER_TYPE;
        break;
    }
    default: {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Unknown detected poe firmware=0x%X",
              tSoftware_version.product_number);
        return MESA_RC_ERROR;
    }
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): STATUS OK", __FUNCTION__, inst->adapter_name);
    meba_poe_status_t *current_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.global);
    MESA_RC(meba_poe_ctrl_pd_version_get(inst, MEBA_POE_VERSION_STRING_SIZE,
                                         current_status->version));
    // MESA_RC(pd_gen6_bt_get_serial_number(inst, &current_status->tSN));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): exit", __FUNCTION__, inst->adapter_name);

    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd69200_prebt_chip_initialization(const meba_poe_ctrl_inst_t *const inst,
                                                        mesa_bool_t interruptible_power,
                                                        int16_t     restart_cause)
{
    mesa_bool_t bChangedFlag = false;
    mesa_bool_t bMatrixUpdatedFlag = false;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s enter", __FUNCTION__);

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_parameters_t tPoE_parameters =
        ((poe_driver_private_t *)(inst->private_data))->tPoE_parameters;
    meba_poe_global_cfg_t *current_global_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.global);

    //--- individual_masks ---//
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): syncing PREBT individual masks parameters",
          __FUNCTION__, inst->adapter_name);

    // Disable i2c ready interrupt
    uint8_t message_ready_notify;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_MESSAGE_READY_NOTIFY_0x1E,
                                            &message_ready_notify, "PREBT- message_ready_notify"));
    if (message_ready_notify != tPoE_parameters.indv_mask_prebt_message_ready_notify_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_PREBT_MESSAGE_READY_NOTIFY_0x1E,
                                                tPoE_parameters
                                                    .indv_mask_prebt_message_ready_notify_default));
        bChangedFlag = true;
    }

    // Turn off lowest priority port, when a higher priority has a PD connected,
    // see section 4.5.10
    uint8_t ignore_higher_priority;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_IGNORE_HIGHER_PRIORITY_0x00,
                                            &ignore_higher_priority,
                                            "PREBT- ignore_higher_priority"));
    if (ignore_higher_priority != tPoE_parameters.indv_mask_prebt_ignore_higher_priority_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_PREBT_IGNORE_HIGHER_PRIORITY_0x00,
                                                tPoE_parameters
                                                    .indv_mask_prebt_ignore_higher_priority_default));
        bChangedFlag = true;
    }

    uint8_t supports_legacy_detection;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SUPPORTS_LEGACY_DETECTION_0x01,
                                            &supports_legacy_detection,
                                            "PREBT- supports_legacy_detection"));
    if (supports_legacy_detection !=
        tPoE_parameters.indv_mask_prebt_supports_legact_detection_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_PREBT_SUPPORTS_LEGACY_DETECTION_0x01,
            tPoE_parameters.indv_mask_prebt_supports_legact_detection_default));
        bChangedFlag = true;
    }

    uint8_t supports_backoff;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SUPPORTS_BACKOFF_0x11,
                                            &supports_backoff, "PREBT- supports_backoff"));
    if (supports_backoff != tPoE_parameters.indv_mask_prebt_supports_backoff_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_PREBT_SUPPORTS_BACKOFF_0x11,
                                                tPoE_parameters
                                                    .indv_mask_prebt_supports_backoff_default));
        bChangedFlag = true;
    }

    uint8_t enable_LLDP_mode;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_LAYER2_LLDP_ENABLE_0x2E,
                                            &enable_LLDP_mode, "PREBT- enable_LLDP_mode"));
    if (enable_LLDP_mode != tPoE_parameters.indv_mask_prebt_layer2_lldp_enable_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_PREBT_LAYER2_LLDP_ENABLE_0x2E,
            tPoE_parameters.indv_mask_prebt_layer2_lldp_enable_default)); // Enable LLDP mode
        bChangedFlag = true;
    }

    uint8_t layer2_priority_by_PD;
    MESA_RC(meba_poe_pd_get_individual_mask(
        inst, INDV_MASK_PREBT_LAYER2_PRIORITY_BY_PD_0x2F, &layer2_priority_by_PD,
        "PREBT- layer2_priority_by_PD")); // Allow the priority to be fetched from lldp
    if (layer2_priority_by_PD != tPoE_parameters.indv_mask_prebt_layer2_priority_by_PD_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_PREBT_LAYER2_PRIORITY_BY_PD_0x2F,
                                                tPoE_parameters
                                                    .indv_mask_prebt_layer2_priority_by_PD_default));
        bChangedFlag = true;
    }

    uint8_t matrix_support_4p;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_MATRIX_SUPPORT_4P_0x34,
                                            &matrix_support_4p,
                                            "PREBT- matrix_support_4p")); // get matrix support 4p
    if (matrix_support_4p != tPoE_parameters.indv_mask_prebt_matrix_support_4P_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_PREBT_MATRIX_SUPPORT_4P_0x34,
            tPoE_parameters
                .indv_mask_prebt_matrix_support_4P_default)); // Allow matrix to support 4p
        bChangedFlag = true;
    }

    uint8_t led_stream_type;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_LED_STREAM_TYPE_0x16,
                                            &led_stream_type, "PREBT- led_stream_type"));
    if (led_stream_type != tPoE_parameters.indv_mask_prebt_led_stream_type_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_PREBT_LED_STREAM_TYPE_0x16,
                                                tPoE_parameters
                                                    .indv_mask_prebt_led_stream_type_default));
        bChangedFlag = true;
    }

    uint8_t class4at_AF_reported_as_class4;
    MESA_RC(meba_poe_pd_get_individual_mask(inst,
                                            INDV_MASK_PREBT_CLASS4AT_AF_REPORTED_AS_CLASS4_0x12,
                                            &class4at_AF_reported_as_class4,
                                            "PREBT- class4at_AF_reported_as_class4"));
    if (class4at_AF_reported_as_class4 !=
        prebt_individual_mask__class4at_AF_reported_as_class4_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_PREBT_CLASS4AT_AF_REPORTED_AS_CLASS4_0x12,
            prebt_individual_mask__class4at_AF_reported_as_class4_default)); // When the port is set
                                                                             // to AF mode, class4
                                                                             // will be reported as
                                                                             // class4, with class
                                                                             // power limit of class0
        bChangedFlag = true;
    }

    uint8_t Class_0_equal_AF;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_CLASS_0_EQUAL_AF_0x38,
                                            &Class_0_equal_AF, "PREBT- Class_0_equal_AF"));
    if (Class_0_equal_AF != prebt_individual_mask__Class_0_equal_AF_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_PREBT_CLASS_0_EQUAL_AF_0x38,
            prebt_individual_mask__Class_0_equal_AF_default)); // Port that was detected as class 0
                                                               // will behave based on port type
                                                               // configuration
        bChangedFlag = true;
    }

    uint8_t single_detection_fail_event;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_SINGLE_DETECTION_FAIL_EVENT_0x46,
                                            &single_detection_fail_event,
                                            "PREBT- single_detection_fail_event"));
    if (single_detection_fail_event != prebt_individual_mask__single_detection_fail_event_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_PREBT_SINGLE_DETECTION_FAIL_EVENT_0x46,
            prebt_individual_mask__single_detection_fail_event_default));
        bChangedFlag = true;
    }

    uint8_t invalid_sig_count_once;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_PREBT_INVALID_SIG_COUNT_ONCE_0x55,
                                            &invalid_sig_count_once,
                                            "PREBT- invalid_sig_count_once"));
    if (invalid_sig_count_once != prebt_individual_mask__invalid_sig_count_once_default) {
        MESA_RC(
            meba_poe_pd_set_individual_mask(inst, INDV_MASK_PREBT_INVALID_SIG_COUNT_ONCE_0x55,
                                            prebt_individual_mask__invalid_sig_count_once_default));
        bChangedFlag = true;
    }

    // Power Management mode of operation
    uint8_t pm1;
    uint8_t pm2;
    uint8_t pm3;
    MESA_RC(meba_poe_pd69200_prebt_get_pm_method(inst, &pm1, &pm2, &pm3));

    if ((pm1 != tPoE_parameters.prebt_pm1_default) || (pm2 != tPoE_parameters.prebt_pm2_default) ||
        (pm3 != tPoE_parameters.prebt_pm3_default)) {
        MESA_RC(meba_poe_pd69200_prebt_set_pm_method(inst, tPoE_parameters.prebt_pm1_default,
                                                     tPoE_parameters.prebt_pm2_default,
                                                     tPoE_parameters.prebt_pm3_default));
        bChangedFlag = true;
    }

    uint16_t power_consumption_w;
    uint16_t max_shutdown_voltage_dv;
    uint16_t min_shutdown_voltage_dv;
    uint8_t  guard_band;
    uint8_t  bank;
    uint16_t power_limit_w;

    MESA_RC(pd_get_power_supply_parameters(inst, &power_consumption_w, &max_shutdown_voltage_dv,
                                           &min_shutdown_voltage_dv, &guard_band, &bank,
                                           &power_limit_w));

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: power_supply_max_power_w=%d , power_limit_w=%d",
          __FUNCTION__, inst->psu_map->max_w, power_limit_w);
    current_global_cfg->power_supply_poe_limit_w = power_limit_w;

    // Read active matrix and compare with intended matrix before programming
    // it. Get physical port number from active matrix
    if (pd_active_matrix_verify(inst, inst->port_poe_length) != MESA_RC_OK) {
        bMatrixUpdatedFlag = true;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): PROGRAM MATRIX", __FUNCTION__,
              inst->adapter_name);
        MESA_RC(pd_program_global_matrix(inst));
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): PROGRAM MATRIX DONE", __FUNCTION__,
              inst->adapter_name);
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "%s restart_cause= %d ,ChangedFlag= %d ,bMatrixUpdatedFlag: %d ", __FUNCTION__,
          restart_cause, bChangedFlag, bMatrixUpdatedFlag);

    // save settings if:
    // matrix was changed - or -
    // cold start and somthing was modified
    if (bMatrixUpdatedFlag ||
        ((restart_cause == 0) && (bChangedFlag == true))) // cold start and somthing was modified
    {
        MESA_RC(meba_poe_ctrl_pd_save_command(inst));
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Save PoE settings");
    }

    if (interruptible_power) {
        meba_poe_ctrl_pd_do_reset(inst);
        VTSS_MSLEEP(3000);
    }

    return MESA_RC_OK;
}

// PoE Port status as defined by 802.3.
char *get_poe_ieee_port_state_description(meba_poe_ieee_port_state_t port_state)
{
    switch (port_state) {
    case MEBA_POE_IEEE_PORT_STATE_NOT_SUPPORTED:    return "not supported";
    case MEBA_POE_IEEE_PORT_STATE_DISABLED:         return "disabled";
    case MEBA_POE_IEEE_PORT_STATE_SEARCHING:        return "searching";
    case MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER: return "delivering power";
    case MEBA_POE_IEEE_PORT_STATE_FAULT:            return "fault";
    case MEBA_POE_IEEE_PORT_STATE_TEST:             return "test";
    case MEBA_POE_IEEE_PORT_STATE_OTHER_FAULT:      return "other fault";
    default:                                        {
        return "?????";
    }
    }
}

char *get_prebt_title_by_ports_status(uint8_t bt_port_status)
{
    switch (bt_port_status) {
    case PREBT_0x00_ON__LEGACY_PD_DET:             return "0x00: ON, Valid capacitor detected";
    case PREBT_0x01_ON__802_2PAIR_3AF_DET:         return "0x01: ON, Valid resistor detected";
    case PREBT_0x02_ON__802_4PAIR_DET:             return "0x02: ON, 4-pair power (IEEE)";
    case PREBT_0x03_ON__802_2PAIR_POWER_SEQUENCE:  return "0x03: ON, 2-pair power (CDP)";
    case PREBT_0x04_ON__802_4PAIR_POWER_SEQUENCE:  return "0x04: ON, 4-pair power (CDP)";
    case PREBT_0x06_OFF_MAIN_PS_TO_HIGH:           return "0x06: OFF, Main supply voltage is high";
    case PREBT_0x07_OFF_MAIN_PS_TO_LOW:            return "0x07: OFF, Main supply voltage is low";
    case PREBT_0x08_OFF_DIS_ALL_PORTS_PIN_ACT:     return "0x08: OFF, Disable all ports pin is active";
    case PREBT_0x0C_OFF_NON_EXIST_PORT_NUM:        return "0x0C: OFF, Non-existing port number";
    case PREBT_0x11_OFF_PWR_UP_IN_PROCESS:         return "0x11: yet undefined";
    case PREBT_0x12_OFF_INTERNAL_HW_FAULT:         return "0x12: OFF, Internal hardware fault";
    case PREBT_0x1A_OFF_USER_SETTING:              return "0x1A: OFF, User setting";
    case PREBT_0x1B_OFF_DET_IN_PROCESS:            return "0x1B: OFF, Detection is in process";
    case PREBT_0x1C_OFF_NON_802_3AF_PD:            return "0x1C: OFF, Non-802.3AFAT powered device";
    case PREBT_0x1D_OFF_SUCCESION_OF_OVL_AND_UDL:  return "0x1D: OFF, Overload and Underload states";
    case PREBT_0x1E_OFF_UNDERLOAD_OR_CAP_TO_SMALL: return "0x1E: OFF, Underload state";
    case PREBT_0x1F_OFF_OVERLOAD_OR_CAP_TO_BIG:    return "0x1F: OFF, Overload state";
    case PREBT_0x20_OFF_PWR_BUDGET_EXCEDDED:       return "0x20: OFF, Power budget exceeded";
    case PREBT_0x21_OFF_INTERNAL_HW_ROUTING_ERROR: return "0x21: OFF, Internal hardware fault";
    case PREBT_0x24_OFF_EXT_VOLT_INJ_CAP_DET_MODE:
        return "0x24: OFF, Voltage injection into the port";
    case PREBT_0x25_OFF_IMPROPER_CAP_DET_MODE:
        return "0x25: OFF, Improper Capacitor Detection results or Detection values indicating short";
    case PREBT_0x26_OFF_DISCHARGED_LOAD_CAP_DET_MODE: return "0x26: OFF, Discharged load";
    case PREBT_0x2B_ON__FORCE:                        return "0x2B: ON, Detection regardless - Force On";
    case PREBT_0x2C_OFF_FORCE_ERROR:                  return "0x2C: Undefined error during Force On";
    case PREBT_0x2D_OFF_FORCE_PS_TOO_HIGH:            return "0x2D: Supply voltage higher than settings";
    case PREBT_0x2E_OFF_FORCE_PS_TOO_LOW:             return "0x2E: Supply voltage lower than settings";
    case PREBT_0x2F_OFF_FORCE_DIS_PDU_FLAG_WAS_RAISE:
        return "0x2F: Disable PDU flag raised during Force On";
    case PREBT_0x31_OFF_FORCE_802_3AF_OVERLOAD:
        return "0x31: OFF, Forced power error due to Overload";
    case PREBT_0x32_OFF_FORCE_OUT_OF_PWR_BUDGET:
        return "0x32: OFF, Out of power budget during Force On";
    case PREBT_0x33_UNKNOWN_FORCE_COMMUNICATION_ERR:
        return "0x33: Communication error with PoE devices after Force On";
    case PREBT_0x34_OFF_SHORT_CONDITION:             return "0x34: OFF, Short condition";
    case PREBT_0x35_OFF_OVER_TEMP_AT_PORT:           return "0x35: OFF, Over temperature at the port";
    case PREBT_0x36_OFF_DEVICE_TOO_HOT:              return "0x36: OFF, Device is too hot";
    case PREBT_0x37_OFF_UNKNOWN_DEVICE_PORT_STATUS:  return "0x37: Unknown device port status";
    case PREBT_0x38_OFF_FORCE_PWR_ERR_SHORT_CIRCUIT: return "0x38: Force Power Error Short Circuit";
    case PREBT_0x39_OFF_FORCE_PWR_ERR_CH_OVER_TEMP:
        return "0x39: Force Power Error Channel Over Temperature";
    case PREBT_0x3A_OFF_FORCE_PWR_ERR_CHIP_OVER_TEMP:
        return "0x3A: Force Power Error Chip Over Temperature";
    case PREBT_0x3C_OFF_PWR_MANAGEMENT_STATIC:    return "0x3C: Power Management-Static";
    case PREBT_0x3D_OFF_PWR_MANAGEMENT_STATIC_OV: return "0x3D: Power Management-Static -ovl";
    case PREBT_0x3E_OFF_FORCE_PWR_ERR_MNGMNT_STAT:
        return "0x3E: Force Power Error Management StaticV";
    case PREBT_0x3F_OFF_FORCE_PWR_ERR_MNGMNT_STAT_OV:
        return "0x3F: Force Power Error Management Static -ovl";
    case PREBT_0x43_OFF_CLASS_ERROR:       return "0x43: OFF, Class Error";
    case PREBT_0x44_OFF_DURING_HOST_CRASH: return "0x44: OFF, Port turn off during host crash";
    case PREBT_0x45_OFF_FROM_DELIVERED_TO_HOST_SHUTDOWN:
        return "0x45: OFF, Delivered power port was forced to be shut down at host crash";
    case PREBT_0x46_OFF_FROM_ENABLED_TO_HOST_SHUTDOWN:
        return "0x46: OFF, An enabled port was forced to be shut down at host crash";
    case PREBT_0x47_OFF_FORCE_POWER_CRASH_ERROR:    return "0x47: Force Power Crash Error";
    case PREBT_0x48_OFF_RECOVERY_UDL:               return "0x48: OFF, Recovery UDL";
    case PREBT_0x49_OFF_RECOVERY_PG_EVENT:          return "0x49: OFF, Recovery PG Event";
    case PREBT_0x4A_OFF_RECOVERY_OVL:               return "0x4A: OFF, Recovery OVL";
    case PREBT_0x4B_OFF_RECOVERY_SC:                return "0x4B: OFF, Recovery SC";
    case PREBT_0x4C_OFF_RECOVERY_VOLTAGE_INJECTION: return "0x4C: OFF, Recovery Voltage injection";
    case PREBT_0x4D_OFF_DVDT_FAIL_DURING_STARTUP:   return "0x4D: OFF, DVDT fail during startup";
    default:                                        {
        return "?????";
    }
    }
}

const float AF_class_values[] = {16.4, 5, 8, 16.4, 0, 0, 0, 0, 0};
const float AT_class_values[] = {33, 5, 8, 16.4, 33, 0, 0, 0, 0};
const float POH_class_values[] = {60, 5, 8, 16.4, 48.7, 0, 0, 0, 0};

const double class_ranges[] = {0, 2.5, 6, 12, 22, 38, 52, 67, 82};
const int    class_numRanges = 9;

// Function to find the index of the range for a given power value
int findRangeIndex(double power)
{
    for (int i = 0; i < class_numRanges; i++) {
        if (power < class_ranges[i])
            return i - 1; // Return the index of the previous range
    }
    return class_numRanges - 1; // If power exceeds the maximum range, return the last index
}

mesa_rc meba_poe_ctrl_pd69200_prebt_port_status_get(const meba_poe_ctrl_inst_t *const inst,
                                                    meba_poe_port_handle_t            handle,
                                                    meba_poe_port_status_t *const     port_status)
{
    if (port_status == NULL) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s port_status is NULL pointer", __FUNCTION__);
        return MESA_RC_ERROR;
    }

    meba_poe_port_private_status_t *current_port_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.ports[handle]);

    current_port_status->port_status.chip_state = meba_poe_pd_get_chipset(inst);
    port_status->chip_state = current_port_status->port_status.chip_state;

    if (current_port_status->port_status.chip_state == MEBA_POE_FIRMWARE_UPGRADE) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Firmware upgrading", __FUNCTION__);
        current_port_status->port_status.assigned_pd_class_a = POE_UNDETERMINED_CLASS;
        current_port_status->port_status.assigned_pd_class_b = POE_UNDETERMINED_CLASS;
        current_port_status->port_status.pd_structure = MEBA_POE_PORT_PD_STRUCTURE_NOT_PERFORMED;
        current_port_status->port_status.meba_poe_ieee_port_state =
            MEBA_POE_IEEE_PORT_STATE_DISABLED;
        current_port_status->port_status.power_mw = 0;
        current_port_status->port_status.current_ma = 0;
        current_port_status->port_status.voltage_mv = 0;
        current_port_status->port_status.power_requested_mw = 0;
        current_port_status->port_status.power_assigned_mw = 0;

        *port_status = current_port_status->port_status;
        return MESA_RC_OK;
    }

    if (current_port_status->port_status.chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s Device not ready for reading, chip_state=%d",
              __FUNCTION__, current_port_status->port_status.chip_state);
        return MESA_RC_ERROR;
    }

    // check port index < port_map_length
    if (handle >= inst->port_map_length) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid handle=%d", __FUNCTION__, handle);
        return MESA_RC_ERR_PARM;
    }

    // port < max poe ports
    if (handle >= inst->port_poe_length) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s handle >= inst->port_poe_length", __FUNCTION__);
        return MESA_RC_OK;
    }

    // not a poe port
    if (!(inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_POE)) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s Not PoE port=%d", __FUNCTION__, handle);
        return MESA_RC_ERR_PARM;
    }

    mesa_bool_t bRead_lldp_pse_data = FALSE;
    mesa_bool_t has_event = FALSE;

    // any event occur on this port
    if (poe_controller[inst->index].tBT_event_cause.all_ports_event_cause[handle]) {
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has port event cause", __FUNCTION__, handle);
    }

    // in case of lldp event - lets read all status info
    if (poe_controller[inst->index].lldp_ports_event[handle]) {
        bRead_lldp_pse_data = TRUE;
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has lldp port event", __FUNCTION__, handle);
    }

    // in case that port was configured - lets read all status info
    if (poe_controller[inst->index].conf_all_ports_event_cause[handle]) {
        poe_controller[inst->index].conf_all_ports_event_cause[handle] = false; // reset flag
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has config event", __FUNCTION__, handle);
    }

    // the status should not stay at the other statuses for long time
    if ((current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_DISABLED) &&
        (current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_TEST) &&
        (current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER) &&
        (current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_SEARCHING) &&
        (current_port_status->port_status.poe_internal_port_status !=
         PREBT_0x25_OFF_IMPROPER_CAP_DET_MODE)) {
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "%s port= %d, not in steady IEEE status, poe ieee port state=%s, poe internal status=%s",
              __FUNCTION__, handle,
              get_poe_ieee_port_state_description(current_port_status->port_status
                                                      .meba_poe_ieee_port_state),
              get_prebt_title_by_ports_status(current_port_status->port_status
                                                  .poe_internal_port_status));
    }

    if (current_port_status->port_status.poe_internal_port_status ==
        BT_0x22_OFF_Configuration_change) {
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has internal temporary disabled status=%s",
              __FUNCTION__, handle,
              get_prebt_title_by_ports_status(current_port_status->port_status
                                                  .poe_internal_port_status));
    }

    if (has_event) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has_event", __FUNCTION__, handle);
    }

    mesa_bool_t bRead_port_status_and_port_class = has_event;

    //-------------------- get_extended_port_status --------------------//

    prebt_single_port_status_t tPrebt_single_port_status = {};

    if (bRead_port_status_and_port_class) {
        prebt_extended_port_status_t tPrebt_extended_port_status = {};

        // 'Get BT Class Power' driver
        MESA_RC(meba_poe_pd69200_prebt_get_extended_port_status(inst, handle,
                                                                &tPrebt_extended_port_status));

        current_port_status->port_status.bt_port_counters.udl_count =
            tPrebt_extended_port_status.udl_count;
        current_port_status->port_status.bt_port_counters.ovl_count =
            tPrebt_extended_port_status.ovl_count;
        current_port_status->port_status.bt_port_counters.sc_count =
            tPrebt_extended_port_status.sc_count;
        current_port_status->port_status.bt_port_counters.invalid_signature_count =
            tPrebt_extended_port_status.invalid_signature_count;
        current_port_status->port_status.bt_port_counters.power_denied_count =
            tPrebt_extended_port_status.power_denied_count;

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "PreBT PoE counters:");
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
              "port=%d, udl_count=%d, ovl_count=%d, sc_count=%d, invalid_signature_count=%d, power_denied_count=%d",
              handle, current_port_status->port_status.bt_port_counters.udl_count,
              current_port_status->port_status.bt_port_counters.ovl_count,
              current_port_status->port_status.bt_port_counters.sc_count,
              current_port_status->port_status.bt_port_counters.invalid_signature_count,
              current_port_status->port_status.bt_port_counters.power_denied_count);

        // Get single port status
        MESA_RC(meba_poe_pd69200_prebt_get_single_port_status(inst, handle,
                                                              &tPrebt_single_port_status));

        current_port_status->port_status.port_type_prebt_af_at_poh =
            tPrebt_single_port_status.af_at_poh;
        current_port_status->port_status.enable = tPrebt_single_port_status.enable;

        current_port_status->port_status.assigned_pd_class_a =
            tPrebt_extended_port_status.class_num;
        current_port_status->port_status.assigned_pd_class_b = POE_UNDETERMINED_CLASS;

        current_port_status->port_status.measured_pd_class_a =
            tPrebt_extended_port_status.class_num;

        if (tPrebt_single_port_status.af_at_poh == 0) { // AF
            current_port_status->port_status.power_requested_mw =
                AF_class_values[tPrebt_extended_port_status.class_num] * 1000.0;
        } else if (tPrebt_single_port_status.af_at_poh == 1) { // AT
            current_port_status->port_status.power_requested_mw =
                AT_class_values[tPrebt_extended_port_status.class_num] * 1000.0;
        } else if (tPrebt_single_port_status.af_at_poh == 2) { // POH
            current_port_status->port_status.power_requested_mw =
                POH_class_values[tPrebt_extended_port_status.class_num] * 1000.0;
        } else {
            current_port_status->port_status.power_requested_mw = 0;
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
                  "%s port= %d, tPrebt_single_port_status.af_at_poh value error=%d", __FUNCTION__,
                  handle, tPrebt_single_port_status.af_at_poh);
        }

        strncpy(current_port_status->port_status.poe_port_status_description,
                get_prebt_title_by_ports_status(tPrebt_extended_port_status.port_status),
                MAX_STR_SIZE - 1);

        current_port_status->port_status.poe_internal_port_status =
            tPrebt_extended_port_status.port_status;

        // See table 4 in the user guide for understanding the conversion - we
        // do not support all status values.
        current_port_status->port_status.pd_structure = MEBA_POE_PORT_PD_STRUCTURE_NOT_PERFORMED;

        poe_controller[inst->index].poe_delivering_pwr[handle] = FALSE;

        switch (current_port_status->port_status.poe_internal_port_status) {
        // Port is already providing power
        case PREBT_0x00_ON__LEGACY_PD_DET:
        case PREBT_0x02_ON__802_4PAIR_DET:
        case PREBT_0x03_ON__802_2PAIR_POWER_SEQUENCE:
        case PREBT_0x04_ON__802_4PAIR_POWER_SEQUENCE: {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER;
            current_port_status->port_status.pd_structure = MEBA_POE_PORT_PD_STRUCTURE_2P_LEGACY;
            poe_controller[inst->index].poe_delivering_pwr[handle] = TRUE;
            break;
        }

        case PREBT_0x01_ON__802_2PAIR_3AF_DET: // LED is ON (delivering power)
        {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER;
            current_port_status->port_status.pd_structure = MEBA_POE_PORT_PD_STRUCTURE_2P_IEEE;
            poe_controller[inst->index].poe_delivering_pwr[handle] = TRUE;
            break;
        }

        case PREBT_0x1A_OFF_USER_SETTING:
        case PREBT_0x08_OFF_DIS_ALL_PORTS_PIN_ACT: {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_DISABLED;
            break;
        }

        // Port was forced to ON
        case PREBT_0x2B_ON__FORCE: {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_TEST;
            poe_controller[inst->index].poe_delivering_pwr[handle] = TRUE;
            break;
        }

        // Port is enabled, at the moment a valid PD device will be connected it
        // will get power
        case PREBT_0x11_OFF_PWR_UP_IN_PROCESS: // should not happend since HC08 starts faster
        case PREBT_0x1B_OFF_DET_IN_PROCESS:    // Port Status #27 NORMAL SITUATION
        case PREBT_0x1E_OFF_UNDERLOAD_OR_CAP_TO_SMALL: // Port Status #30
        case PREBT_0x48_OFF_RECOVERY_UDL:              {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_SEARCHING;
            break;
        }

        // Port was FORCED to ON, and due to some error  it enter to TEST-ERROR state, or usual errors
        case PREBT_0x1F_OFF_OVERLOAD_OR_CAP_TO_BIG:
        case PREBT_0x25_OFF_IMPROPER_CAP_DET_MODE:
        case PREBT_0x31_OFF_FORCE_802_3AF_OVERLOAD:
        case PREBT_0x34_OFF_SHORT_CONDITION:
        case PREBT_0x38_OFF_FORCE_PWR_ERR_SHORT_CIRCUIT:
        case PREBT_0x4A_OFF_RECOVERY_OVL:
        case PREBT_0x4B_OFF_RECOVERY_SC:                 {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_FAULT;
            break;
        }

        // All other fault conditions
        case PREBT_0x06_OFF_MAIN_PS_TO_HIGH:
        case PREBT_0x07_OFF_MAIN_PS_TO_LOW:
        case PREBT_0x0C_OFF_NON_EXIST_PORT_NUM:
        case PREBT_0x12_OFF_INTERNAL_HW_FAULT:
        case PREBT_0x1C_OFF_NON_802_3AF_PD:
        case PREBT_0x1D_OFF_SUCCESION_OF_OVL_AND_UDL:
        case PREBT_0x20_OFF_PWR_BUDGET_EXCEDDED:
        case PREBT_0x21_OFF_INTERNAL_HW_ROUTING_ERROR:
        case PREBT_0x24_OFF_EXT_VOLT_INJ_CAP_DET_MODE:
        case PREBT_0x26_OFF_DISCHARGED_LOAD_CAP_DET_MODE:
        case PREBT_0x2C_OFF_FORCE_ERROR:
        case PREBT_0x2D_OFF_FORCE_PS_TOO_HIGH:
        case PREBT_0x2E_OFF_FORCE_PS_TOO_LOW:
        case PREBT_0x2F_OFF_FORCE_DIS_PDU_FLAG_WAS_RAISE:
        case PREBT_0x32_OFF_FORCE_OUT_OF_PWR_BUDGET:
        case PREBT_0x33_UNKNOWN_FORCE_COMMUNICATION_ERR:
        case PREBT_0x35_OFF_OVER_TEMP_AT_PORT:
        case PREBT_0x36_OFF_DEVICE_TOO_HOT:
        case PREBT_0x37_OFF_UNKNOWN_DEVICE_PORT_STATUS:
        case PREBT_0x39_OFF_FORCE_PWR_ERR_CH_OVER_TEMP:
        case PREBT_0x3A_OFF_FORCE_PWR_ERR_CHIP_OVER_TEMP:
        case PREBT_0x3C_OFF_PWR_MANAGEMENT_STATIC:
        case PREBT_0x3D_OFF_PWR_MANAGEMENT_STATIC_OV:
        case PREBT_0x3E_OFF_FORCE_PWR_ERR_MNGMNT_STAT:
        case PREBT_0x3F_OFF_FORCE_PWR_ERR_MNGMNT_STAT_OV:
        case PREBT_0x43_OFF_CLASS_ERROR:
        case PREBT_0x44_OFF_DURING_HOST_CRASH:
        case PREBT_0x45_OFF_FROM_DELIVERED_TO_HOST_SHUTDOWN:
        case PREBT_0x46_OFF_FROM_ENABLED_TO_HOST_SHUTDOWN:
        case PREBT_0x47_OFF_FORCE_POWER_CRASH_ERROR:
        case PREBT_0x49_OFF_RECOVERY_PG_EVENT:
        case PREBT_0x4C_OFF_RECOVERY_VOLTAGE_INJECTION:
        case PREBT_0x4D_OFF_DVDT_FAIL_DURING_STARTUP:        {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_OTHER_FAULT;
            break;
        }

        default: {
            // This shall never happen all states should be covered.
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Port %d: Unknown port state= 0x%X",
                  inst->port_map[handle].port_no,
                  current_port_status->port_status.poe_internal_port_status);
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_OTHER_FAULT;
            break;
        }
        }

        // See table 4 in the user guide for understanding the conversion - we
        // do not support all status values.
        switch (current_port_status->port_status.poe_internal_port_status) {
        case PREBT_0x00_ON__LEGACY_PD_DET:
        case PREBT_0x01_ON__802_2PAIR_3AF_DET:
        case PREBT_0x02_ON__802_4PAIR_DET:
        case PREBT_0x03_ON__802_2PAIR_POWER_SEQUENCE:
        case PREBT_0x04_ON__802_4PAIR_POWER_SEQUENCE:
        case PREBT_0x2B_ON__FORCE:                    {
            // Note: MEBA_POE_PD_ON_POEBT doesent mapped in PREBT mode
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_ON;
            break;
        }

        case PREBT_0x08_OFF_DIS_ALL_PORTS_PIN_ACT:
        case PREBT_0x1A_OFF_USER_SETTING:          {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_DISABLED;
            break;
        }

        // typical value when nothing is connected to the port
        // Port is enabled, at the moment a valid PD device will be connected it
        // will get power
        case PREBT_0x11_OFF_PWR_UP_IN_PROCESS: // should not happend if PoE code
                                               // starts faster
        case PREBT_0x1B_OFF_DET_IN_PROCESS:    // NORMAL SITUATION
        case PREBT_0x1E_OFF_UNDERLOAD_OR_CAP_TO_SMALL:
        case PREBT_0x48_OFF_RECOVERY_UDL:              {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_NO_PD_DETECTED;
            break;
        }

        case PREBT_0x1F_OFF_OVERLOAD_OR_CAP_TO_BIG:
        case PREBT_0x31_OFF_FORCE_802_3AF_OVERLOAD:
        case PREBT_0x4A_OFF_RECOVERY_OVL:           {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_OVERLOAD;
            break;
        }

        case PREBT_0x20_OFF_PWR_BUDGET_EXCEDDED: {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_POWER_BUDGET_EXCEEDED;
            break;
        }

        // Port is off due to PD reasones
        case PREBT_0x1C_OFF_NON_802_3AF_PD:
        case PREBT_0x1D_OFF_SUCCESION_OF_OVL_AND_UDL:
        case PREBT_0x25_OFF_IMPROPER_CAP_DET_MODE:
        case PREBT_0x26_OFF_DISCHARGED_LOAD_CAP_DET_MODE:
        case PREBT_0x34_OFF_SHORT_CONDITION:
        case PREBT_0x38_OFF_FORCE_PWR_ERR_SHORT_CIRCUIT:
        case PREBT_0x4B_OFF_RECOVERY_SC:
        case PREBT_0x4D_OFF_DVDT_FAIL_DURING_STARTUP:     {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_FAULT; // PD fault
            break;
        }

        // Port is off due to PSE reasones
        case PREBT_0x06_OFF_MAIN_PS_TO_HIGH:
        case PREBT_0x07_OFF_MAIN_PS_TO_LOW:
        case PREBT_0x0C_OFF_NON_EXIST_PORT_NUM:
        case PREBT_0x12_OFF_INTERNAL_HW_FAULT:
        case PREBT_0x21_OFF_INTERNAL_HW_ROUTING_ERROR:
        case PREBT_0x24_OFF_EXT_VOLT_INJ_CAP_DET_MODE:
        case PREBT_0x2C_OFF_FORCE_ERROR:
        case PREBT_0x2D_OFF_FORCE_PS_TOO_HIGH:
        case PREBT_0x2E_OFF_FORCE_PS_TOO_LOW:
        case PREBT_0x2F_OFF_FORCE_DIS_PDU_FLAG_WAS_RAISE:
        case PREBT_0x32_OFF_FORCE_OUT_OF_PWR_BUDGET:
        case PREBT_0x33_UNKNOWN_FORCE_COMMUNICATION_ERR:
        case PREBT_0x35_OFF_OVER_TEMP_AT_PORT:
        case PREBT_0x36_OFF_DEVICE_TOO_HOT:
        case PREBT_0x37_OFF_UNKNOWN_DEVICE_PORT_STATUS:
        case PREBT_0x39_OFF_FORCE_PWR_ERR_CH_OVER_TEMP:
        case PREBT_0x3A_OFF_FORCE_PWR_ERR_CHIP_OVER_TEMP:
        case PREBT_0x3C_OFF_PWR_MANAGEMENT_STATIC:
        case PREBT_0x3D_OFF_PWR_MANAGEMENT_STATIC_OV:
        case PREBT_0x3E_OFF_FORCE_PWR_ERR_MNGMNT_STAT:
        case PREBT_0x3F_OFF_FORCE_PWR_ERR_MNGMNT_STAT_OV:
        case PREBT_0x43_OFF_CLASS_ERROR:
        case PREBT_0x44_OFF_DURING_HOST_CRASH:
        case PREBT_0x45_OFF_FROM_DELIVERED_TO_HOST_SHUTDOWN:
        case PREBT_0x46_OFF_FROM_ENABLED_TO_HOST_SHUTDOWN:
        case PREBT_0x47_OFF_FORCE_POWER_CRASH_ERROR:
        case PREBT_0x49_OFF_RECOVERY_PG_EVENT:
        case PREBT_0x4C_OFF_RECOVERY_VOLTAGE_INJECTION:      {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PSE_FAULT;
            break;
        }

        default: {
            // statuses to be mapped on higher software level:
            // MEBA_POE_NOT_SUPPORTED
            // MEBA_POE_UNKNOWN_STATE
            // MEBA_POE_DISABLED_INTERFACE_SHUTDOWN

            // This shall never happen all states should be covered.
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Port %d: Unknown port state= 0x%X",
                  inst->port_map[handle].port_no,
                  current_port_status->port_status.poe_internal_port_status);
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_UNKNOWN_STATE;
            break;
        }
        }

        if ((current_port_status->port_status.poe_internal_port_status ==
             PREBT_0x1C_OFF_NON_802_3AF_PD) ||
            (current_port_status->port_status.poe_internal_port_status ==
             PREBT_0x1E_OFF_UNDERLOAD_OR_CAP_TO_SMALL) ||
            (current_port_status->port_status.poe_internal_port_status ==
             PREBT_0x25_OFF_IMPROPER_CAP_DET_MODE)) {
            current_port_status->port_status.is_fault_link_without_power = true;
        } else {
            current_port_status->port_status.is_fault_link_without_power = false;
        }

        //-------------------- get_port_power_limit --------------------//

        uint16_t ppl = 0;
        uint16_t tppl = 0;
        meba_poe_pd69200_prebt_get_port_power_limit(inst, handle, &ppl, &tppl);
        current_port_status->port_status.power_assigned_mw = tppl;

        current_port_status->port_status.assigned_pd_class_a = findRangeIndex(tppl / 1000.0);
    }

    //-------------------- get_port_measurements --------------------//

    mesa_bool_t bRead_port_measurements =
        has_event || poe_controller[inst->index].poe_delivering_pwr[handle];

    uint16_t main_voltage = 0;
    uint16_t calculated_current = 0;
    uint16_t port_power_consumption = 0;
    uint16_t port_voltage = 0;

    if (bRead_port_measurements) {
        if (current_port_status->port_status.meba_poe_ieee_port_state ==
            MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER) {
            meba_poe_pd69200_prebt_get_port_measurements(inst, handle, &main_voltage,
                                                         &calculated_current,
                                                         &port_power_consumption, &port_voltage);
        }
    }

    current_port_status->port_status.power_mw = port_power_consumption;
    current_port_status->port_status.current_ma = calculated_current;
    current_port_status->port_status.voltage_mv = port_voltage * 100;

    //-------------------- get_port_layer2_lldp_pse_data --------------------//

    prebt_port_lldp_pse_data_t tPrebt_port_lldp_pse_data;

    if (bRead_lldp_pse_data) {
        MESA_RC(meba_poe_pd69200_prebt_get_port_layer2_lldp_pse_data(inst, handle,
                                                                     &tPrebt_port_lldp_pse_data));

        current_port_status->port_status.pse_data.pse_allocated_power_mw =
            tPrebt_port_lldp_pse_data.pse_allocated_power_dw * 100; // dW->mW
        current_port_status->port_status.pse_data.pd_requested_power_mw =
            tPrebt_port_lldp_pse_data.pd_requested_power_dw * 100; // dW->mW

        // Layer 2 PSE type as specified in the IEEE802.3at standard
        current_port_status->port_status.pse_data.pse_power_type =
            tPrebt_port_lldp_pse_data.pse_power_type;
        current_port_status->port_status.pse_data.power_class =
            tPrebt_port_lldp_pse_data.power_class; // class0 -> 1 , class1 -> 2 ...
        current_port_status->port_status.pse_data.pse_power_pair =
            tPrebt_port_lldp_pse_data.pse_power_pair; // Data Pair -> 1. Spare Pair -> 2.
        current_port_status->port_status.pse_data.cable_len = tPrebt_port_lldp_pse_data.cable_len;

        current_port_status->port_status.pse_data.port_type_prebt_af_at_poh =
            tPrebt_single_port_status.af_at_poh;

        // 00 (0) = Port is not delivering power.
        // 01 (1) = Port is delivering power using regular configuration.
        // 10 (2) = Port is delivering power configured by CDP.
        // 11 (3) = Port is delivering power configured by LLDP or Port delivers
        // power at reserve mode.
        if ((tPrebt_port_lldp_pse_data.port_delivering_power_type == 2) ||
            (tPrebt_port_lldp_pse_data.port_delivering_power_type == 3)) {
            current_port_status->port_status.reserved_power_mw =
                current_port_status->port_status.power_requested_mw;
        } else {
            current_port_status->port_status.reserved_power_mw =
                current_port_status->port_status.power_mw;
        }

        // 0 = The layer 2 request was executed, the reported information can be
        // used. 1 = The layer 2 request is in process, the reported information
        // should be ignored by the Host.
        current_port_status->port_status.pse_data.layer2_execution_status =
            tPrebt_port_lldp_pse_data.layer2_request_pending;

        if (tPrebt_port_lldp_pse_data.layer2_request_pending == 0) {
            // Layer2 LLDP/CDP request executed: no need to read lldp pse data again
            poe_controller[inst->index].lldp_ports_event[handle] = FALSE;
        }
    }

    DEBUG(inst, MEBA_TRACE_LVL_NOISE, "CH=%d ,UNG status=%d ,int status=0x%X", handle,
          current_port_status->port_status.meba_poe_port_state,
          current_port_status->port_status.poe_internal_port_status);

    *port_status = current_port_status->port_status;
    return MESA_RC_OK;
}

// utility functions
#define ALIGN_RESPONSE "        "
#define POEBT_TITLE    "\n\r[POE ]" // Used for CLI printout header portion
#define POEBT_SYSLOG_HEADER                                                                        \
    "[PoE]:" // used as the left portion in PoE-BT syslog message. For example:
             // [PoE-BT]: Port #00 status changed to 'Fault' (int code=0x25)

// Report key - See section 4.6 in the user guide
// expected_seq_num - The expected sequence number for the report
static mesa_bool_t check_report_key_ok(const meba_poe_ctrl_inst_t *const inst,
                                       uint8_t                          *rx_buf,
                                       uint8_t                           expected_seq_num,
                                       char                             *msg,
                                       int                               max_msg_buf_size)
{
    // mesa_rc rc;
    mesa_bool_t report_key_ok_v = true;

    // First make sure that the checksum is correct
    if (pd_check_sum_ok(&rx_buf[0])) {
        if (rx_buf[0] != REPORT_KEY) {
            snprintf(msg, max_msg_buf_size, "%sReport key error, rx0=%2X, REPORT_KEY=%2X \n\r",
                     ALIGN_RESPONSE, rx_buf[0], REPORT_KEY);
            report_key_ok_v = false;
        } else if (rx_buf[2] == 0x00 && rx_buf[3] == 0x00) {
            snprintf(msg, max_msg_buf_size, "%sCommand received/correctly executed \n\r",
                     ALIGN_RESPONSE);
            report_key_ok_v = true;
        } else if (rx_buf[2] == 0xFF && rx_buf[3] == 0xFF && rx_buf[4] == 0xFF &&
                   rx_buf[5] == 0xFF) {
            snprintf(msg, max_msg_buf_size, "%sCommand Received/Wrong Checksum \n\r",
                     ALIGN_RESPONSE);
            report_key_ok_v = false;
        } else if (rx_buf[2] > 0x0 && rx_buf[3] < 0x80) {
            snprintf(msg, max_msg_buf_size, "%sFailed Execution/Conflict in Subject Bytes\n\r",
                     ALIGN_RESPONSE);
            report_key_ok_v = false;
        } else if (rx_buf[2] > 0x80 && rx_buf[3] < 0x90) {
            snprintf(msg, max_msg_buf_size, "%sFailed Execution/Wrong Data Byte Value \n\r",
                     ALIGN_RESPONSE);
            report_key_ok_v = false;
        } else if (rx_buf[2] == 0xFF && rx_buf[3] == 0xFF) {
            snprintf(msg, max_msg_buf_size, "%sFailed Execution/Undefined Key Value \n\r",
                     ALIGN_RESPONSE);
            report_key_ok_v = false;
        } else {
            snprintf(msg, max_msg_buf_size, "%sUndefined revieved Value: rx2:%2X , rx3:%2X \n\r",
                     ALIGN_RESPONSE, rx_buf[2], rx_buf[3]);
            report_key_ok_v = true;
        }
    } else {
        snprintf(msg, max_msg_buf_size, "%sCalculated checksum error \n\r", ALIGN_RESPONSE);
        report_key_ok_v = false;
    }

    return report_key_ok_v;
}

// Function that reads controller response ( reponds upon request ), and check
// the key and checksum. Returns false in case of error else true.
static mesa_rc check_controller_response(const meba_poe_ctrl_inst_t *const inst,
                                         uint8_t                          *rx_buf,
                                         uint8_t                           expected_seq_num,
                                         char                             *msg,
                                         int                               max_msg_buf_size)
{
    // mesa_rc rc;

    // Check checksum
    if (!pd_check_sum_ok(rx_buf)) {
        char dbg_txt[PD_BUFFER_SIZE * 4];
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Invalid checksum: %s", __FUNCTION__,
              print_as_hex_string(rx_buf, PD_BUFFER_SIZE, dbg_txt, sizeof(dbg_txt)));

        snprintf(msg, max_msg_buf_size, "%sTelemetry: Rx message checksum test failed \n\r",
                 ALIGN_RESPONSE);
        return MESA_RC_ERROR;
    }

    if (rx_buf[0] != TELEMETRY_KEY) {
        char dbg_txt[PD_BUFFER_SIZE * 4];
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s Failed, Invalid key (%d): %s", __FUNCTION__, rx_buf[0],
              print_as_hex_string(rx_buf, PD_BUFFER_SIZE, dbg_txt, sizeof(dbg_txt)));

        snprintf(msg, max_msg_buf_size, "%sTelemetry: Invalid key rx0:%2X \n\r", ALIGN_RESPONSE,
                 rx_buf[0]);
        return MESA_RC_ERROR;
    }

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%sTelemetry succeed", ALIGN_RESPONSE);
    return MESA_RC_OK;
}

mesa_rc Check_reply_validation_debug(const meba_poe_ctrl_inst_t *const inst,
                                     uint8_t                          *tx_buf,
                                     uint8_t                          *rx_buf,
                                     char                             *msg,
                                     int                               max_msg_buf_size)
{
    mesa_rc rc = MESA_RC_ERROR;

    // check report key
    if (((tx_buf[0] == COMMAND_KEY || tx_buf[0] == PROGRAM_KEY)) && (rx_buf[0] != REPORT_KEY)) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING,
              "%s COMMAND_KEY or PROGRAM_KEY should be answered with REPORT_KEY", __FUNCTION__);
    } else if ((tx_buf[0] == REQUEST_KEY) &&
               ((rx_buf[0] != TELEMETRY_KEY) && (rx_buf[0] != REPORT_KEY))) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING,
              "%s REQUEST_KEY should be answered with TELEMETRY_KEY or REPORT_KEY", __FUNCTION__);
    }

    // Section 4.6 in PD69200/G user guide - check report in case of command or
    // program

    if (rx_buf[0] == REPORT_KEY) { // check report message
        if (check_report_key_ok(inst, rx_buf, tx_buf[1], msg, max_msg_buf_size)) {
            rc = MESA_RC_OK;
        } else {
            // DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s failed", __FUNCTION__);
        }
    } else if (rx_buf[0] == TELEMETRY_KEY) // check telemetry message
    {
        rc = check_controller_response(inst, rx_buf, tx_buf[1], msg, max_msg_buf_size);
    } else {
        // DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s Unknown RX message KEY: %2X
        // \n",  __FUNCTION__ , rx_buf[0]);
    }

    return rc;
}

#include <ctype.h>
mesa_bool_t is_valid_hex_string(char *chars)
{
    int len = strlen(chars);

    for (int i = 0; i < len; i++) {
        char c = chars[i];
        if (!isxdigit(c) && (c != ' '))
            return false;
    }
    return true;
}

void to_upper(char *s)
{
    for (int i = 0; s[i] != '\0'; i++) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            s[i] = s[i] - 32;
        }
    }
}

typedef enum { eValidNum_InValid = 0, eValidNum_Decimal, eValidNum_Hex } valid_number_e;

// check whether the argument is: decimal , hexadeciml or not valid number
valid_number_e check_argument(char *s)
{
    // Size of string
    int n = strlen(s);

    valid_number_e eValidNum = eValidNum_InValid;

    // Iterate over string
    for (int i = 0; i < n; i++) {
        char ch = s[i];

        if ((ch >= '0') && (ch <= '9')) {
            if (eValidNum == eValidNum_InValid) {
                eValidNum = eValidNum_Decimal;
            }
        } else if (((ch >= 'a') && (ch <= 'f')) || ((ch >= 'A') && (ch <= 'F'))) {
            eValidNum = eValidNum_Hex;
        } else { // if argument is not decimal and not hex - declare as invalid
                 // argument
            return eValidNum_InValid;
        }
    }

    return eValidNum;
}

// Hexadecimal number format:  0x22 , 0X22 , 0xFF ,0x00  - range: <0-0xFF>
// Decimal number format:      223  , 46   , 255  , 0    - range: <0-255>
//
// there are 3 types of debug messages:
//
// 1.     debug poe pd69xxx access [iport <uint>]
// 0xXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX  - 15bytes Hex with checksum
//   ex1: debug poe pd69xxx access iport 0 0x0200071E214E4E4E4E4E4E4E4E02B8
//   ex2: debug poe pd69xxx access 0x0200071E214E4E4E4E4E4E4E4E02B8
//
// 2.     debug poe pd69xxx access [iport <uint>] 0xXXXXXXXXXXXXXXXXXXXXXXXXXX
// - 13bytes Hex without checksum
//   ex1: debug poe pd69xxx access iport 0 0x0200071E214E4E4E4E4E4E4E4E
//   ex2: debug poe pd69xxx access 0x0200071E214E4E4E4E4E4E4E4E
//
// 3.   Num - is any valid Decimal <0-255> or Hexadecimal <0x0-0xFF> number
//      debug poe pd69xxx access [iport <uint>] <Num> <Num> <Num> <Num> <Num>
//      [<Num>] [<Num>] [<Num>] [<Num>] [<Num>] [<Num>] [<Num>] [<Num>] [<Num>]
//      [<Num>]
//   ex1: debug poe pd69xxx access 0x02 0 0x07 0x1E 0x21 0x4
//
mesa_rc meba_poe_ctrl_pd_debug(const meba_poe_ctrl_inst_t *const inst,
                               char                             *var,
                               uint32_t                          str_len,
                               char                             *title,
                               char                             *tx_str,
                               char                             *rx_str,
                               char                             *msg,
                               int                               max_msg_buf_size)
{
    mesa_rc rc = MESA_RC_OK;

    unsigned int args_buf[PD_BUFFER_SIZE];
    uint8_t      tx_buf[PD_BUFFER_SIZE];
    uint8_t      rx_buf[PD_BUFFER_SIZE];

    mesa_bool_t bUpdate_echo = FALSE;
    mesa_bool_t bUpdate_check_cum = FALSE;

    int args_count = 1, i = 0;

    // check input string validation
    if ((var == NULL) || (str_len < 8)) {
        strncpy(msg, "  Error: Missing protocol arguments \n\r", max_msg_buf_size);
        return MESA_RC_ERROR;
    }

    // for easy string operations - make string upper case
    to_upper(var);

    // copy input arguments string to local char*

#define STR_ARGS_MAX256 256
    if (str_len > STR_ARGS_MAX256) {
        snprintf(msg, max_msg_buf_size, "  Error: argument string too long (%u > %d)\n\r", str_len,
                 STR_ARGS_MAX256);
        return MESA_RC_ERROR;
    }
    char str_args[STR_ARGS_MAX256 + 1];
    strncpy(str_args, var, str_len);
    str_args[str_len] = 0;
#undef STR_ARGS_MAX256

    // count the number of arguments inside argument string
    for (i = 0; str_args[i] != '\0'; i++) {
        if (str_args[i] == ' ' && str_args[i + 1] != ' ')
            args_count++;
    }

    // 0x0200071E214E4E4E4E4E4E4E4E02B8  - 15bytes with checksum
    // 0x0200071E214E4E4E4E4E4E4E4E      - 13bytes without checksum
    if (((str_len == 28) || (str_len == 32)) // 2 * 14 or 2 * 16
        && (args_count == 1))                // 13 or 15 bytes
    {
        // string must begin with 0x or 0X
        char *ret = strstr(str_args, "0X");
        if (ret != str_args) {
            strncpy(msg, "  Error: string must begin with 0x or 0X \n\r", max_msg_buf_size);
            return MESA_RC_ERROR;
        }

        // skip the 0x (or 0X)
        char    *pStrTmp = str_args + 2;
        uint32_t args_str_len = str_len - 2;

        // check if entered chars are valid hex or decimal number or space
        if (!is_valid_hex_string(pStrTmp)) {
            strncpy(msg, "  Arguments string is not valid Hex or Dec number \n\r",
                    max_msg_buf_size);
            return MESA_RC_ERROR;
        }

        for (i = 0; pStrTmp[i] != '\0'; i++) {
            if ((pStrTmp[i] == ' ') && (pStrTmp[i + 1] != ' '))
                args_count++;
        }

        // extract arguments from string
        for (int i = 0; i < (args_str_len / 2); i++) {
            sscanf(pStrTmp + (2 * i), "%02x", &args_buf[i]);
            DEBUG(inst, MEBA_TRACE_LVL_NOISE, "args_buf %d: %02X", i, args_buf[i]);
        }

        // copy args to tx buffer
        for (int i = 0; i < 15; i++) {
            tx_buf[i] = (uint8_t)args_buf[i];
        }

        // adding ECHO
        if (tx_buf[1] == 0xFF) {
            bUpdate_echo = TRUE;
        }

        // Update checksum
        if (str_len == 28) {
            bUpdate_check_cum = TRUE;
        }
    }
    // <Num> <Num> <Num> <Num> <Num> [<Num>] [<Num>] [<Num>] [<Num>] [<Num>]
    // [<Num>] [<Num>] [<Num>] [<Num>] [<Num>]
    else if ((args_count >= 5) && (args_count <= 15)) {
        // skip the 0x
        char *s = str_args;

        int i = 0;

        // check validation of all string argumnets.
        for (char *p_arg = strtok(s, " "); p_arg != NULL; p_arg = strtok(NULL, " ")) {
            // check if argument conatains lower case: 0x
            char *p = strstr(p_arg, "0X");

            if (!p) // if argument doesn't includ the '0x' it will be considered
                    // as decimal number
            {
                valid_number_e eValidNum = check_argument(p_arg);
                if (eValidNum != eValidNum_Decimal) {
                    snprintf(msg, max_msg_buf_size,
                             "  Error: argument #%d: %s is not a decimal number \n\r", i + 1,
                             p_arg);
                    return MESA_RC_ERROR;
                }

                int dec_val = atoi(p_arg);

                if (dec_val > 0xFF) {
                    snprintf(msg, max_msg_buf_size,
                             "  Error: argument #%d: %s value is out of range (0xFF) \n\r", i + 1,
                             p_arg);
                    return MESA_RC_ERROR;
                }

                args_buf[i] = dec_val;
            } else { // Hex
                // can be  0x2D  0x22
                valid_number_e eValidNum = check_argument(p + 2); // skip the 0x
                if ((eValidNum != eValidNum_Hex) && (eValidNum != eValidNum_Decimal)) {
                    snprintf(msg, max_msg_buf_size,
                             "  Error: argument #%d: %s is not a hexadecimal number \n\r", i + 1,
                             p_arg);
                    return MESA_RC_ERROR;
                }

                int dec_val;

                sscanf(p, "%X", &dec_val);

                args_buf[i] = dec_val;

                if (dec_val > 0xFF) {
                    snprintf(msg, max_msg_buf_size,
                             "  Error: argument #%d: %s value is out of range (0xFF) \n\r", i + 1,
                             p);
                    return MESA_RC_ERROR;
                }
            }

            i++;
        }

        // pad all remained 15bytes with value '0x4E'
        for (i = args_count; i < 13; i++) {
            args_buf[i] = 0x4E;
        }

        // copy all data to tx buffer
        for (int i = 0; i < 15; i++) {
            tx_buf[i] = (uint8_t)args_buf[i];
        }

        // adding ECHO
        if (tx_buf[1] == 0xFF) {
            bUpdate_echo = TRUE;
        }

        // Update checksum
        if (args_count < 15) {
            bUpdate_check_cum = TRUE;
        }

        // snprintf(msg, max_msg_buf_size, "\n\rstr: %s: args_count:%d , str_len:%d \n\r", s,
        // args_count , str_len);
    } else {
        snprintf(msg, max_msg_buf_size,
                 "    Invalid 15 bytes arguments !!! str len:%d , #args:%d \n\r", str_len,
                 args_count);
        return MESA_RC_ERROR;
    }

    // update ECHO
    if (bUpdate_echo) {
        tx_buf[1] = get_seq_num(false);
    }

    // update checksum
    if (bUpdate_check_cum) {
        pd_update_check_sum(tx_buf);
    }

    sprintf(title, "              -ky-ec-s1-s2-s3-d0-d1-d2-d3-d4-d5-d6-d7-c1-c2-");

    int iBufIndex = 15;
    sprintf(tx_str, "        TX   : ");

    for (int i = 0; ((i < PD_BUFFER_SIZE) && ((iBufIndex + 3) < max_msg_buf_size)); i++) {
        sprintf(&(tx_str[iBufIndex]), "%02X ", tx_buf[i]);
        iBufIndex += 3;
    }

    MESA_RC(pd_wr(inst, tx_buf, PD_BUFFER_SIZE, "debug"));

    // Ok - Tx went well.
    // Get response -- Check that response is valid

    VTSS_MSLEEP(100);

    if (pd_rd(inst, rx_buf, PD_BUFFER_SIZE) == MESA_RC_OK) {
        iBufIndex = 15;
        // print_buffer(&rx_buf[0], PD_BUFFER_SIZE, __LINE__, trace);
        sprintf(rx_str, "        RX   : ");
        for (int i = 0; ((i < PD_BUFFER_SIZE) && ((iBufIndex + 3) < max_msg_buf_size)); i++) {
            sprintf(&(rx_str[iBufIndex]), "%02X ", rx_buf[i]);
            iBufIndex += 3;
        }

        rc = Check_reply_validation_debug(inst, tx_buf, rx_buf, msg, max_msg_buf_size);
    } else {
        sprintf(msg, "%s Could not get 15bytes data from PoE MCU", POEBT_TITLE);
        // T_WG_PORT(VTSS_TRACE_POEBT_GRP_CUSTOM, port_index, "%s", "Could not read response");

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s , Invalid response", __FUNCTION__);
    }

    return rc;
}

mesa_rc meba_poe_ctrl_pd_port_capabilities_get(const meba_poe_ctrl_inst_t *const inst,
                                               meba_poe_port_handle_t            handle,
                                               meba_poe_port_cap_t              *capabilities)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): Device not ready for reading, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    if (handle >= inst->port_map_length) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid handle: %d", __FUNCTION__, handle);
        return MESA_RC_ERR_PARM;
    }

    *capabilities = inst->port_map[handle].poe_capabilities;
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_firmware_upgrade(const meba_poe_ctrl_inst_t *const inst,
                                          mesa_bool_t                       reset,
                                          uint32_t                          size,
                                          const char                       *data)
{
    return meba_poe_pd_firmware_upgrade(inst, reset, size, data);
}

mesa_rc meba_poe_ctrl_pd_prepare_firmware_upgrade(const meba_poe_ctrl_inst_t *const inst,
                                                  mesa_bool_t                       version_check,
                                                  uint32_t                          size,
                                                  const char *microsemi_firmware)
{
    return meba_poe_pd_prepare_firmware_upgrade(inst, version_check, size, microsemi_firmware);
}

mesa_rc meba_poe_ctrl_pd69200_prebt_port_pd_data_set(const meba_poe_ctrl_inst_t *const inst,
                                                     meba_poe_port_handle_t            handle,
                                                     meba_poe_pd_data_t               *pd_data)
{
    uint8_t type = 0, source = 0, prio = 0;

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    switch (pd_data->type) {
    case MEBA_POE_PORT_PD_POWER_TYPE2_PSE: type = 0; break;
    case MEBA_POE_PORT_PD_POWER_TYPE2_PD:  type = 1; break;
    case MEBA_POE_PORT_PD_POWER_TYPE1_PSE: type = 2; break;
    case MEBA_POE_PORT_PD_POWER_TYPE1_PD:  type = 3; break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid type parameter %d", __FUNCTION__,
              pd_data->type);
        return MESA_RC_ERR_PARM;
    }

    switch (pd_data->source) {
    case MEBA_POE_PORT_PD_PD_POWER_SOURCE_UNKNOWN:
    case MEBA_POE_PORT_PD_PSE_POWER_SOURCE_UNKNOWN:  source = 0; break;
    case MEBA_POE_PORT_PD_PD_POWER_SOURCE_PSE:
    case MEBA_POE_PORT_PD_PSE_POWER_SOURCE_PRIMARY:  source = 1; break;
    case MEBA_POE_PORT_PD_PD_POWER_SOURCE_RESERVED:
    case MEBA_POE_PORT_PD_PSE_POWER_SOURCE_BACKUP:   source = 2; break;
    case MEBA_POE_PORT_PD_PD_POWER_SOURCE_PSE_LOCAL:
    case MEBA_POE_PORT_PD_PSE_POWER_SOURCE_RESERVED: source = 3; break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid source parameter %d", __FUNCTION__,
              pd_data->source);
        return MESA_RC_ERR_PARM;
    }

    switch (pd_data->prio) {
    case MEBA_POE_PORT_PD_POWER_PRIORITY_UNKNOWN:  prio = 0; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_CRITICAL: prio = 1; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_HIGH:     prio = 2; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_LOW:      prio = 3; break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid prio parameter %d", __FUNCTION__,
              pd_data->prio);
        return MESA_RC_ERR_PARM;
    }

    MESA_RC(meba_poe_pd69200_prebt_set_port_layer2_lldp_pd_data(
        inst, handle, type << 6 | source << 4 | prio,
        pd_data->pd_requested_power_mw / 100,  // convert from milliwatt to deciwatt
        pd_data->pse_allocated_power_mw / 100, // convert from milliwatt to deciwatt
        100,                                   // always set to 100 meters
        1));

    poe_controller[inst->index].lldp_ports_event[handle] =
        TRUE; // sign handle port as needed for read get lldp pse data
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd69200_prebt_port_pd_data_clear(const meba_poe_ctrl_inst_t *const inst,
                                                       meba_poe_port_handle_t            handle)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);

    uint8_t pd69200_priority = 3; // Default to low priority

    // Type conversion -- See section 4.5.16 in PD69200 user guide
    switch (port_cfg->priority) {
    case MEBA_POE_PORT_PD_POWER_PRIORITY_LOW:      pd69200_priority = 3; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_HIGH:     pd69200_priority = 2; break;
    case MEBA_POE_PORT_PD_POWER_PRIORITY_CRITICAL: pd69200_priority = 1; break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Unknown priority: %d", __FUNCTION__,
              port_cfg->priority);
    }

    return meba_poe_pd69200_prebt_set_port_layer2_lldp_pd_data(inst, handle, pd69200_priority, 0, 0,
                                                               0, 3);
}

mesa_rc meba_poe_ctrl_pd69200_prebt_port_pd_bt_data_set(const meba_poe_ctrl_inst_t *const inst,
                                                        meba_poe_port_handle_t            handle,
                                                        meba_poe_pd_bt_data_t            *pd_data)
{
    return MESA_RC_OK;
}

typedef struct {
    int value_set;
    int power_4p;
    int power_4p_index;
    int power_2p;
    int power_2p_index;
} port_mode_t;

// the class assigned for each mode table
port_mode_t tPort_modes[] = {
    // mode  4p index 2p index
    // 4P BT T4 Class 8 - This mode is Type4 BT compliant up to 1x (SSPD Class8 Power) or 2x (DSPD
    // Class 5 Power)
    {0x00, 90, 3, 30, 1},
    // 4P BT T3 Class 6 - This mode is Type3 BT compliant up to 1x (SSPD Class6 Power) or 2x (DSPD
    // Class 4 Power)
    {0x01, 60, 2, 30, 1},
    // 4P BT T3 Class 4 - This mode is Type3 BT compliant up to 1x (SSPD Class4 Power) or 2x (DSPD
    // Class 3 Power)
    {0x02, 30, 1, 30, 1},
    // 4P BT T3 Class 4 - This mode is Type3 BT compliant up to 1x (SSPD Class4 Power) or 2x (DSPD
    // Class 3 Power)
    {0x03, 30, 1, 15, 0},
    // 4P as 2P-AT 30w - This mode is Type2 AT Non-compliant up to 30w with class-based power,
    // delivers power over 2P-Primary only
    {0x09, 30, 1, 30, 1},
    // 4P BT T4 Class 8 - This mode is Type4 BT up to 1x (SSPD Class8 Power) or 2x (DSPD Class 5
    // Power)
    {0x10, 90, 3, 30, 1},
    // 4P BT T3 Class 6 - This mode is Type3 BT up to 1x (SSPD Class6 Power) or 2x (DSPD Class 4
    // Power)
    {0x11, 60, 2, 30, 1},
    // 4P BT T3 Class 4 - This mode is Type3 BT up to 1x (SSPD Class4 Power) or 2x (DSPD Class 3
    // Power)
    {0x12, 30, 1, 30, 1},
    // 4P BT T3 Class 4 - This mode is Type3 BT up to 1x (SSPD Class4 Power) or 2x (DSPD Class 3
    // Power)
    {0x13, 30, 1, 15, 0},
    // 4P BT T3 maximum power for all classes + Legacy Detection - This mode is Type3 BT 1x (SSPD
    // Class6 Power and fingers) for all SSPD classes or 2x (DSPD Class 4 Power and fingers) for all
    // DSPD classes
    {0x27, 60, 2, 30, 1},
    // 4P BT T4 maximum power for all classes + Legacy Detection - This mode is Type4 BT 1x (SSPD
    // Class8 Power and fingers) for all SSPD classes or 2x (DSPD Class 5 Power and fingers) for all
    // DSPD classes
    {0x30, 90, 3, 45, 1},
    // 4P Injector T4 - This mode will use T4 Class 8 power, only if PD77718_T4 device is allocated
    // to this port. (Open is not powered)
    {0x50, 90, 3, 45, 1},
    // 4P Injector T3 - This mode will use T3 Class 6 power. (Open is not powered)
    {0x51, 60, 2, 30, 1},
    // No change - This value is used when modifying other fields in the command maintaining latest
    // field configuration
    {0xFF, -1, -1, -1},
};

void _print_table_debug(port_mode_t modes[], int size)
{
    printf("        (power w)\n");
    printf("mode    4p    index    2p    index\n");
    for (int i = 0; i < size; i++) {
        printf("0x%02X    %d    %d     %d    %d\n", tPort_modes[i].value_set,
               tPort_modes[i].power_4p, tPort_modes[i].power_4p_index, tPort_modes[i].power_2p,
               tPort_modes[i].power_2p_index);
    }
}

void print_table_debug()
{

    int size = sizeof(port_mode_t) / sizeof(tPort_modes[0]);
    _print_table_debug(tPort_modes, size);
}

uint8_t find_bt_pse_port_power_index(uint8_t port_mode_value, BOOL is_4p)
{
    for (uint8_t i = 0; i < sizeof(tPort_modes) / sizeof(tPort_modes[0]); i++) {
        if (tPort_modes[i].value_set == port_mode_value) {
            return is_4p ? tPort_modes[i].power_4p_index : tPort_modes[i].power_2p_index;
        }
    }
    return 0xFF; // Return 0xFF if the value is not found
}

void meba_pd69200_driver_init(meba_poe_ctrl_inst_t       *inst,
                              char const                 *adapter_name,
                              int                         adapter_fd,
                              const char                 *adapter_path,
                              uint8_t                     i2c_addr,
                              meba_poe_ctrl_cap_t         capabilities,
                              meba_poe_port_properties_t *port_map,
                              uint32_t                    port_map_length,
                              meba_poe_psu_input_prob_t  *psu_map,
                              uint32_t                    psu_map_length,
                              meba_debug_t                debug, //  Board debug output
                              meba_poe_parameters_t       tMeba_poe_parameters)
{
    int i;
    if (adapter_fd <= 0) {

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s: Invalid file handle (%d)", adapter_name, adapter_fd);
    }

    static meba_poe_ctrl_api_t meba_pd69200_api = {
        .meba_poe_ctrl_do_detection = meba_poe_ctrl_pd_gen6_do_detection,
        .meba_poe_ctrl_chip_initialization = meba_poe_ctrl_pd69200_prebt_chip_initialization,
        .meba_poe_ctrl_sync = meba_poe_ctrl_pd_sync,
        .meba_poe_ctrl_reset_command = meba_poe_ctrl_pd_do_reset,
        .meba_poe_ctrl_save_command = meba_poe_ctrl_pd_save_command,
        .meba_poe_ctrl_version_get = meba_poe_ctrl_pd_version_get,
        .meba_poe_ctrl_port_cfg_set = meba_poe_ctrl_pd69200_prebt_port_cfg_set,
        .meba_poe_ctrl_port_status_get = meba_poe_ctrl_pd69200_prebt_port_status_get,
        .meba_poe_ctrl_cfg_set = meba_poe_ctrl_pd69200_prebt_globals_cfg_set,
        .meba_poe_ctrl_status_get = meba_poe_ctrl_pd_globals_status_get,
        .meba_poe_ctrl_debug = meba_poe_ctrl_pd_debug,
        .meba_poe_ctrl_firmware_upgrade = meba_poe_ctrl_pd_firmware_upgrade,
        .meba_poe_ctrl_prepare_firmware_upgrade = meba_poe_ctrl_pd_prepare_firmware_upgrade,
        .meba_poe_ctrl_port_capabilities_get = meba_poe_ctrl_pd_port_capabilities_get,
        .meba_poe_ctrl_port_pd_bt_data_set = meba_poe_ctrl_pd69200_prebt_port_pd_bt_data_set,
        .meba_poe_ctrl_port_pd_data_set = meba_poe_ctrl_pd69200_prebt_port_pd_data_set,
        .meba_poe_ctrl_port_pd_data_clear = meba_poe_ctrl_pd69200_prebt_port_pd_data_clear,
    };

    is_firmware_version_identical = is_gen6_firmware_version_identical;

    poe_driver_private_t *private_data = malloc(sizeof(poe_driver_private_t));
    if (!private_data) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "malloc failed for poe_driver_private_t");
        return;
    }
    memset(private_data, 0, sizeof(poe_driver_private_t));

    private_data->is_bt = false;
    private_data->debug = debug;
    private_data->tPoE_parameters = tMeba_poe_parameters;
    snprintf(private_data->adapter_path, sizeof(private_data->adapter_path), "%s",
             adapter_path ? adapter_path : "");
    private_data->i2c_addr = i2c_addr;
    private_data->cfg.ports = malloc(sizeof(meba_poe_port_cfg_t) * port_map_length);
    private_data->cfg_POEMCU.ports = malloc(sizeof(meba_poe_port_cfg_t) * port_map_length);
    private_data->status.ports = malloc(sizeof(meba_poe_port_private_status_t) * port_map_length);

    if (!private_data->cfg.ports || !private_data->cfg_POEMCU.ports ||
        !private_data->status.ports) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "malloc failed for poe port arrays");
        free(private_data->cfg.ports);
        free(private_data->cfg_POEMCU.ports);
        free(private_data->status.ports);
        free(private_data);
        return;
    }

    memset(private_data->cfg.ports, 0, sizeof(*(private_data->cfg.ports)) * port_map_length);
    memset(private_data->cfg_POEMCU.ports, 0,
           sizeof(*(private_data->cfg_POEMCU.ports)) * port_map_length);
    memset(private_data->status.ports, 0, sizeof(*(private_data->status.ports)) * port_map_length);

    private_data->status.global.chip_state = MEBA_POE_CHIPSET_DETECTION;

    for (i = 0; i < port_map_length; ++i) {
        private_data->cfg.ports[i].cable_length = 255;
    }

    private_data->cfg.global.power_supply_poe_limit_w = psu_map->max_w;

    // Make sure initial value is different
    // from configured value as configuration
    // only is applied when values are different.
    inst->api = &meba_pd69200_api;
    inst->private_data = private_data;
    inst->adapter_name = adapter_name;
    inst->adapter_fd = adapter_fd;
    inst->capabilities = capabilities;
    inst->port_poe_length = tMeba_poe_parameters.max_poe_ports;
    inst->port_map = port_map;
    inst->port_map_length = port_map_length;
    inst->psu_map = psu_map;
    inst->psu_map_length = psu_map_length;
    poe_log_running_configuration(inst);
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s Done", __FUNCTION__);
    return;
}

//-------- PoE BT driver functions ---------//

static mesa_rc meba_poe_pd_bt_set_BT_port_parameters(const meba_poe_ctrl_inst_t *const inst,
                                                     uint8_t                           channel,
                                                     uint8_t                           cfg1,
                                                     uint8_t                           cfg2,
                                                     uint8_t operation_mode,
                                                     uint8_t add_power_for_port_mode,
                                                     uint8_t priority)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY,
                                   DUMMY_SEQ_NUM,
                                   CHANNEL_KEY,
                                   BT_PORT_CONFIG1_KEY,
                                   channel,
                                   cfg1,
                                   cfg2,
                                   operation_mode,
                                   add_power_for_port_mode,
                                   priority,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE};

    char *fname = "SET BT PORT PARAMETERS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] CH=%d ,CFG1=%d ,CFG2=%d ,operation mode=0x%X ,add_power=%d ,priority=%d", fname,
          channel, cfg1, cfg2, operation_mode, add_power_for_port_mode, priority);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_bt_get_BT_port_parameters(const meba_poe_ctrl_inst_t *const inst,
                                                     uint8_t                           handle,
                                                     meba_poe_port_cfg_t              *cfg_POEMCU)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, BT_PORT_CONFIG1_KEY,
                                   handle,      DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET_BT_PORT_PARAM";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    //    cfg_POEMCU->Port_Status                = buf[2] ;
    cfg_POEMCU->enable = ((buf[3] & 0xF) > 0) ? 1 : 0;                // bits[3..0] ? values 1,2
    cfg_POEMCU->ignored_inrush_check = ((buf[3] & 0xF) == 2) ? 1 : 0; // bits[3..0] ? value 2
    cfg_POEMCU->ignore_pd_auto_class_request = ((buf[3] >> 4) & 1);   // bit[4]

    cfg_POEMCU->bt_port_pm_mode = buf[4] & 0xF; // bits[3..0] ? BT port PM mode

    // bits[7..4] ? Class Error Operation Select - only Gen6 !
    cfg_POEMCU->class_error_selection = (buf[4] >> 4) & 0xF;

    cfg_POEMCU->bt_port_operation_mode = buf[5];

    // val < 0x10 = Compliant Modes, val >= 0x10 = Non-Compliant Modes
    cfg_POEMCU->bPoe_legacy_mode = (buf[5] >= 0x10) ? true : false;

    cfg_POEMCU->add_power_for_port_mode_dW = buf[6];
    cfg_POEMCU->priority = buf[7];

    // print_table_debug();
    cfg_POEMCU->bt_pse_port_power_index =
        find_bt_pse_port_power_index(cfg_POEMCU->bt_port_operation_mode, TRUE);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] CH=%d, enable=%d, ignored_inrush_check=%d, ignore_pd_auto_class_request=%d, bt_port_pm_mode=0x%X, class_error_selection=0x%X",
          fname, handle, cfg_POEMCU->enable, cfg_POEMCU->ignored_inrush_check,
          cfg_POEMCU->ignore_pd_auto_class_request, cfg_POEMCU->bt_port_pm_mode,
          cfg_POEMCU->class_error_selection);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "bt_port_operation_mode=0x%X ,bPoe_legacy_mode=%d ,bt_pse_port_power_index=%d ,add_power_for_port_mode_dW=%d ,priority=0x%X",
          cfg_POEMCU->bt_port_operation_mode, cfg_POEMCU->bPoe_legacy_mode,
          cfg_POEMCU->bt_pse_port_power_index, cfg_POEMCU->add_power_for_port_mode_dW,
          cfg_POEMCU->priority);

    return MESA_RC_OK;
}

uint8_t get_port_cap_max_power_index(const meba_poe_ctrl_inst_t *const inst,
                                     meba_poe_port_handle_t            handle)
{
    if (inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_TYPE_4) {
        return MEBA_POE_PSE_PORT_TYPE4_90W; // 3
    } else if (inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_TYPE_3) {
        return MEBA_POE_PSE_PORT_TYPE3_60W; // 2
    } else if (inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_TYPE_2) {
        return MEBA_POE_PSE_PORT_TYPE3_30W; // 1
    } else if (inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_TYPE_1) {
        return MEBA_POE_PSE_PORT_TYPE3_15W; // 0
    } else {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "port type capability is missing");
        return MEBA_POE_PSE_PORT_TYPE3_15W; // 0
    }
}

uint8_t get_port_type_operation_mode(const meba_poe_ctrl_inst_t *const inst,
                                     meba_poe_port_handle_t            handle,
                                     uint8_t    *bt_pse_port_power_index, // 0=15W ... 3=90W
                                     mesa_bool_t bt_en,                   // o -prebt 1-Bt gen6/7
                                     uint8_t     legacy_pd_class_mode)
{
    uint8_t col_ind = 0; // colume 0 - bt
    if (!bt_en) {        // mode is legacy (col 1,2,3)
        col_ind = legacy_pd_class_mode + 1;
    }

    uint8_t port_cap_max_power_index = get_port_cap_max_power_index(inst, handle);

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "port=%d, port_cap_max_power_index=%d, req bt_pse_port_power_index=%d", handle,
          port_cap_max_power_index, *bt_pse_port_power_index);

    if (*bt_pse_port_power_index > port_cap_max_power_index) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "cannot set port=%d to max power=%d, setting to=%d",
              handle, *bt_pse_port_power_index, port_cap_max_power_index);

        *bt_pse_port_power_index = port_cap_max_power_index;
    }

    return prod_port_type_operation_mode[*bt_pse_port_power_index][col_ind]; // pse_type , bt/legacy
}

//-----------------------------------------------------------------------
// Set_BT_ParamsByOperationMode()
//
// This function fill the local product database for each port depend on it's
// classification (which result in port maximum power).
//
// Return: void
//-----------------------------------------------------------------------
void Set_BT_ParamsByOperationMode(meba_poe_ctrl_inst_t *inst)
{
    meba_poe_parameters_t tPoE_parameters =
        ((poe_driver_private_t *)(inst->private_data))->tPoE_parameters;

    //--- 15W ---//
    // BT compliant 15w
    prod_port_type_operation_mode[0][0] = tPoE_parameters.bt_operation_mode_compliant_15w_default;
    // BT non compliant 15w legacy
    prod_port_type_operation_mode[0][1] =
        tPoE_parameters.bt_operation_mode_none_compliant_15w_default;
    // poh - BT 15W legacy
    prod_port_type_operation_mode[0][2] = BT_Non_Compliant_4P_15w_2P_15w_Legacy;
    // ignore-pd-class - BT 15W legacy
    prod_port_type_operation_mode[0][3] = BT_Non_Compliant_4P_15w_2P_15w_Legacy;

    //--- 30W ---//
    // BT compliant 30w
    prod_port_type_operation_mode[1][0] = tPoE_parameters.bt_operation_mode_compliant_30w_default;
    // BT non compliant 30w legacy
    prod_port_type_operation_mode[1][1] =
        tPoE_parameters.bt_operation_mode_none_compliant_30w_default;
    // poh - BT 30W legacy
    prod_port_type_operation_mode[1][2] = BT_Non_Compliant_4P_30w_2P_30w_Legacy;
    // ignore-pd-class - BT 30W legacy 60W
    prod_port_type_operation_mode[1][3] = BT_Non_Compliant_4P_30w_2P_30w_Legacy;

    //--- 60W ---//
    // BT compliant 60w
    prod_port_type_operation_mode[2][0] = tPoE_parameters.bt_operation_mode_compliant_60w_default;
    // BT non compliant 60w legacy
    prod_port_type_operation_mode[2][1] =
        tPoE_parameters.bt_operation_mode_none_compliant_60w_default;
    // poh - BT 60W legacy
    prod_port_type_operation_mode[2][2] = BT_Non_Compliant_4P_60w_2P_30w_Legacy;
    // ignore-pd-class 90W
    prod_port_type_operation_mode[2][3] =
        tPoE_parameters.bt_operation_mode_legacy_60W_ignore_pd_class_default;

    //--- 90W ---//
    // BT compliant 90w
    prod_port_type_operation_mode[3][0] = tPoE_parameters.bt_operation_mode_compliant_90w_default;
    // BT non compliant 90w legacy
    prod_port_type_operation_mode[3][1] =
        tPoE_parameters.bt_operation_mode_none_compliant_90w_default;
    // poh
    prod_port_type_operation_mode[3][2] = tPoE_parameters.bt_operation_mode_legacy_90W_poh_default;
    // ignore-pd-class
    prod_port_type_operation_mode[3][3] =
        tPoE_parameters.bt_operation_mode_legacy_90W_ignore_pd_class_default;
}

// 'Get BT Port Status' driver
static mesa_rc meba_poe_pd_bt_get_BT_port_status(const meba_poe_ctrl_inst_t *const inst,
                                                 uint8_t                           channel,
                                                 uint8_t                          *port_status,
                                                 uint8_t                          *enable,
                                                 uint8_t                          *assigned_class,
                                                 uint16_t *measured_port_power,
                                                 uint8_t  *last_shutdown_error_status,
                                                 uint8_t  *port_event)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, BT_PORT_STATUS_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET BT PORT STATUS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *port_status = buf[2];
    *enable = buf[3];
    *assigned_class = buf[4];
    *measured_port_power = (buf[5] << 8) + buf[6];
    *last_shutdown_error_status = buf[9];
    *port_event = buf[10];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d ,port status=0x%X ,enable=%d ,assigned class=%d ,measured port pwr=%u ,last shutdown err status=0x%X ,port event=%d",
          fname, channel, *port_status, *enable, *assigned_class, *measured_port_power,
          *last_shutdown_error_status, *port_event);

    return MESA_RC_OK;
}

// 'Get BT Port Class' driver
static mesa_rc meba_poe_pd_bt_get_BT_port_class(const meba_poe_ctrl_inst_t *const inst,
                                                uint8_t                           channel,
                                                uint8_t                          *port_status,
                                                uint8_t                          *port_phy_info,
                                                uint8_t                          *measured_class,
                                                uint8_t                          *requested_class,
                                                uint16_t *requested_power_dW,
                                                uint8_t  *assigned_class,
                                                uint16_t *assigned_power_dW,
                                                uint8_t  *auto_class_support,
                                                uint16_t *auto_class_measurement_dw)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, BT_PORT_CLASS_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET BT PORT CLASS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *port_status = buf[2];
    *port_phy_info = buf[3];
    *measured_class = buf[4];
    *requested_class = buf[5];
    *requested_power_dW = (buf[6] << 8) + buf[7];
    *assigned_class = buf[8];
    *assigned_power_dW = (buf[9] << 8) + buf[10];
    uint16_t Auto_Class_Measurement_plus_Support_Result = (buf[11] << 8) + buf[12];

    *auto_class_measurement_dw =
        (Auto_Class_Measurement_plus_Support_Result & 0xFFF); // AutoClass Measurement: Bits [11..0]
    *auto_class_support = ((Auto_Class_Measurement_plus_Support_Result >> 12) &
                           0xF); // AutoClass Support: Bits [15..12]

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d ,port status=0x%X ,port phy info=0x%X ,measured class=0x%X ,requested class=0x%X ,requested pwr_dW=%u ,assigned_class=0x%X, assigned_power_dW=%u ,AutoClass measure=%u ,AutoClass Support=%d",
          fname, channel, *port_status, *port_phy_info, *measured_class, *requested_class,
          *requested_power_dW, *assigned_class, *assigned_power_dW, *auto_class_measurement_dw,
          *auto_class_support);

    return MESA_RC_OK;
}

// 'Get BT Port Measurements' driver
mesa_rc meba_poe_pd_bt_get_BT_port_measurements(const meba_poe_ctrl_inst_t *const inst,
                                                uint8_t                           channel,
                                                uint16_t                         *main_voltage_dv,
                                                uint32_t *calculated_current_mA,
                                                uint16_t *port_power_consumption_dW,
                                                uint16_t *port_voltage_dV)
{

    // Send request to get status
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, BT_PORT_MEASE_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET BT PORT MEASUREMENTS";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    *main_voltage_dv = (buf[2] << 8) + buf[3];
    *calculated_current_mA = (buf[4] << 8) + buf[5];
    *port_power_consumption_dW = (buf[6] << 8) + buf[7];
    *port_voltage_dV = (buf[9] << 8) + buf[10];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d ,main voltage=%u[dv] ,calculated current=%u[mA] ,port pwr consumption=%u[dW] ,port voltage=%u[dV]",
          fname, channel, *main_voltage_dv, *calculated_current_mA, *port_power_consumption_dW,
          *port_voltage_dV);

    return MESA_RC_OK;
}

// configure the port parametes which sent to 'Set BT Port Parameters'
mesa_rc meba_poe_ctrl_pd_bt_port_cfg_set(const meba_poe_ctrl_inst_t *const inst,
                                         meba_poe_port_handle_t            handle,
                                         meba_poe_port_cfg_t              *req_port_cfg)
{
    meba_poe_global_cfg_t *global_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.global);
    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);
    meba_poe_port_cfg_t *port_cfg_POEMCU =
        &(((poe_driver_private_t *)(inst->private_data))->cfg_POEMCU.ports[handle]);

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    // check port index < port_map_length
    if (handle >= inst->port_map_length) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Failed", __FUNCTION__);
        return MESA_RC_ERROR;
    }

    // port < max poe ports
    if (handle >= inst->port_poe_length) {
        // DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Failed",  __FUNCTION__);
        return MESA_RC_OK;
    }

    // port < max poe ports
    if (handle >= inst->port_poe_length) {
        // DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Failed",  __FUNCTION__);
        return MESA_RC_OK;
    }

    if (!port_cfg->bInit) {
        // read parameters from PoE
        MESA_RC(meba_poe_pd_bt_get_BT_port_parameters(inst, handle, port_cfg_POEMCU));
        *port_cfg = *port_cfg_POEMCU;
        port_cfg->bInit = TRUE;
    }

    // the req_cfg contains all updated config.
    // req_cfg overide the cfg (with exceptions)
    // and then it compares the cfg with cfg_POEMCU - then fix if needed

    // cable length is internal varible and not readed from POE MCU.
    if (req_port_cfg->cable_length != port_cfg->cable_length) {
        if (port_cfg->cable_length != 255)
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "driver updating cable_length on CH=%d changed from %d to %d", handle,
                  port_cfg->cable_length, req_port_cfg->cable_length);
        else
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "driver cable_length on CH=%d is %d", handle,
                  req_port_cfg->cable_length);

        port_cfg->cable_length = req_port_cfg->cable_length;
    }

    // use global flag to set ports ignore_pd_auto_class_request parameter
    req_port_cfg->ignore_pd_auto_class_request = global_cfg->global_ignore_pd_auto_class_request;

    // use static varible to check if global_cfg->global_legacy_pd_class_mode
    // was changned (only for message purpose)
    static uint8_t global_legacy_pd_class_mode = 0;
    if (global_legacy_pd_class_mode != global_cfg->global_legacy_pd_class_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
              "global_legacy_pd_class_mode: %d ,cfg global_legacy_pd_class_mode: %d",
              global_legacy_pd_class_mode, global_cfg->global_legacy_pd_class_mode);
        global_legacy_pd_class_mode = global_cfg->global_legacy_pd_class_mode;
    }

    // if port is disabled - there is no info for operation mode - stay with the
    // last operation mode configuration
    uint8_t req_bt_port_operation_mode = port_cfg_POEMCU->bt_port_operation_mode;

    mesa_bool_t operation_mode_changed = false;

    // port is enabled so operation mode will be calculated and set
    if (req_port_cfg->enable) {
        req_bt_port_operation_mode =
            get_port_type_operation_mode(inst, handle, &(req_port_cfg->bt_pse_port_power_index),
                                         !(req_port_cfg->bPoe_legacy_mode),
                                         global_cfg
                                             ->global_legacy_pd_class_mode); // pse_type , bt/legacy
                                                                             // ,
                                                                             // legacy_pd_class_mode

        // check if port_operation_mode was changed
        if (port_cfg_POEMCU->bt_port_operation_mode != req_bt_port_operation_mode) {
            DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
                  "POEMCU->bt_port_operation_mode: 0x%X ,req_bt_port_operation_mode: 0x%X",
                  port_cfg_POEMCU->bt_port_operation_mode, req_bt_port_operation_mode);
            operation_mode_changed = true;
        }
    } else { // port disabled
        // keep the bPoe_plus_mode setting
        req_port_cfg->bPoe_legacy_mode = port_cfg->bPoe_legacy_mode;
    }

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "port_cfg->bt_pse_port_power_index=%d, req_port_cfg->bt_pse_port_power_index=%d",
          port_cfg->bt_pse_port_power_index, req_port_cfg->bt_pse_port_power_index);

    // in case port is disabled: req_bt_port_operation_mode will be
    // port_cfg_POEMCU->bt_port_operation_mode in case port is enabled :
    // calculate operation mode
    port_cfg->bt_port_operation_mode = req_bt_port_operation_mode;

    // check if any parameter was change
    if ((port_cfg->enable == req_port_cfg->enable) &&
        (port_cfg->ignore_pd_auto_class_request == req_port_cfg->ignore_pd_auto_class_request) &&
        (port_cfg->bt_port_pm_mode == req_port_cfg->bt_port_pm_mode) &&
        (port_cfg->bPoe_legacy_mode == req_port_cfg->bPoe_legacy_mode) &&
        (port_cfg->bt_pse_port_power_index == req_port_cfg->bt_pse_port_power_index) &&
        (port_cfg->priority == req_port_cfg->priority) && (!operation_mode_changed)) {
        return MESA_RC_OK;
    }

    if (port_cfg->enable != req_port_cfg->enable) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "CH-%02d cfg enable %d, req enable=%d", handle,
              port_cfg->enable, req_port_cfg->enable);
    }
    if (port_cfg->ignore_pd_auto_class_request != req_port_cfg->ignore_pd_auto_class_request) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "CH-%02d cfg ignore_pd_auto_class_request %d, req ignore_pd_auto_class_request=%d",
              handle, port_cfg->ignore_pd_auto_class_request,
              req_port_cfg->ignore_pd_auto_class_request);
    }
    if (port_cfg->bt_port_pm_mode != req_port_cfg->bt_port_pm_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "CH-%02d cfg bt_port_pm_mode %d, req bt_port_pm_mode=%d",
              handle, port_cfg->bt_port_pm_mode, req_port_cfg->bt_port_pm_mode);
    }
    if (port_cfg->bPoe_legacy_mode != req_port_cfg->bPoe_legacy_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "CH-%02d cfg bPoe_plus_mode %d, req bPoe_plus_mode=%d",
              handle, port_cfg->bPoe_legacy_mode, req_port_cfg->bPoe_legacy_mode);
    }
    if (port_cfg->bt_pse_port_power_index != req_port_cfg->bt_pse_port_power_index) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "CH-%02d cfg bt_pse_port_power_index %d, req bt_pse_port_power_index=%d", handle,
              port_cfg->bt_pse_port_power_index, req_port_cfg->bt_pse_port_power_index);
    }
    if (port_cfg->priority != req_port_cfg->priority) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "CH-%02d cfg priority %d, req priority=%d", handle,
              port_cfg->priority, req_port_cfg->priority);
    }

    // set flag to read status form this port
    poe_controller[inst->index].conf_all_ports_event_cause[handle] = true;

    // read parameters from PoE
    MESA_RC(meba_poe_pd_bt_get_BT_port_parameters(inst, handle, port_cfg_POEMCU));

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[ReqGlobalCfg_____]       ,Legacy PD-Class Mode=%d ,oper mode changed=%d",
          global_cfg->global_legacy_pd_class_mode, operation_mode_changed);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[ReqPortCfg_______] CH=%d ,enable=%d ,ignore_pd_auto_class_request=%d ,bt_port_pm_mode=%d ,bPoe_legacy_mode=%d ,bt_pse_port_power_index=%d ,priority=%d ,port operation mode: 0x%X",
          handle, req_port_cfg->enable, req_port_cfg->ignore_pd_auto_class_request,
          req_port_cfg->bt_port_pm_mode, req_port_cfg->bPoe_legacy_mode,
          req_port_cfg->bt_pse_port_power_index, req_port_cfg->priority,
          req_bt_port_operation_mode);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[PortCfg__________] CH=%d ,enable=%d ,ignore_pd_auto_class_request=%d ,bt_port_pm_mode=%d ,bPoe_legacy_mode=%d ,bt_pse_port_power_index=%d ,priority=%d ,port oper mode: 0x%X",
          handle, port_cfg->enable, port_cfg->ignore_pd_auto_class_request,
          port_cfg->bt_port_pm_mode, port_cfg->bPoe_legacy_mode, port_cfg->bt_pse_port_power_index,
          port_cfg->priority,
          port_cfg_POEMCU->bt_port_operation_mode); // current bt_port_operation_mode

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Update ports configuration for controller port %d", handle);

    // Flag which indicate that we need to update the change into the POEMCU.
    // We need to send "Set BT Port Parameters"
    mesa_bool_t bParamChanged = false;

    // No change values
    uint8_t CFG1 = 0;
    uint8_t Port_Enable_Modes = (uint8_t)ePort_EnDis_No_change;
    uint8_t Special_Port_Configuration_Bits_4_7 = 0;

    uint8_t CFG2 = 0;
    uint8_t BT_port_PM_mode = BT_port_PM_mode_Do_not_change_settings;
    uint8_t Class_error_selection = eClass_error_Do_not_change_settings;

    uint8_t BT_port_Operation_Mode = BT_Mode_No_change;

    uint8_t Add_power_for_port_mode_dW = 0;

    uint8_t Priority = ePORT_PRIORITY_NoChange;

    // params obtained by request
    port_cfg->enable = req_port_cfg->enable;
    port_cfg->bt_port_pm_mode = BT_port_PM_mode_Do_not_change_settings;
    port_cfg->bt_pse_port_power_index = req_port_cfg->bt_pse_port_power_index;

    uint8_t cfg_class_error_selection =
        get_class_error_selection(inst, req_port_cfg->bt_pse_port_power_index, port_cfg->bt_en);

    // update parameters which affected when port is enabled
    if (req_port_cfg->enable) {
        port_cfg->bPoe_legacy_mode = req_port_cfg->bPoe_legacy_mode;
        port_cfg->bt_en = !(req_port_cfg->bPoe_legacy_mode);
        port_cfg->ignored_inrush_check = req_port_cfg->bPoe_legacy_mode;

        // composed from: pse_type, bt/legacy, legacy_pd_class_mode
        port_cfg->bt_port_operation_mode = req_bt_port_operation_mode;

        cfg_class_error_selection =
            get_class_error_selection(inst, req_port_cfg->bt_pse_port_power_index, port_cfg->bt_en);

        port_cfg->class_error_selection = cfg_class_error_selection;
    }

    port_cfg->bt_port_pm_mode = req_port_cfg->bt_port_pm_mode;
    port_cfg->priority = req_port_cfg->priority;
    port_cfg->ignore_pd_auto_class_request =
        req_port_cfg->ignore_pd_auto_class_request; //- set by AutoClass global var
    Special_Port_Configuration_Bits_4_7 = req_port_cfg->ignore_pd_auto_class_request;

    // BT / legacy
    port_cfg->add_power_for_port_mode_dW = MAX_ADDED_CLASS_POWER_dW;

    // check Port BT_port_Operation_mode for each port
    if (port_cfg_POEMCU->bt_port_operation_mode != port_cfg->bt_port_operation_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d Op mode from 0x%X to 0x%X",
              handle, port_cfg_POEMCU->bt_port_operation_mode, port_cfg->bt_port_operation_mode);

        BT_port_Operation_Mode = port_cfg->bt_port_operation_mode;

        bParamChanged = true;
    }

    // check Port En/Dis for each port
    if ((port_cfg_POEMCU->enable != port_cfg->enable) ||
        ((port_cfg_POEMCU->ignored_inrush_check != port_cfg->ignored_inrush_check) &&
         port_cfg->enable)) {
        if (port_cfg_POEMCU->enable != port_cfg->enable) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d ON/OFF from %d to %d", handle,
                  port_cfg_POEMCU->enable, port_cfg->enable);
        }

        if (port_cfg_POEMCU->ignored_inrush_check != port_cfg->ignored_inrush_check) {
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d Ignore inrush from %d to %d",
                  handle, port_cfg_POEMCU->ignored_inrush_check, port_cfg->ignored_inrush_check);
        }

        Port_Enable_Modes = port_cfg->enable; // 0 or 1

        if (port_cfg->enable && port_cfg->ignored_inrush_check) { // in case Enabled and Legacy - 2
            Port_Enable_Modes = ePort_Enable_with_ignored_inrush_check;
        }

        bParamChanged = true;
    }

    //  Check if POEMCU POEBT PD Auto_Class request needs to be changed and
    //  saved to data base configuration
    if (port_cfg_POEMCU->ignore_pd_auto_class_request !=
        global_cfg->global_ignore_pd_auto_class_request) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d Ignore Auto Class from %d to %d",
              handle, port_cfg_POEMCU->ignore_pd_auto_class_request,
              global_cfg->global_ignore_pd_auto_class_request);
        bParamChanged = true;

        Special_Port_Configuration_Bits_4_7 = global_cfg->global_ignore_pd_auto_class_request;
    }

    CFG1 = Port_Enable_Modes | (Special_Port_Configuration_Bits_4_7 << 4);

    // check Port BT_port_PM_mode for each port
    if (port_cfg_POEMCU->bt_port_pm_mode != port_cfg->bt_port_pm_mode) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d bt_port_pm_mode from %d to %d",
              handle, port_cfg_POEMCU->bt_port_pm_mode, port_cfg->bt_port_pm_mode);

        BT_port_PM_mode = port_cfg->bt_port_pm_mode;
        bParamChanged = true;
    }

    // update only if port is active - otherwise - set "no change"
    if (port_cfg->enable) {
        if ((port_cfg_POEMCU->class_error_selection != cfg_class_error_selection) ||
            (port_cfg->class_error_selection != cfg_class_error_selection)) {
            if (port_cfg_POEMCU->class_error_selection != cfg_class_error_selection) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO,
                      "* Change POEMCU CH-%02d class_error_selection from %d to %d", handle,
                      port_cfg_POEMCU->class_error_selection, cfg_class_error_selection);
            }

            if (port_cfg->class_error_selection != cfg_class_error_selection) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO,
                      "* Set Config CH-%02d class_error_selection from %d to %d", handle,
                      port_cfg->class_error_selection, cfg_class_error_selection);
            }

            port_cfg->class_error_selection = cfg_class_error_selection;
            Class_error_selection = cfg_class_error_selection;

            bParamChanged = true;
        }
    }

    CFG2 = BT_port_PM_mode + (Class_error_selection << 4);

    // SET extra 0/2.5w (25deci) to port mode addition mode
    Add_power_for_port_mode_dW = port_cfg->add_power_for_port_mode_dW;

    //// check Port Additional_Power_for_Port_Mode for each port
    // if( port_cfg_POEMCU->add_power_for_port_mode_dW !=
    // port_cfg->add_power_for_port_mode_dW )
    //{
    //     DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d
    //     Additional_Power_for_Port_Mode from %d to %d",
    //                 handle, port_cfg_POEMCU->add_power_for_port_mode_dW,
    //                 port_cfg->add_power_for_port_mode_dW );
    //
    //     BT_port_Operation_Mode = port_cfg->port_operation_mode;
    //
    //     //bParamChanged = true;
    // }
    // else
    //{
    //     Add_power_for_port_mode_dW = port_cfg->add_power_for_port_mode_dW;
    // }

    // check Port priority for each port
    if (port_cfg_POEMCU->priority != port_cfg->priority) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "* Change POEMCU CH-%02d Priority from %d to %d", handle,
              port_cfg_POEMCU->priority, port_cfg->priority);

        Priority = port_cfg->priority;
        bParamChanged = true;
    }

    if (bParamChanged == true) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "[CFG-SET BT PORT PARAMS] CH=%d ,enable=%d ,ignored_inrush_check=%d ,ignore_pd_auto_class_request=%d ,bt_port_pm_mode=%d ,class_error_selection=%d ,bt_port_operation_mode=0x%X ,bPoe_legacy_mode=%d ,bt_pse_port_type=%d ,add_power_for_port_mode_dW=%d ,priority=%d",
              handle, port_cfg->enable, port_cfg->ignored_inrush_check,
              port_cfg->ignore_pd_auto_class_request, port_cfg->bt_port_pm_mode,
              port_cfg->class_error_selection, port_cfg->bt_port_operation_mode,
              port_cfg->bPoe_legacy_mode, port_cfg->bt_pse_port_power_index,
              port_cfg->add_power_for_port_mode_dW, port_cfg->priority);

        // 4.3.6        Set BT Port Parameters
        MESA_RC(meba_poe_pd_bt_set_BT_port_parameters(inst, handle, CFG1, CFG2,
                                                      BT_port_Operation_Mode,
                                                      Add_power_for_port_mode_dW, Priority));

        if (!(inst->capabilities & MEBA_POE_CTRL_EMBEDDED)) {
            VTSS_MSLEEP(500);
        }

        // read parameters from PoE
        MESA_RC(meba_poe_pd_bt_get_BT_port_parameters(inst, handle, port_cfg_POEMCU));

        if (!(inst->capabilities & MEBA_POE_CTRL_EMBEDDED)) {
            VTSS_MSLEEP(500);
        }

        MESA_RC(meba_poe_ctrl_pd_save_command(inst));

        if (!(inst->capabilities & MEBA_POE_CTRL_EMBEDDED)) {
            VTSS_MSLEEP(500);
        }

        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Save PoE settings");
    }

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_bt_set_port_layer2_lldp_pd_request(
    const meba_poe_ctrl_inst_t *const inst,
    meba_poe_port_handle_t            channel,
    uint16_t                          requested_power_single_dw, // deciwatt
    uint16_t                          requested_power_dual_a_dw, // deciwatt
    uint16_t                          requested_power_dual_b_dw, // deciwatt
    uint8_t                           cable_len,
    uint8_t                           autoclass)
{
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY,
                                   DUMMY_SEQ_NUM,
                                   CHANNEL_KEY,
                                   BT_LAYER2_LLDP_PD_KEY,
                                   channel,
                                   ((requested_power_single_dw >> 8) & 0xFF),
                                   (requested_power_single_dw & 0xFF),
                                   ((requested_power_dual_a_dw >> 8) & 0xFF),
                                   (requested_power_dual_a_dw & 0xFF),
                                   ((requested_power_dual_b_dw >> 8) & 0xFF),
                                   (requested_power_dual_b_dw & 0xFF),
                                   (autoclass << 4) + cable_len,
                                   DUMMY_BYTE};

    char *fname = "SET BT PORT LAYER2 LLDP PD REQUEST";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] CH=%d, req pwr single dw=%u, req pwr dual_a dw=%u, req pwr dual_b dw=%u, cable len=%d, autoclass=%d",
          fname, channel, requested_power_single_dw, requested_power_dual_a_dw,
          requested_power_dual_b_dw, cable_len, autoclass);

    return MESA_RC_OK;
}

typedef struct {
    uint16_t pse_allocated_power_a_or_single_dw;
    uint16_t pse_allocated_power_b_dw;
    uint16_t pse_max_power_dw;
    uint8_t  layer2_usage_status;
    uint8_t  layer2_execution_status;
    uint8_t  IEEE_BT_power_bits;
    uint8_t  cable_length_in_use;
    uint8_t  l2_cfg_port_priority;
    uint8_t  assigned_class;
} bt_lldp_pse_data_t;

static mesa_rc meba_poe_pd_bt_get_port_layer2_lldp_pse_data(const meba_poe_ctrl_inst_t *const inst,
                                                            meba_poe_port_handle_t channel,
                                                            bt_lldp_pse_data_t *ptBt_lldp_pse_data)
{
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, BT_LAYER2_LLDP_PSE_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "GET BT PORT LAYER2 LLDP PSE DATA";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    ptBt_lldp_pse_data->pse_allocated_power_a_or_single_dw = (buf[2] << 8) + buf[3];
    ptBt_lldp_pse_data->pse_allocated_power_b_dw = (buf[4] << 8) + buf[5];
    ptBt_lldp_pse_data->pse_max_power_dw = (buf[6] << 8) + buf[7];
    ptBt_lldp_pse_data->assigned_class = buf[8];
    ptBt_lldp_pse_data->layer2_usage_status = buf[9] & 0xF;
    ptBt_lldp_pse_data->layer2_execution_status = (buf[9] >> 4) & 0xF;
    ptBt_lldp_pse_data->IEEE_BT_power_bits = buf[10];
    ptBt_lldp_pse_data->cable_length_in_use = buf[11];
    ptBt_lldp_pse_data->l2_cfg_port_priority = buf[12];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] CH=%d, pse alloc pwr_a_or_single=%u [dW], pse_alloc_pwr_b=%u [dW], pse_max_pwr=%u [dW], assigned_class=%d, layer2_usage_status=%d, layer2_execution_status=%d, IEEE_BT_power_bits=%d, cable len in use=%d, l2_cfg_port_priority=%d",
          fname, channel, ptBt_lldp_pse_data->pse_allocated_power_a_or_single_dw,
          ptBt_lldp_pse_data->pse_allocated_power_b_dw, ptBt_lldp_pse_data->pse_max_power_dw,
          ptBt_lldp_pse_data->assigned_class, ptBt_lldp_pse_data->layer2_usage_status,
          ptBt_lldp_pse_data->layer2_execution_status, ptBt_lldp_pse_data->IEEE_BT_power_bits,
          ptBt_lldp_pse_data->cable_length_in_use, ptBt_lldp_pse_data->l2_cfg_port_priority);

    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_bt_globals_cfg_set(const meba_poe_ctrl_inst_t *const inst,
                                            meba_poe_global_cfg_t            *cfg_global)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_global_cfg_t *current_global_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.global);

    current_global_cfg->global_ignore_pd_auto_class_request =
        cfg_global->global_ignore_pd_auto_class_request;
    current_global_cfg->global_legacy_pd_class_mode = cfg_global->global_legacy_pd_class_mode;

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "meba_poe_pd_bt_set_globals_cfg, current_global_cfg->power_supply_poe_limit_w= %d , cfg_global->power_supply_poe_limit_w=%d",
          current_global_cfg->power_supply_poe_limit_w, cfg_global->power_supply_poe_limit_w);

    if ((current_global_cfg->power_supply_poe_limit_w == cfg_global->power_supply_poe_limit_w)) {
        return MESA_RC_OK;
    }

    current_global_cfg->power_supply_poe_limit_w = cfg_global->power_supply_poe_limit_w;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Update globals configuration for controller");

    uint16_t power_consumption_w;
    uint16_t max_shutdown_voltage_dv;
    uint16_t min_shutdown_voltage_dv;
    uint8_t  guard_band;
    uint8_t  power_bank;    // The current active power bank
    uint16_t power_limit_w; // The disconnection power level of a specific power bank

    MESA_RC(pd_get_power_supply_parameters(inst, &power_consumption_w, &max_shutdown_voltage_dv,
                                           &min_shutdown_voltage_dv, &guard_band, &power_bank,
                                           &power_limit_w));

    if (power_limit_w != cfg_global->power_supply_poe_limit_w) {
        power_limit_w = cfg_global->power_supply_poe_limit_w;

        MESA_RC(meba_poe_pd_set_power_banks(inst, power_bank, power_limit_w,
                                            max_shutdown_voltage_dv, min_shutdown_voltage_dv, 0));
    }

    return MESA_RC_OK;
}

// PoE port internal status read from poe mcu.
char *get_bt_port_internal_status_description(uint8_t bt_port_status)
{
    switch (bt_port_status) {
        //--- Port off ---//
    case BT_0x06_OFF_Main_supply_voltage_is_high:     return "0x06: P.S Voltage to High";
    case BT_0x07_OFF_Main_supply_voltage_is_low:      return "0x07: P.S Voltage to Low";
    case BT_0x08_OFF_Disable_all_ports_pin_is_active: return "0x08: Disable all Port by I/O pin";
    case BT_0x0C_OFF_Non_existing_port_number:        return "0x0C: Invalid Port Index";
    case BT_0x11_OFF_Port_is_yet_undefined:           return "0x11: Port is yet undefined";
    case BT_0x12_OFF_Internal_hardware_fault:         return "0x12: Internal Hardware Fault";
    case BT_0x1A_OFF_User_setting:                    return "0x1A: Disable Command";
    case BT_0x1B_OFF_Detection_is_in_process:         return "0x1B: Detection in process (searching)";
    case BT_0x1C_OFF_Non_802_3AF_AT_powered_device:   return "0x1C: None-standard 802.3AF-AT PD";
    case BT_0x1E_OFF_Underload_state:                 return "0x1E: Underload";
    case BT_0x1F_OFF_Overload_state:                  return "0x1F: Overload";
    case BT_0x20_OFF_Power_budget_exceeded:           return "0x20: Exceeded Overall Power Budget";
    case BT_0x21_OFF_Internal_hardware_routing_error:
        return "0x21: OFF Internal hardware routing error";
    case BT_0x22_OFF_Configuration_change:            return "0x22: Configuration Update In Procerss";
    case BT_0x24_OFF_Voltage_injection_into_the_port: return "0x24: Ext Voltage Was injected";
    case BT_0x25_OFF_Improper_Cap_Det_results_or_Det_val_indicating_short:
        return "0x25: PD Capacitor out of range";
    case BT_0x26_OFF_Discharged_load:              return "0x26: Discharged load";
    case BT_0x34_OFF_Short_condition:              return "0x34: Shortage";
    case BT_0x35_OFF_Over_temperature_at_the_port: return "0x35: Port Over Temperature";
    case BT_0x36_OFF_Device_is_too_hot:            return "0x36: Silicon-Die Over Temperature";
    case BT_0x37_Unknown_device_port_status:       return "0x37: Unknown device port status";
    case BT_0x3C_OFF_Power_Mng_Static_calc_pwr_exceed_pwr_limit:
        return "0x3C: Stat Pwr Management > Pwr Limit";
    case BT_0x3D_OFF_Power_Management_Static_ovl:       return "0x3D: PD Class > Port Max Pwr";
    case BT_0x41_OFF_Power_denied_Hardware_power_limit: return "0x41: PD Class > PoE-IC max Class";
    case BT_0x43_OFF_Class_Error:                       return "0x43: Class_Error";
    case BT_0x44_OFF_Port_turn_off_during_host_crash:
        return "0x44: port turn off during host crash";
    case BT_0x45_OFF_Delivering_power_forced_off_during_host_crash:
        return "0x45: pwr forced off during host crash";
    case BT_0x46_OFF_Enabled_port_forced_off_during_host_crash:
        return "0x46: forced off during host crash";
    case BT_0x47_OFF_Forced_power_crash_error:   return "0x47: Forced power crash_error";
    case BT_0x48_OFF_recovery_UDL:               return "0x48: recovery UDL";
    case BT_0x49_OFF_recovery_PG:                return "0x49: recovery PG";
    case BT_0x4A_OFF_recovery_OVL:               return "0x4A: recovery OVL";
    case BT_0x4B_OFF_recovery_SC:                return "0x4B: recovery SC";
    case BT_0x4C_OFF_recovery_voltage_injection: return "0x4C: recovery voltage injection";
    case BT_0x80_ON_2P_Port_delivering_non_IEEE: return "0x80: 2P None IEEE";
    case BT_0x81_ON_2P_Port_delivering_IEEE:     return "0x81: 2P IEEE";
    case BT_0x82_ON_4P_Port_that_deliver_only_2_Pair_non_IEEE:
        return "0x82: 4P Pwr on 2P None IEEE";
    case BT_0x83_ON_4P_Port_delivering_2P_non_IEEE:  return "0x83: 4P Pwr on 2P None IEEE";
    case BT_0x84_ON_4P_Port_delivering_4P_non_IEEE:  return "0x84: 4P Pwr on 4P None IEEE";
    case BT_0x85_ON_4P_Port_delivering_2P_IEEE_SSPD: return "0x85: 4P Pwr on 2P IEEE SSPD";
    case BT_0x86_ON_4P_Port_delivering_4P_IEEE_SSPD: return "0x86: 4P Pwr on 4P IEEE SSPD";
    case BT_0x87_ON_4P_Port_delivering_4P_IEEE_DSPD_1st_phase:
        return "0x87: 4P Pwr on 2P IEEE DSPD 1st-phase";
    case BT_0x88_ON_4P_Port_delivering_2P_IEEE_DSPD: return "0x88: 4P Pwr on 2P IEEE DSPD";
    case BT_0x89_ON_4P_Port_delivering_4P_IEEE_DSPD: return "0x89: 4P Pwr on 4P IEEE DSPD";
    case BT_0x90_ON_Force_Power_BT_2P:               return "0x90: 2P Force Power BT";
    case BT_0x91_ON_Force_Power_BT_4P:               return "0x91: 4P Force Power BT";
    case BT_0xA0_OFF_Force_Power_BT_Error:           return "0xA0: Force Pwr-BT Error";
    case BT_0xA7_OFF_Connection_Check_error:         return "0xA7: None PoE Ethernet Device";
    case BT_0xA8_OFF_Open_Port_is_not_connected:     return "0xA8: No Device (open)";
    default:                                         {
        return "?????";
    }
    }
}

typedef struct {
    uint8_t System_Events_Mask_Register;
    uint8_t Device_Events_Mask_Register;
    uint8_t Port_Events_Mask_Register;
} bt_events_interrupt_mask_t;

static mesa_rc meba_poe_pd_bt_get_BT_events_interrupt_mask(const meba_poe_ctrl_inst_t *const inst,
                                                           bt_events_interrupt_mask_t *cfg_events)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, BT_IRQ_MASK_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    char *fname = "Get BT Events Interrupt Mask";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname));

    cfg_events->System_Events_Mask_Register = buf[2] & 0x3; //
    cfg_events->Device_Events_Mask_Register = buf[3] & 0xF; //
    cfg_events->Port_Events_Mask_Register = buf[4] & 0x1F;  //

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] system events=0x%X ,device events=0x%X ,port events=0x%X", fname,
          cfg_events->System_Events_Mask_Register, cfg_events->Device_Events_Mask_Register,
          cfg_events->Port_Events_Mask_Register);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_bt_set_BT_events_interrupt_mask(const meba_poe_ctrl_inst_t *const inst,
                                                           bt_events_interrupt_mask_t cfg_events)
{
    uint8_t buf[PD_BUFFER_SIZE] = {COMMAND_KEY,
                                   DUMMY_SEQ_NUM,
                                   GLOBAL_KEY,
                                   BT_IRQ_MASK_KEY,
                                   cfg_events.System_Events_Mask_Register,
                                   cfg_events.Device_Events_Mask_Register,
                                   cfg_events.Port_Events_Mask_Register,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE,
                                   DUMMY_BYTE};

    char *fname = "Set BT Events Interrupt Mask";
    MESA_RC(pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname))

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "[%s] setting: system events=0x%X ,device events=0x%X ,port events=0x%X", fname,
          cfg_events.System_Events_Mask_Register, cfg_events.Device_Events_Mask_Register,
          cfg_events.Port_Events_Mask_Register);

    return MESA_RC_OK;
}

static mesa_rc meba_poe_pd_bt_get_bt_port_counters(const meba_poe_ctrl_inst_t *const inst,
                                                   meba_poe_port_handle_t            channel,
                                                   bt_port_counters_t *ptBT_port_counters)
{
    // Transmit the command
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, CHANNEL_KEY, BT_PORT_COUNTERS_KEY,
                                   channel,     DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE,  DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE};

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d", __FUNCTION__, __LINE__);
    char   *fname = "GET_BT_PORT_COUNTERS";
    mesa_rc rc = pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname);
    if (rc != MESA_RC_OK) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s called line %d ,rc=%d", __FUNCTION__, __LINE__, rc);
        return rc;
    }

    ptBT_port_counters->udl_count = buf[3];
    ptBT_port_counters->ovl_count = buf[4];
    ptBT_port_counters->sc_count = buf[5];
    ptBT_port_counters->invalid_signature_count = buf[6];
    ptBT_port_counters->power_denied_count = buf[7];

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "[%s] port=%d, udl_count=%d, ovl_count=%d, sc_count=%d, invalid_signature_count=%d, power_denied_count=%d",
          fname, channel, ptBT_port_counters->udl_count, ptBT_port_counters->ovl_count,
          ptBT_port_counters->sc_count, ptBT_port_counters->invalid_signature_count,
          ptBT_port_counters->power_denied_count);

    return MESA_RC_OK;
}

// * return values:
// * MESA_RC_ERROR
// * MESA_RC_OK
// * MESA_RC_ERR_PARM - invalid handle - out of scope or not poe port
mesa_rc meba_poe_ctrl_pd_bt_port_status_get(const meba_poe_ctrl_inst_t *const inst,
                                            meba_poe_port_handle_t            handle,
                                            meba_poe_port_status_t *const     port_status)
{
    if (port_status == NULL) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s port_status is NULL pointer", __FUNCTION__);
        return MESA_RC_ERROR;
    }

    mesa_bool_t bCounters_related_event = FALSE;

    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);
    meba_poe_port_private_status_t *current_port_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.ports[handle]);
    meba_poe_port_cfg_t *port_cfg_POEMCU =
        &(((poe_driver_private_t *)(inst->private_data))->cfg_POEMCU.ports[handle]);

    current_port_status->port_status.chip_state = meba_poe_pd_get_chipset(inst);
    port_status->chip_state = current_port_status->port_status.chip_state;

    if (current_port_status->port_status.chip_state == MEBA_POE_FIRMWARE_UPGRADE) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s Firmware upgrading", __FUNCTION__);
        current_port_status->port_status.assigned_pd_class_a = POE_UNDETERMINED_CLASS;
        current_port_status->port_status.assigned_pd_class_b = POE_UNDETERMINED_CLASS;
        current_port_status->port_status.pd_structure = MEBA_POE_PORT_PD_STRUCTURE_NOT_PERFORMED;
        current_port_status->port_status.meba_poe_ieee_port_state =
            MEBA_POE_IEEE_PORT_STATE_DISABLED;
        current_port_status->port_status.power_mw = 0;
        current_port_status->port_status.current_ma = 0;
        current_port_status->port_status.voltage_mv = 0;
        current_port_status->port_status.power_requested_mw = 0;

        *port_status = current_port_status->port_status;
        return MESA_RC_OK;
    }

    if (current_port_status->port_status.chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s Device not ready for reading", __FUNCTION__);
        return MESA_RC_ERROR;
    }

    // handle out of port_map_length scope
    if (handle >= inst->port_map_length) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "%s Invalid handle= %d", __FUNCTION__, handle);
        return MESA_RC_ERR_PARM;
    }

    // check port < max poe ports
    if (handle >= inst->port_poe_length) {
        DEBUG(inst, MEBA_TRACE_LVL_NOISE, "%s Failed", __FUNCTION__);
        return MESA_RC_OK;
    }

    // not a poe port
    if (!(inst->port_map[handle].poe_capabilities & MEBA_POE_PORT_CAP_POE)) {
        DEBUG(inst, MEBA_TRACE_LVL_NOISE, "%s Not PoE port= %d", __FUNCTION__, handle);
        return MESA_RC_ERR_PARM;
    }

    mesa_bool_t bRead_lldp_pse_data = FALSE;
    mesa_bool_t has_event = FALSE;

    // any event occur on this port
    if (poe_controller[inst->index].tBT_event_cause.all_ports_event_cause[handle]) {
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has port event cause", __FUNCTION__, handle);
    }

    // in case of lldp event - lets read all status info
    if (poe_controller[inst->index].lldp_ports_event[handle]) {
        bRead_lldp_pse_data = TRUE;
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has lldp port event", __FUNCTION__, handle);
    }

    // in case that port was configured - lets read all status info
    if (poe_controller[inst->index].conf_all_ports_event_cause[handle]) {
        poe_controller[inst->index].conf_all_ports_event_cause[handle] = false; // reset flag
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has config event", __FUNCTION__, handle);
    }

    // the status should not stay at the other statuses for long time
    if ((current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_DISABLED) &&
        (current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_TEST) &&
        (current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER) &&
        (current_port_status->port_status.meba_poe_ieee_port_state !=
         MEBA_POE_IEEE_PORT_STATE_SEARCHING) &&
        (current_port_status->port_status.poe_internal_port_status !=
         BT_0x25_OFF_Improper_Cap_Det_results_or_Det_val_indicating_short)) {
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "%s port= %d, not in steady IEEE status, poe ieee port state=%s, poe internal status=%s",
              __FUNCTION__, handle,
              get_poe_ieee_port_state_description(current_port_status->port_status
                                                      .meba_poe_ieee_port_state),
              get_bt_port_internal_status_description(current_port_status->port_status
                                                          .poe_internal_port_status));
    }

    if (current_port_status->port_status.poe_internal_port_status ==
        BT_0x22_OFF_Configuration_change) {
        has_event = TRUE;
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has internal temporary disabled status=%s",
              __FUNCTION__, handle,
              get_bt_port_internal_status_description(current_port_status->port_status
                                                          .poe_internal_port_status));
    }

    if (has_event) {
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s port= %d, has_event", __FUNCTION__, handle);
    }

    mesa_bool_t bRead_port_status_and_port_class = has_event;
    mesa_bool_t bRead_port_measurements =
        has_event || poe_controller[inst->index].poe_delivering_pwr[handle];

    // adding
    current_port_status->port_status.bt_port_operation_mode =
        port_cfg_POEMCU->bt_port_operation_mode;
    current_port_status->port_status.bt_port_pm_mode = port_cfg_POEMCU->bt_port_pm_mode;
    current_port_status->port_status.bt_pse_port_power_index = port_cfg->bt_pse_port_power_index;

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "CH=%d ,bt_pse_port_power_index: %d", handle,
          current_port_status->port_status.bt_pse_port_power_index);

    if (bRead_port_status_and_port_class) {
        uint8_t  port_state;
        uint8_t  enable;
        uint8_t  assigned_class;
        uint16_t measured_port_power;
        uint8_t  last_shutdown_error_status;
        uint8_t  port_event;

        MESA_RC(meba_poe_pd_bt_get_BT_port_status(inst, handle, &port_state, &enable,
                                                  &assigned_class, &measured_port_power,
                                                  &last_shutdown_error_status, &port_event));

        bCounters_related_event =
            ((port_event & 4) != 0); // Counters Related Event bit 2 active - lets read counters

        current_port_status->port_status.assigned_pd_class_a = (assigned_class & 0xF0) >> 4;
        current_port_status->port_status.assigned_pd_class_b = assigned_class & 0xF;

        if (current_port_status->port_status.poe_internal_port_status != port_state) {
            strncpy(current_port_status->port_status.poe_port_status_description,
                    get_bt_port_internal_status_description(port_state), MAX_STR_SIZE - 1);
        }

        current_port_status->port_status.poe_internal_port_status = port_state;

        current_port_status->port_status.power_mw = measured_port_power * 100;

        poe_controller[inst->index].poe_delivering_pwr[handle] = FALSE;
        // See table 4 in the user guide for understanding the conversion - we
        // do not support all status values.

        switch (current_port_status->port_status.poe_internal_port_status) {
        case BT_0x81_ON_2P_Port_delivering_IEEE:
        case BT_0x85_ON_4P_Port_delivering_2P_IEEE_SSPD:
        case BT_0x86_ON_4P_Port_delivering_4P_IEEE_SSPD:
        case BT_0x87_ON_4P_Port_delivering_4P_IEEE_DSPD_1st_phase:
        case BT_0x88_ON_4P_Port_delivering_2P_IEEE_DSPD:
        case BT_0x89_ON_4P_Port_delivering_4P_IEEE_DSPD:           { // POE-BT
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER;
            current_port_status->port_status.is_poe_bt = true;
            poe_controller[inst->index].poe_delivering_pwr[handle] = TRUE;
            break;
        }

        case BT_0x80_ON_2P_Port_delivering_non_IEEE:
        case BT_0x82_ON_4P_Port_that_deliver_only_2_Pair_non_IEEE:
        case BT_0x83_ON_4P_Port_delivering_2P_non_IEEE:
        case BT_0x84_ON_4P_Port_delivering_4P_non_IEEE:            { // PRE-BT
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER;
            current_port_status->port_status.is_poe_bt = false;
            poe_controller[inst->index].poe_delivering_pwr[handle] = TRUE;
            break;
        }

        case BT_0x90_ON_Force_Power_BT_2P:
        case BT_0x91_ON_Force_Power_BT_4P: {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_TEST;
            poe_controller[inst->index].poe_delivering_pwr[handle] = TRUE;
            break;
        }

        case BT_0x08_OFF_Disable_all_ports_pin_is_active:
        case BT_0x1A_OFF_User_setting:
        case BT_0x22_OFF_Configuration_change:            {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_DISABLED;
            break;
        }

        // Interim state, detection going on  -     eOFF_Detection_is_in_process
        case BT_0x1B_OFF_Detection_is_in_process:
        case BT_0xA8_OFF_Open_Port_is_not_connected: // typical value when
                                                     // nothing is connected to
                                                     // the port
        {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_SEARCHING;
            break;
        }

        // Port is off due to miselenious reasones
        case BT_0x1F_OFF_Overload_state:
        case BT_0x34_OFF_Short_condition:
        case BT_0x4A_OFF_recovery_OVL:
        case BT_0x4B_OFF_recovery_SC:     {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_FAULT;
            break;
        }

        case BT_0x06_OFF_Main_supply_voltage_is_high:
        case BT_0x07_OFF_Main_supply_voltage_is_low:
        case BT_0x0C_OFF_Non_existing_port_number:
        case BT_0x11_OFF_Port_is_yet_undefined:
        case BT_0x12_OFF_Internal_hardware_fault:
        case BT_0x1C_OFF_Non_802_3AF_AT_powered_device: // Non-standart PD connected
        case BT_0x1E_OFF_Underload_state:
        case BT_0x20_OFF_Power_budget_exceeded:
        case BT_0x21_OFF_Internal_hardware_routing_error:
        case BT_0x24_OFF_Voltage_injection_into_the_port:
        case BT_0x25_OFF_Improper_Cap_Det_results_or_Det_val_indicating_short:
        case BT_0x26_OFF_Discharged_load:
        case BT_0x35_OFF_Over_temperature_at_the_port:
        case BT_0x36_OFF_Device_is_too_hot:
        case BT_0x37_Unknown_device_port_status:
        case BT_0x3C_OFF_Power_Mng_Static_calc_pwr_exceed_pwr_limit:
        case BT_0x3D_OFF_Power_Management_Static_ovl:
        case BT_0x41_OFF_Power_denied_Hardware_power_limit:
        case BT_0x43_OFF_Class_Error:
        case BT_0x44_OFF_Port_turn_off_during_host_crash:
        case BT_0x45_OFF_Delivering_power_forced_off_during_host_crash:
        case BT_0x46_OFF_Enabled_port_forced_off_during_host_crash:
        case BT_0x47_OFF_Forced_power_crash_error:
        case BT_0x48_OFF_recovery_UDL:
        case BT_0x49_OFF_recovery_PG:
        case BT_0x4C_OFF_recovery_voltage_injection:
        case BT_0xA0_OFF_Force_Power_BT_Error:
        case BT_0xA7_OFF_Connection_Check_error: // normal status when Ethernet link as laptop is
                                                 // conencted to this port
        case BT_0xFF_PORT_STATUS_ONKNOWN: {
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_OTHER_FAULT;
            break;
        }

        default: {
            // This shall never happen all states should be covered.
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Port %d: Unknown port state: 0x%X",
                  inst->port_map[handle].port_no, port_state);
            current_port_status->port_status.meba_poe_ieee_port_state =
                MEBA_POE_IEEE_PORT_STATE_OTHER_FAULT;
            break;
        }
        }

        switch (current_port_status->port_status.poe_internal_port_status) {
        case BT_0x81_ON_2P_Port_delivering_IEEE:
        case BT_0x85_ON_4P_Port_delivering_2P_IEEE_SSPD:
        case BT_0x86_ON_4P_Port_delivering_4P_IEEE_SSPD:
        case BT_0x87_ON_4P_Port_delivering_4P_IEEE_DSPD_1st_phase:
        case BT_0x88_ON_4P_Port_delivering_2P_IEEE_DSPD:
        case BT_0x89_ON_4P_Port_delivering_4P_IEEE_DSPD:           {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_ON; // ON POEBT
            break;
        }

        case BT_0x80_ON_2P_Port_delivering_non_IEEE:
        case BT_0x82_ON_4P_Port_that_deliver_only_2_Pair_non_IEEE:
        case BT_0x83_ON_4P_Port_delivering_2P_non_IEEE:
        case BT_0x84_ON_4P_Port_delivering_4P_non_IEEE:            {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_ON; // ON LEGACY
            break;
        }

        case BT_0x08_OFF_Disable_all_ports_pin_is_active:
        case BT_0x1A_OFF_User_setting:
        case BT_0x22_OFF_Configuration_change:            {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_DISABLED;
            break;
        }

        // Interim state, detection going on  -     eOFF_Detection_is_in_process
        case BT_0x1B_OFF_Detection_is_in_process:
        case BT_0xA8_OFF_Open_Port_is_not_connected: // nothing is connected to the port
        {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_NO_PD_DETECTED;
            break;
        }

        case BT_0x1F_OFF_Overload_state: {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_OVERLOAD;
            break;
        }

        case BT_0x20_OFF_Power_budget_exceeded:
        case BT_0x4A_OFF_recovery_OVL:          {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_POWER_BUDGET_EXCEEDED;
            break;
        }

        // Port is off due to miselenious reasones
        case BT_0x1C_OFF_Non_802_3AF_AT_powered_device: // Non-standart PD connected
        case BT_0x1E_OFF_Underload_state:
        case BT_0x25_OFF_Improper_Cap_Det_results_or_Det_val_indicating_short:
        case BT_0x34_OFF_Short_condition:
        case BT_0x43_OFF_Class_Error:
        case BT_0x48_OFF_recovery_UDL:
        case BT_0x4B_OFF_recovery_SC:
        case BT_0xA7_OFF_Connection_Check_error: // link as laptop is conencted to this port
        {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PD_FAULT;
            break;
        }

        case BT_0x06_OFF_Main_supply_voltage_is_high:
        case BT_0x07_OFF_Main_supply_voltage_is_low:
        case BT_0x11_OFF_Port_is_yet_undefined:
        case BT_0x12_OFF_Internal_hardware_fault:
        case BT_0x21_OFF_Internal_hardware_routing_error:
        case BT_0x24_OFF_Voltage_injection_into_the_port:
        case BT_0x26_OFF_Discharged_load:
        case BT_0x35_OFF_Over_temperature_at_the_port:
        case BT_0x36_OFF_Device_is_too_hot:
        case BT_0x3C_OFF_Power_Mng_Static_calc_pwr_exceed_pwr_limit:
        case BT_0x3D_OFF_Power_Management_Static_ovl:
        case BT_0x41_OFF_Power_denied_Hardware_power_limit:
        case BT_0x44_OFF_Port_turn_off_during_host_crash:
        case BT_0x45_OFF_Delivering_power_forced_off_during_host_crash:
        case BT_0x46_OFF_Enabled_port_forced_off_during_host_crash:
        case BT_0x47_OFF_Forced_power_crash_error:
        case BT_0x49_OFF_recovery_PG:
        case BT_0x4C_OFF_recovery_voltage_injection:
        case BT_0xA0_OFF_Force_Power_BT_Error:
        case BT_0xFF_PORT_STATUS_ONKNOWN:                               {
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_PSE_FAULT;
            break;
        }
        default: {
            // statuses to be mapped on higher software level:
            // MEBA_POE_NOT_SUPPORTED
            // MEBA_POE_UNKNOWN_STATE
            // MEBA_POE_DISABLED_INTERFACE_SHUTDOWN

            // This shall never happen all states should be covered.
            DEBUG(inst, MEBA_TRACE_LVL_ERROR, "Port %d: Unknown port state: 0x%X",
                  inst->port_map[handle].port_no, port_state);
            current_port_status->port_status.meba_poe_port_state = MEBA_POE_UNKNOWN_STATE;
            break;
        }
        }

        if (current_port_status->port_status.meba_poe_port_state == MEBA_POE_PD_ON) {
            if ((port_state == BT_0x87_ON_4P_Port_delivering_4P_IEEE_DSPD_1st_phase) ||
                (port_state == BT_0x88_ON_4P_Port_delivering_2P_IEEE_DSPD) ||
                (port_state == BT_0x89_ON_4P_Port_delivering_4P_IEEE_DSPD)) {
                current_port_status->port_status.pd_type_sspd_dspd = 2;
            } else {
                current_port_status->port_status.pd_type_sspd_dspd = 1;
            }
        } else {
            current_port_status->port_status.pd_type_sspd_dspd = 0;
        }

        if ((current_port_status->port_status.poe_internal_port_status ==
             BT_0x1C_OFF_Non_802_3AF_AT_powered_device) ||
            (current_port_status->port_status.poe_internal_port_status ==
             BT_0x1E_OFF_Underload_state) ||
            (current_port_status->port_status.poe_internal_port_status ==
             BT_0x25_OFF_Improper_Cap_Det_results_or_Det_val_indicating_short) ||
            (current_port_status->port_status.poe_internal_port_status ==
             BT_0xA7_OFF_Connection_Check_error)) {
            current_port_status->port_status.is_fault_link_without_power = true;
        } else {
            current_port_status->port_status.is_fault_link_without_power = false;
        }

        current_port_status->port_status.power_requested_mw = 0;
        // current_port_status->port_status.auto_class = 1 << 2; // We do
        // support auto class analyze

        uint8_t  port_phy_info;
        uint8_t  measured_class;
        uint8_t  requested_class;
        uint16_t requested_power_dW;
        uint16_t assigned_power_dW = 0;
        uint8_t  auto_class_support;
        uint16_t auto_class_measurement_dw;

        // 'Get BT Class Power' driver
        MESA_RC(meba_poe_pd_bt_get_BT_port_class(inst, handle, &port_state, &port_phy_info,
                                                 &measured_class, &requested_class,
                                                 &requested_power_dW, &assigned_class,
                                                 &assigned_power_dW, &auto_class_support,
                                                 &auto_class_measurement_dw));

        // Convert from deciwatt to milliWatts
        current_port_status->port_status.power_requested_mw = requested_power_dW * 100;
        current_port_status->port_status.pd_structure = port_phy_info & 0x0F;
        // current_port_status->port_status.poe_internal_port_status = port_state;

        // Convert from deciwatt to milliWatts
        current_port_status->port_status.power_assigned_mw = assigned_power_dW * 100;
        current_port_status->port_status.measured_pd_class_a = (measured_class & 0xF0) >> 4;
        current_port_status->port_status.measured_pd_class_b = measured_class & 0xF;
        current_port_status->port_status.requested_pd_class_a = (requested_class & 0xF0) >> 4;
        current_port_status->port_status.requested_pd_class_b = requested_class & 0xF;

        // auto_class_support = 0 : Autoclass detection not performed.
        // auto_class_support = 1 : The PD does not support physical auto class.
        // auto_class_support = 2 : The PD supports physical auto class.
        // current_port_status->port_status.autoclass_support = auto_class_support;

        if (auto_class_support == 0x2) {
            // Convert from deciwatt to milliWatts
            current_port_status->port_status.measured_autoclass_power_mw =
                auto_class_measurement_dw * 100;
        } else {
            current_port_status->port_status.measured_autoclass_power_mw = 0;
        }

        current_port_status->port_status.auto_class = auto_class_support;
    }

    if (bRead_port_measurements) {
        uint16_t               main_voltage_dv = 0;
        mesa_poe_milliampere_t calculated_current_ma = 0;
        uint16_t               port_power_consumption_dw = 0;
        uint16_t               port_voltage_dv = 0;

        if (current_port_status->port_status.meba_poe_ieee_port_state ==
            MEBA_POE_IEEE_PORT_STATE_DELIVERING_POWER) {
            meba_poe_pd_bt_get_BT_port_measurements(inst, handle, &main_voltage_dv,
                                                    &calculated_current_ma,
                                                    &port_power_consumption_dw, &port_voltage_dv);
        }

        current_port_status->port_status.power_mw = port_power_consumption_dw * 100; // dw -> mw
        current_port_status->port_status.current_ma = calculated_current_ma;
        current_port_status->port_status.voltage_mv = port_voltage_dv * 100; // dv -> mv
    }

    if (bRead_lldp_pse_data) {
        bt_lldp_pse_data_t tBt_lldp_pse_data;
        MESA_RC(meba_poe_pd_bt_get_port_layer2_lldp_pse_data(inst, handle, &tBt_lldp_pse_data));

        current_port_status->port_status.pse_data.power_pairs_control_ability = false;
        current_port_status->port_status.pse_data.pse_max_avail_power_mw =
            tBt_lldp_pse_data.pse_max_power_dw * 100;
        current_port_status->port_status.pse_data.power_status =
            (tBt_lldp_pse_data.IEEE_BT_power_bits & 0x3) << 10 |
            (tBt_lldp_pse_data.IEEE_BT_power_bits & 0xC) << 12;

        // update alt a,b and single allocated fields
        current_port_status->port_status.pse_data.pse_alloc_power_alt_a_mw =
            tBt_lldp_pse_data.pse_allocated_power_a_or_single_dw * 100;
        current_port_status->port_status.pse_data.pse_alloc_power_alt_b_mw =
            tBt_lldp_pse_data.pse_allocated_power_b_dw * 100;
        current_port_status->port_status.pse_data.pse_allocated_power_mw =
            tBt_lldp_pse_data.pse_allocated_power_a_or_single_dw * 100;

        // here we take the original requested power values we got from the lldp
        // pd request packet
        current_port_status->port_status.pse_data.requested_power_mode_a_mw =
            current_port_status->requested_power_mode_a_mw;
        current_port_status->port_status.pse_data.requested_power_mode_b_mw =
            current_port_status->requested_power_mode_b_mw;
        current_port_status->port_status.pse_data.pd_requested_power_mw =
            current_port_status->requested_power_single_mw;

        // These values are used to fill basic fields of LLDP frame
        switch (tBt_lldp_pse_data.IEEE_BT_power_bits & 0x3) {
        case 0: // Undefined
            current_port_status->port_status.pse_data.pse_power_pair = 1;
            break;
        case 1: // Alternative A
            current_port_status->port_status.pse_data.pse_power_pair = 1;
            break;
        case 2: // Alternative B
            current_port_status->port_status.pse_data.pse_power_pair = 2;
            break;
        case 3: // Both alternatives
            current_port_status->port_status.pse_data.pse_power_pair = 1;
            break;
        }

        if (current_port_status->port_status.assigned_pd_class_a >= 4) {
            // Note: value 1:class=0. value 2:class=1, etc. 5 = Class 4 and above
            current_port_status->port_status.pse_data.power_class = 5;

        } else if (current_port_status->port_status.assigned_pd_class_a < 0) {
            current_port_status->port_status.pse_data.power_class = 1;
        }

        // these values are used to fill DLL classification fields of LLDP frame

        // type << 6 | source << 4 | prio
        uint8_t type = 1;   // always a PSE
        uint8_t source = 1; // Primary Power Souce
        current_port_status->port_status.pse_data.pse_power_type =
            type << 6 | source << 4 | tBt_lldp_pse_data.l2_cfg_port_priority;

        // Proprietary parameter. Cable len in meters
        current_port_status->port_status.pse_data.cable_len = tBt_lldp_pse_data.cable_length_in_use;

        //    Layer2 usage: Bits[3..0]
        //        0x0 ? Port is not deliver power
        //        0x1 ? Port deliver power, Using Layer1 (Assigned Class)
        //        0x2 ? Port deliver power, Using Layer1 Autoclass
        //        0x3 ? Port deliver power, using LLDP
        //        0x4 ? Port deliver power, using LLDP Autoclass
        //        0x5 ? Port deliver power, using CDP over 2P
        //        0x6 ? Port deliver power, using CDP over 4P
        //        0x7 ? Port is not deliver power and at reserve mode
        //        0x8 ? Port deliver power, using reserve mode power

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
              "current_port_status->port_status.reserved_power_mw=%d, current_port_status->port_status.power_mw=%d, current_port_status->port_status.pse_data.requested_power_single_mw=%d",
              current_port_status->port_status.reserved_power_mw,
              current_port_status->port_status.power_mw,
              current_port_status->port_status.pse_data.pd_requested_power_mw);
        if (tBt_lldp_pse_data.layer2_usage_status >= 3) {
            if (current_port_status->port_status.pd_type_sspd_dspd == 2) { // DSPD
                current_port_status->port_status.power_requested_mw =
                    current_port_status->port_status.pse_data.requested_power_mode_a_mw +
                    current_port_status->port_status.pse_data.requested_power_mode_b_mw;
                DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
                      "current_port_status->port_status.power_requested_mw=%d",
                      current_port_status->port_status.power_requested_mw);
            } else { //(current_port_status->port_status.pd_type_sspd_dspd == 1)
                     //// SSPD
                current_port_status->port_status.power_requested_mw =
                    current_port_status->port_status.pse_data.pd_requested_power_mw;
                DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
                      "current_port_status->port_status.pse_data.requested_power_single_mw=%d",
                      current_port_status->port_status.pse_data.pd_requested_power_mw);
            }
        }

        current_port_status->port_status.is_lldp_pdu = FALSE;

        if ((tBt_lldp_pse_data.layer2_usage_status >= 3) &&
            (tBt_lldp_pse_data.layer2_usage_status <= 6)) {
            current_port_status->port_status.reserved_power_mw =
                current_port_status->port_status.power_requested_mw;
            current_port_status->port_status.is_lldp_pdu = TRUE;
        } else {
            current_port_status->port_status.reserved_power_mw =
                current_port_status->port_status.power_mw;
        }

        // This value is specificed in Table 79-6f IEEE 803.2bt/D3.7 Type 3 PSE = 0. Type 4 PSE = 2
        current_port_status->port_status.system_setup = 2;

        current_port_status->port_status.pse_data.layer2_execution_status =
            tBt_lldp_pse_data.layer2_execution_status;

        current_port_status->port_status.pse_data.layer2_usage_status =
            tBt_lldp_pse_data.layer2_usage_status;

        // Layer2 LLDP/CDP request not pending (0x1-Layer2 LLDP/CDP request pending)
        if (tBt_lldp_pse_data.layer2_execution_status != 1) {
            poe_controller[inst->index].lldp_ports_event[handle] = FALSE;
        }

        DEBUG(inst, MEBA_TRACE_LVL_NOISE, "CH=%d ,UNG status=%d ,intStatus=0x%X", handle,
              current_port_status->port_status.meba_poe_port_state,
              current_port_status->port_status.poe_internal_port_status);
    }

    if (bCounters_related_event) {
        bt_port_counters_t tBT_port_counters = {};

        // 'Get BT Class Power' driver
        MESA_RC(meba_poe_pd_bt_get_bt_port_counters(inst, handle, &tBT_port_counters));

        current_port_status->port_status.bt_port_counters.udl_count = tBT_port_counters.udl_count;
        current_port_status->port_status.bt_port_counters.ovl_count = tBT_port_counters.ovl_count;
        current_port_status->port_status.bt_port_counters.sc_count = tBT_port_counters.sc_count;
        current_port_status->port_status.bt_port_counters.invalid_signature_count =
            tBT_port_counters.invalid_signature_count;
        current_port_status->port_status.bt_port_counters.power_denied_count =
            tBT_port_counters.power_denied_count;

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "BT PoE counters:");
        DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
              "port=%d, udl_count=%d, ovl_count=%d, sc_count=%d, invalid_signature_count=%d, power_denied_count=%d",
              handle, current_port_status->port_status.bt_port_counters.udl_count,
              current_port_status->port_status.bt_port_counters.ovl_count,
              current_port_status->port_status.bt_port_counters.sc_count,
              current_port_status->port_status.bt_port_counters.invalid_signature_count,
              current_port_status->port_status.bt_port_counters.power_denied_count);
    }

    *port_status = current_port_status->port_status;
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_bt_port_prebt_pd_data_set(const meba_poe_ctrl_inst_t *const inst,
                                                   meba_poe_port_handle_t            handle,
                                                   meba_poe_pd_data_t               *pd_data)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_port_private_status_t *current_port_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.ports[handle]);

    // Save requested power values in driver private data.
    // The request values are needed to construct LLDP to be sent to PD.
    current_port_status->requested_power_mode_a_mw = pd_data->pd_requested_power_mw;
    current_port_status->requested_power_mode_b_mw = pd_data->pd_requested_power_mw;
    current_port_status->requested_power_single_mw = pd_data->pd_requested_power_mw;

    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "UPDATE LLDP-PREBT: Set Max Power to %d mW. Cable length = %d meter",
          pd_data->pd_requested_power_mw, port_cfg->cable_length * 10);

    return meba_poe_pd_bt_set_port_layer2_lldp_pd_request(
        inst, handle,
        pd_data->pd_requested_power_mw / 100, // convert from milliwatt to deciwatt
        pd_data->pd_requested_power_mw / 100, // convert from milliwatt to deciwatt
        pd_data->pd_requested_power_mw / 100, // convert from milliwatt to deciwatt
        port_cfg->cable_length,               // 10 = 100m, 5=50m
        0);
}

mesa_rc meba_poe_ctrl_pd_bt_port_bt_pd_data_set(const meba_poe_ctrl_inst_t *const inst,
                                                meba_poe_port_handle_t            handle,
                                                meba_poe_pd_bt_data_t            *pd_data)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "UPDATE LLDP-BT: Set Max Power SINGLE=%d mW, ALT-A=%d mW, ALT-B=%d mW. Cable length = %d meter",
          pd_data->pd_requested_power_single_mw, pd_data->pd_requested_power_alt_a_mw,
          pd_data->pd_requested_power_alt_b_mw, port_cfg->cable_length * 10);

    meba_poe_port_private_status_t *current_port_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.ports[handle]);

    // Save requested power values in driver private data.
    // The request values are needed to construct LLDP to be sent to PD.
    current_port_status->requested_power_mode_a_mw = pd_data->pd_requested_power_alt_a_mw;
    current_port_status->requested_power_mode_b_mw = pd_data->pd_requested_power_alt_b_mw;
    current_port_status->requested_power_single_mw = pd_data->pd_requested_power_single_mw;

    MESA_RC(meba_poe_pd_bt_set_port_layer2_lldp_pd_request(inst, handle,
                                                           pd_data->pd_requested_power_single_mw /
                                                               100, // convert mW->dW
                                                           pd_data->pd_requested_power_alt_a_mw /
                                                               100, // convert mW->dW
                                                           pd_data->pd_requested_power_alt_b_mw /
                                                               100, // convert mW->dW
                                                           port_cfg
                                                               ->cable_length, // 10 = 100m, 5=50m
                                                           0));

    poe_controller[inst->index].lldp_ports_event[handle] =
        TRUE; // sign handle port as needed for read get lldp pse data
    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_bt_port_pd_data_clear(const meba_poe_ctrl_inst_t *const inst,
                                               meba_poe_port_handle_t            handle)
{
    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    meba_poe_port_cfg_t *port_cfg =
        &(((poe_driver_private_t *)(inst->private_data))->cfg.ports[handle]);

    // the Only way to disable LLDP is to disable PoE and then re-enable

    meba_poe_port_cfg_t req_port_cfg;

    req_port_cfg.enable = false;
    req_port_cfg.bt_port_pm_mode = port_cfg->bt_port_pm_mode;
    req_port_cfg.priority = port_cfg->priority;
    req_port_cfg.bPoe_legacy_mode = port_cfg->bPoe_legacy_mode;
    req_port_cfg.bt_pse_port_power_index = port_cfg->bt_pse_port_power_index;
    req_port_cfg.ignore_pd_auto_class_request = port_cfg->ignore_pd_auto_class_request;
    req_port_cfg.cable_length = port_cfg->cable_length;

    // change only auto class state
    MESA_RC(meba_poe_ctrl_pd_bt_port_cfg_set(inst, handle, &req_port_cfg));

    req_port_cfg.enable = true;
    req_port_cfg.bt_port_pm_mode = port_cfg->bt_port_pm_mode;
    req_port_cfg.priority = port_cfg->priority;
    req_port_cfg.bPoe_legacy_mode = port_cfg->bPoe_legacy_mode;
    req_port_cfg.bt_pse_port_power_index = port_cfg->bt_pse_port_power_index;
    req_port_cfg.ignore_pd_auto_class_request = port_cfg->ignore_pd_auto_class_request;
    req_port_cfg.cable_length = port_cfg->cable_length;

    // change only auto class state
    MESA_RC(meba_poe_ctrl_pd_bt_port_cfg_set(inst, handle, &req_port_cfg));

    meba_poe_port_private_status_t *current_port_status =
        &(((poe_driver_private_t *)(inst->private_data))->status.ports[handle]);

    current_port_status->requested_power_mode_a_mw = 0;
    current_port_status->requested_power_mode_b_mw = 0;
    current_port_status->requested_power_single_mw = 0;

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "port=%d clear requested_power_mode_a_mw = %d", handle,
          current_port_status->requested_power_single_mw);

    return MESA_RC_OK;
}

//--------   Gen7 matrix functions -------//

static mesa_rc pd77010_gen7_set_all_matrix_ports(const meba_poe_ctrl_inst_t *const inst,
                                                 uint8_t prod_max_poe_ports)
{
    for (uint8_t i = 0; ((i < POE_MAX_PORTS) && (i < prod_max_poe_ports)); i++) {
        // check if actual ports matrix configure matches the ports map table - if not return error

        // not PoE port - should be 255
        uint8_t port_a = 255;
        uint8_t port_b = 255;
        if (inst->port_map[i].poe_capabilities & MEBA_POE_PORT_CAP_POE) {
            // if any of them are not matching - print it's index and return
            // error
            DEBUG(inst, MEBA_TRACE_LVL_INFO,
                  "%s ,matrix param mismatch at logical port index=%d ,port_a(required=%d) ,port_b(required=%d)",
                  __FUNCTION__, i, inst->port_map[i].phys_port_a, inst->port_map[i].phys_port_b);

            port_a = inst->port_map[i].phys_port_a;
            port_b = inst->port_map[i].phys_port_b;
        }

        DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s(%s): setting matrix, CH=%d ,port_a=%d ,port_b=%d",
              __FUNCTION__, inst->adapter_name, i, port_a, port_b);
        MESA_RC(meba_poe_pd_set_temporary_matrix(inst, i, port_a, port_b));
    }

    return MESA_RC_OK;
}

// true  - matrix is updated
// false - should update matrix
static mesa_rc pd77010_check_gen7_for_active_update(const meba_poe_ctrl_inst_t *const inst,
                                                    uint8_t prod_max_poe_ports,
                                                    BOOL   *pNeed_to_update_matrix)
{
    *pNeed_to_update_matrix = FALSE;

    for (uint8_t i = 0; i < POE_MAX_PORTS; i++) {
        uint8_t port_a, port_b;
        MESA_RC(meba_poe_pd_get_active_matrix(inst, i, &port_a, &port_b));

        // in case of 2pair port - the port_b which not in use returns the value
        // 78
        if (port_b == 78)
            port_b = 255;

        // check if actual ports matrix configure matches the ports map table -
        // if not return error
        if (i < prod_max_poe_ports) {
            if (inst->port_map[i].poe_capabilities & MEBA_POE_PORT_CAP_POE) {
                // if any of them are not matching - print it's index and return
                // error
                if ((port_a != inst->port_map[i].phys_port_a) ||
                    (port_b != inst->port_map[i].phys_port_b)) {
                    DEBUG(inst, MEBA_TRACE_LVL_INFO,
                          "%s ,matrix param mismatch at logical port index=%d ,port_a(exist=%d ,required=%d) ,port_b(exist=%d ,required=%d)",
                          __FUNCTION__, i, port_a, inst->port_map[i].phys_port_a, port_b,
                          inst->port_map[i].phys_port_b);

                    DEBUG(inst, MEBA_TRACE_LVL_INFO, "matrix needs to be updated");
                    *pNeed_to_update_matrix = TRUE;
                    return MESA_RC_OK;
                }
            }
        }
    }

    return MESA_RC_OK;
}

//---------------- Gen7 matrix --------------------//

typedef enum {
    PROGRAM_MATRIX_NEVER_SENT = 0x00,
    PROGRAM_MATRIX_SUCCESS = 0x01,
    PROGRAM_MATRIX_IN_PROGRESS = 0x02,
    PROGRAM_MATRIX_DEFAULT_AFTER_RESET = 0x03,
    PROGRAM_MATRIX_FAILED = 0x0F
} program_matrix_status_t;

typedef enum {
    ACTIVE_MATRIX_RESET = 0x00,
    ACTIVE_MATRIX_VALID = 0x01,
    ACTIVE_MATRIX_ERROR = 0x02
} active_matrix_status_t;

typedef struct {
    program_matrix_status_t ProgramMatrixStatus;
    active_matrix_status_t  ActiveMatrixStatus;
    uint16_t                DeviceMatrixConfigError;
} meba_poe_matrix_status_t;

mesa_rc pd77010_bt_get_program_global_matrix_status(const meba_poe_ctrl_inst_t *const inst,
                                                    meba_poe_matrix_status_t         *ptStatus)
{
    // Send request to get program global matrix status
    uint8_t buf[PD_BUFFER_SIZE] = {REQUEST_KEY, DUMMY_SEQ_NUM, GLOBAL_KEY, GEN7_BT_TMP_MATRIX_KEY,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE,  DUMMY_BYTE,    DUMMY_BYTE, DUMMY_BYTE,
                                   DUMMY_BYTE};

    char *fname = "GET PROGRAM GLOBAL MATRIX STATUS";
    if (pd_tx_rx(inst, __FUNCTION__, __LINE__, buf, fname) != MESA_RC_OK) {
        return MESA_RC_ERROR;
    }

    ptStatus->ProgramMatrixStatus = (program_matrix_status_t)buf[2];
    ptStatus->ActiveMatrixStatus = (active_matrix_status_t)buf[3];
    ptStatus->DeviceMatrixConfigError = ((uint16_t)buf[4] << 8) | (uint16_t)buf[5];

    DEBUG(inst, 0,
          "[%s] ProgramMatrixStatus=%d, ActiveMatrixStatus=%d, DeviceMatrixConfigError=0x%04X",
          fname, ptStatus->ProgramMatrixStatus, ptStatus->ActiveMatrixStatus,
          ptStatus->DeviceMatrixConfigError);

    // Expand the details for each field
    switch (ptStatus->ProgramMatrixStatus) {
    case PROGRAM_MATRIX_NEVER_SENT:
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Program Matrix Status: 0x00 : Program matrix was never sent after system reset");
        break;
    case PROGRAM_MATRIX_SUCCESS:
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Program Matrix Status: 0x01 : Last Program matrix command was successfully executed");
        break;
    case PROGRAM_MATRIX_IN_PROGRESS:
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Program Matrix Status: 0x02 : Program matrix execution in progress");
        break;
    case PROGRAM_MATRIX_DEFAULT_AFTER_RESET:
        DEBUG(inst, MEBA_TRACE_LVL_INFO,
              "Program Matrix Status: 0x03 : Default matrix after reset was set");
        break;
    case PROGRAM_MATRIX_FAILED:
        DEBUG(
            inst, MEBA_TRACE_LVL_INFO,
            "Program Matrix Status: 0x0F : Last Program matrix command failed to execute due to configuration errors in the temporary matrix");
        break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Program Matrix Status: Unknown status code 0x%02X",
              ptStatus->ProgramMatrixStatus);
        break;
    }

    switch (ptStatus->ActiveMatrixStatus) {
    case ACTIVE_MATRIX_RESET:
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Active Matrix Status: 0x00 : Reset value");
        break;
    case ACTIVE_MATRIX_VALID:
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Active Matrix Status: 0x01 : The active matrix is valid");
        break;
    case ACTIVE_MATRIX_ERROR:
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Active Matrix Status: 0x02 : Active-matrix error");
        break;
    default:
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Active Matrix Status: Unknown status code 0x%02X",
              ptStatus->ActiveMatrixStatus);
        break;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "Device Matrix Config Error bits[15:0]: 0x%04X",
          ptStatus->DeviceMatrixConfigError);

    // DEBUG(inst, MEBA_TRACE_LVL_INFO, "IF Matrix error is reported from a device, the
    // corresponding bit will be set to ?1?"); DEBUG(inst, MEBA_TRACE_LVL_INFO, "IF no matrix error
    // is reported from a device, the corresponding bit will remain 0"); DEBUG(inst,
    // MEBA_TRACE_LVL_INFO, "Example: Matrix configuration error that was reported from device
    // address 0x20 will set bit #0 to ?1?"); DEBUG(inst, MEBA_TRACE_LVL_INFO, "Note: For devices
    // that are not supported or not accessible, for any reason, the corresponding bit will remain
    // 0");

    return MESA_RC_OK;
}

mesa_rc meba_poe_ctrl_pd_bt_chip_initialization(const meba_poe_ctrl_inst_t *const inst,
                                                mesa_bool_t interruptible_power,
                                                int16_t     restart_cause)
{
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s enter", __FUNCTION__);

    mesa_bool_t bChangedFlag = false;
    mesa_bool_t bMatrixUpdatedFlag = false;

    poe_driver_private_t  *private_data = (poe_driver_private_t *)(inst->private_data);
    meba_poe_global_cfg_t *current_global_cfg = &(private_data->cfg.global);
    meba_poe_parameters_t  tPoE_parameters =
        ((poe_driver_private_t *)(inst->private_data))->tPoE_parameters;

    meba_poe_chip_state_t chip_state = meba_poe_pd_get_chipset(inst);
    if (chip_state != MEBA_POE_CHIPSET_FOUND) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): no poe chipset was found, chip_state=%d",
              __FUNCTION__, inst->adapter_name, chip_state);
        return MESA_RC_ERROR;
    }

    // prod max poe ports must <= inst->port_map_length
    if (inst->port_poe_length > inst->port_map_length) {
        DEBUG(inst, MEBA_TRACE_LVL_WARNING,
              "%s(%s): prod_max_poe_ports=%d is bigger then port_map_length=%d", __FUNCTION__,
              inst->adapter_name, inst->port_poe_length, inst->port_map_length);
        return MESA_RC_ERROR;
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: prod_max_poe_ports=%d", __FUNCTION__,
          inst->port_poe_length);

    uint16_t power_consumption_w;
    uint16_t max_shutdown_voltage_dv;
    uint16_t min_shutdown_voltage_dv;
    uint8_t  guard_band;
    uint8_t  bank;
    uint16_t power_limit_w;

    MESA_RC(pd_get_power_supply_parameters(inst, &power_consumption_w, &max_shutdown_voltage_dv,
                                           &min_shutdown_voltage_dv, &guard_band, &bank,
                                           &power_limit_w));

    DEBUG(inst, MEBA_TRACE_LVL_DEBUG,
          "%s(%s): power_supply_max_power_w=%d, power_limit_w=%d, current_global_cfg->power_supply_poe_limit_w=%d",
          __FUNCTION__, inst->adapter_name, inst->psu_map->max_w, power_limit_w,
          current_global_cfg->power_supply_poe_limit_w);

    current_global_cfg->power_supply_poe_limit_w = power_limit_w;

    // sets the interrupt mask, which enables or disables interrupt function
    // events (enable all events)
    bt_events_interrupt_mask_t cfg_events;
    cfg_events.System_Events_Mask_Register = 3;
    cfg_events.Device_Events_Mask_Register = 0xF;
    cfg_events.Port_Events_Mask_Register = 0x1F;

    MESA_RC(meba_poe_pd_bt_set_BT_events_interrupt_mask(inst, cfg_events));
    MESA_RC(meba_poe_pd_bt_get_BT_events_interrupt_mask(inst, &cfg_events));

    //--- individual_masks ---//
    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): syncing BT individual masks parameters", __FUNCTION__,
          inst->adapter_name);

    if (tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN6_BT) {

        // Turn off lowest priority port, when a higher priority has a PD connected.
        uint8_t ignore_high_priority;
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_IGNORE_HIGHER_PRIORITY_0x00,
                                                &ignore_high_priority, "BT- ignore_high_priority"));
        if (ignore_high_priority != tPoE_parameters.indv_mask_BT_ignore_higher_priority_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(
                inst, INDV_MASK_BT_IGNORE_HIGHER_PRIORITY_0x00,
                tPoE_parameters.indv_mask_BT_ignore_higher_priority_default));
            bChangedFlag = true;
        }

        // Support High res detection.
        uint8_t support_high_res_detection;
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_SUPPORT_HIGH_RES_DETECTION_0x10,
                                                &support_high_res_detection,
                                                "BT- support_high_res_detection"));
        if (support_high_res_detection !=
            tPoE_parameters.indv_mask_BT_support_high_res_detection_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(
                inst, INDV_MASK_BT_SUPPORT_HIGH_RES_DETECTION_0x10,
                tPoE_parameters.indv_mask_BT_support_high_res_detection_default));
            bChangedFlag = true;
        }

        // I2C restart enable - Initializes the I2C module system after 10 seconds
        // of inactivity.
        uint8_t i2c_restart_enable;
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_I2C_RESTART_ENABLE_0x1B,
                                                &i2c_restart_enable, "BT- i2c_restart_enable"));

        if (i2c_restart_enable != tPoE_parameters.indv_mask_BT_i2c_restart_enable_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_BT_I2C_RESTART_ENABLE_0x1B,
                                                    tPoE_parameters
                                                        .indv_mask_BT_i2c_restart_enable_default));
            bChangedFlag = true;
        }

        // PSE powering PSE checking
        uint8_t pse_powering_pse_checking;
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_PSE_POWERING_PSE_CHECKING_0x1F,
                                                &pse_powering_pse_checking,
                                                "BT- pse_powering_pse_checking"));

        if (pse_powering_pse_checking !=
            tPoE_parameters.indv_mask_BT_PSE_powering_PSE_checking_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(
                inst, INDV_MASK_BT_PSE_POWERING_PSE_CHECKING_0x1F,
                tPoE_parameters.indv_mask_BT_PSE_powering_PSE_checking_default));
            bChangedFlag = true;
        }
    }

    // Enable port poe led.
    uint8_t led_stream_type;
    MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_LED_STREAM_TYPE_0x20,
                                            &led_stream_type, "BT- led_stream_type"));

    if (led_stream_type != tPoE_parameters.indv_mask_BT_led_stream_type_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_BT_LED_STREAM_TYPE_0x20,
                                                tPoE_parameters
                                                    .indv_mask_BT_led_stream_type_default));
        bChangedFlag = true;
    }

    if (tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN6_BT) {
        // Layer2 Power Allocation Limit.
        uint8_t layer2_power_allocation_limit;
        MESA_RC(meba_poe_pd_get_individual_mask(inst,
                                                INDV_MASK_BT_LAYER2_POWER_ALLOCATION_LIMIT_0x2C,
                                                &layer2_power_allocation_limit,
                                                "BT- layer2_power_allocation_limit"));
        if (layer2_power_allocation_limit !=
            tPoE_parameters.indv_mask_BT_layer2_power_allocation_limit_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(
                inst, INDV_MASK_BT_LAYER2_POWER_ALLOCATION_LIMIT_0x2C,
                tPoE_parameters.indv_mask_BT_layer2_power_allocation_limit_default));
            bChangedFlag = true;
        }

        // Port LED Blinks at invalid signature or connection-check error.
        uint8_t blinks_at_invalid_signature;
        MESA_RC(meba_poe_pd_get_individual_mask(
            inst, INDV_MASK_BT_PORT_LED_BLINKS_AT_INVALID_SIGNATURE_OR_CONNECTION_CHECK_ERROR_0x30,
            &blinks_at_invalid_signature, "BT- blinks_at_invalid_signature"));
        if (blinks_at_invalid_signature !=
            tPoE_parameters
                .indv_mask_BT_Port_LED_blinks_at_invalid_signature_or_connection_check_error_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(
                inst,
                INDV_MASK_BT_PORT_LED_BLINKS_AT_INVALID_SIGNATURE_OR_CONNECTION_CHECK_ERROR_0x30,
                tPoE_parameters
                    .indv_mask_BT_Port_LED_blinks_at_invalid_signature_or_connection_check_error_default));
            bChangedFlag = true;
        }
    }

    // Support adding lldp half priority.
    uint8_t support_lldp_half_priority;
    MESA_RC(meba_poe_pd_get_individual_mask(inst,
                                            INDV_MASK_BT_SUPPORT_ADDING_LLDP_HALF_PRIORITY_0x4F,
                                            &support_lldp_half_priority,
                                            "BT- support_lldp_half_priority"));

    if (support_lldp_half_priority !=
        tPoE_parameters.indv_mask_BT_support_adding_lldp_half_priority_default) {
        MESA_RC(meba_poe_pd_set_individual_mask(
            inst, INDV_MASK_BT_SUPPORT_ADDING_LLDP_HALF_PRIORITY_0x4F,
            tPoE_parameters.indv_mask_BT_support_adding_lldp_half_priority_default));
        bChangedFlag = true;
    }

    if (tPoE_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN6_BT) {

        // HOCPP - high_over Current Pulse Protection
        uint8_t hocpp;
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_HOCPP_0x50, &hocpp,
                                                "BT- hocpp"));

        if (hocpp != tPoE_parameters.indv_mask_BT_HOCPP_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(inst, INDV_MASK_BT_HOCPP_0x50,
                                                    tPoE_parameters.indv_mask_BT_HOCPP_default));
            bChangedFlag = true;
        }

        // Single detection fail event
        uint8_t bt_single_detection_fail_event;
        MESA_RC(meba_poe_pd_get_individual_mask(inst, INDV_MASK_BT_SINGLE_DETECTION_FAIL_EVENT_0x46,
                                                &bt_single_detection_fail_event,
                                                "BT- bt_single_detection_fail_event"));

        if (bt_single_detection_fail_event !=
            bt_individual_mask__single_detection_fail_event_default) {
            MESA_RC(meba_poe_pd_set_individual_mask(
                inst, INDV_MASK_BT_SINGLE_DETECTION_FAIL_EVENT_0x46,
                bt_individual_mask__single_detection_fail_event_default));
            bChangedFlag = true;
        }
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): syncing poe matrix parameters", __FUNCTION__,
          inst->adapter_name);

    if (private_data->status.global.eDetected_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN7_BT) {

        // bt_system_status_t tBT_System_Status;
        // MESA_RC(meba_poe_pd77010_gen7_bt_get_bt_system_status(inst, &tBT_System_Status));
        // DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): nvm_user_byte=0x%X", __FUNCTION__,
        // inst->adapter_name, tBT_System_Status.nvm_user_byte);

        // if(tBT_System_Status.nvm_user_byte != 0x5E) {
        if (pd77010_check_gen7_for_active_update(inst, inst->port_poe_length,
                                                 &bMatrixUpdatedFlag) == MESA_RC_OK) {
            if (bMatrixUpdatedFlag) {
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): set ports matrix", __FUNCTION__,
                      inst->adapter_name);
                MESA_RC(pd77010_gen7_set_all_matrix_ports(inst, inst->port_poe_length));

                DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): PROGRAM MATRIX", __FUNCTION__,
                      inst->adapter_name);
                MESA_RC(pd_program_global_matrix(inst));
                DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): PROGRAM MATRIX DONE", __FUNCTION__,
                      inst->adapter_name);

                meba_poe_matrix_status_t tMatrix_status;
                MESA_RC(pd77010_bt_get_program_global_matrix_status(inst, &tMatrix_status));
                if (tMatrix_status.ActiveMatrixStatus == ACTIVE_MATRIX_ERROR) {
                    DEBUG(inst, MEBA_TRACE_LVL_WARNING, "%s(%s): Active MATRIX error", __FUNCTION__,
                          inst->adapter_name);
                    return MESA_RC_ERROR;
                }
            }
        } else {
            return MESA_RC_ERROR;
        }
        //} else {
        //     DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): matrix already updated", __FUNCTION__,
        //     inst->adapter_name);
        //}
    } else { // POE_FIRMWARE_TYPE_GEN6_BT
        // Read active matrix and compare with intended matrix before programming
        // it. Get physical port number from active matrix
        if (pd_active_matrix_verify(inst, inst->port_poe_length) != MESA_RC_OK) {
            bMatrixUpdatedFlag = true;
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): PROGRAM MATRIX", __FUNCTION__,
                  inst->adapter_name);
            MESA_RC(pd_program_global_matrix(inst));
            DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s(%s): PROGRAM MATRIX DONE", __FUNCTION__,
                  inst->adapter_name);
        } else {
            return MESA_RC_ERROR;
        }
    }

    DEBUG(inst, MEBA_TRACE_LVL_INFO,
          "%s restart_cause= %d ,ChangedFlag= %d ,bMatrixUpdatedFlag: %d ", __FUNCTION__,
          restart_cause, bChangedFlag, bMatrixUpdatedFlag);

    // save settings if:
    // matrix was changed - or -
    // cold start and somthing was modified
    if (bMatrixUpdatedFlag || (/*(restart_cause == 0) &&*/ (bChangedFlag == true))) {
        MESA_RC(meba_poe_ctrl_pd_save_command(inst));
        DEBUG(inst, MEBA_TRACE_LVL_INFO, "Save PoE settings");
    }

    if (interruptible_power) {
        meba_poe_ctrl_pd_do_reset(inst);
        VTSS_MSLEEP(3000);
    }

    return MESA_RC_OK;
}

void meba_pd_bt_driver_init(meba_poe_ctrl_inst_t       *inst,
                            char const                 *adapter_name,
                            int                         adapter_fd,
                            const char                 *adapter_path,
                            uint8_t                     i2c_addr,
                            meba_poe_ctrl_cap_t         capabilities,
                            meba_poe_port_properties_t *port_map,
                            uint32_t                    port_map_length,
                            meba_poe_psu_input_prob_t  *psu_map,
                            uint32_t                    psu_map_length,
                            meba_debug_t                debug, // Board debug output
                            meba_poe_parameters_t       tMeba_poe_parameters)
{
    int i;

    static meba_poe_ctrl_api_t meba_pd_bt_api = {
        .meba_poe_ctrl_do_detection = meba_poe_ctrl_pd_gen6_do_detection,
        .meba_poe_ctrl_chip_initialization = meba_poe_ctrl_pd_bt_chip_initialization,
        .meba_poe_ctrl_sync = meba_poe_ctrl_pd_sync,
        .meba_poe_ctrl_reset_command = meba_poe_ctrl_pd_do_reset,
        .meba_poe_ctrl_save_command = meba_poe_ctrl_pd_save_command,
        .meba_poe_ctrl_version_get = meba_poe_ctrl_pd_version_get,
        .meba_poe_ctrl_port_cfg_set = meba_poe_ctrl_pd_bt_port_cfg_set,
        .meba_poe_ctrl_port_status_get = meba_poe_ctrl_pd_bt_port_status_get,
        .meba_poe_ctrl_cfg_set = meba_poe_ctrl_pd_bt_globals_cfg_set,
        .meba_poe_ctrl_status_get = meba_poe_ctrl_pd_globals_status_get,
        .meba_poe_ctrl_debug = meba_poe_ctrl_pd_debug,
        .meba_poe_ctrl_firmware_upgrade = meba_poe_ctrl_pd_firmware_upgrade,
        .meba_poe_ctrl_prepare_firmware_upgrade = meba_poe_ctrl_pd_prepare_firmware_upgrade,
        .meba_poe_ctrl_port_capabilities_get = meba_poe_ctrl_pd_port_capabilities_get,
        .meba_poe_ctrl_port_pd_data_set = meba_poe_ctrl_pd_bt_port_prebt_pd_data_set,
        .meba_poe_ctrl_port_pd_bt_data_set = meba_poe_ctrl_pd_bt_port_bt_pd_data_set,
        .meba_poe_ctrl_port_pd_data_clear = meba_poe_ctrl_pd_bt_port_pd_data_clear,
    };

    // Assign Gen7 version
    if (tMeba_poe_parameters.eMeba_poe_firmware_type == MEBA_POE_FIRMWARE_TYPE_GEN7_BT) {
        meba_pd_bt_api.meba_poe_ctrl_do_detection = meba_poe_ctrl_pd_gen7_do_detection;
        is_firmware_version_identical = is_gen7_firmware_version_identical;
        I2C_OPERATION_DELAY_MS = GEN7_I2C_OPERATION_DELAY_MS;
    } else { // Assign Gen6 version

        is_firmware_version_identical = is_gen6_firmware_version_identical;
    }

    if (capabilities & MEBA_POE_CTRL_EMBEDDED) {
        I2C_OPERATION_DELAY_MS = 0;
    }

    poe_driver_private_t *private_data = malloc(sizeof(poe_driver_private_t));
    if (!private_data) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "malloc failed for poe_driver_private_t");
        return;
    }
    memset(private_data, 0, sizeof(poe_driver_private_t));

    private_data->cfg.ports = malloc(sizeof(meba_poe_port_cfg_t) * port_map_length);
    private_data->cfg_POEMCU.ports = malloc(sizeof(meba_poe_port_cfg_t) * port_map_length);
    private_data->status.ports = malloc(sizeof(meba_poe_port_private_status_t) * port_map_length);

    if (!private_data->cfg.ports || !private_data->cfg_POEMCU.ports ||
        !private_data->status.ports) {
        DEBUG(inst, MEBA_TRACE_LVL_ERROR, "malloc failed for poe port arrays");
        free(private_data->cfg.ports);
        free(private_data->cfg_POEMCU.ports);
        free(private_data->status.ports);
        free(private_data);
        return;
    }

    memset(private_data->cfg.ports, 0, sizeof(*(private_data->cfg.ports)) * port_map_length);
    memset(private_data->cfg_POEMCU.ports, 0,
           sizeof(*(private_data->cfg_POEMCU.ports)) * port_map_length);
    memset(private_data->status.ports, 0, sizeof(*(private_data->status.ports)) * port_map_length);

    private_data->is_bt = true;
    private_data->debug = debug;
    private_data->tPoE_parameters = tMeba_poe_parameters;
    snprintf(private_data->adapter_path, sizeof(private_data->adapter_path), "%s",
             adapter_path ? adapter_path : "");
    private_data->i2c_addr = i2c_addr;
    private_data->status.global.chip_state = MEBA_POE_CHIPSET_DETECTION;

    for (i = 0; i < port_map_length; ++i) {
        private_data->cfg.ports[i].cable_length = 255;
    }

    // Make sure initial value is different from configured value as configuration only is applied
    // when values are different.
    private_data->cfg.global.power_supply_poe_limit_w = psu_map->max_w;

    inst->api = &meba_pd_bt_api;
    inst->private_data = private_data;
    inst->adapter_fd = adapter_fd;
    inst->adapter_name = adapter_name;
    inst->capabilities = capabilities;
    inst->port_poe_length = tMeba_poe_parameters.max_poe_ports;
    inst->port_map = port_map;
    inst->port_map_length = port_map_length;
    inst->psu_map = psu_map;
    inst->psu_map_length = psu_map_length;
    poe_log_running_configuration(inst);
    DEBUG(inst, MEBA_TRACE_LVL_DEBUG, "%s Done", __FUNCTION__);

    memset(poe_controller, 0, sizeof(poe_controller));
    for (i = 0; i < VTSS_ARRSZ(poe_controller); i++) {
        poe_controller[i].save_poe_param_once = TRUE;
    }

    Set_BT_ParamsByOperationMode(inst);

    DEBUG(inst, MEBA_TRACE_LVL_INFO, "%s: private_data->tPoE_parameters.tMeba_poe_firmware_type=%d",
          __FUNCTION__, private_data->tPoE_parameters.eMeba_poe_firmware_type);

    return;
}
