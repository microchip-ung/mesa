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

// Media Access Control Security per IEEE802.1AE-2018
// The following data types include references to sections in the standard, for example 10.7.8.

// The following example use cases are supported:
//
// Use case A: Port-based MACSec
// - One SecY instance for the port (VID is zero).
// - One Rx SC for each peer with a number of Rx SAs.
// - One Tx SC with a number of Tx SAs.
// - Rx data frames from the port are mapped to the SecY.
// - Tx data frames to the port are mapped to the SecY.
// - Rx untagged EAPOL frames from the port are control frames for the SecY.
// - Tx EAPOL frames to the port are control frames for the SecY.
//
// Use case B: VLAN-based MACSec, one VID.
// - One SecY instance with non-zero VID and EAPOL-tagging disabled.
// - One Rx SC for each peer with a number of Rx SAs.
// - One Tx SC with a number of Tx SAs.
// - Rx data frames from the port are mapped to the SecY.
// - Tx data frames to the port and classified to VID are mapped to the SecY.
// - Rx untagged EAPOL frames from the port are control frames for the SecY.
// - Tx EAPOL frames to the port are control frames for the SecY.
//
// Use case C: VLAN-based MACSec, two VIDs.
// - One SecY instance for the port (VID is zero), called SecY-P below.
//   - One Rx SC for each peer with a number of Rx SAs.
// - One SecY instance with VID-A and EAPOL-tagging enabled, called SecY-A below.
//   - One Tx SC with a number of Tx SAs.
// - One SecY instance with VID-B and EAPOL-tagging enabled, called SecY-B below.
//   - One Tx SC with a number of Tx SAs.
// - Rx data frames from the port are mapped to SecY-P.
// - Tx data frames to the port and classified to VID-A are mapped to SecY-A.
// - Tx data frames to the port and classified to VID-B are mapped to SecY-B.
// - (Tx data frames to the port and classified to other VIDs are mapped to SecY-P).
// - Rx VLAN-tagged EAPOL frames with VID-A are control frames for SecY-A.
// - Rx VLAN-tagged EAPOL frames with VID-B are control frames for SecY-B.
// - (Rx other EAPOL frames from the port are control frames for the SecY-P).
// - Tx EAPOL frames to the port and classified to VID-A are control frames for SecY-A.
// - Tx EAPOL frames to the port and classified to VID-B are control frames for SecY-B.
// - (Tx EAPOL frames to the port and classified to other VIDs are control frames for SecY-P).

/* - MAC Security Entity (SecY) management ---------------------------------- */

// Scalability constants
// LPORT is the number of internal logical ports, which limits the number of ports with MACsec
#if defined(VTSS_OPT_FPGA)
#define VTSS_MAC_SEC_LPORT_CNT 3U
#define VTSS_MAC_SEC_SECY_CNT  4U
#else
#define VTSS_MAC_SEC_LPORT_CNT 14U
#define VTSS_MAC_SEC_SECY_CNT  32U
#endif
#define VTSS_MAC_SEC_RX_SC_CNT 64U
#define VTSS_MAC_SEC_RX_SA_CNT 128U // Notice that each SecY consumes one internal Rx SA
#define VTSS_MAC_SEC_TX_SC_CNT VTSS_MAC_SEC_SECY_CNT
#if defined(VTSS_OPT_FPGA)
// The FPGA also has 64 Tx SAs, but we are limited to 4 ANs per Tx SC
#define VTSS_MAC_SEC_TX_SA_CNT (VTSS_MAC_SEC_TX_SC_CNT * 4U)
#else
#define VTSS_MAC_SEC_TX_SA_CNT 64U
#endif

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
    VTSS_MAC_SEC_VF_NULL,     // No processing
    VTSS_MAC_SEC_VF_DISABLED, // Integrity check disabled
    VTSS_MAC_SEC_VF_CHECK,    // Check enabled, do not drop failed frames
    VTSS_MAC_SEC_VF_STRICT    // Check enabled, drop failed frames
} vtss_mac_sec_vf_t;

