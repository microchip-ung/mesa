// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "vtss_fa_cil.h"
#if defined(VTSS_ARCH_LAN932X)
#ifdef VTSS_OPT_SYMREG
vtss_rc vtss_symreg_data_get(const vtss_inst_t inst, vtss_symreg_data_t *const data) {
    return VTSS_RC_OK;
}
#endif /* VTSS_OPT_SYMREG */
#endif

