// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef MICROCHIP_ETHERNET_SWITCH_API_MACSEC
#define MICROCHIP_ETHERNET_SWITCH_API_MACSEC

#include <microchip/ethernet/switch/api/types.h>
#include <microchip/ethernet/switch/api/qos.h>
#include <microchip/ethernet/switch/api/tsn.h>
#include <microchip/ethernet/switch/api/vop.h>
#include <microchip/ethernet/hdr_start.h> // ALL INCLUDE ABOVE THIS LINE

// Media Access Control Security per IEEE802.1AE-2018
// The following data types include references to sections in the standard, for example 10.7.8.
// The hardware supports the following resources:
// - 15 SecY instances (16 logical ports, but one reserved internally for uncontrolled port).
// - Rx: 64 Secure Channels, 128 Secure Associations
// - Tx: 32 Secure Channels, 64 Secure Associations (only 32 SAs used, one per SC).

/* - MAC Security Entity (SecY) management ---------------------------------- */

#define MESA_MAC_SEC_CAP_GCM_AES_128     0x0001U
#define MESA_MAC_SEC_CAP_GCM_AES_256     0x0002U
#define MESA_MAC_SEC_CAP_GCM_AES_XPN_128 0x0004U
#define MESA_MAC_SEC_CAP_GCM_AES_XPN_256 0x0008U

// TBD: Capabilities, global or per SecY ?
typedef struct {
    uint32_t ciphersuite_cap; // Supported Cipher Suites
} mesa_mac_sec_cap_t;

// MACsec SecY port
typedef struct {
    mesa_port_no_t port_no; // Physical port
    uint16_t       port_id; // 8.2.1 SCI Port ID (used by Tx SC)
} mesa_mac_sec_port_t;

// Cipher suite
typedef enum {
    MESA_MAC_SEC_CS_GCM_AES_128,
    MESA_MAC_SEC_CS_GCM_AES_256,
    MESA_MAC_SEC_CS_GCM_AES_XPN_128,
    MESA_MAC_SEC_CS_GCM_AES_XPN_256,
} mesa_mac_sec_cs_t;

// Validate frames
typedef enum {
    MESA_MAC_SEC_VF_DISABLED, // Integrity check disabled
    MESA_MAC_SEC_VF_CHECK,    // Check enabled, do not drop failed frames
    MESA_MAC_SEC_VF_STRICT    // Check enabled, drop failed frames
} mesa_mac_sec_vf_t;

// SecY configuration
typedef struct {
    mesa_mac_t        mac_addr;           // 8.2.1 SCI MAC address (used by Tx SC)
    mesa_mac_sec_vf_t validate_frames;    // 10.7.8 frame verification: validateFrames
    mesa_bool_t       replay_protect;     // 10.7.8 frame verification: replayProtect
    uint32_t          replay_window;      // 10.7.8 frame verification: replayWindow
    mesa_bool_t       protect_frames;     // 10.7.17 frame generation: protectFrames
    mesa_bool_t       always_include_sci; // 10.7.17 frame generation: alwaysIncludeSCI
    mesa_bool_t       use_es;             // 10.7.17 frame generation: useES
    mesa_bool_t       use_scb;            // 10.7.17 frame generation: useSCB
    mesa_mac_sec_cs_t cipher_suite;       // 10.7.27 cipher suite selection: currentCipherSuite
    uint32_t confidentiality_offset;      // 10.7.27 cipher suite selection: confidentialityOffset
} mesa_mac_sec_secy_conf_t;

// Add/update SecY entity configuration
mesa_rc mesa_mac_sec_secy_conf_add(const mesa_inst_t               inst,
                                   mesa_mac_sec_port_t             port,
                                   const mesa_mac_sec_secy_conf_t *conf);

// Get SecY entity configuration
mesa_rc mesa_mac_sec_secy_conf_get(const mesa_inst_t         inst,
                                   mesa_mac_sec_port_t       port,
                                   mesa_mac_sec_secy_conf_t *conf);

