// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

/**
 * \file
 * \brief MACsec 2 API
 * \details This header file describes MACsec switching functions
 */

#ifndef VTSS_MAC_SEC_API_H
#define VTSS_MAC_SEC_API_H

#include <vtss/api/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(VTSS_FEATURE_MAC_SEC)

/* - MAC Security Entity (SecY) management ---------------------------------- */

// MACsec SecY port
typedef struct {
    vtss_port_no_t port_no; // Physical port
    uint16_t       port_id; // 8.2.1 SCI Port ID (used by Tx SC)
} vtss_mac_sec_port_t;

// Cipher suite
typedef enum {
    VTSS_MAC_SEC_CS_GCM_AES_128,
    VTSS_MAC_SEC_CS_GCM_AES_256,
    VTSS_MAC_SEC_CS_GCM_AES_XPN_128,
    VTSS_MAC_SEC_CS_GCM_AES_XPN_256,
} vtss_mac_sec_cs_t;

// Validate frames
typedef enum {
    VTSS_MAC_SEC_VF_DISABLED, // Integrity check disabled
    VTSS_MAC_SEC_VF_CHECK,    // Check enabled, do not drop failed frames
    VTSS_MAC_SEC_VF_STRICT    // Check enabled, drop failed frames
} vtss_mac_sec_vf_t;

// SecY configuration
typedef struct {
    vtss_mac_t        mac_addr;           // 8.2.1 SCI MAC address (used by Tx SC)
    vtss_mac_sec_vf_t validate_frames;    // 10.7.8 frame verification: validateFrames
    BOOL              replay_protect;     // 10.7.8 frame verification: replayProtect
    uint32_t          replay_window;      // 10.7.8 frame verification: replayWindow
    BOOL              protect_frames;     // 10.7.17 frame generation: protectFrames
    BOOL              always_include_sci; // 10.7.17 frame generation: alwaysIncludeSCI
    BOOL              use_es;             // 10.7.17 frame generation: useES
    BOOL              use_scb;            // 10.7.17 frame generation: useSCB
    vtss_mac_sec_cs_t cipher_suite;       // 10.7.27 cipher suite selection: currentCipherSuite
    uint32_t confidentiality_offset;      // 10.7.27 cipher suite selection: confidentialityOffset
} vtss_mac_sec_secy_conf_t;

// Add/update SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_add(const vtss_inst_t               inst,
                                   vtss_mac_sec_port_t             port,
                                   const vtss_mac_sec_secy_conf_t *conf);

// Get SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_get(const vtss_inst_t         inst,
                                   vtss_mac_sec_port_t       port,
                                   vtss_mac_sec_secy_conf_t *conf);

// Delete SecY entity configuration
vtss_rc vtss_mac_sec_secy_conf_del(const vtss_inst_t inst, vtss_mac_sec_port_t port);

// SecY control
typedef struct {
    BOOL enable; // 10.7.5 controlled port controls: ControlledPortEnabled
} vtss_mac_sec_secy_ctrl_t;

// Set SecY controlled port state
vtss_rc vtss_mac_sec_secy_ctrl_set(const vtss_inst_t               inst,
                                   vtss_mac_sec_port_t             port,
                                   const vtss_mac_sec_secy_ctrl_t *ctrl);

// Get SecY controlled port state
vtss_rc vtss_mac_sec_secy_ctrl_get(const vtss_inst_t         inst,
                                   vtss_mac_sec_port_t       port,
                                   vtss_mac_sec_secy_ctrl_t *ctrl);

// SecY port status type
typedef struct {
    BOOL mac_enabled;             // MAC_Enabled
    BOOL mac_operational;         // MAC_OPerational
    BOOL oper_point_to_point_mac; // operPointToPointMAC
} vtss_mac_sec_port_status_t;

// SecY port status
typedef struct {
    vtss_mac_sec_port_status_t uncontrolled; // 10.7.2 uncontrolled port status (same as common port)
    vtss_mac_sec_port_status_t controlled;   // 10.7.4 controlled port status
} vtss_mac_sec_secy_port_status_t;

// Get SecY port status
vtss_rc vtss_mac_sec_secy_port_status_get(const vtss_inst_t                inst,
                                          vtss_mac_sec_port_t              port,
                                          vtss_mac_sec_secy_port_status_t *status);

/* - Secure Channel (SC) management ----------------------------------------- */