// SecY configuration
typedef struct {
    vtss_mac_t        mac_addr;        // 8.2.1 SCI MAC address (used by Tx SC)
    vtss_mac_sec_vf_t validate_frames; // 10.7.8 frame verification: validateFrames
    BOOL              replay_protect;  // 10.7.8 frame verification: replayProtect
    uint32_t          replay_window;   // 10.7.8 frame verification: replayWindow
    BOOL              protect_frames;  // 10.7.17 frame generation: protectFrames
    BOOL              use_sci;         // 10.7.17 frame generation: alwaysIncludeSCI
    BOOL              use_es;          // 10.7.17 frame generation: useES
    BOOL              use_scb;         // 10.7.17 frame generation: useSCB
    vtss_mac_sec_cs_t cipher_suite;    // 10.7.27 cipher suite selection: currentCipherSuite
    uint8_t    confidentiality_offset; // 10.7.27 cipher suite selection: confidentialityOffset
    vtss_vid_t vid;                    // If non-zero, VID used for ingress/egress classification
    BOOL       eapol_tagged;           // Enable ingress/egress EAPOL frame VLAN tagging
    BOOL       ptp_ctrl;               // Enable PTP as control frames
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
    BOOL mac_enabled;     // MAC_Enabled
    BOOL mac_operational; // MAC_OPerational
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

// SecY port counters
typedef struct {
    uint64_t in_octets;   // 10.7.3/10.7.6: ifInOctets
    uint64_t in_uc_pkts;  // 10.7.3/10.7.6: ifInUcastPkts
    uint64_t in_mc_pkts;  // 10.7.3/10.7.6: ifInMulticastPkts
    uint64_t in_bc_pkts;  // 10.7.3/10.7.6: ifInBroadcastPkts
    uint64_t in_discards; // 10.7.3/10.7.6: ifInDiscards
    uint64_t in_errors;   // 10.7.3/10.7.6: ifInErrors
    uint64_t out_octets;  // 10.7.3/10.7.6: ifOutOctets
    uint64_t out_uc_pkts; // 10.7.3/10.7.6: ifOutUcastPkts
    uint64_t out_mc_pkts; // 10.7.3/10.7.6: ifOutMulticastPkts
    uint64_t out_bc_pkts; // 10.7.3/10.7.6: ifOutBroadcastPkts
    uint64_t out_errors;  // 10.7.3/10.7.6: ifOutErrors
} vtss_mac_sec_port_counters_t;

// SecY verification/generation counters
typedef struct {
    uint64_t in_pkts_untagged;     // 10.7.9 InPktsUntagged
    uint64_t in_pkts_no_tag;       // 10.7.9 InPktsNoTag
    uint64_t in_pkts_bad_tag;      // 10.7.9 InPktsBadTag
    uint64_t in_pkts_no_sa;        // 10.7.9 InPktsNoSA
    uint64_t in_pkts_no_sa_error;  // 10.7.9 InPktsNoSAError
    uint64_t in_octets_validated;  // 10.7.10 InOctetsValidated
    uint64_t in_octets_decrypted;  // 10.7.10 InOctetsDecrypted
    uint64_t out_pkts_untagged;    // 10.7.18 OutPktsUntagged
    uint64_t out_pkts_too_long;    // 10.7.18 OutPktsTooLong
    uint64_t out_octets_protected; // 10.7.19 OutOctetsProtected
    uint64_t out_octets_encrypted; // 10.7.19 OutOctetsProtected
} vtss_mac_sec_secy_counters_t;

// SecY counters
typedef struct {
    vtss_mac_sec_port_counters_t uncontrolled; // 10.7.3 uncontrolled port statistics
    vtss_mac_sec_port_counters_t controlled;   // 10.7.6 controlled port statistics
    vtss_mac_sec_secy_counters_t secy;         // SecY statistics
} vtss_mac_sec_secy_port_counters_t;

// Get SecY counters
vtss_rc vtss_mac_sec_secy_counters_get(const vtss_inst_t                  inst,
                                       vtss_mac_sec_port_t                port,
                                       vtss_mac_sec_secy_port_counters_t *cnt);

// Clear SecY counters
vtss_rc vtss_mac_sec_secy_counters_clr(const vtss_inst_t inst, vtss_mac_sec_port_t port);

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

// Rx SC counters
typedef struct {
    uint64_t pkts_ok;        // 10.7.9 InPktsOK
    uint64_t pkts_unchecked; // 10.7.9 InPktsUnchecked
    uint64_t pkts_invalid;   // 10.7.9 InPktsInvalid
    uint64_t pkts_not_valid; // 10.7.9 InPktsNotValid
    uint64_t pkts_delayed;   // 10.7.9 InPktsDelayed
    uint64_t pkts_late;      // 10.7.9 InPktsLate
} vtss_mac_sec_rx_sc_counters_t;

// Get Rx SC counters
vtss_rc vtss_mac_sec_rx_sc_counters_get(const vtss_inst_t              inst,
                                        vtss_mac_sec_port_t            port,
                                        const vtss_mac_sec_sci_t      *sci,
                                        vtss_mac_sec_rx_sc_counters_t *cnt);

// Clear Rx SC counters
vtss_rc vtss_mac_sec_rx_sc_counters_clr(const vtss_inst_t         inst,
                                        vtss_mac_sec_port_t       port,
                                        const vtss_mac_sec_sci_t *sci);

// Add Tx SC to SecY (maximum one)
vtss_rc vtss_mac_sec_tx_sc_add(const vtss_inst_t inst, vtss_mac_sec_port_t port);

// Delete Tx SC from SecY
vtss_rc vtss_mac_sec_tx_sc_del(const vtss_inst_t inst, vtss_mac_sec_port_t port);

// Association number (0-3)
typedef uint8_t vtss_mac_sec_an_t;

// Tx SC status
typedef struct {
    BOOL              transmitting; // 10.7.21 transmit SC status: transmitting
    vtss_mac_sec_an_t encoding_sa;  // 10.7.21 transmit SC status: encodingSA
    uint32_t          created_time; // 10.7.21 transmit SC status: createdTime
    uint32_t          started_time; // 10.7.21 transmit SC status: startedTime
    uint32_t          stopped_time; // 10.7.21 transmit SC status: stoppedTime
} vtss_mac_sec_tx_sc_status_t;

// Get Tx SC status
vtss_rc vtss_mac_sec_tx_sc_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      vtss_mac_sec_tx_sc_status_t *status);

