// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef VTSS_MACSEC_STATE_H
#define VTSS_MACSEC_STATE_H

#if defined(VTSS_FEATURE_MACSEC)

typedef struct {
    int dummy;
} vtss_macsec_state_t;

vtss_rc vtss_macsec_inst_create(struct vtss_state_s *vtss_state);

void vtss_macsec_debug_print(struct vtss_state_s           *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info);

#endif // VTSS_FEATURE_MACSEC

#endif // VTSS_MACSEC_STATE_H
