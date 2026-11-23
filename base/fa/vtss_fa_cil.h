// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef VTSS_FA_CIL_H
#define VTSS_FA_CIL_H

#include "vtss_api.h"

#if defined(VTSS_ARCH_FA)
#define VTSS_TRACE_LAYER VTSS_TRACE_LAYER_CIL
#include "../ail/vtss_state.h"
#include "../ail/vtss_common.h"
#include "../ail/vtss_util.h"
#include "../ail/vtss_sd10g28_procs.h"
#include "../ail/vtss_sd25g28_procs.h"
#include "vtss_fa.h"
#include "vtss_fa_reg.h"
#if defined(VTSS_ARCH_SPARX5)
#include "vtss_fa_regs.h"
#include "vtss_fa_vcap.h"
#endif
#if defined(VTSS_ARCH_LAN969X)
#include "vtss_la_regs.h"
#include "vtss_la_vcap.h"
#endif
#if defined(VTSS_ARCH_LAIKA)
#include "vtss_lk_regs.h"
#include "vtss_lk_vcap.h"
#endif
#if defined(VTSS_ARCH_LAN932X)
#if defined(VTSS_OPT_FPGA)
#include "vtss_hb_fpga_regs.h"
#include "vtss_hb_fpga_vcap.h"
#else
#include "vtss_hb_regs.h"
#include "vtss_hb_vcap.h"
#endif
#else
#endif

// Fireant port devices:
// D0  - D11                     DEV5G  (12)
// D12 - D15                     DEV10G  (4)
// D16 - D47                     DEV2G5 (32)
// D48 - D55                     DEV10G  (8)
// D56 - D63                     DEV25G  (8)
// D64                           DEV5G   (1)
//                               -----------
//                               65 port devices + 33 DEV2G5 'shadow' devices

// Laguna port devices:
// D1-D3,D5-D7,D10-D11,D14-D15,
// D18-D19.D22-D23,D28-D29       DEV2G5 (16)
// D9,D13,D17,D21                DEV5G  (6)
// D0,D4,D8,D12,D16,D20,D24-D27  DEV10G (10)
//                               -----------
//                               30 port devices + 14 'shadow' devices

#if defined(VTSS_ARCH_LAIKA)
#define FA_TGT FALSE
#define LA_TGT FALSE
#define LK_TGT TRUE
#elif defined(VTSS_ARCH_SPARX5)
#define FA_TGT TRUE
#define LA_TGT FALSE
#define LK_TGT FALSE
#else
#define FA_TGT FALSE
#define LA_TGT TRUE
#define LK_TGT FALSE
#endif

// CIL constants, which are different for FA/LA/LK
#if defined(VTSS_ARCH_LAIKA)
#define RT_CHIP_PORTS                32U
#define RT_SERDES_10G_START          0
#define RT_SERDES_25G_START          0
#define RT_SERDES_CNT                16
#define RT_CMU_CNT                   6
#define RT_BUFFER_MEMORY             4194304
#define RT_BUFFER_REFERENCE          22795
#define RT_RES_CFG_MAX_PORT_IDX      296
#define RT_RES_CFG_MAX_PRIO_IDX      333
#define RT_RES_CFG_MAX_COLOUR_IDX    341
#define RT_CORE_QUEUE_CNT            11914
#define RT_HSCH_SE_HIGH              1184
#define RT_LB_GROUP_CNT              6
#define RT_LB_SET_CNT                512
#define RT_IP6PFX_CNT                16
#define RT_DSM_CAL_MAX_DEVS_PER_TAXI 8
#define RT_DSM_CAL_TAXIS             4
#define RT_EXT_CLK_PIN               4 // PIN configuration for external clock
#define RT_ALT_LDST_PIN              5
#define RT_ALT_PPS_PIN               4
#define RT_TOD_ACC_PIN               7 // The last PTP pin is not connected to GPIO but can be used for TOD access
#endif

#if defined(VTSS_ARCH_SPARX5)
#define RT_CHIP_PORTS             65U
#define RT_SERDES_10G_START       13
#define RT_SERDES_25G_START       25
#define RT_SERDES_CNT             33
#define RT_CMU_CNT                14
#define RT_BUFFER_MEMORY          4194280
#define RT_BUFFER_REFERENCE       22795
#define RT_RES_CFG_MAX_PORT_IDX   560
#define RT_RES_CFG_MAX_PRIO_IDX   630
#define RT_RES_CFG_MAX_COLOUR_IDX 638
#define RT_CORE_QUEUE_CNT         40460
#define RT_HSCH_MAX_RATE_GROUP_0  1048568
#define RT_HSCH_MAX_RATE_GROUP_1  2621420
#define RT_HSCH_MAX_RATE_GROUP_2  10485680
#define RT_HSCH_MAX_RATE_GROUP_3  26214200
#if !defined(VTSS_FEATURE_HQOS)
#define RT_HSCH_MAX_RATE_QSHP_GROUP_0 0
#define RT_HSCH_MAX_RATE_QSHP_GROUP_1 0
#define RT_HSCH_MAX_RATE_QSHP_GROUP_2 0
#define RT_HSCH_MAX_RATE_QSHP_GROUP_3 0
#endif
#define RT_LB_GROUP_CNT              10U
#define RT_LB_SET_CNT                4615U
#define RT_IP6PFX_CNT                512U
#define RT_DSM_CAL_MAX_DEVS_PER_TAXI 13U
#define RT_DSM_CAL_TAXIS             8U
#define RT_EXT_CLK_PIN               1U // PIN configuration for external clock
#define RT_ALT_LDST_PIN              2U
#define RT_ALT_PPS_PIN               3U
#define RT_TOD_ACC_PIN                                                                             \
    4U // The last PTP pin is not connected to GPIO but can be used for TOD access
#define RT_XQS_QMAP_VPORT_VAL  13U
#define RT_ANA_L2_QGRP_IDX_VAL 10U
#endif

#if defined(VTSS_ARCH_LAN969X)
#define RT_CHIP_PORTS                30U
#define RT_SERDES_10G_START          0U
#define RT_SERDES_25G_START          0U
#define RT_SERDES_CNT                10U
#define RT_CMU_CNT                   6U
#define RT_BUFFER_MEMORY             1572864U
#define RT_BUFFER_REFERENCE          8548U
#define RT_RES_CFG_MAX_PORT_IDX      280U
#define RT_RES_CFG_MAX_PRIO_IDX      315U
#define RT_RES_CFG_MAX_COLOUR_IDX    323U
#define RT_CORE_QUEUE_CNT            9030U
#define RT_LB_GROUP_CNT              5U
#define RT_LB_SET_CNT                496U
#define RT_IP6PFX_CNT                256U
#define RT_DSM_CAL_MAX_DEVS_PER_TAXI 10U
#define RT_DSM_CAL_TAXIS             5U
#define RT_EXT_CLK_PIN               4U // PIN configuration for external clock
#define RT_ALT_LDST_PIN              5U
#define RT_ALT_PPS_PIN               4U
#define RT_TOD_ACC_PIN               7U // The last PTP pin is used for TOD access
#define RT_ANA_L2_QGRP_IDX_VAL       7U
#endif

