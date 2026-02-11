// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef VTSS_MACSEC_STATE_H
#define VTSS_MACSEC_STATE_H

#if defined(VTSS_FEATURE_MAC_SEC)

#define VTSS_MAC_SEC_PORT_CNT  15
#define VTSS_MAC_SEC_SECY_CNT  64
#define VTSS_MAC_SEC_RX_SC_CNT 64
#define VTSS_MAC_SEC_RX_SA_CNT 128

typedef struct {
    BOOL                     enable;
    BOOL                     ctrl_enable;
    u8                       lport;
    u8                       vport;
    vtss_mac_sec_port_t      port;
    vtss_mac_sec_secy_conf_t conf;
} vtss_mac_sec_secy_t;

typedef struct {
    BOOL                enable;
    u8                  sc;
    vtss_mac_sec_port_t port;
    vtss_mac_sec_sci_t  sci;
} vtss_mac_sec_rx_sc_t;

typedef struct {
    BOOL                      enable;
    u8                        sa;
    vtss_mac_sec_port_t       port;
    vtss_mac_sec_sci_t        sci;
    vtss_mac_sec_an_t         an;
    vtss_mac_sec_rx_sa_conf_t conf;
} vtss_mac_sec_rx_sa_t;

typedef struct {
    vtss_mac_sec_secy_t  secy_table[VTSS_MAC_SEC_SECY_CNT];
    vtss_mac_sec_rx_sc_t rx_sc_table[VTSS_MAC_SEC_RX_SC_CNT];
    vtss_mac_sec_rx_sa_t rx_sa_table[VTSS_MAC_SEC_RX_SA_CNT];
} vtss_mac_sec_state_t;

vtss_rc vtss_mac_sec_inst_create(struct vtss_state_s *vtss_state);

vtss_rc vtss_cil_mac_sec_secy_conf_set(struct vtss_state_s *vtss_state, vtss_mac_sec_secy_t *e);
vtss_rc vtss_cil_mac_sec_rx_sc_set(struct vtss_state_s  *vtss_state,
                                   vtss_mac_sec_rx_sc_t *e,
                                   u8                    vport);
vtss_rc vtss_cil_mac_sec_rx_sa_set(struct vtss_state_s *vtss_state, vtss_mac_sec_rx_sa_t *e, u8 sc);

void vtss_mac_sec_debug_print(struct vtss_state_s           *vtss_state,
                              lmu_ss_t                      *ss,
                              const vtss_debug_info_t *const info);

#endif // VTSS_FEATURE_MAC_SEC

#endif // VTSS_MACSEC_STATE_H