// Secure Channel Identifier (SCI)
typedef struct {
    vtss_mac_t mac_addr; // MAC address
    uint16_t   port_id;  // Port ID
} vtss_mac_sec_sci_t;

// Add Rx SC to SecY
vtss_rc vtss_mac_sec_rx_sc_add(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci);

// Delete Rx SC from SecY
vtss_rc vtss_mac_sec_rx_sc_del(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci);

// Rx SC status
typedef struct {
    BOOL     receiving;    // 10.7.12 receive SC status: receiving
    uint32_t created_time; // 10.7.12 receive SC status: createdTime
    uint32_t started_time; // 10.7.12 receive SC status: startedTime
    uint32_t stopped_time; // 10.7.12 receive SC status: stoppedTime
} vtss_mac_sec_rx_sc_status_t;

// Get Rx SC status
vtss_rc vtss_mac_sec_rx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_rx_sc_status_t *status);

// Add Tx SC to SecY (maximum one)
vtss_rc vtss_mac_sec_tx_sc_add(const vtss_inst_t inst, vtss_mac_sec_port_t port);

// Delete Tx SC from SecY
vtss_rc vtss_mac_sec_tx_sc_del(const vtss_inst_t inst, vtss_mac_sec_port_t port);

// Tx SC status
typedef struct {
    vtss_mac_sec_sci_t sci;          // SCI
    BOOL               transmitting; // 10.7.21 transmit SC status: transmitting
    uint16_t           encoding_sa;  // 10.7.21 transmit SC status: encodingSA
    uint32_t           created_time; // 10.7.21 transmit SC status: createdTime
    uint32_t           started_time; // 10.7.21 transmit SC status: startedTime
    uint32_t           stopped_time; // 10.7.21 transmit SC status: stoppedTime
} vtss_mac_sec_tx_sc_status_t;

// Get Tx SC status
vtss_rc vtss_mac_sec_tx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_tx_sc_status_t *status);

/* - Secure Association (SA) management ------------------------------------- */

// Association number (0-3)
typedef uint8_t vtss_mac_sec_an_t;

// AES key, 128-bit or 256-bit
typedef struct {
    uint8_t  key[32];  // Buffer containing the key
    uint32_t len;      // Length of key in bytes (16 or 32)
    uint8_t  hash[16]; // Buffer containing the 128-bit AES key hash
    uint8_t  salt[12]; // Salt used for XPN
} vtss_mac_sec_sak_t;

// Packet number, 32-bit or 64-bit
typedef union {
    uint32_t pn;
    uint64_t xpn;
} vtss_mac_sec_pkt_num_t;

// Short SCI (SSCI), used for XPN
typedef struct {
    uint8_t buf[4];
} vtss_mac_sec_ssci_t;

// Rx SA configuration
typedef struct {
    BOOL                   xpn;       // Extended packet number enable
    vtss_mac_sec_pkt_num_t next_pn;   // 10.7.13 receive SA creation: nextPN
    vtss_mac_sec_pkt_num_t lowest_pn; // 10.7.13 receive SA creation: lowestPN
    vtss_mac_sec_sak_t     sak;       // 10.7.13 receive SA creation: SAK
    vtss_mac_sec_ssci_t    ssci;      // 10.7.13 receive SA creation: ssci (XPN)
} vtss_mac_sec_rx_sa_conf_t;

// Add Rx SA to Rx SC
vtss_rc vtss_mac_sec_rx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               const vtss_mac_sec_sci_t        *sci,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_rx_sa_conf_t *conf);

// Get Rx SA from Rx SC
vtss_rc vtss_mac_sec_rx_sa_get(const vtss_inst_t          inst,
                               vtss_mac_sec_port_t        port,
                               const vtss_mac_sec_sci_t  *sci,
                               vtss_mac_sec_an_t          an,
                               vtss_mac_sec_rx_sa_conf_t *conf);

// Delete Rx SA from Rx SC
vtss_rc vtss_mac_sec_rx_sa_del(const vtss_inst_t         inst,
                               vtss_mac_sec_port_t       port,
                               const vtss_mac_sec_sci_t *sci,
                               vtss_mac_sec_an_t         an);

// Rx SA control
typedef struct {
    BOOL                   enable;    // 10.7.15 receive SA control: enableReceive
    vtss_mac_sec_pkt_num_t next_pn;   // 10.7.15 receive SA control: updtNextPN
    vtss_mac_sec_pkt_num_t lowest_pn; // 10.7.15 receive SA control: updtLowestPN
} vtss_mac_sec_rx_sa_ctrl_t;