// Delete SecY entity configuration
mesa_rc mesa_mac_sec_secy_conf_del(const mesa_inst_t inst, mesa_mac_sec_port_t port);

// SecY control
typedef struct {
    mesa_bool_t enable; // 10.7.5 controlled port controls: ControlledPortEnabled
} mesa_mac_sec_secy_ctrl_t;

// Set SecY controlled port state
mesa_rc mesa_mac_sec_secy_ctrl_set(const mesa_inst_t               inst,
                                   mesa_mac_sec_port_t             port,
                                   const mesa_mac_sec_secy_ctrl_t *ctrl);

// Get SecY controlled port state
mesa_rc mesa_mac_sec_secy_ctrl_get(const mesa_inst_t         inst,
                                   mesa_mac_sec_port_t       port,
                                   mesa_mac_sec_secy_ctrl_t *ctrl);

// SecY port status type
typedef struct {
    mesa_bool_t mac_enabled;             // MAC_Enabled
    mesa_bool_t mac_operational;         // MAC_OPerational
    mesa_bool_t oper_point_to_point_mac; // operPointToPointMAC
} mesa_mac_sec_port_status_t;

// SecY port status
typedef struct {
    mesa_mac_sec_port_status_t uncontrolled; // 10.7.2 uncontrolled port status (same as common port)
    mesa_mac_sec_port_status_t controlled;   // 10.7.4 controlled port status
} mesa_mac_sec_secy_port_status_t;

// Get SecY port status
mesa_rc mesa_mac_sec_secy_port_status_get(const mesa_inst_t                inst,
                                          mesa_mac_sec_port_t              port,
                                          mesa_mac_sec_secy_port_status_t *status);

/* - Secure Channel (SC) management ----------------------------------------- */

// Secure Channel Identifier (SCI)
typedef struct {
    mesa_mac_t mac_addr; // MAC address
    uint16_t   port_id;  // Port ID
} mesa_mac_sec_sci_t;

// Add Rx SC to SecY
mesa_rc mesa_mac_sec_rx_sc_add(const mesa_inst_t         inst,
                               mesa_mac_sec_port_t       port,
                               const mesa_mac_sec_sci_t *sci);

// Delete Rx SC from SecY
mesa_rc mesa_mac_sec_rx_sc_del(const mesa_inst_t         inst,
                               mesa_mac_sec_port_t       port,
                               const mesa_mac_sec_sci_t *sci);

// Rx SC status
typedef struct {
    mesa_bool_t receiving;    // 10.7.12 receive SC status: receiving
    uint32_t    created_time; // 10.7.12 receive SC status: createdTime
    uint32_t    started_time; // 10.7.12 receive SC status: startedTime
    uint32_t    stopped_time; // 10.7.12 receive SC status: stoppedTime
} mesa_mac_sec_rx_sc_status_t;

// Get Rx SC status
mesa_rc mesa_mac_sec_rx_sc_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      const mesa_mac_sec_sci_t    *sci,
                                      mesa_mac_sec_rx_sc_status_t *status);

// Add Tx SC to SecY (maximum one)
mesa_rc mesa_mac_sec_tx_sc_add(const mesa_inst_t inst, mesa_mac_sec_port_t port);

// Delete Tx SC from SecY
mesa_rc mesa_mac_sec_tx_sc_del(const mesa_inst_t inst, mesa_mac_sec_port_t port);

// Tx SC status
typedef struct {
    mesa_mac_sec_sci_t sci;          // SCI
    mesa_bool_t        transmitting; // 10.7.21 transmit SC status: transmitting
    uint16_t           encoding_sa;  // 10.7.21 transmit SC status: encodingSA
    uint32_t           created_time; // 10.7.21 transmit SC status: createdTime
    uint32_t           started_time; // 10.7.21 transmit SC status: startedTime
    uint32_t           stopped_time; // 10.7.21 transmit SC status: stoppedTime
} mesa_mac_sec_tx_sc_status_t;