#if defined(VTSS_ARCH_LAN932X)
#define RT_CHIP_PORTS       18U
#define RT_SERDES_10G_START 0U
#define RT_SERDES_25G_START 0U
#define RT_SERDES_CNT       10U
#define RT_CMU_CNT          6U
#if defined(VTSS_OPT_FPGA)
#define RT_BUFFER_MEMORY    131072U // 128 KB
#define RT_BUFFER_REFERENCE 841U    // QLIMIT_SHR_TOP default plus 10
#else
#define RT_BUFFER_MEMORY    524288U // 512 KB
#define RT_BUFFER_REFERENCE 3361U   // QLIMIT_SHR_TOP default plus 10
#endif
#define RT_RES_CFG_MAX_PORT_IDX      184U // RES_CFG: RT_CHIP_PORTS_ALL * 8
#define RT_RES_CFG_MAX_PRIO_IDX      207U // RES_CFG: (RT_CHIP_PORTS_ALL + 1) * 8
#define RT_RES_CFG_MAX_COLOUR_IDX    215U // RES_CFG: (RT_CHIP_PORTS_ALL + 1) * 8 + 8
#define RT_CORE_QUEUE_CNT            5431U
#define RT_LB_GROUP_CNT              5U   // LBGRP_TBL length
#define RT_LB_SET_CNT                272U // LBSET_TBL length
#define RT_IP6PFX_CNT                0U   // VCAP_IP6PFX length
#define RT_DSM_CAL_MAX_DEVS_PER_TAXI 9U   // Maximum devices per taxi
#define RT_DSM_CAL_TAXIS             2U   // TAXI_CAL_CFG length minus 1
#define RT_EXT_CLK_PIN               4U   // PIN configuration for external clock
#define RT_ALT_LDST_PIN              5U
#define RT_ALT_PPS_PIN               4U
#define RT_TOD_ACC_PIN               7U // The last PTP pin is used for TOD access
#define RT_XQS_QMAP_VPORT_VAL        9U
#if defined(VTSS_OPT_FPGA)
#define RT_ANA_L2_QGRP_IDX_VAL 3U
#else
#define RT_ANA_L2_QGRP_IDX_VAL 6U
#endif
#endif

// Buffer cell size
#define FA_BUFFER_CELL_SZ 184U // FA=LA

// Port numbers
#define RT_CHIP_PORT_CPU   RT_CHIP_PORTS
#define RT_CHIP_PORT_CPU_0 (RT_CHIP_PORT_CPU + 0U) /* 1. CPU Port */
#define RT_CHIP_PORT_CPU_1 (RT_CHIP_PORT_CPU + 1U) /* 2. CPU Port */
#define RT_CHIP_PORT_VD0   (RT_CHIP_PORT_CPU + 2U) /* VD0/Port used for IPMC */
#define RT_CHIP_PORT_VD1   (RT_CHIP_PORT_CPU + 3U) /* VD1/Port used for AFI/OAM */
#define RT_CHIP_PORT_VD2   (RT_CHIP_PORT_CPU + 4U) /* VD2/Port used for IPinIP*/
#define RT_CHIP_PORTS_ALL  (RT_CHIP_PORT_CPU + 5U) /* Total number of ports */

#define RT_HSCH_QMAP_VPORT_WIDTH (RT_XQS_QMAP_VPORT_VAL)
#define RT_HSCH_QGRP_CNT_WIDTH   (RT_ANA_L2_QGRP_IDX_VAL)
#if defined(VTSS_ARCH_SPARX5)
#define SE_PERIOD 8U
#endif

// HSCH constants
#define RT_HSCH_LAYERS   VTSS_HSCH_LAYERS
#define RT_HSCH_L0_SES   VTSS_HSCH_L0_SES
#define RT_HSCH_L1_SES   VTSS_HSCH_L1_SES
#define RT_HSCH_L2_SES   VTSS_HSCH_L2_SES
#define RT_HSCH_L3_QSHPS VTSS_HSCH_L3_QSHPS
#if !defined(RT_HSCH_MAX_RATE_GROUP_0)
#define RT_HSCH_MAX_RATE_GROUP_0 655355U
#define RT_HSCH_MAX_RATE_GROUP_1 1048568U
#define RT_HSCH_MAX_RATE_GROUP_2 6553550U
#define RT_HSCH_MAX_RATE_GROUP_3 10485680U
#endif
#if !defined(RT_HSCH_MAX_RATE_QSHP_GROUP_0)
#define RT_HSCH_MAX_RATE_QSHP_GROUP_0 1048568U
#define RT_HSCH_MAX_RATE_QSHP_GROUP_1 2621420U
#define RT_HSCH_MAX_RATE_QSHP_GROUP_2 6553550U
#define RT_HSCH_MAX_RATE_QSHP_GROUP_3 10485680U
#endif
#if defined(VTSS_ARCH_SPARX5)
#define SE_PERIOD 8U
#endif
#if defined(VTSS_ARCH_LAN932X)
#define SE_PERIOD         4U
#define SE_INVALID_OFFSET 3U
#endif
// HSCH scheduler elements
#define FA_HSCH_L0_SE(port, queue)                                                                 \
    (FA_TGT != 0) ? ((64U * (port)) + (8U * (queue))) : LA_HSCH_L0_SE((port), (queue))
#define FA_HSCH_TAS_SE(port, ot)                                                                   \
    (FA_TGT != 0) ? (5040U + 64U + (port)) : LA_HSCH_TAS_SE((port), (ot))
#define FA_HSCH_L0_OT_SE(port) (RT_HSCH_L0_SES - 35U + (port))

#define LA_HSCH_TAS_SE(port, ot)                                                                   \
    (((ot) != 0) ? (FA_HSCH_L0_OT_SE((port))) : (RT_HSCH_L0_SES + (port)))
#define LA_HSCH_L0_SE(port, queue) ((32U * (port)) + (4U * (queue)))

#if defined(VTSS_FEATURE_HQOS) || defined(VTSS_FEATURE_QOS_OT) || defined(VTSS_FEATURE_ATS)
#define FA_QGRP_SUPPORT
#define FA_QGRP_CNT (1U << RT_ANA_L2_QGRP_IDX_VAL)
#endif

