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
// - (Rx other EAPOL frames from the port are control frames for the port-SecY).
// - Tx EAPOL frames to the port and classified to VID-A are control frames for SecY-A.
// - Tx EAPOL frames to the port and classified to VID-B are control frames for SecY-B.
// - (Tx EAPOL frames to the port and classified to other VIDs are control frames for SecY-P).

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
    mesa_mac_t        mac_addr;         // 8.2.1 SCI MAC address (used by Tx SC)
    mesa_mac_sec_vf_t validate_frames;  // 10.7.8 frame verification: validateFrames
    mesa_bool_t       replay_protect;   // 10.7.8 frame verification: replayProtect
    uint32_t          replay_window;    // 10.7.8 frame verification: replayWindow
    mesa_bool_t       protect_frames;   // 10.7.17 frame generation: protectFrames
    mesa_bool_t       use_sci;          // 10.7.17 frame generation: alwaysIncludeSCI
    mesa_bool_t       use_es;           // 10.7.17 frame generation: useES
    mesa_bool_t       use_scb;          // 10.7.17 frame generation: useSCB
    mesa_mac_sec_cs_t cipher_suite;     // 10.7.27 cipher suite selection: currentCipherSuite
    uint8_t     confidentiality_offset; // 10.7.27 cipher suite selection: confidentialityOffset
    mesa_vid_t  vid;                    // If non-zero, VID used for ingress/egress classification
    mesa_bool_t eapol_tagged;           // Enable ingress/egress EAPOL frame VLAN tagging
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
    mesa_bool_t mac_enabled;     // MAC_Enabled
    mesa_bool_t mac_operational; // MAC_OPerational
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
} mesa_mac_sec_port_counters_t;

// SecY verification/generation counters
typedef struct {
    uint64_t in_pkts_untagged;    // 10.7.9 InPktsUntagged
    uint64_t in_pkts_no_tag;      // 10.7.9 InPktsNoTag
    uint64_t in_pkts_bad_tag;     // 10.7.9 InPktsBadTag
    uint64_t in_pkts_no_sa;       // 10.7.9 InPktsNoSA
    uint64_t in_pkts_no_sci;      // 10.7.9 InPktsNoSCI (IEEE802.1AE-2006)
    uint64_t in_pkts_unknown_sci; // 10.7.9 InPktsUnknownSCI (IEEE802.1AE-2006)
    uint64_t out_pkts_untagged;   // 10.7.18 OutPktsUntagged
} mesa_mac_sec_secy_counters_t;

// SecY counters
typedef struct {
    mesa_mac_sec_port_counters_t uncontrolled; // 10.7.3 uncontrolled port statistics
    mesa_mac_sec_port_counters_t controlled;   // 10.7.6 controlled port statistics
    mesa_mac_sec_secy_counters_t secy;         // 10.7.9/10.7.18 SecY statistics
} mesa_mac_sec_secy_port_counters_t;

// Get SecY counters
mesa_rc mesa_mac_sec_secy_counters_get(const mesa_inst_t                  inst,
                                       mesa_mac_sec_port_t                port,
                                       mesa_mac_sec_secy_port_counters_t *cnt);

// Clear SecY counters
mesa_rc mesa_mac_sec_secy_counters_clr(const mesa_inst_t inst, mesa_mac_sec_port_t port);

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

// Association number (0-3)
typedef uint8_t mesa_mac_sec_an_t;

// Tx SC status
typedef struct {
    mesa_bool_t       transmitting; // 10.7.21 transmit SC status: transmitting
    mesa_mac_sec_an_t encoding_sa;  // 10.7.21 transmit SC status: encodingSA
    uint32_t          created_time; // 10.7.21 transmit SC status: createdTime
    uint32_t          started_time; // 10.7.21 transmit SC status: startedTime
    uint32_t          stopped_time; // 10.7.21 transmit SC status: stoppedTime
} mesa_mac_sec_tx_sc_status_t;

// Get Tx SC status
mesa_rc mesa_mac_sec_tx_sc_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      mesa_mac_sec_tx_sc_status_t *status);

/* - Secure Association (SA) management ------------------------------------- */

// AES key, 128-bit or 256-bit
typedef struct {
    uint8_t key[32];  // Buffer containing the key
    uint8_t hash[16]; // Buffer containing the 128-bit AES key hash
    uint8_t salt[12]; // Salt used for XPN
} mesa_mac_sec_sak_t;

// Packet number, 32-bit or 64-bit
typedef uint64_t mesa_mac_sec_pkt_num_t;

// Short SCI (SSCI), used for XPN
typedef struct {
    uint8_t buf[4];
} mesa_mac_sec_ssci_t;

// Rx SA configuration
typedef struct {
    mesa_mac_sec_pkt_num_t next_pn; // 10.7.13 receive SA creation: nextPN
    mesa_mac_sec_sak_t     sak;     // 10.7.13 receive SA creation: SAK
    mesa_mac_sec_ssci_t    ssci;    // 10.7.13 receive SA creation: ssci (XPN)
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
    mesa_bool_t            enable;      // 10.7.15 receive SA control: enableReceive
    mesa_bool_t            upd_next_pn; // Update next_pn flag
    mesa_mac_sec_pkt_num_t next_pn;     // 10.7.15 receive SA control: updtNextPN
} mesa_mac_sec_rx_sa_ctrl_t;