// Get Tx SC status
mesa_rc mesa_mac_sec_tx_sc_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      mesa_mac_sec_tx_sc_status_t *status);

/* - Secure Association (SA) management ------------------------------------- */

// Association number (0-3)
typedef uint8_t mesa_mac_sec_an_t;

// AES key, 128-bit or 256-bit
typedef struct {
    uint8_t  key[32];  // Buffer containing the key
    uint32_t len;      // Length of key in bytes (16 or 32)
    uint8_t  hash[16]; // Buffer containing the 128-bit AES key hash
    uint8_t  salt[12]; // Salt used for XPN
} mesa_mac_sec_sak_t;

// Packet number, 32-bit or 64-bit
typedef union {
    uint32_t pn;
    uint64_t xpn;
} mesa_mac_sec_pkt_num_t;

// Short SCI (SSCI), used for XPN
typedef struct {
    uint8_t buf[4];
} mesa_mac_sec_ssci_t;

// Rx SA configuration
typedef struct {
    mesa_bool_t            xpn;       // Extended packet number enable
    mesa_mac_sec_pkt_num_t next_pn;   // 10.7.13 receive SA creation: nextPN
    mesa_mac_sec_pkt_num_t lowest_pn; // 10.7.13 receive SA creation: lowestPN
    mesa_mac_sec_sak_t     sak;       // 10.7.13 receive SA creation: SAK
    mesa_mac_sec_ssci_t    ssci;      // 10.7.13 receive SA creation: ssci (XPN)
} mesa_mac_sec_rx_sa_conf_t;

// Add Rx SA to Rx SC
mesa_rc mesa_mac_sec_rx_sa_add(const mesa_inst_t                inst,
                               mesa_mac_sec_port_t              port,
                               const mesa_mac_sec_sci_t        *sci,
                               mesa_mac_sec_an_t                an,
                               const mesa_mac_sec_rx_sa_conf_t *conf);

// Get Rx SA from Rx SC
mesa_rc mesa_mac_sec_rx_sa_get(const mesa_inst_t          inst,
                               mesa_mac_sec_port_t        port,
                               const mesa_mac_sec_sci_t  *sci,
                               mesa_mac_sec_an_t          an,
                               mesa_mac_sec_rx_sa_conf_t *conf);

// Delete Rx SA from Rx SC
mesa_rc mesa_mac_sec_rx_sa_del(const mesa_inst_t         inst,
                               mesa_mac_sec_port_t       port,
                               const mesa_mac_sec_sci_t *sci,
                               mesa_mac_sec_an_t         an);

// Rx SA control
typedef struct {
    mesa_bool_t            enable;    // 10.7.15 receive SA control: enableReceive
    mesa_mac_sec_pkt_num_t next_pn;   // 10.7.15 receive SA control: updtNextPN
    mesa_mac_sec_pkt_num_t lowest_pn; // 10.7.15 receive SA control: updtLowestPN
} mesa_mac_sec_rx_sa_ctrl_t;

// Set Rx SA control
mesa_rc mesa_mac_sec_rx_sa_ctrl_set(const mesa_inst_t                inst,
                                    mesa_mac_sec_port_t              port,
                                    const mesa_mac_sec_sci_t        *sci,
                                    mesa_mac_sec_an_t                an,
                                    const mesa_mac_sec_rx_sa_ctrl_t *ctrl);

// Get Rx SA control
mesa_rc mesa_mac_sec_rx_sa_ctrl_get(const mesa_inst_t          inst,
                                    mesa_mac_sec_port_t        port,
                                    const mesa_mac_sec_sci_t  *sci,
                                    mesa_mac_sec_an_t          an,
                                    mesa_mac_sec_rx_sa_ctrl_t *ctrl);

