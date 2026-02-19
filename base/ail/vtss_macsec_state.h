// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef VTSS_MACSEC_STATE_H
#define VTSS_MACSEC_STATE_H

#if defined(VTSS_FEATURE_MAC_SEC)

#if defined(VTSS_OPT_FPGA)
#define VTSS_MAC_SEC_PORT_CNT 4
#else
#define VTSS_MAC_SEC_PORT_CNT 15
#endif
#define VTSS_MAC_SEC_SECY_CNT  64
#define VTSS_MAC_SEC_RX_SC_CNT 64
#define VTSS_MAC_SEC_RX_SA_CNT 128

typedef struct {
    BOOL                     enable;
    BOOL                     ctrl_enable;
    u8                       sy;    // SecY index
    u8                       lport; // Allocated logical port (channel)
    u8                       vport; // Allocated virtual port
    vtss_mac_sec_port_t      port;
    vtss_mac_sec_secy_conf_t conf;
} vtss_mac_sec_secy_t;

typedef struct {
    BOOL               enable;
    u8                 sy; // SecY index
    u8                 sc; // SC index
    vtss_mac_sec_sci_t sci;
    u32                created;
    u32                started;
    u32                stopped;
} vtss_mac_sec_rx_sc_t;

typedef struct {
    BOOL                      enable;
    u8                        sy; // SecY index
    u8                        sc; // SC index
    u8                        sa; // SA index
    vtss_mac_sec_an_t         an;
    vtss_mac_sec_rx_sa_conf_t conf;
    u32                       created;
    u32                       started;
    u32                       stopped;
} vtss_mac_sec_rx_sa_t;

typedef struct {
    vtss_mac_sec_secy_t  secy_table[VTSS_MAC_SEC_SECY_CNT];
    vtss_mac_sec_rx_sc_t rx_sc_table[VTSS_MAC_SEC_RX_SC_CNT];
    vtss_mac_sec_rx_sa_t rx_sa_table[VTSS_MAC_SEC_RX_SA_CNT];
} vtss_mac_sec_state_t;

vtss_rc vtss_mac_sec_inst_create(struct vtss_state_s *vtss_state);

vtss_rc vtss_cil_mac_sec_secy_conf_set(struct vtss_state_s *vtss_state, vtss_mac_sec_secy_t *e);
vtss_rc vtss_cil_mac_sec_rx_sc_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sc_t *e);
vtss_rc vtss_cil_mac_sec_rx_sc_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_rx_sc_t        *e,
                                          vtss_mac_sec_rx_sc_status_t *s);
vtss_rc vtss_cil_mac_sec_rx_sa_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sa_t *e);
vtss_rc vtss_cil_mac_sec_rx_sa_ctrl_set(struct vtss_state_s             *vtss_state,
                                        vtss_mac_sec_rx_sa_t            *e,
                                        const vtss_mac_sec_rx_sa_ctrl_t *c);
vtss_rc vtss_cil_mac_sec_rx_sa_status_get(struct vtss_state_s         *vtss_state,
                                          vtss_mac_sec_rx_sa_t        *e,
                                          vtss_mac_sec_rx_sa_status_t *s);

// Debug action flags
#define VTSS_MAC_SEC_DBG_ALL   0xffU
#define VTSS_MAC_SEC_DBG_SECY  0x01U
#define VTSS_MAC_SEC_DBG_RX_SC 0x02U
#define VTSS_MAC_SEC_DBG_RX_SA 0x04U
#define VTSS_MAC_SEC_DBG_TX_SC 0x08U
#define VTSS_MAC_SEC_DBG_TX_SA 0x10U

void vtss_mac_sec_debug_print(struct vtss_state_s           *vtss_state,
                              lmu_ss_t                      *ss,
                              const vtss_debug_info_t *const info);

#endif // VTSS_FEATURE_MAC_SEC

#endif // VTSS_MACSEC_STATE_H
