// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "vtss_fa_cil.h"
#if defined(VTSS_ARCH_LAN932X) && !defined(VTSS_OPT_FPGA)
#ifdef VTSS_OPT_SYMREG
#define VTSS_IO_ORIGIN1_OFFSET 0x04c000000 /*! default region*/
#ifndef VTSS_IO_ORIGIN1_SIZE
#define VTSS_IO_ORIGIN1_SIZE 0x010000000
#endif
#ifndef VTSS_IO_OFFSET1
#define VTSS_IO_OFFSET1(offset) (VTSS_IO_ORIGIN1_OFFSET + offset)
#endif
#define VTSS_IO_ORIGIN2_OFFSET 0x040000000 /*! secss_peri_top region*/
#ifndef VTSS_IO_ORIGIN2_SIZE
#define VTSS_IO_ORIGIN2_SIZE 0x010000000
#endif
#ifndef VTSS_IO_OFFSET2
#define VTSS_IO_OFFSET2(offset) (VTSS_IO_ORIGIN2_OFFSET + offset)
#endif
#define VTSS_IO_ORIGIN3_OFFSET 0x050000000 /*! appss_peri_top region*/
#ifndef VTSS_IO_ORIGIN3_SIZE
#define VTSS_IO_ORIGIN3_SIZE 0x010000000
#endif
#ifndef VTSS_IO_OFFSET3
#define VTSS_IO_OFFSET3(offset) (VTSS_IO_ORIGIN3_OFFSET + offset)
#endif
#define VTSS_IO_ORIGIN4_OFFSET 0x048000000 /*! appss_llpm region*/
#ifndef VTSS_IO_ORIGIN4_SIZE
#define VTSS_IO_ORIGIN4_SIZE 0x010000000
#endif
#ifndef VTSS_IO_OFFSET4
#define VTSS_IO_OFFSET4(offset) (VTSS_IO_ORIGIN4_OFFSET + offset)
#endif
#define VTSS_IO_ORIGIN5_OFFSET 0x0e1e00000U /*! appss_r52periph_base region*/
#ifndef VTSS_IO_ORIGIN5_SIZE
#define VTSS_IO_ORIGIN5_SIZE 0x010000000
#endif
#ifndef VTSS_IO_OFFSET5
#define VTSS_IO_OFFSET5(offset) (VTSS_IO_ORIGIN5_OFFSET + offset)
#endif
static const vtss_symreg_reg_t regs_within_AFI_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"NEW_FRM_CTRL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"NEW_FRM_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"ERR"                                  , 0x00000003, 0x00000001, 0x00000001},
    {"WARN"                                 , 0x00000004, 0x00000001, 0x00000001},
    {"STICKY_INFO"                          , 0x00000005, 0x00000001, 0x00000001},
    {"STICKY_INFO_ENA"                      , 0x00000006, 0x00000001, 0x00000001},
    {"DTI_DURATION_TICK_LEN"                , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_FRM_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRM_NEXT_AND_TYPE"                    , 0x00000000, 0x00000001, 0x00000001},
    {"FRM_ENTRY_PART0"                      , 0x00000001, 0x00000001, 0x00000001},
    {"FRM_ENTRY_PART1"                      , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_DTI_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DTI_MODE"                             , 0x00000000, 0x00000001, 0x00000001},
    {"DTI_PORT_QU"                          , 0x00000001, 0x00000001, 0x00000001},
    {"DTI_FRM"                              , 0x00000002, 0x00000001, 0x00000001},
    {"DTI_CNT"                              , 0x00000003, 0x00000001, 0x00000001},
    {"DTI_DURATION"                         , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_DTI_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DTI_FC_CNT_DOWN"                      , 0x00000000, 0x00000001, 0x00000001},
    {"DTI_CNT_DOWN"                         , 0x00000001, 0x00000001, 0x00000001},
    {"DTI_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TTI_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TTI_PORT_QU"                          , 0x00000000, 0x00000001, 0x00000001},
    {"TTI_TIMER"                            , 0x00000001, 0x00000001, 0x00000001},
    {"TTI_FRM"                              , 0x00000002, 0x00000001, 0x00000001},
    {"TTI_TICKS"                            , 0x00000003, 0x00000001, 0x00000001},
    {"TTI_MISC_CFG"                         , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TTI_TICKS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TTI_TICK_BASE"                        , 0x00000000, 0x00000001, 0x00000001},
    {"TTI_TICK_LEN_0_3"                     , 0x00000001, 0x00000001, 0x00000001},
    {"TTI_TICK_LEN_4_7"                     , 0x00000002, 0x00000001, 0x00000001},
    {"TTI_TICK_STATE"                       , 0x00000003, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_TTI_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TTI_CAL_SLOT_PTRS"                    , 0x00000000, 0x00000004, 0x00000001},
    {"TTI_CAL_SLOT_CNT"                     , 0x00000004, 0x00000004, 0x00000001},
    {"TTI_CAL_STATE"                        , 0x00000008, 0x00000004, 0x00000001},
    {"TTI_CTRL"                             , 0x0000000c, 0x00000001, 0x00000001},
    {"TTI_INJ_CNT"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"TTI_RAND_STATE"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"TTI_PORT_FRM_OUT"                     , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_AFI_PORT_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_FRM_OUT"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_CFG"                             , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_AFI[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MISC"                                 , 0x0000062e, 0x00000001, 0x00000008, regs_within_AFI_MISC},
    {"FRM_TBL"                              , 0x00000400, 0x00000080, 0x00000004, regs_within_AFI_FRM_TBL},
    {"DTI_TBL"                              , 0x00000640, 0x00000004, 0x00000008, regs_within_AFI_DTI_TBL},
    {"DTI_MISC"                             , 0x00000660, 0x00000004, 0x00000003, regs_within_AFI_DTI_MISC},
    {"TTI_TBL"                              , 0x00000000, 0x00000080, 0x00000008, regs_within_AFI_TTI_TBL},
    {"TTI_TICKS"                            , 0x0000066c, 0x00000001, 0x0000000b, regs_within_AFI_TTI_TICKS},
    {"TTI_MISC"                             , 0x00000677, 0x00000001, 0x00000011, regs_within_AFI_TTI_MISC},
    {"PORT_TBL"                             , 0x00000600, 0x00000017, 0x00000002, regs_within_AFI_PORT_TBL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PS_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PS_COMMON_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"SFLOW_CFG"                            , 0x00000002, 0x00000001, 0x00000001},
    {"SFLOW_RESET_CTRL"                     , 0x00000003, 0x00000001, 0x00000001},
    {"PHYS_SRC_AGGR_CFG"                    , 0x00000004, 0x00000001, 0x00000001},
    {"STACK_CFG"                            , 0x00000007, 0x00000001, 0x00000001},
    {"STACK_A_CFG"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"OWN_UPSID"                            , 0x0000000d, 0x00000001, 0x00000001},
    {"COMMON_VSTAX_CFG"                     , 0x00000010, 0x00000001, 0x00000001},
    {"COMMON_EQUAL_STACK_LINK_TTL_CFG"      , 0x00000011, 0x00000001, 0x00000001},
    {"VSTAX_CTRL"                           , 0x00000012, 0x00000012, 0x00000001},
    {"VSTAX_GMIRROR_CFG"                    , 0x00000053, 0x00000001, 0x00000001},
    {"PORT_FLOOD_CTRL"                      , 0x00000056, 0x00000017, 0x00000001},
    {"CPU_CFG"                              , 0x00000097, 0x00000001, 0x00000001},
    {"PS_DBG_CTRL"                          , 0x00000098, 0x00000001, 0x00000001},
    {"FLOOD_QGRP_IDX"                       , 0x00000099, 0x00000006, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_MIRROR_PROBE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PROBE_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PROBE_CFG2"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PROBE_PORT_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_AGGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AGGR_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SRC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SRC_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SFLOW[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SFLOW_CTRL"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SFLOW_CNT"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_UPSID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STACK_LINK_EQUAL_COST_CFG"            , 0x00000000, 0x00000001, 0x00000001},
    {"UPSID_CFG"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_GLAG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MBR_CNT_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PGID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PGID_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"PGID_MISC_CFG"                        , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_CSD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CSD_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_LAG_RST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LAG_RST_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PS_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_PS_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY_MASK"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_ATS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ATS_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"ATS_MAX_RES_CFG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"ATS_E2FD_CFG"                         , 0x00000002, 0x00000001, 0x00000001},
    {"ATS_LRDC_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_ATS_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ATS_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"ATS_ACCESS_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_ATS_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ATS_STATE_NSEC"                       , 0x00000000, 0x00000001, 0x00000001},
    {"ATS_STATE_SEC"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_FRER_GEN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_GEN"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_FRER_GEN_STATE_ACC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_GEN_STATE_ACC"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_FRER_GEN_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_GEN_STATE"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_TSN_SF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TSN_SF"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_TSN_SF_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TSN_SF_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_TSN_SF_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TSN_SF_STATUS"                        , 0x00000000, 0x00000001, 0x00000001},
    {"TSTAMP_LO"                            , 0x00000001, 0x00000001, 0x00000001},
    {"TSTAMP_HI"                            , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_ACCESS_CTRL"                       , 0x00000000, 0x00000001, 0x00000001},
    {"SG_PTP_DOMAIN_CFG"                    , 0x00000001, 0x00000001, 0x00000001},
    {"SG_CYCLETIME_UPDATE_PERIOD"           , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_CONFIG_REG_1"                      , 0x0000000c, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_2"                      , 0x0000000d, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_3"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_4"                      , 0x0000000f, 0x00000001, 0x00000001},
    {"SG_CONFIG_REG_5"                      , 0x00000010, 0x00000001, 0x00000001},
    {"SG_GCL_GS_CONFIG"                     , 0x00000000, 0x00000004, 0x00000001},
    {"SG_GCL_TI_CONFIG"                     , 0x00000004, 0x00000004, 0x00000001},
    {"SG_GCL_OCT_CONFIG"                    , 0x00000008, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_STATUS_REG_1"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SG_STATUS_REG_2"                      , 0x00000001, 0x00000001, 0x00000001},
    {"SG_STATUS_REG_3"                      , 0x00000002, 0x00000001, 0x00000001},
    {"SG_STATUS_REG_4"                      , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SG_STATUS_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SG_STICKY"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000000, 0x00000004, 0x00000001},
    {"STAT_RESET"                           , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_EVENTS_STICKY"                   , 0x00000000, 0x00000001, 0x00000001},
    {"STAT_CFG"                             , 0x00000001, 0x00000004, 0x00000001},
    {"STAT_LSB_CNT"                         , 0x00000005, 0x00000004, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000009, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_ACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_ACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_QUEUE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_QUEUE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_ISDX[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000007, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000007, 0x00000007, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x0000000e, 0x00000007, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_ISDX[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000007, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000007, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_BUM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000006, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000006, 0x00000006, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x0000000c, 0x00000006, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_BUM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000006, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000006, 0x00000006, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_IRLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000008, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000010, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_IRLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000008, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_GLOBAL_CFG_ERLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000008, 0x00000008, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000010, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_STAT_CNT_CFG_ERLEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000008, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000008, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"RAM_CTRL"                             , 0x00005b77, 0x00000001, 0x00000001, regs_within_ANA_AC_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00005b78, 0x00000001, 0x00000004, regs_within_ANA_AC_COREMEM},
#endif
    {"PS_COMMON"                            , 0x00006d1b, 0x00000001, 0x0000009f, regs_within_ANA_AC_PS_COMMON},
    {"MIRROR_PROBE"                         , 0x00006ce4, 0x00000003, 0x00000008, regs_within_ANA_AC_MIRROR_PROBE},
    {"AGGR"                                 , 0x00006c80, 0x00000010, 0x00000004, regs_within_ANA_AC_AGGR},
    {"SRC"                                  , 0x00006d00, 0x0000001b, 0x00000001, regs_within_ANA_AC_SRC},
    {"SFLOW"                                , 0x00006cc0, 0x00000012, 0x00000002, regs_within_ANA_AC_SFLOW},
    {"UPSID"                                , 0x00005880, 0x00000020, 0x00000004, regs_within_ANA_AC_UPSID},
    {"GLAG"                                 , 0x00005848, 0x00000004, 0x00000001, regs_within_ANA_AC_GLAG},
    {"PGID"                                 , 0x00005000, 0x00000212, 0x00000004, regs_within_ANA_AC_PGID},
    {"CSD"                                  , 0x00000000, 0x00001000, 0x00000004, regs_within_ANA_AC_CSD},
    {"LAG_RST"                              , 0x00005850, 0x00000004, 0x00000004, regs_within_ANA_AC_LAG_RST},
    {"PS_STICKY"                            , 0x00005b7c, 0x00000001, 0x00000001, regs_within_ANA_AC_PS_STICKY},
    {"PS_STICKY_MASK"                       , 0x00006dba, 0x00000004, 0x00000010, regs_within_ANA_AC_PS_STICKY_MASK},
    {"ATS"                                  , 0x00005900, 0x00000040, 0x00000004, regs_within_ANA_AC_ATS},
    {"ATS_ACCESS"                           , 0x00005b7d, 0x00000001, 0x00000002, regs_within_ANA_AC_ATS_ACCESS},
    {"ATS_STATE"                            , 0x00005b74, 0x00000001, 0x00000002, regs_within_ANA_AC_ATS_STATE},
    {"FRER_GEN"                             , 0x00005860, 0x00000020, 0x00000001, regs_within_ANA_AC_FRER_GEN},
#ifndef VTSS_RELEASE
    {"FRER_GEN_STATE_ACC"                   , 0x00005b7f, 0x00000001, 0x00000001, regs_within_ANA_AC_FRER_GEN_STATE_ACC},
#endif
#ifndef VTSS_RELEASE
    {"FRER_GEN_STATE"                       , 0x00005b76, 0x00000001, 0x00000001, regs_within_ANA_AC_FRER_GEN_STATE},
#endif
    {"TSN_SF"                               , 0x00006cfc, 0x00000001, 0x00000001, regs_within_ANA_AC_TSN_SF},
    {"TSN_SF_CFG"                           , 0x00006b00, 0x00000100, 0x00000001, regs_within_ANA_AC_TSN_SF_CFG},
#ifndef VTSS_RELEASE
    {"TSN_SF_STATUS"                        , 0x0000584c, 0x00000001, 0x00000004, regs_within_ANA_AC_TSN_SF_STATUS},
#endif
    {"SG_ACCESS"                            , 0x00006cfd, 0x00000001, 0x00000003, regs_within_ANA_AC_SG_ACCESS},
    {"SG_CONFIG"                            , 0x00006ae0, 0x00000001, 0x00000020, regs_within_ANA_AC_SG_CONFIG},
    {"SG_STATUS"                            , 0x00005b70, 0x00000001, 0x00000004, regs_within_ANA_AC_SG_STATUS},
    {"SG_STATUS_STICKY"                     , 0x00006dfa, 0x00000001, 0x00000001, regs_within_ANA_AC_SG_STATUS_STICKY},
    {"STAT_GLOBAL_CFG_PORT"                 , 0x00006dfb, 0x00000001, 0x00000005, regs_within_ANA_AC_STAT_GLOBAL_CFG_PORT},
    {"STAT_CNT_CFG_PORT"                    , 0x00005a00, 0x00000017, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_PORT},
    {"STAT_GLOBAL_CFG_ACL"                  , 0x00006e00, 0x00000001, 0x00000006, regs_within_ANA_AC_STAT_GLOBAL_CFG_ACL},
    {"STAT_CNT_CFG_ACL"                     , 0x00005b80, 0x00000020, 0x00000004, regs_within_ANA_AC_STAT_CNT_CFG_ACL},
    {"STAT_GLOBAL_CFG_QUEUE"                , 0x00006e06, 0x00000001, 0x00000006, regs_within_ANA_AC_STAT_GLOBAL_CFG_QUEUE},
    {"STAT_CNT_CFG_QUEUE"                   , 0x00006800, 0x000000b8, 0x00000004, regs_within_ANA_AC_STAT_CNT_CFG_QUEUE},
    {"STAT_GLOBAL_CFG_ISDX"                 , 0x00006e0c, 0x00000001, 0x00000015, regs_within_ANA_AC_STAT_GLOBAL_CFG_ISDX},
    {"STAT_CNT_CFG_ISDX"                    , 0x00004000, 0x00000100, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_ISDX},
    {"STAT_GLOBAL_CFG_BDLB"                 , 0x00006e21, 0x00000001, 0x00000006, regs_within_ANA_AC_STAT_GLOBAL_CFG_BDLB},
    {"STAT_CNT_CFG_BDLB"                    , 0x00006c00, 0x00000020, 0x00000004, regs_within_ANA_AC_STAT_CNT_CFG_BDLB},
    {"STAT_GLOBAL_CFG_BUM"                  , 0x00006e27, 0x00000001, 0x00000012, regs_within_ANA_AC_STAT_GLOBAL_CFG_BUM},
    {"STAT_CNT_CFG_BUM"                     , 0x00005c00, 0x00000040, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_BUM},
    {"STAT_GLOBAL_CFG_IRLEG"                , 0x00006e39, 0x00000001, 0x00000018, regs_within_ANA_AC_STAT_GLOBAL_CFG_IRLEG},
    {"STAT_CNT_CFG_IRLEG"                   , 0x00006000, 0x00000040, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_IRLEG},
    {"STAT_GLOBAL_CFG_ERLEG"                , 0x00006e51, 0x00000001, 0x00000018, regs_within_ANA_AC_STAT_GLOBAL_CFG_ERLEG},
    {"STAT_CNT_CFG_ERLEG"                   , 0x00006400, 0x00000040, 0x00000010, regs_within_ANA_AC_STAT_CNT_CFG_ERLEG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_S2_CFG"                          , 0x00000000, 0x00000017, 0x00000001},
    {"SWAP_SIP"                             , 0x00000046, 0x00000020, 0x00000001},
    {"PTP_MISC_CTRL"                        , 0x00000066, 0x00000001, 0x00000001},
    {"SWAP_IP_CTRL"                         , 0x00000067, 0x00000001, 0x00000001},
    {"VCAP_S2_MISC_CTRL"                    , 0x00000068, 0x00000001, 0x00000001},
    {"VCAP_S2_MISC_CTRL2"                   , 0x00000069, 0x00000001, 0x00000001},
    {"VCAP_S2_RLEG_STAT"                    , 0x0000006a, 0x00000004, 0x00000001},
    {"VCAP_S2_FRAGMENT_CFG"                 , 0x0000006e, 0x00000001, 0x00000001},
    {"VCAP_S2_RNG_CTRL"                     , 0x0000006f, 0x00000010, 0x00000001},
    {"VCAP_S2_RNG_VALUE_CFG"                , 0x0000007f, 0x00000010, 0x00000001},
    {"VCAP_S2_RNG_OFFSET_CFG"               , 0x0000008f, 0x00000001, 0x00000001},
    {"VOE_LOOPBACK_CFG"                     , 0x00000090, 0x00000001, 0x00000001},
    {"OWN_UPSID"                            , 0x00000091, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"MAPPED_PORT_CFG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"MISC_CFG"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_KEY_SEL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_S2_KEY_SEL"                      , 0x00000000, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_CNT_A[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_A"                                , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_CNT_B[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_B"                                , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_PTP_MASTER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CLOCK_ID_MSB"                     , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_CLOCK_ID_LSB"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_SRC_PORT_CFG"                     , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_MISC_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SEC_LOOKUP_STICKY"                    , 0x00000000, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_ACL_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_ACL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00000400, 0x00000001, 0x00000094, regs_within_ANA_ACL_COMMON},
    {"PORT"                                 , 0x00000494, 0x00000017, 0x00000003, regs_within_ANA_ACL_PORT},
    {"KEY_SEL"                              , 0x000004d9, 0x00000037, 0x00000004, regs_within_ANA_ACL_KEY_SEL},
    {"CNT_A"                                , 0x00000000, 0x00000200, 0x00000001, regs_within_ANA_ACL_CNT_A},
    {"CNT_B"                                , 0x00000200, 0x00000200, 0x00000001, regs_within_ANA_ACL_CNT_B},
    {"PTP_MASTER_CFG"                       , 0x000005b5, 0x00000004, 0x00000004, regs_within_ANA_ACL_PTP_MASTER_CFG},
    {"STICKY"                               , 0x000005c5, 0x00000001, 0x00000004, regs_within_ANA_ACL_STICKY},
    {"BUSPARITY"                            , 0x000005c9, 0x00000001, 0x00000001, regs_within_ANA_ACL_BUSPARITY},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_VOE_SRV_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SRV_LM_CNT_LSB"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_VOE_PORT_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_LM_CNT_LSB"                      , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_FRM_CNT_LSB"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_MSB"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_LSB"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_OAM_PDU_MOD_CONT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEMP_CNT_REG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"LM_CNT_FRAME"                         , 0x00000001, 0x00000001, 0x00000001},
    {"CCM_LM_INFO_REG"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CCM_LM_TX_B_REG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"CCM_LM_RX_B_REG"                      , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_OAM_MOD_PDU_MOD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DM_PTP_DOMAIN_CFG"                    , 0x00000000, 0x00000012, 0x00000001},
    {"PTP_NTP_OFFSET_CFG"                   , 0x00000041, 0x00000003, 0x00000001},
    {"RD_LAST_PORT_LM_CNT_LSB"              , 0x00000044, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_FRM_CNT_LSB"             , 0x00000045, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_MSB"            , 0x00000046, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_LSB"            , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC_OAM_MOD[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VOE_SRV_LM_CNT"                       , 0x00000300, 0x000000c0, 0x00000001, regs_within_ANA_AC_OAM_MOD_VOE_SRV_LM_CNT},
    {"VOE_PORT_LM_CNT"                      , 0x00000400, 0x00000090, 0x00000004, regs_within_ANA_AC_OAM_MOD_VOE_PORT_LM_CNT},
#ifndef VTSS_RELEASE
    {"OAM_PDU_MOD_CONT"                     , 0x00000000, 0x0000004d, 0x00000008, regs_within_ANA_AC_OAM_MOD_OAM_PDU_MOD_CONT},
#endif
    {"PDU_MOD_CFG"                          , 0x00000268, 0x00000001, 0x00000048, regs_within_ANA_AC_OAM_MOD_PDU_MOD_CFG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_POL_ALL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_STORM_RATE_CFG"                   , 0x00000000, 0x00000008, 0x00000001},
    {"POL_STORM_THRES_CFG"                  , 0x00000008, 0x00000008, 0x00000001},
    {"POL_STORM_CTRL"                       , 0x00000010, 0x00000008, 0x00000001},
    {"POL_ACL_RATE_CFG"                     , 0x00000018, 0x00000020, 0x00000001},
    {"POL_ACL_THRES_CFG"                    , 0x00000058, 0x00000020, 0x00000001},
    {"POL_ACL_CTRL"                         , 0x00000098, 0x00000020, 0x00000001},
    {"POL_PORT_FC_CFG"                      , 0x000000d8, 0x00000017, 0x00000001},
    {"POL_ALL_CFG"                          , 0x0000011e, 0x00000001, 0x00000001},
    {"POL_UPD_INT_CFG"                      , 0x0000011f, 0x00000001, 0x00000001},
    {"POL_STICKY"                           , 0x00000120, 0x00000001, 0x00000001},
    {"POL_STICKY1"                          , 0x00000121, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_POL_PORT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_PORT_THRES_CFG_0"                 , 0x00000000, 0x0000005c, 0x00000001},
    {"POL_PORT_THRES_CFG_1"                 , 0x00000200, 0x0000005c, 0x00000001},
    {"POL_PORT_RATE_CFG"                    , 0x00000400, 0x0000005c, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_POL_PORT_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_PORT_GAP"                         , 0x00000000, 0x00000001, 0x00000001},
    {"POL_PORT_CFG"                         , 0x00000001, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_PORT_PT_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ACTION_CTRL"                          , 0x00000000, 0x00000005, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_COMMON_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DLB_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"DLB_STICKY"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_BDLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"DLB_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LB_CFG"                               , 0x00000002, 0x00000002, 0x00000001},
    {"LB_BUCKET_VAL"                        , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_COMMON_BUM_SLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DLB_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TRAFFIC_MASK_CFG"                     , 0x00000001, 0x00000003, 0x00000001},
    {"SLB_STICKY"                           , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_POL_BUM_SLB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"SLB_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LB_CFG"                               , 0x00000002, 0x00000003, 0x00000001},
    {"LB_BUCKET_VAL"                        , 0x00000005, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC_POL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"POL_ALL_CFG"                          , 0x00000bb8, 0x00000001, 0x00000122, regs_within_ANA_AC_POL_POL_ALL_CFG},
    {"POL_PORT_CFG"                         , 0x00000000, 0x00000001, 0x00000800, regs_within_ANA_AC_POL_POL_PORT_CFG},
    {"POL_PORT_CTRL"                        , 0x00000b00, 0x00000017, 0x00000008, regs_within_ANA_AC_POL_POL_PORT_CTRL},
    {"PORT_PT_CTRL"                         , 0x00000cda, 0x0000001c, 0x00000005, regs_within_ANA_AC_POL_PORT_PT_CTRL},
    {"COMMON_BDLB"                          , 0x00000d66, 0x00000001, 0x00000002, regs_within_ANA_AC_POL_COMMON_BDLB},
    {"BDLB"                                 , 0x00000a00, 0x00000020, 0x00000008, regs_within_ANA_AC_POL_BDLB},
    {"COMMON_BUM_SLB"                       , 0x00000d68, 0x00000001, 0x00000005, regs_within_ANA_AC_POL_COMMON_BUM_SLB},
    {"BUM_SLB"                              , 0x00000800, 0x00000040, 0x00000008, regs_within_ANA_AC_POL_BUM_SLB},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SDLB_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XLB_NEXT_TR_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"XLB_NEXT_TR_ORG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"XLB_NEXT_TR_NEW"                      , 0x00000002, 0x00000001, 0x00000001},
    {"MISC_CTRL"                            , 0x00000003, 0x00000001, 0x00000001},
    {"MISC_RATE_CTRL"                       , 0x00000004, 0x00000001, 0x00000001},
    {"MARK_ALL_FRMS_RED_SET"                , 0x00000005, 0x00000001, 0x00000001},
    {"MARK_ALL_FRMS_RED_CLR"                , 0x00000006, 0x00000001, 0x00000001},
    {"WARN"                                 , 0x00000007, 0x00000001, 0x00000001},
    {"FAIL"                                 , 0x00000008, 0x00000001, 0x00000001},
    {"TBL_ACC_CTRL"                         , 0x00000009, 0x00000001, 0x00000001},
    {"TBL_ACC_VAL"                          , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SDLB_LBGRP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XLB_START"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PUP_INTERVAL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PUP_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {"LBGRP_MISC"                           , 0x00000003, 0x00000001, 0x00000001},
    {"FRM_RATE_TOKENS"                      , 0x00000004, 0x00000001, 0x00000001},
    {"LBGRP_STATE_TBL"                      , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_AC_SDLB_LBSET_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PUP_TOKENS"                           , 0x00000000, 0x00000002, 0x00000001},
    {"THRES"                                , 0x00000002, 0x00000002, 0x00000001},
    {"XLB_NEXT"                             , 0x00000004, 0x00000001, 0x00000001},
    {"INH_CTRL"                             , 0x00000005, 0x00000002, 0x00000001},
    {"INH_LBSET_ADDR"                       , 0x00000007, 0x00000001, 0x00000001},
    {"DLB_MISC"                             , 0x00000008, 0x00000001, 0x00000001},
    {"DLB_CFG"                              , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_AC_SDLB[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MISC"                                 , 0x00001100, 0x00000001, 0x0000000b, regs_within_ANA_AC_SDLB_MISC},
    {"LBGRP_TBL"                            , 0x0000110b, 0x00000005, 0x00000006, regs_within_ANA_AC_SDLB_LBGRP_TBL},
    {"LBSET_TBL"                            , 0x00000000, 0x00000110, 0x00000010, regs_within_ANA_AC_SDLB_LBSET_TBL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CSC_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"FILTER_CTRL"                          , 0x00000001, 0x00000001, 0x00000001},
    {"VLAN_FILTER_CTRL"                     , 0x00000002, 0x00000003, 0x00000001},
    {"ETAG_FILTER_CTRL"                     , 0x00000005, 0x00000001, 0x00000001},
    {"STACKING_CTRL"                        , 0x00000006, 0x00000001, 0x00000001},
    {"VLAN_TPID_CTRL"                       , 0x00000007, 0x00000001, 0x00000001},
    {"VLAN_CTRL"                            , 0x00000008, 0x00000001, 0x00000001},
    {"VLAN_CTRL_2"                          , 0x00000009, 0x00000001, 0x00000001},
    {"PCP_DEI_TRANS_CFG"                    , 0x0000000a, 0x00000010, 0x00000001},
    {"PORT_ID_CFG"                          , 0x0000001a, 0x00000001, 0x00000001},
    {"PCP_DEI_MAP_CFG"                      , 0x0000001b, 0x00000010, 0x00000001},
    {"QOS_CFG"                              , 0x0000002b, 0x00000001, 0x00000001},
    {"MAP_CFG"                              , 0x0000002c, 0x00000002, 0x00000001},
    {"CAPTURE_CFG"                          , 0x0000002e, 0x00000001, 0x00000001},
    {"CAPTURE_Y1731_AG_CFG"                 , 0x0000002f, 0x00000001, 0x00000001},
    {"CAPTURE_GXRP_CFG"                     , 0x00000030, 0x00000001, 0x00000001},
    {"CAPTURE_BPDU_CFG"                     , 0x00000031, 0x00000001, 0x00000001},
    {"ADV_CL_CFG_2"                         , 0x00000032, 0x00000004, 0x00000001},
    {"ADV_CL_CFG"                           , 0x00000038, 0x00000004, 0x00000001},
    {"ADV_PORT_RNG_CTRL"                    , 0x0000003e, 0x00000008, 0x00000001},
    {"ADV_PORT_RNG_VALUE_CFG"               , 0x00000046, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OWN_UPSID"                            , 0x00000000, 0x00000001, 0x00000001},
    {"AGGR_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"VLAN_STAG_CFG"                        , 0x00000004, 0x00000003, 0x00000001},
    {"ETAG_CFG"                             , 0x00000007, 0x00000001, 0x00000001},
    {"RTAG_CFG"                             , 0x00000008, 0x00000001, 0x00000001},
    {"CPU_PROTO_QU_CFG"                     , 0x00000009, 0x00000001, 0x00000001},
    {"CPU_8021_QU_CFG"                      , 0x0000000a, 0x00000010, 0x00000001},
    {"CPU_8021_QOS_CFG"                     , 0x0000001a, 0x00000010, 0x00000001},
    {"VRAP_CFG"                             , 0x0000002a, 0x00000001, 0x00000001},
    {"VRAP_HDR_DATA"                        , 0x0000002b, 0x00000001, 0x00000001},
    {"VRAP_HDR_MASK"                        , 0x0000002c, 0x00000001, 0x00000001},
    {"ADV_RNG_CTRL"                         , 0x0000002d, 0x00000008, 0x00000001},
    {"ADV_RNG_VALUE_CFG"                    , 0x00000035, 0x00000008, 0x00000001},
    {"COMMON_VSTAX_CFG"                     , 0x0000003d, 0x00000001, 0x00000001},
    {"CLM_MISC_CTRL"                        , 0x0000003e, 0x00000001, 0x00000001},
    {"CLM_FRAGMENT_CFG"                     , 0x0000003f, 0x00000001, 0x00000001},
    {"DSCP_CFG"                             , 0x00000040, 0x00000040, 0x00000001},
    {"QOS_MAP_CFG"                          , 0x00000080, 0x00000020, 0x00000001},
    {"MIP_CTRL"                             , 0x000000a0, 0x00000001, 0x00000001},
    {"MISC_CFG"                             , 0x000000a1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_MIP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CCM_HMO_CTRL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MIP_CL_VID_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"LBM_MAC_HIGH"                         , 0x00000003, 0x00000001, 0x00000001},
    {"LBM_MAC_LOW"                          , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_L2CP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"L2CP_ENTRY_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_MAP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SET_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"MAP_ENTRY"                            , 0x00000001, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_IPT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ISDX_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"OAM_MEP_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {"IPT"                                  , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_PPT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PP_CFG"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_CSC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CSC_DISC_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FILTER_STICKY"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VLAN_FILTER_STICKY"                   , 0x00000001, 0x00000003, 0x00000001},
    {"ETAG_FILTER_STICKY"                   , 0x00000004, 0x00000001, 0x00000001},
    {"CLASS_STICKY"                         , 0x00000005, 0x00000001, 0x00000001},
    {"CAT_STICKY"                           , 0x00000006, 0x00000001, 0x00000001},
    {"ADV_CL_STICKY"                        , 0x00000007, 0x00000001, 0x00000001},
    {"MIP_STICKY"                           , 0x00000008, 0x00000001, 0x00000001},
    {"IP_HDR_CHK_STICKY"                    , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_CL_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FILTER_STICKY_MASK"                   , 0x00000000, 0x00000001, 0x00000001},
    {"VLAN_FILTER_STICKY_MASK"              , 0x00000001, 0x00000003, 0x00000001},
    {"ETAG_FILTER_STICKY_MASK"              , 0x00000004, 0x00000001, 0x00000001},
    {"CLASS_STICKY_MASK"                    , 0x00000005, 0x00000001, 0x00000001},
    {"CAT_STICKY_MASK"                      , 0x00000006, 0x00000001, 0x00000001},
    {"MIP_STICKY_MASK"                      , 0x00000007, 0x00000001, 0x00000001},
    {"IP_HDR_CHK_STICKY_MASK"               , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_CL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PORT"                                 , 0x00004000, 0x00000017, 0x00000080, regs_within_ANA_CL_PORT},
    {"COMMON"                               , 0x00005440, 0x00000001, 0x000000a2, regs_within_ANA_CL_COMMON},
    {"MIP_TBL"                              , 0x00004b80, 0x00000008, 0x00000008, regs_within_ANA_CL_MIP_TBL},
    {"L2CP_TBL"                             , 0x00005000, 0x00000440, 0x00000001, regs_within_ANA_CL_L2CP_TBL},
    {"MAP_TBL"                              , 0x00004c00, 0x00000040, 0x00000010, regs_within_ANA_CL_MAP_TBL},
    {"IPT"                                  , 0x00005800, 0x00000100, 0x00000004, regs_within_ANA_CL_IPT},
    {"PPT"                                  , 0x00004bc0, 0x00000001, 0x00000010, regs_within_ANA_CL_PPT},
    {"CSC"                                  , 0x00000000, 0x00001000, 0x00000004, regs_within_ANA_CL_CSC},
    {"STICKY"                               , 0x00004bd0, 0x00000001, 0x0000000a, regs_within_ANA_CL_STICKY},
    {"STICKY_MASK"                          , 0x00004bda, 0x00000004, 0x00000009, regs_within_ANA_CL_STICKY_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FWD_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LRN_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"FILTER_OTHER_CTRL"                    , 0x00000002, 0x00000001, 0x00000001},
    {"FILTER_LOCAL_CTRL"                    , 0x00000003, 0x00000001, 0x00000001},
    {"AUTO_LRN_CFG"                         , 0x00000006, 0x00000001, 0x00000001},
    {"LRN_SECUR_CFG"                        , 0x00000009, 0x00000001, 0x00000001},
    {"LRN_SECUR_LOCKED_CFG"                 , 0x0000000c, 0x00000001, 0x00000001},
    {"LRN_COPY_CFG"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"PORT_DLB_CFG"                         , 0x00000012, 0x00000012, 0x00000001},
    {"PORT_ISDX_LIMIT_CFG"                  , 0x00000053, 0x00000012, 0x00000001},
    {"SCAN_FID_CTRL"                        , 0x00000094, 0x00000001, 0x00000001},
    {"SCAN_FID_CFG"                         , 0x00000095, 0x00000010, 0x00000001},
    {"MOVELOG_STICKY"                       , 0x000000a5, 0x00000001, 0x00000001},
    {"OWN_UPSID"                            , 0x000000a8, 0x00000001, 0x00000001},
    {"VSTAX_CTRL"                           , 0x000000ab, 0x00000001, 0x00000001},
    {"INTR"                                 , 0x000000ac, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x000000ad, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x000000ae, 0x00000001, 0x00000001},
    {"LRN_SECUR_LOCKED_COPY_CFG"            , 0x000000af, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_LRN_LIMIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FID_LIMIT_STATUS"                     , 0x00000000, 0x00000001, 0x00000001},
    {"FID_LIMIT_CTRL"                       , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_ISDX_LIMIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ISDX_LIMIT_STATUS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"ISDX_LIMIT_CTRL"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_PORT_LIMIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_LIMIT_STATUS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_LIMIT_CTRL"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_ISDX[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SERVICE_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_MASK_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"QGRP_CFG"                             , 0x00000004, 0x00000001, 0x00000001},
    {"MISC_CFG"                             , 0x00000005, 0x00000001, 0x00000001},
    {"DLB_COS_CFG"                          , 0x00000006, 0x00000008, 0x00000001},
    {"DLB_CFG"                              , 0x0000000e, 0x00000001, 0x00000001},
    {"ISDX_BASE_CFG"                        , 0x0000000f, 0x00000001, 0x00000001},
    {"ISDX_COS_CFG"                         , 0x00000010, 0x00000008, 0x00000001},
    {"ISDX_LIMIT_CFG"                       , 0x00000018, 0x00000001, 0x00000001},
    {"TSN_ATS_CFG"                          , 0x00000019, 0x00000001, 0x00000001},
    {"TSN_CFG"                              , 0x0000001a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STICKY_MASK"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L2_PMAC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMAC_ACCESS_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"PMAC_INDEX"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PMAC_ACCESS_CFG_2"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PMAC_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"PMAC_CFG_2"                           , 0x00000004, 0x00000001, 0x00000001},
    {"PMAC_VLAN_CFG"                        , 0x00000005, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_L2[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00022020, 0x00000001, 0x000000b2, regs_within_ANA_L2_COMMON},
    {"LRN_LIMIT"                            , 0x00020000, 0x00001010, 0x00000002, regs_within_ANA_L2_LRN_LIMIT},
    {"ISDX_LIMIT"                           , 0x00023000, 0x00000040, 0x00000002, regs_within_ANA_L2_ISDX_LIMIT},
    {"PORT_LIMIT"                           , 0x00022100, 0x00000016, 0x00000002, regs_within_ANA_L2_PORT_LIMIT},
    {"ISDX"                                 , 0x00000000, 0x00000100, 0x00000020, regs_within_ANA_L2_ISDX},
    {"STICKY"                               , 0x000220d2, 0x00000001, 0x00000001, regs_within_ANA_L2_STICKY},
    {"STICKY_MASK"                          , 0x000220d3, 0x00000004, 0x00000001, regs_within_ANA_L2_STICKY_MASK},
    {"PMAC"                                 , 0x000220d7, 0x00000001, 0x00000009, regs_within_ANA_L2_PMAC},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"VLAN_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {"L3_UC_ENA"                            , 0x00000002, 0x00000001, 0x00000001},
    {"L3_MC_ENA"                            , 0x00000005, 0x00000001, 0x00000001},
    {"SKIP_RLEG_DMAC_CHK"                   , 0x00000008, 0x00000001, 0x00000001},
    {"PORT_FWD_CTRL"                        , 0x0000000b, 0x00000001, 0x00000001},
    {"PORT_LRN_CTRL"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"VLAN_FILTER_CTRL"                     , 0x00000011, 0x00000001, 0x00000001},
    {"VLAN_ISOLATED_CFG"                    , 0x00000014, 0x00000001, 0x00000001},
    {"VLAN_COMMUNITY_CFG"                   , 0x00000017, 0x00000001, 0x00000001},
    {"ROUTING_CFG"                          , 0x0000001a, 0x00000001, 0x00000001},
    {"ROUTING_CFG2"                         , 0x0000001b, 0x00000001, 0x00000001},
    {"RLEG_CFG_0"                           , 0x0000001c, 0x00000001, 0x00000001},
    {"RLEG_CFG_1"                           , 0x0000001d, 0x00000001, 0x00000001},
    {"CPU_QU_CFG"                           , 0x0000001e, 0x00000001, 0x00000001},
    {"CPU_QU_CFG2"                          , 0x0000001f, 0x00000001, 0x00000001},
    {"VRRP_IP4_CFG_0"                       , 0x00000020, 0x00000001, 0x00000001},
    {"VRRP_IP4_CFG_1"                       , 0x00000021, 0x00000001, 0x00000001},
    {"VRRP_IP6_CFG_0"                       , 0x00000022, 0x00000001, 0x00000001},
    {"VRRP_IP6_CFG_1"                       , 0x00000023, 0x00000001, 0x00000001},
    {"SIP_SECURE_ENA"                       , 0x00000024, 0x00000001, 0x00000001},
    {"DIP_SECURE_ENA"                       , 0x00000027, 0x00000001, 0x00000001},
    {"SIP_RPF_ENA"                          , 0x0000002a, 0x00000001, 0x00000001},
    {"SERVICE_CFG"                          , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_VLAN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VMID_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"BUM_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"VLAN_CFG"                             , 0x00000002, 0x00000001, 0x00000001},
    {"TUPE_CTRL"                            , 0x00000003, 0x00000001, 0x00000001},
    {"VLAN_MASK_CFG"                        , 0x00000004, 0x00000001, 0x00000001},
    {"QGRP_CFG"                             , 0x00000007, 0x00000001, 0x00000001},
    {"MISC"                                 , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_MSTP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MSTP_FWD_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MSTP_LRN_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_VMID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RLEG_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"VRRP_CFG"                             , 0x00000001, 0x00000002, 0x00000001},
    {"VMID_MC"                              , 0x00000005, 0x00000001, 0x00000001},
    {"SIP_RPF"                              , 0x00000006, 0x00000001, 0x00000001},
    {"MAX_LEN"                              , 0x00000007, 0x00000001, 0x00000001},
    {"VMID_ENCAP"                           , 0x00000008, 0x00000001, 0x00000001},
    {"VMID_MISC"                            , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_ARP_PTR_REMAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ARP_PTR_REMAP_CFG"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_ARP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ARP_CFG_0"                            , 0x00000000, 0x00000001, 0x00000001},
    {"ARP_CFG_1"                            , 0x00000001, 0x00000001, 0x00000001},
    {"ARP_CFG_2"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ARP_ENCAP"                            , 0x00000003, 0x00000001, 0x00000001},
    {"ARP_MISC"                             , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_L3MC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EVMID_MASK_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"L3MC_CTRL"                            , 0x00000004, 0x00000001, 0x00000001},
    {"L3MC_NEXT_PTR"                        , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_LPM_REMAP_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"L3_LPM_REMAP_STICKY"                  , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_VLAN_ARP_L3MC_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VLAN_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {"L3_ARP_IPMC_STICKY"                   , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ANA_L3_L3_STICKY_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RLEG_STICKY_MASK"                     , 0x00000000, 0x00000001, 0x00000001},
    {"ROUT_STICKY_MASK"                     , 0x00000001, 0x00000001, 0x00000001},
    {"SECUR_STICKY_MASK"                    , 0x00000002, 0x00000001, 0x00000001},
    {"VLAN_MSTP_STICKY_MASK"                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ANA_L3[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00010104, 0x00000001, 0x0000002e, regs_within_ANA_L3_COMMON},
    {"VLAN"                                 , 0x00000000, 0x00001010, 0x00000010, regs_within_ANA_L3_VLAN},
    {"MSTP"                                 , 0x00010400, 0x00000042, 0x00000008, regs_within_ANA_L3_MSTP},
    {"VMID"                                 , 0x00011000, 0x0000001f, 0x00000010, regs_within_ANA_L3_VMID},
    {"ARP_PTR_REMAP"                        , 0x00010100, 0x00000004, 0x00000001, regs_within_ANA_L3_ARP_PTR_REMAP},
    {"ARP"                                  , 0x00010800, 0x00000100, 0x00000008, regs_within_ANA_L3_ARP},
    {"L3MC"                                 , 0x00010200, 0x00000040, 0x00000008, regs_within_ANA_L3_L3MC},
    {"LPM_REMAP_STICKY"                     , 0x00010132, 0x00000001, 0x00000001, regs_within_ANA_L3_LPM_REMAP_STICKY},
    {"VLAN_ARP_L3MC_STICKY"                 , 0x00010133, 0x00000001, 0x00000002, regs_within_ANA_L3_VLAN_ARP_L3MC_STICKY},
    {"L3_STICKY_MASK"                       , 0x00010135, 0x00000004, 0x00000004, regs_within_ANA_L3_L3_STICKY_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ASM_DEV_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_IN_BYTES_CNT"                      , 0x00000000, 0x00000001, 0x00000001},
    {"RX_SYMBOL_ERR_CNT"                    , 0x00000001, 0x00000001, 0x00000001},
    {"RX_PAUSE_CNT"                         , 0x00000002, 0x00000001, 0x00000001},
    {"RX_UNSUP_OPCODE_CNT"                  , 0x00000003, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_CNT"                      , 0x00000004, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_CNT"                     , 0x00000005, 0x00000001, 0x00000001},
    {"RX_UC_CNT"                            , 0x00000006, 0x00000001, 0x00000001},
    {"RX_MC_CNT"                            , 0x00000007, 0x00000001, 0x00000001},
    {"RX_BC_CNT"                            , 0x00000008, 0x00000001, 0x00000001},
    {"RX_CRC_ERR_CNT"                       , 0x00000009, 0x00000001, 0x00000001},
    {"RX_UNDERSIZE_CNT"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"RX_FRAGMENTS_CNT"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"RX_IN_RANGE_LEN_ERR_CNT"              , 0x0000000c, 0x00000001, 0x00000001},
    {"RX_OUT_OF_RANGE_LEN_ERR_CNT"          , 0x0000000d, 0x00000001, 0x00000001},
    {"RX_OVERSIZE_CNT"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"RX_JABBERS_CNT"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"RX_SIZE64_CNT"                        , 0x00000010, 0x00000001, 0x00000001},
    {"RX_SIZE65TO127_CNT"                   , 0x00000011, 0x00000001, 0x00000001},
    {"RX_SIZE128TO255_CNT"                  , 0x00000012, 0x00000001, 0x00000001},
    {"RX_SIZE256TO511_CNT"                  , 0x00000013, 0x00000001, 0x00000001},
    {"RX_SIZE512TO1023_CNT"                 , 0x00000014, 0x00000001, 0x00000001},
    {"RX_SIZE1024TO1518_CNT"                , 0x00000015, 0x00000001, 0x00000001},
    {"RX_SIZE1519TOMAX_CNT"                 , 0x00000016, 0x00000001, 0x00000001},
    {"RX_IPG_SHRINK_CNT"                    , 0x00000017, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_CNT"                     , 0x00000018, 0x00000001, 0x00000001},
    {"TX_PAUSE_CNT"                         , 0x00000019, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_CNT"                      , 0x0000001a, 0x00000001, 0x00000001},
    {"TX_UC_CNT"                            , 0x0000001b, 0x00000001, 0x00000001},
    {"TX_MC_CNT"                            , 0x0000001c, 0x00000001, 0x00000001},
    {"TX_BC_CNT"                            , 0x0000001d, 0x00000001, 0x00000001},
    {"TX_SIZE64_CNT"                        , 0x0000001e, 0x00000001, 0x00000001},
    {"TX_SIZE65TO127_CNT"                   , 0x0000001f, 0x00000001, 0x00000001},
    {"TX_SIZE128TO255_CNT"                  , 0x00000020, 0x00000001, 0x00000001},
    {"TX_SIZE256TO511_CNT"                  , 0x00000021, 0x00000001, 0x00000001},
    {"TX_SIZE512TO1023_CNT"                 , 0x00000022, 0x00000001, 0x00000001},
    {"TX_SIZE1024TO1518_CNT"                , 0x00000023, 0x00000001, 0x00000001},
    {"TX_SIZE1519TOMAX_CNT"                 , 0x00000024, 0x00000001, 0x00000001},
    {"RX_ALIGNMENT_LOST_CNT"                , 0x00000025, 0x00000001, 0x00000001},
    {"RX_TAGGED_FRMS_CNT"                   , 0x00000026, 0x00000001, 0x00000001},
    {"RX_UNTAGGED_FRMS_CNT"                 , 0x00000027, 0x00000001, 0x00000001},
    {"TX_TAGGED_FRMS_CNT"                   , 0x00000028, 0x00000001, 0x00000001},
    {"TX_UNTAGGED_FRMS_CNT"                 , 0x00000029, 0x00000001, 0x00000001},
    {"PMAC_RX_SYMBOL_ERR_CNT"               , 0x0000002a, 0x00000001, 0x00000001},
    {"PMAC_RX_PAUSE_CNT"                    , 0x0000002b, 0x00000001, 0x00000001},
    {"PMAC_RX_UNSUP_OPCODE_CNT"             , 0x0000002c, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_CNT"                 , 0x0000002d, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_CNT"                , 0x0000002e, 0x00000001, 0x00000001},
    {"PMAC_RX_UC_CNT"                       , 0x0000002f, 0x00000001, 0x00000001},
    {"PMAC_RX_MC_CNT"                       , 0x00000030, 0x00000001, 0x00000001},
    {"PMAC_RX_BC_CNT"                       , 0x00000031, 0x00000001, 0x00000001},
    {"PMAC_RX_CRC_ERR_CNT"                  , 0x00000032, 0x00000001, 0x00000001},
    {"PMAC_RX_UNDERSIZE_CNT"                , 0x00000033, 0x00000001, 0x00000001},
    {"PMAC_RX_FRAGMENTS_CNT"                , 0x00000034, 0x00000001, 0x00000001},
    {"PMAC_RX_IN_RANGE_LEN_ERR_CNT"         , 0x00000035, 0x00000001, 0x00000001},
    {"PMAC_RX_OUT_OF_RANGE_LEN_ERR_CNT"     , 0x00000036, 0x00000001, 0x00000001},
    {"PMAC_RX_OVERSIZE_CNT"                 , 0x00000037, 0x00000001, 0x00000001},
    {"PMAC_RX_JABBERS_CNT"                  , 0x00000038, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE64_CNT"                   , 0x00000039, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE65TO127_CNT"              , 0x0000003a, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE128TO255_CNT"             , 0x0000003b, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE256TO511_CNT"             , 0x0000003c, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE512TO1023_CNT"            , 0x0000003d, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1024TO1518_CNT"           , 0x0000003e, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1519TOMAX_CNT"            , 0x0000003f, 0x00000001, 0x00000001},
    {"PMAC_TX_PAUSE_CNT"                    , 0x00000040, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_CNT"                 , 0x00000041, 0x00000001, 0x00000001},
    {"PMAC_TX_UC_CNT"                       , 0x00000042, 0x00000001, 0x00000001},
    {"PMAC_TX_MC_CNT"                       , 0x00000043, 0x00000001, 0x00000001},
    {"PMAC_TX_BC_CNT"                       , 0x00000044, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE64_CNT"                   , 0x00000045, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE65TO127_CNT"              , 0x00000046, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE128TO255_CNT"             , 0x00000047, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE256TO511_CNT"             , 0x00000048, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE512TO1023_CNT"            , 0x00000049, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1024TO1518_CNT"           , 0x0000004a, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1519TOMAX_CNT"            , 0x0000004b, 0x00000001, 0x00000001},
    {"PMAC_RX_ALIGNMENT_LOST_CNT"           , 0x0000004c, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_ERR_CNT"               , 0x0000004d, 0x00000001, 0x00000001},
    {"MM_RX_SMD_ERR_CNT"                    , 0x0000004e, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_OK_CNT"                , 0x0000004f, 0x00000001, 0x00000001},
    {"MM_RX_MERGE_FRAG_CNT"                 , 0x00000050, 0x00000001, 0x00000001},
    {"MM_TX_PFRAGMENT_CNT"                  , 0x00000051, 0x00000001, 0x00000001},
    {"TX_MULTI_COLL_CNT"                    , 0x00000052, 0x00000001, 0x00000001},
    {"TX_LATE_COLL_CNT"                     , 0x00000053, 0x00000001, 0x00000001},
    {"TX_XCOLL_CNT"                         , 0x00000054, 0x00000001, 0x00000001},
    {"TX_DEFER_CNT"                         , 0x00000055, 0x00000001, 0x00000001},
    {"TX_XDEFER_CNT"                        , 0x00000056, 0x00000001, 0x00000001},
    {"TX_BACKOFF1_CNT"                      , 0x00000057, 0x00000001, 0x00000001},
    {"TX_CSENSE_CNT"                        , 0x00000058, 0x00000001, 0x00000001},
    {"RX_SYNC_LOST_ERR_CNT"                 , 0x00000059, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_ADDR_HIGH_CFG"                    , 0x00000001, 0x00000014, 0x00000001},
    {"MAC_ADDR_LOW_CFG"                     , 0x00000044, 0x00000014, 0x00000001},
    {"PORT_CFG"                             , 0x00000087, 0x00000014, 0x00000001},
    {"CPU_FC_CFG"                           , 0x000000ca, 0x00000001, 0x00000001},
    {"PAUSE_CFG"                            , 0x000000cb, 0x00000014, 0x00000001},
    {"INJ_VLAN_CFG"                         , 0x0000010e, 0x00000001, 0x00000001},
    {"TIME_TICK_CFG"                        , 0x0000010f, 0x00000001, 0x00000001},
    {"FIFO_FULL_WM_CFG"                     , 0x00000110, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_DBG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DBG_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"ERR_STICKY"                           , 0x00000001, 0x00000003, 0x00000001},
    {"PRE_CNT_OFLW_STICKY"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"CELLBUF_STAT"                         , 0x0000000b, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_PORT_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_STICKY"                          , 0x00000000, 0x00000014, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_PFC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PFC_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PFC_TIMER"                            , 0x00000001, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_PFC_TIMER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PFC_TIMER_MAX"                        , 0x00000000, 0x00000007, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_LBK_WM_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VD_FC_WM"                             , 0x00000000, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_LBK_MISC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LBK_AGING_DIS"                        , 0x00000000, 0x00000002, 0x00000001},
    {"LBK_FIFO_CFG"                         , 0x00000005, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_LBK_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LBK_OVFLW_STICKY"                     , 0x00000000, 0x00000002, 0x00000001},
    {"LBK_AGING_STICKY"                     , 0x00000005, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ASM_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ASM[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEV_STATISTICS"                       , 0x00000000, 0x00000012, 0x00000080, regs_within_ASM_DEV_STATISTICS},
    {"CFG"                                  , 0x00000b20, 0x00000001, 0x00000111, regs_within_ASM_CFG},
#ifndef VTSS_RELEASE
    {"DBG"                                  , 0x00000900, 0x00000001, 0x00000014, regs_within_ASM_DBG},
#endif
    {"PORT_STATUS"                          , 0x00000914, 0x00000001, 0x00000014, regs_within_ASM_PORT_STATUS},
    {"PFC"                                  , 0x00000a00, 0x00000012, 0x00000010, regs_within_ASM_PFC},
    {"PFC_TIMER_CFG"                        , 0x00000928, 0x00000001, 0x00000007, regs_within_ASM_PFC_TIMER_CFG},
    {"BUSPARITY"                            , 0x0000092f, 0x00000001, 0x00000001, regs_within_ASM_BUSPARITY},
    {"LBK_WM_CFG"                           , 0x00000930, 0x00000001, 0x00000003, regs_within_ASM_LBK_WM_CFG},
    {"LBK_MISC_CFG"                         , 0x00000933, 0x00000001, 0x00000009, regs_within_ASM_LBK_MISC_CFG},
    {"LBK_STAT"                             , 0x0000093c, 0x00000001, 0x0000000a, regs_within_ASM_LBK_STAT},
    {"RAM_CTRL"                             , 0x00000946, 0x00000001, 0x00000001, regs_within_ASM_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000947, 0x00000001, 0x00000004, regs_within_ASM_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_SJTAG_MUX_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SJTAG_MUX_CTRL"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_RESET_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RESET_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_XTAL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XTAL_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_SD_REF_CLK_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_REF_CLK_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_MBIST_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MBIST_STAT"                           , 0x00000000, 0x00000001, 0x00000001},
    {"DEVCPU_WRAP_MBIST_PASS"               , 0x00000001, 0x00000001, 0x00000001},
    {"DEVCPU_WRAP_MBIST_DONE"               , 0x00000002, 0x00000001, 0x00000001},
    {"ANA_AC_EACL_QS_MBIST_PASS"            , 0x00000003, 0x00000001, 0x00000001},
    {"ANA_AC_EACL_QS_MBIST_DONE"            , 0x00000004, 0x00000001, 0x00000001},
    {"ANA_CL32_OAM_VCAP_MBIST_PASS"         , 0x00000005, 0x00000001, 0x00000001},
    {"ANA_CL32_OAM_VCAP_MBIST_DONE"         , 0x00000006, 0x00000001, 0x00000001},
    {"MS_MBIST_PASS"                        , 0x00000007, 0x00000001, 0x00000001},
    {"MS_MBIST_DONE"                        , 0x00000008, 0x00000001, 0x00000001},
    {"HSIO_WRAP_MBIST_PASS"                 , 0x00000009, 0x00000001, 0x00000001},
    {"HSIO_WRAP_MBIST_DONE"                 , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_HW_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HW_STAT"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_R52_PLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"R52_PLL_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"R52_PLL_FREQ_CFG"                     , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_M33_PLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"M33_PLL_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"M33_PLL_FREQ_CFG"                     , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_MS_PLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MS_PLL_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"MS_PLL_FREQ_CFG"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_SOURCE_PLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SOURCE_PLL_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"SOURCE_PLL_FREQ_CFG"                  , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_QSPI_PLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSPI_PLL_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"QSPI_PLL_FREQ_CFG"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_SPARE_PLL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SPARE_PLL_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"SPARE_PLL_FREQ_CFG"                   , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_PLL_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PLL_CHK_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"PLL_FREQ_CNT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PLL_MONITOR"                          , 0x00000002, 0x00000001, 0x00000001},
    {"CLK_MON_OUT_CFG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"REF_CLK_CHK_COUNT"                    , 0x00000004, 0x00000001, 0x00000001},
    {"REF_CLK_CHK_TIME_CFG"                 , 0x00000005, 0x00000001, 0x00000001},
    {"REF_CLK_CHK_CFG"                      , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_PVT_SENSOR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PVT_SENSOR_CTRL"                      , 0x00000000, 0x00000001, 0x00000001},
    {"PVT_SENSOR_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {"PVT_SENSOR_STAT"                      , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_UVOV_ANA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GENERAL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"VBAT_CFG"                             , 0x00000001, 0x00000001, 0x00000001},
    {"VDDCR_CFG"                            , 0x00000002, 0x00000001, 0x00000001},
    {"VDDA_CFG"                             , 0x00000003, 0x00000001, 0x00000001},
    {"VARIO2V5_CFG"                         , 0x00000004, 0x00000001, 0x00000001},
    {"VARIO3V3_CFG"                         , 0x00000005, 0x00000001, 0x00000001},
    {"VDDCR2_CFG"                           , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_UVOV_DIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CTRL"                                 , 0x00000000, 0x00000006, 0x00000001},
    {"STAT"                                 , 0x00000006, 0x00000006, 0x00000001},
    {"CFG"                                  , 0x0000000c, 0x00000006, 0x00000001},
    {"GEN_CTRL"                             , 0x00000012, 0x00000001, 0x00000001},
    {"UVOV_INT_EN"                          , 0x00000013, 0x00000001, 0x00000001},
    {"UVOV_INT_STS"                         , 0x00000014, 0x00000001, 0x00000001},
    {"UVOV_INT_IDENT"                       , 0x00000015, 0x00000001, 0x00000001},
    {"TUNE"                                 , 0x00000016, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_SYNC_ETH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SYNC_ETH_CFG"                         , 0x00000000, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_CHIP_TOP_RESET_CAUSE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RST_DST_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"RST_SRC_EN"                           , 0x00000002, 0x00000002, 0x00000001},
    {"RST_SRC_POL"                          , 0x00000004, 0x00000001, 0x00000001},
    {"RST_SRC_STICKY"                       , 0x00000005, 0x00000002, 0x00000001},
    {"RST_SRC_STICKY_CLR"                   , 0x00000007, 0x00000002, 0x00000001},
    {"RST_MON_POL"                          , 0x00000009, 0x00000001, 0x00000001},
    {"RST_MON_STICKY"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"RST_MON_STICKY_CLR"                   , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_CHIP_TOP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SJTAG_MUX_CFG"                        , 0x00000000, 0x00000001, 0x00000001, regs_within_CHIP_TOP_SJTAG_MUX_CFG},
    {"RESET_CFG"                            , 0x00000001, 0x00000001, 0x00000001, regs_within_CHIP_TOP_RESET_CFG},
    {"XTAL_CFG"                             , 0x00000002, 0x00000001, 0x00000001, regs_within_CHIP_TOP_XTAL_CFG},
    {"SD_REF_CLK_CFG"                       , 0x00000003, 0x00000001, 0x00000001, regs_within_CHIP_TOP_SD_REF_CLK_CFG},
    {"MBIST_STAT"                           , 0x00000004, 0x00000001, 0x0000000b, regs_within_CHIP_TOP_MBIST_STAT},
    {"HW_STAT"                              , 0x0000000f, 0x00000001, 0x00000001, regs_within_CHIP_TOP_HW_STAT},
    {"R52_PLL_CFG"                          , 0x00000010, 0x00000001, 0x00000002, regs_within_CHIP_TOP_R52_PLL_CFG},
    {"M33_PLL_CFG"                          , 0x00000012, 0x00000001, 0x00000002, regs_within_CHIP_TOP_M33_PLL_CFG},
    {"MS_PLL_CFG"                           , 0x00000014, 0x00000001, 0x00000002, regs_within_CHIP_TOP_MS_PLL_CFG},
    {"SOURCE_PLL_CFG"                       , 0x00000016, 0x00000001, 0x00000002, regs_within_CHIP_TOP_SOURCE_PLL_CFG},
    {"QSPI_PLL_CFG"                         , 0x00000018, 0x00000001, 0x00000002, regs_within_CHIP_TOP_QSPI_PLL_CFG},
    {"SPARE_PLL_CFG"                        , 0x0000001a, 0x00000001, 0x00000002, regs_within_CHIP_TOP_SPARE_PLL_CFG},
    {"PLL_CHK"                              , 0x0000001c, 0x00000001, 0x00000007, regs_within_CHIP_TOP_PLL_CHK},
    {"PVT_SENSOR"                           , 0x00000023, 0x00000001, 0x00000003, regs_within_CHIP_TOP_PVT_SENSOR},
    {"UVOV_ANA"                             , 0x00000026, 0x00000001, 0x00000007, regs_within_CHIP_TOP_UVOV_ANA},
    {"UVOV_DIG"                             , 0x0000002d, 0x00000001, 0x00000017, regs_within_CHIP_TOP_UVOV_DIG},
    {"SYNC_ETH_CFG"                         , 0x00000044, 0x00000001, 0x00000002, regs_within_CHIP_TOP_SYNC_ETH_CFG},
    {"RESET_CAUSE"                          , 0x00000046, 0x00000001, 0x0000000c, regs_within_CHIP_TOP_RESET_CAUSE},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEV10G_MAC_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_ENA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_MODE_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_MAXLEN_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_NUM_TAGS_CFG"                     , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG"                         , 0x00000004, 0x00000003, 0x00000001},
    {"MAC_ADV_CHK_CFG"                      , 0x00000007, 0x00000001, 0x00000001},
    {"MAC_LFS_CFG"                          , 0x00000008, 0x00000001, 0x00000001},
    {"MAC_LB_CFG"                           , 0x00000009, 0x00000001, 0x00000001},
    {"MAC_RX_LANE_STICKY_0"                 , 0x0000000a, 0x00000001, 0x00000001},
    {"MAC_RX_LANE_STICKY_1"                 , 0x0000000b, 0x00000001, 0x00000001},
    {"MAC_TX_MONITOR_STICKY"                , 0x0000000c, 0x00000001, 0x00000001},
    {"MAC_STICKY"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"PMAC_STICKY"                          , 0x0000000e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_DEV_STATISTICS_32BIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_SYMBOL_ERR_CNT"                    , 0x00000000, 0x00000001, 0x00000001},
    {"RX_PAUSE_CNT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"RX_UNSUP_OPCODE_CNT"                  , 0x00000002, 0x00000001, 0x00000001},
    {"RX_UC_CNT"                            , 0x00000003, 0x00000001, 0x00000001},
    {"RX_MC_CNT"                            , 0x00000004, 0x00000001, 0x00000001},
    {"RX_BC_CNT"                            , 0x00000005, 0x00000001, 0x00000001},
    {"RX_CRC_ERR_CNT"                       , 0x00000006, 0x00000001, 0x00000001},
    {"RX_UNDERSIZE_CNT"                     , 0x00000007, 0x00000001, 0x00000001},
    {"RX_FRAGMENTS_CNT"                     , 0x00000008, 0x00000001, 0x00000001},
    {"RX_IN_RANGE_LEN_ERR_CNT"              , 0x00000009, 0x00000001, 0x00000001},
    {"RX_OUT_OF_RANGE_LEN_ERR_CNT"          , 0x0000000a, 0x00000001, 0x00000001},
    {"RX_OVERSIZE_CNT"                      , 0x0000000b, 0x00000001, 0x00000001},
    {"RX_JABBERS_CNT"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"RX_SIZE64_CNT"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"RX_SIZE65TO127_CNT"                   , 0x0000000e, 0x00000001, 0x00000001},
    {"RX_SIZE128TO255_CNT"                  , 0x0000000f, 0x00000001, 0x00000001},
    {"RX_SIZE256TO511_CNT"                  , 0x00000010, 0x00000001, 0x00000001},
    {"RX_SIZE512TO1023_CNT"                 , 0x00000011, 0x00000001, 0x00000001},
    {"RX_SIZE1024TO1518_CNT"                , 0x00000012, 0x00000001, 0x00000001},
    {"RX_SIZE1519TOMAX_CNT"                 , 0x00000013, 0x00000001, 0x00000001},
    {"RX_IPG_SHRINK_CNT"                    , 0x00000014, 0x00000001, 0x00000001},
    {"TX_PAUSE_CNT"                         , 0x00000015, 0x00000001, 0x00000001},
    {"TX_UC_CNT"                            , 0x00000016, 0x00000001, 0x00000001},
    {"TX_MC_CNT"                            , 0x00000017, 0x00000001, 0x00000001},
    {"TX_BC_CNT"                            , 0x00000018, 0x00000001, 0x00000001},
    {"TX_SIZE64_CNT"                        , 0x00000019, 0x00000001, 0x00000001},
    {"TX_SIZE65TO127_CNT"                   , 0x0000001a, 0x00000001, 0x00000001},
    {"TX_SIZE128TO255_CNT"                  , 0x0000001b, 0x00000001, 0x00000001},
    {"TX_SIZE256TO511_CNT"                  , 0x0000001c, 0x00000001, 0x00000001},
    {"TX_SIZE512TO1023_CNT"                 , 0x0000001d, 0x00000001, 0x00000001},
    {"TX_SIZE1024TO1518_CNT"                , 0x0000001e, 0x00000001, 0x00000001},
    {"TX_SIZE1519TOMAX_CNT"                 , 0x0000001f, 0x00000001, 0x00000001},
    {"RX_ALIGNMENT_LOST_CNT"                , 0x00000020, 0x00000001, 0x00000001},
    {"RX_TAGGED_FRMS_CNT"                   , 0x00000021, 0x00000001, 0x00000001},
    {"RX_UNTAGGED_FRMS_CNT"                 , 0x00000022, 0x00000001, 0x00000001},
    {"TX_TAGGED_FRMS_CNT"                   , 0x00000023, 0x00000001, 0x00000001},
    {"TX_UNTAGGED_FRMS_CNT"                 , 0x00000024, 0x00000001, 0x00000001},
    {"PMAC_RX_SYMBOL_ERR_CNT"               , 0x00000025, 0x00000001, 0x00000001},
    {"PMAC_RX_PAUSE_CNT"                    , 0x00000026, 0x00000001, 0x00000001},
    {"PMAC_RX_UNSUP_OPCODE_CNT"             , 0x00000027, 0x00000001, 0x00000001},
    {"PMAC_RX_UC_CNT"                       , 0x00000028, 0x00000001, 0x00000001},
    {"PMAC_RX_MC_CNT"                       , 0x00000029, 0x00000001, 0x00000001},
    {"PMAC_RX_BC_CNT"                       , 0x0000002a, 0x00000001, 0x00000001},
    {"PMAC_RX_CRC_ERR_CNT"                  , 0x0000002b, 0x00000001, 0x00000001},
    {"PMAC_RX_UNDERSIZE_CNT"                , 0x0000002c, 0x00000001, 0x00000001},
    {"PMAC_RX_FRAGMENTS_CNT"                , 0x0000002d, 0x00000001, 0x00000001},
    {"PMAC_RX_IN_RANGE_LEN_ERR_CNT"         , 0x0000002e, 0x00000001, 0x00000001},
    {"PMAC_RX_OUT_OF_RANGE_LEN_ERR_CNT"     , 0x0000002f, 0x00000001, 0x00000001},
    {"PMAC_RX_OVERSIZE_CNT"                 , 0x00000030, 0x00000001, 0x00000001},
    {"PMAC_RX_JABBERS_CNT"                  , 0x00000031, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE64_CNT"                   , 0x00000032, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE65TO127_CNT"              , 0x00000033, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE128TO255_CNT"             , 0x00000034, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE256TO511_CNT"             , 0x00000035, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE512TO1023_CNT"            , 0x00000036, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1024TO1518_CNT"           , 0x00000037, 0x00000001, 0x00000001},
    {"PMAC_RX_SIZE1519TOMAX_CNT"            , 0x00000038, 0x00000001, 0x00000001},
    {"PMAC_TX_PAUSE_CNT"                    , 0x00000039, 0x00000001, 0x00000001},
    {"PMAC_TX_UC_CNT"                       , 0x0000003a, 0x00000001, 0x00000001},
    {"PMAC_TX_MC_CNT"                       , 0x0000003b, 0x00000001, 0x00000001},
    {"PMAC_TX_BC_CNT"                       , 0x0000003c, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE64_CNT"                   , 0x0000003d, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE65TO127_CNT"              , 0x0000003e, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE128TO255_CNT"             , 0x0000003f, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE256TO511_CNT"             , 0x00000040, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE512TO1023_CNT"            , 0x00000041, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1024TO1518_CNT"           , 0x00000042, 0x00000001, 0x00000001},
    {"PMAC_TX_SIZE1519TOMAX_CNT"            , 0x00000043, 0x00000001, 0x00000001},
    {"PMAC_RX_ALIGNMENT_LOST_CNT"           , 0x00000044, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_ERR_CNT"               , 0x00000045, 0x00000001, 0x00000001},
    {"MM_RX_SMD_ERR_CNT"                    , 0x00000046, 0x00000001, 0x00000001},
    {"MM_RX_ASSEMBLY_OK_CNT"                , 0x00000047, 0x00000001, 0x00000001},
    {"MM_RX_MERGE_FRAG_CNT"                 , 0x00000048, 0x00000001, 0x00000001},
    {"MM_TX_PFRAGMENT_CNT"                  , 0x00000049, 0x00000001, 0x00000001},
    {"RX_HIH_CKSM_ERR_CNT"                  , 0x0000004a, 0x00000001, 0x00000001},
    {"RX_XGMII_PROT_ERR_CNT"                , 0x0000004b, 0x00000001, 0x00000001},
    {"PMAC_RX_HIH_CKSM_ERR_CNT"             , 0x0000004c, 0x00000001, 0x00000001},
    {"PMAC_RX_XGMII_PROT_ERR_CNT"           , 0x0000004d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_DEV_STATISTICS_40BIT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_IN_BYTES_CNT"                      , 0x00000000, 0x00000001, 0x00000001},
    {"RX_IN_BYTES_MSB_CNT"                  , 0x00000001, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_CNT"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RX_OK_BYTES_MSB_CNT"                  , 0x00000003, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_CNT"                     , 0x00000004, 0x00000001, 0x00000001},
    {"RX_BAD_BYTES_MSB_CNT"                 , 0x00000005, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_CNT"                     , 0x00000006, 0x00000001, 0x00000001},
    {"TX_OUT_BYTES_MSB_CNT"                 , 0x00000007, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_CNT"                      , 0x00000008, 0x00000001, 0x00000001},
    {"TX_OK_BYTES_MSB_CNT"                  , 0x00000009, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_CNT"                 , 0x0000000a, 0x00000001, 0x00000001},
    {"PMAC_RX_OK_BYTES_MSB_CNT"             , 0x0000000b, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_CNT"                , 0x0000000c, 0x00000001, 0x00000001},
    {"PMAC_RX_BAD_BYTES_MSB_CNT"            , 0x0000000d, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_CNT"                 , 0x0000000e, 0x00000001, 0x00000001},
    {"PMAC_TX_OK_BYTES_MSB_CNT"             , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_DEV_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV_RST_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"DEV_PORT_PROTECT"                     , 0x00000001, 0x00000001, 0x00000001},
    {"DEV_LB_CFG"                           , 0x00000002, 0x00000001, 0x00000001},
    {"USXGMII_TX_RADAPT_CFG"                , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_MISC_CFG"                         , 0x00000004, 0x00000001, 0x00000001},
    {"PTP_STAMPER_CFG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"DEV_STICKY"                           , 0x00000006, 0x00000001, 0x00000001},
    {"INTR"                                 , 0x00000007, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000008, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x00000009, 0x00000001, 0x00000001},
    {"DEV_RX_STATUS"                        , 0x0000000a, 0x00000001, 0x00000001},
    {"EEE_CFG"                              , 0x0000000b, 0x00000001, 0x00000001},
    {"PFC_PAUSE_MODE_CTRL"                  , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_PCS25G_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS25G_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"PCS25G_SD_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PCS25G_STATUS"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_CFG"                     , 0x00000003, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_STATUS"                  , 0x00000004, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_CERR_CNT"                , 0x00000005, 0x00000001, 0x00000001},
    {"PCS25G_FEC74_NCERR_CNT"               , 0x00000006, 0x00000001, 0x00000001},
    {"PCS25G_RSFEC_CFG"                     , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_MM_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ENABLE_CONFIG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VERIF_CONFIG"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_MM_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MM_STATUS"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_USXGMII_ANEG_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_ANEG_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_ANEG_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {"USXGMII_PCS_SD_CFG"                   , 0x00000002, 0x00000001, 0x00000001},
    {"USXGMII_PCS_STATUS"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_PTP_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_RXDLY_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TXDLY_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_EVENTS"                           , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_TX_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"DEV_PFRAME_CFG"                       , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV10G_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PHAD_ERR_STAT"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEV10G[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MAC_CFG_STATUS"                       , 0x00000000, 0x00000001, 0x0000000f, regs_within_DEV10G_MAC_CFG_STATUS},
    {"DEV_STATISTICS_32BIT"                 , 0x0000000f, 0x00000001, 0x0000004e, regs_within_DEV10G_DEV_STATISTICS_32BIT},
    {"DEV_STATISTICS_40BIT"                 , 0x0000005d, 0x00000001, 0x00000010, regs_within_DEV10G_DEV_STATISTICS_40BIT},
    {"DEV_CFG_STATUS"                       , 0x0000006d, 0x00000001, 0x0000000d, regs_within_DEV10G_DEV_CFG_STATUS},
    {"BUSPARITY"                            , 0x0000007a, 0x00000001, 0x00000001, regs_within_DEV10G_BUSPARITY},
    {"PCS25G_CFG_STATUS"                    , 0x0000007b, 0x00000001, 0x00000008, regs_within_DEV10G_PCS25G_CFG_STATUS},
    {"MM_CONFIG"                            , 0x00000083, 0x00000001, 0x00000002, regs_within_DEV10G_MM_CONFIG},
    {"MM_STATISTICS"                        , 0x00000085, 0x00000001, 0x00000001, regs_within_DEV10G_MM_STATISTICS},
    {"USXGMII_ANEG_CFG_STATUS"              , 0x00000086, 0x00000001, 0x00000004, regs_within_DEV10G_USXGMII_ANEG_CFG_STATUS},
    {"PTP_CFG_STATUS"                       , 0x0000008a, 0x00000001, 0x00000006, regs_within_DEV10G_PTP_CFG_STATUS},
    {"PHASE_DETECTOR_CTRL"                  , 0x00000090, 0x00000002, 0x00000003, regs_within_DEV10G_PHASE_DETECTOR_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEV1G_DEV_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV_RST_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"DEV_STICKY"                           , 0x00000001, 0x00000001, 0x00000001},
    {"DEV_DBG_CFG"                          , 0x00000002, 0x00000001, 0x00000001},
    {"DEV_PORT_PROTECT"                     , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_LB_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"USXGMII_TX_RADAPT_CFG"                , 0x00000005, 0x00000001, 0x00000001},
    {"USXGMII_GMII_XGMII_MAP_CFG"           , 0x00000006, 0x00000001, 0x00000001},
    {"USXGMII_RX_RADAPT_CFG"                , 0x00000007, 0x00000001, 0x00000001},
    {"EEE_CFG"                              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_USXGMII_ANEG_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_ANEG_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_ANEG_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {"USXGMII_PCS_SD_CFG"                   , 0x00000002, 0x00000001, 0x00000001},
    {"USXGMII_PCS_STATUS"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_MAC_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_ENA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_MODE_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_MAXLEN_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG2"                        , 0x00000004, 0x00000001, 0x00000001},
    {"MAC_ADV_CHK_CFG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"MAC_IFG_CFG"                          , 0x00000006, 0x00000001, 0x00000001},
    {"MAC_HDX_CFG"                          , 0x00000007, 0x00000001, 0x00000001},
    {"MAC_STICKY"                           , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS1G_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS1G_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PCS1G_MODE_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {"PCS1G_SD_CFG"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_CFG"                       , 0x00000003, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_NP_CFG"                    , 0x00000004, 0x00000001, 0x00000001},
    {"PCS1G_LB_CFG"                         , 0x00000005, 0x00000001, 0x00000001},
    {"PCS1G_DBG_CFG"                        , 0x00000006, 0x00000001, 0x00000001},
    {"PCS1G_CDET_CFG"                       , 0x00000007, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_STATUS"                    , 0x00000008, 0x00000001, 0x00000001},
    {"PCS1G_ANEG_NP_STATUS"                 , 0x00000009, 0x00000001, 0x00000001},
    {"PCS1G_LINK_STATUS"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"PCS1G_LINK_DOWN_CNT"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"PCS1G_STICKY"                         , 0x0000000c, 0x00000001, 0x00000001},
    {"PCS1G_DEBUG_STATUS"                   , 0x0000000d, 0x00000001, 0x00000001},
    {"PCS1G_LPI_CFG"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"PCS1G_LPI_WAKE_ERROR_CNT"             , 0x0000000f, 0x00000001, 0x00000001},
    {"PCS1G_LPI_STATUS"                     , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS1G_TSTPAT_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS1G_TSTPAT_MODE_CFG"                , 0x00000000, 0x00000001, 0x00000001},
    {"PCS1G_TSTPAT_STATUS"                  , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS_FX100_CONFIGURATION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_FX100_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PCS_FX100_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_FX100_STATUS"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PTP_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_RXDLY_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TXDLY_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_EVENTS"                           , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_TX_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"DEV_PFRAME_CFG"                       , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PHAD_ERR_STAT"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_MM_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ENABLE_CONFIG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VERIF_CONFIG"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_MM_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MM_STATUS"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_DEV2G5_INTR_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV2G5_INTR_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {"DEV2G5_INTR"                          , 0x00000001, 0x00000001, 0x00000001},
    {"DEV2G5_INTR_IDENT"                    , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEV1G_DEV2G5U_INTR_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INTR"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000001, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEV1G[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEV_CFG_STATUS"                       , 0x00000000, 0x00000001, 0x00000009, regs_within_DEV1G_DEV_CFG_STATUS},
    {"BUSPARITY"                            , 0x00000009, 0x00000001, 0x00000001, regs_within_DEV1G_BUSPARITY},
    {"USXGMII_ANEG_CFG_STATUS"              , 0x0000000a, 0x00000001, 0x00000004, regs_within_DEV1G_USXGMII_ANEG_CFG_STATUS},
    {"MAC_CFG_STATUS"                       , 0x0000000e, 0x00000001, 0x00000009, regs_within_DEV1G_MAC_CFG_STATUS},
    {"PCS1G_CFG_STATUS"                     , 0x00000017, 0x00000001, 0x00000011, regs_within_DEV1G_PCS1G_CFG_STATUS},
    {"PCS1G_TSTPAT_CFG_STATUS"              , 0x00000028, 0x00000001, 0x00000002, regs_within_DEV1G_PCS1G_TSTPAT_CFG_STATUS},
    {"PCS_FX100_CONFIGURATION"              , 0x0000002a, 0x00000001, 0x00000001, regs_within_DEV1G_PCS_FX100_CONFIGURATION},
    {"PCS_FX100_STATUS"                     , 0x0000002b, 0x00000001, 0x00000001, regs_within_DEV1G_PCS_FX100_STATUS},
    {"PTP_CFG_STATUS"                       , 0x0000002c, 0x00000001, 0x00000006, regs_within_DEV1G_PTP_CFG_STATUS},
    {"PHASE_DETECTOR_CTRL"                  , 0x00000032, 0x00000002, 0x00000003, regs_within_DEV1G_PHASE_DETECTOR_CTRL},
    {"MM_CONFIG"                            , 0x00000038, 0x00000001, 0x00000002, regs_within_DEV1G_MM_CONFIG},
    {"MM_STATISTICS"                        , 0x0000003a, 0x00000001, 0x00000001, regs_within_DEV1G_MM_STATISTICS},
    {"DEV2G5_INTR_CFG_STATUS"               , 0x0000003b, 0x00000001, 0x00000003, regs_within_DEV1G_DEV2G5_INTR_CFG_STATUS},
    {"DEV2G5U_INTR_CFG_STATUS"              , 0x0000003e, 0x00000001, 0x00000003, regs_within_DEV1G_DEV2G5U_INTR_CFG_STATUS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_CHIP_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHIP_ID"                              , 0x00000000, 0x00000001, 0x00000001},
    {"GPR"                                  , 0x00000002, 0x00000001, 0x00000001},
    {"SOFT_RST"                             , 0x00000003, 0x00000001, 0x00000001},
    {"HW_SGPIO_TO_SD_MAP_CFG"               , 0x00000005, 0x00000012, 0x00000001},
    {"HW_SGPIO_TO_SERDES_SD_MAP_CFG"        , 0x00000017, 0x00000002, 0x00000001},
    {"BUILDID"                              , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SI_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IF_CTRL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"IF_CFGSTAT"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SW_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SW_INTR"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_VCORE_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VA_CTRL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"VA_ADDR"                              , 0x00000001, 0x00000001, 0x00000001},
    {"VA_DATA"                              , 0x00000002, 0x00000001, 0x00000001},
    {"VA_DATA_INCR"                         , 0x00000003, 0x00000001, 0x00000001},
    {"VA_DATA_INERT"                        , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_MIIM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MII_STATUS"                           , 0x00000000, 0x00000001, 0x00000001},
    {"MII_CFG_7226"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MII_CMD"                              , 0x00000002, 0x00000001, 0x00000001},
    {"MII_DATA"                             , 0x00000003, 0x00000001, 0x00000001},
    {"MII_CFG"                              , 0x00000004, 0x00000001, 0x00000001},
    {"MII_SCAN_0"                           , 0x00000005, 0x00000001, 0x00000001},
    {"MII_SCAN_1"                           , 0x00000006, 0x00000001, 0x00000001},
    {"MII_SCAN_LAST_RSLTS"                  , 0x00000007, 0x00000001, 0x00000001},
    {"MII_SCAN_LAST_RSLTS_VLD"              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_MIIM_READ_SCAN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MII_SCAN_RSLTS_STICKY"                , 0x00000000, 0x00000007, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_SIO_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SIO_INPUT_DATA"                       , 0x00000000, 0x00000004, 0x00000001},
    {"SIO_CFG"                              , 0x00000004, 0x00000001, 0x00000001},
    {"SIO_CLOCK"                            , 0x00000005, 0x00000001, 0x00000001},
    {"SIO_PORT_CFG"                         , 0x00000006, 0x00000020, 0x00000001},
    {"SIO_PORT_ENA"                         , 0x00000026, 0x00000001, 0x00000001},
    {"SIO_PWM_CFG"                          , 0x00000027, 0x00000003, 0x00000001},
    {"SIO_INTR_POL"                         , 0x0000002a, 0x00000004, 0x00000001},
    {"SIO_INTR_RAW"                         , 0x0000002e, 0x00000004, 0x00000001},
    {"SIO_INTR_TRIGGER0"                    , 0x00000032, 0x00000004, 0x00000001},
    {"SIO_INTR_TRIGGER1"                    , 0x00000036, 0x00000004, 0x00000001},
    {"SIO_INTR"                             , 0x0000003a, 0x00000004, 0x00000001},
    {"SIO_INTR_ENA"                         , 0x0000003e, 0x00000004, 0x00000001},
    {"SIO_INTR_IDENT"                       , 0x00000042, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_VRAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VRAP_ACCESS_STAT"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_PAD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PAD_QSPI_NCS_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"PAD_QSPI_SCK_CFG"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PAD_QSPI_DATA_CFG"                    , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_GCB_TARGET_INTERRUPT_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FIFO_CTRL_STAT"                       , 0x00000000, 0x00000001, 0x00000001},
    {"TGT_INTR_CTRL"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_GCB[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CHIP_REGS"                            , 0x00000000, 0x00000001, 0x00000019, regs_within_DEVCPU_GCB_CHIP_REGS},
    {"SI_REGS"                              , 0x00000019, 0x00000001, 0x00000002, regs_within_DEVCPU_GCB_SI_REGS},
#ifndef VTSS_RELEASE
    {"SW_REGS"                              , 0x0000001b, 0x00000001, 0x00000001, regs_within_DEVCPU_GCB_SW_REGS},
#endif
    {"VCORE_ACCESS"                         , 0x0000001c, 0x00000001, 0x00000005, regs_within_DEVCPU_GCB_VCORE_ACCESS},
    {"MIIM"                                 , 0x00000021, 0x00000007, 0x00000009, regs_within_DEVCPU_GCB_MIIM},
    {"MIIM_READ_SCAN"                       , 0x00000060, 0x00000001, 0x00000007, regs_within_DEVCPU_GCB_MIIM_READ_SCAN},
    {"SIO_CTRL"                             , 0x00000067, 0x00000001, 0x00000046, regs_within_DEVCPU_GCB_SIO_CTRL},
    {"MEMITGR"                              , 0x000000ad, 0x00000001, 0x00000006, regs_within_DEVCPU_GCB_MEMITGR},
    {"VRAP"                                 , 0x000000b3, 0x00000001, 0x00000001, regs_within_DEVCPU_GCB_VRAP},
    {"PAD_CFG"                              , 0x000000b4, 0x00000001, 0x00000003, regs_within_DEVCPU_GCB_PAD_CFG},
    {"TARGET_INTERRUPT_CTRL"                , 0x000000b7, 0x00000001, 0x00000002, regs_within_DEVCPU_GCB_TARGET_INTERRUPT_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_ORG_DEVCPU_ORG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IF_CTRL"                              , 0x00000000, 0x00000001, 0x00000001},
    {"IF_CFGSTAT"                           , 0x00000001, 0x00000001, 0x00000001},
    {"ORG_CFG"                              , 0x00000002, 0x00000001, 0x00000001},
    {"ERR_CNTS"                             , 0x00000003, 0x00000001, 0x00000001},
    {"TIMEOUT_CFG"                          , 0x00000004, 0x00000001, 0x00000001},
    {"GPR"                                  , 0x00000005, 0x00000001, 0x00000001},
    {"MAILBOX_SET"                          , 0x00000006, 0x00000001, 0x00000001},
    {"MAILBOX_CLR"                          , 0x00000007, 0x00000001, 0x00000001},
    {"MAILBOX"                              , 0x00000008, 0x00000001, 0x00000001},
    {"SEMA_CFG"                             , 0x00000009, 0x00000001, 0x00000001},
    {"SEMA"                                 , 0x0000000a, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_ORG[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEVCPU_ORG"                           , 0x00000000, 0x00000001, 0x00000012, regs_within_DEVCPU_ORG_DEVCPU_ORG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PTP_PTP_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_PIN_INTR"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_PIN_INTR_ENA"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_INTR_IDENT"                       , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_DOM_CFG"                          , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PTP_PTP_TOD_DOMAINS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CLK_PER_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"PTP_CUR_NSEC"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_CUR_NSEC_FRAC"                    , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_CUR_SEC_LSB"                      , 0x00000004, 0x00000001, 0x00000001},
    {"PTP_CUR_SEC_MSB"                      , 0x00000005, 0x00000001, 0x00000001},
    {"NTP_CUR_NSEC"                         , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PTP_PTP_PINS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_PIN_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_TOD_SEC_MSB"                      , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TOD_SEC_LSB"                      , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_TOD_NSEC"                         , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_TOD_NSEC_FRAC"                    , 0x00000004, 0x00000001, 0x00000001},
    {"NTP_NSEC"                             , 0x00000005, 0x00000001, 0x00000001},
    {"PIN_WF_HIGH_PERIOD"                   , 0x00000006, 0x00000001, 0x00000001},
    {"PIN_WF_LOW_PERIOD"                    , 0x00000007, 0x00000001, 0x00000001},
    {"PIN_IOBOUNCH_DELAY"                   , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PTP_PTP_TS_FIFO[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_TWOSTEP_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_TWOSTEP_STAMP_NSEC"               , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TWOSTEP_STAMP_SUBNS"              , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_WRP"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PTP_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PHAD_ERR_STAT"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PTP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PTP_CFG"                              , 0x00000080, 0x00000001, 0x00000004, regs_within_PTP_PTP_CFG},
    {"PTP_TOD_DOMAINS"                      , 0x00000084, 0x00000003, 0x00000007, regs_within_PTP_PTP_TOD_DOMAINS},
    {"PTP_PINS"                             , 0x00000000, 0x00000008, 0x00000010, regs_within_PTP_PTP_PINS},
    {"PTP_TS_FIFO"                          , 0x00000099, 0x00000001, 0x00000004, regs_within_PTP_PTP_TS_FIFO},
    {"PHASE_DETECTOR_CTRL"                  , 0x0000009d, 0x00000008, 0x00000003, regs_within_PTP_PHASE_DETECTOR_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_QS_XTR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XTR_GRP_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"XTR_RD"                               , 0x00000002, 0x00000002, 0x00000001},
    {"XTR_FRM_PRUNING"                      , 0x00000004, 0x00000002, 0x00000001},
    {"XTR_FLUSH"                            , 0x00000006, 0x00000001, 0x00000001},
    {"XTR_DATA_PRESENT"                     , 0x00000007, 0x00000001, 0x00000001},
    {"XTR_CFG"                              , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVCPU_QS_INJ[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INJ_GRP_CFG"                          , 0x00000000, 0x00000002, 0x00000001},
    {"INJ_WR"                               , 0x00000002, 0x00000002, 0x00000001},
    {"INJ_CTRL"                             , 0x00000004, 0x00000002, 0x00000001},
    {"INJ_STATUS"                           , 0x00000006, 0x00000001, 0x00000001},
    {"INJ_ERR"                              , 0x00000007, 0x00000002, 0x00000001},
    {"VTSS_DBG"                             , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVCPU_QS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"XTR"                                  , 0x00000000, 0x00000001, 0x00000009, regs_within_DEVCPU_QS_XTR},
    {"INJ"                                  , 0x00000009, 0x00000001, 0x0000000a, regs_within_DEVCPU_QS_INJ},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_DEV_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DEV_RST_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"DEV_STICKY"                           , 0x00000001, 0x00000001, 0x00000001},
    {"DEV_DBG_CFG"                          , 0x00000002, 0x00000001, 0x00000001},
    {"DEV_PORT_PROTECT"                     , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_LB_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"EEE_CFG"                              , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_MAC_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_ENA_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_MODE_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_MAXLEN_CFG"                       , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_TAGS_CFG2"                        , 0x00000004, 0x00000001, 0x00000001},
    {"MAC_ADV_CHK_CFG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"MAC_IFG_CFG"                          , 0x00000006, 0x00000001, 0x00000001},
    {"MAC_HDX_CFG"                          , 0x00000007, 0x00000001, 0x00000001},
    {"MAC_STICKY"                           , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_PTP_CFG_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_RXDLY_CFG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PTP_TXDLY_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PTP_EVENTS"                           , 0x00000003, 0x00000001, 0x00000001},
    {"DEV_TX_CFG"                           , 0x00000004, 0x00000001, 0x00000001},
    {"DEV_PFRAME_CFG"                       , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_PHASE_DETECTOR_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHAD_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PHAD_CYC_STAT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PHAD_ERR_STAT"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_MM_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ENABLE_CONFIG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VERIF_CONFIG"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DEVGMII_MM_STATISTICS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MM_STATUS"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DEVGMII[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DEV_CFG_STATUS"                       , 0x00000000, 0x00000001, 0x00000006, regs_within_DEVGMII_DEV_CFG_STATUS},
    {"BUSPARITY"                            , 0x00000006, 0x00000001, 0x00000001, regs_within_DEVGMII_BUSPARITY},
    {"MAC_CFG_STATUS"                       , 0x00000007, 0x00000001, 0x00000009, regs_within_DEVGMII_MAC_CFG_STATUS},
    {"PTP_CFG_STATUS"                       , 0x00000010, 0x00000001, 0x00000006, regs_within_DEVGMII_PTP_CFG_STATUS},
    {"PHASE_DETECTOR_CTRL"                  , 0x00000016, 0x00000002, 0x00000003, regs_within_DEVGMII_PHASE_DETECTOR_CTRL},
    {"MM_CONFIG"                            , 0x0000001c, 0x00000001, 0x00000002, regs_within_DEVGMII_MM_CONFIG},
    {"MM_STATISTICS"                        , 0x0000001e, 0x00000001, 0x00000001, regs_within_DEVGMII_MM_STATISTICS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DSM_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUF_CFG"                              , 0x00000000, 0x00000014, 0x00000001},
    {"RATE_CTRL"                            , 0x00000043, 0x00000014, 0x00000001},
    {"IPG_SHRINK_CFG"                       , 0x00000086, 0x00000014, 0x00000001},
    {"CLR_BUF"                              , 0x000000c9, 0x00000002, 0x00000001},
    {"SCH_STOP_WM_CFG"                      , 0x000000ce, 0x00000014, 0x00000001},
    {"TX_START_WM_CFG"                      , 0x00000111, 0x00000014, 0x00000001},
    {"DEV_TX_STOP_WM_CFG"                   , 0x00000154, 0x00000014, 0x00000001},
    {"RX_PAUSE_CFG"                         , 0x00000197, 0x00000014, 0x00000001},
    {"ETH_FC_CFG"                           , 0x000001da, 0x00000014, 0x00000001},
    {"ETH_PFC_CFG"                          , 0x0000021d, 0x00000014, 0x00000001},
    {"MAC_CFG"                              , 0x00000260, 0x00000014, 0x00000001},
    {"MAC_ADDR_BASE_HIGH_CFG"               , 0x000002a3, 0x00000012, 0x00000001},
    {"MAC_ADDR_BASE_LOW_CFG"                , 0x000002e4, 0x00000012, 0x00000001},
    {"DBG_CTRL"                             , 0x00000325, 0x00000001, 0x00000001},
    {"TAXI_CAL_CFG"                         , 0x00000326, 0x00000003, 0x00000001},
    {"PREEMPT_CFG"                          , 0x0000032f, 0x00000014, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AGED_FRMS"                            , 0x00000000, 0x00000029, 0x00000001},
    {"CELL_BUS_STICKY"                      , 0x00000087, 0x00000001, 0x00000001},
    {"BUF_OFLW_STICKY"                      , 0x00000088, 0x00000002, 0x00000001},
    {"BUF_UFLW_STICKY"                      , 0x0000008d, 0x00000002, 0x00000001},
    {"PRE_CNT_OFLW_STICKY"                  , 0x00000092, 0x00000001, 0x00000001},
    {"BUF_MAX_FILL"                         , 0x00000093, 0x00000029, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_RATE_LIMIT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TX_RATE_LIMIT_MODE"                   , 0x00000000, 0x00000014, 0x00000001},
    {"TX_IPG_STRETCH_RATIO_CFG"             , 0x00000043, 0x00000014, 0x00000001},
    {"TX_FRAME_RATE_START_CFG"              , 0x00000086, 0x00000014, 0x00000001},
    {"TX_RATE_LIMIT_HDR_CFG"                , 0x000000c9, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_RATE_LIMIT_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TX_RATE_LIMIT_STICKY"                 , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_DSM_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DSM[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"RAM_CTRL"                             , 0x00000000, 0x00000001, 0x00000001, regs_within_DSM_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000001, 0x00000001, 0x00000004, regs_within_DSM_COREMEM},
#endif
    {"CFG"                                  , 0x00000005, 0x00000001, 0x00000372, regs_within_DSM_CFG},
    {"STATUS"                               , 0x00000377, 0x00000001, 0x0000011a, regs_within_DSM_STATUS},
    {"RATE_LIMIT_CFG"                       , 0x00000491, 0x00000001, 0x000000ca, regs_within_DSM_RATE_LIMIT_CFG},
    {"RATE_LIMIT_STATUS"                    , 0x0000055b, 0x00000001, 0x00000003, regs_within_DSM_RATE_LIMIT_STATUS},
    {"BUSPARITY"                            , 0x0000055e, 0x00000001, 0x00000001, regs_within_DSM_BUSPARITY},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_EACL_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OPTIONS"                              , 0x00000000, 0x00000001, 0x00000001},
    {"TPID_CFG"                             , 0x00000001, 0x00000003, 0x00000001},
    {"ETAG_CFG"                             , 0x00000004, 0x00000001, 0x00000001},
    {"RTAG_CFG"                             , 0x00000005, 0x00000001, 0x00000001},
    {"ES2_CTRL"                             , 0x00000006, 0x00000001, 0x00000001},
    {"DP_MAP"                               , 0x00000007, 0x00000001, 0x00000001},
    {"GCPU_CFG"                             , 0x00000008, 0x00000008, 0x00000001},
    {"RLEG_CFG_0"                           , 0x00000010, 0x00000001, 0x00000001},
    {"RLEG_CFG_1"                           , 0x00000011, 0x00000001, 0x00000001},
    {"VCAP_ES2_FRAGMENT_CFG"                , 0x00000012, 0x00000001, 0x00000001},
    {"VCAP_ES2_RNG_CTRL"                    , 0x00000013, 0x00000010, 0x00000001},
    {"VCAP_ES2_RNG_VALUE_CFG"               , 0x00000023, 0x00000010, 0x00000001},
    {"INTR"                                 , 0x00000033, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000034, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x00000035, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_INTERFACE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IF_MAP_TBL"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_ES2_KEY_SELECT_PROFILE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ES2_KEY_SEL"                     , 0x00000000, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_CNT_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ES2_CNT"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_POL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POL_EACL_RATE_CFG"                    , 0x00000000, 0x00000020, 0x00000001},
    {"POL_EACL_THRES_CFG"                   , 0x00000040, 0x00000020, 0x00000001},
    {"POL_EACL_CTRL"                        , 0x00000080, 0x00000020, 0x00000001},
    {"POL_EACL_CFG"                         , 0x000000c0, 0x00000001, 0x00000001},
    {"POL_UPD_INT_CFG"                      , 0x000000c1, 0x00000001, 0x00000001},
    {"POL_EACL_STICKY"                      , 0x000000c2, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_ES2_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SEC_LOOKUP_STICKY"                    , 0x00000000, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_DBG_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DBG_STICKY"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_FIRST_MEMBER"                    , 0x00000000, 0x00000001, 0x00000001},
    {"FRER_EGR_PORT"                        , 0x00000001, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CFG_COMPOUND[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_CFG_COMPOUND"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CFG_MEMBER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_CFG_MEMBER"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_STA_COMPOUND[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_STA_COMPOUND"                    , 0x00000000, 0x00000001, 0x00000001},
    {"FRER_HST_COMPOUND"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_STA_MEMBER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRER_STA_MEMBER"                      , 0x00000000, 0x00000001, 0x00000001},
    {"FRER_HST_MEMBER"                      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CNT_COMPOUND[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_COMPOUND_RESETS"                  , 0x00000000, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_TAGLESS"                 , 0x00000001, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_PASSED"                  , 0x00000002, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_DISCARDED"               , 0x00000003, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_OUTOFORDER"              , 0x00000004, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_ROGUE"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CNT_COMPOUND_LOST"                    , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_FRER_CNT_MEMBER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT_MEMBER_RESETS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CNT_MEMBER_TAGLESS"                   , 0x00000001, 0x00000001, 0x00000001},
    {"CNT_MEMBER_PASSED"                    , 0x00000002, 0x00000001, 0x00000001},
    {"CNT_MEMBER_DISCARDED"                 , 0x00000003, 0x00000001, 0x00000001},
    {"CNT_MEMBER_OUTOFORDER"                , 0x00000004, 0x00000001, 0x00000001},
    {"CNT_MEMBER_ROGUE"                     , 0x00000005, 0x00000001, 0x00000001},
    {"CNT_MEMBER_LOST"                      , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_STAT_GLOBAL_CFG_EACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GLOBAL_CNT_FRM_TYPE_CFG"              , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_CFG"                      , 0x00000002, 0x00000002, 0x00000001},
    {"STAT_GLOBAL_EVENT_MASK"               , 0x00000004, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_STAT_CNT_CFG_EACL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_LSB_CNT"                         , 0x00000000, 0x00000002, 0x00000001},
    {"STAT_MSB_CNT"                         , 0x00000002, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_EACL_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_EACL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00000c40, 0x00000001, 0x00000036, regs_within_EACL_COMMON},
    {"INTERFACE_MAP"                        , 0x00000800, 0x000001f8, 0x00000001, regs_within_EACL_INTERFACE_MAP},
    {"ES2_KEY_SELECT_PROFILE"               , 0x00000b80, 0x0000002c, 0x00000002, regs_within_EACL_ES2_KEY_SELECT_PROFILE},
    {"CNT_TBL"                              , 0x00000400, 0x00000200, 0x00000001, regs_within_EACL_CNT_TBL},
    {"POL_CFG"                              , 0x00000c76, 0x00000001, 0x000000c3, regs_within_EACL_POL_CFG},
    {"ES2_STICKY"                           , 0x000009fc, 0x00000001, 0x00000002, regs_within_EACL_ES2_STICKY},
#ifndef VTSS_RELEASE
    {"DBG_STICKY"                           , 0x000009fe, 0x00000001, 0x00000001, regs_within_EACL_DBG_STICKY},
#endif
    {"FRER_MAP"                             , 0x00000000, 0x00000100, 0x00000004, regs_within_EACL_FRER_MAP},
    {"FRER_CFG"                             , 0x000009ff, 0x00000001, 0x00000001, regs_within_EACL_FRER_CFG},
    {"FRER_CFG_COMPOUND"                    , 0x00000be0, 0x00000020, 0x00000001, regs_within_EACL_FRER_CFG_COMPOUND},
    {"FRER_CFG_MEMBER"                      , 0x00000c00, 0x00000040, 0x00000001, regs_within_EACL_FRER_CFG_MEMBER},
#ifndef VTSS_RELEASE
    {"FRER_STA_COMPOUND"                    , 0x000009f8, 0x00000001, 0x00000002, regs_within_EACL_FRER_STA_COMPOUND},
#endif
#ifndef VTSS_RELEASE
    {"FRER_STA_MEMBER"                      , 0x000009fa, 0x00000001, 0x00000002, regs_within_EACL_FRER_STA_MEMBER},
#endif
    {"FRER_CNT_COMPOUND"                    , 0x00000a00, 0x00000020, 0x00000008, regs_within_EACL_FRER_CNT_COMPOUND},
    {"FRER_CNT_MEMBER"                      , 0x00000600, 0x00000040, 0x00000008, regs_within_EACL_FRER_CNT_MEMBER},
    {"STAT_GLOBAL_CFG_EACL"                 , 0x00000bd8, 0x00000001, 0x00000006, regs_within_EACL_STAT_GLOBAL_CFG_EACL},
    {"STAT_CNT_CFG_EACL"                    , 0x00000b00, 0x00000020, 0x00000004, regs_within_EACL_STAT_CNT_CFG_EACL},
    {"RAM_CTRL"                             , 0x00000bde, 0x00000001, 0x00000001, regs_within_EACL_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000d39, 0x00000001, 0x00000004, regs_within_EACL_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HALL_IP_PHY_PCS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_CONTROL_REGISTER"                 , 0x000008f3, 0x00000001, 0x00000001},
    {"PCS_STATUS_REGISTER"                  , 0x000008f4, 0x00000001, 0x00000001},
    {"PCS_DIAGNOSTIC_1_REGISTER"            , 0x000008f5, 0x00000001, 0x00000001},
    {"PCS_DIAGNOSTIC_2_REGISTER"            , 0x000008f6, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HALL_IP_PHY_PMA_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PMA_EXTENDED_ABILITY_REGISTER"        , 0x00000012, 0x00000001, 0x00000001},
    {"PMA_PMD_CONTROL_REGISTER"             , 0x00000834, 0x00000001, 0x00000001},
    {"PMA_CONTROL_REGISTER"                 , 0x000008f9, 0x00000001, 0x00000001},
    {"PMA_STATUS_REGISTER"                  , 0x000008fa, 0x00000001, 0x00000001},
    {"TEST_MODE_CONTROL_REGISTER"           , 0x000008fb, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HALL_IP_PHY_VENDOR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SFTR"                                 , 0x0000000e, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_CONTROL1"             , 0x00000010, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_STATUS_1"             , 0x00000018, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_STATUS_2"             , 0x00000019, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_STATUS_3"             , 0x0000001a, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_MASK_1"               , 0x0000001c, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_IMASK2"               , 0x0000001d, 0x00000001, 0x00000001},
    {"COUNTER_EN"                           , 0x00000020, 0x00000001, 0x00000001},
    {"RBCOUNTU"                             , 0x00000022, 0x00000001, 0x00000001},
    {"RBCOUNTL"                             , 0x00000023, 0x00000001, 0x00000001},
    {"TOCOUNTU"                             , 0x00000024, 0x00000001, 0x00000001},
    {"TOCOUNTL"                             , 0x00000025, 0x00000001, 0x00000001},
    {"BNCOUNTU"                             , 0x00000026, 0x00000001, 0x00000001},
    {"BNCOUNTL"                             , 0x00000027, 0x00000001, 0x00000001},
    {"MULTIPLE_NODE_ID_0"                   , 0x00000030, 0x00000001, 0x00000001},
    {"MULTIPLE_NODE_ID_1"                   , 0x00000031, 0x00000001, 0x00000001},
    {"MULTIPLE_NODE_ID_2"                   , 0x00000032, 0x00000001, 0x00000001},
    {"MULTIPLE_NODE_ID_3"                   , 0x00000033, 0x00000001, 0x00000001},
    {"RS_CONTROL_0"                         , 0x00000034, 0x00000001, 0x00000001},
    {"RS_CONTROL_1"                         , 0x00000035, 0x00000001, 0x00000001},
    {"RS_STATUS"                            , 0x00000036, 0x00000001, 0x00000001},
    {"RS_PLCA_CONTROL_FSM_STATUS"           , 0x00000037, 0x00000001, 0x00000001},
    {"RX_OVERWRITE_CTRL"                    , 0x00000038, 0x00000001, 0x00000001},
    {"RS_PLCA_DATA_FSM_STATUS"              , 0x00000039, 0x00000001, 0x00000001},
    {"SCR_DESCR_EN"                         , 0x0000003a, 0x00000001, 0x00000001},
    {"SOFTRESET"                            , 0x0000003b, 0x00000001, 0x00000001},
    {"PTP_DET_EN"                           , 0x00000040, 0x00000001, 0x00000001},
    {"PTP_PATTERN_HI_TX"                    , 0x00000041, 0x00000001, 0x00000001},
    {"PTP_PATTERN_LO_TX"                    , 0x00000042, 0x00000001, 0x00000001},
    {"PTP_MASK_HI_TX"                       , 0x00000043, 0x00000001, 0x00000001},
    {"PTP_MASK_LO_TX"                       , 0x00000044, 0x00000001, 0x00000001},
    {"PTP_LOCATION_TX"                      , 0x00000045, 0x00000001, 0x00000001},
    {"PTP_DA_ADDR_HI_TX"                    , 0x00000046, 0x00000001, 0x00000001},
    {"PTP_DA_ADDR_M_TX"                     , 0x00000047, 0x00000001, 0x00000001},
    {"PTP_DA_ADDR_LO_TX"                    , 0x00000048, 0x00000001, 0x00000001},
    {"PTP_TIMESTAMP_TX"                     , 0x00000049, 0x00000001, 0x00000001},
    {"PTP_DET_EN_RX"                        , 0x00000050, 0x00000001, 0x00000001},
    {"PTP_PATTERN_HI_RX"                    , 0x00000051, 0x00000001, 0x00000001},
    {"PTP_PATTERN_LO_RX"                    , 0x00000052, 0x00000001, 0x00000001},
    {"PTP_MASK_HI_RX"                       , 0x00000053, 0x00000001, 0x00000001},
    {"PTP_MASK_LO_RX"                       , 0x00000054, 0x00000001, 0x00000001},
    {"PTP_LOCATION_RX"                      , 0x00000055, 0x00000001, 0x00000001},
    {"PTP_DA_ADDR_HI_RX"                    , 0x00000056, 0x00000001, 0x00000001},
    {"PTP_DA_ADDR_M_RX"                     , 0x00000057, 0x00000001, 0x00000001},
    {"PTP_DA_ADDR_LO_RX"                    , 0x00000058, 0x00000001, 0x00000001},
    {"PTP_TIMESTAMP_RX"                     , 0x00000059, 0x00000001, 0x00000001},
    {"CBS_STOP_THRESHOLD_HI"                , 0x00000060, 0x00000001, 0x00000001},
    {"CBS_STOP_THRESHOLD_LO"                , 0x00000061, 0x00000001, 0x00000001},
    {"CBS_START_THRESHOLD_HI"               , 0x00000062, 0x00000001, 0x00000001},
    {"CBS_START_THRESHOLD_LO"               , 0x00000063, 0x00000001, 0x00000001},
    {"CBS_INC_DEC_BYTES"                    , 0x00000064, 0x00000001, 0x00000001},
    {"CBS_TOP_LIMIT_HI"                     , 0x00000065, 0x00000001, 0x00000001},
    {"CBS_TOP_LIMIT_LO"                     , 0x00000066, 0x00000001, 0x00000001},
    {"CBS_BOTTOM_LIMIT_HI"                  , 0x00000067, 0x00000001, 0x00000001},
    {"CBS_BOTTOM_LIMIT_LO"                  , 0x00000068, 0x00000001, 0x00000001},
    {"CBS_CNT_HI"                           , 0x00000069, 0x00000001, 0x00000001},
    {"CBS_CNT_LO"                           , 0x0000006a, 0x00000001, 0x00000001},
    {"CBS_CONTROL"                          , 0x0000006b, 0x00000001, 0x00000001},
    {"ACPT_CONTROL_REG"                     , 0x00000070, 0x00000001, 0x00000001},
    {"ACP_TIMES_REG"                        , 0x00000071, 0x00000001, 0x00000001},
    {"ACT_TIMES_REG"                        , 0x00000072, 0x00000001, 0x00000001},
    {"ACMA_EN_REG"                          , 0x00000074, 0x00000001, 0x00000001},
    {"PATTERN_GEN_CTRL"                     , 0x00000078, 0x00000001, 0x00000001},
    {"PTRN_FRAME_SIZE"                      , 0x00000079, 0x00000001, 0x00000001},
    {"PATTERN_CHK_CTRL"                     , 0x0000007a, 0x00000001, 0x00000001},
    {"PTRN_ERR_CNT"                         , 0x0000007b, 0x00000001, 0x00000001},
    {"PTRN_CHK_SYNC"                        , 0x0000007c, 0x00000001, 0x00000001},
    {"FUNC_BIST_CTRL"                       , 0x0000007d, 0x00000001, 0x00000001},
    {"SIGNAL_DETECTOR0"                     , 0x00000080, 0x00000001, 0x00000001},
    {"SIGNAL_DETECTOR1"                     , 0x00000081, 0x00000001, 0x00000001},
    {"COL_DET_CTRL0"                        , 0x00000082, 0x00000001, 0x00000001},
    {"COL_DET_STATS0"                       , 0x00000083, 0x00000001, 0x00000001},
    {"FRAME_ENCODER_CONTROL_0"              , 0x0000008e, 0x00000001, 0x00000001},
    {"FRAME_ENCODER_CONTROL_1"              , 0x0000008f, 0x00000001, 0x00000001},
    {"FRAME_ENCODER_CONTROL_2"              , 0x00000090, 0x00000001, 0x00000001},
    {"FRAME_DECODER_CONTROL_0"              , 0x00000091, 0x00000001, 0x00000001},
    {"FRAME_DECODER_CONTROL_1"              , 0x00000092, 0x00000001, 0x00000001},
    {"FRAME_DECODER_CONTROL_2"              , 0x00000093, 0x00000001, 0x00000001},
    {"FRAME_DECODER_CONTROL_3"              , 0x00000094, 0x00000001, 0x00000001},
    {"SPARE0"                               , 0x000000e0, 0x00000001, 0x00000001},
    {"SPARE1"                               , 0x000000e1, 0x00000001, 0x00000001},
    {"TOGGLE_DETECT_CONTROL"                , 0x000000e4, 0x00000001, 0x00000001},
    {"DCDR_CONTROL_0"                       , 0x000000e8, 0x00000001, 0x00000001},
    {"DCDR_CONTROL_1"                       , 0x000000e9, 0x00000001, 0x00000001},
    {"DCDR_CONTROL_2"                       , 0x000000ea, 0x00000001, 0x00000001},
    {"DCDR_CONTROL_3"                       , 0x000000eb, 0x00000001, 0x00000001},
    {"DME_DECODER_CONTROL"                  , 0x000000f0, 0x00000001, 0x00000001},
    {"DME_DECODER_CONTROL_2"                , 0x000000f1, 0x00000001, 0x00000001},
    {"_4B5B_DECODER_CONTROL_0"              , 0x000000f2, 0x00000001, 0x00000001},
    {"_4B5B_DECODER_CONTROL_1"              , 0x000000f3, 0x00000001, 0x00000001},
    {"_4B5B_DECODER_CONTROL_2"              , 0x000000f4, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_0"               , 0x000000f6, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_1"               , 0x000000f7, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_2"               , 0x000000f8, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_3"               , 0x000000f9, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_4"               , 0x000000fa, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_5"               , 0x000000fb, 0x00000001, 0x00000001},
    {"MATCH_FILTER_CONTROL_6"               , 0x000000fc, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_0"         , 0x00000100, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_1"         , 0x00000101, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_2"         , 0x00000102, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_3"         , 0x00000103, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_4"         , 0x00000104, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_5"         , 0x00000105, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_6"         , 0x00000106, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_7"         , 0x00000107, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_8"         , 0x00000108, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_9"         , 0x00000109, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_10"        , 0x0000010a, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_CONTROL_11"        , 0x0000010b, 0x00000001, 0x00000001},
    {"MF_SIGNAL_DETECTOR_STATUS"            , 0x0000010c, 0x00000001, 0x00000001},
    {"RS_CONTROL_3"                         , 0x0000010d, 0x00000001, 0x00000001},
    {"MF_DIAGNOSIS_CONTROL"                 , 0x0000010e, 0x00000001, 0x00000001},
    {"DEBUG_BEACON_AND_PACKET"              , 0x00000110, 0x00000001, 0x00000001},
    {"WUP_TOLERANCE_DEBUG"                  , 0x00000111, 0x00000001, 0x00000001},
    {"VENDOR_SPECIFIC_DEBUG_CONTROL_REGISTER", 0x000001ff, 0x00000001, 0x00000001},
    {"PLCA_VER_REGISTER"                    , 0x0000ca00, 0x00000001, 0x00000001},
    {"PLCA_CONTROL_0_REGISTER"              , 0x0000ca01, 0x00000001, 0x00000001},
    {"PLCA_CONTROL_1_REGISTER"              , 0x0000ca02, 0x00000001, 0x00000001},
    {"PLCA_STATUS_REGISTER"                 , 0x0000ca03, 0x00000001, 0x00000001},
    {"PLCA_TO_TIMER_REGISTER"               , 0x0000ca04, 0x00000001, 0x00000001},
    {"PLCA_BURST_MODE_REGISTER"             , 0x0000ca05, 0x00000001, 0x00000001},
    {"PLCA_DIAG"                            , 0x0000ca06, 0x00000001, 0x00000001},
    {"ADFCAP"                               , 0x0000cc00, 0x00000001, 0x00000001},
    {"HDD"                                  , 0x0000cc01, 0x00000001, 0x00000001},
    {"DCQ_TOID"                             , 0x0000cc02, 0x00000001, 0x00000001},
    {"DCQ_SQI"                              , 0x0000cc03, 0x00000001, 0x00000001},
    {"DCQ_SQI_PLUS"                         , 0x0000cc04, 0x00000001, 0x00000001},
    {"OASQI_JITTER_CONTROL0"                , 0x0000cd1c, 0x00000001, 0x00000001},
    {"OASQI_JITTER_CONTROL1"                , 0x0000cd1d, 0x00000001, 0x00000001},
    {"OASQI_JITTER_CONTROL2"                , 0x0000cd1e, 0x00000001, 0x00000001},
    {"OASQI_JITTER_CONTROL3"                , 0x0000cd1f, 0x00000001, 0x00000001},
    {"OASQI_JITTER_CONTROL4"                , 0x0000cd20, 0x00000001, 0x00000001},
    {"OASQI_JITTER_CONTROL5"                , 0x0000cd21, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS0"                 , 0x0000cd22, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS1"                 , 0x0000cd23, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS2"                 , 0x0000cd24, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS3"                 , 0x0000cd25, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS4"                 , 0x0000cd26, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS5"                 , 0x0000cd27, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS6"                 , 0x0000cd28, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS7"                 , 0x0000cd29, 0x00000001, 0x00000001},
    {"OASQI_JITTER_STATUS8"                 , 0x0000cd2a, 0x00000001, 0x00000001},
    {"OASQI_JITTER_INT_CONTROL"             , 0x0000cd2b, 0x00000001, 0x00000001},
    {"OASQI_JITTER_INT_STATUS"              , 0x0000cd2c, 0x00000001, 0x00000001},
    {"CABLE_DIAG_TX_CONTROL"                , 0x0000cd30, 0x00000001, 0x00000001},
    {"CABLE_DIAG_TX_STATUS"                 , 0x0000cd31, 0x00000001, 0x00000001},
    {"CABLE_DIAG_SAMPLE_CONTROL"            , 0x0000cd32, 0x00000001, 0x00000001},
    {"CABLE_DIAG_SAMPLE_STATUS"             , 0x0000cd33, 0x00000001, 0x00000001},
    {"CABLE_DIAG_SAMPLE_RESULT_0"           , 0x0000cd34, 0x00000001, 0x00000001},
    {"CABLE_DIAG_SAMPLE_RESULT_1"           , 0x0000cd35, 0x00000001, 0x00000001},
    {"CABLE_DIAG_SAMPLE_RESULT_2"           , 0x0000cd36, 0x00000001, 0x00000001},
    {"CABLE_DIAG_SAMPLE_RESULT_3"           , 0x0000cd37, 0x00000001, 0x00000001},
    {"TD_CTRL"                              , 0x0000ce00, 0x00000001, 0x00000001},
    {"TD_STAT"                              , 0x0000ce01, 0x00000001, 0x00000001},
    {"TD_DIST_RES_LOW"                      , 0x0000ce02, 0x00000001, 0x00000001},
    {"TD_DIST_RES_HIGH"                     , 0x0000ce03, 0x00000001, 0x00000001},
    {"TD_DLY_RES_LOW"                       , 0x0000ce04, 0x00000001, 0x00000001},
    {"TD_DLY_RES_HIGH"                      , 0x0000ce05, 0x00000001, 0x00000001},
    {"TD_MNDLY_RES_LOW"                     , 0x0000ce06, 0x00000001, 0x00000001},
    {"TD_MNDLY_RES_HIGH"                    , 0x0000ce07, 0x00000001, 0x00000001},
    {"TD_MNDLY_DUR"                         , 0x0000ce08, 0x00000001, 0x00000001},
    {"TD_VENDOR_CTRL_STS"                   , 0x0000ce10, 0x00000001, 0x00000001},
    {"TD_VENDOR_DEBUG"                      , 0x0000ce11, 0x00000001, 0x00000001},
    {"WS_STATUS"                            , 0x0000d000, 0x00000001, 0x00000001},
    {"WS_CTRL"                              , 0x0000d001, 0x00000001, 0x00000001},
    {"PHY_CONTROLLER_SLEEP_WAKE_CSR_REGISTER", 0x0000d100, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HALL_IP_STDR_PHY_CLAUSE22[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CONTROL_0"                            , 0x00000000, 0x00000001, 0x00000001},
    {"STATUS_0"                             , 0x00000001, 0x00000001, 0x00000001},
    {"PHY_ID_REGISTER0"                     , 0x00000002, 0x00000001, 0x00000001},
    {"PHY_ID_REGISTER1"                     , 0x00000003, 0x00000001, 0x00000001},
    {"MMD_ACCESS_CONTROL_REGISTER"          , 0x0000000d, 0x00000001, 0x00000001},
    {"MMD_ACCESS_ADDRESS_DATA_REGISTER"     , 0x0000000e, 0x00000001, 0x00000001},
    {"CONTROLLER_ID_REGISTER"               , 0x00000010, 0x00000001, 0x00000001},
    {"CONTROLLER_VERSION_REGISTER"          , 0x00000011, 0x00000001, 0x00000001},
    {"PHY_CONTROLLER_CONFIGURATION_0_REGISTER", 0x00000012, 0x00000001, 0x00000001},
    {"PHY_CONTROLLER_CONTROL_REGISTER"      , 0x00000013, 0x00000001, 0x00000001},
    {"PHY_CONTROLLER_STATUS_REGISTER"       , 0x00000014, 0x00000001, 0x00000001},
    {"PHY_LINK_STATUS_CONTROL_REGISTER"     , 0x00000015, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HALL_IP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PHY_PCS"                              , 0x00000000, 0x00000001, 0x00010000, regs_within_HALL_IP_PHY_PCS},
    {"PHY_PMA_PMD"                          , 0x00010000, 0x00000001, 0x00010000, regs_within_HALL_IP_PHY_PMA_PMD},
    {"PHY_VENDOR"                           , 0x00020000, 0x00000001, 0x00010000, regs_within_HALL_IP_PHY_VENDOR},
    {"STDR_PHY_CLAUSE22"                    , 0x00030000, 0x00000001, 0x00000020, regs_within_HALL_IP_STDR_PHY_CLAUSE22},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_L0_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_L0_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_L1_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_L1_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CIR_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"EIR_CFG"                              , 0x00000001, 0x00000001, 0x00000001},
    {"SE_CFG"                               , 0x00000002, 0x00000001, 0x00000001},
    {"SE_CONNECT"                           , 0x00000003, 0x00000001, 0x00000001},
    {"SE_DLB_SENSE"                         , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CIR_STATE"                            , 0x00000000, 0x00000001, 0x00000001},
    {"EIR_STATE"                            , 0x00000001, 0x00000001, 0x00000001},
    {"SE_STATE"                             , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_QSHP_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSHP_CIR_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"QSHP_CFG"                             , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_QSHP_ALLOC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSHP_ALLOC_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"QSHP_CONNECT"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_QSHP_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSHP_CIR_STATE"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_INP_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INP_STATE"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_DWRR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DWRR_ENTRY"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_MISC_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"HSCH_MISC_PORT_CFG"                   , 0x00000001, 0x00000017, 0x00000001},
    {"HSCH_CFG_CFG"                         , 0x00000047, 0x00000001, 0x00000001},
    {"PFC_CFG"                              , 0x00000048, 0x00000012, 0x00000001},
    {"HSCH_LARGE_ENA"                       , 0x00000089, 0x00000005, 0x00000001},
    {"EVENTS_CORE"                          , 0x0000009d, 0x00000001, 0x00000001},
    {"HSCH_UPDATE_STAT"                     , 0x0000009e, 0x00000001, 0x00000001},
    {"HSCH_FORCE_CTRL"                      , 0x000000a1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_HSCH_LEAK_LISTS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HSCH_TIMER_CFG"                       , 0x00000000, 0x00000004, 0x00000001},
    {"HSCH_LEAK_CFG"                        , 0x00000004, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EQ_STAT"                              , 0x00000000, 0x00000001, 0x00000001},
    {"FLUSH_CTRL"                           , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_MODE"                            , 0x00000002, 0x00000017, 0x00000001},
    {"OUTB_SHARE_ENA"                       , 0x00000048, 0x00000005, 0x00000001},
    {"OUTB_CPU_SHARE_ENA"                   , 0x0000004d, 0x00000001, 0x00000001},
    {"CB_SHAPER"                            , 0x0000004e, 0x00000017, 0x00000001},
    {"FRD_ADVANCED_MODE"                    , 0x00000094, 0x00000017, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_MMGT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MMGT"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"MMGT_FAST"                            , 0x00000001, 0x00000001, 0x00000001},
    {"RESET_CFG"                            , 0x00000002, 0x00000001, 0x00000001},
    {"PMEM_SIZE"                            , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_FRD_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRD_STAT_A"                           , 0x00000000, 0x00000029, 0x00000001},
    {"FRD_STAT_B"                           , 0x00000029, 0x00000029, 0x00000001},
    {"FRD_CFG"                              , 0x00000052, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSCH_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HSCH[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"HSCH_L0_CFG"                          , 0x00002c00, 0x000002a0, 0x00000001, regs_within_HSCH_HSCH_L0_CFG},
    {"HSCH_L1_CFG"                          , 0x00001580, 0x00000017, 0x00000001, regs_within_HSCH_HSCH_L1_CFG},
    {"HSCH_CFG"                             , 0x00000000, 0x000002a0, 0x00000008, regs_within_HSCH_HSCH_CFG},
    {"HSCH_STATUS"                          , 0x00002000, 0x000002a0, 0x00000004, regs_within_HSCH_HSCH_STATUS},
    {"QSHP_CFG"                             , 0x00001500, 0x00000018, 0x00000002, regs_within_HSCH_QSHP_CFG},
    {"QSHP_ALLOC_CFG"                       , 0x00001800, 0x000002a0, 0x00000002, regs_within_HSCH_QSHP_ALLOC_CFG},
    {"QSHP_STATUS"                          , 0x00001540, 0x00000018, 0x00000001, regs_within_HSCH_QSHP_STATUS},
    {"HSCH_INP_STATE"                       , 0x00001530, 0x00000001, 0x00000001, regs_within_HSCH_HSCH_INP_STATE},
    {"HSCH_DWRR"                            , 0x00001560, 0x00000018, 0x00000001, regs_within_HSCH_HSCH_DWRR},
    {"HSCH_MISC"                            , 0x00001597, 0x00000001, 0x000000a2, regs_within_HSCH_HSCH_MISC},
    {"HSCH_LEAK_LISTS"                      , 0x00001639, 0x00000004, 0x00000008, regs_within_HSCH_HSCH_LEAK_LISTS},
    {"SYSTEM"                               , 0x00001659, 0x00000001, 0x000000da, regs_within_HSCH_SYSTEM},
    {"MMGT"                                 , 0x00001531, 0x00000001, 0x00000004, regs_within_HSCH_MMGT},
    {"FRD_COMMON"                           , 0x00001733, 0x00000001, 0x00000053, regs_within_HSCH_FRD_COMMON},
    {"BUSPARITY"                            , 0x00001535, 0x00000001, 0x00000001, regs_within_HSCH_BUSPARITY},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_GPIO_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GPIO_CFG"                             , 0x00000000, 0x00000024, 0x00000001},
    {"HSIO_ALT"                             , 0x00000024, 0x00000003, 0x00000001},
    {"HSIO_ALT1"                            , 0x00000027, 0x00000003, 0x00000001},
    {"GPIO_OUT"                             , 0x0000002a, 0x00000001, 0x00000001},
    {"GPIO_OUT1"                            , 0x0000002b, 0x00000001, 0x00000001},
    {"GPIO_IN"                              , 0x0000002c, 0x00000001, 0x00000001},
    {"GPIO_IN1"                             , 0x0000002d, 0x00000001, 0x00000001},
    {"GPIO_OE"                              , 0x0000002e, 0x00000001, 0x00000001},
    {"GPIO_OE1"                             , 0x0000002f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_GMII_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GMII_CFG"                             , 0x00000000, 0x00000012, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_PHY_PREDICT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHY_PREDICT_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {"PHY_R_DBG"                            , 0x00000001, 0x00000001, 0x00000001},
    {"PHY_T_DBG"                            , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_RGMII_DLL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TX"                                   , 0x00000000, 0x00000001, 0x00000001},
    {"TX_OVERRIDE"                          , 0x00000001, 0x00000001, 0x00000001},
    {"RX"                                   , 0x00000002, 0x00000001, 0x00000001},
    {"RX_OVERRIDE"                          , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_CLK_MON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TC10_CLK_MON_CTRL"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_HALL_IP_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"HALL_IP_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"HALL_IP_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_PHY_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHY_RESET_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PHY_DISABLE"                          , 0x00000001, 0x00000001, 0x00000001},
    {"PHY_PT_MODE"                          , 0x00000002, 0x00000001, 0x00000001},
    {"PHY_STRAP_CFG"                        , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_PHY_MISC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHY_RESCAL_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_HSIO_WRAP_PHY_DEVID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E1000_DEV_ID"                         , 0x00000000, 0x00000001, 0x00000001},
    {"E100_DEV_ID"                          , 0x00000001, 0x00000001, 0x00000001},
    {"HALL_DEV_ID"                          , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HSIO_WRAP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"GPIO_CFG"                             , 0x00000000, 0x00000001, 0x00000030, regs_within_HSIO_WRAP_GPIO_CFG},
    {"GMII_CFG"                             , 0x00000030, 0x00000001, 0x00000012, regs_within_HSIO_WRAP_GMII_CFG},
    {"PHY_PREDICT_CFG"                      , 0x00000042, 0x00000006, 0x00000003, regs_within_HSIO_WRAP_PHY_PREDICT_CFG},
    {"RGMII_DLL"                            , 0x00000054, 0x00000003, 0x00000004, regs_within_HSIO_WRAP_RGMII_DLL},
    {"CLK_MON"                              , 0x00000060, 0x00000001, 0x00000001, regs_within_HSIO_WRAP_CLK_MON},
    {"HALL_IP_CFG"                          , 0x00000061, 0x00000008, 0x00000002, regs_within_HSIO_WRAP_HALL_IP_CFG},
    {"PHY_CFG"                              , 0x00000071, 0x00000006, 0x00000004, regs_within_HSIO_WRAP_PHY_CFG},
    {"PHY_MISC_CFG"                         , 0x00000089, 0x00000001, 0x00000001, regs_within_HSIO_WRAP_PHY_MISC_CFG},
    {"PHY_DEVID"                            , 0x0000008a, 0x00000001, 0x00000003, regs_within_HSIO_WRAP_PHY_DEVID},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_LRN_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COMMON_ACCESS_CTRL"                   , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_0"                     , 0x00000001, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_1"                     , 0x00000002, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_2"                     , 0x00000003, 0x00000001, 0x00000001},
    {"MAC_ACCESS_CFG_3"                     , 0x00000004, 0x00000001, 0x00000001},
    {"SCAN_NEXT_CFG"                        , 0x00000005, 0x00000001, 0x00000001},
    {"SCAN_NEXT_CFG_1"                      , 0x00000006, 0x00000001, 0x00000001},
    {"SCAN_LAST_ROW_CFG"                    , 0x00000007, 0x00000001, 0x00000001},
    {"SCAN_NEXT_CNT"                        , 0x00000008, 0x00000001, 0x00000001},
    {"AUTOAGE_CFG"                          , 0x00000009, 0x00000004, 0x00000001},
    {"AUTOAGE_CFG_1"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"AUTOAGE_CFG_2"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"AUTO_LRN_CFG"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"AUTO_LRN_STAT_0"                      , 0x00000010, 0x00000001, 0x00000001},
    {"AUTO_LRN_STAT_1"                      , 0x00000011, 0x00000001, 0x00000001},
    {"EVENT_STICKY"                         , 0x00000012, 0x00000001, 0x00000001},
    {"LATEST_POS_STATUS"                    , 0x00000013, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_LRN[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00000000, 0x00000001, 0x00000014, regs_within_LRN_COMMON},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_MS_EBUF_MXBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"MISC_ERR"                             , 0x00000001, 0x00000001, 0x00000001},
    {"MACSEC_ENA"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_NUM_TO_CHIDS"                    , 0x00000003, 0x00000012, 0x00000001},
    {"FRMS_IN_FLIGHT"                       , 0x00000015, 0x00000001, 0x00000001},
    {"FRMS_IN_FLIGHT_RST"                   , 0x00000016, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_EBUF_MIBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIBS_CH_FIFO_CFG"                     , 0x00000000, 0x0000000f, 0x00000001},
    {"MIBS_PORT_CFG"                        , 0x0000000f, 0x00000012, 0x00000001},
    {"MIBS_ERR"                             , 0x00000021, 0x00000001, 0x00000001},
    {"MIBS_CH_FIFO_FULL"                    , 0x00000022, 0x00000001, 0x00000001},
    {"MIBS_MISC"                            , 0x00000024, 0x00000001, 0x00000001},
    {"MIBS_CH_FLUSH"                        , 0x00000025, 0x00000001, 0x00000001},
    {"MIBSIN_DMAC_47_16"                    , 0x00000026, 0x00000001, 0x00000001},
    {"MIBSIN_DMAC_15_0"                     , 0x00000027, 0x00000001, 0x00000001},
    {"MIBSOUT_DMAC_47_16"                   , 0x00000028, 0x00000001, 0x00000001},
    {"MIBSOUT_DMAC_15_0"                    , 0x00000029, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_EBUF_MOBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MOBS_CH_FIFO_CFG"                     , 0x00000000, 0x0000000f, 0x00000001},
    {"MOBS_ERR"                             , 0x0000000f, 0x00000001, 0x00000001},
    {"MOBS_CH_FIFO_FULL"                    , 0x00000010, 0x00000001, 0x00000001},
    {"MOBS_MISC"                            , 0x00000012, 0x00000001, 0x00000001},
    {"MOBS_CH_MISC"                         , 0x00000013, 0x0000000f, 0x00000001},
    {"MOBS_CH_FLUSH"                        , 0x00000022, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_MS_EBUF[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MXBS"                                 , 0x00000000, 0x00000001, 0x00000017, regs_within_MS_EBUF_MXBS},
    {"MIBS"                                 , 0x00000017, 0x00000001, 0x0000002a, regs_within_MS_EBUF_MIBS},
    {"MOBS"                                 , 0x00000041, 0x00000001, 0x00000023, regs_within_MS_EBUF_MOBS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_TRANSFORM_RECORDS_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XFORM_REC0_W0"                        , 0x00000000, 0x00000001, 0x00000001},
    {"XFORM_REC0_W1"                        , 0x00000001, 0x00000001, 0x00000001},
    {"XFORM_REC0_W2"                        , 0x00000002, 0x00000001, 0x00000001},
    {"XFORM_REC0_W3"                        , 0x00000003, 0x00000001, 0x00000001},
    {"XFORM_REC0_W4"                        , 0x00000004, 0x00000001, 0x00000001},
    {"XFORM_REC0_W5"                        , 0x00000005, 0x00000001, 0x00000001},
    {"XFORM_REC0_W6"                        , 0x00000006, 0x00000001, 0x00000001},
    {"XFORM_REC0_W7"                        , 0x00000007, 0x00000001, 0x00000001},
    {"XFORM_REC0_W8"                        , 0x00000008, 0x00000001, 0x00000001},
    {"XFORM_REC0_W9"                        , 0x00000009, 0x00000001, 0x00000001},
    {"XFORM_REC0_W10"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"XFORM_REC0_W11"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"XFORM_REC0_W12"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"XFORM_REC0_W13"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"XFORM_REC0_W14"                       , 0x0000000e, 0x00000001, 0x00000001},
    {"XFORM_REC0_W15"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"XFORM_REC0_W16"                       , 0x00000010, 0x00000001, 0x00000001},
    {"XFORM_REC0_W17"                       , 0x00000011, 0x00000001, 0x00000001},
    {"XFORM_REC0_W18"                       , 0x00000012, 0x00000001, 0x00000001},
    {"XFORM_REC0_W19"                       , 0x00000013, 0x00000001, 0x00000001},
    {"XFORM_REC0_W20"                       , 0x00000014, 0x00000001, 0x00000001},
    {"XFORM_REC0_W21"                       , 0x00000015, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SAM_SC_SA_MAP_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_SC_SA_MAP1_0"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_FLOW_CONTROL_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_FLOW_CTRL1_0"                     , 0x00000000, 0x00000001, 0x00000001},
    {"SAM_FLOW_CTRL2_0"                     , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_CLASSIFIER_CONTROL_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_IN_FLIGHT"                        , 0x00000021, 0x00000001, 0x00000001},
    {"CRYPT_AUTH_CTRL"                      , 0x00000022, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_EXP_SUMMARY_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_EXP_SUMMARY1"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_CLASSIFIER_DEBUG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DBG_PARSED_DA_LO"                     , 0x00000000, 0x00000001, 0x00000001},
    {"DBG_PARSED_DA_HI"                     , 0x00000001, 0x00000001, 0x00000001},
    {"DBG_PARSED_SA_LO"                     , 0x00000002, 0x00000001, 0x00000001},
    {"DBG_PARSED_SA_HI"                     , 0x00000003, 0x00000001, 0x00000001},
    {"SECTAG_DEBUG"                         , 0x00000008, 0x00000001, 0x00000001},
    {"DBG_SA_UPDATE"                        , 0x00000009, 0x00000001, 0x00000001},
    {"CRYPTO_ATOK_DEBUG_0"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"CRYPTO_ATOK_DEBUG_1"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_0"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_1"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_2"                  , 0x0000000e, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_3"                  , 0x0000000f, 0x00000001, 0x00000001},
    {"SC_SA_DEBUG1"                         , 0x00000014, 0x00000001, 0x00000001},
    {"PARSER_IN_DEBUG"                      , 0x00000015, 0x00000001, 0x00000001},
    {"DBG_DROP_CTRL"                        , 0x00000016, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_EIP66_CHANNEL_REGISTERS_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP66_CTRL_CH0"                       , 0x00000000, 0x00000001, 0x00000001},
    {"EIP66_STAT_CH0"                       , 0x00000001, 0x00000001, 0x00000001},
    {"EIP66_SEQ_NUM_THRESHOLD_CH0"          , 0x00000002, 0x00000001, 0x00000001},
    {"EIP66_SEQ_NUM_THRESHOLD64_LO_CH0"     , 0x00000003, 0x00000001, 0x00000001},
    {"EIP66_SEQ_NUM_THRESHOLD64_HI_CH0"     , 0x00000004, 0x00000001, 0x00000001},
    {"EIP66_CTX_BLK_UPDATE_CH0"             , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_EIP66_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP66_AIC_POL_CTRL"                   , 0x00000000, 0x00000001, 0x00000001},
    {"EIP66_AIC_TYPE_CTRL"                  , 0x00000001, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLE_CTRL"                , 0x00000002, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLE_SET"                 , 0x00000003, 0x00000001, 0x00000001},
    {"EIP66_AIC_ACK"                        , 0x00000004, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLE_CLR"                 , 0x00000005, 0x00000001, 0x00000001},
    {"EIP66_AIC_RAW_STAT"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLED_STAT"               , 0x0000000c, 0x00000001, 0x00000001},
    {"EIP66_AIC_OPTIONS"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"EIP66_AIC_VERSION"                    , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_EIP66_GLOBAL_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP66_CTX_UPDATE_CTRL"                , 0x00000070, 0x00000001, 0x00000001},
    {"EIP66_GLOBAL_CTRL"                    , 0x00000071, 0x00000001, 0x00000001},
    {"EIP66_CLOCK_STATE"                    , 0x0000007a, 0x00000001, 0x00000001},
    {"EIP66_FORCE_CLOCK_ON"                 , 0x0000007b, 0x00000001, 0x00000001},
    {"EIP66_FORCE_CLOCK_OFF"                , 0x0000007c, 0x00000001, 0x00000001},
    {"EIP66_CONFIG"                         , 0x0000007e, 0x00000001, 0x00000001},
    {"EIP66_VERSION"                        , 0x0000007f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_COUNTERS_0_31[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_0_TRANSFORMERRPKTS_LO"           , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_0_TRANSFORMERRPKTS_HI"           , 0x00000001, 0x00000001, 0x00000001},
    {"SECY_0_OUTPKTSCTRL_LO"                , 0x00000002, 0x00000001, 0x00000001},
    {"SECY_0_OUTPKTSCTRL_HI"                , 0x00000003, 0x00000001, 0x00000001},
    {"SECY_0_OUTPKTSUNTAGGED_LO"            , 0x00000004, 0x00000001, 0x00000001},
    {"SECY_0_OUTPKTSUNTAGGED_HI"            , 0x00000005, 0x00000001, 0x00000001},
    {"SECY_0_OUTPKTSSANOTINUSE_LO"          , 0x00000006, 0x00000001, 0x00000001},
    {"SECY_0_OUTPKTSSANOTINUSE_HI"          , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"SECY_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"SECY_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SECY_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_COUNTERS_0_63[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_0_OUTOCTETSENCRYPTEDPROTECTED_LO"  , 0x00000000, 0x00000001, 0x00000001},
    {"SA_0_OUTOCTETSENCRYPTEDPROTECTED_HI"  , 0x00000001, 0x00000001, 0x00000001},
    {"SA_0_OUTPKTSENCRYPTEDPROTECTED_LO"    , 0x00000002, 0x00000001, 0x00000001},
    {"SA_0_OUTPKTSENCRYPTEDPROTECTED_HI"    , 0x00000003, 0x00000001, 0x00000001},
    {"SA_0_OUTPKTSTOOLONG_LO"               , 0x00000004, 0x00000001, 0x00000001},
    {"SA_0_OUTPKTSTOOLONG_HI"               , 0x00000005, 0x00000001, 0x00000001},
    {"SA_0_OUTPKTSSANOTINUSE_LO"            , 0x00000006, 0x00000001, 0x00000001},
    {"SA_0_OUTPKTSSANOTINUSE_HI"            , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_DEBUG1"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SA_COUNT_DEBUG4"                      , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_CONTROL"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_INCEN1"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_PACK_TIMING"                 , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_FRAME_THR_1"                 , 0x00000000, 0x00000001, 0x00000001},
    {"SA_COUNT_FRAME_THR_2"                 , 0x00000001, 0x00000001, 0x00000001},
    {"SA_COUNT_OCTET_THR_1"                 , 0x00000004, 0x00000001, 0x00000001},
    {"SA_COUNT_OCTET_THR_2"                 , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_POSTED_CTRL"                 , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_OPTIONS2"                    , 0x00000001, 0x00000001, 0x00000001},
    {"SA_COUNT_OPTIONS"                     , 0x00000002, 0x00000001, 0x00000001},
    {"SA_COUNT_VERSION"                     , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_SUM_P0"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_POSTED_RES_LO_0"             , 0x00000000, 0x00000001, 0x00000001},
    {"SA_COUNT_POSTED_RES_HI_0"             , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_COUNTERS_0_31[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_0_IFOUTOCTETSUNCONTROLLED_LO"    , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTOCTETSUNCONTROLLED_HI"    , 0x00000001, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTOCTETSCONTROLLED_LO"      , 0x00000002, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTOCTETSCONTROLLED_HI"      , 0x00000003, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTUCASTPKTSUNCONTROLLED_LO" , 0x00000004, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTUCASTPKTSUNCONTROLLED_HI" , 0x00000005, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTMULTICASTPKTSUNCONTROLLED_LO", 0x00000006, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTMULTICASTPKTSUNCONTROLLED_HI", 0x00000007, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTBROADCASTPKTSUNCONTROLLED_LO", 0x00000008, 0x00000001, 0x00000001},
    {"IFC0_0_IFOUTBROADCASTPKTSUNCONTROLLED_HI", 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {"IFC0_COUNT_OCTET_THR_1"               , 0x00000004, 0x00000001, 0x00000001},
    {"IFC0_COUNT_OCTET_THR_2"               , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"IFC0_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"IFC0_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC0_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_COUNTERS_0_31[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_0_IFOUTOCTETSCOMMON_LO"          , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTOCTETSCOMMON_HI"          , 0x00000001, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTUCASTPKTSCONTROLLED_LO"   , 0x00000002, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTUCASTPKTSCONTROLLED_HI"   , 0x00000003, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTMULTICASTPKTSCONTROLLED_LO", 0x00000004, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTMULTICASTPKTSCONTROLLED_HI", 0x00000005, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTBROADCASTPKTSCONTROLLED_LO", 0x00000006, 0x00000001, 0x00000001},
    {"IFC1_0_IFOUTBROADCASTPKTSCONTROLLED_HI", 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {"IFC1_COUNT_OCTET_THR_1"               , 0x00000004, 0x00000001, 0x00000001},
    {"IFC1_COUNT_OCTET_THR_2"               , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"IFC1_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"IFC1_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_IFC1_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SA_PN_THR_SUMMARY_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_PN_THR_SUMMARY1"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_POST_PROCESSOR_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PP_STAT_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"COUNT_SECFAIL1"                       , 0x00000009, 0x00000001, 0x00000001},
    {"COUNT_SECFAIL2"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"DBG_INC_MASK_FORCE"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"CRYPTO_RSLT_DEBUG_0"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"CRYPTO_RSLT_DEBUG_1"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"CRYPTO_RSLT_DEBUG_2"                  , 0x0000000e, 0x00000001, 0x00000001},
    {"CRYPTO_DEBUG_CNTR"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"DBG_PP_DROP_ENABLE"                   , 0x00000010, 0x00000001, 0x00000001},
    {"DBG_PP_DROP_STATUS"                   , 0x00000011, 0x00000001, 0x00000001},
    {"DBG_RAM1_DERR_STATUS"                 , 0x00000012, 0x00000001, 0x00000001},
    {"DBG_RAM2_DERR_STATUS"                 , 0x00000013, 0x00000001, 0x00000001},
    {"DBG_RAM3_DERR_STATUS"                 , 0x00000014, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SP_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SP_AIC_POL_CTRL"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SP_AIC_TYPE_CTRL"                     , 0x00000001, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_CTRL"                   , 0x00000002, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_SET"                    , 0x00000003, 0x00000001, 0x00000001},
    {"SP_AIC_ACK"                           , 0x00000004, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_CLR"                    , 0x00000005, 0x00000001, 0x00000001},
    {"SP_AIC_RAW_STAT"                      , 0x0000000b, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLED_STAT"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"SP_AIC_OPTIONS"                       , 0x0000000e, 0x00000001, 0x00000001},
    {"SP_AIC_VERSION"                       , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_CHANNEL_AIC_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CH0_AIC_POL_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"CH0_AIC_TYPE_CTRL"                    , 0x00000001, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_CTRL"                  , 0x00000002, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_SET"                   , 0x00000003, 0x00000001, 0x00000001},
    {"CH0_AIC_ACK"                          , 0x00000004, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_CLR"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CH0_AIC_RAW_STAT"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLED_STAT"                 , 0x0000000c, 0x00000001, 0x00000001},
    {"CH0_AIC_OPTIONS"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"CH0_AIC_VERSION"                      , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AIC_POL_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"AIC_TYPE_CTRL"                        , 0x00000001, 0x00000001, 0x00000001},
    {"AIC_ENABLE_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"AIC_ENABLE_SET"                       , 0x00000003, 0x00000001, 0x00000001},
    {"AIC_ACK"                              , 0x00000004, 0x00000001, 0x00000001},
    {"AIC_ENABLE_CLR"                       , 0x00000005, 0x00000001, 0x00000001},
    {"AIC_RAW_STAT"                         , 0x0000000b, 0x00000001, 0x00000001},
    {"AIC_ENABLED_STAT"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"AIC_OPTIONS"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"AIC_VERSION"                          , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_INPUT_ADAPTER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_INSERT_SOP"                        , 0x00000000, 0x00000001, 0x00000001},
    {"RX_INSERT_EOP"                        , 0x00000001, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_VAL"                       , 0x00000003, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_STATE"                     , 0x00000004, 0x00000001, 0x00000001},
    {"RX_FILTER_STATE"                      , 0x00000005, 0x00000001, 0x00000001},
    {"RX_DUMMY_VPORT"                       , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_POSTED_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POST_ACC_DATA_0"                      , 0x00000000, 0x00000001, 0x00000001},
    {"POST_ACC_DATA_1"                      , 0x00000001, 0x00000001, 0x00000001},
    {"POST_ACC_DATA_2"                      , 0x00000002, 0x00000001, 0x00000001},
    {"POST_ACC_DATA_3"                      , 0x00000003, 0x00000001, 0x00000001},
    {"POST_ACC_IDX"                         , 0x0000003d, 0x00000001, 0x00000001},
    {"POST_ACC_DBG"                         , 0x0000003e, 0x00000001, 0x00000001},
    {"POST_ACC_CTRL"                        , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_CHANNEL_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHANNEL_CTRL_0"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SPARE_CONFIG_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SPARE_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_ECC_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_COUNTER_RAM0"                     , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM1"                     , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM2"                     , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM6"                     , 0x00000006, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM7"                     , 0x00000007, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM8"                     , 0x00000008, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM9"                     , 0x00000009, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM10"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM11"                    , 0x0000000b, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM12"                    , 0x0000000c, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM13"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM14"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM15"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"ECC_CORR_ENABLE"                      , 0x00000018, 0x00000001, 0x00000001},
    {"ECC_DERR_ENABLE"                      , 0x00000019, 0x00000001, 0x00000001},
    {"ECC_THR_CORR_STAT"                    , 0x0000001a, 0x00000001, 0x00000001},
    {"ECC_THR_DERR_STAT"                    , 0x0000001b, 0x00000001, 0x00000001},
    {"ECC_THRESHOLDS"                       , 0x0000001e, 0x00000001, 0x00000001},
    {"ECC_CTRL"                             , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ECPHR_SYSTEM_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP164_CONFIG3"                       , 0x00000017, 0x00000001, 0x00000001},
    {"EIP164_IN_FLIGHT_GL"                  , 0x00000018, 0x00000001, 0x00000001},
    {"EIP164_CLOCK_STATE"                   , 0x0000001a, 0x00000001, 0x00000001},
    {"EIP164_FORCE_CLOCK_ON"                , 0x0000001b, 0x00000001, 0x00000001},
    {"EIP164_FORCE_CLOCK_OFF"               , 0x0000001c, 0x00000001, 0x00000001},
    {"EIP164_CONFIG2"                       , 0x0000001d, 0x00000001, 0x00000001},
    {"EIP164_CONFIG"                        , 0x0000001e, 0x00000001, 0x00000001},
    {"EIP164_VERSION"                       , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_MS_ECPHR[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TRANSFORM_RECORDS_PAGE0"              , 0x00000000, 0x00000040, 0x00000020, regs_within_MS_ECPHR_TRANSFORM_RECORDS_PAGE0},
    {"SAM_SC_SA_MAP_PAGE0"                  , 0x00001200, 0x00000020, 0x00000002, regs_within_MS_ECPHR_SAM_SC_SA_MAP_PAGE0},
    {"FLOW_CONTROL_PAGE0"                   , 0x00001280, 0x00000020, 0x00000002, regs_within_MS_ECPHR_FLOW_CONTROL_PAGE0},
    {"CLASSIFIER_CONTROL_REGS"              , 0x00001420, 0x00000001, 0x00000060, regs_within_MS_ECPHR_CLASSIFIER_CONTROL_REGS},
    {"SA_EXP_SUMMARY_PAGE0"                 , 0x00001480, 0x00000002, 0x00000001, regs_within_MS_ECPHR_SA_EXP_SUMMARY_PAGE0},
    {"CLASSIFIER_DEBUG"                     , 0x00001500, 0x00000001, 0x00000100, regs_within_MS_ECPHR_CLASSIFIER_DEBUG},
    {"EIP66_CHANNEL_REGISTERS_PAGE0"        , 0x00001600, 0x00000010, 0x00000008, regs_within_MS_ECPHR_EIP66_CHANNEL_REGISTERS_PAGE0},
    {"EIP66_AIC_REGS"                       , 0x00001700, 0x00000001, 0x00000010, regs_within_MS_ECPHR_EIP66_AIC_REGS},
    {"EIP66_GLOBAL_REGISTERS"               , 0x00001780, 0x00000001, 0x00000080, regs_within_MS_ECPHR_EIP66_GLOBAL_REGISTERS},
    {"SECY_COUNTERS_0_31"                   , 0x00001800, 0x00000020, 0x00000020, regs_within_MS_ECPHR_SECY_COUNTERS_0_31},
    {"SECY_CNTR_DEBUG_REGS"                 , 0x00003900, 0x00000001, 0x00000004, regs_within_MS_ECPHR_SECY_CNTR_DEBUG_REGS},
    {"SECY_COUNT_CONTROL"                   , 0x00003904, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SECY_COUNT_CONTROL},
    {"SECY_CNTR_INCR_ENA"                   , 0x00003905, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SECY_CNTR_INCR_ENA},
    {"SECY_COUNT_PACK_TIMING"               , 0x00003907, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SECY_COUNT_PACK_TIMING},
    {"SECY_SUMMARY_THRESHOLDS"              , 0x00003908, 0x00000001, 0x00000006, regs_within_MS_ECPHR_SECY_SUMMARY_THRESHOLDS},
    {"SECY_COUNT_POSTED_CTRL"               , 0x0000390e, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SECY_COUNT_POSTED_CTRL},
    {"SECY_OPTIONS_VERSION"                 , 0x0000391c, 0x00000001, 0x00000004, regs_within_MS_ECPHR_SECY_OPTIONS_VERSION},
    {"SECY_BLOCK_STAT_SUM0"                 , 0x00003920, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SECY_BLOCK_STAT_SUM0},
    {"SECY_POSTED_OPERATION_COUNTERS"       , 0x00003ca0, 0x00000004, 0x00000002, regs_within_MS_ECPHR_SECY_POSTED_OPERATION_COUNTERS},
    {"SA_COUNTERS_0_63"                     , 0x00002000, 0x00000040, 0x00000020, regs_within_MS_ECPHR_SA_COUNTERS_0_63},
    {"SA_CNTR_DEBUG_REGS"                   , 0x00003800, 0x00000001, 0x00000004, regs_within_MS_ECPHR_SA_CNTR_DEBUG_REGS},
    {"SA_COUNT_CONTROL"                     , 0x00003804, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SA_COUNT_CONTROL},
    {"SA_CNTR_INCR_ENA"                     , 0x00003805, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SA_CNTR_INCR_ENA},
    {"SA_COUNT_PACK_TIMING"                 , 0x00003807, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SA_COUNT_PACK_TIMING},
    {"SA_SUMMARY_THRESHOLDS"                , 0x00003808, 0x00000001, 0x00000006, regs_within_MS_ECPHR_SA_SUMMARY_THRESHOLDS},
    {"SA_COUNT_POSTED_CTRL"                 , 0x0000380e, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SA_COUNT_POSTED_CTRL},
    {"SA_OPTIONS_VERSION"                   , 0x0000381c, 0x00000001, 0x00000004, regs_within_MS_ECPHR_SA_OPTIONS_VERSION},
    {"SA_BLOCK_STAT_SUM0"                   , 0x00003840, 0x00000002, 0x00000001, regs_within_MS_ECPHR_SA_BLOCK_STAT_SUM0},
    {"SA_POSTED_OPERATION_COUNTERS"         , 0x00003c80, 0x00000004, 0x00000002, regs_within_MS_ECPHR_SA_POSTED_OPERATION_COUNTERS},
    {"IFC0_COUNTERS_0_31"                   , 0x00003000, 0x00000020, 0x00000010, regs_within_MS_ECPHR_IFC0_COUNTERS_0_31},
    {"IFC0_CNTR_DEBUG_REGS"                 , 0x00003980, 0x00000001, 0x00000004, regs_within_MS_ECPHR_IFC0_CNTR_DEBUG_REGS},
    {"IFC0_COUNT_CONTROL"                   , 0x00003984, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC0_COUNT_CONTROL},
    {"IFC0_CNTR_INCR_ENA"                   , 0x00003985, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC0_CNTR_INCR_ENA},
    {"IFC0_COUNT_PACK_TIMING"               , 0x00003987, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC0_COUNT_PACK_TIMING},
    {"IFC0_SUMMARY_THRESHOLDS"              , 0x00003988, 0x00000001, 0x00000006, regs_within_MS_ECPHR_IFC0_SUMMARY_THRESHOLDS},
    {"IFC0_COUNT_POSTED_CTRL"               , 0x0000398e, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC0_COUNT_POSTED_CTRL},
    {"IFC0_OPTIONS_VERSION"                 , 0x0000399c, 0x00000001, 0x00000004, regs_within_MS_ECPHR_IFC0_OPTIONS_VERSION},
    {"IFC0_BLOCK_STAT_SUM0"                 , 0x000039a0, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC0_BLOCK_STAT_SUM0},
    {"IFC0_POSTED_OPERATION_COUNTERS"       , 0x00003cc0, 0x00000005, 0x00000002, regs_within_MS_ECPHR_IFC0_POSTED_OPERATION_COUNTERS},
    {"IFC1_COUNTERS_0_31"                   , 0x00003400, 0x00000020, 0x00000010, regs_within_MS_ECPHR_IFC1_COUNTERS_0_31},
    {"IFC1_CNTR_DEBUG_REGS"                 , 0x00003a00, 0x00000001, 0x00000004, regs_within_MS_ECPHR_IFC1_CNTR_DEBUG_REGS},
    {"IFC1_COUNT_CONTROL"                   , 0x00003a04, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC1_COUNT_CONTROL},
    {"IFC1_CNTR_INCR_ENA"                   , 0x00003a05, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC1_CNTR_INCR_ENA},
    {"IFC1_COUNT_PACK_TIMING"               , 0x00003a07, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC1_COUNT_PACK_TIMING},
    {"IFC1_SUMMARY_THRESHOLDS"              , 0x00003a08, 0x00000001, 0x00000006, regs_within_MS_ECPHR_IFC1_SUMMARY_THRESHOLDS},
    {"IFC1_COUNT_POSTED_CTRL"               , 0x00003a0e, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC1_COUNT_POSTED_CTRL},
    {"IFC1_OPTIONS_VERSION"                 , 0x00003a1c, 0x00000001, 0x00000004, regs_within_MS_ECPHR_IFC1_OPTIONS_VERSION},
    {"IFC1_BLOCK_STAT_SUM0"                 , 0x00003a20, 0x00000001, 0x00000001, regs_within_MS_ECPHR_IFC1_BLOCK_STAT_SUM0},
    {"IFC1_POSTED_OPERATION_COUNTERS"       , 0x00003cd0, 0x00000004, 0x00000002, regs_within_MS_ECPHR_IFC1_POSTED_OPERATION_COUNTERS},
    {"SA_PN_THR_SUMMARY_PAGE0"              , 0x00003c00, 0x00000002, 0x00000001, regs_within_MS_ECPHR_SA_PN_THR_SUMMARY_PAGE0},
    {"POST_PROCESSOR_PAGE0"                 , 0x00003c40, 0x00000001, 0x00000040, regs_within_MS_ECPHR_POST_PROCESSOR_PAGE0},
    {"SP_AIC_REGS"                          , 0x00003ce0, 0x00000001, 0x00000010, regs_within_MS_ECPHR_SP_AIC_REGS},
    {"CHANNEL_AIC_PAGE0"                    , 0x00003d00, 0x00000010, 0x00000010, regs_within_MS_ECPHR_CHANNEL_AIC_PAGE0},
    {"AIC_REGS"                             , 0x00003f00, 0x00000001, 0x00000010, regs_within_MS_ECPHR_AIC_REGS},
    {"INPUT_ADAPTER"                        , 0x00003f10, 0x00000001, 0x00000010, regs_within_MS_ECPHR_INPUT_ADAPTER},
    {"POSTED_ACCESS"                        , 0x00003f40, 0x00000001, 0x00000040, regs_within_MS_ECPHR_POSTED_ACCESS},
    {"CHANNEL_CONTROL"                      , 0x00003f80, 0x00000010, 0x00000001, regs_within_MS_ECPHR_CHANNEL_CONTROL},
    {"SPARE_CONFIG_REG"                     , 0x00003fbf, 0x00000001, 0x00000001, regs_within_MS_ECPHR_SPARE_CONFIG_REG},
    {"ECC_STATUS"                           , 0x00003fc0, 0x00000001, 0x00000020, regs_within_MS_ECPHR_ECC_STATUS},
    {"SYSTEM_CONTROL"                       , 0x00003fe0, 0x00000001, 0x00000020, regs_within_MS_ECPHR_SYSTEM_CONTROL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_MS_IBUF_MXBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"MISC_ERR"                             , 0x00000001, 0x00000001, 0x00000001},
    {"MACSEC_ENA"                           , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_NUM_TO_CHIDS"                    , 0x00000003, 0x00000012, 0x00000001},
    {"FRMS_IN_FLIGHT"                       , 0x00000015, 0x00000001, 0x00000001},
    {"FRMS_IN_FLIGHT_RST"                   , 0x00000016, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_IBUF_MIBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIBS_CH_FIFO_CFG"                     , 0x00000000, 0x0000000f, 0x00000001},
    {"MIBS_ERR"                             , 0x0000000f, 0x00000001, 0x00000001},
    {"MIBS_CH_FIFO_FULL"                    , 0x00000010, 0x00000001, 0x00000001},
    {"MIBS_MISC"                            , 0x00000012, 0x00000001, 0x00000001},
    {"MIBS_CH_FLUSH"                        , 0x00000013, 0x00000001, 0x00000001},
    {"MIBSIN_DMAC_47_16"                    , 0x00000014, 0x00000001, 0x00000001},
    {"MIBSIN_DMAC_15_0"                     , 0x00000015, 0x00000001, 0x00000001},
    {"MIBSOUT_DMAC_47_16"                   , 0x00000016, 0x00000001, 0x00000001},
    {"MIBSOUT_DMAC_15_0"                    , 0x00000017, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_IBUF_MOBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MOBS_CH_FIFO_CFG"                     , 0x00000000, 0x0000000f, 0x00000001},
    {"MOBS_ERR"                             , 0x0000000f, 0x00000001, 0x00000001},
    {"MOBS_CH_FIFO_FULL"                    , 0x00000010, 0x00000001, 0x00000001},
    {"MOBS_MISC"                            , 0x00000012, 0x00000001, 0x00000001},
    {"MOBS_CH_MISC"                         , 0x00000013, 0x0000000f, 0x00000001},
    {"MOBS_CH_FLUSH"                        , 0x00000022, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_MS_IBUF[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MXBS"                                 , 0x00000000, 0x00000001, 0x00000017, regs_within_MS_IBUF_MXBS},
    {"MIBS"                                 , 0x00000017, 0x00000001, 0x00000018, regs_within_MS_IBUF_MIBS},
    {"MOBS"                                 , 0x0000002f, 0x00000001, 0x00000023, regs_within_MS_IBUF_MOBS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_KEY_MASK_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_KEY0_0"                          , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_KEY1_0"                          , 0x00000001, 0x00000001, 0x00000001},
    {"TCAM_KEY2_0"                          , 0x00000002, 0x00000001, 0x00000001},
    {"TCAM_KEY3_0"                          , 0x00000003, 0x00000001, 0x00000001},
    {"TCAM_KEY4_0"                          , 0x00000004, 0x00000001, 0x00000001},
    {"TCAM_MASK0_0"                         , 0x00000008, 0x00000001, 0x00000001},
    {"TCAM_MASK1_0"                         , 0x00000009, 0x00000001, 0x00000001},
    {"TCAM_MASK2_0"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"TCAM_MASK3_0"                         , 0x0000000b, 0x00000001, 0x00000001},
    {"TCAM_MASK4_0"                         , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_ENABLE_CTRL0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_ENTRY_ENABLE1"                   , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_ENABLE2"                   , 0x00000001, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_ENABLE3"                   , 0x00000002, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_ENABLE4"                   , 0x00000003, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_SET1"                      , 0x00000020, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_SET2"                      , 0x00000021, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_SET3"                      , 0x00000022, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_SET4"                      , 0x00000023, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_CLEAR1"                    , 0x00000030, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_CLEAR2"                    , 0x00000031, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_CLEAR3"                    , 0x00000032, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_CLEAR4"                    , 0x00000033, 0x00000001, 0x00000001},
    {"TCAM_ENTRY_ENABLE_CTRL"               , 0x00000040, 0x00000001, 0x00000001},
    {"SAM_IN_FLIGHT"                        , 0x00000041, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_POLICY_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_POLICY0"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHANNEL_SETTINGS_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CP_MATCH_MODE_0"                      , 0x00000000, 0x00000001, 0x00000001},
    {"CP_MATCH_ENABLE_0"                    , 0x00000001, 0x00000001, 0x00000001},
    {"SAM_NM_PARAMS_0"                      , 0x00000002, 0x00000001, 0x00000001},
    {"SAM_POLICY_0"                         , 0x00000003, 0x00000001, 0x00000001},
    {"SAM_CP_TAG_ENB_0"                     , 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CONTROL_PACKET[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CP_MAC_DA_MATCH_0"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_0"                 , 0x00000001, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_1"                    , 0x00000002, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_1"                 , 0x00000003, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_2"                    , 0x00000004, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_2"                 , 0x00000005, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_3"                    , 0x00000006, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_3"                 , 0x00000007, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_4"                    , 0x00000008, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_4"                 , 0x00000009, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_5"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_5"                 , 0x0000000b, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_6"                    , 0x0000000c, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_6"                 , 0x0000000d, 0x00000001, 0x00000001},
    {"CP_MAC_DA_MATCH_7"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"CP_MAC_DA_ET_MATCH_7"                 , 0x0000000f, 0x00000001, 0x00000001},
    {"CP_MAC_DA_START0_LO"                  , 0x00000018, 0x00000001, 0x00000001},
    {"CP_MAC_DA_START0_HI"                  , 0x00000019, 0x00000001, 0x00000001},
    {"CP_MAC_DA_END0_LO"                    , 0x0000001a, 0x00000001, 0x00000001},
    {"CP_MAC_DA_END0_HI"                    , 0x0000001b, 0x00000001, 0x00000001},
    {"CP_MAC_DA_START1_LO"                  , 0x0000001c, 0x00000001, 0x00000001},
    {"CP_MAC_DA_START1_HI"                  , 0x0000001d, 0x00000001, 0x00000001},
    {"CP_MAC_DA_END1_LO"                    , 0x0000001e, 0x00000001, 0x00000001},
    {"CP_MAC_DA_END1_HI"                    , 0x0000001f, 0x00000001, 0x00000001},
    {"CP_MAC_DA_START_LO"                   , 0x00000020, 0x00000001, 0x00000001},
    {"CP_MAC_DA_START_HI"                   , 0x00000021, 0x00000001, 0x00000001},
    {"CP_MAC_DA_END_LO"                     , 0x00000022, 0x00000001, 0x00000001},
    {"CP_MAC_DA_END_HI"                     , 0x00000023, 0x00000001, 0x00000001},
    {"CP_MAC_DA_44_BITS_LO"                 , 0x00000024, 0x00000001, 0x00000001},
    {"CP_MAC_DA_44_BITS_HI"                 , 0x00000025, 0x00000001, 0x00000001},
    {"CP_MAC_DA_48_BITS_LO"                 , 0x00000026, 0x00000001, 0x00000001},
    {"CP_MAC_DA_48_BITS_HI"                 , 0x00000027, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CLASSIFIER_PARSER_CONTROL_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_CP_TAG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"SAM_PP_TAGS"                          , 0x00000001, 0x00000001, 0x00000001},
    {"SAM_PP_TAGS2"                         , 0x00000002, 0x00000001, 0x00000001},
    {"SAM_CP_TAG2"                          , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CLASSIFIER_DEBUG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CP_MATCH_DEBUG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_DEBUG"                           , 0x00000009, 0x00000001, 0x00000001},
    {"SECTAG_DEBUG"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"TCAM_MATCH_DEBUG1"                    , 0x00000010, 0x00000001, 0x00000001},
    {"TCAM_MATCH_DEBUG2"                    , 0x00000011, 0x00000001, 0x00000001},
    {"TCAM_MATCH_DEBUG3"                    , 0x00000012, 0x00000001, 0x00000001},
    {"TCAM_MATCH_DEBUG4"                    , 0x00000013, 0x00000001, 0x00000001},
    {"SAM_PP_DEBUG1"                        , 0x00000020, 0x00000001, 0x00000001},
    {"SAM_PP_DEBUG2"                        , 0x00000021, 0x00000001, 0x00000001},
    {"SAM_PP_DEBUG3"                        , 0x00000022, 0x00000001, 0x00000001},
    {"DBG_PARSED_DA_LO"                     , 0x00000040, 0x00000001, 0x00000001},
    {"DBG_PARSED_DA_HI"                     , 0x00000041, 0x00000001, 0x00000001},
    {"DBG_PARSED_SA_LO"                     , 0x00000042, 0x00000001, 0x00000001},
    {"DBG_PARSED_SA_HI"                     , 0x00000043, 0x00000001, 0x00000001},
    {"DBG_PARSED_SECTAG_LO"                 , 0x00000044, 0x00000001, 0x00000001},
    {"DBG_PARSED_SECTAG_HI"                 , 0x00000045, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_COUNTERS_0_127[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_0_TCAMHIT_LO"                    , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_0_TCAMHIT_HI"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"TCAM_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"TCAM_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_TCAM_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_COUNTERS_0_15[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_0_TCAMHITMULTIPLE_LO"            , 0x00000000, 0x00000001, 0x00000001},
    {"CHAN_0_TCAMHITMULTIPLE_HI"            , 0x00000001, 0x00000001, 0x00000001},
    {"CHAN_0_HEADERPARSERDROPPEDPKTS_LO"    , 0x00000002, 0x00000001, 0x00000001},
    {"CHAN_0_HEADERPARSERDROPPEDPKTS_HI"    , 0x00000003, 0x00000001, 0x00000001},
    {"CHAN_0_TCAMMISS_LO"                   , 0x00000004, 0x00000001, 0x00000001},
    {"CHAN_0_TCAMMISS_HI"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSCTRL_LO"                   , 0x00000006, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSCTRL_HI"                   , 0x00000007, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSDATA_LO"                   , 0x00000008, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSDATA_HI"                   , 0x00000009, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSDROPPED_LO"                , 0x0000000a, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSDROPPED_HI"                , 0x0000000b, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSERRIN_LO"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"CHAN_0_PKTSERRIN_HI"                  , 0x0000000d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CHAN_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"CHAN_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"CHAN_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"CHAN_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHAN_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHAN_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"CHAN_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHANNEL_AIC_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CH0_AIC_POL_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"CH0_AIC_TYPE_CTRL"                    , 0x00000001, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_CTRL"                  , 0x00000002, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_SET"                   , 0x00000003, 0x00000001, 0x00000001},
    {"CH0_AIC_ACK"                          , 0x00000004, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_CLR"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CH0_AIC_RAW_STAT"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLED_STAT"                 , 0x0000000c, 0x00000001, 0x00000001},
    {"CH0_AIC_OPTIONS"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"CH0_AIC_VERSION"                      , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AIC_POL_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"AIC_TYPE_CTRL"                        , 0x00000001, 0x00000001, 0x00000001},
    {"AIC_ENABLE_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"AIC_ENABLE_SET"                       , 0x00000003, 0x00000001, 0x00000001},
    {"AIC_ACK"                              , 0x00000004, 0x00000001, 0x00000001},
    {"AIC_ENABLE_CLR"                       , 0x00000005, 0x00000001, 0x00000001},
    {"AIC_RAW_STAT"                         , 0x0000000b, 0x00000001, 0x00000001},
    {"AIC_ENABLED_STAT"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"AIC_OPTIONS"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"AIC_VERSION"                          , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_SP_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SP_AIC_POL_CTRL"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SP_AIC_TYPE_CTRL"                     , 0x00000001, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_CTRL"                   , 0x00000002, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_SET"                    , 0x00000003, 0x00000001, 0x00000001},
    {"SP_AIC_ACK"                           , 0x00000004, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_CLR"                    , 0x00000005, 0x00000001, 0x00000001},
    {"SP_AIC_RAW_STAT"                      , 0x0000000b, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLED_STAT"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"SP_AIC_OPTIONS"                       , 0x0000000e, 0x00000001, 0x00000001},
    {"SP_AIC_VERSION"                       , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_INPUT_ADAPTER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_INSERT_SOP"                        , 0x00000000, 0x00000001, 0x00000001},
    {"RX_INSERT_EOP"                        , 0x00000001, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_VAL"                       , 0x00000003, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_STATE"                     , 0x00000004, 0x00000001, 0x00000001},
    {"RX_FILTER_STATE"                      , 0x00000005, 0x00000001, 0x00000001},
    {"RX_DUMMY_VPORT"                       , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_CHANNEL_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHANNEL_CTRL_0"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_SPARE_CONFIG_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SPARE_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_ECC_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_COUNTER_RAM0"                     , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM2"                     , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM3"                     , 0x00000003, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM4"                     , 0x00000004, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM5"                     , 0x00000005, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM6"                     , 0x00000006, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM7"                     , 0x00000007, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM8"                     , 0x00000008, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM9"                     , 0x00000009, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM10"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"ECC_CORR_ENABLE"                      , 0x00000018, 0x00000001, 0x00000001},
    {"ECC_DERR_ENABLE"                      , 0x00000019, 0x00000001, 0x00000001},
    {"ECC_THR_CORR_STAT"                    , 0x0000001a, 0x00000001, 0x00000001},
    {"ECC_THR_DERR_STAT"                    , 0x0000001b, 0x00000001, 0x00000001},
    {"ECC_THRESHOLDS"                       , 0x0000001e, 0x00000001, 0x00000001},
    {"ECC_CTRL"                             , 0x0000001f, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM24"                    , 0x00000020, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICL_SYSTEM_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP163_GLBL_CTRL"                     , 0x00000011, 0x00000001, 0x00000001},
    {"EIP163_CLOCK_STATE"                   , 0x00000012, 0x00000001, 0x00000001},
    {"EIP163_FORCE_CLOCK_ON"                , 0x00000013, 0x00000001, 0x00000001},
    {"EIP163_FORCE_CLOCK_OFF"               , 0x00000014, 0x00000001, 0x00000001},
    {"EIP163_CONFIG2"                       , 0x00000015, 0x00000001, 0x00000001},
    {"EIP163_CONFIG"                        , 0x00000016, 0x00000001, 0x00000001},
    {"EIP163_VERSION"                       , 0x00000017, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_MS_ICL[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TCAM_KEY_MASK_PAGE0"                  , 0x00000000, 0x00000080, 0x00000010, regs_within_MS_ICL_TCAM_KEY_MASK_PAGE0},
    {"TCAM_ENABLE_CTRL0"                    , 0x00002000, 0x00000001, 0x00000100, regs_within_MS_ICL_TCAM_ENABLE_CTRL0},
    {"TCAM_POLICY_PAGE0"                    , 0x00002200, 0x00000080, 0x00000001, regs_within_MS_ICL_TCAM_POLICY_PAGE0},
    {"CHANNEL_SETTINGS_PAGE0"               , 0x00002800, 0x00000010, 0x00000010, regs_within_MS_ICL_CHANNEL_SETTINGS_PAGE0},
    {"CONTROL_PACKET"                       , 0x00002a00, 0x00000001, 0x00000040, regs_within_MS_ICL_CONTROL_PACKET},
    {"CLASSIFIER_PARSER_CONTROL_REGS"       , 0x00002a40, 0x00000001, 0x00000040, regs_within_MS_ICL_CLASSIFIER_PARSER_CONTROL_REGS},
    {"CLASSIFIER_DEBUG"                     , 0x00002b00, 0x00000001, 0x00000200, regs_within_MS_ICL_CLASSIFIER_DEBUG},
    {"TCAM_COUNTERS_0_127"                  , 0x00003000, 0x00000080, 0x00000002, regs_within_MS_ICL_TCAM_COUNTERS_0_127},
    {"TCAM_BLOCK_STAT_SUM0"                 , 0x00003400, 0x00000004, 0x00000001, regs_within_MS_ICL_TCAM_BLOCK_STAT_SUM0},
    {"TCAM_CNTR_DEBUG_REGS"                 , 0x00003600, 0x00000001, 0x00000004, regs_within_MS_ICL_TCAM_CNTR_DEBUG_REGS},
    {"TCAM_COUNT_CONTROL"                   , 0x00003604, 0x00000001, 0x00000001, regs_within_MS_ICL_TCAM_COUNT_CONTROL},
    {"TCAM_CNTR_INCR_ENA"                   , 0x00003605, 0x00000001, 0x00000001, regs_within_MS_ICL_TCAM_CNTR_INCR_ENA},
    {"TCAM_COUNT_PACK_TIMING"               , 0x00003607, 0x00000001, 0x00000001, regs_within_MS_ICL_TCAM_COUNT_PACK_TIMING},
    {"TCAM_SUMMARY_THRESHOLDS"              , 0x00003608, 0x00000001, 0x00000006, regs_within_MS_ICL_TCAM_SUMMARY_THRESHOLDS},
    {"TCAM_COUNT_POSTED_CTRL"               , 0x0000360e, 0x00000001, 0x00000001, regs_within_MS_ICL_TCAM_COUNT_POSTED_CTRL},
    {"TCAM_OPTIONS_VERSION"                 , 0x0000361c, 0x00000001, 0x00000004, regs_within_MS_ICL_TCAM_OPTIONS_VERSION},
    {"TCAM_POSTED_OPERATION_COUNTERS"       , 0x00003700, 0x00000001, 0x00000002, regs_within_MS_ICL_TCAM_POSTED_OPERATION_COUNTERS},
    {"CHAN_COUNTERS_0_15"                   , 0x00003800, 0x00000010, 0x00000010, regs_within_MS_ICL_CHAN_COUNTERS_0_15},
    {"CHAN_BLOCK_STAT_SUM0"                 , 0x00003a00, 0x00000001, 0x00000001, regs_within_MS_ICL_CHAN_BLOCK_STAT_SUM0},
    {"CHAN_CNTR_DEBUG_REGS"                 , 0x00003b00, 0x00000001, 0x00000004, regs_within_MS_ICL_CHAN_CNTR_DEBUG_REGS},
    {"CHAN_COUNT_CONTROL"                   , 0x00003b04, 0x00000001, 0x00000001, regs_within_MS_ICL_CHAN_COUNT_CONTROL},
    {"CHAN_CNTR_INCR_ENA"                   , 0x00003b05, 0x00000001, 0x00000001, regs_within_MS_ICL_CHAN_CNTR_INCR_ENA},
    {"CHAN_COUNT_PACK_TIMING"               , 0x00003b07, 0x00000001, 0x00000001, regs_within_MS_ICL_CHAN_COUNT_PACK_TIMING},
    {"CHAN_SUMMARY_THRESHOLDS"              , 0x00003b08, 0x00000001, 0x00000006, regs_within_MS_ICL_CHAN_SUMMARY_THRESHOLDS},
    {"CHAN_COUNT_POSTED_CTRL"               , 0x00003b0e, 0x00000001, 0x00000001, regs_within_MS_ICL_CHAN_COUNT_POSTED_CTRL},
    {"CHAN_OPTIONS_VERSION"                 , 0x00003b1c, 0x00000001, 0x00000004, regs_within_MS_ICL_CHAN_OPTIONS_VERSION},
    {"CHAN_POSTED_OPERATION_COUNTERS"       , 0x00003b80, 0x00000007, 0x00000002, regs_within_MS_ICL_CHAN_POSTED_OPERATION_COUNTERS},
    {"CHANNEL_AIC_PAGE0"                    , 0x00003d00, 0x00000010, 0x00000010, regs_within_MS_ICL_CHANNEL_AIC_PAGE0},
    {"AIC_REGS"                             , 0x00003f00, 0x00000001, 0x00000010, regs_within_MS_ICL_AIC_REGS},
    {"SP_AIC_REGS"                          , 0x00003f10, 0x00000001, 0x00000010, regs_within_MS_ICL_SP_AIC_REGS},
    {"INPUT_ADAPTER"                        , 0x00003f20, 0x00000001, 0x00000010, regs_within_MS_ICL_INPUT_ADAPTER},
    {"CHANNEL_CONTROL"                      , 0x00003f80, 0x00000010, 0x00000001, regs_within_MS_ICL_CHANNEL_CONTROL},
    {"SPARE_CONFIG_REG"                     , 0x00003fbf, 0x00000001, 0x00000001, regs_within_MS_ICL_SPARE_CONFIG_REG},
    {"ECC_STATUS"                           , 0x00003fc0, 0x00000001, 0x00000028, regs_within_MS_ICL_ECC_STATUS},
    {"SYSTEM_CONTROL"                       , 0x00003fe8, 0x00000001, 0x00000018, regs_within_MS_ICL_SYSTEM_CONTROL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_TRANSFORM_RECORDS_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XFORM_REC0_W0"                        , 0x00000000, 0x00000001, 0x00000001},
    {"XFORM_REC0_W1"                        , 0x00000001, 0x00000001, 0x00000001},
    {"XFORM_REC0_W2"                        , 0x00000002, 0x00000001, 0x00000001},
    {"XFORM_REC0_W3"                        , 0x00000003, 0x00000001, 0x00000001},
    {"XFORM_REC0_W4"                        , 0x00000004, 0x00000001, 0x00000001},
    {"XFORM_REC0_W5"                        , 0x00000005, 0x00000001, 0x00000001},
    {"XFORM_REC0_W6"                        , 0x00000006, 0x00000001, 0x00000001},
    {"XFORM_REC0_W7"                        , 0x00000007, 0x00000001, 0x00000001},
    {"XFORM_REC0_W8"                        , 0x00000008, 0x00000001, 0x00000001},
    {"XFORM_REC0_W9"                        , 0x00000009, 0x00000001, 0x00000001},
    {"XFORM_REC0_W10"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"XFORM_REC0_W11"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"XFORM_REC0_W12"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"XFORM_REC0_W13"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"XFORM_REC0_W14"                       , 0x0000000e, 0x00000001, 0x00000001},
    {"XFORM_REC0_W15"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"XFORM_REC0_W16"                       , 0x00000010, 0x00000001, 0x00000001},
    {"XFORM_REC0_W17"                       , 0x00000011, 0x00000001, 0x00000001},
    {"XFORM_REC0_W18"                       , 0x00000012, 0x00000001, 0x00000001},
    {"XFORM_REC0_W19"                       , 0x00000013, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXSC_CAM_KEY_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXSC_CAM_SCI_LO_0"                    , 0x00000000, 0x00000001, 0x00000001},
    {"RXSC_CAM_SCI_HI_0"                    , 0x00000001, 0x00000001, 0x00000001},
    {"RXSC_CAM_CTRL_0"                      , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXSC_CAM_ENABLE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXSC_ENTRY_ENABLE1"                   , 0x00000000, 0x00000001, 0x00000001},
    {"RXSC_ENTRY_ENABLE2"                   , 0x00000001, 0x00000001, 0x00000001},
    {"RXSC_ENTRY_ENABLE_CTRL"               , 0x000000ff, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SAM_SC_SA_MAP_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_SC_SA_MAP1_0"                     , 0x00000000, 0x00000001, 0x00000001},
    {"SAM_SC_SA_MAP2_0"                     , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_FLOW_CONTROL_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_FLOW_CTRL1_0"                     , 0x00000000, 0x00000001, 0x00000001},
    {"SAM_FLOW_CTRL2_0"                     , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SAM_NM_PARAMS_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_NM_PARAMS_0"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_CLASSIFIER_CONTROL_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_IN_FLIGHT"                        , 0x00000021, 0x00000001, 0x00000001},
    {"CRYPT_AUTH_CTRL"                      , 0x00000022, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_EXP_SUMMARY_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_EXP_SUMMARY1"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_CLASSIFIER_DEBUG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DBG_PARSED_DA_LO"                     , 0x00000000, 0x00000001, 0x00000001},
    {"DBG_PARSED_DA_HI"                     , 0x00000001, 0x00000001, 0x00000001},
    {"DBG_PARSED_SA_LO"                     , 0x00000002, 0x00000001, 0x00000001},
    {"DBG_PARSED_SA_HI"                     , 0x00000003, 0x00000001, 0x00000001},
    {"DBG_PARSED_SECTAG_LO"                 , 0x00000004, 0x00000001, 0x00000001},
    {"DBG_PARSED_SECTAG_HI"                 , 0x00000005, 0x00000001, 0x00000001},
    {"DBG_PARSED_SCI_LO"                    , 0x00000006, 0x00000001, 0x00000001},
    {"DBG_PARSED_SCI_HI"                    , 0x00000007, 0x00000001, 0x00000001},
    {"SECTAG_DEBUG"                         , 0x00000008, 0x00000001, 0x00000001},
    {"DBG_SA_UPDATE"                        , 0x00000009, 0x00000001, 0x00000001},
    {"CRYPTO_ATOK_DEBUG_0"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"CRYPTO_ATOK_DEBUG_1"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_0"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_1"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_2"                  , 0x0000000e, 0x00000001, 0x00000001},
    {"CRYPTO_CMMD_DEBUG_3"                  , 0x0000000f, 0x00000001, 0x00000001},
    {"SC_SA_DEBUG1"                         , 0x00000014, 0x00000001, 0x00000001},
    {"PARSER_IN_DEBUG"                      , 0x00000015, 0x00000001, 0x00000001},
    {"DBG_DROP_CTRL"                        , 0x00000016, 0x00000001, 0x00000001},
    {"DBG_RXCAM_SCI_LO"                     , 0x0000001a, 0x00000001, 0x00000001},
    {"DBG_RXCAM_SCI_HI"                     , 0x0000001b, 0x00000001, 0x00000001},
    {"RXCAM_MATCH_DEBUG1"                   , 0x00000020, 0x00000001, 0x00000001},
    {"RXCAM_MATCH_DEBUG2"                   , 0x00000021, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_EIP66_CHANNEL_REGISTERS_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP66_STAT_CH0"                       , 0x00000001, 0x00000001, 0x00000001},
    {"EIP66_CTX_BLK_UPDATE_CH0"             , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_EIP66_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP66_AIC_POL_CTRL"                   , 0x00000000, 0x00000001, 0x00000001},
    {"EIP66_AIC_TYPE_CTRL"                  , 0x00000001, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLE_CTRL"                , 0x00000002, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLE_SET"                 , 0x00000003, 0x00000001, 0x00000001},
    {"EIP66_AIC_ACK"                        , 0x00000004, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLE_CLR"                 , 0x00000005, 0x00000001, 0x00000001},
    {"EIP66_AIC_RAW_STAT"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"EIP66_AIC_ENABLED_STAT"               , 0x0000000c, 0x00000001, 0x00000001},
    {"EIP66_AIC_OPTIONS"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"EIP66_AIC_VERSION"                    , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_EIP66_GLOBAL_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP66_NEXTPN_LO"                      , 0x00000060, 0x00000001, 0x00000001},
    {"EIP66_NEXTPN_HI"                      , 0x00000061, 0x00000001, 0x00000001},
    {"EIP66_NEXTPN_CTX_ADDR"                , 0x00000063, 0x00000001, 0x00000001},
    {"EIP66_NEXTPN_CTRL"                    , 0x00000064, 0x00000001, 0x00000001},
    {"EIP66_CTX_UPDATE_CTRL"                , 0x00000070, 0x00000001, 0x00000001},
    {"EIP66_GLOBAL_CTRL"                    , 0x00000071, 0x00000001, 0x00000001},
    {"EIP66_CLOCK_STATE"                    , 0x0000007a, 0x00000001, 0x00000001},
    {"EIP66_FORCE_CLOCK_ON"                 , 0x0000007b, 0x00000001, 0x00000001},
    {"EIP66_FORCE_CLOCK_OFF"                , 0x0000007c, 0x00000001, 0x00000001},
    {"EIP66_CONFIG"                         , 0x0000007e, 0x00000001, 0x00000001},
    {"EIP66_VERSION"                        , 0x0000007f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_COUNTERS_0_63[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_0_TRANSFORMERRPKTS_LO"           , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_0_TRANSFORMERRPKTS_HI"           , 0x00000001, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSCTRL_LO"                 , 0x00000002, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSCTRL_HI"                 , 0x00000003, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSUNTAGGED_LO"             , 0x00000004, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSUNTAGGED_HI"             , 0x00000005, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSNOTAG_LO"                , 0x00000006, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSNOTAG_HI"                , 0x00000007, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSBADTAG_LO"               , 0x00000008, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSBADTAG_HI"               , 0x00000009, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSNOSCI_LO"                , 0x0000000a, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSNOSCI_HI"                , 0x0000000b, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSUNKNOWNSCI_LO"           , 0x0000000c, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSUNKNOWNSCI_HI"           , 0x0000000d, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSTAGGEDCTRL_LO"           , 0x0000000e, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSTAGGEDCTRL_HI"           , 0x0000000f, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSSANOTINUSE_LO"           , 0x00000010, 0x00000001, 0x00000001},
    {"SECY_0_INPKTSSANOTINUSE_HI"           , 0x00000011, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"SECY_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"SECY_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SECY_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SECY_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"SECY_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_COUNTERS_0_127[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_0_INOCTETSDECRYPTED_LO"            , 0x00000000, 0x00000001, 0x00000001},
    {"SA_0_INOCTETSDECRYPTED_HI"            , 0x00000001, 0x00000001, 0x00000001},
    {"SA_0_INOCTETSVALIDATED_LO"            , 0x00000002, 0x00000001, 0x00000001},
    {"SA_0_INOCTETSVALIDATED_HI"            , 0x00000003, 0x00000001, 0x00000001},
    {"SA_0_INPKTSUNCHECKED_LO"              , 0x00000004, 0x00000001, 0x00000001},
    {"SA_0_INPKTSUNCHECKED_HI"              , 0x00000005, 0x00000001, 0x00000001},
    {"SA_0_INPKTSDELAYED_LO"                , 0x00000006, 0x00000001, 0x00000001},
    {"SA_0_INPKTSDELAYED_HI"                , 0x00000007, 0x00000001, 0x00000001},
    {"SA_0_INPKTSLATE_LO"                   , 0x00000008, 0x00000001, 0x00000001},
    {"SA_0_INPKTSLATE_HI"                   , 0x00000009, 0x00000001, 0x00000001},
    {"SA_0_INPKTSOK_LO"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"SA_0_INPKTSOK_HI"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"SA_0_INPKTSINVALID_LO"                , 0x0000000c, 0x00000001, 0x00000001},
    {"SA_0_INPKTSINVALID_HI"                , 0x0000000d, 0x00000001, 0x00000001},
    {"SA_0_INPKTSNOTVALID_LO"               , 0x0000000e, 0x00000001, 0x00000001},
    {"SA_0_INPKTSNOTVALID_HI"               , 0x0000000f, 0x00000001, 0x00000001},
    {"SA_0_INPKTSNOTUSINGSA_LO"             , 0x00000010, 0x00000001, 0x00000001},
    {"SA_0_INPKTSNOTUSINGSA_HI"             , 0x00000011, 0x00000001, 0x00000001},
    {"SA_0_INPKTSUNUSEDSA_LO"               , 0x00000012, 0x00000001, 0x00000001},
    {"SA_0_INPKTSUNUSEDSA_HI"               , 0x00000013, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_DEBUG1"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SA_COUNT_DEBUG4"                      , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_CONTROL"                     , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_INCEN1"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_PACK_TIMING"                 , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_FRAME_THR_1"                 , 0x00000000, 0x00000001, 0x00000001},
    {"SA_COUNT_FRAME_THR_2"                 , 0x00000001, 0x00000001, 0x00000001},
    {"SA_COUNT_OCTET_THR_1"                 , 0x00000004, 0x00000001, 0x00000001},
    {"SA_COUNT_OCTET_THR_2"                 , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_POSTED_CTRL"                 , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_OPTIONS2"                    , 0x00000001, 0x00000001, 0x00000001},
    {"SA_COUNT_OPTIONS"                     , 0x00000002, 0x00000001, 0x00000001},
    {"SA_COUNT_VERSION"                     , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_SUM_P0"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SA_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SA_COUNT_POSTED_RES_LO_0"             , 0x00000000, 0x00000001, 0x00000001},
    {"SA_COUNT_POSTED_RES_HI_0"             , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_COUNTERS_0_63[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_0_IFINOCTETSUNCONTROLLED_LO"     , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_0_IFINOCTETSUNCONTROLLED_HI"     , 0x00000001, 0x00000001, 0x00000001},
    {"IFC0_0_IFINUCASTPKTSUNCONTROLLED_LO"  , 0x00000002, 0x00000001, 0x00000001},
    {"IFC0_0_IFINUCASTPKTSUNCONTROLLED_HI"  , 0x00000003, 0x00000001, 0x00000001},
    {"IFC0_0_IFINMULTICASTPKTSUNCONTROLLED_LO", 0x00000004, 0x00000001, 0x00000001},
    {"IFC0_0_IFINMULTICASTPKTSUNCONTROLLED_HI", 0x00000005, 0x00000001, 0x00000001},
    {"IFC0_0_IFINBROADCASTPKTSUNCONTROLLED_LO", 0x00000006, 0x00000001, 0x00000001},
    {"IFC0_0_IFINBROADCASTPKTSUNCONTROLLED_HI", 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {"IFC0_COUNT_OCTET_THR_1"               , 0x00000004, 0x00000001, 0x00000001},
    {"IFC0_COUNT_OCTET_THR_2"               , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"IFC0_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"IFC0_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC0_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC0_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"IFC0_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_COUNTERS_0_63[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_0_IFINOCTETSCONTROLLED_LO"       , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_0_IFINOCTETSCONTROLLED_HI"       , 0x00000001, 0x00000001, 0x00000001},
    {"IFC1_0_IFINUCASTPKTSCONTROLLED_LO"    , 0x00000002, 0x00000001, 0x00000001},
    {"IFC1_0_IFINUCASTPKTSCONTROLLED_HI"    , 0x00000003, 0x00000001, 0x00000001},
    {"IFC1_0_IFINMULTICASTPKTSCONTROLLED_LO", 0x00000004, 0x00000001, 0x00000001},
    {"IFC1_0_IFINMULTICASTPKTSCONTROLLED_HI", 0x00000005, 0x00000001, 0x00000001},
    {"IFC1_0_IFINBROADCASTPKTSCONTROLLED_LO", 0x00000006, 0x00000001, 0x00000001},
    {"IFC1_0_IFINBROADCASTPKTSCONTROLLED_HI", 0x00000007, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_DEBUG1"                    , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_COUNT_DEBUG4"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_INCEN1"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_PACK_TIMING"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_FRAME_THR_1"               , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_COUNT_FRAME_THR_2"               , 0x00000001, 0x00000001, 0x00000001},
    {"IFC1_COUNT_OCTET_THR_1"               , 0x00000004, 0x00000001, 0x00000001},
    {"IFC1_COUNT_OCTET_THR_2"               , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_POSTED_CTRL"               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_OPTIONS2"                  , 0x00000001, 0x00000001, 0x00000001},
    {"IFC1_COUNT_OPTIONS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"IFC1_COUNT_VERSION"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_SUM_P0"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_IFC1_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IFC1_COUNT_POSTED_RES_LO_0"           , 0x00000000, 0x00000001, 0x00000001},
    {"IFC1_COUNT_POSTED_RES_HI_0"           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_CNTR_DEBUG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_DEBUG1"                   , 0x00000000, 0x00000001, 0x00000001},
    {"RXCAM_COUNT_DEBUG4"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_COUNT_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_CONTROL"                  , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_CNTR_INCR_ENA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_INCEN1"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_COUNT_PACK_TIMING[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_PACK_TIMING"              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_SUMMARY_THRESHOLDS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_FRAME_THR_1"              , 0x00000000, 0x00000001, 0x00000001},
    {"RXCAM_COUNT_FRAME_THR_2"              , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_COUNT_POSTED_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_POSTED_CTRL"              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_OPTIONS_VERSION[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_OPTIONS2"                 , 0x00000001, 0x00000001, 0x00000001},
    {"RXCAM_COUNT_OPTIONS"                  , 0x00000002, 0x00000001, 0x00000001},
    {"RXCAM_COUNT_VERSION"                  , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_BLOCK_STAT_SUM0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_SUM_P0"                   , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_COUNTERS_0_63[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_0_RXCAMHIT_LO"                  , 0x00000000, 0x00000001, 0x00000001},
    {"RXCAM_0_RXCAMHIT_HI"                  , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_RXCAM_POSTED_OPERATION_COUNTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RXCAM_COUNT_POSTED_RES_LO_0"          , 0x00000000, 0x00000001, 0x00000001},
    {"RXCAM_COUNT_POSTED_RES_HI_0"          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_POST_PROCESSOR_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PP_STAT_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"COUNT_SECFAIL1"                       , 0x00000009, 0x00000001, 0x00000001},
    {"COUNT_SECFAIL2"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"DBG_INC_MASK_FORCE"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"CRYPTO_RSLT_DEBUG_0"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"CRYPTO_RSLT_DEBUG_1"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"CRYPTO_RSLT_DEBUG_2"                  , 0x0000000e, 0x00000001, 0x00000001},
    {"CRYPTO_DEBUG_CNTR"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"DBG_PP_DROP_ENABLE"                   , 0x00000010, 0x00000001, 0x00000001},
    {"DBG_PP_DROP_STATUS"                   , 0x00000011, 0x00000001, 0x00000001},
    {"DBG_RAM1_DERR_STATUS"                 , 0x00000012, 0x00000001, 0x00000001},
    {"DBG_RAM2_DERR_STATUS"                 , 0x00000013, 0x00000001, 0x00000001},
    {"DBG_RAM3_DERR_STATUS"                 , 0x00000014, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SP_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SP_AIC_POL_CTRL"                      , 0x00000000, 0x00000001, 0x00000001},
    {"SP_AIC_TYPE_CTRL"                     , 0x00000001, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_CTRL"                   , 0x00000002, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_SET"                    , 0x00000003, 0x00000001, 0x00000001},
    {"SP_AIC_ACK"                           , 0x00000004, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLE_CLR"                    , 0x00000005, 0x00000001, 0x00000001},
    {"SP_AIC_RAW_STAT"                      , 0x0000000b, 0x00000001, 0x00000001},
    {"SP_AIC_ENABLED_STAT"                  , 0x0000000c, 0x00000001, 0x00000001},
    {"SP_AIC_OPTIONS"                       , 0x0000000e, 0x00000001, 0x00000001},
    {"SP_AIC_VERSION"                       , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_CHANNEL_AIC_PAGE0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CH0_AIC_POL_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"CH0_AIC_TYPE_CTRL"                    , 0x00000001, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_CTRL"                  , 0x00000002, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_SET"                   , 0x00000003, 0x00000001, 0x00000001},
    {"CH0_AIC_ACK"                          , 0x00000004, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLE_CLR"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CH0_AIC_RAW_STAT"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"CH0_AIC_ENABLED_STAT"                 , 0x0000000c, 0x00000001, 0x00000001},
    {"CH0_AIC_OPTIONS"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"CH0_AIC_VERSION"                      , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_AIC_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AIC_POL_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"AIC_TYPE_CTRL"                        , 0x00000001, 0x00000001, 0x00000001},
    {"AIC_ENABLE_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"AIC_ENABLE_SET"                       , 0x00000003, 0x00000001, 0x00000001},
    {"AIC_ACK"                              , 0x00000004, 0x00000001, 0x00000001},
    {"AIC_ENABLE_CLR"                       , 0x00000005, 0x00000001, 0x00000001},
    {"AIC_RAW_STAT"                         , 0x0000000b, 0x00000001, 0x00000001},
    {"AIC_ENABLED_STAT"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"AIC_OPTIONS"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"AIC_VERSION"                          , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_INPUT_ADAPTER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_INSERT_SOP"                        , 0x00000000, 0x00000001, 0x00000001},
    {"RX_INSERT_EOP"                        , 0x00000001, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_CTRL"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_VAL"                       , 0x00000003, 0x00000001, 0x00000001},
    {"RX_TIMEOUT_STATE"                     , 0x00000004, 0x00000001, 0x00000001},
    {"RX_FILTER_STATE"                      , 0x00000005, 0x00000001, 0x00000001},
    {"RX_DUMMY_VPORT"                       , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_POSTED_ACCESS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"POST_ACC_DATA_0"                      , 0x00000000, 0x00000001, 0x00000001},
    {"POST_ACC_DATA_1"                      , 0x00000001, 0x00000001, 0x00000001},
    {"POST_ACC_DATA_2"                      , 0x00000002, 0x00000001, 0x00000001},
    {"POST_ACC_DATA_3"                      , 0x00000003, 0x00000001, 0x00000001},
    {"POST_ACC_IDX"                         , 0x0000003d, 0x00000001, 0x00000001},
    {"POST_ACC_DBG"                         , 0x0000003e, 0x00000001, 0x00000001},
    {"POST_ACC_CTRL"                        , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_CHANNEL_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CHANNEL_CTRL_0"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SPARE_CONFIG_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SPARE_CFG"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_ECC_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_COUNTER_RAM0"                     , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM1"                     , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM2"                     , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM6"                     , 0x00000006, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM7"                     , 0x00000007, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM8"                     , 0x00000008, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM9"                     , 0x00000009, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM10"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM11"                    , 0x0000000b, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM12"                    , 0x0000000c, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM13"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM14"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM15"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM16"                    , 0x00000010, 0x00000001, 0x00000001},
    {"ECC_COUNTER_RAM17"                    , 0x00000011, 0x00000001, 0x00000001},
    {"ECC_CORR_ENABLE"                      , 0x00000018, 0x00000001, 0x00000001},
    {"ECC_DERR_ENABLE"                      , 0x00000019, 0x00000001, 0x00000001},
    {"ECC_THR_CORR_STAT"                    , 0x0000001a, 0x00000001, 0x00000001},
    {"ECC_THR_DERR_STAT"                    , 0x0000001b, 0x00000001, 0x00000001},
    {"ECC_THRESHOLDS"                       , 0x0000001e, 0x00000001, 0x00000001},
    {"ECC_CTRL"                             , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MS_ICPHR_SYSTEM_CONTROL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EIP164_CONFIG3"                       , 0x00000017, 0x00000001, 0x00000001},
    {"EIP164_IN_FLIGHT_GL"                  , 0x00000018, 0x00000001, 0x00000001},
    {"EIP164_CLOCK_STATE"                   , 0x0000001a, 0x00000001, 0x00000001},
    {"EIP164_FORCE_CLOCK_ON"                , 0x0000001b, 0x00000001, 0x00000001},
    {"EIP164_FORCE_CLOCK_OFF"               , 0x0000001c, 0x00000001, 0x00000001},
    {"EIP164_CONFIG2"                       , 0x0000001d, 0x00000001, 0x00000001},
    {"EIP164_CONFIG"                        , 0x0000001e, 0x00000001, 0x00000001},
    {"EIP164_VERSION"                       , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_MS_ICPHR[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TRANSFORM_RECORDS_PAGE0"              , 0x00000000, 0x00000080, 0x00000020, regs_within_MS_ICPHR_TRANSFORM_RECORDS_PAGE0},
    {"RXSC_CAM_KEY_PAGE0"                   , 0x00001000, 0x00000040, 0x00000004, regs_within_MS_ICPHR_RXSC_CAM_KEY_PAGE0},
    {"RXSC_CAM_ENABLE"                      , 0x00001100, 0x00000001, 0x00000100, regs_within_MS_ICPHR_RXSC_CAM_ENABLE},
    {"SAM_SC_SA_MAP_PAGE0"                  , 0x00001200, 0x00000040, 0x00000002, regs_within_MS_ICPHR_SAM_SC_SA_MAP_PAGE0},
    {"FLOW_CONTROL_PAGE0"                   , 0x00001280, 0x00000040, 0x00000002, regs_within_MS_ICPHR_FLOW_CONTROL_PAGE0},
    {"SAM_NM_PARAMS_PAGE0"                  , 0x00001400, 0x00000010, 0x00000001, regs_within_MS_ICPHR_SAM_NM_PARAMS_PAGE0},
    {"CLASSIFIER_CONTROL_REGS"              , 0x00001420, 0x00000001, 0x00000060, regs_within_MS_ICPHR_CLASSIFIER_CONTROL_REGS},
    {"SA_EXP_SUMMARY_PAGE0"                 , 0x00001480, 0x00000004, 0x00000001, regs_within_MS_ICPHR_SA_EXP_SUMMARY_PAGE0},
    {"CLASSIFIER_DEBUG"                     , 0x00001500, 0x00000001, 0x00000100, regs_within_MS_ICPHR_CLASSIFIER_DEBUG},
    {"EIP66_CHANNEL_REGISTERS_PAGE0"        , 0x00001600, 0x00000010, 0x00000008, regs_within_MS_ICPHR_EIP66_CHANNEL_REGISTERS_PAGE0},
    {"EIP66_AIC_REGS"                       , 0x00001700, 0x00000001, 0x00000010, regs_within_MS_ICPHR_EIP66_AIC_REGS},
    {"EIP66_GLOBAL_REGISTERS"               , 0x00001780, 0x00000001, 0x00000080, regs_within_MS_ICPHR_EIP66_GLOBAL_REGISTERS},
    {"SECY_COUNTERS_0_63"                   , 0x00001800, 0x00000040, 0x00000020, regs_within_MS_ICPHR_SECY_COUNTERS_0_63},
    {"SECY_CNTR_DEBUG_REGS"                 , 0x00003900, 0x00000001, 0x00000004, regs_within_MS_ICPHR_SECY_CNTR_DEBUG_REGS},
    {"SECY_COUNT_CONTROL"                   , 0x00003904, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SECY_COUNT_CONTROL},
    {"SECY_CNTR_INCR_ENA"                   , 0x00003905, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SECY_CNTR_INCR_ENA},
    {"SECY_COUNT_PACK_TIMING"               , 0x00003907, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SECY_COUNT_PACK_TIMING},
    {"SECY_SUMMARY_THRESHOLDS"              , 0x00003908, 0x00000001, 0x00000006, regs_within_MS_ICPHR_SECY_SUMMARY_THRESHOLDS},
    {"SECY_COUNT_POSTED_CTRL"               , 0x0000390e, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SECY_COUNT_POSTED_CTRL},
    {"SECY_OPTIONS_VERSION"                 , 0x0000391c, 0x00000001, 0x00000004, regs_within_MS_ICPHR_SECY_OPTIONS_VERSION},
    {"SECY_BLOCK_STAT_SUM0"                 , 0x00003920, 0x00000002, 0x00000001, regs_within_MS_ICPHR_SECY_BLOCK_STAT_SUM0},
    {"SECY_POSTED_OPERATION_COUNTERS"       , 0x00003ca0, 0x00000009, 0x00000002, regs_within_MS_ICPHR_SECY_POSTED_OPERATION_COUNTERS},
    {"SA_COUNTERS_0_127"                    , 0x00002000, 0x00000080, 0x00000020, regs_within_MS_ICPHR_SA_COUNTERS_0_127},
    {"SA_CNTR_DEBUG_REGS"                   , 0x00003800, 0x00000001, 0x00000004, regs_within_MS_ICPHR_SA_CNTR_DEBUG_REGS},
    {"SA_COUNT_CONTROL"                     , 0x00003804, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SA_COUNT_CONTROL},
    {"SA_CNTR_INCR_ENA"                     , 0x00003805, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SA_CNTR_INCR_ENA},
    {"SA_COUNT_PACK_TIMING"                 , 0x00003807, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SA_COUNT_PACK_TIMING},
    {"SA_SUMMARY_THRESHOLDS"                , 0x00003808, 0x00000001, 0x00000006, regs_within_MS_ICPHR_SA_SUMMARY_THRESHOLDS},
    {"SA_COUNT_POSTED_CTRL"                 , 0x0000380e, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SA_COUNT_POSTED_CTRL},
    {"SA_OPTIONS_VERSION"                   , 0x0000381c, 0x00000001, 0x00000004, regs_within_MS_ICPHR_SA_OPTIONS_VERSION},
    {"SA_BLOCK_STAT_SUM0"                   , 0x00003840, 0x00000004, 0x00000001, regs_within_MS_ICPHR_SA_BLOCK_STAT_SUM0},
    {"SA_POSTED_OPERATION_COUNTERS"         , 0x00003c80, 0x0000000a, 0x00000002, regs_within_MS_ICPHR_SA_POSTED_OPERATION_COUNTERS},
    {"IFC0_COUNTERS_0_63"                   , 0x00003000, 0x00000040, 0x00000010, regs_within_MS_ICPHR_IFC0_COUNTERS_0_63},
    {"IFC0_CNTR_DEBUG_REGS"                 , 0x00003980, 0x00000001, 0x00000004, regs_within_MS_ICPHR_IFC0_CNTR_DEBUG_REGS},
    {"IFC0_COUNT_CONTROL"                   , 0x00003984, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC0_COUNT_CONTROL},
    {"IFC0_CNTR_INCR_ENA"                   , 0x00003985, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC0_CNTR_INCR_ENA},
    {"IFC0_COUNT_PACK_TIMING"               , 0x00003987, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC0_COUNT_PACK_TIMING},
    {"IFC0_SUMMARY_THRESHOLDS"              , 0x00003988, 0x00000001, 0x00000006, regs_within_MS_ICPHR_IFC0_SUMMARY_THRESHOLDS},
    {"IFC0_COUNT_POSTED_CTRL"               , 0x0000398e, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC0_COUNT_POSTED_CTRL},
    {"IFC0_OPTIONS_VERSION"                 , 0x0000399c, 0x00000001, 0x00000004, regs_within_MS_ICPHR_IFC0_OPTIONS_VERSION},
    {"IFC0_BLOCK_STAT_SUM0"                 , 0x000039a0, 0x00000002, 0x00000001, regs_within_MS_ICPHR_IFC0_BLOCK_STAT_SUM0},
    {"IFC0_POSTED_OPERATION_COUNTERS"       , 0x00003cc0, 0x00000004, 0x00000002, regs_within_MS_ICPHR_IFC0_POSTED_OPERATION_COUNTERS},
    {"IFC1_COUNTERS_0_63"                   , 0x00003400, 0x00000040, 0x00000010, regs_within_MS_ICPHR_IFC1_COUNTERS_0_63},
    {"IFC1_CNTR_DEBUG_REGS"                 , 0x00003a00, 0x00000001, 0x00000004, regs_within_MS_ICPHR_IFC1_CNTR_DEBUG_REGS},
    {"IFC1_COUNT_CONTROL"                   , 0x00003a04, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC1_COUNT_CONTROL},
    {"IFC1_CNTR_INCR_ENA"                   , 0x00003a05, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC1_CNTR_INCR_ENA},
    {"IFC1_COUNT_PACK_TIMING"               , 0x00003a07, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC1_COUNT_PACK_TIMING},
    {"IFC1_SUMMARY_THRESHOLDS"              , 0x00003a08, 0x00000001, 0x00000006, regs_within_MS_ICPHR_IFC1_SUMMARY_THRESHOLDS},
    {"IFC1_COUNT_POSTED_CTRL"               , 0x00003a0e, 0x00000001, 0x00000001, regs_within_MS_ICPHR_IFC1_COUNT_POSTED_CTRL},
    {"IFC1_OPTIONS_VERSION"                 , 0x00003a1c, 0x00000001, 0x00000004, regs_within_MS_ICPHR_IFC1_OPTIONS_VERSION},
    {"IFC1_BLOCK_STAT_SUM0"                 , 0x00003a20, 0x00000002, 0x00000001, regs_within_MS_ICPHR_IFC1_BLOCK_STAT_SUM0},
    {"IFC1_POSTED_OPERATION_COUNTERS"       , 0x00003cd0, 0x00000004, 0x00000002, regs_within_MS_ICPHR_IFC1_POSTED_OPERATION_COUNTERS},
    {"RXCAM_CNTR_DEBUG_REGS"                , 0x00003a80, 0x00000001, 0x00000004, regs_within_MS_ICPHR_RXCAM_CNTR_DEBUG_REGS},
    {"RXCAM_COUNT_CONTROL"                  , 0x00003a84, 0x00000001, 0x00000001, regs_within_MS_ICPHR_RXCAM_COUNT_CONTROL},
    {"RXCAM_CNTR_INCR_ENA"                  , 0x00003a85, 0x00000001, 0x00000001, regs_within_MS_ICPHR_RXCAM_CNTR_INCR_ENA},
    {"RXCAM_COUNT_PACK_TIMING"              , 0x00003a87, 0x00000001, 0x00000001, regs_within_MS_ICPHR_RXCAM_COUNT_PACK_TIMING},
    {"RXCAM_SUMMARY_THRESHOLDS"             , 0x00003a88, 0x00000001, 0x00000006, regs_within_MS_ICPHR_RXCAM_SUMMARY_THRESHOLDS},
    {"RXCAM_COUNT_POSTED_CTRL"              , 0x00003a8e, 0x00000001, 0x00000001, regs_within_MS_ICPHR_RXCAM_COUNT_POSTED_CTRL},
    {"RXCAM_OPTIONS_VERSION"                , 0x00003a9c, 0x00000001, 0x00000004, regs_within_MS_ICPHR_RXCAM_OPTIONS_VERSION},
    {"RXCAM_BLOCK_STAT_SUM0"                , 0x00003aa0, 0x00000002, 0x00000001, regs_within_MS_ICPHR_RXCAM_BLOCK_STAT_SUM0},
    {"RXCAM_COUNTERS_0_63"                  , 0x00003b00, 0x00000040, 0x00000002, regs_within_MS_ICPHR_RXCAM_COUNTERS_0_63},
    {"RXCAM_POSTED_OPERATION_COUNTERS"      , 0x00003fbc, 0x00000001, 0x00000002, regs_within_MS_ICPHR_RXCAM_POSTED_OPERATION_COUNTERS},
    {"POST_PROCESSOR_PAGE0"                 , 0x00003c40, 0x00000001, 0x00000040, regs_within_MS_ICPHR_POST_PROCESSOR_PAGE0},
    {"SP_AIC_REGS"                          , 0x00003ce0, 0x00000001, 0x00000010, regs_within_MS_ICPHR_SP_AIC_REGS},
    {"CHANNEL_AIC_PAGE0"                    , 0x00003d00, 0x00000010, 0x00000010, regs_within_MS_ICPHR_CHANNEL_AIC_PAGE0},
    {"AIC_REGS"                             , 0x00003f00, 0x00000001, 0x00000010, regs_within_MS_ICPHR_AIC_REGS},
    {"INPUT_ADAPTER"                        , 0x00003f10, 0x00000001, 0x00000010, regs_within_MS_ICPHR_INPUT_ADAPTER},
    {"POSTED_ACCESS"                        , 0x00003f40, 0x00000001, 0x00000040, regs_within_MS_ICPHR_POSTED_ACCESS},
    {"CHANNEL_CONTROL"                      , 0x00003f80, 0x00000010, 0x00000001, regs_within_MS_ICPHR_CHANNEL_CONTROL},
    {"SPARE_CONFIG_REG"                     , 0x00003fbf, 0x00000001, 0x00000001, regs_within_MS_ICPHR_SPARE_CONFIG_REG},
    {"ECC_STATUS"                           , 0x00003fc0, 0x00000001, 0x00000020, regs_within_MS_ICPHR_ECC_STATUS},
    {"SYSTEM_CONTROL"                       , 0x00003fe0, 0x00000001, 0x00000020, regs_within_MS_ICPHR_SYSTEM_CONTROL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_PCS_10GBR_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"PCS_SD_CFG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"TX_SEEDA_MSB"                         , 0x00000002, 0x00000001, 0x00000001},
    {"TX_SEEDA_LSB"                         , 0x00000003, 0x00000001, 0x00000001},
    {"TX_SEEDB_MSB"                         , 0x00000004, 0x00000001, 0x00000001},
    {"TX_SEEDB_LSB"                         , 0x00000005, 0x00000001, 0x00000001},
    {"RX_PRBS31_INIT"                       , 0x00000006, 0x00000001, 0x00000001},
    {"TX_DATAPAT_MSB"                       , 0x00000007, 0x00000001, 0x00000001},
    {"TX_DATAPAT_LSB"                       , 0x00000008, 0x00000001, 0x00000001},
    {"RX_DATAPAT_MSB"                       , 0x00000009, 0x00000001, 0x00000001},
    {"RX_DATAPAT_LSB"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"TEST_CFG"                             , 0x0000000b, 0x00000001, 0x00000001},
    {"PCS_INTR_MASK"                        , 0x0000000c, 0x00000001, 0x00000001},
    {"TIMER_125"                            , 0x0000000d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_PCS_10GBR_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_INTR_STAT"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PCS_STATUS"                           , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_PCS_10GBR_HA_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEST_ERR_CNT"                         , 0x00000000, 0x00000001, 0x00000001},
    {"TX_ERRBLK_CNT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"TX_CHARERR_CNT"                       , 0x00000002, 0x00000001, 0x00000001},
    {"RX_BER_CNT"                           , 0x00000003, 0x00000001, 0x00000001},
    {"RX_ERRBLK_CNT"                        , 0x00000004, 0x00000001, 0x00000001},
    {"RX_CHARERR_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"RX_OSET_FIFO_STAT"                    , 0x00000006, 0x00000001, 0x00000001},
    {"RX_OSET_FIFO_DATA"                    , 0x00000007, 0x00000001, 0x00000001},
    {"RX_FSET_FIFO_STAT"                    , 0x00000008, 0x00000001, 0x00000001},
    {"RX_FSET_FIFO_DATA"                    , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_THRESHOLD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FIXED_ERROR_COUNT_THRESHOLD"          , 0x00000000, 0x00000001, 0x00000001},
    {"UNFIXABLE_ERROR_COUNT_THRESHOLD"      , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_HA_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_CORRECTED"                     , 0x00000000, 0x00000001, 0x00000001},
    {"KR_FEC_UNCORRECTED"                   , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_STATUS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_STICKY"                        , 0x00000000, 0x00000001, 0x00000001},
    {"KR_FEC_STICKY_MASK"                   , 0x00000001, 0x00000001, 0x00000001},
    {"KR_FEC_STATUS"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_KR_FEC_CAPABILITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_FEC_CAPABILITY"                    , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_EEE_TIMER_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ONE_US_TIMER_REG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"TX_TS_TIMER_REG"                      , 0x00000001, 0x00000001, 0x00000001},
    {"TX_TQ_TIMER_REG"                      , 0x00000002, 0x00000001, 0x00000001},
    {"TX_TW_TIMER_REG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"RX_TQ_TIMER_REG"                      , 0x00000004, 0x00000001, 0x00000001},
    {"RX_TW_TIMER_REG"                      , 0x00000005, 0x00000001, 0x00000001},
    {"RX_WF_TIMER_REG"                      , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PCS_10GBASE_R_EEE_STATS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WAKE_ERR_CNT"                         , 0x00000000, 0x00000001, 0x00000001},
    {"EEE_STATUS"                           , 0x00000001, 0x00000001, 0x00000001},
    {"EEE_INTR_MASK"                        , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PCS_10GBASE_R[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PCS_10GBR_CFG"                        , 0x00000000, 0x00000001, 0x0000000e, regs_within_PCS_10GBASE_R_PCS_10GBR_CFG},
    {"PCS_10GBR_STATUS"                     , 0x0000000e, 0x00000001, 0x00000002, regs_within_PCS_10GBASE_R_PCS_10GBR_STATUS},
    {"PCS_10GBR_HA_STATUS"                  , 0x00000010, 0x00000001, 0x0000000a, regs_within_PCS_10GBASE_R_PCS_10GBR_HA_STATUS},
    {"KR_FEC_CFG"                           , 0x0000001a, 0x00000001, 0x00000001, regs_within_PCS_10GBASE_R_KR_FEC_CFG},
    {"KR_FEC_THRESHOLD_CFG"                 , 0x0000001b, 0x00000001, 0x00000002, regs_within_PCS_10GBASE_R_KR_FEC_THRESHOLD_CFG},
    {"KR_FEC_HA_STATUS"                     , 0x0000001d, 0x00000001, 0x00000002, regs_within_PCS_10GBASE_R_KR_FEC_HA_STATUS},
    {"KR_FEC_STATUS"                        , 0x0000001f, 0x00000001, 0x00000003, regs_within_PCS_10GBASE_R_KR_FEC_STATUS},
    {"KR_FEC_CAPABILITY"                    , 0x00000022, 0x00000001, 0x00000001, regs_within_PCS_10GBASE_R_KR_FEC_CAPABILITY},
    {"EEE_TIMER_CFG"                        , 0x00000023, 0x00000001, 0x00000007, regs_within_PCS_10GBASE_R_EEE_TIMER_CFG},
    {"EEE_STATS"                            , 0x0000002a, 0x00000001, 0x00000003, regs_within_PCS_10GBASE_R_EEE_STATS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_HW_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_MODES"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_USXGMII_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_AM_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {"USXGMII_LFRF_SEQ"                     , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_USXGMII_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"USXGMII_RX_STATUS"                    , 0x00000000, 0x00000001, 0x00000001},
    {"USXGMII_RX_ERR_STATUS"                , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_PORT_CONF_QSGMII_CFG_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSGMII_CFG"                           , 0x00000000, 0x00000001, 0x00000001},
    {"QSGMII_STAT"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PORT_CONF[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"HW_CFG"                               , 0x00000000, 0x00000001, 0x00000001, regs_within_PORT_CONF_HW_CFG},
    {"USXGMII_CFG"                          , 0x00000001, 0x00000001, 0x00000003, regs_within_PORT_CONF_USXGMII_CFG},
    {"USXGMII_STAT"                         , 0x00000004, 0x00000001, 0x00000002, regs_within_PORT_CONF_USXGMII_STAT},
    {"QSGMII_CFG_STAT"                      , 0x00000006, 0x00000001, 0x00000002, regs_within_PORT_CONF_QSGMII_CFG_STAT},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QFWD_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SWITCH_PORT_MODE"                     , 0x00000000, 0x00000017, 0x00000001},
    {"FWD_CTRL"                             , 0x00000046, 0x00000001, 0x00000001},
    {"FRAME_COPY_CFG"                       , 0x00000047, 0x0000000c, 0x00000001},
    {"FWD_PRESS_DROP_CNT"                   , 0x00000053, 0x00000001, 0x00000001},
    {"AFWD_PRESS_DROP_CNT"                  , 0x00000054, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QFWD[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYSTEM"                               , 0x00000000, 0x00000001, 0x00000055, regs_within_QFWD_SYSTEM},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QRES_RES_WRED[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WRED_PROFILE"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QRES_RES_QOS_ADV[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WRED_GROUP"                           , 0x00000000, 0x00000017, 0x00000001},
    {"RES_QOS_MODE"                         , 0x00000046, 0x00000001, 0x00000001},
    {"RES_DLB_OFFSET"                       , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QRES_RES_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RES_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"RES_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"RES_STAT_CUR"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QRES[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"RES_WRED"                             , 0x00005000, 0x00000048, 0x00000001, regs_within_QRES_RES_WRED},
    {"RES_QOS_ADV"                          , 0x00005048, 0x00000001, 0x00000048, regs_within_QRES_RES_QOS_ADV},
    {"RES_CTRL"                             , 0x00000000, 0x00001400, 0x00000004, regs_within_QRES_RES_CTRL},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QSYS_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EEE_CFG"                              , 0x00000000, 0x00000012, 0x00000001},
    {"EEE_THRES"                            , 0x00000041, 0x00000001, 0x00000001},
    {"FRM_AGING"                            , 0x00000042, 0x00000001, 0x00000001},
    {"DP_MAP"                               , 0x00000043, 0x00000001, 0x00000001},
    {"STAT_CFG"                             , 0x00000044, 0x00000001, 0x00000001},
    {"IQUEUE_CFG"                           , 0x00000045, 0x00000012, 0x00000001},
    {"DBG_UTIL"                             , 0x00000086, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EVENTS_CORE"                          , 0x00000000, 0x00000001, 0x00000001},
    {"FWD_QHEAD"                            , 0x00000001, 0x00000017, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_PAUSE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PAUSE_CFG"                            , 0x00000000, 0x00000017, 0x00000001},
    {"PAUSE_TOT_CFG"                        , 0x00000046, 0x00000001, 0x00000001},
    {"ATOP"                                 , 0x00000047, 0x00000017, 0x00000001},
    {"FWD_PRESSURE"                         , 0x0000008d, 0x00000017, 0x00000001},
    {"ATOP_TOT_CFG"                         , 0x000000d3, 0x00000001, 0x00000001},
    {"PFC_CFG"                              , 0x000000d4, 0x00000017, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_MMGT_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MMGT_PORT_VIEW"                       , 0x00000000, 0x00000001, 0x00000001},
    {"MMGT_PORT_USE"                        , 0x00000001, 0x00000001, 0x00000001},
    {"MMGT_PRIO_USE"                        , 0x00000002, 0x00000008, 0x00000001},
    {"MMGT_IQ_STAT"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"MMGT_TAILDROP_CNT"                    , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_SOFDATA_POOL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SOFDATA_STAT_SHR"                     , 0x00000000, 0x00000001, 0x00000001},
    {"SOFDATA_STAT"                         , 0x00000001, 0x00000017, 0x00000001},
    {"SOFDATA_CFG"                          , 0x00000047, 0x00000017, 0x00000001},
    {"SOFDATA_WM_VAL"                       , 0x0000008d, 0x00000005, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_CALCFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CAL_AUTO"                             , 0x00000000, 0x00000003, 0x00000001},
    {"CAL_SEQ"                              , 0x00000007, 0x00000001, 0x00000001},
    {"CAL_SEQ_SEL_CFG"                      , 0x00000008, 0x00000001, 0x00000001},
    {"CAL_CTRL"                             , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_QSYS_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QSYS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYSTEM"                               , 0x00000000, 0x00000001, 0x00000087, regs_within_QSYS_SYSTEM},
#ifndef VTSS_RELEASE
    {"MISC"                                 , 0x00000087, 0x00000001, 0x00000018, regs_within_QSYS_MISC},
#endif
    {"PAUSE_CFG"                            , 0x0000009f, 0x00000001, 0x000000eb, regs_within_QSYS_PAUSE_CFG},
    {"MMGT_PORT"                            , 0x0000018a, 0x00000001, 0x0000000c, regs_within_QSYS_MMGT_PORT},
    {"SOFDATA_POOL"                         , 0x00000196, 0x00000001, 0x00000092, regs_within_QSYS_SOFDATA_POOL},
    {"CALCFG"                               , 0x00000228, 0x00000001, 0x0000000a, regs_within_QSYS_CALCFG},
    {"RAM_CTRL"                             , 0x00000232, 0x00000001, 0x00000001, regs_within_QSYS_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000233, 0x00000001, 0x00000004, regs_within_QSYS_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_REW_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OWN_UPSID"                            , 0x00000000, 0x00000001, 0x00000001},
    {"COMMON_CTRL"                          , 0x00000003, 0x00000001, 0x00000001},
    {"IFH_CTRL"                             , 0x00000004, 0x00000012, 0x00000001},
    {"IFH_CTRL_CPUVD"                       , 0x00000045, 0x00000001, 0x00000001},
    {"PORT_CTRL"                            , 0x00000046, 0x00000017, 0x00000001},
    {"RTAG_ETAG_CTRL"                       , 0x0000008c, 0x00000017, 0x00000001},
    {"TPID_CFG"                             , 0x000000d2, 0x00000003, 0x00000001},
    {"ES0_CTRL"                             , 0x000000d5, 0x00000001, 0x00000001},
    {"MIP_CTRL"                             , 0x000000d6, 0x00000001, 0x00000001},
    {"MIRROR_PROBE_CFG"                     , 0x000000d7, 0x00000003, 0x00000001},
    {"MIRROR_TAG_A_CFG"                     , 0x000000da, 0x00000003, 0x00000001},
    {"MIRROR_TAG_B_CFG"                     , 0x000000dd, 0x00000003, 0x00000001},
    {"DP_MAP"                               , 0x000000e0, 0x00000001, 0x00000001},
    {"DSCP_REMAP"                           , 0x000000e1, 0x00000040, 0x00000001},
    {"RLEG_CFG_0"                           , 0x00000121, 0x00000001, 0x00000001},
    {"RLEG_CFG_1"                           , 0x00000122, 0x00000001, 0x00000001},
    {"CNT_CTRL"                             , 0x00000123, 0x00000001, 0x00000001},
    {"STICKY_EVENT_COUNT"                   , 0x00000124, 0x00000001, 0x00000001},
    {"STICKY_EVENT_CNT_MASK_CFG"            , 0x00000125, 0x00000001, 0x00000001},
    {"STICKY_EVENT"                         , 0x00000126, 0x00000001, 0x00000001},
    {"GCPU_CFG"                             , 0x00000127, 0x00000008, 0x00000001},
    {"VSTAX_PORT_GRP_CFG"                   , 0x0000012f, 0x00000002, 0x00000001},
    {"GCPU_TAG_CFG"                         , 0x00000131, 0x00000002, 0x00000001},
    {"MIP_STICKY_EVENT"                     , 0x00000133, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MAP_RES_A[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAP_VAL_A"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MAP_RES_B[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAP_VAL_B"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PORT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_VLAN_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PCP_MAP_DE0"                          , 0x00000001, 0x00000008, 0x00000001},
    {"PCP_MAP_DE1"                          , 0x00000009, 0x00000008, 0x00000001},
    {"DEI_MAP_DE0"                          , 0x00000011, 0x00000008, 0x00000001},
    {"DEI_MAP_DE1"                          , 0x00000019, 0x00000008, 0x00000001},
    {"TAG_CTRL"                             , 0x00000021, 0x00000001, 0x00000001},
    {"DSCP_MAP"                             , 0x00000022, 0x00000001, 0x00000001},
    {"PTP_MODE_CFG"                         , 0x00000023, 0x00000002, 0x00000001},
    {"PTP_MISC_CFG"                         , 0x00000025, 0x00000001, 0x00000001},
    {"PTP_EDLY_CFG"                         , 0x00000026, 0x00000001, 0x00000001},
    {"PTP_EDLY_CFG1"                        , 0x00000027, 0x00000001, 0x00000001},
    {"PTP_IDLY1_CFG"                        , 0x00000028, 0x00000001, 0x00000001},
    {"PTP_IDLY1_CFG1"                       , 0x00000029, 0x00000001, 0x00000001},
    {"PTP_IDLY2_CFG"                        , 0x0000002a, 0x00000001, 0x00000001},
    {"PTP_IDLY2_CFG1"                       , 0x0000002b, 0x00000001, 0x00000001},
    {"PTP_SMAC_LOW"                         , 0x0000002c, 0x00000001, 0x00000001},
    {"PTP_SMAC_HIGH"                        , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MIP_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIP_CFG"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CCM_HMO_CTRL"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MIP_VID_CTRL"                         , 0x00000002, 0x00000001, 0x00000001},
    {"LBM_MAC_HIGH"                         , 0x00000003, 0x00000001, 0x00000001},
    {"LBM_MAC_LOW"                          , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_MAC_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_TBL_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"EACL_MAC_HIGH"                        , 0x00000001, 0x00000001, 0x00000001},
    {"EACL_MAC_LOW"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_ISDX_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COS_CTRL"                             , 0x00000000, 0x00000003, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PTP_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CF_TOO_BIG_STICKY"                    , 0x00000000, 0x00000001, 0x00000001},
    {"PTP_RSRV_NOT_ZERO"                    , 0x00000003, 0x00000001, 0x00000001},
    {"PTP_GEN_STAMP_FMT"                    , 0x00000006, 0x00000004, 0x00000001},
    {"PTP_DBG"                              , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_ENCAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MPLS_ENCAP_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"LL_DMAC_MSB"                          , 0x00000001, 0x00000001, 0x00000001},
    {"LL_DMAC_LSB"                          , 0x00000002, 0x00000001, 0x00000001},
    {"LL_SMAC_MSB"                          , 0x00000003, 0x00000001, 0x00000001},
    {"LL_SMAC_LSB"                          , 0x00000004, 0x00000001, 0x00000001},
    {"LL_ETYPE"                             , 0x00000005, 0x00000001, 0x00000001},
    {"LL_TAG_CFG"                           , 0x00000006, 0x00000001, 0x00000001},
    {"LL_TAG_VAL"                           , 0x00000007, 0x00000002, 0x00000001},
    {"LL_TAG_REMARK_CFG"                    , 0x00000009, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_VMID[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RLEG_CTRL"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PTP_SEQ_NO[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PTP_SEQ_NO"                           , 0x00000000, 0x00000400, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_BUSPARITY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BUSPAR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_VOE_SRV_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SRV_LM_CNT_LSB"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_VOE_PORT_LM_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_LM_CNT_LSB"                      , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_FRM_CNT_LSB"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_MSB"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_BYTE_CNT_LSB"                    , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_OAM_PDU_MOD_CONT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TEMP_CNT_REG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"LM_CNT_FRAME"                         , 0x00000001, 0x00000001, 0x00000001},
    {"CCM_LM_INFO_REG"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CCM_LM_TX_B_REG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"CCM_LM_RX_B_REG"                      , 0x00000004, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_PDU_MOD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DM_PTP_DOMAIN_CFG"                    , 0x00000000, 0x00000012, 0x00000001},
    {"PTP_NTP_OFFSET_CFG"                   , 0x00000041, 0x00000003, 0x00000001},
    {"RD_LAST_PORT_LM_CNT_LSB"              , 0x00000044, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_FRM_CNT_LSB"             , 0x00000045, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_MSB"            , 0x00000046, 0x00000001, 0x00000001},
    {"RD_LAST_PORT_BYTE_CNT_LSB"            , 0x00000047, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_GPTP_DOM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GM_ITS"                               , 0x00000000, 0x00000001, 0x00000001},
    {"GM_IORG_SEC_MSB"                      , 0x00000001, 0x00000001, 0x00000001},
    {"GM_IORG_SEC_LSB"                      , 0x00000002, 0x00000001, 0x00000001},
    {"GM_IORG_NSEC"                         , 0x00000003, 0x00000001, 0x00000001},
    {"GM_ICF_MSB"                           , 0x00000004, 0x00000001, 0x00000001},
    {"GM_ICF_LSB"                           , 0x00000005, 0x00000001, 0x00000001},
    {"GM_ICF_SUB"                           , 0x00000006, 0x00000001, 0x00000001},
    {"GM_RATERATIO"                         , 0x00000007, 0x00000001, 0x00000001},
    {"PTP_CLOCK_ID_MSB"                     , 0x00000008, 0x00000001, 0x00000001},
    {"PTP_CLOCK_ID_LSB"                     , 0x00000009, 0x00000001, 0x00000001},
    {"PTP_SRC_PORT_CFG"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"GM_DELAY"                             , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_REW_GPTP_COMMON_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GPTP_NRR_CFG"                         , 0x00000000, 0x00000014, 0x00000001},
    {"GPTP_PORTID_CFG"                      , 0x00000014, 0x00000014, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_REW[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00001948, 0x00000001, 0x00000134, regs_within_REW_COMMON},
    {"MAP_RES_A"                            , 0x00000600, 0x00000200, 0x00000001, regs_within_REW_MAP_RES_A},
    {"MAP_RES_B"                            , 0x00001400, 0x00000200, 0x00000001, regs_within_REW_MAP_RES_B},
    {"PORT"                                 , 0x00000000, 0x00000017, 0x00000040, regs_within_REW_PORT},
    {"MIP_TBL"                              , 0x000005c0, 0x00000008, 0x00000008, regs_within_REW_MIP_TBL},
    {"MAC_TBL"                              , 0x00001240, 0x00000010, 0x00000004, regs_within_REW_MAC_TBL},
    {"ISDX_TBL"                             , 0x00000800, 0x00000100, 0x00000004, regs_within_REW_ISDX_TBL},
    {"PTP_MISC"                             , 0x000012df, 0x00000001, 0x0000000b, regs_within_REW_PTP_MISC},
    {"ENCAP"                                , 0x00001600, 0x00000020, 0x00000010, regs_within_REW_ENCAP},
    {"VMID"                                 , 0x000012c0, 0x0000001f, 0x00000001, regs_within_REW_VMID},
    {"PTP_SEQ_NO"                           , 0x00000c00, 0x00000001, 0x00000400, regs_within_REW_PTP_SEQ_NO},
    {"BUSPARITY"                            , 0x000012ea, 0x00000001, 0x00000001, regs_within_REW_BUSPARITY},
    {"VOE_SRV_LM_CNT"                       , 0x00001300, 0x000000c0, 0x00000001, regs_within_REW_VOE_SRV_LM_CNT},
    {"VOE_PORT_LM_CNT"                      , 0x00001000, 0x00000090, 0x00000004, regs_within_REW_VOE_PORT_LM_CNT},
#ifndef VTSS_RELEASE
    {"OAM_PDU_MOD_CONT"                     , 0x00001800, 0x00000029, 0x00000008, regs_within_REW_OAM_PDU_MOD_CONT},
#endif
    {"PDU_MOD_CFG"                          , 0x00001a7c, 0x00000001, 0x00000048, regs_within_REW_PDU_MOD_CFG},
    {"RAM_CTRL"                             , 0x000012eb, 0x00000001, 0x00000001, regs_within_REW_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x000012ec, 0x00000001, 0x00000004, regs_within_REW_COREMEM},
#endif
    {"GPTP_DOM"                             , 0x00001280, 0x00000004, 0x00000010, regs_within_REW_GPTP_DOM},
    {"GPTP_COMMON_CFG"                      , 0x000013c0, 0x00000001, 0x00000028, regs_within_REW_GPTP_COMMON_CFG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_KR_PMD_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_PMD_CTRL"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_KR_PMD_STS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"KR_PMD_STS"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_COEF_UPD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_COEF_UPD"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_STS_RPT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_STS_RPT"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LD_COEF_UPD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LD_COEF_UPD"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LD_STS_RPT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LD_STS_RPT"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_CLK_EN[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CLK_EN"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_TMR_HOLD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TMR_HOLD"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_TR_CFG0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TR_CFG0"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_FRCNT_BER[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FRCNT_BER"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_TR_FRSENT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TR_FRSENT"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_TR_ERRCNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TR_ERRCNT"                            , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_CFG0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_CFG0"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_STS0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_STS0"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LD_ADV[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LD_ADV0"                              , 0x00000000, 0x00000001, 0x00000001},
    {"LD_ADV1"                              , 0x00000001, 0x00000001, 0x00000001},
    {"LD_ADV2"                              , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_BP0[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_BP0"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_BP1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_BP1"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_BP2[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_BP2"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LD_NP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LD_NP0"                               , 0x00000000, 0x00000001, 0x00000001},
    {"LD_NP1"                               , 0x00000001, 0x00000001, 0x00000001},
    {"LD_NP2"                               , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_NP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_NP0"                               , 0x00000000, 0x00000001, 0x00000001},
    {"LP_NP1"                               , 0x00000001, 0x00000001, 0x00000001},
    {"LP_NP2"                               , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_BP_ETH_STS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BP_ETH_STS"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_CFG1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_CFG1"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_BL_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BL_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AW_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AW_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LF_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LF_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_FR_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FR_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_LP_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LP_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_TR_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TR_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_PD_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PD_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_WT_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WT_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_MW_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MW_TMR"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_GEN0_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GEN0_TMR"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_GEN1_TMR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GEN1_TMR"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_HIST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_HIST"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_SM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_SM"                                , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_AN_STS1[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_STS1"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_FW_MSG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FW_MSG"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_FW_REQ[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FW_REQ"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_IRQ_VEC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IRQ_VEC"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_IP_KRANEG_IRQ_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IRQ_MASK"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_IP_KRANEG[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"KR_PMD_CTRL"                          , 0x00000196, 0x00000001, 0x00000001, regs_within_IP_KRANEG_KR_PMD_CTRL},
    {"KR_PMD_STS"                           , 0x00000197, 0x00000001, 0x00000001, regs_within_IP_KRANEG_KR_PMD_STS},
    {"LP_COEF_UPD"                          , 0x00000198, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_COEF_UPD},
    {"LP_STS_RPT"                           , 0x00000199, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_STS_RPT},
    {"LD_COEF_UPD"                          , 0x0000019a, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LD_COEF_UPD},
    {"LD_STS_RPT"                           , 0x0000019b, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LD_STS_RPT},
    {"CLK_EN"                               , 0x00001100, 0x00000001, 0x00000001, regs_within_IP_KRANEG_CLK_EN},
    {"TMR_HOLD"                             , 0x00001101, 0x00000001, 0x00000001, regs_within_IP_KRANEG_TMR_HOLD},
    {"TR_CFG0"                              , 0x00001102, 0x00000001, 0x00000001, regs_within_IP_KRANEG_TR_CFG0},
    {"FRCNT_BER"                            , 0x00001103, 0x00000001, 0x00000001, regs_within_IP_KRANEG_FRCNT_BER},
    {"TR_FRSENT"                            , 0x00001104, 0x00000001, 0x00000001, regs_within_IP_KRANEG_TR_FRSENT},
    {"TR_ERRCNT"                            , 0x00001105, 0x00000001, 0x00000001, regs_within_IP_KRANEG_TR_ERRCNT},
    {"AN_CFG0"                              , 0x00000000, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_CFG0},
    {"AN_STS0"                              , 0x00000001, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_STS0},
    {"LD_ADV"                               , 0x00000010, 0x00000001, 0x00000003, regs_within_IP_KRANEG_LD_ADV},
    {"LP_BP0"                               , 0x00000013, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_BP0},
    {"LP_BP1"                               , 0x00000014, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_BP1},
    {"LP_BP2"                               , 0x00000015, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_BP2},
    {"LD_NP"                                , 0x00000016, 0x00000001, 0x00000003, regs_within_IP_KRANEG_LD_NP},
    {"LP_NP"                                , 0x00000019, 0x00000001, 0x00000004, regs_within_IP_KRANEG_LP_NP},
    {"BP_ETH_STS"                           , 0x00000030, 0x00000001, 0x00000001, regs_within_IP_KRANEG_BP_ETH_STS},
    {"AN_CFG1"                              , 0x00001000, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_CFG1},
    {"BL_TMR"                               , 0x00001010, 0x00000001, 0x00000001, regs_within_IP_KRANEG_BL_TMR},
    {"AW_TMR"                               , 0x00001012, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AW_TMR},
    {"LF_TMR"                               , 0x00001014, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LF_TMR},
    {"FR_TMR"                               , 0x00001016, 0x00000001, 0x00000001, regs_within_IP_KRANEG_FR_TMR},
    {"LP_TMR"                               , 0x00001018, 0x00000001, 0x00000001, regs_within_IP_KRANEG_LP_TMR},
    {"TR_TMR"                               , 0x0000101a, 0x00000001, 0x00000001, regs_within_IP_KRANEG_TR_TMR},
    {"PD_TMR"                               , 0x0000101c, 0x00000001, 0x00000001, regs_within_IP_KRANEG_PD_TMR},
    {"WT_TMR"                               , 0x00001024, 0x00000001, 0x00000001, regs_within_IP_KRANEG_WT_TMR},
    {"MW_TMR"                               , 0x00001026, 0x00000001, 0x00000001, regs_within_IP_KRANEG_MW_TMR},
    {"GEN0_TMR"                             , 0x00001028, 0x00000001, 0x00000001, regs_within_IP_KRANEG_GEN0_TMR},
    {"GEN1_TMR"                             , 0x0000102a, 0x00000001, 0x00000001, regs_within_IP_KRANEG_GEN1_TMR},
#ifndef VTSS_RELEASE
    {"AN_HIST"                              , 0x00001030, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_HIST},
#endif
    {"AN_SM"                                , 0x00001031, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_SM},
    {"AN_STS1"                              , 0x00001032, 0x00000001, 0x00000001, regs_within_IP_KRANEG_AN_STS1},
    {"FW_MSG"                               , 0x00001040, 0x00000001, 0x00000001, regs_within_IP_KRANEG_FW_MSG},
    {"FW_REQ"                               , 0x00001041, 0x00000001, 0x00000001, regs_within_IP_KRANEG_FW_REQ},
    {"IRQ_VEC"                              , 0x00001042, 0x00000001, 0x00000001, regs_within_IP_KRANEG_IRQ_VEC},
    {"IRQ_MASK"                             , 0x00001043, 0x00000001, 0x00000001, regs_within_IP_KRANEG_IRQ_MASK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SD_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_CFG"                               , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SYNC_ETH_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SYNC_ETH_SD_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_KR_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SD_KR_ANEG_MODE"                      , 0x00000000, 0x00000001, 0x00000001},
    {"KR_DATA_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_CFG_STAT_FX100[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MISC"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"STICKY_BITS"                          , 0x00000001, 0x00000001, 0x00000001},
    {"EDGE_CFG"                             , 0x00000002, 0x00000001, 0x00000001},
    {"LOCK_PERIOD"                          , 0x00000003, 0x00000001, 0x00000001},
    {"LOCK_PERIOD_PTR_ADJ_SUM_ABS_THRES"    , 0x00000004, 0x00000001, 0x00000001},
    {"LOCK_PERIOD_PTR_ADJ_CNT_THRES"        , 0x00000005, 0x00000001, 0x00000001},
    {"FILTER_CFG"                           , 0x00000006, 0x00000002, 0x00000001},
    {"M_CTRL"                               , 0x00000008, 0x00000001, 0x00000001},
    {"M_STAT_MISC"                          , 0x00000009, 0x00000001, 0x00000001},
    {"M_STAT_SD_ONE_CNT"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"M_STAT_FX_ONE_CNT"                    , 0x0000000b, 0x00000001, 0x00000001},
    {"M_STAT_FILTER_MATCH_CNT"              , 0x0000000c, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SD_LANE_TARGET_SICR_SD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SICR_SD_CFG"                          , 0x00000000, 0x00000001, 0x00000001},
    {"SICR_SD_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"DIGITAL_TEST"                         , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SD_LANE_TARGET[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SD_CFG"                               , 0x00000000, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SD_CFG},
    {"SYNC_ETH_CFG"                         , 0x00000001, 0x00000001, 0x00000001, regs_within_SD_LANE_TARGET_SYNC_ETH_CFG},
#ifndef VTSS_RELEASE
    {"KR_CFG"                               , 0x00000002, 0x00000001, 0x00000002, regs_within_SD_LANE_TARGET_KR_CFG},
#endif
    {"CFG_STAT_FX100"                       , 0x00000004, 0x00000001, 0x0000000e, regs_within_SD_LANE_TARGET_CFG_STAT_FX100},
    {"SICR_SD"                              , 0x00000012, 0x00000001, 0x00000003, regs_within_SD_LANE_TARGET_SICR_SD},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SICR_SERDES_PMAGF22FDXCL1BA1_WRAPPER_CORE_REGMAP_WDESC_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ARB_BYP_0"                            , 0x00000001, 0x00000001, 0x00000001},
    {"ARB_MON_0"                            , 0x00000002, 0x00000001, 0x00000001},
    {"DTEST0_0"                             , 0x00000003, 0x00000001, 0x00000001},
    {"DTEST1_0"                             , 0x00000004, 0x00000001, 0x00000001},
    {"HM_MONA_0"                            , 0x00000005, 0x00000001, 0x00000001},
    {"HM_MONA_1"                            , 0x00000006, 0x00000001, 0x00000001},
    {"HM_MONA_2"                            , 0x00000007, 0x00000001, 0x00000001},
    {"HM_MONA_3"                            , 0x00000008, 0x00000001, 0x00000001},
    {"JTAGA_0"                              , 0x00000009, 0x00000001, 0x00000001},
    {"LANEA_DATAPATH_0"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"LANEA_DRIVER_0"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"LANEA_DRIVER_1"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"LANEA_POWERDOWN_0"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"LANEA_PRESDET_0"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"LANEA_RFD_0"                          , 0x0000000f, 0x00000001, 0x00000001},
    {"LANEA_RFD_STATUS_0"                   , 0x00000010, 0x00000001, 0x00000001},
    {"LANEA_RFDDIV_0"                       , 0x00000011, 0x00000001, 0x00000001},
    {"LANEA_TEST1_0"                        , 0x00000012, 0x00000001, 0x00000001},
    {"LANEA_TEST2_0"                        , 0x00000013, 0x00000001, 0x00000001},
    {"LANEA_TEST2_1"                        , 0x00000014, 0x00000001, 0x00000001},
    {"LANEA_TEST3_0"                        , 0x00000015, 0x00000001, 0x00000001},
    {"LANEA_TEST4_0"                        , 0x00000016, 0x00000001, 0x00000001},
    {"LANEA_TEST5_0"                        , 0x00000017, 0x00000001, 0x00000001},
    {"LANEA_TRIM_0"                         , 0x00000018, 0x00000001, 0x00000001},
    {"LANEA_TXPWR_CTRL_0"                   , 0x00000019, 0x00000001, 0x00000001},
    {"RXA_CDR_CTLE_0"                       , 0x0000001a, 0x00000001, 0x00000001},
    {"RXA_CDR_DIVIDERS_0"                   , 0x0000001b, 0x00000001, 0x00000001},
    {"RXA_CTLE_CTRL_0"                      , 0x0000001c, 0x00000001, 0x00000001},
    {"RXA_CTLE_OFFSET_0"                    , 0x0000001d, 0x00000001, 0x00000001},
    {"RXA_CTLE_OFFSET_1"                    , 0x0000001e, 0x00000001, 0x00000001},
    {"RXA_D10CLK_0"                         , 0x0000001f, 0x00000001, 0x00000001},
    {"RXA_DCCALIBRATION_0"                  , 0x00000020, 0x00000001, 0x00000001},
    {"RXA_DESCAL_CFG_0"                     , 0x00000021, 0x00000001, 0x00000001},
    {"RXA_DESCAL_CFG_1"                     , 0x00000022, 0x00000001, 0x00000001},
    {"RXA_DESCAL_CMR_0"                     , 0x00000023, 0x00000001, 0x00000001},
    {"RXA_DESCAL_ENABLES_0"                 , 0x00000024, 0x00000001, 0x00000001},
    {"RXA_DESCAL_FSD_0"                     , 0x00000025, 0x00000001, 0x00000001},
    {"RXA_DESCAL_MON_0"                     , 0x00000026, 0x00000001, 0x00000001},
    {"RXA_DESCAL_OVR_0"                     , 0x00000027, 0x00000001, 0x00000001},
    {"RXA_DESCAL_RESULT_0"                  , 0x00000028, 0x00000001, 0x00000001},
    {"RXA_DESCAL_RSLT_0"                    , 0x00000029, 0x00000001, 0x00000001},
    {"RXA_DESCAL_STS_0"                     , 0x0000002a, 0x00000001, 0x00000001},
    {"RXA_DFEEM_CTLE_0"                     , 0x0000002b, 0x00000001, 0x00000001},
    {"RXA_DFEEM_CTRL_0"                     , 0x0000002c, 0x00000001, 0x00000001},
    {"RXA_DFEEM_TAPCTRL_0"                  , 0x0000002d, 0x00000001, 0x00000001},
    {"RXA_EM_CFG_0"                         , 0x0000002e, 0x00000001, 0x00000001},
    {"RXA_EM_STS_0"                         , 0x0000002f, 0x00000001, 0x00000001},
    {"RXA_FREQUENCY_DET_0"                  , 0x00000030, 0x00000001, 0x00000001},
    {"RXA_FREQUENCY_DET_1"                  , 0x00000031, 0x00000001, 0x00000001},
    {"RXA_LOS_0"                            , 0x00000032, 0x00000001, 0x00000001},
    {"RXA_PHCTRL_0"                         , 0x00000033, 0x00000001, 0x00000001},
    {"RXA_SIGNAL_DETECT_0"                  , 0x00000034, 0x00000001, 0x00000001},
    {"RXA_SIGNALDETECT_0"                   , 0x00000035, 0x00000001, 0x00000001},
    {"RXA_SIGNALDETECT_RESULT_0"            , 0x00000036, 0x00000001, 0x00000001},
    {"RXCAL_MAN_RXCALA_0"                   , 0x00000037, 0x00000001, 0x00000001},
    {"RXCAL_MON_CALTIMEA_0"                 , 0x00000038, 0x00000001, 0x00000001},
    {"RXCAL_MON_CHALGNA_0"                  , 0x00000039, 0x00000001, 0x00000001},
    {"RXCAL_MON_CTLEA_0"                    , 0x0000003a, 0x00000001, 0x00000001},
    {"RXCAL_MON_DCOSCALA_0"                 , 0x0000003b, 0x00000001, 0x00000001},
    {"RXCAL_MON_DCOSCALA_1"                 , 0x0000003c, 0x00000001, 0x00000001},
    {"RXCAL_MON_DFEA_0"                     , 0x0000003d, 0x00000001, 0x00000001},
    {"RXCAL_MON_DFEA_1"                     , 0x0000003e, 0x00000001, 0x00000001},
    {"RXCAL_MON_EYEA_0"                     , 0x0000003f, 0x00000001, 0x00000001},
    {"RXCAL_MON_EYEA_1"                     , 0x00000040, 0x00000001, 0x00000001},
    {"RXCAL_MON_HMIFA_0"                    , 0x00000041, 0x00000001, 0x00000001},
    {"RXCAL_MON_HMIFA_1"                    , 0x00000042, 0x00000001, 0x00000001},
    {"RXCAL_MON_HMIFA_2"                    , 0x00000043, 0x00000001, 0x00000001},
    {"RXCAL_MON_HMIFA_3"                    , 0x00000044, 0x00000001, 0x00000001},
    {"RXCAL_MON_HMIFA_4"                    , 0x00000045, 0x00000001, 0x00000001},
    {"RXCAL_MON_RXCALA_0"                   , 0x00000046, 0x00000001, 0x00000001},
    {"RXCAL_MON_STSA_0"                     , 0x00000047, 0x00000001, 0x00000001},
    {"RXCAL_OLTOL_0"                        , 0x00000048, 0x00000001, 0x00000001},
    {"RXCAL_RXCAL_CTRLA_0"                  , 0x00000049, 0x00000001, 0x00000001},
    {"RXCAL_RXCAL_CTRLA_1"                  , 0x0000004a, 0x00000001, 0x00000001},
    {"RXCAL_RXCAL_CTRLA_2"                  , 0x0000004b, 0x00000001, 0x00000001},
    {"RXCAL_RXCAL_CTRLA_3"                  , 0x0000004c, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_CHALGNA_0"                 , 0x0000004d, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_CTLEA_0"                   , 0x0000004e, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_CTLEA_1"                   , 0x0000004f, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_DCOSCALA_0"                , 0x00000050, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_DFEA_0"                    , 0x00000051, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_EYEA_0"                    , 0x00000052, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_EYEA_1"                    , 0x00000053, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_EYEA_2"                    , 0x00000054, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_HMIFA_0"                   , 0x00000055, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_RXCALA_0"                  , 0x00000056, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_RXCALA_1"                  , 0x00000057, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_RXCALA_2"                  , 0x00000058, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_RXCALA_3"                  , 0x00000059, 0x00000001, 0x00000001},
    {"RXCAL_TRIM_RXCALA_4"                  , 0x0000005a, 0x00000001, 0x00000001},
    {"TOP_PD_RST_0"                         , 0x0000005b, 0x00000001, 0x00000001},
    {"TXA_DRVR_FSM_0"                       , 0x0000005c, 0x00000001, 0x00000001},
    {"TXA_DRVR_FSM_RSP_0"                   , 0x0000005d, 0x00000001, 0x00000001},
    {"TXA_FIXED_DATA_1"                     , 0x0000005e, 0x00000001, 0x00000001},
    {"TXA_FIXED_DATA_2"                     , 0x0000005f, 0x00000001, 0x00000001},
    {"TXPLL_CONTROL_0"                      , 0x00000060, 0x00000001, 0x00000001},
    {"TXPLL_DIVIDER_0"                      , 0x00000061, 0x00000001, 0x00000001},
    {"TXPLL_DIVIDER_1"                      , 0x00000062, 0x00000001, 0x00000001},
    {"TXPLL_DIVIDER_2"                      , 0x00000063, 0x00000001, 0x00000001},
    {"TXPLL_REFCLK_CTRL_0"                  , 0x00000064, 0x00000001, 0x00000001},
    {"TXPLL_STATUS_0"                       , 0x00000065, 0x00000001, 0x00000001},
    {"TXPLL_TEST_0"                         , 0x00000066, 0x00000001, 0x00000001},
    {"TXPLL_TEST_STS_0"                     , 0x00000067, 0x00000001, 0x00000001},
    {"ZXCAL_OLTOL_0"                        , 0x00000068, 0x00000001, 0x00000001},
    {"ZZRXA_CTLE_H1H2_0"                    , 0x00000069, 0x00000001, 0x00000001},
    {"ZZRXA_CTLE_H1H2_STATUS_0"             , 0x0000006a, 0x00000001, 0x00000001},
    {"ZZRX_SHARED_CTLE_USER_0"              , 0x0000006b, 0x00000001, 0x00000001},
    {"ZZRX_SHARED_CTLE_USER_1"              , 0x0000006c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SICR_SERDES[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PMAGF22FDXCL1BA1_WRAPPER_CORE_REGMAP_WDESC_REGISTERS", 0x00000000, 0x00000001, 0x0000006c, regs_within_SICR_SERDES_PMAGF22FDXCL1BA1_WRAPPER_CORE_REGMAP_WDESC_REGISTERS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_IEEE_PMA_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CONTROL_1"                            , 0x00000000, 0x00000001, 0x00000001},
    {"STATUS_1"                             , 0x00000001, 0x00000001, 0x00000001},
    {"DEVICE_IDENTIFIER_1"                  , 0x00000002, 0x00000001, 0x00000001},
    {"DEVICE_IDENTIFIER_2"                  , 0x00000003, 0x00000001, 0x00000001},
    {"SPEED_ABILITY"                        , 0x00000004, 0x00000001, 0x00000001},
    {"DEVICES_IN_PACKAGE_1"                 , 0x00000005, 0x00000001, 0x00000001},
    {"DEVICES_IN_PACKAGE_2"                 , 0x00000006, 0x00000001, 0x00000001},
    {"CONTROL_2"                            , 0x00000007, 0x00000001, 0x00000001},
    {"STATUS_2"                             , 0x00000008, 0x00000001, 0x00000001},
    {"PMD_TRANSMIT_DISABLE"                 , 0x00000009, 0x00000001, 0x00000001},
    {"PMD_RECEIVE_SIGNAL_DETECT"            , 0x0000000a, 0x00000001, 0x00000001},
    {"EXTENDED_ABILITY"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"PACKAGE_IDENTIFIER_1"                 , 0x0000000e, 0x00000001, 0x00000001},
    {"PACKAGE_IDENTIFIER_2"                 , 0x0000000f, 0x00000001, 0x00000001},
    {"BASE_T1_PMA_PMD_EXTENDED_ABILITY"     , 0x00000012, 0x00000001, 0x00000001},
    {"BASE_T1_PMA_PMD_CONTROL"              , 0x00000234, 0x00000001, 0x00000001},
    {"E100BASE_T1_PMA_PMD_TEST_CONTROL"     , 0x00000236, 0x00000001, 0x00000001},
    {"E1000BASE_T1_PMA_CONTROL"             , 0x00000240, 0x00000001, 0x00000001},
    {"E1000BASE_T1_PMA_STATUS"              , 0x00000241, 0x00000001, 0x00000001},
    {"E1000BASE_T1_TRAINING"                , 0x00000242, 0x00000001, 0x00000001},
    {"E1000BASE_T1_LINK_PARTNER_TRAINING"   , 0x00000243, 0x00000001, 0x00000001},
    {"E1000BASE_T1_TEST_CONTROL"            , 0x00000244, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_ECMT1_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LDRV_ENFORCE"                         , 0x00000000, 0x00000001, 0x00000001},
    {"LDRV_MAN_0"                           , 0x00000001, 0x00000001, 0x00000001},
    {"LDRV_MAN_1"                           , 0x00000002, 0x00000001, 0x00000001},
    {"LDRV_CAL_CONFIG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"CM_CLAMP_CONFIG"                      , 0x00000004, 0x00000001, 0x00000001},
    {"CM_CLAMP_ADAPT_CONFIG"                , 0x00000005, 0x00000001, 0x00000001},
    {"CM_CLAMP_STATUS"                      , 0x00000006, 0x00000001, 0x00000001},
    {"LDRV_TIMER"                           , 0x00000007, 0x00000001, 0x00000001},
    {"LDRV_MUX"                             , 0x00000008, 0x00000001, 0x00000001},
    {"LDRV_RESCAL"                          , 0x00000009, 0x00000001, 0x00000001},
    {"LDRV_CAL_CH1_CH2"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"ANA_TESTMUX"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"ESD_STATUS"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"ESD_EVENT"                            , 0x0000000d, 0x00000001, 0x00000001},
    {"ESD_CONTROL"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"CABLE_DIAG_CONFIG"                    , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_E100T1_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E100M_ADPLL_CFG_0"                    , 0x00000000, 0x00000001, 0x00000001},
    {"E100M_ADPLL_CFG_1"                    , 0x00000001, 0x00000001, 0x00000001},
    {"E100M_ADPLL_STATUS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"E100M_ADPLL_STATUS_CAPTURE"           , 0x00000003, 0x00000001, 0x00000001},
    {"E100M_ADPLL_STARTUP"                  , 0x00000004, 0x00000001, 0x00000001},
    {"E100M_ADPLL_BIST_STATUS"              , 0x00000005, 0x00000001, 0x00000001},
    {"E100M_FBIST_CONTROL"                  , 0x00000007, 0x00000001, 0x00000001},
    {"E100M_FBIST_STATUS"                   , 0x00000008, 0x00000001, 0x00000001},
    {"E100M_ADC_CONTROL"                    , 0x00000009, 0x00000001, 0x00000001},
    {"E100M_ADC_CALIBRATION"                , 0x0000000a, 0x00000001, 0x00000001},
    {"E100M_ADC_STATUS"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"E100M_ADC_OUTPUT"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"E100M_ADC_STARTUP"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"E100M_ADC_POWER_SUPPLY"               , 0x0000000e, 0x00000001, 0x00000001},
    {"E100M_TCLK_CONTROL"                   , 0x0000000f, 0x00000001, 0x00000001},
    {"E100M_PMD_CTRL_STATUS"                , 0x00000010, 0x00000001, 0x00000001},
    {"E100M_PMD_FAIL_STATUS"                , 0x00000011, 0x00000001, 0x00000001},
    {"E100M_PMD_FAIL_CONTROL"               , 0x00000012, 0x00000001, 0x00000001},
    {"E100M_PI_TEST"                        , 0x00000013, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_0"                 , 0x00000018, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_1"                 , 0x00000019, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_4"                 , 0x0000001a, 0x00000001, 0x00000001},
    {"E100M_LDRV_CODE_SELECT_0"             , 0x0000001b, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_2"                 , 0x0000001c, 0x00000001, 0x00000001},
    {"E100M_LDRV_CODE_SELECT_1"             , 0x0000001d, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_3"                 , 0x0000001e, 0x00000001, 0x00000001},
    {"E100M_LDRV_CODE_SELECT_2"             , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_E1000T1_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E1000M_LCPLL_CFG_0"                   , 0x00000000, 0x00000001, 0x00000001},
    {"E1000M_LCPLL_CFG_1"                   , 0x00000001, 0x00000001, 0x00000001},
    {"E1000M_LCPLL_STARTUP"                 , 0x00000002, 0x00000001, 0x00000001},
    {"E1000M_LCPLL_STATUS"                  , 0x00000003, 0x00000001, 0x00000001},
    {"E1000M_LCPLL_STATUS_CAPTURE"          , 0x00000004, 0x00000001, 0x00000001},
    {"E1000M_LCPLL_BIST_STATUS"             , 0x00000005, 0x00000001, 0x00000001},
    {"E1000M_FBIST_CONTROL"                 , 0x00000006, 0x00000001, 0x00000001},
    {"E1000M_FBIST_STATUS"                  , 0x00000007, 0x00000001, 0x00000001},
    {"E1000M_ADC_CONTROL"                   , 0x00000008, 0x00000001, 0x00000001},
    {"E1000M_ADC_STARTUP"                   , 0x00000009, 0x00000001, 0x00000001},
    {"E1000M_ADC_CALIBRATION"               , 0x0000000a, 0x00000001, 0x00000001},
    {"E1000M_ADC_CALIBRATION_OT_OW"         , 0x0000000b, 0x00000001, 0x00000001},
    {"E1000M_ADC_OC_RESULT_0TO3"            , 0x0000000c, 0x00000001, 0x00000001},
    {"E1000M_ADC_OC_RESULT_4"               , 0x0000000d, 0x00000001, 0x00000001},
    {"E1000M_ADC_STATUS"                    , 0x0000000e, 0x00000001, 0x00000001},
    {"E1000M_ADC_OUTPUT"                    , 0x0000000f, 0x00000001, 0x00000001},
    {"E1000M_TCLK125_CONTROL"               , 0x00000011, 0x00000001, 0x00000001},
    {"E1000M_PMD_CTRL_STATUS"               , 0x00000012, 0x00000001, 0x00000001},
    {"E1000M_PMD_FAIL_STATUS"               , 0x00000013, 0x00000001, 0x00000001},
    {"E1000M_PI_TEST"                       , 0x00000014, 0x00000001, 0x00000001},
    {"E1000M_LDRV_SET_MUX_0"                , 0x00000015, 0x00000001, 0x00000001},
    {"E1000M_LDRV_SET_MUX_1"                , 0x00000016, 0x00000001, 0x00000001},
    {"E1000M_LDRV_SET_MUX_EDGE"             , 0x00000017, 0x00000001, 0x00000001},
    {"E1000M_LDRV_CODE_SELECT_0"            , 0x00000018, 0x00000001, 0x00000001},
    {"E1000M_LDRV_CODE_SELECT_1"            , 0x00000019, 0x00000001, 0x00000001},
    {"E1000M_LDRV_CODE_SELECT_2"            , 0x0000001a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_E100T1_PMA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E100M_STATUS"                         , 0x00000000, 0x00000001, 0x00000001},
    {"E100M_CTRL"                           , 0x00000001, 0x00000001, 0x00000001},
    {"E100M_PMA_CTRL"                       , 0x00000002, 0x00000001, 0x00000001},
    {"E100M_PHY_CTRL"                       , 0x00000003, 0x00000001, 0x00000001},
    {"E100M_LDRV_INV_OUTPUT"                , 0x00000004, 0x00000001, 0x00000001},
    {"E100M_LDRV_IF_STATUS"                 , 0x00000006, 0x00000001, 0x00000001},
    {"E100M_PMA_TIMEOUT"                    , 0x00000008, 0x00000001, 0x00000001},
    {"E100M_MSE"                            , 0x00000009, 0x00000001, 0x00000001},
    {"E100M_MSE_WC"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"E100M_PEAK_MSE"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"E100M_SQI"                            , 0x0000000c, 0x00000001, 0x00000001},
    {"E100M_ADFE_STATUS"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"E100M_ADFE_FFF_COEFF_ADDR"            , 0x0000000e, 0x00000001, 0x00000001},
    {"E100M_ADFE_FFF_COEFF_RDATA"           , 0x0000000f, 0x00000001, 0x00000001},
    {"E100M_ADFE_FFF_COEFF_WDATA"           , 0x00000010, 0x00000001, 0x00000001},
    {"E100M_ADFE_FBF_COEFF_ADDR"            , 0x00000011, 0x00000001, 0x00000001},
    {"E100M_ADFE_FBF_COEFF_RDATA"           , 0x00000012, 0x00000001, 0x00000001},
    {"E100M_ADFE_FBF_COEFF_WDATA"           , 0x00000013, 0x00000001, 0x00000001},
    {"E100M_ADFE_CFG1"                      , 0x00000014, 0x00000001, 0x00000001},
    {"E100M_ADFE_CFG2"                      , 0x00000015, 0x00000001, 0x00000001},
    {"E100M_ADFE_CFG3"                      , 0x00000016, 0x00000001, 0x00000001},
    {"E100M_EC_CFG"                         , 0x00000017, 0x00000001, 0x00000001},
    {"E100M_EC_COEFF_ADDR"                  , 0x00000018, 0x00000001, 0x00000001},
    {"E100M_EC_COEFF_RDATA"                 , 0x00000019, 0x00000001, 0x00000001},
    {"E100M_EC_COEFF_WDATA"                 , 0x0000001a, 0x00000001, 0x00000001},
    {"E100M_EC_STATUS"                      , 0x0000001b, 0x00000001, 0x00000001},
    {"E100M_TR_CONFIG"                      , 0x0000001c, 0x00000001, 0x00000001},
    {"E100M_TR_CURSOR_REF1"                 , 0x0000001d, 0x00000001, 0x00000001},
    {"E100M_TR_CURSOR_REF2"                 , 0x0000001e, 0x00000001, 0x00000001},
    {"E100M_TR_TED"                         , 0x0000001f, 0x00000001, 0x00000001},
    {"E100M_TR_LOOP0"                       , 0x00000020, 0x00000001, 0x00000001},
    {"E100M_TR_LOOP1"                       , 0x00000021, 0x00000001, 0x00000001},
    {"E100M_TR_LOCK"                        , 0x00000022, 0x00000001, 0x00000001},
    {"E100M_TR_ACCUM"                       , 0x00000023, 0x00000001, 0x00000001},
    {"E100M_TR_ACCUM_CONFIG"                , 0x00000024, 0x00000001, 0x00000001},
    {"E100M_TR_ACCUM_CONFIG_WRITE"          , 0x00000025, 0x00000001, 0x00000001},
    {"E100M_DBG_TR_STATUS"                  , 0x00000026, 0x00000001, 0x00000001},
    {"E100M_DBG_CTRL_INIT_TRIGGER"          , 0x00000027, 0x00000001, 0x00000001},
    {"E100M_DBG_CTRL_STATE_TRIGGER"         , 0x00000028, 0x00000001, 0x00000001},
    {"E100M_DBG_SYMB_PAIR_TRIGGER"          , 0x0000002a, 0x00000001, 0x00000001},
    {"E100M_ADC_IF_CTRL"                    , 0x0000002b, 0x00000001, 0x00000001},
    {"E100M_PMA_CTRL_OVERRIDE"              , 0x0000002c, 0x00000001, 0x00000001},
    {"E100M_PMA_WATCHDOG"                   , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_RI_ABB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ABB_CTRL_0"                           , 0x00000000, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_0"                      , 0x00000001, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_1"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_2"                      , 0x00000003, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_3"                      , 0x00000004, 0x00000001, 0x00000001},
    {"ABB_STATUS_CAPTURE"                   , 0x00000005, 0x00000001, 0x00000001},
    {"ABB_STATUS_0"                         , 0x00000006, 0x00000001, 0x00000001},
    {"ABB_STATUS_1"                         , 0x00000007, 0x00000001, 0x00000001},
    {"ABB_CLKMON_TEST"                      , 0x00000008, 0x00000001, 0x00000001},
    {"ABB_CLKMON_STATUS"                    , 0x00000009, 0x00000001, 0x00000001},
    {"ABB_TMUX"                             , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_RF_CRC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CRC_STATUS"                           , 0x00000000, 0x00000001, 0x00000001},
    {"CRC_EXPECTED_CHECKSUM"                , 0x00000001, 0x00000001, 0x00000001},
    {"CRC_CURRENT_CHECKSUM"                 , 0x00000002, 0x00000001, 0x00000001},
    {"CRC_AUTO_CTRL"                        , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_IRQ[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IRQ_FUNC_STATUS"                      , 0x00000000, 0x00000001, 0x00000001},
    {"IRQ_FUNC_MASK"                        , 0x00000001, 0x00000001, 0x00000001},
    {"IRQ_FUNC_CLEAR"                       , 0x00000002, 0x00000001, 0x00000001},
    {"IRQ_FUNC_TEST"                        , 0x00000003, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_STATUS"                 , 0x00000004, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_MASK"                   , 0x00000005, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_CLEAR"                  , 0x00000006, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_TEST"                   , 0x00000007, 0x00000001, 0x00000001},
    {"IRQ_SAFE_FUND_STATUS"                 , 0x00000008, 0x00000001, 0x00000001},
    {"IRQ_SAFE_FUND_TEST"                   , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_E1000T1_PMA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E1000T1_PMA_E1000M_STATUS"            , 0x00000000, 0x00000001, 0x00000001},
    {"E1000M_PMA_CTRL"                      , 0x00000001, 0x00000001, 0x00000001},
    {"E1000M_ADFE_WEIGHTS_RESET"            , 0x00000002, 0x00000001, 0x00000001},
    {"E1000M_PMA_CTRL_TIMEOUTS"             , 0x00000003, 0x00000001, 0x00000001},
    {"E1000M_PMA_CTRL_CNT_RESET"            , 0x00000004, 0x00000001, 0x00000001},
    {"E1000M_LINK_UP_CNT"                   , 0x00000005, 0x00000001, 0x00000001},
    {"E1000M_LINK_FAIL_CNT"                 , 0x00000006, 0x00000001, 0x00000001},
    {"E1000M_RESET_SD_CNT"                  , 0x00000007, 0x00000001, 0x00000001},
    {"E1000M_RESET_TR_CNT"                  , 0x00000008, 0x00000001, 0x00000001},
    {"E1000M_RESET_TIMEOUT_CNT"             , 0x00000009, 0x00000001, 0x00000001},
    {"E1000M_RESET_OTHER_CNT"               , 0x0000000a, 0x00000001, 0x00000001},
    {"E1000M_ADC_IF_CTRL"                   , 0x0000000c, 0x00000001, 0x00000001},
    {"E1000M_MSE"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"E1000M_MSE_WC"                        , 0x0000000e, 0x00000001, 0x00000001},
    {"E1000M_PEAK_MSE"                      , 0x0000000f, 0x00000001, 0x00000001},
    {"E1000M_SQI"                           , 0x00000010, 0x00000001, 0x00000001},
    {"E1000M_ADFE_STATUS"                   , 0x00000011, 0x00000001, 0x00000001},
    {"E1000M_ADFE_FFF_COEFF_ADDR"           , 0x00000012, 0x00000001, 0x00000001},
    {"E1000M_ADFE_FFF_COEFF_RDATA"          , 0x00000013, 0x00000001, 0x00000001},
    {"E1000M_ADFE_FFF_COEFF_WDATA"          , 0x00000014, 0x00000001, 0x00000001},
    {"E1000M_ADFE_FBF_COEFF_ADDR"           , 0x00000015, 0x00000001, 0x00000001},
    {"E1000M_ADFE_FBF_COEFF_RDATA"          , 0x00000016, 0x00000001, 0x00000001},
    {"E1000M_ADFE_FBF_COEFF_WDATA"          , 0x00000017, 0x00000001, 0x00000001},
    {"E1000M_ADFE_CFG1"                     , 0x00000018, 0x00000001, 0x00000001},
    {"E1000M_ADFE_CFG2"                     , 0x00000019, 0x00000001, 0x00000001},
    {"E1000M_ADFE_CFG3"                     , 0x0000001a, 0x00000001, 0x00000001},
    {"E1000M_EC_CFG"                        , 0x0000001b, 0x00000001, 0x00000001},
    {"E1000M_EC_COEFF_ADDR"                 , 0x0000001c, 0x00000001, 0x00000001},
    {"E1000M_EC_COEFF_RDATA"                , 0x0000001d, 0x00000001, 0x00000001},
    {"E1000M_EC_COEFF_WDATA"                , 0x0000001e, 0x00000001, 0x00000001},
    {"E1000M_EC_STATUS"                     , 0x0000001f, 0x00000001, 0x00000001},
    {"E1000M_TR_CONFIG"                     , 0x00000020, 0x00000001, 0x00000001},
    {"E1000M_TR_CURSOR_REF1"                , 0x00000021, 0x00000001, 0x00000001},
    {"E1000M_TR_CURSOR_REF2"                , 0x00000022, 0x00000001, 0x00000001},
    {"E1000M_TR_TED"                        , 0x00000023, 0x00000001, 0x00000001},
    {"E1000M_TR_LOOP_CPROP"                 , 0x00000024, 0x00000001, 0x00000001},
    {"E1000M_TR_LOOP_CINTG"                 , 0x00000025, 0x00000001, 0x00000001},
    {"E1000M_TR_LOCK"                       , 0x00000026, 0x00000001, 0x00000001},
    {"E1000M_TR_ACCUM"                      , 0x00000027, 0x00000001, 0x00000001},
    {"E1000M_TR_ACCUM_CONFIG"               , 0x00000028, 0x00000001, 0x00000001},
    {"E1000M_TR_ACCUM_CONFIG_WRITE"         , 0x00000029, 0x00000001, 0x00000001},
    {"E1000M_TR_STATUS"                     , 0x0000002a, 0x00000001, 0x00000001},
    {"E1000M_LINK_SYNC_CFG"                 , 0x0000002b, 0x00000001, 0x00000001},
    {"E1000M_LDRV_IF_STATUS"                , 0x0000002c, 0x00000001, 0x00000001},
    {"E1000M_PMA_CTRL_OVERRIDE"             , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_TOP_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TOP_CTRL_TESTMODE"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CONFIG"                               , 0x00000001, 0x00000001, 0x00000001},
    {"ABB_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {"OA_SLEEP_WAKEUP"                      , 0x00000003, 0x00000001, 0x00000001},
    {"FAILURE_DEBUG"                        , 0x00000004, 0x00000001, 0x00000001},
    {"FSM_READ_STATE_REQ"                   , 0x00000005, 0x00000001, 0x00000001},
    {"FSM_READ_STATE_RESP"                  , 0x00000006, 0x00000001, 0x00000001},
    {"TC10_TIMERS"                          , 0x00000007, 0x00000001, 0x00000001},
    {"TC10_SKIP_SLEEP_ACK"                  , 0x00000008, 0x00000001, 0x00000001},
    {"TC10_IGNORE_REQ_TIMER_DONE"           , 0x00000009, 0x00000001, 0x00000001},
    {"TC10_ENABLE_SLEEP_CAPABILITY"         , 0x0000000a, 0x00000001, 0x00000001},
    {"RBB100_POWER_GATING"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"ZBB_PMD_POWER_GATING"                 , 0x0000000e, 0x00000001, 0x00000001},
    {"RBB1000_POWER_GATING"                 , 0x00000012, 0x00000001, 0x00000001},
    {"TOP_CTRL_TESTMODE_1G"                 , 0x00000015, 0x00000001, 0x00000001},
    {"POWER_SWITCH_TEST_CTRL"               , 0x00000016, 0x00000001, 0x00000001},
    {"POWER_SWITCH_TEST_STATUS"             , 0x00000017, 0x00000001, 0x00000001},
    {"TC12_HDD_TDR"                         , 0x00000018, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_IEEE_PCS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_CONTROL_1"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PCS_STATUS_1"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PCS_DEVICE_IDENTIFIER_1"              , 0x00000002, 0x00000001, 0x00000001},
    {"PCS_DEVICE_IDENTIFIER_2"              , 0x00000003, 0x00000001, 0x00000001},
    {"PCS_DEVICES_IN_PACKAGE_1"             , 0x00000005, 0x00000001, 0x00000001},
    {"PCS_DEVICES_IN_PACKAGE_2"             , 0x00000006, 0x00000001, 0x00000001},
    {"PCS_STATUS_2"                         , 0x00000008, 0x00000001, 0x00000001},
    {"PCS_PACKAGE_IDENTIFIER_1"             , 0x0000000e, 0x00000001, 0x00000001},
    {"PCS_PACKAGE_IDENTIFIER_2"             , 0x0000000f, 0x00000001, 0x00000001},
    {"E1000BASE_T1_PCS_CONTROL_1"           , 0x00000240, 0x00000001, 0x00000001},
    {"E1000BASE_T1_PCS_STATUS_1"            , 0x00000241, 0x00000001, 0x00000001},
    {"E1000BASE_T1_PCS_STATUS_2"            , 0x00000242, 0x00000001, 0x00000001},
    {"E1000BASE_T1_OAM_TRANSMIT"            , 0x00000244, 0x00000001, 0x00000001},
    {"E1000BASE_T1_OAM_MESSAGE_1"           , 0x00000245, 0x00000001, 0x00000001},
    {"E1000BASE_T1_OAM_MESSAGE_2"           , 0x00000246, 0x00000001, 0x00000001},
    {"E1000BASE_T1_OAM_MESSAGE_3"           , 0x00000247, 0x00000001, 0x00000001},
    {"E1000BASE_T1_OAM_MESSAGE_4"           , 0x00000248, 0x00000001, 0x00000001},
    {"E1000BASE_T1_OAM_RECEIVE"             , 0x00000249, 0x00000001, 0x00000001},
    {"LINK_PARTNER_1000BASE_T1_OAM_MESSAGE_1", 0x0000024a, 0x00000001, 0x00000001},
    {"LINK_PARTNER_1000BASE_T1_OAM_MESSAGE_2", 0x0000024b, 0x00000001, 0x00000001},
    {"LINK_PARTNER_1000BASE_T1_OAM_MESSAGE_3", 0x0000024c, 0x00000001, 0x00000001},
    {"LINK_PARTNER_1000BASE_T1_OAM_MESSAGE_4", 0x0000024d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_E100T1_PCS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E100M_REMOTE_LOOPBACK"                , 0x00000000, 0x00000001, 0x00000001},
    {"E100M_TXPCS_TESTMODE"                 , 0x00000001, 0x00000001, 0x00000001},
    {"E100M_TX_DISABLE"                     , 0x00000004, 0x00000001, 0x00000001},
    {"E100M_TXPCS_STATUS"                   , 0x00000005, 0x00000001, 0x00000001},
    {"E100M_RXPCS"                          , 0x00000006, 0x00000001, 0x00000001},
    {"E100M_RXPCS_SCR_CONFIG"               , 0x00000007, 0x00000001, 0x00000001},
    {"E100M_DBG_CONFIG"                     , 0x00000008, 0x00000001, 0x00000001},
    {"E100M_DBG_RF_TRIGGER"                 , 0x00000009, 0x00000001, 0x00000001},
    {"E100M_TC1_STARTUP_TIME"               , 0x0000000a, 0x00000001, 0x00000001},
    {"E100M_TC1_LFL_COMM"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"E100M_FRAME_INDICATOR_CFG"            , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_E1000T1_PCS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E1000M_PCS_ENABLE"                    , 0x00000000, 0x00000001, 0x00000001},
    {"E1000M_TX_DISABLE"                    , 0x00000001, 0x00000001, 0x00000001},
    {"E1000M_PCS_BYPASS"                    , 0x00000002, 0x00000001, 0x00000001},
    {"E1000M_TXPCS_FRAMER_CTRL"             , 0x00000003, 0x00000001, 0x00000001},
    {"E1000M_TXPCS_SCRAMBLER_CTRL"          , 0x00000004, 0x00000001, 0x00000001},
    {"E1000M_RXPCS_SCRAMBLER_CTRL"          , 0x00000005, 0x00000001, 0x00000001},
    {"E1000M_RXPCS_POLARITY_CTRL"           , 0x00000006, 0x00000001, 0x00000001},
    {"E1000M_RXPCS_RFER_MON_CTRL"           , 0x00000007, 0x00000001, 0x00000001},
    {"E1000T1_PCS_E1000M_STATUS"            , 0x00000008, 0x00000001, 0x00000001},
    {"E1000M_AFE_TEST_CTRL_CONFIG"          , 0x00000009, 0x00000001, 0x00000001},
    {"E1000M_DBG_CONFIG"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"E1000M_DBG_RF_TRIGGER"                , 0x0000000b, 0x00000001, 0x00000001},
    {"E1000M_DBG_PMA_CTRL_TRIGGER"          , 0x0000000c, 0x00000001, 0x00000001},
    {"E1000M_DBG_PHY_CTRL_TRIGGER"          , 0x0000000d, 0x00000001, 0x00000001},
    {"E1000M_DBG_FILTER_TRIGGER"            , 0x0000000e, 0x00000001, 0x00000001},
    {"E1000M_DBG_TR_TRIGGER"                , 0x0000000f, 0x00000001, 0x00000001},
    {"E1000M_DBG_SCR_SEED"                  , 0x00000010, 0x00000001, 0x00000001},
    {"E1000M_REMOTE_LOOPBACK"               , 0x00000011, 0x00000001, 0x00000001},
    {"E1000M_TC12_STARTUP_TIME"             , 0x00000012, 0x00000001, 0x00000001},
    {"E1000M_TC12_COMM"                     , 0x00000013, 0x00000001, 0x00000001},
    {"E1000M_TC12_FEC"                      , 0x00000014, 0x00000001, 0x00000001},
    {"E1000M_FRAME_INDICATOR_CFG"           , 0x00000015, 0x00000001, 0x00000001},
    {"E1000M_RXPCS_DEFRAMER_CTRL"           , 0x00000016, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_WOL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WOL_CONTROL"                          , 0x00000000, 0x00000001, 0x00000001},
    {"WOL_CONFIG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"WOL_STATUS"                           , 0x00000002, 0x00000001, 0x00000001},
    {"WOL_MAC_ADDR0"                        , 0x00000003, 0x00000001, 0x00000001},
    {"WOL_MAC_ADDR1"                        , 0x00000004, 0x00000001, 0x00000001},
    {"WOL_SEC_PW0"                          , 0x00000005, 0x00000001, 0x00000001},
    {"WOL_SEC_PW1"                          , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_PRBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PRBS_CONTROL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PRBS_CONFIG0"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PRBS_CONFIG1"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PRBS_CONFIG2"                         , 0x00000003, 0x00000001, 0x00000001},
    {"PRBS_STATUS1"                         , 0x00000004, 0x00000001, 0x00000001},
    {"PRBS_STATUS2"                         , 0x00000005, 0x00000001, 0x00000001},
    {"PRBS_STATUS3"                         , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_MAC_VALIDATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_PACKET_VALIDATE"                  , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_PACKET_VALIDATE_CONFIG"           , 0x00000001, 0x00000001, 0x00000001},
    {"RX_MAC_PACKET_ERROR"                  , 0x00000003, 0x00000001, 0x00000001},
    {"TX_MAC_PACKET_ERROR"                  , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_IEEE_AUTONEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_DEVICE_IDENTIFIER_1"               , 0x00000002, 0x00000001, 0x00000001},
    {"AN_DEVICE_IDENTIFIER_2"               , 0x00000003, 0x00000001, 0x00000001},
    {"AN_DEVICES_IN_PACKAGE_1"              , 0x00000005, 0x00000001, 0x00000001},
    {"AN_DEVICES_IN_PACKAGE_2"              , 0x00000006, 0x00000001, 0x00000001},
    {"AN_PACKAGE_IDENTIFIER_1"              , 0x0000000e, 0x00000001, 0x00000001},
    {"AN_PACKAGE_IDENTIFIER_2"              , 0x0000000f, 0x00000001, 0x00000001},
    {"BASE_T1_AN_CONTROL"                   , 0x00000080, 0x00000001, 0x00000001},
    {"BASE_T1_AN_STATUS"                    , 0x00000081, 0x00000001, 0x00000001},
    {"BASE_T1_AN_ADVERTISEMENT_1"           , 0x00000082, 0x00000001, 0x00000001},
    {"BASE_T1_AN_ADVERTISEMENT_2"           , 0x00000083, 0x00000001, 0x00000001},
    {"BASE_T1_AN_ADVERTISEMENT_3"           , 0x00000084, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_BASE_PAGE_ABILITY_1"    , 0x00000085, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_BASE_PAGE_ABILITY_2"    , 0x00000086, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_BASE_PAGE_ABILITY_3"    , 0x00000087, 0x00000001, 0x00000001},
    {"BASE_T1_AN_NEXT_PAGE_TRANSMIT_1"      , 0x00000088, 0x00000001, 0x00000001},
    {"BASE_T1_AN_NEXT_PAGE_TRANSMIT_2"      , 0x00000089, 0x00000001, 0x00000001},
    {"BASE_T1_AN_NEXT_PAGE_TRANSMIT_3"      , 0x0000008a, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_NEXT_PAGE_ABILITY_1"    , 0x0000008b, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_NEXT_PAGE_ABILITY_2"    , 0x0000008c, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_NEXT_PAGE_ABILITY_3"    , 0x0000008d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_ETNA_PHY_VENDOR_AUTONEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AUTONEG_STATUS"                       , 0x00000001, 0x00000001, 0x00000001},
    {"AUTONEG_RX"                           , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_ETNA_PHY[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"IEEE_PMA_PMD"                         , 0x00000000, 0x00000001, 0x00000245, regs_within_ETNA_PHY_IEEE_PMA_PMD},
    {"ECMT1_PMD"                            , 0x00000400, 0x00000001, 0x00000011, regs_within_ETNA_PHY_ECMT1_PMD},
    {"E100T1_PMD"                           , 0x00000420, 0x00000001, 0x00000020, regs_within_ETNA_PHY_E100T1_PMD},
    {"E1000T1_PMD"                          , 0x00000440, 0x00000001, 0x0000001b, regs_within_ETNA_PHY_E1000T1_PMD},
    {"E100T1_PMA"                           , 0x00000480, 0x00000001, 0x0000002e, regs_within_ETNA_PHY_E100T1_PMA},
    {"RI_ABB"                               , 0x000004c0, 0x00000001, 0x0000000b, regs_within_ETNA_PHY_RI_ABB},
    {"RF_CRC"                               , 0x00000500, 0x00000001, 0x00000004, regs_within_ETNA_PHY_RF_CRC},
    {"IRQ"                                  , 0x00000540, 0x00000001, 0x0000000c, regs_within_ETNA_PHY_IRQ},
    {"E1000T1_PMA"                          , 0x00000600, 0x00000001, 0x0000002e, regs_within_ETNA_PHY_E1000T1_PMA},
    {"TOP_CTRL"                             , 0x00000640, 0x00000001, 0x00000019, regs_within_ETNA_PHY_TOP_CTRL},
    {"IEEE_PCS"                             , 0x00000800, 0x00000001, 0x0000024e, regs_within_ETNA_PHY_IEEE_PCS},
    {"E100T1_PCS"                           , 0x00000c00, 0x00000001, 0x0000000d, regs_within_ETNA_PHY_E100T1_PCS},
    {"E1000T1_PCS"                          , 0x00000cc0, 0x00000001, 0x00000017, regs_within_ETNA_PHY_E1000T1_PCS},
    {"WOL"                                  , 0x00000e00, 0x00000001, 0x00000007, regs_within_ETNA_PHY_WOL},
    {"PRBS"                                 , 0x00000e80, 0x00000001, 0x00000007, regs_within_ETNA_PHY_PRBS},
    {"MAC_VALIDATE"                         , 0x00000ec0, 0x00000001, 0x00000006, regs_within_ETNA_PHY_MAC_VALIDATE},
    {"IEEE_AUTONEG"                         , 0x00001800, 0x00000001, 0x0000008e, regs_within_ETNA_PHY_IEEE_AUTONEG},
    {"VENDOR_AUTONEG"                       , 0x00001c00, 0x00000001, 0x00000006, regs_within_ETNA_PHY_VENDOR_AUTONEG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_IEEE_PMA_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CONTROL_1"                            , 0x00000000, 0x00000001, 0x00000001},
    {"STATUS_1"                             , 0x00000001, 0x00000001, 0x00000001},
    {"DEVICE_IDENTIFIER_1"                  , 0x00000002, 0x00000001, 0x00000001},
    {"DEVICE_IDENTIFIER_2"                  , 0x00000003, 0x00000001, 0x00000001},
    {"SPEED_ABILITY"                        , 0x00000004, 0x00000001, 0x00000001},
    {"DEVICES_IN_PACKAGE_1"                 , 0x00000005, 0x00000001, 0x00000001},
    {"DEVICES_IN_PACKAGE_2"                 , 0x00000006, 0x00000001, 0x00000001},
    {"CONTROL_2"                            , 0x00000007, 0x00000001, 0x00000001},
    {"STATUS_2"                             , 0x00000008, 0x00000001, 0x00000001},
    {"PMD_RECEIVE_SIGNAL_DETECT"            , 0x0000000a, 0x00000001, 0x00000001},
    {"EXTENDED_ABILITY"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"PACKAGE_IDENTIFIER_1"                 , 0x0000000e, 0x00000001, 0x00000001},
    {"PACKAGE_IDENTIFIER_2"                 , 0x0000000f, 0x00000001, 0x00000001},
    {"BASE_T1_PMA_PMD_EXTENDED_ABILITY"     , 0x00000012, 0x00000001, 0x00000001},
    {"BASE_T1_PMA_PMD_CONTROL"              , 0x00000234, 0x00000001, 0x00000001},
    {"E100BASE_T1_PMA_PMD_TEST_CONTROL"     , 0x00000236, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_ECMT1_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LDRV_ENFORCE"                         , 0x00000000, 0x00000001, 0x00000001},
    {"LDRV_MAN_0"                           , 0x00000001, 0x00000001, 0x00000001},
    {"LDRV_MAN_1"                           , 0x00000002, 0x00000001, 0x00000001},
    {"LDRV_CAL_CONFIG"                      , 0x00000003, 0x00000001, 0x00000001},
    {"CM_CLAMP_CONFIG"                      , 0x00000004, 0x00000001, 0x00000001},
    {"CM_CLAMP_ADAPT_CONFIG"                , 0x00000005, 0x00000001, 0x00000001},
    {"CM_CLAMP_STATUS"                      , 0x00000006, 0x00000001, 0x00000001},
    {"LDRV_TIMER"                           , 0x00000007, 0x00000001, 0x00000001},
    {"LDRV_MUX"                             , 0x00000008, 0x00000001, 0x00000001},
    {"LDRV_RESCAL"                          , 0x00000009, 0x00000001, 0x00000001},
    {"LDRV_CAL_CH1_CH2"                     , 0x0000000a, 0x00000001, 0x00000001},
    {"ANA_TESTMUX"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"ESD_STATUS"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"ESD_EVENT"                            , 0x0000000d, 0x00000001, 0x00000001},
    {"ESD_CONTROL"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"CABLE_DIAG_CONFIG"                    , 0x00000010, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_E100T1_PMD[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E100M_ADPLL_CFG_0"                    , 0x00000000, 0x00000001, 0x00000001},
    {"E100M_ADPLL_CFG_1"                    , 0x00000001, 0x00000001, 0x00000001},
    {"E100M_ADPLL_STATUS"                   , 0x00000002, 0x00000001, 0x00000001},
    {"E100M_ADPLL_STATUS_CAPTURE"           , 0x00000003, 0x00000001, 0x00000001},
    {"E100M_ADPLL_STARTUP"                  , 0x00000004, 0x00000001, 0x00000001},
    {"E100M_ADPLL_BIST_STATUS"              , 0x00000005, 0x00000001, 0x00000001},
    {"E100M_FBIST_CONTROL"                  , 0x00000007, 0x00000001, 0x00000001},
    {"E100M_FBIST_STATUS"                   , 0x00000008, 0x00000001, 0x00000001},
    {"E100M_ADC_CONTROL"                    , 0x00000009, 0x00000001, 0x00000001},
    {"E100M_ADC_CALIBRATION"                , 0x0000000a, 0x00000001, 0x00000001},
    {"E100M_ADC_STATUS"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"E100M_ADC_OUTPUT"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"E100M_ADC_STARTUP"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"E100M_ADC_POWER_SUPPLY"               , 0x0000000e, 0x00000001, 0x00000001},
    {"E100M_TCLK_CONTROL"                   , 0x0000000f, 0x00000001, 0x00000001},
    {"E100M_PMD_CTRL_STATUS"                , 0x00000010, 0x00000001, 0x00000001},
    {"E100M_PMD_FAIL_STATUS"                , 0x00000011, 0x00000001, 0x00000001},
    {"E100M_PMD_FAIL_CONTROL"               , 0x00000012, 0x00000001, 0x00000001},
    {"E100M_PI_TEST"                        , 0x00000013, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_0"                 , 0x00000018, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_1"                 , 0x00000019, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_4"                 , 0x0000001a, 0x00000001, 0x00000001},
    {"E100M_LDRV_CODE_SELECT_0"             , 0x0000001b, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_2"                 , 0x0000001c, 0x00000001, 0x00000001},
    {"E100M_LDRV_CODE_SELECT_1"             , 0x0000001d, 0x00000001, 0x00000001},
    {"E100M_LDRV_SET_MUX_3"                 , 0x0000001e, 0x00000001, 0x00000001},
    {"E100M_LDRV_CODE_SELECT_2"             , 0x0000001f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_E100T1_PMA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E100M_STATUS"                         , 0x00000000, 0x00000001, 0x00000001},
    {"E100M_CTRL"                           , 0x00000001, 0x00000001, 0x00000001},
    {"E100M_PMA_CTRL"                       , 0x00000002, 0x00000001, 0x00000001},
    {"E100M_PHY_CTRL"                       , 0x00000003, 0x00000001, 0x00000001},
    {"E100M_LDRV_INV_OUTPUT"                , 0x00000004, 0x00000001, 0x00000001},
    {"E100M_LDRV_IF_STATUS"                 , 0x00000006, 0x00000001, 0x00000001},
    {"E100M_PMA_TIMEOUT"                    , 0x00000008, 0x00000001, 0x00000001},
    {"E100M_MSE"                            , 0x00000009, 0x00000001, 0x00000001},
    {"E100M_MSE_WC"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"E100M_PEAK_MSE"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"E100M_SQI"                            , 0x0000000c, 0x00000001, 0x00000001},
    {"E100M_ADFE_STATUS"                    , 0x0000000d, 0x00000001, 0x00000001},
    {"E100M_ADFE_FFF_COEFF_ADDR"            , 0x0000000e, 0x00000001, 0x00000001},
    {"E100M_ADFE_FFF_COEFF_RDATA"           , 0x0000000f, 0x00000001, 0x00000001},
    {"E100M_ADFE_FFF_COEFF_WDATA"           , 0x00000010, 0x00000001, 0x00000001},
    {"E100M_ADFE_FBF_COEFF_ADDR"            , 0x00000011, 0x00000001, 0x00000001},
    {"E100M_ADFE_FBF_COEFF_RDATA"           , 0x00000012, 0x00000001, 0x00000001},
    {"E100M_ADFE_FBF_COEFF_WDATA"           , 0x00000013, 0x00000001, 0x00000001},
    {"E100M_ADFE_CFG1"                      , 0x00000014, 0x00000001, 0x00000001},
    {"E100M_ADFE_CFG2"                      , 0x00000015, 0x00000001, 0x00000001},
    {"E100M_ADFE_CFG3"                      , 0x00000016, 0x00000001, 0x00000001},
    {"E100M_EC_CFG"                         , 0x00000017, 0x00000001, 0x00000001},
    {"E100M_EC_COEFF_ADDR"                  , 0x00000018, 0x00000001, 0x00000001},
    {"E100M_EC_COEFF_RDATA"                 , 0x00000019, 0x00000001, 0x00000001},
    {"E100M_EC_COEFF_WDATA"                 , 0x0000001a, 0x00000001, 0x00000001},
    {"E100M_EC_STATUS"                      , 0x0000001b, 0x00000001, 0x00000001},
    {"E100M_TR_CONFIG"                      , 0x0000001c, 0x00000001, 0x00000001},
    {"E100M_TR_CURSOR_REF1"                 , 0x0000001d, 0x00000001, 0x00000001},
    {"E100M_TR_CURSOR_REF2"                 , 0x0000001e, 0x00000001, 0x00000001},
    {"E100M_TR_TED"                         , 0x0000001f, 0x00000001, 0x00000001},
    {"E100M_TR_LOOP0"                       , 0x00000020, 0x00000001, 0x00000001},
    {"E100M_TR_LOOP1"                       , 0x00000021, 0x00000001, 0x00000001},
    {"E100M_TR_LOCK"                        , 0x00000022, 0x00000001, 0x00000001},
    {"E100M_TR_ACCUM"                       , 0x00000023, 0x00000001, 0x00000001},
    {"E100M_TR_ACCUM_CONFIG"                , 0x00000024, 0x00000001, 0x00000001},
    {"E100M_TR_ACCUM_CONFIG_WRITE"          , 0x00000025, 0x00000001, 0x00000001},
    {"E100M_DBG_TR_STATUS"                  , 0x00000026, 0x00000001, 0x00000001},
    {"E100M_DBG_CTRL_INIT_TRIGGER"          , 0x00000027, 0x00000001, 0x00000001},
    {"E100M_DBG_CTRL_STATE_TRIGGER"         , 0x00000028, 0x00000001, 0x00000001},
    {"E100M_DBG_SYMB_PAIR_TRIGGER"          , 0x0000002a, 0x00000001, 0x00000001},
    {"E100M_ADC_IF_CTRL"                    , 0x0000002b, 0x00000001, 0x00000001},
    {"E100M_PMA_CTRL_OVERRIDE"              , 0x0000002c, 0x00000001, 0x00000001},
    {"E100M_PMA_WATCHDOG"                   , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_RI_ABB[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ABB_CTRL_0"                           , 0x00000000, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_0"                      , 0x00000001, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_1"                      , 0x00000002, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_2"                      , 0x00000003, 0x00000001, 0x00000001},
    {"RI_ABB_CONFIG_3"                      , 0x00000004, 0x00000001, 0x00000001},
    {"ABB_STATUS_CAPTURE"                   , 0x00000005, 0x00000001, 0x00000001},
    {"ABB_STATUS_0"                         , 0x00000006, 0x00000001, 0x00000001},
    {"ABB_STATUS_1"                         , 0x00000007, 0x00000001, 0x00000001},
    {"ABB_CLKMON_TEST"                      , 0x00000008, 0x00000001, 0x00000001},
    {"ABB_CLKMON_STATUS"                    , 0x00000009, 0x00000001, 0x00000001},
    {"ABB_TMUX"                             , 0x0000000a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_RF_CRC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CRC_STATUS"                           , 0x00000000, 0x00000001, 0x00000001},
    {"CRC_EXPECTED_CHECKSUM"                , 0x00000001, 0x00000001, 0x00000001},
    {"CRC_CURRENT_CHECKSUM"                 , 0x00000002, 0x00000001, 0x00000001},
    {"CRC_AUTO_CTRL"                        , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_IRQ[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"IRQ_FUNC_STATUS"                      , 0x00000000, 0x00000001, 0x00000001},
    {"IRQ_FUNC_MASK"                        , 0x00000001, 0x00000001, 0x00000001},
    {"IRQ_FUNC_CLEAR"                       , 0x00000002, 0x00000001, 0x00000001},
    {"IRQ_FUNC_TEST"                        , 0x00000003, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_STATUS"                 , 0x00000004, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_MASK"                   , 0x00000005, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_CLEAR"                  , 0x00000006, 0x00000001, 0x00000001},
    {"IRQ_SAFE_TEMP_TEST"                   , 0x00000007, 0x00000001, 0x00000001},
    {"IRQ_SAFE_FUND_STATUS"                 , 0x00000008, 0x00000001, 0x00000001},
    {"IRQ_SAFE_FUND_TEST"                   , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_TOP_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TOP_CTRL_TESTMODE"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CONFIG"                               , 0x00000001, 0x00000001, 0x00000001},
    {"ABB_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {"OA_SLEEP_WAKEUP"                      , 0x00000003, 0x00000001, 0x00000001},
    {"FAILURE_DEBUG"                        , 0x00000004, 0x00000001, 0x00000001},
    {"FSM_READ_STATE_REQ"                   , 0x00000005, 0x00000001, 0x00000001},
    {"FSM_READ_STATE_RESP"                  , 0x00000006, 0x00000001, 0x00000001},
    {"TC10_TIMERS"                          , 0x00000007, 0x00000001, 0x00000001},
    {"TC10_SKIP_SLEEP_ACK"                  , 0x00000008, 0x00000001, 0x00000001},
    {"TC10_IGNORE_REQ_TIMER_DONE"           , 0x00000009, 0x00000001, 0x00000001},
    {"TC10_ENABLE_SLEEP_CAPABILITY"         , 0x0000000a, 0x00000001, 0x00000001},
    {"CABLE_DIAGNOSTICS"                    , 0x0000000c, 0x00000001, 0x00000001},
    {"RBB100_POWER_GATING"                  , 0x0000000d, 0x00000001, 0x00000001},
    {"ZBB_PMD_POWER_GATING"                 , 0x0000000e, 0x00000001, 0x00000001},
    {"POWER_SWITCH_TEST_CTRL"               , 0x00000016, 0x00000001, 0x00000001},
    {"POWER_SWITCH_TEST_STATUS"             , 0x00000017, 0x00000001, 0x00000001},
    {"CABLE_DIAG_STATUS"                    , 0x00000018, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_IEEE_PCS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PCS_CONTROL_1"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PCS_STATUS_1"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PCS_DEVICE_IDENTIFIER_1"              , 0x00000002, 0x00000001, 0x00000001},
    {"PCS_DEVICE_IDENTIFIER_2"              , 0x00000003, 0x00000001, 0x00000001},
    {"PCS_DEVICES_IN_PACKAGE_1"             , 0x00000005, 0x00000001, 0x00000001},
    {"PCS_DEVICES_IN_PACKAGE_2"             , 0x00000006, 0x00000001, 0x00000001},
    {"PCS_STATUS_2"                         , 0x00000008, 0x00000001, 0x00000001},
    {"PCS_PACKAGE_IDENTIFIER_1"             , 0x0000000e, 0x00000001, 0x00000001},
    {"PCS_PACKAGE_IDENTIFIER_2"             , 0x0000000f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_E100T1_PCS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"E100M_REMOTE_LOOPBACK"                , 0x00000000, 0x00000001, 0x00000001},
    {"E100M_TXPCS_TESTMODE"                 , 0x00000001, 0x00000001, 0x00000001},
    {"E100M_TX_DISABLE"                     , 0x00000004, 0x00000001, 0x00000001},
    {"E100M_TXPCS_STATUS"                   , 0x00000005, 0x00000001, 0x00000001},
    {"E100M_RXPCS"                          , 0x00000006, 0x00000001, 0x00000001},
    {"E100M_RXPCS_SCR_CONFIG"               , 0x00000007, 0x00000001, 0x00000001},
    {"E100M_DBG_CONFIG"                     , 0x00000008, 0x00000001, 0x00000001},
    {"E100M_DBG_RF_TRIGGER"                 , 0x00000009, 0x00000001, 0x00000001},
    {"E100M_TC1_STARTUP_TIME"               , 0x0000000a, 0x00000001, 0x00000001},
    {"E100M_TC1_LFL_COMM"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"E100M_FRAME_INDICATOR_CFG"            , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_WOL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WOL_CONTROL"                          , 0x00000000, 0x00000001, 0x00000001},
    {"WOL_CONFIG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"WOL_STATUS"                           , 0x00000002, 0x00000001, 0x00000001},
    {"WOL_MAC_ADDR0"                        , 0x00000003, 0x00000001, 0x00000001},
    {"WOL_MAC_ADDR1"                        , 0x00000004, 0x00000001, 0x00000001},
    {"WOL_SEC_PW0"                          , 0x00000005, 0x00000001, 0x00000001},
    {"WOL_SEC_PW1"                          , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_PRBS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PRBS_CONTROL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"PRBS_CONFIG0"                         , 0x00000001, 0x00000001, 0x00000001},
    {"PRBS_CONFIG1"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PRBS_CONFIG2"                         , 0x00000003, 0x00000001, 0x00000001},
    {"PRBS_STATUS1"                         , 0x00000004, 0x00000001, 0x00000001},
    {"PRBS_STATUS2"                         , 0x00000005, 0x00000001, 0x00000001},
    {"PRBS_STATUS3"                         , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_MAC_VALIDATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAC_PACKET_VALIDATE"                  , 0x00000000, 0x00000001, 0x00000001},
    {"MAC_PACKET_VALIDATE_CONFIG"           , 0x00000001, 0x00000001, 0x00000001},
    {"RX_MAC_PACKET_ERROR"                  , 0x00000003, 0x00000001, 0x00000001},
    {"TX_MAC_PACKET_ERROR"                  , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_IEEE_AUTONEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AN_DEVICE_IDENTIFIER_1"               , 0x00000002, 0x00000001, 0x00000001},
    {"AN_DEVICE_IDENTIFIER_2"               , 0x00000003, 0x00000001, 0x00000001},
    {"AN_DEVICES_IN_PACKAGE_1"              , 0x00000005, 0x00000001, 0x00000001},
    {"AN_DEVICES_IN_PACKAGE_2"              , 0x00000006, 0x00000001, 0x00000001},
    {"AN_PACKAGE_IDENTIFIER_1"              , 0x0000000e, 0x00000001, 0x00000001},
    {"AN_PACKAGE_IDENTIFIER_2"              , 0x0000000f, 0x00000001, 0x00000001},
    {"BASE_T1_AN_CONTROL"                   , 0x00000080, 0x00000001, 0x00000001},
    {"BASE_T1_AN_STATUS"                    , 0x00000081, 0x00000001, 0x00000001},
    {"BASE_T1_AN_ADVERTISEMENT_1"           , 0x00000082, 0x00000001, 0x00000001},
    {"BASE_T1_AN_ADVERTISEMENT_2"           , 0x00000083, 0x00000001, 0x00000001},
    {"BASE_T1_AN_ADVERTISEMENT_3"           , 0x00000084, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_BASE_PAGE_ABILITY_1"    , 0x00000085, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_BASE_PAGE_ABILITY_2"    , 0x00000086, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_BASE_PAGE_ABILITY_3"    , 0x00000087, 0x00000001, 0x00000001},
    {"BASE_T1_AN_NEXT_PAGE_TRANSMIT_1"      , 0x00000088, 0x00000001, 0x00000001},
    {"BASE_T1_AN_NEXT_PAGE_TRANSMIT_2"      , 0x00000089, 0x00000001, 0x00000001},
    {"BASE_T1_AN_NEXT_PAGE_TRANSMIT_3"      , 0x0000008a, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_NEXT_PAGE_ABILITY_1"    , 0x0000008b, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_NEXT_PAGE_ABILITY_2"    , 0x0000008c, 0x00000001, 0x00000001},
    {"BASE_T1_AN_LP_NEXT_PAGE_ABILITY_3"    , 0x0000008d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_GRAMOS_PHY_VENDOR_AUTONEG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AUTONEG_STATUS"                       , 0x00000001, 0x00000001, 0x00000001},
    {"AUTONEG_RX"                           , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_GRAMOS_PHY[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"IEEE_PMA_PMD"                         , 0x00000000, 0x00000001, 0x00000237, regs_within_GRAMOS_PHY_IEEE_PMA_PMD},
    {"ECMT1_PMD"                            , 0x00000400, 0x00000001, 0x00000011, regs_within_GRAMOS_PHY_ECMT1_PMD},
    {"E100T1_PMD"                           , 0x00000420, 0x00000001, 0x00000020, regs_within_GRAMOS_PHY_E100T1_PMD},
    {"E100T1_PMA"                           , 0x00000480, 0x00000001, 0x0000002e, regs_within_GRAMOS_PHY_E100T1_PMA},
    {"RI_ABB"                               , 0x000004c0, 0x00000001, 0x0000000b, regs_within_GRAMOS_PHY_RI_ABB},
    {"RF_CRC"                               , 0x00000500, 0x00000001, 0x00000004, regs_within_GRAMOS_PHY_RF_CRC},
    {"IRQ"                                  , 0x00000540, 0x00000001, 0x0000000c, regs_within_GRAMOS_PHY_IRQ},
    {"TOP_CTRL"                             , 0x00000640, 0x00000001, 0x00000019, regs_within_GRAMOS_PHY_TOP_CTRL},
    {"IEEE_PCS"                             , 0x00000800, 0x00000001, 0x00000010, regs_within_GRAMOS_PHY_IEEE_PCS},
    {"E100T1_PCS"                           , 0x00000c00, 0x00000001, 0x0000000d, regs_within_GRAMOS_PHY_E100T1_PCS},
    {"WOL"                                  , 0x00000e00, 0x00000001, 0x00000007, regs_within_GRAMOS_PHY_WOL},
    {"PRBS"                                 , 0x00000e80, 0x00000001, 0x00000007, regs_within_GRAMOS_PHY_PRBS},
    {"MAC_VALIDATE"                         , 0x00000ec0, 0x00000001, 0x00000006, regs_within_GRAMOS_PHY_MAC_VALIDATE},
    {"IEEE_AUTONEG"                         , 0x00001800, 0x00000001, 0x0000008e, regs_within_GRAMOS_PHY_IEEE_AUTONEG},
    {"VENDOR_AUTONEG"                       , 0x00001c00, 0x00000001, 0x00000006, regs_within_GRAMOS_PHY_VENDOR_AUTONEG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_TAS_TAS_CONFIG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_CFG_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"TAS_GATE_STATE_CTRL"                  , 0x00000001, 0x00000001, 0x00000001},
    {"TAS_STATEMACHINE_CFG"                 , 0x00000002, 0x00000001, 0x00000001},
    {"TAS_CFG_CTRL2"                        , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_TAS_TAS_PROFILE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_QMAXSDU_CFG"                      , 0x00000000, 0x00000008, 0x00000001},
    {"TAS_PROFILE_CONFIG"                   , 0x00000008, 0x00000001, 0x00000001},
    {"QMAXSDU_DISC_CFG"                     , 0x00000009, 0x00000008, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_TAS_TAS_LIST_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_BASE_TIME_NSEC"                   , 0x00000000, 0x00000001, 0x00000001},
    {"TAS_BASE_TIME_SEC_LSB"                , 0x00000001, 0x00000001, 0x00000001},
    {"TAS_BASE_TIME_SEC_MSB"                , 0x00000002, 0x00000001, 0x00000001},
    {"TAS_NEXT_OPER_TIME_NSEC"              , 0x00000003, 0x00000001, 0x00000001},
    {"TAS_NEXT_OPER_TIME_SEC_LSB"           , 0x00000004, 0x00000001, 0x00000001},
    {"TAS_NEXT_OPER_TIME_SEC_MSB"           , 0x00000005, 0x00000001, 0x00000001},
    {"TAS_CYCLE_TIME_CFG"                   , 0x00000006, 0x00000001, 0x00000001},
    {"TAS_STARTUP_CFG"                      , 0x00000007, 0x00000001, 0x00000001},
    {"TAS_LIST_BASE_ADDR"                   , 0x00000008, 0x00000001, 0x00000001},
    {"TAS_LIST_CFG"                         , 0x00000009, 0x00000001, 0x00000001},
    {"TAS_LIST_STATE"                       , 0x0000000a, 0x00000001, 0x00000001},
    {"TAS_LIST_STATE_INT"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"TAS_LIST_PTR_STATE"                   , 0x0000000c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_TAS_TAS_GCL_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_GCL_CTRL_CFG"                     , 0x00000000, 0x00000001, 0x00000001},
    {"TAS_GCL_TIME_CFG"                     , 0x00000001, 0x00000001, 0x00000001},
    {"TAS_GCL_CTRL_CFG2"                    , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_TAS_TAS_STATE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TAS_GATE_STATE"                       , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_TAS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TAS_CONFIG"                           , 0x00000015, 0x00000001, 0x00000004, regs_within_TAS_TAS_CONFIG},
    {"TAS_PROFILE_CFG"                      , 0x00000019, 0x00000012, 0x00000011, regs_within_TAS_TAS_PROFILE_CFG},
    {"TAS_LIST_CFG"                         , 0x00000000, 0x00000001, 0x00000010, regs_within_TAS_TAS_LIST_CFG},
    {"TAS_GCL_CFG"                          , 0x00000010, 0x00000001, 0x00000004, regs_within_TAS_TAS_GCL_CFG},
    {"TAS_STATE"                            , 0x00000014, 0x00000001, 0x00000001, regs_within_TAS_TAS_STATE},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_TC10_TC10_COM_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WKP_COM_CTL0"                         , 0x00000000, 0x00000001, 0x00000001},
    {"WKP_COM_CTL1"                         , 0x00000001, 0x00000001, 0x00000001},
    {"WKP_COM_CTL2"                         , 0x00000002, 0x00000001, 0x00000001},
    {"WKP_COM_CTL3"                         , 0x00000003, 0x00000001, 0x00000001},
    {"WKP_COM_STS0"                         , 0x00000004, 0x00000001, 0x00000001},
    {"WKP_COM_FWD_CTL0"                     , 0x00000005, 0x0000000c, 0x00000001},
    {"WKP_COM_INT_STS"                      , 0x00000011, 0x00000001, 0x00000001},
    {"WKP_COM_SAFE_CRIT_INT_EN"             , 0x00000012, 0x00000001, 0x00000001},
    {"WKP_COM_NON_CRIT_INT_EN"              , 0x00000013, 0x00000001, 0x00000001},
    {"WKP_COM_INT_TEST"                     , 0x00000014, 0x00000001, 0x00000001},
    {"WKP_COM_FSM_STATE_CTL"                , 0x00000015, 0x00000001, 0x00000001},
    {"WKP_COM_FSM_STATE_STS"                , 0x00000016, 0x00000001, 0x00000001},
    {"WKP_COM_PAD_TEST"                     , 0x00000017, 0x00000001, 0x00000001},
    {"WKP_COM_TEST"                         , 0x00000018, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_TC10_MISC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GENERAL"                              , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_TC10_TC10_PORT_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"WKP_PRT_CTL0"                         , 0x00000000, 0x00000001, 0x00000001},
    {"WKP_PORT_CTL1"                        , 0x00000001, 0x00000001, 0x00000001},
    {"WKP_PORT_CTL2"                        , 0x00000002, 0x00000001, 0x00000001},
    {"WKP_PORT_CTL3"                        , 0x00000003, 0x00000001, 0x00000001},
    {"WKP_PORT_STS"                         , 0x00000004, 0x00000001, 0x00000001},
    {"WKP_PORT_INT_STS"                     , 0x00000005, 0x00000001, 0x00000001},
    {"WKP_PORT_SAFE_CRIT_INT_EN"            , 0x00000006, 0x00000001, 0x00000001},
    {"WKP_PORT_NON_CRIT_INT_EN"             , 0x00000007, 0x00000001, 0x00000001},
    {"WKP_PORT_INT_TEST"                    , 0x00000008, 0x00000001, 0x00000001},
    {"WKP_PORT_FSM_STATE_CTL"               , 0x00000009, 0x00000001, 0x00000001},
    {"WKP_PORT_FSM_STATE_STS"               , 0x0000000a, 0x00000001, 0x00000001},
    {"WKP_PORT_TEST"                        , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_TC10[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TC10_COM_REG"                         , 0x00000000, 0x00000001, 0x00000019, regs_within_TC10_TC10_COM_REG},
    {"MISC"                                 , 0x00000019, 0x00000001, 0x00000001, regs_within_TC10_MISC},
    {"TC10_PORT_REG"                        , 0x0000001a, 0x00000006, 0x0000000c, regs_within_TC10_TC10_PORT_REG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_TCAM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES0_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_ES0[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_ES0_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_ES0_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_ES0_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_ES0_VCAP_CORE_STICKY},
#endif
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_ES0_VCAP_CONST},
#ifndef VTSS_RELEASE
    {"TCAM"                                 , 0x000000f1, 0x00000001, 0x00000002, regs_within_VCAP_ES0_TCAM},
#endif
    {"ECC_CHK"                              , 0x000000f3, 0x00000001, 0x00000004, regs_within_VCAP_ES0_ECC_CHK},
    {"MEMITGR"                              , 0x000000f7, 0x00000001, 0x00000006, regs_within_VCAP_ES0_MEMITGR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_TCAM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_ES2_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_ES2[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_ES2_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_ES2_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_ES2_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_ES2_VCAP_CORE_STICKY},
#endif
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_ES2_VCAP_CONST},
#ifndef VTSS_RELEASE
    {"TCAM"                                 , 0x000000f1, 0x00000001, 0x00000002, regs_within_VCAP_ES2_TCAM},
#endif
    {"ECC_CHK"                              , 0x000000f3, 0x00000001, 0x00000004, regs_within_VCAP_ES2_ECC_CHK},
    {"MEMITGR"                              , 0x000000f7, 0x00000001, 0x00000006, regs_within_VCAP_ES2_MEMITGR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_UPDATE_CTRL"                     , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_MV_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_CACHE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_ENTRY_DAT"                       , 0x00000000, 0x00000040, 0x00000001},
    {"VCAP_MASK_DAT"                        , 0x00000040, 0x00000040, 0x00000001},
    {"VCAP_ACTION_DAT"                      , 0x00000080, 0x00000040, 0x00000001},
    {"VCAP_CNT_DAT"                         , 0x000000c0, 0x00000020, 0x00000001},
    {"VCAP_CNT_FW_DAT"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"VCAP_TG_DAT"                          , 0x000000e1, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_MAP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_CORE_IDX"                        , 0x00000000, 0x00000001, 0x00000001},
    {"VCAP_CORE_MAP"                        , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CORE_STICKY[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_STICKY"                          , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_VCAP_CONST[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCAP_VER"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ENTRY_WIDTH"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ENTRY_CNT"                            , 0x00000002, 0x00000001, 0x00000001},
    {"ENTRY_SWCNT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"ENTRY_TG_WIDTH"                       , 0x00000004, 0x00000001, 0x00000001},
    {"ACTION_DEF_CNT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"ACTION_WIDTH"                         , 0x00000006, 0x00000001, 0x00000001},
    {"CNT_WIDTH"                            , 0x00000007, 0x00000001, 0x00000001},
    {"CORE_CNT"                             , 0x00000008, 0x00000001, 0x00000001},
    {"IF_CNT"                               , 0x00000009, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_TCAM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TCAM_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {"TCAM_CTRL"                            , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_ECC_CHK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"ECC_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"ECC_STAT"                             , 0x00000001, 0x00000001, 0x00000001},
    {"ECC_BLK_DLY"                          , 0x00000002, 0x00000001, 0x00000001},
    {"ECC_INV"                              , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_MEMITGR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MEMITGR_CTRL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MEMITGR_STAT"                         , 0x00000001, 0x00000001, 0x00000001},
    {"MEMITGR_INFO"                         , 0x00000002, 0x00000001, 0x00000001},
    {"MEMITGR_IDX"                          , 0x00000003, 0x00000001, 0x00000001},
    {"MEMITGR_DIV"                          , 0x00000004, 0x00000001, 0x00000001},
    {"MEMITGR_DBG"                          , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VCAP_SUPER_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VCAP_SUPER[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VCAP_CORE_CFG"                        , 0x00000000, 0x00000001, 0x00000002, regs_within_VCAP_SUPER_VCAP_CORE_CFG},
    {"VCAP_CORE_CACHE"                      , 0x00000002, 0x00000001, 0x000000e2, regs_within_VCAP_SUPER_VCAP_CORE_CACHE},
    {"VCAP_CORE_MAP"                        , 0x000000e4, 0x00000001, 0x00000002, regs_within_VCAP_SUPER_VCAP_CORE_MAP},
#ifndef VTSS_RELEASE
    {"VCAP_CORE_STICKY"                     , 0x000000e6, 0x00000001, 0x00000001, regs_within_VCAP_SUPER_VCAP_CORE_STICKY},
#endif
    {"VCAP_CONST"                           , 0x000000e7, 0x00000001, 0x0000000a, regs_within_VCAP_SUPER_VCAP_CONST},
#ifndef VTSS_RELEASE
    {"TCAM"                                 , 0x000000f1, 0x00000001, 0x00000002, regs_within_VCAP_SUPER_TCAM},
#endif
    {"ECC_CHK"                              , 0x000000f3, 0x00000001, 0x00000004, regs_within_VCAP_SUPER_ECC_CHK},
    {"MEMITGR"                              , 0x000000f7, 0x00000001, 0x00000006, regs_within_VCAP_SUPER_MEMITGR},
    {"RAM_CTRL"                             , 0x000000fd, 0x00000001, 0x00000001, regs_within_VCAP_SUPER_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x000000fe, 0x00000001, 0x00000004, regs_within_VCAP_SUPER_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VOP_COMMON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOP_CTRL"                             , 0x00000000, 0x00000001, 0x00000001},
    {"CPU_EXTR_CFG"                         , 0x00000001, 0x00000001, 0x00000001},
    {"CPU_EXTR_CFG_1"                       , 0x00000002, 0x00000001, 0x00000001},
    {"CPU_EXTR_CFG_2"                       , 0x00000003, 0x00000001, 0x00000001},
    {"CPU_EXTR_L3"                          , 0x00000004, 0x00000001, 0x00000001},
    {"VERSION_CTRL"                         , 0x00000005, 0x00000001, 0x00000001},
    {"VERSION_CTRL_2"                       , 0x00000006, 0x00000001, 0x00000001},
    {"VERSION_CTRL_3"                       , 0x00000007, 0x00000001, 0x00000001},
    {"OAM_GENERIC_CFG"                      , 0x00000008, 0x00000010, 0x00000001},
    {"SAM_SEQ_TS_CFG"                       , 0x00000018, 0x00000001, 0x00000001},
    {"SAM_SEQ_TS_CFG_2"                     , 0x00000019, 0x00000001, 0x00000001},
    {"LOC_CTRL"                             , 0x0000001a, 0x00000001, 0x00000001},
    {"LOC_PERIOD_CFG"                       , 0x0000001b, 0x0000001b, 0x00000001},
    {"HMO_PERIOD_CFG"                       , 0x00000036, 0x00000002, 0x00000001},
    {"HMO_FORCE_SLOT_CFG"                   , 0x00000038, 0x00000002, 0x00000001},
    {"HMO_TIMER_CFG"                        , 0x0000003a, 0x00000001, 0x00000001},
    {"LOC_SCAN_STICKY"                      , 0x0000003b, 0x00000001, 0x00000001},
    {"MASTER_INTR_CTRL"                     , 0x0000003c, 0x00000001, 0x00000001},
    {"VOE32_INTR"                           , 0x0000003d, 0x00000001, 0x00000001},
    {"INTR"                                 , 0x0000003f, 0x00000002, 0x00000001},
    {"COMMON_MEP_MC_MAC_LSB"                , 0x00000062, 0x00000001, 0x00000001},
    {"COMMON_MEP_MC_MAC_MSB"                , 0x00000063, 0x00000001, 0x00000001},
    {"LOC_CTRL_2"                           , 0x00000064, 0x00000001, 0x00000001},
    {"CPU_EXTR_MRP"                         , 0x00000065, 0x00000001, 0x00000001},
    {"CPU_EXTR_DLR"                         , 0x00000066, 0x00000001, 0x00000001},
    {"TICK_CFG"                             , 0x00000067, 0x00000001, 0x00000001},
    {"MRP_TS_CFG"                           , 0x00000068, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONF_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_MISC_CONFIG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"VOE_CTRL"                             , 0x00000001, 0x00000001, 0x00000001},
    {"VOE_MEPID_CFG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PEER_MEPID_CFG"                       , 0x00000003, 0x00000001, 0x00000001},
    {"SAM_COSID_SEQ_CFG"                    , 0x00000004, 0x00000001, 0x00000001},
    {"SAM_NON_OAM_SEQ_CFG"                  , 0x00000005, 0x00000001, 0x00000001},
    {"OAM_CPU_COPY_CTRL"                    , 0x00000006, 0x00000001, 0x00000001},
    {"OAM_CPU_COPY_CTRL_2"                  , 0x00000007, 0x00000001, 0x00000001},
    {"PDU_VOE_PASS"                         , 0x00000008, 0x00000001, 0x00000001},
    {"OAM_CNT_OAM_CTRL"                     , 0x00000009, 0x00000001, 0x00000001},
    {"OAM_CNT_DATA_CTRL"                    , 0x0000000a, 0x00000001, 0x00000001},
    {"OAM_CNT_DATA_CTRL_2"                  , 0x0000000b, 0x00000001, 0x00000001},
    {"MEP_UC_MAC_LSB"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"MEP_UC_MAC_MSB"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"OAM_HW_CTRL"                          , 0x0000000e, 0x00000001, 0x00000001},
    {"LOOPBACK_ENA"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"LOOPBACK_CFG"                         , 0x00000010, 0x00000001, 0x00000001},
    {"TX_TRANSID_UPDATE"                    , 0x00000011, 0x00000001, 0x00000001},
    {"CCM_CFG"                              , 0x00000012, 0x00000001, 0x00000001},
    {"CCM_MEGID_CFG"                        , 0x00000013, 0x0000000c, 0x00000001},
    {"SLM_CONFIG"                           , 0x0000001f, 0x00000001, 0x00000001},
    {"SLM_TEST_ID"                          , 0x00000020, 0x00000001, 0x00000001},
    {"SLM_PEER_LIST"                        , 0x00000021, 0x00000008, 0x00000001},
    {"G_8113_1_CFG"                         , 0x00000029, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID"                , 0x0000002a, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID1"               , 0x0000002b, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID2"               , 0x0000002c, 0x00000001, 0x00000001},
    {"G_8113_1_REMOTE_MIPID3"               , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RX_SEL_OAM_CNT"                       , 0x00000000, 0x00000001, 0x00000001},
    {"RX_OAM_FRM_CNT"                       , 0x00000001, 0x00000001, 0x00000001},
    {"TX_SEL_OAM_CNT"                       , 0x00000002, 0x00000001, 0x00000001},
    {"TX_OAM_FRM_CNT"                       , 0x00000003, 0x00000001, 0x00000001},
    {"CCM_RX_FRM_CNT"                       , 0x00000004, 0x00000001, 0x00000001},
    {"CCM_TX_SEQ_CFG"                       , 0x00000005, 0x00000001, 0x00000001},
    {"CCM_RX_SEQ_CFG"                       , 0x00000006, 0x00000001, 0x00000001},
    {"CCM_RX_WARNING"                       , 0x00000007, 0x00000001, 0x00000001},
    {"CCM_ERR"                              , 0x00000008, 0x00000001, 0x00000001},
    {"CCM_RX_ERR_1"                         , 0x00000009, 0x00000001, 0x00000001},
    {"LBM_TX_TRANSID_CFG"                   , 0x0000000a, 0x00000001, 0x00000001},
    {"LBR_TX_FRM_CNT"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"LBR_RX_TRANSID_CFG"                   , 0x0000000c, 0x00000001, 0x00000001},
    {"LBR_RX_FRM_CNT"                       , 0x0000000d, 0x00000001, 0x00000001},
    {"LBR_RX_TRANSID_ERR_CNT"               , 0x0000000e, 0x00000001, 0x00000001},
    {"DM_PDU_CNT"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"LM_PDU_CNT"                           , 0x00000010, 0x00000001, 0x00000001},
    {"TX_OAM_DISCARD"                       , 0x00000011, 0x00000001, 0x00000001},
    {"RX_OAM_DISCARD"                       , 0x00000012, 0x00000001, 0x00000001},
    {"PDU_EXTRACT"                          , 0x00000013, 0x00000001, 0x00000001},
    {"AUTO_HIT_ME_ONCE"                     , 0x00000014, 0x00000001, 0x00000001},
    {"SYNLM_EXTRACT"                        , 0x00000015, 0x00000001, 0x00000001},
    {"OAM_TX_STICKY"                        , 0x00000016, 0x00000001, 0x00000001},
    {"OAM_RX_STICKY"                        , 0x00000017, 0x00000001, 0x00000001},
    {"OAM_RX_STICKY2"                       , 0x00000018, 0x00000001, 0x00000001},
    {"CCM_STAT"                             , 0x00000019, 0x00000001, 0x00000001},
    {"CCM_STAT_2"                           , 0x0000001a, 0x00000001, 0x00000001},
    {"CCM_RX_LAST"                          , 0x0000001b, 0x00000001, 0x00000001},
    {"AIS_STAT"                             , 0x0000001c, 0x00000001, 0x00000001},
    {"AIS_RX_LAST"                          , 0x0000001d, 0x00000001, 0x00000001},
    {"LCK_STAT"                             , 0x0000001e, 0x00000001, 0x00000001},
    {"LCK_RX_LAST"                          , 0x0000001f, 0x00000001, 0x00000001},
    {"CSF_STAT"                             , 0x00000020, 0x00000001, 0x00000001},
    {"CSF_RX_LAST"                          , 0x00000021, 0x00000001, 0x00000001},
    {"INTR_STICKY"                          , 0x00000022, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x00000023, 0x00000001, 0x00000001},
    {"SLM_TX_FRM_CNT"                       , 0x00000024, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_STAT_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"BLK_STICKY"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CCM_LM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CCM_TX_FCB_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"CCM_RX_FCB_CFG"                       , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONTEXT_ANA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CT_OAM_COMMON_ANA"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CT_OAM_COMMON1_ANA"                   , 0x00000001, 0x00000001, 0x00000001},
    {"CT_OAM_INFO_ANA"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CT_OAM_INFO1_ANA"                     , 0x00000003, 0x00000001, 0x00000001},
    {"CT_OAM_CCM_TLV_INFO_ANA"              , 0x00000004, 0x00000001, 0x00000001},
    {"CT_OAM_L3_INFO_ANA"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CT_OAM_DATA_ANA"                      , 0x00000006, 0x00000001, 0x00000001},
    {"CT_OAM_DATA1_ANA"                     , 0x00000007, 0x00000001, 0x00000001},
    {"CT_OAM_MRP_DELTA_TS_ANA"              , 0x00000008, 0x00000001, 0x00000001},
    {"CT_OAM_MRP_SEQ_ANA"                   , 0x00000009, 0x00000001, 0x00000001},
    {"CT_OAM_MRP_INFO_ANA"                  , 0x0000000a, 0x00000001, 0x00000001},
    {"CT_OAM_DLR_INFO_ANA"                  , 0x0000000b, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CONTEXT_REW[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CT_OAM_COMMON_REW"                    , 0x00000000, 0x00000001, 0x00000001},
    {"CT_OAM_COMMON1_REW"                   , 0x00000001, 0x00000001, 0x00000001},
    {"CT_OAM_INFO_REW"                      , 0x00000002, 0x00000001, 0x00000001},
    {"CT_OAM_INTO1_REW"                     , 0x00000003, 0x00000001, 0x00000001},
    {"CT_OAM_CCM_TLV_INFO_REW"              , 0x00000004, 0x00000001, 0x00000001},
    {"CT_OAM_L3_INFO_REW"                   , 0x00000005, 0x00000001, 0x00000001},
    {"CT_OAM_DATA_REW"                      , 0x00000006, 0x00000001, 0x00000001},
    {"CT_OAM_DATA1_REW"                     , 0x00000007, 0x00000001, 0x00000001},
    {"CT_OAM_MRP_INFO_REW"                  , 0x00000008, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_VOE_CRC_ERR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"LBR_CRC_ERR_CNT"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_ANA_COSID_MAP_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COSID_MAP_TABLE_ANA"                  , 0x00000000, 0x00000001, 0x00000001},
    {"COSID_MAP_CFG_ANA"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_REW_COSID_MAP_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"COSID_MAP_TABLE_REW"                  , 0x00000000, 0x00000001, 0x00000001},
    {"COSID_MAP_CFG_REW"                    , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_PORT_COSID_MAP_CONF[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PORT_RX_COSID_MAP"                    , 0x00000000, 0x00000001, 0x00000001},
    {"PORT_RX_COSID_MAP1"                   , 0x00000001, 0x00000001, 0x00000001},
    {"PORT_TX_COSID_MAP"                    , 0x00000002, 0x00000001, 0x00000001},
    {"PORT_TX_COSID_MAP1"                   , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_SAM_COSID_SEQ_CNT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SAM_LBM_TX_TRANSID"                   , 0x00000000, 0x00000007, 0x00000001},
    {"SAM_LBR_TX_FRM_CNT"                   , 0x00000007, 0x00000007, 0x00000001},
    {"SAM_LBR_RX_FRM_CNT"                   , 0x0000000e, 0x00000007, 0x00000001},
    {"SAM_LBR_RX_TRANSID"                   , 0x00000015, 0x00000007, 0x00000001},
    {"SAM_LBR_RX_TRANSID_ERR_CNT"           , 0x0000001c, 0x00000007, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_RAM_CTRL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"RAM_INIT"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_COREMEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CM_ADDR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"CM_DATA_WR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"CM_DATA_RD"                           , 0x00000002, 0x00000001, 0x00000001},
    {"CM_OP"                                , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VOP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"COMMON"                               , 0x00000f6a, 0x00000001, 0x00000069, regs_within_VOP_COMMON},
    {"VOE_CONF_REG"                         , 0x00000ec0, 0x0000002a, 0x00000001, regs_within_VOP_VOE_CONF_REG},
    {"VOE_CONF"                             , 0x00000000, 0x0000002a, 0x00000040, regs_within_VOP_VOE_CONF},
    {"VOE_STAT"                             , 0x00001000, 0x0000002a, 0x00000040, regs_within_VOP_VOE_STAT},
    {"VOE_STAT_REG"                         , 0x00000f00, 0x0000002a, 0x00000001, regs_within_VOP_VOE_STAT_REG},
    {"VOE_CCM_LM"                           , 0x00000a80, 0x0000002a, 0x00000002, regs_within_VOP_VOE_CCM_LM},
#ifndef VTSS_RELEASE
    {"VOE_CONTEXT_ANA"                      , 0x00002800, 0x0000004d, 0x00000010, regs_within_VOP_VOE_CONTEXT_ANA},
#endif
#ifndef VTSS_RELEASE
    {"VOE_CONTEXT_REW"                      , 0x00000c00, 0x00000029, 0x00000010, regs_within_VOP_VOE_CONTEXT_REW},
#endif
    {"VOE_CRC_ERR"                          , 0x00000f40, 0x0000002a, 0x00000001, regs_within_VOP_VOE_CRC_ERR},
    {"ANA_COSID_MAP_CONF"                   , 0x00000b80, 0x00000018, 0x00000002, regs_within_VOP_ANA_COSID_MAP_CONF},
    {"REW_COSID_MAP_CONF"                   , 0x00000bc0, 0x00000018, 0x00000002, regs_within_VOP_REW_COSID_MAP_CONF},
    {"PORT_COSID_MAP_CONF"                  , 0x00000b00, 0x00000012, 0x00000004, regs_within_VOP_PORT_COSID_MAP_CONF},
    {"SAM_COSID_SEQ_CNT"                    , 0x00002000, 0x00000020, 0x00000040, regs_within_VOP_SAM_COSID_SEQ_CNT},
    {"RAM_CTRL"                             , 0x00000ad4, 0x00000001, 0x00000001, regs_within_VOP_RAM_CTRL},
#ifndef VTSS_RELEASE
    {"COREMEM"                              , 0x00000ad5, 0x00000001, 0x00000004, regs_within_VOP_COREMEM},
#endif
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VOP_DLR_VOE_CONF_DLR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"DLR_CTRL"                             , 0x00000001, 0x00000001, 0x00000001},
    {"DLR_FWD_CTRL"                         , 0x00000002, 0x00000001, 0x00000001},
    {"DLR_MASK_CFG"                         , 0x00000003, 0x00000001, 0x00000001},
    {"BCN_FWD_CTRL"                         , 0x00000004, 0x00000001, 0x00000001},
    {"BCN_CFG"                              , 0x00000005, 0x00000001, 0x00000001},
    {"ADV_FWD_CTRL"                         , 0x00000006, 0x00000001, 0x00000001},
    {"ADV_CFG"                              , 0x00000007, 0x00000001, 0x00000001},
    {"DLR_PREC_CFG"                         , 0x00000008, 0x00000001, 0x00000001},
    {"DLR_MAC_LSB"                          , 0x00000009, 0x00000001, 0x00000001},
    {"DLR_MAC_MSB"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"GW_MAC_LSB"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"GW_MAC_MSB"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"DLR_TX_CFG"                           , 0x0000000d, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_DLR_VOE_STAT_DLR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"DLR_RX_SEQ"                           , 0x00000000, 0x00000002, 0x00000001},
    {"DLR_TX_SEQ"                           , 0x00000002, 0x00000002, 0x00000001},
    {"BCN_STAT"                             , 0x00000004, 0x00000001, 0x00000001},
    {"BCN_FAULT_HMO"                        , 0x00000005, 0x00000001, 0x00000001},
    {"BCN_LOC_HMO"                          , 0x00000006, 0x00000001, 0x00000001},
    {"BCN_RX_CNT"                           , 0x00000007, 0x00000001, 0x00000001},
    {"BCN_RX_LOC_CNT"                       , 0x00000008, 0x00000001, 0x00000001},
    {"ADV_STAT"                             , 0x00000009, 0x00000001, 0x00000001},
    {"ADV_LOC_HMO"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"ADV_RX_CNT"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"ADV_RX_LOC_CNT"                       , 0x0000000c, 0x00000001, 0x00000001},
    {"DLR_STICKY"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"DLR_INTR_ENA"                         , 0x0000000e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VOP_DLR[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VOE_CONF_DLR"                         , 0x00000000, 0x0000002a, 0x00000010, regs_within_VOP_DLR_VOE_CONF_DLR},
    {"VOE_STAT_DLR"                         , 0x00000400, 0x0000002a, 0x00000010, regs_within_VOP_DLR_VOE_STAT_DLR},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_VOP_MRP_VOE_CONF_MRP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VOE_COMMON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"MRP_CTRL"                             , 0x00000001, 0x00000001, 0x00000001},
    {"MRP_FWD_CTRL"                         , 0x00000002, 0x00000001, 0x00000001},
    {"RING_MASK_CFG"                        , 0x00000003, 0x00000001, 0x00000001},
    {"ICON_MASK_CFG"                        , 0x00000004, 0x00000001, 0x00000001},
    {"TST_FWD_CTRL"                         , 0x00000005, 0x00000001, 0x00000001},
    {"TST_CFG"                              , 0x00000006, 0x00000001, 0x00000001},
    {"TST_PRIO_CFG"                         , 0x00000007, 0x00000001, 0x00000001},
    {"ITST_FWD_CTRL"                        , 0x00000008, 0x00000001, 0x00000001},
    {"ITST_CFG"                             , 0x00000009, 0x00000001, 0x00000001},
    {"MRP_MAC_LSB"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"MRP_MAC_MSB"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"BEST_MAC_LSB"                         , 0x0000000c, 0x00000001, 0x00000001},
    {"BEST_MAC_MSB"                         , 0x0000000d, 0x00000001, 0x00000001},
    {"MRP_TX_CFG"                           , 0x0000000e, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_VOP_MRP_VOE_STAT_MRP[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TST_RX_CNT"                           , 0x00000000, 0x00000001, 0x00000001},
    {"TST_DELTA_TS"                         , 0x00000001, 0x00000001, 0x00000001},
    {"TST_STAT"                             , 0x00000002, 0x00000001, 0x00000001},
    {"NXT_LOC_HMO"                          , 0x00000003, 0x00000001, 0x00000001},
    {"TST_PRIO_STAT"                        , 0x00000004, 0x00000001, 0x00000001},
    {"ITST_STAT"                            , 0x00000005, 0x00000001, 0x00000001},
    {"ITST_NXT_LOC_HMO"                     , 0x00000006, 0x00000001, 0x00000001},
    {"ITST_RX_CNT"                          , 0x00000007, 0x00000001, 0x00000001},
    {"ITST_DELTA_TS"                        , 0x00000008, 0x00000001, 0x00000001},
    {"MRP_RX_SEQ"                           , 0x00000009, 0x00000002, 0x00000001},
    {"MRP_TX_SEQ"                           , 0x0000000b, 0x00000002, 0x00000001},
    {"MRP_STICKY"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"MRP_INTR_ENA"                         , 0x0000000e, 0x00000001, 0x00000001},
    {"TST_RX_LOC_CNT"                       , 0x0000000f, 0x00000001, 0x00000001},
    {"ITST_RX_LOC_CNT"                      , 0x00000010, 0x00000001, 0x00000001},
    {"TST_RX_TS"                            , 0x00000011, 0x00000001, 0x00000001},
    {"TST_TX_TS"                            , 0x00000012, 0x00000001, 0x00000001},
    {"ITST_RX_TS"                           , 0x00000013, 0x00000001, 0x00000001},
    {"ITST_TX_TS"                           , 0x00000014, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_VOP_MRP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"VOE_CONF_MRP"                         , 0x00000800, 0x0000002a, 0x00000010, regs_within_VOP_MRP_VOE_CONF_MRP},
    {"VOE_STAT_MRP"                         , 0x00000000, 0x0000002a, 0x00000020, regs_within_VOP_MRP_VOE_STAT_MRP},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_XQS_SYSTEM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"STAT_CNT_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {"MAP_CFG_CFG"                          , 0x00000001, 0x00000001, 0x00000001},
    {"FWD_CTRL"                             , 0x00000002, 0x00000001, 0x00000001},
    {"FWD_DROP_EVENTS"                      , 0x00000003, 0x00000017, 0x00000001},
    {"FWD_STAT_CNT"                         , 0x00000049, 0x00000005, 0x00000001},
    {"FWD_CPU_DROP_CNT"                     , 0x0000004e, 0x00000001, 0x00000001},
    {"FWD_CT_CFG"                           , 0x0000004f, 0x00000012, 0x00000001},
    {"QMAP_PORT_MODE"                       , 0x00000090, 0x00000017, 0x00000001},
    {"QMAP_EACL"                            , 0x000000d6, 0x00000001, 0x00000001},
    {"STAT_CFG"                             , 0x000000d7, 0x00000001, 0x00000001},
    {"MIRROR_CFG"                           , 0x000000d8, 0x00000001, 0x00000001},
    {"CPUQ_DISCARD"                         , 0x000000d9, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QMAP_VPORT_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QMAP_VPORT_TBL"                       , 0x00000000, 0x00000017, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QMAP_SE_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QMAP_SE_TBL"                          , 0x00000000, 0x00000001, 0x00000001},
    {"QMAP_CT_ESP"                          , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QMAP_QOS_TBL[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QMAP_QOS_TBL"                         , 0x00000000, 0x00000001, 0x00000001},
    {"QMAP_QOS_SIZE"                        , 0x00000001, 0x00000001, 0x00000001},
    {"DROP_STAT_CTRL"                       , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_QUEUE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QUEUE_SIZE"                           , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_SE[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_SE_USE"                        , 0x00000000, 0x00000001, 0x00000001},
    {"QLIMIT_CONG_CNT"                      , 0x00000001, 0x00000001, 0x00000001},
    {"QLIMIT_SE_SHR"                        , 0x00000002, 0x00000001, 0x00000001},
    {"QLIMIT_SE_CLASS"                      , 0x00000003, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_CFG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_PORT_CFG"                      , 0x00000000, 0x00000017, 0x00000001},
    {"QLIMIT_DP_CFG"                        , 0x00000046, 0x00000004, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_SHR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_SHR_TOP_CFG"                   , 0x00000000, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_ATOP_CFG"                  , 0x00000001, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_CTOP_CFG"                  , 0x00000002, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_QLIM_CFG"                  , 0x00000003, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_QDIV_CFG"                  , 0x00000004, 0x00000001, 0x00000001},
    {"QLIMIT_QUE_CONG_CFG"                  , 0x00000005, 0x00000001, 0x00000001},
    {"QLIMIT_SE_CONG_CFG"                   , 0x00000006, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_QDIVMAX_CFG"               , 0x00000007, 0x00000001, 0x00000001},
    {"QLIMIT_SE_EIR_CFG"                    , 0x00000008, 0x00000001, 0x00000001},
    {"QLIMIT_CONG_CNT_STAT"                 , 0x00000009, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_FILL_STAT"                 , 0x0000000a, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_WM_STAT"                   , 0x0000000b, 0x00000001, 0x00000001},
    {"QLIMIT_CLASS"                         , 0x0000000c, 0x0000000c, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_QLIMIT_MON[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QLIMIT_MON_CFG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"QLIMIT_CONG_CNT_MAX_STAT"             , 0x00000001, 0x00000001, 0x00000001},
    {"QLIMIT_SHR_FILL_MAX_STAT"             , 0x00000002, 0x00000001, 0x00000001},
    {"QLIMIT_CLASS_USE_MAX_STAT"            , 0x00000003, 0x0000000c, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_XQS_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNT"                                  , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_XQS[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SYSTEM"                               , 0x000004ac, 0x00000001, 0x000000da, regs_within_XQS_SYSTEM},
    {"QMAP_VPORT_TBL"                       , 0x00000400, 0x00000004, 0x00000020, regs_within_XQS_QMAP_VPORT_TBL},
    {"QMAP_SE_TBL"                          , 0x000004a0, 0x00000004, 0x00000002, regs_within_XQS_QMAP_SE_TBL},
    {"QMAP_QOS_TBL"                         , 0x00000480, 0x00000004, 0x00000004, regs_within_XQS_QMAP_QOS_TBL},
    {"QLIMIT_QUEUE"                         , 0x000004a8, 0x00000004, 0x00000001, regs_within_XQS_QLIMIT_QUEUE},
    {"QLIMIT_SE"                            , 0x00000490, 0x00000004, 0x00000004, regs_within_XQS_QLIMIT_SE},
    {"QLIMIT_CFG"                           , 0x00000586, 0x00000001, 0x0000004a, regs_within_XQS_QLIMIT_CFG},
    {"QLIMIT_SHR"                           , 0x000005d0, 0x00000004, 0x00000018, regs_within_XQS_QLIMIT_SHR},
    {"QLIMIT_MON"                           , 0x00000630, 0x00000004, 0x0000000f, regs_within_XQS_QLIMIT_MON},
    {"STAT"                                 , 0x00000000, 0x00000400, 0x00000001, regs_within_XQS_STAT},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_AES_AES_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AES_CR"                               , 0x00000000, 0x00000001, 0x00000001},
    {"AES_MR"                               , 0x00000001, 0x00000001, 0x00000001},
    {"AES_IER"                              , 0x00000004, 0x00000001, 0x00000001},
    {"AES_IDR"                              , 0x00000005, 0x00000001, 0x00000001},
    {"AES_IMR"                              , 0x00000006, 0x00000001, 0x00000001},
    {"AES_ISR"                              , 0x00000007, 0x00000001, 0x00000001},
    {"AES_KEYWR0"                           , 0x00000008, 0x00000001, 0x00000001},
    {"AES_KEYWR1"                           , 0x00000009, 0x00000001, 0x00000001},
    {"AES_KEYWR2"                           , 0x0000000a, 0x00000001, 0x00000001},
    {"AES_KEYWR3"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"AES_KEYWR4"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"AES_KEYWR5"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"AES_KEYWR6"                           , 0x0000000e, 0x00000001, 0x00000001},
    {"AES_KEYWR7"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"AES_IDATAR0"                          , 0x00000010, 0x00000001, 0x00000001},
    {"AES_IDATAR1"                          , 0x00000011, 0x00000001, 0x00000001},
    {"AES_IDATAR2"                          , 0x00000012, 0x00000001, 0x00000001},
    {"AES_IDATAR3"                          , 0x00000013, 0x00000001, 0x00000001},
    {"AES_ODATAR0"                          , 0x00000014, 0x00000001, 0x00000001},
    {"AES_ODATAR1"                          , 0x00000015, 0x00000001, 0x00000001},
    {"AES_ODATAR2"                          , 0x00000016, 0x00000001, 0x00000001},
    {"AES_ODATAR3"                          , 0x00000017, 0x00000001, 0x00000001},
    {"AES_IVR0"                             , 0x00000018, 0x00000001, 0x00000001},
    {"AES_IVR1"                             , 0x00000019, 0x00000001, 0x00000001},
    {"AES_IVR2"                             , 0x0000001a, 0x00000001, 0x00000001},
    {"AES_IVR3"                             , 0x0000001b, 0x00000001, 0x00000001},
    {"AES_AADLENR"                          , 0x0000001c, 0x00000001, 0x00000001},
    {"AES_CLENR"                            , 0x0000001d, 0x00000001, 0x00000001},
    {"AES_GHASHR0"                          , 0x0000001e, 0x00000001, 0x00000001},
    {"AES_GHASHR1"                          , 0x0000001f, 0x00000001, 0x00000001},
    {"AES_GHASHR2"                          , 0x00000020, 0x00000001, 0x00000001},
    {"AES_GHASHR3"                          , 0x00000021, 0x00000001, 0x00000001},
    {"AES_TAGR0"                            , 0x00000022, 0x00000001, 0x00000001},
    {"AES_TAGR1"                            , 0x00000023, 0x00000001, 0x00000001},
    {"AES_TAGR2"                            , 0x00000024, 0x00000001, 0x00000001},
    {"AES_TAGR3"                            , 0x00000025, 0x00000001, 0x00000001},
    {"AES_CTRR"                             , 0x00000026, 0x00000001, 0x00000001},
    {"AES_GCMHR0"                           , 0x00000027, 0x00000001, 0x00000001},
    {"AES_GCMHR1"                           , 0x00000028, 0x00000001, 0x00000001},
    {"AES_GCMHR2"                           , 0x00000029, 0x00000001, 0x00000001},
    {"AES_GCMHR3"                           , 0x0000002a, 0x00000001, 0x00000001},
    {"AES_EMR"                              , 0x0000002c, 0x00000001, 0x00000001},
    {"AES_BCNT"                             , 0x0000002d, 0x00000001, 0x00000001},
    {"AES_TWR0"                             , 0x00000030, 0x00000001, 0x00000001},
    {"AES_TWR1"                             , 0x00000031, 0x00000001, 0x00000001},
    {"AES_TWR2"                             , 0x00000032, 0x00000001, 0x00000001},
    {"AES_TWR3"                             , 0x00000033, 0x00000001, 0x00000001},
    {"AES_ALPHAR0"                          , 0x00000034, 0x00000001, 0x00000001},
    {"AES_ALPHAR1"                          , 0x00000035, 0x00000001, 0x00000001},
    {"AES_ALPHAR2"                          , 0x00000036, 0x00000001, 0x00000001},
    {"AES_ALPHAR3"                          , 0x00000037, 0x00000001, 0x00000001},
    {"AES_WPMR"                             , 0x00000039, 0x00000001, 0x00000001},
    {"AES_WPSR"                             , 0x0000003a, 0x00000001, 0x00000001},
    {"AES_VERSION"                          , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_AES[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"AES_REGS"                             , 0x00000000, 0x00000001, 0x00000040, regs_within_AES_AES_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_APP_CPU_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GPR"                                  , 0x00000000, 0x00000020, 0x00000001},
    {"BUILDID"                              , 0x00000020, 0x00000001, 0x00000001},
    {"RESET"                                , 0x00000021, 0x00000001, 0x00000001},
    {"RESET_PROT_STAT"                      , 0x00000022, 0x00000001, 0x00000001},
    {"GENERAL_CTRL"                         , 0x00000023, 0x00000001, 0x00000001},
    {"GENERAL_STAT"                         , 0x00000024, 0x00000001, 0x00000001},
    {"CPU_DBG"                              , 0x00000025, 0x00000001, 0x00000001},
    {"CPU_HALT"                             , 0x00000026, 0x00000001, 0x00000001},
    {"PROC_CTRL"                            , 0x00000027, 0x00000001, 0x00000001},
    {"PROC_STAT"                            , 0x00000028, 0x00000001, 0x00000001},
    {"CPU0_VECTORTABLE_BAR"                 , 0x00000029, 0x00000001, 0x00000001},
    {"DCLS_COMP_CTRL"                       , 0x0000002a, 0x00000001, 0x00000001},
    {"DCLS_COMP_STATUS"                     , 0x0000002b, 0x00000001, 0x00000001},
    {"DCLS_COMP_INT_EN"                     , 0x0000002c, 0x00000001, 0x00000001},
    {"CFG_INTR_INV"                         , 0x0000002d, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_BUSPROT_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XDMAC_BUSPROT"                        , 0x00000000, 0x00000001, 0x00000001},
    {"FDMA0_BUSPROT"                        , 0x00000001, 0x00000001, 0x00000001},
    {"FDMA1_BUSPROT"                        , 0x00000002, 0x00000001, 0x00000001},
    {"OCR_BUSPROT"                          , 0x00000003, 0x00000001, 0x00000001},
    {"EXTMASTER_BUSPROT"                    , 0x00000004, 0x00000001, 0x00000001},
    {"SWCCSR_BUSPROT"                       , 0x00000005, 0x00000001, 0x00000001},
    {"CPUREGS_BUSPROT"                      , 0x00000006, 0x00000001, 0x00000001},
    {"AXI2STDAPB_BUSPROT"                   , 0x00000007, 0x00000001, 0x00000001},
    {"HBRIDGE_BUSPROT"                      , 0x00000008, 0x00000001, 0x00000001},
    {"R52PM_BUSPROT"                        , 0x00000009, 0x00000001, 0x00000001},
    {"R52PS_BUSPROT"                        , 0x0000000a, 0x00000001, 0x00000001},
    {"R52PLLPM_BUSPROT"                     , 0x0000000b, 0x00000001, 0x00000001},
    {"TO_SECSS_BUSPROT"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"FROM_SECSS_BUSPROT"                   , 0x0000000d, 0x00000001, 0x00000001},
    {"SBISTC_BUSPROT"                       , 0x0000000e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_CCPM_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CCPM_INSTANCE_0_DATA_REG"             , 0x00000000, 0x00000001, 0x00000001},
    {"CCPM_MISCOMP_INT_EVENT_REG"           , 0x00000001, 0x00000001, 0x00000001},
    {"CCPM_MISCOMP_INT_EN_REG"              , 0x00000002, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_MIIM_TARGET[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MIIM_TARGET_CFG"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_VCORE_ACC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"VCORE_ACC_CFG"                        , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_MSIX_ACC[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MSIX_ACC_CFG"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_EXT_IF_ACC_STAT[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"EXT_IF_ACC_STAT"                      , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_INTR[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"INTR_RAW"                             , 0x00000000, 0x00000001, 0x00000001},
    {"INTR_RAW1"                            , 0x00000001, 0x00000001, 0x00000001},
    {"INTR_RAW2"                            , 0x00000002, 0x00000001, 0x00000001},
    {"INTR_RAW3"                            , 0x00000003, 0x00000001, 0x00000001},
    {"INTR_RAW4"                            , 0x00000004, 0x00000001, 0x00000001},
    {"INTR_TRIGGER"                         , 0x00000005, 0x00000002, 0x00000001},
    {"INTR_TRIGGER1"                        , 0x00000007, 0x00000002, 0x00000001},
    {"INTR_TRIGGER2"                        , 0x00000009, 0x00000002, 0x00000001},
    {"INTR_TRIGGER3"                        , 0x0000000b, 0x00000002, 0x00000001},
    {"INTR_TRIGGER4"                        , 0x0000000d, 0x00000002, 0x00000001},
    {"INTR_FORCE"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"INTR_FORCE1"                          , 0x00000010, 0x00000001, 0x00000001},
    {"INTR_FORCE2"                          , 0x00000011, 0x00000001, 0x00000001},
    {"INTR_FORCE3"                          , 0x00000012, 0x00000001, 0x00000001},
    {"INTR_FORCE4"                          , 0x00000013, 0x00000001, 0x00000001},
    {"INTR_STICKY"                          , 0x00000014, 0x00000001, 0x00000001},
    {"INTR_STICKY1"                         , 0x00000015, 0x00000001, 0x00000001},
    {"INTR_STICKY2"                         , 0x00000016, 0x00000001, 0x00000001},
    {"INTR_STICKY3"                         , 0x00000017, 0x00000001, 0x00000001},
    {"INTR_STICKY4"                         , 0x00000018, 0x00000001, 0x00000001},
    {"INTR_BYPASS"                          , 0x00000019, 0x00000001, 0x00000001},
    {"INTR_BYPASS1"                         , 0x0000001a, 0x00000001, 0x00000001},
    {"INTR_BYPASS2"                         , 0x0000001b, 0x00000001, 0x00000001},
    {"INTR_BYPASS3"                         , 0x0000001c, 0x00000001, 0x00000001},
    {"INTR_BYPASS4"                         , 0x0000001d, 0x00000001, 0x00000001},
    {"INTR_ENA"                             , 0x0000001e, 0x00000001, 0x00000001},
    {"INTR_ENA1"                            , 0x0000001f, 0x00000001, 0x00000001},
    {"INTR_ENA2"                            , 0x00000020, 0x00000001, 0x00000001},
    {"INTR_ENA3"                            , 0x00000021, 0x00000001, 0x00000001},
    {"INTR_ENA4"                            , 0x00000022, 0x00000001, 0x00000001},
    {"INTR_ENA_CLR"                         , 0x00000023, 0x00000001, 0x00000001},
    {"INTR_ENA_CLR1"                        , 0x00000024, 0x00000001, 0x00000001},
    {"INTR_ENA_CLR2"                        , 0x00000025, 0x00000001, 0x00000001},
    {"INTR_ENA_CLR3"                        , 0x00000026, 0x00000001, 0x00000001},
    {"INTR_ENA_CLR4"                        , 0x00000027, 0x00000001, 0x00000001},
    {"INTR_ENA_SET"                         , 0x00000028, 0x00000001, 0x00000001},
    {"INTR_ENA_SET1"                        , 0x00000029, 0x00000001, 0x00000001},
    {"INTR_ENA_SET2"                        , 0x0000002a, 0x00000001, 0x00000001},
    {"INTR_ENA_SET3"                        , 0x0000002b, 0x00000001, 0x00000001},
    {"INTR_ENA_SET4"                        , 0x0000002c, 0x00000001, 0x00000001},
    {"INTR_IDENT"                           , 0x0000002d, 0x00000001, 0x00000001},
    {"INTR_IDENT1"                          , 0x0000002e, 0x00000001, 0x00000001},
    {"INTR_IDENT2"                          , 0x0000002f, 0x00000001, 0x00000001},
    {"INTR_IDENT3"                          , 0x00000030, 0x00000001, 0x00000001},
    {"INTR_IDENT4"                          , 0x00000031, 0x00000001, 0x00000001},
    {"DST_INTR_MAP"                         , 0x00000032, 0x00000005, 0x00000001},
    {"DST_INTR_MAP1"                        , 0x00000037, 0x00000005, 0x00000001},
    {"DST_INTR_MAP2"                        , 0x0000003c, 0x00000005, 0x00000001},
    {"DST_INTR_MAP3"                        , 0x00000041, 0x00000005, 0x00000001},
    {"DST_INTR_MAP4"                        , 0x00000046, 0x00000005, 0x00000001},
    {"DST_INTR_IDENT"                       , 0x0000004b, 0x00000005, 0x00000001},
    {"DST_INTR_IDENT1"                      , 0x00000050, 0x00000005, 0x00000001},
    {"DST_INTR_IDENT2"                      , 0x00000055, 0x00000005, 0x00000001},
    {"DST_INTR_IDENT3"                      , 0x0000005a, 0x00000005, 0x00000001},
    {"DST_INTR_IDENT4"                      , 0x0000005f, 0x00000005, 0x00000001},
    {"EXT_SRC_INTR_POL"                     , 0x00000064, 0x00000001, 0x00000001},
    {"EXT_DST_INTR_POL"                     , 0x00000065, 0x00000001, 0x00000001},
    {"EXT_DST_INTR_DRV"                     , 0x00000066, 0x00000001, 0x00000001},
    {"DEV_INTR_POL"                         , 0x00000067, 0x00000001, 0x00000001},
    {"DEV_INTR_RAW"                         , 0x00000068, 0x00000001, 0x00000001},
    {"DEV_INTR_TRIGGER"                     , 0x00000069, 0x00000002, 0x00000001},
    {"DEV_INTR_STICKY"                      , 0x0000006b, 0x00000001, 0x00000001},
    {"DEV_INTR_BYPASS"                      , 0x0000006c, 0x00000001, 0x00000001},
    {"DEV_INTR_ENA"                         , 0x0000006d, 0x00000001, 0x00000001},
    {"DEV_INTR_IDENT"                       , 0x0000006e, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_OCR_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"OCR_PARITY_CTRL"                      , 0x00000000, 0x00000001, 0x00000001},
    {"OCR_RAM_ECC_BYPASS_0"                 , 0x00000001, 0x00000001, 0x00000001},
    {"OCR_RAM_ECC_BYPASS_1"                 , 0x00000002, 0x00000001, 0x00000001},
    {"OCR_RAM_ERR_INJECT_0"                 , 0x00000003, 0x00000001, 0x00000001},
    {"OCR_RAM_ERR_INJECT_1"                 , 0x00000004, 0x00000001, 0x00000001},
    {"OCR_RAM_ERR_INJECT_2"                 , 0x00000005, 0x00000001, 0x00000001},
    {"OCR_RAM_ERR_INJECT_3"                 , 0x00000006, 0x00000001, 0x00000001},
    {"OCR_RAM_LOW_POWER_0"                  , 0x00000007, 0x00000001, 0x00000001},
    {"OCR_RAM_LOW_POWER_1"                  , 0x00000008, 0x00000001, 0x00000001},
    {"OCR_RAM_INITIALIZATION"               , 0x00000009, 0x00000001, 0x00000001},
    {"OCR_RAM_REGION_START_ADDR"            , 0x0000000a, 0x00000010, 0x00000001},
    {"OCR_RAM_REGION_END_ADDR"              , 0x0000001a, 0x00000010, 0x00000001},
    {"OCR_RAM_WRITE_PROTECT"                , 0x0000002a, 0x00000001, 0x00000001},
    {"OCR_ERR_DETECT_INT_EVENT_REG"         , 0x0000002b, 0x00000001, 0x00000001},
    {"OCR_ERR_DETECT_INT_EN_REG"            , 0x0000002c, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_PHY_DBG_STREAM[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PHY_DBG_CONFIG"                       , 0x00000000, 0x00000001, 0x00000001},
    {"PHY_TRACE_ENABLE"                     , 0x00000001, 0x00000001, 0x00000001},
    {"PHY_DBG_STATUS"                       , 0x00000002, 0x00000001, 0x00000001},
    {"PHY_TRACE_ADDR"                       , 0x00000003, 0x00000001, 0x00000001},
    {"PHY_TRACE_DATA0"                      , 0x00000004, 0x00000001, 0x00000001},
    {"PHY_TRACE_DATA1"                      , 0x00000005, 0x00000001, 0x00000001},
    {"PHY_TRACE_DATA2"                      , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_APP_CPU_SFR_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"AXIS_CFG"                             , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_APP_CPU[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"APP_CPU_REGS"                         , 0x00000000, 0x00000001, 0x0000002e, regs_within_APP_CPU_APP_CPU_REGS},
    {"BUSPROT_REGS"                         , 0x0000002e, 0x00000001, 0x0000000f, regs_within_APP_CPU_BUSPROT_REGS},
    {"CCPM_REGS"                            , 0x0000003d, 0x00000001, 0x00000003, regs_within_APP_CPU_CCPM_REGS},
    {"MIIM_TARGET"                          , 0x00000040, 0x00000001, 0x00000001, regs_within_APP_CPU_MIIM_TARGET},
    {"VCORE_ACC"                            , 0x00000041, 0x00000001, 0x00000001, regs_within_APP_CPU_VCORE_ACC},
#ifndef VTSS_RELEASE
    {"MSIX_ACC"                             , 0x00000042, 0x00000001, 0x00000001, regs_within_APP_CPU_MSIX_ACC},
#endif
#ifndef VTSS_RELEASE
    {"EXT_IF_ACC_STAT"                      , 0x00000043, 0x00000001, 0x00000001, regs_within_APP_CPU_EXT_IF_ACC_STAT},
#endif
    {"INTR"                                 , 0x00000044, 0x00000001, 0x0000006f, regs_within_APP_CPU_INTR},
    {"OCR_REGS"                             , 0x000000b3, 0x00000001, 0x0000002d, regs_within_APP_CPU_OCR_REGS},
    {"PHY_DBG_STREAM"                       , 0x000000e0, 0x00000001, 0x00000007, regs_within_APP_CPU_PHY_DBG_STREAM},
    {"SFR_REGS"                             , 0x000000e7, 0x00000001, 0x00000001, regs_within_APP_CPU_SFR_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_CPU_SYSCNT_CXTSGEN_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNTCR"                                , 0x00000000, 0x00000001, 0x00000001},
    {"CNTSR"                                , 0x00000001, 0x00000001, 0x00000001},
    {"CNTCVL"                               , 0x00000002, 0x00000001, 0x00000001},
    {"CNTCVU"                               , 0x00000003, 0x00000001, 0x00000001},
    {"CNTFID0"                              , 0x00000008, 0x00000001, 0x00000001},
    {"PIDR0"                                , 0x000003f8, 0x00000001, 0x00000001},
    {"PIDR1"                                , 0x000003f9, 0x00000001, 0x00000001},
    {"PIDR2"                                , 0x000003fa, 0x00000001, 0x00000001},
    {"PIDR3"                                , 0x000003fb, 0x00000001, 0x00000001},
    {"PIDR4"                                , 0x000003f4, 0x00000001, 0x00000001},
    {"CIDR0"                                , 0x000003fc, 0x00000001, 0x00000001},
    {"CIDR1"                                , 0x000003fd, 0x00000001, 0x00000001},
    {"CIDR2"                                , 0x000003fe, 0x00000001, 0x00000001},
    {"CIDR3"                                , 0x000003ff, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_CPU_SYSCNT[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CXTSGEN_REGISTERS"                    , 0x00000000, 0x00000001, 0x00000400, regs_within_CPU_SYSCNT_CXTSGEN_REGISTERS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_CPU_SYSCNT_RO_CXTSGEN_READ_REGISTERS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CNTCVL"                               , 0x00000000, 0x00000001, 0x00000001},
    {"CNTCVU"                               , 0x00000001, 0x00000001, 0x00000001},
    {"PIDR0"                                , 0x000003f8, 0x00000001, 0x00000001},
    {"PIDR1"                                , 0x000003f9, 0x00000001, 0x00000001},
    {"PIDR2"                                , 0x000003fa, 0x00000001, 0x00000001},
    {"PIDR3"                                , 0x000003fb, 0x00000001, 0x00000001},
    {"PIDR4"                                , 0x000003f4, 0x00000001, 0x00000001},
    {"CIDR0"                                , 0x000003fc, 0x00000001, 0x00000001},
    {"CIDR1"                                , 0x000003fd, 0x00000001, 0x00000001},
    {"CIDR2"                                , 0x000003fe, 0x00000001, 0x00000001},
    {"CIDR3"                                , 0x000003ff, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_CPU_SYSCNT_RO[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"CXTSGEN_READ_REGISTERS"               , 0x00000000, 0x00000001, 0x00000400, regs_within_CPU_SYSCNT_RO_CXTSGEN_READ_REGISTERS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_FLEXCOM_FLEXCOM_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FLEX_MR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"FLEX_RHR"                             , 0x00000004, 0x00000001, 0x00000001},
    {"FLEX_THR"                             , 0x00000008, 0x00000001, 0x00000001},
    {"FLEX_VERSION"                         , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_FLEXCOM_FLEXCOM_USART_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FLEX_US_CR"                           , 0x00000000, 0x00000001, 0x00000001},
    {"FLEX_US_MR"                           , 0x00000001, 0x00000001, 0x00000001},
    {"FLEX_US_IER"                          , 0x00000002, 0x00000001, 0x00000001},
    {"FLEX_US_IDR"                          , 0x00000003, 0x00000001, 0x00000001},
    {"FLEX_US_IMR"                          , 0x00000004, 0x00000001, 0x00000001},
    {"FLEX_US_CSR"                          , 0x00000005, 0x00000001, 0x00000001},
    {"FLEX_US_RHR"                          , 0x00000006, 0x00000001, 0x00000001},
    {"FLEX_US_FMT_RHR"                      , 0x00000006, 0x00000001, 0x00000001},
    {"FLEX_US_THR"                          , 0x00000007, 0x00000001, 0x00000001},
    {"FLEX_US_FMT_THR"                      , 0x00000007, 0x00000001, 0x00000001},
    {"FLEX_US_BRGR"                         , 0x00000008, 0x00000001, 0x00000001},
    {"FLEX_US_RTOR"                         , 0x00000009, 0x00000001, 0x00000001},
    {"FLEX_US_TTGR"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"FLEX_US_MAN"                          , 0x00000014, 0x00000001, 0x00000001},
    {"FLEX_US_CMPR"                         , 0x00000024, 0x00000001, 0x00000001},
    {"FLEX_US_FMR"                          , 0x00000028, 0x00000001, 0x00000001},
    {"FLEX_US_FLR"                          , 0x00000029, 0x00000001, 0x00000001},
    {"FLEX_US_FIER"                         , 0x0000002a, 0x00000001, 0x00000001},
    {"FLEX_US_FIDR"                         , 0x0000002b, 0x00000001, 0x00000001},
    {"FLEX_US_FIMR"                         , 0x0000002c, 0x00000001, 0x00000001},
    {"FLEX_US_FESR"                         , 0x0000002d, 0x00000001, 0x00000001},
    {"FLEX_US_WPMR"                         , 0x00000039, 0x00000001, 0x00000001},
    {"FLEX_US_WPSR"                         , 0x0000003a, 0x00000001, 0x00000001},
    {"FLEX_US_VERSION"                      , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_FLEXCOM_FLEXCOM_SPI_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FLEX_SPI_CR"                          , 0x00000000, 0x00000001, 0x00000001},
    {"FLEX_SPI_MR"                          , 0x00000001, 0x00000001, 0x00000001},
    {"FLEX_SPI_RDR"                         , 0x00000002, 0x00000001, 0x00000001},
    {"FLEX_SPI_FMT_RDR_8"                   , 0x00000002, 0x00000001, 0x00000001},
    {"FLEX_SPI_FMT_RDR_16"                  , 0x00000002, 0x00000001, 0x00000001},
    {"FLEX_SPI_TDR"                         , 0x00000003, 0x00000001, 0x00000001},
    {"FLEX_SPI_FMT_TDR"                     , 0x00000003, 0x00000001, 0x00000001},
    {"FLEX_SPI_SR"                          , 0x00000004, 0x00000001, 0x00000001},
    {"FLEX_SPI_IER"                         , 0x00000005, 0x00000001, 0x00000001},
    {"FLEX_SPI_IDR"                         , 0x00000006, 0x00000001, 0x00000001},
    {"FLEX_SPI_IMR"                         , 0x00000007, 0x00000001, 0x00000001},
    {"FLEX_SPI_CSR0"                        , 0x0000000c, 0x00000001, 0x00000001},
    {"FLEX_SPI_CSR1"                        , 0x0000000d, 0x00000001, 0x00000001},
    {"FLEX_SPI_FMR"                         , 0x00000010, 0x00000001, 0x00000001},
    {"FLEX_SPI_FLR"                         , 0x00000011, 0x00000001, 0x00000001},
    {"FLEX_SPI_CMPR"                        , 0x00000012, 0x00000001, 0x00000001},
    {"FLEX_SPI_CRCR"                        , 0x00000013, 0x00000001, 0x00000001},
    {"FLEX_SPI_TPMR"                        , 0x00000014, 0x00000001, 0x00000001},
    {"FLEX_SPI_TPHR"                        , 0x00000015, 0x00000001, 0x00000001},
    {"FLEX_SPI_WPMR"                        , 0x00000039, 0x00000001, 0x00000001},
    {"FLEX_SPI_WPSR"                        , 0x0000003a, 0x00000001, 0x00000001},
    {"FLEX_SPI_VERSION"                     , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_FLEXCOM_FLEXCOM_TWI_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FLEX_TWI_CR"                          , 0x00000000, 0x00000001, 0x00000001},
    {"FLEX_TWI_MMR"                         , 0x00000001, 0x00000001, 0x00000001},
    {"FLEX_TWI_SMR"                         , 0x00000002, 0x00000001, 0x00000001},
    {"FLEX_TWI_IADR"                        , 0x00000003, 0x00000001, 0x00000001},
    {"FLEX_TWI_CWGR"                        , 0x00000004, 0x00000001, 0x00000001},
    {"FLEX_TWI_SR"                          , 0x00000008, 0x00000001, 0x00000001},
    {"FLEX_TWI_IER"                         , 0x00000009, 0x00000001, 0x00000001},
    {"FLEX_TWI_IDR"                         , 0x0000000a, 0x00000001, 0x00000001},
    {"FLEX_TWI_IMR"                         , 0x0000000b, 0x00000001, 0x00000001},
    {"FLEX_TWI_RHR"                         , 0x0000000c, 0x00000001, 0x00000001},
    {"FLEX_TWI_FMT_RHR"                     , 0x0000000c, 0x00000001, 0x00000001},
    {"FLEX_TWI_THR"                         , 0x0000000d, 0x00000001, 0x00000001},
    {"FLEX_TWI_FMT_THR"                     , 0x0000000d, 0x00000001, 0x00000001},
    {"FLEX_TWI_SMBTR"                       , 0x0000000e, 0x00000001, 0x00000001},
    {"FLEX_TWI_HSR"                         , 0x0000000f, 0x00000001, 0x00000001},
    {"FLEX_TWI_ACR"                         , 0x00000010, 0x00000001, 0x00000001},
    {"FLEX_TWI_FILTR"                       , 0x00000011, 0x00000001, 0x00000001},
    {"FLEX_TWI_HSCWGR"                      , 0x00000012, 0x00000001, 0x00000001},
    {"FLEX_TWI_SWMR"                        , 0x00000013, 0x00000001, 0x00000001},
    {"FLEX_TWI_FMR"                         , 0x00000014, 0x00000001, 0x00000001},
    {"FLEX_TWI_FLR"                         , 0x00000015, 0x00000001, 0x00000001},
    {"FLEX_TWI_FSR"                         , 0x00000018, 0x00000001, 0x00000001},
    {"FLEX_TWI_FIER"                        , 0x00000019, 0x00000001, 0x00000001},
    {"FLEX_TWI_FIDR"                        , 0x0000001a, 0x00000001, 0x00000001},
    {"FLEX_TWI_FIMR"                        , 0x0000001b, 0x00000001, 0x00000001},
    {"FLEX_TWI_DR"                          , 0x00000034, 0x00000001, 0x00000001},
    {"FLEX_TWI_WPMR"                        , 0x00000039, 0x00000001, 0x00000001},
    {"FLEX_TWI_WPSR"                        , 0x0000003a, 0x00000001, 0x00000001},
    {"FLEX_TWI_VER"                         , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_FLEXCOM[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"FLEXCOM_REG"                          , 0x00000000, 0x00000001, 0x00000040, regs_within_FLEXCOM_FLEXCOM_REG},
    {"FLEXCOM_USART_REG"                    , 0x00000080, 0x00000001, 0x00000042, regs_within_FLEXCOM_FLEXCOM_USART_REG},
    {"FLEXCOM_SPI_REG"                      , 0x00000100, 0x00000001, 0x00000043, regs_within_FLEXCOM_FLEXCOM_SPI_REG},
    {"FLEXCOM_TWI_REG"                      , 0x00000180, 0x00000001, 0x00000042, regs_within_FLEXCOM_FLEXCOM_TWI_REG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PIO4_NPIO4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"N_PIO_MSKR"                           , 0x00000000, 0x00000002, 0x00000010},
    {"N_PIO_CFGR"                           , 0x00000001, 0x00000002, 0x00000010},
    {"N_PIO_PDSR"                           , 0x00000002, 0x00000002, 0x00000010},
    {"N_PIO_LOCKSR"                         , 0x00000003, 0x00000002, 0x00000010},
    {"N_PIO_SODR"                           , 0x00000004, 0x00000002, 0x00000010},
    {"N_PIO_CODR"                           , 0x00000005, 0x00000002, 0x00000010},
    {"N_PIO_ODSR"                           , 0x00000006, 0x00000002, 0x00000010},
    {"N_PIO_IER"                            , 0x00000008, 0x00000002, 0x00000010},
    {"N_PIO_IDR"                            , 0x00000009, 0x00000002, 0x00000010},
    {"N_PIO_IMR"                            , 0x0000000a, 0x00000002, 0x00000010},
    {"N_PIO_ISR"                            , 0x0000000b, 0x00000002, 0x00000010},
    {"N_PIO_IOFR"                           , 0x0000000f, 0x00000002, 0x00000010},
    {"N_PIO_DELAYR"                         , 0x00000100, 0x00000001, 0x00000001},
    {"N_PIO_SCDR"                           , 0x00000140, 0x00000001, 0x00000001},
    {"N_PIO_TPFR"                           , 0x00000174, 0x00000001, 0x00000001},
    {"N_PIO_DLFR"                           , 0x00000175, 0x00000001, 0x00000001},
    {"N_PIO_WPMR"                           , 0x00000178, 0x00000001, 0x00000001},
    {"N_PIO_WPSR"                           , 0x00000179, 0x00000001, 0x00000001},
    {"N_PIO_VERSION"                        , 0x0000017f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PIO4[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"NPIO4"                                , 0x00000000, 0x00000001, 0x00000180, regs_within_PIO4_NPIO4},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PIT64B_PIT64B_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PIT64B_CR"                            , 0x00000000, 0x00000001, 0x00000001},
    {"PIT64B_MR"                            , 0x00000001, 0x00000001, 0x00000001},
    {"PIT64B_LSBPR"                         , 0x00000002, 0x00000001, 0x00000001},
    {"PIT64B_MSBPR"                         , 0x00000003, 0x00000001, 0x00000001},
    {"PIT64B_IER"                           , 0x00000004, 0x00000001, 0x00000001},
    {"PIT64B_IDR"                           , 0x00000005, 0x00000001, 0x00000001},
    {"PIT64B_IMR"                           , 0x00000006, 0x00000001, 0x00000001},
    {"PIT64B_ISR"                           , 0x00000007, 0x00000001, 0x00000001},
    {"PIT64B_TLSBR"                         , 0x00000008, 0x00000001, 0x00000001},
    {"PIT64B_TMSBR"                         , 0x00000009, 0x00000001, 0x00000001},
    {"PIT64B_WPMR"                          , 0x00000039, 0x00000001, 0x00000001},
    {"PIT64B_WPSR"                          , 0x0000003a, 0x00000001, 0x00000001},
    {"PIT64B_VERSION"                       , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PIT64B[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PIT64B_REGS"                          , 0x00000000, 0x00000001, 0x00000040, regs_within_PIT64B_PIT64B_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_DWDT_DWDT_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"NS_WDT_CR"                            , 0x00000000, 0x00000001, 0x00000001},
    {"NS_WDT_MR"                            , 0x00000001, 0x00000001, 0x00000001},
    {"NS_WDT_VR"                            , 0x00000002, 0x00000001, 0x00000001},
    {"NS_WDT_WL"                            , 0x00000003, 0x00000001, 0x00000001},
    {"NS_WDT_IL"                            , 0x00000004, 0x00000001, 0x00000001},
    {"NS_WDT_IER"                           , 0x00000005, 0x00000001, 0x00000001},
    {"NS_WDT_IDR"                           , 0x00000006, 0x00000001, 0x00000001},
    {"NS_WDT_ISR"                           , 0x00000007, 0x00000001, 0x00000001},
    {"NS_WDT_IMR"                           , 0x00000008, 0x00000001, 0x00000001},
    {"PS_WDT_CR"                            , 0x00000400, 0x00000001, 0x00000001},
    {"PS_WDT_MR"                            , 0x00000401, 0x00000001, 0x00000001},
    {"PS_WDT_VR"                            , 0x00000402, 0x00000001, 0x00000001},
    {"PS_WDT_WL"                            , 0x00000403, 0x00000001, 0x00000001},
    {"PS_WDT_IL"                            , 0x00000404, 0x00000001, 0x00000001},
    {"PS_WDT_IER"                           , 0x00000405, 0x00000001, 0x00000001},
    {"PS_WDT_IDR"                           , 0x00000406, 0x00000001, 0x00000001},
    {"PS_WDT_ISR"                           , 0x00000407, 0x00000001, 0x00000001},
    {"PS_WDT_IMR"                           , 0x00000408, 0x00000001, 0x00000001},
    {"NS_WDT_LVLLIM"                        , 0x00000009, 0x00000001, 0x00000001},
    {"NS_WDT_RLIM"                          , 0x0000000a, 0x00000001, 0x00000001},
    {"NS_WDT_PLIM"                          , 0x0000000b, 0x00000001, 0x00000001},
    {"DWDT_VERSION"                         , 0x0000043f, 0x00000001, 0x00000001},
    {"DWDT_WPMR"                            , 0x00000410, 0x00000001, 0x00000001},
    {"DWDT_WPSR"                            , 0x00000411, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_DWDT[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"DWDT_REGS"                            , 0x00000000, 0x00000001, 0x00000440, regs_within_DWDT_DWDT_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_FDMA_FDMA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FDMA_CH_ACTIVATE"                     , 0x00000000, 0x00000001, 0x00000001},
    {"FDMA_CH_RELOAD"                       , 0x00000001, 0x00000001, 0x00000001},
    {"FDMA_CH_DISABLE"                      , 0x00000002, 0x00000001, 0x00000001},
    {"FDMA_CH_FORCEDIS"                     , 0x00000003, 0x00000001, 0x00000001},
    {"FDMA_CH_DB_DISCARD"                   , 0x00000004, 0x00000001, 0x00000001},
    {"FDMA_CH_CNT"                          , 0x00000005, 0x00000008, 0x00000001},
    {"FDMA_DCB_LLP"                         , 0x0000000d, 0x00000008, 0x00000001},
    {"FDMA_DCB_LLP1"                        , 0x00000015, 0x00000008, 0x00000001},
    {"FDMA_DCB_LLP_PREV"                    , 0x0000001d, 0x00000008, 0x00000001},
    {"FDMA_DCB_LLP_PREV1"                   , 0x00000025, 0x00000008, 0x00000001},
    {"FDMA_CH_ACTIVE"                       , 0x0000002d, 0x00000001, 0x00000001},
    {"FDMA_CH_PENDING"                      , 0x0000002e, 0x00000001, 0x00000001},
    {"FDMA_CH_IDLE"                         , 0x0000002f, 0x00000001, 0x00000001},
    {"FDMA_CH_STATUS"                       , 0x00000030, 0x00000008, 0x00000001},
    {"FDMA_CH_CFG"                          , 0x00000038, 0x00000008, 0x00000001},
    {"FDMA_CH_TRANSLATE"                    , 0x00000040, 0x00000008, 0x00000001},
    {"FDMA_CH_INJ_TOKEN_CNT"                , 0x00000048, 0x00000006, 0x00000001},
    {"FDMA_CH_INJ_TOKEN_TICK_RLD"           , 0x0000004e, 0x00000006, 0x00000001},
    {"FDMA_CH_INJ_TOKEN_TICK_CNT"           , 0x00000054, 0x00000006, 0x00000001},
    {"FDMA_INJ_CFG"                         , 0x0000005a, 0x00000001, 0x00000001},
    {"FDMA_XTR_CFG"                         , 0x0000005b, 0x00000001, 0x00000001},
    {"FDMA_PORT_CFG"                        , 0x0000005c, 0x00000002, 0x00000001},
    {"FDMA_PORT_CTRL"                       , 0x0000005e, 0x00000002, 0x00000001},
    {"FDMA_INTR_DCB"                        , 0x00000060, 0x00000001, 0x00000001},
    {"FDMA_INTR_DCB_ENA"                    , 0x00000061, 0x00000001, 0x00000001},
    {"FDMA_INTR_DB"                         , 0x00000062, 0x00000001, 0x00000001},
    {"FDMA_INTR_DB_ENA"                     , 0x00000063, 0x00000001, 0x00000001},
    {"FDMA_INTR_ERR"                        , 0x00000064, 0x00000001, 0x00000001},
    {"FDMA_INTR_ENA"                        , 0x00000065, 0x00000001, 0x00000001},
    {"FDMA_INTR_IDENT"                      , 0x00000066, 0x00000001, 0x00000001},
    {"FDMA_ERRORS"                          , 0x00000067, 0x00000001, 0x00000001},
    {"FDMA_ERRORS_2"                        , 0x00000068, 0x00000001, 0x00000001},
    {"FDMA_IDLECNT"                         , 0x00000069, 0x00000001, 0x00000001},
    {"FDMA_CTRL"                            , 0x0000006a, 0x00000001, 0x00000001},
    {"FDMA_INTR_DCB_ENA_SET"                , 0x0000006b, 0x00000001, 0x00000001},
    {"FDMA_INTR_DCB_ENA_CLR"                , 0x0000006c, 0x00000001, 0x00000001},
    {"FDMA_INTR_DB_ENA_SET"                 , 0x0000006d, 0x00000001, 0x00000001},
    {"FDMA_INTR_DB_ENA_CLR"                 , 0x0000006e, 0x00000001, 0x00000001},
    {"FDMA_INTR_IDENT2"                     , 0x0000006f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_FDMA_FDMA_HA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FDMA_PORT_STAT"                       , 0x00000000, 0x00000002, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_FDMA[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"FDMA"                                 , 0x00000002, 0x00000001, 0x00000070, regs_within_FDMA_FDMA},
    {"FDMA_HA"                              , 0x00000000, 0x00000001, 0x00000002, regs_within_FDMA_FDMA_HA},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HMATRIX2_HMATRIX2_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MATRIX_MCFG"                          , 0x00000000, 0x00000004, 0x00000001},
    {"MATRIX_SCFG"                          , 0x00000010, 0x0000000c, 0x00000001},
    {"MATRIX_PRAS"                          , 0x00000020, 0x0000000c, 0x00000002},
    {"MATRIX_PRBS"                          , 0x00000021, 0x0000000c, 0x00000002},
    {"MATRIX_MRCR"                          , 0x00000040, 0x00000001, 0x00000001},
    {"MATRIX_SFR"                           , 0x00000044, 0x0000000c, 0x00000001},
    {"MATRIX_MEIER"                         , 0x00000054, 0x00000001, 0x00000001},
    {"MATRIX_MEIDR"                         , 0x00000055, 0x00000001, 0x00000001},
    {"MATRIX_MEIMR"                         , 0x00000056, 0x00000001, 0x00000001},
    {"MATRIX_MESR"                          , 0x00000057, 0x00000001, 0x00000001},
    {"MATRIX_MEAR"                          , 0x00000058, 0x00000004, 0x00000001},
    {"MATRIX_WPMR"                          , 0x00000079, 0x00000001, 0x00000001},
    {"MATRIX_WPSR"                          , 0x0000007a, 0x00000001, 0x00000001},
    {"MATRIX_VERSION"                       , 0x0000007f, 0x00000001, 0x00000001},
    {"MATRIX_SSR"                           , 0x00000080, 0x0000000c, 0x00000001},
    {"MATRIX_SASSR"                         , 0x00000090, 0x0000000c, 0x00000001},
    {"MATRIX_SRTSR"                         , 0x000000a0, 0x0000000c, 0x00000001},
    {"MATRIX_SPSELR1"                       , 0x000000b0, 0x00000001, 0x00000001},
    {"MATRIX_SPSELR2"                       , 0x000000b1, 0x00000001, 0x00000001},
    {"MATRIX_SPSELR3"                       , 0x000000b2, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HMATRIX2[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"HMATRIX2_REGS"                        , 0x00000000, 0x00000001, 0x000000b3, regs_within_HMATRIX2_HMATRIX2_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HXDMAC_HXDMAC_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XDMAC_GTYPE"                          , 0x00000000, 0x00000001, 0x00000001},
    {"XDMAC_GCFG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"XDMAC_GWAC"                           , 0x00000002, 0x00000001, 0x00000001},
    {"XDMAC_GIE"                            , 0x00000003, 0x00000001, 0x00000001},
    {"XDMAC_GID"                            , 0x00000004, 0x00000001, 0x00000001},
    {"XDMAC_GIM"                            , 0x00000005, 0x00000001, 0x00000001},
    {"XDMAC_GIS"                            , 0x00000006, 0x00000001, 0x00000001},
    {"XDMAC_GE"                             , 0x00000007, 0x00000001, 0x00000001},
    {"XDMAC_GD"                             , 0x00000008, 0x00000001, 0x00000001},
    {"XDMAC_GS"                             , 0x00000009, 0x00000001, 0x00000001},
    {"XDMAC_GRS"                            , 0x0000000a, 0x00000001, 0x00000001},
    {"XDMAC_GWS"                            , 0x0000000b, 0x00000001, 0x00000001},
    {"XDMAC_GRWS"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"XDMAC_GRWR"                           , 0x0000000d, 0x00000001, 0x00000001},
    {"XDMAC_GSWR"                           , 0x0000000e, 0x00000001, 0x00000001},
    {"XDMAC_GSWS"                           , 0x0000000f, 0x00000001, 0x00000001},
    {"XDMAC_GSWF"                           , 0x00000010, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH0"                        , 0x00000014, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH0"                        , 0x00000015, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH0"                        , 0x00000016, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH0"                        , 0x00000017, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH0"                        , 0x00000018, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH0"                        , 0x00000019, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH0"                       , 0x0000001a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH0"                       , 0x0000001b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH0"                       , 0x0000001c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH0"                        , 0x0000001d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH0"                         , 0x0000001e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH0"                    , 0x0000001f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH0"                       , 0x00000020, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH0"                       , 0x00000021, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH1"                        , 0x00000024, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH1"                        , 0x00000025, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH1"                        , 0x00000026, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH1"                        , 0x00000027, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH1"                        , 0x00000028, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH1"                        , 0x00000029, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH1"                       , 0x0000002a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH1"                       , 0x0000002b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH1"                       , 0x0000002c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH1"                        , 0x0000002d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH1"                         , 0x0000002e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH1"                    , 0x0000002f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH1"                       , 0x00000030, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH1"                       , 0x00000031, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH2"                        , 0x00000034, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH2"                        , 0x00000035, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH2"                        , 0x00000036, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH2"                        , 0x00000037, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH2"                        , 0x00000038, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH2"                        , 0x00000039, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH2"                       , 0x0000003a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH2"                       , 0x0000003b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH2"                       , 0x0000003c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH2"                        , 0x0000003d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH2"                         , 0x0000003e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH2"                    , 0x0000003f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH2"                       , 0x00000040, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH2"                       , 0x00000041, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH3"                        , 0x00000044, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH3"                        , 0x00000045, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH3"                        , 0x00000046, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH3"                        , 0x00000047, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH3"                        , 0x00000048, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH3"                        , 0x00000049, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH3"                       , 0x0000004a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH3"                       , 0x0000004b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH3"                       , 0x0000004c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH3"                        , 0x0000004d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH3"                         , 0x0000004e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH3"                    , 0x0000004f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH3"                       , 0x00000050, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH3"                       , 0x00000051, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH4"                        , 0x00000054, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH4"                        , 0x00000055, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH4"                        , 0x00000056, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH4"                        , 0x00000057, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH4"                        , 0x00000058, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH4"                        , 0x00000059, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH4"                       , 0x0000005a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH4"                       , 0x0000005b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH4"                       , 0x0000005c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH4"                        , 0x0000005d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH4"                         , 0x0000005e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH4"                    , 0x0000005f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH4"                       , 0x00000060, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH4"                       , 0x00000061, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH5"                        , 0x00000064, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH5"                        , 0x00000065, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH5"                        , 0x00000066, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH5"                        , 0x00000067, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH5"                        , 0x00000068, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH5"                        , 0x00000069, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH5"                       , 0x0000006a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH5"                       , 0x0000006b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH5"                       , 0x0000006c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH5"                        , 0x0000006d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH5"                         , 0x0000006e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH5"                    , 0x0000006f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH5"                       , 0x00000070, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH5"                       , 0x00000071, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH6"                        , 0x00000074, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH6"                        , 0x00000075, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH6"                        , 0x00000076, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH6"                        , 0x00000077, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH6"                        , 0x00000078, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH6"                        , 0x00000079, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH6"                       , 0x0000007a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH6"                       , 0x0000007b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH6"                       , 0x0000007c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH6"                        , 0x0000007d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH6"                         , 0x0000007e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH6"                    , 0x0000007f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH6"                       , 0x00000080, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH6"                       , 0x00000081, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH7"                        , 0x00000084, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH7"                        , 0x00000085, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH7"                        , 0x00000086, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH7"                        , 0x00000087, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH7"                        , 0x00000088, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH7"                        , 0x00000089, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH7"                       , 0x0000008a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH7"                       , 0x0000008b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH7"                       , 0x0000008c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH7"                        , 0x0000008d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH7"                         , 0x0000008e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH7"                    , 0x0000008f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH7"                       , 0x00000090, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH7"                       , 0x00000091, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH8"                        , 0x00000094, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH8"                        , 0x00000095, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH8"                        , 0x00000096, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH8"                        , 0x00000097, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH8"                        , 0x00000098, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH8"                        , 0x00000099, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH8"                       , 0x0000009a, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH8"                       , 0x0000009b, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH8"                       , 0x0000009c, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH8"                        , 0x0000009d, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH8"                         , 0x0000009e, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH8"                    , 0x0000009f, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH8"                       , 0x000000a0, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH8"                       , 0x000000a1, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH9"                        , 0x000000a4, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH9"                        , 0x000000a5, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH9"                        , 0x000000a6, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH9"                        , 0x000000a7, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH9"                        , 0x000000a8, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH9"                        , 0x000000a9, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH9"                       , 0x000000aa, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH9"                       , 0x000000ab, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH9"                       , 0x000000ac, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH9"                        , 0x000000ad, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH9"                         , 0x000000ae, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH9"                    , 0x000000af, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH9"                       , 0x000000b0, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH9"                       , 0x000000b1, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH10"                       , 0x000000b4, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH10"                       , 0x000000b5, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH10"                       , 0x000000b6, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH10"                       , 0x000000b7, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH10"                       , 0x000000b8, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH10"                       , 0x000000b9, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH10"                      , 0x000000ba, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH10"                      , 0x000000bb, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH10"                      , 0x000000bc, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH10"                       , 0x000000bd, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH10"                        , 0x000000be, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH10"                   , 0x000000bf, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH10"                      , 0x000000c0, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH10"                      , 0x000000c1, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH11"                       , 0x000000c4, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH11"                       , 0x000000c5, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH11"                       , 0x000000c6, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH11"                       , 0x000000c7, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH11"                       , 0x000000c8, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH11"                       , 0x000000c9, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH11"                      , 0x000000ca, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH11"                      , 0x000000cb, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH11"                      , 0x000000cc, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH11"                       , 0x000000cd, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH11"                        , 0x000000ce, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH11"                   , 0x000000cf, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH11"                      , 0x000000d0, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH11"                      , 0x000000d1, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH12"                       , 0x000000d4, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH12"                       , 0x000000d5, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH12"                       , 0x000000d6, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH12"                       , 0x000000d7, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH12"                       , 0x000000d8, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH12"                       , 0x000000d9, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH12"                      , 0x000000da, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH12"                      , 0x000000db, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH12"                      , 0x000000dc, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH12"                       , 0x000000dd, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH12"                        , 0x000000de, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH12"                   , 0x000000df, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH12"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH12"                      , 0x000000e1, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH13"                       , 0x000000e4, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH13"                       , 0x000000e5, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH13"                       , 0x000000e6, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH13"                       , 0x000000e7, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH13"                       , 0x000000e8, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH13"                       , 0x000000e9, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH13"                      , 0x000000ea, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH13"                      , 0x000000eb, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH13"                      , 0x000000ec, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH13"                       , 0x000000ed, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH13"                        , 0x000000ee, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH13"                   , 0x000000ef, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH13"                      , 0x000000f0, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH13"                      , 0x000000f1, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH14"                       , 0x000000f4, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH14"                       , 0x000000f5, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH14"                       , 0x000000f6, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH14"                       , 0x000000f7, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH14"                       , 0x000000f8, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH14"                       , 0x000000f9, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH14"                      , 0x000000fa, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH14"                      , 0x000000fb, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH14"                      , 0x000000fc, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH14"                       , 0x000000fd, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH14"                        , 0x000000fe, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH14"                   , 0x000000ff, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH14"                      , 0x0000010a, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH14"                      , 0x0000010b, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH15"                       , 0x0000010e, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH15"                       , 0x0000010f, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH15"                       , 0x00000110, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH15"                       , 0x00000111, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH15"                       , 0x00000112, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH15"                       , 0x00000113, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH15"                      , 0x00000114, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH15"                      , 0x00000115, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH15"                      , 0x00000116, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH15"                       , 0x00000117, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH15"                        , 0x00000118, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH15"                   , 0x00000119, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH15"                      , 0x0000011a, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH15"                      , 0x0000011b, 0x00000001, 0x00000001},
    {"XDMAC_VERSION"                        , 0x000003ff, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HXDMAC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"HXDMAC_REG"                           , 0x00000000, 0x00000001, 0x00000400, regs_within_HXDMAC_HXDMAC_REG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_MCU_MAILBOX_MAILBOX_FLAG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAILBOX_FLAG"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MCU_MAILBOX_MAILBOX_INT_MASK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAILBOX_MCU_INT_MASK"                 , 0x00000000, 0x00000001, 0x00000001},
    {"MAILBOX_HOST_INT_MASK"                , 0x00000001, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_MCU_MAILBOX_MAILBOX_DATA[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"MAILBOX_DATA_REG"                     , 0x00000000, 0x00000200, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_MCU_MAILBOX[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"MAILBOX_FLAG"                         , 0x00000200, 0x00000001, 0x00000001, regs_within_MCU_MAILBOX_MAILBOX_FLAG},
    {"MAILBOX_INT_MASK"                     , 0x00000201, 0x00000001, 0x00000002, regs_within_MCU_MAILBOX_MAILBOX_INT_MASK},
    {"MAILBOX_DATA"                         , 0x00000000, 0x00000001, 0x00000200, regs_within_MCU_MAILBOX_MAILBOX_DATA},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_OTP_OTP_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SBPI_FRAME_CONTROL"                   , 0x00000000, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_0"                       , 0x00000001, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_1"                       , 0x00000002, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_2"                       , 0x00000003, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_3"                       , 0x00000004, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_4"                       , 0x00000005, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_5"                       , 0x00000006, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_6"                       , 0x00000007, 0x00000001, 0x00000001},
    {"SBPI_UI_DATA_7"                       , 0x00000008, 0x00000001, 0x00000001},
    {"UI_INTF_CONTROL"                      , 0x0000000a, 0x00000001, 0x00000001},
    {"UI_INTF_TIMING"                       , 0x0000000b, 0x00000001, 0x00000001},
    {"OTP_STATUS"                           , 0x0000000c, 0x00000001, 0x00000001},
    {"OTP_READ_PROTECT"                     , 0x0000000d, 0x00000001, 0x00000001},
    {"OTP_INTR_STATUS"                      , 0x0000000e, 0x00000001, 0x00000001},
    {"OTP_INTR_MASK"                        , 0x0000000f, 0x00000001, 0x00000001},
    {"OTP_TEMP_WRITE_PROTECT"               , 0x00000010, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION0_START_ADDR"  , 0x00000011, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION0_END_ADDR"    , 0x00000012, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION1_START_ADDR"  , 0x00000013, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION1_END_ADDR"    , 0x00000014, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION2_START_ADDR"  , 0x00000015, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION2_END_ADDR"    , 0x00000016, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION3_START_ADDR"  , 0x00000017, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION3_END_ADDR"    , 0x00000018, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION4_START_ADDR"  , 0x00000019, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION4_END_ADDR"    , 0x0000001a, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION5_START_ADDR"  , 0x0000001b, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION5_END_ADDR"    , 0x0000001c, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION6_START_ADDR"  , 0x0000001d, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION6_END_ADDR"    , 0x0000001e, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION7_START_ADDR"  , 0x0000001f, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION7_END_ADDR"    , 0x00000020, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION8_START_ADDR"  , 0x00000021, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION8_END_ADDR"    , 0x00000022, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION9_START_ADDR"  , 0x00000023, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION9_END_ADDR"    , 0x00000024, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION10_START_ADDR" , 0x00000025, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION10_END_ADDR"   , 0x00000026, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION11_START_ADDR" , 0x00000027, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION11_END_ADDR"   , 0x00000028, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION12_START_ADDR" , 0x00000029, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION12_END_ADDR"   , 0x0000002a, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION13_START_ADDR" , 0x0000002b, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION13_END_ADDR"   , 0x0000002c, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION14_START_ADDR" , 0x0000002d, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION14_END_ADDR"   , 0x0000002e, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION15_START_ADDR" , 0x0000002f, 0x00000001, 0x00000001},
    {"OTP_TEMP_PROTECT_REGION15_END_ADDR"   , 0x00000030, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_OTP[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"OTP_REGS"                             , 0x00000000, 0x00000001, 0x00000031, regs_within_OTP_OTP_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PIO4_PIO4_NPIO4[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"N_PIO_MSKR"                           , 0x00000000, 0x00000001, 0x00000010},
    {"N_PIO_CFGR"                           , 0x00000001, 0x00000001, 0x00000010},
    {"N_PIO_PDSR"                           , 0x00000002, 0x00000001, 0x00000010},
    {"N_PIO_LOCKSR"                         , 0x00000003, 0x00000001, 0x00000010},
    {"N_PIO_SODR"                           , 0x00000004, 0x00000001, 0x00000010},
    {"N_PIO_CODR"                           , 0x00000005, 0x00000001, 0x00000010},
    {"N_PIO_ODSR"                           , 0x00000006, 0x00000001, 0x00000010},
    {"N_PIO_IER"                            , 0x00000008, 0x00000001, 0x00000010},
    {"N_PIO_IDR"                            , 0x00000009, 0x00000001, 0x00000010},
    {"N_PIO_IMR"                            , 0x0000000a, 0x00000001, 0x00000010},
    {"N_PIO_ISR"                            , 0x0000000b, 0x00000001, 0x00000010},
    {"N_PIO_IOFR"                           , 0x0000000f, 0x00000001, 0x00000010},
    {"N_PIO_DELAYR"                         , 0x00000100, 0x00000001, 0x00000001},
    {"N_PIO_SCDR"                           , 0x00000140, 0x00000001, 0x00000001},
    {"N_PIO_TPFR"                           , 0x00000174, 0x00000001, 0x00000001},
    {"N_PIO_DLFR"                           , 0x00000175, 0x00000001, 0x00000001},
    {"N_PIO_WPMR"                           , 0x00000178, 0x00000001, 0x00000001},
    {"N_PIO_WPSR"                           , 0x00000179, 0x00000001, 0x00000001},
    {"N_PIO_VERSION"                        , 0x0000017f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PIO4_PIO4[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"NPIO4"                                , 0x00000000, 0x00000001, 0x00000180, regs_within_PIO4_PIO4_NPIO4},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_PKE_PKE_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"PK_POINTERREG"                        , 0x00000000, 0x00000001, 0x00000001},
    {"PK_COMMANDREG"                        , 0x00000001, 0x00000001, 0x00000001},
    {"PK_CONTROLREG"                        , 0x00000002, 0x00000001, 0x00000001},
    {"PK_STATUSREG"                         , 0x00000003, 0x00000001, 0x00000001},
    {"PK_TIMERREG"                          , 0x00000005, 0x00000001, 0x00000001},
    {"PK_HWCONFIGREG"                       , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_PKE[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PKE_REGS"                             , 0x00000000, 0x00000001, 0x00000007, regs_within_PKE_PKE_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HIRZERPMC_PMC_BLOCK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CTRL"                                 , 0x00000000, 0x00000001, 0x00000001},
    {"MCR"                                  , 0x00000001, 0x00000001, 0x00000001},
    {"BER"                                  , 0x00000002, 0x00000001, 0x00000001},
    {"PCR"                                  , 0x00000003, 0x00000001, 0x00000001},
    {"RPR"                                  , 0x00000004, 0x00000001, 0x00000001},
    {"STOPADDR"                             , 0x00000005, 0x00000001, 0x00000001},
    {"CADDR"                                , 0x00000006, 0x00000001, 0x00000001},
    {"RADDR"                                , 0x00000007, 0x00000001, 0x00000001},
    {"X0"                                   , 0x00000008, 0x00000001, 0x00000001},
    {"X1"                                   , 0x00000009, 0x00000001, 0x00000001},
    {"X2"                                   , 0x0000000a, 0x00000001, 0x00000001},
    {"X3"                                   , 0x0000000b, 0x00000001, 0x00000001},
    {"X4"                                   , 0x0000000c, 0x00000001, 0x00000001},
    {"X5"                                   , 0x0000000d, 0x00000001, 0x00000001},
    {"X6"                                   , 0x0000000e, 0x00000001, 0x00000001},
    {"X7"                                   , 0x0000000f, 0x00000001, 0x00000001},
    {"Y0"                                   , 0x00000010, 0x00000001, 0x00000001},
    {"Y1"                                   , 0x00000011, 0x00000001, 0x00000001},
    {"Y2"                                   , 0x00000012, 0x00000001, 0x00000001},
    {"Y3"                                   , 0x00000013, 0x00000001, 0x00000001},
    {"Y4"                                   , 0x00000014, 0x00000001, 0x00000001},
    {"Y5"                                   , 0x00000015, 0x00000001, 0x00000001},
    {"Y6"                                   , 0x00000016, 0x00000001, 0x00000001},
    {"Y7"                                   , 0x00000017, 0x00000001, 0x00000001},
    {"AIR"                                  , 0x00000018, 0x00000001, 0x00000001},
    {"AOR"                                  , 0x00000019, 0x00000001, 0x00000001},
    {"DM0"                                  , 0x00000020, 0x00000001, 0x00000001},
    {"DM1"                                  , 0x00000021, 0x00000001, 0x00000001},
    {"DM2"                                  , 0x00000022, 0x00000001, 0x00000001},
    {"DM3"                                  , 0x00000023, 0x00000001, 0x00000001},
    {"DM4"                                  , 0x00000024, 0x00000001, 0x00000001},
    {"DM5"                                  , 0x00000025, 0x00000001, 0x00000001},
    {"DM6"                                  , 0x00000026, 0x00000001, 0x00000001},
    {"DM7"                                  , 0x00000027, 0x00000001, 0x00000001},
    {"P0"                                   , 0x00000040, 0x00000001, 0x00000001},
    {"P1"                                   , 0x00000041, 0x00000001, 0x00000001},
    {"P2"                                   , 0x00000042, 0x00000001, 0x00000001},
    {"P3"                                   , 0x00000043, 0x00000001, 0x00000001},
    {"P4"                                   , 0x00000044, 0x00000001, 0x00000001},
    {"P5"                                   , 0x00000045, 0x00000001, 0x00000001},
    {"P6"                                   , 0x00000046, 0x00000001, 0x00000001},
    {"P7"                                   , 0x00000047, 0x00000001, 0x00000001},
    {"P8"                                   , 0x00000048, 0x00000001, 0x00000001},
    {"P9"                                   , 0x00000049, 0x00000001, 0x00000001},
    {"P10"                                  , 0x0000004a, 0x00000001, 0x00000001},
    {"P11"                                  , 0x0000004b, 0x00000001, 0x00000001},
    {"P12"                                  , 0x0000004c, 0x00000001, 0x00000001},
    {"P13"                                  , 0x0000004d, 0x00000001, 0x00000001},
    {"P14"                                  , 0x0000004e, 0x00000001, 0x00000001},
    {"P15"                                  , 0x0000004f, 0x00000001, 0x00000001},
    {"P16"                                  , 0x00000050, 0x00000001, 0x00000001},
    {"P17"                                  , 0x00000051, 0x00000001, 0x00000001},
    {"P18"                                  , 0x00000052, 0x00000001, 0x00000001},
    {"P19"                                  , 0x00000053, 0x00000001, 0x00000001},
    {"P20"                                  , 0x00000054, 0x00000001, 0x00000001},
    {"P21"                                  , 0x00000055, 0x00000001, 0x00000001},
    {"P22"                                  , 0x00000056, 0x00000001, 0x00000001},
    {"P23"                                  , 0x00000057, 0x00000001, 0x00000001},
    {"P24"                                  , 0x00000058, 0x00000001, 0x00000001},
    {"P25"                                  , 0x00000059, 0x00000001, 0x00000001},
    {"P26"                                  , 0x0000005a, 0x00000001, 0x00000001},
    {"P27"                                  , 0x0000005b, 0x00000001, 0x00000001},
    {"P28"                                  , 0x0000005c, 0x00000001, 0x00000001},
    {"P29"                                  , 0x0000005d, 0x00000001, 0x00000001},
    {"P30"                                  , 0x0000005e, 0x00000001, 0x00000001},
    {"P31"                                  , 0x0000005f, 0x00000001, 0x00000001},
    {"ITCTRL"                               , 0x000003c0, 0x00000001, 0x00000001},
    {"CLAIMSET"                             , 0x000003e8, 0x00000001, 0x00000001},
    {"CLAIMCLR"                             , 0x000003e9, 0x00000001, 0x00000001},
    {"DEVAFF0"                              , 0x000003ea, 0x00000001, 0x00000001},
    {"DEVAFF1"                              , 0x000003eb, 0x00000001, 0x00000001},
    {"LAR"                                  , 0x000003ec, 0x00000001, 0x00000001},
    {"LSR"                                  , 0x000003ed, 0x00000001, 0x00000001},
    {"AUTHSTATUS"                           , 0x000003ee, 0x00000001, 0x00000001},
    {"DEVARCH"                              , 0x000003ef, 0x00000001, 0x00000001},
    {"DEVID2"                               , 0x000003f0, 0x00000001, 0x00000001},
    {"DEVID1"                               , 0x000003f1, 0x00000001, 0x00000001},
    {"DEVID"                                , 0x000003f2, 0x00000001, 0x00000001},
    {"DEVTYPE"                              , 0x000003f3, 0x00000001, 0x00000001},
    {"PIDR4"                                , 0x000003f4, 0x00000001, 0x00000001},
    {"PIDR5"                                , 0x000003f5, 0x00000001, 0x00000001},
    {"PIDR6"                                , 0x000003f6, 0x00000001, 0x00000001},
    {"PIDR7"                                , 0x000003f7, 0x00000001, 0x00000001},
    {"PIDR0"                                , 0x000003f8, 0x00000001, 0x00000001},
    {"PIDR1"                                , 0x000003f9, 0x00000001, 0x00000001},
    {"PIDR2"                                , 0x000003fa, 0x00000001, 0x00000001},
    {"PIDR3"                                , 0x000003fb, 0x00000001, 0x00000001},
    {"CIDR0"                                , 0x000003fc, 0x00000001, 0x00000001},
    {"CIDR1"                                , 0x000003fd, 0x00000001, 0x00000001},
    {"CIDR2"                                , 0x000003fe, 0x00000001, 0x00000001},
    {"CIDR3"                                , 0x000003ff, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HIRZERPMC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"PMC_BLOCK"                            , 0x00000000, 0x00000001, 0x00000400, regs_within_HIRZERPMC_PMC_BLOCK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_QSPI_QSPI_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"QSPI_CR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"QSPI_MR"                              , 0x00000001, 0x00000001, 0x00000001},
    {"QSPI_RDR"                             , 0x00000002, 0x00000001, 0x00000001},
    {"QSPI_TDR"                             , 0x00000003, 0x00000001, 0x00000001},
    {"QSPI_ISR"                             , 0x00000004, 0x00000001, 0x00000001},
    {"QSPI_IER"                             , 0x00000005, 0x00000001, 0x00000001},
    {"QSPI_IDR"                             , 0x00000006, 0x00000001, 0x00000001},
    {"QSPI_IMR"                             , 0x00000007, 0x00000001, 0x00000001},
    {"QSPI_SCR"                             , 0x00000008, 0x00000001, 0x00000001},
    {"QSPI_SR"                              , 0x00000009, 0x00000001, 0x00000001},
    {"QSPI_IAR"                             , 0x0000000c, 0x00000001, 0x00000001},
    {"QSPI_WICR"                            , 0x0000000d, 0x00000001, 0x00000001},
    {"QSPI_IFR"                             , 0x0000000e, 0x00000001, 0x00000001},
    {"QSPI_RICR"                            , 0x0000000f, 0x00000001, 0x00000001},
    {"QSPI_SMR"                             , 0x00000010, 0x00000001, 0x00000001},
    {"QSPI_SKR"                             , 0x00000011, 0x00000001, 0x00000001},
    {"QSPI_REFRESH"                         , 0x00000014, 0x00000001, 0x00000001},
    {"QSPI_WRACNT"                          , 0x00000015, 0x00000001, 0x00000001},
    {"QSPI_DLLCFG"                          , 0x00000016, 0x00000001, 0x00000001},
    {"QSPI_PCALCFG"                         , 0x00000017, 0x00000001, 0x00000001},
    {"QSPI_PCALBP"                          , 0x00000018, 0x00000001, 0x00000001},
    {"QSPI_TOUT"                            , 0x00000019, 0x00000001, 0x00000001},
    {"QSPI_DEBUG"                           , 0x00000034, 0x00000001, 0x00000001},
    {"QSPI_WPMR"                            , 0x00000039, 0x00000001, 0x00000001},
    {"QSPI_WPSR"                            , 0x0000003a, 0x00000001, 0x00000001},
    {"QSPI_VERSION"                         , 0x0000003f, 0x00000001, 0x00000001},
    {"QSPI_DLL_OS"                          , 0x000000c0, 0x00000001, 0x00000001},
    {"QSPI_DLL_SO0"                         , 0x000000c2, 0x00000001, 0x00000001},
    {"QSPI_DLL_SYNCR"                       , 0x000000f8, 0x00000001, 0x00000001},
    {"QSPI_DLL_VERSION"                     , 0x000000ff, 0x00000001, 0x00000001},
    {"IO_TEST_MODE"                         , 0x00000380, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_QSPI[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"QSPI_REGS"                            , 0x00000000, 0x00000001, 0x00000381, regs_within_QSPI_QSPI_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_HIRZERSBISTC_SBISTC_BLOCK[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FCTLR"                                , 0x00000000, 0x00000001, 0x00000001},
    {"FPIR"                                 , 0x00000001, 0x00000001, 0x00000001},
    {"FFMIR"                                , 0x00000002, 0x00000001, 0x00000001},
    {"FPSTR"                                , 0x00000003, 0x00000001, 0x00000001},
    {"FPSPR0"                               , 0x00000004, 0x00000001, 0x00000001},
    {"FPSPR1"                               , 0x00000005, 0x00000001, 0x00000001},
    {"FPSPR2"                               , 0x00000006, 0x00000001, 0x00000001},
    {"FPCTR"                                , 0x00000024, 0x00000001, 0x00000001},
    {"FPCFR"                                , 0x00000025, 0x00000001, 0x00000001},
    {"FPCPR"                                , 0x00000026, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_HIRZERSBISTC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SBISTC_BLOCK"                         , 0x00000000, 0x00000001, 0x00000400, regs_within_HIRZERSBISTC_SBISTC_BLOCK},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SEC_CPU_SEC_CPU_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"GPR"                                  , 0x00000000, 0x00000020, 0x00000001},
    {"BUILDID"                              , 0x00000020, 0x00000001, 0x00000001},
    {"RESET"                                , 0x00000021, 0x00000001, 0x00000001},
    {"RESET_PROT_STAT"                      , 0x00000022, 0x00000001, 0x00000001},
    {"GENERAL_CTRL"                         , 0x00000023, 0x00000001, 0x00000001},
    {"GENERAL_STAT"                         , 0x00000024, 0x00000001, 0x00000001},
    {"CFGSSTCALIB"                          , 0x00000025, 0x00000001, 0x00000001},
    {"CFGNSSTCALIB"                         , 0x00000026, 0x00000001, 0x00000001},
    {"CFGFPU"                               , 0x00000027, 0x00000001, 0x00000001},
    {"CFGDSP"                               , 0x00000028, 0x00000001, 0x00000001},
    {"CFGSECEXT"                            , 0x00000029, 0x00000001, 0x00000001},
    {"MPUNSDISABLE"                         , 0x0000002a, 0x00000001, 0x00000001},
    {"MPUSDISABLE"                          , 0x0000002b, 0x00000001, 0x00000001},
    {"SAUDISABLE"                           , 0x0000002c, 0x00000001, 0x00000001},
    {"CFGNOCDECP"                           , 0x0000002d, 0x00000001, 0x00000001},
    {"INITSVTOR"                            , 0x0000002e, 0x00000001, 0x00000001},
    {"INITNSVTOR"                           , 0x0000002f, 0x00000001, 0x00000001},
    {"CURRNS"                               , 0x00000030, 0x00000001, 0x00000001},
    {"CPU_DBG"                              , 0x00000031, 0x00000001, 0x00000001},
    {"PROC_STAT"                            , 0x00000032, 0x00000001, 0x00000001},
    {"CFG_INTR_INV"                         , 0x00000033, 0x00000001, 0x00000001},
    {"OTP_STAT"                             , 0x00000034, 0x00000001, 0x00000001},
    {"STRAP_MODES"                          , 0x00000035, 0x00000001, 0x00000001},
    {"CFG_ROM_ACCESS"                       , 0x00000036, 0x00000001, 0x00000001},
    {"ROM_ERROR_STATUS"                     , 0x00000037, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SEC_CPU_FAIL_WDT_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"FAIL_WDT_CTL"                         , 0x00000000, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reg_t regs_within_SEC_CPU_SFR_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CLK_GATING"                           , 0x00000000, 0x00000001, 0x00000001},
    {"AHBLITE2AXI"                          , 0x00000001, 0x00000001, 0x00000001},
    {"ARAM_QOS"                             , 0x00000006, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SEC_CPU[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SEC_CPU_REGS"                         , 0x00000000, 0x00000001, 0x00000038, regs_within_SEC_CPU_SEC_CPU_REGS},
    {"FAIL_WDT_REGS"                        , 0x00000038, 0x00000001, 0x00000001, regs_within_SEC_CPU_FAIL_WDT_REGS},
    {"SFR_REGS"                             , 0x00000039, 0x00000001, 0x00000007, regs_within_SEC_CPU_SFR_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SHA_SHA_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"SHA_CR"                               , 0x00000000, 0x00000001, 0x00000001},
    {"SHA_MR"                               , 0x00000001, 0x00000001, 0x00000001},
    {"SHA_IER"                              , 0x00000004, 0x00000001, 0x00000001},
    {"SHA_IDR"                              , 0x00000005, 0x00000001, 0x00000001},
    {"SHA_IMR"                              , 0x00000006, 0x00000001, 0x00000001},
    {"SHA_ISR"                              , 0x00000007, 0x00000001, 0x00000001},
    {"SHA_MSR"                              , 0x00000008, 0x00000001, 0x00000001},
    {"SHA_BCR"                              , 0x0000000c, 0x00000001, 0x00000001},
    {"SHA_IDATAR0"                          , 0x00000010, 0x00000001, 0x00000001},
    {"SHA_IDATAR1"                          , 0x00000011, 0x00000001, 0x00000001},
    {"SHA_IDATAR2"                          , 0x00000012, 0x00000001, 0x00000001},
    {"SHA_IDATAR3"                          , 0x00000013, 0x00000001, 0x00000001},
    {"SHA_IDATAR4"                          , 0x00000014, 0x00000001, 0x00000001},
    {"SHA_IDATAR5"                          , 0x00000015, 0x00000001, 0x00000001},
    {"SHA_IDATAR6"                          , 0x00000016, 0x00000001, 0x00000001},
    {"SHA_IDATAR7"                          , 0x00000017, 0x00000001, 0x00000001},
    {"SHA_IDATAR8"                          , 0x00000018, 0x00000001, 0x00000001},
    {"SHA_IDATAR9"                          , 0x00000019, 0x00000001, 0x00000001},
    {"SHA_IDATAR10"                         , 0x0000001a, 0x00000001, 0x00000001},
    {"SHA_IDATAR11"                         , 0x0000001b, 0x00000001, 0x00000001},
    {"SHA_IDATAR12"                         , 0x0000001c, 0x00000001, 0x00000001},
    {"SHA_IDATAR13"                         , 0x0000001d, 0x00000001, 0x00000001},
    {"SHA_IDATAR14"                         , 0x0000001e, 0x00000001, 0x00000001},
    {"SHA_IDATAR15"                         , 0x0000001f, 0x00000001, 0x00000001},
    {"SHA_IODATAR0"                         , 0x00000020, 0x00000001, 0x00000001},
    {"SHA_IODATAR1"                         , 0x00000021, 0x00000001, 0x00000001},
    {"SHA_IODATAR2"                         , 0x00000022, 0x00000001, 0x00000001},
    {"SHA_IODATAR3"                         , 0x00000023, 0x00000001, 0x00000001},
    {"SHA_IODATAR4"                         , 0x00000024, 0x00000001, 0x00000001},
    {"SHA_IODATAR5"                         , 0x00000025, 0x00000001, 0x00000001},
    {"SHA_IODATAR6"                         , 0x00000026, 0x00000001, 0x00000001},
    {"SHA_IODATAR7"                         , 0x00000027, 0x00000001, 0x00000001},
    {"SHA_IODATAR8"                         , 0x00000028, 0x00000001, 0x00000001},
    {"SHA_IODATAR9"                         , 0x00000029, 0x00000001, 0x00000001},
    {"SHA_IODATAR10"                        , 0x0000002a, 0x00000001, 0x00000001},
    {"SHA_IODATAR11"                        , 0x0000002b, 0x00000001, 0x00000001},
    {"SHA_IODATAR12"                        , 0x0000002c, 0x00000001, 0x00000001},
    {"SHA_IODATAR13"                        , 0x0000002d, 0x00000001, 0x00000001},
    {"SHA_IODATAR14"                        , 0x0000002e, 0x00000001, 0x00000001},
    {"SHA_IODATAR15"                        , 0x0000002f, 0x00000001, 0x00000001},
    {"SHA_WPMR"                             , 0x00000039, 0x00000001, 0x00000001},
    {"SHA_WPSR"                             , 0x0000003a, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SHA[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SHA_REGS"                             , 0x00000000, 0x00000001, 0x0000003b, regs_within_SHA_SHA_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_SJTAG_SJTAG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"CTL"                                  , 0x00000000, 0x00000001, 0x00000001},
    {"INT_STATUS"                           , 0x00000001, 0x00000001, 0x00000001},
    {"INT_MASK"                             , 0x00000002, 0x00000001, 0x00000001},
    {"NONCE"                                , 0x00000004, 0x00000008, 0x00000001},
    {"HOST_DIGEST"                          , 0x0000000c, 0x00000008, 0x00000001},
    {"DEVICE_DIGEST"                        , 0x00000014, 0x00000008, 0x00000001},
    {"UUID"                                 , 0x0000001c, 0x00000003, 0x00000001},
    {"SJTAG_SECURE_VERSION"                 , 0x0000001f, 0x00000001, 0x00000001},
    {"HC_TO"                                , 0x00000020, 0x00000001, 0x00000001},
    {"SJTAG_IDCODE"                         , 0x00000021, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_SJTAG[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"SJTAG_REGS"                           , 0x00000000, 0x00000001, 0x0000001f, regs_within_SJTAG_SJTAG_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_TRNG_TRNG_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TRNG_CR"                              , 0x00000000, 0x00000001, 0x00000001},
    {"TRNG_MR"                              , 0x00000001, 0x00000001, 0x00000001},
    {"TRNG_PKBCR"                           , 0x00000002, 0x00000001, 0x00000001},
    {"TRNG_IER"                             , 0x00000004, 0x00000001, 0x00000001},
    {"TRNG_IDR"                             , 0x00000005, 0x00000001, 0x00000001},
    {"TRNG_IMR"                             , 0x00000006, 0x00000001, 0x00000001},
    {"TRNG_ISR"                             , 0x00000007, 0x00000001, 0x00000001},
    {"TRNG_HTMR"                            , 0x0000000c, 0x00000001, 0x00000001},
    {"TRNG_FIR"                             , 0x00000010, 0x00000001, 0x00000001},
    {"TRNG_ODATA"                           , 0x00000014, 0x00000001, 0x00000001},
    {"TRNG_WPMR"                            , 0x00000039, 0x00000001, 0x00000001},
    {"TRNG_WPSR"                            , 0x0000003a, 0x00000001, 0x00000001},
    {"TRNG_VERSION"                         , 0x0000003f, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_TRNG[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TRNG_REGS"                            , 0x00000000, 0x00000001, 0x00000040, regs_within_TRNG_TRNG_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_TZPM_TZPM_REGS[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"TZPM_EN"                              , 0x00000000, 0x00000001, 0x00000001},
    {"TZPM_KEY"                             , 0x00000001, 0x00000001, 0x00000001},
    {"TZPCTL0"                              , 0x00000002, 0x00000001, 0x00000001},
    {"TZPCTL1"                              , 0x00000003, 0x00000001, 0x00000001},
    {"TZPCTL2"                              , 0x00000004, 0x00000001, 0x00000001},
    {"TZPCTL3"                              , 0x00000005, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_TZPM[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"TZPM_REGS"                            , 0x00000000, 0x00000001, 0x00000006, regs_within_TZPM_TZPM_REGS},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_reg_t regs_within_XDMAC_XDMAC_REG[] = {
    //reg name                              , addr      , repl_cnt  , repl_width
    {"XDMAC_GTYPE"                          , 0x00000000, 0x00000001, 0x00000001},
    {"XDMAC_GCFG"                           , 0x00000001, 0x00000001, 0x00000001},
    {"XDMAC_GWAC"                           , 0x00000002, 0x00000001, 0x00000001},
    {"XDMAC_GIE"                            , 0x00000003, 0x00000001, 0x00000001},
    {"XDMAC_GID"                            , 0x00000004, 0x00000001, 0x00000001},
    {"XDMAC_GIM"                            , 0x00000005, 0x00000001, 0x00000001},
    {"XDMAC_GIS"                            , 0x00000006, 0x00000001, 0x00000001},
    {"XDMAC_GE"                             , 0x00000007, 0x00000001, 0x00000001},
    {"XDMAC_GD"                             , 0x00000008, 0x00000001, 0x00000001},
    {"XDMAC_GS"                             , 0x00000009, 0x00000001, 0x00000001},
    {"XDMAC_GRSS"                           , 0x0000000a, 0x00000001, 0x00000001},
    {"XDMAC_GWSS"                           , 0x0000000b, 0x00000001, 0x00000001},
    {"XDMAC_GRS"                            , 0x0000000c, 0x00000001, 0x00000001},
    {"XDMAC_GRR"                            , 0x0000000d, 0x00000001, 0x00000001},
    {"XDMAC_GWS"                            , 0x0000000e, 0x00000001, 0x00000001},
    {"XDMAC_GWR"                            , 0x0000000f, 0x00000001, 0x00000001},
    {"XDMAC_GRWS"                           , 0x00000010, 0x00000001, 0x00000001},
    {"XDMAC_GRWR"                           , 0x00000011, 0x00000001, 0x00000001},
    {"XDMAC_GSWR"                           , 0x00000012, 0x00000001, 0x00000001},
    {"XDMAC_GSWS"                           , 0x00000013, 0x00000001, 0x00000001},
    {"XDMAC_GSWF"                           , 0x00000014, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH0"                        , 0x00000018, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH0"                        , 0x00000019, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH0"                        , 0x0000001a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH0"                        , 0x0000001b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH0"                        , 0x0000001c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH0"                        , 0x0000001d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH0"                       , 0x0000001e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH0"                       , 0x0000001f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH0"                       , 0x00000020, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH0"                        , 0x00000021, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH0"                         , 0x00000022, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH0"                    , 0x00000023, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH0"                       , 0x00000024, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH0"                       , 0x00000025, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH0"                       , 0x00000026, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH1"                        , 0x00000028, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH1"                        , 0x00000029, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH1"                        , 0x0000002a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH1"                        , 0x0000002b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH1"                        , 0x0000002c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH1"                        , 0x0000002d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH1"                       , 0x0000002e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH1"                       , 0x0000002f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH1"                       , 0x00000030, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH1"                        , 0x00000031, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH1"                         , 0x00000032, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH1"                    , 0x00000033, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH1"                       , 0x00000034, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH1"                       , 0x00000035, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH1"                       , 0x00000036, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH2"                        , 0x00000038, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH2"                        , 0x00000039, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH2"                        , 0x0000003a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH2"                        , 0x0000003b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH2"                        , 0x0000003c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH2"                        , 0x0000003d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH2"                       , 0x0000003e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH2"                       , 0x0000003f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH2"                       , 0x00000040, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH2"                        , 0x00000041, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH2"                         , 0x00000042, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH2"                    , 0x00000043, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH2"                       , 0x00000044, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH2"                       , 0x00000045, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH2"                       , 0x00000046, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH3"                        , 0x00000048, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH3"                        , 0x00000049, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH3"                        , 0x0000004a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH3"                        , 0x0000004b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH3"                        , 0x0000004c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH3"                        , 0x0000004d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH3"                       , 0x0000004e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH3"                       , 0x0000004f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH3"                       , 0x00000050, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH3"                        , 0x00000051, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH3"                         , 0x00000052, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH3"                    , 0x00000053, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH3"                       , 0x00000054, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH3"                       , 0x00000055, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH3"                       , 0x00000056, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH4"                        , 0x00000058, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH4"                        , 0x00000059, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH4"                        , 0x0000005a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH4"                        , 0x0000005b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH4"                        , 0x0000005c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH4"                        , 0x0000005d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH4"                       , 0x0000005e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH4"                       , 0x0000005f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH4"                       , 0x00000060, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH4"                        , 0x00000061, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH4"                         , 0x00000062, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH4"                    , 0x00000063, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH4"                       , 0x00000064, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH4"                       , 0x00000065, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH4"                       , 0x00000066, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH5"                        , 0x00000068, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH5"                        , 0x00000069, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH5"                        , 0x0000006a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH5"                        , 0x0000006b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH5"                        , 0x0000006c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH5"                        , 0x0000006d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH5"                       , 0x0000006e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH5"                       , 0x0000006f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH5"                       , 0x00000070, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH5"                        , 0x00000071, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH5"                         , 0x00000072, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH5"                    , 0x00000073, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH5"                       , 0x00000074, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH5"                       , 0x00000075, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH5"                       , 0x00000076, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH6"                        , 0x00000078, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH6"                        , 0x00000079, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH6"                        , 0x0000007a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH6"                        , 0x0000007b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH6"                        , 0x0000007c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH6"                        , 0x0000007d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH6"                       , 0x0000007e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH6"                       , 0x0000007f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH6"                       , 0x00000080, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH6"                        , 0x00000081, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH6"                         , 0x00000082, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH6"                    , 0x00000083, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH6"                       , 0x00000084, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH6"                       , 0x00000085, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH6"                       , 0x00000086, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH7"                        , 0x00000088, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH7"                        , 0x00000089, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH7"                        , 0x0000008a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH7"                        , 0x0000008b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH7"                        , 0x0000008c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH7"                        , 0x0000008d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH7"                       , 0x0000008e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH7"                       , 0x0000008f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH7"                       , 0x00000090, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH7"                        , 0x00000091, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH7"                         , 0x00000092, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH7"                    , 0x00000093, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH7"                       , 0x00000094, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH7"                       , 0x00000095, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH7"                       , 0x00000096, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH8"                        , 0x00000098, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH8"                        , 0x00000099, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH8"                        , 0x0000009a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH8"                        , 0x0000009b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH8"                        , 0x0000009c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH8"                        , 0x0000009d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH8"                       , 0x0000009e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH8"                       , 0x0000009f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH8"                       , 0x000000a0, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH8"                        , 0x000000a1, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH8"                         , 0x000000a2, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH8"                    , 0x000000a3, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH8"                       , 0x000000a4, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH8"                       , 0x000000a5, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH8"                       , 0x000000a6, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH9"                        , 0x000000a8, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH9"                        , 0x000000a9, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH9"                        , 0x000000aa, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH9"                        , 0x000000ab, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH9"                        , 0x000000ac, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH9"                        , 0x000000ad, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH9"                       , 0x000000ae, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH9"                       , 0x000000af, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH9"                       , 0x000000b0, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH9"                        , 0x000000b1, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH9"                         , 0x000000b2, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH9"                    , 0x000000b3, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH9"                       , 0x000000b4, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH9"                       , 0x000000b5, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH9"                       , 0x000000b6, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH10"                       , 0x000000b8, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH10"                       , 0x000000b9, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH10"                       , 0x000000ba, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH10"                       , 0x000000bb, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH10"                       , 0x000000bc, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH10"                       , 0x000000bd, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH10"                      , 0x000000be, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH10"                      , 0x000000bf, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH10"                      , 0x000000c0, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH10"                       , 0x000000c1, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH10"                        , 0x000000c2, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH10"                   , 0x000000c3, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH10"                      , 0x000000c4, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH10"                      , 0x000000c5, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH10"                      , 0x000000c6, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH11"                       , 0x000000c8, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH11"                       , 0x000000c9, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH11"                       , 0x000000ca, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH11"                       , 0x000000cb, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH11"                       , 0x000000cc, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH11"                       , 0x000000cd, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH11"                      , 0x000000ce, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH11"                      , 0x000000cf, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH11"                      , 0x000000d0, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH11"                       , 0x000000d1, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH11"                        , 0x000000d2, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH11"                   , 0x000000d3, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH11"                      , 0x000000d4, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH11"                      , 0x000000d5, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH11"                      , 0x000000d6, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH12"                       , 0x000000d8, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH12"                       , 0x000000d9, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH12"                       , 0x000000da, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH12"                       , 0x000000db, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH12"                       , 0x000000dc, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH12"                       , 0x000000dd, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH12"                      , 0x000000de, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH12"                      , 0x000000df, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH12"                      , 0x000000e0, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH12"                       , 0x000000e1, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH12"                        , 0x000000e2, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH12"                   , 0x000000e3, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH12"                      , 0x000000e4, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH12"                      , 0x000000e5, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH12"                      , 0x000000e6, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH13"                       , 0x000000e8, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH13"                       , 0x000000e9, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH13"                       , 0x000000ea, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH13"                       , 0x000000eb, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH13"                       , 0x000000ec, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH13"                       , 0x000000ed, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH13"                      , 0x000000ee, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH13"                      , 0x000000ef, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH13"                      , 0x000000f0, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH13"                       , 0x000000f1, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH13"                        , 0x000000f2, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH13"                   , 0x000000f3, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH13"                      , 0x000000f4, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH13"                      , 0x000000f5, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH13"                      , 0x000000f6, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH14"                       , 0x000000f8, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH14"                       , 0x000000f9, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH14"                       , 0x000000fa, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH14"                       , 0x000000fb, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH14"                       , 0x000000fc, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH14"                       , 0x000000fd, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH14"                      , 0x000000fe, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH14"                      , 0x000000ff, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH14"                      , 0x00000100, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH14"                       , 0x00000101, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH14"                        , 0x00000102, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH14"                   , 0x00000103, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH14"                      , 0x00000104, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH14"                      , 0x00000105, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH14"                      , 0x00000106, 0x00000001, 0x00000001},
    {"XDMAC_CIE_CH15"                       , 0x00000108, 0x00000001, 0x00000001},
    {"XDMAC_CID_CH15"                       , 0x00000109, 0x00000001, 0x00000001},
    {"XDMAC_CIM_CH15"                       , 0x0000010a, 0x00000001, 0x00000001},
    {"XDMAC_CIS_CH15"                       , 0x0000010b, 0x00000001, 0x00000001},
    {"XDMAC_CSA_CH15"                       , 0x0000010c, 0x00000001, 0x00000001},
    {"XDMAC_CDA_CH15"                       , 0x0000010d, 0x00000001, 0x00000001},
    {"XDMAC_CNDA_CH15"                      , 0x0000010e, 0x00000001, 0x00000001},
    {"XDMAC_CNDC_CH15"                      , 0x0000010f, 0x00000001, 0x00000001},
    {"XDMAC_CUBC_CH15"                      , 0x00000110, 0x00000001, 0x00000001},
    {"XDMAC_CBC_CH15"                       , 0x00000111, 0x00000001, 0x00000001},
    {"XDMAC_CC_CH15"                        , 0x00000112, 0x00000001, 0x00000001},
    {"XDMAC_CDS_MSP_CH15"                   , 0x00000113, 0x00000001, 0x00000001},
    {"XDMAC_CSUS_CH15"                      , 0x00000114, 0x00000001, 0x00000001},
    {"XDMAC_CDUS_CH15"                      , 0x00000115, 0x00000001, 0x00000001},
    {"XDMAC_CTCS_CH15"                      , 0x00000116, 0x00000001, 0x00000001},
    {"XDMAC_VERSION"                        , 0x000003ff, 0x00000001, 0x00000001},
    {NULL, 0, 0, 0}
};
static const vtss_symreg_reggrp_t reggrps_within_XDMAC[] = {
    //reggrp name                           , base_addr , repl_cnt  , repl_width, reg list
    {"XDMAC_REG"                            , 0x00000000, 0x00000001, 0x00000400, regs_within_XDMAC_XDMAC_REG},
    {NULL, 0, 0, 0, NULL}
};
static const vtss_symreg_target_t vtss_symreg_targets[] = {
    //target name         , repl, tgt_id    , base_addr                  , register group list
    {"AFI"                ,   -1, 0x00000414, VTSS_IO_OFFSET1(0x01050000), reggrps_within_AFI},
    {"ANA_AC"             ,   -1, 0x00000488, VTSS_IO_OFFSET1(0x01220000), reggrps_within_ANA_AC},
    {"ANA_ACL"            ,   -1, 0x00000406, VTSS_IO_OFFSET1(0x01018000), reggrps_within_ANA_ACL},
    {"ANA_AC_OAM_MOD"     ,   -1, 0x0000040e, VTSS_IO_OFFSET1(0x01038000), reggrps_within_ANA_AC_OAM_MOD},
    {"ANA_AC_POL"         ,   -1, 0x0000040c, VTSS_IO_OFFSET1(0x01030000), reggrps_within_ANA_AC_POL},
    {"ANA_AC_SDLB"        ,   -1, 0x0000040a, VTSS_IO_OFFSET1(0x01028000), reggrps_within_ANA_AC_SDLB},
    {"ANA_CL"             ,   -1, 0x00000480, VTSS_IO_OFFSET1(0x01200000), reggrps_within_ANA_CL},
    {"ANA_L2"             ,   -1, 0x00000540, VTSS_IO_OFFSET1(0x01500000), reggrps_within_ANA_L2},
    {"ANA_L3"             ,   -1, 0x00000500, VTSS_IO_OFFSET1(0x01400000), reggrps_within_ANA_L3},
    {"ASM"                ,   -1, 0x00000460, VTSS_IO_OFFSET1(0x01180000), reggrps_within_ASM},
    {"CHIP_TOP"           ,   -1, 0x00000608, VTSS_IO_OFFSET1(0x01820000), reggrps_within_CHIP_TOP},
    {"DEV10G"             ,    0, 0x0000042e, VTSS_IO_OFFSET1(0x010b8000), reggrps_within_DEV10G},
    {"DEV10G"             ,    1, 0x0000043e, VTSS_IO_OFFSET1(0x010f8000), reggrps_within_DEV10G},
    {"DEV2G5"             ,    0, 0x0000042c, VTSS_IO_OFFSET1(0x010b0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    1, 0x00000432, VTSS_IO_OFFSET1(0x010c8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    2, 0x00000438, VTSS_IO_OFFSET1(0x010e0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    3, 0x0000043a, VTSS_IO_OFFSET1(0x010e8000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    4, 0x0000043c, VTSS_IO_OFFSET1(0x010f0000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    5, 0x00000442, VTSS_IO_OFFSET1(0x01108000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    6, 0x00000448, VTSS_IO_OFFSET1(0x01120000), reggrps_within_DEV1G},
    {"DEV2G5"             ,    7, 0x0000044a, VTSS_IO_OFFSET1(0x01128000), reggrps_within_DEV1G},
    {"DEV5G"              ,    0, 0x00000434, VTSS_IO_OFFSET1(0x010d0000), reggrps_within_DEV10G},
    {"DEV5G"              ,    1, 0x00000444, VTSS_IO_OFFSET1(0x01110000), reggrps_within_DEV10G},
    {"DEVCPU_GCB"         ,   -1, 0x00000604, VTSS_IO_OFFSET1(0x01810000), reggrps_within_DEVCPU_GCB},
    {"DEVCPU_ORG0"        ,   -1, 0x00000000, VTSS_IO_OFFSET1(0x00000000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_ORG1"        ,   -1, 0x00000400, VTSS_IO_OFFSET1(0x01000000), reggrps_within_DEVCPU_ORG},
    {"DEVCPU_ORG2"        ,   -1, 0x00000600, VTSS_IO_OFFSET1(0x01800000), reggrps_within_DEVCPU_ORG},
    {"PTP"                ,   -1, 0x00000404, VTSS_IO_OFFSET1(0x01010000), reggrps_within_PTP},
    {"DEVCPU_QS"          ,   -1, 0x00000402, VTSS_IO_OFFSET1(0x01008000), reggrps_within_DEVCPU_QS},
    {"DEVGMII"            ,    0, 0x0000044c, VTSS_IO_OFFSET1(0x01130000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    1, 0x0000044e, VTSS_IO_OFFSET1(0x01138000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    2, 0x00000450, VTSS_IO_OFFSET1(0x01140000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    3, 0x00000452, VTSS_IO_OFFSET1(0x01148000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    4, 0x00000454, VTSS_IO_OFFSET1(0x01150000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    5, 0x00000456, VTSS_IO_OFFSET1(0x01158000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    6, 0x00000458, VTSS_IO_OFFSET1(0x01160000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    7, 0x0000045a, VTSS_IO_OFFSET1(0x01168000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    8, 0x0000045c, VTSS_IO_OFFSET1(0x01170000), reggrps_within_DEVGMII},
    {"DEVGMII"            ,    9, 0x0000045e, VTSS_IO_OFFSET1(0x01178000), reggrps_within_DEVGMII},
    {"DSM"                ,   -1, 0x00000462, VTSS_IO_OFFSET1(0x01188000), reggrps_within_DSM},
    {"EACL"               ,   -1, 0x0000041c, VTSS_IO_OFFSET1(0x01070000), reggrps_within_EACL},
    {"HALL_IP"            ,    0, 0x00000200, VTSS_IO_OFFSET1(0x00800000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    1, 0x00000240, VTSS_IO_OFFSET1(0x00900000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    2, 0x00000280, VTSS_IO_OFFSET1(0x00a00000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    3, 0x000002c0, VTSS_IO_OFFSET1(0x00b00000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    4, 0x00000300, VTSS_IO_OFFSET1(0x00c00000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    5, 0x00000340, VTSS_IO_OFFSET1(0x00d00000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    6, 0x00000380, VTSS_IO_OFFSET1(0x00e00000), reggrps_within_HALL_IP},
    {"HALL_IP"            ,    7, 0x000003c0, VTSS_IO_OFFSET1(0x00f00000), reggrps_within_HALL_IP},
    {"HSCH"               ,   -1, 0x00000490, VTSS_IO_OFFSET1(0x01240000), reggrps_within_HSCH},
    {"HSIO_WRAP"          ,   -1, 0x00000004, VTSS_IO_OFFSET1(0x00010000), reggrps_within_HSIO_WRAP},
    {"LRN"                ,   -1, 0x00000408, VTSS_IO_OFFSET1(0x01020000), reggrps_within_LRN},
    {"MS_EBUF"            ,   -1, 0x0000042a, VTSS_IO_OFFSET1(0x010a8000), reggrps_within_MS_EBUF},
    {"MS_ECPHR"           ,   -1, 0x000004c0, VTSS_IO_OFFSET1(0x01300000), reggrps_within_MS_ECPHR},
    {"MS_IBUF"            ,   -1, 0x00000428, VTSS_IO_OFFSET1(0x010a0000), reggrps_within_MS_IBUF},
    {"MS_ICL"             ,   -1, 0x000004b0, VTSS_IO_OFFSET1(0x012c0000), reggrps_within_MS_ICL},
    {"MS_ICPHR"           ,   -1, 0x000004b8, VTSS_IO_OFFSET1(0x012e0000), reggrps_within_MS_ICPHR},
    {"PCS10G_BR"          ,    0, 0x00000430, VTSS_IO_OFFSET1(0x010c0000), reggrps_within_PCS_10GBASE_R},
    {"PCS10G_BR"          ,    1, 0x00000440, VTSS_IO_OFFSET1(0x01100000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    0, 0x00000436, VTSS_IO_OFFSET1(0x010d8000), reggrps_within_PCS_10GBASE_R},
    {"PCS5G_BR"           ,    1, 0x00000446, VTSS_IO_OFFSET1(0x01118000), reggrps_within_PCS_10GBASE_R},
    {"PORT_CONF"          ,    0, 0x00000468, VTSS_IO_OFFSET1(0x011a0000), reggrps_within_PORT_CONF},
    {"PORT_CONF"          ,    1, 0x0000046a, VTSS_IO_OFFSET1(0x011a8000), reggrps_within_PORT_CONF},
    {"QFWD"               ,   -1, 0x00000418, VTSS_IO_OFFSET1(0x01060000), reggrps_within_QFWD},
    {"QRES"               ,   -1, 0x00000498, VTSS_IO_OFFSET1(0x01260000), reggrps_within_QRES},
    {"QSYS"               ,   -1, 0x00000416, VTSS_IO_OFFSET1(0x01058000), reggrps_within_QSYS},
    {"REW"                ,   -1, 0x000004a0, VTSS_IO_OFFSET1(0x01280000), reggrps_within_REW},
    {"SD10G_KR"           ,    0, 0x00000020, VTSS_IO_OFFSET1(0x00080000), reggrps_within_IP_KRANEG},
    {"SD10G_KR"           ,    1, 0x00000024, VTSS_IO_OFFSET1(0x00090000), reggrps_within_IP_KRANEG},
    {"SD_LANE"            ,    0, 0x00000028, VTSS_IO_OFFSET1(0x000a0000), reggrps_within_SD_LANE_TARGET},
    {"SD_LANE"            ,    1, 0x0000002c, VTSS_IO_OFFSET1(0x000b0000), reggrps_within_SD_LANE_TARGET},
    {"SICR_SERDES"        ,    0, 0x00000030, VTSS_IO_OFFSET1(0x000c0000), reggrps_within_SICR_SERDES},
    {"SICR_SERDES"        ,    1, 0x00000034, VTSS_IO_OFFSET1(0x000d0000), reggrps_within_SICR_SERDES},
    {"SI_1000T1_PHY"      ,    0, 0x00000008, VTSS_IO_OFFSET1(0x00020000), reggrps_within_ETNA_PHY},
    {"SI_1000T1_PHY"      ,    1, 0x0000000c, VTSS_IO_OFFSET1(0x00030000), reggrps_within_ETNA_PHY},
    {"SI_1000T1_PHY"      ,    2, 0x00000010, VTSS_IO_OFFSET1(0x00040000), reggrps_within_ETNA_PHY},
    {"SI_1000T1_PHY"      ,    3, 0x00000014, VTSS_IO_OFFSET1(0x00050000), reggrps_within_ETNA_PHY},
    {"SI_100T1_PHY"       ,    0, 0x00000018, VTSS_IO_OFFSET1(0x00060000), reggrps_within_GRAMOS_PHY},
    {"SI_100T1_PHY"       ,    1, 0x0000001c, VTSS_IO_OFFSET1(0x00070000), reggrps_within_GRAMOS_PHY},
    {"TAS"                ,   -1, 0x00000426, VTSS_IO_OFFSET1(0x01098000), reggrps_within_TAS},
    {"TC10"               ,   -1, 0x00000038, VTSS_IO_OFFSET1(0x000e0000), reggrps_within_TC10},
    {"VCAP_ES0"           ,   -1, 0x00000424, VTSS_IO_OFFSET1(0x01090000), reggrps_within_VCAP_ES0},
    {"VCAP_ES2"           ,   -1, 0x0000041e, VTSS_IO_OFFSET1(0x01078000), reggrps_within_VCAP_ES2},
    {"VCAP_SUPER"         ,   -1, 0x00000410, VTSS_IO_OFFSET1(0x01040000), reggrps_within_VCAP_SUPER},
    {"VOP"                ,   -1, 0x000004a8, VTSS_IO_OFFSET1(0x012a0000), reggrps_within_VOP},
    {"VOP_DLR"            ,   -1, 0x00000422, VTSS_IO_OFFSET1(0x01088000), reggrps_within_VOP_DLR},
    {"VOP_MRP"            ,   -1, 0x00000420, VTSS_IO_OFFSET1(0x01080000), reggrps_within_VOP_MRP},
    {"XQS"                ,   -1, 0x0000041a, VTSS_IO_OFFSET1(0x01068000), reggrps_within_XQS},
    {"AES"                ,   -1, 0x0000000b, VTSS_IO_OFFSET2(0x00003000), reggrps_within_AES},
    {"APP_CPU"            ,   -1, 0x00000019, VTSS_IO_OFFSET3(0x00020000), reggrps_within_APP_CPU},
    {"CPU_SYSCNT"         ,   -1, 0x00000021, VTSS_IO_OFFSET3(0x03003000), reggrps_within_CPU_SYSCNT},
    {"CPU_SYSCNT_RO"      ,   -1, 0x00000022, VTSS_IO_OFFSET3(0x03002000), reggrps_within_CPU_SYSCNT_RO},
    {"APP_FLEXCOM"        ,    2, 0x00000005, VTSS_IO_OFFSET3(0x00000000), reggrps_within_FLEXCOM},
    {"APP_FLEXCOM"        ,    3, 0x00000006, VTSS_IO_OFFSET3(0x00001000), reggrps_within_FLEXCOM},
    {"APP_FLEXCOM"        ,    4, 0x00000007, VTSS_IO_OFFSET3(0x00002000), reggrps_within_FLEXCOM},
    {"APP_FLEXCOM"        ,    5, 0x00000009, VTSS_IO_OFFSET3(0x00003000), reggrps_within_FLEXCOM},
    {"APP_PIO4"           ,   -1, 0x0000000f, VTSS_IO_OFFSET3(0x00005000), reggrps_within_PIO4},
    {"APP_PIT64"          ,   -1, 0x00000015, VTSS_IO_OFFSET3(0x00004000), reggrps_within_PIT64B},
    {"APP_WDT"            ,   -1, 0x00000026, VTSS_IO_OFFSET3(0x03000000), reggrps_within_DWDT},
    {"FDMA"               ,   -1, 0x0000001a, VTSS_IO_OFFSET3(0x00021000), reggrps_within_FDMA},
    {"FLEXCOM"            ,    0, 0x00000002, VTSS_IO_OFFSET2(0x00000000), reggrps_within_FLEXCOM},
    {"FLEXCOM"            ,    1, 0x00000003, VTSS_IO_OFFSET2(0x00001000), reggrps_within_FLEXCOM},
    {"HMATRIX2"           ,   -1, 0x0000001d, VTSS_IO_OFFSET2(0x00023000), reggrps_within_HMATRIX2},
    {"HXDMAC"             ,   -1, 0x00000011, VTSS_IO_OFFSET2(0x00020000), reggrps_within_HXDMAC},
    {"MCU_MAILBOX"        ,   -1, 0x00000016, VTSS_IO_OFFSET2(0x00080000), reggrps_within_MCU_MAILBOX},
    {"OTP"                ,   -1, 0x0000001e, VTSS_IO_OFFSET2(0x000b0000), reggrps_within_OTP},
    {"PIO4"               ,   -1, 0x0000000e, VTSS_IO_OFFSET2(0x00010000), reggrps_within_PIO4_PIO4},
    {"PIT64"              ,   -1, 0x00000013, VTSS_IO_OFFSET2(0x00024000), reggrps_within_PIT64B},
    {"PKE"                ,   -1, 0x00000001, VTSS_IO_OFFSET2(0x00060000), reggrps_within_PKE},
    {"HIRZERPMC"          ,   -1, 0x0000002a, VTSS_IO_OFFSET5(0x00000000), reggrps_within_HIRZERPMC},
    {"QSPI"               ,    0, 0x0000001b, VTSS_IO_OFFSET2(0x00022000), reggrps_within_QSPI},
    {"HIRZERSBISTC"       ,   -1, 0x00000029, VTSS_IO_OFFSET4(0x06000000), reggrps_within_HIRZERSBISTC},
    {"SEC_CPU"            ,   -1, 0x00000017, VTSS_IO_OFFSET2(0x000d0000), reggrps_within_SEC_CPU},
    {"SHA"                ,   -1, 0x00000012, VTSS_IO_OFFSET2(0x00021000), reggrps_within_SHA},
    {"SJTAG"              ,   -1, 0x00000023, VTSS_IO_OFFSET2(0x000b1000), reggrps_within_SJTAG},
    {"TRNG"               ,   -1, 0x0000000a, VTSS_IO_OFFSET2(0x00002000), reggrps_within_TRNG},
    {"TZPM"               ,   -1, 0x0000000d, VTSS_IO_OFFSET2(0x00004000), reggrps_within_TZPM},
    {"WDT"                ,   -1, 0x00000025, VTSS_IO_OFFSET2(0x000b2000), reggrps_within_DWDT},
    {"XDMAC"              ,   -1, 0x00000027, VTSS_IO_OFFSET3(0x00006000), reggrps_within_XDMAC},
};

#define SYMREG_REPL_CNT_MAX 5120
#define SYMREG_NAME_LEN_MAX 52
vtss_rc vtss_symreg_data_get(const vtss_inst_t inst, vtss_symreg_data_t *const data) {
    data->targets = vtss_symreg_targets;
    data->targets_cnt = sizeof(vtss_symreg_targets) / sizeof(vtss_symreg_targets[0]);
    data->io_origin1_offset = VTSS_IO_ORIGIN1_OFFSET;
    data->repl_cnt_max = SYMREG_REPL_CNT_MAX;
    data->name_len_max = SYMREG_NAME_LEN_MAX;
    return VTSS_RC_OK;
}
#endif /* VTSS_OPT_SYMREG */
#endif /* defined(VTSS_ARCH_LAN932X) && !defined(VTSS_OPT_FPGA) */