// HSCH scheduler elements
#define FA_HSCH_L0_SE(port, queue)                                                                 \
    (FA_TGT != 0) ? ((64U * (port)) + (8U * (queue))) : LA_HSCH_L0_SE((port), (queue))
#define FA_HSCH_TAS_SE(port, ot)                                                                   \
    (FA_TGT != 0) ? (5040U + 64U + (port)) : LA_HSCH_TAS_SE((port), (ot))
#if defined(VTSS_ARCH_LAN932X)
// Small hierarchy SEs (OT and VD ports) are 640-670, skipping ghosted SEs (4n+3)
#define FA_HSCH_L0_OT_SE(port) (640U + (port) + ((port) / 3U))
#else
#define FA_HSCH_L0_OT_SE(port) (RT_HSCH_L0_SES - 35U + (port))
#endif

#define LA_HSCH_TAS_SE(port, ot)                                                                   \
    (((ot) != 0) ? (FA_HSCH_L0_OT_SE((port))) : (RT_HSCH_L0_SES + (port)))
#define LA_HSCH_L0_SE(port, queue) ((32U * (port)) + (4U * (queue)))

// TAS constants
#define RT_TAS_NUMBER_OF_LISTS             VTSS_TAS_NUMBER_OF_LISTS
#define RT_TAS_NUMBER_OF_PROFILES          VTSS_TAS_NUMBER_OF_PROFILES
#define RT_TAS_NUMBER_OF_ENTRIES           VTSS_TAS_NUMBER_OF_ENTRIES
#define RT_TAS_NUMBER_OF_ENTRIES_PER_BLOCK 32U
#define RT_TAS_NUMBER_OF_BLOCKS_PER_ROW                                                            \
    (VTSS_QOS_TAS_GCL_LEN_MAX / VTSS_TAS_NUMBER_OF_ENTRIES_PER_BLOCK)
#define RT_TAS_NUMBER_OF_ENTRIES_PER_ROW VTSS_QOS_TAS_GCL_LEN_MAX
#define RT_TAS_NUMBER_OF_ROWS            (VTSS_TAS_NUMBER_OF_ENTRIES / VTSS_TAS_NUMBER_OF_ENTRIES_PER_ROW)

// ANA_AC_POL UPDATE CONSTANT
#if defined(VTSS_OPT_FPGA)
#define FA_CALC_RATE_UNIT   20092U
#define FA_FPGA_POL_UPD_INT ((FA_CORE_CLK_KHZ * 1000) / (FA_CALC_RATE_UNIT * 16))
#else
#define FA_CALC_RATE_UNIT 25040U
#endif

// FA/LA runtimes macros
#define VTSS_PORT_IS_2G5(port)  fla_port_is_2G5(vtss_state, port)
#define VTSS_PORT_IS_5G(port)   fla_port_is_5G(vtss_state, port)
#define VTSS_PORT_IS_10G(port)  fla_port_is_10G(vtss_state, port)
#define VTSS_PORT_IS_25G(port)  fla_port_is_25G(vtss_state, port)
#define VTSS_PORT_IS_GMII(port) fla_port_is_gmii(vtss_state, port)

#define VTSS_TO_DEV2G5(port) vtss_to_dev2g5(vtss_state, port)
#define VTSS_TO_DEV5G(port)  vtss_to_dev5g(vtss_state, port)
#define VTSS_TO_DEV10G(port) vtss_to_dev10g(vtss_state, port)
#define VTSS_TO_DEV25G(port) vtss_to_dev25g(vtss_state, port)
#define VTSS_TO_HIGH_DEV(port)                                                                     \
    VTSS_PORT_IS_5G(port)    ? VTSS_TO_DEV5G(port)                                                 \
    : VTSS_PORT_IS_10G(port) ? VTSS_TO_DEV10G(port)                                                \
                             : VTSS_TO_DEV25G(port)
#define VTSS_TO_PCS_TGT(port)                                                                      \
    VTSS_PORT_IS_5G(port)    ? vtss_to_pcs5g(vtss_state, port)                                     \
    : VTSS_PORT_IS_10G(port) ? vtss_to_pcs10g(vtss_state, port)                                    \
                             : vtss_to_pcs25g(vtss_state, port)
#define VTSS_TO_SD_CMU(indx)     vtss_to_sd_cmu(vtss_state, indx)
#define VTSS_TO_SD_CMU_CFG(indx) vtss_to_sd_cmu_cfg(vtss_state, indx)
#define VTSS_TO_SD6G_LANE(indx)  vtss_to_sd6g_lane(vtss_state, indx)
#define VTSS_TO_SD10G_LANE(indx) vtss_to_sd10g_lane(vtss_state, indx)
#define VTSS_TO_SD25G_LANE(indx) vtss_to_sd25g_lane(vtss_state, indx)
#define VTSS_TO_SD_LANE(indx)    vtss_to_sd_lane(vtss_state, indx)

/* ================================================================= *
 *  Register access
 * ================================================================= */
extern vtss_rc (*vtss_fa_wr)(vtss_state_t *vtss_state, u32 addr, u32 value);
extern vtss_rc (*vtss_fa_rd)(vtss_state_t *vtss_state, u32 addr, u32 *value);
vtss_rc vtss_fa_wrm(vtss_state_t *vtss_state, u32 addr, u32 value, u32 mask);
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAN932X)
/* Access a register outside the switch core through the VCore shared bus.
 * @addr is the 32-bit (byte) address on that bus. */
vtss_rc lag_reg_indirect_access(vtss_state_t *vtss_state, u32 addr, u32 *value, BOOL is_write);
#endif
void vtss_fa_reg_error(const char *file, int line, const char *func, char *txt);

// @param dsg - fa or la
// @param t   - target base offset
// @param o   - group offset
// @param gi  - group instance,
// @param gw  - group width
// @param ri  - register (instance) number
// @param rw  - register width
// @param gc  - group repl count
// @param rc  - register repl count

static inline u32 fa_ioreg_(u32         t,
                            u32         o,
                            u32         gi,
                            u32         gw,
                            u32         ri,
                            u32         rw,
                            u32         gc,
                            u32         rc,
                            const char *file,
                            int         line,
                            const char *func)
{
#if VTSS_OPT_TRACE
    if ((gi >= gc) || (ri >= rc)) {
        vtss_fa_reg_error(file, line, func, "Illegal register address!");
        return 0xffffffff;
    }
#else
    (void)file;
    (void)line;
    (void)func;
#endif
    return (t + (o) + ((gi) * (gw)) + (ri) + (rw));
}

#define fa_ioreg(t, o, gi, gw, ri, rw, gc, rc)                                                     \
    fa_ioreg_(t, o, gi, gw, ri, rw, gc, rc, __FILE__, __LINE__, __func__)