// Tx SC counters
typedef struct {
    uint64_t pkts_protected; // 10.7.18 OutPktsProtected
    uint64_t pkts_encrypted; // 10.7.18 OutPktsEncrypted
} vtss_mac_sec_tx_sc_counters_t;

// Get Tx SC counters
vtss_rc vtss_mac_sec_tx_sc_counters_get(const vtss_inst_t              inst,
                                        vtss_mac_sec_port_t            port,
                                        vtss_mac_sec_tx_sc_counters_t *cnt);

// Clear Tx SC counters
vtss_rc vtss_mac_sec_tx_sc_counters_clr(const vtss_inst_t inst, vtss_mac_sec_port_t port);

/* - Secure Association (SA) management ------------------------------------- */

// AES key, 128-bit or 256-bit
typedef struct {
    uint8_t key[32];  // Buffer containing the key
    uint8_t hash[16]; // Buffer containing the 128-bit AES key hash
    uint8_t salt[12]; // Salt used for XPN
} vtss_mac_sec_sak_t;

// Packet number, 32-bit or 64-bit
typedef uint64_t vtss_mac_sec_pkt_num_t;

// Short SCI (SSCI), used for XPN
typedef struct {
    uint8_t buf[4];
} vtss_mac_sec_ssci_t;

// Rx SA configuration
typedef struct {
    vtss_mac_sec_pkt_num_t next_pn; // 10.7.13 receive SA creation: nextPN
    vtss_mac_sec_sak_t     sak;     // 10.7.13 receive SA creation: SAK
    vtss_mac_sec_ssci_t    ssci;    // 10.7.13 receive SA creation: ssci (XPN)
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
    BOOL                   enable;      // 10.7.15 receive SA control: enableReceive
    BOOL                   upd_next_pn; // Update next_pn flag
    vtss_mac_sec_pkt_num_t next_pn;     // 10.7.15 receive SA control: updtNextPN
} vtss_mac_sec_rx_sa_ctrl_t;

