// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_PORT
#include "vtss_fa_cil.h"
#if defined(VTSS_ARCH_FA)

#define FA_MULTIPLIER_BIT ((VTSS_M_QRES_RES_CFG_WM_HIGH + 1U) / 2U) // FA=LA

/* - Local functions ------------------------------------------------- */

static vtss_rc fa_port_counters(vtss_state_t               *vtss_state,
                                const vtss_port_no_t        port_no,
                                vtss_port_counters_t *const counters,
                                vtss_counter_cmd_t          cmd);

// Devices:
// D0  - D11      DEV5G  (12)
// D12 - D15      DEV10G  (4)
// D16 - D47      DEV2G5 (32)
// D48 - D55      DEV10G  (8)
// D56 - D63      DEV25G  (8)
// D64            DEV5G   (1)
//                -----------
//                65 port devices + 33 DEV2G5 'shadow' devices

// Serdeses:
// SD0  - SD12    SD5G   (13)
// SD13 - SD24    SD10G  (12)
// SD25 - SD32    SD25G   (8)
//                -----------
//                33 Serdes instances

BOOL fla_port_is_2G5(vtss_state_t *vtss_state, u32 port)
{
#if defined(VTSS_ARCH_SPARX5)
    return (port >= 16U && port <= 47U);
#endif
#if defined(VTSS_ARCH_LAN969X)
    return ((port >= 1U && port <= 3U) || (port >= 5U && port <= 7U) || (port == 10U) ||
            (port == 11U) || (port >= 14U && port <= 15U) || (port == 18U) || (port == 19U) ||
            (port == 22U) || (port == 23U) || (port == 28U) || (port == 29U));
#endif
#if defined(VTSS_ARCH_LAIKA)
    return (port >= 1U && port <= 31U) && ((port % 2U) == 1U);
#endif
#if defined(VTSS_ARCH_LAN932X)
    return (port >= 2U && port <= 3U) || (port >= 6U && port <= 17);
#endif
}

BOOL fla_port_is_5G(vtss_state_t *vtss_state, u32 port)
{
#if defined(VTSS_ARCH_SPARX5)
    return (port <= 11U || port == 64U);
#endif
#if defined(VTSS_ARCH_LAN969X)
    return ((port == 9U) || (port == 13U) || (port == 17U) || (port == 21U));
#endif
#if defined(VTSS_ARCH_LAIKA)
    return (FALSE);
#endif
#if defined(VTSS_ARCH_LAN932X)
    return (port == 1U || port == 5U);
#endif
}

BOOL fla_port_is_10G(vtss_state_t *vtss_state, u32 port)
{
#if defined(VTSS_ARCH_SPARX5)
    return ((port >= 12U && port <= 15U) || (port >= 48U && port <= 55U));
#endif
#if defined(VTSS_ARCH_LAN969X)
    return ((port == 0U) || (port == 4U) || (port == 8U) || (port == 12U) || (port == 16U) ||
            (port == 20U) || (port >= 24U && port <= 27U));
#endif
#if defined(VTSS_ARCH_LAIKA)
    return (port >= 0U && port <= 30U) && ((port % 2U) == 0U);
#endif
#if defined(VTSS_ARCH_LAN932X)
    return (port == 0U || port == 4U);
#endif
}

BOOL fla_port_is_25G(vtss_state_t *vtss_state, u32 port)
{
#if defined(VTSS_ARCH_SPARX5)
    return (port >= 56U && port <= 63U);
#else
    return (FALSE);
#endif
}

// Port uses a DEVGMII device (MAC only, no PCS), e.g. LAN932X ports 8-17
BOOL fla_port_is_gmii(vtss_state_t *vtss_state, u32 port)
{
#if defined(VTSS_TO_DEVGMII_0)
    return (port >= 8U && port <= 17U);
#else
    return FALSE;
#endif
}

// Port nr (0-65) to DEV id e.g. DEV2G5_<id>, DEV10G_<id>
static u32 fla_port_dev_index(vtss_state_t *vtss_state, u32 port, BOOL modes)
{
    u32 idx = 0U;
#if defined(VTSS_ARCH_SPARX5)
    if (VTSS_PORT_IS_2G5(port)) {
        return port;
    } else if (VTSS_PORT_IS_5G(port)) {
        if (port <= 11U) {
            return port;
        } else {
            return 12U;
        }
    } else if (VTSS_PORT_IS_10G(port)) {
        if (port >= 12U && port <= 15U) {
            return port - 12U;
        } else {
            return port - 44U;
        }
    } else if (VTSS_PORT_IS_25G(port)) {
        return port - 56U;
    } else {
        VTSS_E("illegal  port number %d", port);
    }
#endif
#if defined(VTSS_ARCH_LAN969X)
    if (VTSS_PORT_IS_2G5(port)) {
        return port;
    } else if (VTSS_PORT_IS_5G(port)) {
        if (modes) {
            // DEV5G_MODES mapping
            return port;
        }
        switch (port) {
        case 9:  idx = 0U; break;
        case 13: idx = 1U; break;
        case 17: idx = 2U; break;
        case 21: idx = 3U; break;
        default:
            // Empty on purpose
            break;
        }
    } else if (VTSS_PORT_IS_10G(port)) {
        if (modes) {
            // DEV10G_MODES mapping
            return (port == 0U    ? 12U
                    : port == 4U  ? 13U
                    : port == 8U  ? 14U
                    : port == 12U ? 0U
                                  : port);
        }
        switch (port) {
        case 0:  idx = 0U; break;
        case 4:  idx = 1U; break;
        case 8:  idx = 2U; break;
        case 12: idx = 3U; break;
        case 16: idx = 4U; break;
        case 20: idx = 5U; break;
        case 24: idx = 6U; break;
        case 25: idx = 7U; break;
        case 26: idx = 8U; break;
        case 27: idx = 9U; break;
        default:
            // Empty on purpose
            break;
        }
    } else {
        VTSS_E("illegal  port number %d", port);
    }
#endif
#if defined(VTSS_ARCH_LAIKA)
    if (VTSS_PORT_IS_2G5(port) || VTSS_PORT_IS_10G(port)) {
        return port / 2U;
    } else {
        VTSS_E("illegal  port number %d", port);
    }
#endif
#if defined(VTSS_ARCH_LAN932X)
    if (VTSS_PORT_IS_10G(port) || VTSS_PORT_IS_5G(port)) {
        // DEV10G_0/1 are chip ports 0/4, DEV5G_0/1 are chip ports 1/5
        idx = (port < 4U) ? 0U : 1U;
    } else {
        idx = port;
    }
#endif
    return idx;
}

u32 vtss_port_dev_index(vtss_state_t *vtss_state, u32 port)
{
    return fla_port_dev_index(vtss_state, port, FALSE);
}

u32 vtss_to_dev2g5(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;

    switch (port) {
    case 0: t = VTSS_TO_DEV2G5_0; break;
    case 1: t = VTSS_TO_DEV2G5_1; break;
    case 2: t = VTSS_TO_DEV2G5_2; break;
    case 3: t = VTSS_TO_DEV2G5_3; break;
    case 4: t = VTSS_TO_DEV2G5_4; break;
    case 5: t = VTSS_TO_DEV2G5_5; break;
#if defined(VTSS_TO_DEV2G5_6)
    case 6: t = VTSS_TO_DEV2G5_6; break;
    case 7: t = VTSS_TO_DEV2G5_7; break;
#endif
#if defined(VTSS_TO_DEV2G5_8)
    case 8:  t = VTSS_TO_DEV2G5_8; break;
    case 9:  t = VTSS_TO_DEV2G5_9; break;
    case 10: t = VTSS_TO_DEV2G5_10; break;
    case 11: t = VTSS_TO_DEV2G5_11; break;
    case 12: t = VTSS_TO_DEV2G5_12; break;
    case 13: t = VTSS_TO_DEV2G5_13; break;
    case 14: t = VTSS_TO_DEV2G5_14; break;
    case 15: t = VTSS_TO_DEV2G5_15; break;
    case 16: t = VTSS_TO_DEV2G5_16; break;
    case 17: t = VTSS_TO_DEV2G5_17; break;
    case 18: t = VTSS_TO_DEV2G5_18; break;
    case 19: t = VTSS_TO_DEV2G5_19; break;
    case 20: t = VTSS_TO_DEV2G5_20; break;
    case 21: t = VTSS_TO_DEV2G5_21; break;
    case 22: t = VTSS_TO_DEV2G5_22; break;
    case 23: t = VTSS_TO_DEV2G5_23; break;
    case 24: t = VTSS_TO_DEV2G5_24; break;
    case 25: t = VTSS_TO_DEV2G5_25; break;
    case 26: t = VTSS_TO_DEV2G5_26; break;
    case 27: t = VTSS_TO_DEV2G5_27; break;
#endif
#if defined(VTSS_TO_DEV2G5_28)
    case 28: t = VTSS_TO_DEV2G5_28; break;
    case 29: t = VTSS_TO_DEV2G5_29; break;
    case 30: t = VTSS_TO_DEV2G5_30; break;
    case 31: t = VTSS_TO_DEV2G5_31; break;
#endif
#if defined(VTSS_TO_DEV2G5_32)
    case 32: t = VTSS_TO_DEV2G5_32; break;
    case 33: t = VTSS_TO_DEV2G5_33; break;
    case 34: t = VTSS_TO_DEV2G5_34; break;
    case 35: t = VTSS_TO_DEV2G5_35; break;
    case 36: t = VTSS_TO_DEV2G5_36; break;
    case 37: t = VTSS_TO_DEV2G5_37; break;
    case 38: t = VTSS_TO_DEV2G5_38; break;
    case 39: t = VTSS_TO_DEV2G5_39; break;
    case 40: t = VTSS_TO_DEV2G5_40; break;
    case 41: t = VTSS_TO_DEV2G5_41; break;
    case 42: t = VTSS_TO_DEV2G5_42; break;
    case 43: t = VTSS_TO_DEV2G5_43; break;
    case 44: t = VTSS_TO_DEV2G5_44; break;
    case 45: t = VTSS_TO_DEV2G5_45; break;
    case 46: t = VTSS_TO_DEV2G5_46; break;
    case 47: t = VTSS_TO_DEV2G5_47; break;
    case 48: t = VTSS_TO_DEV2G5_48; break;
    case 49: t = VTSS_TO_DEV2G5_49; break;
    case 50: t = VTSS_TO_DEV2G5_50; break;
    case 51: t = VTSS_TO_DEV2G5_51; break;
    case 52: t = VTSS_TO_DEV2G5_52; break;
    case 53: t = VTSS_TO_DEV2G5_53; break;
    case 54: t = VTSS_TO_DEV2G5_54; break;
    case 55: t = VTSS_TO_DEV2G5_55; break;
    case 56: t = VTSS_TO_DEV2G5_56; break;
    case 57: t = VTSS_TO_DEV2G5_57; break;
    case 58: t = VTSS_TO_DEV2G5_58; break;
    case 59: t = VTSS_TO_DEV2G5_59; break;
    case 60: t = VTSS_TO_DEV2G5_60; break;
    case 61: t = VTSS_TO_DEV2G5_61; break;
    case 62: t = VTSS_TO_DEV2G5_62; break;
    case 63: t = VTSS_TO_DEV2G5_63; break;
    case 64: t = VTSS_TO_DEV2G5_64; break;
#endif
#if defined(VTSS_ARCH_LAN969X)
    case 28: t = VTSS_TO_DEVRGMII_0; break;
    case 29: t = VTSS_TO_DEVRGMII_1; break;
#endif
#if defined(VTSS_TO_DEVGMII_0)
    case 8:  t = VTSS_TO_DEVGMII_0; break;
    case 9:  t = VTSS_TO_DEVGMII_1; break;
    case 10: t = VTSS_TO_DEVGMII_2; break;
    case 11: t = VTSS_TO_DEVGMII_3; break;
    case 12: t = VTSS_TO_DEVGMII_4; break;
    case 13: t = VTSS_TO_DEVGMII_5; break;
    case 14: t = VTSS_TO_DEVGMII_6; break;
    case 15: t = VTSS_TO_DEVGMII_7; break;
    case 16: t = VTSS_TO_DEVGMII_8; break;
    case 17: t = VTSS_TO_DEVGMII_9; break;
#endif
    default: VTSS_E("illegal 2G5 port number %d", port); break;
    }
    return t;
}

u32 vtss_to_dev5g(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
    u32 p = vtss_port_dev_index(vtss_state, port);

    switch (p) {
#if defined(VTSS_TO_DEV5G_0)
    case 0: t = VTSS_TO_DEV5G_0; break;
    case 1: t = VTSS_TO_DEV5G_1; break;
#endif
#if defined(VTSS_TO_DEV5G_2)
    case 2: t = VTSS_TO_DEV5G_2; break;
    case 3: t = VTSS_TO_DEV5G_3; break;
#endif
#if defined(VTSS_TO_DEV5G_4)
    case 4:  t = VTSS_TO_DEV5G_4; break;
    case 5:  t = VTSS_TO_DEV5G_5; break;
    case 6:  t = VTSS_TO_DEV5G_6; break;
    case 7:  t = VTSS_TO_DEV5G_7; break;
    case 8:  t = VTSS_TO_DEV5G_8; break;
    case 9:  t = VTSS_TO_DEV5G_9; break;
    case 10: t = VTSS_TO_DEV5G_10; break;
    case 11: t = VTSS_TO_DEV5G_11; break;
    case 12: t = VTSS_TO_DEV5G_64; break;
#endif
    default: VTSS_E("illegal 5G port number %d", port); break;
    }
    return t;
}

u32 vtss_to_dev10g(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
    u32 p = vtss_port_dev_index(vtss_state, port);

    switch (p) {
#if defined(VTSS_TO_DEV10G_0)
    case 0: t = VTSS_TO_DEV10G_0; break;
    case 1: t = VTSS_TO_DEV10G_1; break;
#endif
#if defined(VTSS_TO_DEV10G_2)
    case 2: t = VTSS_TO_DEV10G_2; break;
    case 3: t = VTSS_TO_DEV10G_3; break;
    case 4: t = VTSS_TO_DEV10G_4; break;
    case 5: t = VTSS_TO_DEV10G_5; break;
    case 6: t = VTSS_TO_DEV10G_6; break;
    case 7: t = VTSS_TO_DEV10G_7; break;
    case 8: t = VTSS_TO_DEV10G_8; break;
    case 9: t = VTSS_TO_DEV10G_9; break;
#endif
#if defined(VTSS_TO_DEV10G_10)
    case 10: t = VTSS_TO_DEV10G_10; break;
    case 11: t = VTSS_TO_DEV10G_11; break;
#endif
#if defined(VTSS_TO_DEV10G_12)
    case 12: t = VTSS_TO_DEV10G_12; break;
    case 13: t = VTSS_TO_DEV10G_13; break;
    case 14: t = VTSS_TO_DEV10G_14; break;
    case 15: t = VTSS_TO_DEV10G_15; break;
#endif
    default: VTSS_E("illegal 10G port number %d", port); break;
    }
    return t;
}

u32 vtss_to_dev25g(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
#if defined(VTSS_ARCH_SPARX5)
    u32 p = vtss_port_dev_index(vtss_state, port);

    switch (p) {
    case 0:  t = VTSS_TO_DEV25G_0; break;
    case 1:  t = VTSS_TO_DEV25G_1; break;
    case 2:  t = VTSS_TO_DEV25G_2; break;
    case 3:  t = VTSS_TO_DEV25G_3; break;
    case 4:  t = VTSS_TO_DEV25G_4; break;
    case 5:  t = VTSS_TO_DEV25G_5; break;
    case 6:  t = VTSS_TO_DEV25G_6; break;
    case 7:  t = VTSS_TO_DEV25G_7; break;
    default: VTSS_E("illegal 25G port number %d", port); break;
    }
#else
    VTSS_E("illegal 25G port number %d", port);
#endif
    return t;
}

u32 vtss_to_pcs5g(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
    u32 p = vtss_port_dev_index(vtss_state, port);

    switch (p) {
#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN969X)
    case 0: t = VTSS_TO_PCS5G_BR_0; break;
    case 1: t = VTSS_TO_PCS5G_BR_1; break;
    case 2: t = VTSS_TO_PCS5G_BR_2; break;
    case 3: t = VTSS_TO_PCS5G_BR_3; break;
#endif
#if defined(VTSS_ARCH_SPARX5)
    case 4:  t = VTSS_TO_PCS5G_BR_4; break;
    case 5:  t = VTSS_TO_PCS5G_BR_5; break;
    case 6:  t = VTSS_TO_PCS5G_BR_6; break;
    case 7:  t = VTSS_TO_PCS5G_BR_7; break;
    case 8:  t = VTSS_TO_PCS5G_BR_8; break;
    case 9:  t = VTSS_TO_PCS5G_BR_9; break;
    case 10: t = VTSS_TO_PCS5G_BR_10; break;
    case 11: t = VTSS_TO_PCS5G_BR_11; break;
    case 12: t = VTSS_TO_PCS5G_BR_64; break;
#endif
#if defined(VTSS_ARCH_LAN932X) && defined(VTSS_TO_PCS5G_BR_0)
    case 0: t = VTSS_TO_PCS5G_BR_0; break;
    case 1: t = VTSS_TO_PCS5G_BR_1; break;
#endif
    default: VTSS_E("illegal 5G port number %d", port); break;
    }
    return t;
}

u32 vtss_to_pcs10g(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
    u32 p = vtss_port_dev_index(vtss_state, port);

    switch (p) {
#if defined(VTSS_TO_PCS10G_BR_0)
    case 0: t = VTSS_TO_PCS10G_BR_0; break;
    case 1: t = VTSS_TO_PCS10G_BR_1; break;
#endif
#if defined(VTSS_TO_PCS10G_BR_2)
    case 2: t = VTSS_TO_PCS10G_BR_2; break;
    case 3: t = VTSS_TO_PCS10G_BR_3; break;
    case 4: t = VTSS_TO_PCS10G_BR_4; break;
    case 5: t = VTSS_TO_PCS10G_BR_5; break;
    case 6: t = VTSS_TO_PCS10G_BR_6; break;
    case 7: t = VTSS_TO_PCS10G_BR_7; break;
    case 8: t = VTSS_TO_PCS10G_BR_8; break;
    case 9: t = VTSS_TO_PCS10G_BR_9; break;
#endif
#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAIKA)
    case 10: t = VTSS_TO_PCS10G_BR_10; break;
    case 11: t = VTSS_TO_PCS10G_BR_11; break;
#endif
#if defined(VTSS_ARCH_LAIKA)
    case 12: t = VTSS_TO_PCS10G_BR_12; break;
    case 13: t = VTSS_TO_PCS10G_BR_13; break;
    case 14: t = VTSS_TO_PCS10G_BR_14; break;
    case 15: t = VTSS_TO_PCS10G_BR_15; break;
#endif
    default: VTSS_E("illegal 10G port number %d", p); break;
    }
    return t;
}

u32 vtss_to_pcs25g(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
#if defined(VTSS_ARCH_SPARX5)
    u32 p = vtss_port_dev_index(vtss_state, port);

    switch (p) {
    case 0:  t = VTSS_TO_PCS25G_BR_0; break;
    case 1:  t = VTSS_TO_PCS25G_BR_1; break;
    case 2:  t = VTSS_TO_PCS25G_BR_2; break;
    case 3:  t = VTSS_TO_PCS25G_BR_3; break;
    case 4:  t = VTSS_TO_PCS25G_BR_4; break;
    case 5:  t = VTSS_TO_PCS25G_BR_5; break;
    case 6:  t = VTSS_TO_PCS25G_BR_6; break;
    case 7:  t = VTSS_TO_PCS25G_BR_7; break;
    default: VTSS_E("illegal 25G port number %d", port); break;
    }
#else
    VTSS_E("illegal 25G port number %d", port);
#endif
    return t;
}

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
static u32 vtss_to_sd10g_kr(vtss_state_t *vtss_state, u32 port)
{
    u32 t = 0U;
    u32 p = vtss_port_dev_index(vtss_state, port);
    if (VTSS_PORT_IS_25G(port)) {
        p += 12U; // _TGT(VTSS_TO_SD10G_KR covers 10G and 25G, where 25G starts
                  // index 12.
    }

    switch (p) {
#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN969X)
    case 0: t = VTSS_TO_SD10G_KR_0; break;
    case 1: t = VTSS_TO_SD10G_KR_1; break;
    case 2: t = VTSS_TO_SD10G_KR_2; break;
    case 3: t = VTSS_TO_SD10G_KR_3; break;
    case 4: t = VTSS_TO_SD10G_KR_4; break;
    case 5: t = VTSS_TO_SD10G_KR_5; break;
    case 6: t = VTSS_TO_SD10G_KR_6; break;
    case 7: t = VTSS_TO_SD10G_KR_7; break;
    case 8: t = VTSS_TO_SD10G_KR_8; break;
    case 9: t = VTSS_TO_SD10G_KR_9; break;
#endif
#if defined(VTSS_ARCH_SPARX5)
    case 10: t = VTSS_TO_SD10G_KR_10; break;
    case 11: t = VTSS_TO_SD10G_KR_11; break;
    case 12: t = VTSS_TO_SD10G_KR_12; break;
    case 13: t = VTSS_TO_SD10G_KR_13; break;
    case 14: t = VTSS_TO_SD10G_KR_14; break;
    case 15: t = VTSS_TO_SD10G_KR_15; break;
    case 16: t = VTSS_TO_SD10G_KR_16; break;
    case 17: t = VTSS_TO_SD10G_KR_17; break;
    case 18: t = VTSS_TO_SD10G_KR_18; break;
    case 19: t = VTSS_TO_SD10G_KR_19; break;
#endif
    default: VTSS_E("illegal 10G port number %d", port); break;
    }
    return t;
}
#endif

#if defined(VTSS_FEATURE_SD_25G)
static u32 vtss_to_rsfec(vtss_state_t *vtss_state, u32 port)
{
    u32 p = vtss_port_dev_index(vtss_state, port);
    switch (p) {
    case 0:  return VTSS_TO_PCS25G_RSFEC_0;
    case 1:  return VTSS_TO_PCS25G_RSFEC_1;
    case 2:  return VTSS_TO_PCS25G_RSFEC_2;
    case 3:  return VTSS_TO_PCS25G_RSFEC_3;
    case 4:  return VTSS_TO_PCS25G_RSFEC_4;
    case 5:  return VTSS_TO_PCS25G_RSFEC_5;
    case 6:  return VTSS_TO_PCS25G_RSFEC_6;
    case 7:  return VTSS_TO_PCS25G_RSFEC_7;
    default: VTSS_E("illegal 25G port number %d", p); return 0;
    }
}
#endif

u32 vtss_fa_dev_tgt(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 p = VTSS_CHIP_PORT(port_no);
    return (vtss_state->port.conf[port_no].speed <= VTSS_SPEED_2500M) ? VTSS_TO_DEV2G5(p)
                                                                      : VTSS_TO_HIGH_DEV(p);
}

static BOOL port_is_rgmii(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    if ((vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_RMII) ||
        (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_RGMII) ||
        (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_RGMII_ID) ||
        (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_RGMII_RXID) ||
        (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_RGMII_TXID)) {
        return TRUE;
    }
    return FALSE;
}

vtss_rc vtss_cil_port_clause_37_ctrl_get(struct vtss_state_s                 *vtss_state,
                                         const vtss_port_no_t                 port_no,
                                         vtss_port_clause_37_control_t *const control)
{
    u32 value, port = VTSS_CHIP_PORT(port_no);
    u32 tgt = VTSS_TO_DEV2G5(port);

    if (VTSS_PORT_IS_GMII(port)) {
        return VTSS_RC_OK; /* No PCS1G on DEVGMII */
    }

    if (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_SERDES) {
        REG_RD(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt), &value);
        control->enable = VTSS_BOOL(VTSS_X_DEV1G_PCS1G_ANEG_CFG_ANEG_ENA(value));
        value = VTSS_X_DEV1G_PCS1G_ANEG_CFG_ADV_ABILITY(control->enable ? value : 0U);
        VTSS_RC(vtss_cmn_port_clause_37_adv_get(value, &control->advertisement));
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_clause_37_ctrl_set(struct vtss_state_s *vtss_state,
                                         const vtss_port_no_t port_no)
{

    vtss_port_clause_37_control_t *control = &vtss_state->port.clause_37[port_no];
    u32                            value, port = VTSS_CHIP_PORT(port_no);
    u32                            tgt = VTSS_TO_DEV2G5(port);

    if (VTSS_PORT_IS_GMII(port)) {
        return VTSS_RC_OK; /* No PCS1G on DEVGMII */
    }

    /* Aneg capabilities for this port */
    VTSS_RC(vtss_cmn_port_clause_37_adv_set(&value, &control->advertisement, control->enable));

    /* Set aneg capabilities, enable neg and restart */
    REG_WR(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt),
           VTSS_F_DEV1G_PCS1G_ANEG_CFG_ADV_ABILITY(value) |
               VTSS_F_DEV1G_PCS1G_ANEG_CFG_ANEG_ENA(1) |
               VTSS_F_DEV1G_PCS1G_ANEG_CFG_ANEG_RESTART_ONE_SHOT(1));

    if (!control->enable) {
        /* Disable Aneg */
        REG_WR(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt),
               VTSS_F_DEV1G_PCS1G_ANEG_CFG_ADV_ABILITY(0) |
                   VTSS_F_DEV1G_PCS1G_ANEG_CFG_ANEG_ENA(0) |
                   VTSS_F_DEV1G_PCS1G_ANEG_CFG_ANEG_RESTART_ONE_SHOT(1));
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_port_usxgmii_status_get(vtss_state_t                       *vtss_state,
                                          const vtss_port_no_t                port_no,
                                          vtss_port_clause_37_status_t *const status)
{
    u32                       tgt, adv, aneg = 0U, port = VTSS_CHIP_PORT(port_no);
    vtss_port_interface_t     if_type = vtss_state->port.conf[port_no].if_type;
    vtss_port_usxgmii_aneg_t *usxgmii = &status->autoneg.partner.usxgmii;

    if (if_type == VTSS_PORT_INTERFACE_QXGMII || if_type == VTSS_PORT_INTERFACE_DXGMII_5G) {
        tgt = VTSS_TO_DEV2G5(port);
#if !defined(VTSS_ARCH_LAIKA)
        REG_RD(VTSS_DEV1G_USXGMII_ANEG_STATUS(tgt), &aneg);
        REG_WR(VTSS_DEV1G_USXGMII_ANEG_STATUS(tgt), aneg); /* Clear PAGE_RX_STICKY */
#endif
    } else {
#if defined(VTSS_TO_DEV10G_0)
        tgt = VTSS_TO_HIGH_DEV(port);
        REG_RD(VTSS_DEV10G_USXGMII_ANEG_STATUS(tgt), &aneg);
        REG_WR(VTSS_DEV10G_USXGMII_ANEG_STATUS(tgt), aneg); /* Clear PAGE_RX_STICKY */
#endif
    }

#if defined(VTSS_TO_DEV10G_0)
    status->link = (VTSS_X_DEV10G_USXGMII_ANEG_STATUS_PAGE_RX_STICKY(aneg) == 0U &&
                    VTSS_X_DEV10G_USXGMII_ANEG_STATUS_LINK_DOWN_STATUS(aneg) == 0U);
    status->autoneg.complete = REG_BF(DEV10G_USXGMII_ANEG_STATUS_ANEG_COMPLETE, aneg);
    adv = VTSS_X_DEV10G_USXGMII_ANEG_STATUS_LP_ADV_ABILITY(aneg);
#else
    status->link = (VTSS_X_DEV1G_USXGMII_ANEG_STATUS_PAGE_RX_STICKY(aneg) == 0U &&
                    VTSS_X_DEV1G_USXGMII_ANEG_STATUS_LINK_DOWN_STATUS(aneg) == 0U);
    status->autoneg.complete = REG_BF(DEV1G_USXGMII_ANEG_STATUS_ANEG_COMPLETE, aneg);
    adv = VTSS_X_DEV1G_USXGMII_ANEG_STATUS_LP_ADV_ABILITY(aneg);
#endif
    VTSS_RC(vtss_cmn_port_usxgmii_aneg_get(adv, usxgmii));

    /* CTLE tuned once at first link-up; channel is a fixed PCB trace so no re-tune needed */
    if (status->link && (vtss_state->port.ctle_done &
                         VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no))) == 0ULL) {
        if (fa_serdes_ctle_adjust(vtss_state, NULL, port_no, FALSE, NULL, NULL, NULL) ==
            VTSS_RC_OK) {
            vtss_state->port.ctle_done |= VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no));
        }
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_clause_37_status_get(struct vtss_state_s                *vtss_state,
                                           const vtss_port_no_t                port_no,
                                           vtss_port_clause_37_status_t *const status)

{
    u32                     value, aneg_conf, port = VTSS_CHIP_PORT(port_no);
    u32                     tgt = VTSS_TO_DEV2G5(port);
    vtss_port_sgmii_aneg_t *sgmii_adv = &status->autoneg.partner.sgmii;
    vtss_port_interface_t   if_type = vtss_state->port.conf[port_no].if_type;
    BOOL                    in_sync = FALSE;

    if (vtss_state->port.conf[port_no].power_down || VTSS_PORT_IS_GMII(port)) {
        status->link = FALSE; /* No PCS1G on DEVGMII */
        return VTSS_RC_OK;
    }

    if (if_type == VTSS_PORT_INTERFACE_USGMII) {
        VTSS_E("USGMII mode not supported\n");
        return VTSS_RC_ERROR;
    }

    /* USXGMII modes  */
    if (if_type == VTSS_PORT_INTERFACE_QXGMII || if_type == VTSS_PORT_INTERFACE_USXGMII ||
        if_type == VTSS_PORT_INTERFACE_DXGMII_10G || if_type == VTSS_PORT_INTERFACE_DXGMII_5G) {
        return fa_port_usxgmii_status_get(vtss_state, port_no, status);
    }

    /* Get the link state 'down' sticky bit  */
    REG_RD(VTSS_DEV1G_PCS1G_STICKY(tgt), &value);
    status->link = (REG_BF(DEV1G_PCS1G_STICKY_LINK_DOWN_STICKY, value) ? FALSE : TRUE);
    if (!status->link) {
        /* The link has been down. Clear the sticky bit and return the 'down'
         * value  */
        REG_WR(VTSS_DEV1G_PCS1G_STICKY(tgt), VTSS_M_DEV1G_PCS1G_STICKY_LINK_DOWN_STICKY |
                                                 VTSS_M_DEV1G_PCS1G_STICKY_OUT_OF_SYNC_STICKY);
    } else {
        /* PCS1G_LINK_STATUS holds the result of 1) aneg-enable=LINK_OK or
                                                 2)
           aneg-disable=AN_DISABLE_LINK_OK */
        REG_RD(VTSS_DEV1G_PCS1G_LINK_STATUS(tgt), &value);
        status->link = REG_BF(DEV1G_PCS1G_LINK_STATUS_LINK_STATUS, value) &&
                       REG_BF(DEV1G_PCS1G_LINK_STATUS_SYNC_STATUS, value);
        in_sync = REG_BF(DEV1G_PCS1G_LINK_STATUS_SYNC_STATUS, value);
    }

    /* Get PCS ANEG status register */
    REG_RD(VTSS_DEV1G_PCS1G_ANEG_STATUS(tgt), &value);

    /* Get 'Aneg complete'   */
    status->autoneg.complete = REG_BF(DEV1G_PCS1G_ANEG_STATUS_ANEG_COMPLETE, value);
    if (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_SERDES) {
        /* Aneg restart workaround for 1000Base-X (TN1395)                                 */
        /* Case-1: ANEG state machine completes with no capabilities (ignore ACK bit 14)   */
        /* Case-2: ANEG state machine does not complete despite being in Sync              */
        REG_RD(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt), &aneg_conf);
        if (VTSS_X_DEV1G_PCS1G_ANEG_CFG_ANEG_ENA(aneg_conf) != 0U) {
            if ((status->autoneg.complete &&
                 (((value >> 16U) & 0xbfffU) == 0U)) ||   /* aneg-complete && no capabilities */
                (!status->autoneg.complete && in_sync)) { /* !aneg-complete && in sync */
                /* Reset PCS and restart Aneg */
                REG_WRM_CLR(VTSS_DEV1G_PCS1G_CFG(tgt), VTSS_M_DEV1G_PCS1G_CFG_PCS_ENA);
                REG_WRM_SET(VTSS_DEV1G_PCS1G_CFG(tgt), VTSS_M_DEV1G_PCS1G_CFG_PCS_ENA);
                (void)vtss_cil_port_clause_37_ctrl_set(vtss_state, port_no);
                VTSS_MSLEEP(50);
                REG_RD(VTSS_DEV1G_PCS1G_ANEG_STATUS(tgt), &value);
                status->autoneg.complete = REG_BF(DEV1G_PCS1G_ANEG_STATUS_ANEG_COMPLETE, value);
            }
        }
    } else if (if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
        /* SGMII aneg can hang in sync without completing, restart it */
        REG_RD(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt), &aneg_conf);
        if ((VTSS_X_DEV1G_PCS1G_ANEG_CFG_ANEG_ENA(aneg_conf) != 0U) && !status->autoneg.complete &&
            in_sync) {
            REG_WRM_SET(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt),
                        VTSS_M_DEV1G_PCS1G_ANEG_CFG_ANEG_RESTART_ONE_SHOT);
            VTSS_MSLEEP(50);
            REG_RD(VTSS_DEV1G_PCS1G_ANEG_STATUS(tgt), &value);
            status->autoneg.complete = REG_BF(DEV1G_PCS1G_ANEG_STATUS_ANEG_COMPLETE, value);
        }
    } else {
        /* No Action Required */
    }

    /* Return partner advertisement ability */
    value = VTSS_X_DEV1G_PCS1G_ANEG_STATUS_LP_ADV_ABILITY(value);

    if (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
        VTSS_RC(vtss_cmn_port_sgmii_cisco_aneg_get(value, sgmii_adv));
        /* status->link = PCS link. sgmii_adv->link = Phy link */
        status->link = (sgmii_adv->link && status->link);
    } else {
        VTSS_RC(vtss_cmn_port_clause_37_adv_get(value, &status->autoneg.partner.cl37));
    }
    return VTSS_RC_OK;
}

static BOOL fa_change_device(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 port = VTSS_CHIP_PORT(port_no);

    if (VTSS_PORT_IS_2G5(port)) {
        return FALSE; // This is the primary device
    }

    if (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_USXGMII) {
        return FALSE; // Can run all speeds
    }

    if ((((vtss_state->port.current_speed[port_no] <= VTSS_SPEED_2500M) &&
          (vtss_state->port.conf[port_no].speed > VTSS_SPEED_2500M))) ||
        ((vtss_state->port.current_speed[port_no] > VTSS_SPEED_2500M) &&
         (vtss_state->port.conf[port_no].speed <= VTSS_SPEED_2500M)) ||
        (vtss_state->port.current_speed[port_no] == VTSS_SPEED_UNDEFINED)) {
        return TRUE;
    } else {
        return FALSE;
    }
}

BOOL fa_is_high_speed_device(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    if (vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_USXGMII ||
        vtss_state->port.conf[port_no].if_type == VTSS_PORT_INTERFACE_DXGMII_10G) {
        return TRUE;
    }
    return vtss_state->port.conf[port_no].speed > VTSS_SPEED_2500M ? TRUE : FALSE;
}

BOOL vtss_fa_port_is_high_speed(vtss_state_t *vtss_state, u32 port)
{
    u32 value = 0U;
#if !defined(VTSS_ARCH_LAN932X)
    u32 mask = 0U;
#endif

    if (VTSS_PORT_IS_2G5(port)) {
        return FALSE;
    }

#if defined(VTSS_ARCH_LAN932X)
    // There are no DEV*_MODES registers, the shadow device is only selected in
    // the DSM (see vtss_cil_port_conf_set())
    REG_RD(VTSS_DSM_DEV_TX_STOP_WM_CFG(port), &value);
    return (VTSS_X_DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA(value) != 0U ? FALSE : TRUE);
#else
    if (VTSS_PORT_IS_5G(port)) {
#if !defined(VTSS_ARCH_LAIKA)
        REG_RD(VTSS_PORT_CONF_DEV5G_MODES, &value);
#endif
    } else if (VTSS_PORT_IS_10G(port)) {
        REG_RD(VTSS_PORT_CONF_DEV10G_MODES, &value);
    } else if (VTSS_PORT_IS_25G(port)) {
#if defined(VTSS_FEATURE_SD_25G)
        REG_RD(VTSS_PORT_CONF_DEV25G_MODES, &value);
#endif
    } else {
        // Empty on purpose
    }
    mask = VTSS_BIT(fla_port_dev_index(vtss_state, port, TRUE));
    return ((value & mask) > 0U ? FALSE : TRUE);
#endif
}

static u16 wm_enc(u16 value)
{
    if (value >= FA_MULTIPLIER_BIT) {
        return FA_MULTIPLIER_BIT + value / 16U;
    }
    return value;
}

static u32 wm_dec(u32 value)
{
    if (value >= FA_MULTIPLIER_BIT) {
        return (value - FA_MULTIPLIER_BIT) * 16U;
    }
    return value;
}

/* - CIL functions ------------------------------------------------- */

/* ================================================================= *
 *  Synce
 * ================================================================= */

#if defined(VTSS_FEATURE_SYNCE)
#define RCVRD_CLK_GPIO_NO 60 // on Fireant the 4 recovered clock outputs are GPIO 60-63
vtss_rc vtss_cil_synce_clock_out_set(vtss_state_t *vtss_state, const vtss_synce_clk_port_t clk_port)
{
#if defined(VTSS_HSIOWRAP_SYNC_ETH_CFG)
    u32                     div_mask;
    vtss_synce_clock_out_t *conf;

    if (!vtss_state->vtss_features[FEATURE_SYNCE]) {
        return VTSS_RC_ERROR;
    }

    if (clk_port > 3) {
        VTSS_E("Invalid clock port no: %d\n", clk_port);
        return VTSS_RC_ERROR;
    }

    conf = &vtss_state->synce.out_conf[clk_port];

    VTSS_D("clk_port %X  enable %u\n", clk_port, conf->enable);

    switch (conf->divider) {
    case VTSS_SYNCE_DIVIDER_1:  div_mask = 6; break;
    case VTSS_SYNCE_DIVIDER_2:  div_mask = 0; break;
    case VTSS_SYNCE_DIVIDER_4:  div_mask = 1; break;
    case VTSS_SYNCE_DIVIDER_5:  div_mask = 4; break;
    case VTSS_SYNCE_DIVIDER_8:  div_mask = 2; break;
    case VTSS_SYNCE_DIVIDER_16: div_mask = 3; break;
    case VTSS_SYNCE_DIVIDER_25: div_mask = 5; break;
    default:                    div_mask = 0; break;
    }
    REG_WRM(VTSS_HSIOWRAP_SYNC_ETH_CFG(clk_port),
            VTSS_F_HSIOWRAP_SYNC_ETH_CFG_SEL_RECO_CLK_DIV(div_mask) |
                VTSS_F_HSIOWRAP_SYNC_ETH_CFG_RECO_CLK_ENA(conf->enable),
            VTSS_M_HSIOWRAP_SYNC_ETH_CFG_SEL_RECO_CLK_DIV |
                VTSS_M_HSIOWRAP_SYNC_ETH_CFG_RECO_CLK_ENA);

    if (VTSS_RC_OK != vtss_fa_gpio_mode(vtss_state, 0, RCVRD_CLK_GPIO_NO + clk_port,
                                        conf->enable ? VTSS_GPIO_ALT_0 : VTSS_GPIO_IN)) {
        VTSS_E("Failed to set GPIO mode for recovered clock[%d]\n", clk_port);
        return VTSS_RC_ERROR;
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_synce_clock_in_set(vtss_state_t *vtss_state, const vtss_synce_clk_port_t clk_port)
{
#if defined(VTSS_TO_SD_LANE_0)
    vtss_synce_clock_in_t     *conf;
    vtss_synce_clock_in_type_t port_type;
    vtss_port_conf_t          *port_conf;
#if VTSS_OPT_TRACE
    i32 chip_port = 0;
#endif
    i32  clk_src;
    BOOL ena;
    u32  sd_indx, sd_type, clk_div, sd_ena, sd_lane_tgt = 0;

    VTSS_D("Enter");

    if (!vtss_state->vtss_features[FEATURE_SYNCE]) {
        return VTSS_RC_ERROR;
    }

    if (clk_port > 3) {
        VTSS_E("Invalid clock port no: %d\n", clk_port);
        return VTSS_RC_ERROR;
    }
    conf = &vtss_state->synce.in_conf[clk_port];
    if (conf->port_no >= VTSS_PORTS) {
        VTSS_E("Invalid port no: %d\n", conf->port_no);
        return VTSS_RC_ERROR;
    }
    ena = conf->enable;
    port_type = conf->clk_in;
    port_conf = &vtss_state->port.conf[conf->port_no];

    if (port_type == VTSS_SYNCE_CLOCK_INTERFACE) { /* Port type is interface so the clock
                                                      source is a SerDes */
        /* The SerDes number is the clock source */
        if (VTSS_RC_OK != vtss_fa_port2sd(vtss_state, conf->port_no, &sd_indx, &sd_type)) {
            return VTSS_RC_ERROR;
        }
        if (sd_type == FA_SERDES_TYPE_10G) {
            sd_indx = sd_indx + RT_SERDES_10G_START;
        } else if (sd_type == FA_SERDES_TYPE_25G) {
            sd_indx = sd_indx + RT_SERDES_25G_START;
        } else if (sd_type == FA_SERDES_TYPE_6G) {
            sd_indx = sd_indx;
        } else {
            VTSS_E("Unknown SERDES type %u", sd_type);
            return VTSS_RC_ERROR;
        }
        sd_lane_tgt = VTSS_TO_SD_LANE(sd_indx);
        clk_src = sd_indx;
    } else if (port_type == VTSS_SYNCE_CLOCK_AUX) { /* Port type is AUX so the clock source
                                                       is the AUX number */
        if (conf->port_no > 3) {
            VTSS_E("AUX port out of range.  port_no %u", conf->port_no);
            return VTSS_RC_ERROR;
        }
        clk_src = conf->port_no + 33;
    } else {
        VTSS_E("Port type not supported for port_no %u, port_type %u", conf->port_no, port_type);
        return VTSS_RC_ERROR;
    }
    VTSS_D("clk_port %X, port_no %u, chip port %u enable %u, squelsh %u, clk_src %d\n", clk_port,
           conf->port_no, chip_port, ena, conf->squelsh, clk_src);

#if defined(VTSS_HSIOWRAP_SYNC_ETH_CFG)
    /* Configure the SerDes to select for recovered clock */
    REG_WRM(VTSS_HSIOWRAP_SYNC_ETH_CFG(clk_port),
            VTSS_F_HSIOWRAP_SYNC_ETH_CFG_SEL_RECO_CLK_SRC(clk_src) |
                VTSS_F_HSIOWRAP_SYNC_ETH_CFG_RECO_CLK_ENA(ena),
            VTSS_M_HSIOWRAP_SYNC_ETH_CFG_SEL_RECO_CLK_SRC |
                VTSS_M_HSIOWRAP_SYNC_ETH_CFG_RECO_CLK_ENA);
#endif
    if (ena) {
        /* Enable input clock configuration - now configuring the new (or maybe
         * the same) input port */
        if (port_type == VTSS_SYNCE_CLOCK_INTERFACE) { /* Port type is interface so the clock
                                                          source is a SerDes */
            /* In the following the SERDES recovered clock divider (LANE divider
             * in DS1241) is calculated. */
            /* Values are chosen that gives frequency closest to 100 MHz or the
             * frequency closest to a whole number - less decimals */
            clk_div = 0; /* Divide by 1 is default */
            if ((port_conf->speed == VTSS_SPEED_25G) || (port_conf->speed == VTSS_SPEED_10G) ||
                (port_conf->speed == VTSS_SPEED_5G)) {
                clk_div = 1; /* Divide by 2 */
            }

            if (port_conf->serdes.media_type == VTSS_SD10G_MEDIA_SR ||
                port_conf->serdes.media_type ==
                    VTSS_SD10G_MEDIA_ZR) { /* Optical SFP with LOS signal
                                              connected to serial GPIO */
                sd_ena = 1;
            } else { /* No LOS signal connected to serial GPIO */
                sd_ena = 0;
            }

            if (sd_type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
                REG_WRM(
                    VTSS_SD25G_CFG_TARGET_SYNC_ETH_SD_CFG(sd_lane_tgt),
                    VTSS_F_SD25G_CFG_TARGET_SYNC_ETH_SD_CFG_SD_RECO_CLK_DIV(clk_div) |
                        VTSS_F_SD25G_CFG_TARGET_SYNC_ETH_SD_CFG_SD_AUTO_SQUELCH_ENA(conf->squelsh),
                    VTSS_M_SD25G_CFG_TARGET_SYNC_ETH_SD_CFG_SD_RECO_CLK_DIV |
                        VTSS_M_SD25G_CFG_TARGET_SYNC_ETH_SD_CFG_SD_AUTO_SQUELCH_ENA);

                REG_WR(VTSS_SD25G_CFG_TARGET_SD_CFG(sd_lane_tgt),
                       VTSS_F_SD25G_CFG_TARGET_SD_CFG_SD_SEL(1) |
                           VTSS_F_SD25G_CFG_TARGET_SD_CFG_SD_POL(0) |
                           VTSS_F_SD25G_CFG_TARGET_SD_CFG_SD_ENA(sd_ena));
#endif
            } else {
                REG_WRM(VTSS_SD_LANE_TARGET_SYNC_ETH_SD_CFG(sd_lane_tgt),
                        VTSS_F_SD_LANE_TARGET_SYNC_ETH_SD_CFG_SD_RECO_CLK_DIV(clk_div) |
                            VTSS_F_SD_LANE_TARGET_SYNC_ETH_SD_CFG_SD_AUTO_SQUELCH_ENA(conf->squelsh),
                        VTSS_M_SD_LANE_TARGET_SYNC_ETH_SD_CFG_SD_RECO_CLK_DIV |
                            VTSS_M_SD_LANE_TARGET_SYNC_ETH_SD_CFG_SD_AUTO_SQUELCH_ENA);
                if (FA_TGT) {
                    REG_WR(VTSS_SD_LANE_TARGET_SD_CFG(sd_lane_tgt),
                           VTSS_F_SD_LANE_TARGET_SD_CFG_SD_SEL(1) |
                               VTSS_F_SD_LANE_TARGET_SD_CFG_SD_POL(0) |
                               VTSS_F_SD_LANE_TARGET_SD_CFG_SD_ENA(sd_ena));
                }
            }
        } else if (port_type == VTSS_SYNCE_CLOCK_AUX) { /* Port type is AUX so the clock
                                                           source is the AUX number */
            /* TBD */
            VTSS_E("VTSS_SYNCE_CLOCK_AUX not supported yet");
        }
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_synce_station_clk_out_set(vtss_state_t               *vtss_state,
                                           const vtss_synce_clk_port_t clk_port_par)
{
    if (!vtss_state->vtss_features[FEATURE_SYNCE]) {
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_SYNCE */

/* ================================================================= *
 *  MIIM control
 * ================================================================= */
#if !defined(VTSS_ARCH_LAIKA)

/* PHY commands */
#define PHY_CMD_ADDRESS  0U /* 10G: Address */
#define PHY_CMD_WRITE    1U /* 1G/10G: Write */
#define PHY_CMD_READ_INC 2U /* 1G: Read, 10G: Read and increment */
#define PHY_CMD_READ     3U /* 10G: Read */

static vtss_rc fa_miim_cmd(vtss_state_t          *vtss_state,
                           u32                    cmd,
                           u32                    sof,
                           vtss_miim_controller_t miim_controller,
                           u8                     miim_addr,
                           u8                     addr,
                           u16                   *data,
                           BOOL                   report_errors)
{
    vtss_rc rc = VTSS_RC_OK;
    u32     i, n;
    u32     value;

    switch (miim_controller) {
    case VTSS_MIIM_CONTROLLER_0: i = 0U; break;
    case VTSS_MIIM_CONTROLLER_1: i = 1U; break;
#if defined(VTSS_ARCH_JAGUAR_2) || defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN932X)
    case VTSS_MIIM_CONTROLLER_2: i = 2U; break;
#endif
#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN932X)
    case VTSS_MIIM_CONTROLLER_3: i = 3U; break;
#endif
#if defined(VTSS_ARCH_LAN932X)
    case VTSS_MIIM_CONTROLLER_4: i = 4U; break;
    case VTSS_MIIM_CONTROLLER_5: i = 5U; break;
    case VTSS_MIIM_CONTROLLER_6: i = 6U; break;
#endif
    default:
        VTSS_E("illegal miim_controller: %d", miim_controller);
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    /* Set Start of frame field */
    REG_WRM(VTSS_DEVCPU_GCB_MII_CFG(i), VTSS_F_DEVCPU_GCB_MII_CFG_MIIM_ST_CFG_FIELD(sof),
            VTSS_M_DEVCPU_GCB_MII_CFG_MIIM_ST_CFG_FIELD);

    /* Read command is different for Clause 22 */
    if (sof == 1U && cmd == PHY_CMD_READ) {
        cmd = PHY_CMD_READ_INC;
    }

    /* Start command */
    REG_WR(VTSS_DEVCPU_GCB_MII_CMD(i), VTSS_M_DEVCPU_GCB_MII_CMD_MIIM_CMD_VLD |
                                           VTSS_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_PHYAD(miim_addr) |
                                           VTSS_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_REGAD(addr) |
                                           VTSS_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_WRDATA(*data) |
                                           VTSS_F_DEVCPU_GCB_MII_CMD_MIIM_CMD_OPR_FIELD(cmd));

    /* Wait for access to complete */
    n = 0U;
    while (TRUE) {
        REG_RD(VTSS_DEVCPU_GCB_MII_STATUS(i), &value);
        if ((value & (VTSS_M_DEVCPU_GCB_MII_STATUS_MIIM_STAT_PENDING_RD |
                      VTSS_M_DEVCPU_GCB_MII_STATUS_MIIM_STAT_PENDING_WR)) == 0U) {
            break;
        }
        if (n == 1000U) {
            goto mmd_error;
        }
        n++;
    }

    /* Read data */
    if (cmd == PHY_CMD_READ || cmd == PHY_CMD_READ_INC) {
        REG_RD(VTSS_DEVCPU_GCB_MII_DATA(i), &value);
        if ((value & VTSS_M_DEVCPU_GCB_MII_DATA_MIIM_DATA_SUCCESS) > 0U) {
            goto mmd_error;
        }
        *data = (u16)VTSS_X_DEVCPU_GCB_MII_DATA_MIIM_DATA_RDDATA(value);
    }

    return VTSS_RC_OK;
mmd_error:
    if (report_errors) {
        VTSS_E("miim failed, cmd: %s, miim_addr: %u, addr: %u, miim_controller:%u, sof:%u",
               cmd == PHY_CMD_READ      ? "PHY_CMD_READ"
               : cmd == PHY_CMD_WRITE   ? "PHY_CMD_WRITE"
               : cmd == PHY_CMD_ADDRESS ? "PHY_CMD_ADDRESS"
                                        : "PHY_CMD_READ_INC",
               miim_addr, addr, miim_controller, sof);
    }

    return VTSS_RC_ERROR;
}

vtss_rc vtss_cil_miim_read(struct vtss_state_s   *vtss_state,
                           vtss_miim_controller_t miim_controller,
                           u8                     miim_addr,
                           u8                     addr,
                           u16                   *value,
                           BOOL                   report_errors)
{
    return fa_miim_cmd(vtss_state, PHY_CMD_READ, 1U, miim_controller, miim_addr, addr, value,
                       report_errors);
}

vtss_rc vtss_cil_miim_write(struct vtss_state_s   *vtss_state,
                            vtss_miim_controller_t miim_controller,
                            u8                     miim_addr,
                            u8                     addr,
                            u16                    value,
                            BOOL                   report_errors)
{
    return fa_miim_cmd(vtss_state, PHY_CMD_WRITE, 1U, miim_controller, miim_addr, addr, &value,
                       report_errors);
}

vtss_rc vtss_cil_mmd_read(struct vtss_state_s   *vtss_state,
                          vtss_miim_controller_t miim_controller,
                          u8                     miim_addr,
                          u8                     mmd,
                          u16                    addr,
                          u16                   *value,
                          BOOL                   report_errors)
{

    VTSS_RC(fa_miim_cmd(vtss_state, PHY_CMD_ADDRESS, 0, miim_controller, miim_addr, mmd, &addr,
                        report_errors));
    if (fa_miim_cmd(vtss_state, PHY_CMD_READ, 0U, miim_controller, miim_addr, mmd, value, FALSE) !=
        VTSS_RC_OK) {
        if (report_errors) {
            VTSS_E("fa_mmd_read failed, miim_controller:%d miim_addr:%x, mmd:%x, addr:%x",
                   miim_controller, miim_addr, mmd, addr);
        }
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

/* MMD (MDIO Management Devices (10G)) read-inc */
vtss_rc vtss_cil_mmd_read_inc(struct vtss_state_s   *vtss_state,
                              vtss_miim_controller_t miim_controller,
                              u8                     miim_addr,
                              u8                     mmd,
                              u16                    addr,
                              u16                   *buf,
                              u8                     count,
                              BOOL                   report_errors)
{

    VTSS_RC(fa_miim_cmd(vtss_state, PHY_CMD_ADDRESS, 0, miim_controller, miim_addr, mmd, &addr,
                        report_errors));
    while (count > 1U) {
        VTSS_RC(fa_miim_cmd(vtss_state, PHY_CMD_READ_INC, 0, miim_controller, miim_addr, mmd, buf,
                            report_errors));
        buf++;
        count--;
    }
    VTSS_RC(fa_miim_cmd(vtss_state, PHY_CMD_READ, 0, miim_controller, miim_addr, mmd, buf,
                        report_errors));
    return VTSS_RC_OK;
}

/* MMD (MDIO Management Devices (10G)) write */
vtss_rc vtss_cil_mmd_write(struct vtss_state_s   *vtss_state,
                           vtss_miim_controller_t miim_controller,
                           u8                     miim_addr,
                           u8                     mmd,
                           u16                    addr,
                           u16                    data,
                           BOOL                   report_errors)
{
    VTSS_RC(fa_miim_cmd(vtss_state, PHY_CMD_ADDRESS, 0, miim_controller, miim_addr, mmd, &addr,
                        report_errors));
    return fa_miim_cmd(vtss_state, PHY_CMD_WRITE, 0U, miim_controller, miim_addr, mmd, &data,
                       report_errors);
}

#endif /* !VTSS_ARCH_LAIKA */

/* ================================================================= *
 *  KR related functions
 * ================================================================= */

vtss_rc vtss_cil_port_kr_ctle_adjust(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
    return fa_serdes_ctle_adjust(vtss_state, NULL, port_no, FALSE, NULL, NULL, NULL);
}

vtss_rc vtss_cil_port_kr_ctle_get(struct vtss_state_s    *vtss_state,
                                  const vtss_port_no_t    port_no,
                                  vtss_port_ctle_t *const ctle)
{
    return fa_serdes_ctle_adjust(vtss_state, NULL, port_no, TRUE, &ctle->vga, &ctle->eqr,
                                 &ctle->edc);
}

#define PORT_IS_KR_CAP(p)                                                                          \
    (VTSS_PORT_IS_2G5(VTSS_CHIP_PORT(p)) || VTSS_PORT_IS_5G(VTSS_CHIP_PORT(p))) ? FALSE : TRUE

#if defined(VTSS_FEATURE_PORT_KR_IRQ)

#define NP_NULL         (VTSS_BIT(0) | VTSS_BIT(13) | VTSS_BIT(14))
#define NP_TOGGLE       (VTSS_BIT(11))
#define NP_ACK2         (VTSS_BIT(12))
#define NP_MP           (VTSS_BIT(13))
#define NP_ACK          (VTSS_BIT(14))
#define NP_NP           (VTSS_BIT(15))
#define NP_RSFEC        (VTSS_BIT(8))
#define NP_RFEC         (VTSS_BIT(9))
#define AN_RATE         (0xF)
#define AN_XMIT_DISABLE (1 << 16)
#define CMPL_ACK        (1 << 13)
#define ANEG_KR_AN_GOOD (1 << 12)
#define ANEG_RATE_25G   7
#define ANEG_RATE_10G   9
static vtss_rc fa_serdes_set(vtss_state_t      *vtss_state,
                             vtss_port_no_t     port_no,
                             vtss_serdes_mode_t serdes_mode);

static vtss_rc fa_port_kr_speed_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)

{
    u32 tgt, sts, spd = 0;

    if (!vtss_state->port.kr_conf[port_no].aneg.enable) {
        return VTSS_RC_OK;
    }
    tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));

    if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_10G) {
        spd = KR_ANEG_RATE_10G;
    } else if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_25G) {
        REG_RD(VTSS_IP_KRANEG_AN_STS1(tgt), &sts);
        if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts) == KR_ANEG_RATE_25G_S) {
            spd = KR_ANEG_RATE_25G_S;
        } else {
            spd = KR_ANEG_RATE_25G;
        }
    } else if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_5G) {
        spd = KR_ANEG_RATE_5G;
    } else if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_2500M) {
        spd = KR_ANEG_RATE_2G5;
    } else if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_1G) {
        spd = KR_ANEG_RATE_1G;
    } else {
        VTSS_E("Could not set KR speed %d\n", vtss_state->port.conf[port_no].speed);
        return VTSS_RC_ERROR;
    }

    if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_25G) {
        // 25G PRBS values are defined in clause 92 (25G/100G)
        REG_WRM(VTSS_IP_KRANEG_TR_CFG0(tgt),
                VTSS_F_IP_KRANEG_TR_CFG0_PRBS_SEL(0) | VTSS_F_IP_KRANEG_TR_CFG0_PRBS_SEED(0x57e),
                VTSS_M_IP_KRANEG_TR_CFG0_PRBS_SEL | VTSS_M_IP_KRANEG_TR_CFG0_PRBS_SEED);
    } else if (vtss_state->port.conf[port_no].speed == VTSS_SPEED_10G) {
        // 10G PRBS values are defined in clause 72 (10G)
        int seed = VTSS_OS_RAND() % 1024; // 1024 = 2^10;
        REG_WRM(VTSS_IP_KRANEG_TR_CFG0(tgt),
                VTSS_F_IP_KRANEG_TR_CFG0_PRBS_SEL(4) | VTSS_F_IP_KRANEG_TR_CFG0_PRBS_SEED(seed),
                VTSS_M_IP_KRANEG_TR_CFG0_PRBS_SEL | VTSS_M_IP_KRANEG_TR_CFG0_PRBS_SEED);
    }

    REG_WRM(VTSS_IP_KRANEG_AN_CFG1(tgt), VTSS_F_IP_KRANEG_AN_CFG1_RATE(spd),
            VTSS_M_IP_KRANEG_AN_CFG1_RATE);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_coef_set(vtss_state_t                   *vtss_state,
                                  const vtss_port_no_t            port_no,
                                  const u16                       coef_in,
                                  vtss_kr_status_results_t *const sts_out)
{
    u16                      s = 0;
    vtss_kr_status_results_t r = {};

    if (vtss_state->port.current_speed[port_no] != VTSS_SPEED_10G &&
        vtss_state->port.current_speed[port_no] != VTSS_SPEED_25G) {
        VTSS_E("Speed not supported for KR\n");
        return VTSS_RC_ERROR;
    }

    if (coef_in & 0xf000) { /* INIT/PRESET */
        VTSS_RC(fa_kr_coef2status(vtss_state, port_no, (coef_in & 0xf000), &r));
        s = r.status;
    } else {
        if (coef_in & 0x3) { /* CM coefficient */
            VTSS_RC(fa_kr_coef2status(vtss_state, port_no, (coef_in & 0x3), &r));
            s |= r.status;
        }
        if (coef_in & 0xc) { /* C0 coefficient */
            VTSS_RC(fa_kr_coef2status(vtss_state, port_no, (coef_in & 0xc), &r));
            s |= r.status;
        }
        if (coef_in & 0x30) { /* CP coefficient */
            VTSS_RC(fa_kr_coef2status(vtss_state, port_no, (coef_in & 0x30), &r));
            s |= r.status;
        }
    }
    r.status = s;
    *sts_out = r;
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_frame_set(vtss_state_t                     *vtss_state,
                                   const vtss_port_no_t              port_no,
                                   const vtss_port_kr_frame_t *const frm)
{
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));

    if (frm->type == VTSS_COEFFICIENT_UPDATE_FRM) {
        REG_WR(VTSS_IP_KRANEG_LD_COEF_UPD(tgt), frm->data);
        REG_WRM(VTSS_IP_KRANEG_FW_MSG(tgt), VTSS_F_IP_KRANEG_FW_MSG_LDCOEF_VLD(1),
                VTSS_M_IP_KRANEG_FW_MSG_LDCOEF_VLD);
    } else {
        REG_WR(VTSS_IP_KRANEG_LD_STS_RPT(tgt), frm->data);
        REG_WRM(VTSS_IP_KRANEG_FW_MSG(tgt), VTSS_F_IP_KRANEG_FW_MSG_LDSTAT_VLD(1),
                VTSS_M_IP_KRANEG_FW_MSG_LDSTAT_VLD);
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_frame_get(vtss_state_t               *vtss_state,
                                   const vtss_port_no_t        port_no,
                                   vtss_port_kr_frame_t *const frm)
{
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no)), val;

    if (frm->type == VTSS_COEFFICIENT_UPDATE_FRM) {
        REG_RD(VTSS_IP_KRANEG_LP_COEF_UPD(tgt), &val);
    } else {
        REG_RD(VTSS_IP_KRANEG_LP_STS_RPT(tgt), &val);
    }

    frm->data = (u16)val;

    return VTSS_RC_OK;
}

static vtss_rc fa_np_set(vtss_state_t        *vtss_state,
                         const vtss_port_no_t port_no,
                         u32                  np0,
                         u32                  np1,
                         u32                  np2)
{
    u32 val;
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));
    REG_RD(VTSS_IP_KRANEG_LD_NP0(tgt), &val);

    if ((val & NP_TOGGLE) == 0) {
        np0 = np0 | NP_TOGGLE;
    } else {
        np0 &= ~NP_TOGGLE;
    }
    REG_WR(VTSS_IP_KRANEG_LD_NP0(tgt), np0);
    REG_WR(VTSS_IP_KRANEG_LD_NP1(tgt), np1);
    REG_WR(VTSS_IP_KRANEG_LD_NP2(tgt), np2);

    REG_WRM(VTSS_IP_KRANEG_FW_MSG(tgt), VTSS_F_IP_KRANEG_FW_MSG_NP_LOADED(1),
            VTSS_M_IP_KRANEG_FW_MSG_NP_LOADED);
    return VTSS_RC_OK;
}

static vtss_rc fa_np_rx(vtss_state_t        *vtss_state,
                        const vtss_port_no_t port_no,
                        u32                 *np0,
                        u32                 *np1,
                        u32                 *np2)
{
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));

    REG_RD(VTSS_IP_KRANEG_LD_NP0(tgt), np0);
    REG_RD(VTSS_IP_KRANEG_LD_NP1(tgt), np1);
    REG_RD(VTSS_IP_KRANEG_LD_NP2(tgt), np2);
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_eye_dim(vtss_state_t                 *vtss_state,
                                 const vtss_port_no_t          port_no,
                                 vtss_port_kr_eye_dim_t *const eye)
{

    eye->height = fa_eye_height_num(vtss_state, port_no, 3);
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_ber_cnt(vtss_state_t        *vtss_state,
                                 const vtss_port_no_t port_no,
                                 u16 *const           ber)
{
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));
    u32 val;
    REG_RD(VTSS_IP_KRANEG_TR_ERRCNT(tgt), &val);
    *ber = (u16)val;
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SD_25G)
static vtss_rc fa_port_kr_rsfec_radapt_set(vtss_state_t        *vtss_state,
                                           const vtss_port_no_t port_no,
                                           bool                 ena)
{
    u32 val, tgt = VTSS_TO_HIGH_DEV(VTSS_CHIP_PORT(port_no));

    REG_WR(VTSS_DEV10G_MAC_ENA_CFG(tgt), 0);

    REG_WRM(VTSS_DEV10G_PCS25G_RSFEC_CFG(tgt), VTSS_F_DEV10G_PCS25G_RSFEC_CFG_FEC91_RADAPT_ENA(ena),
            VTSS_M_DEV10G_PCS25G_RSFEC_CFG_FEC91_RADAPT_ENA);

    REG_RD(VTSS_DEV10G_DEV_STICKY(tgt), &val);
    if (VTSS_X_DEV10G_DEV_STICKY_TX_RADAPT_FIFO_UFLOW_STICKY(val) ||
        VTSS_X_DEV10G_DEV_STICKY_TX_RADAPT_FIFO_OFLOW_STICKY(val)) {
        REG_WRM(VTSS_DEV10G_USXGMII_TX_RADAPT_CFG(tgt),
                VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_FIFO_FLUSH(1),
                VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_FIFO_FLUSH);
    }

    REG_WR(VTSS_DEV10G_MAC_ENA_CFG(tgt),
           VTSS_M_DEV10G_MAC_ENA_CFG_RX_ENA | VTSS_M_DEV10G_MAC_ENA_CFG_TX_ENA);

    return VTSS_RC_OK;
}
#endif

vtss_rc vtss_cil_port_kr_fec_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    if (!PORT_IS_KR_CAP(port_no)) {
        VTSS_E("Not KR capable")
        return VTSS_RC_ERROR;
    }

    u32                 port = VTSS_CHIP_PORT(port_no);
    vtss_port_kr_fec_t *kr = &vtss_state->port.kr_fec[port_no];
    u32                 pcs = VTSS_TO_PCS_TGT(port);

    if (kr->r_fec && kr->rs_fec) {
        VTSS_E("Illegal FEC config");
        return VTSS_RC_ERROR;
    }

    // R-FEC: 10G/25G in 10G-mode
    REG_WRM(VTSS_PCS_10GBASE_R_KR_FEC_CFG(pcs),
            VTSS_F_PCS_10GBASE_R_KR_FEC_CFG_FEC_ENA(kr->r_fec) |
                VTSS_F_PCS_10GBASE_R_KR_FEC_CFG_TX_DATA_FLIP(kr->r_fec) |
                VTSS_F_PCS_10GBASE_R_KR_FEC_CFG_RX_DATA_FLIP(kr->r_fec),
            VTSS_M_PCS_10GBASE_R_KR_FEC_CFG_TX_DATA_FLIP |
                VTSS_M_PCS_10GBASE_R_KR_FEC_CFG_RX_DATA_FLIP |
                VTSS_M_PCS_10GBASE_R_KR_FEC_CFG_FEC_ENA);

    if (VTSS_PORT_IS_25G(port)) {
#if defined(VTSS_FEATURE_SD_25G)
        BOOL                 pcs_ena;
        u32                  rs_fec = vtss_to_rsfec(vtss_state, port);
        u32                  tgt = VTSS_TO_HIGH_DEV(port), val;
        vtss_port_kr_conf_t *kr_conf = &vtss_state->port.kr_conf[port_no];

        // 25G PCS must be disabled when enabling FEC
        REG_RD(VTSS_DEV10G_PCS25G_CFG(tgt), &val);
        pcs_ena = VTSS_X_DEV10G_PCS25G_CFG_PCS25G_ENA(val);

        if (pcs_ena) {
            REG_WRM_CLR(VTSS_DEV10G_PCS25G_CFG(tgt), VTSS_M_DEV10G_PCS25G_CFG_PCS25G_ENA);
        }

        // R-FEC: 25G in 25G mode
        REG_WRM(VTSS_DEV10G_PCS25G_FEC74_CFG(tgt),
                VTSS_F_DEV10G_PCS25G_FEC74_CFG_FEC74_ENA_RX(kr->r_fec) |
                    VTSS_F_DEV10G_PCS25G_FEC74_CFG_FEC74_ENA_TX(kr->r_fec),
                VTSS_M_DEV10G_PCS25G_FEC74_CFG_FEC74_ENA_RX |
                    VTSS_M_DEV10G_PCS25G_FEC74_CFG_FEC74_ENA_TX);

        // RS-FEC: 25G in 25G mode
        REG_WRM(VTSS_PCS25G_RSFEC_VENDOR_PCS_MODE(rs_fec),
                VTSS_F_PCS25G_RSFEC_VENDOR_PCS_MODE_HI_BER25(kr->rs_fec),
                VTSS_M_PCS25G_RSFEC_VENDOR_PCS_MODE_HI_BER25);

        REG_WRM(VTSS_DEV10G_PCS25G_RSFEC_CFG(tgt),
                VTSS_F_DEV10G_PCS25G_RSFEC_CFG_FEC91_ENA(kr->rs_fec),
                VTSS_M_DEV10G_PCS25G_RSFEC_CFG_FEC91_ENA);

        REG_WRM(VTSS_DEV10G_USXGMII_TX_RADAPT_CFG(tgt),
                VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_ADD_LVL(2) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_DROP_LVL(10) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_MIN_IFG(1) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_LF_GEN_DIS(1),
                VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_ADD_LVL |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_DROP_LVL |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_MIN_IFG |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_LF_GEN_DIS);

        // RS-FEC/RADAPT: If train, disable for now, enable later (MESA-723)
        fa_port_kr_rsfec_radapt_set(vtss_state, port_no, kr_conf->train.enable ? FALSE : TRUE);

        vtss_state->port.kr_store[port_no].rs_fec_cc = 0;
        vtss_state->port.kr_store[port_no].rs_fec_uc = 0;

        if (pcs_ena) {
            REG_WRM_SET(VTSS_DEV10G_PCS25G_CFG(tgt), VTSS_M_DEV10G_PCS25G_CFG_PCS25G_ENA);
        }
#endif
    }

    return VTSS_RC_OK;
}

/* Restart aneg if SM is stuck (UNG_FIREANT-91) */
static vtss_rc fa_kr_state_chk(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no)), val;

    REG_RD(VTSS_IP_KRANEG_AN_SM(tgt), &val);
    if (VTSS_X_IP_KRANEG_AN_SM_AN_SM(val) == 1) {
        if (vtss_state->port.kr_store[port_no].sm_dis) {
            REG_WRM(VTSS_IP_KRANEG_AN_CFG0(tgt), VTSS_F_IP_KRANEG_AN_CFG0_AN_RESTART(1),
                    VTSS_M_IP_KRANEG_AN_CFG0_AN_RESTART);
            vtss_state->port.kr_store[port_no].sm_dis = FALSE;
        } else {
            vtss_state->port.kr_store[port_no].sm_dis = TRUE;
        }
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_irq_get(vtss_state_t        *vtss_state,
                                 const vtss_port_no_t port_no,
                                 u32 *const           irq)
{
    if (!PORT_IS_KR_CAP(port_no)) {
        VTSS_E("Not KR capable")
        return VTSS_RC_ERROR;
    }
    u32                  tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));
    vtss_port_kr_conf_t *kr = &vtss_state->port.kr_conf[port_no];
    u32                  val;
    REG_RD(VTSS_IP_KRANEG_IRQ_VEC(tgt), &val);
    if (val > 0) {

        if (val & CMPL_ACK) {
            if (kr->aneg.next_page && vtss_state->port.kr_store[port_no].base_page) {
                REG_WRM(VTSS_IP_KRANEG_LD_ADV0(tgt), VTSS_BIT(15), VTSS_BIT(15));
                // Send first next page
                fa_np_set(vtss_state, port_no, 0xe805, 0x0040, 0xc100);
            }
            vtss_state->port.kr_store[port_no].base_page = FALSE;
            vtss_state->port.kr_store[port_no].compl_ack = TRUE;
        }

        if ((val & AN_RATE) > 0) {
            // Freeze link_break timer while speed config
            REG_WRM(VTSS_IP_KRANEG_TMR_HOLD(tgt), 0x100, 0x100);
        }

        if (val & AN_XMIT_DISABLE) {
            vtss_state->port.kr_store[port_no].compl_ack = FALSE;
            vtss_state->port.kr_store[port_no].base_page = TRUE;
        }

        vtss_port_kr_temp_storage_t *s = &vtss_state->port.kr_store[port_no];
        s->pcs_errors = 0;
#if defined(VTSS_FEATURE_SD_25G)
        if ((val & ANEG_KR_AN_GOOD) && vtss_state->port.current_speed[port_no] == VTSS_SPEED_25G &&
            vtss_state->port.kr_fec[port_no].rs_fec) {
            // The errored block count is cleared on read, so the second read only counts new errors
            u32 sts, rs_fec = vtss_to_rsfec(vtss_state, VTSS_CHIP_PORT(port_no));
            REG_RD(VTSS_PCS25G_RSFEC_BASER_STATUS2(rs_fec), &sts);
            REG_RD(VTSS_PCS25G_RSFEC_BASER_STATUS2(rs_fec), &sts);
            s->pcs_errors = VTSS_X_PCS25G_RSFEC_BASER_STATUS2_ERRORED_CNT(sts);
        }
#endif

        // Clear the IRQs
        REG_WR(VTSS_IP_KRANEG_IRQ_VEC(tgt), val);
    }
    *irq = val;

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_irq_activity(vtss_state_t *vtss_state, u32 *const irq_mask)
{
#if defined(VTSS_ARCH_SPARX5)
    REG_RD(VTSS_CPU_KR10G_INTR_RAW, irq_mask);
#else
    for (u32 p = VTSS_PORT_NO_START; p < vtss_state->port_count; p++) {
        if (!PORT_IS_KR_CAP(p)) {
            continue;
        }
        vtss_port_kr_conf_t *kr = &vtss_state->port.kr_conf[p];
        u32                  val, tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(p));
        if (!kr->aneg.enable) {
            continue;
        }
        REG_RD(VTSS_IP_KRANEG_IRQ_VEC(tgt), &val);
        if (val > 0) {
            *irq_mask |= (u32)(1 << VTSS_CHIP_PORT(p));
        }
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_event_enable(vtss_state_t        *vtss_state,
                                      const vtss_port_no_t port_no,
                                      BOOL                 enable)
{
    if (!PORT_IS_KR_CAP(port_no)) {
        VTSS_E("Not KR capable")
        return VTSS_RC_ERROR;
    }
    u32 mask = enable ? 0xFFFFFFFF : 0;
    u32 tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));
    REG_WR(VTSS_IP_KRANEG_IRQ_MASK(tgt), mask);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_status(vtss_state_t                *vtss_state,
                                const vtss_port_no_t         port_no,
                                vtss_port_kr_status_t *const status)
{
    u32                   sts0, sts1, tr;
    u16                   val1, val2, val3;
    u32                   tgt, pcs;
    BOOL                  spd10g = vtss_state->port.conf[port_no].speed == VTSS_SPEED_10G;
    vtss_port_kr_state_t *krs = &vtss_state->port.train_state[port_no];
    vtss_port_kr_conf_t  *kr = &vtss_state->port.kr_conf[port_no];
    BOOL                  spd25g = vtss_state->port.conf[port_no].speed == VTSS_SPEED_25G;
    u32                   port = VTSS_CHIP_PORT(port_no), reg;

    if (!PORT_IS_KR_CAP(port_no)) {
        VTSS_E("Not KR capable")
        return VTSS_RC_ERROR;
    }

    pcs = VTSS_TO_PCS_TGT(VTSS_CHIP_PORT(port_no));
    tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));

    REG_RD(VTSS_IP_KRANEG_AN_STS0(tgt), &sts0);
    REG_RD(VTSS_IP_KRANEG_AN_STS1(tgt), &sts1);
    status->aneg.complete = VTSS_X_IP_KRANEG_AN_STS0_AN_COMPLETE(sts0);

    if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) > 0) {
        if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) == KR_ANEG_RATE_25G ||
            VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) == KR_ANEG_RATE_25G_S) {
            status->aneg.speed_req = VTSS_SPEED_25G;
        } else if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) == KR_ANEG_RATE_10G) {
            status->aneg.speed_req = VTSS_SPEED_10G;
        } else if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) == KR_ANEG_RATE_5G) {
            status->aneg.speed_req = VTSS_SPEED_5G;
        } else if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) == KR_ANEG_RATE_2G5) {
            status->aneg.speed_req = VTSS_SPEED_2500M;
        } else if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(sts1) == KR_ANEG_RATE_1G) {
            status->aneg.speed_req = VTSS_SPEED_1G;
        } else {
            status->aneg.speed_req = VTSS_SPEED_UNDEFINED;
        }
    }

    VTSS_RC(fa_port_kr_tap_get(vtss_state, port_no, &val1, &val2, &val3));
    status->train.cp_ob_tap_result = (u8)val1;
    status->train.cm_ob_tap_result = (u8)val2;
    status->train.c0_ob_tap_result = (u8)val3;
    status->train.complete = krs->current_state == VTSS_TR_SEND_DATA;

    REG_RD(VTSS_IP_KRANEG_TR_FRSENT(tgt), &tr);
    status->train.frame_sent = tr;

    // LP base and NP pages (for debug)
    REG_RD(VTSS_IP_KRANEG_AN_SM(tgt), &tr);
    status->aneg.sm = VTSS_X_IP_KRANEG_AN_SM_AN_SM(tr);
    REG_RD(VTSS_IP_KRANEG_LP_BP0(tgt), &tr);
    status->aneg.lp_bp0 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_BP1(tgt), &tr);
    status->aneg.lp_bp1 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_BP2(tgt), &tr);
    status->aneg.lp_bp2 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_NP0(tgt), &tr);
    status->aneg.lp_np0 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_NP1(tgt), &tr);
    status->aneg.lp_np1 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_NP2(tgt), &tr);
    status->aneg.lp_np2 = tr;

    // Base page FEC
    REG_RD(VTSS_IP_KRANEG_BP_ETH_STS(tgt), &tr);
    status->aneg.r_fec_enable = VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_R_FEC(tr);
    status->aneg.rs_fec_enable = VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_RS_FEC(tr);

    // Next Page FEC
    if (status->aneg.speed_req == VTSS_SPEED_25G) {
        if ((status->aneg.lp_np2 & NP_RSFEC && (kr->aneg.rs_fec_req))) {
            status->aneg.rs_fec_enable = TRUE;
            status->aneg.r_fec_enable = FALSE;
        } else if ((status->aneg.lp_np2 & NP_RFEC && (kr->aneg.r_fec_req))) {
            status->aneg.r_fec_enable = TRUE;
            status->aneg.rs_fec_enable = FALSE;
        }
    }

    // Change the FEC ?
    if ((vtss_state->port.kr_fec[port_no].r_fec != status->aneg.r_fec_enable) ||
        (vtss_state->port.kr_fec[port_no].rs_fec != status->aneg.rs_fec_enable)) {
        status->aneg.request_fec_change = TRUE;
    } else {
        status->aneg.request_fec_change = FALSE;
    }

    // Copy actual FEC config into current FEC status
    status->fec.r_fec_enable = vtss_state->port.kr_fec[port_no].r_fec;
    status->fec.rs_fec_enable = vtss_state->port.kr_fec[port_no].rs_fec;

    if (spd10g) {
        REG_RD(VTSS_PCS_10GBASE_R_KR_FEC_CORRECTED(pcs), &tr);
        status->fec.corrected_block_cnt = tr;
        REG_RD(VTSS_PCS_10GBASE_R_KR_FEC_UNCORRECTED(pcs), &tr);
        status->fec.uncorrected_block_cnt = tr;
    }

    if (spd25g) {
#if defined(VTSS_FEATURE_SD_25G)
        u32 *rs_fec_cc = &vtss_state->port.kr_store[port_no].rs_fec_cc;
        u32 *rs_fec_uc = &vtss_state->port.kr_store[port_no].rs_fec_uc;

        if (status->fec.r_fec_enable) {
            u32 dev_tgt = VTSS_TO_HIGH_DEV(port);
            REG_RD(VTSS_DEV10G_PCS25G_FEC74_CERR_CNT(dev_tgt), &reg);
            status->fec.corrected_block_cnt = reg;
            REG_RD(VTSS_DEV10G_PCS25G_FEC74_NCERR_CNT(dev_tgt), &reg);
            status->fec.uncorrected_block_cnt = reg;
        } else {
            u32 reg2, rs_fec = vtss_to_rsfec(vtss_state, port);
            REG_RD(VTSS_PCS25G_RSFEC_RS_FEC_CCW_LO(rs_fec), &reg);
            REG_RD(VTSS_PCS25G_RSFEC_RS_FEC_CCW_HI(rs_fec),
                   &reg2); // Clear on read
            *rs_fec_cc += (reg2 << 16) | reg;
            status->fec.corrected_block_cnt = *rs_fec_cc;
            REG_RD(VTSS_PCS25G_RSFEC_RS_FEC_NCCW_LO(rs_fec), &reg);
            REG_RD(VTSS_PCS25G_RSFEC_RS_FEC_NCCW_HI(rs_fec),
                   &reg2); // Clear on read
            *rs_fec_uc += (reg2 << 16) | reg;
            status->fec.uncorrected_block_cnt = *rs_fec_uc;
        }
#endif
    }

    // Debug
    REG_RD(VTSS_IP_KRANEG_AN_SM(tgt), &tr);
    status->aneg.sm = VTSS_X_IP_KRANEG_AN_SM_AN_SM(tr);
    REG_RD(VTSS_IP_KRANEG_LP_BP0(tgt), &tr);
    status->aneg.lp_bp0 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_BP1(tgt), &tr);
    status->aneg.lp_bp1 = tr;
    REG_RD(VTSS_IP_KRANEG_LP_BP2(tgt), &tr);
    status->aneg.lp_bp2 = tr;

    REG_RD(VTSS_IP_KRANEG_AN_HIST(tgt), &tr);
    status->aneg.hist = VTSS_X_IP_KRANEG_AN_HIST_AN_SM_HIST(tr);
    // Clear aneg history
    if (status->aneg.sm == 1) {
        REG_WRM(VTSS_IP_KRANEG_AN_CFG1(tgt), VTSS_F_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR(1),
                VTSS_M_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR);

        REG_WRM(VTSS_IP_KRANEG_AN_CFG1(tgt), VTSS_F_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR(0),
                VTSS_M_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR);
    }

    if (spd25g) {
        u32 tgt = vtss_fa_dev_tgt(vtss_state, port_no);
        REG_RD(VTSS_DEV10G_PCS25G_STATUS(tgt), &reg);
        if (status->fec.rs_fec_enable) {
            status->aneg.block_lock = VTSS_X_DEV10G_PCS25G_STATUS_ALIGN_DONE(reg);
        } else {
            status->aneg.block_lock = VTSS_X_DEV10G_PCS25G_STATUS_BLOCK_LOCK(reg);
        }
    } else {
        REG_RD(VTSS_PCS_10GBASE_R_PCS_STATUS(VTSS_TO_PCS_TGT(port)), &reg);
        status->aneg.block_lock = reg == 8 ? 1 : 0;
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_conf_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    if (!PORT_IS_KR_CAP(port_no)) {
        VTSS_E("Not KR capable")
        return VTSS_RC_ERROR;
    }
    vtss_port_kr_conf_t *kr = &vtss_state->port.kr_conf[port_no];
    u32                  abil = 0;
    u32                  tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));
    u32                  indx = vtss_fa_sd_lane_indx(vtss_state, port_no);
    vtss_serdes_mode_t   mode = vtss_state->port.sd28_mode[indx];

    // Reset the serdes
    if (mode != VTSS_SERDES_MODE_DISABLE) {
        VTSS_RC(fa_serdes_set(vtss_state, port_no, mode));
    }

    // Reset aneg, training and IRQs
    REG_WRM(VTSS_IP_KRANEG_AN_CFG0(tgt), VTSS_F_IP_KRANEG_AN_CFG0_AN_ENABLE(0),
            VTSS_M_IP_KRANEG_AN_CFG0_AN_ENABLE);

    REG_WR(VTSS_IP_KRANEG_IRQ_MASK(tgt), kr->aneg.enable ? 0xFFFFFFFF : 0);
    REG_WR(VTSS_IP_KRANEG_IRQ_VEC(tgt), 0xFFFFFFFF);

    REG_WRM(VTSS_IP_KRANEG_KR_PMD_STS(tgt), VTSS_F_IP_KRANEG_KR_PMD_STS_STPROT(0),
            VTSS_M_IP_KRANEG_KR_PMD_STS_STPROT);

    REG_WRM(VTSS_IP_KRANEG_KR_PMD_CTRL(tgt), VTSS_F_IP_KRANEG_KR_PMD_CTRL_TR_ENABLE(0),
            VTSS_M_IP_KRANEG_KR_PMD_CTRL_TR_ENABLE);

    /* AN Selector */
    REG_WR(VTSS_IP_KRANEG_LD_ADV0(tgt), VTSS_F_IP_KRANEG_LD_ADV0_ADV0(kr->aneg.enable));

    if (kr->aneg.enable) {
        /* Reg LD_ADV1.
           AN Technology aneg field bit
           LD_ADV1 bit 5  = 1000Base-KX,
           LD_ADV1 bit 7  = 10GBase-KR
           LD_ADV1 bit 14 = 25GBase-KR-S
           LD_ADV1 bit 15 = 25GBase-KR */
        abil = kr->aneg.adv_1g ? VTSS_BIT(5) : 0;
        abil |= kr->aneg.adv_10g ? VTSS_BIT(7) : 0;
        abil |= kr->aneg.adv_25g ? VTSS_BIT(14) : 0;
        abil |= kr->aneg.adv_25g ? VTSS_BIT(15) : 0;
        REG_WRM(VTSS_IP_KRANEG_LD_ADV1(tgt), abil,
                VTSS_BIT(5) | VTSS_BIT(7) | VTSS_BIT(14) | VTSS_BIT(15));

        /* AN Technology aneg field bit
           LD_ADV2 bit 0 = 2.5G-KX,
           LD_ADV2 bit 1 = 5G-KR */
        abil = kr->aneg.adv_2g5 ? VTSS_BIT(0) : 0;
        abil |= kr->aneg.adv_5g ? VTSS_BIT(1) : 0;
        REG_WRM(VTSS_IP_KRANEG_LD_ADV2(tgt), abil, VTSS_BIT(0) | VTSS_BIT(1));

        /* AN FEC aneg field
           LD_ADV2 bit 14/F0 = fec ability
           LD_ADV2 bit 15/F1 = R-FEC requested */
        abil = VTSS_BIT(14); // FEC support
        if (VTSS_PORT_IS_25G(VTSS_CHIP_PORT(port_no)) &&
            (kr->aneg.r_fec_req || kr->aneg.rs_fec_req)) {
            /* LD_ADV2 bit 12/F2 = RS-FEC requested      */
            /* LD_ADV2 bit 13/F3 = Base-R FEC requested, */
            abil |= kr->aneg.rs_fec_req ? VTSS_BIT(12) : 0; // F2
            abil |= kr->aneg.r_fec_req ? VTSS_BIT(13) : 0;  // F3
            abil |= VTSS_BIT(15);                           // FEC requested
        } else if (kr->aneg.r_fec_req) {
            abil |= VTSS_BIT(13); // F3
            abil |= VTSS_BIT(15); // FEC requested
        }
        REG_WRM(VTSS_IP_KRANEG_LD_ADV2(tgt), abil,
                VTSS_BIT(12) | VTSS_BIT(13) | VTSS_BIT(14) | VTSS_BIT(15));
    }

    // Enable/disable training
    REG_WRM(VTSS_IP_KRANEG_AN_CFG1(tgt), VTSS_F_IP_KRANEG_AN_CFG1_TR_DISABLE(!kr->train.enable),
            VTSS_M_IP_KRANEG_AN_CFG1_TR_DISABLE);

    // Clear aneg history
    REG_WRM(VTSS_IP_KRANEG_AN_CFG1(tgt), VTSS_F_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR(1),
            VTSS_M_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR);

    REG_WRM(VTSS_IP_KRANEG_AN_CFG1(tgt), VTSS_F_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR(0),
            VTSS_M_IP_KRANEG_AN_CFG1_AN_SM_HIST_CLR);

    // Disable Auto-neg
    REG_WRM(VTSS_IP_KRANEG_AN_CFG0(tgt), VTSS_F_IP_KRANEG_AN_CFG0_AN_ENABLE(0),
            VTSS_M_IP_KRANEG_AN_CFG0_AN_ENABLE);

    if (kr->aneg.enable) {
        REG_WRM(VTSS_IP_KRANEG_AN_CFG0(tgt), VTSS_F_IP_KRANEG_AN_CFG0_AN_ENABLE(1),
                VTSS_M_IP_KRANEG_AN_CFG0_AN_ENABLE);
        // Restart Auto-neg
        REG_WRM(VTSS_IP_KRANEG_AN_CFG0(tgt), VTSS_F_IP_KRANEG_AN_CFG0_AN_RESTART(1),
                VTSS_M_IP_KRANEG_AN_CFG0_AN_RESTART);
    }
    // Number of frames for BER calculation
    REG_WRM(VTSS_IP_KRANEG_FRCNT_BER(tgt), VTSS_F_IP_KRANEG_FRCNT_BER_FRCNT_BER(100),
            VTSS_M_IP_KRANEG_FRCNT_BER_FRCNT_BER);

    // Disable / Enable training
    REG_WRM(VTSS_IP_KRANEG_KR_PMD_CTRL(tgt),
            VTSS_F_IP_KRANEG_KR_PMD_CTRL_TR_ENABLE(kr->train.enable),
            VTSS_M_IP_KRANEG_KR_PMD_CTRL_TR_ENABLE);

    REG_WRM(VTSS_IP_KRANEG_KR_PMD_STS(tgt), VTSS_F_IP_KRANEG_KR_PMD_STS_TR_FAIL(0),
            VTSS_M_IP_KRANEG_KR_PMD_STS_TR_FAIL);

    // Freeze page detect timer
    REG_WRM(VTSS_IP_KRANEG_TMR_HOLD(tgt), kr->aneg.no_pd ? 0x10 : 0, 0x10);

    // Generic timer 0
    REG_WR(VTSS_IP_KRANEG_GEN0_TMR(tgt), 0x04a817c8); // 500 ms

    if (kr->train.enable) {
        // Link PASS inihibit timer (LP_TMR) in AN_GOOD_CHECK: 10ms
        // Link FAIL inihibit timer (LF_TMR) in AN_GOOD_CHECK: 50ms (default)
        REG_WR(VTSS_IP_KRANEG_LP_TMR(tgt), 1562500); // 10 ms
    } else {
        // Link pass inihibit timer (in AN_GOOD_CHECK)
        REG_WR(VTSS_IP_KRANEG_LP_TMR(tgt), 1562500 * 3); // 3 * 10ms
#if defined(VTSS_ARCH_LAN969X)
        // FA: LFLONG_TMR (default 50ms) is enough)
        // Link fail inihibit timer (in AN_GOOD_CHECK)
        REG_WR(VTSS_IP_KRANEG_LF_TMR(tgt), 4101049 * 3); // 3 * 50ms
#endif
    }

    // Store the cuurnet TxEq values
    vtss_port_kr_temp_storage_t *st = &vtss_state->port.kr_store[port_no];
    VTSS_RC(fa_port_kr_tap_get(vtss_state, port_no, &st->tap_dly, &st->tap_adv, &st->amplitude));

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_kr_fw_req(vtss_state_t                *vtss_state,
                                const vtss_port_no_t         port_no,
                                vtss_port_kr_fw_req_t *const fw_req)

{
    u32                  tgt = vtss_to_sd10g_kr(vtss_state, VTSS_CHIP_PORT(port_no));
    vtss_port_kr_conf_t *kr = &vtss_state->port.kr_conf[port_no];

    if (fw_req->transmit_disable && (fw_req->stop_training || fw_req->start_training)) {
        u32 indx = vtss_fa_sd_lane_indx(vtss_state, port_no);
        /* Training is interruptet, restart serdes and kr blocks */
        vtss_state->port.kr_conf[port_no].aneg.enable = FALSE;
        vtss_state->port.kr_conf[port_no].train.enable = FALSE;
        vtss_cil_port_kr_conf_set(vtss_state, port_no);
        VTSS_RC(fa_serdes_set(vtss_state, port_no, vtss_state->port.sd28_mode[indx]));
        vtss_state->port.kr_conf[port_no].aneg.enable = TRUE;
        vtss_state->port.kr_conf[port_no].train.enable = TRUE;
        vtss_cil_port_kr_conf_set(vtss_state, port_no);
        return VTSS_RC_OK;
    }

    if (fw_req->wt_start) {
        if (vtss_state->port.current_speed[port_no] == VTSS_SPEED_25G) {
            REG_WR(VTSS_IP_KRANEG_WT_TMR(tgt), 5312); /* 200 frames @ 25G */
        } else {
            REG_WR(VTSS_IP_KRANEG_WT_TMR(tgt), 13280); /* 200 frames @ 10G */
        }
    }

    if (fw_req->ber_enable || fw_req->mw_start || fw_req->wt_start || fw_req->gen0_tmr_start ||
        fw_req->gen1_tmr_start) {
        REG_WRM(VTSS_IP_KRANEG_FW_REQ(tgt),
                VTSS_F_IP_KRANEG_FW_REQ_BER_EN(fw_req->ber_enable) |
                    VTSS_F_IP_KRANEG_FW_REQ_MW_START(fw_req->mw_start) |
                    VTSS_F_IP_KRANEG_FW_REQ_WT_START(fw_req->wt_start) |
                    VTSS_F_IP_KRANEG_FW_REQ_GEN0_TMR_START(fw_req->gen0_tmr_start) |
                    VTSS_F_IP_KRANEG_FW_REQ_GEN1_TMR_START(fw_req->gen1_tmr_start),
                VTSS_M_IP_KRANEG_FW_REQ_BER_EN | VTSS_M_IP_KRANEG_FW_REQ_MW_START |
                    VTSS_M_IP_KRANEG_FW_REQ_WT_START | VTSS_M_IP_KRANEG_FW_REQ_GEN0_TMR_START |
                    VTSS_M_IP_KRANEG_FW_REQ_GEN1_TMR_START);
    }

    if (fw_req->rate_done || fw_req->tr_done) {
        REG_WRM(VTSS_IP_KRANEG_FW_MSG(tgt),
                VTSS_F_IP_KRANEG_FW_MSG_RATE_DONE(fw_req->rate_done) |
                    VTSS_F_IP_KRANEG_FW_MSG_TR_DONE(fw_req->tr_done),
                VTSS_M_IP_KRANEG_FW_MSG_RATE_DONE | VTSS_M_IP_KRANEG_FW_MSG_TR_DONE);

        if (fw_req->rate_done) {
            // Release link_break timer after speed config
            REG_WRM(VTSS_IP_KRANEG_TMR_HOLD(tgt), 0, 0x100);
        }
    }

    if (fw_req->start_training) {
        // Change to 64 bit KR mode while training is done by the application
        // through Rate Sel IRQ
        REG_WRM(VTSS_IP_KRANEG_KR_PMD_STS(tgt), VTSS_F_IP_KRANEG_KR_PMD_STS_STPROT(1),
                VTSS_M_IP_KRANEG_KR_PMD_STS_STPROT);
    }

    if (fw_req->stop_training) {
        u32 pcs = vtss_fa_dev_tgt(vtss_state, port_no);

        if (vtss_state->port.current_speed[port_no] == VTSS_SPEED_25G) {
            // Make sure that link is down when AN_GOOD_CHECK is entered by
            // disabling the PCS. This will force LP to obey 73.10.2
            // link_fail_inhibit_timer which gives us time to change to 40bit mode
            REG_WRM_CLR(VTSS_DEV10G_PCS25G_CFG(pcs), VTSS_M_DEV10G_PCS25G_CFG_PCS25G_ENA);
            if (kr->train.pcs_flap) {
                VTSS_MSLEEP(5);
            }
        }

        REG_WRM(VTSS_IP_KRANEG_KR_PMD_STS(tgt), VTSS_F_IP_KRANEG_KR_PMD_STS_STPROT(0),
                VTSS_M_IP_KRANEG_KR_PMD_STS_STPROT);

        if (vtss_state->port.current_speed[port_no] == VTSS_SPEED_25G) {
#if defined(VTSS_FEATURE_SD_25G)
            // Change back to 25G 40bit data mode
            VTSS_RC(fa_serdes_40b_mode(vtss_state, port_no));

            VTSS_RC(fa_port_kr_rsfec_radapt_set(vtss_state, port_no,
                                                vtss_state->port.kr_fec[port_no].rs_fec));

            REG_WRM_SET(VTSS_DEV10G_PCS25G_CFG(pcs), VTSS_M_DEV10G_PCS25G_CFG_PCS25G_ENA);
#endif
        }
    }

    if (fw_req->training_failure) {
        REG_WRM(VTSS_IP_KRANEG_KR_PMD_STS(tgt),
                VTSS_F_IP_KRANEG_KR_PMD_STS_STPROT(0) | VTSS_F_IP_KRANEG_KR_PMD_STS_TR_FAIL(1),
                VTSS_M_IP_KRANEG_KR_PMD_STS_STPROT | VTSS_M_IP_KRANEG_KR_PMD_STS_TR_FAIL);
    }

    if (fw_req->aneg_disable) {
        REG_WRM(VTSS_IP_KRANEG_AN_CFG0(tgt), VTSS_F_IP_KRANEG_AN_CFG0_AN_ENABLE(0),
                VTSS_M_IP_KRANEG_AN_CFG0_AN_ENABLE);
    }

    if (fw_req->next_page) {
        u32                  np0, np1, np2, fec;
        vtss_port_kr_conf_t *kr = &vtss_state->port.kr_conf[port_no];

        // 1. Send NP with message code 5 (OUI of the 25G/50G Ethernet
        // Consortium)
        // 2. Send NP with message code 3 (Capabilities)
        fa_np_rx(vtss_state, port_no, &np0, &np1, &np2);
        if ((np0 & 0xf) == 0 && (np0 & 0xf) != 5) {
            fa_np_set(vtss_state, port_no, 0xe805, 0x0353, 0x04df); /* msg code #5 + OUI (DS1217) */
        } else {
            if (kr->aneg.rs_fec_req) {
                fec = VTSS_BIT(8) | VTSS_BIT(9); /* RFEC | RSFEC */
            } else if (kr->aneg.r_fec_req) {
                fec = VTSS_BIT(8); /* RFEC */
            } else {
                fec = 0; /* No FECx */
            }
            fa_np_set(vtss_state, port_no, 0x4203, 0x0030, fec); /* 25G-KR/25G-CR/FEC cap. */
        }
    }

    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_PORT_KR_IRQ */

/* ================================================================= *
 *  Switch port functions
 * ================================================================= */

vtss_rc vtss_cil_port_conf_get(struct vtss_state_s    *vtss_state,
                               const vtss_port_no_t    port_no,
                               vtss_port_conf_t *const conf)
{
    return VTSS_RC_OK;
}

/* #define QLIM_WM(fraction) \ */
/*     ((RT_BUFFER_MEMORY/FA_BUFFER_CELL_SZ-100) * fraction / 100) */

static vtss_rc fa_port_buf_qlim_set(vtss_state_t *vtss_state)
{
    u32 res, dp, prio;

    // QLIM WM setup from MOT 15/8/2019:
    // Set legacy share levels to max for src_mem and src_ref
    for (res = 0U; res < 2U; res++) {
        for (prio = 0U; prio < 8U; prio++) {
            REG_WR(VTSS_QRES_RES_CFG(prio + RT_RES_CFG_MAX_PRIO_IDX + res * 1024U),
                   VTSS_M_QRES_RES_CFG_WM_HIGH);
        }
        for (dp = 0U; dp < 4U; dp++) {
            REG_WR(VTSS_QRES_RES_CFG(dp + RT_RES_CFG_MAX_COLOUR_IDX + res * 1024U),
                   VTSS_M_QRES_RES_CFG_WM_HIGH);
        }
    }

#if defined(VTSS_FEATURE_QOS_OT)
    if (!vtss_state->vtss_features[FEATURE_QOS_OT])
#endif
    {
        // Apply 100% to share 0
        if (fa_share_config(vtss_state, 0U, 100U) != VTSS_RC_OK) {
            VTSS_E("Could not setup WMs");
        }
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_debug_wm_qlim(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info)
{
    u32 value, val1, val2, q, shr_id, qinf, srcport, dstport, prio, port_no, ports[100] = {0U},
                                                                             killed, qsz;
    // FA_CORE_QUEUE_CNT = 40460; // 70 ports * 8 prio * 72 scheduling elements
    // + 2 * 70 (superprio)

    pr("\nQueue limitation check/status\n");
    pr("----------------------------\n");

    for (shr_id = 0U; shr_id < 1U; shr_id++) {
        pr("\nCurrent consumption tracked (share %d):\n", shr_id);
        REG_RD(VTSS_XQS_QLIMIT_SHR_FILL_STAT(shr_id), &value);
        pr("Current fill level...................: %5u (%d bytes)\n", value,
           value * FA_BUFFER_CELL_SZ);
        REG_RD(VTSS_XQS_QLIMIT_CONG_CNT_STAT(shr_id), &value);
        pr("Current congested SE count...........: %5u\n\n", value);
        pr("\nMaximum consumption tracked (share %d):\n", shr_id);
        REG_RD(VTSS_XQS_QLIMIT_SHR_FILL_MAX_STAT(shr_id), &value);
        pr("Highest fill level...................: %5u (%d bytes)\n", value,
           value * FA_BUFFER_CELL_SZ);
        REG_RD(VTSS_XQS_QLIMIT_CONG_CNT_MAX_STAT(shr_id), &value);
        pr("Highest congested SE count...........: %5u\n\n", value);

        REG_WR(VTSS_XQS_QLIMIT_SHR_FILL_MAX_STAT(shr_id), 0);
        REG_WR(VTSS_XQS_QLIMIT_CONG_CNT_MAX_STAT(shr_id), 0);
    }

    pr("                    %5u        %5u\n", 0, 1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_TOP_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_TOP_CFG(1), &val2);
    pr("QLIMIT_SHR_TOP      %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_ATOP_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_ATOP_CFG(1), &val2);
    pr("QLIMIT_SHR_ATOP     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_CTOP_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_CTOP_CFG(1), &val2);
    pr("QLIMIT_SHR_CTOP     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_QLIM_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_QLIM_CFG(1), &val2);
    pr("QLIMIT_SHR_QLIM     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_QDIV_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_QDIV_CFG(1), &val2);
    pr("QLIMIT_SHR_QDIV     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_QUE_CONG_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_QUE_CONG_CFG(1), &val2);
    pr("QLIMIT_QUE_CONG     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SE_CONG_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SE_CONG_CFG(1), &val2);
    pr("QLIMIT_SE_CONG      %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_QDIVMAX_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_QDIVMAX_CFG(1), &val2);
    pr("QLIMIT_SHR_QDIVMAX  %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SE_EIR_CFG(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SE_EIR_CFG(1), &val2);
    pr("QLIMIT_SE_EIR       %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_CONG_CNT_STAT(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_CONG_CNT_STAT(1), &val2);
    pr("QLIMIT_CONG_CNT     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_FILL_STAT(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_FILL_STAT(1), &val2);
    pr("QLIMIT_SHR_FILL     %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_WM_STAT(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_WM_STAT(1), &val2);
    pr("QLIMIT_SHR_WM       %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_CONG_CNT_MAX_STAT(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_CONG_CNT_MAX_STAT(1), &val2);
    pr("QLIMIT_CONG_CNT_MAX %5u        %5u\n", val1, val2);
    REG_RD(VTSS_XQS_QLIMIT_SHR_FILL_MAX_STAT(0), &val1);
    REG_RD(VTSS_XQS_QLIMIT_SHR_FILL_MAX_STAT(1), &val2);
    pr("QLIMIT_SHR_FILL_MAX %5u        %5u\n", val1, val2);

    for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
        ports[VTSS_CHIP_PORT(port_no)] = 1U;
    }
    for (port_no = RT_CHIP_PORT_CPU; port_no < RT_CHIP_PORTS_ALL; port_no++) {
        ports[port_no] = 1U;
    }

    pr("\nQueues hit by queue limitation:\n");
    for (q = 0U; q < RT_CORE_QUEUE_CNT; q++) {
#if defined(VTSS_ARCH_SPARX5)
        if (q < 0x8c00U) { // 70 * 512
            // Src < 64
            srcport = q & 0x3FU;
            prio = (q >> 6U) & 0x7U;
            dstport = q >> 9U;
        } else {
            // Src > 63
            srcport = (q & 0x7U) + 64U;
            prio = (q >> 3U) & 0x7U;
            dstport = (q - 0x8c00U) >> 6U;
        }
#else
        srcport = q % 32U;
        prio = (q / 32U) % 8U;
        dstport = (q / 256U);
#endif
        if (ports[srcport] == 0U || ports[dstport] == 0U) {
            continue;
        }
        REG_WR(VTSS_XQS_MAP_CFG_CFG, q);
        REG_RD(VTSS_XQS_QUEUE_SIZE(0), &qinf);
        killed = VTSS_X_XQS_QUEUE_SIZE_QUEUE_KILLED(qinf);
        qsz = VTSS_X_XQS_QUEUE_SIZE_QUEUE_SIZE(qinf);

        if (killed > 0U || qsz > 0U) {
            pr("Qu indx:%5d Src-chip-port:%2d Dst-chip-port:%2d prio:%d. Killed:%1u CurSize:%5u (%d bytes)\n",
               q, srcport, dstport, prio, killed, qsz, qsz * FA_BUFFER_CELL_SZ);
            REG_WR(VTSS_XQS_QUEUE_SIZE(0), 0);
        }
    }

    return VTSS_RC_OK;
}

/* Source: ffl_sqs.tcl in verification */
static u32 port_fwd_urg(vtss_state_t *vtss_state, vtss_port_speed_t speed)
{
    u32 clk_period_ps = vtss_fa_clk_period(vtss_state->init_conf.core_clock.freq);
    u32 urg = 672000U;

    switch (speed) {
    case VTSS_SPEED_10M:
    case VTSS_SPEED_100M:
    case VTSS_SPEED_1G:    urg = 672000U; break;
    case VTSS_SPEED_2500M: urg = 270000U; break;
    case VTSS_SPEED_5G:    urg = 135000U; break;
    case VTSS_SPEED_10G:   urg = 67200U; break;
    case VTSS_SPEED_25G:   urg = 27000U; break;
    default:               VTSS_E("Speed not supported"); break;
    }
    return urg / clk_period_ps - 1U;
}

static BOOL fa_vrfy_spd_iface(vtss_state_t         *vtss_state,
                              vtss_port_no_t        port_no,
                              vtss_port_interface_t if_type,
                              vtss_port_speed_t     speed,
                              BOOL                  fdx)
{
    BOOL rc = TRUE;
    u32  sd_indx, sd_type, port = VTSS_CHIP_PORT(port_no);

    if ((VTSS_PORT_IS_2G5(port) && (speed > VTSS_SPEED_2500M)) ||
        (VTSS_PORT_IS_5G(port) && (speed > VTSS_SPEED_5G)) ||
        (VTSS_PORT_IS_10G(port) && (speed > VTSS_SPEED_10G))) {
        VTSS_E("Port %d (dev%s) does not support speed '%s'", port,
               VTSS_PORT_IS_10G(port)  ? "10G"
               : VTSS_PORT_IS_5G(port) ? "5G"
                                       : "2G5",
               vtss_port_spd_txt(speed));
        return FALSE;
    }

    switch (if_type) {
    case VTSS_PORT_INTERFACE_NO_CONNECTION: rc = FALSE; break;
    case VTSS_PORT_INTERFACE_SERDES:
        if ((speed != VTSS_SPEED_1G && speed != VTSS_SPEED_2500M) || !fdx) {
            VTSS_E(
                "Illegal if, speed or duplex. Serdes port interface supports 1G/2G5/fdx (port:%u speed:%d fdx:%d)",
                port, speed, fdx);
            rc = FALSE;
        }
        break;
    case VTSS_PORT_INTERFACE_USGMII: /* USGMII: 8x2G5 devices. Mode 'X'  Use 2G5
                                        device. */
        VTSS_E("port %d USGMII not supported yet", port);
        rc = FALSE;
        break;
    case VTSS_PORT_INTERFACE_QSGMII:
        if (port > 47U) {
            VTSS_E("port %d does not support QSGMII", port);
            rc = FALSE;
        } else if (speed != VTSS_SPEED_1G && speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M &&
                   speed != VTSS_SPEED_2500M) {
            VTSS_E("QSGMII/USGMII port interface only supports 10/100/1000M/2.5G speeds (port:%u)",
                   port);
            rc = FALSE;
        } else if (!fdx && speed != VTSS_SPEED_10M && speed != VTSS_SPEED_100M) {
            VTSS_E("Half duplex only supported at 10/100 Mbps (port:%u speed:%s)", port,
                   vtss_port_spd_txt(speed));
            rc = FALSE;
        } else {
            // Empty on purpose
        }
        break;
    case VTSS_PORT_INTERFACE_RMII:
#if defined(VTSS_ARCH_LAN932X)
        if (port < 12U || port > 15U) {
            VTSS_E("RMII only supported on ports 12-15 (chip port %u)", port);
            rc = FALSE;
        }
#endif
        if (speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M) {
            VTSS_E("RMII port interface only supports 10/100 speeds (port:%u)", port);
            return FALSE;
        }
        break;
    case VTSS_PORT_INTERFACE_OA3P:
#if defined(VTSS_ARCH_LAN932X)
        if (!((port >= 4U && port <= 7U) || port == 14U || port == 15U || port == 16U ||
              port == 17U)) {
            VTSS_E("OA3P only supported on ports 4-7, 14-17 (chip port %u)", port);
            rc = FALSE;
        } else if (speed != VTSS_SPEED_10M) {
            VTSS_E("OA3P only supports 10M speed (port %u)", port);
            rc = FALSE;
        }
#else
        VTSS_E("OA3P not supported on this platform (port %u)", port);
        rc = FALSE;
#endif
        break;
    case VTSS_PORT_INTERFACE_MII:
#if defined(VTSS_ARCH_LAN932X)
        if (port < 12U || port > 13U) {
            VTSS_E("MII only supported on ports 12-13 (chip port %u)", port);
            rc = FALSE;
        } else if (speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M) {
            VTSS_E("MII only supports 10/100M speeds (port %u)", port);
            rc = FALSE;
        }
#else
        VTSS_E("MII not supported on this platform (port %u)", port);
        rc = FALSE;
#endif
        break;
    case VTSS_PORT_INTERFACE_GMII:
        VTSS_E("GMII not supported on this platform (port %u)", port);
        rc = FALSE;
        break;
    case VTSS_PORT_INTERFACE_INTERNAL_T1:
#if defined(VTSS_ARCH_LAN932X)
        if (!((port >= 8U && port <= 11U) || port == 16U || port == 17U)) {
            VTSS_E("INTERNAL_T1 only supported on ports 8-11, 16-17 (chip port %u)", port);
            rc = FALSE;
        } else if (port >= 16U) {
            /* Ports 16-17: 100BASE-T1 PHY, 100M max */
            if (speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M) {
                VTSS_E("INTERNAL_T1 on ports 16-17 only supports 10/100M speeds (port %u)", port);
                rc = FALSE;
            }
        } else if (speed != VTSS_SPEED_1G && speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M) {
            VTSS_E("INTERNAL_T1 only supports 10/100/1000M speeds (port %u)", port);
            rc = FALSE;
        } else {
            (void)rc;
        }
#else
        VTSS_E("INTERNAL_T1 not supported on this platform (port %u)", port);
        rc = FALSE;
#endif
        break;
    case VTSS_PORT_INTERFACE_SGMII:
    case VTSS_PORT_INTERFACE_RGMII:
    case VTSS_PORT_INTERFACE_RGMII_ID:
    case VTSS_PORT_INTERFACE_RGMII_RXID:
    case VTSS_PORT_INTERFACE_RGMII_TXID:
    case VTSS_PORT_INTERFACE_SGMII_CISCO:
    case VTSS_PORT_INTERFACE_SGMII_2G5:
#if defined(VTSS_ARCH_LAN932X)
        if (if_type == VTSS_PORT_INTERFACE_RGMII || if_type == VTSS_PORT_INTERFACE_RGMII_ID ||
            if_type == VTSS_PORT_INTERFACE_RGMII_RXID ||
            if_type == VTSS_PORT_INTERFACE_RGMII_TXID) {
            if (port < 12U || port > 14U) {
                VTSS_E("RGMII only supported on ports 12-14 (chip port %u)", port);
                rc = FALSE;
            }
        }
#elif defined(VTSS_ARCH_LAN969X)
        if (if_type == VTSS_PORT_INTERFACE_RGMII || if_type == VTSS_PORT_INTERFACE_RGMII_ID ||
            if_type == VTSS_PORT_INTERFACE_RGMII_RXID ||
            if_type == VTSS_PORT_INTERFACE_RGMII_TXID) {
            if (port != 28U && port != 29U) {
                VTSS_E("RGMII only supported on ports 28-29 (chip port %u)", port);
                rc = FALSE;
            }
        }
#endif
        if (speed != VTSS_SPEED_1G && speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M &&
            speed != VTSS_SPEED_2500M) {
            VTSS_E("SGMII port interface only supports 10/100/1000M/2.5G speeds (port:%u)", port);
            rc = FALSE;
        } else if (!fdx && speed != VTSS_SPEED_10M && speed != VTSS_SPEED_100M) {
            VTSS_E("Half duplex only supported at 10/100 Mbps (port:%u speed:%s)", port,
                   vtss_port_spd_txt(speed));
            rc = FALSE;
        } else {
            // Empty on purpose
        }
        break;
    case VTSS_PORT_INTERFACE_100FX:
        if (speed != VTSS_SPEED_100M || VTSS_PORT_IS_2G5(port) || !fdx) {
            VTSS_E("Illegal if, speed or duplex (port:%u speed:%d if:100FX fdx:%d)", port, speed,
                   fdx);
            rc = FALSE;
        } else {
            (void)vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type);
            if (sd_type == FA_SERDES_TYPE_25G) {
                VTSS_E("Port:%d is connected to a 25G Serdes which does not support 100fx", port);
                rc = FALSE;
            }
        }
        break;
    case VTSS_PORT_INTERFACE_SFI:
        if ((speed != VTSS_SPEED_5G && speed != VTSS_SPEED_10G && speed != VTSS_SPEED_25G) ||
            !fdx) {
            VTSS_E("SFI port interface only supports 5G/10G/25G/fdx (port:%u speed:%d fdx:%d)",
                   port, speed, fdx);
            rc = FALSE;
        }
        break;
    case VTSS_PORT_INTERFACE_VAUI:
        if (speed != VTSS_SPEED_2500M || !fdx) {
            VTSS_E("VAUI port interface only supports 2.5G/fdx speed (port:%u speed:%d fdx:%d)",
                   port, speed, fdx);
            rc = FALSE;
        }
        break;
    case VTSS_PORT_INTERFACE_USXGMII:
#if defined(VTSS_ARCH_SPARX5)
        VTSS_E("port %d USXGMII not supported", port);
        rc = FALSE;
#endif
        break;
    case VTSS_PORT_INTERFACE_DXGMII_5G: /* DXGMII_5G: 2x2G5 devices. Mode 'F'.
                                           Use 2G5 device. */
        VTSS_E("port %d not DXGMII_5G supported yet", port);
        rc = FALSE;
        break;
    case VTSS_PORT_INTERFACE_QXGMII: /* QXGMII:    4x2G5 devices. Mode 'R'. Use
                                        2G5 device. */
#if !defined(VTSS_ARCH_LAIKA)
        if (port > 64U)
#endif
        {
            VTSS_E("port %d does not support QXGMII", port);
            rc = FALSE;
            break;
        }
        if (speed != VTSS_SPEED_1G && speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M &&
            speed != VTSS_SPEED_2500M) {
            VTSS_E("SXGMII/DXGMII_5G port interface supports speeds 10M-2G5 (port:%u speed:%d)",
                   port, speed);
            rc = FALSE;
        } else if (!fdx) {
            VTSS_E("QXGMII port only supports full duplex (port:%u speed:%d)", port, speed);
            rc = FALSE;
        } else {
            // Empty on purpose
        }
        break;
    case VTSS_PORT_INTERFACE_DXGMII_10G: /* DXGMII_10G: 2x5G devices.  Mode 'U'.
                                            Use primary device.*/
        VTSS_E("port %d DXGMII_10G not supported yet", port);
        rc = FALSE;
#if 0
        if (port <= 63U && (port <= 15U || port >= 48U)) {
            if (speed != VTSS_SPEED_1G && speed != VTSS_SPEED_100M && speed != VTSS_SPEED_10M &&
                speed != VTSS_SPEED_2500M && speed != VTSS_SPEED_5G) {
                VTSS_E("DXGMII_10G port interface supports speeds 10M-5G (port:%u speed:%d)", port,
                       speed);
                rc = FALSE;
            } else if (!fdx) {
                VTSS_E("SXGMII/DXGMII_5G port only supports full duplex (port:%u speed:%d)", port,
                       speed);
                rc = FALSE;
            } else {
                // Empty on purpose
            }
        } else {
            VTSS_E("port %d does not support DSGMII_10G", port);
            rc = FALSE;
        }
#endif
        break;
    default:
        VTSS_E("Illegal interface type (%d)", if_type);
        rc = FALSE;
        break;
    }
    return rc;
}

#if defined(VTSS_ARCH_SPARX5)
// Configure port muxing:
// QSGMII:     4x2G5 devices
// USGMII:     8x2G5 devices.
// QXGMII:     4x2G5 devices.
// DXGMII_5G:  2x2G5 devices
// DXGMII_10G: 2x5G  devices.
// USXGMII:    1x10G devices
static vtss_rc fa_port_mux_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u32 p = VTSS_CHIP_PORT(port_no), R, Q, X, U, F, S, mask;

    if (vtss_state->port.current_if_type[port_no] == vtss_state->port.conf[port_no].if_type) {
        return VTSS_RC_OK; // Nothing to do
    }

    switch (vtss_state->port.conf[port_no].if_type) {
    case VTSS_PORT_INTERFACE_QSGMII: /* QSGMII: 4x2G5 devices. Mode Q'  */
        Q = (p - p % 4) / 4;
        REG_WRM(VTSS_PORT_CONF_QSGMII_ENA, VTSS_BIT(Q), VTSS_BIT(Q));

        if ((p / 4 % 2) == 0) {
            /* Affects d0-d3,d8-d11..d40-d43 */
            REG_WRM(VTSS_PORT_CONF_USGMII_CFG((p / 8)),
                    VTSS_F_PORT_CONF_USGMII_CFG_BYPASS_SCRAM(1) |
                        VTSS_F_PORT_CONF_USGMII_CFG_BYPASS_DESCRAM(1) |
                        VTSS_F_PORT_CONF_USGMII_CFG_QUAD_MODE(1),
                    VTSS_M_PORT_CONF_USGMII_CFG_BYPASS_SCRAM |
                        VTSS_M_PORT_CONF_USGMII_CFG_BYPASS_DESCRAM |
                        VTSS_M_PORT_CONF_USGMII_CFG_QUAD_MODE);
        }
        break;
    case VTSS_PORT_INTERFACE_USGMII: /* USGMII: 8x2G5 devices. Mode 'X'  Use 2G5
                                        device. */
        X = (p - p % 8) / 8;
        REG_WRM(VTSS_PORT_CONF_USGMII_ENA, VTSS_BIT(X), VTSS_BIT(X));
        break;
    case VTSS_PORT_INTERFACE_QXGMII: /* QXGMII:    4x2G5 devices. Mode 'R'. Use
                                        2G5 device. */
        if (VTSS_PORT_IS_5G(p)) {
            mask = VTSS_BIT(fla_port_dev_index(vtss_state, p, TRUE));
            REG_WRM(VTSS_PORT_CONF_DEV5G_MODES, mask, mask);
        } else if (VTSS_PORT_IS_10G(p)) {
            mask = VTSS_BIT(fla_port_dev_index(vtss_state, p, TRUE));
            REG_WRM(VTSS_PORT_CONF_DEV10G_MODES, mask, mask);
        } else if (VTSS_PORT_IS_25G(p)) {
            mask = VTSS_BIT(fla_port_dev_index(vtss_state, p, TRUE));
            REG_WRM(VTSS_PORT_CONF_DEV25G_MODES, mask, mask);
        }

        if (p > 47 && p < 64) {
            R = (p < 16) ? p : (p < 32) ? p - 16 : (p < 48) ? p - 32 : p - 48 + 16;
            // R = 16-31
            REG_WRM(VTSS_PORT_CONF_USXGMII_CFG(R),
                    VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(2),
                    VTSS_M_PORT_CONF_USXGMII_CFG_TX_ENA | VTSS_M_PORT_CONF_USXGMII_CFG_RX_ENA |
                        VTSS_M_PORT_CONF_USXGMII_CFG_NUM_PORTS);

            REG_WRM(VTSS_PORT_CONF_USXGMII_ENA, VTSS_BIT(R), VTSS_BIT(R));
        }
        break;
    case VTSS_PORT_INTERFACE_DXGMII_5G: /* DXGMII_5G: 2x2G5 devices. Mode 'F'.
                                           Use 2G5 device. */
        F = (p - p % 8) / 8;
        REG_WRM(VTSS_PORT_CONF_USGMII_ENA, VTSS_BIT(F), VTSS_BIT(F));
        REG_WRM(VTSS_PORT_CONF_USXGMII_CFG(F), VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(1),
                VTSS_M_PORT_CONF_USXGMII_CFG_NUM_PORTS);
        break;
    case VTSS_PORT_INTERFACE_DXGMII_10G: /* DXGMII_10G: 2x5G devices.  Mode 'U'.
                                            Use primary device.*/
        U = (p < 16) ? p : p - 48;
        REG_WRM(VTSS_PORT_CONF_USXGMII_CFG(U), VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(1),
                VTSS_M_PORT_CONF_USXGMII_CFG_NUM_PORTS);
        U = U + 16;
        REG_WRM(VTSS_PORT_CONF_USGMII_ENA, VTSS_BIT(U), VTSS_BIT(U));
        break;
    case VTSS_PORT_INTERFACE_USXGMII: /* USXGMII: 1x10G */
        if (p >= 48 && p < 64) {
            S = p - 32;
            REG_WRM(VTSS_PORT_CONF_USXGMII_CFG(S),
                    VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(0),
                    VTSS_M_PORT_CONF_USXGMII_CFG_TX_ENA | VTSS_M_PORT_CONF_USXGMII_CFG_RX_ENA |
                        VTSS_M_PORT_CONF_USXGMII_CFG_NUM_PORTS);
            REG_WRM(VTSS_PORT_CONF_USXGMII_ENA, VTSS_BIT(S), VTSS_BIT(S));
        } else {
            VTSS_E("chip port %d does not support SXGMII mode", p);
            return VTSS_RC_ERROR;
        }
        break;
    default:
        // Empty on purpose
        break;
    }

    return VTSS_RC_OK;
}
#elif defined(VTSS_ARCH_LAN932X)

/* Useful macroes to address the 42 pin EIO mux: */

/* EIO alternate mode numbers for HSIO_ALT.
 * Source: gpio_map.tcl */
#define HB_MII_EIO_ALT        2U /* MII (mode 2) */
#define HB_RGMII_EIO_ALT      6U /* RGMII (mode 6) */
#define HB_RMII_EIO_ALT       3U /* RMII primary A-pinout (mode 3) */
#define HB_RMII_B_EIO_ALT     4U /* RMII secondary B-pinout (mode 4, ports 13/14 only) */
#define HB_T1S_A_EIO_ALT      1U /* T1S primary A-pinout (mode 1) */
#define HB_T1S_B_EIO_ALT      5U /* T1S secondary B-pinout (mode 5, OA3P-2/-3 only) */

/* HSIO_ALT/HSIO_ALT1 register name wrappers. */
#define HB_HSIO_ALT(ri)       VTSS_HSIO_WRAP_HSIO_ALT(ri)
#define HB_HSIO_ALT1(ri)      VTSS_HSIO_WRAP_HSIO_ALT1(ri)

/* All Hallberg port-mux constants, tables, and EIO assignments below follow
 * Hallberg DOS-06274 rev B.2 (Table 8-3, Figure 8-3, Table 8-11). */

/* OA3P pin programming entry: TX and ED pads plus the mux-mode encoding.
 * RX uses fixed VBAT18 pads (T1S_RX*) and is not muxed via HSIO_ALT*. */
typedef struct {
    u32 alt_mask;  /* HSIO_ALT bit-mask (EIO0-31) */
    u32 alt1_mask; /* HSIO_ALT1 bit-mask (EIO32-35 -> bits 0-3) */
    u32 mode;      /* HB_T1S_A_EIO_ALT or HB_T1S_B_EIO_ALT */
} hb_oa3p_pins_t;

/* OA3P pin tables indexed by [oa3p_idx][primary=0|secondary=1]:
 *   oa3p_idx = 0..3 -> OA3P-0..3 (chip ports 4..7)
 *   oa3p_idx = 4    -> OA3P-4    (chip port 14)
 *   oa3p_idx = 5    -> OA3P-5    (chip port 15)
 * Only OA3P-2 and OA3P-3 expose a secondary pinout; the rest have [1] = {0,0,0}. */
static const hb_oa3p_pins_t hb_oa3p_pins[6][2] = {
    /* OA3P-0 (port 4): T1S_0 primary ALT1, EIO29=ED EIO28=TX */
    {{VTSS_BIT(28U) | VTSS_BIT(29U), 0U, HB_T1S_A_EIO_ALT}, {0U, 0U, 0U}},
    /* OA3P-1 (port 5): T1S_1 primary ALT1, EIO31=ED EIO30=TX */
    {{VTSS_BIT(30U) | VTSS_BIT(31U), 0U, HB_T1S_A_EIO_ALT}, {0U, 0U, 0U}},
    /* OA3P-2 (port 6): T1S_2 A primary ALT1 = HSIO_ALT1[0,1] (EIO32-33);
     *                  T1S_2 B secondary ALT5 = HSIO_ALT[20,21] */
    {{0U, VTSS_BIT(0U) | VTSS_BIT(1U), HB_T1S_A_EIO_ALT},
     {VTSS_BIT(20U) | VTSS_BIT(21U), 0U, HB_T1S_B_EIO_ALT}              },
    /* OA3P-3 (port 7): T1S_3 A primary ALT1 = HSIO_ALT1[2,3] (EIO34-35);
     *                  T1S_3 B secondary ALT5 = HSIO_ALT[22,23] */
    {{0U, VTSS_BIT(2U) | VTSS_BIT(3U), HB_T1S_A_EIO_ALT},
     {VTSS_BIT(22U) | VTSS_BIT(23U), 0U, HB_T1S_B_EIO_ALT}              },
    /* OA3P-4 (port 14): T1S_4 primary ALT1, EIO25=ED EIO24=TX */
    {{VTSS_BIT(24U) | VTSS_BIT(25U), 0U, HB_T1S_A_EIO_ALT}, {0U, 0U, 0U}},
    /* OA3P-5 (port 15): T1S_5 primary ALT1, EIO27=ED EIO26=TX */
    {{VTSS_BIT(26U) | VTSS_BIT(27U), 0U, HB_T1S_A_EIO_ALT}, {0U, 0U, 0U}},
};

/* EIO pin masks for xMII ports 12-15 via HSIO_ALT (EIO0-31).
 * Columns: [MII, RGMII, RMII-default, RMII-alternate]. */
#define HB_XMII_COL_MII       0U
#define HB_XMII_COL_RGMII     1U
#define HB_XMII_COL_RMII      2U
#define HB_XMII_COL_RMII_A    3U
static const u32 hb_xmii_eio_mask[4][4] = {
    {0x0000FFFFU, 0x00000FFFU, 0x000000FFU, 0x00000000U}, /* port 12 (xMII-0) */
    {0xFFFF0000U, 0x00FFF000U, 0x0000FF00U, 0xF0000000U}, /* port 13 (xMII-1) */
    {0U,          0xFF000000U, 0x00FF0000U, 0x0FF00000U}, /* port 14 (xMII-2) */
    {0U,          0U,          0xFF000000U, 0x00000000U}, /* port 15 (xMII-3) */
};

/* Port 13 RMII-A spillover onto HSIO_ALT1 (EIO32-35 = bits 0-3). */
#define HB_HSIO_ALT1_RMII13_A 0xFU
/* HSIO_ALT1 mask for port-14 RGMII upper nibble (EIO32-35). */
#define HB_HSIO_ALT1_RGMII14  0xFU

/* EIO masks for OA3P-6/7 (ports 16-17) via HSIO_ALT (EIO0-31).
 * Unlike OA3P-0..5, all three pins (TX, ED, RX) are muxed EIO pads. */
#define HB_OA3P6_EIO_MASK     (VTSS_BIT(20U) | VTSS_BIT(21U) | VTSS_BIT(22U))
#define HB_OA3P7_EIO_MASK     (VTSS_BIT(16U) | VTSS_BIT(17U) | VTSS_BIT(18U))
/* EIO pin claim tracking, per chip port */
#define HB_EIO_PORT_CNT       18U
static u64 hb_eio_claimed[HB_EIO_PORT_CNT];

/* Reserve EIO pins for a port; return VTSS_RC_ERROR if any bit is already
 * taken by another port. The pins claimed earlier by the same port are
 * replaced, so a port can be muxed again (e.g. first for the RMII REF_CLK and
 * later by the port configuration). */
static vtss_rc hb_eio_claim(u32 chip_port, u32 eio_mask, u32 eio1_mask)
{
    u64 new_claim = (u64)eio_mask | ((u64)eio1_mask << 32U);
    u64 others = 0U;
    u32 p;

    if (chip_port >= HB_EIO_PORT_CNT) {
        return VTSS_RC_ERROR;
    }
    for (p = 0U; p < HB_EIO_PORT_CNT; p++) {
        if (p != chip_port) {
            others |= hb_eio_claimed[p];
        }
    }
    if ((new_claim & others) != 0U) {
        VTSS_E("port %u: EIO pin clash 0x%" PRIx64 " (already claimed by another port)", chip_port,
               new_claim & others);
        return VTSS_RC_ERROR;
    }
    hb_eio_claimed[chip_port] = new_claim;
    return VTSS_RC_OK;
}

/* Claim the EIO pins of a port and select their alternate mode */
static vtss_rc hb_eio_mux_set(vtss_state_t *vtss_state,
                              u32           chip_port,
                              u32           eio_mode,
                              u32           eio_mask,
                              u32           eio1_mode,
                              u32           eio1_mask)
{
    VTSS_RC(hb_eio_claim(chip_port, eio_mask, eio1_mask));

    /* Program HSIO_ALT for EIO0-31 */
    if (eio_mask != 0U) {
        for (u32 ri = 0U; ri < 3U; ri++) {
            REG_WRM(HB_HSIO_ALT(ri), ((eio_mode >> ri) & 1U) ? eio_mask : 0U, eio_mask);
        }
    }
    /* Program HSIO_ALT1 for EIO32-35 */
    if (eio1_mask != 0U) {
        for (u32 ri = 0U; ri < 3U; ri++) {
            REG_WRM(HB_HSIO_ALT1(ri), ((eio1_mode >> ri) & 1U) ? eio1_mask : 0U, eio1_mask);
        }
    }
    return VTSS_RC_OK;
}

/* EIO pins and mode of the RMII interface of xMII port 12-15 */
static void hb_xmii_rmii_eio_get(u32                 chip_port,
                                 vtss_port_pin_mux_t pin_mux,
                                 u32                *eio_mode,
                                 u32                *eio_mask,
                                 u32                *eio1_mode,
                                 u32                *eio1_mask)
{
    u32 pi = chip_port - 12U; /* index 0-3 within xMII port group */

    *eio1_mode = 0U;
    *eio1_mask = 0U;

    /* Ports 13/14 have two RMII pinouts: ALT3 = primary "A" (mode 3),
     * ALT4 = secondary "B" (mode 4). Ports 12/15 have only the primary. */
    if (pin_mux == VTSS_PORT_PIN_MUX_ALT4) {
        *eio_mode = HB_RMII_B_EIO_ALT;
        *eio_mask = hb_xmii_eio_mask[pi][HB_XMII_COL_RMII_A];
        /* Port 13 secondary spans EIO28-35; EIO32-35 live in HSIO_ALT1. */
        if (chip_port == 13U) {
            *eio1_mode = HB_RMII_B_EIO_ALT;
            *eio1_mask = HB_HSIO_ALT1_RMII13_A;
        }
    } else {
        *eio_mode = HB_RMII_EIO_ALT;
        *eio_mask = hb_xmii_eio_mask[pi][HB_XMII_COL_RMII];
    }
}

/* SKU bitmasks for the Hallberg port/interface SKU table. */
#define SKU1                  (1U << 0) /* LAN93240 */
#define SKU2                  (1U << 1) /* LAN93241 */
#define SKU3                  (1U << 2) /* LAN93220 */
#define SKU4                  (1U << 3) /* LAN93221 */
#define SKU_ALL               (SKU1 | SKU2 | SKU3 | SKU4)
/* Pin-mux bitmask: one bit per VTSS_PORT_PIN_MUX_* value. */
#define HB_PM_DEF             (1U << VTSS_PORT_PIN_MUX_DEFAULT)
#define HB_PM_ALT1            (1U << VTSS_PORT_PIN_MUX_ALT1)
#define HB_PM_ALT2            (1U << VTSS_PORT_PIN_MUX_ALT2)
#define HB_PM_ALT3            (1U << VTSS_PORT_PIN_MUX_ALT3)
#define HB_PM_ALT4            (1U << VTSS_PORT_PIN_MUX_ALT4)
#define HB_PM_ALT5            (1U << VTSS_PORT_PIN_MUX_ALT5)

typedef struct {
    u8                    port_lo;   /* first chip port in range */
    u8                    port_hi;   /* last chip port in range  */
    vtss_port_interface_t if_type;   /* interface type           */
    u8                    pin_mask;  /* OR of HB_PM_* bits this row covers */
    u8                    sku_mask;  /* OR of SKUn bits that allow this combo */
    vtss_port_speed_t     max_speed; /* vtss_port_speed_t value (0=no cap, 2=100M, 3=1G, 5=5G) */
} hb_port_sku_t;

/* Per-port (chip_port, if_type, pin_mux, speed) allow-list.
 *
 * Every legal combination MUST be listed below; any (port, if_type, pin_mux)
 * tuple not covered by some row is rejected by hb_port_if_allowed(). A row is
 * considered a match when port range, if_type, pin_mask, and sku_mask all hit;
 * speed is then bounded by max_speed (0 = no cap). */
/* clang-format off */
static const hb_port_sku_t hb_port_sku_table[] = {
    {0,  17, VTSS_PORT_INTERFACE_NO_CONNECTION, HB_PM_DEF,               SKU_ALL,            0},
    {0,  17, VTSS_PORT_INTERFACE_MASQUERADING,  HB_PM_DEF,               SKU_ALL,            0},
    {0,  17, VTSS_PORT_INTERFACE_LOOPBACK,      HB_PM_DEF,               SKU_ALL,            0},
    {0,  7,  VTSS_PORT_INTERFACE_SGMII,         HB_PM_DEF,               SKU_ALL,            0},
    {0,  7,  VTSS_PORT_INTERFACE_SGMII_CISCO,   HB_PM_DEF,               SKU_ALL,            0},
    {0,  7,  VTSS_PORT_INTERFACE_SERDES,        HB_PM_DEF,               SKU_ALL,            0},
    {0,  7,  VTSS_PORT_INTERFACE_100FX,         HB_PM_DEF,               SKU_ALL,            0},
    {0,  7,  VTSS_PORT_INTERFACE_SGMII_2G5,     HB_PM_DEF,               SKU1 | SKU2 | SKU3, 0},
    {0,  7,  VTSS_PORT_INTERFACE_VAUI,          HB_PM_DEF,               SKU1 | SKU2 | SKU3, 0},
    {0,  7,  VTSS_PORT_INTERFACE_QSGMII,        HB_PM_DEF,               SKU1 | SKU2 | SKU3, 0},
    {0,  7,  VTSS_PORT_INTERFACE_SFI,           HB_PM_DEF,               SKU1 | SKU2,        0},
    {0,  7,  VTSS_PORT_INTERFACE_USXGMII,       HB_PM_DEF,               SKU1 | SKU2,        0},
    {0,  7,  VTSS_PORT_INTERFACE_USXGMII,       HB_PM_DEF,               SKU3,               5},
    {0,  7,  VTSS_PORT_INTERFACE_DXGMII_10G,    HB_PM_DEF,               SKU1 | SKU2,        0},
    {0,  7,  VTSS_PORT_INTERFACE_QXGMII,        HB_PM_DEF,               SKU1 | SKU2,        0},
    {0,  7,  VTSS_PORT_INTERFACE_DXGMII_5G,     HB_PM_DEF,               SKU1 | SKU2,        0},
    {4,  5,  VTSS_PORT_INTERFACE_OA3P,          HB_PM_DEF,               SKU1,               0},
    {6,  7,  VTSS_PORT_INTERFACE_OA3P,          HB_PM_ALT1 | HB_PM_ALT5, SKU_ALL,            0},
    {14, 16, VTSS_PORT_INTERFACE_OA3P,          HB_PM_DEF,               SKU_ALL,            0},
    {17, 17, VTSS_PORT_INTERFACE_OA3P,          HB_PM_DEF,               SKU1,               0},
    {8,  9,  VTSS_PORT_INTERFACE_INTERNAL_T1,   HB_PM_DEF,               SKU1 | SKU2 | SKU3, 0},
    {10, 10, VTSS_PORT_INTERFACE_INTERNAL_T1,   HB_PM_DEF,               SKU1 | SKU2 | SKU4, 3},
    {10, 10, VTSS_PORT_INTERFACE_INTERNAL_T1,   HB_PM_DEF,               SKU3,               2},
    {11, 11, VTSS_PORT_INTERFACE_INTERNAL_T1,   HB_PM_DEF,               SKU1 | SKU2,        3},
    {11, 11, VTSS_PORT_INTERFACE_INTERNAL_T1,   HB_PM_DEF,               SKU3 | SKU4,        2},
    {16, 17, VTSS_PORT_INTERFACE_INTERNAL_T1,   HB_PM_DEF,               SKU_ALL,            0},
    {12, 13, VTSS_PORT_INTERFACE_MII,           HB_PM_DEF,               SKU1,               0},
    {12, 13, VTSS_PORT_INTERFACE_RGMII,         HB_PM_DEF,               SKU1,               0},
    {12, 13, VTSS_PORT_INTERFACE_RGMII_TXID,    HB_PM_DEF,               SKU1,               0},
    {14, 14, VTSS_PORT_INTERFACE_RGMII,         HB_PM_DEF,               SKU_ALL,            0},
    {14, 14, VTSS_PORT_INTERFACE_RGMII_TXID,    HB_PM_DEF,               SKU_ALL,            0},
    {12, 12, VTSS_PORT_INTERFACE_RMII,          HB_PM_DEF,               SKU1,               0},
    {13, 14, VTSS_PORT_INTERFACE_RMII,          HB_PM_ALT3,              SKU1,               0},
    {13, 14, VTSS_PORT_INTERFACE_RMII,          HB_PM_ALT4,              SKU_ALL,            0},
    {15, 15, VTSS_PORT_INTERFACE_RMII,          HB_PM_DEF,               SKU_ALL,            0},
};
/* clang-format on */

/* Return a bitmask (SKUn) for the target currently configured. */
static u32 hb_sku_mask_get(vtss_state_t *vtss_state)
{
    switch (vtss_state->create.target) {
    case VTSS_TARGET_LAN93240: return SKU1;
    case VTSS_TARGET_LAN93241: return SKU2;
    case VTSS_TARGET_LAN93220: return SKU3;
    case VTSS_TARGET_LAN93221: return SKU4;
    default:                   return SKU_ALL;
    }
}

/* Return TRUE if pin_mux is a valid choice for chip_port on Hallberg.
 * DEFAULT is always allowed; only ports 6/7 and 13/14 support alternate pin groups:
 *   port 6, 7  : ALT1 (primary alt) and ALT5 (secondary alt)
 *   port 13, 14: ALT3 (primary alt) and ALT4 (secondary alt)
 * All other ports only support DEFAULT. */
static BOOL hb_pin_mux_supported(u32 chip_port, vtss_port_pin_mux_t pin_mux)
{
    if (pin_mux == VTSS_PORT_PIN_MUX_DEFAULT) {
        return TRUE;
    }
    switch (chip_port) {
    case 6U:
    case 7U:  return (pin_mux == VTSS_PORT_PIN_MUX_ALT1) || (pin_mux == VTSS_PORT_PIN_MUX_ALT5);
    case 13U:
    case 14U: return (pin_mux == VTSS_PORT_PIN_MUX_ALT3) || (pin_mux == VTSS_PORT_PIN_MUX_ALT4);
    default:  return FALSE;
    }
}

/* Map DEFAULT to the chip-port's primary alternate for the interfaces that have
 * no real default pinout, i.e. OA3P on ports 6/7 and RMII on ports 13/14. All
 * other ports / interfaces / values pass through unchanged. */
static vtss_port_pin_mux_t hb_pin_mux_resolve(u32                   chip_port,
                                              vtss_port_interface_t if_type,
                                              vtss_port_pin_mux_t   pin_mux)
{
    if (pin_mux == VTSS_PORT_PIN_MUX_DEFAULT) {
        switch (chip_port) {
        case 6U:
        case 7U:
            if (if_type == VTSS_PORT_INTERFACE_OA3P) {
                return VTSS_PORT_PIN_MUX_ALT1;
            }
            break;
        case 13U:
        case 14U:
            if (if_type == VTSS_PORT_INTERFACE_RMII) {
                return VTSS_PORT_PIN_MUX_ALT3;
            }
            break;
        default:
            // Empty on purpose
            break;
        }
    }
    return pin_mux;
}

/* Return TRUE if (chip_port, if_type, pin_mux, speed) is permitted on the
 * current Hallberg SKU. The table is the authoritative allow-list — any combo
 * not covered by a matching row is rejected. */
static BOOL hb_port_if_allowed(vtss_state_t         *vtss_state,
                               u32                   chip_port,
                               vtss_port_interface_t if_type,
                               vtss_port_pin_mux_t   pin_mux,
                               vtss_port_speed_t     speed)
{
    u32 sku = hb_sku_mask_get(vtss_state);
    u8  pv_bit = (u8)(1U << (u32)pin_mux);

    for (u32 i = 0U; i < VTSS_ARRSZ(hb_port_sku_table); i++) {
        const hb_port_sku_t *e = &hb_port_sku_table[i];
        if (chip_port < (u32)e->port_lo || chip_port > (u32)e->port_hi || e->if_type != if_type ||
            (e->pin_mask & pv_bit) == 0U || (sku & e->sku_mask) == 0U) {
            continue;
        }
        return ((e->max_speed == VTSS_SPEED_UNDEFINED) ||
                (speed <= (vtss_port_speed_t)e->max_speed));
    }
    /* No row covers this combination → not supported on this SKU. */
    return FALSE;
}

/* Mux the EIO pads used by the interface of a port. Ports 4-7 (OA3P-0..3),
 * 12-15 (xMII and OA3P-4/5) and 16-17 (OA3P-6/7) use EIO pads, the other
 * ports and interfaces use none. This needs only the hw conf and the
 * interface, so it can be done before the port is configured. */
static vtss_rc hb_port_eio_set(vtss_state_t         *vtss_state,
                               const vtss_port_no_t  port_no,
                               vtss_port_interface_t if_type)
{
    u32                 port = VTSS_CHIP_PORT(port_no);
    vtss_port_pin_mux_t pin_mux =
        hb_pin_mux_resolve(port, if_type, vtss_state->port.hw_conf[port_no].pin_mux);
    u32 eio_mask = 0U, eio1_mask = 0U;
    u32 eio_mode = 0U, eio1_mode = 0U;

    if (port >= 4U && port <= 7U) {
        if (if_type == VTSS_PORT_INTERFACE_OA3P) {
            u32                   oa3p_idx = port - 4U; /* OA3P-0..3 */
            u32                   vi = (pin_mux == VTSS_PORT_PIN_MUX_ALT5) ? 1U : 0U;
            const hb_oa3p_pins_t *e = &hb_oa3p_pins[oa3p_idx][vi];

            /* OA3P-0/1 have no secondary pinout. */
            if (vi == 1U && e->alt_mask == 0U && e->alt1_mask == 0U) {
                VTSS_E("OA3P secondary pinout not available on chip port %u (OA3P-%u)", port,
                       oa3p_idx);
                return VTSS_RC_ERROR;
            }
            /* Route TX and ED pads to the selected T1S pinout. */
            eio_mode = e->mode;
            eio_mask = e->alt_mask;
            eio1_mode = e->mode;
            eio1_mask = e->alt1_mask;
        }
    } else if (port >= 12U && port <= 15U) {
        u32 pi = port - 12U; /* index 0-3 within xMII port group */

        switch (if_type) {
        case VTSS_PORT_INTERFACE_MII:
            eio_mode = HB_MII_EIO_ALT;
            eio_mask = hb_xmii_eio_mask[pi][HB_XMII_COL_MII];
            break;
        case VTSS_PORT_INTERFACE_RGMII:
        case VTSS_PORT_INTERFACE_RGMII_ID:
        case VTSS_PORT_INTERFACE_RGMII_RXID:
        case VTSS_PORT_INTERFACE_RGMII_TXID:
            eio_mode = HB_RGMII_EIO_ALT;
            eio_mask = hb_xmii_eio_mask[pi][HB_XMII_COL_RGMII];
            if (port == 14U) {
                /* Port 14 RGMII also uses EIO32-35 */
                eio1_mask = HB_HSIO_ALT1_RGMII14;
                eio1_mode = HB_RGMII_EIO_ALT;
            }
            break;
        case VTSS_PORT_INTERFACE_RMII:
            hb_xmii_rmii_eio_get(port, pin_mux, &eio_mode, &eio_mask, &eio1_mode, &eio1_mask);
            break;
        case VTSS_PORT_INTERFACE_OA3P: {
            /* OA3P-4 (port 14): T1S_4:A EIO24-25; OA3P-5 (port 15): T1S_5:A EIO26-27. */
            const hb_oa3p_pins_t *e = &hb_oa3p_pins[(port == 14U) ? 4U : 5U][0]; /* no ALT */
            eio_mode = e->mode;
            eio_mask = e->alt_mask;
            eio1_mode = e->mode;
            eio1_mask = e->alt1_mask;
            break;
        }
        default:
            // Empty on purpose
            break;
        }
    } else if (port == 16U || port == 17U) {
        /* OA3P-6/7: all three pins (TX, ED, RX) are muxed EIO pads */
        if (if_type == VTSS_PORT_INTERFACE_OA3P) {
            eio_mode = HB_T1S_A_EIO_ALT;
            eio_mask = (port == 16U) ? HB_OA3P6_EIO_MASK : HB_OA3P7_EIO_MASK;
        }
    } else {
        // Empty on purpose
    }

    /* Reserve pins (and detect any clash with already-claimed pins). */
    return hb_eio_mux_set(vtss_state, port, eio_mode, eio_mask, eio1_mode, eio1_mask);
}

/* Configure the port interface mux for LAN932X (Hallberg).
 * Port  0- 3: SGMII / QSGMII / SERDES / 100FX / SFI
 * Port  4- 7: same as 0-3 plus OA3P-0..3
 *             OA3P-2/-3 also support an alternate pinout in HSIO_ALT1.
 * Port  8-11: INTERNAL_T1 only
 * Port 12   : MII / RMII / RGMII
 * Port 13   : MII / RMII / RMII-A / RGMII
 * Port 14   : RMII / RMII-A / RGMII / OA3P-4
 * Port 15   : RMII / OA3P-5
 * Port 16-17: INTERNAL_T1 / OA3P-6..7 */
static vtss_rc hb_port_mux_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u32                        tgt, port = VTSS_CHIP_PORT(port_no);
    const vtss_port_conf_t    *p = &vtss_state->port.conf[port_no];
    const vtss_port_hw_conf_t *hw = &vtss_state->port.hw_conf[port_no];
    vtss_port_pin_mux_t        pin_mux;

    if (vtss_state->port.current_if_type[port_no] == p->if_type) {
        return VTSS_RC_OK; // Nothing to do
    }

    if (!hb_pin_mux_supported(port, hw->pin_mux)) {
        VTSS_E("port %u: pin_mux %d not supported on this port", port, hw->pin_mux);
        return VTSS_RC_ERROR;
    }

    /* Normalise DEFAULT to the chip-port's primary alternate (where applicable)
     * so all downstream lookups see one canonical value. */
    pin_mux = hb_pin_mux_resolve(port, p->if_type, hw->pin_mux);

    if (!hb_port_if_allowed(vtss_state, port, p->if_type, pin_mux, p->speed)) {
        VTSS_E("port %u: interface %d / pin_mux %d / speed %d not supported on Hallberg target 0x%x",
               port, p->if_type, pin_mux, p->speed, vtss_state->create.target);
        return VTSS_RC_ERROR;
    }

    /* EIO pads (xMII and OA3P) */
    VTSS_RC(hb_port_eio_set(vtss_state, port_no, p->if_type));

    if (port > 7U) {
        return VTSS_RC_OK; // No SERDES mux config
    }

    // Ports 0-7
    tgt = (port < 4U ? VTSS_TO_PORT_CONF_0 : VTSS_TO_PORT_CONF_1);

    /* SD_MODE on silicon, as used by the validation bring-up (d_init sdmux_cfg):
     * 0 = XFI (DEV10G), 1 = SGMII/1000BASE-X/100FX (DEV2G5), 2 = QSGMII,
     * 3 = USXGMII. The CML field description has 0 and 1 swapped. */
    switch (p->if_type) {
    case VTSS_PORT_INTERFACE_SGMII:
    case VTSS_PORT_INTERFACE_SGMII_2G5:
    case VTSS_PORT_INTERFACE_SGMII_CISCO:
    case VTSS_PORT_INTERFACE_SERDES:
    case VTSS_PORT_INTERFACE_VAUI:
    case VTSS_PORT_INTERFACE_100FX:
        /* Single-lane SERDES mode 8b10b, SerDes connected to DEV2G5 */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(1));
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), 0);
        break;
    case VTSS_PORT_INTERFACE_SFI:
        /* Single-lane SERDES mode 64b66b, SerDes connected to DEV10G */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(0));
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), 0);
        break;
    case VTSS_PORT_INTERFACE_USXGMII:
        /* USXGMII: single-port mode 64b66b */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(3));
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(0));
        break;
    case VTSS_PORT_INTERFACE_DXGMII_10G:
        /* DXGMII-10G: 2x5G multichannel 64b66b (Mode 'U'). */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(3));
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(1));
        break;
    case VTSS_PORT_INTERFACE_QXGMII:
        /* QXGMII: 4x2G5 multichannel 64b66b */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(3));
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(2));
        break;
    case VTSS_PORT_INTERFACE_DXGMII_5G:
        /* DXGMII-5G: 2x2G5 multichannel 64b66b (Mode 'F'). */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(3));
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                                                    VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(1));
        break;
    case VTSS_PORT_INTERFACE_QSGMII:
        /* QSGMII: 4x1G multichannel 8b10b */
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), VTSS_F_PORT_CONF_SD_MODES_SD_MODE(2));
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt),
               VTSS_F_PORT_CONF_QSGMII_CFG_ENA(1) | VTSS_F_PORT_CONF_QSGMII_CFG_E_DET_ENA(1));
        break;
    default:
        /* OA3P on ports 4-7 is muxed by hb_port_eio_set(), the rest use no EIO pins. */
        break;
    }
    return VTSS_RC_OK;
}
#else
static vtss_rc la_port_mux_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u32 u, p = VTSS_CHIP_PORT(port_no);

    if (vtss_state->port.current_if_type[port_no] == vtss_state->port.conf[port_no].if_type) {
        return VTSS_RC_OK; // Nothing to do
    }

    switch (vtss_state->port.conf[port_no].if_type) {
    case VTSS_PORT_INTERFACE_QSGMII: /* QSGMII: 4x2G5 devices. Mode Q'  */
        u = (p - p % 4U) / 4U;
        REG_WRM(VTSS_PORT_CONF_QSGMII_ENA, VTSS_BIT(u), VTSS_BIT(u));
        break;
    case VTSS_PORT_INTERFACE_QXGMII: /* QXGMII: 4x2G5 devices. Mode 'R'. Use 2G5
                                        device. */
#if defined(VTSS_ARCH_LAN969X)
        if (p >= 8U && p <= 23U) {
            u = p / 4U; /* equals index 2-5 */
            REG_WRM(VTSS_PORT_CONF_USXGMII_CFG(u),
                    VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(2),
                    VTSS_M_PORT_CONF_USXGMII_CFG_TX_ENA | VTSS_M_PORT_CONF_USXGMII_CFG_RX_ENA |
                        VTSS_M_PORT_CONF_USXGMII_CFG_NUM_PORTS);
            REG_WRM(VTSS_PORT_CONF_USXGMII_ENA, VTSS_BIT(u), VTSS_BIT(u));
        } else
#endif
        {
            VTSS_E("chip port %d does not support QXGMII mode", p);
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_USXGMII: /* USXGMII: 1x10G USXGMII. Mode 'H' */
        if (VTSS_PORT_IS_10G(p)) {
            u = vtss_port_dev_index(vtss_state, p);
            REG_WRM(VTSS_PORT_CONF_USXGMII_CFG(u),
                    VTSS_F_PORT_CONF_USXGMII_CFG_TX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_RX_ENA(1) |
                        VTSS_F_PORT_CONF_USXGMII_CFG_NUM_PORTS(0),
                    VTSS_M_PORT_CONF_USXGMII_CFG_TX_ENA | VTSS_M_PORT_CONF_USXGMII_CFG_RX_ENA |
                        VTSS_M_PORT_CONF_USXGMII_CFG_NUM_PORTS);
            REG_WRM(VTSS_PORT_CONF_USXGMII_ENA, VTSS_BIT(u), VTSS_BIT(u));
        } else {
            VTSS_E("chip port %d does not support SXGMII mode", p);
            return VTSS_RC_ERROR;
        }
        break;
    default:
        // Empty on purpose
        break;
    }
    return VTSS_RC_OK;
}
#endif

static vtss_rc port_mux_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
#if defined(VTSS_ARCH_SPARX5)
    return fa_port_mux_set(vtss_state, port_no);
#elif defined(VTSS_ARCH_LAN932X)
    return hb_port_mux_set(vtss_state, port_no);
#else
    return la_port_mux_set(vtss_state, port_no);
#endif
}

/* Update port.serdes_mode[] for every port sharing port_no's physical serdes lane
 * (all 4 members of a QSGMII/QXGMII quad), not just port_no itself, so a sibling
 * that hasn't been individually configured yet still sees the lane's real mode. */
static void fa_serdes_mode_propagate(vtss_state_t      *vtss_state,
                                     vtss_port_no_t     port_no,
                                     vtss_serdes_mode_t serdes_mode)
{
    vtss_port_no_t pn;

#if defined(VTSS_ARCH_SPARX5)
    if (serdes_mode == VTSS_SERDES_MODE_QSGMII) {
        u32 p = (VTSS_CHIP_PORT(port_no) / 4U) * 4U;
        for (u32 cnt = 0U; cnt < 4U; cnt++) {
            for (pn = VTSS_PORT_NO_START; pn < vtss_state->port_count; pn++) {
                if (p + cnt == VTSS_CHIP_PORT(pn)) {
                    vtss_state->port.serdes_mode[pn] = VTSS_SERDES_MODE_QSGMII;
                }
            }
        }
    } else if (serdes_mode == VTSS_SERDES_MODE_QXGMII) {
        u32 port = VTSS_CHIP_PORT(port_no) % 16U;
        for (u32 cnt = 0U; cnt < 4U; cnt++) {
            for (pn = VTSS_PORT_NO_START; pn < vtss_state->port_count; pn++) {
                if (port + (cnt * 16U) == VTSS_CHIP_PORT(pn)) {
                    vtss_state->port.serdes_mode[pn] = VTSS_SERDES_MODE_QXGMII;
                }
            }
        }
    } else {
        vtss_state->port.serdes_mode[port_no] = serdes_mode;
    }
#else
    if (serdes_mode == VTSS_SERDES_MODE_QSGMII || serdes_mode == VTSS_SERDES_MODE_QXGMII) {
        u32 p = (VTSS_CHIP_PORT(port_no) / 4U) * 4U;
        for (u32 cnt = 0U; cnt < 4U; cnt++) {
            for (pn = VTSS_PORT_NO_START; pn < vtss_state->port_count; pn++) {
                if (p + cnt == VTSS_CHIP_PORT(pn)) {
                    vtss_state->port.serdes_mode[pn] = serdes_mode;
                }
            }
        }
    } else {
        vtss_state->port.serdes_mode[port_no] = serdes_mode;
    }
#endif
}

static vtss_rc fa_serdes_set(vtss_state_t      *vtss_state,
                             vtss_port_no_t     port_no,
                             vtss_serdes_mode_t serdes_mode)
{

    u32 indx = vtss_fa_sd_lane_indx(vtss_state, port_no);

    if (vtss_state->port.bulk_state != VTSS_PORT_BULK_DISABLED) {
        vtss_state->port.sd28_mode[indx] = serdes_mode;
        fa_serdes_mode_propagate(vtss_state, port_no, serdes_mode);
        return VTSS_RC_OK;
    }
    vtss_state->port.bulk_port_mask |= VTSS_BIT64(port_no);
    VTSS_RC(vtss_fa_sd_cfg(vtss_state, port_no, serdes_mode));
    vtss_state->port.sd28_mode[indx] = serdes_mode;
    vtss_state->port.bulk_port_mask &= ~VTSS_BIT64(port_no);

    /* Also update the port.serdes_mode[port_no] - for backward compatability */
    fa_serdes_mode_propagate(vtss_state, port_no, serdes_mode);

    return VTSS_RC_OK;
}

static vtss_rc vtss_fa_port_max_tags_set(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    vtss_port_max_tags_t  max_tags = vtss_state->port.conf[port_no].max_tags;
    vtss_vlan_port_type_t vlan_type = vtss_state->l2.vlan_port_conf[port_no].port_type;
    u32                   etype, port = VTSS_CHIP_PORT(port_no);

    /* S-ports and VLAN unaware ports both support 0x88a8 (in addition to
     * 0x8100) */
    etype = (vlan_type == VTSS_VLAN_PORT_TYPE_S_CUSTOM ? vtss_state->l2.vlan_conf.s_etype
             : vlan_type == VTSS_VLAN_PORT_TYPE_C      ? VTSS_ETYPE_TAG_C
                                                       : VTSS_ETYPE_TAG_S);

    if (VTSS_PORT_IS_10G(port)) {
#if defined(VTSS_TO_DEV10G_0)
        /* As 10G and 1G devices come in pairs, we must update both devices with
         * max tags */
        /* Currently only supporting one user defined TAG (besides 0x8100 and
         * 0x88A8) */
        REG_WRM(VTSS_DEV10G_MAC_TAGS_CFG(VTSS_TO_HIGH_DEV(port), 0),
                VTSS_F_DEV10G_MAC_TAGS_CFG_TAG_ID(etype) |
                    VTSS_F_DEV10G_MAC_TAGS_CFG_TAG_ENA(max_tags == VTSS_PORT_MAX_TAGS_NONE ? 0 : 1),
                VTSS_M_DEV10G_MAC_TAGS_CFG_TAG_ID | VTSS_M_DEV10G_MAC_TAGS_CFG_TAG_ENA);

        REG_WRM(VTSS_DEV10G_MAC_NUM_TAGS_CFG(VTSS_TO_HIGH_DEV(port)), // Triple tags not currently
                                                                      // supported
                VTSS_F_DEV10G_MAC_NUM_TAGS_CFG_NUM_TAGS(max_tags == VTSS_PORT_MAX_TAGS_ONE   ? 1
                                                        : max_tags == VTSS_PORT_MAX_TAGS_TWO ? 2
                                                                                             : 0),
                VTSS_M_DEV10G_MAC_NUM_TAGS_CFG_NUM_TAGS);

        REG_WRM(VTSS_DEV10G_MAC_MAXLEN_CFG(VTSS_TO_HIGH_DEV(port)),
                VTSS_F_DEV10G_MAC_MAXLEN_CFG_MAX_LEN_TAG_CHK(max_tags == VTSS_PORT_MAX_TAGS_NONE
                                                                 ? 0
                                                                 : 1),
                VTSS_M_DEV10G_MAC_MAXLEN_CFG_MAX_LEN_TAG_CHK);
#endif
    }
    DEV1G_WR(MAC_TAGS_CFG, port,
             VTSS_F_DEV1G_MAC_TAGS_CFG_TAG_ID(etype) |
                 VTSS_F_DEV1G_MAC_TAGS_CFG_PB_ENA(max_tags == VTSS_PORT_MAX_TAGS_TWO
                                                      ? 1
                                                      : 0) | // Triple tags not currently supported
                 VTSS_F_DEV1G_MAC_TAGS_CFG_VLAN_AWR_ENA(max_tags == VTSS_PORT_MAX_TAGS_NONE ? 0
                                                                                            : 1) |
                 VTSS_F_DEV1G_MAC_TAGS_CFG_VLAN_LEN_AWR_ENA(max_tags == VTSS_PORT_MAX_TAGS_NONE
                                                                ? 0
                                                                : 1));

    return VTSS_RC_OK;
}

static vtss_rc fa_dsm_wm_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    u32 port = VTSS_CHIP_PORT(port_no), stop_wm;
    /* MESA-641 - Setting the tx_stop_wm manually to avoid preemtion issues */
    stop_wm = vtss_get_fifo_size(vtss_state, port_no);
    REG_WRM(VTSS_DSM_DEV_TX_STOP_WM_CFG(port),
            VTSS_F_DSM_DEV_TX_STOP_WM_CFG_DEV_TX_STOP_WM(stop_wm),
            VTSS_M_DSM_DEV_TX_STOP_WM_CFG_DEV_TX_STOP_WM);

    return VTSS_RC_OK;
}

#if defined(VTSS_ARCH_LAN932X)
/* The cell bus shaper (HSCH:CB_SHAPER) limits the rate from the queue system to the port. */
static vtss_rc fa_cb_shaper_set(vtss_state_t           *vtss_state,
                                const vtss_port_no_t    port_no,
                                const vtss_port_speed_t speed)
{
    u32 port = VTSS_CHIP_PORT(port_no), rate;

    switch (speed) {
    case VTSS_SPEED_10M:   rate = 1U; break;
    case VTSS_SPEED_100M:  rate = 2U; break;
    case VTSS_SPEED_1G:    rate = 3U; break;
    case VTSS_SPEED_2500M: rate = 4U; break;
    case VTSS_SPEED_5G:    rate = 5U; break;
    default:               rate = 6U; break; /* 10G */
    }

    REG_WRM(VTSS_HSCH_CB_SHAPER(port),
            VTSS_F_HSCH_CB_SHAPER_CB_HALF_RATE(1) | VTSS_F_HSCH_CB_SHAPER_CBSHP_RATE(rate),
            VTSS_M_HSCH_CB_SHAPER_CB_HALF_RATE | VTSS_M_HSCH_CB_SHAPER_CBSHP_RATE);

    return VTSS_RC_OK;
}
#endif

/* Configure 802.1Qbb Priority Flow Control */
static vtss_rc fa_port_pfc(vtss_state_t *vtss_state, u32 port, vtss_port_conf_t *conf)
{
    u32 q, pfc_mask = 0U;
    u32 spd = (conf->speed == VTSS_SPEED_25G)     ? 0U
              : (conf->speed == VTSS_SPEED_10G)   ? 1U
              : (conf->speed == VTSS_SPEED_2500M) ? 2U
              : (conf->speed == VTSS_SPEED_1G)    ? 3U
              : (conf->speed == VTSS_SPEED_100M)  ? 4U
              : (conf->speed == VTSS_SPEED_10M)   ? 5U
                                                  : 6U;

    for (q = 0U; q < VTSS_PRIOS; q++) {
        pfc_mask |= (conf->flow_control.pfc[q] ? VTSS_BIT(q) : 0U);
    }

    /* QSYS / Tx enable */
    REG_WRM(VTSS_QSYS_PFC_CFG(port), VTSS_F_QSYS_PFC_CFG_TX_PFC_ENA(pfc_mask),
            VTSS_M_QSYS_PFC_CFG_TX_PFC_ENA);

    /* DSM / Tx enable */
    REG_WRM(VTSS_DSM_ETH_PFC_CFG(port),
            VTSS_F_DSM_ETH_PFC_CFG_PFC_XOFF_MIN_UPDATE_ENA(1) |
                VTSS_F_DSM_ETH_PFC_CFG_PFC_ENA(pfc_mask > 0U),
            VTSS_M_DSM_ETH_PFC_CFG_PFC_XOFF_MIN_UPDATE_ENA | VTSS_M_DSM_ETH_PFC_CFG_PFC_ENA);

    /* Asm / Rx enable */
    REG_WR(VTSS_ASM_PFC_CFG(port),
           VTSS_F_ASM_PFC_CFG_RX_PFC_ENA(pfc_mask) | VTSS_F_ASM_PFC_CFG_FC_LINK_SPEED(spd));

    /* ASM must not drop PFC frames as the PFC detection is done on the cellbus
     * interface */
    REG_WRM_CTL(VTSS_ASM_PAUSE_CFG(port), pfc_mask == 0U, VTSS_M_ASM_PAUSE_CFG_ABORT_CTRL_ENA);

    /* Enable PFC Rx in Scheduler, layer 2 */
    REG_WRM(VTSS_HSCH_PFC_CFG(port), VTSS_F_HSCH_PFC_CFG_PFC_LAYER(pfc_mask > 0U ? 2 : 0),
            VTSS_M_HSCH_PFC_CFG_PFC_LAYER);

    /* Scheduler element = port in normal mode */
    REG_WRM(VTSS_HSCH_PFC_CFG(port), VTSS_F_HSCH_PFC_CFG_PFC_SE(port), VTSS_M_HSCH_PFC_CFG_PFC_SE);

    return VTSS_RC_OK;
}

static vtss_rc fa_port_fc_setup(vtss_state_t *vtss_state, u32 port, vtss_port_conf_t *conf)
{
    u8  *smac = &conf->flow_control.smac.addr[0], q;
    BOOL pfc = FALSE, fc_gen = conf->flow_control.generate, fc_obey = conf->flow_control.obey;
    u32  pause_start = 20U;      // Number of cells (chip default)
    u32  pause_stop = 0xFFF - 1; // Max number of cells - Disables FC (default) (JIRA APPL-2649)
    u32  atop = VTSS_M_QSYS_ATOP_ATOP; // Default disabled
    u32  fc_start = 6U;                // start when fc is enabled (frames)
    u32  fc_stop = 4U;                 // stop when fc is enabled (frames)
    u32  atop_tot = VTSS_M_QSYS_ATOP_TOT_CFG_ATOP_TOT;

    for (q = 0; q < VTSS_PRIOS; q++) {
        if (conf->flow_control.pfc[q]) {
            pfc = TRUE;
            if (fc_gen || fc_obey) {
                VTSS_E("802.3x FC and 802.1Qbb PFC cannot both be enabled, chip port %u", port);
                return VTSS_RC_ERROR;
            }
        }
    }
    /* Configure 802.1Qbb PFC */
    VTSS_RC(fa_port_pfc(vtss_state, port, conf));

    /* If FC is enabled then set the FC WMs */
    if (pfc || fc_gen || fc_obey) {
        atop = wm_enc(20U * (VTSS_MAX_FRAME_LENGTH_STANDARD / FA_BUFFER_CELL_SZ));
        pause_start =
            wm_enc((u16)(fc_start * (VTSS_MAX_FRAME_LENGTH_STANDARD / FA_BUFFER_CELL_SZ)));
        pause_stop = wm_enc((u16)(fc_stop * (VTSS_MAX_FRAME_LENGTH_STANDARD / FA_BUFFER_CELL_SZ)));
        atop_tot = 0U; /* = VTSS_QSYS_ATOP controls tail drop alone */
    }

    /* No ingress drops in FC */
    REG_WRM(VTSS_QFWD_SWITCH_PORT_MODE(port),
            VTSS_F_QFWD_SWITCH_PORT_MODE_INGRESS_DROP_MODE(!(fc_gen || fc_obey)),
            VTSS_M_QFWD_SWITCH_PORT_MODE_INGRESS_DROP_MODE);

    /* Set Pause WM hysteresis */
    REG_WRM(VTSS_QSYS_PAUSE_CFG(port),
            VTSS_F_QSYS_PAUSE_CFG_PAUSE_START(pause_start) |
                VTSS_F_QSYS_PAUSE_CFG_PAUSE_STOP(pause_stop) | VTSS_F_QSYS_PAUSE_CFG_PAUSE_ENA(0),
            VTSS_M_QSYS_PAUSE_CFG_PAUSE_START | VTSS_M_QSYS_PAUSE_CFG_PAUSE_STOP |
                VTSS_M_QSYS_PAUSE_CFG_PAUSE_ENA); // enabled after reset

    /* Port ATOP. Frames are tail dropped when this WM is hit */
    REG_WRM(VTSS_QSYS_ATOP(port), VTSS_F_QSYS_ATOP_ATOP(atop), VTSS_M_QSYS_ATOP_ATOP);

    /*  When 'port ATOP' and 'common ATOP_TOT' are exceeded, tail dropping is
     * activated on port */
    REG_WRM(VTSS_QSYS_ATOP_TOT_CFG, VTSS_F_QSYS_ATOP_TOT_CFG_ATOP_TOT(atop_tot),
            VTSS_M_QSYS_ATOP_TOT_CFG_ATOP_TOT);

    /* Set SMAC of Pause frame */
    REG_WR(VTSS_DSM_MAC_ADDR_BASE_HIGH_CFG(port), vtss_u24_get(&smac[0]));
    REG_WR(VTSS_DSM_MAC_ADDR_BASE_LOW_CFG(port), vtss_u24_get(&smac[3]));

    /* Set HDX flowcontrol */
    REG_WRM(VTSS_DSM_MAC_CFG(port), VTSS_F_DSM_MAC_CFG_HDX_BACKPREASSURE(!conf->fdx),
            VTSS_M_DSM_MAC_CFG_HDX_BACKPREASSURE);

    /* Obey flowcontrol  */
    REG_WRM(VTSS_DSM_RX_PAUSE_CFG(port), VTSS_F_DSM_RX_PAUSE_CFG_RX_PAUSE_EN(fc_obey),
            VTSS_M_DSM_RX_PAUSE_CFG_RX_PAUSE_EN);

    /* Disable forward pressure when in fc (JIRA-UNG_FIREANT-17) */
    REG_WRM(VTSS_QSYS_FWD_PRESSURE(port),
            VTSS_F_QSYS_FWD_PRESSURE_FWD_PRESSURE_DIS((fc_gen || fc_obey)),
            VTSS_M_QSYS_FWD_PRESSURE_FWD_PRESSURE_DIS);

    /* Discard pause frame 01-80-C2-00-00-01 */
    REG_WRM(VTSS_ANA_CL_CAPTURE_BPDU_CFG(port),
            VTSS_F_ANA_CL_CAPTURE_BPDU_CFG_CPU_BPDU_REDIR_SEL(0xC),
            VTSS_M_ANA_CL_CAPTURE_BPDU_CFG_CPU_BPDU_REDIR_SEL);

    return VTSS_RC_OK;
}

/* Poll port until all memory is freed */
static vtss_rc fa_port_flush_poll(vtss_state_t *vtss_state, vtss_phys_port_no_t port)
{
    u32 value, resource, prio, delay_cnt = 0U;
#if VTSS_OPT_TRACE_ERROR
    char *failing_mem = "";
#endif
    u32 poll_cnt;

#if defined(VTSS_FEATURE_AFI_SWC)
    // Only do DST-MEM resource.
    // The reason not to do SRC-MEM poll is that if the AFI is having at least
    // one up-flow (with CL_DP == 0) on the port we are trying to flush, SRC-MEM
    // will never go to zero even though the flow has actually been stopped
    // (which it is by now).
    poll_cnt = 1U;
#else
    // Do both DST-MEM and SRC-MEM poll.
    poll_cnt = 2U;
#endif

    // Resource == 0: Memory tracked per source (SRC-MEM)
    // Resource == 1: Frame references tracked per source (SRC-REF)
    // Resource == 2: Memory tracked per destination (DST-MEM)
    // Resource == 3: Frame references tracked per destination. (DST-REF)

    while (TRUE) {
        BOOL empty = TRUE;

        for (resource = 0U; resource < poll_cnt; resource++) {
            // Start with DST-MEM (base == 2048) and if enabled, also check
            // SRC-MEM (base == 0).
#if defined(VTSS_FEATURE_AFI_SWC)
            u32 base = 2048U;
#else
            u32 base = (resource == 0U ? 2048U : 0U);
#endif
            base += (VTSS_PRIOS * port);

            for (prio = 0U; prio < VTSS_PRIOS; prio++) {
                REG_RD(VTSS_QRES_RES_STAT(base + prio), &value);
                if (value > 0U) {
#if VTSS_OPT_TRACE_ERROR
#if defined(VTSS_FEATURE_AFI_SWC)
                    failing_mem = "DST-MEM";
#else
                    failing_mem = resource == 0U ? "DST-MEM" : "SRC-MEM";
#endif
#endif
                    empty = FALSE;

                    // Here, it could be tempting to exit the loop, but because
                    // the registers are clear-on-read, we gotta continue, or it
                    // will take at least 8 or 16 VTSS_MSLEEP() calls to get out
                    // of this.
                }
            }
        }

        if (empty) {
            break;
        }

#if VTSS_OPT_LIGHT && !defined(VTSS_ARCH_LAIKA)
        // Drain the CPU DST Queue one frame at a time.
        // This will allow the port SRC MEM to be emptied into the CPU DST Queue.
        // For LMSTAX the frame extraction and port flush (this)
        // are running in the same thread therefore we need to
        // empty the CPU queues here
        if (delay_cnt > 100U) {
            u32                  present;
            vtss_packet_rx_grp_t grp;

            REG_RD(VTSS_DEVCPU_QS_XTR_DATA_PRESENT, &present);
            if (present != 0U) {
                grp = (vtss_packet_rx_grp_t)VTSS_OS_CTZ(present);
                (void)fa_rx_frame_discard_grp(vtss_state, grp);
            }
        }
#endif

        if (delay_cnt++ == 2000U) {
            u32           base, idx;
            lmu_fmt_buf_t buf;

            VTSS_FMT(buf, "QRES:RES_CTRL[chip-port = %u]:RES_STAT\n", port);
            for (resource = 0U; resource < 4U; resource++) {
                base = resource * 1024U + port * VTSS_PRIOS;
                for (prio = 0U; prio < VTSS_PRIOS; prio++) {
                    idx = base + prio;
                    REG_RD(VTSS_QRES_RES_STAT(idx), &value);
                    if (value > 0U) {
                        LMU_SS_FMT(&buf.ss, "res = %u, prio = %u => idx = %u val = %u\n", resource,
                                   prio, idx, value);
                    }
                }
            }

            VTSS_E("Flush timeout chip port %u. %s queue not empty\n%s", port, failing_mem, buf.s);
            break;
        }

        VTSS_MSLEEP(1);
    }

    return VTSS_RC_OK;
}

static inline vtss_rc fa_dev1g_rst_ctrl(vtss_state_t *vtss_state,
                                        u32           port,
                                        u32           clk_spd,
                                        BOOL          usx_pcs_rst,
                                        BOOL          pcs_rst,
                                        BOOL          mac_rst)
{
    u32 tgt = VTSS_TO_DEV2G5(port);
#if defined(VTSS_TO_DEVGMII_0)
    if (VTSS_PORT_IS_GMII(port)) {
        /* DEVGMII has no PCS, only speed selection and MAC resets */
        REG_WRM(VTSS_DEVGMII_DEV_RST_CTRL(tgt),
                VTSS_F_DEV1G_DEV_RST_CTRL_SPEED_SEL(clk_spd) |
                    VTSS_F_DEV1G_DEV_RST_CTRL_MAC_TX_RST(mac_rst) |
                    VTSS_F_DEV1G_DEV_RST_CTRL_MAC_RX_RST(mac_rst),
                VTSS_M_DEV1G_DEV_RST_CTRL_SPEED_SEL | VTSS_M_DEV1G_DEV_RST_CTRL_MAC_TX_RST |
                    VTSS_M_DEV1G_DEV_RST_CTRL_MAC_RX_RST);
        return VTSS_RC_OK;
    }
#endif
    u32 mask = VTSS_M_DEV1G_DEV_RST_CTRL_SPEED_SEL | VTSS_M_DEV1G_DEV_RST_CTRL_PCS_TX_RST |
               VTSS_M_DEV1G_DEV_RST_CTRL_PCS_RX_RST | VTSS_M_DEV1G_DEV_RST_CTRL_MAC_TX_RST |
               VTSS_M_DEV1G_DEV_RST_CTRL_MAC_RX_RST;
    u32 val = VTSS_F_DEV1G_DEV_RST_CTRL_SPEED_SEL(clk_spd) |
              VTSS_F_DEV1G_DEV_RST_CTRL_PCS_TX_RST(pcs_rst) |
              VTSS_F_DEV1G_DEV_RST_CTRL_PCS_RX_RST(pcs_rst) |
              VTSS_F_DEV1G_DEV_RST_CTRL_MAC_TX_RST(mac_rst) |
              VTSS_F_DEV1G_DEV_RST_CTRL_MAC_RX_RST(mac_rst);
#if !defined(VTSS_ARCH_LAIKA)
    mask |= VTSS_M_DEV1G_DEV_RST_CTRL_USX_PCS_TX_RST | VTSS_M_DEV1G_DEV_RST_CTRL_USX_PCS_RX_RST;
    val |= VTSS_F_DEV1G_DEV_RST_CTRL_USX_PCS_TX_RST(usx_pcs_rst) |
           VTSS_F_DEV1G_DEV_RST_CTRL_USX_PCS_RX_RST(usx_pcs_rst);
#endif
    REG_WRM(VTSS_DEV1G_DEV_RST_CTRL(tgt), val, mask);
    return VTSS_RC_OK;
}

/* Port disable and flush procedure */
static vtss_rc fa_port_flush(vtss_state_t        *vtss_state,
                             const vtss_port_no_t port_no,
                             BOOL                 high_speed_dev)
{
    u32               tgt = 0, port = VTSS_CHIP_PORT(port_no);
    vtss_port_speed_t spd = vtss_state->port.current_speed[port_no];
    u32  spd_prm = (spd == VTSS_SPEED_10M ? 1000U : spd == VTSS_SPEED_100M ? 100U : 10U);
    BOOL rgmii = port_is_rgmii(vtss_state, port_no);
    BOOL gmii = VTSS_PORT_IS_GMII(port);

    VTSS_I("Flush chip port: %u (%s device)", port, high_speed_dev ? "5/10/25G" : "2G5");

    if (high_speed_dev) {
#if defined(VTSS_TO_DEV10G_0)
        tgt = VTSS_TO_HIGH_DEV(port);
        /* 1: Reset the PCS Rx clock domain  */
        REG_WRM_SET(VTSS_DEV10G_DEV_RST_CTRL(tgt), VTSS_M_DEV10G_DEV_RST_CTRL_PCS_RX_RST);

        /* 2: Disable MAC frame reception */
        REG_WRM_CLR(VTSS_DEV10G_MAC_ENA_CFG(tgt), VTSS_M_DEV10G_MAC_ENA_CFG_RX_ENA);
#endif
    } else {
        tgt = VTSS_TO_DEV2G5(port);
        if (gmii) {
#if defined(VTSS_TO_DEVGMII_0)
            /* 2: Disable MAC frame reception (DEVGMII has no PCS) */
            REG_WRM_CLR(VTSS_DEVGMII_MAC_ENA_CFG(tgt), VTSS_M_DEV1G_MAC_ENA_CFG_RX_ENA);
#endif
        } else if (rgmii) {
#if defined(VTSS_ARCH_LAN969X)
            REG_WRM_CLR(VTSS_DEVRGMII_MAC_ENA_CFG(tgt), VTSS_M_DEVRGMII_MAC_ENA_CFG_RX_ENA);
#endif
        } else {
            /* 1: Reset the PCS Rx clock domain  */
            REG_WRM_SET(VTSS_DEV1G_DEV_RST_CTRL(tgt), VTSS_M_DEV1G_DEV_RST_CTRL_PCS_RX_RST);
            /* 2: Disable MAC frame reception */
            REG_WRM_CLR(VTSS_DEV1G_MAC_ENA_CFG(tgt), VTSS_M_DEV1G_MAC_ENA_CFG_RX_ENA);
        }
    }
    /* 3: Disable traffic being sent to or from switch port */
    REG_WRM_CLR(VTSS_QFWD_SWITCH_PORT_MODE(port), VTSS_M_QFWD_SWITCH_PORT_MODE_PORT_ENA);

    /* 4: Disable dequeuing from the egress queues  */
    REG_WRM_SET(VTSS_HSCH_PORT_MODE(port), VTSS_M_HSCH_PORT_MODE_DEQUEUE_DIS);

    /* 5: Disable Flowcontrol */
    REG_WRM(VTSS_QSYS_PAUSE_CFG(port), VTSS_F_QSYS_PAUSE_CFG_PAUSE_STOP(0xffeU),
            VTSS_M_QSYS_PAUSE_CFG_PAUSE_STOP);

    /* 5.1: Disable PFC */
    /* REG_WRM_CLR(VTSS_QRES_RES_QOS_ADV_PFC_CFG(port),
     * VTSS_M_QRES_RES_QOS_ADV_PFC_CFG_TX_PFC_ENA); */

    /* 6: Wait a worst case time 8ms (jumbo/10Mbit) *\/ */
    VTSS_NSLEEP(8000U * spd_prm);

    /* 7: Flush the queues accociated with the port */
    REG_WRM(VTSS_HSCH_FLUSH_CTRL,
            VTSS_F_HSCH_FLUSH_CTRL_FLUSH_PORT(port) | VTSS_F_HSCH_FLUSH_CTRL_FLUSH_DST(1) |
                VTSS_F_HSCH_FLUSH_CTRL_FLUSH_SRC(1) | VTSS_F_HSCH_FLUSH_CTRL_FLUSH_ENA(1),
            VTSS_M_HSCH_FLUSH_CTRL_FLUSH_PORT | VTSS_M_HSCH_FLUSH_CTRL_FLUSH_DST |
                VTSS_M_HSCH_FLUSH_CTRL_FLUSH_SRC | VTSS_M_HSCH_FLUSH_CTRL_FLUSH_ENA);

    /* 8: Enable dequeuing from the egress queues */
    REG_WRM_CLR(VTSS_HSCH_PORT_MODE(port), VTSS_M_HSCH_PORT_MODE_DEQUEUE_DIS);

    /* 9: Wait until flushing is complete */
    VTSS_RC(fa_port_flush_poll(vtss_state, port))

    /* 10: Reset the  MAC clock domain */
    if (high_speed_dev) {
#if defined(VTSS_TO_DEV10G_0)
        REG_WRM(VTSS_DEV10G_DEV_RST_CTRL(tgt),
                VTSS_F_DEV10G_DEV_RST_CTRL_PCS_TX_RST(1) |
                    VTSS_F_DEV10G_DEV_RST_CTRL_MAC_RX_RST(1) |
                    VTSS_F_DEV10G_DEV_RST_CTRL_MAC_TX_RST(1),
                VTSS_M_DEV10G_DEV_RST_CTRL_PCS_TX_RST | VTSS_M_DEV10G_DEV_RST_CTRL_MAC_RX_RST |
                    VTSS_M_DEV10G_DEV_RST_CTRL_MAC_TX_RST);
#endif
    } else {
        if (gmii || !rgmii) {
#if defined(VTSS_OPT_FPGA)
            // PCS reset may cause problems for the FPGA SerDes
            BOOL pcs_rst = FALSE;
#else
            BOOL pcs_rst = TRUE;
#endif
            (void)fa_dev1g_rst_ctrl(vtss_state, port, 3U, TRUE, pcs_rst, TRUE);
        }
    }

    /* 11: Clear flushing */
    REG_WRM(VTSS_HSCH_FLUSH_CTRL,
            VTSS_F_HSCH_FLUSH_CTRL_FLUSH_PORT(port) | VTSS_F_HSCH_FLUSH_CTRL_FLUSH_ENA(0),
            VTSS_M_HSCH_FLUSH_CTRL_FLUSH_PORT | VTSS_M_HSCH_FLUSH_CTRL_FLUSH_ENA);

    if (high_speed_dev) {
#if defined(VTSS_TO_DEV10G_0)
        /* 12: Disable 10G PCS */
        REG_WRM_CLR(VTSS_PCS_10GBASE_R_PCS_CFG(VTSS_TO_PCS_TGT(port)),
                    VTSS_M_PCS_10GBASE_R_PCS_CFG_PCS_ENA);

        if (VTSS_PORT_IS_25G(port)) {
            /* Disable 25G PCS */
            REG_WRM_CLR(VTSS_DEV10G_PCS25G_CFG(tgt), VTSS_M_DEV10G_PCS25G_CFG_PCS25G_ENA);
        }
#endif
    }

    if (!rgmii && !gmii) {
        REG_WRM_CLR(VTSS_DEV1G_PCS1G_CFG(tgt), VTSS_M_DEV1G_PCS1G_CFG_PCS_ENA);
        REG_WRM_CLR(VTSS_DEV1G_PCS_FX100_CFG(tgt), VTSS_M_DEV1G_PCS_FX100_CFG_PCS_ENA);
    }

    /* The port is now flushed and disabled  */

    return VTSS_RC_OK;
}

// Only flush if the MAC/PCS must be quiesced (a flush disturbs other RedBox ports on LAN969x)
static BOOL fa_port_flush_needed(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];

    if (vtss_state->port.current_if_type[port_no] == VTSS_PORT_INTERFACE_NO_CONNECTION) {
        // Already disabled
        return FALSE;
    }

    if (vtss_state->port.current_pd[port_no]) {
        // Powered down, so already quiesced
        return FALSE;
    }

#if defined(VTSS_FEATURE_MAC_SEC)
    // MACsec must not be enabled/disabled with frames in flight
    if (vtss_state->mac_sec.enable[port_no] != vtss_state->port.current_mac_sec[port_no]) {
        return TRUE;
    }
#endif

    // MAC/PCS/Serdes setup changes
    return conf->if_type != vtss_state->port.current_if_type[port_no] ||
           conf->speed != vtss_state->port.current_speed[port_no] ||
           conf->serdes.media_type != vtss_state->port.current_mt[port_no];
}

// Power down serdes TX driver and set RX PCS in reset
static vtss_rc fa_sd_power_save(vtss_state_t        *vtss_state,
                                const vtss_port_no_t port_no,
                                BOOL                 power_down)
{
    u32  indx, type, sd_tgt, p, port = VTSS_CHIP_PORT(port_no);
    BOOL pd_serdes = (vtss_fa_port2sd(vtss_state, port_no, &indx, &type) == VTSS_RC_OK);

    // Only power down a lane shared by several ports (e.g. a QSGMII/QXGMII/
    // SGMII_CISCO quad) once every other active port using that same lane has
    // also been powered down.
    if (power_down && pd_serdes) {
        for (p = VTSS_PORT_NO_START; p < vtss_state->port_count; p++) {
            u32 p_indx, p_type;

            if (p == port_no || vtss_state->port.conf[p].power_down) {
                continue;
            }
            if ((vtss_fa_port2sd(vtss_state, p, &p_indx, &p_type) == VTSS_RC_OK) &&
                (p_indx == indx) && (p_type == type)) {
                pd_serdes = FALSE;
                break;
            }
        }
    }

    if (pd_serdes) {
#if !defined(VTSS_ARCH_LAIKA) && !defined(VTSS_ARCH_LAN932X)
        if (type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
            sd_tgt = VTSS_TO_SD25G_LANE(indx);
            DEV_WRM(DEV_RST_CTRL, port, VTSS_F_DEV10G_DEV_RST_CTRL_PCS_TX_RST(power_down),
                    VTSS_M_DEV10G_DEV_RST_CTRL_PCS_TX_RST);
            VTSS_MSLEEP(1);
            REG_WRM(VTSS_SD25G_TARGET_LANE_04(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_04_LN_CFG_PD_DRIVER(power_down),
                    VTSS_M_SD25G_TARGET_LANE_04_LN_CFG_PD_DRIVER);
#endif
        } else {
            // 6G and 10G
            if (type == FA_SERDES_TYPE_6G) {
                sd_tgt = VTSS_TO_SD6G_LANE(indx);
            } else {
                sd_tgt = VTSS_TO_SD10G_LANE(indx);
            }
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_06(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_06_CFG_PD_DRIVER(power_down),
                    VTSS_M_SD10G_LANE_TARGET_LANE_06_CFG_PD_DRIVER);
        }
#elif defined(VTSS_ARCH_LAN932X)
        (void)sd_tgt;
        VTSS_RC(hb_sd_tx_power_down(vtss_state, indx, power_down));
#else
        (void)sd_tgt;
#endif
    }

    if (power_down && !VTSS_PORT_IS_GMII(port)) { // Covers shadow and primary ports
        DEV_WRM(DEV_RST_CTRL, port, VTSS_F_DEV1G_DEV_RST_CTRL_PCS_RX_RST(1),
                VTSS_M_DEV1G_DEV_RST_CTRL_PCS_RX_RST);
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_usxgmii_enable(vtss_state_t        *vtss_state,
                                 const vtss_port_no_t port_no,
                                 BOOL                 dev_high)
{
    u32 port = VTSS_CHIP_PORT(port_no);
    u32 tgt = dev_high ? VTSS_TO_HIGH_DEV(port) : VTSS_TO_DEV2G5(port);

    if (vtss_state->port.current_if_type[port_no] == VTSS_PORT_INTERFACE_QXGMII ||
        vtss_state->port.current_if_type[port_no] == VTSS_PORT_INTERFACE_USXGMII) {
        return VTSS_RC_OK; // Already done
    }

    if (!dev_high) {
#if !defined(VTSS_ARCH_LAIKA)
        REG_WRM(VTSS_DEV1G_USXGMII_RX_RADAPT_CFG(tgt),
                VTSS_F_DEV1G_USXGMII_RX_RADAPT_CFG_RX_RADAPT_ADD_LVL(3) |
                    VTSS_F_DEV1G_USXGMII_RX_RADAPT_CFG_RX_RADAPT_DROP_LVL(7) |
                    VTSS_F_DEV1G_USXGMII_RX_RADAPT_CFG_RX_RADAPT_MIN_IFG(1),
                VTSS_M_DEV1G_USXGMII_RX_RADAPT_CFG_RX_RADAPT_ADD_LVL |
                    VTSS_M_DEV1G_USXGMII_RX_RADAPT_CFG_RX_RADAPT_DROP_LVL |
                    VTSS_M_DEV1G_USXGMII_RX_RADAPT_CFG_RX_RADAPT_MIN_IFG);

        REG_WRM(VTSS_DEV1G_USXGMII_TX_RADAPT_CFG(tgt),
                VTSS_F_DEV1G_USXGMII_TX_RADAPT_CFG_TX_LF_GEN_DIS(0) |
                    VTSS_F_DEV1G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_ADD_LVL(2) |
                    VTSS_F_DEV1G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_DROP_LVL(6) |
                    VTSS_F_DEV1G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_MIN_IFG(1),
                VTSS_M_DEV1G_USXGMII_TX_RADAPT_CFG_TX_LF_GEN_DIS |
                    VTSS_M_DEV1G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_ADD_LVL |
                    VTSS_M_DEV1G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_DROP_LVL |
                    VTSS_M_DEV1G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_MIN_IFG);

        REG_WRM(VTSS_DEV1G_USXGMII_ANEG_CFG(tgt),
                VTSS_F_DEV1G_USXGMII_ANEG_CFG_ADV_ABILITY(0xd801) |
                    VTSS_F_DEV1G_USXGMII_ANEG_CFG_LINK_TIMER(1008) | // 1.6ms
                    VTSS_F_DEV1G_USXGMII_ANEG_CFG_ANEG_ENA(1) |
                    VTSS_F_DEV1G_USXGMII_ANEG_CFG_SW_RESOLVE_ENA(1),
                VTSS_M_DEV1G_USXGMII_ANEG_CFG_ADV_ABILITY |
                    VTSS_M_DEV1G_USXGMII_ANEG_CFG_LINK_TIMER |
                    VTSS_M_DEV1G_USXGMII_ANEG_CFG_ANEG_ENA |
                    VTSS_M_DEV1G_USXGMII_ANEG_CFG_SW_RESOLVE_ENA);

        REG_WRM(VTSS_DEV1G_USXGMII_GMII_XGMII_MAP_CFG(tgt),
                VTSS_F_DEV1G_USXGMII_GMII_XGMII_MAP_CFG_LFS_MODE_ENA(0) | // Need to disable LFS to
                                                                          // work against ML
                    VTSS_F_DEV1G_USXGMII_GMII_XGMII_MAP_CFG_LFS_MAX_NON_FAULT_SEQ(127) |
                    VTSS_F_DEV1G_USXGMII_GMII_XGMII_MAP_CFG_LFS_MAX_FAULT_SEQ(3),
                VTSS_M_DEV1G_USXGMII_GMII_XGMII_MAP_CFG_LFS_MODE_ENA |
                    VTSS_M_DEV1G_USXGMII_GMII_XGMII_MAP_CFG_LFS_MAX_NON_FAULT_SEQ |
                    VTSS_M_DEV1G_USXGMII_GMII_XGMII_MAP_CFG_LFS_MAX_FAULT_SEQ);

#endif
#if defined(VTSS_TO_DEV10G_0)
    } else {
        REG_WRM(VTSS_DEV10G_USXGMII_TX_RADAPT_CFG(tgt),
                VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_ADD_LVL(4) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_DROP_LVL(8) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_MIN_IFG(1) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_FIFO_FLUSH(0) |
                    VTSS_F_DEV10G_USXGMII_TX_RADAPT_CFG_TX_LF_GEN_DIS(1),
                VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_ADD_LVL |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_DROP_LVL |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_MIN_IFG |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_RADAPT_FIFO_FLUSH |
                    VTSS_M_DEV10G_USXGMII_TX_RADAPT_CFG_TX_LF_GEN_DIS);

        REG_WRM(VTSS_DEV10G_USXGMII_ANEG_CFG(tgt),
                VTSS_F_DEV10G_USXGMII_ANEG_CFG_ADV_ABILITY(0xd601) |
                    VTSS_F_DEV10G_USXGMII_ANEG_CFG_LINK_TIMER(1008) | // 1.6ms
                    VTSS_F_DEV10G_USXGMII_ANEG_CFG_ANEG_ENA(1) |
                    VTSS_F_DEV10G_USXGMII_ANEG_CFG_ANEG_RESTART_ONE_SHOT(1) |
                    VTSS_F_DEV10G_USXGMII_ANEG_CFG_SW_RESOLVE_ENA(1),
                VTSS_M_DEV10G_USXGMII_ANEG_CFG_ADV_ABILITY |
                    VTSS_M_DEV10G_USXGMII_ANEG_CFG_LINK_TIMER |
                    VTSS_M_DEV10G_USXGMII_ANEG_CFG_ANEG_ENA |
                    VTSS_M_DEV10G_USXGMII_ANEG_CFG_ANEG_RESTART_ONE_SHOT |
                    VTSS_M_DEV10G_USXGMII_ANEG_CFG_SW_RESOLVE_ENA);
#endif
    }

    return VTSS_RC_OK;
}

#if defined(VTSS_ARCH_LAN969X)
static vtss_rc fa_rgmii_setup(vtss_state_t         *vtss_state,
                              vtss_port_no_t        port_no,
                              vtss_port_interface_t mode,
                              vtss_port_speed_t     speed,
                              BOOL                  fdx)
{
    bool tx_delay = FALSE;
    bool rx_delay = FALSE;
    u32  inst, spd, i, base, port = VTSS_CHIP_PORT(port_no);
    BOOL rmii = (mode == VTSS_PORT_INTERFACE_RMII);

    if (port == 28U) {
        inst = 0U;
        base = 18; // GPIO 60-65 are at index 18-23
    } else if (port == 29U) {
        inst = 1U;
        base = 6; // GPIO 48-53 are at index 6-11
    } else {
        VTSS_E("illegal rgmii port %d", port);
        return VTSS_RC_ERROR;
    }

    if (rmii) {
        // Drive strength
        for (i = 0; i < 6U; i++) {
            REG_WRM(VTSS_HSIOWRAP_GPIO_CFG(base + i), VTSS_F_HSIOWRAP_GPIO_CFG_DS(1),
                    VTSS_M_HSIOWRAP_GPIO_CFG_DS);
        }
        REG_WR(VTSS_HSIOWRAP_RMII_CFG(inst),
               VTSS_F_HSIOWRAP_RMII_CFG_RMII_REF_CLK_SEL(0) |
                   VTSS_F_HSIOWRAP_RMII_CFG_RMII_CFG_TX_EDGE(0) |
                   VTSS_F_HSIOWRAP_RMII_CFG_RMII_FDX_CFG(fdx) |
                   VTSS_F_HSIOWRAP_RMII_CFG_RMII_SPEED_CFG(speed == VTSS_SPEED_100M ? 1 : 0) |
                   VTSS_F_HSIOWRAP_RMII_CFG_RMII_TX_RST(0) |
                   VTSS_F_HSIOWRAP_RMII_CFG_RMII_RX_RST(0) | VTSS_F_HSIOWRAP_RMII_CFG_RMII_ENA(1));
    } else {
        spd = (speed == VTSS_SPEED_10M ? 3U : speed == VTSS_SPEED_100M ? 2U : 1U);

        REG_WRM(VTSS_HSIOWRAP_RGMII_CFG(inst),
                VTSS_F_HSIOWRAP_RGMII_CFG_TX_CLK_CFG(spd) |
                    VTSS_F_HSIOWRAP_RGMII_CFG_RGMII_TX_RST(0) |
                    VTSS_F_HSIOWRAP_RGMII_CFG_RGMII_RX_RST(0),
                VTSS_M_HSIOWRAP_RGMII_CFG_TX_CLK_CFG | VTSS_M_HSIOWRAP_RGMII_CFG_RGMII_TX_RST |
                    VTSS_M_HSIOWRAP_RGMII_CFG_RGMII_RX_RST);

        if (mode == VTSS_PORT_INTERFACE_RGMII || mode == VTSS_PORT_INTERFACE_RGMII_ID ||
            mode == VTSS_PORT_INTERFACE_RGMII_TXID) {
            tx_delay = TRUE;
        }

        if (mode == VTSS_PORT_INTERFACE_RGMII_ID || mode == VTSS_PORT_INTERFACE_RGMII_RXID) {
            rx_delay = TRUE;
        }
        // RX:
        REG_WRM(VTSS_HSIOWRAP_DLL_CFG(inst, 0),
                VTSS_F_HSIOWRAP_DLL_CFG_DLL_CLK_SEL(3) | VTSS_F_HSIOWRAP_DLL_CFG_DLL_ENA(1) |
                    VTSS_F_HSIOWRAP_DLL_CFG_DLL_RST(0) |
                    VTSS_F_HSIOWRAP_DLL_CFG_DLL_CLK_ENA(rx_delay),
                VTSS_M_HSIOWRAP_DLL_CFG_DLL_CLK_SEL | VTSS_M_HSIOWRAP_DLL_CFG_DLL_ENA |
                    VTSS_M_HSIOWRAP_DLL_CFG_DLL_RST | VTSS_M_HSIOWRAP_DLL_CFG_DLL_CLK_ENA);

        // TX:
        REG_WRM(VTSS_HSIOWRAP_DLL_CFG(inst, 1),
                VTSS_F_HSIOWRAP_DLL_CFG_DLL_CLK_SEL(3) | VTSS_F_HSIOWRAP_DLL_CFG_DLL_ENA(1) |
                    VTSS_F_HSIOWRAP_DLL_CFG_DLL_RST(0) |
                    VTSS_F_HSIOWRAP_DLL_CFG_DLL_CLK_ENA(tx_delay),
                VTSS_M_HSIOWRAP_DLL_CFG_DLL_CLK_SEL | VTSS_M_HSIOWRAP_DLL_CFG_DLL_ENA |
                    VTSS_M_HSIOWRAP_DLL_CFG_DLL_RST | VTSS_M_HSIOWRAP_DLL_CFG_DLL_CLK_ENA);
    }
    REG_WRM(VTSS_HSIOWRAP_XMII_CFG(inst == 0U ? 1U : 0U), // XMII_CFG index is swapped
            VTSS_F_HSIOWRAP_XMII_CFG_GPIO_XMII_CFG(1), VTSS_M_HSIOWRAP_XMII_CFG_GPIO_XMII_CFG);

    return VTSS_RC_OK;
}
#elif defined(VTSS_ARCH_LAN932X)
/* GMII_CFG.TX_CLK_SEL: 1 = the clock is received from the PHY (MII TX_CLK or
 * RMII REF_CLK), 0 = the MAC generates the RMII REF_CLK. */
static u32 hb_xmii_tx_clk_sel(vtss_state_t         *vtss_state,
                              vtss_port_no_t        port_no,
                              vtss_port_interface_t mode)
{
    if (mode == VTSS_PORT_INTERFACE_MII) {
        return 1U;
    }
    if (mode == VTSS_PORT_INTERFACE_RMII) {
        switch (vtss_state->port.hw_conf[port_no].rmii_ref_clk) {
        case VTSS_PORT_RMII_REF_CLK_PHY:
        case VTSS_PORT_RMII_REF_CLK_EXTERNAL: return 1U;
        default:                              return 0U;
        }
    }
    return 0U;
}

/* GMII_CFG.GMIIMODE of an xMII interface */
static u32 hb_xmii_gmiimode(vtss_port_interface_t mode)
{
    switch (mode) {
    case VTSS_PORT_INTERFACE_MII:  return 2U;
    case VTSS_PORT_INTERFACE_RMII: return 4U;
    default:                       return 3U; /* RGMII variants */
    }
}

/* GMII_CFG replication used by an interface on a chip port. The replications
 * are per GMII converter, not per chip port, so a device that can use more
 * than one interface (e.g. D14 as xMII or OA3P) has more than one:
 *  0- 3: INTERNAL_T1 (Etna)   D8-D11
 *  4- 5: INTERNAL_T1 (Gramos) D16-D17
 *  6- 9: OA3P-0..3            D4-D7
 * 10-13: OA3P-4..7            D14-D17
 * 14-17: xMII-0..3            D12-D15
 * Returns FALSE if the interface does not use a GMII converter. */
static BOOL hb_gmii_cfg_idx(u32 port, vtss_port_interface_t mode, u32 *idx)
{
    switch (mode) {
    case VTSS_PORT_INTERFACE_INTERNAL_T1:
        if (port >= 8U && port <= 11U) {
            *idx = port - 8U;
        } else if (port == 16U || port == 17U) {
            *idx = 4U + port - 16U;
        } else {
            return FALSE;
        }
        return TRUE;
    case VTSS_PORT_INTERFACE_OA3P:
        if (port >= 4U && port <= 7U) {
            *idx = 6U + port - 4U;
        } else if (port >= 14U && port <= 17U) {
            *idx = 10U + port - 14U;
        } else {
            return FALSE;
        }
        return TRUE;
    case VTSS_PORT_INTERFACE_MII:
    case VTSS_PORT_INTERFACE_RMII:
    case VTSS_PORT_INTERFACE_RGMII:
    case VTSS_PORT_INTERFACE_RGMII_ID:
    case VTSS_PORT_INTERFACE_RGMII_RXID:
    case VTSS_PORT_INTERFACE_RGMII_TXID:
        if (port >= 12U && port <= 15U) {
            *idx = 14U + port - 12U;
            return TRUE;
        }
        return FALSE;
    default: return FALSE;
    }
}

/* Set GMII_CFG.GMIIMODE and TX_CLK_SEL of the GMII converter of a port:
 * D4-D7, D14-D17 OA3P                 : MII, clock from the OA3P
 * D8-D11         INTERNAL_T1 (Etna)   : GMII at 1G, MII at 10/100M, clock from the PHY
 * D16-D17        INTERNAL_T1 (Gramos) : MII, clock from the PHY
 * D12-D15        MII/RMII/RGMII       : xMII mode of the interface
 * Other ports and interfaces (e.g. SGMII/QSGMII on D4-D7) are not touched.
 * GMII_LINK_SPEED is also set, unless speed is VTSS_SPEED_UNDEFINED (e.g. when
 * called from port_hw_conf_set, before the port speed is known), in which
 * case the current link speed is left untouched and the Etna ports use GMII. */
static vtss_rc hb_gmii_cfg_mode_set(vtss_state_t         *vtss_state,
                                    vtss_port_no_t        port_no,
                                    vtss_port_interface_t mode,
                                    vtss_port_speed_t     speed)
{
    u32 port = VTSS_CHIP_PORT(port_no);
    u32 idx, gmiimode, tx_clk_sel, value, mask;

    if (!hb_gmii_cfg_idx(port, mode, &idx)) {
        return VTSS_RC_OK;
    }

    switch (mode) {
    case VTSS_PORT_INTERFACE_OA3P:
        gmiimode = 2U; /* MII */
        tx_clk_sel = 1U;
        break;
    case VTSS_PORT_INTERFACE_INTERNAL_T1:
        /* The Etna PHYs use GMII at 1G and MII at 10/100M. If the speed is
         * not known yet, use GMII. */
        gmiimode = (port <= 11U && speed != VTSS_SPEED_10M && speed != VTSS_SPEED_100M)
                       ? 1U /* GMII */
                       : 2U /* MII */;
        tx_clk_sel = 1U;
        break;
    default:
        gmiimode = hb_xmii_gmiimode(mode);
        tx_clk_sel = hb_xmii_tx_clk_sel(vtss_state, port_no, mode);
        break;
    }

    value = VTSS_F_HSIO_WRAP_GMII_CFG_GMIIMODE(gmiimode) |
            VTSS_F_HSIO_WRAP_GMII_CFG_TX_CLK_SEL(tx_clk_sel);
    mask = VTSS_M_HSIO_WRAP_GMII_CFG_GMIIMODE | VTSS_M_HSIO_WRAP_GMII_CFG_TX_CLK_SEL;

    if (speed != VTSS_SPEED_UNDEFINED) {
        u32 spd = (speed == VTSS_SPEED_10M ? 0U : speed == VTSS_SPEED_100M ? 1U : 2U);

        value |= VTSS_F_HSIO_WRAP_GMII_CFG_GMII_LINK_SPEED(spd);
        mask |= VTSS_M_HSIO_WRAP_GMII_CFG_GMII_LINK_SPEED;
    }

    REG_WRM(VTSS_HSIO_WRAP_GMII_CFG(idx), value, mask);
    return VTSS_RC_OK;
}

static vtss_rc hb_rgmii_setup(vtss_state_t         *vtss_state,
                              vtss_port_no_t        port_no,
                              vtss_port_interface_t mode,
                              vtss_port_speed_t     speed,
                              BOOL                  fdx)
{
    u32 port = VTSS_CHIP_PORT(port_no), idx;

    (void)fdx;

    if (!hb_gmii_cfg_idx(port, mode, &idx)) {
        VTSS_E("illegal xmii port %d", port);
        return VTSS_RC_ERROR;
    }

    {
        u32  gmiimode = hb_xmii_gmiimode(mode), spd;
        bool tx_delay = FALSE;

        spd = (speed == VTSS_SPEED_10M ? 0U : speed == VTSS_SPEED_100M ? 1U : 2U);

        /* RGMII means no internal delay in the MAC, the PHY adds the delays */
        if (mode == VTSS_PORT_INTERFACE_RGMII_TXID) {
            tx_delay = TRUE;
        }

        /* The GTX delay is applied as twice the value written in GMII_GTX_DELAY, so 1 gives
         * the 2 ns RGMII TX clock delay and 0 gives no delay */
        REG_WRM(VTSS_HSIO_WRAP_GMII_CFG(idx),
                VTSS_F_HSIO_WRAP_GMII_CFG_GMIIMODE(gmiimode) |
                    VTSS_F_HSIO_WRAP_GMII_CFG_GMII_GTX_DELAY(tx_delay ? 1U : 0U) |
                    VTSS_F_HSIO_WRAP_GMII_CFG_PAD_RX_DELAY(0U) |
                    VTSS_F_HSIO_WRAP_GMII_CFG_TX_CLK_SEL(hb_xmii_tx_clk_sel(vtss_state, port_no,
                                                                            mode)) |
                    VTSS_F_HSIO_WRAP_GMII_CFG_GMII_LINK_SPEED(spd),
                VTSS_M_HSIO_WRAP_GMII_CFG_GMIIMODE | VTSS_M_HSIO_WRAP_GMII_CFG_GMII_GTX_DELAY |
                    VTSS_M_HSIO_WRAP_GMII_CFG_PAD_RX_DELAY | VTSS_M_HSIO_WRAP_GMII_CFG_TX_CLK_SEL |
                    VTSS_M_HSIO_WRAP_GMII_CFG_GMII_LINK_SPEED);
    }

    return VTSS_RC_OK;
}
#endif

/* Configuration of the 2G5 device (dev1G architecture) */
static vtss_rc fa_port_conf_2g5_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_conf_t  *conf = &vtss_state->port.conf[port_no];
    u32                port = VTSS_CHIP_PORT(port_no);
    u32                tx_gap, hdx_gap_1 = 0U, hdx_gap_2 = 0U;
    vtss_port_speed_t  speed = conf->speed;
    u32                value;
    BOOL               fdx = conf->fdx;
    BOOL               sgmii = FALSE, pcs_100fx = FALSE, pcs_usx = FALSE, rgmii = FALSE;
    BOOL               gmii = VTSS_PORT_IS_GMII(port);
    u32                tgt = VTSS_TO_DEV2G5(port), clk_spd = 0U;
    vtss_serdes_mode_t serdes_mode = VTSS_SERDES_MODE_SGMII;
    u32                sd_indx = vtss_fa_sd_lane_indx(vtss_state, port_no);

    switch (conf->if_type) {
    case VTSS_PORT_INTERFACE_SERDES:
    case VTSS_PORT_INTERFACE_VAUI:
        serdes_mode = (speed == VTSS_SPEED_2500M ? VTSS_SERDES_MODE_2G5 : VTSS_SERDES_MODE_SGMII);
        break;
    case VTSS_PORT_INTERFACE_SGMII:
    case VTSS_PORT_INTERFACE_SGMII_2G5:
        serdes_mode = (speed == VTSS_SPEED_2500M ? VTSS_SERDES_MODE_2G5 : VTSS_SERDES_MODE_SGMII);
        sgmii = TRUE;
        break;
    case VTSS_PORT_INTERFACE_GMII:
    case VTSS_PORT_INTERFACE_MII:
    case VTSS_PORT_INTERFACE_RMII:
    case VTSS_PORT_INTERFACE_RGMII:
    case VTSS_PORT_INTERFACE_RGMII_RXID:
    case VTSS_PORT_INTERFACE_RGMII_TXID:
    case VTSS_PORT_INTERFACE_RGMII_ID:
    case VTSS_PORT_INTERFACE_OA3P:
    case VTSS_PORT_INTERFACE_INTERNAL_T1:
        /* MAC only, no SERDES or PCS1G config */
        rgmii = TRUE;
        break;
    case VTSS_PORT_INTERFACE_SGMII_CISCO:
        serdes_mode = VTSS_SERDES_MODE_SGMII;
        sgmii = TRUE;
        break;
    case VTSS_PORT_INTERFACE_100FX:
        serdes_mode = VTSS_SERDES_MODE_100FX;
        pcs_100fx = TRUE;
        break;
    case VTSS_PORT_INTERFACE_QSGMII: // Normal QSGMII
        serdes_mode = VTSS_SERDES_MODE_QSGMII;
        sgmii = TRUE;
        break;
    case VTSS_PORT_INTERFACE_USGMII: // 8x1G, X-mode (ala 2 x QSGMII) 10G Serdes
        serdes_mode = VTSS_SERDES_MODE_USGMII;
        sgmii = TRUE;
        break;
    case VTSS_PORT_INTERFACE_QXGMII: // 4x2G5 R-mode, 10G Serdes
        serdes_mode = VTSS_SERDES_MODE_QXGMII;
        pcs_usx = TRUE;
        break;
    case VTSS_PORT_INTERFACE_DXGMII_5G: // 2x2G5 F-mode, 5G Serdes
        serdes_mode = VTSS_SERDES_MODE_DXGMII_5G;
        pcs_usx = TRUE;
        break;
    default: VTSS_E("Interface type not supported"); break;
    }
    if (gmii && !rgmii) {
        VTSS_E("port %u: DEVGMII only supports MAC-only interfaces", port);
        return VTSS_RC_ERROR;
    }
    switch (speed) {
    case VTSS_SPEED_10M:   clk_spd = 0U; break;
    case VTSS_SPEED_100M:  clk_spd = 1U; break;
    case VTSS_SPEED_1G:    clk_spd = 2U; break;
    case VTSS_SPEED_2500M: clk_spd = pcs_usx ? 6U : 2U; break;
    default:               VTSS_E("Speed not supported"); break;
    }

    if (vtss_state->port.serdes_mode[port_no] == VTSS_SERDES_MODE_QSGMII) {
        switch (conf->if_type) {
        case VTSS_PORT_INTERFACE_SERDES:
        case VTSS_PORT_INTERFACE_SGMII_CISCO:
            serdes_mode = VTSS_SERDES_MODE_QSGMII; // Do not change the Serdes mode
            break;
        default:
            // Empty on purpose
            break;
        }
    }

    /* Enable the Serdes if disabled */
    if (!rgmii && (vtss_state->port.sd28_mode[sd_indx] == VTSS_SERDES_MODE_DISABLE)) {
        VTSS_RC(fa_serdes_set(vtss_state, port_no, serdes_mode));
    }

    /* Port disable and flush procedure, skip if not needed */
    if (fa_port_flush_needed(vtss_state, port_no)) {
        VTSS_RC(fa_port_flush(vtss_state, port_no, FALSE));
    }

    /* Configure the Serdes Macro to 'serdes_mode' */
    if (!rgmii && (serdes_mode != vtss_state->port.sd28_mode[sd_indx])) {
        VTSS_RC(fa_serdes_set(vtss_state, port_no, serdes_mode));
    }

    /* Enable ASM/DSM 1G/2Gg5 counters */
    REG_WRM(VTSS_ASM_PORT_CFG(port), VTSS_F_ASM_PORT_CFG_CSC_STAT_DIS(0),
            VTSS_M_ASM_PORT_CFG_CSC_STAT_DIS);

    REG_WRM(VTSS_DSM_BUF_CFG(port), VTSS_F_DSM_BUF_CFG_CSC_STAT_DIS(0),
            VTSS_M_DSM_BUF_CFG_CSC_STAT_DIS);

    /* Bugzilla 4388: disabling frame aging when in HDX */
    REG_WRM_CTL(VTSS_HSCH_PORT_MODE(port), !fdx, VTSS_M_HSCH_PORT_MODE_AGE_DIS);

    /* GIG/FDX mode */
#if defined(VTSS_ARCH_LAN969X)
    if (rgmii) {
        REG_WRM(VTSS_DEVRGMII_MAC_MODE_CFG(tgt),
                VTSS_F_DEVRGMII_MAC_MODE_CFG_GIGA_MODE_ENA(1) |
                    VTSS_F_DEVRGMII_MAC_MODE_CFG_FDX_ENA(fdx),
                VTSS_M_DEVRGMII_MAC_MODE_CFG_GIGA_MODE_ENA | VTSS_M_DEVRGMII_MAC_MODE_CFG_FDX_ENA);
    } else
#endif
    {
        DEV1G_WRM(MAC_MODE_CFG, port,
                  VTSS_F_DEV1G_MAC_MODE_CFG_GIGA_MODE_ENA(1) |
                      VTSS_F_DEV1G_MAC_MODE_CFG_FDX_ENA(fdx),
                  VTSS_M_DEV1G_MAC_MODE_CFG_GIGA_MODE_ENA | VTSS_M_DEV1G_MAC_MODE_CFG_FDX_ENA);
    }

    /* HDX gap 1 */
    if (conf->frame_gaps.hdx_gap_1 == VTSS_FRAME_GAP_DEFAULT) {
        hdx_gap_1 = (speed == VTSS_SPEED_100M ? 1U : speed == VTSS_SPEED_10M ? 2U : 0U);
    } else {
        hdx_gap_1 = conf->frame_gaps.hdx_gap_1;
    }
    /* HDX gap 2 */
    if (conf->frame_gaps.hdx_gap_2 == VTSS_FRAME_GAP_DEFAULT) {
        hdx_gap_2 = (speed == VTSS_SPEED_100M ? 4U : speed == VTSS_SPEED_10M ? 1U : 0U);
    } else {
        hdx_gap_2 = conf->frame_gaps.hdx_gap_2;
    }
    /* TX interframe gap */
    if (conf->frame_gaps.fdx_gap == VTSS_FRAME_GAP_DEFAULT) {
#if defined(VTSS_ARCH_SPARX5)
        /* UNG_LAGUNA-590 */
        tx_gap = (speed == VTSS_SPEED_1G ? 4U : fdx ? 6U : 5U);
#else
        if (conf->if_type == VTSS_PORT_INTERFACE_RMII) {
            tx_gap = 3U; /* LMSTAX-1559 */
        } else {
            tx_gap = (speed == VTSS_SPEED_1G ? 4U : fdx ? 5U : 4U);
        }
#endif
    } else {
        tx_gap = conf->frame_gaps.fdx_gap;
    }

#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
    // MESA-931
    conf->exc_col_cont = TRUE;
#endif

#if defined(VTSS_ARCH_LAN969X)
    if (rgmii) {
        /* Set MAC IFG Gaps */
        REG_WR(VTSS_DEVRGMII_MAC_IFG_CFG(tgt), VTSS_F_DEVRGMII_MAC_IFG_CFG_TX_IFG(tx_gap) |
                                                   VTSS_F_DEVRGMII_MAC_IFG_CFG_RX_IFG1(hdx_gap_1) |
                                                   VTSS_F_DEVRGMII_MAC_IFG_CFG_RX_IFG2(hdx_gap_2));

        /* Set MAC HDX late collision */
        REG_WRM(VTSS_DEVRGMII_MAC_HDX_CFG(tgt),
                VTSS_F_DEVRGMII_MAC_HDX_CFG_LATE_COL_POS(67) |
                    VTSS_F_DEVRGMII_MAC_HDX_CFG_RETRY_AFTER_EXC_COL_ENA(conf->exc_col_cont),
                VTSS_M_DEVRGMII_MAC_HDX_CFG_LATE_COL_POS |
                    VTSS_M_DEVRGMII_MAC_HDX_CFG_RETRY_AFTER_EXC_COL_ENA);
    } else
#endif
    {
        /* Set MAC IFG Gaps */
        DEV1G_WR(MAC_IFG_CFG, port,
                 VTSS_F_DEV1G_MAC_IFG_CFG_TX_IFG(tx_gap) |
                     VTSS_F_DEV1G_MAC_IFG_CFG_RX_IFG1(hdx_gap_1) |
                     VTSS_F_DEV1G_MAC_IFG_CFG_RX_IFG2(hdx_gap_2));

        /* Set MAC HDX late collision */
        DEV1G_WRM(MAC_HDX_CFG, port,
                  VTSS_F_DEV1G_MAC_HDX_CFG_LATE_COL_POS(67) |
                      VTSS_F_DEV1G_MAC_HDX_CFG_RETRY_AFTER_EXC_COL_ENA(conf->exc_col_cont),
                  VTSS_M_DEV1G_MAC_HDX_CFG_LATE_COL_POS |
                      VTSS_M_DEV1G_MAC_HDX_CFG_RETRY_AFTER_EXC_COL_ENA);
    }

    /* PCS settings for 100fx/USX/SGMII/SERDES */
    if (pcs_100fx) {
        /* Enable 100FX */
        REG_WRM(VTSS_DEV1G_PCS_FX100_CFG(tgt),
                VTSS_F_DEV1G_PCS_FX100_CFG_PCS_ENA(1) |
                    VTSS_F_DEV1G_PCS_FX100_CFG_SD_SEL(!conf->sd_internal) |
                    VTSS_F_DEV1G_PCS_FX100_CFG_SD_POL(conf->sd_active_high) |
                    VTSS_F_DEV1G_PCS_FX100_CFG_SD_ENA(conf->sd_enable) |
                    VTSS_F_DEV1G_PCS_FX100_CFG_RXBITSEL(0),
                VTSS_M_DEV1G_PCS_FX100_CFG_PCS_ENA | VTSS_M_DEV1G_PCS_FX100_CFG_SD_SEL |
                    VTSS_M_DEV1G_PCS_FX100_CFG_SD_POL | VTSS_M_DEV1G_PCS_FX100_CFG_SD_ENA |
                    VTSS_M_DEV1G_PCS_FX100_CFG_RXBITSEL);

    } else if (!pcs_usx && !rgmii) {
        /* 1000BaseX PCS in SGMII or Serdes mode */

        /* Disable 100FX */
        REG_WRM_CLR(VTSS_DEV1G_PCS_FX100_CFG(tgt), VTSS_M_DEV1G_PCS_FX100_CFG_PCS_ENA);

        /* Choose SGMII or Serdes PCS mode */
        REG_WRM(VTSS_DEV1G_PCS1G_MODE_CFG(tgt), VTSS_F_DEV1G_PCS1G_MODE_CFG_SGMII_MODE_ENA(sgmii),
                VTSS_M_DEV1G_PCS1G_MODE_CFG_SGMII_MODE_ENA);

        if (sgmii) {
            /* Set whole register */
            REG_WR(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt), VTSS_F_DEV1G_PCS1G_ANEG_CFG_SW_RESOLVE_ENA(1));
        } else {
            /* Clear specific bit only */
            REG_WRM_CLR(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt), VTSS_M_DEV1G_PCS1G_ANEG_CFG_SW_RESOLVE_ENA);
        }

        /* Signal Detect configuration */
        REG_WR(VTSS_DEV1G_PCS1G_SD_CFG(tgt),
               VTSS_F_DEV1G_PCS1G_SD_CFG_SD_POL(conf->sd_active_high) |
                   VTSS_F_DEV1G_PCS1G_SD_CFG_SD_ENA(conf->sd_enable) |
                   VTSS_F_DEV1G_PCS1G_SD_CFG_SD_SEL(!conf->sd_internal));

        /* Enable PCS */
        REG_WR(VTSS_DEV1G_PCS1G_CFG(tgt), VTSS_F_DEV1G_PCS1G_CFG_PCS_ENA(1));

        if (sgmii && conf->if_type != VTSS_PORT_INTERFACE_SGMII_CISCO) {
            /* Disable SGMII aneg */
            REG_WR(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt), 0);
        } else if (conf->if_type == VTSS_PORT_INTERFACE_SGMII_CISCO) {
            /* Complete SGMII aneg */
            REG_WR(VTSS_DEV1G_PCS1G_ANEG_CFG(tgt),
                   VTSS_F_DEV1G_PCS1G_ANEG_CFG_ADV_ABILITY(0x0001) |
                       VTSS_F_DEV1G_PCS1G_ANEG_CFG_SW_RESOLVE_ENA(1) |
                       VTSS_F_DEV1G_PCS1G_ANEG_CFG_ANEG_ENA(1) |
                       VTSS_F_DEV1G_PCS1G_ANEG_CFG_ANEG_RESTART_ONE_SHOT(1));

            /* Clear the sticky bits */
            REG_RD(VTSS_DEV1G_PCS1G_STICKY(tgt), &value);
            REG_WR(VTSS_DEV1G_PCS1G_STICKY(tgt), value);
        } else {
            // Empty on purpose
        }
    } else {
        // Empty on purpose
    }

    /* Update vtss_state database accordingly */
    (void)vtss_cil_port_clause_37_ctrl_get(vtss_state, port_no,
                                           &vtss_state->port.clause_37[port_no]);
    if (!rgmii) {
        REG_WRM_CTL(VTSS_DEV1G_PCS1G_LB_CFG(tgt), conf->loop == VTSS_PORT_LOOP_PCS_HOST,
                    VTSS_M_DEV1G_PCS1G_LB_CFG_TBI_HOST_LB_ENA);
    }
    /* Always update FCS, needed for Frame Preemption */
    value = 1U;
#if defined(VTSS_ARCH_SPARX5)
    if (vtss_state->misc.chip_id.revision == 0U) {
        value = 0U;
    }
#endif

#if defined(VTSS_ARCH_LAN969X)
    if (rgmii) {
        /* Set Max Length */
        REG_WRM(VTSS_DEVRGMII_MAC_MAXLEN_CFG(tgt),
                VTSS_F_DEVRGMII_MAC_MAXLEN_CFG_MAX_LEN(conf->max_frame_length),
                VTSS_M_DEVRGMII_MAC_MAXLEN_CFG_MAX_LEN);

        /* Configure frame length check (from ethertype / length field) */
        REG_WRM(VTSS_DEVRGMII_MAC_ADV_CHK_CFG(tgt),
                VTSS_F_DEVRGMII_MAC_ADV_CHK_CFG_LEN_DROP_ENA(conf->frame_length_chk),
                VTSS_M_DEVRGMII_MAC_ADV_CHK_CFG_LEN_DROP_ENA);

        REG_WRM(VTSS_DEVRGMII_DEV_DBG_CFG(tgt), VTSS_F_DEVRGMII_DEV_DBG_CFG_FCS_UPDATE_CFG(value),
                VTSS_M_DEVRGMII_DEV_DBG_CFG_FCS_UPDATE_CFG);
    } else
#endif
    {
        /* Set Max Length */
        DEV1G_WRM(MAC_MAXLEN_CFG, port, VTSS_F_DEV1G_MAC_MAXLEN_CFG_MAX_LEN(conf->max_frame_length),
                  VTSS_M_DEV1G_MAC_MAXLEN_CFG_MAX_LEN);

        /* Configure frame length check (from ethertype / length field) */
        DEV1G_WRM(MAC_ADV_CHK_CFG, port,
                  VTSS_F_DEV1G_MAC_ADV_CHK_CFG_LEN_DROP_ENA(conf->frame_length_chk),
                  VTSS_M_DEV1G_MAC_ADV_CHK_CFG_LEN_DROP_ENA);

        DEV1G_WRM(DEV_DBG_CFG, port, VTSS_F_DEV1G_DEV_DBG_CFG_FCS_UPDATE_CFG(value),
                  VTSS_M_DEV1G_DEV_DBG_CFG_FCS_UPDATE_CFG);
    }

    /* Set DSM Watermark */
    VTSS_RC(fa_dsm_wm_set(vtss_state, port_no));
#if defined(VTSS_ARCH_LAN932X)
    VTSS_RC(fa_cb_shaper_set(vtss_state, port_no, conf->speed));
#endif

    /* Setup QoS - in reset */
    VTSS_RC(vtss_fa_qos_port_change(vtss_state, port_no, TRUE));

    /* Configure flow control */
    if (fa_port_fc_setup(vtss_state, port, conf) != VTSS_RC_OK) {
        VTSS_E("Could not configure FC port: %u", port);
    }

    /* Update policer flow control configuration */
    VTSS_RC(vtss_fa_port_policer_fc_set(vtss_state, port_no));

#if defined(VTSS_FEATURE_MAC_SEC)
    VTSS_RC(vtss_fa_mac_sec_port_update(vtss_state, port_no));
#endif

#if defined(VTSS_ARCH_LAN969X)
    if (rgmii) {
        /* Enable RGMII mode */
        VTSS_RC(fa_rgmii_setup(vtss_state, port_no, conf->if_type, speed, fdx));
        /* Enable MAC module */
        REG_WR(VTSS_DEVRGMII_MAC_ENA_CFG(tgt),
               VTSS_M_DEVRGMII_MAC_ENA_CFG_RX_ENA | VTSS_M_DEVRGMII_MAC_ENA_CFG_TX_ENA);

        /* Take MAC and PCS (SGMII/Serdes or USX) clock out of reset */
        REG_WRM(VTSS_DEVRGMII_DEV_RST_CTRL(tgt),
                VTSS_F_DEVRGMII_DEV_RST_CTRL_SPEED_SEL(clk_spd) |
                    VTSS_F_DEVRGMII_DEV_RST_CTRL_MAC_TX_RST(0) |
                    VTSS_F_DEVRGMII_DEV_RST_CTRL_MAC_RX_RST(0),
                VTSS_M_DEVRGMII_DEV_RST_CTRL_SPEED_SEL | VTSS_M_DEVRGMII_DEV_RST_CTRL_MAC_TX_RST |
                    VTSS_M_DEVRGMII_DEV_RST_CTRL_MAC_RX_RST);
    } else
#endif
    {
#if defined(VTSS_ARCH_LAN932X)
        /* Configure HSIOWRAP GMII converter */
        if (rgmii && conf->if_type != VTSS_PORT_INTERFACE_OA3P &&
            conf->if_type != VTSS_PORT_INTERFACE_INTERNAL_T1) {
            VTSS_RC(hb_rgmii_setup(vtss_state, port_no, conf->if_type, speed, fdx));
        }
        if (conf->if_type == VTSS_PORT_INTERFACE_OA3P ||
            conf->if_type == VTSS_PORT_INTERFACE_INTERNAL_T1) {
            VTSS_RC(hb_gmii_cfg_mode_set(vtss_state, port_no, conf->if_type, speed));
        }
#endif
        /* Enable MAC module */
        DEV1G_WR(MAC_ENA_CFG, port,
                 VTSS_M_DEV1G_MAC_ENA_CFG_RX_ENA | VTSS_M_DEV1G_MAC_ENA_CFG_TX_ENA);

        /* Take MAC and PCS (SGMII/Serdes or USX) clock out of reset */
        (void)fa_dev1g_rst_ctrl(vtss_state, port, clk_spd, !pcs_usx, pcs_usx, FALSE);
    }

    /* Must take the PCS out of reset for all 4 QSGMII instances */
    if (conf->if_type == VTSS_PORT_INTERFACE_QSGMII) {
        u32 p = (port / 4U) * 4U;
        for (u32 cnt = 0U; cnt < 4U; cnt++) {
            if (p + cnt == port) {
                continue;
            }
            REG_WRM(VTSS_DEV1G_DEV_RST_CTRL(VTSS_TO_DEV2G5(p + cnt)),
                    VTSS_F_DEV1G_DEV_RST_CTRL_PCS_TX_RST(0), VTSS_M_DEV1G_DEV_RST_CTRL_PCS_TX_RST);
        }
    }

    /* Core: Set the fwd_urgency and and enable port for frame transfer */
    REG_WRM(VTSS_QFWD_SWITCH_PORT_MODE(port),
            VTSS_F_QFWD_SWITCH_PORT_MODE_PORT_ENA(1) |
                VTSS_F_QFWD_SWITCH_PORT_MODE_FWD_URGENCY(port_fwd_urg(vtss_state, conf->speed)),
            VTSS_M_QFWD_SWITCH_PORT_MODE_PORT_ENA | VTSS_M_QFWD_SWITCH_PORT_MODE_FWD_URGENCY);

    /* Enable flowcontrol - must be done after the port is enabled */
    if (conf->flow_control.generate) {
        REG_WRM_SET(VTSS_QSYS_PAUSE_CFG(port), VTSS_M_QSYS_PAUSE_CFG_PAUSE_ENA);
    }

    if (pcs_usx) {
        /* Enable in-band-aneg, etc (config only needed once) */
        VTSS_RC(fa_usxgmii_enable(vtss_state, port_no, FALSE));
    }

    /* Setup QoS - out of reset */
    VTSS_RC(vtss_fa_qos_port_change(vtss_state, port_no, FALSE));

    VTSS_D("Chip port: %u (1G) is configured", port);
    return VTSS_RC_OK;
}

/* Configuration of the 5G, 10G and 25G devices (dev10G architecture) */
static vtss_rc fa_port_conf_high_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
#if defined(VTSS_TO_DEV10G_0)
    vtss_port_conf_t  *conf = &vtss_state->port.conf[port_no];
    u32                port = VTSS_CHIP_PORT(port_no);
    u32                tgt = VTSS_TO_HIGH_DEV(port);
    u32                pcs = VTSS_TO_PCS_TGT(port);
    u32                clk_spd = 0U, muxed_ports = 0U, value, q;
    vtss_serdes_mode_t serdes_mode = VTSS_SERDES_MODE_SFI;
    BOOL               pcs_usx = FALSE;
    u32                sd_indx = vtss_fa_sd_lane_indx(vtss_state, port_no);
    bool               sd_dis = vtss_state->port.sd28_mode[sd_indx] == VTSS_SERDES_MODE_DISABLE;

    switch (conf->if_type) {
    case VTSS_PORT_INTERFACE_SFI: serdes_mode = VTSS_SERDES_MODE_SFI; break;
    case VTSS_PORT_INTERFACE_USXGMII: // 1x10G device. 10M-10G.
        serdes_mode = VTSS_SERDES_MODE_USXGMII;
        pcs_usx = TRUE;
        break;
    case VTSS_PORT_INTERFACE_DXGMII_10G: // 2x5G devices. Mode 'U', 10M-5G.
        serdes_mode = VTSS_SERDES_MODE_DXGMII_10G;
        muxed_ports = 1U; // Dual
        pcs_usx = TRUE;
        break;
    default:
        // Empty on purpose
        break;
    }

    switch (conf->speed) {
    case VTSS_SPEED_25G:
    case VTSS_SPEED_10G:   clk_spd = 0U; break;
    case VTSS_SPEED_5G:    clk_spd = 1U; break;
    case VTSS_SPEED_2500M: clk_spd = 2U; break;
    case VTSS_SPEED_1G:    clk_spd = 3U; break;
    case VTSS_SPEED_100M:  clk_spd = 4U; break;
    case VTSS_SPEED_10M:   clk_spd = 5U; break;
    default:
        // Empty on purpose
        break;
    }

    if (sd_dis) {
        /* Enable the Serdes if disabled (to get clock) */
        VTSS_RC(fa_serdes_set(vtss_state, port_no, serdes_mode));
    }
    /* Port disable and flush procedure, skip if not needed */
    if (fa_port_flush_needed(vtss_state, port_no)) {
        VTSS_RC(fa_port_flush(vtss_state, port_no, TRUE));
    }
    /* Re-configure Serdes if needed */
    if (!sd_dis && (serdes_mode != vtss_state->port.sd28_mode[sd_indx] ||
                    ((vtss_state->port.current_speed[port_no] != conf->speed) &&
                     (vtss_state->port.sd28_mode[sd_indx] != VTSS_SERDES_MODE_USXGMII)) ||
                    vtss_state->port.current_mt[port_no] != conf->serdes.media_type)) {
        VTSS_RC(fa_serdes_set(vtss_state, port_no, serdes_mode));
    }

    /* Disable ASM/DSM 1G/2Gg5 counters */
    REG_WRM(VTSS_ASM_PORT_CFG(port), VTSS_F_ASM_PORT_CFG_CSC_STAT_DIS(1),
            VTSS_M_ASM_PORT_CFG_CSC_STAT_DIS);

    REG_WRM(VTSS_DSM_BUF_CFG(port), VTSS_F_DSM_BUF_CFG_CSC_STAT_DIS(1),
            VTSS_M_DSM_BUF_CFG_CSC_STAT_DIS);

    if (conf->speed == VTSS_SPEED_25G) {
        /* Disable 10G PCS */
        REG_WRM_CLR(VTSS_PCS_10GBASE_R_PCS_CFG(pcs), VTSS_M_PCS_10GBASE_R_PCS_CFG_PCS_ENA);

        /* Handle Signal Detect in PCS */
        REG_WR(VTSS_DEV10G_PCS25G_SD_CFG(tgt),
               VTSS_F_DEV10G_PCS25G_SD_CFG_SD_SEL(!conf->sd_internal) |
                   VTSS_F_DEV10G_PCS25G_SD_CFG_SD_POL(conf->sd_active_high) |
                   VTSS_F_DEV10G_PCS25G_SD_CFG_SD_ENA(conf->sd_enable));

        /* Enable 25G PCS */
        REG_WRM(VTSS_DEV10G_PCS25G_CFG(tgt), VTSS_F_DEV10G_PCS25G_CFG_PCS25G_ENA(1),
                VTSS_M_DEV10G_PCS25G_CFG_PCS25G_ENA);
    } else {
        if (pcs_usx) {
            /* Setup USXGMII mode (once) */
            VTSS_RC(fa_usxgmii_enable(vtss_state, port_no, TRUE));
        }

        /* The PCS_BR block below handles 5G/10G speeds for all primary
         * devices */

        /* Handle Signal Detect in PCS */
        REG_WR(VTSS_PCS_10GBASE_R_PCS_SD_CFG(pcs),
               VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_POL(conf->sd_active_high) |
                   VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_SEL(!conf->sd_internal) |
                   VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA(conf->sd_enable));

        /* Enable 10G PCS  */
        REG_WRM(VTSS_PCS_10GBASE_R_PCS_CFG(pcs), VTSS_F_PCS_10GBASE_R_PCS_CFG_PCS_ENA(1),
                VTSS_M_PCS_10GBASE_R_PCS_CFG_PCS_ENA);
    }

    /* MAC Host loopback */
    REG_WRM(VTSS_DEV10G_MAC_LB_CFG(tgt),
            VTSS_F_DEV10G_MAC_LB_CFG_XGMII_HOST_LB_ENA(conf->loop == VTSS_PORT_LOOP_PCS_HOST),
            VTSS_M_DEV10G_MAC_LB_CFG_XGMII_HOST_LB_ENA);

    /* Set Max Length and maximum tags allowed */
    REG_WRM(VTSS_DEV10G_MAC_MAXLEN_CFG(tgt),
            VTSS_F_DEV10G_MAC_MAXLEN_CFG_MAX_LEN(conf->max_frame_length),
            VTSS_M_DEV10G_MAC_MAXLEN_CFG_MAX_LEN);

    /* Configure framelength check (from ethertype / length field) */
    REG_WRM(VTSS_DEV10G_MAC_ADV_CHK_CFG(tgt),
            VTSS_F_DEV10G_MAC_ADV_CHK_CFG_INR_ERR_ENA(conf->frame_length_chk),
            VTSS_M_DEV10G_MAC_ADV_CHK_CFG_INR_ERR_ENA);

    /* Set DSM Watermark */
    VTSS_RC(fa_dsm_wm_set(vtss_state, port_no));
#if defined(VTSS_ARCH_LAN932X)
    VTSS_RC(fa_cb_shaper_set(vtss_state, port_no, conf->speed));
#endif

    /* Always update FCS, needed for Frame Preemption */
    value = 2U;
#if defined(VTSS_ARCH_SPARX5)
    if (vtss_state->misc.chip_id.revision == 0U) {
        value = 0U;
    }
#endif
    REG_WRM(VTSS_DEV10G_DEV_MISC_CFG(tgt), VTSS_F_DEV10G_DEV_MISC_CFG_TX_FCS_UPDATE_SEL(value),
            VTSS_M_DEV10G_DEV_MISC_CFG_TX_FCS_UPDATE_SEL);

    /* Setup QoS - in reset */
    VTSS_RC(vtss_fa_qos_port_change(vtss_state, port_no, TRUE));

    /* Configure flow control */
    if (fa_port_fc_setup(vtss_state, port, conf) != VTSS_RC_OK) {
        VTSS_E("Could not configure FC port: %u", port);
    }

    // PFC counter mode
    value = 0U;
    for (q = 0U; q < VTSS_PRIOS; q++) {
        if (conf->flow_control.pfc[q]) {
            value = 1U;
            break;
        }
    }
    REG_WR(VTSS_DEV10G_PFC_PAUSE_MODE_CTRL(tgt),
           VTSS_F_DEV10G_PFC_PAUSE_MODE_CTRL_PFC_PAUSE_MODE_SELECT(value));

    /* Update policer flow control configuration */
    VTSS_RC(vtss_fa_port_policer_fc_set(vtss_state, port_no));

#if defined(VTSS_FEATURE_MAC_SEC)
    VTSS_RC(vtss_fa_mac_sec_port_update(vtss_state, port_no));
#endif

    /* Enable MAC module */
    REG_WR(VTSS_DEV10G_MAC_ENA_CFG(tgt),
           VTSS_M_DEV10G_MAC_ENA_CFG_RX_ENA | VTSS_M_DEV10G_MAC_ENA_CFG_TX_ENA);

    /* Take MAC and PCS out of reset */
    REG_WRM(VTSS_DEV10G_DEV_RST_CTRL(tgt),
            VTSS_F_DEV10G_DEV_RST_CTRL_MUXED_USXGMII_NETWORK_PORTS(muxed_ports) |
                VTSS_F_DEV10G_DEV_RST_CTRL_PCS_RX_RST(0) |
                VTSS_F_DEV10G_DEV_RST_CTRL_PCS_TX_RST(0) |
                VTSS_F_DEV10G_DEV_RST_CTRL_MAC_RX_RST(0) |
                VTSS_F_DEV10G_DEV_RST_CTRL_MAC_TX_RST(0) |
                VTSS_F_DEV10G_DEV_RST_CTRL_SPEED_SEL(clk_spd),
            VTSS_M_DEV10G_DEV_RST_CTRL_MUXED_USXGMII_NETWORK_PORTS |
                VTSS_M_DEV10G_DEV_RST_CTRL_PCS_RX_RST | VTSS_M_DEV10G_DEV_RST_CTRL_PCS_TX_RST |
                VTSS_M_DEV10G_DEV_RST_CTRL_MAC_RX_RST | VTSS_M_DEV10G_DEV_RST_CTRL_MAC_TX_RST |
                VTSS_M_DEV10G_DEV_RST_CTRL_SPEED_SEL);

    REG_WRM(VTSS_QFWD_SWITCH_PORT_MODE(port),
            VTSS_F_QFWD_SWITCH_PORT_MODE_PORT_ENA(1) | VTSS_F_QFWD_SWITCH_PORT_MODE_YEL_RSRVD(0xf) |
                VTSS_F_QFWD_SWITCH_PORT_MODE_FWD_URGENCY(port_fwd_urg(vtss_state, conf->speed)),
            VTSS_M_QFWD_SWITCH_PORT_MODE_PORT_ENA |
                VTSS_M_QFWD_SWITCH_PORT_MODE_YEL_RSRVD | // An AFI bug makes this
                                                         // required. See bz.24445
                VTSS_M_QFWD_SWITCH_PORT_MODE_FWD_URGENCY);

    /* Enable flowcontrol - must be done after the port is enabled */
    if (conf->flow_control.generate) {
        REG_WRM_SET(VTSS_QSYS_PAUSE_CFG(port), VTSS_M_QSYS_PAUSE_CFG_PAUSE_ENA);
    }

    /* Setup QoS - out of reset */
    VTSS_RC(vtss_fa_qos_port_change(vtss_state, port_no, FALSE));

    VTSS_D("chip port: %u (10G),is configured", port);
#endif
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_PORT_DYNAMIC)
static int fa_multi_serdes_chk(vtss_serdes_mode_t new_sd, vtss_serdes_mode_t old_sd)
{
    vtss_serdes_mode_t a, b;

    if (new_sd == old_sd || old_sd == VTSS_SERDES_MODE_DISABLE) {
        return 0;
    }

    for (int i = 0; i < 2; i++) {
        a = i == 0 ? old_sd : new_sd;
        b = i == 0 ? new_sd : old_sd;

        if ((a == VTSS_SERDES_MODE_QXGMII || a == VTSS_SERDES_MODE_USGMII ||
             a == VTSS_SERDES_MODE_QSGMII) &&
            (b != VTSS_SERDES_MODE_QXGMII && b != VTSS_SERDES_MODE_USGMII &&
             b != VTSS_SERDES_MODE_QSGMII)) {
            return 1;
        }
    }

    return 0;
}

static vtss_rc fa_calendar_check(vtss_state_t        *vtss_state,
                                 const vtss_port_no_t port_no,
                                 vtss_serdes_mode_t   old_sd)
{
    vtss_port_interface_t new_if_type = vtss_state->port.conf[port_no].if_type;
    u32                   sd, new_sd_idx = vtss_fa_sd_lane_indx(vtss_state, port_no);
    vtss_serdes_mode_t    new_sd = vtss_state->port.sd28_mode[new_sd_idx];
    vtss_port_interface_t cur_if;
    u32                   st;

    if (!fa_multi_serdes_chk(new_sd, old_sd)) {
        // Calender check only needed for single to multi port serdes change
        return VTSS_RC_OK;
    }

    /* Run through all ports for this serdes and reset BW to zero */
    for (u32 p = VTSS_PORT_NO_START; p < vtss_state->port_count; p++) {
        cur_if = vtss_state->port.conf[p].if_type;
        vtss_state->port.conf[p].if_type = VTSS_PORT_INTERFACE_QSGMII;
        if (vtss_fa_port2sd(vtss_state, p, &sd, &st) != VTSS_RC_OK) {
            vtss_state->port.conf[p].if_type = cur_if;
            continue;
        }
        sd += (st == FA_SERDES_TYPE_10G) ? RT_SERDES_10G_START : RT_SERDES_25G_START;
        if (sd == new_sd_idx) {
            if (p != port_no) {
                vtss_state->port.conf[p].if_type = VTSS_PORT_INTERFACE_NO_CONNECTION;
            } else {
                vtss_state->port.conf[p].if_type = cur_if;
            }
            vtss_state->port.map[p].max_bw = VTSS_BW_NONE;
        } else {
            vtss_state->port.conf[p].if_type = cur_if;
        }
    }
    /* Apply the reduced BW to cell calendar */
    VTSS_RC(fa_cell_calendar_auto(vtss_state));

    /* Set the new BW requirements for the ports that belong to this serdes */
    for (u32 p = VTSS_PORT_NO_START; p < vtss_state->port_count; p++) {
        cur_if = vtss_state->port.conf[p].if_type;
        vtss_state->port.conf[p].if_type = new_if_type;
        if (vtss_fa_port2sd(vtss_state, p, &sd, &st) != VTSS_RC_OK) {
            vtss_state->port.conf[p].if_type = cur_if;
            continue;
        }
        sd += (st == FA_SERDES_TYPE_10G) ? RT_SERDES_10G_START : RT_SERDES_25G_START;

        if (sd == new_sd_idx) {
            switch (new_if_type) {
            case VTSS_PORT_INTERFACE_QSGMII:     vtss_state->port.map[p].max_bw = VTSS_BW_1G; break;
            case VTSS_PORT_INTERFACE_QXGMII:     vtss_state->port.map[p].max_bw = VTSS_BW_2G5; break;
            case VTSS_PORT_INTERFACE_DXGMII_10G: vtss_state->port.map[p].max_bw = VTSS_BW_5G; break;
            case VTSS_PORT_INTERFACE_SFI:
                if (vtss_state->port.conf[p].speed == VTSS_SPEED_5G) {
                    vtss_state->port.map[p].max_bw = VTSS_BW_5G;
                } else {
                    vtss_state->port.map[p].max_bw = VTSS_BW_10G;
                }
                break;
            default: VTSS_E("Should not occur\n");
            }
        }
        vtss_state->port.conf[p].if_type = cur_if;
    }
    /* Apply the new BW to cell and taxi calendar */
    VTSS_RC(fa_cell_calendar_auto(vtss_state));
    return fa_dsm_calc_and_apply_calendar(
        vtss_state, TRUE /* force a new calendar because the port map has changed */);
}
#endif /* defined(VTSS_FEATURE_PORT_DYNAMIC) */

vtss_rc vtss_cil_port_hw_conf_set(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
#if defined(VTSS_ARCH_LAN932X)
    u32                        port = VTSS_CHIP_PORT(port_no);
    const vtss_port_hw_conf_t *hw = &vtss_state->port.hw_conf[port_no];
#if !defined(VTSS_OPT_FPGA)
    u32 sel;
#endif

    /* Mux the EIO pads already now, and not first when the port is
     * configured, so that the pads are driven correctly while the PHY is
     * accessed (e.g. a REF_CLK generated by the MAC). Only the xMII and OA3P
     * interfaces use EIO pads. */
    if ((port >= 12U && port <= 15U && hw->if_type != VTSS_PORT_INTERFACE_NO_CONNECTION) ||
        hw->if_type == VTSS_PORT_INTERFACE_OA3P) {
        if (!hb_pin_mux_supported(port, hw->pin_mux)) {
            VTSS_E("port %u: pin_mux %d not supported on this port", port, hw->pin_mux);
            return VTSS_RC_ERROR;
        }
        if (!hb_port_if_allowed(vtss_state, port, hw->if_type,
                                hb_pin_mux_resolve(port, hw->if_type, hw->pin_mux),
                                VTSS_SPEED_UNDEFINED)) {
            VTSS_E("port %u: interface %d / pin_mux %d not supported on Hallberg target 0x%x", port,
                   hw->if_type, hw->pin_mux, vtss_state->create.target);
            return VTSS_RC_ERROR;
        }
        VTSS_RC(hb_port_eio_set(vtss_state, port_no, hw->if_type));
    }

    /* Select the GMII converter mode and the clock direction already now,
     * together with the EIO pads, so that e.g. a REF_CLK generated by the MAC
     * is running before the PHY is accessed. */
    VTSS_RC(hb_gmii_cfg_mode_set(vtss_state, port_no, hw->if_type, VTSS_SPEED_UNDEFINED));

#if !defined(VTSS_OPT_FPGA)
    if (port < 12U || port > 15U) {
        return VTSS_RC_OK; /* Only xMII ports have configurable pad voltage */
    }

    if (hw->vddio == VTSS_PORT_VDDIO_DEFAULT) {
        return VTSS_RC_OK; /* DEFAULT leaves chip reset values intact
                            * (VARIO_A/B: 2.5V, VARIO_C: 3.3V). */
    }

    sel = (hw->vddio == VTSS_PORT_VDDIO_1V8) ? 0U : (hw->vddio == VTSS_PORT_VDDIO_2V5) ? 1U : 2U;
    if (port == 12U) {
        REG_WRM(VTSS_CHIP_TOP_VARIO3V3_CFG, VTSS_F_CHIP_TOP_VARIO3V3_CFG_UVOV_SEL_VARIO3V3(sel),
                VTSS_M_CHIP_TOP_VARIO3V3_CFG_UVOV_SEL_VARIO3V3);
    } else {
        REG_WRM(VTSS_CHIP_TOP_VARIO2V5_CFG, VTSS_F_CHIP_TOP_VARIO2V5_CFG_UVOV_SEL_VARIO2V5(sel),
                VTSS_M_CHIP_TOP_VARIO2V5_CFG_UVOV_SEL_VARIO2V5);
    }
#endif /* !VTSS_OPT_FPGA */
#endif /* VTSS_ARCH_LAN932X */
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_conf_set(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];
    u32               port = VTSS_CHIP_PORT(port_no);
#if !defined(VTSS_ARCH_LAN932X)
    u32 mask;
#endif
    BOOL use_primary_dev = fa_is_high_speed_device(vtss_state, port_no);
#if defined(VTSS_FEATURE_PORT_DYNAMIC)
    u32                sd_indx = vtss_fa_sd_lane_indx(vtss_state, port_no);
    vtss_serdes_mode_t old_sd = vtss_state->port.sd28_mode[sd_indx];
#endif

    /* If bulk config is enabled then chip config is skipped */
    if (vtss_state->port.bulk_state == VTSS_PORT_BULK_ENABLED) {
        if (conf->if_type == VTSS_PORT_INTERFACE_QSGMII) {
            fa_serdes_mode_propagate(vtss_state, port_no, VTSS_SERDES_MODE_QSGMII);
            VTSS_RC(port_mux_set(vtss_state, port_no));
        }
        vtss_state->port.bulk_port_mask |= VTSS_BIT64(port_no);
        return VTSS_RC_OK;
    }

    // Masquerading port means redirected to CPU port, nothing to do here.
    if (conf->if_type == VTSS_PORT_INTERFACE_MASQUERADING) {
        return VTSS_RC_OK;
    }

    VTSS_I("port_no:%d (port:%d, dev%s) if:%s, spd:%s/%s, shutdown:%d, media_type:%d", port_no,
           port,
           VTSS_PORT_IS_25G(port)   ? "25G"
           : VTSS_PORT_IS_10G(port) ? "10G"
           : VTSS_PORT_IS_5G(port)  ? "5G"
                                    : "2G5",
           vtss_port_if_txt(conf->if_type), vtss_port_spd_txt(conf->speed),
           conf->fdx ? "FDX" : "HDX", conf->power_down, conf->serdes.media_type);

    if (!fa_vrfy_spd_iface(vtss_state, port_no, conf->if_type, conf->speed, conf->fdx)) {
        return VTSS_RC_ERROR;
    }

    /* All high speed (>2G5) ports have a shadow 2G5 device. */
    /* Only one of them can be active and attached to the switch core at a time.
     */
    /* Every time the device changes, a port flush (shut down) must be performed
     * on the DEV that is not active. */
    if (fa_change_device(vtss_state, port_no)) {
        VTSS_I("port_no:%d (chip port:%d) shutdown the %s device", port_no, port,
               use_primary_dev ? "shadow" : "primary");
        /* Shutdown the not-in-use device */
        VTSS_RC(fa_port_flush(vtss_state, port_no, !use_primary_dev));

#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
        // On Laguna, we might need to change DSM Taxi calendar when
        // enabling or disabling a shadow device.
        // don't force a new calendar
        VTSS_RC(fa_dsm_calc_and_apply_calendar(vtss_state, FALSE));
#endif

        /* Enable/disable shadow device */
        if (VTSS_PORT_IS_5G(port)) {
#if !defined(VTSS_ARCH_LAIKA) && !defined(VTSS_ARCH_LAN932X)
            mask = VTSS_BIT(fla_port_dev_index(vtss_state, port, TRUE));
            REG_WRM(VTSS_PORT_CONF_DEV5G_MODES, use_primary_dev ? 0U : mask, mask);
#endif
        } else if (VTSS_PORT_IS_10G(port)) {
#if !defined(VTSS_ARCH_LAN932X)
            mask = VTSS_BIT(fla_port_dev_index(vtss_state, port, TRUE));
            REG_WRM(VTSS_PORT_CONF_DEV10G_MODES, use_primary_dev ? 0U : mask, mask);
#endif
        } else if (VTSS_PORT_IS_25G(port)) {
#if defined(VTSS_FEATURE_SD_25G)
            mask = VTSS_BIT(fla_port_dev_index(vtss_state, port, TRUE));
            REG_WRM(VTSS_PORT_CONF_DEV25G_MODES, use_primary_dev ? 0U : mask, mask);
#endif
        } else {
            // Empty on purpose
        }
        REG_WRM(VTSS_DSM_DEV_TX_STOP_WM_CFG(port),
                VTSS_F_DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA(!use_primary_dev),
                VTSS_M_DSM_DEV_TX_STOP_WM_CFG_DEV10G_SHADOW_ENA);

        /* Read port counters ignoring updates */
        VTSS_RC(fa_port_counters(vtss_state, port_no, NULL, VTSS_COUNTER_CMD_REBASE));
    }
    /* Configure USXGMII/USGMII/QSGMII port muxing (if needed) */
    VTSS_RC(port_mux_set(vtss_state, port_no));
    /* Configure MAC vlan awareness */
    VTSS_RC(vtss_fa_port_max_tags_set(vtss_state, port_no));
    /* Enable/disable serdes power saving mode  */
    VTSS_RC(fa_sd_power_save(vtss_state, port_no, conf->power_down));
    if (conf->power_down) {
        // No more config needed when in power_down
        vtss_state->port.current_pd[port_no] = TRUE;
        return VTSS_RC_OK;
    }

    if (use_primary_dev) {
        VTSS_RC(fa_port_conf_high_set(vtss_state, port_no));
    } else {
        VTSS_RC(fa_port_conf_2g5_set(vtss_state, port_no));
    }

#if defined(VTSS_FEATURE_SYNCE)
    if (vtss_state->vtss_features[FEATURE_SYNCE]) {
        vtss_synce_clk_port_t clk_port;
        /* Some changes in port configuration require that the Synce input
         * configuration must be updated */
        for (clk_port = 0; clk_port < VTSS_SYNCE_CLK_PORT_ARRAY_SIZE; clk_port++) {
            if ((vtss_state->synce.in_conf[clk_port].port_no == port_no) &&
                ((vtss_state->port.current_speed[port_no] |= conf->speed) ||
                 (vtss_state->port.current_mt[port_no] = conf->serdes.media_type))) {
                (void)vtss_cil_synce_clock_in_set(vtss_state, clk_port);
            }
        }
    }
#endif
    vtss_state->port.current_speed[port_no] = vtss_state->port.conf[port_no].speed;
    vtss_state->port.current_if_type[port_no] = vtss_state->port.conf[port_no].if_type;
    vtss_state->port.current_mt[port_no] = vtss_state->port.conf[port_no].serdes.media_type;
    vtss_state->port.current_pd[port_no] = FALSE;
#if defined(VTSS_FEATURE_MAC_SEC)
    vtss_state->port.current_mac_sec[port_no] = vtss_state->mac_sec.enable[port_no];
#endif
#if defined(VTSS_FEATURE_QOS_TAS)
    /* Time Aware Scheduling setup depends on link speed */
    VTSS_RC(vtss_fa_qos_tas_port_conf_update(vtss_state, port_no));
#endif

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
    VTSS_RC(fa_port_kr_speed_set(vtss_state, port_no));
#endif
#if defined(VTSS_FEATURE_PORT_DYNAMIC)
    VTSS_RC(fa_calendar_check(vtss_state, port_no, old_sd));
#endif
    return VTSS_RC_OK;
}

/* Get status of the SFI and 100FX ports. */
/* Note: Status for SERDES is handled through clause_37_status_get. Status for
 * SGMII is retrieved from the Phy */
vtss_rc vtss_cil_port_status_get(struct vtss_state_s      *vtss_state,
                                 const vtss_port_no_t      port_no,
                                 vtss_port_status_t *const status)
{
    vtss_rc           rc = VTSS_RC_OK;
    u32               value, mask, val2;
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];
    u32               tgt = vtss_fa_dev_tgt(vtss_state, port_no);
#if defined(VTSS_TO_DEV10G_0)
    u32  sd_indx = 0U, sd_type, sd_tgt, rx_link;
    BOOL analog_sd = TRUE, idle;
#endif

    if (conf->power_down) {
        /* Disabled port is considered down */
        return VTSS_RC_OK;
    }
    (void)val2;
    switch (vtss_state->port.conf[port_no].if_type) {

    case VTSS_PORT_INTERFACE_100FX:
        /* Get the PCS status  */
        REG_RD(VTSS_DEV1G_PCS_FX100_STATUS(tgt), &value);

        /* Link has been down if the are any error stickies */
        mask = (VTSS_M_DEV1G_PCS_FX100_STATUS_SYNC_LOST_STICKY |
                VTSS_M_DEV1G_PCS_FX100_STATUS_FEF_FOUND_STICKY |
                VTSS_M_DEV1G_PCS_FX100_STATUS_PCS_ERROR_STICKY |
                VTSS_M_DEV1G_PCS_FX100_STATUS_SSD_ERROR_STICKY |
                VTSS_M_DEV1G_PCS_FX100_STATUS_FEF_STATUS);
        status->link_down = ((value & mask) > 0U);

        if (status->link_down) {
            /* Reset the serdes for re-calibration */
#if !defined(VTSS_ARCH_LAIKA) && !defined(VTSS_ARCH_LAN932X)
            u32 indx = vtss_fa_sd_lane_indx(vtss_state, port_no);
            u32 sd_lane_tgt = VTSS_TO_SD_LANE(indx);
            REG_WRM(VTSS_SD_LANE_TARGET_SD_LANE_CFG(sd_lane_tgt),
                    VTSS_F_SD_LANE_TARGET_SD_LANE_CFG_LANE_RX_RST(1),
                    VTSS_M_SD_LANE_TARGET_SD_LANE_CFG_LANE_RX_RST);
            VTSS_MSLEEP(3);
            REG_WRM(VTSS_SD_LANE_TARGET_SD_LANE_CFG(sd_lane_tgt),
                    VTSS_F_SD_LANE_TARGET_SD_LANE_CFG_LANE_RX_RST(0),
                    VTSS_M_SD_LANE_TARGET_SD_LANE_CFG_LANE_RX_RST);
            VTSS_MSLEEP(1);

#endif
            /* Clear the stickies and re-read */
            REG_WR(VTSS_DEV1G_PCS_FX100_STATUS(tgt), value);
            VTSS_MSLEEP(1);
            REG_RD(VTSS_DEV1G_PCS_FX100_STATUS(tgt), &value);
        }
        /* Link=1 if sync status=1 and no error stickies after a clear */
        status->link = (VTSS_X_DEV1G_PCS_FX100_STATUS_SYNC_STATUS(value) > 0U &&
                        VTSS_X_DEV1G_PCS_FX100_STATUS_SYNC_LOST_STICKY(value) == 0U &&
                        VTSS_X_DEV1G_PCS_FX100_STATUS_FEF_FOUND_STICKY(value) == 0U &&
                        VTSS_X_DEV1G_PCS_FX100_STATUS_PCS_ERROR_STICKY(value) == 0U &&
                        VTSS_X_DEV1G_PCS_FX100_STATUS_SSD_ERROR_STICKY(value) == 0U &&
                        VTSS_X_DEV1G_PCS_FX100_STATUS_FEF_STATUS(value) == 0U);

        status->speed = VTSS_SPEED_100M;
        break;
    case VTSS_PORT_INTERFACE_VAUI:
        /* Get the PCS status */
        REG_RD(VTSS_DEV1G_PCS1G_LINK_STATUS(tgt), &value);
        status->link = REG_BF(DEV1G_PCS1G_LINK_STATUS_LINK_STATUS, value) &&
                       REG_BF(DEV1G_PCS1G_LINK_STATUS_SYNC_STATUS, value);
        REG_RD(VTSS_DEV1G_PCS1G_STICKY(tgt), &value);
        status->link_down = REG_BF(DEV1G_PCS1G_STICKY_LINK_DOWN_STICKY, value);
        if (status->link_down) {
            /* The link has been down. Clear the sticky bit */
            REG_WRM_SET(VTSS_DEV1G_PCS1G_STICKY(tgt), VTSS_M_DEV1G_PCS1G_STICKY_LINK_DOWN_STICKY);
        }
        status->speed = VTSS_SPEED_2500M;
        break;
#if defined(VTSS_TO_DEV10G_0)
    case VTSS_PORT_INTERFACE_SFI:
        (void)sd_tgt;
        VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
#if !defined(VTSS_ARCH_LAIKA) && !defined(VTSS_ARCH_LAN932X)
        if (sd_type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
            sd_tgt = VTSS_TO_SD25G_LANE(sd_indx);
            /* Check the analog loss of signal detect of the 25G-Serdes */
            REG_RD(VTSS_SD25G_TARGET_LANE_DE(sd_tgt), &val2);
            analog_sd = !VTSS_X_SD25G_TARGET_LANE_DE_LN_PMA_RXEI(val2); // 0 = link
#endif
        } else {
            if (sd_type == FA_SERDES_TYPE_6G) {
                sd_tgt = VTSS_TO_SD6G_LANE(sd_indx);
            } else {
                sd_tgt = VTSS_TO_SD10G_LANE(sd_indx);
            }
            /* Check the analog loss of signal detect of the 10G-Serdes */
            REG_RD(VTSS_SD10G_LANE_TARGET_LANE_DF(sd_tgt), &val2);
            analog_sd =
                (VTSS_X_SD10G_LANE_TARGET_LANE_DF_PMA2PCS_RXEI_FILTERED(val2) == 0U); // 0 = link
        }
#elif defined(VTSS_ARCH_LAN932X)
        /* The PCS keeps its block lock for a while after the link partner stopped sending,
         * so use the SerDes loss of signal as on the other targets */
        VTSS_RC(hb_sd_signal_get(vtss_state, sd_indx, &analog_sd));
#endif

        /* MAC10G Tx Monitor Sticky bit Register */
        REG_RD(VTSS_DEV10G_MAC_TX_MONITOR_STICKY(tgt), &value);
        rx_link = value & ~VTSS_M_DEV10G_MAC_TX_MONITOR_STICKY_REMOTE_ERR_STATE_STICKY;
        if (value != VTSS_M_DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY) {
            /* The link is or has been down. Clear the sticky bit */
            status->link_down = TRUE;
            REG_WR(VTSS_DEV10G_MAC_TX_MONITOR_STICKY(tgt), 0xFFFFFFFFU);
            REG_RD(VTSS_DEV10G_MAC_TX_MONITOR_STICKY(tgt), &value);
        }

        idle = (value == VTSS_M_DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY);
        if ((sd_type == FA_SERDES_TYPE_25G) && (conf->speed == VTSS_SPEED_25G)) {
            /* PCS and Analog Macro SD must agree on link status */
            status->link = vtss_state->port.link[port_no];
            if (idle == analog_sd) {
                status->link = idle;
                vtss_state->port.link[port_no] = idle;
            }
        } else {
            /* Combine status from PCS and Analog Macro */
            status->link = (idle && analog_sd);
        }

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
        if (vtss_state->port.kr_conf[port_no].aneg.enable) {
            /* UNG_FIREANT-91 workaround */
            (void)fa_kr_state_chk(vtss_state, port_no);
        } else
#endif
        {
            /* Perform CTLE training at link-up for 5G/10G/25G when KR-Aneg is
             * not enabled */
            if (conf->speed == VTSS_SPEED_5G || conf->speed == VTSS_SPEED_10G ||
                conf->speed == VTSS_SPEED_25G) {
#if defined(VTSS_ARCH_LAN932X)
                /* The Hallberg SerDes needs its RX equalization (RxCal) before
                 * the PCS can get block lock, so it runs as soon as the CDR has
                 * locked, without waiting for the link (it returns
                 * VTSS_RC_INCOMPLETE until then). It runs again only when an up
                 * link goes down: while the link is coming up the sticky never
                 * reads idle only, so clearing on that would re-run RxCal on
                 * every poll. */
                (void)rx_link;
                if (vtss_state->port.link[port_no] && !status->link) {
                    vtss_state->port.ctle_done &=
                        ~VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no));
                }
                vtss_state->port.link[port_no] = status->link;
                /* No RxCal without a signal: the CDR keeps its lock when the link partner
                 * stops sending and the equalization would be trained on nothing */
                if (analog_sd && (vtss_state->port.ctle_done &
                                  VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no))) == 0ULL) {
#else
                if (rx_link != VTSS_M_DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY) {
                    vtss_state->port.ctle_done &=
                        ~VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no));
                }
                if (status->link &&
                    (vtss_state->port.ctle_done &
                     VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no))) == 0ULL) {
#endif
                    if (vtss_cil_port_kr_ctle_adjust(vtss_state, port_no) == VTSS_RC_OK) {
                        VTSS_NSLEEP(300000); /* wait 300us while the link stabilize */
                        REG_WR(VTSS_DEV10G_MAC_TX_MONITOR_STICKY(tgt), 0xFFFFFFFFU);
                        vtss_state->port.ctle_done |=
                            VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, port_no));
                    }
                }
            }
        }
        status->speed = conf->speed;
        break;
#endif
    case VTSS_PORT_INTERFACE_NO_CONNECTION:
        status->link = FALSE;
        status->link_down = FALSE;
        break;
    default:
        VTSS_E("Status not supported for port: %u", port_no);
        rc = VTSS_RC_ERROR;
        break;
    }
    if (rc == VTSS_RC_OK) {
        status->fdx = conf->fdx;
    }
    return rc;
}

#define REG_CNT_1G_ONE(name, i, cnt, cmd)                                                          \
    {                                                                                              \
        u32 value;                                                                                 \
        REG_RD(VTSS_ASM_##name##_CNT(i), &value);                                                  \
        vtss_cmn_counter_32_cmd(value, cnt, cmd);                                                  \
    }

#define REG_CNT_10G_ONE(name, i, cnt, cmd)                                                         \
    {                                                                                              \
        u32 value;                                                                                 \
        REG_RD(VTSS_DEV10G_##name##_CNT(i), &value);                                               \
        vtss_cmn_counter_32_cmd(value, cnt, cmd);                                                  \
    }

#define REG_CNT_10G(name, i, cnt, cmd)                                                             \
    {                                                                                              \
        u32 emac, pmac;                                                                            \
        REG_RD(VTSS_DEV10G_##name##_CNT(i), &emac);                                                \
        REG_RD(VTSS_DEV10G_PMAC_##name##_CNT(i), &pmac);                                           \
        vtss_cmn_counter_dual_cmd(emac, pmac, cnt, cmd);                                           \
    }

#define REG_CNT_ANA_AC(name, cnt, cmd)                                                             \
    {                                                                                              \
        u32 value;                                                                                 \
        REG_RD(VTSS_ANA_AC_STAT_CNT_CFG_##name, &value);                                           \
        vtss_cmn_counter_32_cmd(value, cnt, cmd);                                                  \
    }

#define REG_CNT_1G(name, i, cnt, cmd)                                                              \
    {                                                                                              \
        u32 emac, pmac;                                                                            \
        REG_RD(VTSS_ASM_##name##_CNT(i), &emac);                                                   \
        REG_RD(VTSS_ASM_PMAC_##name##_CNT(i), &pmac);                                              \
        vtss_cmn_counter_dual_cmd(emac, pmac, cnt, cmd);                                           \
    }

#define CNT_SUM(cnt) ((cnt).value)

static vtss_rc vtss_fa_qsys_counter_update(vtss_state_t        *vtss_state,
                                           u32                 *addr,
                                           vtss_chip_counter_t *counter,
                                           vtss_counter_cmd_t   cmd)
{
    u32 value;

    REG_RD(VTSS_XQS_CNT(*addr), &value);
    *addr = (*addr + 1U); /* Next counter address */
    vtss_cmn_counter_32_cmd(value, counter, cmd);

    return VTSS_RC_OK;
}

/* Index of ANA_AC port counters */
#define REG_CNT_ANA_AC_PORT_FILTER        0
#define REG_CNT_ANA_AC_PORT_POLICER_DROPS 1
#define REG_CNT_ANA_AC_PORT_ATS_DROPS     2

/* Index of ANA_AC queue counters */
#define REG_CNT_ANA_AC_QUEUE_PRIO 0

static vtss_rc fa_port_counters_chip(vtss_state_t               *vtss_state,
                                     vtss_port_no_t              port_no,
                                     vtss_port_fa_counters_t    *c,
                                     vtss_port_counters_t *const counters,
                                     vtss_counter_cmd_t          cmd)
{
    u32                            i, addr, port, val;
    vtss_port_counter_t            rx_errors;
    vtss_port_rmon_counters_t     *rmon;
    vtss_port_if_group_counters_t *if_group;
#if defined(VTSS_FEATURE_PORT_CNT_ETHER_LIKE)
    vtss_port_ethernet_like_counters_t *elike;
#endif
    vtss_port_proprietary_counters_t *prop;

    if (port_no >= vtss_state->port_count) {
        /* CPU/virtual port */
        port = (RT_CHIP_PORT_CPU + port_no - vtss_state->port_count);
    } else if (!fa_is_high_speed_device(vtss_state, port_no)) {
        /* ASM counters */
        port = VTSS_CHIP_PORT(port_no);
        i = port;
        REG_CNT_1G_ONE(RX_IN_BYTES, i, &c->rx_in_bytes, cmd);
        REG_CNT_1G(RX_SYMBOL_ERR, i, &c->rx_symbol_err, cmd);
        REG_CNT_1G(RX_PAUSE, i, &c->rx_pause, cmd);
        REG_CNT_1G(RX_UNSUP_OPCODE, i, &c->rx_unsup_opcode, cmd);
        REG_CNT_1G(RX_OK_BYTES, i, &c->rx_ok_bytes, cmd);
        REG_CNT_1G(RX_BAD_BYTES, i, &c->rx_bad_bytes, cmd);
        REG_CNT_1G(RX_UC, i, &c->rx_unicast, cmd);
        REG_CNT_1G(RX_MC, i, &c->rx_multicast, cmd);
        REG_CNT_1G(RX_BC, i, &c->rx_broadcast, cmd);
        REG_CNT_1G(RX_CRC_ERR, i, &c->rx_crc_err, cmd);
        REG_CNT_1G(RX_UNDERSIZE, i, &c->rx_undersize, cmd);
        REG_CNT_1G(RX_FRAGMENTS, i, &c->rx_fragments, cmd);
        REG_CNT_1G(RX_IN_RANGE_LEN_ERR, i, &c->rx_in_range_len_err, cmd);
        REG_CNT_1G(RX_OUT_OF_RANGE_LEN_ERR, i, &c->rx_out_of_range_len_err, cmd);
        REG_RD(VTSS_ASM_RX_OVERSIZE_CNT(i), &val);
        vtss_cmn_counter_dual_cmd(val, 0U, &c->rx_oversize, cmd);
        REG_CNT_1G(RX_JABBERS, i, &c->rx_jabbers, cmd);
        REG_CNT_1G(RX_SIZE64, i, &c->rx_size64, cmd);
        REG_CNT_1G(RX_SIZE65TO127, i, &c->rx_size65_127, cmd);
        REG_CNT_1G(RX_SIZE128TO255, i, &c->rx_size128_255, cmd);
        REG_CNT_1G(RX_SIZE256TO511, i, &c->rx_size256_511, cmd);
        REG_CNT_1G(RX_SIZE512TO1023, i, &c->rx_size512_1023, cmd);
        REG_CNT_1G(RX_SIZE1024TO1518, i, &c->rx_size1024_1518, cmd);
        REG_CNT_1G(RX_SIZE1519TOMAX, i, &c->rx_size1519_max, cmd);

        REG_CNT_1G_ONE(TX_OUT_BYTES, i, &c->tx_out_bytes, cmd);
        REG_CNT_1G(TX_PAUSE, i, &c->tx_pause, cmd);
        REG_CNT_1G(TX_OK_BYTES, i, &c->tx_ok_bytes, cmd);
        REG_CNT_1G(TX_UC, i, &c->tx_unicast, cmd);
        REG_CNT_1G(TX_MC, i, &c->tx_multicast, cmd);
        REG_CNT_1G(TX_BC, i, &c->tx_broadcast, cmd);
        REG_CNT_1G(TX_SIZE64, i, &c->tx_size64, cmd);
        REG_CNT_1G(TX_SIZE65TO127, i, &c->tx_size65_127, cmd);
        REG_CNT_1G(TX_SIZE128TO255, i, &c->tx_size128_255, cmd);
        REG_CNT_1G(TX_SIZE256TO511, i, &c->tx_size256_511, cmd);
        REG_CNT_1G(TX_SIZE512TO1023, i, &c->tx_size512_1023, cmd);
        REG_CNT_1G(TX_SIZE1024TO1518, i, &c->tx_size1024_1518, cmd);
        REG_CNT_1G(TX_SIZE1519TOMAX, i, &c->tx_size1519_max, cmd);
        REG_CNT_1G_ONE(TX_MULTI_COLL, i, &c->tx_multi_coll, cmd);
        REG_CNT_1G_ONE(TX_LATE_COLL, i, &c->tx_late_coll, cmd);
        REG_CNT_1G_ONE(TX_XCOLL, i, &c->tx_xcoll, cmd);
        REG_CNT_1G_ONE(TX_DEFER, i, &c->tx_defer, cmd);
        REG_CNT_1G_ONE(TX_XDEFER, i, &c->tx_xdefer, cmd);
        REG_CNT_1G_ONE(TX_BACKOFF1, i, &c->tx_backoff1, cmd);
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
        if (vtss_state->vtss_features[FEATURE_QOS_FRAME_PREEMPTION]) {
            REG_CNT_1G_ONE(MM_RX_ASSEMBLY_ERR, i, &c->rx_mm_assembly_errors, cmd);
            REG_CNT_1G_ONE(MM_RX_SMD_ERR, i, &c->rx_mm_smd_errors, cmd);
            REG_CNT_1G_ONE(MM_RX_ASSEMBLY_OK, i, &c->rx_mm_assembly_ok, cmd);
            REG_CNT_1G_ONE(MM_RX_MERGE_FRAG, i, &c->rx_mm_fragments, cmd);
            REG_CNT_1G_ONE(MM_TX_PFRAGMENT, i, &c->tx_mm_fragments, cmd);
        }
#endif
    } else {
        /* DEV5G/DEV10G/DEV25G counters */
        port = VTSS_CHIP_PORT(port_no);
#if defined(VTSS_TO_DEV10G_0)
        i = VTSS_TO_HIGH_DEV(port);
        REG_CNT_10G_ONE(RX_IN_BYTES, i, &c->rx_in_bytes, cmd);
        REG_CNT_10G(RX_SYMBOL_ERR, i, &c->rx_symbol_err, cmd);
        REG_CNT_10G(RX_PAUSE, i, &c->rx_pause, cmd);
        REG_CNT_10G(RX_UNSUP_OPCODE, i, &c->rx_unsup_opcode, cmd);
        REG_CNT_10G(RX_OK_BYTES, i, &c->rx_ok_bytes, cmd);
        REG_CNT_10G(RX_BAD_BYTES, i, &c->rx_bad_bytes, cmd);
        REG_CNT_10G(RX_UC, i, &c->rx_unicast, cmd);
        REG_CNT_10G(RX_MC, i, &c->rx_multicast, cmd);
        REG_CNT_10G(RX_BC, i, &c->rx_broadcast, cmd);
        REG_CNT_10G(RX_CRC_ERR, i, &c->rx_crc_err, cmd);
        REG_CNT_10G(RX_UNDERSIZE, i, &c->rx_undersize, cmd);
        REG_CNT_10G(RX_FRAGMENTS, i, &c->rx_fragments, cmd);
        REG_CNT_10G(RX_IN_RANGE_LEN_ERR, i, &c->rx_in_range_len_err, cmd);
        REG_CNT_10G(RX_OUT_OF_RANGE_LEN_ERR, i, &c->rx_out_of_range_len_err, cmd);
        REG_CNT_10G(RX_OVERSIZE, i, &c->rx_oversize, cmd);
        REG_CNT_10G(RX_JABBERS, i, &c->rx_jabbers, cmd);
        REG_CNT_10G(RX_SIZE64, i, &c->rx_size64, cmd);
        REG_CNT_10G(RX_SIZE65TO127, i, &c->rx_size65_127, cmd);
        REG_CNT_10G(RX_SIZE128TO255, i, &c->rx_size128_255, cmd);
        REG_CNT_10G(RX_SIZE256TO511, i, &c->rx_size256_511, cmd);
        REG_CNT_10G(RX_SIZE512TO1023, i, &c->rx_size512_1023, cmd);
        REG_CNT_10G(RX_SIZE1024TO1518, i, &c->rx_size1024_1518, cmd);
        REG_CNT_10G(RX_SIZE1519TOMAX, i, &c->rx_size1519_max, cmd);

        REG_CNT_10G_ONE(TX_OUT_BYTES, i, &c->tx_out_bytes, cmd);
        REG_CNT_10G(TX_PAUSE, i, &c->tx_pause, cmd);
        REG_CNT_10G(TX_OK_BYTES, i, &c->tx_ok_bytes, cmd);
        REG_CNT_10G(TX_UC, i, &c->tx_unicast, cmd);
        REG_CNT_10G(TX_MC, i, &c->tx_multicast, cmd);
        REG_CNT_10G(TX_BC, i, &c->tx_broadcast, cmd);
        REG_CNT_10G(TX_SIZE64, i, &c->tx_size64, cmd);
        REG_CNT_10G(TX_SIZE65TO127, i, &c->tx_size65_127, cmd);
        REG_CNT_10G(TX_SIZE128TO255, i, &c->tx_size128_255, cmd);
        REG_CNT_10G(TX_SIZE256TO511, i, &c->tx_size256_511, cmd);
        REG_CNT_10G(TX_SIZE512TO1023, i, &c->tx_size512_1023, cmd);
        REG_CNT_10G(TX_SIZE1024TO1518, i, &c->tx_size1024_1518, cmd);
        REG_CNT_10G(TX_SIZE1519TOMAX, i, &c->tx_size1519_max, cmd);
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
        if (vtss_state->vtss_features[FEATURE_QOS_FRAME_PREEMPTION]) {
            REG_CNT_10G_ONE(MM_RX_ASSEMBLY_ERR, i, &c->rx_mm_assembly_errors, cmd);
            REG_CNT_10G_ONE(MM_RX_SMD_ERR, i, &c->rx_mm_smd_errors, cmd);
            REG_CNT_10G_ONE(MM_RX_ASSEMBLY_OK, i, &c->rx_mm_assembly_ok, cmd);
            REG_CNT_10G_ONE(MM_RX_MERGE_FRAG, i, &c->rx_mm_fragments, cmd);
            REG_CNT_10G_ONE(MM_TX_PFRAGMENT, i, &c->tx_mm_fragments, cmd);
        }
#endif
#endif
    }

    /* QSYS counters */
    REG_WR(VTSS_XQS_STAT_CFG, VTSS_F_XQS_STAT_CFG_STAT_VIEW(port));
    addr = 16U;
    for (i = 0U; i < VTSS_PRIOS; i++) {
        VTSS_RC(vtss_fa_qsys_counter_update(vtss_state, &addr, &c->tx_green_drops[i], cmd));
    }
    for (i = 0U; i < VTSS_PRIOS; i++) {
        VTSS_RC(vtss_fa_qsys_counter_update(vtss_state, &addr, &c->tx_yellow_drops[i], cmd));
    }
    addr = 256U;
    for (i = 0U; i < VTSS_PRIOS; i++) {
        VTSS_RC(vtss_fa_qsys_counter_update(vtss_state, &addr, &c->tx_green_class[i], cmd));
    }
    for (i = 0U; i < VTSS_PRIOS; i++) {
        VTSS_RC(vtss_fa_qsys_counter_update(vtss_state, &addr, &c->tx_yellow_class[i], cmd));
    }
    VTSS_RC(vtss_fa_qsys_counter_update(vtss_state, &addr, &c->tx_queue_drops, cmd));

    /* ANA_AC counters */
    REG_CNT_ANA_AC(PORT_STAT_LSB_CNT(port, REG_CNT_ANA_AC_PORT_FILTER), &c->rx_local_drops, cmd);
    REG_CNT_ANA_AC(PORT_STAT_LSB_CNT(port, REG_CNT_ANA_AC_PORT_POLICER_DROPS), &c->rx_policer_drops,
                   cmd);
#if defined(VTSS_FEATURE_ATS)
    REG_CNT_ANA_AC(PORT_STAT_LSB_CNT(port, REG_CNT_ANA_AC_PORT_ATS_DROPS), &c->rx_ats_drops, cmd);
#endif
    for (i = 0U; i < VTSS_PRIOS; i++) {
        REG_CNT_ANA_AC(QUEUE_STAT_LSB_CNT(port * 8U + i, REG_CNT_ANA_AC_QUEUE_PRIO),
                       &c->rx_class[i], cmd);
    }

    if (counters == NULL) {
        return VTSS_RC_OK;
    }

    /* Proprietary counters */
    prop = &counters->prop;
    for (i = 0U; i < VTSS_PRIOS; i++) {
        prop->rx_prio[i] = c->rx_class[i].value;
        prop->tx_prio[i] = (c->tx_yellow_class[i].value + c->tx_green_class[i].value);
    }

    /* RMON Rx counters */
    rmon = &counters->rmon;
    rmon->rx_etherStatsDropEvents = c->rx_policer_drops.value;
    rmon->rx_etherStatsOctets = (CNT_SUM(c->rx_ok_bytes) + CNT_SUM(c->rx_bad_bytes));
    rx_errors = (CNT_SUM(c->rx_crc_err) + CNT_SUM(c->rx_undersize) + CNT_SUM(c->rx_oversize) +
                 CNT_SUM(c->rx_symbol_err) + CNT_SUM(c->rx_jabbers) + CNT_SUM(c->rx_fragments));
    if (vtss_state->port.conf[port_no].frame_length_chk) {
        rx_errors += (CNT_SUM(c->rx_in_range_len_err) + CNT_SUM(c->rx_out_of_range_len_err));
    }
    rmon->rx_etherStatsPkts =
        (CNT_SUM(c->rx_unicast) + CNT_SUM(c->rx_multicast) + CNT_SUM(c->rx_broadcast) + rx_errors);
    rmon->rx_etherStatsBroadcastPkts = CNT_SUM(c->rx_broadcast);
    rmon->rx_etherStatsMulticastPkts = CNT_SUM(c->rx_multicast);
    rmon->rx_etherStatsCRCAlignErrors = CNT_SUM(c->rx_crc_err);
    rmon->rx_etherStatsUndersizePkts = CNT_SUM(c->rx_undersize);
    rmon->rx_etherStatsOversizePkts = CNT_SUM(c->rx_oversize);
    rmon->rx_etherStatsFragments = CNT_SUM(c->rx_fragments);
    rmon->rx_etherStatsJabbers = CNT_SUM(c->rx_jabbers);
    rmon->rx_etherStatsPkts64Octets = CNT_SUM(c->rx_size64);
    rmon->rx_etherStatsPkts65to127Octets = CNT_SUM(c->rx_size65_127);
    rmon->rx_etherStatsPkts128to255Octets = CNT_SUM(c->rx_size128_255);
    rmon->rx_etherStatsPkts256to511Octets = CNT_SUM(c->rx_size256_511);
    rmon->rx_etherStatsPkts512to1023Octets = CNT_SUM(c->rx_size512_1023);
    rmon->rx_etherStatsPkts1024to1518Octets = CNT_SUM(c->rx_size1024_1518);
    rmon->rx_etherStatsPkts1519toMaxOctets = CNT_SUM(c->rx_size1519_max);

    /* RMON Tx counters */
    rmon->tx_etherStatsDropEvents = c->tx_queue_drops.value;
    for (i = 0U; i < VTSS_PRIOS; i++) {
        rmon->tx_etherStatsDropEvents += (c->tx_green_drops[i].value + c->tx_yellow_drops[i].value);
    }
    rmon->tx_etherStatsPkts = (CNT_SUM(c->tx_unicast) + CNT_SUM(c->tx_multicast) +
                               CNT_SUM(c->tx_broadcast) + c->tx_late_coll.value);
    rmon->tx_etherStatsOctets = CNT_SUM(c->tx_ok_bytes);
    rmon->tx_etherStatsBroadcastPkts = CNT_SUM(c->tx_broadcast);
    rmon->tx_etherStatsMulticastPkts = CNT_SUM(c->tx_multicast);
    rmon->tx_etherStatsCollisions =
        (c->tx_multi_coll.value + c->tx_backoff1.value + c->tx_late_coll.value + c->tx_xcoll.value);
    rmon->tx_etherStatsPkts64Octets = CNT_SUM(c->tx_size64);
    rmon->tx_etherStatsPkts65to127Octets = CNT_SUM(c->tx_size65_127);
    rmon->tx_etherStatsPkts128to255Octets = CNT_SUM(c->tx_size128_255);
    rmon->tx_etherStatsPkts256to511Octets = CNT_SUM(c->tx_size256_511);
    rmon->tx_etherStatsPkts512to1023Octets = CNT_SUM(c->tx_size512_1023);
    rmon->tx_etherStatsPkts1024to1518Octets = CNT_SUM(c->tx_size1024_1518);
    rmon->tx_etherStatsPkts1519toMaxOctets = CNT_SUM(c->tx_size1519_max);

    /* Interfaces Group Rx counters */
    if_group = &counters->if_group;
    if_group->ifInOctets = rmon->rx_etherStatsOctets;
    if_group->ifInUcastPkts = CNT_SUM(c->rx_unicast);
    if_group->ifInMulticastPkts = CNT_SUM(c->rx_multicast);
    if_group->ifInBroadcastPkts = CNT_SUM(c->rx_broadcast);
    if_group->ifInNUcastPkts = (CNT_SUM(c->rx_multicast) + CNT_SUM(c->rx_broadcast));
    if_group->ifInDiscards = rmon->rx_etherStatsDropEvents;
    if_group->ifInErrors = rx_errors;

    /* Interfaces Group Tx counters */
    if_group->ifOutOctets = rmon->tx_etherStatsOctets;
    if_group->ifOutUcastPkts = CNT_SUM(c->tx_unicast);
    if_group->ifOutMulticastPkts = CNT_SUM(c->tx_multicast);
    if_group->ifOutBroadcastPkts = CNT_SUM(c->tx_broadcast);
    if_group->ifOutNUcastPkts = (CNT_SUM(c->tx_multicast) + CNT_SUM(c->tx_broadcast));
    if_group->ifOutDiscards = rmon->tx_etherStatsDropEvents;
    if_group->ifOutErrors = (c->tx_late_coll.value + c->tx_csense.value + c->tx_xcoll.value);

#if defined(VTSS_FEATURE_PORT_CNT_ETHER_LIKE)
    /* Ethernet-like Rx counters */
    elike = &counters->ethernet_like;
    elike->dot3StatsAlignmentErrors = 0; /* Not supported */
    elike->dot3StatsFCSErrors = CNT_SUM(c->rx_crc_err);
    elike->dot3StatsFrameTooLongs = CNT_SUM(c->rx_oversize);
    elike->dot3StatsSymbolErrors = CNT_SUM(c->rx_symbol_err);
    elike->dot3ControlInUnknownOpcodes = CNT_SUM(c->rx_unsup_opcode);
    elike->dot3InPauseFrames = CNT_SUM(c->rx_pause) + CNT_SUM(c->rx_unsup_opcode);

    /* Ethernet-like Tx counters */
    elike->dot3StatsSingleCollisionFrames = c->tx_backoff1.value;
    elike->dot3StatsMultipleCollisionFrames = c->tx_multi_coll.value;
    elike->dot3StatsDeferredTransmissions = c->tx_defer.value;
    elike->dot3StatsLateCollisions = c->tx_late_coll.value;
    elike->dot3StatsExcessiveCollisions = c->tx_xcoll.value;
    elike->dot3StatsCarrierSenseErrors = c->tx_csense.value;
    elike->dot3OutPauseFrames = CNT_SUM(c->tx_pause);
#endif /* VTSS_FEATURE_PORT_CNT_ETHER_LIKE */

#if defined(VTSS_FEATURE_PORT_CNT_BRIDGE)
    /* Bridge counters, including filtered frames with and without CRC error */
    counters->bridge.dot1dTpPortInDiscards = c->rx_local_drops.value;
#endif /* VTSS_FEATURE_PORT_CNT_BRIDGE */
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
    if (vtss_state->vtss_features[FEATURE_QOS_FRAME_PREEMPTION]) {
        vtss_port_dot3br_counters_t *dot3br = &counters->dot3br;

        /* 802.3br counters */
        dot3br->aMACMergeFrameAssErrorCount = c->rx_mm_assembly_errors.value;
        dot3br->aMACMergeFrameSmdErrorCount = c->rx_mm_smd_errors.value;
        dot3br->aMACMergeFrameAssOkCount = c->rx_mm_assembly_ok.value;
        dot3br->aMACMergeFragCountRx = c->rx_mm_fragments.value;
        dot3br->aMACMergeFragCountTx = c->tx_mm_fragments.value;
        dot3br->aMACMergeHoldCount = 0;
    }
#endif /* VTSS_FEATURE_QOS_FRAME_PREEMPTION */
    return VTSS_RC_OK;
}

static vtss_rc fa_port_counters(vtss_state_t               *vtss_state,
                                const vtss_port_no_t        port_no,
                                vtss_port_counters_t *const counters,
                                vtss_counter_cmd_t          cmd)
{
    return fa_port_counters_chip(vtss_state, port_no,
                                 &vtss_state->port.counters[port_no].counter.fa, counters, cmd);
}

#if defined(VTSS_FEATURE_ATS)
vtss_rc vtss_fa_ats_port_drops(vtss_state_t        *vtss_state,
                               const vtss_port_no_t port_no,
                               vtss_counter_cmd_t   cmd,
                               u64                 *value)
{
    vtss_chip_counter_t *c = &vtss_state->port.counters[port_no].counter.fa.rx_ats_drops;
    u32                  port = VTSS_CHIP_PORT(port_no);

    REG_CNT_ANA_AC(PORT_STAT_LSB_CNT(port, REG_CNT_ANA_AC_PORT_ATS_DROPS), c, cmd);
    *value = c->value;
    return VTSS_RC_OK;
}
#endif

vtss_rc vtss_cil_port_counters_update(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
    return fa_port_counters(vtss_state, port_no, NULL, VTSS_COUNTER_CMD_UPDATE);
}

vtss_rc vtss_cil_port_counters_clear(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
    return fa_port_counters(vtss_state, port_no, NULL, VTSS_COUNTER_CMD_CLEAR);
}

vtss_rc vtss_cil_port_basic_counters_get(struct vtss_state_s         *vtss_state,
                                         const vtss_port_no_t         port_no,
                                         vtss_basic_counters_t *const counters)
{
    vtss_port_fa_counters_t *c = &vtss_state->port.counters[port_no].counter.fa;

    VTSS_RC(fa_port_counters(vtss_state, port_no, NULL, VTSS_COUNTER_CMD_UPDATE));
    counters->rx_frames =
        (u32)(CNT_SUM(c->rx_unicast) + CNT_SUM(c->rx_multicast) + CNT_SUM(c->rx_broadcast));
    counters->tx_frames = (u32)(CNT_SUM(c->tx_unicast) + CNT_SUM(c->tx_multicast) +
                                CNT_SUM(c->tx_broadcast) + c->tx_late_coll.value);
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_counters_get(struct vtss_state_s        *vtss_state,
                                   const vtss_port_no_t        port_no,
                                   vtss_port_counters_t *const counters)
{
    VTSS_MEMSET(counters, 0, sizeof(*counters));
    return fa_port_counters(vtss_state, port_no, counters, VTSS_COUNTER_CMD_UPDATE);
}

vtss_rc vtss_cil_port_forward_set(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_test_conf_set(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN969X)
    return fla_port_loopback_set(vtss_state, port_no);
#elif defined(VTSS_ARCH_LAN932X)
    return hb_port_loopback_set(vtss_state, port_no);
#else
    return VTSS_RC_ERROR;
#endif
}

vtss_rc vtss_cil_port_serdes_debug(struct vtss_state_s                  *vtss_state,
                                   const vtss_port_no_t                  port_no,
                                   const vtss_port_serdes_debug_t *const conf)
{
    VTSS_RC(fa_debug_serdes_set(vtss_state, port_no, conf));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_debug_get(struct vtss_state_s            *vtss_state,
                                       const vtss_port_no_t            port_no,
                                       vtss_port_serdes_debug_t *const conf)
{
    VTSS_RC(fa_debug_serdes_get(vtss_state, port_no, conf));
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_PORT_CONF_BULK)
/* Apply the port configuration to hardware */
/* Configuration is applied in parallel where possible */
vtss_rc vtss_cil_port_conf_set_bulk(struct vtss_state_s *vtss_state)
{
    vtss_port_conf_t       *conf;
    BOOL                    found_next_if;
    u32                     sdi, this_type, sd_type_org;
    vtss_port_no_t          port_no, start_port = 0U;
    vtss_sd10g_media_type_t md_type_org = VTSS_SD10G_MEDIA_PR_NONE;
    vtss_serdes_mode_t      this_mode, sd_mode_org = VTSS_SERDES_MODE_DISABLE;
    vtss_port_speed_t       speed_org = VTSS_SPEED_UNDEFINED;
    u64                     bulk_port_mask = vtss_state->port.bulk_port_mask, m64;
    vtss_rc                 bulk_rc = VTSS_RC_OK; /* aggregated per-port apply status */

    /* Apply the stored port config in normal manner - serdes'es are skipped */
    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        m64 = 1U;
        m64 <<= port_no;
        if ((bulk_port_mask & m64) > 0U) {
            if (vtss_cil_port_conf_set(vtss_state, port_no) != VTSS_RC_OK) {
                VTSS_E("Could not apply port conf to port %d", port_no);
                bulk_rc = VTSS_RC_ERROR;
            }
        }
    }

    /* Now configure the serdes'es in parallel */
    while (TRUE) {
        found_next_if = FALSE;
        vtss_state->port.bulk_port_mask = 0;

        /* Find serdes'es with identical configuration: serdes-mode, arch-type,
         * media-type and speed  */
        for (port_no = start_port; port_no < vtss_state->port_count; port_no++) {
            m64 = 1U;
            m64 <<= port_no;
            if ((bulk_port_mask & m64) == 0U) {
                continue;
            }
            conf = &vtss_state->port.conf[port_no];
            if (!found_next_if) {
                found_next_if = TRUE;
                /* serdes properties to be applied to all common ones */
                start_port = port_no;
                if (vtss_fa_port2sd(vtss_state, port_no, &sdi, &sd_type_org) != VTSS_RC_OK) {
                    continue;
                }
                md_type_org = conf->serdes.media_type;
                sd_mode_org = vtss_state->port.sd28_mode[vtss_fa_sd_lane_indx(vtss_state, port_no)];
                speed_org = conf->speed;
            } else {
                /* if next interface is different then break and apply */
                if (vtss_fa_port2sd(vtss_state, port_no, &sdi, &this_type) != VTSS_RC_OK) {
                    continue;
                }
                this_mode = vtss_state->port.sd28_mode[vtss_fa_sd_lane_indx(vtss_state, port_no)];
                if ((sd_mode_org != this_mode) || (sd_type_org != this_type) ||
                    (md_type_org != conf->serdes.media_type) || (speed_org != conf->speed)) {
                    break;
                }
            }
            // Only add one instance of the serdes to the mask
            u32 chip_port = VTSS_CHIP_PORT(port_no);
            if (sd_mode_org == VTSS_SERDES_MODE_QSGMII) {
                if (chip_port % 4U == 0U) {
                    vtss_state->port.bulk_port_mask |= m64;
                }
            } else if (sd_mode_org == VTSS_SERDES_MODE_QXGMII) {
#if defined(VTSS_ARCH_SPARX5)
                if (chip_port > 47U) {
                    vtss_state->port.bulk_port_mask |= m64;
                }
#else
                if (chip_port % 4U == 0U) {
                    vtss_state->port.bulk_port_mask |= m64;
                }
#endif
            } else {
                vtss_state->port.bulk_port_mask |= m64;
            }
        }

        /* Apply the config to serdes'es defined in
         * 'vtss_state->port.bulk_port_mask' */
        if (vtss_state->port.bulk_port_mask > 0U) {
            if (vtss_fa_sd_cfg(vtss_state, start_port, sd_mode_org) != VTSS_RC_OK) {
                VTSS_E("Could not set common serdes");
            }
        }

        if (port_no == vtss_state->port_count) {
            break;
        }

        start_port = port_no;
    }

    vtss_state->port.bulk_state = VTSS_PORT_BULK_DISABLED;
    vtss_state->port.bulk_port_mask = 0;
    return bulk_rc;
}
#endif /* VTSS_FEATURE_PORT_CONF_BULK */

vtss_rc vtss_cil_port_ifh_set(struct vtss_state_s *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_ifh_t *ifh = &vtss_state->port.ifh_conf[port_no];
    u32              port = VTSS_CHIP_PORT(port_no), inj = 0U, xtr = 0U;

    // Control IFH insertion and parsing
    if (ifh->ena_inj_header) {
        inj = (ifh->inj_pfx == VTSS_IFH_PFX_NONE ? 1U : 2U);
    }
    if (ifh->ena_xtr_header) {
        xtr = (ifh->xtr_pfx == VTSS_IFH_PFX_NONE ? 1U : 2U);
    }
    REG_WRM(VTSS_ASM_PORT_CFG(port),
            VTSS_F_ASM_PORT_CFG_SKIP_PREAMBLE_ENA(inj == 1U) |
                VTSS_F_ASM_PORT_CFG_INJ_FORMAT_CFG(inj),
            VTSS_M_ASM_PORT_CFG_SKIP_PREAMBLE_ENA | VTSS_M_ASM_PORT_CFG_INJ_FORMAT_CFG);
    REG_WRM(VTSS_REW_IFH_CTRL(port), VTSS_F_REW_IFH_CTRL_KEEP_IFH_SEL(xtr),
            VTSS_M_REW_IFH_CTRL_KEEP_IFH_SEL);
    return VTSS_RC_OK;
}

/* - Debug print --------------------------------------------------- */

#define FA_DEBUG_MAC(ss, addr, i, name)                                                            \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEV1G_MAC_##addr), i, "MAC_" name)
#define FA_DEBUG_GMII_MAC(ss, addr, i, name)                                                       \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEVGMII_MAC_##addr), i, "MAC_" name)
#define FA_DEBUG_PCS(ss, addr, i, name)                                                            \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEV1G_PCS1G_##addr), i, "PCS1G_" name)
#define FA_DEBUG_10G_MAC(ss, addr, i, name)                                                        \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEV10G_MAC_##addr), i, "MAC_" name)
#define FA_DEBUG_FX100(ss, addr, i, name)                                                          \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEV1G_##addr), i, name)
#define FA_DEBUG_ALL(ss, addr, i, name)                                                            \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_##addr), i, name)

static vtss_rc fa_debug_chip_port(vtss_state_t                  *vtss_state,
                                  lmu_ss_t                      *ss,
                                  const vtss_debug_info_t *const info,
                                  vtss_port_no_t                 port_no)
{
    u32               port = VTSS_CHIP_PORT(port_no);
    u32               sd_indx, sd_type, sd;
    u32               tgt = vtss_fa_dev_tgt(vtss_state, port_no);
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];

    if (fa_is_high_speed_device(vtss_state, port_no)) {
#if defined(VTSS_TO_DEV10G_0)
        BOOL rs_fec = FALSE, r_fec = FALSE;
        tgt = VTSS_TO_HIGH_DEV(port);
        u32 value, val2, usx, pcs_st,
            pcs = VTSS_TO_PCS_TGT(port); // only for 5G/10G/25G PCS
        BOOL lock, hi_ber, spd25g = vtss_state->port.current_speed[port_no] == VTSS_SPEED_25G;
        FA_DEBUG_ALL(ss, DEV10G_DEV_RST_CTRL(tgt), port, "DEV10G_DEV_RST_CTRL");
        FA_DEBUG_10G_MAC(ss, TX_MONITOR_STICKY(tgt), port, "TX_MONITOR_STICKY");
        FA_DEBUG_10G_MAC(ss, ENA_CFG(tgt), port, "ENA_CFG");
        FA_DEBUG_10G_MAC(ss, MODE_CFG(tgt), port, "MODE_CFG");
        if (conf->if_type == VTSS_PORT_INTERFACE_USXGMII) {
            //            REG_RD(VTSS_DEV10G_USXGMII_ANEG_STATUS(tgt), &usx);
            FA_DEBUG_ALL(ss, DEV10G_USXGMII_ANEG_STATUS(tgt), port, "USXGMII_ANEG_STATUS");
            FA_DEBUG_ALL(ss, DEV10G_USXGMII_ANEG_CFG(tgt), port, "USXGMII_ANEG_CFG");
        }
        pr("\nLink status (MAC/PCS):\n");
        pr("port          local_fault   remote_fault  idle_state    rx_blk_lock   rx_hi_ber   rsfec/rfec\n");
        REG_RD(VTSS_DEV10G_MAC_TX_MONITOR_STICKY(tgt), &value);
        REG_RD(VTSS_DEV10G_PCS25G_STATUS(tgt), &val2);
        REG_RD(VTSS_PCS_10GBASE_R_PCS_STATUS(pcs), &pcs_st);
        REG_RD(VTSS_DEV10G_USXGMII_PCS_STATUS(tgt), &usx);
        if (spd25g) {
            lock = (VTSS_X_DEV10G_PCS25G_STATUS_BLOCK_LOCK(val2) > 0U);
            hi_ber = (VTSS_X_DEV10G_PCS25G_STATUS_HI_BER(val2) > 0U);
        } else {
            if (conf->if_type == VTSS_PORT_INTERFACE_USXGMII) {
                lock = (VTSS_X_DEV10G_USXGMII_PCS_STATUS_USXGMII_BLOCK_LOCK(usx) > 0U);
            } else {
                lock = (VTSS_X_PCS_10GBASE_R_PCS_STATUS_RX_BLOCK_LOCK(pcs_st) > 0U);
            }
            hi_ber = (VTSS_X_PCS_10GBASE_R_PCS_STATUS_RX_HI_BER(pcs_st) > 0U);
        }
#if defined(VTSS_FEATURE_PORT_KR_IRQ)
        rs_fec = vtss_state->port.kr_fec[port_no].rs_fec;
        r_fec = vtss_state->port.kr_fec[port_no].r_fec;
#endif
        pr("%-13d %-13d %-13d %-13d %-13d %-13d %d/%-13d\n", port,
           VTSS_X_DEV10G_MAC_TX_MONITOR_STICKY_LOCAL_ERR_STATE_STICKY(value),
           VTSS_X_DEV10G_MAC_TX_MONITOR_STICKY_REMOTE_ERR_STATE_STICKY(value),
           VTSS_X_DEV10G_MAC_TX_MONITOR_STICKY_IDLE_STATE_STICKY(value), lock, hi_ber, rs_fec,
           r_fec);
        // Clear the stickies
        REG_WR(VTSS_PCS_10GBASE_R_PCS_STATUS(pcs), 0xFFFFFFFFU);
#endif
#if defined(VTSS_TO_DEVGMII_0)
    } else if (VTSS_PORT_IS_GMII(port)) {
        /* DEVGMII: MAC only, no PCS */
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEVGMII_DEV_RST_CTRL(tgt)), port,
                               "DEV_RST_CTRL");
        FA_DEBUG_GMII_MAC(ss, ENA_CFG(tgt), port, "ENA_CFG");
        FA_DEBUG_GMII_MAC(ss, MODE_CFG(tgt), port, "MODE_CFG");
        FA_DEBUG_GMII_MAC(ss, MAXLEN_CFG(tgt), port, "MAXLEN_CFG");
        FA_DEBUG_GMII_MAC(ss, TAGS_CFG(tgt), port, "TAGS_CFG");
        FA_DEBUG_REGX_NAME(ss, DSM, RX_PAUSE_CFG, port, "RX_PAUSE_CFG");
        FA_DEBUG_REGX_NAME(ss, DSM, ETH_FC_CFG, port, "ETH_FC_CFG");
#endif
    } else {
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEV1G_DEV_RST_CTRL(tgt)), port,
                               "DEV_RST_CTRL");
        FA_DEBUG_MAC(ss, ENA_CFG(tgt), port, "ENA_CFG");
        FA_DEBUG_MAC(ss, MODE_CFG(tgt), port, "MODE_CFG");
        FA_DEBUG_MAC(ss, MAXLEN_CFG(tgt), port, "MAXLEN_CFG");
        FA_DEBUG_MAC(ss, TAGS_CFG(tgt), port, "TAGS_CFG");
        FA_DEBUG_REGX_NAME(ss, DSM, RX_PAUSE_CFG, port, "RX_PAUSE_CFG");
        FA_DEBUG_REGX_NAME(ss, DSM, ETH_FC_CFG, port, "ETH_FC_CFG");
        if (conf->if_type == VTSS_PORT_INTERFACE_100FX) {
            FA_DEBUG_FX100(ss, PCS_FX100_CFG(tgt), port, "PCS_FX100_CFG");
            FA_DEBUG_FX100(ss, PCS_FX100_STATUS(tgt), port, "FX100_STATUS");
        } else {
            FA_DEBUG_PCS(ss, CFG(tgt), port, "CFG");
            FA_DEBUG_PCS(ss, MODE_CFG(tgt), port, "MODE_CFG");
            FA_DEBUG_PCS(ss, SD_CFG(tgt), port, "SD_CFG");
            FA_DEBUG_PCS(ss, ANEG_CFG(tgt), port, "ANEG_CFG");
            FA_DEBUG_PCS(ss, ANEG_STATUS(tgt), port, "ANEG_STATUS");
            FA_DEBUG_PCS(ss, LINK_STATUS(tgt), port, "LINK_STATUS");
        }
    }

    pr("\nSerdes:\n");
    if (vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type) == VTSS_RC_OK) {
        if (sd_type == FA_SERDES_TYPE_10G) {
            sd = sd_indx + RT_SERDES_10G_START;
        } else if (sd_type == FA_SERDES_TYPE_25G) {
            sd = sd_indx + RT_SERDES_25G_START;
        } else {
            sd = sd_indx;
        }
    } else {
        sd_type = FA_SERDES_TYPE_UNKNOWN;
        sd_indx = 0U;
        sd = 0U;
    }
    pr("Port is mapped to serdes %s index %d (S%d)\n",
       (sd_type == FA_SERDES_TYPE_6G)    ? "SD6G"
       : (sd_type == FA_SERDES_TYPE_10G) ? "SD10G"
       : (sd_type == FA_SERDES_TYPE_25G) ? "SD25G"
                                         : "N/A",
       sd_indx, sd);
    pr("\n");

    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
static void print_reg_bit(lmu_ss_t *ss, BOOL bt, char *name)
{
    if (bt) {
        pr("%s ", name);
    }
}
static char *fa_kr_aneg_sm(u32 reg)
{
    switch (reg) {
    case 0:  return "AN_ENABLE(0)";
    case 1:  return "XMI_DISABLE(1)";
    case 2:  return "ABILITY_DET(2)";
    case 3:  return "ACK_DET(3)";
    case 4:  return "COMPLETE_ACK(4)";
    case 5:  return "TRAIN(5)";
    case 6:  return "AN_GOOD_CHK(6)";
    case 7:  return "AN_GOOD(7)";
    case 8:  return "RATE_DET(8)";
    case 11: return "LINK_STAT_CHK(11)";
    case 12: return "PARLL_DET_FAULT(12)";
    case 13: return "WAIT_RATE_DONE(13)";
    case 14: return "NXTPG_WAIT(14)";
    default: return "?";
    }
}

static char *fa_kr_aneg_rate(u32 reg)
{
    switch (reg) {
    case 0:  return "No Change";
    case 7:  return "25G-KR";
    case 8:  return "25G-KR-S";
    case 9:  return "10G-KR";
    case 10: return "10G-KX4";
    case 11: return "5G-KR";
    case 12: return "2.5G-KX";
    case 13: return "1G-KX";
    default: return "other";
    }
}

static vtss_rc fa_debug_chip_kr(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info,
                                vtss_port_no_t                 port_no)
{
    u32 val;
    u32 tgt;
    u32 p = VTSS_CHIP_PORT(port_no);

    if (!PORT_IS_KR_CAP(port_no)) {
        return VTSS_RC_OK;
    }
    tgt = vtss_to_sd10g_kr(vtss_state, p);

    pr("Port %d:", p);
    REG_RD(VTSS_IP_KRANEG_IRQ_VEC(tgt), &val);
    REG_WR(VTSS_IP_KRANEG_IRQ_VEC(tgt), val);
    if (val > 0) {
        pr("\n  IRQ:       ");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_KR_ACTV(val), "KR_ACTV");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_LPSVALID(val), "LPSVALID");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_WT_DONE(val), "LPSVALID");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_MW_DONE(val), "MW_DONE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_BER_BUSY_0(val), "BER_BUSY_0");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_BER_BUSY_1(val), "BER_BUSY_1");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_REM_RDY_0(val), "REM_RDY_0");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_REM_RDY_1(val), "REM_RDY_1");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_FRLOCK_0(val), "FRLOCK_0");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_FRLOCK_1(val), "FRLOCK_1");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_DME_VIOL_0(val), "DME_VIOL_0");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_DME_VIOL_1(val), "DME_VIOL_1");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_AN_XMIT_DISABLE(val), "AN_XMIT_DISABLE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_AN_TRAIN(val), "AN_TRAIN");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_AN_RATE_DET(val), "AN_RATE_DET");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_CMPL_ACK(val), "CMPL_ACK");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_AN_GOOD(val), "AN_GOOD");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_LINK_FAIL(val), "LINK_FAIL");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_ABD_FAIL(val), "ABD_FAIL");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_ACK_FAIL(val), "ACK_FAIL");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_NP_FAIL(val), "NP_FAIL");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_NP_RX(val), "NP_RX");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_INCP_LINK(val), "INCP_LINK");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_GEN0_DONE(val), "GEN0_DONE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_IRQ_VEC_GEN1_DONE(val), "GEN1_DONE");
        if (VTSS_X_IP_KRANEG_IRQ_VEC_AN_RATE(val) > 0) {
            pr("AN_RATE:%s ", fa_kr_aneg_rate(VTSS_X_IP_KRANEG_IRQ_VEC_AN_RATE(val)));
        }
    }

    REG_RD(VTSS_IP_KRANEG_FW_MSG(tgt), &val);
    if (val > 0) {
        pr("\n  FW_MSG:    ");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_MSG_TR_DONE(val), "TR_DONE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_MSG_LDCOEF_VLD(val), "LDCOEF_VLD");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_MSG_LDSTAT_VLD(val), "LDSTAT_VLD");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_MSG_NP_LOADED(val), "NP_LOADED");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_MSG_RATE_DONE(val), "RATE_DONE");
    }
    REG_RD(VTSS_IP_KRANEG_FW_REQ(tgt), &val);
    if (val > 0) {
        pr("\n  FW_REQ:    ");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_REQ_BER_EN(val), "BER_EN");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_REQ_GEN0_TMR_START(val), "GEN0_TMR_START");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_REQ_GEN1_TMR_START(val), "GEN1_TMR_START");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_REQ_WT_START(val), "WT_START");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_FW_REQ_MW_START(val), "MW_START");
    }
    REG_RD(VTSS_IP_KRANEG_AN_SM(tgt), &val);
    REG_WR(VTSS_IP_KRANEG_AN_SM(tgt), val);
    if (val > 0) {
        pr("\n  AN_SM:     ");
        pr("%s ", fa_kr_aneg_sm(VTSS_X_IP_KRANEG_AN_SM_AN_SM(val)));
        pr("ABDET_CNT:%d ", VTSS_X_IP_KRANEG_AN_SM_ABDET_CNT(val));
    }
    REG_RD(VTSS_IP_KRANEG_AN_HIST(tgt), &val);
    REG_WR(VTSS_IP_KRANEG_AN_HIST(tgt), val);
    if (val > 0) {
        pr("\n  AN_HIST:   ");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 0, 1), "AN_ENA(0)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 1, 1), "XMI_DIS(1)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 2, 1), "ABI_DET(2)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 3, 1), "ACK_DET(3)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 4, 1), "COM_ACK(4)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 5, 1), "TRAIN(5)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 6, 1), "AN_GOOD_CHK(6)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 7, 1), "AN_GOOD(7)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 8, 1), "RATE_CHK(8)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 11, 1), "LNK_ST_CHK(11)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 12, 1), "PARL_DET_FAUL(12)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 13, 1), "WAIT_RT_DONE(13)");
        print_reg_bit(ss, VTSS_EXTRACT_BITFIELD(val, 14, 1), "NXT_PG_WAIT(14)");
    }
    REG_RD(VTSS_IP_KRANEG_AN_STS0(tgt), &val);
    REG_WR(VTSS_IP_KRANEG_AN_STS0(tgt), val);
    if (val > 0) {
        pr("\n  AN_STAT_0: ");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_PARDETFLT(val), "PARDETFLT");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_NPSTAT(val), "NPSTAT");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_PG_RCVD(val), "PG_RCVD");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_AN_COMPLETE(val), "AN_COMPLETE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_REM_FLT(val), "REM_FLT");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_AN_ABLE(val), "AN_ABLE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_LINKSTAT(val), "LINKSTAT");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS0_AN_LP_ABLE(val), "AN_LP_ABLE");
    }

    REG_RD(VTSS_IP_KRANEG_AN_STS1(tgt), &val);
    REG_WR(VTSS_IP_KRANEG_AN_STS1(tgt), val);
    if (val > 0) {
        pr("\n  AN_STAT_1: ");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS1_KR_ACTV(val), "KR_ACTV");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS1_SYNC8B10B(val), "SYNC8B10B");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS1_SYNC10G(val), "SYNC10G");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS1_NONCE_MATCH(val), "NONCE");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_AN_STS1_INCP_LINK(val), "INCP_LINK");
        if (VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(val) > 0) {
            pr("LINK_HCD:%s ", fa_kr_aneg_rate(VTSS_X_IP_KRANEG_AN_STS1_LINK_HCD(val)));
        }
    }

    REG_RD(VTSS_IP_KRANEG_BP_ETH_STS(tgt), &val);
    if (val > 0) {
        pr("\n  BP_ETH_ST: ");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_5G_KR(val), "AN_NEG_5G_KR");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_2P5G_KX(val), "AN_NEG_2P5G_KX");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_25G_KR(val), "AN_NEG_25G_KR");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_25G_KR_S(val), "AN_NEG_25G_KR_S");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_RS_FEC(val), "AN_NEG_RS_FEC");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_R_FEC(val), "AN_NEG_R_FEC");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_10G_KR(val), "AN_NEG_10G_KR");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_NEG_1G_KX(val), "AN_NEG_1G_KX");
        print_reg_bit(ss, VTSS_X_IP_KRANEG_BP_ETH_STS_AN_BP_ABLE(val), "AN_BP_ABLE");
    }
    pr("\n");

    return VTSS_RC_OK;
}
#endif // VTSS_FEATURE_PORT_KR_IRQ

static vtss_rc fa_debug_serdes(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)

{
    vtss_port_no_t port_no;

    if (info->has_action && info->action == 0U) {
        pr("Serdes actions:\n");
        pr("0: Show actions\n");
        pr("1: Dump Serdes registers\n");
        pr("2: Show normal eye diagram\n");
        pr("3: Read fast eye height\n");
        pr("4: Read eye area (25G)\n");
        pr("5: Read DFE settings\n");
        pr("6: Read CTLE settings\n");
        pr("7: Enable Oscal (25G)\n");
        pr("8: Disable DFE\n");
        pr("9: Enable  DFE (auto mode)\n");
        pr("10: Read TxEQ settings\n");
        pr("11: Enable Tx square wave\n");
        pr("12: Disable Tx square wave\n");
        pr("13: Auto adjust VGA gain\n");
        pr("14: Auto adjust EQR gain\n");
        pr("15: Auto adjust EQC gain\n");
        pr("16: Perform CTLE adjustment (13,14,15,13) \n");
        pr("20: INIT\n");
        pr("21: CM1 DECR\n");
        pr("22: CM1 INCR\n");
        pr("23: CP1 DECR\n");
        pr("24: CP1 INCR\n");
        pr("25: CM0 DECR\n");
        pr("26: CM0 INCR\n");
        return VTSS_RC_OK;
    }
    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        if (info->port_list[port_no]) {
            VTSS_RC(fa_debug_chip_serdes(vtss_state, ss, info, port_no));
        }
    }

    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
static vtss_rc fa_debug_kr(vtss_state_t                  *vtss_state,
                           lmu_ss_t                      *ss,
                           const vtss_debug_info_t *const info)

{
    vtss_port_no_t port_no;

    if (info->has_action && info->action == 0) {
        pr("Serdes actions:\n");
        pr("0: Show actions\n");
        pr("1: Dump kr\n");
        return VTSS_RC_OK;
    }
    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        if (info->port_list[port_no] == 0) {
            continue;
        }
        VTSS_RC(fa_debug_chip_kr(vtss_state, ss, info, port_no));
    } /* Port loop */

    return VTSS_RC_OK;
}
#endif // VTSS_FEATURE_PORT_KR_IRQ

#if defined(VTSS_ARCH_SPARX5)
static vtss_rc fa_debug_mux(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)

{
    u32 val, val2;

    REG_RD(VTSS_PORT_CONF_USXGMII_ENA, &val2);
    for (u32 a = 0; a < 32; a++) {
        if ((val2 & VTSS_BIT(a)) == 0) {
            continue;
        }
        REG_RD(VTSS_PORT_CONF_USXGMII_CFG(a), &val);
        if (VTSS_X_PORT_CONF_USXGMII_CFG_NUM_PORTS(val) == 0) {
            pr("port mode 0 not supported\n");
            if (a > 15) {
                pr("USX extender:%d is in SXGMII mode with chip port %d --> SD%d\n", a, a + 32,
                   a + 1);
            }
        } else if (VTSS_X_PORT_CONF_USXGMII_CFG_NUM_PORTS(val) == 1) {
            pr("port mode 1 not supported\n");
        } else {
            pr("USX extender:%d is in QXGMII mode with chip ports: [", a);
            for (u32 i = 0; i < 4; i++) {
                pr("  %d", a - 16 + i * 16);
            }
            pr(" ]  --> SD%d\n", a + 1);
        }
    }
    REG_RD(VTSS_PORT_CONF_QSGMII_ENA, &val2);
    for (u32 a = 0; a < 12; a++) {
        if ((val2 & VTSS_BIT(a)) == 0) {
            continue;
        }
        pr("MUX:%d is in QSGMII mode with chip ports: [", a);
        for (u32 i = 0; i < 4; i++) {
            pr("  %d", a * 4 + i);
        }
        pr(" ]  --> SD%d\n", a + 13);
    }

    return VTSS_RC_OK;
}
#elif defined(VTSS_ARCH_LAN932X)
static vtss_rc fa_debug_mux(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    u32 i, tgt;

    vtss_fa_debug_reg_header(ss, "PORT_CONF");
    for (i = 0U; i < 2U; i++) {
        tgt = (i == 0U ? VTSS_TO_PORT_CONF_0 : VTSS_TO_PORT_CONF_1);
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_PORT_CONF_SD_MODES(tgt)), i,
                               "SD_MODES");
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_PORT_CONF_QSGMII_CFG(tgt)), i,
                               "QSGMII_CFG");
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_PORT_CONF_QSGMII_STAT(tgt)), i,
                               "QSGMII_STAT");
#if defined(VTSS_TO_SUNRISE_TOP)
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_SUNRISE_TOP_SERDES_CFG(i)), i,
                               "SUNRISE_TOP_SERDES_CFG");
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_SUNRISE_TOP_SERDES_STAT(i)), i,
                               "SUNRISE_TOP_SERDES_STAT");
#endif
    }
    return VTSS_RC_OK;
}
#else // Laguna
static vtss_rc fa_debug_mux(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    u32 val, val2, cp;

    REG_RD(VTSS_PORT_CONF_USXGMII_ENA, &val2);
    for (u32 a = 0U; a < 10U; a++) {
        if ((val2 & VTSS_BIT(a)) == 0U) {
            continue;
        }
        REG_RD(VTSS_PORT_CONF_USXGMII_CFG(a), &val);
        if (VTSS_X_PORT_CONF_USXGMII_CFG_NUM_PORTS(val) == 0U) {
            if (a == 0U) {
                cp = 0U;
            } else if (a == 1U) {
                cp = 4U;
            } else if (a <= 5U) {
                cp = 8U + (a - 2U) * 4U; /* DEV10G_8/12/16/20 */
            } else if (a == 6U) {
                cp = 24U;
            } else if (a == 7U) {
                cp = 25U;
            } else if (a == 8U) {
                cp = 26U;
            } else {
                cp = 27U;
            }
            pr("USX extender:%d is in USXGMII mode with chip port %d --> SD%d\n", a, cp, a);
        } else if (VTSS_X_PORT_CONF_USXGMII_CFG_NUM_PORTS(val) == 1U) {
            if (a < 2U || a > 5U) {
                pr("USX extender:%d not supported as DXGMII\n", a);
                continue;
            }
            pr("USX extender:%d is in DXGMII mode with chip ports: [", a);
            for (u32 i = 0U; i < 2U; i++) {
                pr("  %d", 8U + (a - 2U) * 4U + i);
            }
            pr(" ]  --> SD%d\n", a);
        } else {
            if (a < 2U || a > 5U) {
                pr("USX extender:%d not supported as QXGMII\n", a);
                continue;
            }
            pr("USX extender:%d is in QXGMII mode with chip ports: [", a);
            for (u32 i = 0U; i < 4U; i++) {
                pr("  %d", 8U + (a - 2U) * 4U + i);
            }
            pr(" ]  --> SD%d\n", a);
        }
    }
    REG_RD(VTSS_PORT_CONF_QSGMII_ENA, &val2);
    for (u32 a = 0U; a < 6U; a++) {
        if ((val2 & VTSS_BIT(a)) == 0U) {
            continue;
        }
        pr("MUX:%d is in QSGMII mode with chip ports: [", a);
        for (u32 i = 0U; i < 4U; i++) {
            pr("  %d", a * 4U + i);
        }
        pr(" ]  --> SD%d\n", a);
    }

    return VTSS_RC_OK;
}
#endif

static vtss_rc fa_debug_port(vtss_state_t                  *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info)

{
    vtss_port_no_t port_no;
    u32            port;
    lmu_fmt_buf_t  buf;

    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        if (!info->port_list[port_no]) {
            continue;
        }
        port = VTSS_CHIP_PORT(port_no);

        if (fa_is_high_speed_device(vtss_state, port_no)) {
            VTSS_FMT(buf, "Chip port %u (%u) Dev%s_%d", port, port_no,
                     VTSS_PORT_IS_25G(port)   ? "25G"
                     : VTSS_PORT_IS_10G(port) ? "10G"
                     : VTSS_PORT_IS_5G(port)  ? "5G"
                                              : "2G5",
                     vtss_port_dev_index(vtss_state, port));
        } else {
            VTSS_FMT(buf, "Chip port %u (%u) Dev%s_%d", port, port_no, "2G5", port);
        }

        vtss_fa_debug_reg_header(ss, buf.s);

        VTSS_RC(fa_debug_chip_port(vtss_state, ss, info, port_no));
    } /* Port loop */

    if (info->full) {
        pr("DSM Taxi calendar mappings:\n");
        (void)vtss_fa_dsm_cal_debug(vtss_state, ss);
        pr("\n");
        pr("Cell bus auto calendar mappings:\n");
        (void)vtss_fa_cell_cal_debug(vtss_state, ss);
    }

    return VTSS_RC_OK;
}

static void fa_debug_dual_cnt(lmu_ss_t            *ss,
                              const char          *col1,
                              const char          *col2,
                              vtss_dual_counter_t *c1,
                              vtss_dual_counter_t *c2,
                              BOOL                 mixed)
{
    u32                 i;
    lmu_fmt_buf_t       buf1, buf2;
    const char         *name;
    vtss_chip_counter_t ca, cb;

    for (i = 0U; i < 2U; i++) {
        if (i > 0U) {
            name = "pmac";
            ca.value = c1->pmac;
        } else {
            name = "emac";
            ca.value = c1->emac;
        }
        VTSS_FMT(buf1, "%s_%s", name, col1);
        if (col2 == NULL) {
            vtss_fa_debug_cnt(ss, buf1.s, NULL, &ca, NULL);
        } else {
            if (mixed) {
                VTSS_FMT(buf2, "%s", col2);
                col2 = NULL;
            } else if (VTSS_STRLEN(col2) != 0U) {
                VTSS_FMT(buf2, "%s_%s", name, col2);
            } else {
                VTSS_FMT(buf2, "");
            }
            cb.value = (i > 0U ? c2->pmac : c2->emac);
            vtss_fa_debug_cnt(ss, buf1.s, buf2.s, &ca, &cb);
        }
    }
}

static void fa_debug_cnt(lmu_ss_t            *ss,
                         const char          *col1,
                         const char          *col2,
                         vtss_dual_counter_t *c1,
                         vtss_dual_counter_t *c2)
{
    fa_debug_dual_cnt(ss, col1, col2, c1, c2, FALSE);
}

static void fa_debug_mix_cnt(lmu_ss_t            *ss,
                             const char          *col1,
                             const char          *col2,
                             vtss_dual_counter_t *c1,
                             vtss_chip_counter_t *c2)
{
    vtss_dual_counter_t c = {};

    c.emac = (u32)c2->value;
    fa_debug_dual_cnt(ss, col1, col2, c1, &c, TRUE);
}

static vtss_rc fa_debug_port_counters(vtss_state_t                  *vtss_state,
                                      lmu_ss_t                      *ss,
                                      const vtss_debug_info_t *const info,
                                      vtss_port_no_t                 port_no)
{
    u32                     i;
    lmu_fmt_buf_t           rx_buf, tx_buf;
    vtss_port_fa_counters_t cnt;

    VTSS_MEMSET(&cnt, 0, sizeof(vtss_port_fa_counters_t));
    VTSS_RC(fa_port_counters_chip(vtss_state, port_no, &cnt, NULL, VTSS_COUNTER_CMD_UPDATE));

    if (port_no < vtss_state->port_count && (info->full || info->action != 3U)) {
        fa_debug_mix_cnt(ss, "ok_bytes", "out_bytes", &cnt.rx_ok_bytes, &cnt.tx_out_bytes);
        fa_debug_cnt(ss, "uc", "", &cnt.rx_unicast, &cnt.tx_unicast);
        fa_debug_cnt(ss, "mc", "", &cnt.rx_multicast, &cnt.tx_multicast);
        fa_debug_cnt(ss, "bc", "", &cnt.rx_broadcast, &cnt.tx_broadcast);
    }

    if (port_no < vtss_state->port_count && (info->full || info->action == 2U)) {
        fa_debug_cnt(ss, "pause", "", &cnt.rx_pause, &cnt.tx_pause);
        fa_debug_cnt(ss, "unsup_opcode", NULL, &cnt.rx_unsup_opcode, NULL);
        fa_debug_cnt(ss, "64", "", &cnt.rx_size64, &cnt.tx_size64);
        fa_debug_cnt(ss, "65_127", "", &cnt.rx_size65_127, &cnt.tx_size65_127);
        fa_debug_cnt(ss, "128_255", "", &cnt.rx_size128_255, &cnt.tx_size128_255);
        fa_debug_cnt(ss, "256_511", "", &cnt.rx_size256_511, &cnt.tx_size256_511);
        fa_debug_cnt(ss, "512_1023", "", &cnt.rx_size512_1023, &cnt.tx_size512_1023);
        fa_debug_cnt(ss, "1024_1526", "", &cnt.rx_size1024_1518, &cnt.tx_size1024_1518);
        fa_debug_cnt(ss, "jumbo", "", &cnt.rx_size1519_max, &cnt.tx_size1519_max);
        fa_debug_cnt(ss, "crc", NULL, &cnt.rx_crc_err, NULL);
        fa_debug_mix_cnt(ss, "undersize", "multi_coll", &cnt.rx_undersize, &cnt.tx_multi_coll);
        fa_debug_mix_cnt(ss, "fragments", "late_coll", &cnt.rx_fragments, &cnt.tx_late_coll);
        fa_debug_mix_cnt(ss, "inr_len_err", "xcoll", &cnt.rx_in_range_len_err, &cnt.tx_xcoll);
        fa_debug_mix_cnt(ss, "oor_len_err", "defer", &cnt.rx_out_of_range_len_err, &cnt.tx_defer);
        fa_debug_mix_cnt(ss, "oversize", "xdefer", &cnt.rx_oversize, &cnt.tx_xdefer);
        fa_debug_mix_cnt(ss, "jabbers", "backoff1", &cnt.rx_jabbers, &cnt.tx_backoff1);
#if defined(VTSS_FEATURE_QOS_FRAME_PREEMPTION)
        if (vtss_state->vtss_features[FEATURE_QOS_FRAME_PREEMPTION]) {
            /* 802.3br counters */
            vtss_fa_debug_cnt(ss, "mm_ass_err", NULL, &cnt.rx_mm_assembly_errors, NULL);
            vtss_fa_debug_cnt(ss, "mm_smd_err", NULL, &cnt.rx_mm_smd_errors, NULL);
            vtss_fa_debug_cnt(ss, "mm_ass_ok", NULL, &cnt.rx_mm_assembly_ok, NULL);
            vtss_fa_debug_cnt(ss, "mm_frag", "", &cnt.rx_mm_fragments, &cnt.tx_mm_fragments);
        }
#endif
    }

    if (info->full || info->action == 1U || info->action == 3U) {
        vtss_fa_debug_cnt(ss, "local_drops", NULL, &cnt.rx_local_drops, NULL);
        vtss_fa_debug_cnt(ss, "policer_drops", "queue_drops", &cnt.rx_policer_drops,
                          &cnt.tx_queue_drops);

        for (i = 0U; i < VTSS_PRIOS; i++) {
            VTSS_FMT(rx_buf, "class_%u", i);
            VTSS_FMT(tx_buf, "green_%u", i);
            vtss_fa_debug_cnt(ss, rx_buf.s, tx_buf.s, &cnt.rx_class[i], &cnt.tx_green_class[i]);
        }
        for (i = 0U; i < VTSS_PRIOS; i++) {
            VTSS_FMT(tx_buf, "yellow_%u", i);
            vtss_fa_debug_cnt(ss, NULL, tx_buf.s, NULL, &cnt.tx_yellow_class[i]);
        }
        for (i = 0U; i < VTSS_PRIOS; i++) {
            VTSS_FMT(tx_buf, "green_drops_%u", i);
            vtss_fa_debug_cnt(ss, NULL, tx_buf.s, NULL, &cnt.tx_green_drops[i]);
        }
        for (i = 0U; i < VTSS_PRIOS; i++) {
            VTSS_FMT(tx_buf, "yellow_drops_%u", i);
            vtss_fa_debug_cnt(ss, NULL, tx_buf.s, NULL, &cnt.tx_yellow_drops[i]);
        }
    }
    pr("\n");

    return VTSS_RC_OK;
}

static vtss_rc fa_debug_port_cnt(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    /*lint --e{454, 455} */ // Due to VTSS_EXIT_ENTER
    vtss_port_no_t port_no;
    BOOL           cpu_port = (info->action == 1U);
    u32            port_cnt = (vtss_state->port_count + 4U);

    if (info->has_action && info->action == 0U) {
        pr("Port counter actions:\n");
        pr("0: Show actions\n");
        pr("1: Show CPU and VD counters\n");
        pr("2: Show MAC counters only\n");
        pr("3: Show QS counters only\n");
        return VTSS_RC_OK;
    }

    for (port_no = VTSS_PORT_NO_START; port_no < port_cnt; port_no++) {
        if (port_no < vtss_state->port_count) {
            if (!info->port_list[port_no] || cpu_port) {
                continue;
            }
            pr("Counters for port: %u (chip_port: %u):\n\n", port_no, VTSS_CHIP_PORT(port_no));
        } else {
            if (!cpu_port) {
                continue;
            }
            pr("Counters for chip_port: %u:\n\n",
               RT_CHIP_PORT_CPU + port_no - vtss_state->port_count);
        }
        VTSS_EXIT_ENTER();
        (void)fa_debug_port_counters(vtss_state, ss, info, port_no);
    }
    return VTSS_RC_OK;
}

static char *fa_chip_port_to_str(vtss_state_t *vtss_state, vtss_phys_port_no_t chip_port, char *str)
{
    vtss_port_no_t port_no;
    lmu_fmt_buf_t  buf;

    if (chip_port == VTSS_PORT_NO_NONE) {
        // Special case just to get the print function print something special
        VTSS_FMT(buf, "SHARED");
    } else if (chip_port == RT_CHIP_PORT_CPU_0) {
        VTSS_FMT(buf, "CPU0");
    } else if (chip_port == RT_CHIP_PORT_CPU_1) {
        VTSS_FMT(buf, "CPU1");
    } else if (chip_port == RT_CHIP_PORT_VD0) {
        VTSS_FMT(buf, "VD0");
    } else if (chip_port == RT_CHIP_PORT_VD1) {
        VTSS_FMT(buf, "VD1");
    } else if (chip_port == RT_CHIP_PORT_VD2) {
        VTSS_FMT(buf, "VD2");
    } else {
        port_no = vtss_cmn_chip_to_logical_port(vtss_state, vtss_state->chip_no, chip_port);
        if (port_no != VTSS_PORT_NO_NONE) {
            VTSS_FMT(buf, "%u", port_no);
        } else {
            // Port is not in port map. Odd.
            VTSS_E("chip_port = %u not in port map", chip_port);
            VTSS_FMT(buf, "N/A");
        }
    }
    lmu_czstrcpy(str, buf.s);
    return str;
}

static const char *fa_qsys_resource_to_str(u32 resource)
{
    const char *s;

    switch (resource) {
    case 0: s = "SRC-MEM"; break;
    case 1: s = "SRC-REF"; break;
    case 2: s = "DST-MEM"; break;
    case 3: s = "DST-REF"; break;
    default:
        s = "INVALID";
        VTSS_E("Invalid resource (%u)", resource);
        break;
    }
    return s;
}

static void fa_debug_qres_print(vtss_state_t       *vtss_state,
                                lmu_ss_t           *ss,
                                u32                 idx,
                                vtss_phys_port_no_t chip_port,
                                u32                 resource,
                                u32                 prio,
                                u32                 val)
{
    char buf[20];

    pr("%-4u %-8s %7s %9d %4u %10u\n", idx, fa_qsys_resource_to_str(resource),
       fa_chip_port_to_str(vtss_state, chip_port, buf), chip_port, prio, val);
}

vtss_rc vtss_fa_port_debug_qres(vtss_state_t *vtss_state, lmu_ss_t *ss, BOOL res_stat_cur)
{
    vtss_phys_port_no_t chip_port;
    u32                 resource, resource_base, port_base, idx, prio, val, addr;

    pr("\nQSYS Resource table (QRES:RES_CTRL[idx]:RES_STAT%s)\n", res_stat_cur ? "_CUR" : "");
    pr("Idx  Resource Port No Chip Port Prio Value\n");
    pr("---- -------- ------- --------- ---- ----------\n");

    // Print shared SRC-MEM, because up-flows with CL_DP == 1 are counted here
    // and not in the masquerade port counters.

    // The index of the shared SRC-MEM is given by 9 * total-number-of-ports + 8
    // which amounts to 638 on SparX5 and 323 on LAN969x.
    idx = (9U * RT_CHIP_PORTS_ALL + 8U);
    addr = res_stat_cur ? REG_ADDR(VTSS_QRES_RES_STAT_CUR(idx)) : REG_ADDR(VTSS_QRES_RES_STAT(idx));
    (void)vtss_fa_rd(vtss_state, addr, &val);
    fa_debug_qres_print(vtss_state, ss, idx, VTSS_PORT_NO_NONE, 0U, 7U, val);

    for (resource = 0U; resource < 4U; resource++) {
        resource_base = resource * 1024U;
        for (chip_port = 0U; chip_port < RT_CHIP_PORTS_ALL; chip_port++) {
            port_base = resource_base + chip_port * VTSS_PRIOS;
            for (prio = 0U; prio < VTSS_PRIOS; prio++) {
                idx = port_base + prio;
                addr = res_stat_cur ? REG_ADDR(VTSS_QRES_RES_STAT_CUR(idx))
                                    : REG_ADDR(VTSS_QRES_RES_STAT(idx));
                (void)vtss_fa_rd(vtss_state, addr, &val);
                if (val > 0U) {
                    // Only print non-zero values or we will be flooded.
                    fa_debug_qres_print(vtss_state, ss, idx, chip_port, resource, prio, val);
                }
            }
        }
    }

    pr("\n");

    if (res_stat_cur) {
        // Also print current number of (about-to-be) free words
        REG_RD(VTSS_HSCH_MMGT, &val);
        pr("MMGT.RELCNT  = %u\n", VTSS_X_HSCH_MMGT_RELCNT(val));
        pr("MMGT.FREECNT = %u\n\n", VTSS_X_HSCH_MMGT_FREECNT(val));
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_debug_wm(vtss_state_t                  *vtss_state,
                           lmu_ss_t                      *ss,
                           const vtss_debug_info_t *const info)
{
    u32 val, port;

    pr("General info:\n");
    pr("-------------\n");
    pr("Total Buffer           : %d bytes\n", RT_BUFFER_MEMORY);
    pr("Total Frame References : %d\n", RT_BUFFER_REFERENCE);
    pr("Cell size              : %d bytes\n", FA_BUFFER_CELL_SZ);
    pr("Num of external ports (vtss_state->port_count)  : %d\n", vtss_state->port_count);
    pr("Num of internal ports  : %d\n", RT_CHIP_PORTS_ALL - RT_CHIP_PORT_CPU);

    pr("\n");
    for (u32 port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        if (!info->port_list[port_no]) {
            continue;
        }
        port = VTSS_CHIP_PORT(port_no);
        pr("Flow Control:\n");
        pr("------------\n");
        REG_RD(VTSS_QSYS_PFC_CFG(port), &val);
        pr("PFC ena (mask)      : 0x%x\n", VTSS_X_QSYS_PFC_CFG_TX_PFC_ENA(val));
        REG_RD(VTSS_DSM_RX_PAUSE_CFG(port), &val);
        pr("FC Rx ena (standard): %d\n", VTSS_X_QSYS_PAUSE_CFG_PAUSE_ENA(val));
        REG_RD(VTSS_QSYS_PAUSE_CFG(port), &val);
        pr("FC Tx ena (standard): %d\n", VTSS_X_QSYS_PAUSE_CFG_PAUSE_ENA(val));
        pr("FC Start            : %d  (%d bytes)\n", VTSS_X_QSYS_PAUSE_CFG_PAUSE_START(val),
           wm_dec(VTSS_X_QSYS_PAUSE_CFG_PAUSE_START(val)) * FA_BUFFER_CELL_SZ);
        pr("FC Stop             : %d  (%d bytes)\n", VTSS_X_QSYS_PAUSE_CFG_PAUSE_STOP(val),
           wm_dec(VTSS_X_QSYS_PAUSE_CFG_PAUSE_STOP(val)) * FA_BUFFER_CELL_SZ);
        REG_RD(VTSS_QSYS_ATOP(port), &val);
        pr("FC Atop             : %d  (%d bytes)\n", VTSS_X_QSYS_ATOP_ATOP(val),
           wm_dec(VTSS_X_QSYS_ATOP_ATOP(val)) * FA_BUFFER_CELL_SZ);
        REG_RD(VTSS_QSYS_ATOP_TOT_CFG, &val);
        pr("FC tot atop         : %d  (%d bytes)\n", VTSS_X_QSYS_ATOP_TOT_CFG_ATOP_TOT(val),
           wm_dec(VTSS_X_QSYS_ATOP_TOT_CFG_ATOP_TOT(val)) * FA_BUFFER_CELL_SZ);
        pr("\n");
    }

    VTSS_RC(fa_debug_wm_qlim(vtss_state, ss, info));

    VTSS_RC(vtss_fa_port_debug_qres(vtss_state, ss, FALSE));
    VTSS_RC(vtss_fa_port_debug_qres(vtss_state, ss, TRUE));

    return VTSS_RC_OK;
}

vtss_rc vtss_fa_port_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_PORT, fa_debug_port, vtss_state, ss, info));
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_PORT_CNT, fa_debug_port_cnt, vtss_state, ss,
                                   info));
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_WM, fa_debug_wm, vtss_state, ss, info));
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_SERDES, fa_debug_serdes, vtss_state, ss, info));
#if defined(VTSS_FEATURE_PORT_KR_IRQ)
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_KR, fa_debug_kr, vtss_state, ss, info));
#endif
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_MUX, fa_debug_mux, vtss_state, ss, info));
    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

static vtss_rc fa_port_init(vtss_state_t *vtss_state)
{
    u32 port;
    VTSS_RC(vtss_fa_serdes_init(vtss_state));

    /* Setup ANA_AC to count local drops and policer drops per port */
    REG_WR(VTSS_ANA_AC_PS_STICKY_MASK_STICKY_MASK(0),
           VTSS_M_ANA_AC_PS_STICKY_MASK_STICKY_MASK_ZERO_DST_STICKY_MASK);
    // Bit 0: Local drops (all platforms)
    // Bit 16: PSFP drops (Laguna and later)
    // Bit 17: ATS drops (Hallberg and later)
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK(REG_CNT_ANA_AC_PORT_FILTER),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(0x30001));
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK(REG_CNT_ANA_AC_PORT_POLICER_DROPS),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(
               0xf0f0)); /* count policer drops*/
#if defined(VTSS_FEATURE_ATS)
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK(REG_CNT_ANA_AC_PORT_ATS_DROPS),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(0x20000));
#endif
    for (port = 0U; port < RT_CHIP_PORTS_ALL; port++) {
        REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG(port, REG_CNT_ANA_AC_PORT_FILTER),
               VTSS_F_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG_CFG_PRIO_MASK(0xff) |
                   VTSS_F_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG_CFG_CNT_FRM_TYPE(1));
        REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG(port, REG_CNT_ANA_AC_PORT_POLICER_DROPS),
               VTSS_F_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG_CFG_PRIO_MASK(0xff) |
                   VTSS_F_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG_CFG_CNT_FRM_TYPE(1));
#if defined(VTSS_FEATURE_ATS)
        REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG(port, REG_CNT_ANA_AC_PORT_ATS_DROPS),
               VTSS_F_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG_CFG_PRIO_MASK(0xff) |
                   VTSS_F_ANA_AC_STAT_CNT_CFG_PORT_STAT_CFG_CFG_CNT_FRM_TYPE(1));
#endif
    }

    /* Setup ANA_AC to count non-FCS errors per queue */
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_QUEUE_GLOBAL_CNT_FRM_TYPE_CFG(REG_CNT_ANA_AC_QUEUE_PRIO),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_QUEUE_GLOBAL_CNT_FRM_TYPE_CFG_GLOBAL_CFG_CNT_FRM_TYPE(0));

    // Count QS drops at egress port
    REG_WR(VTSS_XQS_STAT_CNT_CFG, VTSS_F_XQS_STAT_CNT_CFG_DROP_COUNT_EGRESS(1));

    // Reset registers touched by uboot
    for (port = 0U; port < RT_CHIP_PORTS; port++) {
        REG_WR(VTSS_DSM_DEV_TX_STOP_WM_CFG(port),
               VTSS_F_DSM_DEV_TX_STOP_WM_CFG_FAST_STARTUP_ENA(1));
    }
#if defined(VTSS_ARCH_SPARX5)
    for (port = 0U; port < 6U; port++) {
        REG_WR(VTSS_PORT_CONF_USGMII_CFG(port), 0);
    }
#endif

    /* Reset the Port Mux (not done through chip-soft-reset) */
#if defined(VTSS_ARCH_LAN932X)
    for (u32 i = 0U; i < 2U; i++) {
        u32 tgt = (i == 0U ? VTSS_TO_PORT_CONF_0 : VTSS_TO_PORT_CONF_1);
        REG_WR(VTSS_PORT_CONF_SD_MODES(tgt), 0);
        REG_WR(VTSS_PORT_CONF_QSGMII_CFG(tgt), 0);
        REG_WR(VTSS_PORT_CONF_USXGMII_CFG(tgt), 0);
#if defined(VTSS_TO_SUNRISE_TOP)
        REG_WR(VTSS_SUNRISE_TOP_SERDES_CFG(i), 0);
#endif
    }
#else
#if !defined(VTSS_ARCH_LAIKA)
    REG_WR(VTSS_PORT_CONF_DEV5G_MODES, 0);
#endif
    REG_WR(VTSS_PORT_CONF_DEV10G_MODES, 0);
    REG_WR(VTSS_PORT_CONF_QSGMII_ENA, 0);
    REG_WR(VTSS_PORT_CONF_USXGMII_ENA, 0);
#if defined(VTSS_ARCH_SPARX5)
    REG_WR(VTSS_PORT_CONF_DEV25G_MODES, 0);
    REG_WR(VTSS_PORT_CONF_USGMII_ENA, 0);
#endif
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_port_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    switch (cmd) {
    case VTSS_INIT_CMD_CREATE: break;

    case VTSS_INIT_CMD_INIT:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_INIT, 10);
        VTSS_RC(fa_port_init(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_INIT, 10);
        break;

    case VTSS_INIT_CMD_PORT_MAP:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_PMAP, 10);
        if (!vtss_state->warm_start_cur) {
            VTSS_RC(fa_port_buf_qlim_set(vtss_state));
        }
#if defined(VTSS_ARCH_LAIKA) && defined(VTSS_FEATURE_PORT_CPU_MASQUERADING)
        VTSS_RC(lk_port_masquerading_set(vtss_state));
#endif
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_PMAP, 10);
        break;

    default:
        // Empty on purpose
        break;
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SERDES_PRBS_TEST) && !defined(VTSS_ARCH_LAN932X)

static u8 fa_prbs_mode(vtss_port_serdes_prbs_pattern_t pattern)
{
    u8 mode;
    switch (pattern) {
    case VTSS_PORT_SERDES_PATTERN_PRBS15: mode = 3U; break;
    case VTSS_PORT_SERDES_PATTERN_PRBS23: mode = 4U; break;
    case VTSS_PORT_SERDES_PATTERN_PRBS31: mode = 5U; break;
    default:                              mode = 0U; break;
    }
    return mode;
}

static vtss_port_serdes_prbs_pattern_t fa_prbs_pattern(u32 mode)
{
    vtss_port_serdes_prbs_pattern_t pattern;
    switch (mode) {
    case 3U: pattern = VTSS_PORT_SERDES_PATTERN_PRBS15; break;
    case 4U: pattern = VTSS_PORT_SERDES_PATTERN_PRBS23; break;
    case 5U: pattern = VTSS_PORT_SERDES_PATTERN_PRBS31; break;
    default: pattern = VTSS_PORT_SERDES_PATTERN_PRBS7; break;
    }
    return pattern;
}

vtss_rc vtss_cil_port_serdes_prbs_conf_set(struct vtss_state_s                      *vtss_state,
                                           const vtss_port_no_t                      port_no,
                                           const vtss_port_serdes_prbs_conf_t *const conf)
{
    u32 sd_indx, sd_type;
    u8  mode = fa_prbs_mode(conf->prbs_test_pattern);

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));

    if (sd_type == FA_SERDES_TYPE_10G) {
        u32 sd_tgt = VTSS_TO_SD10G_LANE(sd_indx);
        /* Clear checker first to reset state and error counter */
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_77(sd_tgt), 0);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_76(sd_tgt),
               VTSS_F_SD10G_LANE_TARGET_LANE_76_R_BIST_MODE_2_0(mode) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_76_R_BIST_EN(conf->enable));
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_77(sd_tgt),
               VTSS_F_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK(conf->enable));
#if defined(VTSS_FEATURE_SD_25G)
    } else if (sd_type == FA_SERDES_TYPE_25G) {
        u32 sd25g_tgt = VTSS_TO_SD25G_LANE(sd_indx);
        /* Clear checker first to reset state and error counter */
        REG_WR(VTSS_SD25G_TARGET_LANE_34(sd25g_tgt), 0);
        REG_WR(VTSS_SD25G_TARGET_LANE_33(sd25g_tgt),
               VTSS_F_SD25G_TARGET_LANE_33_LN_R_BIST_MODE_2_0(mode) |
                   VTSS_F_SD25G_TARGET_LANE_33_LN_R_BIST_EN(conf->enable));
        REG_WR(VTSS_SD25G_TARGET_LANE_34(sd25g_tgt),
               VTSS_F_SD25G_TARGET_LANE_34_LN_R_BIST_CHK(conf->enable));
#endif
    } else {
        return VTSS_RC_ERROR;
    }
    vtss_state->port.prbs_chk_restart[port_no] = conf->enable;
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_status_get(struct vtss_state_s                  *vtss_state,
                                             const vtss_port_no_t                  port_no,
                                             vtss_port_serdes_prbs_status_t *const status)
{
    u32  sd_indx, sd_type;
    u32  s, e1, e2, e3, e4, err_cnt;
    BOOL restart = vtss_state->port.prbs_chk_restart[port_no];

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));

    /* A checker enabled before the link partner sends PRBS counts errors and never gets
     * BIST_OK. At the first status read after enable, restart the checker if not OK */
    vtss_state->port.prbs_chk_restart[port_no] = FALSE;

    if (sd_type == FA_SERDES_TYPE_10G) {
        u32 sd_tgt = VTSS_TO_SD10G_LANE(sd_indx);
        u32 cfg;
        if (restart) {
            REG_RD(VTSS_SD10G_LANE_TARGET_LANE_E0(sd_tgt), &s);
            if (VTSS_X_SD10G_LANE_TARGET_LANE_E0_BIST_RUN(s) != 0U &&
                VTSS_X_SD10G_LANE_TARGET_LANE_E0_BIST_OK(s) == 0U) {
                REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_77(sd_tgt),
                            VTSS_M_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK);
                REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_77(sd_tgt),
                            VTSS_M_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK);
                VTSS_MSLEEP(1);
            }
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_E0(sd_tgt), &s);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_E1(sd_tgt), &e1);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_E2(sd_tgt), &e2);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_E3(sd_tgt), &e3);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_E4(sd_tgt), &e4);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_76(sd_tgt), &cfg);
        status->is_active = (VTSS_X_SD10G_LANE_TARGET_LANE_E0_BIST_RUN(s) != 0U);
        status->is_sync = (VTSS_X_SD10G_LANE_TARGET_LANE_E0_BIST_OK(s) != 0U);
        status->is_error = (VTSS_X_SD10G_LANE_TARGET_LANE_E0_BIST_ERR(s) != 0U);
        err_cnt = (VTSS_X_SD10G_LANE_TARGET_LANE_E4_BIST_ERR_CNT_31_24(e4) << 24) |
                  (VTSS_X_SD10G_LANE_TARGET_LANE_E3_BIST_ERR_CNT_23_16(e3) << 16) |
                  (VTSS_X_SD10G_LANE_TARGET_LANE_E2_BIST_ERR_CNT_15_8(e2) << 8) |
                  VTSS_X_SD10G_LANE_TARGET_LANE_E1_BIST_ERR_CNT_7_0(e1);
        status->prbs_test_pattern =
            fa_prbs_pattern(VTSS_X_SD10G_LANE_TARGET_LANE_76_R_BIST_MODE_2_0(cfg));
#if defined(VTSS_FEATURE_SD_25G)
    } else if (sd_type == FA_SERDES_TYPE_25G) {
        u32 sd25g_tgt = VTSS_TO_SD25G_LANE(sd_indx);
        u32 cfg;
        if (restart) {
            REG_RD(VTSS_SD25G_TARGET_LANE_E0(sd25g_tgt), &s);
            if (VTSS_X_SD25G_TARGET_LANE_E0_LN_BIST_RUN(s) != 0U &&
                VTSS_X_SD25G_TARGET_LANE_E0_LN_BIST_OK(s) == 0U) {
                REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_34(sd25g_tgt),
                            VTSS_M_SD25G_TARGET_LANE_34_LN_R_BIST_CHK);
                REG_WRM_SET(VTSS_SD25G_TARGET_LANE_34(sd25g_tgt),
                            VTSS_M_SD25G_TARGET_LANE_34_LN_R_BIST_CHK);
                VTSS_MSLEEP(1);
            }
        }
        REG_RD(VTSS_SD25G_TARGET_LANE_E0(sd25g_tgt), &s);
        REG_RD(VTSS_SD25G_TARGET_LANE_E1(sd25g_tgt), &e1);
        REG_RD(VTSS_SD25G_TARGET_LANE_E2(sd25g_tgt), &e2);
        REG_RD(VTSS_SD25G_TARGET_LANE_E3(sd25g_tgt), &e3);
        REG_RD(VTSS_SD25G_TARGET_LANE_E4(sd25g_tgt), &e4);
        REG_RD(VTSS_SD25G_TARGET_LANE_33(sd25g_tgt), &cfg);
        status->is_active = (VTSS_X_SD25G_TARGET_LANE_E0_LN_BIST_RUN(s) != 0U);
        status->is_sync = (VTSS_X_SD25G_TARGET_LANE_E0_LN_BIST_OK(s) != 0U);
        status->is_error = (VTSS_X_SD25G_TARGET_LANE_E0_LN_BIST_ERR(s) != 0U);
        err_cnt = (VTSS_X_SD25G_TARGET_LANE_E4_LN_BIST_ERR_CNT_31_24(e4) << 24) |
                  (VTSS_X_SD25G_TARGET_LANE_E3_LN_BIST_ERR_CNT_23_16(e3) << 16) |
                  (VTSS_X_SD25G_TARGET_LANE_E2_LN_BIST_ERR_CNT_15_8(e2) << 8) |
                  VTSS_X_SD25G_TARGET_LANE_E1_LN_BIST_ERR_CNT_7_0(e1);
        status->prbs_test_pattern =
            fa_prbs_pattern(VTSS_X_SD25G_TARGET_LANE_33_LN_R_BIST_MODE_2_0(cfg));
#endif
    } else {
        return VTSS_RC_ERROR;
    }
    status->prbs_err_cnt = err_cnt;
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_error_inject(struct vtss_state_s *vtss_state,
                                               const vtss_port_no_t port_no)
{
    u32 sd_indx, sd_type;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));

#if defined(VTSS_FEATURE_SD_25G)
    if (sd_type == FA_SERDES_TYPE_25G) {
        u32 sd_tgt = VTSS_TO_SD25G_LANE(sd_indx);
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_33(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_33_LN_R_BIST_ERRINJEC);
        REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_33(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_33_LN_R_BIST_ERRINJEC);
        return VTSS_RC_OK;
    }
#endif
#if !defined(VTSS_ARCH_LAIKA)
    if (sd_type == FA_SERDES_TYPE_10G) {
        u32 sd_tgt = VTSS_TO_SD10G_LANE(sd_indx);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_76(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_76_R_BIST_ERRINJEC);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_76(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_76_R_BIST_ERRINJEC);
        return VTSS_RC_OK;
    }
#endif
    return VTSS_RC_ERROR; /* 6G SerDes has no BIST engine */
}

#endif /* VTSS_FEATURE_SERDES_PRBS_TEST && !VTSS_ARCH_LAN932X */

#endif /* VTSS_ARCH_FA */
