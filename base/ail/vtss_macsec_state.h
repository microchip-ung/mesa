// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef VTSS_MACSEC_STATE_H
#define VTSS_MACSEC_STATE_H

#if defined(VTSS_FEATURE_MAC_SEC)

#define VTSS_MAC_SEC_PORT_CNT 15
#define VTSS_MAC_SEC_SECY_CNT 64

typedef struct {
    BOOL                     enable;
    u8                       lport;
    u8                       vport;
    vtss_mac_sec_port_t      port;
    vtss_mac_sec_secy_conf_t conf;
} vtss_mac_sec_secy_t;

typedef struct {
    vtss_mac_sec_secy_t secy_table[VTSS_MAC_SEC_SECY_CNT];
} vtss_mac_sec_state_t;

vtss_rc vtss_mac_sec_inst_create(struct vtss_state_s *vtss_state);

vtss_rc vtss_cil_mac_sec_secy_conf_set(struct vtss_state_s *vtss_state, vtss_mac_sec_secy_t *e);

void vtss_mac_sec_debug_print(struct vtss_state_s           *vtss_state,
                              lmu_ss_t                      *ss,
                              const vtss_debug_info_t *const info);

#endif // VTSS_FEATURE_MAC_SEC

#endif // VTSS_MACSEC_STATE_H