// Rx SA status
typedef struct {
    mesa_bool_t            in_use;       // 10.7.14 receive SA status: inUse
    mesa_mac_sec_pkt_num_t next_pn;      // 10.7.14 receive SA status: nextPN
    mesa_mac_sec_pkt_num_t lowest_pn;    // 10.7.14 receive SA status: lowestPN
    uint32_t               created_time; // 10.7.14 receive SA status: createdTime
    uint32_t               started_time; // 10.7.14 receive SA status: startedTime
    uint32_t               stopped_time; // 10.7.14 receive SA status: stoppedTime
    mesa_mac_sec_ssci_t    ssci;         // 10.7.14 receive SA status: ssci (XPN)
} mesa_mac_sec_rx_sa_status_t;

// Get Rx SA status
mesa_rc mesa_mac_sec_rx_sa_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      const mesa_mac_sec_sci_t    *sci,
                                      mesa_mac_sec_an_t            an,
                                      mesa_mac_sec_rx_sa_status_t *status);

// Tx SA configuration
typedef struct {
    mesa_bool_t            xpn;             // Extended packet number enable
    mesa_mac_sec_pkt_num_t next_pn;         // 10.7.22 transmit SA creation: nextPN
    mesa_bool_t            confidentiality; // 10.7.22 transmit SA creation: confidentiality
    mesa_mac_sec_sak_t     sak;             // 10.7.22 transmit SA creation: SAK
    mesa_mac_sec_ssci_t    ssci;            // 10.7.22 transmit SA creation: ssci (XPN)
} mesa_mac_sec_tx_sa_conf_t;

// Add Tx SA to Rx SC
mesa_rc mesa_mac_sec_tx_sa_add(const mesa_inst_t                inst,
                               mesa_mac_sec_port_t              port,
                               mesa_mac_sec_an_t                an,
                               const mesa_mac_sec_tx_sa_conf_t *conf);

// Get Tx SA from Rx SC
mesa_rc mesa_mac_sec_tx_sa_get(const mesa_inst_t          inst,
                               mesa_mac_sec_port_t        port,
                               mesa_mac_sec_an_t          an,
                               mesa_mac_sec_tx_sa_conf_t *conf);

// Delete Tx SA from Rx SC
mesa_rc mesa_mac_sec_tx_sa_del(const mesa_inst_t   inst,
                               mesa_mac_sec_port_t port,
                               mesa_mac_sec_an_t   an);

// Tx SA control
typedef struct {
    mesa_bool_t enable; // 10.7.24 transmit SA control: enableTransmit
} mesa_mac_sec_tx_sa_ctrl_t;

// Set Tx SA control
mesa_rc mesa_mac_sec_tx_sa_ctrl_set(const mesa_inst_t                inst,
                                    mesa_mac_sec_port_t              port,
                                    mesa_mac_sec_an_t                an,
                                    const mesa_mac_sec_tx_sa_ctrl_t *ctrl);

// Get Tx SA control
mesa_rc mesa_mac_sec_tx_sa_ctrl_get(const mesa_inst_t          inst,
                                    mesa_mac_sec_port_t        port,
                                    mesa_mac_sec_an_t          an,
                                    mesa_mac_sec_tx_sa_ctrl_t *ctrl);

// Tx SA status
typedef struct {
    mesa_bool_t            in_use;          // 10.7.23 transmit SA status: inUse
    mesa_mac_sec_pkt_num_t next_pn;         // 10.7.23 transmit SA status: nextPN
    mesa_bool_t            confidentiality; // 10.7.23 transmit SA status: confidentiality
    uint32_t               created_time;    // 10.7.23 transmit SA status: createdTime
    uint32_t               started_time;    // 10.7.23 transmit SA status: startedTime
    uint32_t               stopped_time;    // 10.7.23 transmit SA status: stoppedTime
    mesa_mac_sec_ssci_t    ssci;            // 10.7.23 transmit SA status: ssci (XPN)
} mesa_mac_sec_tx_sa_status_t;

// Get Tx SA status
mesa_rc mesa_mac_sec_tx_sa_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      mesa_mac_sec_an_t            an,
                                      mesa_mac_sec_tx_sa_status_t *status);

#include <microchip/ethernet/hdr_end.h>
#endif // MICROCHIP_ETHERNET_SWITCH_API_MACSEC
