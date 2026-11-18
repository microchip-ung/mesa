// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef VTSS_MACSEC_STATE_H
#define VTSS_MACSEC_STATE_H

#if defined(VTSS_FEATURE_MAC_SEC)

#if defined(VTSS_OPT_FPGA)
#define VTSS_MAC_SEC_LPORT_CNT 4U
#else
#define VTSS_MAC_SEC_LPORT_CNT 15U
#endif
#define VTSS_MAC_SEC_SA_AN_CNT 4U

typedef struct {
    u32 created;
    u32 started;
    u32 stopped;
} vtss_mac_sec_ts_t;

typedef struct {
    uint64_t in_pkts_no_sa;
    uint64_t in_pkts_no_sa_error;
    uint64_t in_octets_validated;
    uint64_t in_octets_decrypted;
    uint64_t out_pkts_too_long;
    uint64_t out_octets_protected;
    uint64_t out_octets_encrypted;
} vtss_mac_sec_secy_cnt_t;

typedef struct {
    BOOL                     enable;
    BOOL                     ctrl_enable;
    u8                       sy;    // SecY index
    u8                       lport; // Allocated logical port (channel)
    u8                       vport; // Allocated virtual port
    u8                       sa;    // Allocated SA index for Rx SA counters
    vtss_mac_sec_port_t      port;
    vtss_mac_sec_secy_conf_t conf;
    vtss_mac_sec_secy_cnt_t  cnt;
} vtss_mac_sec_secy_t;

typedef struct {
    BOOL                          enable;
    u8                            sy; // SecY index
    u8                            sc; // SC index
    vtss_mac_sec_sci_t            sci;
    vtss_mac_sec_ts_t             ts;
    vtss_mac_sec_rx_sc_counters_t cnt;
} vtss_mac_sec_rx_sc_t;

typedef struct {
    BOOL                      enable;
    u8                        sy; // SecY index
    u8                        sc; // SC index
    u8                        sa; // SA index
    vtss_mac_sec_an_t         an;
    vtss_mac_sec_rx_sa_conf_t conf;
    vtss_mac_sec_ts_t         ts;
} vtss_mac_sec_rx_sa_t;

typedef struct {
    BOOL                          enable;
    u8                            sy; // SecY index
    u8                            sc; // SC index
    vtss_mac_sec_ts_t             ts;
    vtss_mac_sec_tx_sc_counters_t cnt;
} vtss_mac_sec_tx_sc_t;

typedef struct {
    BOOL                      enable;
    u8                        sy; // SecY index
    u8                        sc; // SC index
    u8                        sa; // SA index
    vtss_mac_sec_an_t         an;
    vtss_mac_sec_tx_sa_conf_t conf;
    vtss_mac_sec_ts_t         ts;
} vtss_mac_sec_tx_sa_t;

typedef struct {
    u8 secy_cnt; // Number of SecYs enabled
    u8 ptp_cnt;  // Number of SecYs with PTP control enabled
} vtss_mac_sec_lport_t;

typedef struct {
    BOOL                 enable[VTSS_PORTS];
    vtss_mac_sec_lport_t lport_table[VTSS_MAC_SEC_LPORT_CNT];
    vtss_mac_sec_secy_t  secy_table[VTSS_MAC_SEC_SECY_CNT];
    vtss_mac_sec_rx_sc_t rx_sc_table[VTSS_MAC_SEC_RX_SC_CNT];
    vtss_mac_sec_rx_sa_t rx_sa_table[VTSS_MAC_SEC_RX_SA_CNT];
    vtss_mac_sec_tx_sc_t tx_sc_table[VTSS_MAC_SEC_TX_SC_CNT];
    vtss_mac_sec_tx_sa_t tx_sa_table[VTSS_MAC_SEC_TX_SA_CNT];
} vtss_mac_sec_state_t;

vtss_rc vtss_mac_sec_inst_create(struct vtss_state_s *vtss_state);

vtss_rc vtss_cil_mac_sec_secy_conf_set(struct vtss_state_s *vtss_state, vtss_mac_sec_secy_t *e);
vtss_rc vtss_cil_mac_sec_secy_port_counters_get(struct vtss_state_s               *vtss_state,
                                                vtss_mac_sec_secy_t               *e,
                                                vtss_mac_sec_secy_port_counters_t *c);
vtss_rc vtss_cil_mac_sec_rx_sc_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sc_t *e);
vtss_rc vtss_cil_mac_sec_rx_sc_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_rx_sc_t        *e,
                                          vtss_mac_sec_rx_sc_status_t *s);
vtss_rc vtss_cil_mac_sec_rx_sc_counters_get(struct vtss_state_s           *vtss_state,
                                            vtss_mac_sec_rx_sc_t          *e,
                                            vtss_mac_sec_rx_sc_counters_t *c);
vtss_rc vtss_cil_mac_sec_rx_sa_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sa_t *e);
vtss_rc vtss_cil_mac_sec_rx_sa_ctrl_set(struct vtss_state_s             *vtss_state,
                                        vtss_mac_sec_rx_sa_t            *e,
                                        const vtss_mac_sec_rx_sa_ctrl_t *c);
vtss_rc vtss_cil_mac_sec_rx_sa_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_rx_sa_t        *e,
                                          vtss_mac_sec_rx_sa_status_t *s);
vtss_rc vtss_cil_mac_sec_tx_sc_set(struct vtss_state_s *vtss_state, vtss_mac_sec_tx_sc_t *e);
vtss_rc vtss_cil_mac_sec_tx_sc_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_tx_sc_t        *e,
                                          vtss_mac_sec_tx_sc_status_t *s);
vtss_rc vtss_cil_mac_sec_tx_sc_counters_get(struct vtss_state_s           *vtss_state,
                                            vtss_mac_sec_tx_sc_t          *e,
                                            vtss_mac_sec_tx_sc_counters_t *c);
vtss_rc vtss_cil_mac_sec_tx_sa_set(struct vtss_state_s  *vtss_state,
                                   vtss_mac_sec_tx_sa_t *e,
                                   BOOL                  changed);
vtss_rc vtss_cil_mac_sec_tx_sa_ctrl_set(struct vtss_state_s             *vtss_state,
                                        vtss_mac_sec_tx_sa_t            *e,
                                        const vtss_mac_sec_tx_sa_ctrl_t *c);
vtss_rc vtss_cil_mac_sec_tx_sa_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_tx_sa_t        *e,
                                          vtss_mac_sec_tx_sa_status_t *s);

// Debug action flags
#define VTSS_MAC_SEC_DBG_ALL     0xffU
#define VTSS_MAC_SEC_DBG_RX_SECY 0x01U
#define VTSS_MAC_SEC_DBG_RX_SC   0x02U
#define VTSS_MAC_SEC_DBG_RX_SA   0x04U
#define VTSS_MAC_SEC_DBG_TX_SECY 0x10U
#define VTSS_MAC_SEC_DBG_TX_SC   0x20U
#define VTSS_MAC_SEC_DBG_TX_SA   0x40U

void vtss_mac_sec_debug_print(struct vtss_state_s           *vtss_state,
                              lmu_ss_t                      *ss,
                              const vtss_debug_info_t *const info);

#endif // VTSS_FEATURE_MAC_SEC

#endif // VTSS_MACSEC_STATE_H