// Set Rx SA control
vtss_rc vtss_mac_sec_rx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    const vtss_mac_sec_sci_t        *sci,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_rx_sa_ctrl_t *ctrl);

// Get Rx SA control
vtss_rc vtss_mac_sec_rx_sa_ctrl_get(const vtss_inst_t          inst,
                                    vtss_mac_sec_port_t        port,
                                    const vtss_mac_sec_sci_t  *sci,
                                    vtss_mac_sec_an_t          an,
                                    vtss_mac_sec_rx_sa_ctrl_t *ctrl);

// Rx SA status
typedef struct {
    BOOL                   in_use;       // 10.7.14 receive SA status: inUse
    vtss_mac_sec_pkt_num_t next_pn;      // 10.7.14 receive SA status: nextPN
    vtss_mac_sec_pkt_num_t lowest_pn;    // 10.7.14 receive SA status: lowestPN
    uint32_t               created_time; // 10.7.14 receive SA status: createdTime
    uint32_t               started_time; // 10.7.14 receive SA status: startedTime
    uint32_t               stopped_time; // 10.7.14 receive SA status: stoppedTime
    vtss_mac_sec_ssci_t    ssci;         // 10.7.14 receive SA status: ssci (XPN)
} vtss_mac_sec_rx_sa_status_t;

// Get Rx SA status
vtss_rc vtss_mac_sec_rx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_rx_sa_status_t *status);

// Tx SA configuration
typedef struct {
    BOOL                   xpn;             // Extended packet number enable
    vtss_mac_sec_pkt_num_t next_pn;         // 10.7.22 transmit SA creation: nextPN
    BOOL                   confidentiality; // 10.7.22 transmit SA creation: confidentiality
    vtss_mac_sec_sak_t     sak;             // 10.7.22 transmit SA creation: SAK
    vtss_mac_sec_ssci_t    ssci;            // 10.7.22 transmit SA creation: ssci (XPN)
} vtss_mac_sec_tx_sa_conf_t;

// Add Tx SA to Rx SC
vtss_rc vtss_mac_sec_tx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_tx_sa_conf_t *conf);

// Get Tx SA from Rx SC
vtss_rc vtss_mac_sec_tx_sa_get(const vtss_inst_t          inst,
                               vtss_mac_sec_port_t        port,
                               vtss_mac_sec_an_t          an,
                               vtss_mac_sec_tx_sa_conf_t *conf);

// Delete Tx SA from Rx SC
vtss_rc vtss_mac_sec_tx_sa_del(const vtss_inst_t   inst,
                               vtss_mac_sec_port_t port,
                               vtss_mac_sec_an_t   an);

// Tx SA control
typedef struct {
    BOOL enable; // 10.7.24 transmit SA control: enableTransmit
} vtss_mac_sec_tx_sa_ctrl_t;

// Set Tx SA control
vtss_rc vtss_mac_sec_tx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_tx_sa_ctrl_t *ctrl);

// Get Tx SA control
vtss_rc vtss_mac_sec_tx_sa_ctrl_get(const vtss_inst_t          inst,
                                    vtss_mac_sec_port_t        port,
                                    vtss_mac_sec_an_t          an,
                                    vtss_mac_sec_tx_sa_ctrl_t *ctrl);

// Tx SA status
typedef struct {
    BOOL                   in_use;          // 10.7.23 transmit SA status: inUse
    vtss_mac_sec_pkt_num_t next_pn;         // 10.7.23 transmit SA status: nextPN
    BOOL                   confidentiality; // 10.7.23 transmit SA status: confidentiality
    uint32_t               created_time;    // 10.7.23 transmit SA status: createdTime
    uint32_t               started_time;    // 10.7.23 transmit SA status: startedTime
    uint32_t               stopped_time;    // 10.7.23 transmit SA status: stoppedTime
    vtss_mac_sec_ssci_t    ssci;            // 10.7.23 transmit SA status: ssci (XPN)
} vtss_mac_sec_tx_sa_status_t;

// Get Tx SA status
vtss_rc vtss_mac_sec_tx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_tx_sa_status_t *status);

#endif // VTSS_FEATURE_MAC_SEC

#ifdef __cplusplus
}
#endif
#endif /* VTSS_MAC_SEC_API_H */