// Set Rx SA control
mesa_rc mesa_mac_sec_rx_sa_ctrl_set(const mesa_inst_t                inst,
                                    mesa_mac_sec_port_t              port,
                                    const mesa_mac_sec_sci_t        *sci,
                                    mesa_mac_sec_an_t                an,
                                    const mesa_mac_sec_rx_sa_ctrl_t *ctrl);

// Rx SA status
typedef struct {
    mesa_bool_t            in_use;       // 10.7.14 receive SA status: inUse
    mesa_mac_sec_pkt_num_t next_pn;      // 10.7.14 receive SA status: nextPN
    mesa_mac_sec_pkt_num_t lowest_pn;    // 10.7.14 receive SA status: lowestPN
    uint32_t               created_time; // 10.7.14 receive SA status: createdTime
    uint32_t               started_time; // 10.7.14 receive SA status: startedTime
    uint32_t               stopped_time; // 10.7.14 receive SA status: stoppedTime
} mesa_mac_sec_rx_sa_status_t;

// Get Rx SA status
mesa_rc mesa_mac_sec_rx_sa_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      const mesa_mac_sec_sci_t    *sci,
                                      mesa_mac_sec_an_t            an,
                                      mesa_mac_sec_rx_sa_status_t *status);

// Rx SA counters
typedef struct {
    uint64_t pkts_ok;           // 10.7.9 (Rx SC) InPktsOK
    uint64_t pkts_unchecked;    // 10.7.9 (Rx SC) InPktsUnchecked
    uint64_t pkts_invalid;      // 10.7.9 (Rx SC) InPktsInvalid
    uint64_t pkts_not_valid;    // 10.7.9 (Rx SC) InPktsNotValid
    uint64_t pkts_delayed;      // 10.7.9 (Rx SC) InPktsDelayed
    uint64_t pkts_late;         // 10.7.9 (Rx SC) InPktsLate
    uint64_t pkts_not_using_sa; // 10.7.9 (Rx SC) InPktsNotUsingSA (IEEE802.1AE-2006)
    uint64_t pkts_unused_sa;    // 10.7.9 (Rx SC) InPktsUnusedSA (IEEE802.1AE-2006)
    uint64_t octets_validated;  // 10.7.10 (SecY) InOctetsValidated
    uint64_t octets_decrypted;  // 10.7.19 (SecY) InOctetsDecrypted
} mesa_mac_sec_rx_sa_counters_t;

// Get Rx SA counters
mesa_rc mesa_mac_sec_rx_sa_counters_get(const mesa_inst_t              inst,
                                        mesa_mac_sec_port_t            port,
                                        const mesa_mac_sec_sci_t      *sci,
                                        mesa_mac_sec_an_t              an,
                                        mesa_mac_sec_rx_sa_counters_t *cnt);

// Clear Rx SA counters
mesa_rc mesa_mac_sec_rx_sa_counters_clr(const mesa_inst_t         inst,
                                        mesa_mac_sec_port_t       port,
                                        const mesa_mac_sec_sci_t *sci,
                                        mesa_mac_sec_an_t         an);

// Tx SA configuration
typedef struct {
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

// Tx SA status
typedef struct {
    mesa_bool_t            in_use;       // 10.7.23 transmit SA status: inUse
    mesa_mac_sec_pkt_num_t next_pn;      // 10.7.23 transmit SA status: nextPN
    uint32_t               created_time; // 10.7.23 transmit SA status: createdTime
    uint32_t               started_time; // 10.7.23 transmit SA status: startedTime
    uint32_t               stopped_time; // 10.7.23 transmit SA status: stoppedTime
    mesa_mac_sec_ssci_t    ssci;         // 10.7.23 transmit SA status: ssci (XPN)
} mesa_mac_sec_tx_sa_status_t;

// Get Tx SA status
mesa_rc mesa_mac_sec_tx_sa_status_get(const mesa_inst_t            inst,
                                      mesa_mac_sec_port_t          port,
                                      mesa_mac_sec_an_t            an,
                                      mesa_mac_sec_tx_sa_status_t *status);

// Tx SA counters
typedef struct {
    uint64_t pkts_too_long;    // 10.7.18 (SecY) OutPktsTooLong
    uint64_t pkts_prot_encr;   // 10.7.18 (Tx SC/SA) OutPktsProtected/OutPktsEncrypted
    uint64_t octets_prot_encr; // 10.7.19 (SecY) OutOctetsProtected/OutOctetsEncrypted
} mesa_mac_sec_tx_sa_counters_t;

// Get Tx SA counters
mesa_rc mesa_mac_sec_tx_sa_counters_get(const mesa_inst_t              inst,
                                        mesa_mac_sec_port_t            port,
                                        mesa_mac_sec_an_t              an,
                                        mesa_mac_sec_tx_sa_counters_t *cnt);

// Clear Tx SA counters
mesa_rc mesa_mac_sec_tx_sa_counters_clr(const mesa_inst_t   inst,
                                        mesa_mac_sec_port_t port,
                                        mesa_mac_sec_an_t   an);

#include <microchip/ethernet/hdr_end.h>
#endif // MICROCHIP_ETHERNET_SWITCH_API_MACSEC