// Set Rx SA control
vtss_rc vtss_mac_sec_rx_sa_ctrl_set(const vtss_inst_t                inst,
                                    vtss_mac_sec_port_t              port,
                                    const vtss_mac_sec_sci_t        *sci,
                                    vtss_mac_sec_an_t                an,
                                    const vtss_mac_sec_rx_sa_ctrl_t *ctrl);

// Rx SA status
typedef struct {
    BOOL                   in_use;       // 10.7.14 receive SA status: inUse
    vtss_mac_sec_pkt_num_t next_pn;      // 10.7.14 receive SA status: nextPN
    vtss_mac_sec_pkt_num_t lowest_pn;    // 10.7.14 receive SA status: lowestPN
    uint32_t               created_time; // 10.7.14 receive SA status: createdTime
    uint32_t               started_time; // 10.7.14 receive SA status: startedTime
    uint32_t               stopped_time; // 10.7.14 receive SA status: stoppedTime
} vtss_mac_sec_rx_sa_status_t;

// Get Rx SA status
vtss_rc vtss_mac_sec_rx_sa_status_get(const vtss_inst_t            inst,
                                      vtss_mac_sec_port_t          port,
                                      const vtss_mac_sec_sci_t    *sci,
                                      vtss_mac_sec_an_t            an,
                                      vtss_mac_sec_rx_sa_status_t *status);

// Tx SA configuration
typedef struct {
    vtss_mac_sec_pkt_num_t next_pn;         // 10.7.22 transmit SA creation: nextPN
    BOOL                   confidentiality; // 10.7.22 transmit SA creation: confidentiality
    vtss_mac_sec_sak_t     sak;             // 10.7.22 transmit SA creation: SAK
    vtss_mac_sec_ssci_t    ssci;            // 10.7.22 transmit SA creation: ssci (XPN)
} vtss_mac_sec_tx_sa_conf_t;

// Add Tx SA to Tx SC
vtss_rc vtss_mac_sec_tx_sa_add(const vtss_inst_t                inst,
                               vtss_mac_sec_port_t              port,
                               vtss_mac_sec_an_t                an,
                               const vtss_mac_sec_tx_sa_conf_t *conf);

// Get Tx SA from Tx SC
vtss_rc vtss_mac_sec_tx_sa_get(const vtss_inst_t          inst,
                               vtss_mac_sec_port_t        port,
                               vtss_mac_sec_an_t          an,
                               vtss_mac_sec_tx_sa_conf_t *conf);

// Delete Tx SA from Tx SC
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

// Tx SA status
typedef struct {
    BOOL                   in_use;       // 10.7.23 transmit SA status: inUse
    vtss_mac_sec_pkt_num_t next_pn;      // 10.7.23 transmit SA status: nextPN
    uint32_t               created_time; // 10.7.23 transmit SA status: createdTime
    uint32_t               started_time; // 10.7.23 transmit SA status: startedTime
    uint32_t               stopped_time; // 10.7.23 transmit SA status: stoppedTime
    vtss_mac_sec_ssci_t    ssci;         // 10.7.23 transmit SA status: ssci (XPN)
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
