// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef _VTSS_ATS_STATE_H_
#define _VTSS_ATS_STATE_H_

#if defined(VTSS_FEATURE_ATS)

typedef struct {
    vtss_ats_conf_t conf[VTSS_ATS_CNT];
    uint16_t        qgrp;
} vtss_ats_state_t;

vtss_rc vtss_ats_inst_create(struct vtss_state_s *vtss_state);

vtss_rc vtss_cil_ats_stream_set(struct vtss_state_s *vtss_state, const vtss_ats_id_t ats_id);
vtss_rc vtss_cil_ats_stream_get(struct vtss_state_s *vtss_state, const vtss_ats_id_t ats_id);
vtss_rc vtss_cil_ats_port_counters_get(struct vtss_state_s            *vtss_state,
                                       const vtss_port_no_t            port_no,
                                       vtss_ats_port_counters_t *const counters);
vtss_rc vtss_cil_ats_port_counters_clear(struct vtss_state_s *vtss_state,
                                         const vtss_port_no_t port_no);

#endif /* VTSS_FEATURE_ATS */

#endif /* _VTSS_ATS_STATE_H_ */