#define IOREG(t, o, gi, gw, ri, rw, gc, rc) fa_ioreg(t, o, gi, gw, ri, rw, gc, rc)

#define REG_ADDR(p) IOREG(p)

#define REG_RD(...) REG_RD_(__VA_ARGS__)
#if VTSS_OPT_TRACE
#define REG_RD_(tgt, off, gr, gw, r, ro, gc, rc, value)                                            \
    do {                                                                                           \
        u32     o = fa_ioreg(tgt, off, gr, gw, r, ro, gc, rc);                                     \
        vtss_rc __rc = vtss_fa_rd(vtss_state, o, value);                                           \
        if (__rc != VTSS_RC_OK)                                                                    \
            return __rc;                                                                           \
    } while (0 == 1)
#else
#define REG_RD_(tgt, off, gr, gw, r, ro, gc, rc, value)                                            \
    do {                                                                                           \
        u32 o = fa_ioreg(tgt, off, gr, gw, r, ro, gc, rc);                                         \
        (void)vtss_fa_rd(vtss_state, o, value);                                                    \
    } while (0 == 1)
#endif

#define REG_WR(...) REG_WR_(__VA_ARGS__)
#if VTSS_OPT_TRACE
#define REG_WR_(tgt, off, gr, gw, r, ro, gc, rc, value)                                            \
    do {                                                                                           \
        u32     o = fa_ioreg(tgt, off, gr, gw, r, ro, gc, rc);                                     \
        vtss_rc __rc = vtss_fa_wr(vtss_state, o, value);                                           \
        if (__rc != VTSS_RC_OK)                                                                    \
            return __rc;                                                                           \
    } while (0 == 1)
#else
#define REG_WR_(tgt, off, gr, gw, r, ro, gc, rc, value)                                            \
    do {                                                                                           \
        u32 o = fa_ioreg(tgt, off, gr, gw, r, ro, gc, rc);                                         \
        (void)vtss_fa_wr(vtss_state, o, value);                                                    \
    } while (0 == 1)
#endif

#define REG_WRM(...) REG_WRM_(__VA_ARGS__)
#if VTSS_OPT_TRACE
#define REG_WRM_(tgt, off, gr, gw, r, ro, gc, rc, value, mask)                                     \
    do {                                                                                           \
        u32     o = fa_ioreg(tgt, off, gr, gw, r, ro, gc, rc);                                     \
        vtss_rc __rc = vtss_fa_wrm(vtss_state, o, value, mask);                                    \
        if (__rc != VTSS_RC_OK)                                                                    \
            return __rc;                                                                           \
    } while (0 == 1)
#else
#define REG_WRM_(tgt, off, gr, gw, r, ro, gc, rc, value, mask)                                     \
    do {                                                                                           \
        u32 o = fa_ioreg(tgt, off, gr, gw, r, ro, gc, rc);                                         \
        (void)vtss_fa_wrm(vtss_state, o, value, mask);                                             \
    } while (0 == 1)
#endif

#define REG_WRM_SET(p, mask)         REG_WRM(p, mask, mask)
#define REG_WRM_CLR(p, mask)         REG_WRM(p, 0, mask)
#define REG_WRM_CTL(p, _cond_, mask) REG_WRM(p, (_cond_) ? mask : 0U, mask)

#if defined(VTSS_TO_DEVGMII_0)
/* DEVGMII has a different register layout than DEV2G5, but identical fields */
#define DEV1G_RD(name, port, value)                                                                \
    {                                                                                              \
        if (VTSS_PORT_IS_GMII(port)) {                                                             \
            REG_RD(VTSS_DEVGMII_##name(VTSS_TO_DEV2G5(port)), value);                              \
        } else {                                                                                   \
            REG_RD(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port)), value);                                \
        }                                                                                          \
    }

#define DEV1G_WR(name, port, value)                                                                \
    {                                                                                              \
        if (VTSS_PORT_IS_GMII(port)) {                                                             \
            REG_WR(VTSS_DEVGMII_##name(VTSS_TO_DEV2G5(port)), value);                              \
        } else {                                                                                   \
            REG_WR(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port)), value);                                \
        }                                                                                          \
    }

#define DEV1G_WRM(name, port, value, mask)                                                         \
    {                                                                                              \
        if (VTSS_PORT_IS_GMII(port)) {                                                             \
            REG_WRM(VTSS_DEVGMII_##name(VTSS_TO_DEV2G5(port)), value, mask);                       \
        } else {                                                                                   \
            REG_WRM(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port)), value, mask);                         \
        }                                                                                          \
    }

#define DEV1G_RD_IDX(name, index, port, value)                                                     \
    {                                                                                              \
        if (VTSS_PORT_IS_GMII(port)) {                                                             \
            REG_RD(VTSS_DEVGMII_##name(VTSS_TO_DEV2G5(port), index), value);                       \
        } else {                                                                                   \
            REG_RD(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port), index), value);                         \
        }                                                                                          \
    }

#define DEV1G_WRM_IDX(name, index, port, value, mask)                                              \
    {                                                                                              \
        if (VTSS_PORT_IS_GMII(port)) {                                                             \
            REG_WRM(VTSS_DEVGMII_##name(VTSS_TO_DEV2G5(port), index), value, mask);                \
        } else {                                                                                   \
            REG_WRM(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port), index), value, mask);                  \
        }                                                                                          \
    }
#else
#define DEV1G_RD(name, port, value) REG_RD(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port)), value)
#define DEV1G_WR(name, port, value) REG_WR(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port)), value)
#define DEV1G_WRM(name, port, value, mask)                                                         \
    REG_WRM(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port)), value, mask)
#define DEV1G_RD_IDX(name, index, port, value)                                                     \
    REG_RD(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port), index), value)
