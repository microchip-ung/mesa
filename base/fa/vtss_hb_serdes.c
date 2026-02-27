// Copyright (c) 2004-2025 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_PORT
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_LAN932X)
vtss_rc vtss_fa_port2sd(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *sd_indx, u32 *sd_type)
{
    *sd_indx = 0;
    *sd_type = FA_SERDES_TYPE_UNKNOWN;
    return VTSS_RC_OK;
}

u32 vtss_fa_port2sd_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no) { return 0; }

u32 vtss_fa_sd_lane_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no) { return 0; }

u32 vtss_to_sd6g_lane(vtss_state_t *vtss_state, u32 indx) { return 0; }

u32 vtss_to_sd10g_lane(vtss_state_t *vtss_state, u32 indx) { return 0; }

u32 vtss_to_sd_lane(vtss_state_t *vtss_state, u32 indx) { return 0; }

vtss_rc vtss_fa_sd_cfg(vtss_state_t *vtss_state, vtss_port_no_t port_no, vtss_serdes_mode_t mode)
{
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_serdes_init(vtss_state_t *vtss_state) { return VTSS_RC_OK; }

vtss_rc fa_port_kr_tap_get(vtss_state_t        *vtss_state,
                           const vtss_port_no_t port_no,
                           u16                 *tap_dly,
                           u16                 *tap_adv,
                           u16                 *ampl)
{
    return VTSS_RC_OK;
}

u32 fa_eye_height_num(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 num) { return 0; }

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
vtss_rc fa_kr_coef2status(vtss_state_t                   *vtss_state,
                          const vtss_port_no_t            port_no,
                          const u16                       coef_in,
                          vtss_kr_status_results_t *const status_out)
{
    return VTSS_RC_OK;
}
#endif

vtss_rc fa_serdes_ctle_adjust(vtss_state_t *vtss_state,
                              lmu_ss_t     *ss,
                              u32           port_no,
                              BOOL          ro,
                              u32          *vga,
                              u32          *eqr,
                              u32          *eqc)
{
    return VTSS_RC_OK;
}

vtss_rc fa_debug_serdes_set(vtss_state_t                         *vtss_state,
                            const vtss_port_no_t                  port_no,
                            const vtss_port_serdes_debug_t *const conf)

{
    return VTSS_RC_OK;
}

vtss_rc fa_debug_serdes_get(vtss_state_t                   *vtss_state,
                            const vtss_port_no_t            port_no,
                            vtss_port_serdes_debug_t *const conf)
{
    return VTSS_RC_OK;
}

vtss_rc fa_debug_chip_serdes(vtss_state_t                  *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info,
                             vtss_port_no_t                 port_no)
{
    return VTSS_RC_OK;
}

#endif