#define DEV1G_WRM_IDX(name, index, port, value, mask)                                              \
    REG_WRM(VTSS_DEV1G_##name(VTSS_TO_DEV2G5(port), index), value, mask)
#endif // DEVGMII_0

#if defined(VTSS_TO_DEV10G_0)

#define DEV_RD(name, port, value)                                                                  \
    {                                                                                              \
        if (vtss_fa_port_is_high_speed(vtss_state, port)) {                                        \
            REG_RD(VTSS_DEV10G_##name(VTSS_TO_HIGH_DEV(port)), value);                             \
        } else {                                                                                   \
            DEV1G_RD(name, port, value);                                                           \
        }                                                                                          \
    }

#define DEV_WR(name, port, value)                                                                  \
    {                                                                                              \
        DEV1G_WR(name, port, value);                                                               \
        if (!VTSS_PORT_IS_2G5(port)) {                                                             \
            REG_WR(VTSS_DEV10G_##name(VTSS_TO_HIGH_DEV(port)), value);                             \
        }                                                                                          \
    }

#define DEV_WRM(name, port, value, mask)                                                           \
    {                                                                                              \
        DEV1G_WRM(name, port, value, mask);                                                        \
        if (!VTSS_PORT_IS_2G5(port)) {                                                             \
            REG_WRM(VTSS_DEV10G_##name(VTSS_TO_HIGH_DEV(port)), value, mask);                      \
        }                                                                                          \
    }

#else

#define DEV_RD(name, port, value)                                                                  \
    {                                                                                              \
        DEV1G_RD(name, port, value);                                                               \
    }

#define DEV_WR(name, port, value)                                                                  \
    {                                                                                              \
        DEV1G_WR(name, port, value);                                                               \
    }

#define DEV_WRM(name, port, value, mask)                                                           \
    {                                                                                              \
        DEV1G_WRM(name, port, value, mask);                                                        \
    }

#endif // DEV10G_0

#define DEV_RD_IDX(name, index, port, value)                                                       \
    {                                                                                              \
        if (vtss_fa_port_is_high_speed(vtss_state, port) != 0U) {                                  \
            REG_RD(VTSS_DEV10G_##name(VTSS_TO_HIGH_DEV(port), index), value);                      \
        } else {                                                                                   \
            DEV1G_RD_IDX(name, index, port, value);                                                \
        }                                                                                          \
    }

#define DEV_WRM_IDX(name, index, port, value, mask)                                                \
    {                                                                                              \
        DEV1G_WRM_IDX(name, index, port, value, mask);                                             \
        if (!VTSS_PORT_IS_2G5(port)) {                                                             \
            REG_WRM(VTSS_DEV10G_##name(VTSS_TO_HIGH_DEV(port), index), value, mask);               \
        }                                                                                          \
    }

/* Decode register bit field */
#define REG_BF(name, value) ((VTSS_M_##name & (value)) > 0U ? TRUE : FALSE)

/* Poll bits in mask until all are zero */
#define REG_POLL_MASK(_p_, _mask_)                                                                 \
    {                                                                                              \
        u32 _x_, _cnt_ = 0U;                                                                       \
        do {                                                                                       \
            REG_RD(_p_, &_x_);                                                                     \
            VTSS_MSLEEP(1);                                                                        \
            if (++_cnt_ == 100U) {                                                                 \
                VTSS_E("timeout, m: 0x%x, v: 0x%x", (_mask_), _x_);                                \
                return VTSS_RC_ERROR;                                                              \
            }                                                                                      \
        } while ((_x_ & (_mask_)) != 0U);                                                          \
    }

// Determine instance count based on register field
#define REG_FLD_CNT(name) (VTSS_X_##name(VTSS_M_##name) + 1U)

// Register field mask
#define REG_FLD_MSK(name) VTSS_X_##name(VTSS_M_##name)

// RedBox target offset
#define RB_TGT(i) (VTSS_TO_RB_0 + (i) * (VTSS_TO_RB_1 - VTSS_TO_RB_0))

/* ================================================================= *
 *  Port masks
 * ================================================================= */
#if defined(VTSS_ARCH_SPARX5)
#define REG_WR_PMASK(_t, _m)                                                                       \
    {                                                                                              \
        REG_WR(_t, (_m).m[0]);                                                                     \
        REG_WR(_t##1, (_m).m[1]);                                                                  \
        REG_WR(_t##2, (_m).m[2]);                                                                  \
    }
#define REG_WRX_PMASK(_t, x, _m)                                                                   \
    {                                                                                              \
        REG_WR(_t(x), (_m).m[0]);                                                                  \
        REG_WR(_t##1(x), (_m).m[1]);                                                               \
        REG_WR(_t##2(x), (_m).m[2]);                                                               \
    }
#define REG_WRM_PMASK(_t, _v, _m)                                                                  \
    {                                                                                              \
        REG_WRM(_t, (_v).m[0], (_m).m[0]);                                                         \
        REG_WRM(_t##1, (_v).m[1], (_m).m[1]);                                                      \
        REG_WRM(_t##2, (_v).m[2], (_m).m[2]);                                                      \
    }
#define REG_RD_PMASK(_t, _m)                                                                       \
    {                                                                                              \
        REG_RD(_t, &(_m)->m[0]);                                                                   \
        REG_RD(_t##1, &(_m)->m[1]);                                                                \
        REG_RD(_t##2, &(_m)->m[2]);                                                                \
    }
#define REG_RDX_PMASK(_t, x, _m)                                                                   \
    {                                                                                              \
        REG_RD(_t(x), &(_m)->m[0]);                                                                \
        REG_RD(_t##1(x), &(_m)->m[1]);                                                             \
        REG_RD(_t##2(x), &(_m)->m[2]);                                                             \
    }
#define REG_WRXM_PMASK(_t, x, _v, _m)                                                              \
    {                                                                                              \
        REG_WRM(_t(x), (_v).m[0], (_m).m[0]);                                                      \
        REG_WRM(_t##1(x), (_v).m[1], (_m).m[1]);                                                   \
        REG_WRM(_t##2(x), (_v).m[2], (_m).m[2]);                                                   \
    }
#else
#define REG_WR_PMASK(_t, _m)                                                                       \
    {                                                                                              \
        REG_WR(_t, (_m).m[0]);                                                                     \
    }
#define REG_WRX_PMASK(_t, x, _m)                                                                   \
    {                                                                                              \
        REG_WR(_t(x), (_m).m[0]);                                                                  \
    }
#define REG_WRM_PMASK(_t, _v, _m)                                                                  \
    {                                                                                              \
        REG_WRM(_t, (_v).m[0], (_m).m[0]);                                                         \
    }
#define REG_RD_PMASK(_t, _m)                                                                       \
    {                                                                                              \
        REG_RD(_t, &(_m)->m[0]);                                                                   \
    }
#define REG_RDX_PMASK(_t, x, _m)                                                                   \
    {                                                                                              \
        REG_RD(_t(x), &(_m)->m[0]);                                                                \
    }
#define REG_WRXM_PMASK(_t, x, _v, _m)                                                              \
    {                                                                                              \
        REG_WRM(_t(x), (_v).m[0], (_m).m[0]);                                                      \
    }
#endif

static inline u32 fla_get_const(vtss_state_t *vtss_state, u32 constant)
{
    return vtss_state->chip_const[constant];
}

void vtss_fa_debug_print_port_header(vtss_state_t *vtss_state, lmu_ss_t *ss, const char *txt);
void vtss_fa_debug_print_pmask(vtss_state_t *vtss_state, lmu_ss_t *ss, vtss_port_mask_t *pmask);
void vtss_fa_debug_reg_header(lmu_ss_t *ss, const char *name);
void vtss_fa_debug_reg(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 addr, const char *name);
void vtss_fa_debug_reg_inst(vtss_state_t *vtss_state,
                            lmu_ss_t     *ss,
                            u32           addr,
                            u32           i,
                            const char   *name);
void vtss_fa_debug_sticky(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 addr, const char *name);
void vtss_fa_debug_cnt(lmu_ss_t            *ss,
                       const char          *col1,
                       const char          *col2,
                       vtss_chip_counter_t *c1,
                       vtss_chip_counter_t *c2);
#define FA_DEBUG_REG(ss, tgt, addr)                                                                \
    vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_##tgt##_##addr), #addr)
#define FA_DEBUG_REG_NAME(ss, tgt, addr, name)                                                     \
    vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_##tgt##_##addr), name)
#define FA_DEBUG_REGX_NAME(ss, tgt, addr, x, name)                                                 \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_##tgt##_##addr(x)), x, name)

/* MC PGIDs */
#define PGID_BASE         RT_CHIP_PORTS
#define PGID_UC_FLOOD     (PGID_BASE + 0U)
#define PGID_MC_FLOOD     (PGID_BASE + 1U)
#define PGID_IPV4_MC_DATA (PGID_BASE + 2U)
#define PGID_IPV4_MC_CTRL (PGID_BASE + 3U)
#define PGID_IPV6_MC_DATA (PGID_BASE + 4U)
#define PGID_IPV6_MC_CTRL (PGID_BASE + 5U)
#define PGID_DROP         (PGID_BASE + 6U)
#define PGID_FLOOD        (PGID_BASE + 7U)

/* Mirror probe usage */
#define FA_MIRROR_PROBE_RX   0U /* Ingress mirror probe */
#define FA_MIRROR_PROBE_TX   1U /* Egress mirror probe */
#define FA_MIRROR_PROBE_VLAN 2U /* VLAN mirror probe */

#define QFWD_FRAME_COPY_CFG_CPU_QU(qu)              (qu)
#define QFWD_FRAME_COPY_CFG_LRN_ALL                 8
#define QFWD_FRAME_COPY_CFG_MIRROR_PROBE(probe_idx) ((probe_idx) + 9U)

/* sFlow H/W-related min/max */
#define FA_SFLOW_MIN_SAMPLE_RATE 1U     /**< Minimum allowable sampling rate for sFlow */
#define FA_SFLOW_MAX_SAMPLE_RATE 32767U /**< Maximum allowable sampling rate for sFlow */

/* Bits used to control IFH.CL_RSLT from CLM/IS2 */
#define FA_IFH_CL_RSLT_ACL_HIT  0x0001U /* ACL hit flag */
#define FA_IFH_CL_RSLT_ACL_FLAG 0x0002U /* ACL discard flag */

/* IS2 key selection starting at index 70 */
#define FA_VCAP_IS2_KEY_SEL_IRLEG 0U
#define FA_VCAP_IS2_KEY_SEL_ERLEG 1U
#define FA_VCAP_IS2_KEY_SEL_VD0   2U

// Find Interlink port
#define FA_RB_PORT_C(_c)                                                                           \
    ((_c)->port_a != VTSS_PORT_NO_NONE   ? (_c)->port_a                                            \
     : (_c)->port_b != VTSS_PORT_NO_NONE ? (_c)->port_b                                            \
                                         : (_c)->port_c)

/* Common functions */
vtss_rc vtss_fa_init_groups(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_port2taxi(vtss_state_t  *vtss_state,
                          u32            taxi,
                          vtss_port_no_t port_no,
                          u32           *taxi_port);

/* Port functions */
vtss_rc vtss_fa_port_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_port_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info);
vtss_rc vtss_fa_port_debug_qres(vtss_state_t *vtss_state, lmu_ss_t *ss, BOOL res_stat_cur);
#if defined(VTSS_ARCH_LAIKA) && defined(VTSS_FEATURE_PORT_CPU_MASQUERADING)
vtss_rc lk_port_masquerading_set(vtss_state_t *vtss_state);
#endif

/* Port functions for index to address target */
u32  vtss_port_dev_index(vtss_state_t *vtss_state, u32 port);
BOOL fla_port_is_2G5(vtss_state_t *vtss_state, u32 port);
BOOL fla_port_is_5G(vtss_state_t *vtss_state, u32 port);
BOOL fla_port_is_10G(vtss_state_t *vtss_state, u32 port);
BOOL fla_port_is_25G(vtss_state_t *vtss_state, u32 port);
BOOL fla_port_is_gmii(vtss_state_t *vtss_state, u32 port);
u32  vtss_to_dev2g5(vtss_state_t *vtss_state, u32 port);
u32  vtss_to_dev5g(vtss_state_t *vtss_state, u32 port);
u32  vtss_to_dev10g(vtss_state_t *vtss_state, u32 port);
u32  vtss_to_sd10g_lane(vtss_state_t *vtss_state, u32 indx);
u32  vtss_to_sd_cmu(vtss_state_t *vtss_state, u32 indx);
u32  vtss_to_sd_cmu_cfg(vtss_state_t *vtss_state, u32 indx);
u32  vtss_to_sd_lane(vtss_state_t *vtss_state, u32 indx);
u32  vtss_fa_dev_tgt(vtss_state_t *vtss_state, vtss_port_no_t port_no);
u32  vtss_to_sd6g_lane(vtss_state_t *vtss_state, u32 indx);
u32  vtss_to_dev25g(vtss_state_t *vtss_state, u32 port);
#if defined(VTSS_FEATURE_SD_25G)
u32 vtss_to_sd25g_lane(vtss_state_t *vtss_state, u32 indx);
#endif
u32 vtss_to_pcs5g(vtss_state_t *vtss_state, u32 port);
u32 vtss_to_pcs10g(vtss_state_t *vtss_state, u32 port);
u32 vtss_to_pcs25g(vtss_state_t *vtss_state, u32 port);

/* Serdes functions */
#define FA_SERDES_TYPE_UNKNOWN 0U
#define FA_SERDES_CMU          14U
#define FA_SERDES_TYPE_6G      6U
#define FA_SERDES_TYPE_10G     10U
#define FA_SERDES_TYPE_25G     25U
vtss_rc vtss_fa_port2sd(vtss_state_t  *vtss_state,
                        vtss_port_no_t port_no,
                        u32           *sd_indx,
                        u32           *sd_type);
u32     vtss_fa_sd_lane_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no);
vtss_rc vtss_fa_sd_cfg(vtss_state_t *vtss_state, vtss_port_no_t port_no, vtss_serdes_mode_t mode);
vtss_rc vtss_fa_cmu_cfg_wrm(vtss_state_t *vtss_state, u32 cmu, u32 value, u32 mask);
u32     vtss_fa_sd10g28_get_cmu(vtss_state_t *vtss_state, u8 cmu_type, vtss_port_no_t port_no);
u32     vtss_fa_port2sd_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no);
vtss_rc vtss_fa_serdes_init(vtss_state_t *vtss_state);
vtss_rc vtss_ant_sd10g28_cmu_reg_cfg(vtss_state_t *vtss_state, u32 cmu_mask);
vtss_rc fa_debug_chip_serdes(vtss_state_t                  *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info,
                             vtss_port_no_t                 port_no);
vtss_rc fla_port_loopback_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no);
#if defined(VTSS_ARCH_LAN932X)
vtss_rc hb_port_loopback_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no);
vtss_rc hb_sd_tx_power_down(vtss_state_t *vtss_state, u32 sd, BOOL power_down);
#endif
vtss_rc fa_debug_serdes_set(vtss_state_t                         *vtss_state,
                            const vtss_port_no_t                  port_no,
                            const vtss_port_serdes_debug_t *const conf);
vtss_rc fa_debug_serdes_get(vtss_state_t                   *vtss_state,
                            const vtss_port_no_t            port_no,
                            vtss_port_serdes_debug_t *const conf);
BOOL    fa_is_target(vtss_state_t *vtss_state);
vtss_rc fa_kr_eye_height(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 action, u32 *ret_val);
u32     fa_eye_height_num(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 num);
vtss_rc fa_serdes_ctle_adjust(vtss_state_t *vtss_state,
                              lmu_ss_t     *ss,
                              u32           port_no,
                              BOOL          ro,
                              u32          *vga,
                              u32          *eqr,
                              u32          *eqc);
vtss_rc fa_port_kr_tap_get(vtss_state_t        *vtss_state,
                           const vtss_port_no_t port_no,
                           u16                 *tap_dly,
                           u16                 *tap_adv,
                           u16                 *ampl);
vtss_rc fa_port_kr_tap_set(vtss_state_t        *vtss_state,
                           const vtss_port_no_t port_no,
                           u16                  tap_dly,
                           u16                  tap_adv,
                           u16                  ampl);
#if defined(VTSS_FEATURE_PORT_KR_IRQ)
vtss_rc fa_kr_coef2status(vtss_state_t                   *vtss_state,
                          const vtss_port_no_t            port_no,
                          const u16                       coef_in,
                          vtss_kr_status_results_t *const status_out);
vtss_rc fa_serdes_40b_mode(vtss_state_t *vtss_state, u32 port_no);
#endif

/* Miscellaneous functions */
vtss_rc vtss_fa_misc_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_misc_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info);
vtss_rc vtss_fa_gpio_mode(vtss_state_t          *vtss_state,
                          const vtss_chip_no_t   chip_no,
                          const vtss_gpio_no_t   gpio_no,
                          const vtss_gpio_mode_t mode);
u32     vtss_fa_clk_period(vtss_core_clock_freq_t c);
vtss_rc vtss_fa_dsm_cal_debug(vtss_state_t *vtss_state, lmu_ss_t *ss);
vtss_rc vtss_fa_cell_cal_debug(vtss_state_t *vtss_state, lmu_ss_t *ss);
u32     vtss_get_fifo_size(vtss_state_t *vtss_state, vtss_port_no_t port_no);
vtss_rc fa_dsm_calc_and_apply_calendar(vtss_state_t *vtss_state, BOOL force);
vtss_rc fa_cell_calendar_auto(vtss_state_t *vtss_state);
#if VTSS_OPT_LIGHT && !defined(VTSS_ARCH_LAIKA)
vtss_rc fa_rx_frame_discard_grp(vtss_state_t *vtss_state, vtss_packet_rx_grp_t xtr_grp);
#endif
#if defined(VTSS_EVC_STAT_CNT)
vtss_rc vtss_fa_sdx_counters_update(vtss_state_t              *vtss_state,
                                    vtss_stat_idx_t           *stat_idx,
                                    vtss_evc_counters_t *const cnt,
                                    BOOL                       clr);
#endif
BOOL vtss_fa_port_is_high_speed(vtss_state_t *vtss_state, u32 port);
BOOL fa_is_high_speed_device(vtss_state_t *vtss_state, vtss_port_no_t port_no);

/* QoS functions */
vtss_rc fa_share_config(vtss_state_t *vtss_state, u32 share, u32 percent);
#if defined(VTSS_FEATURE_QOS)
vtss_rc vtss_fa_qos_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
#if defined(VTSS_FEATURE_QOS_OT) || defined(VTSS_FEATURE_HQOS)
vtss_rc vtss_fa_qos_se_queue_shaper_conf_set(vtss_state_t        *vtss_state,
                                             const vtss_port_no_t port_no,
                                             u32                  se,
                                             const vtss_shaper_t *shapers);
#endif
vtss_rc vtss_fa_qos_shaper_conf_set(vtss_state_t        *vtss_state,
                                    const vtss_shaper_t *shaper,
                                    u32                  layer,
                                    u32                  se,
                                    u32                  dlb_sense_port,
                                    u32                  dlb_sense_qos);
vtss_rc fa_qos_dwrr_conf_set(vtss_state_t     *vtss_state,
                             u32               se,
                             u32               layer,
                             BOOL              dwrr_enable,
                             vtss_dwrr_mode_t  dwrr_mode,
                             u32               dwrr_cnt,
                             const vtss_pct_t *dwrr_pct);
vtss_rc vtss_fa_port_policer_fc_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no);
vtss_rc vtss_fa_policer_conf_set(vtss_state_t            *vtss_state,
                                 u32                      lb_set_idx,
                                 vtss_dlb_policer_conf_t *conf,
                                 BOOL                     frame_rate);
#if defined(VTSS_FEATURE_QOS_INGRESS_MAP)
u32 vtss_fa_imap_key2clm(u16 imap_key, BOOL inner_tag);
#endif
vtss_rc vtss_fa_qos_debug_print(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info);
vtss_rc vtss_fa_qos_port_change(vtss_state_t *vtss_state, vtss_port_no_t port_no, BOOL is_reset);
vtss_rc vtss_fa_qos_tas_port_conf_update(struct vtss_state_s *vtss_state,
                                         const vtss_port_no_t port_no);
#endif /* VTSS_FEATURE_QOS */

#if defined(VTSS_FEATURE_HQOS)
vtss_rc vtss_fa_hqos_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_hqos_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info);
#define VTSS_HQOS_QGRP_CNT 1024
#endif /* VTSS_FEATURE_HQOS */

#if defined(VTSS_FEATURE_ATS)
#define FA_ATS_HW_ID(ats_id) ((ats_id) + 1U) // ATSID 0 is used by frames without ATS
vtss_rc vtss_fa_ats_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_ats_port_update(vtss_state_t *vtss_state, const vtss_port_no_t port_no);
vtss_rc vtss_fa_ats_port_drops(vtss_state_t        *vtss_state,
                               const vtss_port_no_t port_no,
                               vtss_counter_cmd_t   cmd,
                               u64                 *value);
BOOL    vtss_fa_ats_port_list_empty(const vtss_ats_conf_t *conf);
vtss_rc vtss_fa_ats_iflow_update(vtss_state_t *vtss_state, const vtss_ats_id_t ats_id);
vtss_rc vtss_fa_ats_debug_print(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info);
#endif /* VTSS_FEATURE_ATS */

/* L2 variables */
typedef enum {
    FA_QGRP_OWNER_NONE = 0,

    FA_QGRP_OWNER_OT = 1,
    FA_QGRP_OWNER_HQOS = 2,
    FA_QGRP_OWNER_ATS = 3,

    FA_QGRP_OWNER_MAX_COUNT
} vtss_fa_qgrp_owner_t;

/* L2 functions */
vtss_rc vtss_fa_l2_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
u32     vtss_fa_vtss_pgid(const vtss_state_t *const vtss_state, u32 pgid);
vtss_rc vtss_fa_vlan_update(vtss_state_t *vtss_state, vtss_vid_t vid);
vtss_rc vtss_fa_rb_port_update(vtss_state_t *vtss_state, vtss_port_no_t port_no);
vtss_rc vtss_fa_l2_debug_print(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info);
#if defined(FA_QGRP_SUPPORT)
uint16_t vtss_cil_l2_qgrp_find(vtss_state_t        *vtss_state,
                               vtss_fa_qgrp_owner_t qgrp_owner,
                               uint32_t             key);
uint16_t vtss_cil_l2_qgrp_ref(vtss_state_t        *vtss_state,
                              vtss_fa_qgrp_owner_t qgrp_owner,
                              uint32_t             key);
vtss_rc  vtss_cil_l2_qgrp_unref(vtss_state_t        *vtss_state,
                                vtss_fa_qgrp_owner_t qgrp_owner,
                                uint32_t             key);
#endif /* FA_QGRP_SUPPORT */

/* L3 functions */
vtss_rc vtss_fa_l3_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_l3_debug_print(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info);

/* Packet functions */
typedef struct {
    vtss_packet_reg_type_t reg;
    vtss_packet_rx_queue_t queue;
    BOOL                   cosid_enable;
    vtss_cosid_t           cosid;
} vtss_fa_l2cp_conf_t;

vtss_rc vtss_fa_packet_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_packet_debug_print(vtss_state_t                  *vtss_state,
                                   lmu_ss_t                      *ss,
                                   const vtss_debug_info_t *const info);

#if defined(VTSS_FEATURE_AFI_SWC)
vtss_rc vtss_fa_afi_debug_print(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info);
#if defined(VTSS_AFI_V2)
vtss_rc vtss_fa_afi_init(vtss_state_t *const vtss_state, const vtss_init_cmd_t cmd);
#endif /* VTSS_AFI_V2 */
#endif /* VTSS_FEATURE_AFI_SWC */

#if defined(VTSS_FEATURE_VOP)
/* OAM functions */
u32     vtss_fa_voi_idx_to_mip_idx(vtss_state_t *vtss_state, vtss_voi_idx_t voi_idx);
vtss_rc vtss_fa_vop_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_vop_debug_print(vtss_state_t                  *vtss_state,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info);
#endif /* VTSS_FEATURE_VOP */

#if defined(VTSS_FEATURE_MRP)
/* MRP functions */
vtss_rc vtss_lan969x_mrp_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_lan969x_mrp_debug_print(vtss_state_t                  *vtss_state,
                                     lmu_ss_t                      *ss,
                                     const vtss_debug_info_t *const info);
#endif /* VTSS_FEATURE_MRP */

/* VCAP functions */
#if defined(VTSS_FEATURE_VCAP)
vtss_rc vtss_fa_vcap_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_vcap_port_key_set(vtss_state_t *vtss_state, vtss_port_no_t port_no);
vtss_rc vtss_fa_vcap_port_update(vtss_state_t *vtss_state, vtss_port_no_t port_no);
#if defined(VTSS_FEATURE_ES2)
vtss_rc vtss_fa_es2_mirror_update(vtss_state_t *vtss_state);
#endif
#if defined(VTSS_FEATURE_MAC_SEC)
typedef struct {
    BOOL           enable;
    vtss_port_no_t port_no;
    u8             vport;
    vtss_vid_t     vid;
    BOOL           eapol_tagged;
    BOOL           ptp_ctrl;
    u8             frm_size_chg;
} vtss_es2_macsec_t;
vtss_rc vtss_fa_vcap_macsec_es2_set(vtss_state_t *vtss_state, vtss_es2_macsec_t *ms);
#endif
vtss_rc vtss_fa_vcap_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info);
vtss_rc vtss_fa_debug_clm_a(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info);
vtss_rc vtss_fa_debug_clm_b(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info);
vtss_rc vtss_fa_debug_clm_c(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info);
vtss_rc vtss_fa_debug_es0(vtss_state_t                  *vtss_state,
                          lmu_ss_t                      *ss,
                          const vtss_debug_info_t *const info);
vtss_rc vtss_fa_debug_lpm(vtss_state_t                  *vtss_state,
                          lmu_ss_t                      *ss,
                          const vtss_debug_info_t *const info);
#endif /* VTSS_FEATURE_VCAP */

#if defined(VTSS_FEATURE_TIMESTAMP)
/* Timestamp functions */
vtss_rc vtss_fa_ts_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_ts_debug_print(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info);
#endif /* VTSS_FEATURE_TIMESTAMP */

#if defined(VTSS_FEATURE_VOP)
vtss_rc        vtss_fa_oam_vop_int_update(vtss_state_t *vtss_state);
vtss_voe_idx_t vtss_fa_service_voe_alloc(vtss_state_t *vtss_state, vtss_voe_function_t function);
vtss_rc        vtss_fa_voe_free(vtss_state_t       *vtss_state,
                                vtss_voe_function_t function,
                                vtss_voe_idx_t      voe_idx);
#endif

#if defined(VTSS_FEATURE_MAC_SEC)
vtss_rc vtss_fa_mac_sec_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd);
vtss_rc vtss_fa_mac_sec_debug_print(vtss_state_t                  *vtss_state,
                                    lmu_ss_t                      *ss,
                                    const vtss_debug_info_t *const info);
vtss_rc vtss_fa_mac_sec_port_update(vtss_state_t *vtss_state, vtss_port_no_t port_no);
#endif

#endif /* VTSS_ARCH_FA */
#endif /* VTSS_FA_CIL_H */
