// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_VCAP

#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_FA) && defined(VTSS_FEATURE_VCAP)

/* Laguna -> Hallberg VCAP changes:
CLM_X12 -> CLM_X4 (full key)
CLM_X6  -> CLM_X2 (half key)
CLM_X3  -> CLM_X1 (quarter key, now covers TRI_VID)
CLM_X2  -> N/A (was TRI_VID)
CLM_X1  -> N/A
CLM_X3  -> CLM_X1 (full action, now covers CLASSIFICATION/FULL/CLASS_REDUCED)
CLM_X2  -> N/A (was CLASSIFICATION)
CLM_X1  -> N/A (was CLASS_REDUCED)

IS2_X12 -> IS2_X4 (full key)
IS2_X6  -> IS2_X2 (half key)
IS2_X3  -> IS2_X1 (quarter key, not used)
IS2_X3  -> IS2_X1 (action unchanged)

LPM_X6 -> LPM_X2 (half key, DBL_IP6)
LPM_X3 -> LPM_X1 (quarter key, now covers SGL_IP4/DBL_IP4/SGL_IP6)
LPM_X2 -> N/A (third key, was DBL_IP4)
LPM_X1 -> N/A (sixth key, was SGL_IP4)
LPM_X1 -> LPM_X1 (action unchanged)

ES0_X1 -> ES0_X1 (key unchanged)
ES0_X1 -> ES0_X1 (action unchanged)

ES2_X12 -> ES2_X4 (full key)
ES2_X6  -> ES2_X2 (half key)
ES2_X3  -> ES2_X1 (quarter key, not used)
ES2_X3  -> ES2_X1 (action unchanged)
*/

/* TG values */
#define FA_VCAP_TG_NONE 0x00U
#define FA_VCAP_TG_X1   0x01U
#define FA_VCAP_TG_X2   0x02U
#if defined(VTSS_ARCH_LAN932X)
#define FA_VCAP_TG_X4 0x04U
#else
#define FA_VCAP_TG_X3  0x04U
#define FA_VCAP_TG_X6  0x08U
#define FA_VCAP_TG_X12 0x10U
#endif

// Full/half/quarter mappings
#if defined(VTSS_ARCH_LAN932X)
#define FA_VCAP_TG_FULL    FA_VCAP_TG_X4
#define FA_VCAP_TG_HALF    FA_VCAP_TG_X2
#define FA_VCAP_TG_QUARTER FA_VCAP_TG_X1
#else
#define FA_VCAP_TG_FULL    FA_VCAP_TG_X12
#define FA_VCAP_TG_HALF    FA_VCAP_TG_X6
#define FA_VCAP_TG_QUARTER FA_VCAP_TG_X3
#endif

/* VCAP types encoded in CORE_MAP */
typedef enum {
    /* Do not rearrange, numbers used in CORE_MAP register */
    FA_VCAP_TYPE_NONE,
    FA_VCAP_TYPE_CLM_A,
    FA_VCAP_TYPE_CLM_B,
#if !defined(VTSS_ARCH_LAN932X)
    FA_VCAP_TYPE_CLM_C,
#endif
    FA_VCAP_TYPE_IS2_A,
    FA_VCAP_TYPE_IS2_B,
    FA_VCAP_TYPE_LPM,
    FA_VCAP_TYPE_ES0,    /* Pseudo type, not part of VCAP_SUPER */
    FA_VCAP_TYPE_ES2,    /* Pseudo type, not part of VCAP_SUPER */
    FA_VCAP_TYPE_IP6PFX, /* Pseudo type, not part of VCAP_SUPER */
    FA_VCAP_TYPE_CNT
} fa_vcap_type_t;

#define FA_VCAP_ENTRY_WIDTH 32 /* Max entry/data width (32bit words) */

typedef struct {
    vtss_vcap_type_t vcap_type;                   /* VCAP type */
    u32              entry[FA_VCAP_ENTRY_WIDTH];  /* ENTRY_DAT */
    u32              mask[FA_VCAP_ENTRY_WIDTH];   /* MASK_DAT */
    u32              action[FA_VCAP_ENTRY_WIDTH]; /* ACTION_DAT */
    u32              counter;                     /* CNT_DAT */
    u32              tg;                          /* TG_DAT */
    u32              type;                        /* Action type */

    /* Debug print fields */
    BOOL      is_action;
    lmu_ss_t *ss;
} fa_vcap_data_t;

typedef struct {
    const char *name;         /* Symbolic name */
    BOOL        vcap_super;   /* VCAP_SUPER */
    u16         sw_count;     /* Subword count */
    u16         entry_count;  /* Row count */
    u16         action_count; /* Action count */
} fa_vcap_props_t;

typedef enum { FA_VCAP_SUPER, FA_VCAP_ES0, FA_VCAP_ES2, FA_VCAP_IP6PFX, FA_VCAP_CNT } fa_vcap_t;

#define FA_BITS_TO_WORDS(x) (((x) + 31U) / 32U)

/* CLM: One default action per lookup (6) per port (70)
   IS2: One default action per port (70) in first lookup (0-69)
   IS2: One default action for second lookup (70) and two unused (71-72)
   IS2: One default action per port (70) in third lookup (73-142)
   IS2: One default action for fourth lookup (143) and two unused (144-145)
   LPM: No default action */
#if defined(VTSS_ARCH_LAN932X)
#define FA_VCAP_SUPER_SW_COUNT 4U
#define FA_VCAP_CLM_CNT        4U // CLM-C not supported
#else
#define FA_VCAP_SUPER_SW_COUNT 12U
#define FA_VCAP_CLM_CNT        6U
#endif
#define FA_VCAP_SUPER_BLK_COUNT   VTSS_VCAP_SUPER_BLK_CNT
#define FA_VCAP_SUPER_ENTRY_COUNT (FA_VCAP_SUPER_BLK_COUNT * VTSS_VCAP_SUPER_ROW_CNT)
#if defined(VTSS_ARCH_LAN932X)
// TBD: Maybe use this define for all targets
#define FA_VCAP_SUPER_ACTION_COUNT                                                                 \
    (FA_VCAP_SUPER_ENTRY_COUNT + (FA_VCAP_CLM_CNT + 1U) * RT_CHIP_PORTS_ALL + 3U)
#else
#define FA_VCAP_SUPER_ACTION_COUNT                                                                 \
    (FA_VCAP_SUPER_ENTRY_COUNT + (FA_VCAP_CLM_CNT + 2U) * RT_CHIP_PORTS_ALL + 6U)
#endif

#define FA_VCAP_SUPER_CLM_A_ACTION_BASE FA_VCAP_SUPER_ENTRY_COUNT
#define FA_VCAP_SUPER_CLM_B_ACTION_BASE (FA_VCAP_SUPER_CLM_A_ACTION_BASE + 2U * RT_CHIP_PORTS_ALL)
#define FA_VCAP_SUPER_CLM_C_ACTION_BASE (FA_VCAP_SUPER_CLM_A_ACTION_BASE + 4U * RT_CHIP_PORTS_ALL)
#define FA_VCAP_SUPER_IS2_ACTION_BASE                                                              \
    (FA_VCAP_SUPER_CLM_A_ACTION_BASE + FA_VCAP_CLM_CNT * RT_CHIP_PORTS_ALL)

// Number of ES2 rows
#define FA_ES2_CNT (VTSS_ES2_CNT / 2U)

// ES2 second lookup has one default action per port and CPU queue
#define FA_ES2_DEF_PORTS (RT_CHIP_PORTS + 8U)

static fa_vcap_props_t fa_vcap_info[FA_VCAP_CNT] = {
    [FA_VCAP_SUPER] =
        {
                         .name = "VCAP_SUPER",
                         .vcap_super = TRUE,
                         },
    [FA_VCAP_ES0] =
        {
                         .name = "VCAP_ES0",
                         .vcap_super = FALSE,
                         .sw_count = 1,
                         },
    [FA_VCAP_ES2] =
        {
                         .name = "VCAP_ES2",
                         .vcap_super = FALSE,
                         },
    [FA_VCAP_IP6PFX] = {
                         .name = "VCAP_IP6PFX",
                         .vcap_super = FALSE,
                         .sw_count = 2,
                         }
};

/* VCAP type properties */
typedef struct {
    const char            *name;       /* Symbolic name */
    const fa_vcap_props_t *props;      /* Target properties */
    u32                    tg_width;   /* Key type-group width */
    u32                    type_width; /* Action type-group width */
} fa_vcap_type_props_t;

#if defined(VTSS_ARCH_LAN932X)
#define FA_CLM_TGW 3U
#define FA_CLM_TW  0U
#define FA_XS2_TGW 3U
#define FA_XS2_TW  0U
#define FA_LPM_TGW 3U
#else
#define FA_CLM_TGW 5U
#define FA_CLM_TW  3U
#define FA_XS2_TGW 3U
#define FA_XS2_TW  2U
#define FA_LPM_TGW 4U
#endif

static const fa_vcap_type_props_t fa_vcap_type_info[FA_VCAP_TYPE_CNT] = {
    [FA_VCAP_TYPE_CLM_A] =
        {
                              .name = "CLM-A",
                              .props = &fa_vcap_info[FA_VCAP_SUPER],
                              .tg_width = FA_CLM_TGW,
                              .type_width = FA_CLM_TW,
                              },
    [FA_VCAP_TYPE_CLM_B] =
        {
                              .name = "CLM-B",
                              .props = &fa_vcap_info[FA_VCAP_SUPER],
                              .tg_width = FA_CLM_TGW,
                              .type_width = FA_CLM_TW,
                              },
#if !defined(VTSS_ARCH_LAN932X)
    [FA_VCAP_TYPE_CLM_C] =
        {
                              .name = "CLM-C",
                              .props = &fa_vcap_info[FA_VCAP_SUPER],
                              .tg_width = FA_CLM_TGW,
                              .type_width = FA_CLM_TW,
                              },
#endif
    [FA_VCAP_TYPE_IS2_A] =
        {
                              .name = "IS2-A",
                              .props = &fa_vcap_info[FA_VCAP_SUPER],
                              .tg_width = FA_XS2_TGW,
                              .type_width = FA_XS2_TW,
                              },
    [FA_VCAP_TYPE_IS2_B] =
        {
                              .name = "IS2-B",
                              .props = &fa_vcap_info[FA_VCAP_SUPER],
                              .tg_width = FA_XS2_TGW,
                              .type_width = FA_XS2_TW,
                              },
    [FA_VCAP_TYPE_LPM] =
        {
                              .name = "LPM",
                              .props = &fa_vcap_info[FA_VCAP_SUPER],
                              .tg_width = FA_LPM_TGW,
                              .type_width = 0U,
                              },
    [FA_VCAP_TYPE_ES0] =
        {
                              .name = "ES0",
                              .props = &fa_vcap_info[FA_VCAP_ES0],
                              .tg_width = 0U,
                              .type_width = 0U,
                              },
    [FA_VCAP_TYPE_ES2] =
        {
                              .name = "ES2",
                              .props = &fa_vcap_info[FA_VCAP_ES2],
                              .tg_width = FA_XS2_TGW,
                              .type_width = FA_XS2_TW,
                              },
    [FA_VCAP_TYPE_IP6PFX] =
        {
                              .name = "IP6PFX",
                              .props = &fa_vcap_info[FA_VCAP_IP6PFX],
                              .tg_width = 2U,
                              .type_width = 1U,
                              },
};

/* VCAP data selection */
#define FA_VCAP_SEL_ENTRY   0x01U /* Select entry */
#define FA_VCAP_SEL_ACTION  0x02U /* Select action */
#define FA_VCAP_SEL_COUNTER 0x04U /* Select counter */
#define FA_VCAP_SEL_ALL     0xffU /* Select all */

/* VCAP commands */
#define FA_VCAP_CMD_WRITE      0U /* Copy from Cache to VCAP */
#define FA_VCAP_CMD_READ       1U /* Copy from VCAP to Cache */
#define FA_VCAP_CMD_MOVE_DOWN  2U /* Move <count> down */
#define FA_VCAP_CMD_MOVE_UP    3U /* Move <count> up */
#define FA_VCAP_CMD_INITIALIZE 4U /* Write all (from cache) */

/* - VCAP ---------------------------------------------------------- */

typedef struct {
    /* Input fields */
    fa_vcap_type_t bank;
    u32            update_addr;
    u32            update_cmd;
    u32            update_sel;
    u32            mv_size;
    u32            mv_pos;
    u32            ndx;

    /* Output fields */
    u32 update_ctrl;
    u32 update_ctrl_value;
    u32 update_ctrl_mask;
    u32 mv_cfg;
    u32 mv_cfg_value;
    u32 entry_dat;
    u32 mask_dat;
    u32 action_dat;
    u32 cnt_dat;
    u32 entry_width;
    u32 entry_cnt;
    u32 entry_swcnt;
    u32 action_def_cnt;
    u32 action_width;
    u32 cnt_width;
} vtss_fa_vcap_reg_info_t;

static vtss_rc fa_vcap_reg_info_get(vtss_state_t *vtss_state, vtss_fa_vcap_reg_info_t *info)
{
    vtss_rc rc = VTSS_RC_OK;
    u8      ent_dis = ((info->update_sel & FA_VCAP_SEL_ENTRY) > 0U ? 0U : 1U);
    u8      act_dis = ((info->update_sel & FA_VCAP_SEL_ACTION) > 0U ? 0U : 1U);
    u8      cnt_dis = ((info->update_sel & FA_VCAP_SEL_COUNTER) > 0U ? 0U : 1U);
    u8      clear = (info->update_cmd == FA_VCAP_CMD_INITIALIZE ? 1U : 0U);

    switch (info->bank) {
    case FA_VCAP_TYPE_CLM_A:
    case FA_VCAP_TYPE_CLM_B:
#if !defined(VTSS_ARCH_LAN932X)
    case FA_VCAP_TYPE_CLM_C:
#endif
    case FA_VCAP_TYPE_IS2_A:
    case FA_VCAP_TYPE_IS2_B:
    case FA_VCAP_TYPE_LPM:
        info->update_ctrl = REG_ADDR(VTSS_VCAP_SUPER_VCAP_UPDATE_CTRL);
        info->update_ctrl_value =
            (VTSS_F_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_CMD(info->update_cmd) |
             VTSS_F_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_ENTRY_DIS(ent_dis) |
             VTSS_F_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_ACTION_DIS(act_dis) |
             VTSS_F_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_CNT_DIS(cnt_dis) |
             VTSS_F_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_ADDR(info->update_addr) |
             VTSS_F_VCAP_SUPER_VCAP_UPDATE_CTRL_CLEAR_CACHE(clear) |
             VTSS_M_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_SHOT);
        info->update_ctrl_mask = VTSS_M_VCAP_SUPER_VCAP_UPDATE_CTRL_UPDATE_SHOT;
        info->mv_cfg = REG_ADDR(VTSS_VCAP_SUPER_VCAP_MV_CFG);
        info->mv_cfg_value = (VTSS_F_VCAP_SUPER_VCAP_MV_CFG_MV_NUM_POS(info->mv_pos) |
                              VTSS_F_VCAP_SUPER_VCAP_MV_CFG_MV_SIZE(info->mv_size));
        info->entry_dat = REG_ADDR(VTSS_VCAP_SUPER_VCAP_ENTRY_DAT(info->ndx));
        info->mask_dat = REG_ADDR(VTSS_VCAP_SUPER_VCAP_MASK_DAT(info->ndx));
        info->action_dat = REG_ADDR(VTSS_VCAP_SUPER_VCAP_ACTION_DAT(info->ndx));
        info->cnt_dat = REG_ADDR(VTSS_VCAP_SUPER_VCAP_CNT_DAT(0));
        info->entry_width = REG_ADDR(VTSS_VCAP_SUPER_ENTRY_WIDTH);
        info->entry_cnt = REG_ADDR(VTSS_VCAP_SUPER_ENTRY_CNT);
        info->entry_swcnt = REG_ADDR(VTSS_VCAP_SUPER_ENTRY_SWCNT);
        info->action_def_cnt = REG_ADDR(VTSS_VCAP_SUPER_ACTION_DEF_CNT);
        info->action_width = REG_ADDR(VTSS_VCAP_SUPER_ACTION_WIDTH);
        info->cnt_width = REG_ADDR(VTSS_VCAP_SUPER_CNT_WIDTH);
        break;
    case FA_VCAP_TYPE_ES0:
        info->update_ctrl = REG_ADDR(VTSS_VCAP_ES0_VCAP_UPDATE_CTRL);
        info->update_ctrl_value = (VTSS_F_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_CMD(info->update_cmd) |
                                   VTSS_F_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_ENTRY_DIS(ent_dis) |
                                   VTSS_F_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_ACTION_DIS(act_dis) |
                                   VTSS_F_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_CNT_DIS(cnt_dis) |
                                   VTSS_F_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_ADDR(info->update_addr) |
                                   VTSS_F_VCAP_ES0_VCAP_UPDATE_CTRL_CLEAR_CACHE(clear) |
                                   VTSS_M_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_SHOT);
        info->update_ctrl_mask = VTSS_M_VCAP_ES0_VCAP_UPDATE_CTRL_UPDATE_SHOT;
        info->mv_cfg = REG_ADDR(VTSS_VCAP_ES0_VCAP_MV_CFG);
        info->mv_cfg_value = (VTSS_F_VCAP_ES0_VCAP_MV_CFG_MV_NUM_POS(info->mv_pos) |
                              VTSS_F_VCAP_ES0_VCAP_MV_CFG_MV_SIZE(info->mv_size));
        info->entry_dat = REG_ADDR(VTSS_VCAP_ES0_VCAP_ENTRY_DAT(info->ndx));
        info->mask_dat = REG_ADDR(VTSS_VCAP_ES0_VCAP_MASK_DAT(info->ndx));
        info->action_dat = REG_ADDR(VTSS_VCAP_ES0_VCAP_ACTION_DAT(info->ndx));
        info->cnt_dat = REG_ADDR(VTSS_VCAP_ES0_VCAP_CNT_DAT(0));
        info->entry_width = REG_ADDR(VTSS_VCAP_ES0_ENTRY_WIDTH);
        info->entry_cnt = REG_ADDR(VTSS_VCAP_ES0_ENTRY_CNT);
        info->entry_swcnt = REG_ADDR(VTSS_VCAP_ES0_ENTRY_SWCNT);
        info->action_def_cnt = REG_ADDR(VTSS_VCAP_ES0_ACTION_DEF_CNT);
        info->action_width = REG_ADDR(VTSS_VCAP_ES0_ACTION_WIDTH);
        info->cnt_width = REG_ADDR(VTSS_VCAP_ES0_CNT_WIDTH);
        break;
    case FA_VCAP_TYPE_ES2:
        info->update_ctrl = REG_ADDR(VTSS_VCAP_ES2_VCAP_UPDATE_CTRL);
        info->update_ctrl_value = (VTSS_F_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_CMD(info->update_cmd) |
                                   VTSS_F_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_ENTRY_DIS(ent_dis) |
                                   VTSS_F_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_ACTION_DIS(act_dis) |
                                   VTSS_F_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_CNT_DIS(cnt_dis) |
                                   VTSS_F_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_ADDR(info->update_addr) |
                                   VTSS_F_VCAP_ES2_VCAP_UPDATE_CTRL_CLEAR_CACHE(clear) |
                                   VTSS_M_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_SHOT);
        info->update_ctrl_mask = VTSS_M_VCAP_ES2_VCAP_UPDATE_CTRL_UPDATE_SHOT;
        info->mv_cfg = REG_ADDR(VTSS_VCAP_ES2_VCAP_MV_CFG);
        info->mv_cfg_value = (VTSS_F_VCAP_ES2_VCAP_MV_CFG_MV_NUM_POS(info->mv_pos) |
                              VTSS_F_VCAP_ES2_VCAP_MV_CFG_MV_SIZE(info->mv_size));
        info->entry_dat = REG_ADDR(VTSS_VCAP_ES2_VCAP_ENTRY_DAT(info->ndx));
        info->mask_dat = REG_ADDR(VTSS_VCAP_ES2_VCAP_MASK_DAT(info->ndx));
        info->action_dat = REG_ADDR(VTSS_VCAP_ES2_VCAP_ACTION_DAT(info->ndx));
        info->cnt_dat = REG_ADDR(VTSS_VCAP_ES2_VCAP_CNT_DAT(0));
        info->entry_width = REG_ADDR(VTSS_VCAP_ES2_ENTRY_WIDTH);
        info->entry_cnt = REG_ADDR(VTSS_VCAP_ES2_ENTRY_CNT);
        info->entry_swcnt = REG_ADDR(VTSS_VCAP_ES2_ENTRY_SWCNT);
        info->action_def_cnt = REG_ADDR(VTSS_VCAP_ES2_ACTION_DEF_CNT);
        info->action_width = REG_ADDR(VTSS_VCAP_ES2_ACTION_WIDTH);
        info->cnt_width = REG_ADDR(VTSS_VCAP_ES2_CNT_WIDTH);
        break;
#if defined(VTSS_VCAP_IP6PFX_VCAP_UPDATE_CTRL)
    case FA_VCAP_TYPE_IP6PFX:
        info->update_ctrl = REG_ADDR(VTSS_VCAP_IP6PFX_VCAP_UPDATE_CTRL);
        info->update_ctrl_value =
            (VTSS_F_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_CMD(info->update_cmd) |
             VTSS_F_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_ENTRY_DIS(ent_dis) |
             VTSS_F_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_ACTION_DIS(act_dis) |
             VTSS_F_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_CNT_DIS(cnt_dis) |
             VTSS_F_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_ADDR(info->update_addr) |
             VTSS_F_VCAP_IP6PFX_VCAP_UPDATE_CTRL_CLEAR_CACHE(clear) |
             VTSS_M_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_SHOT);
        info->update_ctrl_mask = VTSS_M_VCAP_IP6PFX_VCAP_UPDATE_CTRL_UPDATE_SHOT;
        info->mv_cfg = REG_ADDR(VTSS_VCAP_IP6PFX_VCAP_MV_CFG);
        info->mv_cfg_value = (VTSS_F_VCAP_IP6PFX_VCAP_MV_CFG_MV_NUM_POS(info->mv_pos) |
                              VTSS_F_VCAP_IP6PFX_VCAP_MV_CFG_MV_SIZE(info->mv_size));
        info->entry_dat = REG_ADDR(VTSS_VCAP_IP6PFX_VCAP_ENTRY_DAT(info->ndx));
        info->mask_dat = REG_ADDR(VTSS_VCAP_IP6PFX_VCAP_MASK_DAT(info->ndx));
        info->action_dat = REG_ADDR(VTSS_VCAP_IP6PFX_VCAP_ACTION_DAT(info->ndx));
        info->cnt_dat = REG_ADDR(VTSS_VCAP_IP6PFX_VCAP_CNT_DAT(0));
        info->entry_width = REG_ADDR(VTSS_VCAP_IP6PFX_ENTRY_WIDTH);
        info->entry_cnt = REG_ADDR(VTSS_VCAP_IP6PFX_ENTRY_CNT);
        info->entry_swcnt = REG_ADDR(VTSS_VCAP_IP6PFX_ENTRY_SWCNT);
        info->action_def_cnt = REG_ADDR(VTSS_VCAP_IP6PFX_ACTION_DEF_CNT);
        info->action_width = REG_ADDR(VTSS_VCAP_IP6PFX_ACTION_WIDTH);
        info->cnt_width = REG_ADDR(VTSS_VCAP_IP6PFX_CNT_WIDTH);
        break;
#endif
    default:
        VTSS_E("unknown bank: %u", info->bank);
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}

static vtss_rc fa_vcap_cmd(vtss_state_t *vtss_state, vtss_fa_vcap_reg_info_t *info)
{
    u32 value;

    (void)vtss_fa_wr(vtss_state, info->mv_cfg, info->mv_cfg_value);
    (void)vtss_fa_wr(vtss_state, info->update_ctrl, info->update_ctrl_value);
    do {
        (void)vtss_fa_rd(vtss_state, info->update_ctrl, &value);
    } while ((value & info->update_ctrl_mask) > 0U);

    return VTSS_RC_OK;
}

static vtss_rc fa_vcap_initialize(vtss_state_t *vtss_state, fa_vcap_type_t bank)
{
    const fa_vcap_props_t  *props = fa_vcap_type_info[bank].props;
    vtss_fa_vcap_reg_info_t info;

    VTSS_I("init %s, entry_count: %u, action_count: %u", props->name, props->entry_count,
           props->action_count);

    /* First write entries */
    VTSS_MEMSET(&info, 0, sizeof(info));
    info.bank = bank;
    info.update_cmd = FA_VCAP_CMD_INITIALIZE;
    info.update_sel = FA_VCAP_SEL_ALL;
    info.mv_size = ((u32)props->entry_count * (u32)props->sw_count);
    VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
    VTSS_RC(fa_vcap_cmd(vtss_state, &info));

    /* Then actions and counters */
    info.update_sel = (FA_VCAP_SEL_ACTION | FA_VCAP_SEL_COUNTER);
    info.mv_size = ((u32)props->action_count * (u32)props->sw_count);
    VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
    VTSS_RC(fa_vcap_cmd(vtss_state, &info));

    return VTSS_RC_OK;
}

static fa_vcap_type_t fa_vcap_type(vtss_vcap_type_t type)
{
    return (type == VTSS_VCAP_TYPE_CLM_A   ? FA_VCAP_TYPE_CLM_A
            : type == VTSS_VCAP_TYPE_CLM_B ? FA_VCAP_TYPE_CLM_B
#if !defined(VTSS_ARCH_LAN932X)
            : type == VTSS_VCAP_TYPE_CLM_C ? FA_VCAP_TYPE_CLM_C
#endif
            : type == VTSS_VCAP_TYPE_IS2   ? FA_VCAP_TYPE_IS2_A
            : type == VTSS_VCAP_TYPE_IS2_B ? FA_VCAP_TYPE_IS2_B
            : type == VTSS_VCAP_TYPE_ES2   ? FA_VCAP_TYPE_ES2
            : type == VTSS_VCAP_TYPE_LPM   ? FA_VCAP_TYPE_LPM
            : type == VTSS_VCAP_TYPE_ES0   ? FA_VCAP_TYPE_ES0
                                           : FA_VCAP_TYPE_NONE);
}

static u32 fa_vcap_key_type(vtss_vcap_type_t type, vtss_vcap_key_size_t key_size)
{
    return (key_size == VTSS_VCAP_KEY_SIZE_TWELFTH || type == VTSS_VCAP_TYPE_ES0 ? FA_VCAP_TG_X1
            : key_size == VTSS_VCAP_KEY_SIZE_SIXTH                               ? FA_VCAP_TG_X2
            : key_size == VTSS_VCAP_KEY_SIZE_QUARTER ? FA_VCAP_TG_QUARTER
            : key_size == VTSS_VCAP_KEY_SIZE_HALF    ? FA_VCAP_TG_HALF
                                                     : FA_VCAP_TG_FULL);
}

static u32 fa_vcap_action_addr(vtss_state_t *vtss_state, vtss_vcap_type_t type, u32 port, u32 lookup)
{
    u32 base = (type == VTSS_VCAP_TYPE_IS2     ? FA_VCAP_SUPER_IS2_ACTION_BASE
                : type == VTSS_VCAP_TYPE_CLM_A ? FA_VCAP_SUPER_CLM_A_ACTION_BASE
                : type == VTSS_VCAP_TYPE_CLM_B ? FA_VCAP_SUPER_CLM_B_ACTION_BASE
                : type == VTSS_VCAP_TYPE_CLM_C ? FA_VCAP_SUPER_CLM_C_ACTION_BASE
                : type == VTSS_VCAP_TYPE_ES2   ? FA_ES2_CNT
                : type == VTSS_VCAP_TYPE_ES0   ? VTSS_ES0_CNT
                                               : 0U);
    u32 sw_cnt = (type == VTSS_VCAP_TYPE_ES0 ? 1U : FA_VCAP_SUPER_SW_COUNT);

    return ((base + lookup * RT_CHIP_PORTS_ALL + port) * sw_cnt);
}

static u32 fa_vcap_entry_addr(vtss_state_t *vtss_state, vtss_vcap_type_t type, vtss_vcap_idx_t *idx)
{
    fa_vcap_type_t         bank = fa_vcap_type(type);
    const fa_vcap_props_t *props = fa_vcap_type_info[bank].props;
    vtss_vcap_super_obj_t *vcap_super = &vtss_state->vcap.vcap_super;
    u32                    i, addr = idx->row;
    BOOL                   found = FALSE;

    if (props->vcap_super) {
        for (i = 0U; i < vcap_super->block.max_count; i++) {
            if (vcap_super->block_type[i] == type) {
                found = TRUE;
                break;
            }
            addr += vcap_super->row_count;
        }
        if (!found) {
            VTSS_E("%s not found", vtss_vcap_type_txt(type));
            return 0U;
        }
    }
    addr *= props->sw_count;
    addr += ((idx->col + 1U) * props->sw_count / vtss_vcap_key_rule_count(idx->key_size));
    i = props->entry_count;
    i *= props->sw_count;
    return (i - addr);
}

static u32 fa_vcap_tg_count(u32 tg)
{
#if defined(VTSS_ARCH_LAN932X)
    return (tg == FA_VCAP_TG_X4 ? 4U : tg == FA_VCAP_TG_X2 ? 2U : tg == FA_VCAP_TG_X1 ? 1U : 0U);
#else
    return (tg == FA_VCAP_TG_X12  ? 12U
            : tg == FA_VCAP_TG_X6 ? 6U
            : tg == FA_VCAP_TG_X3 ? 3U
            : tg == FA_VCAP_TG_X2 ? 2U
            : tg == FA_VCAP_TG_X1 ? 1U
                                  : 0U);
#endif
}

static vtss_rc fa_vcap_entry_cmd(vtss_state_t   *vtss_state,
                                 fa_vcap_data_t *data,
                                 u32             addr_base,
                                 u32             tg_in,
                                 u32             cmd,
                                 u32             sel)
{
    fa_vcap_type_t              bank = fa_vcap_type(data->vcap_type);
    const fa_vcap_type_props_t *props;
    u32                         addr, i, j, count, tg, tgw, w, value, mask, cnt;
    u32                         action_offs = 0U, entry_offs = 0U, addr_count;
    u32                         action_width = 0U, entry_width = 0U;
    vtss_fa_vcap_reg_info_t     info;

    if (bank == FA_VCAP_TYPE_NONE) {
        VTSS_E("unknown VCAP type");
        return VTSS_RC_ERROR;
    }
    props = &fa_vcap_type_info[bank];

    /* Process subwords */
    addr_count = fa_vcap_tg_count(tg_in);
    for (i = 0U; i < addr_count; i++) {
        addr = (addr_base + i);
        VTSS_MEMSET(&info, 0, sizeof(info));
        info.bank = bank;
        info.update_addr = addr;
        info.update_cmd = cmd;
        info.update_sel = sel;
        VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
        if (cmd == FA_VCAP_CMD_READ) {
            VTSS_RC(fa_vcap_cmd(vtss_state, &info));
        }

        /* Entry */
        if ((sel & FA_VCAP_SEL_ENTRY) > 0U) {
            if (entry_width == 0U) {
                (void)vtss_fa_rd(vtss_state, info.entry_width, &entry_width);
            }
            count = FA_BITS_TO_WORDS(entry_width);
            for (j = 0U; j < count; j++) {
                info.ndx = j;
                VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
                if (cmd == FA_VCAP_CMD_READ && i == 0U && j == 0U) {
                    /* Read TG for first word in base address */
                    (void)vtss_fa_rd(vtss_state, info.entry_dat, &value);
                    (void)vtss_fa_rd(vtss_state, info.mask_dat, &mask);
                    if ((value & 1U) == 1U && (mask & 1U) == 1U) {
                        /* Match-off means that entry is disabled */
                        tg = FA_VCAP_TG_NONE;
                    } else {
                        tg = FA_VCAP_TG_X1;
                        w = props->tg_width;
                        if (w > 0U) {
#if defined(VTSS_ARCH_LAN932X)
                            tgw = ((addr % 4U) == 0U ? w : (addr % 2U) == 0U ? 2U : 1U);
                            tg = (VTSS_EXTRACT_BITFIELD(value, 0, tgw) & ~mask);
#else
                            tgw = ((addr % 12U) == 0U  ? w
                                   : (addr % 6U) == 0U ? (w > 3U ? 4U : 2U)
                                   : (addr % 3U) == 0U ? (w > 3U ? 3U : 1U)
                                   : (addr % 2U) == 0U ? (w == 3U ? 0U : 2U)
                                                       : (w > 3U ? 1U : 0U));
                            tg = (VTSS_EXTRACT_BITFIELD(value, 0, tgw) & ~mask);
                            if (w == 3U) {
                                /* IS2/ES2 */
                                tg = (tg << 2U);
                            }
#endif
                        }
                    }
#if defined(VTSS_ARCH_LAN932X)
                    data->tg = ((tg & FA_VCAP_TG_X1) > 0U   ? FA_VCAP_TG_X1
                                : (tg & FA_VCAP_TG_X2) > 0U ? FA_VCAP_TG_X2
                                : (tg & FA_VCAP_TG_X4) > 0U ? FA_VCAP_TG_X4
                                                            : FA_VCAP_TG_NONE);
#else
                    data->tg = ((tg & FA_VCAP_TG_X1) > 0U    ? FA_VCAP_TG_X1
                                : (tg & FA_VCAP_TG_X2) > 0U  ? FA_VCAP_TG_X2
                                : (tg & FA_VCAP_TG_X3) > 0U  ? FA_VCAP_TG_X3
                                : (tg & FA_VCAP_TG_X6) > 0U  ? FA_VCAP_TG_X6
                                : (tg & FA_VCAP_TG_X12) > 0U ? FA_VCAP_TG_X12
                                                             : FA_VCAP_TG_NONE);
#endif
                }

                /* Calculate data and TG width */
                tg = data->tg;
#if defined(VTSS_ARCH_LAN932X)
                tgw = ((j != 0U || props->tg_width == 0U || tg == FA_VCAP_TG_NONE) ? 0U
                       : (tg > FA_VCAP_TG_X2 && (addr % 4U) == 0U)                 ? 3U
                       : (tg > FA_VCAP_TG_X1 && (addr % 2U) == 0U)                 ? 2U
                                                                                   : 1U);
#else
                tgw =
                    ((j != 0U || props->tg_width == 0U || tg == FA_VCAP_TG_NONE) ? 0U
                     : (tg > FA_VCAP_TG_X6 && (addr % 12U) == 0U)                ? 5U
                     : (tg > FA_VCAP_TG_X3 && (addr % 6U) == 0U)                 ? 4U
                     : (tg > FA_VCAP_TG_X2 && (addr % 3U) == 0U)                 ? 3U
                     : (tg > FA_VCAP_TG_X1 && (addr % 2U) == 0U)                 ? 2U
                                                                 : (tg == FA_VCAP_TG_X3 ? 2U : 1U));
                if (props->tg_width == 3U) {
                    /* IS2/ES2 */
                    tgw = (tgw < 2U ? 0U : tgw - 2U);
                    tg = (tg >> 2U);
                }
#endif
                w = (entry_width % 32U);
                w = ((j == (count - 1U) && w != 0U ? w : 32U) - tgw);
                if (cmd == FA_VCAP_CMD_READ) {
                    /* Read from entry cache */
                    (void)vtss_fa_rd(vtss_state, info.entry_dat, &value);
                    (void)vtss_fa_rd(vtss_state, info.mask_dat, &mask);
                    (void)vtss_fa_rd(vtss_state, info.cnt_dat, &cnt);
                    VTSS_N("addr: %u, j: %u, value/mask: 0x%08x/%08x, cnt: %u", addr, j, value,
                           mask, cnt);
                    vtss_bs_set(data->entry, entry_offs, w, value >> tgw);
                    vtss_bs_set(data->mask, entry_offs, w, ~mask >> tgw);
                } else {
                    /* Write to entry cache */
                    value = ((vtss_bs_get(data->entry, entry_offs, w) << tgw) +
                             VTSS_ENCODE_BITFIELD(tg, 0, tgw));
                    mask = ((vtss_bs_get(data->mask, entry_offs, w) << tgw) +
                            VTSS_ENCODE_BITFIELD(0xff, 0, tgw));
                    VTSS_N("addr: %u, j: %u, value/mask: 0x%08x/%08x", addr, j, value, ~mask);
                    (void)vtss_fa_wr(vtss_state, info.entry_dat, value);
                    (void)vtss_fa_wr(vtss_state, info.mask_dat, ~mask);
                }
                entry_offs += w;
            }
        }

        /* Action */
        if ((sel & FA_VCAP_SEL_ACTION) > 0U && (i == 0U || i < fa_vcap_tg_count(data->type))) {
            if (action_width == 0U) {
                (void)vtss_fa_rd(vtss_state, info.action_width, &action_width);
            }
            count = FA_BITS_TO_WORDS(action_width);
            for (j = 0U; j < count; j++) {
                info.ndx = j;
                VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
                if (cmd == FA_VCAP_CMD_READ && i == 0U && j == 0U) {
                    /* Read TG for first word in base address */
                    data->type = FA_VCAP_TG_X1;
#if defined(VTSS_ARCH_LAN932X)
                    // Action width is always zero for this platform
#else
                    w = props->type_width;
                    if (w > 0U) {
                        tgw = ((addr % 3U) == 0U ? w : ((addr % 2U) == 0U && w > 2U) ? 2U : 1U);
                        (void)vtss_fa_rd(vtss_state, info.action_dat, &value);
                        tg = VTSS_EXTRACT_BITFIELD(value, 0, tgw);
                        if (w == 2U) {
                            /* IS2/ES2 */
                            tg = (tg << 1U);
                        }
                        data->type = ((tg & FA_VCAP_TG_X1) > 0U   ? FA_VCAP_TG_X1
                                      : (tg & FA_VCAP_TG_X2) > 0U ? FA_VCAP_TG_X2
                                      : (tg & FA_VCAP_TG_X3) > 0U ? FA_VCAP_TG_X3
                                                                  : FA_VCAP_TG_NONE);
                    }
#endif
                }

                /* Calculate data and TG width */
                tg = data->type;
                tgw = 0U;
#if defined(VTSS_ARCH_LAN932X)
                // Action width is always zero for this platform
#else
                if (j == 0U && props->type_width != 0U) {
                    tgw = ((tg > FA_VCAP_TG_X2 && (addr % 3U) == 0U) ? 3U
                           : (tg > FA_VCAP_TG_X1 && (addr % 2U) == 0U)
                               ? 2U
                               : (tg == FA_VCAP_TG_X3 ? 2U : 1U));
                    if (props->type_width == 2U) {
                        /* IS2/ES2 */
                        tgw = (tgw - 1U);
                        tg = (tg >> 1U);
                    }
                }
#endif
                w = (action_width % 32U);
                w = ((j == (count - 1U) && w != 0U ? w : 32U) - tgw);
                if (cmd == FA_VCAP_CMD_READ) {
                    /* Read from action cache */
                    (void)vtss_fa_rd(vtss_state, info.action_dat, &value);
                    VTSS_N("addr: %u, j: %u, action: 0x%08x", addr, j, value);
                    vtss_bs_set(data->action, action_offs, w, value >> tgw);
                } else {
                    /* Write to action cache */
                    value = ((vtss_bs_get(data->action, action_offs, w) << tgw) +
                             VTSS_ENCODE_BITFIELD(tg, 0, tgw));
#if !defined(VTSS_ARCH_LAN932X)
                    if (i == 1U && j == 0U && tgw > 0U && data->type == FA_VCAP_TG_X2 &&
                        (bank == FA_VCAP_TYPE_CLM_A || bank == FA_VCAP_TYPE_CLM_B ||
                         bank == FA_VCAP_TYPE_CLM_C) &&
                        vtss_bs_bit_get(data->action, CLM_AO_X2_TYPE) ==
                            (u8)CLM_X2_TYPE_CLASSIFICATION &&
                        vtss_bs_get(data->action, CLM_AO_CLASSIFICATION_PAG_OVERRIDE_MASK,
                                    CLM_AL_CLASSIFICATION_PAG_OVERRIDE_MASK) != 0U) {
                        value |= 1U;
                    }
#endif
                    VTSS_N("addr: %u, j: %u, action: 0x%08x", addr, j, value);
                    (void)vtss_fa_wr(vtss_state, info.action_dat, value);
                }
                action_offs += w;
            }
        }

        if ((sel & FA_VCAP_SEL_COUNTER) > 0U && i == 0U) {
            if (cmd == FA_VCAP_CMD_READ) {
                (void)vtss_fa_rd(vtss_state, info.cnt_dat, &data->counter);
            } else {
                (void)vtss_fa_wr(vtss_state, info.cnt_dat, data->counter);
            }
        }

        if (cmd == FA_VCAP_CMD_WRITE) {
            VTSS_RC(fa_vcap_cmd(vtss_state, &info));
        }
    } /* Address loop */
    return VTSS_RC_OK;
}

static vtss_rc fa_vcap_entry_del(vtss_state_t    *vtss_state,
                                 vtss_vcap_type_t type,
                                 vtss_vcap_idx_t *idx)
{
    fa_vcap_type_t bank = fa_vcap_type(type);
#if VTSS_OPT_TRACE
    const fa_vcap_type_props_t *props = &fa_vcap_type_info[bank];
#endif
    u32                     addr = fa_vcap_entry_addr(vtss_state, type, idx);
    u32                     size = fa_vcap_tg_count(fa_vcap_key_type(type, idx->key_size));
    vtss_fa_vcap_reg_info_t info;

    VTSS_I("%s, row: %u, col: %u, addr: %u", props->name, idx->row, idx->col, addr);
    VTSS_MEMSET(&info, 0, sizeof(info));
    info.bank = bank;
    info.update_addr = addr;
    info.update_cmd = FA_VCAP_CMD_INITIALIZE;
    info.update_sel = FA_VCAP_SEL_ALL;
    info.mv_size = (size - 1U);
    VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
    return fa_vcap_cmd(vtss_state, &info);
}

static vtss_rc fa_vcap_entry_move(vtss_state_t    *vtss_state,
                                  vtss_vcap_type_t type,
                                  vtss_vcap_idx_t *idx,
                                  u32              count,
                                  BOOL             up)
{
    fa_vcap_type_t              bank = fa_vcap_type(type);
    const fa_vcap_type_props_t *props = &fa_vcap_type_info[bank];
    u32 addr, cnt = (props->props->sw_count / vtss_vcap_key_rule_count(idx->key_size));
    vtss_fa_vcap_reg_info_t info;

    if (count == 0U) {
        VTSS_E("illegal count zero");
        return VTSS_RC_ERROR;
    }
    addr = (fa_vcap_entry_addr(vtss_state, type, idx) - (count - 1U) * cnt);
    VTSS_I("%s, row: %u, col: %u, %s, count: %u, up: %u, addr: %u", props->name, idx->row, idx->col,
           vtss_vcap_key_size2txt(idx->key_size), count, up, addr);
    VTSS_MEMSET(&info, 0, sizeof(info));
    info.bank = bank;
    info.update_addr = addr;
    info.update_cmd = (up ? FA_VCAP_CMD_MOVE_UP : FA_VCAP_CMD_MOVE_DOWN);
    info.update_sel = FA_VCAP_SEL_ALL;
    info.mv_size = (count * cnt - 1U);
    info.mv_pos = (cnt - 1U);
    VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
    return fa_vcap_cmd(vtss_state, &info);
}

static vtss_rc fa_vcap_entry_get(vtss_state_t    *vtss_state,
                                 vtss_vcap_type_t type,
                                 vtss_vcap_idx_t *idx,
                                 u32             *counter,
                                 BOOL             clear)
{
#if VTSS_OPT_TRACE
    fa_vcap_type_t              bank = fa_vcap_type(type);
    const fa_vcap_type_props_t *props = &fa_vcap_type_info[bank];
#endif
    u32            addr;
    fa_vcap_data_t data;

    addr = fa_vcap_entry_addr(vtss_state, type, idx);
    VTSS_I("%s, row: %u, col: %u, addr: %u", props->name, idx->row, idx->col, addr);
    data.vcap_type = type;
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, &data, addr, FA_VCAP_TG_X1, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_COUNTER));
    *counter = data.counter;
    if (clear) {
        data.counter = 0U;
        VTSS_RC(fa_vcap_entry_cmd(vtss_state, &data, addr, FA_VCAP_TG_X1, FA_VCAP_CMD_WRITE,
                                  FA_VCAP_SEL_COUNTER));
    }
    return VTSS_RC_OK;
}

/* - VCAP_SUPER ---------------------------------------------------- */

static vtss_rc fa_vcap_super_block_map(vtss_state_t *vtss_state, u32 block, vtss_vcap_type_t type)
{
    fa_vcap_type_t bank = fa_vcap_type(type);
    u32            max_count = vtss_state->vcap.vcap_super.block.max_count;

    VTSS_I("block: %i, type: %s", block, vtss_vcap_type_txt(type));

    if (block >= max_count) {
        VTSS_E("block: %u, max_count: %u", block, max_count);
        return VTSS_RC_ERROR;
    }
    REG_WR(VTSS_VCAP_SUPER_VCAP_CORE_IDX,
           VTSS_F_VCAP_SUPER_VCAP_CORE_IDX_CORE_IDX(FA_VCAP_SUPER_BLK_COUNT - block - 1U));
    REG_WR(VTSS_VCAP_SUPER_VCAP_CORE_MAP, VTSS_F_VCAP_SUPER_VCAP_CORE_MAP_CORE_MAP(bank));
    return VTSS_RC_OK;
}

static vtss_rc fa_vcap_super_block_move(vtss_state_t *vtss_state, u32 block, BOOL up)
{
    vtss_vcap_super_obj_t  *vcap_super = &vtss_state->vcap.vcap_super;
    u32                     addr, cnt, max_count = vtss_state->vcap.vcap_super.block.max_count;
    vtss_fa_vcap_reg_info_t info;

    if (block >= max_count) {
        VTSS_E("block: %u, max_count: %u", block, max_count);
        return VTSS_RC_ERROR;
    }
    cnt = (vcap_super->row_count * FA_VCAP_SUPER_SW_COUNT);
    addr = ((FA_VCAP_SUPER_BLK_COUNT - block - 1U) * cnt);
    VTSS_I("block: %i, up: %u, addr: %u, cnt: %u", block, up, addr, cnt);
    VTSS_MEMSET(&info, 0, sizeof(info));
    info.bank = FA_VCAP_TYPE_CLM_A; /* VCAP_SUPER */
    info.update_addr = addr;
    info.update_cmd = (up ? FA_VCAP_CMD_MOVE_UP : FA_VCAP_CMD_MOVE_DOWN);
    info.update_sel = FA_VCAP_SEL_ALL;
    info.mv_size = (cnt - 1U);
    info.mv_pos = (cnt - 1U);
    VTSS_RC(fa_vcap_reg_info_get(vtss_state, &info));
    return fa_vcap_cmd(vtss_state, &info);
}

static u32 fa_acl_port_cnt_id(u32 port)
{
    /* By default, many rules map to counter 0, so we start with counter 1 */
    return (port + 1U);
}

typedef struct {
    u8 *mem;
    u16 min;
    u16 max;
} vtss_fa_cnt_info_t;

/* The first counters are used for port default actions. For convenience, ACE
 * counters start from 100 */
#if defined(VTSS_OPT_FPGA)
#define FA_ACE_CNT_ID_BASE 10U
#else
#define FA_ACE_CNT_ID_BASE 100U
#endif
#define FA_ACE_CNT_ID_IPMC (FA_ACE_CNT_ID_BASE - 1U)
#define FA_ACE_CNT_ID_DEF  (FA_ACE_CNT_ID_BASE - 4U)

static vtss_rc fa_acl_cnt_info_get(vtss_state_t       *vtss_state,
                                   vtss_vcap_type_t    type,
                                   vtss_fa_cnt_info_t *info)
{
    vtss_rc rc = VTSS_RC_OK;

    switch (type) {
    case VTSS_VCAP_TYPE_IS2:
        info->mem = vtss_state->vcap.acl_cnt_alloc;
        info->min = FA_ACE_CNT_ID_BASE;
        info->max = VTSS_ACL_CNT_SIZE;
        break;
    case VTSS_VCAP_TYPE_IS2_B:
        info->mem = vtss_state->vcap.is2b_cnt_alloc;
        info->min = FA_ACE_CNT_ID_BASE;
        info->max = VTSS_ACL_CNT_SIZE;
        break;
    case VTSS_VCAP_TYPE_ES2: info->mem = vtss_state->vcap.es2_cnt_alloc;
#if defined(VTSS_FEATURE_MAC_SEC)
        // Reserve counters for default actions used by MACSec
        // One counter for lookup 0
        // One counter for each port in lookup 1
        // One common counter CPU queues in lookup 1
        info->min = (RT_CHIP_PORTS + 2U);
#else
        info->min = 1U; /* Start from 1, since counter zero is used by default rules */
#endif
        info->max = VTSS_ES2_CNT_SIZE;
        break;
    default:
        VTSS_E("illegal type");
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}

static u16 fa_ace_cnt_id_alloc(vtss_state_t *vtss_state, vtss_vcap_type_t type)
{
    u16                cnt_id;
    vtss_fa_cnt_info_t info;

    if (fa_acl_cnt_info_get(vtss_state, type, &info) == VTSS_RC_OK) {
        for (cnt_id = info.min; cnt_id < info.max; cnt_id++) {
            if (VTSS_BF_GET(info.mem, cnt_id) == 0) {
                VTSS_BF_SET(info.mem, cnt_id, TRUE);
                return cnt_id;
            }
        }
        VTSS_E("no %s counter free", vtss_vcap_type_txt(type));
    }
    return 0U;
}

static vtss_rc fa_ace_cnt_id_free(vtss_state_t *vtss_state, vtss_vcap_type_t type, u32 cnt_id)
{
    vtss_fa_cnt_info_t info;

    if (fa_acl_cnt_info_get(vtss_state, type, &info) == VTSS_RC_OK) {
        if (VTSS_BF_GET(info.mem, cnt_id) == 0) {
            VTSS_E("%s counter %u already free", vtss_vcap_type_txt(type), cnt_id);
            return VTSS_RC_ERROR;
        }
        VTSS_BF_SET(info.mem, cnt_id, FALSE);
    }
    return VTSS_RC_OK;
}

/* - VCAP ---------------------------------------------------------- */

static vtss_vcap_range_chk_table_t *fa_vcap_range_get(vtss_state_t    *vtss_state,
                                                      vtss_vcap_type_t type)
{
#if defined(VTSS_FEATURE_IS2)
    return (type == VTSS_VCAP_TYPE_IS2 || type == VTSS_VCAP_TYPE_IS2_B ? &vtss_state->vcap.is2_range
            : type == VTSS_VCAP_TYPE_ES2                               ? &vtss_state->vcap.es2_range
                                                                       : &vtss_state->vcap.range);
#else
    return &vtss_state->vcap.range;
#endif
}

static vtss_rc fa_vcap_range_commit(vtss_state_t                *vtss_state,
                                    vtss_vcap_type_t             vcap_type,
                                    vtss_vcap_range_chk_table_t *new_table)
{
    vtss_rc                      rc = VTSS_RC_OK;
    u32                          i, type;
    vtss_vcap_range_chk_t       *entry;
    vtss_vcap_range_chk_table_t *table = fa_vcap_range_get(vtss_state, vcap_type);

    if (new_table != NULL) {
        if (vtss_vcap_range_cmp(table, new_table) == 0) {
            /* Table unchanged */
            return VTSS_RC_OK;
        }
        *table = *new_table;
    }

    for (i = 0U; i < table->max; i++) {
        entry = &table->entry[i];
        if (entry->count == 0U) {
            continue;
        }
        switch (entry->type) {
        case VTSS_VCAP_RANGE_TYPE_DPORT:  type = 1U; break;
        case VTSS_VCAP_RANGE_TYPE_SPORT:  type = 2U; break;
        case VTSS_VCAP_RANGE_TYPE_SDPORT: type = 3U; break;
        case VTSS_VCAP_RANGE_TYPE_VID:    type = 4U; break;
        case VTSS_VCAP_RANGE_TYPE_DSCP:   type = 5U; break;
        default:
            VTSS_E("illegal type: %d", entry->type);
            rc = VTSS_RC_ERROR;
            break;
        }
        VTSS_RC(rc);
        switch (vcap_type) {
        case VTSS_VCAP_TYPE_IS2:
        case VTSS_VCAP_TYPE_IS2_B:
            /* IS2 */
            REG_WR(VTSS_ANA_ACL_VCAP_S2_RNG_CTRL(i),
                   VTSS_F_ANA_ACL_VCAP_S2_RNG_CTRL_RNG_TYPE_SEL(type));
            REG_WR(VTSS_ANA_ACL_VCAP_S2_RNG_VALUE_CFG(i),
                   VTSS_F_ANA_ACL_VCAP_S2_RNG_VALUE_CFG_RNG_MIN_VALUE(entry->min) |
                       VTSS_F_ANA_ACL_VCAP_S2_RNG_VALUE_CFG_RNG_MAX_VALUE(entry->max));
            break;
        case VTSS_VCAP_TYPE_ES2:
            /* ES2 */
            REG_WR(VTSS_EACL_VCAP_ES2_RNG_CTRL(i),
                   VTSS_F_EACL_VCAP_ES2_RNG_CTRL_RNG_TYPE_SEL(type));
            REG_WR(VTSS_EACL_VCAP_ES2_RNG_VALUE_CFG(i),
                   VTSS_F_EACL_VCAP_ES2_RNG_VALUE_CFG_RNG_MIN_VALUE(entry->min) |
                       VTSS_F_EACL_VCAP_ES2_RNG_VALUE_CFG_RNG_MAX_VALUE(entry->max));
            break;
        default:
            /* CLM */
            REG_WR(VTSS_ANA_CL_ADV_RNG_CTRL(i),
                   VTSS_F_ANA_CL_ADV_RNG_CTRL_RNG_TYPE_SEL(type == 4U ? 7U : type));
            REG_WR(VTSS_ANA_CL_ADV_RNG_VALUE_CFG(i),
                   VTSS_F_ANA_CL_ADV_RNG_VALUE_CFG_RNG_MIN_VALUE(entry->min) |
                       VTSS_F_ANA_CL_ADV_RNG_VALUE_CFG_RNG_MAX_VALUE(entry->max));
            break;
        }
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_vcap_range_commit(struct vtss_state_s *vtss_state)
{
    return fa_vcap_range_commit(vtss_state, VTSS_VCAP_TYPE_CLM_A, NULL);
}

static u32 fa_entry_bs_get(fa_vcap_data_t *data, u32 offs, u32 len)
{
    return vtss_bs_get(data->entry, offs, len);
}

#if defined(VTSS_FEATURE_IS2)
static u32 fa_mask_bs_get(fa_vcap_data_t *data, u32 offs, u32 len)
{
    return vtss_bs_get(data->mask, offs, len);
}
#endif

static u32 fa_act_get(fa_vcap_data_t *data, u32 offs, u32 len)
{
    return vtss_bs_get(data->action, offs, len);
}

static void fa_act_set(fa_vcap_data_t *data, u32 offs, u32 len, u32 value)
{
    vtss_bs_set(data->action, offs, len, len == 1U ? (value > 0U ? 1U : 0U) : value);
}

static void fa_act_ena_set(fa_vcap_data_t *data,
                           u32             offs_ena,
                           u32             offs,
                           u32             len,
                           BOOL            enable,
                           u32             value)
{
    vtss_bs_set(data->action, offs_ena, 1U, enable ? 1U : 0U);
    vtss_bs_set(data->action, offs, len, enable ? value : 0U);
}

static void fa_vcap_key_set(fa_vcap_data_t *data, u32 offset, u32 width, u32 value, u32 mask)
{
    VTSS_N("offset: %u, width: %u, value: 0x%08x, mask: 0x%08x", offset, width, value, mask);

    if (width > 32U) {
        VTSS_E("illegal width: %u, offset: %u", width, offset);
    } else {
        vtss_bs_set(data->entry, offset, width, value & mask); /* Avoid 'match-off' */
        vtss_bs_set(data->mask, offset, width, mask);
    }
}

static void fa_vcap_key_bytes_set(fa_vcap_data_t *data, u32 offset, u8 *val, u8 *msk, u32 count)
{
    u32 i;

    for (i = 0U; i < count; i++) {
        fa_vcap_key_set(data, offset + (count - i - 1U) * 8U, 8U, val[i], msk[i]);
    }
}

static void fa_vcap_key_bit_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_bit_t fld)
{
    fa_vcap_key_set(data, offset, 1U, fld == VTSS_VCAP_BIT_1 ? 1U : 0U,
                    fld == VTSS_VCAP_BIT_ANY ? 0U : 1U);
}

static void fa_vcap_key_u3_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u8_t *fld)
{
    fa_vcap_key_set(data, offset, 3U, fld->value, fld->mask);
}

static void fa_vcap_key_u8_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u8_t *fld)
{
    fa_vcap_key_set(data, offset, 8U, fld->value, fld->mask);
}

static void fa_vcap_key_u16_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u16_t *fld)
{
    fa_vcap_key_bytes_set(data, offset, fld->value, fld->mask, 2U);
}

static u32 fa_u32_mask(i32 len)
{
    u32 mask = 1U;
    u32 cnt = (u32)len;
    mask <<= cnt;
    mask--;
    return mask;
}

#if defined(VTSS_FEATURE_IS2)
static void fa_vcap_key_u32_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u32_t *fld)
{
    fa_vcap_key_bytes_set(data, offset, fld->value, fld->mask, 4U);
}

static void fa_vcap_key_u40_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u40_t *fld)
{
    fa_vcap_key_bytes_set(data, offset, fld->value, fld->mask, 5U);
}
#endif

static void fa_vcap_key_u48_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u48_t *fld)
{
    fa_vcap_key_bytes_set(data, offset, fld->value, fld->mask, 6U);
}

static void fa_vcap_key_ipv4_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_ip_t *fld)
{
    fa_vcap_key_set(data, offset, 32U, fld->value, fld->mask);
}

static void fa_vcap_key_u128_set(fa_vcap_data_t *data, u32 offset, vtss_vcap_u128_t *fld)
{
    fa_vcap_key_bytes_set(data, offset, fld->value, fld->mask, 16U);
}

static void fa_debug_action(fa_vcap_data_t *data, const char *name, u32 offs, u32 len)
{
    lmu_ss_t *ss = data->ss;
    pr("%s:%u ", name, fa_act_get(data, offs, len));
}

static int toupper_(int c)
{
    if (c >= (int)'a' && c <= (int)'z') {
        return c - (int)'a' + (int)'A';
    }
    return c;
}

static int tolower_(int c)
{
    if (c >= (int)'A' && c <= (int)'Z') {
        return c - (int)'A' + (int)'a';
    }
    return c;
}

static void fa_debug_action_ena(fa_vcap_data_t *data,
                                const char     *name,
                                u32             offs,
                                u32             offs_val,
                                u32             len)
{
    lmu_ss_t *ss = data->ss;
    int       i, c, length = (int)VTSS_STRLEN(name);
    BOOL      enable = (vtss_bs_bit_get(data->action, offs) > 0U);

    for (i = 0; i < length; i++) {
        c = (int)name[i];
        pr("%c", enable ? toupper_(c) : tolower_(c));
    }
    pr(":%u ", fa_act_get(data, offs_val, len));
}

static void fa_debug_bits(fa_vcap_data_t *data, const char *name, u32 offset, u32 len)
{
    lmu_ss_t *ss = data->ss;
    u32       i, j;
    int       k, n = (int)VTSS_STRLEN(name);
    char      c;

    pr("%s:", name);
    for (i = 0U; i < len; i++) {
        j = (len - 1U - i);
        if (i != 0U) {
            if (len > 65U && (j % 32U) == 31U) {
                pr("\n");
                for (k = 0; k <= n; k++) {
                    pr(" ");
                }
            } else if ((j % 8U) == 7U) {
                pr(".");
            } else {
                // Empty on purpose
            }
        }
        j += offset;
        c = (data->is_action ? vtss_bs_bit_get(data->action, j) > 0U ? '1' : '0'
             : vtss_bs_bit_get(data->mask, j) > 0U
                 ? (vtss_bs_bit_get(data->entry, j) > 0U ? '1' : '0')
             : vtss_bs_bit_get(data->entry, j) > 0U ? 'N'
                                                    : 'X');
        pr("%c", c);
    }
    pr(len > 24U ? "\n" : " ");
}

/* VCAP set macros */
#define FA_KEY_SET(vcap, fld, val, msk)                                                            \
    do {                                                                                           \
        i32 val_off = vcap##_KO_##fld;                                                             \
        i32 val_len = vcap##_KL_##fld;                                                             \
        fa_vcap_key_set(data, (u32)val_off, (u32)val_len, (u32)(val), (u32)(msk));                 \
    } while (0 == 1)

#define FA_BIT_SET(vcap, fld, val)                                                                 \
    do {                                                                                           \
        i32 val_off = vcap##_KO_##fld;                                                             \
        fa_vcap_key_bit_set(data, (u32)val_off, val);                                              \
    } while (0 == 1)

#define FA_ACT_SET(vcap, fld, val)                                                                 \
    do {                                                                                           \
        i32 val_off = vcap##_AO_##fld;                                                             \
        i32 val_len = vcap##_AL_##fld;                                                             \
        fa_act_set(data, (u32)val_off, (u32)val_len, (u32)(val));                                  \
    } while (0 == 1)

#define FA_ACT_ENA_SET(vcap, fld, ena, val)                                                        \
    do {                                                                                           \
        i32 ena_off = vcap##_AO_##fld##_ENA;                                                       \
        i32 val_off = vcap##_AO_##fld##_VAL;                                                       \
        i32 val_len = vcap##_AL_##fld##_VAL;                                                       \
        fa_act_ena_set(data, (u32)ena_off, (u32)val_off, (u32)val_len, ena, (u32)(val));           \
    } while (0 == 1)

#define FA_DEBUG_ACT(vcap, name, fld) fa_debug_action(data, name, vcap##_AO_##fld, vcap##_AL_##fld)
#define FA_DEBUG_ACT_ENA(vcap, name, f1, f2)                                                       \
    fa_debug_action_ena(data, name, vcap##_AO_##f1, vcap##_AO_##f2, vcap##_AL_##f2)
#define FA_DEBUG_ACT_BITS(vcap, name, fld)                                                         \
    fa_debug_bits(data, name, vcap##_AO_##fld, vcap##_AL_##fld)
#define FA_DEBUG_BITS(vcap, name, fld)    fa_debug_bits(data, name, vcap##_KO_##fld, vcap##_KL_##fld)
#define FA_DEBUG_MAC(vcap, name, fld)     fa_debug_bits(data, name, vcap##_KO_##fld, 48)
#define FA_DEBUG_BITS_64(vcap, name, fld) fa_debug_bits(data, name, vcap##_KO_##fld, 64)
#define FA_DEBUG_BITS_80(vcap, name, fld) fa_debug_bits(data, name, vcap##_KO_##fld, 80)
#define FA_DEBUG_BITS_96(vcap, name, fld) fa_debug_bits(data, name, vcap##_KO_##fld, 96)
#define FA_DEBUG_IPV6(vcap, name, fld)    fa_debug_bits(data, name, vcap##_KO_##fld, 128)

#define FA_ENTRY_GET(vcap, fld) fa_entry_bs_get(data, vcap##_KO_##fld, vcap##_KL_##fld)
#define FA_MASK_GET(vcap, fld)  fa_mask_bs_get(data, vcap##_KO_##fld, vcap##_KL_##fld)

// Debug tables for effient key/action printing
#define VCAP_DBG_FLAG_ENA  0x01U
#define VCAP_DBG_FLAG_NL   0x02U
#define VCAP_DBG_FLAG_BITS 0x04U
#define VCAP_DBG_FLAG_KEY  0x08U

typedef struct {
    const char *name;
    u16         offs;
    u8          len;
    u8          flags;
} vtss_vcap_dbg_t;

#define FA_DBG_VCAP(t) fa_dbg_vcap(data, t, (u32)(sizeof(t) / sizeof(t[0])))

#define FA_DBG_VCAP_ACT_FLAGS(vcap, name, fld, flags)                                              \
    {name, vcap##_AO_##fld, vcap##_AL_##fld, flags}
#define FA_DBG_VCAP_ACT(vcap, name, fld)    FA_DBG_VCAP_ACT_FLAGS(vcap, name, fld, 0U)
#define FA_DBG_VCAP_ACT_NL(vcap, name, fld) FA_DBG_VCAP_ACT_FLAGS(vcap, name, fld, VCAP_DBG_FLAG_NL)
#define FA_DBG_VCAP_ACT_BITS(vcap, name, fld)                                                      \
    FA_DBG_VCAP_ACT_FLAGS(vcap, name, fld, VCAP_DBG_FLAG_BITS)
#define FA_DBG_VCAP_ACT_BITS_NL(vcap, name, fld)                                                   \
    FA_DBG_VCAP_ACT_FLAGS(vcap, name, fld, VCAP_DBG_FLAG_BITS | VCAP_DBG_FLAG_NL)
#define FA_DBG_VCAP_ACT_ENA(vcap, name, f1, f2)                                                    \
    {name, vcap##_AO_##f1, vcap##_AL_##f2, VCAP_DBG_FLAG_ENA}
#define FA_DBG_VCAP_ACT_ENA_NL(vcap, name, f1, f2)                                                 \
    {name, vcap##_AO_##f1, vcap##_AL_##f2, VCAP_DBG_FLAG_ENA | VCAP_DBG_FLAG_NL}
#define FA_DBG_VCAP_ACT_PM(vcap, name, fld)                                                        \
    {name, vcap##_AO_##fld, RT_CHIP_PORTS, VCAP_DBG_FLAG_BITS}

#define FA_DBG_VCAP_KEY_FLAGS(vcap, name, fld, flags)                                              \
    {name, vcap##_KO_##fld, vcap##_KL_##fld, flags}
#define FA_DBG_VCAP_BITS(vcap, name, fld) FA_DBG_VCAP_KEY_FLAGS(vcap, name, fld, VCAP_DBG_FLAG_BITS)
#define FA_DBG_VCAP_BITS_NL(vcap, name, fld)                                                       \
    FA_DBG_VCAP_KEY_FLAGS(vcap, name, fld, VCAP_DBG_FLAG_BITS | VCAP_DBG_FLAG_NL)
#define FA_DBG_VCAP_MAC(vcap, name, fld)     {name, vcap##_KO_##fld, 48U, VCAP_DBG_FLAG_BITS}
#define FA_DBG_VCAP_BITS_64(vcap, name, fld) {name, vcap##_KO_##fld, 64U, VCAP_DBG_FLAG_BITS}
#define FA_DBG_VCAP_BITS_96(vcap, name, fld) {name, vcap##_KO_##fld, 96U, VCAP_DBG_FLAG_BITS}
#define FA_DBG_VCAP_IPV6(vcap, name, fld)    {name, vcap##_KO_##fld, 128U, VCAP_DBG_FLAG_BITS}
#define FA_DBG_VCAP_BITS_PM(vcap, name, fld)                                                       \
    {name, vcap##_KO_##fld, RT_CHIP_PORTS, VCAP_DBG_FLAG_BITS}

#if defined(VTSS_ARCH_LAN932X)
#define FA_DBG_VCAP_FBITS(vcap, name, fld)    FA_DBG_VCAP_BITS(vcap, name, X4_##fld)
#define FA_DBG_VCAP_FBITS_NL(vcap, name, fld) FA_DBG_VCAP_BITS_NL(vcap, name, X4_##fld)
#define FA_DBG_VCAP_FBITS_PM(vcap, name, fld) FA_DBG_VCAP_BITS_PM(vcap, name, X4_##fld)
#define FA_DBG_VCAP_HBITS(vcap, name, fld)    FA_DBG_VCAP_BITS(vcap, name, X2_##fld)
#define FA_DBG_VCAP_HBITS_NL(vcap, name, fld) FA_DBG_VCAP_BITS_NL(vcap, name, X2_##fld)
#define FA_DBG_VCAP_HBITS_PM(vcap, name, fld) FA_DBG_VCAP_BITS_PM(vcap, name, X2_##fld)
#define FA_DBG_VCAP_QBITS(vcap, name, fld)    FA_DBG_VCAP_BITS(vcap, name, X1_##fld)
#define FA_DBG_VCAP_QBITS_NL(vcap, name, fld) FA_DBG_VCAP_BITS_NL(vcap, name, X1_##fld)
#define FA_DBG_VCAP_QBITS_PM(vcap, name, fld) FA_DBG_VCAP_BITS_PM(vcap, name, X1_##fld)
#else
#define FA_DBG_VCAP_FBITS(vcap, name, fld)    FA_DBG_VCAP_BITS(vcap, name, X12_##fld)
#define FA_DBG_VCAP_FBITS_NL(vcap, name, fld) FA_DBG_VCAP_BITS_NL(vcap, name, X12_##fld)
#define FA_DBG_VCAP_FBITS_PM(vcap, name, fld) FA_DBG_VCAP_BITS_PM(vcap, name, X12_##fld)
#define FA_DBG_VCAP_HBITS(vcap, name, fld)    FA_DBG_VCAP_BITS(vcap, name, X6_##fld)
#define FA_DBG_VCAP_HBITS_NL(vcap, name, fld) FA_DBG_VCAP_BITS_NL(vcap, name, X6_##fld)
#define FA_DBG_VCAP_HBITS_PM(vcap, name, fld) FA_DBG_VCAP_BITS_PM(vcap, name, X6_##fld)
#define FA_DBG_VCAP_QBITS(vcap, name, fld)    FA_DBG_VCAP_BITS(vcap, name, X2_##fld)
#define FA_DBG_VCAP_QBITS_NL(vcap, name, fld) FA_DBG_VCAP_BITS_NL(vcap, name, X2_##fld)
#define FA_DBG_VCAP_QBITS_PM(vcap, name, fld) FA_DBG_VCAP_BITS_PM(vcap, name, X2_##fld)
#endif

static void fa_dbg_vcap(fa_vcap_data_t *data, const vtss_vcap_dbg_t *dbg, u32 cnt)
{
    lmu_ss_t              *ss = data->ss;
    u32                    i, offs;
    const vtss_vcap_dbg_t *d;

    for (i = 0; i < cnt; i++) {
        d = &dbg[i];
        offs = d->offs;
        if ((d->flags & VCAP_DBG_FLAG_BITS) > 0U) {
            fa_debug_bits(data, d->name, offs, d->len);
        } else if ((d->flags & VCAP_DBG_FLAG_ENA) > 0U) {
            fa_debug_action_ena(data, d->name, offs, offs + 1U, d->len);
        } else {
            fa_debug_action(data, d->name, offs, d->len);
        }
        if ((d->flags & VCAP_DBG_FLAG_NL) > 0U) {
            pr("\n");
        }
    }
}

// Full/half/quarter mappings
#if defined(VTSS_ARCH_LAN932X)
// X4/X2/X1 prefix
#define FA_FFLD(vcap, fld)               vcap##_X4_##fld
#define FA_HFLD(vcap, fld)               vcap##_X2_##fld
#define FA_QFLD(vcap, fld)               vcap##_X1_##fld
#define FA_FBIT_SET(vcap, fld, val)      FA_BIT_SET(vcap, X4_##fld, val)
#define FA_HBIT_SET(vcap, fld, val)      FA_BIT_SET(vcap, X2_##fld, val)
#define FA_QBIT_SET(vcap, fld, val)      FA_BIT_SET(vcap, X1_##fld, val)
#define FA_FKEY_SET(vcap, fld, val, msk) FA_KEY_SET(vcap, X4_##fld, val, msk)
#define FA_HKEY_SET(vcap, fld, val, msk) FA_KEY_SET(vcap, X2_##fld, val, msk)
#define FA_QKEY_SET(vcap, fld, val, msk) FA_KEY_SET(vcap, X1_##fld, val, msk)
#define FA_FENTRY_GET(vcap, fld)         FA_ENTRY_GET(vcap, X4_##fld)
#define FA_HENTRY_GET(vcap, fld)         FA_ENTRY_GET(vcap, X2_##fld)
#define FA_QENTRY_GET(vcap, fld)         FA_ENTRY_GET(vcap, X1_##fld)
#define FA_FMASK_GET(vcap, fld)          FA_MASK_GET(vcap, X4_##fld)
#define FA_HMASK_GET(vcap, fld)          FA_MASK_GET(vcap, X2_##fld)
#define FA_DEBUG_FBITS(vcap, name, fld)  FA_DEBUG_BITS(vcap, name, X4_##fld)
#define FA_DEBUG_HBITS(vcap, name, fld)  FA_DEBUG_BITS(vcap, name, X2_##fld)
#define FA_DEBUG_QBITS(vcap, name, fld)  FA_DEBUG_BITS(vcap, name, X1_##fld)
#else
// X12/X6/X2 prefix (quarter entries are X3, but CLM TRI_VID is X2, so we use that instead).
#define FA_FFLD(vcap, fld)               vcap##_X12_##fld
#define FA_HFLD(vcap, fld)               vcap##_X6_##fld
#define FA_QFLD(vcap, fld)               vcap##_X2_##fld
#define FA_FBIT_SET(vcap, fld, val)      FA_BIT_SET(vcap, X12_##fld, val)
#define FA_HBIT_SET(vcap, fld, val)      FA_BIT_SET(vcap, X6_##fld, val)
#define FA_QBIT_SET(vcap, fld, val)      FA_BIT_SET(vcap, X2_##fld, val)
#define FA_FKEY_SET(vcap, fld, val, msk) FA_KEY_SET(vcap, X12_##fld, val, msk)
#define FA_HKEY_SET(vcap, fld, val, msk) FA_KEY_SET(vcap, X6_##fld, val, msk)
#define FA_QKEY_SET(vcap, fld, val, msk) FA_KEY_SET(vcap, X2_##fld, val, msk)
#define FA_FENTRY_GET(vcap, fld)         FA_ENTRY_GET(vcap, X12_##fld)
#define FA_HENTRY_GET(vcap, fld)         FA_ENTRY_GET(vcap, X6_##fld)
#define FA_QENTRY_GET(vcap, fld)         FA_ENTRY_GET(vcap, X2_##fld)
#define FA_FMASK_GET(vcap, fld)          FA_MASK_GET(vcap, X12_##fld)
#define FA_HMASK_GET(vcap, fld)          FA_MASK_GET(vcap, X6_##fld)
#define FA_DEBUG_FBITS(vcap, name, fld)  FA_DEBUG_BITS(vcap, name, X12_##fld)
#define FA_DEBUG_HBITS(vcap, name, fld)  FA_DEBUG_BITS(vcap, name, X6_##fld)
#define FA_DEBUG_QBITS(vcap, name, fld)  FA_DEBUG_BITS(vcap, name, X2_##fld)
#endif

#define FA_FKO(vcap, fld) FA_FFLD(vcap##_KO, fld)
#define FA_FKL(vcap, fld) FA_FFLD(vcap##_KL, fld)
#define FA_HKO(vcap, fld) FA_HFLD(vcap##_KO, fld)
#define FA_HKL(vcap, fld) FA_HFLD(vcap##_KL, fld)
#define FA_QKO(vcap, fld) FA_QFLD(vcap##_KO, fld)
#define FA_QKL(vcap, fld) FA_QFLD(vcap##_KL, fld)

// CLM full key types
#define CLM_F_TYPE_NORMAL_7TUPLE FA_FFLD(CLM, TYPE_NORMAL_7TUPLE)
#define CLM_F_TYPE_CUSTOM_1      FA_FFLD(CLM, TYPE_CUSTOM_1)

// CLM half key types
#define CLM_H_TYPE_LL_FULL           FA_HFLD(CLM, TYPE_LL_FULL)
#define CLM_H_TYPE_NORMAL            FA_HFLD(CLM, TYPE_NORMAL)
#define CLM_H_TYPE_NORMAL_5TUPLE_IP4 FA_HFLD(CLM, TYPE_NORMAL_5TUPLE_IP4)
#define CLM_H_TYPE_CUSTOM_2          FA_HFLD(CLM, TYPE_CUSTOM_2)

// CLM quarter key types
#define CLM_Q_TYPE_TRI_VID FA_QFLD(CLM, TYPE_TRI_VID)

// IS2 half key types
#define IS2_H_TYPE_MAC_ETYPE   FA_HFLD(IS2, TYPE_MAC_ETYPE)
#define IS2_H_TYPE_ARP         FA_HFLD(IS2, TYPE_ARP)
#define IS2_H_TYPE_IP4_TCP_UDP FA_HFLD(IS2, TYPE_IP4_TCP_UDP)
#define IS2_H_TYPE_IP4_OTHER   FA_HFLD(IS2, TYPE_IP4_OTHER)
#define IS2_H_TYPE_IP6_STD     FA_HFLD(IS2, TYPE_IP6_STD)
#define IS2_H_TYPE_CUSTOM_2    FA_HFLD(IS2, TYPE_CUSTOM_2)
#define IS2_H_TYPE_IP6_VID     FA_HFLD(IS2, TYPE_IP6_VID)

// IS2 full key types
#define IS2_F_TYPE_IP_7TUPLE FA_FFLD(IS2, TYPE_IP_7TUPLE)
#define IS2_F_TYPE_CUSTOM_1  FA_FFLD(IS2, TYPE_CUSTOM_1)

// ES2 half key types
#define ES2_H_TYPE_MAC_ETYPE   FA_HFLD(ES2, TYPE_MAC_ETYPE)
#define ES2_H_TYPE_ARP         FA_HFLD(ES2, TYPE_ARP)
#define ES2_H_TYPE_IP4_TCP_UDP FA_HFLD(ES2, TYPE_IP4_TCP_UDP)
#define ES2_H_TYPE_IP4_OTHER   FA_HFLD(ES2, TYPE_IP4_OTHER)
#define ES2_H_TYPE_IP6_STD     FA_HFLD(ES2, TYPE_IP6_STD)
#define ES2_H_TYPE_IP6_VID     FA_HFLD(ES2, TYPE_IP6_VID)

static const char *fa_vcap_tg_txt(u32 tg)
{
#if defined(VTSS_ARCH_LAN932X)
    return (tg == FA_VCAP_TG_X1   ? "X1"
            : tg == FA_VCAP_TG_X2 ? "X2"
            : tg == FA_VCAP_TG_X4 ? "X4"
                                  : "XX");
#else
    return (tg == FA_VCAP_TG_X1    ? "X1"
            : tg == FA_VCAP_TG_X2  ? "X2"
            : tg == FA_VCAP_TG_X3  ? "X3"
            : tg == FA_VCAP_TG_X6  ? "X6"
            : tg == FA_VCAP_TG_X12 ? "X12"
                                   : "XX");
#endif
}

static vtss_rc fa_debug_vcap(vtss_state_t                  *vtss_state,
                             vtss_vcap_type_t               type,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info,
                             vtss_rc (*dbg)(vtss_state_t *vtss_state, fa_vcap_data_t *data))
{
    fa_vcap_type_t              bank = fa_vcap_type(type);
    const fa_vcap_type_props_t *props = &fa_vcap_type_info[bank];
    vtss_fa_vcap_reg_info_t     reg_info;
    fa_vcap_data_t              data = {};
    u32                         addr, tg, offset, blk, port, rule_index = 0U;
    vtss_port_no_t              port_no;
    int                         i, j, cnt, found;
    u32                         u, v;
    BOOL                        skip;
    BOOL                        mpls_terse = (info->has_action && (info->action & 0x0010U) > 0U);
    BOOL                        hits_only = (info->has_action && (info->action & 0x0040U) > 0U);

    if (bank == FA_VCAP_TYPE_NONE) {
        VTSS_E("unknown VCAP type");
        return VTSS_RC_ERROR;
    }

    vtss_debug_print_header(ss, props->name);

    VTSS_MEMSET(&reg_info, 0, sizeof(reg_info));
    reg_info.bank = bank;
    VTSS_RC(fa_vcap_reg_info_get(vtss_state, &reg_info));

    if (info->full) {
        vtss_fa_debug_reg_header(ss, "VCAP_CONST");
        vtss_fa_debug_reg(vtss_state, ss, reg_info.entry_width, "ENTRY_WIDTH");
        vtss_fa_debug_reg(vtss_state, ss, reg_info.entry_cnt, "ENTRY_CNT");
        vtss_fa_debug_reg(vtss_state, ss, reg_info.entry_swcnt, "ENTRY_SWCNT");
        vtss_fa_debug_reg(vtss_state, ss, reg_info.action_def_cnt, "ACTION_DEF_CNT");
        vtss_fa_debug_reg(vtss_state, ss, reg_info.action_width, "ACTION_WIDTH");
        vtss_fa_debug_reg(vtss_state, ss, reg_info.cnt_width, "CNT_WIDTH");
        pr("\n");
    }

    if (props->props->vcap_super && !mpls_terse) {
        vtss_fa_debug_reg_header(ss, "VCAP_SUPER");
        for (u = 0; u < FA_VCAP_SUPER_BLK_COUNT; u++) {
            REG_WR(VTSS_VCAP_SUPER_VCAP_CORE_IDX, u);
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_VCAP_SUPER_VCAP_CORE_MAP), u,
                                   "CORE_MAP");
        }
        pr("\n");
    }

    data.ss = ss;

    cnt = (int)props->props->action_count;
    for (i = (cnt - 1); i >= 0; i--) {
        /* Leave critical region briefly */
        VTSS_EXIT_ENTER();

        u = (u32)i; // Unsigned loop variable
        addr = (u * props->props->sw_count);
        if (u >= props->props->entry_count && !mpls_terse) {
            /* Default action */
            offset = (u - props->props->entry_count);
            if (type == VTSS_VCAP_TYPE_ES2) {
                blk = (offset < FA_ES2_DEF_PORTS ? 1U : 0U);
                port = offset;
            } else {
                blk = (offset / RT_CHIP_PORTS_ALL);
                port = (offset % RT_CHIP_PORTS_ALL);
            }
            tg = FA_VCAP_TG_QUARTER;
            if (props->props->vcap_super) {
                if (blk < 2U) {
                    data.vcap_type = VTSS_VCAP_TYPE_CLM_A;
                } else if (blk < 4U) {
                    data.vcap_type = VTSS_VCAP_TYPE_CLM_B;
                } else if (blk >= FA_VCAP_CLM_CNT) {
                    data.vcap_type = VTSS_VCAP_TYPE_IS2;
                } else {
                    data.vcap_type = VTSS_VCAP_TYPE_CLM_C;
                }
            } else {
                data.vcap_type = type;
                if (type == VTSS_VCAP_TYPE_ES0) {
                    tg = FA_VCAP_TG_X1;
                }
            }

            if (type != data.vcap_type) {
                continue;
            }

            port_no = VTSS_PORT_NO_NONE;
            if (blk <= FA_VCAP_CLM_CNT && (type != VTSS_VCAP_TYPE_ES2 || port < RT_CHIP_PORTS) &&
                !info->full) {
                /* Skip default port actions not included in port map and port
                 * list */
                skip = TRUE;
                for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
                    if (VTSS_CHIP_PORT(port_no) == port && info->port_list[port_no]) {
                        skip = FALSE;
                        break;
                    }
                }
                if (skip) {
                    continue;
                }
            }

            if (fa_vcap_entry_cmd(vtss_state, &data, addr, tg, FA_VCAP_CMD_READ,
                                  FA_VCAP_SEL_ACTION | FA_VCAP_SEL_COUNTER) != VTSS_RC_OK) {
                continue;
            }

            if (hits_only && data.counter == 0U) {
                continue;
            }

            /* Print default action */
            data.is_action = TRUE;
            pr("---------------------------------------------------------------\n");
            pr("%u-%u", addr, addr + fa_vcap_tg_count(tg) - 1U);
            if (blk < FA_VCAP_CLM_CNT) {
                // CLM, lookup 0/1
                blk &= 1U;
            } else if (blk == FA_VCAP_CLM_CNT) {
                // IS2, lookup 0
                blk = 0U;
                port_no = VTSS_PORT_NO_NONE;
            } else {
                // IS2, lookup 1/2/3
                blk = (port + 1U);
                port = 0U;
            }
            pr(", %s[%u,%u]", vtss_vcap_type_txt(data.vcap_type), blk, port);
            if (port_no != VTSS_PORT_NO_NONE) {
                pr(" (port %u)", port_no);
            }
            pr("\n---------------------------------------------------------------\n");
            pr("%s ", fa_vcap_tg_txt(data.type));
            VTSS_RC(dbg(vtss_state, &data));
            pr("\n");

            if (info->clear) {
                data.counter = 0U;
                VTSS_RC(fa_vcap_entry_cmd(vtss_state, &data, addr, 1, FA_VCAP_CMD_WRITE,
                                          FA_VCAP_SEL_COUNTER));
            }
            continue;
        }

        /* Entry/mask */
        if (props->props->vcap_super) {
            blk = ((props->props->entry_count - u - 1U) / VTSS_VCAP_SUPER_ROW_CNT);
            data.vcap_type = vtss_state->vcap.vcap_super.block_type[blk];
        } else {
            data.vcap_type = type;
        }

        /* Skip other VCAP types */
        if (type != data.vcap_type) {
            continue;
        }

        /* Read each subword until a valid TG is found, then read whole entry */
        found = 0;
        cnt = 1;
        j = (int)props->props->sw_count;
        j--;
        while (j >= 0) {
            v = (u32)j;
            addr = (u * props->props->sw_count + v);

            if (fa_vcap_entry_cmd(vtss_state, &data, addr, FA_VCAP_TG_X1, FA_VCAP_CMD_READ,
                                  FA_VCAP_SEL_ENTRY) != VTSS_RC_OK ||
                data.tg == FA_VCAP_TG_NONE ||
                fa_vcap_entry_cmd(vtss_state, &data, addr, data.tg, FA_VCAP_CMD_READ,
                                  FA_VCAP_SEL_ALL) != VTSS_RC_OK) {
                j -= cnt;
                continue;
            }
            cnt = (int)fa_vcap_tg_count(data.tg);
            j -= cnt;
            found = 1;

            if (hits_only && data.counter == 0U) {
                continue;
            }

            /* Print entry */
            data.is_action = FALSE;
            pr("---------------------------------------------------------------\n");
            pr("%u-%u (rule %u): ", addr, addr + fa_vcap_tg_count(data.tg) - 1, rule_index);
            pr("\n---------------------------------------------------------------\n");
            pr("%s ", fa_vcap_tg_txt(data.tg));
            rule_index++;
            VTSS_RC(dbg(vtss_state, &data));
            pr("\n");

            /* Print action */
            data.is_action = TRUE;
            pr("%s ", fa_vcap_tg_txt(data.type));
            VTSS_RC(dbg(vtss_state, &data));
            pr("\n");

            if (info->clear) {
                data.counter = 0U;
                VTSS_RC(fa_vcap_entry_cmd(vtss_state, &data, addr, FA_VCAP_TG_X1, FA_VCAP_CMD_WRITE,
                                          FA_VCAP_SEL_COUNTER));
            }
        }
        if (found == 0 && !info->full) {
            break;
        }
    }
    pr("\n");
    return VTSS_RC_OK;
}

/* - CLM ----------------------------------------------------------- */

typedef struct {
    vtss_vcap_u8_t   range;
    vtss_vcap_u16_t  etype;
    vtss_vcap_bit_t  etype_len;
    vtss_vcap_bit_t  ip_snap;
    vtss_vcap_bit_t  ip4;
    vtss_vcap_bit_t  ip_mc;
    vtss_vcap_ip_t   sip;
    vtss_vcap_ip_t   dip;
    vtss_vcap_bit_t  fragment;
    vtss_vcap_bit_t  options;
    vtss_vcap_u8_t   dscp;
    vtss_vcap_bit_t  tcp_udp;
    vtss_vcap_bit_t  tcp;
    vtss_vcap_u16_t  sport;
    vtss_vcap_u128_t sipv6;
    vtss_vcap_u128_t dipv6;
} fa_clm_key_info_t;

static u32 fa_u8_to_u32(u8 *p)
{
    u32 u;

    u = p[0];
    u <<= 8U;
    u += p[1];
    u <<= 8U;
    u += p[2];
    u <<= 8U;
    u += p[3];
    return u;
}

static u16 fa_u8_to_u16(u8 *p)
{
    u16 u;

    u = p[0];
    u <<= 8U;
    u += p[1];
    return u;
}

static void fa_u32_to_u8(u8 *p, u32 value)
{
    u32 i;

    for (i = 0U; i < 4U; i++) {
        p[i] = (u8)(value >> (24U - i * 8U));
    }
}

static void fa_clm_range_update(vtss_vcap_vr_type_t type, u32 range, fa_clm_key_info_t *info)
{
    u8 mask;

    if (type != VTSS_VCAP_VR_TYPE_VALUE_MASK && range != VTSS_VCAP_RANGE_CHK_NONE) {
        /* Range checker has been allocated */
        mask = (1U << range);
        info->range.mask |= mask;
        if (type == VTSS_VCAP_VR_TYPE_RANGE_INCLUSIVE) {
            info->range.value |= mask;
        }
    }
}

static void fa_clm_l4port_update(vtss_vcap_vr_t    *vr,
                                 u32                range,
                                 vtss_vcap_u16_t   *val,
                                 fa_clm_key_info_t *info)
{
    u32  mask, value;
    BOOL l4_used = FALSE;

    if (vr->type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
        /* Value/mask */
        mask = vr->vr.v.mask;
        value = vr->vr.v.value;
        if (mask != 0U) {
            l4_used = TRUE;
            val->value[0] = (u8)((value >> 8U) & 0xffU);
            val->value[1] = (u8)(value & 0xffU);
            val->mask[0] = (u8)((mask >> 8U) & 0xffU);
            val->mask[1] = (u8)(mask & 0xffU);
        }
    } else if (range != VTSS_VCAP_RANGE_CHK_NONE) {
        /* Range */
        l4_used = TRUE;
        fa_clm_range_update(vr->type, range, info);
    } else {
        // Empty on purpose
    }
    if (l4_used && info->ip4 == VTSS_VCAP_BIT_1) {
        /* L4 used, ignore IPv4 fragments and options */
        info->fragment = VTSS_VCAP_BIT_0;
        info->options = VTSS_VCAP_BIT_0;
    }
}

static void fa_clm_tpid_set(fa_vcap_data_t *data, u32 offset, u32 len, vtss_is1_tag_t *tag)
{
    /* Match all frames by default */
    u32 value = 0U;
    u32 mask = 0U;

    if (tag->tagged == VTSS_VCAP_BIT_0) {
        /* Match untagged */
        mask = 0x7U;
    } else if (tag->tagged == VTSS_VCAP_BIT_1) {
        if (tag->s_tag == VTSS_VCAP_BIT_1) {
            /* Match S-tagged or S-custom (CUSTOM_1) tagged */
            value = 4U;
            mask = 0x6U;
        } else if (tag->s_tag == VTSS_VCAP_BIT_0) {
            /* Match C-tagged */
            value = 1U;
            mask = 0x7U;
        } else {
            /* Matching any C/S/S-custom tagged frames is not possible, so we
               match everything. Matching a specific VID may be done to avoid
               matching untagged and priority-tagged frames. */
        }
    } else {
        // Empty on purpose
    }
    fa_vcap_key_set(data, offset, len, value, mask);
}

static void fa_clm_qos_action_update(vtss_state_t             *vtss_state,
                                     fa_vcap_data_t           *data,
                                     vtss_qos_ingress_map_id_t map_id,
                                     BOOL                      inner_tag)
{
    u32 sel = 0U, idx = 0U, key = 0U;

#if defined(VTSS_FEATURE_QOS_INGRESS_MAP)
    if (map_id < VTSS_QOS_INGRESS_MAP_IDS) {
        u32 ix;
        if ((ix = vtss_state->qos.imap.id.entry[map_id].ix) < VTSS_QOS_INGRESS_MAP_ROWS) {
            sel = 1; /* QoS ingress map table lookup #0 */
            idx = ix;
            key = vtss_fa_imap_key2clm(vtss_state->qos.imap.ix[0].entry[idx].key, inner_tag);
        }
    }
#endif
#if defined(VTSS_ARCH_LAN932X)
    FA_ACT_SET(CLM, X1_MAP_LOOKUP_SEL, sel);
    FA_ACT_SET(CLM, X1_MAP_IDX, idx);
    FA_ACT_SET(CLM, X1_MAP_KEY, key);
#else
    if (data->tg == FA_VCAP_TG_QUARTER) {
        FA_ACT_SET(CLM, FULL_MAP_LOOKUP_SEL, sel);
        FA_ACT_SET(CLM, FULL_MAP_IDX, idx);
        FA_ACT_SET(CLM, FULL_MAP_KEY, key);
    } else {
        FA_ACT_SET(CLM, CLASSIFICATION_MAP_LOOKUP_SEL, sel);
        FA_ACT_SET(CLM, CLASSIFICATION_MAP_IDX, idx);
        FA_ACT_SET(CLM, CLASSIFICATION_MAP_KEY, key);
    }
#endif
}

static void fa_clm_action_update(vtss_state_t    *vtss_state,
                                 fa_vcap_data_t  *data,
                                 vtss_is1_data_t *is1)
{
    BOOL                      inner_tag = ((is1->flags & VTSS_IS1_FLAG_MAP_INNER) > 0U);
    vtss_qos_ingress_map_id_t map_id =
        ((is1->flags & VTSS_IS1_FLAG_MAP_ID) > 0U ? is1->map_id : VTSS_QOS_INGRESS_MAP_ID_NONE);

    fa_clm_qos_action_update(vtss_state, data, map_id, inner_tag);
}

static void fa_clm_port_sel_update(vtss_state_t   *vtss_state,
                                   fa_vcap_data_t *data,
                                   vtss_is1_key_t *key)
{
    VTSS_D("port_hit: %u, looped: %u,  masqueraded: %u", key->port_hit, key->looped,
           key->masqueraded);

    /* If no specific match type (port_hit - masqueraded - looped) is selected,
     * matching is done on port and masqueraded frames */
    /* If a specific match type (port_hit - masqueraded - looped) is selected,
     * matching is done on port or masqueraded or looped frames */
    u32 value = (key->port_hit ? 0U : key->looped ? 1U : 2U);
    u32 mask = (key->port_hit || key->masqueraded || key->looped ? 0x03U : 0x01U);

    if (data->tg == FA_VCAP_TG_FULL) {
        FA_KEY_SET(CLM, NORMAL_7TUPLE_IGR_PORT_MASK_SEL, value, mask);
    } else {
        FA_HKEY_SET(CLM, IGR_PORT_MASK_SEL, value, mask);
    }
}

static vtss_rc fa_clm_entry_add(vtss_state_t     *vtss_state,
                                vtss_vcap_type_t  type,
                                vtss_vcap_idx_t  *idx,
                                vtss_vcap_data_t *vcap_data,
                                u32               counter)
{
    vtss_rc                 rc = VTSS_RC_OK;
    fa_vcap_data_t          fa_data, *data = &fa_data;
    u32                     offs, mask, addr, port, oam, u, nxt_idx_ctrl;
    u32                     vid_sel = 0U, vid_val = 0U, gvid_sel = 0U, pag_mask = 0U, pag_val = 0U;
    u32                     x6_type = CLM_H_TYPE_NORMAL;
    u32                     x6_mask = fa_u32_mask(FA_HKL(CLM, TYPE));
    vtss_is1_data_t        *is1 = &vcap_data->u.is1;
    vtss_is1_key_t         *key = &is1->entry->key;
    vtss_is1_tag_t         *tag;
    vtss_is1_action_t      *action = &is1->entry->action;
    vtss_is1_frame_etype_t *etype = &key->frame.etype;
    vtss_is1_frame_llc_t   *llc = &key->frame.llc;
    vtss_is1_frame_snap_t  *snap = &key->frame.snap;
    vtss_is1_frame_ipv4_t  *ipv4 = &key->frame.ipv4;
    vtss_is1_frame_ipv6_t  *ipv6 = &key->frame.ipv6;
    vtss_vcap_u8_t         *proto = NULL, g_idx_sel;
    vtss_vcap_vid_t         g_idx = key->g_idx;
    vtss_vcap_vr_t         *dscp, *sport, *dport;
    fa_clm_key_info_t       info;
    BOOL                    sipv6_copy = FALSE, filter;
    vtss_vcap_bit_t         first;
    vtss_port_no_t          port_no;
    BOOL                    ip = FALSE;
    vtss_vcap_bit_t         y1731 = VTSS_VCAP_BIT_ANY;

    VTSS_MEMSET(data, 0, sizeof(*data));
    data->vcap_type = type;

    if (key->key_type == VTSS_VCAP_KEY_TYPE_MAC_IP_ADDR) {
        data->tg = FA_VCAP_TG_FULL;
        data->type = FA_VCAP_TG_QUARTER;
    } else if (key->key_type == VTSS_VCAP_KEY_TYPE_DOUBLE_TAG) {
#if defined(VTSS_ARCH_LAN932X)
        // Quarter entry
        data->tg = FA_VCAP_TG_QUARTER;
        data->type = FA_VCAP_TG_QUARTER;
#else
        // Sixth entry
        data->tg = FA_VCAP_TG_X2;
        data->type = FA_VCAP_TG_X2;
#endif
    } else {
        data->tg = FA_VCAP_TG_HALF;
        data->type = FA_VCAP_TG_QUARTER;
    }

    addr = fa_vcap_entry_addr(vtss_state, type, idx);
    VTSS_I("%s, row: %u, col: %u, addr: %u", vtss_vcap_type_txt(type), idx->row, idx->col, addr);

    /* Setup key fields */
    VTSS_MEMSET(&info, 0, sizeof(info));
    switch (key->type) {
    case VTSS_IS1_TYPE_ANY:
        if (key->key_type == VTSS_VCAP_KEY_TYPE_IP_ADDR) {
            x6_mask = 0U;
        }
        break;
    case VTSS_IS1_TYPE_ETYPE:
        info.etype_len = VTSS_VCAP_BIT_1;
        info.ip_snap = VTSS_VCAP_BIT_0;
        info.ip4 = VTSS_VCAP_BIT_0;
        info.etype = etype->etype;
        info.sip.value = fa_u8_to_u32(etype->data.value);
        info.sip.mask = fa_u8_to_u32(etype->data.mask);
        sipv6_copy = TRUE;
        if (etype->etype.value[0] == 0x89U && etype->etype.value[1] == 0x02U &&
            etype->etype.mask[0] == 0xffU && etype->etype.mask[1] == 0xffU) {
            /* Match OAM frame */
            y1731 = VTSS_VCAP_BIT_1;
            info.tcp_udp = VTSS_VCAP_BIT_1; /* This must be set to indicate Y.1731 frame */
            info.sport.value[1] = etype->mel.value;
            info.sport.mask[1] = etype->mel.mask;
        }
        break;
    case VTSS_IS1_TYPE_LLC:
        info.etype_len = VTSS_VCAP_BIT_0;
        info.ip_snap = VTSS_VCAP_BIT_0;
        info.ip4 = VTSS_VCAP_BIT_0;
        info.etype.value[0] = llc->data.value[0];
        info.etype.mask[0] = llc->data.mask[0];
        info.etype.value[1] = llc->data.value[1];
        info.etype.mask[1] = llc->data.mask[1];
        info.sip.value = fa_u8_to_u32(&llc->data.value[2]);
        info.sip.mask = fa_u8_to_u32(&llc->data.mask[2]);
        sipv6_copy = TRUE;
        break;
    case VTSS_IS1_TYPE_SNAP:
        info.etype_len = VTSS_VCAP_BIT_0;
        info.ip_snap = VTSS_VCAP_BIT_1;
        info.ip4 = VTSS_VCAP_BIT_0;
        info.etype.value[0] = snap->data.value[0];
        info.etype.mask[0] = snap->data.mask[0];
        info.etype.value[1] = snap->data.value[1];
        info.etype.mask[1] = snap->data.mask[1];
        info.sip.value = fa_u8_to_u32(&snap->data.value[2]);
        info.sip.mask = fa_u8_to_u32(&snap->data.mask[2]);
        sipv6_copy = TRUE;
        break;
    case VTSS_IS1_TYPE_IPV4:
    case VTSS_IS1_TYPE_IPV6:
        ip = TRUE;
        if (key->key_type == VTSS_VCAP_KEY_TYPE_IP_ADDR) {
            x6_type = CLM_H_TYPE_NORMAL_5TUPLE_IP4;
        }
        info.etype_len = VTSS_VCAP_BIT_1;
        info.ip_snap = VTSS_VCAP_BIT_1;
        if (key->type == VTSS_IS1_TYPE_IPV4) {
            info.ip4 = VTSS_VCAP_BIT_1;
            info.ip_mc = ipv4->ip_mc;
            info.fragment = ipv4->fragment;
            info.options = ipv4->options;
            proto = &ipv4->proto;
            dscp = &ipv4->dscp;
            info.sip = ipv4->sip;
            info.dip = ipv4->dip;
            fa_u32_to_u8(&info.sipv6.value[12], ipv4->sip.value);
            fa_u32_to_u8(&info.sipv6.mask[12], ipv4->sip.mask);
            fa_u32_to_u8(&info.dipv6.value[12], ipv4->dip.value);
            fa_u32_to_u8(&info.dipv6.mask[12], ipv4->dip.mask);
            sport = &ipv4->sport;
            dport = &ipv4->dport;
        } else {
            info.ip4 = VTSS_VCAP_BIT_0;
            info.ip_mc = ipv6->ip_mc;
            proto = &ipv6->proto;
            dscp = &ipv6->dscp;
            info.sip.value = fa_u8_to_u32(&ipv6->sip.value[12]);
            info.sip.mask = fa_u8_to_u32(&ipv6->sip.mask[12]);
            info.dip.value = fa_u8_to_u32(&ipv6->dip.value[12]);
            info.dip.mask = fa_u8_to_u32(&ipv6->dip.mask[12]);
            info.sipv6 = ipv6->sip;
            info.dipv6 = ipv6->dip;
            sport = &ipv6->sport;
            dport = &ipv6->dport;
        }
        if (dscp->type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
            info.dscp.value = (u8)dscp->vr.v.value;
            info.dscp.mask = (u8)dscp->vr.v.mask;
        }
        fa_clm_range_update(dscp->type, is1->dscp_range, &info);
        if (vtss_vcap_udp_tcp_rule(proto)) {
            /* UDP/TCP */
            info.tcp_udp = VTSS_VCAP_BIT_1;
            info.tcp = (proto->value == 6U ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
            fa_clm_l4port_update(dport, is1->dport_range, &info.etype, &info);
            fa_clm_l4port_update(sport, is1->sport_range, &info.sport, &info);
        } else if (proto->mask == 0xffU) {
            /* Not UDP/TCP */
            info.tcp_udp = VTSS_VCAP_BIT_0;
            info.etype.value[1] = proto->value;
            info.etype.mask[1] = proto->mask;
        } else {
            // Empty on purpose
        }
        break;
    case VTSS_IS1_TYPE_MPLS_MLL:
    case VTSS_IS1_TYPE_MPLS_MLBS: break;
    default:
        VTSS_E("illegal frame type");
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    if (sipv6_copy) {
        /* Copy ETYPE/LLC/SNAP data to IPv6 SIP field */
        fa_u32_to_u8(&info.sipv6.value[0], info.sip.value);
        fa_u32_to_u8(&info.sipv6.mask[0], info.sip.mask);
    }

    /* Lookup 0/1. Other values mean wildcard */
    first = (is1->lookup == 0U ? VTSS_VCAP_BIT_1
                               : (is1->lookup == 1U ? VTSS_VCAP_BIT_0 : VTSS_VCAP_BIT_ANY));

    if (g_idx.mask > 0U) {
        g_idx_sel.value = 1; /* Select G_IDX */
        g_idx_sel.mask = (u8)fa_u32_mask(CLM_KL_X1_G_IDX_SEL);
    } else {
        g_idx_sel.value = 0;
        g_idx_sel.mask = 0;
    }

    if (key->key_type == VTSS_VCAP_KEY_TYPE_DOUBLE_TAG) {
        /* TRI_VID */
        FA_QKEY_SET(CLM, TYPE, CLM_Q_TYPE_TRI_VID, fa_u32_mask(FA_QKL(CLM, TYPE)));
        FA_QBIT_SET(CLM, FIRST, first);
        if ((port_no = vtss_cmn_first_port_no_get(vtss_state, key->port_list)) !=
                VTSS_PORT_NO_NONE ||
            key->cpu_port) {
            /* Match ingress port */
            port = (key->cpu_port ? RT_CHIP_PORT_CPU : VTSS_CHIP_PORT(port_no));
            FA_QKEY_SET(CLM, IGR_PORT, port, fa_u32_mask(FA_QKL(CLM, IGR_PORT)));
        }
        FA_KEY_SET(CLM, TRI_VID_G_IDX_SEL, g_idx_sel.value, g_idx_sel.mask);
        FA_KEY_SET(CLM, TRI_VID_G_IDX, g_idx.value, g_idx.mask);

        /* Outer tag */
        tag = &key->tag;
        fa_clm_tpid_set(data, CLM_KO_TRI_VID_TPID0, CLM_KL_TRI_VID_TPID0, tag);
        fa_vcap_key_u3_set(data, CLM_KO_TRI_VID_PCP0, &tag->pcp);
        FA_BIT_SET(CLM, TRI_VID_DEI0, tag->dei);
        if (tag->vid.type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
            FA_KEY_SET(CLM, TRI_VID_VID0, tag->vid.vr.v.value, tag->vid.vr.v.mask);
        }
        fa_clm_range_update(tag->vid.type, is1->vid_range, &info);
        fa_vcap_key_u8_set(data, CLM_KO_TRI_VID_L4_RNG, &info.range);

        /* Inner tag */
        tag = &key->inner_tag;
        fa_clm_tpid_set(data, CLM_KO_TRI_VID_TPID1, CLM_KL_TRI_VID_TPID1, tag);
        fa_vcap_key_u3_set(data, CLM_KO_TRI_VID_PCP1, &tag->pcp);
        FA_BIT_SET(CLM, TRI_VID_DEI1, tag->dei);
        FA_KEY_SET(CLM, TRI_VID_VID1, tag->vid.vr.v.value, tag->vid.vr.v.mask);

        /* Y1731 entry with MEG level */
        FA_BIT_SET(CLM, TRI_VID_OAM_Y1731, y1731);
        FA_KEY_SET(CLM, TRI_VID_OAM_MEL_FLAGS, etype->mel.value, etype->mel.mask);
    } else if (key->key_type != VTSS_VCAP_KEY_TYPE_MAC_IP_ADDR) {
        /* Half key */
        FA_HKEY_SET(CLM, TYPE, x6_type, x6_mask);
        FA_HBIT_SET(CLM, FIRST, first);
        FA_HKEY_SET(CLM, G_IDX_SEL, g_idx_sel.value, g_idx_sel.mask);
        FA_HKEY_SET(CLM, G_IDX, g_idx.value, g_idx.mask);

        fa_clm_port_sel_update(vtss_state, data, key);
        for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
            if (!key->port_list[port_no]) {
                port = VTSS_CHIP_PORT(port_no);
                offs = FA_HKO(CLM, IGR_PORT_MASK_0);
                fa_vcap_key_bit_set(data, offs + port, VTSS_VCAP_BIT_0);
            }
        }
        // For LIGHT builds, the entry may be X6 if the port list is empty
        FA_HBIT_SET(CLM, L2_MC, key->mac.dmac_mc);
        FA_HBIT_SET(CLM, L2_BC, key->mac.dmac_bc);

        /* Outer tag */
        tag = &key->tag;
        fa_clm_tpid_set(data, FA_HKO(CLM, TPID0), FA_HKL(CLM, TPID0), tag);
        fa_vcap_key_u3_set(data, FA_HKO(CLM, PCP0), &tag->pcp);
        FA_HBIT_SET(CLM, DEI0, tag->dei);
        if (tag->vid.type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
            FA_HKEY_SET(CLM, VID0, tag->vid.vr.v.value, tag->vid.vr.v.mask);
        }
        fa_clm_range_update(tag->vid.type, is1->vid_range, &info);

        /* Inner tag */
        tag = &key->inner_tag;
        fa_clm_tpid_set(data, FA_HKO(CLM, TPID1), FA_HKL(CLM, TPID1), tag);
        fa_vcap_key_u3_set(data, FA_HKO(CLM, PCP1), &tag->pcp);
        FA_HBIT_SET(CLM, DEI1, tag->dei);
        FA_HKEY_SET(CLM, VID1, tag->vid.vr.v.value, tag->vid.vr.v.mask);

        if (x6_mask == 0U) {
            /* Match any frame */
        } else if (x6_type == (u32)CLM_H_TYPE_NORMAL) {
            /* Match source or destination addresses */
            FA_BIT_SET(CLM, NORMAL_DST_ENTRY, key->dmac_dip ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
            fa_vcap_key_u48_set(data, CLM_KO_NORMAL_L2_SMAC_0,
                                key->dmac_dip ? &key->mac.dmac : &key->mac.smac);
            FA_BIT_SET(CLM, NORMAL_IP_MC, info.ip_mc);
            FA_BIT_SET(CLM, NORMAL_ETYPE_LEN, info.etype_len);
            fa_vcap_key_u16_set(data, CLM_KO_NORMAL_ETYPE, &info.etype);
            FA_BIT_SET(CLM, NORMAL_IP_SNAP, info.ip_snap);
            FA_BIT_SET(CLM, NORMAL_IP4, info.ip4);
            FA_BIT_SET(CLM, NORMAL_L3_FRAGMENT_TYPE, info.fragment);
            FA_BIT_SET(CLM, NORMAL_L3_OPTIONS, info.options);
            FA_KEY_SET(CLM, NORMAL_L3_DSCP, info.dscp.value, info.dscp.mask);
            fa_vcap_key_ipv4_set(data, CLM_KO_NORMAL_L3_IP4_SIP,
                                 key->dmac_dip && ip ? &info.dip : &info.sip);
            FA_BIT_SET(CLM, NORMAL_TCP_UDP, info.tcp_udp);
            FA_BIT_SET(CLM, NORMAL_TCP, info.tcp);
            fa_vcap_key_u16_set(data, CLM_KO_NORMAL_L4_SPORT, &info.sport);
            fa_vcap_key_u8_set(data, CLM_KO_NORMAL_L4_RNG, &info.range);
        } else {
            FA_BIT_SET(CLM, NORMAL_5TUPLE_IP4_IP_MC, info.ip_mc);
            FA_BIT_SET(CLM, NORMAL_5TUPLE_IP4_IP4, info.ip4);
            FA_BIT_SET(CLM, NORMAL_5TUPLE_IP4_L3_FRAGMENT_TYPE, info.fragment);
            FA_BIT_SET(CLM, NORMAL_5TUPLE_IP4_L3_OPTIONS, info.options);
            FA_KEY_SET(CLM, NORMAL_5TUPLE_IP4_L3_DSCP, info.dscp.value, info.dscp.mask);
            fa_vcap_key_ipv4_set(data, CLM_KO_NORMAL_5TUPLE_IP4_L3_IP4_DIP, &info.dip);
            fa_vcap_key_ipv4_set(data, CLM_KO_NORMAL_5TUPLE_IP4_L3_IP4_SIP, &info.sip);
            fa_vcap_key_u8_set(data, CLM_KO_NORMAL_5TUPLE_IP4_L3_IP_PROTO, proto);
            FA_BIT_SET(CLM, NORMAL_5TUPLE_IP4_TCP_UDP, info.tcp_udp);
            FA_BIT_SET(CLM, NORMAL_5TUPLE_IP4_TCP, info.tcp);
            fa_vcap_key_u8_set(data, CLM_KO_NORMAL_5TUPLE_IP4_L4_RNG, &info.range);
        }
    } else {
        /* Full key */
        mask = fa_u32_mask(FA_FKL(CLM, TYPE));
        FA_FKEY_SET(CLM, TYPE, CLM_F_TYPE_NORMAL_7TUPLE, mask);
        FA_FBIT_SET(CLM, FIRST, first);
        FA_FKEY_SET(CLM, G_IDX_SEL, g_idx_sel.value, g_idx_sel.mask);
        FA_FKEY_SET(CLM, G_IDX, g_idx.value, g_idx.mask);
        fa_clm_port_sel_update(vtss_state, data, key);
        for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
            if (!key->port_list[port_no]) {
                port = VTSS_CHIP_PORT(port_no);
                offs = CLM_KO_NORMAL_7TUPLE_IGR_PORT_MASK_0;
                fa_vcap_key_bit_set(data, offs + port, VTSS_VCAP_BIT_0);
            }
        }
        FA_BIT_SET(CLM, NORMAL_7TUPLE_L2_MC, key->mac.dmac_mc);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_L2_BC, key->mac.dmac_bc);

        /* Outer tag */
        tag = &key->tag;
        fa_clm_tpid_set(data, CLM_KO_NORMAL_7TUPLE_TPID0, CLM_KL_NORMAL_7TUPLE_TPID0, tag);
        fa_vcap_key_u3_set(data, CLM_KO_NORMAL_7TUPLE_PCP0, &tag->pcp);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_DEI0, tag->dei);
        if (tag->vid.type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
            FA_KEY_SET(CLM, NORMAL_7TUPLE_VID0, tag->vid.vr.v.value, tag->vid.vr.v.mask);
        }
        fa_clm_range_update(tag->vid.type, is1->vid_range, &info);

        /* Inner tag */
        tag = &key->inner_tag;
        fa_clm_tpid_set(data, CLM_KO_NORMAL_7TUPLE_TPID1, CLM_KL_NORMAL_7TUPLE_TPID1, tag);
        fa_vcap_key_u3_set(data, CLM_KO_NORMAL_7TUPLE_PCP1, &tag->pcp);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_DEI1, tag->dei);
        FA_KEY_SET(CLM, NORMAL_7TUPLE_VID1, tag->vid.vr.v.value, tag->vid.vr.v.mask);

        /* Match source and destination addresses */
        fa_vcap_key_u48_set(data, CLM_KO_NORMAL_7TUPLE_L2_DMAC_0, &key->mac.dmac);
        fa_vcap_key_u48_set(data, CLM_KO_NORMAL_7TUPLE_L2_SMAC_0, &key->mac.smac);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_IP_MC, info.ip_mc);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_ETYPE_LEN, info.etype_len);
        fa_vcap_key_u16_set(data, CLM_KO_NORMAL_7TUPLE_ETYPE, &info.etype);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_IP_SNAP, info.ip_snap);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_IP4, info.ip4);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_L3_FRAGMENT_TYPE, info.fragment);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_L3_OPTIONS, info.options);
        FA_KEY_SET(CLM, NORMAL_7TUPLE_L3_DSCP, info.dscp.value, info.dscp.mask);
        fa_vcap_key_u128_set(data, CLM_KO_NORMAL_7TUPLE_L3_IP6_SIP_0, &info.sipv6);
        fa_vcap_key_u128_set(data, CLM_KO_NORMAL_7TUPLE_L3_IP6_DIP_0, &info.dipv6);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_TCP_UDP, info.tcp_udp);
        FA_BIT_SET(CLM, NORMAL_7TUPLE_TCP, info.tcp);
        fa_vcap_key_u16_set(data, CLM_KO_NORMAL_7TUPLE_L4_SPORT, &info.sport);
        fa_vcap_key_u8_set(data, CLM_KO_NORMAL_7TUPLE_L4_RNG, &info.range);
    }

    /* Setup action fields */
    if (action->vid != VTSS_VID_NULL) {
        vid_sel = 2U;
        vid_val = action->vid;
    }
    if (action->gvid == VTSS_VID_SECOND) {
        gvid_sel = 4U;
    } else if (action->gvid == VTSS_VID_THIRD) {
        gvid_sel = 5U;
    } else {
        // Empty on purpose
    }
    if (action->pag_enable) {
        pag_mask = fa_u32_mask(CLM_AL_CLASSIFICATION_PAG_OVERRIDE_MASK);
        pag_val = action->pag;
    }
    oam = (action->oam_detect == VTSS_OAM_DETECT_UNTAGGED        ? 2U
           : action->oam_detect == VTSS_OAM_DETECT_SINGLE_TAGGED ? 3U
           : action->oam_detect == VTSS_OAM_DETECT_DOUBLE_TAGGED ? 4U
           : action->oam_detect == VTSS_OAM_DETECT_TRIPLE_TAGGED ? 5U
                                                                 : 0U);
    if (action->gkey_mode == VTSS_VCL_GKEY_MODE_REPLACE) {
        nxt_idx_ctrl = 1U;
    } else if (action->gkey_mode == VTSS_VCL_GKEY_MODE_ADD) {
        nxt_idx_ctrl = 2U;
    } else {
        nxt_idx_ctrl = 0U;
    }

    filter = (action->port_action == VTSS_VCL_PORT_ACTION_FILTER);
    if (filter) {
        u = 1U; // AND_VLANMASK
    } else if (action->port_action == VTSS_VCL_PORT_ACTION_REDIR) {
        u = 3U; // REPLACE_ALL
    } else {
        u = 0U; // OR_DSTMASK
    }
#if defined(VTSS_ARCH_LAN932X)
    // Always use FULL action
    FA_ACT_SET(CLM, X1_TYPE, CLM_X1_TYPE_FULL);
    FA_ACT_ENA_SET(CLM, X1_DSCP, action->dscp_enable, action->dscp);
    FA_ACT_ENA_SET(CLM, X1_QOS, action->prio_enable, action->prio);
    FA_ACT_ENA_SET(CLM, X1_DP, action->dp_enable, action->dp);
    FA_ACT_ENA_SET(CLM, X1_DEI, action->dei_enable, action->dei);
    FA_ACT_ENA_SET(CLM, X1_PCP, action->pcp_enable, action->pcp);
    FA_ACT_ENA_SET(CLM, X1_COSID, action->cosid_enable, action->cosid);
    FA_ACT_SET(CLM, X1_GVID_ADD_REPLACE_SEL, gvid_sel);
    FA_ACT_SET(CLM, X1_XVID_ADD_REPLACE_SEL, vid_sel);
    FA_ACT_SET(CLM, X1_VID_VAL, vid_val);
    FA_ACT_SET(CLM, X1_VLAN_POP_CNT_ENA, action->pop_enable);
    FA_ACT_SET(CLM, X1_VLAN_POP_CNT, action->pop);
    FA_ACT_SET(CLM, X1_ISDX_ADD_REPLACE_SEL, action->isdx_enable);
    FA_ACT_SET(CLM, X1_ISDX_VAL, action->isdx_enable ? action->isdx : 0U);
    FA_ACT_SET(CLM, FULL_MASK_MODE, u);
    if (action->port_action != VTSS_VCL_PORT_ACTION_NONE) {
        is1->flags |= (filter ? 0U : VTSS_IS1_FLAG_REDIR);
        offs = CLM_AO_FULL_PORT_MASK_0;
        for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
            if (action->port_list[port_no]) {
                VTSS_PORT_BF_SET(is1->member, port_no, TRUE);
                if (filter || vtss_state->l2.tx_forward_aggr[port_no]) {
                    port = VTSS_CHIP_PORT(port_no);
                    fa_act_set(data, offs + port, 1U, 1U);
                }
            }
        }
    }
    FA_ACT_SET(CLM, FULL_RT_SEL, action->rt_sel);
    FA_ACT_SET(CLM, FULL_CPU_ENA, action->cpu ? 1 : 0);
    FA_ACT_SET(CLM, FULL_CPU_Q, action->cpu_queue);
    FA_ACT_SET(CLM, FULL_MIP_SEL, action->mip_enable ? 1 : 0);
    FA_ACT_SET(CLM, FULL_OAM_Y1731_SEL, oam);
    FA_ACT_SET(CLM, FULL_OAM_MRP_ENA, action->mrp_enable);
    FA_ACT_SET(CLM, FULL_PAG_OVERRIDE_MASK, pag_mask);
    FA_ACT_SET(CLM, FULL_PAG_VAL, pag_val);
    FA_ACT_SET(CLM, FULL_MATCH_ID, action->match_id);
    FA_ACT_SET(CLM, FULL_MATCH_ID_MASK, action->match_mask);
    FA_ACT_SET(CLM, FULL_PIPELINE_FORCE_ENA, action->pipe_enable);
    FA_ACT_SET(CLM, FULL_PIPELINE_ACT_SEL, action->pipe_sel);
    FA_ACT_SET(CLM, FULL_PIPELINE_PT, action->pipe_pt);
    FA_ACT_SET(CLM, FULL_NXT_KEY_TYPE, action->nxt_key_type);
    FA_ACT_SET(CLM, FULL_NXT_IDX_CTRL, nxt_idx_ctrl);
    FA_ACT_SET(CLM, FULL_NXT_IDX, action->gkey);
#else
    if (data->type == FA_VCAP_TG_X1) {
        /* X1 action: MLBS_REDUCED */
    } else if (data->type == FA_VCAP_TG_X2) {
        /* X2 action: CLASSIFICATION */
        FA_ACT_SET(CLM, X2_TYPE, CLM_X2_TYPE_CLASSIFICATION);
        FA_ACT_ENA_SET(CLM, CLASSIFICATION_DSCP, action->dscp_enable, action->dscp);
        FA_ACT_ENA_SET(CLM, CLASSIFICATION_COSID, action->cosid_enable, action->cosid);
        FA_ACT_ENA_SET(CLM, CLASSIFICATION_QOS, action->prio_enable, action->prio);
        FA_ACT_ENA_SET(CLM, CLASSIFICATION_DP, action->dp_enable, action->dp);
        FA_ACT_ENA_SET(CLM, CLASSIFICATION_DEI, action->dei_enable, action->dei);
        FA_ACT_ENA_SET(CLM, CLASSIFICATION_PCP, action->pcp_enable, action->pcp);
        FA_ACT_SET(CLM, CLASSIFICATION_GVID_ADD_REPLACE_SEL, gvid_sel);
        FA_ACT_SET(CLM, CLASSIFICATION_XVID_ADD_REPLACE_SEL, vid_sel);
        FA_ACT_SET(CLM, CLASSIFICATION_VID_VAL, vid_val);
        FA_ACT_SET(CLM, CLASSIFICATION_VLAN_POP_CNT_ENA, action->pop_enable);
        FA_ACT_SET(CLM, CLASSIFICATION_VLAN_POP_CNT, action->pop);
        FA_ACT_SET(CLM, CLASSIFICATION_ISDX_ADD_REPLACE_SEL, action->isdx_enable);
        FA_ACT_SET(CLM, CLASSIFICATION_ISDX_VAL, action->isdx_enable ? action->isdx : 0U);
        FA_ACT_SET(CLM, CLASSIFICATION_RT_SEL, action->rt_sel);
        FA_ACT_SET(CLM, CLASSIFICATION_FWD_DIS, filter);
        FA_ACT_SET(CLM, CLASSIFICATION_CPU_ENA, action->cpu ? 1 : 0);
        FA_ACT_SET(CLM, CLASSIFICATION_CPU_Q, action->cpu_queue);
        FA_ACT_SET(CLM, CLASSIFICATION_MIP_SEL, action->mip_enable ? 1 : 0);
        FA_ACT_SET(CLM, CLASSIFICATION_OAM_Y1731_SEL, oam);
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
        FA_ACT_SET(CLM, CLASSIFICATION_OAM_MRP_ENA, action->mrp_enable);
#endif
        FA_ACT_SET(CLM, CLASSIFICATION_PAG_OVERRIDE_MASK, pag_mask);
        FA_ACT_SET(CLM, CLASSIFICATION_PAG_VAL, pag_val);
        FA_ACT_SET(CLM, CLASSIFICATION_PIPELINE_FORCE_ENA, action->pipe_enable);
        FA_ACT_SET(CLM, CLASSIFICATION_PIPELINE_ACT_SEL, action->pipe_sel);
        FA_ACT_SET(CLM, CLASSIFICATION_PIPELINE_PT, action->pipe_pt);
        FA_ACT_SET(CLM, CLASSIFICATION_NXT_KEY_TYPE, action->nxt_key_type);
        FA_ACT_SET(CLM, CLASSIFICATION_NXT_IDX_CTRL, nxt_idx_ctrl);
        FA_ACT_SET(CLM, CLASSIFICATION_NXT_IDX, action->gkey);
    } else {
        /* X3 action: FULL */
        FA_ACT_ENA_SET(CLM, FULL_DSCP, action->dscp_enable, action->dscp);
        FA_ACT_ENA_SET(CLM, FULL_COSID, action->cosid_enable, action->cosid);
        FA_ACT_ENA_SET(CLM, FULL_QOS, action->prio_enable, action->prio);
        FA_ACT_ENA_SET(CLM, FULL_DP, action->dp_enable, action->dp);
        FA_ACT_ENA_SET(CLM, FULL_DEI, action->dei_enable, action->dei);
        FA_ACT_ENA_SET(CLM, FULL_PCP, action->pcp_enable, action->pcp);
        FA_ACT_SET(CLM, FULL_GVID_ADD_REPLACE_SEL, gvid_sel);
        FA_ACT_SET(CLM, FULL_XVID_ADD_REPLACE_SEL, vid_sel);
        FA_ACT_SET(CLM, FULL_VID_VAL, vid_val);
        FA_ACT_SET(CLM, FULL_VLAN_POP_CNT_ENA, action->pop_enable);
        FA_ACT_SET(CLM, FULL_VLAN_POP_CNT, action->pop);
        FA_ACT_SET(CLM, FULL_ISDX_ADD_REPLACE_SEL, action->isdx_enable);
        FA_ACT_SET(CLM, FULL_ISDX_VAL, action->isdx_enable ? action->isdx : 0U);
        FA_ACT_SET(CLM, FULL_MASK_MODE, u);
        if (action->port_action != VTSS_VCL_PORT_ACTION_NONE) {
            is1->flags |= (filter ? 0U : VTSS_IS1_FLAG_REDIR);
            offs = CLM_AO_FULL_PORT_MASK_0;
            for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
                if (action->port_list[port_no]) {
                    VTSS_PORT_BF_SET(is1->member, port_no, TRUE);
                    if (filter || vtss_state->l2.tx_forward_aggr[port_no]) {
                        port = VTSS_CHIP_PORT(port_no);
                        fa_act_set(data, offs + port, 1U, 1U);
                    }
                }
            }
        }
        FA_ACT_SET(CLM, FULL_RT_SEL, action->rt_sel);
        FA_ACT_SET(CLM, FULL_CPU_ENA, action->cpu ? 1 : 0);
        FA_ACT_SET(CLM, FULL_CPU_Q, action->cpu_queue);
        FA_ACT_SET(CLM, FULL_MIP_SEL, action->mip_enable ? 1 : 0);
        FA_ACT_SET(CLM, FULL_OAM_Y1731_SEL, oam);
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
        FA_ACT_SET(CLM, FULL_OAM_MRP_ENA, action->mrp_enable);
#endif
        FA_ACT_SET(CLM, FULL_PAG_OVERRIDE_MASK, pag_mask);
        FA_ACT_SET(CLM, FULL_PAG_VAL, pag_val);
        FA_ACT_SET(CLM, FULL_MATCH_ID, action->match_id);
        FA_ACT_SET(CLM, FULL_MATCH_ID_MASK, action->match_mask);
        FA_ACT_SET(CLM, FULL_PIPELINE_FORCE_ENA, action->pipe_enable);
        FA_ACT_SET(CLM, FULL_PIPELINE_ACT_SEL, action->pipe_sel);
        FA_ACT_SET(CLM, FULL_PIPELINE_PT, action->pipe_pt);
        FA_ACT_SET(CLM, FULL_NXT_KEY_TYPE, action->nxt_key_type);
        FA_ACT_SET(CLM, FULL_NXT_IDX_CTRL, nxt_idx_ctrl);
        FA_ACT_SET(CLM, FULL_NXT_IDX, action->gkey);

        /* TBD_MPLS */
        FA_ACT_SET(CLM, FULL_FWD_TYPE, action->mpls_fwd_type);
        FA_ACT_SET(CLM, FULL_MPLS_OAM_TYPE, action->mpls_oam_detect);
        FA_ACT_SET(CLM, FULL_MPLS_MEP_ENA, action->mpls_mep_enable);
        FA_ACT_SET(CLM, FULL_MPLS_MIP_ENA, action->mpls_mip_enable);
        FA_ACT_SET(CLM, FULL_MPLS_OAM_FLAVOR, action->mpls_oam_flavor_1);
        FA_ACT_SET(CLM, FULL_RSVD_LBL_VAL, action->mpls_rsvd_lbl);
        if (key->type == VTSS_IS1_TYPE_MPLS_MLL) {
            /* Special for MLL */
            FA_ACT_SET(CLM, FULL_NXT_KEY_TYPE, 2); // SGL_MLBS
            FA_ACT_SET(CLM, FULL_NXT_NORMALIZE, 1);
            FA_ACT_SET(CLM, FULL_NXT_NORM_W16_OFFSET, 0);
            FA_ACT_SET(CLM, FULL_NXT_TYPE_AFTER_OFFSET, 2); // MPLS, always
            FA_ACT_SET(CLM, FULL_TC_LABEL, 7);              // No update
            FA_ACT_SET(CLM, FULL_TTL_LABEL, 7);             // No update
        }
    }
#endif

    /* Update action fields based on ingress QoS mapping */
    fa_clm_action_update(vtss_state, data, is1);

    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE, FA_VCAP_SEL_ALL);
}

vtss_rc vtss_cil_vcap_clm_entry_update(struct vtss_state_s *vtss_state,
                                       vtss_vcap_type_t     type,
                                       vtss_vcap_idx_t     *idx,
                                       vtss_is1_data_t     *is1)
{
    fa_vcap_data_t fa_data, *data = &fa_data;
    u32            addr, port, offs;
    vtss_port_no_t port_no;
    BOOL           member;

    data->vcap_type = type;
    data->tg = fa_vcap_key_type(type, idx->key_size);
    addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, idx);
    VTSS_I("row: %u, col: %u, addr: %u, map_id: %u, flags: 0x%x", idx->row, idx->col, addr,
           is1->map_id, is1->flags);

    /* Read action */
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_ACTION));

    /* Update action fields based on ingress QoS mapping */
    fa_clm_action_update(vtss_state, data, is1);

    // Update port action based on forwarding ports
    if ((is1->flags & VTSS_IS1_FLAG_REDIR) > 0U) {
        offs = CLM_AO_FULL_PORT_MASK_0;
        for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
            port = VTSS_CHIP_PORT(port_no);
            member =
                (VTSS_PORT_BF_GET(is1->member, port_no) && vtss_state->l2.tx_forward_aggr[port_no]);
            fa_act_set(data, offs + port, 1U, member ? 1U : 0U);
        }
    }

    /* Write action */
    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                             FA_VCAP_SEL_ACTION);
}

/* - CLM-A --------------------------------------------------------- */

static vtss_rc fa_clm_a_entry_add(vtss_state_t     *vtss_state,
                                  vtss_vcap_idx_t  *idx,
                                  vtss_vcap_data_t *vcap_data,
                                  u32               counter)
{
    return fa_clm_entry_add(vtss_state, VTSS_VCAP_TYPE_CLM_A, idx, vcap_data, counter);
}

static vtss_rc fa_clm_a_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_CLM_A, idx);
}

static vtss_rc fa_clm_a_entry_move(vtss_state_t    *vtss_state,
                                   vtss_vcap_idx_t *idx,
                                   u32              count,
                                   BOOL             up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_CLM_A, idx, count, up);
}

static vtss_rc fa_clm_a_entry_get(vtss_state_t    *vtss_state,
                                  vtss_vcap_idx_t *idx,
                                  u32             *counter,
                                  BOOL             clear)
{
    return fa_vcap_entry_get(vtss_state, VTSS_VCAP_TYPE_CLM_A, idx, counter, clear);
}

/* - CLM-B --------------------------------------------------------- */

static vtss_rc fa_clm_b_entry_add(vtss_state_t     *vtss_state,
                                  vtss_vcap_idx_t  *idx,
                                  vtss_vcap_data_t *vcap_data,
                                  u32               counter)
{
    return fa_clm_entry_add(vtss_state, VTSS_VCAP_TYPE_CLM_B, idx, vcap_data, counter);
}

static vtss_rc fa_clm_b_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_CLM_B, idx);
}

static vtss_rc fa_clm_b_entry_move(vtss_state_t    *vtss_state,
                                   vtss_vcap_idx_t *idx,
                                   u32              count,
                                   BOOL             up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_CLM_B, idx, count, up);
}

static vtss_rc fa_clm_b_entry_get(vtss_state_t    *vtss_state,
                                  vtss_vcap_idx_t *idx,
                                  u32             *counter,
                                  BOOL             clear)
{
    return fa_vcap_entry_get(vtss_state, VTSS_VCAP_TYPE_CLM_B, idx, counter, clear);
}

/* - CLM-C --------------------------------------------------------- */

static vtss_rc fa_clm_c_entry_add(vtss_state_t     *vtss_state,
                                  vtss_vcap_idx_t  *idx,
                                  vtss_vcap_data_t *vcap_data,
                                  u32               counter)
{
    return fa_clm_entry_add(vtss_state, VTSS_VCAP_TYPE_CLM_C, idx, vcap_data, counter);
}

static vtss_rc fa_clm_c_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_CLM_C, idx);
}

static vtss_rc fa_clm_c_entry_move(vtss_state_t    *vtss_state,
                                   vtss_vcap_idx_t *idx,
                                   u32              count,
                                   BOOL             up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_CLM_C, idx, count, up);
}

static vtss_rc fa_clm_c_entry_get(vtss_state_t    *vtss_state,
                                  vtss_vcap_idx_t *idx,
                                  u32             *counter,
                                  BOOL             clear)
{
    return fa_vcap_entry_get(vtss_state, VTSS_VCAP_TYPE_CLM_C, idx, counter, clear);
}

#if !defined(VTSS_ARCH_LAN932X)
#if !VTSS_OPT_LIGHT
static const vtss_vcap_dbg_t fa_clm_dbg_act_x2[] = {
    FA_DBG_VCAP_ACT_ENA(CLM, "dscp", CLASSIFICATION_DSCP_ENA, CLASSIFICATION_DSCP_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "cosid", CLASSIFICATION_COSID_ENA, CLASSIFICATION_COSID_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "qos", CLASSIFICATION_QOS_ENA, CLASSIFICATION_QOS_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "dp", CLASSIFICATION_DP_ENA, CLASSIFICATION_DP_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "pcp", CLASSIFICATION_PCP_ENA, CLASSIFICATION_PCP_VAL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "dei", CLASSIFICATION_DEI_ENA, CLASSIFICATION_DEI_VAL),
    FA_DBG_VCAP_ACT(CLM, "map_sel", CLASSIFICATION_MAP_LOOKUP_SEL),
    FA_DBG_VCAP_ACT(CLM, "map_key", CLASSIFICATION_MAP_KEY),
    FA_DBG_VCAP_ACT(CLM, "map_idx", CLASSIFICATION_MAP_IDX),
    FA_DBG_VCAP_ACT(CLM, "gvid_sel", CLASSIFICATION_GVID_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "xvid_sel", CLASSIFICATION_XVID_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "vid_val", CLASSIFICATION_VID_VAL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "pop", CLASSIFICATION_VLAN_POP_CNT_ENA, CLASSIFICATION_VLAN_POP_CNT),
    FA_DBG_VCAP_ACT_ENA(CLM, "push", CLASSIFICATION_VLAN_PUSH_CNT_ENA, CLASSIFICATION_VLAN_PUSH_CNT),
    FA_DBG_VCAP_ACT(CLM, "tpid_sel", CLASSIFICATION_TPID_SEL),
    FA_DBG_VCAP_ACT(CLM, "was_tagged", CLASSIFICATION_VLAN_WAS_TAGGED),
    FA_DBG_VCAP_ACT(CLM, "isdx_sel", CLASSIFICATION_ISDX_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "isdx_val", CLASSIFICATION_ISDX_VAL),
    FA_DBG_VCAP_ACT(CLM, "tr_sel", CLASSIFICATION_RT_SEL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM,
                           "lpm_affix",
                           CLASSIFICATION_LPM_AFFIX_ENA,
                           CLASSIFICATION_LPM_AFFIX_VAL),
    FA_DBG_VCAP_ACT(CLM, "rleg_dmac_chk_dis", CLASSIFICATION_RLEG_DMAC_CHK_DIS),
    FA_DBG_VCAP_ACT(CLM, "ttl_decr_dis", CLASSIFICATION_TTL_DECR_DIS),
    FA_DBG_VCAP_ACT(CLM, "l3_mac_update_dis", CLASSIFICATION_L3_MAC_UPDATE_DIS),
    FA_DBG_VCAP_ACT_NL(CLM, "fwd_dis", CLASSIFICATION_FWD_DIS),
    FA_DBG_VCAP_ACT_ENA(CLM, "cpu_q", CLASSIFICATION_CPU_ENA, CLASSIFICATION_CPU_Q),
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
    FA_DBG_VCAP_ACT(CLM, "mrp_ena", CLASSIFICATION_OAM_MRP_ENA),
#endif
    FA_DBG_VCAP_ACT(CLM, "mip_sel", CLASSIFICATION_MIP_SEL),
    FA_DBG_VCAP_ACT(CLM, "oam_y1731_sel", CLASSIFICATION_OAM_Y1731_SEL),
    FA_DBG_VCAP_ACT(CLM, "oam_twamp_ena", CLASSIFICATION_OAM_TWAMP_ENA),
    FA_DBG_VCAP_ACT_NL(CLM, "oam_ip_pfd_ena", CLASSIFICATION_OAM_IP_BFD_ENA),
    FA_DBG_VCAP_ACT(CLM, "pag_override_mask", CLASSIFICATION_PAG_OVERRIDE_MASK),
    FA_DBG_VCAP_ACT(CLM, "pag_val", CLASSIFICATION_PAG_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM,
                        "s2_kel_sel",
                        CLASSIFICATION_S2_KEY_SEL_ENA,
                        CLASSIFICATION_S2_KEY_SEL_IDX),
    FA_DBG_VCAP_ACT_ENA(CLM, "inj_masq", CLASSIFICATION_INJ_MASQ_ENA, CLASSIFICATION_INJ_MASQ_PORT),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "lport", CLASSIFICATION_LPORT_ENA, CLASSIFICATION_INJ_MASQ_LPORT),
    FA_DBG_VCAP_ACT(CLM, "pl_force_ena", CLASSIFICATION_PIPELINE_FORCE_ENA),
    FA_DBG_VCAP_ACT(CLM, "pl_act_sel", CLASSIFICATION_PIPELINE_ACT_SEL),
    FA_DBG_VCAP_ACT(CLM, "pl_pt", CLASSIFICATION_PIPELINE_PT),
    FA_DBG_VCAP_ACT_NL(CLM, "nxt_key_type", CLASSIFICATION_NXT_KEY_TYPE),
    FA_DBG_VCAP_ACT(CLM, "nxt_norm_w16_offset", CLASSIFICATION_NXT_NORM_W16_OFFSET),
    FA_DBG_VCAP_ACT(CLM, "nxt_offset_from_type", CLASSIFICATION_NXT_OFFSET_FROM_TYPE),
    FA_DBG_VCAP_ACT_NL(CLM, "nxt_type_after_offset", CLASSIFICATION_NXT_TYPE_AFTER_OFFSET),
    FA_DBG_VCAP_ACT(CLM, "nxt_normalize", CLASSIFICATION_NXT_NORMALIZE),
    FA_DBG_VCAP_ACT(CLM, "nxt_idx_ctrl", CLASSIFICATION_NXT_IDX_CTRL),
    FA_DBG_VCAP_ACT(CLM, "nxt_idx", CLASSIFICATION_NXT_IDX),
};
#endif
#endif

static const vtss_vcap_dbg_t fa_clm_dbg_act_quarter[] = {
#if defined(VTSS_ARCH_LAN932X)
    FA_DBG_VCAP_ACT_ENA(CLM, "dscp", X1_DSCP_ENA, X1_DSCP_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "cosid", X1_COSID_ENA, X1_COSID_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "qos", X1_QOS_ENA, X1_QOS_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "dp", X1_DP_ENA, X1_DP_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "pcp", X1_PCP_ENA, X1_PCP_VAL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "dei", X1_DEI_ENA, X1_DEI_VAL),
    FA_DBG_VCAP_ACT(CLM, "map_sel", X1_MAP_LOOKUP_SEL),
    FA_DBG_VCAP_ACT(CLM, "map_key", X1_MAP_KEY),
    FA_DBG_VCAP_ACT(CLM, "map_idx", X1_MAP_IDX),
    FA_DBG_VCAP_ACT(CLM, "gvid_sel", X1_GVID_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "xvid_sel", X1_XVID_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "vid_val", X1_VID_VAL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "pop", X1_VLAN_POP_CNT_ENA, X1_VLAN_POP_CNT),
    FA_DBG_VCAP_ACT_ENA(CLM, "push", X1_VLAN_PUSH_CNT_ENA, X1_VLAN_PUSH_CNT),
    FA_DBG_VCAP_ACT(CLM, "tpid_sel", X1_TPID_SEL),
    FA_DBG_VCAP_ACT(CLM, "was_tagged", X1_VLAN_WAS_TAGGED),
    FA_DBG_VCAP_ACT(CLM, "isdx_sel", X1_ISDX_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "isdx_val", X1_ISDX_VAL),
#else
    FA_DBG_VCAP_ACT_ENA(CLM, "dscp", FULL_DSCP_ENA, FULL_DSCP_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "cosid", FULL_COSID_ENA, FULL_COSID_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "qos", FULL_QOS_ENA, FULL_QOS_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "dp", FULL_DP_ENA, FULL_DP_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "pcp", FULL_PCP_ENA, FULL_PCP_VAL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "dei", FULL_DEI_ENA, FULL_DEI_VAL),
    FA_DBG_VCAP_ACT(CLM, "map_sel", FULL_MAP_LOOKUP_SEL),
    FA_DBG_VCAP_ACT(CLM, "map_key", FULL_MAP_KEY),
    FA_DBG_VCAP_ACT(CLM, "map_idx", FULL_MAP_IDX),
    FA_DBG_VCAP_ACT(CLM, "gvid_sel", FULL_GVID_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "xvid_sel", FULL_XVID_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "vid_val", FULL_VID_VAL),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "pop", FULL_VLAN_POP_CNT_ENA, FULL_VLAN_POP_CNT),
    FA_DBG_VCAP_ACT_ENA(CLM, "push", FULL_VLAN_PUSH_CNT_ENA, FULL_VLAN_PUSH_CNT),
    FA_DBG_VCAP_ACT(CLM, "tpid_sel", FULL_TPID_SEL),
    FA_DBG_VCAP_ACT(CLM, "was_tagged", FULL_VLAN_WAS_TAGGED),
    FA_DBG_VCAP_ACT(CLM, "isdx_sel", FULL_ISDX_ADD_REPLACE_SEL),
    FA_DBG_VCAP_ACT(CLM, "isdx_val", FULL_ISDX_VAL),
#endif
    FA_DBG_VCAP_ACT_NL(CLM, "mask_mode", FULL_MASK_MODE),
    FA_DBG_VCAP_ACT_PM(CLM, "port_mask", FULL_PORT_MASK_0),
    FA_DBG_VCAP_ACT(CLM, "rt_sel", FULL_RT_SEL),
    FA_DBG_VCAP_ACT_ENA(CLM, "lpm_affix", FULL_LPM_AFFIX_ENA, FULL_LPM_AFFIX_VAL),
    FA_DBG_VCAP_ACT(CLM, "rleg_dmac_chk_dis", FULL_RLEG_DMAC_CHK_DIS),
    FA_DBG_VCAP_ACT(CLM, "ttl_decr_dis", FULL_TTL_DECR_DIS),
    FA_DBG_VCAP_ACT_NL(CLM, "l3_mac_update_dis", FULL_L3_MAC_UPDATE_DIS),
    FA_DBG_VCAP_ACT_ENA(CLM, "cpu_q", FULL_CPU_ENA, FULL_CPU_Q),
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
    FA_DBG_VCAP_ACT(CLM, "mrp_ena", FULL_OAM_MRP_ENA),
#endif
    FA_DBG_VCAP_ACT(CLM, "mip_sel", FULL_MIP_SEL),
    FA_DBG_VCAP_ACT(CLM, "oam_y1731_sel", FULL_OAM_Y1731_SEL),
    FA_DBG_VCAP_ACT(CLM, "oam_twamp_ena", FULL_OAM_TWAMP_ENA),
#if defined(CLM_AO_FULL_OAM_IP_BFD_ENA)
    FA_DBG_VCAP_ACT_NL(CLM, "oam_ip_pfd_ena", FULL_OAM_IP_BFD_ENA),
#endif
#if defined(CLM_AO_FULL_OAM_MRP_ENA)
    FA_DBG_VCAP_ACT_NL(CLM, "mrp_ena", FULL_OAM_MRP_ENA),
#endif
#if defined(CLM_AO_FULL_RSVD_LBL_VAL)
    FA_DBG_VCAP_ACT(CLM, "rsvd_lbl_val", FULL_RSVD_LBL_VAL),
    FA_DBG_VCAP_ACT(CLM, "tc_label", FULL_TC_LABEL),
    FA_DBG_VCAP_ACT(CLM, "num_vld_labels", FULL_NUM_VLD_LABELS),
    FA_DBG_VCAP_ACT(CLM, "fwd_type", FULL_FWD_TYPE),
    FA_DBG_VCAP_ACT_NL(CLM, "mpls_oam_type", FULL_MPLS_OAM_TYPE),
    FA_DBG_VCAP_ACT(CLM, "mpls_mep_ena", FULL_MPLS_MEP_ENA),
    FA_DBG_VCAP_ACT(CLM, "mpls_mip_ena", FULL_MPLS_MIP_ENA),
    FA_DBG_VCAP_ACT(CLM, "mpls_oam_flavor", FULL_MPLS_OAM_FLAVOR),
    FA_DBG_VCAP_ACT_NL(CLM, "mpls_ip_ctrl_ena", FULL_MPLS_IP_CTRL_ENA),
#endif
#if defined(CLM_AO_FULL_CTRL_PDU)
    FA_DBG_VCAP_ACT(CLM, "tc_label", FULL_CTRL_PDU),
#endif
    FA_DBG_VCAP_ACT(CLM, "custom_ace_ena", FULL_CUSTOM_ACE_ENA),
    FA_DBG_VCAP_ACT(CLM, "custom_ace_offset", FULL_CUSTOM_ACE_OFFSET),
    FA_DBG_VCAP_ACT(CLM, "pag_override_mask", FULL_PAG_OVERRIDE_MASK),
    FA_DBG_VCAP_ACT_NL(CLM, "pag_val", FULL_PAG_VAL),
    FA_DBG_VCAP_ACT_ENA(CLM, "s2_kel_sel", FULL_S2_KEY_SEL_ENA, FULL_S2_KEY_SEL_IDX),
    FA_DBG_VCAP_ACT_ENA(CLM, "inj_masq", FULL_INJ_MASQ_ENA, FULL_INJ_MASQ_PORT),
    FA_DBG_VCAP_ACT_ENA_NL(CLM, "lport", FULL_LPORT_ENA, FULL_INJ_MASQ_LPORT),
    FA_DBG_VCAP_ACT_BITS(CLM, "match_id", FULL_MATCH_ID),
    FA_DBG_VCAP_ACT_BITS_NL(CLM, "match_id_mask", FULL_MATCH_ID_MASK),
    FA_DBG_VCAP_ACT(CLM, "pl_force_ena", FULL_PIPELINE_FORCE_ENA),
    FA_DBG_VCAP_ACT(CLM, "pl_act_sel", FULL_PIPELINE_ACT_SEL),
    FA_DBG_VCAP_ACT(CLM, "pl_pt", FULL_PIPELINE_PT),
    FA_DBG_VCAP_ACT_NL(CLM, "nxt_key_type", FULL_NXT_KEY_TYPE),
    FA_DBG_VCAP_ACT(CLM, "nxt_norm_w16_offset", FULL_NXT_NORM_W16_OFFSET),
    FA_DBG_VCAP_ACT(CLM, "nxt_offset_from_type", FULL_NXT_OFFSET_FROM_TYPE),
    FA_DBG_VCAP_ACT_NL(CLM, "nxt_type_after_offset", FULL_NXT_TYPE_AFTER_OFFSET),
    FA_DBG_VCAP_ACT(CLM, "nxt_normalize", FULL_NXT_NORMALIZE),
    FA_DBG_VCAP_ACT(CLM, "nxt_idx_ctrl", FULL_NXT_IDX_CTRL),
    FA_DBG_VCAP_ACT(CLM, "nxt_idx", FULL_NXT_IDX),
};

#if !VTSS_OPT_LIGHT
static const vtss_vcap_dbg_t fa_clm_dbg_key_tri_vid[] = {
    FA_DBG_VCAP_QBITS(CLM, "igr_port", IGR_PORT),
    FA_DBG_VCAP_BITS(CLM, "g_idx_sel", TRI_VID_G_IDX_SEL),
    FA_DBG_VCAP_BITS_NL(CLM, "g_idx", TRI_VID_G_IDX),
    FA_DBG_VCAP_BITS(CLM, "tpid0", TRI_VID_TPID0),
    FA_DBG_VCAP_BITS(CLM, "pcp0", TRI_VID_PCP0),
    FA_DBG_VCAP_BITS(CLM, "dei0", TRI_VID_DEI0),
    FA_DBG_VCAP_BITS(CLM, "vid0", TRI_VID_VID0),
    FA_DBG_VCAP_BITS_NL(CLM, "vlan_tags", TRI_VID_VLAN_TAGS),
    FA_DBG_VCAP_BITS(CLM, "tpid1", TRI_VID_TPID1),
    FA_DBG_VCAP_BITS(CLM, "pcp1", TRI_VID_PCP1),
    FA_DBG_VCAP_BITS(CLM, "dei1", TRI_VID_DEI1),
    FA_DBG_VCAP_BITS_NL(CLM, "vid1", TRI_VID_VID1),
    FA_DBG_VCAP_BITS(CLM, "tpid2", TRI_VID_TPID2),
    FA_DBG_VCAP_BITS(CLM, "pcp2", TRI_VID_PCP2),
    FA_DBG_VCAP_BITS(CLM, "dei2", TRI_VID_DEI2),
    FA_DBG_VCAP_BITS_NL(CLM, "vid2", TRI_VID_VID2),
    FA_DBG_VCAP_BITS(CLM, "l4_rng", TRI_VID_L4_RNG),
    FA_DBG_VCAP_BITS(CLM, "oam_y1731", TRI_VID_OAM_Y1731),
    FA_DBG_VCAP_BITS_NL(CLM, "oam_mel_flags", TRI_VID_OAM_MEL_FLAGS),
};

static const vtss_vcap_dbg_t fa_clm_dbg_key_half[] = {
    FA_DBG_VCAP_HBITS(CLM, "first", FIRST),
    FA_DBG_VCAP_HBITS(CLM, "g_idx_sel", G_IDX_SEL),
    FA_DBG_VCAP_HBITS(CLM, "g_idx", G_IDX),
    FA_DBG_VCAP_HBITS_NL(CLM, "port_mask_sel", IGR_PORT_MASK_SEL),
    FA_DBG_VCAP_HBITS_PM(CLM, "port_mask", IGR_PORT_MASK_0),
    FA_DBG_VCAP_HBITS(CLM, "l2_mc", L2_MC),
    FA_DBG_VCAP_HBITS(CLM, "l2_bc", L2_BC),
    FA_DBG_VCAP_HBITS_NL(CLM, "vlan_tags", VLAN_TAGS),
    FA_DBG_VCAP_HBITS(CLM, "tpid0", TPID0),
    FA_DBG_VCAP_HBITS(CLM, "pcp0", PCP0),
    FA_DBG_VCAP_HBITS(CLM, "dei0", DEI0),
    FA_DBG_VCAP_HBITS_NL(CLM, "vid0", VID0),
    FA_DBG_VCAP_HBITS(CLM, "tpid1", TPID1),
    FA_DBG_VCAP_HBITS(CLM, "pcp1", PCP1),
    FA_DBG_VCAP_HBITS(CLM, "dei1", DEI1),
    FA_DBG_VCAP_HBITS_NL(CLM, "vid1", VID1),
    FA_DBG_VCAP_HBITS(CLM, "tpid2", TPID2),
    FA_DBG_VCAP_HBITS(CLM, "pcp2", PCP2),
    FA_DBG_VCAP_HBITS(CLM, "dei2", DEI2),
    FA_DBG_VCAP_HBITS_NL(CLM, "vid2", VID2),
};

static const vtss_vcap_dbg_t fa_clm_dbg_key_normal[] = {
    FA_DBG_VCAP_BITS(CLM, "dst_entry", NORMAL_DST_ENTRY),
    FA_DBG_VCAP_MAC(CLM, "l2_smac", NORMAL_L2_SMAC_0),
    FA_DBG_VCAP_BITS(CLM, "ip_mc", NORMAL_IP_MC),
    FA_DBG_VCAP_BITS(CLM, "etype_len", NORMAL_ETYPE_LEN),
    FA_DBG_VCAP_BITS(CLM, "etype", NORMAL_ETYPE),
    FA_DBG_VCAP_BITS(CLM, "ip_snap", NORMAL_IP_SNAP),
    FA_DBG_VCAP_BITS(CLM, "ip4", NORMAL_IP4),
    FA_DBG_VCAP_BITS_NL(CLM, "l3_fragment_type", NORMAL_L3_FRAGMENT_TYPE),
    FA_DBG_VCAP_BITS(CLM, "l3_frag_invld_l4_len", NORMAL_L3_FRAG_INVLD_L4_LEN),
    FA_DBG_VCAP_BITS(CLM, "l3_options", NORMAL_L3_OPTIONS),
    FA_DBG_VCAP_BITS_NL(CLM, "l3_dscp", NORMAL_L3_DSCP),
    FA_DBG_VCAP_BITS(CLM, "l3_ip4_sip", NORMAL_L3_IP4_SIP),
    FA_DBG_VCAP_BITS(CLM, "tcp_udp", NORMAL_TCP_UDP),
    FA_DBG_VCAP_BITS(CLM, "tcp", NORMAL_TCP),
    FA_DBG_VCAP_BITS(CLM, "l4_sport", NORMAL_L4_SPORT),
    FA_DBG_VCAP_BITS_NL(CLM, "l4_rng", NORMAL_L4_RNG),
};

static const vtss_vcap_dbg_t fa_clm_dbg_key_5tuple[] = {
    FA_DBG_VCAP_BITS(CLM, "ip_mc", NORMAL_5TUPLE_IP4_IP_MC),
    FA_DBG_VCAP_BITS(CLM, "ip4", NORMAL_5TUPLE_IP4_IP4),
    FA_DBG_VCAP_BITS(CLM, "l3_fragment_type", NORMAL_5TUPLE_IP4_L3_FRAGMENT_TYPE),
    FA_DBG_VCAP_BITS(CLM, "l3_frag_invld_l4_len", NORMAL_5TUPLE_IP4_L3_FRAG_INVLD_L4_LEN),
    FA_DBG_VCAP_BITS(CLM, "l3_options", NORMAL_5TUPLE_IP4_L3_OPTIONS),
    FA_DBG_VCAP_BITS_NL(CLM, "l3_dscp", NORMAL_5TUPLE_IP4_L3_DSCP),
    FA_DBG_VCAP_BITS(CLM, "l3_ip4_dip", NORMAL_5TUPLE_IP4_L3_IP4_DIP),
    FA_DBG_VCAP_BITS(CLM, "l3_ip4_sip", NORMAL_5TUPLE_IP4_L3_IP4_SIP),
    FA_DBG_VCAP_BITS(CLM, "l3_ip_proto", NORMAL_5TUPLE_IP4_L3_IP_PROTO),
    FA_DBG_VCAP_BITS(CLM, "tcp_udp", NORMAL_5TUPLE_IP4_TCP_UDP),
    FA_DBG_VCAP_BITS(CLM, "tcp", NORMAL_5TUPLE_IP4_TCP),
    FA_DBG_VCAP_BITS_NL(CLM, "l4_rng", NORMAL_5TUPLE_IP4_L4_RNG),
    FA_DBG_VCAP_BITS(CLM, "ip_payload", NORMAL_5TUPLE_IP4_IP_PAYLOAD_5TUPLE),
};
#endif

static const vtss_vcap_dbg_t fa_clm_dbg_key_7tuple[] = {
    FA_DBG_VCAP_FBITS(CLM, "first", FIRST),
    FA_DBG_VCAP_FBITS(CLM, "g_idx_sel", G_IDX_SEL),
    FA_DBG_VCAP_FBITS(CLM, "g_idx", G_IDX),
    FA_DBG_VCAP_BITS_NL(CLM, "port_mask_sel", NORMAL_7TUPLE_IGR_PORT_MASK_SEL),
    FA_DBG_VCAP_BITS_PM(CLM, "port_mask", NORMAL_7TUPLE_IGR_PORT_MASK_0),
    FA_DBG_VCAP_BITS(CLM, "l2_mc", NORMAL_7TUPLE_L2_MC),
    FA_DBG_VCAP_BITS(CLM, "l2_bc", NORMAL_7TUPLE_L2_BC),
    FA_DBG_VCAP_BITS_NL(CLM, "vlan_tags", NORMAL_7TUPLE_VLAN_TAGS),
    FA_DBG_VCAP_BITS(CLM, "tpid0", NORMAL_7TUPLE_TPID0),
    FA_DBG_VCAP_BITS(CLM, "pcp0", NORMAL_7TUPLE_PCP0),
    FA_DBG_VCAP_BITS(CLM, "dei0", NORMAL_7TUPLE_DEI0),
    FA_DBG_VCAP_BITS_NL(CLM, "vid0", NORMAL_7TUPLE_VID0),
    FA_DBG_VCAP_BITS(CLM, "tpid1", NORMAL_7TUPLE_TPID1),
    FA_DBG_VCAP_BITS(CLM, "pcp1", NORMAL_7TUPLE_PCP1),
    FA_DBG_VCAP_BITS(CLM, "dei1", NORMAL_7TUPLE_DEI1),
    FA_DBG_VCAP_BITS_NL(CLM, "vid1", NORMAL_7TUPLE_VID1),
    FA_DBG_VCAP_BITS(CLM, "tpid2", NORMAL_7TUPLE_TPID2),
    FA_DBG_VCAP_BITS(CLM, "pcp2", NORMAL_7TUPLE_PCP2),
    FA_DBG_VCAP_BITS(CLM, "dei2", NORMAL_7TUPLE_DEI2),
    FA_DBG_VCAP_BITS_NL(CLM, "vid2", NORMAL_7TUPLE_VID2),
    FA_DBG_VCAP_MAC(CLM, "l2_dmac", NORMAL_7TUPLE_L2_DMAC_0),
    FA_DBG_VCAP_MAC(CLM, "l2_smac", NORMAL_7TUPLE_L2_SMAC_0),
    FA_DBG_VCAP_BITS(CLM, "ip_mc", NORMAL_7TUPLE_IP_MC),
    FA_DBG_VCAP_BITS(CLM, "etype_len", NORMAL_7TUPLE_ETYPE_LEN),
    FA_DBG_VCAP_BITS(CLM, "etype", NORMAL_7TUPLE_ETYPE),
    FA_DBG_VCAP_BITS(CLM, "ip_snap", NORMAL_7TUPLE_IP_SNAP),
    FA_DBG_VCAP_BITS(CLM, "ip4", NORMAL_7TUPLE_IP4),
    FA_DBG_VCAP_BITS_NL(CLM, "l3_fragment_type", NORMAL_7TUPLE_L3_FRAGMENT_TYPE),
    FA_DBG_VCAP_BITS(CLM, "l3_frag_invld_l4_len", NORMAL_7TUPLE_L3_FRAG_INVLD_L4_LEN),
    FA_DBG_VCAP_BITS(CLM, "l3_options", NORMAL_7TUPLE_L3_OPTIONS),
    FA_DBG_VCAP_BITS_NL(CLM, "l3_dscp", NORMAL_7TUPLE_L3_DSCP),
    FA_DBG_VCAP_IPV6(CLM, "l3_ip6_dip", NORMAL_7TUPLE_L3_IP6_DIP_0),
    FA_DBG_VCAP_IPV6(CLM, "l3_ip6_sip", NORMAL_7TUPLE_L3_IP6_SIP_0),
    FA_DBG_VCAP_BITS(CLM, "tcp_udp", NORMAL_7TUPLE_TCP_UDP),
    FA_DBG_VCAP_BITS(CLM, "tcp", NORMAL_7TUPLE_TCP),
    FA_DBG_VCAP_BITS(CLM, "l4_sport", NORMAL_7TUPLE_L4_SPORT),
    FA_DBG_VCAP_BITS_NL(CLM, "l4_rng", NORMAL_7TUPLE_L4_RNG),
};

static vtss_rc fa_debug_clm(vtss_state_t *vtss_state, fa_vcap_data_t *data)
{
    vtss_rc     rc = VTSS_RC_OK;
    lmu_ss_t   *ss = data->ss;
    u32         type;
    i32         i;
    const char *str;

    if (data->is_action) {
        switch (data->type) {
        case FA_VCAP_TG_NONE:
            /* Default action is cleared after initialization */
            break;

#if !defined(VTSS_ARCH_LAN932X)
        case FA_VCAP_TG_X1: break;

        case FA_VCAP_TG_X2:
#if !VTSS_OPT_LIGHT
            type = fa_act_get(data, CLM_AO_X2_TYPE, CLM_AL_X2_TYPE);
            pr("type:%u (%s) ", type, type == CLM_X2_TYPE_MLBS ? "mlbs" : "classification");
            if (type == CLM_X2_TYPE_CLASSIFICATION) {
                FA_DBG_VCAP(fa_clm_dbg_act_x2);
            }
#endif // !VTSS_OPT_LIGHT
            break;
#endif

        case FA_VCAP_TG_QUARTER:
#if defined(VTSS_ARCH_LAN932X)
            type = fa_act_get(data, CLM_AO_X1_TYPE, CLM_AL_X1_TYPE);
            pr("type:%u (%s) ", type,
               type == CLM_X1_TYPE_CLASSIFICATION ? "classification"
               : type == CLM_X1_TYPE_FULL         ? "full"
                                                  : "?");
            if (type != CLM_X1_TYPE_FULL) {
                break;
            }
#endif
            FA_DBG_VCAP(fa_clm_dbg_act_quarter);
            break;

        default:
            VTSS_E("not X1/X2/X3");
            rc = VTSS_RC_ERROR;
            break;
        }
        if (rc == VTSS_RC_OK) {
            pr("\ncnt: %u", data->counter);
        }
        return rc;
    }

    switch (data->tg) {
    case FA_VCAP_TG_X1:
#if !defined(VTSS_ARCH_LAN932X)
        break;

    case FA_VCAP_TG_X2:
#endif
        FA_DEBUG_BITS(CLM, "type", X2_TYPE);
#if !VTSS_OPT_LIGHT
        type = FA_QENTRY_GET(CLM, TYPE);
        pr("(%s) ", type == CLM_Q_TYPE_TRI_VID ? "tri_vid" : "?");
        FA_DEBUG_QBITS(CLM, "first", FIRST);
        if (type == CLM_Q_TYPE_TRI_VID) {
            FA_DBG_VCAP(fa_clm_dbg_key_tri_vid);
        }
#endif // !VTSS_OPT_LIGHT
        break;

#if !defined(VTSS_ARCH_LAN932X)
    case FA_VCAP_TG_X3: break;
#endif

    case FA_VCAP_TG_HALF:
#if !VTSS_OPT_LIGHT
        FA_DEBUG_HBITS(CLM, "type", TYPE);
        type = FA_HENTRY_GET(CLM, TYPE);
        str = (type == CLM_H_TYPE_LL_FULL             ? "ll_full"
               : type == CLM_H_TYPE_NORMAL            ? "normal"
               : type == CLM_H_TYPE_NORMAL_5TUPLE_IP4 ? "5tuple_ip4"
                                                      : "custom_2");
        pr("(%s) ", str);
        if (type == CLM_H_TYPE_NORMAL) {
            FA_DBG_VCAP(fa_clm_dbg_key_half);
            FA_DBG_VCAP(fa_clm_dbg_key_normal);
        } else if (type == CLM_H_TYPE_NORMAL_5TUPLE_IP4) {
            FA_DBG_VCAP(fa_clm_dbg_key_half);
            FA_DBG_VCAP(fa_clm_dbg_key_5tuple);
        } else {
            pr("\n");
        }
#endif // !VTSS_OPT_LIGHT
        break;

    case FA_VCAP_TG_FULL:
        FA_DEBUG_FBITS(CLM, "type", TYPE);
        type = FA_FENTRY_GET(CLM, TYPE);
        i = (i32)type;
        str = (i == CLM_F_TYPE_NORMAL_7TUPLE ? "7tuple" : "custom_1");
        pr("(%s) ", str);
        if (i == CLM_F_TYPE_NORMAL_7TUPLE) {
            FA_DBG_VCAP(fa_clm_dbg_key_7tuple);
        }
        break;

    default:
        VTSS_E("not X1/X2/X3/X6/X12");
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}

static vtss_rc fa_debug_clm_all(vtss_state_t                  *vtss_state,
                                vtss_vcap_type_t               type,
                                lmu_ss_t                      *ss,
                                const vtss_debug_info_t *const info)
{
    vtss_port_no_t port_no;
    u32            port, i, j;
    lmu_fmt_buf_t  buf;

    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        if (!info->port_list[port_no]) {
            continue;
        }
        port = VTSS_CHIP_PORT(port_no);
        VTSS_FMT(buf, "Port %u (%u)", port, port_no);
        vtss_fa_debug_reg_header(ss, buf.s);
        for (i = 0U; i < 2U; i++) {
            j = ((type == VTSS_VCAP_TYPE_CLM_A ? 0U : type == VTSS_VCAP_TYPE_CLM_B ? 2U : 4U) + i);
            VTSS_FMT(buf, "ADV_CL_CFG_%u", port);
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_CL_ADV_CL_CFG(port, j)), j,
                                   buf.s);
        }
        pr("\n");
    }
    return fa_debug_vcap(vtss_state, type, ss, info, fa_debug_clm);
}

vtss_rc vtss_fa_debug_clm_a(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    return fa_debug_clm_all(vtss_state, VTSS_VCAP_TYPE_CLM_A, ss, info);
}

vtss_rc vtss_fa_debug_clm_b(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    return fa_debug_clm_all(vtss_state, VTSS_VCAP_TYPE_CLM_B, ss, info);
}

vtss_rc vtss_fa_debug_clm_c(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    return fa_debug_clm_all(vtss_state, VTSS_VCAP_TYPE_CLM_C, ss, info);
}

/* - LPM ----------------------------------------------------------- */

#if defined(VTSS_FEATURE_LPM)
static vtss_rc fa_lpm_entry_add(vtss_state_t     *vtss_state,
                                vtss_vcap_idx_t  *idx,
                                vtss_vcap_data_t *vcap_data,
                                u32               counter)
{
    vtss_rc               rc = VTSS_RC_OK;
    fa_vcap_data_t        fa_data, *data = &fa_data;
    vtss_lpm_entry_t     *entry = vcap_data->u.lpm.entry;
    vtss_lpm_key_t       *key = &entry->key;
    vtss_lpm_action_t    *action = &entry->action;
    vtss_lpm_arp_entry_t *arp_entry = &action->data.arp_entry;
    vtss_lpm_arp_ptr_t   *arp_ptr = &action->data.arp_ptr;
    vtss_vid_mac_t        vid_mac;
    u32                   addr, mach, macl;
    vtss_vcap_bit_t       dst;
#if defined(VTSS_ARCH_LAN932X)
    u32 mask = fa_u32_mask(LPM_KL_X1_TYPE);
#endif

    VTSS_MEMSET(data, 0, sizeof(*data));
    data->vcap_type = VTSS_VCAP_TYPE_LPM;
    addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, idx);
    VTSS_I("row: %u, col: %u, addr: %u", idx->row, idx->col, addr);

    /* Setup key fields */
    switch (key->type) {
    case VTSS_LPM_KEY_SGL_IP4:
        data->tg = FA_VCAP_TG_X1;
        dst = (key->data.sgl_ip4.dst_ena ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
#if defined(VTSS_ARCH_LAN932X)
        FA_KEY_SET(LPM, X1_TYPE, LPM_X1_TYPE_SGL_IP4, mask);
        FA_BIT_SET(LPM, X1_DST_FLAG, dst);
#else
        FA_BIT_SET(LPM, SGL_IP4_DST_FLAG, dst);
#endif
        fa_vcap_key_ipv4_set(data, LPM_KO_SGL_IP4_IP4_XIP, &key->data.sgl_ip4.xip);
        break;
    case VTSS_LPM_KEY_DBL_IP4:
#if defined(VTSS_ARCH_LAN932X)
        data->tg = FA_VCAP_TG_X1;
        FA_KEY_SET(LPM, X1_TYPE, LPM_X1_TYPE_DBL_IP4, mask);
#else
        data->tg = FA_VCAP_TG_X2;
        FA_BIT_SET(LPM, X2_TYPE, VTSS_VCAP_BIT_0);
#endif
        fa_vcap_key_ipv4_set(data, LPM_KO_DBL_IP4_IP4_SIP, &key->data.dbl_ip4.sip);
        fa_vcap_key_ipv4_set(data, LPM_KO_DBL_IP4_IP4_DIP, &key->data.dbl_ip4.dip);
        break;
    case VTSS_LPM_KEY_SGL_IP6:
        data->tg = FA_VCAP_TG_QUARTER;
        dst = (key->data.sgl_ip6.dst_ena ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
#if defined(VTSS_ARCH_LAN932X)
        FA_KEY_SET(LPM, X1_TYPE, LPM_X1_TYPE_SGL_IP6, mask);
        FA_BIT_SET(LPM, X1_DST_FLAG, dst);
#else
        FA_BIT_SET(LPM, SGL_IP6_DST_FLAG, dst);
#endif
        fa_vcap_key_u128_set(data, LPM_KO_SGL_IP6_IP6_XIP_0, &key->data.sgl_ip6.xip);
        break;
    case VTSS_LPM_KEY_DBL_IP6:
        data->tg = FA_VCAP_TG_HALF;
        fa_vcap_key_u128_set(data, LPM_KO_DBL_IP6_IP6_SIP_0, &key->data.dbl_ip6.sip);
        fa_vcap_key_u128_set(data, LPM_KO_DBL_IP6_IP6_DIP_0, &key->data.dbl_ip6.dip);
        break;
    default:
        VTSS_E("illegal key type");
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    /* Setup action fields */
    data->type = FA_VCAP_TG_X1;
    switch (action->type) {
    case LPM_X1_TYPE_ARP_PTR:
        FA_ACT_SET(LPM, ARP_PTR_ARP_PTR, arp_ptr->arp_ptr);
        FA_ACT_SET(LPM, ARP_PTR_ECMP_CNT, arp_ptr->ecmp_cnt);
        FA_ACT_SET(LPM, ARP_PTR_RGID, arp_ptr->rgid);
        break;
    case LPM_X1_TYPE_ARP_ENTRY:
        vid_mac.vid = 0;
        vid_mac.mac = arp_entry->mac;
        vtss_mach_macl_get(&vid_mac, &mach, &macl);
        FA_ACT_SET(LPM, ARP_ENTRY_MAC_MSB, mach);
        FA_ACT_SET(LPM, ARP_ENTRY_MAC_LSB, macl);
        FA_ACT_SET(LPM, ARP_ENTRY_ARP_VMID, arp_entry->vmid);
        FA_ACT_SET(LPM, ARP_ENTRY_ZERO_DMAC_CPU_QU, arp_entry->cpu_queue);
        FA_ACT_SET(LPM, ARP_ENTRY_SECUR_MATCH_MAC_ENA, arp_entry->secur_match_mac_ena);
        FA_ACT_SET(LPM, ARP_ENTRY_ARP_ENA, arp_entry->arp_ena);
        break;
    case LPM_X1_TYPE_L3MC_PTR: FA_ACT_SET(LPM, L3MC_PTR_L3MC_PTR, action->data.l3mc_idx); break;
    default:
        VTSS_E("illegal key type");
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);
    FA_ACT_SET(LPM, X1_TYPE, action->type);

    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE, FA_VCAP_SEL_ALL);
}

static vtss_rc fa_lpm_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_LPM, idx);
}

static vtss_rc fa_lpm_entry_move(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx, u32 count, BOOL up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_LPM, idx, count, up);
}

static vtss_rc fa_lpm_entry_get(vtss_state_t    *vtss_state,
                                vtss_vcap_idx_t *idx,
                                u32             *counter,
                                BOOL             clear)
{
    return fa_vcap_entry_get(vtss_state, VTSS_VCAP_TYPE_LPM, idx, counter, clear);
}

static const vtss_vcap_dbg_t fa_lpm_dbg_act_arp_ptr[] = {
    FA_DBG_VCAP_ACT(LPM, "arp_ptr", ARP_PTR_ARP_PTR),
    FA_DBG_VCAP_ACT(LPM, "remap_ena", ARP_PTR_ARP_PTR_REMAP_ENA),
    FA_DBG_VCAP_ACT(LPM, "ecmp_cnt", ARP_PTR_ECMP_CNT),
    FA_DBG_VCAP_ACT(LPM, "rgid", ARP_PTR_RGID),
};

static const vtss_vcap_dbg_t fa_lpm_dbg_act_arp_entry[] = {
    FA_DBG_VCAP_ACT_BITS(LPM, "mac_msb", ARP_ENTRY_MAC_MSB),
    FA_DBG_VCAP_ACT_BITS(LPM, "mac_lsb", ARP_ENTRY_MAC_LSB),
    FA_DBG_VCAP_ACT(LPM, "vmid", ARP_ENTRY_ARP_VMID),
    FA_DBG_VCAP_ACT(LPM, "cpu_queue", ARP_ENTRY_ZERO_DMAC_CPU_QU),
    FA_DBG_VCAP_ACT(LPM, "sip_rpf_ena", ARP_ENTRY_SIP_RPF_ENA),
    FA_DBG_VCAP_ACT(LPM, "secur_vmid_ena", ARP_ENTRY_SECUR_MATCH_VMID_ENA),
    FA_DBG_VCAP_ACT(LPM, "secur_mac_ena", ARP_ENTRY_SECUR_MATCH_MAC_ENA),
    FA_DBG_VCAP_ACT(LPM, "arp_ena", ARP_ENTRY_ARP_ENA),
    FA_DBG_VCAP_ACT(LPM, "encap_id", ARP_ENTRY_ENCAP_ID),
    FA_DBG_VCAP_ACT(LPM, "rsdx", ARP_ENTRY_RSDX),
};

static const vtss_vcap_dbg_t fa_lpm_dbg_key_sgl_ip4[] = {
#if defined(VTSS_ARCH_LAN932X)
    FA_DBG_VCAP_BITS(LPM, "dst_flag", X1_DST_FLAG),
    FA_DBG_VCAP_BITS(LPM, "affix", X1_AFFIX),
#else
    FA_DBG_VCAP_BITS(LPM, "dst_flag", SGL_IP4_DST_FLAG),
    FA_DBG_VCAP_BITS(LPM, "affix", SGL_IP4_AFFIX),
#endif
    FA_DBG_VCAP_BITS(LPM, "ip4_xip", SGL_IP4_IP4_XIP),
};

static const vtss_vcap_dbg_t fa_lpm_dbg_key_dbl_ip4[] = {
    FA_DBG_VCAP_BITS_NL(LPM, "affix", DBL_IP4_AFFIX),
    FA_DBG_VCAP_BITS(LPM, "ip4_sip", DBL_IP4_IP4_SIP),
    FA_DBG_VCAP_BITS(LPM, "ip4_dip", DBL_IP4_IP4_DIP),
};

static const vtss_vcap_dbg_t fa_lpm_dbg_key_sgl_ip6[] = {
#if defined(VTSS_ARCH_LAN932X)
    FA_DBG_VCAP_BITS(LPM, "dst_flag", X1_DST_FLAG),
    FA_DBG_VCAP_BITS_NL(LPM, "affix", X1_AFFIX),
#else
    FA_DBG_VCAP_BITS(LPM, "dst_flag", SGL_IP6_DST_FLAG),
    FA_DBG_VCAP_BITS_NL(LPM, "affix", SGL_IP6_AFFIX),
#endif
    FA_DBG_VCAP_IPV6(LPM, "ip6_xip", SGL_IP6_IP6_XIP_0),
};

static const vtss_vcap_dbg_t fa_lpm_dbg_key_dbl_ip6[] = {
    FA_DBG_VCAP_BITS_NL(LPM, "affix", DBL_IP6_AFFIX),
    FA_DBG_VCAP_IPV6(LPM, "ip6_sip", DBL_IP6_IP6_SIP_0),
    FA_DBG_VCAP_IPV6(LPM, "ip6_dip", DBL_IP6_IP6_DIP_0),
};

static vtss_rc fa_debug_lpm(vtss_state_t *vtss_state, fa_vcap_data_t *data)
{
    vtss_rc     rc = VTSS_RC_OK;
    lmu_ss_t   *ss = data->ss;
    u32         type;
    i32         i;
    const char *str;

    if (data->is_action) {
        /* Show action fields */
        type = fa_act_get(data, LPM_AO_X1_TYPE, LPM_AL_X1_TYPE);
        i = (i32)type;
        str = (i == LPM_X1_TYPE_ARP_PTR     ? "arp_ptr"
               : i == LPM_X1_TYPE_L3MC_PTR  ? "l3mc_ptr"
               : i == LPM_X1_TYPE_ARP_ENTRY ? "arp_entry"
                                            : "?");
        pr("type:%u (%s) ", type, str);

        switch (type) {
        case LPM_X1_TYPE_ARP_PTR:   FA_DBG_VCAP(fa_lpm_dbg_act_arp_ptr); break;
        case LPM_X1_TYPE_L3MC_PTR:  FA_DEBUG_ACT(LPM, "l3mc_ptr", L3MC_PTR_L3MC_PTR); break;
        case LPM_X1_TYPE_ARP_ENTRY: FA_DBG_VCAP(fa_lpm_dbg_act_arp_entry); break;
        default:
            VTSS_E("unknown action type");
            rc = VTSS_RC_ERROR;
            break;
        }
        if (rc == VTSS_RC_OK) {
            pr("\ncnt: %u", data->counter);
        }
        return rc;
    }

    /* Show key fields */
    switch (data->tg) {
#if !defined(VTSS_ARCH_LAN932X)
    case FA_VCAP_TG_X1: FA_DBG_VCAP(fa_lpm_dbg_key_sgl_ip4); break;
    case FA_VCAP_TG_X2:
        type = FA_ENTRY_GET(LPM, X2_TYPE);
        pr("type:%u (%s) ", type, type == LPM_X2_TYPE_DBL_IP4 ? "dbl_ip4" : "ip6pfx_id");
        i = (i32)type;
        if (i == LPM_X2_TYPE_DBL_IP4) {
            FA_DBG_VCAP(fa_lpm_dbg_key_dbl_ip4);
        } else {
            pr("\n");
        }
        break;
#endif
    case FA_VCAP_TG_QUARTER:
#if defined(VTSS_ARCH_LAN932X)
        type = FA_ENTRY_GET(LPM, X1_TYPE);
        pr("type:%u (%s) ", type,
           type == LPM_X1_TYPE_SGL_IP4   ? "sgl_ip4"
           : type == LPM_X1_TYPE_DBL_IP4 ? "dbl_ip4"
           : type == LPM_X1_TYPE_SGL_IP6 ? "sgl_ip6"
                                         : "?");
        i = (i32)type;
        if (i == LPM_X1_TYPE_SGL_IP4) {
            FA_DBG_VCAP(fa_lpm_dbg_key_sgl_ip4);
        } else if (i == LPM_X1_TYPE_DBL_IP4) {
            FA_DBG_VCAP(fa_lpm_dbg_key_dbl_ip4);
        } else if (i == LPM_X1_TYPE_SGL_IP6) {
            FA_DBG_VCAP(fa_lpm_dbg_key_sgl_ip6);
        } else {
            // Empty on purpose
        }
#else
        FA_DBG_VCAP(fa_lpm_dbg_key_sgl_ip6);
#endif
        break;
    case FA_VCAP_TG_HALF: FA_DBG_VCAP(fa_lpm_dbg_key_dbl_ip6); break;
    default:
        VTSS_E("not X1/X2/X3/X6");
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}

vtss_rc vtss_fa_debug_lpm(vtss_state_t                  *vtss_state,
                          lmu_ss_t                      *ss,
                          const vtss_debug_info_t *const info)
{
    return fa_debug_vcap(vtss_state, VTSS_VCAP_TYPE_LPM, ss, info, fa_debug_lpm);
}
#endif // VTSS_FEATURE_LPM

/* - IS2 ----------------------------------------------------------- */

/* Indices reserved for controlling RLEG statistics */
#define FA_RLEG_STAT_IRACL 0U
#define FA_RLEG_STAT_ERACL 1U

#if defined(VTSS_FEATURE_IS2)
static vtss_rc fa_is2_cnt_get(vtss_state_t    *vtss_state,
                              vtss_vcap_type_t type,
                              u32              cnt_id,
                              u32             *counter)
{
    if (type == VTSS_VCAP_TYPE_IS2) {
        REG_RD(VTSS_ANA_ACL_CNT_A(cnt_id), counter);
    } else {
        REG_RD(VTSS_ANA_ACL_CNT_B(cnt_id), counter);
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_is2_cnt_set(vtss_state_t    *vtss_state,
                              vtss_vcap_type_t type,
                              u32              cnt_id,
                              u32              counter)
{
    if (type == VTSS_VCAP_TYPE_IS2) {
        REG_WR(VTSS_ANA_ACL_CNT_A(cnt_id), counter);
    } else {
        REG_WR(VTSS_ANA_ACL_CNT_B(cnt_id), counter);
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_is2_action_set(vtss_state_t       *vtss_state,
                                 fa_vcap_data_t     *data,
                                 vtss_hacl_action_t *action,
                                 u32                 cnt_id,
                                 u32                 counter)
{
    vtss_acl_port_action_t      act = action->port_action;
    vtss_acl_ptp_action_conf_t *ptp = &action->ptp;
    vtss_port_no_t              port_no;
    u32                         discard = 0U, port, offs, ptp_cmd, ptp_add, ptp_opt, rew_sel = 0U;
    u32            sip_idx = 0U, rt_mode, mach, macl, dmac_offset_ena = 0U, log_msg_int;
    u16            match_id, match_mask;
    u8             u;
    vtss_vid_mac_t vid_mac;
    BOOL           redir = (act == VTSS_ACL_PORT_ACTION_REDIR || act == VTSS_ACL_PORT_ACTION_ADD);

    data->type = FA_VCAP_TG_QUARTER;
    // CPU copy/redirect (e.g. service policing/stats still applied)
    FA_ACT_SET(IS2, BASE_TYPE_IS_INNER_ACL, action->cpu && redir);
    /* Unused: BASE_TYPE_PIPELINE_FORCE_ENA */
    /* Unused: BASE_TYPE_PIPELINE_PT */
    FA_ACT_SET(IS2, BASE_TYPE_HIT_ME_ONCE, action->cpu_once);
    /* Unused: BASE_TYPE_INTR_ENA */
    FA_ACT_SET(IS2, BASE_TYPE_CPU_COPY_ENA, action->cpu);
    FA_ACT_SET(IS2, BASE_TYPE_CPU_QU_NUM, action->cpu_queue);
    if (act != VTSS_ACL_PORT_ACTION_NONE) {
        /* Port filter or redirect */
        discard = 1U;
        for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
            if (action->port_list[port_no]) {
                discard = 0U;
                port = VTSS_CHIP_PORT(port_no);
                if (!redir || vtss_state->l2.tx_forward_aggr[port_no]) {
                    offs = IS2_AO_BASE_TYPE_PORT_MASK_0;
                    fa_act_set(data, offs + port, 1U, 1U);
                }
            }
        }
    }
    if ((u8)act == VTSS_ACL_PORT_ACTION_PGID) {
        u = 2U; // REPLACE_PGID
    } else if (act == VTSS_ACL_PORT_ACTION_ADD) {
        u = 0U; // OR_DSTMASK
    } else if (act == VTSS_ACL_PORT_ACTION_REDIR || discard > 0U) {
        u = 3U; // REPLACE_ALL
    } else if (act == VTSS_ACL_PORT_ACTION_FILTER) {
        u = 1U; // AND_VLANMASK
    } else {
        u = 0U; // OR_DSTMASK
    }
    FA_ACT_SET(IS2, BASE_TYPE_MASK_MODE, u);
    /* If forwarding disabled, avoid CPU copy and signal ACL drop */
    FA_ACT_SET(IS2, BASE_TYPE_CPU_DIS, discard > 0U || action->cpu_disable ? 1 : 0);
    FA_ACT_SET(IS2, BASE_TYPE_LRN_DIS, 0);
    FA_ACT_SET(IS2, BASE_TYPE_RT_DIS, discard);
    FA_ACT_SET(IS2, BASE_TYPE_POLICE_ENA, action->police);
    FA_ACT_SET(IS2, BASE_TYPE_POLICE_IDX, action->police ? action->policer_no : 0U);
    /* Unused: BASE_TYPE_IGNORE_PIPELINE_CTRL */
    /* Unused: BASE_TYPE_DLB_OFFSET */
    /* Unused: BASE_TYPE_RSDX_ENA */
    /* Unused: BASE_TYPE_RSDX_VAL */
    FA_ACT_SET(IS2, BASE_TYPE_MIRROR_PROBE, action->mirror ? (FA_MIRROR_PROBE_RX + 1U) : 0U);

    /* PTP actions */
    ptp_cmd = 1U; /* ONE-STEP by default */
    ptp_add = 0U; /* No add to CF field by default */
    ptp_opt = 0U; /* No option bit by default */
    switch (action->ptp_action) {
    case VTSS_ACL_PTP_ACTION_ONE_STEP: break;
    case VTSS_ACL_PTP_ACTION_ONE_STEP_ADD_DELAY:
        ptp_add = 1U; /* Egress delay */
        break;
    case VTSS_ACL_PTP_ACTION_ONE_STEP_SUB_DELAY_1:
        ptp_add = 2U; /* Ingress delay 1 */
        break;
    case VTSS_ACL_PTP_ACTION_ONE_STEP_SUB_DELAY_2:
        ptp_add = 3U; /* Ingress delay 2 */
        break;
    case VTSS_ACL_PTP_ACTION_TWO_STEP:
        ptp_cmd = 0U; /* TWO-STEP */
        ptp_opt = 1U;
        break;
    default: ptp_cmd = 0U;
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
        if (ptp->rb_fwd.enable) {
            // Activate PTP rewriter with configured egress delay only
            ptp_add = 1U;
        }
#endif
        break;
    }
    switch (action->ptp.response) {
    case VTSS_ACL_PTP_RSP_DLY_REQ_RSP_TS_UPD:
    case VTSS_ACL_PTP_RSP_DLY_REQ_RSP_NO_TS:
        ptp_cmd = 2U; /* Delay request responce */
        ptp_opt = 1U;
        break;
    default:
        // Empty on purpose
        break;
    }
    FA_ACT_SET(IS2, BASE_TYPE_REW_CMD,
               ((ptp_cmd << 0U) + (ptp_opt << 2U) + (ptp_add << 3U) +
                ((ptp->set_smac_to_port_mac ? 1U : 0U) << 5U) + (ptp->dom_sel << 6U)));

#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
    u = ((ptp->rb_fwd.srcid ? 2U : 0U) + (ptp->rb_fwd.reqid ? 1U : 0U));
    FA_ACT_SET(IS2, BASE_TYPE_RB_FWD_SEL, u);
    FA_ACT_SET(IS2, BASE_TYPE_RB_TC0_ENA, 0);
    FA_ACT_SET(IS2, BASE_TYPE_RB_PTP_ENA, ptp->rb_fwd.enable);
#endif

    /* Unused: BASE_TYPE_TTL_UPDATE_ENA */
    /* Unused: BASE_TYPE_SAM_SEQ_ENA */
    if (action->ptp.response != VTSS_ACL_PTP_RSP_NONE) {
        FA_ACT_SET(IS2, BASE_TYPE_TCP_UDP_ENA, 1);
        FA_ACT_SET(IS2, BASE_TYPE_TCP_UDP_DPORT, ptp->dport);
        FA_ACT_SET(IS2, BASE_TYPE_TCP_UDP_SPORT, ptp->sport);
        log_msg_int = (u32)ptp->log_message_interval;
        log_msg_int &= 0x7U;
        if (ptp->log_message_interval < 0) {
            log_msg_int |= 0x8U;
        }
        FA_ACT_SET(IS2, BASE_TYPE_LOG_MSG_INTERVAL, log_msg_int);
    }

    // Match ID/mask, including legacy flags
    u = (action->ifh_flag ? FA_IFH_CL_RSLT_ACL_FLAG : 0U);
    if (!action->acl_hit_disable) {
        u |= FA_IFH_CL_RSLT_ACL_HIT;
    }
    match_id = u;
    match_mask = match_id;
    match_id |= action->match_id;
    match_mask |= action->match_mask;
    FA_ACT_SET(IS2, BASE_TYPE_MATCH_ID, match_id);
    FA_ACT_SET(IS2, BASE_TYPE_MATCH_ID_MASK, match_mask);
    FA_ACT_SET(IS2, BASE_TYPE_CNT_ID, cnt_id);
    FA_ACT_SET(IS2, BASE_TYPE_SWAP_MAC_ENA, 0);

    /* MAC address update */
    rt_mode = (1U << 3U); /* Swapping mode by default */
    switch (action->addr.update) {
    case VTSS_ACL_ADDR_UPDATE_MAC_SWAP: rt_mode += 2U; break;
    case VTSS_ACL_ADDR_UPDATE_MAC_IP_SWAP_UC:
        rt_mode += 5U;
        sip_idx = action->addr.sip_idx;
        break;
    case VTSS_ACL_ADDR_UPDATE_DMAC_REPLACE:     break;
    case VTSS_ACL_ADDR_UPDATE_DMAC_REPLACE_MSB: dmac_offset_ena = 1U; break;
    case VTSS_ACL_ADDR_UPDATE_IGR_MAC_SWAP:
#if defined(VTSS_ARCH_SPARX5)
        rt_mode = 0U;
#else
        rew_sel = 1U;
#endif
        break;
    case VTSS_ACL_ADDR_UPDATE_IGR_DMAC_SMAC_INCR:
#if defined(VTSS_ARCH_SPARX5)
        rt_mode = 0U;
#else
        rew_sel = 2U;
#endif
        break;
    case VTSS_ACL_ADDR_UPDATE_IGR_DMAC_INCR_SMAC_REPLACE:
#if defined(VTSS_ARCH_SPARX5)
        rt_mode = 0U;
#else
        rew_sel = 3U;
#endif
        break;
    default:
        rt_mode = 0U; /* Routing mode */
        break;
    }
#if !defined(VTSS_ARCH_SPARX5)
    FA_ACT_SET(IS2, BASE_TYPE_MAC_REW_SEL, rew_sel);
#endif
    FA_ACT_SET(IS2, BASE_TYPE_ACL_RT_MODE, rew_sel > 0U ? 0U : rt_mode);

    vid_mac.vid = 0;
    vid_mac.mac = action->addr.mac;
    vtss_mach_macl_get(&vid_mac, &mach, &macl);
    FA_ACT_SET(IS2, BASE_TYPE_ACL_MAC_0, macl);
    FA_ACT_SET(IS2, BASE_TYPE_ACL_MAC_1, mach);
    FA_ACT_SET(IS2, BASE_TYPE_DMAC_OFFSET_ENA, dmac_offset_ena);
    FA_ACT_SET(IS2, BASE_TYPE_PTP_MASTER_SEL, ptp->dom_sel);
    FA_ACT_SET(IS2, BASE_TYPE_SIP_IDX, sip_idx);
    /* Unused: BASE_TYPE_RLEG_STAT_IDX */
    /* Unused:  BASE_TYPE_IGR_ACL_ENA */
    /* Unused:  BASE_TYPE_EGR_ACL_ENA */

    /* Write ACE counter only */
    return (cnt_id < FA_ACE_CNT_ID_BASE
                ? VTSS_RC_OK
                : fa_is2_cnt_set(vtss_state, data->vcap_type, cnt_id, counter));
}

static void fa_action_old2new(const vtss_acl_action_t *old, vtss_hacl_action_t *new)
{
    vtss_port_no_t port_no;

    new->port_action = old->port_action;
    for (port_no = 0U; port_no < VTSS_PORTS; port_no++) {
        new->port_list[port_no] = old->port_list[port_no];
    }
    new->cpu = old->cpu;
    new->cpu_once = old->cpu_once;
    new->cpu_disable = old->cpu_disable;
    new->cpu_queue = old->cpu_queue;
    new->police = old->police;
    new->policer_no = old->policer_no;
    new->mirror = old->mirror;
    new->ptp_action = old->ptp_action;
    new->ptp = old->ptp;
    new->addr = old->addr;
    if (old->mac_swap) {
        new->addr.update = VTSS_ACL_ADDR_UPDATE_MAC_SWAP;
    }
    new->ifh_flag = old->ifh_flag;
    new->acl_hit_disable = old->acl_hit_disable;
    new->match_id = old->match_id;
    new->match_mask = old->match_mask;
}

static void fa_ace_key_bit_set(fa_vcap_data_t *data, u32 offset, vtss_ace_bit_t fld)
{
    fa_vcap_key_set(data, offset, 1U, fld == VTSS_ACE_BIT_1 ? 1U : 0U,
                    fld == VTSS_ACE_BIT_ANY ? 0U : 1U);
}

static void fa_ace_key_bit_inv_set(fa_vcap_data_t *data, u32 offset, vtss_ace_bit_t fld)
{
    fa_vcap_key_set(data, offset, 1U, fld == VTSS_ACE_BIT_0 ? 1U : 0U,
                    fld == VTSS_ACE_BIT_ANY ? 0U : 1U);
}

static void fa_is2_ptp_key_set(fa_vcap_data_t *data, u32 offset, vtss_ace_u32_t *ptp)
{
    u8 i, j, val[8], msk[8];

    for (i = 0U; i < 8U; i++) {
        j = (i < 2U ? i : /* PTP byte 0-1 */
                 i == 4U ? 2U
                         : /* PTP byte 4 */
                 i == 6U ? 3U
                         : /* PTP byte 6 */
                 8U);      /* Wildcard */
        val[i] = (j < 4U ? ptp->value[j] : 0U);
        msk[i] = (j < 4U ? ptp->mask[j] : 0U);
    }
    fa_vcap_key_bytes_set(data, offset, val, msk, 8U);
}

typedef struct {
    vtss_vcap_vid_t dport;
    vtss_vcap_bit_t etype_len;
    vtss_vcap_bit_t ip_snap;
    vtss_vcap_bit_t ip4;
} fa_is2_key_info_t;

static vtss_rc fa_is2_entry_add(vtss_state_t     *vtss_state,
                                vtss_vcap_type_t  vcap_type,
                                vtss_vcap_idx_t  *idx,
                                vtss_vcap_data_t *vcap_data,
                                u32               counter)
{
    vtss_rc                  rc = VTSS_RC_OK;
    fa_vcap_data_t           fa_data, *data = &fa_data;
    vtss_is2_data_t         *is2 = &vcap_data->u.is2;
    vtss_is2_entry_t        *entry = is2->entry;
    vtss_hace_t             *ace = &entry->ace;
    vtss_hace_key_t         *key = &ace->key;
    vtss_hace_frame_etype_t *etype = &key->etype;
    vtss_hace_frame_llc_t   *llc = &key->llc;
    vtss_hace_frame_snap_t  *snap = &key->snap;
    vtss_hace_frame_arp_t   *arp = &key->arp;
    vtss_hace_frame_ipv4_t  *ipv4 = &key->ipv4;
    vtss_hace_frame_ipv6_t  *ipv6 = &key->ipv6;
    vtss_vcap_u8_t          *proto = NULL;
    vtss_vcap_udp_tcp_t     *sport, *dport;
    vtss_vcap_u128_t         sip, dip;
    vtss_vcap_u16_t          et;
    fa_is2_key_info_t        info = {0};
    u32                      addr, offs, i, n = 1U, l4_rng = 0U;
    u32                      type = IS2_H_TYPE_MAC_ETYPE;
    u32                      mask = fa_u32_mask(FA_HKL(IS2, TYPE));
    u16                      vid_mask = (key->vlan.vid.mask & 0xfffU);
    u8                       m, u;
    vtss_vcap_bit_t          oam, udp_tcp, port_mask_l3;
    BOOL                     tcp, found = FALSE, smac_dmac = FALSE;

    addr = fa_vcap_entry_addr(vtss_state, vcap_type, idx);
    VTSS_I("row: %u, col: %u, addr: %u, type: %u", idx->row, idx->col, addr, key->type);
    VTSS_MEMSET(data, 0, sizeof(*data));
    if (is2->srange != VTSS_VCAP_RANGE_CHK_NONE) {
        l4_rng |= (n << is2->srange);
    }
    if (is2->drange != VTSS_VCAP_RANGE_CHK_NONE) {
        l4_rng |= (n << is2->drange);
    }
    data->tg = fa_vcap_key_type(vcap_type, idx->key_size);

    if (entry->ipmc) {
        /* IPMC rule, the 'FIRST' field is wildcard to allow matching in both
         * IS2_B lookups */
        if (data->tg == FA_VCAP_TG_QUARTER) {
            FA_KEY_SET(IS2, IP4_VID_XVID, key->vlan.vid.value, vid_mask);
            fa_vcap_key_ipv4_set(data, IS2_KO_IP4_VID_L3_IP4_DIP, &ipv4->dip);
            fa_vcap_key_ipv4_set(data, IS2_KO_IP4_VID_L3_IP4_SIP, &ipv4->sip);
        } else {
            FA_HKEY_SET(IS2, TYPE, IS2_H_TYPE_IP6_VID, mask);
            FA_KEY_SET(IS2, IP6_VID_XVID, key->vlan.vid.value, vid_mask);
            fa_vcap_key_u128_set(data, IS2_KO_IP6_VID_L3_IP6_DIP_0, &ipv6->dip);
            fa_vcap_key_u128_set(data, IS2_KO_IP6_VID_L3_IP6_SIP_0, &ipv6->sip);
        }
        is2->cnt_id = FA_ACE_CNT_ID_IPMC; /* Common counter for all IPMC rules */
        goto apply;
    }

    et = etype->etype;
    if (fa_u8_to_u16(et.mask) == 0xffffU) {
        if (fa_u8_to_u16(et.value) == 0x8902U) {
            oam = VTSS_VCAP_BIT_1;
            et.value[0] = 0x00;
            et.value[1] = etype->mel.value;
            et.mask[0] = 0x00;
            et.mask[1] = etype->mel.mask;
        } else {
            oam = VTSS_VCAP_BIT_0;
        }
    } else {
        oam = VTSS_VCAP_BIT_ANY;
    }

    if (key->type == VTSS_ACE_TYPE_IPV4) {
        /* IPv4 */
        proto = &ipv4->proto;
        sport = &ipv4->sport;
        dport = &ipv4->dport;
    } else {
        /* IPv6 */
        ipv4 = NULL;
        proto = &ipv6->proto;
        sport = &ipv6->sport;
        dport = &ipv6->dport;
    }

    if (vtss_state->vcap.lookup < 2U && vcap_type == VTSS_VCAP_TYPE_IS2_B) {
        port_mask_l3 = VTSS_VCAP_BIT_1; // IRACL/ERACL
    } else {
        port_mask_l3 = VTSS_VCAP_BIT_0; // IPACL/IVACL
    }
    if (idx->key_size == VTSS_VCAP_KEY_SIZE_FULL) {
        /* X12 rule for IPv4/IPv6 */
        FA_FKEY_SET(IS2, TYPE, IS2_F_TYPE_IP_7TUPLE, fa_u32_mask(FA_FKL(IS2, TYPE)));
        FA_FBIT_SET(IS2, FIRST, entry->first ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
        fa_vcap_key_u8_set(data, FA_FKO(IS2, PAG), &key->policy);
        FA_FBIT_SET(IS2, IGR_PORT_MASK_L3, port_mask_l3);
        FA_FKEY_SET(IS2, IGR_PORT_MASK_RNG, entry->rng,
                    fa_u32_mask(FA_FKL(IS2, IGR_PORT_MASK_RNG)));
        FA_FKEY_SET(IS2, IGR_PORT_MASK_0, 0U, ~entry->mask[0]);
        FA_FKEY_SET(IS2, IGR_PORT_MASK_1, 0U, ~entry->mask[1]);
        FA_FKEY_SET(IS2, IGR_PORT_MASK_2, 0U, ~entry->mask[2]);
        fa_ace_key_bit_set(data, FA_FKO(IS2, L2_MC), key->dmac_mc);
        fa_ace_key_bit_set(data, FA_FKO(IS2, L2_BC), key->dmac_bc);
        fa_ace_key_bit_set(data, FA_FKO(IS2, VLAN_TAGGED), key->vlan.tagged);
        FA_FKEY_SET(IS2, XVID, key->vlan.vid.value, vid_mask);
        fa_vcap_key_u3_set(data, FA_FKO(IS2, PCP), &key->vlan.usr_prio);
        fa_ace_key_bit_set(data, FA_FKO(IS2, DEI), key->vlan.cfi);
        if (entry->host_match) {
            /* Host match for IPv4/IPv6 */
            FA_FBIT_SET(IS2, L3_SMAC_SIP_MATCH, VTSS_VCAP_BIT_1);
        }
        /* Unused: IS2_KO_X12_L3_RT */
        /* Unused: IS2_KO_X12_L3_DST */
#if defined(VTSS_ARCH_LAN932X)
        fa_vcap_key_u48_set(data, IS2_KO_IP_7TUPLE_L2_DMAC_0, &key->dmac);
        fa_vcap_key_u48_set(data, IS2_KO_IP_7TUPLE_L2_SMAC_0, &key->smac);
#else
        fa_vcap_key_u48_set(data, IS2_KO_X12_L2_DMAC_0, &key->dmac);
        fa_vcap_key_u48_set(data, IS2_KO_X12_L2_SMAC_0, &key->smac);
#endif

        // Offset to first bit after L4 payload
#if defined(IS2_KO_IP_7TUPLE_OAM_Y1731)
        offs = IS2_KO_IP_7TUPLE_OAM_Y1731;
#else
        offs = (IS2_KO_IP_7TUPLE_L4_PAYLOAD_1 + IS2_KL_IP_7TUPLE_L4_PAYLOAD_1);
#endif

        switch (key->type) {
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
        case VTSS_ACE_TYPE_ANY: break;
        case VTSS_ACE_TYPE_ETYPE:
            info.etype_len = VTSS_VCAP_BIT_1;
            info.ip_snap = VTSS_VCAP_BIT_0;
            info.ip4 = VTSS_VCAP_BIT_0;
            FA_BIT_SET(IS2, IP_7TUPLE_OAM_Y1731, oam);
            info.dport.value = fa_u8_to_u16(et.value);
            info.dport.mask = fa_u8_to_u16(et.mask);
            if (key->ptp.enable) {
                fa_is2_ptp_key_set(data, offs - 64U, &key->ptp.header);
            } else {
                fa_vcap_key_u16_set(data, offs - 16U, &etype->data);
            }
            break;
        case VTSS_ACE_TYPE_LLC:
            info.etype_len = VTSS_VCAP_BIT_0;
            info.ip_snap = VTSS_VCAP_BIT_0;
            info.ip4 = VTSS_VCAP_BIT_0;
            fa_vcap_key_u32_set(data, offs - 32U, &llc->llc);
            fa_vcap_key_u32_set(data, offs - 64U, &llc->llc_ext);
            break;
        case VTSS_ACE_TYPE_SNAP:
            info.etype_len = VTSS_VCAP_BIT_0;
            info.ip_snap = VTSS_VCAP_BIT_1;
            info.ip4 = VTSS_VCAP_BIT_0;
            for (i = 0U; i < 3U; i++) {
                /* SNAP header */
                fa_vcap_key_set(data, offs - 24U + i * 8U, 8U, i == 0U ? 0x03U : 0xaaU, 0xffU);
            }
            fa_vcap_key_u40_set(data, offs - 64U, &snap->snap);
            break;
        case VTSS_ACE_TYPE_ARP:
            info.etype_len = VTSS_VCAP_BIT_1;
            info.ip_snap = VTSS_VCAP_BIT_0;
            info.ip4 = VTSS_VCAP_BIT_0;
            info.dport.value = 0x806;
            info.dport.mask = 0xffff;
            break;
#endif
        case VTSS_ACE_TYPE_IPV4:
        case VTSS_ACE_TYPE_IPV6:
            info.etype_len = VTSS_VCAP_BIT_1;
            info.ip_snap = VTSS_VCAP_BIT_1;
            info.ip4 = (ipv4 != NULL ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
            fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L3_TTL_GT0,
                               ipv4 != NULL ? ipv4->ttl : ipv6->ttl);
            fa_vcap_key_u8_set(data, IS2_KO_IP_7TUPLE_L3_TOS, ipv4 != NULL ? &ipv4->ds : &ipv6->ds);
            if (ipv4 != NULL) {
                /* IPv4 */
                VTSS_MEMSET(&sip, 0, sizeof(sip));
                VTSS_MEMSET(&dip, 0, sizeof(dip));
                if (ipv4->fragment != VTSS_ACE_BIT_ANY) {
                    // DIP bit 126-127 is L3_FRAGMENT_TYPE
                    m = (1U << 6U);
                    dip.value[0] |= (ipv4->fragment == VTSS_ACE_BIT_1 ? m : 0U);
                    dip.mask[0] |= m;
                }
                if (ipv4->options != VTSS_ACE_BIT_ANY) {
                    // DIP bit 124 is L3_OPTIONS
                    m = (1U << 4U);
                    dip.value[0] |= (ipv4->options == VTSS_ACE_BIT_1 ? m : 0U);
                    dip.mask[0] |= m;
                }
                for (i = 12U; i < 16U; i++) {
                    n = (15U - i) * 8U;
                    sip.value[i] = (u8)((ipv4->sip.value >> n) & 0xffU);
                    sip.mask[i] = (u8)((ipv4->sip.mask >> n) & 0xffU);
                    dip.value[i] = (u8)((ipv4->dip.value >> n) & 0xffU);
                    dip.mask[i] = (u8)((ipv4->dip.mask >> n) & 0xffU);
                }
            } else {
                /* IPv6 */
                sip = ipv6->sip;
                dip = ipv6->dip;
            }
            fa_vcap_key_u128_set(data, IS2_KO_IP_7TUPLE_L3_IP6_DIP_0, &dip);
            fa_vcap_key_u128_set(data, IS2_KO_IP_7TUPLE_L3_IP6_SIP_0, &sip);
            if (vtss_vcap_udp_tcp_rule(proto)) {
                /* UDP/TCP protocol match */
                udp_tcp = VTSS_VCAP_BIT_1;
                tcp = (proto->value == 6U);
                FA_BIT_SET(IS2, IP_7TUPLE_TCP, tcp ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
                info.dport.value = dport->low;
                info.dport.mask = dport->high;
                FA_KEY_SET(IS2, IP_7TUPLE_L4_SPORT, sport->low, sport->high);
                FA_KEY_SET(IS2, IP_7TUPLE_L4_RNG, l4_rng, l4_rng);
                if (tcp) {
                    fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L4_FIN,
                                       ipv4 != NULL ? ipv4->tcp_fin : ipv6->tcp_fin);
                    fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L4_SYN,
                                       ipv4 != NULL ? ipv4->tcp_syn : ipv6->tcp_syn);
                    fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L4_RST,
                                       ipv4 != NULL ? ipv4->tcp_rst : ipv6->tcp_rst);
                    fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L4_PSH,
                                       ipv4 != NULL ? ipv4->tcp_psh : ipv6->tcp_psh);
                    fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L4_ACK,
                                       ipv4 != NULL ? ipv4->tcp_ack : ipv6->tcp_ack);
                    fa_ace_key_bit_set(data, IS2_KO_IP_7TUPLE_L4_URG,
                                       ipv4 != NULL ? ipv4->tcp_urg : ipv6->tcp_urg);
                } else if (key->ptp.enable) {
                    fa_is2_ptp_key_set(data, IS2_KO_IP_7TUPLE_L4_PAYLOAD_0, &key->ptp.header);
                } else {
                    // Empty on purpose
                }
            } else if (proto->mask == 0U) {
                /* Any IP protocol match */
                udp_tcp = VTSS_VCAP_BIT_ANY;
            } else {
                /* Non-UDP/TCP protocol match */
                udp_tcp = VTSS_VCAP_BIT_0;
                info.dport.value = proto->value;
                info.dport.mask = proto->mask;
                fa_vcap_key_u48_set(data, offs - 48U, ipv4 != NULL ? &ipv4->data : &ipv6->data);
            }
            FA_BIT_SET(IS2, IP_7TUPLE_TCP_UDP, udp_tcp);
            break;
        default:
            VTSS_E("unknown type: %u", key->type);
            rc = VTSS_RC_ERROR;
            break;
        }
        VTSS_RC(rc);
        FA_BIT_SET(IS2, IP_7TUPLE_IP4, info.ip4);
        FA_KEY_SET(IS2, IP_7TUPLE_L4_DPORT, info.dport.value, info.dport.mask);
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
        FA_BIT_SET(IS2, IP_7TUPLE_ETYPE_LEN, info.etype_len);
        FA_BIT_SET(IS2, IP_7TUPLE_IP_SNAP, info.ip_snap);
#endif
        goto apply;
    }

    /* X6 rule */
    switch (key->type) {
    case VTSS_ACE_TYPE_ANY:
        for (i = 0U; i < 6U; i++) {
            if (key->dmac.mask[i] != 0U || key->smac.mask[i] != 0U) {
                found = TRUE;
                break;
            }
        }
        if (found) {
            /* Match ETYPE/LLC/SNAP frames with DMAC/SMAC filtering */
            smac_dmac = TRUE;
        } else {
            /* Match all frames */
            mask = 0U;
        }
        break;
    case VTSS_ACE_TYPE_ETYPE:
        smac_dmac = TRUE;
        FA_BIT_SET(IS2, MAC_ETYPE_ETYPE_LEN, VTSS_VCAP_BIT_1);
        FA_BIT_SET(IS2, MAC_ETYPE_OAM_Y1731, oam);
        fa_vcap_key_u16_set(data, IS2_KO_MAC_ETYPE_ETYPE, &et);
        if (key->ptp.enable) {
            fa_is2_ptp_key_set(data, IS2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0, &key->ptp.header);
        } else {
            fa_vcap_key_u16_set(data, IS2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0 + 48, &etype->data);
        }
        break;
    case VTSS_ACE_TYPE_LLC:
        smac_dmac = TRUE;
        FA_BIT_SET(IS2, MAC_ETYPE_ETYPE_LEN, VTSS_VCAP_BIT_0);
        fa_vcap_key_u32_set(data, IS2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0 + 32, &llc->llc);
        fa_vcap_key_u32_set(data, IS2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0, &llc->llc_ext);
        break;
    case VTSS_ACE_TYPE_SNAP:
        smac_dmac = TRUE;
        FA_BIT_SET(IS2, MAC_ETYPE_ETYPE_LEN, VTSS_VCAP_BIT_0);
        offs = IS2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0;
        for (i = 0U; i < 3U; i++) {
            /* SNAP header */
            fa_vcap_key_set(data, offs + 40U + i * 8U, 8U, i == 0U ? 0x03U : 0xaaU, 0xffU);
        }
        fa_vcap_key_u40_set(data, IS2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0, &snap->snap);
        break;
    case VTSS_ACE_TYPE_ARP:
        type = IS2_H_TYPE_ARP;
        fa_vcap_key_u48_set(data, IS2_KO_ARP_L2_SMAC_0, &key->smac);
        fa_ace_key_bit_set(data, IS2_KO_ARP_ARP_ADDR_SPACE_OK, arp->ethernet);
        fa_ace_key_bit_set(data, IS2_KO_ARP_ARP_PROTO_SPACE_OK, arp->ip);
        fa_ace_key_bit_set(data, IS2_KO_ARP_ARP_LEN_OK, arp->length);
        fa_ace_key_bit_set(data, IS2_KO_ARP_ARP_TGT_MATCH, arp->dmac_match);
        fa_ace_key_bit_set(data, IS2_KO_ARP_ARP_SENDER_MATCH, arp->smac_match);
        fa_ace_key_bit_set(data, IS2_KO_ARP_ARP_OPCODE_UNKNOWN, arp->unknown);
        fa_ace_key_bit_inv_set(data, IS2_KO_ARP_ARP_OPCODE, arp->req);
        fa_ace_key_bit_inv_set(data, IS2_KO_ARP_ARP_OPCODE + 1, arp->arp);
        fa_vcap_key_ipv4_set(data, IS2_KO_ARP_L3_IP4_DIP, &arp->dip);
        fa_vcap_key_ipv4_set(data, IS2_KO_ARP_L3_IP4_SIP, &arp->sip);
        break;
    case VTSS_ACE_TYPE_IPV4:
    case VTSS_ACE_TYPE_IPV6:
        fa_ace_key_bit_set(data, FA_HKO(IS2, L3_TTL_GT0), ipv4 != NULL ? ipv4->ttl : ipv6->ttl);
        FA_HBIT_SET(IS2, IP4, ipv4 != NULL ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
        fa_vcap_key_u8_set(data, FA_HKO(IS2, L3_TOS), ipv4 != NULL ? &ipv4->ds : &ipv6->ds);
        if (ipv4 != NULL) {
            fa_ace_key_bit_set(data, FA_HKO(IS2, L3_FRAGMENT_TYPE), ipv4->fragment);
            fa_ace_key_bit_set(data, FA_HKO(IS2, L3_OPTIONS), ipv4->options);
            fa_vcap_key_ipv4_set(data, FA_HKO(IS2, L3_IP4_DIP), &ipv4->dip);
            fa_vcap_key_ipv4_set(data, FA_HKO(IS2, L3_IP4_SIP), &ipv4->sip);
        } else {
            fa_vcap_key_bytes_set(data, FA_HKO(IS2, L3_IP4_DIP), &ipv6->sip.value[8],
                                  &ipv6->sip.mask[8], 4U);
            fa_vcap_key_bytes_set(data, FA_HKO(IS2, L3_IP4_SIP), &ipv6->sip.value[12],
                                  &ipv6->sip.mask[12], 4U);
        }

        if (vtss_vcap_udp_tcp_rule(proto)) {
            /* UDP/TCP protocol match */
            type = IS2_H_TYPE_IP4_TCP_UDP;
            tcp = (proto->value == 6U);
            FA_BIT_SET(IS2, IP4_TCP_UDP_TCP, tcp ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
            FA_KEY_SET(IS2, IP4_TCP_UDP_L4_DPORT, dport->low, dport->high);
            FA_KEY_SET(IS2, IP4_TCP_UDP_L4_SPORT, sport->low, sport->high);
            FA_KEY_SET(IS2, IP4_TCP_UDP_L4_RNG, l4_rng, l4_rng);
            if (tcp) {
                fa_ace_key_bit_set(data, IS2_KO_IP4_TCP_UDP_L4_FIN,
                                   ipv4 != NULL ? ipv4->tcp_fin : ipv6->tcp_fin);
                fa_ace_key_bit_set(data, IS2_KO_IP4_TCP_UDP_L4_SYN,
                                   ipv4 != NULL ? ipv4->tcp_syn : ipv6->tcp_syn);
                fa_ace_key_bit_set(data, IS2_KO_IP4_TCP_UDP_L4_RST,
                                   ipv4 != NULL ? ipv4->tcp_rst : ipv6->tcp_rst);
                fa_ace_key_bit_set(data, IS2_KO_IP4_TCP_UDP_L4_PSH,
                                   ipv4 != NULL ? ipv4->tcp_psh : ipv6->tcp_psh);
                fa_ace_key_bit_set(data, IS2_KO_IP4_TCP_UDP_L4_ACK,
                                   ipv4 != NULL ? ipv4->tcp_ack : ipv6->tcp_ack);
                fa_ace_key_bit_set(data, IS2_KO_IP4_TCP_UDP_L4_URG,
                                   ipv4 != NULL ? ipv4->tcp_urg : ipv6->tcp_urg);
            } else if (key->ptp.enable) {
                fa_is2_ptp_key_set(data, IS2_KO_IP4_TCP_UDP_L4_PAYLOAD_0, &key->ptp.header);
            } else {
                // Empty on purpose
            }
        } else if (proto->mask == 0U) {
            /* Any IP protocol match */
            type = IS2_H_TYPE_IP4_TCP_UDP;
            mask = 0xeU; /* Match type 4/5: 010X */
        } else {
            /* Non-UDP/TCP protocol match */
            type = IS2_H_TYPE_IP4_OTHER;
            fa_vcap_key_u8_set(data, IS2_KO_IP4_OTHER_L3_PROTO, proto);
            offs = IS2_KO_IP4_OTHER_L3_PAYLOAD_0;
            fa_vcap_key_u48_set(data, offs + 48U, ipv4 != NULL ? &ipv4->data : &ipv6->data);
        }
        break;
    default:
        VTSS_E("unknown type: %u", key->type);
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    /* Common fields */
    FA_HKEY_SET(IS2, TYPE, type, mask);
    FA_HBIT_SET(IS2, FIRST, entry->first ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
    fa_vcap_key_u8_set(data, FA_HKO(IS2, PAG), &key->policy);
    FA_HBIT_SET(IS2, IGR_PORT_MASK_L3, port_mask_l3);
    FA_HKEY_SET(IS2, IGR_PORT_MASK_RNG, entry->rng, fa_u32_mask(FA_HKL(IS2, IGR_PORT_MASK_RNG)));
    /* Unused: IS2_KO_X6_IGR_PORT_MASK_SEL */
    FA_HKEY_SET(IS2, IGR_PORT_MASK_0, 0U, ~entry->mask[0]);
    fa_ace_key_bit_set(data, FA_HKO(IS2, L2_MC), key->dmac_mc);
    fa_ace_key_bit_set(data, FA_HKO(IS2, L2_BC), key->dmac_bc);
    /* Unused: IS2_KO_X6_SERVICE_FRM */
    /* Unused: IS2_KO_X6_ISDX */
    fa_ace_key_bit_set(data, FA_HKO(IS2, VLAN_TAGGED), key->vlan.tagged);
    FA_HKEY_SET(IS2, XVID, key->vlan.vid.value, vid_mask);
    fa_vcap_key_u3_set(data, FA_HKO(IS2, PCP), &key->vlan.usr_prio);
    fa_ace_key_bit_set(data, FA_HKO(IS2, DEI), key->vlan.cfi);
    /* Unused: IS2_KO_X6_L2_FWD */
    if (entry->host_match) {
        /* Host match for IPv4/IPv6 */
        FA_HBIT_SET(IS2, L3_SMAC_SIP_MATCH, VTSS_VCAP_BIT_1);
    }
    /* Unused: IS2_KO_X6_L3_DMAC_DIP_MATCH */
    /* Unused: IS2_KO_X6_L3_RT */
    /* Unused: IS2_KO_X6_L3_DST */
    if (smac_dmac) {
        fa_vcap_key_u48_set(data, IS2_KO_MAC_ETYPE_L2_DMAC_0, &key->dmac);
        fa_vcap_key_u48_set(data, IS2_KO_MAC_ETYPE_L2_SMAC_0, &key->smac);
    }

apply:
    /* Setup action */
    data->vcap_type = vcap_type;
    VTSS_RC(fa_is2_action_set(vtss_state, data, &ace->action, is2->cnt_id, counter));
    if (vcap_type == VTSS_VCAP_TYPE_IS2_B && !entry->ipmc) {
        u = ((entry->first ? FA_RLEG_STAT_IRACL : FA_RLEG_STAT_ERACL) + 1U);
        FA_ACT_SET(IS2, BASE_TYPE_RLEG_STAT_IDX, u);
        if (entry->first) {
            FA_ACT_SET(IS2, BASE_TYPE_IGR_ACL_ENA, 1);
        } else {
            FA_ACT_SET(IS2, BASE_TYPE_EGR_ACL_ENA, 1);
        }
    }

    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE, FA_VCAP_SEL_ALL);
}

static vtss_rc fa_is2_entry_get(vtss_state_t    *vtss_state,
                                vtss_vcap_type_t type,
                                vtss_vcap_idx_t *idx,
                                u32             *counter,
                                BOOL             clear)
{
    fa_vcap_data_t data;
    u32            addr, cnt_id;

    VTSS_MEMSET(&data, 0, sizeof(data));
    data.vcap_type = type;
    data.tg = FA_VCAP_TG_HALF;
    data.type = FA_VCAP_TG_QUARTER;
    addr = fa_vcap_entry_addr(vtss_state, data.vcap_type, idx);
    VTSS_I("row: %u, col: %u, addr: %u", idx->row, idx->col, addr);
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, &data, addr, data.tg, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_ACTION));
    cnt_id = fa_act_get(&data, IS2_AO_BASE_TYPE_CNT_ID, IS2_AL_BASE_TYPE_CNT_ID);
    VTSS_RC(fa_is2_cnt_get(vtss_state, type, cnt_id, counter));
    return (clear ? fa_is2_cnt_set(vtss_state, type, cnt_id, 0U) : VTSS_RC_OK);
}

static vtss_rc fa_is2_a_entry_add(vtss_state_t     *vtss_state,
                                  vtss_vcap_idx_t  *idx,
                                  vtss_vcap_data_t *vcap_data,
                                  u32               counter)
{
    return fa_is2_entry_add(vtss_state, VTSS_VCAP_TYPE_IS2, idx, vcap_data, counter);
}

static vtss_rc fa_is2_a_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_IS2, idx);
}

static vtss_rc fa_is2_a_entry_move(vtss_state_t    *vtss_state,
                                   vtss_vcap_idx_t *idx,
                                   u32              count,
                                   BOOL             up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_IS2, idx, count, up);
}

static vtss_rc fa_is2_a_entry_get(vtss_state_t    *vtss_state,
                                  vtss_vcap_idx_t *idx,
                                  u32             *counter,
                                  BOOL             clear)
{
    return fa_is2_entry_get(vtss_state, VTSS_VCAP_TYPE_IS2, idx, counter, clear);
}

static vtss_rc fa_is2_b_entry_add(vtss_state_t     *vtss_state,
                                  vtss_vcap_idx_t  *idx,
                                  vtss_vcap_data_t *vcap_data,
                                  u32               counter)
{
    return fa_is2_entry_add(vtss_state, VTSS_VCAP_TYPE_IS2_B, idx, vcap_data, counter);
}

static vtss_rc fa_is2_b_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_IS2_B, idx);
}

static vtss_rc fa_is2_b_entry_move(vtss_state_t    *vtss_state,
                                   vtss_vcap_idx_t *idx,
                                   u32              count,
                                   BOOL             up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_IS2_B, idx, count, up);
}

static vtss_rc fa_is2_b_entry_get(vtss_state_t    *vtss_state,
                                  vtss_vcap_idx_t *idx,
                                  u32             *counter,
                                  BOOL             clear)
{
    return fa_is2_entry_get(vtss_state, VTSS_VCAP_TYPE_IS2_B, idx, counter, clear);
}

vtss_rc vtss_cil_vcap_is2_entry_update(struct vtss_state_s *vtss_state,
                                       vtss_vcap_type_t     type,
                                       vtss_vcap_idx_t     *idx,
                                       vtss_is2_data_t     *is2)
{
#if VTSS_OPT_TRACE
    const fa_vcap_props_t *vcap = &fa_vcap_info[FA_VCAP_SUPER];
#endif
    fa_vcap_data_t fa_data, *data = &fa_data;
    vtss_port_no_t port_no;
    u32            addr, port, offs;
    BOOL           member;

    data->vcap_type = type;
    data->tg = FA_VCAP_TG_X1;
    addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, idx);
    VTSS_I("%s, row: %u, col: %u, addr: %u", vcap->name, idx->row, idx->col, addr);

    /* Read action */
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_ACTION));

    /* Update action fields */
    offs = IS2_AO_BASE_TYPE_PORT_MASK_0;
    for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
        port = VTSS_CHIP_PORT(port_no);
        member = (VTSS_PORT_BF_GET(is2->action.member, port_no) &&
                  vtss_state->l2.tx_forward_aggr[port_no]);
        fa_act_set(data, offs + port, 1U, member ? 1U : 0U);
    }

    /* Write action */
    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                             FA_VCAP_SEL_ACTION);
}

static const vtss_vcap_dbg_t fa_is2_dbg_act[] = {
    FA_DBG_VCAP_ACT(IS2, "is_inner_acl", BASE_TYPE_IS_INNER_ACL),
    FA_DBG_VCAP_ACT_ENA(IS2, "pipeline_pt", BASE_TYPE_PIPELINE_FORCE_ENA, BASE_TYPE_PIPELINE_PT),
    FA_DBG_VCAP_ACT(IS2, "hit_me_once", BASE_TYPE_HIT_ME_ONCE),
    FA_DBG_VCAP_ACT(IS2, "intr_ena", BASE_TYPE_INTR_ENA),
    FA_DBG_VCAP_ACT_ENA(IS2, "cpu_copy", BASE_TYPE_CPU_COPY_ENA, BASE_TYPE_CPU_QU_NUM),
    FA_DBG_VCAP_ACT_NL(IS2, "cpu_dis", BASE_TYPE_CPU_DIS),
    FA_DBG_VCAP_ACT(IS2, "lrn_dis", BASE_TYPE_LRN_DIS),
    FA_DBG_VCAP_ACT(IS2, "rt_dis", BASE_TYPE_RT_DIS),
    FA_DBG_VCAP_ACT_ENA(IS2, "police", BASE_TYPE_POLICE_ENA, BASE_TYPE_POLICE_IDX),
    FA_DBG_VCAP_ACT(IS2, "ignore_pipeline_ctrl", BASE_TYPE_IGNORE_PIPELINE_CTRL),
    FA_DBG_VCAP_ACT(IS2, "dlb_offset/resv", BASE_TYPE_DLB_OFFSET),
    FA_DBG_VCAP_ACT_NL(IS2, "mask_mode", BASE_TYPE_MASK_MODE),
    FA_DBG_VCAP_ACT_PM(IS2, "port_mask", BASE_TYPE_PORT_MASK_0),
    FA_DBG_VCAP_ACT_ENA(IS2, "rsdx", BASE_TYPE_RSDX_ENA, BASE_TYPE_RSDX_VAL),
    FA_DBG_VCAP_ACT(IS2, "mirror_probe", BASE_TYPE_MIRROR_PROBE),
    FA_DBG_VCAP_ACT_BITS(IS2, "rew_cmd", BASE_TYPE_REW_CMD),
    FA_DBG_VCAP_ACT(IS2, "ttl_update_ena", BASE_TYPE_TTL_UPDATE_ENA),
    FA_DBG_VCAP_ACT_NL(IS2, "sam_seq_ena", BASE_TYPE_SAM_SEQ_ENA),
    FA_DBG_VCAP_ACT(IS2, "tcp_udp_ena", BASE_TYPE_TCP_UDP_ENA),
    FA_DBG_VCAP_ACT(IS2, "tcp_udp_dport", BASE_TYPE_TCP_UDP_DPORT),
    FA_DBG_VCAP_ACT_NL(IS2, "tcp_udp_sport", BASE_TYPE_TCP_UDP_SPORT),
    FA_DBG_VCAP_ACT_BITS(IS2, "match_id", BASE_TYPE_MATCH_ID),
    FA_DBG_VCAP_ACT_BITS_NL(IS2, "match_id_mask", BASE_TYPE_MATCH_ID_MASK),
    FA_DBG_VCAP_ACT(IS2, "swap_mac_ena", BASE_TYPE_SWAP_MAC_ENA),
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
    FA_DBG_VCAP_ACT(IS2, "mac_rew_sel", BASE_TYPE_MAC_REW_SEL),
#endif
    FA_DBG_VCAP_ACT_NL(IS2, "acl_rt_mode", BASE_TYPE_ACL_RT_MODE),
    {"acl_mac", IS2_AO_BASE_TYPE_ACL_MAC_0, 48U, VCAP_DBG_FLAG_BITS},
    FA_DBG_VCAP_ACT(IS2, "dmac_offset_ena", BASE_TYPE_DMAC_OFFSET_ENA),
    FA_DBG_VCAP_ACT(IS2, "ptp_master_sel", BASE_TYPE_PTP_MASTER_SEL),
    FA_DBG_VCAP_ACT(IS2, "log_msg_interval", BASE_TYPE_LOG_MSG_INTERVAL),
    FA_DBG_VCAP_ACT_NL(IS2, "sip_idx", BASE_TYPE_SIP_IDX),
    FA_DBG_VCAP_ACT(IS2, "rleg_stat_idx", BASE_TYPE_RLEG_STAT_IDX),
    FA_DBG_VCAP_ACT(IS2, "igr_acl_ena", BASE_TYPE_IGR_ACL_ENA),
    FA_DBG_VCAP_ACT(IS2, "egr_acl_ena", BASE_TYPE_EGR_ACL_ENA),
#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAIKA)
    FA_DBG_VCAP_ACT(IS2, "rb_fwd_sel", BASE_TYPE_RB_FWD_SEL),
    FA_DBG_VCAP_ACT(IS2, "rb_tc0_ena", BASE_TYPE_RB_TC0_ENA),
    FA_DBG_VCAP_ACT(IS2, "rb_ptp_ena", BASE_TYPE_RB_PTP_ENA),
#endif
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_quarter[] = {
    FA_DBG_VCAP_BITS(IS2, "first", IP4_VID_FIRST),
    FA_DBG_VCAP_BITS(IS2, "pag", IP4_VID_PAG),
    FA_DBG_VCAP_BITS(IS2, "service_frm", IP4_VID_SERVICE_FRM),
    FA_DBG_VCAP_BITS_NL(IS2, "isdx", IP4_VID_ISDX),
    FA_DBG_VCAP_BITS_NL(IS2, "xvid", IP4_VID_XVID),
    FA_DBG_VCAP_BITS(IS2, "l3_smac_sip_match", IP4_VID_L3_SMAC_SIP_MATCH),
    FA_DBG_VCAP_BITS(IS2, "l3_dmac_dip_match", IP4_VID_L3_DMAC_DIP_MATCH),
    FA_DBG_VCAP_BITS(IS2, "l3_rt", IP4_VID_L3_RT),
    FA_DBG_VCAP_BITS_NL(IS2, "l3_dst", IP4_VID_L3_DST),
    FA_DBG_VCAP_BITS(IS2, "l3_ip4_dip", IP4_VID_L3_IP4_DIP),
    FA_DBG_VCAP_BITS(IS2, "l3_ip4_sip", IP4_VID_L3_IP4_SIP),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_full[] = {
    FA_DBG_VCAP_FBITS(IS2, "first", FIRST),
    FA_DBG_VCAP_FBITS(IS2, "pag", PAG),
    FA_DBG_VCAP_FBITS(IS2, "igr_port_mask_l3", IGR_PORT_MASK_L3),
    FA_DBG_VCAP_FBITS_NL(IS2, "igr_port_mask_rng", IGR_PORT_MASK_RNG),
    FA_DBG_VCAP_FBITS(IS2, "igr_port_mask_sel", IGR_PORT_MASK_SEL),
    FA_DBG_VCAP_FBITS(IS2, "igr_port_mask", IGR_PORT_MASK_0),
    FA_DBG_VCAP_FBITS(IS2, "l2_mc", L2_MC),
    FA_DBG_VCAP_FBITS(IS2, "l2_bc", L2_BC),
    FA_DBG_VCAP_FBITS(IS2, "vlan_tagged", VLAN_TAGGED),
    FA_DBG_VCAP_FBITS(IS2, "service_frm", SERVICE_FRM),
    FA_DBG_VCAP_FBITS_NL(IS2, "isdx", ISDX),
    FA_DBG_VCAP_FBITS(IS2, "xvid", XVID),
    FA_DBG_VCAP_FBITS(IS2, "pcp", PCP),
    FA_DBG_VCAP_FBITS(IS2, "dei", DEI),
    FA_DBG_VCAP_FBITS_NL(IS2, "l2_fwd", L2_FWD),
    FA_DBG_VCAP_FBITS(IS2, "l3_smac_sip_match", L3_SMAC_SIP_MATCH),
    FA_DBG_VCAP_FBITS(IS2, "l3_dmac_dip_match", L3_DMAC_DIP_MATCH),
    FA_DBG_VCAP_FBITS(IS2, "l3_rt", L3_RT),
    FA_DBG_VCAP_FBITS_NL(IS2, "l3_dst", L3_DST),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_7tuple[] = {
#if defined(VTSS_ARCH_LAN932X)
    FA_DBG_VCAP_MAC(IS2, "dmac", IP_7TUPLE_L2_DMAC_0),
    FA_DBG_VCAP_MAC(IS2, "smac", IP_7TUPLE_L2_SMAC_0),
#else
    FA_DBG_VCAP_MAC(IS2, "dmac", X12_L2_DMAC_0),
    FA_DBG_VCAP_MAC(IS2, "smac", X12_L2_SMAC_0),
#endif
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
    FA_DBG_VCAP_BITS(IS2, "et_len", IP_7TUPLE_ETYPE_LEN),
    FA_DBG_VCAP_BITS(IS2, "ip_snap", IP_7TUPLE_IP_SNAP),
#endif
    FA_DBG_VCAP_BITS(IS2, "ip4", IP_7TUPLE_IP4),
    FA_DBG_VCAP_BITS(IS2, "l3_ttl_gt0", IP_7TUPLE_L3_TTL_GT0),
    FA_DBG_VCAP_BITS(IS2, "l3_tos", IP_7TUPLE_L3_TOS),
    FA_DBG_VCAP_BITS(IS2, "dip_eq_sip", IP_7TUPLE_DIP_EQ_SIP),
    FA_DBG_VCAP_BITS(IS2, "tcp_udp", IP_7TUPLE_TCP_UDP),
    FA_DBG_VCAP_BITS_NL(IS2, "tcp", IP_7TUPLE_TCP),
    FA_DBG_VCAP_IPV6(IS2, "l3_ip6_dip", IP_7TUPLE_L3_IP6_DIP_0),
    FA_DBG_VCAP_IPV6(IS2, "l3_ip6_sip", IP_7TUPLE_L3_IP6_SIP_0),
    FA_DBG_VCAP_BITS(IS2, "l4_dport", IP_7TUPLE_L4_DPORT),
    FA_DBG_VCAP_BITS(IS2, "l4_sport", IP_7TUPLE_L4_SPORT),
    FA_DBG_VCAP_BITS_NL(IS2, "l4_rng", IP_7TUPLE_L4_RNG),
    FA_DBG_VCAP_BITS(IS2, "sport_eq_dport", IP_7TUPLE_SPORT_EQ_DPORT),
    FA_DBG_VCAP_BITS(IS2, "sequence_eq0", IP_7TUPLE_SEQUENCE_EQ0),
    FA_DBG_VCAP_BITS(IS2, "l4_fin", IP_7TUPLE_L4_FIN),
    FA_DBG_VCAP_BITS(IS2, "l4_syn", IP_7TUPLE_L4_SYN),
    FA_DBG_VCAP_BITS(IS2, "l4_rst", IP_7TUPLE_L4_RST),
    FA_DBG_VCAP_BITS(IS2, "l4_psh", IP_7TUPLE_L4_PSH),
    FA_DBG_VCAP_BITS(IS2, "l4_ack", IP_7TUPLE_L4_ACK),
    FA_DBG_VCAP_BITS_NL(IS2, "l4_urg", IP_7TUPLE_L4_URG),
    FA_DBG_VCAP_BITS_64(IS2, "l4_payload", IP_7TUPLE_L4_PAYLOAD_0),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_ip6_vid[] = {
    FA_DBG_VCAP_BITS(IS2, "service_frm", IP6_VID_SERVICE_FRM),
    FA_DBG_VCAP_BITS_NL(IS2, "isdx", IP6_VID_ISDX),
    FA_DBG_VCAP_BITS_NL(IS2, "xvid", IP6_VID_XVID),
    FA_DBG_VCAP_BITS(IS2, "l3_smac_sip_match", IP6_VID_L3_SMAC_SIP_MATCH),
    FA_DBG_VCAP_BITS(IS2, "l3_dmac_dip_match", IP6_VID_L3_DMAC_DIP_MATCH),
    FA_DBG_VCAP_BITS(IS2, "l3_rt", IP6_VID_L3_RT),
    FA_DBG_VCAP_BITS_NL(IS2, "l3_dst", IP6_VID_L3_DST),
    FA_DBG_VCAP_IPV6(IS2, "l3_ip6_dip", IP6_VID_L3_IP6_DIP_0),
    FA_DBG_VCAP_IPV6(IS2, "l3_ip6_sip", IP6_VID_L3_IP6_SIP_0),
};

#if !VTSS_OPT_LIGHT
static const vtss_vcap_dbg_t fa_is2_dbg_key_half[] = {
    FA_DBG_VCAP_HBITS(IS2, "igr_port_mask_l3", IGR_PORT_MASK_L3),
    FA_DBG_VCAP_HBITS_NL(IS2, "igr_port_mask_rng", IGR_PORT_MASK_RNG),
    FA_DBG_VCAP_HBITS(IS2, "igr_port_mask_sel", IGR_PORT_MASK_SEL),
    FA_DBG_VCAP_HBITS(IS2, "igr_port_mask", IGR_PORT_MASK_0),
    FA_DBG_VCAP_HBITS(IS2, "l2_mc", L2_MC),
    FA_DBG_VCAP_HBITS(IS2, "l2_bc", L2_BC),
    FA_DBG_VCAP_HBITS(IS2, "vlan_tagged", VLAN_TAGGED),
    FA_DBG_VCAP_HBITS(IS2, "service_frm", SERVICE_FRM),
    FA_DBG_VCAP_HBITS_NL(IS2, "isdx", ISDX),
    FA_DBG_VCAP_HBITS(IS2, "xvid", XVID),
    FA_DBG_VCAP_HBITS(IS2, "pcp", PCP),
    FA_DBG_VCAP_HBITS(IS2, "dei", DEI),
    FA_DBG_VCAP_HBITS_NL(IS2, "l2_fwd", L2_FWD),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_arp[] = {
    FA_DBG_VCAP_MAC(IS2, "smac", ARP_L2_SMAC_0),
    FA_DBG_VCAP_BITS(IS2, "addr_space_ok", ARP_ARP_ADDR_SPACE_OK),
    FA_DBG_VCAP_BITS(IS2, "proto_space_ok", ARP_ARP_PROTO_SPACE_OK),
    FA_DBG_VCAP_BITS(IS2, "len_ok", ARP_ARP_LEN_OK),
    FA_DBG_VCAP_BITS(IS2, "tgt_match", ARP_ARP_TGT_MATCH),
    FA_DBG_VCAP_BITS(IS2, "sender_match", ARP_ARP_SENDER_MATCH),
    FA_DBG_VCAP_BITS(IS2, "opcode_unknown", ARP_ARP_OPCODE_UNKNOWN),
    FA_DBG_VCAP_BITS_NL(IS2, "opcode", ARP_ARP_OPCODE),
    FA_DBG_VCAP_BITS(IS2, "l3_ip4_dip", ARP_L3_IP4_DIP),
    FA_DBG_VCAP_BITS(IS2, "l3_ip4_sip", ARP_L3_IP4_SIP),
    FA_DBG_VCAP_BITS(IS2, "dip_eq_sip", ARP_DIP_EQ_SIP),
    FA_DBG_VCAP_BITS(IS2, "l4_rng", ARP_L4_RNG),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_etype_ip4[] = {
    FA_DBG_VCAP_HBITS(IS2, "l3_smac_sip_match", L3_SMAC_SIP_MATCH),
    FA_DBG_VCAP_HBITS(IS2, "l3_dmac_dip_match", L3_DMAC_DIP_MATCH),
    FA_DBG_VCAP_HBITS(IS2, "l3_rt", L3_RT),
    FA_DBG_VCAP_HBITS_NL(IS2, "l3_dst", L3_DST),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_etype[] = {
    FA_DBG_VCAP_MAC(IS2, "dmac", MAC_ETYPE_L2_DMAC_0),
    FA_DBG_VCAP_MAC(IS2, "smac", MAC_ETYPE_L2_SMAC_0),
    FA_DBG_VCAP_BITS(IS2, "etype_len", MAC_ETYPE_ETYPE_LEN),
    FA_DBG_VCAP_BITS(IS2, "etype", MAC_ETYPE_ETYPE),
    FA_DBG_VCAP_BITS_NL(IS2, "oam_y1731", MAC_ETYPE_OAM_Y1731),
    FA_DBG_VCAP_BITS_64(IS2, "l2_payload", MAC_ETYPE_L2_PAYLOAD_ETYPE_0),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_ip4[] = {
    FA_DBG_VCAP_HBITS(IS2, "ip4", IP4),
    FA_DBG_VCAP_HBITS(IS2, "l3_fragment_type", L3_FRAGMENT_TYPE),
    FA_DBG_VCAP_HBITS(IS2, "l3_frag_invld_l4_len", L3_FRAG_INVLD_L4_LEN),
    FA_DBG_VCAP_HBITS(IS2, "l3_options", L3_OPTIONS),
    FA_DBG_VCAP_HBITS(IS2, "l3_ttl_gt0", L3_TTL_GT0),
    FA_DBG_VCAP_HBITS_NL(IS2, "l3_tos", L3_TOS),
    FA_DBG_VCAP_HBITS(IS2, "l3_ip4_dip", L3_IP4_DIP),
    FA_DBG_VCAP_HBITS(IS2, "l3_ip4_sip", L3_IP4_SIP),
    FA_DBG_VCAP_HBITS(IS2, "dip_eq_sip", DIP_EQ_SIP),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_ip4_other[] = {
    FA_DBG_VCAP_BITS(IS2, "l3_proto", IP4_OTHER_L3_PROTO),
    FA_DBG_VCAP_BITS_NL(IS2, "l4_rng", IP4_OTHER_L4_RNG),
    FA_DBG_VCAP_BITS_96(IS2, "l3_payload", IP4_OTHER_L3_PAYLOAD_0),
};

static const vtss_vcap_dbg_t fa_is2_dbg_key_ip4_tcp_udp[] = {
    FA_DBG_VCAP_BITS(IS2, "tcp", IP4_TCP_UDP_TCP),
    FA_DBG_VCAP_BITS(IS2, "l4_dport", IP4_TCP_UDP_L4_DPORT),
    FA_DBG_VCAP_BITS(IS2, "l4_sport", IP4_TCP_UDP_L4_SPORT),
    FA_DBG_VCAP_BITS_NL(IS2, "l4_rng", IP4_TCP_UDP_L4_RNG),
    FA_DBG_VCAP_BITS(IS2, "sport_eq_dport", IP4_TCP_UDP_SPORT_EQ_DPORT),
    FA_DBG_VCAP_BITS(IS2, "sequence_eq0", IP4_TCP_UDP_SEQUENCE_EQ0),
    FA_DBG_VCAP_BITS(IS2, "l4_fin", IP4_TCP_UDP_L4_FIN),
    FA_DBG_VCAP_BITS(IS2, "l4_syn", IP4_TCP_UDP_L4_SYN),
    FA_DBG_VCAP_BITS(IS2, "l4_rst", IP4_TCP_UDP_L4_RST),
    FA_DBG_VCAP_BITS(IS2, "l4_psh", IP4_TCP_UDP_L4_PSH),
    FA_DBG_VCAP_BITS(IS2, "l4_ack", IP4_TCP_UDP_L4_ACK),
    FA_DBG_VCAP_BITS_NL(IS2, "l4_urg", IP4_TCP_UDP_L4_URG),
    FA_DBG_VCAP_BITS_64(IS2, "l4_payload", IP4_TCP_UDP_L4_PAYLOAD_0),
};
#endif // !VTSS_OPT_LIGHT

static vtss_rc fa_debug_is2(vtss_state_t *vtss_state, fa_vcap_data_t *data)
{
    vtss_rc     rc = VTSS_RC_OK;
    lmu_ss_t   *ss = data->ss;
    u32         cnt_id, cnt, type, mask;
    i32         i;
    const char *str;

    if (data->vcap_type != VTSS_VCAP_TYPE_IS2 && data->vcap_type != VTSS_VCAP_TYPE_IS2_B) {
        VTSS_E("not TYPE_IS2");
        return VTSS_RC_ERROR;
    }

    if (data->is_action) {
        FA_DBG_VCAP(fa_is2_dbg_act);
        cnt_id = fa_act_get(data, IS2_AO_BASE_TYPE_CNT_ID, IS2_AL_BASE_TYPE_CNT_ID);
        VTSS_RC(fa_is2_cnt_get(vtss_state, data->vcap_type, cnt_id, &cnt));
        pr("\ncnt[%u]: %u, cnt: %u", cnt_id, cnt, data->counter);
        return rc;
    }

    /* Show key fields */
    switch (data->tg) {
    case FA_VCAP_TG_QUARTER: FA_DBG_VCAP(fa_is2_dbg_key_quarter); break;

    case FA_VCAP_TG_HALF:
        FA_DEBUG_HBITS(IS2, "type", TYPE);
        type = FA_HENTRY_GET(IS2, TYPE);
        i = (i32)type;
        str = (i == IS2_H_TYPE_MAC_ETYPE     ? "etype"
               : i == IS2_H_TYPE_ARP         ? "arp"
               : i == IS2_H_TYPE_IP4_TCP_UDP ? "ip4_tcp_udp"
               : i == IS2_H_TYPE_IP4_OTHER   ? "ip4_other"
               : i == IS2_H_TYPE_IP6_VID     ? "ip6_vid"
                                             : NULL);
        if (str == NULL) {
            return VTSS_RC_OK;
        }
        mask = FA_HMASK_GET(IS2, TYPE);
        pr("(%s) ", mask == 0U ? "any" : str);
        FA_DEBUG_HBITS(IS2, "first", FIRST);
        FA_DEBUG_HBITS(IS2, "pag", PAG);
        if (i == IS2_H_TYPE_IP6_VID) {
            FA_DBG_VCAP(fa_is2_dbg_key_ip6_vid);
            break;
        }
#if !VTSS_OPT_LIGHT
        FA_DBG_VCAP(fa_is2_dbg_key_half);
        if (i == IS2_H_TYPE_ARP) {
            FA_DBG_VCAP(fa_is2_dbg_key_arp);
            break;
        }
        FA_DBG_VCAP(fa_is2_dbg_key_etype_ip4);
        if (i == IS2_H_TYPE_MAC_ETYPE) {
            FA_DBG_VCAP(fa_is2_dbg_key_etype);
            break;
        }
        FA_DBG_VCAP(fa_is2_dbg_key_ip4);
        if (i == IS2_H_TYPE_IP4_OTHER) {
            FA_DBG_VCAP(fa_is2_dbg_key_ip4_other);
        } else {
            FA_DBG_VCAP(fa_is2_dbg_key_ip4_tcp_udp);
        }
#endif
        break;

    case FA_VCAP_TG_FULL:
        FA_DEBUG_FBITS(IS2, "type", TYPE);
        type = FA_FENTRY_GET(IS2, TYPE);
        i = (i32)type;
        str = (i == IS2_F_TYPE_IP_7TUPLE ? "ip_7tuple"
#if !defined(VTSS_ARCH_LAN932X)
               : i == IS2_X12_TYPE_IP6_TCP_UDP ? "ip6_tcp_udp"
#endif
               : i == IS2_F_TYPE_CUSTOM_1 ? "custom_1"
                                          : NULL);
        if (str == NULL) {
            return VTSS_RC_OK;
        }
        mask = FA_FMASK_GET(IS2, TYPE);
        pr("(%s) ", mask == 0U ? "any" : str);
        FA_DBG_VCAP(fa_is2_dbg_key_full);
        if (i == IS2_F_TYPE_IP_7TUPLE) {
            FA_DBG_VCAP(fa_is2_dbg_key_7tuple);
        }
        break;

    default:
        VTSS_E("unknown TG: %u", data->tg);
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}
#endif // VTSS_FEATURE_IS2

/* - ES2 ----------------------------------------------------------- */

#if defined(VTSS_FEATURE_ES2)
static vtss_rc fa_es2_cnt_get(vtss_state_t *vtss_state, u32 cnt_id, u32 *counter)
{
    REG_RD(VTSS_EACL_ES2_CNT(cnt_id), counter);
    return VTSS_RC_OK;
}

static vtss_rc fa_es2_cnt_set(vtss_state_t *vtss_state, u32 cnt_id, u32 counter)
{
    REG_WR(VTSS_EACL_ES2_CNT(cnt_id), counter);
    return VTSS_RC_OK;
}

/* Setup ES2 copy to mirror port */
static void fa_es2_mirror_set(vtss_state_t *vtss_state, fa_vcap_data_t *data)
{
    vtss_port_no_t port_no = vtss_state->l2.mirror_conf.port_no;
    u32            fwd_mode = 0U, chip_port = 0U, qu_num = 0U;

    if (port_no != VTSS_PORT_NO_NONE && vtss_state->l2.tx_forward_aggr[port_no]) {
        /* Copy to mirror port queue (priority 0, CPU_0 as source) */
        fwd_mode = 3U;
        chip_port = VTSS_CHIP_PORT(port_no);
#if defined(VTSS_ARCH_SPARX5)
        qu_num = (chip_port * 64U + RT_CHIP_PORT_CPU_0 - 64U + 35840U);
#else
        qu_num = (chip_port * 256U + RT_CHIP_PORT_CPU_0);
#endif
    }
    FA_ACT_SET(ES2, BASE_TYPE_FWD_MODE, fwd_mode);
    FA_ACT_SET(ES2, BASE_TYPE_COPY_PORT_NUM, chip_port);
    FA_ACT_SET(ES2, BASE_TYPE_COPY_QUEUE_NUM, qu_num);
    FA_ACT_SET(ES2, BASE_TYPE_MIRROR_PROBE_ID, fwd_mode == 0U ? 0U : FA_MIRROR_PROBE_TX + 1U);
}

#if defined(VTSS_FEATURE_MAC_SEC)
static void fa_es2_macsec_set(fa_vcap_data_t *data, vtss_es2_entry_t *e)
{
    vtss_es2_action_t *a = &e->action;

    FA_ACT_SET(ES2, BASE_TYPE_MS_EGR_SOF_CL_ENA, a->vport_ena);
    FA_ACT_SET(ES2, BASE_TYPE_VPORT_VLD, a->vport_ena);
    FA_ACT_SET(ES2, BASE_TYPE_VPORT, a->vport);
    FA_ACT_SET(ES2, BASE_TYPE_CTRL_PKT, a->ctrl_pkt);
    FA_ACT_SET(ES2, BASE_TYPE_SECTAG_OFFSET, a->sectag_offs);
    FA_ACT_SET(ES2, BASE_TYPE_FRM_SIZE_CHG, a->frm_size_chg);
}
#endif

static vtss_rc fa_es2_entry_add(vtss_state_t     *vtss_state,
                                vtss_vcap_idx_t  *idx,
                                vtss_vcap_data_t *vcap_data,
                                u32               counter)
{
    fa_vcap_data_t           fa_data, *data = &fa_data;
    vtss_is2_data_t         *is2 = &vcap_data->u.is2;
    vtss_is2_entry_t        *entry = is2->entry;
    vtss_hace_t             *ace = &entry->ace;
    vtss_hace_key_t         *key = &ace->key;
    vtss_hace_frame_etype_t *etype = &key->etype;
    vtss_hace_frame_llc_t   *llc = &key->llc;
    vtss_hace_frame_snap_t  *snap = &key->snap;
    vtss_hace_frame_arp_t   *arp = &key->arp;
    vtss_hace_frame_ipv4_t  *ipv4 = NULL;
    vtss_hace_frame_ipv6_t  *ipv6 = &key->ipv6;
    vtss_ace_u16_t           et = etype->etype;
    vtss_vcap_u8_t          *proto = NULL;
    vtss_vcap_udp_tcp_t     *sport, *dport;
    u32                      addr, offs, i, n = 1U, l4_rng = 0U;
    u32                      type = ES2_H_TYPE_MAC_ETYPE;
    u32                      mask = fa_u32_mask(FA_HKL(ES2, TYPE));
    u16                      vid_mask = (key->vlan.vid.mask & 0xfffU);
    vtss_vcap_bit_t          oam;
    BOOL                     tcp, found = FALSE, smac_dmac = FALSE;
    vtss_rc                  rc = VTSS_RC_OK;

    addr = fa_vcap_entry_addr(vtss_state, VTSS_VCAP_TYPE_ES2, idx);
    VTSS_I("row: %u, col: %u, addr: %u, type: %u", idx->row, idx->col, addr, key->type);

    /* X6 rule */
    VTSS_MEMSET(data, 0, sizeof(*data));
    data->tg = FA_VCAP_TG_HALF;
    data->vcap_type = VTSS_VCAP_TYPE_ES2;
    switch (key->type) {
    case VTSS_ACE_TYPE_ANY:
        for (i = 0U; i < 6U; i++) {
            if (key->dmac.mask[i] != 0U || key->smac.mask[i] != 0U) {
                found = TRUE;
                break;
            }
        }
        if (found) {
            /* Match ETYPE/LLC/SNAP frames with DMAC/SMAC filtering */
            smac_dmac = TRUE;
        } else {
            /* Match all frames */
            mask = 0U;
        }
        break;
    case VTSS_ACE_TYPE_ETYPE:
        smac_dmac = TRUE;
        FA_BIT_SET(ES2, MAC_ETYPE_ETYPE_LEN, VTSS_VCAP_BIT_1);
        oam = (et.mask[0] == 0xffU && et.mask[1] == 0xffU
                   ? (et.value[0] == 0x89U && et.value[1] == 0x02U ? VTSS_VCAP_BIT_1
                                                                   : VTSS_VCAP_BIT_0)
                   : VTSS_VCAP_BIT_ANY);
        FA_BIT_SET(ES2, MAC_ETYPE_OAM_Y1731, oam);
        if (oam == VTSS_VCAP_BIT_1) {
            // ETYPE holds the MEL flags for OAM frames
            et.value[0] = 0x00;
            et.value[1] = etype->mel.value;
            et.mask[0] = 0x00;
            et.mask[1] = etype->mel.mask;
        }
        fa_vcap_key_u16_set(data, ES2_KO_MAC_ETYPE_ETYPE, &et);
        fa_vcap_key_u16_set(data, ES2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0 + 48, &etype->data);
        break;
    case VTSS_ACE_TYPE_LLC:
        smac_dmac = TRUE;
        FA_BIT_SET(ES2, MAC_ETYPE_ETYPE_LEN, VTSS_VCAP_BIT_0);
        fa_vcap_key_u32_set(data, ES2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0 + 32, &llc->llc);
        fa_vcap_key_u32_set(data, ES2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0, &llc->llc_ext);
        break;
    case VTSS_ACE_TYPE_SNAP:
        smac_dmac = TRUE;
        FA_BIT_SET(ES2, MAC_ETYPE_ETYPE_LEN, VTSS_VCAP_BIT_0);
        offs = ES2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0;
        for (i = 0U; i < 3U; i++) {
            /* SNAP header */
            fa_vcap_key_set(data, offs + 40U + i * 8U, 8U, i == 0U ? 0x03U : 0xaaU, 0xffU);
        }
        fa_vcap_key_u40_set(data, ES2_KO_MAC_ETYPE_L2_PAYLOAD_ETYPE_0, &snap->snap);
        break;
    case VTSS_ACE_TYPE_ARP:
        type = ES2_H_TYPE_ARP;
        fa_vcap_key_u48_set(data, ES2_KO_ARP_L2_SMAC_0, &key->smac);
        fa_ace_key_bit_set(data, ES2_KO_ARP_ARP_ADDR_SPACE_OK, arp->ethernet);
        fa_ace_key_bit_set(data, ES2_KO_ARP_ARP_PROTO_SPACE_OK, arp->ip);
        fa_ace_key_bit_set(data, ES2_KO_ARP_ARP_LEN_OK, arp->length);
        /* Unused: ES2_KO_ARP_ARP_TGT_MATCH, differs from IS2 functionality */
        fa_ace_key_bit_set(data, ES2_KO_ARP_ARP_SENDER_MATCH, arp->smac_match);
        fa_ace_key_bit_set(data, ES2_KO_ARP_ARP_OPCODE_UNKNOWN, arp->unknown);
        fa_ace_key_bit_inv_set(data, ES2_KO_ARP_ARP_OPCODE, arp->req);
        fa_ace_key_bit_inv_set(data, ES2_KO_ARP_ARP_OPCODE + 1, arp->arp);
        fa_vcap_key_ipv4_set(data, ES2_KO_ARP_L3_IP4_DIP, &arp->dip);
        fa_vcap_key_ipv4_set(data, ES2_KO_ARP_L3_IP4_SIP, &arp->sip);
        break;
    case VTSS_ACE_TYPE_IPV4:
    case VTSS_ACE_TYPE_IPV6:
        if (key->type == VTSS_ACE_TYPE_IPV4) {
            /* IPv4 */
            ipv4 = &key->ipv4;
            proto = &ipv4->proto;
            sport = &ipv4->sport;
            dport = &ipv4->dport;
            fa_ace_key_bit_set(data, FA_HKO(ES2, L3_FRAGMENT_TYPE), ipv4->fragment);
            fa_ace_key_bit_set(data, FA_HKO(ES2, L3_OPTIONS), ipv4->options);
            fa_vcap_key_ipv4_set(data, FA_HKO(ES2, L3_IP4_DIP), &ipv4->dip);
            fa_vcap_key_ipv4_set(data, FA_HKO(ES2, L3_IP4_SIP), &ipv4->sip);
        } else {
            /* IPv6 */
            proto = &ipv6->proto;
            sport = &ipv6->sport;
            dport = &ipv6->dport;
            /* Unused: ES2_KO_X6_L3_IP4_DIP, matches DIP[31:0] */
            fa_vcap_key_bytes_set(data, FA_HKO(ES2, L3_IP4_SIP), &ipv6->sip.value[12],
                                  &ipv6->sip.mask[12], 4);
        }
        fa_ace_key_bit_set(data, FA_HKO(ES2, L3_TTL_GT0), ipv4 != NULL ? ipv4->ttl : ipv6->ttl);
        FA_HBIT_SET(ES2, IP4, ipv4 != NULL ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
        fa_vcap_key_u8_set(data, FA_HKO(ES2, L3_TOS), ipv4 != NULL ? &ipv4->ds : &ipv6->ds);

        if (vtss_vcap_udp_tcp_rule(proto)) {
            /* UDP/TCP protocol match */
            type = ES2_H_TYPE_IP4_TCP_UDP;
            tcp = (proto->value == 6U);
            FA_BIT_SET(ES2, IP4_TCP_UDP_TCP, tcp ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
            FA_KEY_SET(ES2, IP4_TCP_UDP_L4_DPORT, dport->low, dport->high);
            FA_KEY_SET(ES2, IP4_TCP_UDP_L4_SPORT, sport->low, sport->high);
            if (is2->srange != VTSS_VCAP_RANGE_CHK_NONE) {
                l4_rng |= (n << is2->srange);
            }
            if (is2->drange != VTSS_VCAP_RANGE_CHK_NONE) {
                l4_rng |= (n << is2->drange);
            }
            FA_KEY_SET(ES2, IP4_TCP_UDP_L4_RNG, l4_rng, l4_rng);
            if (tcp) {
                fa_ace_key_bit_set(data, ES2_KO_IP4_TCP_UDP_L4_FIN,
                                   ipv4 != NULL ? ipv4->tcp_fin : ipv6->tcp_fin);
                fa_ace_key_bit_set(data, ES2_KO_IP4_TCP_UDP_L4_SYN,
                                   ipv4 != NULL ? ipv4->tcp_syn : ipv6->tcp_syn);
                fa_ace_key_bit_set(data, ES2_KO_IP4_TCP_UDP_L4_RST,
                                   ipv4 != NULL ? ipv4->tcp_rst : ipv6->tcp_rst);
                fa_ace_key_bit_set(data, ES2_KO_IP4_TCP_UDP_L4_PSH,
                                   ipv4 != NULL ? ipv4->tcp_psh : ipv6->tcp_psh);
                fa_ace_key_bit_set(data, ES2_KO_IP4_TCP_UDP_L4_ACK,
                                   ipv4 != NULL ? ipv4->tcp_ack : ipv6->tcp_ack);
                fa_ace_key_bit_set(data, ES2_KO_IP4_TCP_UDP_L4_URG,
                                   ipv4 != NULL ? ipv4->tcp_urg : ipv6->tcp_urg);
            }
        } else if (proto->mask == 0U) {
            /* Any IP protocol match */
            type = ES2_H_TYPE_IP4_TCP_UDP;
            mask = 0x6U; /* Match type 2/3: 01X */
        } else {
            /* Non-UDP/TCP protocol match */
            type = ES2_H_TYPE_IP4_OTHER;
            fa_vcap_key_u8_set(data, ES2_KO_IP4_OTHER_L3_IP_PROTO, proto);
            offs = ES2_KO_IP4_OTHER_L3_PAYLOAD_0;
            fa_vcap_key_u48_set(data, offs + 48U, ipv4 != NULL ? &ipv4->data : &ipv6->data);
        }
        break;
    default:
        VTSS_E("unknown type: %u", key->type);
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    /* Common fields */
    FA_HKEY_SET(ES2, TYPE, type, mask);
    FA_HBIT_SET(ES2, FIRST, entry->first ? VTSS_VCAP_BIT_1 : VTSS_VCAP_BIT_0);
    /* Unused: ES2_KO_X6_ACL_GRP_ID */
    /* Unused: ES2_KO_X6_PROT_ACTIVE */
    fa_ace_key_bit_set(data, FA_HKO(ES2, L2_MC), key->dmac_mc);
    fa_ace_key_bit_set(data, FA_HKO(ES2, L2_BC), key->dmac_bc);
    /* Unused: ES2_KO_X6_SERVICE_FRM */
    if (key->iflow_enable) {
        FA_HKEY_SET(ES2, ISDX, key->iflow_id, fa_u32_mask(FA_HKL(ES2, ISDX)));
    }
    FA_HKEY_SET(ES2, EGR_PORT_MASK_RNG, entry->rng, fa_u32_mask(FA_HKL(ES2, EGR_PORT_MASK_RNG)));
    /* Unused: ES2_KO_X6_EGR_PORT_MASK_SEL */
    FA_HKEY_SET(ES2, EGR_PORT_MASK, 0, ~entry->mask[0]);
    fa_ace_key_bit_set(data, FA_HKO(ES2, VLAN_TAGGED), key->vlan.tagged);
    FA_HKEY_SET(ES2, XVID, key->vlan.vid.value, vid_mask);
    fa_vcap_key_u3_set(data, FA_HKO(ES2, PCP), &key->vlan.usr_prio);
    fa_ace_key_bit_set(data, FA_HKO(ES2, DEI), key->vlan.cfi);
    /* Unused: ES2_KO_X6_COSID */
    /* Unused: ES2_KO_X6_COLOR */
    /* Unused: ES2_KO_X6_L3_RT */
    /* Unused: ES2_KO_X6_ES0_ISDX_KEY_ENA */
    /* Unused: ES2_KO_X6_MIRROR_PROBE */

    if (smac_dmac) {
        fa_vcap_key_u48_set(data, ES2_KO_MAC_ETYPE_L2_DMAC_0, &key->dmac);
        fa_vcap_key_u48_set(data, ES2_KO_MAC_ETYPE_L2_SMAC_0, &key->smac);
    }

    /* Setup action */
    data->type = FA_VCAP_TG_QUARTER;
    if (ace->action.port_action != VTSS_ACL_PORT_ACTION_NONE) {
        FA_ACT_SET(ES2, BASE_TYPE_FWD_MODE, 1U); /* Discard */
    } else if (is2->action.mirror) {
        fa_es2_mirror_set(vtss_state, data);
    } else {
        // Empty on purpose
    }
    FA_ACT_SET(ES2, BASE_TYPE_CNT_ID, is2->cnt_id);
#if defined(VTSS_FEATURE_MAC_SEC)
    if (is2->es2 != NULL) {
        fa_es2_macsec_set(data, is2->es2);
    }
#endif
    VTSS_RC(fa_es2_cnt_set(vtss_state, is2->cnt_id, counter));

    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE, FA_VCAP_SEL_ALL);
}

/* Update ES2 mirror rules after mirror port change */
vtss_rc vtss_fa_es2_mirror_update(vtss_state_t *vtss_state)
{
    vtss_vcap_obj_t   *obj = &vtss_state->vcap.es2.obj;
    vtss_vcap_entry_t *cur;
    vtss_vcap_idx_t    idx;
    fa_vcap_data_t     fa_data, *data = &fa_data;
    u32                addr;

    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        if (cur->data.u.is2.action.mirror) {
            VTSS_RC(vtss_vcap_lookup(vtss_state, obj, cur->user, cur->id, NULL, &idx));
            VTSS_MEMSET(data, 0, sizeof(*data));
            data->vcap_type = VTSS_VCAP_TYPE_ES2;
            data->tg = FA_VCAP_TG_HALF;
            data->type = FA_VCAP_TG_QUARTER;
            addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, &idx);
            VTSS_I("row: %u, col: %u, addr: %u", idx.row, idx.col, addr);
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ,
                                      FA_VCAP_SEL_ACTION));
            fa_es2_mirror_set(vtss_state, data);
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                                      FA_VCAP_SEL_ACTION));
        }
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_es2_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_ES2, idx);
}

static vtss_rc fa_es2_entry_move(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx, u32 count, BOOL up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_ES2, idx, count, up);
}

static vtss_rc fa_es2_entry_get(vtss_state_t    *vtss_state,
                                vtss_vcap_idx_t *idx,
                                u32             *counter,
                                BOOL             clear)
{
    fa_vcap_data_t data;
    u32            addr, cnt_id;

    VTSS_MEMSET(&data, 0, sizeof(data));
    data.vcap_type = VTSS_VCAP_TYPE_ES2;
    data.tg = FA_VCAP_TG_HALF;
    data.type = FA_VCAP_TG_QUARTER;
    addr = fa_vcap_entry_addr(vtss_state, data.vcap_type, idx);
    VTSS_I("row: %u, col: %u, addr: %u", idx->row, idx->col, addr);
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, &data, addr, data.tg, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_ACTION));
    cnt_id = fa_act_get(&data, ES2_AO_BASE_TYPE_CNT_ID, ES2_AL_BASE_TYPE_CNT_ID);
    VTSS_RC(fa_es2_cnt_get(vtss_state, cnt_id, counter));
    return (clear ? fa_es2_cnt_set(vtss_state, cnt_id, 0) : VTSS_RC_OK);
}

static const vtss_vcap_dbg_t fa_es2_dbg_act[] = {
    FA_DBG_VCAP_ACT(ES2, "hit_me_once", BASE_TYPE_HIT_ME_ONCE),
    FA_DBG_VCAP_ACT(ES2, "intr_ena", BASE_TYPE_INTR_ENA),
    FA_DBG_VCAP_ACT(ES2, "fwd_mode", BASE_TYPE_FWD_MODE),
    FA_DBG_VCAP_ACT(ES2, "copy_queue", BASE_TYPE_COPY_QUEUE_NUM),
    FA_DBG_VCAP_ACT(ES2, "copy_port", BASE_TYPE_COPY_PORT_NUM),
    FA_DBG_VCAP_ACT(ES2, "mirror_probe", BASE_TYPE_MIRROR_PROBE_ID),
    FA_DBG_VCAP_ACT_ENA_NL(ES2, "cpu_copy", BASE_TYPE_CPU_COPY, BASE_TYPE_CPU_QUEUE_NUM),
    FA_DBG_VCAP_ACT_ENA(ES2, "police", BASE_TYPE_POLICE_ENA, BASE_TYPE_POLICE_IDX),
    FA_DBG_VCAP_ACT(ES2, "police_remark", BASE_TYPE_POLICE_REMARK),
    FA_DBG_VCAP_ACT(ES2, "rew_cmd", BASE_TYPE_ES2_REW_CMD),
#if defined(VTSS_FEATURE_MAC_SEC)
    FA_DBG_VCAP_ACT_NL(ES2, "ignore_pipeline_ctrl", BASE_TYPE_IGNORE_PIPELINE_CTRL),
    FA_DBG_VCAP_ACT(ES2, "egr_sof_cl", BASE_TYPE_MS_EGR_SOF_CL_ENA),
    FA_DBG_VCAP_ACT(ES2, "ctrl_pkt", BASE_TYPE_CTRL_PKT),
    FA_DBG_VCAP_ACT(ES2, "vport_vld", BASE_TYPE_VPORT_VLD),
    FA_DBG_VCAP_ACT(ES2, "vport", BASE_TYPE_VPORT),
    FA_DBG_VCAP_ACT(ES2, "sectag_offs", BASE_TYPE_SECTAG_OFFSET),
    FA_DBG_VCAP_ACT(ES2, "frm_size_chg", BASE_TYPE_FRM_SIZE_CHG),
#else
    FA_DBG_VCAP_ACT(ES2, "ignore_pipeline_ctrl", BASE_TYPE_IGNORE_PIPELINE_CTRL),
#endif
};

static const vtss_vcap_dbg_t fa_es2_dbg_key_half[] = {
    FA_DBG_VCAP_HBITS(ES2, "first", FIRST),
    FA_DBG_VCAP_HBITS(ES2, "acl_grp_id", ACL_GRP_ID),
    FA_DBG_VCAP_HBITS(ES2, "prot_active", PROT_ACTIVE),
    FA_DBG_VCAP_HBITS(ES2, "l2_mc", L2_MC),
    FA_DBG_VCAP_HBITS_NL(ES2, "l2_bc", L2_BC),
    FA_DBG_VCAP_HBITS(ES2, "service_frm", SERVICE_FRM),
    FA_DBG_VCAP_HBITS(ES2, "isdx", ISDX),
    FA_DBG_VCAP_HBITS(ES2, "vlan_tagged", VLAN_TAGGED),
    FA_DBG_VCAP_HBITS(ES2, "xvid", XVID),
    FA_DBG_VCAP_HBITS(ES2, "pcp", PCP),
    FA_DBG_VCAP_HBITS_NL(ES2, "dei", DEI),
    FA_DBG_VCAP_HBITS(ES2, "egr_port_mask_rng", EGR_PORT_MASK_RNG),
    FA_DBG_VCAP_HBITS(ES2, "egr_port_mask", EGR_PORT_MASK),
    FA_DBG_VCAP_HBITS(ES2, "igr_port_sel", IGR_PORT_SEL),
    FA_DBG_VCAP_HBITS(ES2, "igr_port", IGR_PORT),
    FA_DBG_VCAP_HBITS(ES2, "cosid", COSID),
    FA_DBG_VCAP_HBITS(ES2, "color", COLOR),
};

static const vtss_vcap_dbg_t fa_es2_dbg_key_arp[] = {
    FA_DBG_VCAP_BITS(ES2, "es0_isdx_key_ena", ARP_ES0_ISDX_KEY_ENA),
    FA_DBG_VCAP_BITS_NL(ES2, "mirror_probe", ARP_MIRROR_PROBE),
    FA_DBG_VCAP_MAC(ES2, "smac", ARP_L2_SMAC_0),
    FA_DBG_VCAP_BITS(ES2, "addr_space_ok", ARP_ARP_ADDR_SPACE_OK),
    FA_DBG_VCAP_BITS(ES2, "proto_space_ok", ARP_ARP_PROTO_SPACE_OK),
    FA_DBG_VCAP_BITS(ES2, "len_ok", ARP_ARP_LEN_OK),
    FA_DBG_VCAP_BITS(ES2, "tgt_match", ARP_ARP_TGT_MATCH),
    FA_DBG_VCAP_BITS(ES2, "sender_match", ARP_ARP_SENDER_MATCH),
    FA_DBG_VCAP_BITS(ES2, "opcode_unknown", ARP_ARP_OPCODE_UNKNOWN),
    FA_DBG_VCAP_BITS_NL(ES2, "opcode", ARP_ARP_OPCODE),
    FA_DBG_VCAP_BITS(ES2, "l3_ip4_dip", ARP_L3_IP4_DIP),
    FA_DBG_VCAP_BITS(ES2, "l3_ip4_sip", ARP_L3_IP4_SIP),
    FA_DBG_VCAP_BITS(ES2, "dip_eq_sip", ARP_DIP_EQ_SIP),
};

static const vtss_vcap_dbg_t fa_es2_dbg_key_etype[] = {
    FA_DBG_VCAP_MAC(ES2, "dmac", MAC_ETYPE_L2_DMAC_0),
    FA_DBG_VCAP_MAC(ES2, "smac", MAC_ETYPE_L2_SMAC_0),
    FA_DBG_VCAP_BITS(ES2, "etype_len", MAC_ETYPE_ETYPE_LEN),
    FA_DBG_VCAP_BITS(ES2, "etype", MAC_ETYPE_ETYPE),
    FA_DBG_VCAP_BITS(ES2, "oam_ccm_cnts_eq0", MAC_ETYPE_OAM_CCM_CNTS_EQ0),
    FA_DBG_VCAP_BITS_NL(ES2, "oam_y1731", MAC_ETYPE_OAM_Y1731),
    FA_DBG_VCAP_BITS_64(ES2, "l2_payload", MAC_ETYPE_L2_PAYLOAD_ETYPE_0),
};

static const vtss_vcap_dbg_t fa_es2_dbg_key_ip4[] = {
    FA_DBG_VCAP_HBITS(ES2, "ip4", IP4),
    FA_DBG_VCAP_HBITS(ES2, "l3_fragment_type", L3_FRAGMENT_TYPE),
    FA_DBG_VCAP_HBITS(ES2, "l3_options", L3_OPTIONS),
    FA_DBG_VCAP_HBITS(ES2, "l3_ttl_gt0", L3_TTL_GT0),
    FA_DBG_VCAP_HBITS_NL(ES2, "l3_tos", L3_TOS),
    FA_DBG_VCAP_HBITS(ES2, "l3_ip4_dip", L3_IP4_DIP),
    FA_DBG_VCAP_HBITS(ES2, "l3_ip4_sip", L3_IP4_SIP),
    FA_DBG_VCAP_HBITS(ES2, "dip_eq_sip", DIP_EQ_SIP),
};

static const vtss_vcap_dbg_t fa_es2_dbg_key_ip4_other[] = {
    FA_DBG_VCAP_BITS_NL(ES2, "l3_proto", IP4_OTHER_L3_IP_PROTO),
    FA_DBG_VCAP_BITS_96(ES2, "l3_payload", IP4_OTHER_L3_PAYLOAD_0),
};

static const vtss_vcap_dbg_t fa_es2_dbg_key_ip4_tcp_udp[] = {
    FA_DBG_VCAP_BITS(ES2, "tcp", IP4_TCP_UDP_TCP),
    FA_DBG_VCAP_BITS(ES2, "l4_dport", IP4_TCP_UDP_L4_DPORT),
    FA_DBG_VCAP_BITS(ES2, "l4_sport", IP4_TCP_UDP_L4_SPORT),
    FA_DBG_VCAP_BITS_NL(ES2, "l4_rng", IP4_TCP_UDP_L4_RNG),
    FA_DBG_VCAP_BITS(ES2, "sport_eq_dport", IP4_TCP_UDP_SPORT_EQ_DPORT),
    FA_DBG_VCAP_BITS(ES2, "sequence_eq0", IP4_TCP_UDP_SEQUENCE_EQ0),
    FA_DBG_VCAP_BITS(ES2, "l4_fin", IP4_TCP_UDP_L4_FIN),
    FA_DBG_VCAP_BITS(ES2, "l4_syn", IP4_TCP_UDP_L4_SYN),
    FA_DBG_VCAP_BITS(ES2, "l4_rst", IP4_TCP_UDP_L4_RST),
    FA_DBG_VCAP_BITS(ES2, "l4_psh", IP4_TCP_UDP_L4_PSH),
    FA_DBG_VCAP_BITS(ES2, "l4_ack", IP4_TCP_UDP_L4_ACK),
    FA_DBG_VCAP_BITS_NL(ES2, "l4_urg", IP4_TCP_UDP_L4_URG),
    FA_DBG_VCAP_BITS_64(ES2, "l4_payload", IP4_TCP_UDP_L4_PAYLOAD_0),
};

#if defined(VTSS_FEATURE_MAC_SEC)
static vtss_rc fa_es2_port_action_set(vtss_state_t *vtss_state, u32 port, vtss_es2_entry_t *es2)
{
    fa_vcap_data_t vcap_data = {}, *data = &vcap_data;
    u32            addr, cnt_id;

    data->vcap_type = VTSS_VCAP_TYPE_ES2;
    data->type = FA_VCAP_TG_QUARTER;
    cnt_id = ((port < RT_CHIP_PORTS ? port : RT_CHIP_PORTS) + 1U);
    fa_es2_macsec_set(data, es2);
    FA_ACT_SET(ES2, BASE_TYPE_CNT_ID, cnt_id);
    addr = ((FA_ES2_CNT + port) * FA_VCAP_SUPER_SW_COUNT);
    return fa_vcap_entry_cmd(vtss_state, data, addr, data->type, FA_VCAP_CMD_WRITE,
                             FA_VCAP_SEL_ACTION);
}

vtss_rc vtss_fa_vcap_macsec_es2_set(vtss_state_t *vtss_state, vtss_es2_macsec_t *ms)
{
    vtss_vcap_obj_t     *obj = &vtss_state->vcap.es2.obj;
    vtss_vcap_user_t     user;
    vtss_vcap_user_t     user_begin = VTSS_ES2_USER_MS_EAPOL_VLAN;
    vtss_vcap_user_t     user_end = VTSS_ES2_USER_MS_DATA_PORT;
    u32                  i, cnt;
    vtss_vcap_id_t       id = (ms->vport + 1U);
    vtss_vcap_data_t     data;
    vtss_is2_data_t     *is2 = &data.u.is2;
    vtss_is2_entry_t     entry, *e = &entry;
    vtss_es2_entry_t     es2 = {};
    vtss_es2_action_t   *a = &es2.action;
    vtss_res_chg_t       chg = {};
    vtss_vcap_key_size_t key_size = VTSS_VCAP_KEY_SIZE_HALF;
    u16                  cnt_id, cnt_list[5];
    vtss_hace_t         *hace = &e->ace;
    vtss_hace_key_t     *key = &hace->key;
    vtss_ace_u16_t      *etype = &key->etype.etype;
    vtss_port_mask_t     pmask;

    // Lookup existing rules and counters
    for (user = user_begin; user <= user_end; user++) {
        cnt_id = 0;
        if (vtss_vcap_lookup(vtss_state, obj, user, id, &data, NULL) == VTSS_RC_OK) {
            cnt_id = is2->cnt_id;
            chg.del_key[data.key_size]++;
        }
        cnt_list[user - user_begin] = cnt_id;
    }

    // Check that we have resources for rules in 2 of the lists and one optional PTP rule
    // There are more counters than rules, so there are enough counters
    cnt = (2U + (ms->ptp_ctrl ? 1U : 0U));
    if (ms->enable) {
        chg.add_key[key_size] = cnt;
        VTSS_RC(vtss_cmn_vcap_res_check(obj, &chg));
    }

    // Delete resources
    for (user = user_begin; user <= user_end; user++) {
        cnt_id = cnt_list[user - user_begin];
        if (cnt_id > 0U) {
            VTSS_RC(fa_ace_cnt_id_free(vtss_state, obj->type, cnt_id));
            VTSS_RC(vtss_vcap_del(vtss_state, obj, user, id));
        }
    }

    // Add resources
    if (ms->enable) {
        a->vport_ena = TRUE;
        a->vport = ms->vport;
        a->frm_size_chg = ms->frm_size_chg;
        a->sectag_offs = 12;
        for (i = 0; i < cnt; i++) {
            cnt_id = fa_ace_cnt_id_alloc(vtss_state, obj->type);
            if (cnt_id == 0U) {
                VTSS_E("no ES2 counter free");
                return VTSS_RC_ERROR;
            }
            vtss_vcap_is2_init(&data, &entry);
            data.key_size = key_size;
            is2->cnt_id = cnt_id;
            is2->es2 = &es2;
            VTSS_RC(vtss_hace_init(NULL, i == 1U ? VTSS_ACE_TYPE_ANY : VTSS_ACE_TYPE_ETYPE, hace));
            hace->id = id;
            key->port_list[ms->port_no] = TRUE;
            vtss_port_mask_get(vtss_state, key->port_list, &pmask);
            e->mask[0] = pmask.m[0];
            if (i == 0U) {
                // EAPOL rule
                if (ms->eapol_tagged) {
                    // VLAN rule
                    user = VTSS_ES2_USER_MS_EAPOL_VLAN;
                    key->vlan.vid.value = ms->vid;
                    key->vlan.vid.mask = 0xfff;
                } else {
                    user = VTSS_ES2_USER_MS_EAPOL_PORT;
                }
                lmu_data_u16_put(etype->value, VTSS_ETYPE_EAPOL);
                lmu_data_u16_put(etype->mask, 0xffffU);
                a->ctrl_pkt = TRUE;
            } else if (i == 1U) {
                // DATA rule
                if (ms->vid > 0U) {
                    // VLAN rule
                    user = VTSS_ES2_USER_MS_DATA_VLAN;
                    key->vlan.vid.value = ms->vid;
                    key->vlan.vid.mask = 0xfff;
                } else {
                    user = VTSS_ES2_USER_MS_DATA_PORT;
                }
                a->ctrl_pkt = FALSE;
            } else {
                // PTP rule
                user = VTSS_ES2_USER_MS_PTP;
                lmu_data_u16_put(etype->value, VTSS_ETYPE_PTP);
                lmu_data_u16_put(etype->mask, 0xffffU);
                a->ctrl_pkt = TRUE;
            }
            VTSS_RC(vtss_vcap_add(vtss_state, obj, user, id, VTSS_VCAP_ID_LAST, &data, FALSE));
        }
    }
    return VTSS_RC_OK;
}
#endif

static vtss_rc fa_debug_es2(vtss_state_t *vtss_state, fa_vcap_data_t *data)
{
    vtss_rc     rc = VTSS_RC_OK;
    lmu_ss_t   *ss = data->ss;
    u32         cnt_id, cnt, type;
    i32         i;
    const char *str;

    if (data->vcap_type != VTSS_VCAP_TYPE_ES2) {
        VTSS_E("not TYPE_ES2");
        return VTSS_RC_ERROR;
    }

    if (data->is_action) {
        FA_DBG_VCAP(fa_es2_dbg_act);
        cnt_id = fa_act_get(data, ES2_AO_BASE_TYPE_CNT_ID, ES2_AL_BASE_TYPE_CNT_ID);
        VTSS_RC(fa_es2_cnt_get(vtss_state, cnt_id, &cnt));
        pr("\ncnt[%u]: %u, cnt: %u", cnt_id, cnt, data->counter);
        return VTSS_RC_OK;
    }

    /* Show key fields */
    switch (data->tg) {
    case FA_VCAP_TG_QUARTER: break;

    case FA_VCAP_TG_HALF:
        FA_DEBUG_HBITS(ES2, "type", TYPE);
        type = FA_HENTRY_GET(ES2, TYPE);
        i = (i32)type;
        str = (i == ES2_H_TYPE_MAC_ETYPE     ? "etype"
               : i == ES2_H_TYPE_ARP         ? "arp"
               : i == ES2_H_TYPE_IP4_TCP_UDP ? "ip4_tcp_udp"
               : i == ES2_H_TYPE_IP4_OTHER   ? "ip4_other"
                                             : NULL);
        if (str == NULL) {
            break;
        }
        type = fa_mask_bs_get(data, FA_HKO(ES2, TYPE), FA_HKL(ES2, TYPE));
        pr("(%s) ", type == 0U ? "any" : str);
        FA_DBG_VCAP(fa_es2_dbg_key_half);
        if (i == ES2_H_TYPE_ARP) {
            FA_DBG_VCAP(fa_es2_dbg_key_arp);
            break;
        }
        FA_DEBUG_HBITS(ES2, "l3_rt", L3_RT);
        FA_DEBUG_HBITS(ES2, "es0_isdx_key_ena", ES0_ISDX_KEY_ENA);
        FA_DEBUG_HBITS(ES2, "mirror_probe", MIRROR_PROBE);
        pr("\n");
        if (i == ES2_H_TYPE_MAC_ETYPE) {
            FA_DBG_VCAP(fa_es2_dbg_key_etype);
            break;
        }
        FA_DBG_VCAP(fa_es2_dbg_key_ip4);
        if (i == ES2_H_TYPE_IP4_OTHER) {
            FA_DBG_VCAP(fa_es2_dbg_key_ip4_other);
        } else {
            FA_DBG_VCAP(fa_es2_dbg_key_ip4_tcp_udp);
        }
        break;

    default:
        VTSS_E("unknown TG: %u", data->tg);
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}
#endif

/* - Debug print --------------------------------------------------- */

#if defined(VTSS_FEATURE_IS2)
static vtss_rc fa_debug_acl(vtss_state_t                  *vtss_state,
                            lmu_ss_t                      *ss,
                            const vtss_debug_info_t *const info)
{
    vtss_port_no_t port_no;
    u32            port, i, cnt, a = info->action;
    lmu_fmt_buf_t  buf;

    cnt = (a < 2U ? vtss_state->port_count : 0U);
    for (port_no = VTSS_PORT_NO_START; port_no < cnt; port_no++) {
        if (!info->port_list[port_no]) {
            continue;
        }
        port = VTSS_CHIP_PORT(port_no);
        VTSS_FMT(buf, "Port %u (%u)", port, port_no);
        vtss_fa_debug_reg_header(ss, buf.s);
        vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_ACL_VCAP_S2_CFG(port)), port,
                               "VCAP_S2_CFG");
        for (i = 0U; i < 4U; i++) {
            VTSS_FMT(buf, "IS2_KEY_SEL_%u", i);
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_ACL_VCAP_S2_KEY_SEL(port, i)),
                                   port, buf.s);
        }
        for (i = 0U; i < 2U; i++) {
            VTSS_FMT(buf, "ES2_KEY_SEL_%u", i);
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_EACL_VCAP_ES2_KEY_SEL(port, i)),
                                   port, buf.s);
        }
        pr("\n");
    }

    cnt = (a == 0U || a == 2U ? VTSS_ACL_POLICERS : 0U);
    for (i = 0U; i < cnt; i++) {
        VTSS_FMT(buf, "Policer %u", i);
        vtss_fa_debug_reg_header(ss, buf.s);
        vtss_fa_debug_reg_inst(vtss_state, ss,
                               REG_ADDR(VTSS_ANA_AC_POL_POL_ALL_CFG_POL_ACL_CTRL(i)), i,
                               "ACL_CTRL");
        vtss_fa_debug_reg_inst(vtss_state, ss,
                               REG_ADDR(VTSS_ANA_AC_POL_POL_ALL_CFG_POL_ACL_RATE_CFG(i)), i,
                               "ACL_RATE_CFG");
        vtss_fa_debug_reg_inst(vtss_state, ss,
                               REG_ADDR(VTSS_ANA_AC_POL_POL_ALL_CFG_POL_ACL_THRES_CFG(i)), i,
                               "ACL_THRES_CFG");
        pr("\n");
    }

    cnt = (a == 1U || a == 2U ? 0U : VTSS_VCAP_RANGE_CHK_CNT);
    for (i = 0U; i < cnt; i++) {
        VTSS_FMT(buf, "Range %u", i);
        vtss_fa_debug_reg_header(ss, buf.s);
        if (a == 0U || a == 3U || a == 4U) {
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_ACL_VCAP_S2_RNG_CTRL(i)), i,
                                   "S2_RNG_CTRL");
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_ACL_VCAP_S2_RNG_VALUE_CFG(i)),
                                   i, "S2_RNG_VAL");
        }
        if (a == 0U || a == 5U) {
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_EACL_VCAP_ES2_RNG_CTRL(i)), i,
                                   "ES2_RNG_CTRL");
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_EACL_VCAP_ES2_RNG_VALUE_CFG(i)), i,
                                   "ES2_RNG_VAL");
        }
        pr("\n");
    }

    if (a == 0U || a == 3U) {
        vtss_fa_debug_reg_header(ss, "SIP Table");
        for (i = 0U; i < VTSS_ACL_SIP_CNT; i++) {
            vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_ANA_ACL_SWAP_SIP(i)), i,
                                   "SWAP_SIP");
        }
        pr("\n");
    }

    if (a == 0U) {
        VTSS_RC(vtss_fa_debug_lpm(vtss_state, ss, info)); /* SIP/SMAC check in LPM */
    }
    if (a == 0U || a == 3U) {
        VTSS_RC(fa_debug_vcap(vtss_state, VTSS_VCAP_TYPE_IS2, ss, info, fa_debug_is2));
    }
    if (a == 0U || a == 4U) {
        VTSS_RC(fa_debug_vcap(vtss_state, VTSS_VCAP_TYPE_IS2_B, ss, info, fa_debug_is2));
    }
#if defined(VTSS_FEATURE_ES2)
    if (a == 0U || a == 5U) {
        VTSS_RC(fa_debug_vcap(vtss_state, VTSS_VCAP_TYPE_ES2, ss, info, fa_debug_es2));
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_vcap_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    return vtss_debug_print_group(VTSS_DEBUG_GROUP_ACL, fa_debug_acl, vtss_state, ss, info);
}

/* - ACL ----------------------------------------------------------- */

/* ACE ID offset used to add/delete multiple IS2/ES2 rules per ACE */
#define FA_ACE_ID_OFFSET 0x100000000U
#define FA_ACE_ID_MASK   0xffffffffU

/* Maximum 16 IS2/ES2 rules per HACE */
#define FA_HACE_RULE_MAX 16

typedef struct {
    u8  rng;
    u32 mask[3];
} vtss_fa_prl_range_t;

vtss_rc vtss_cil_vcap_hace_add(struct vtss_state_s     *vtss_state,
                               const vtss_hacl_type_t   type,
                               const vtss_ace_id_t      ace_id_next,
                               const vtss_hace_t *const hace)
{
    vtss_rc                      rc = VTSS_RC_OK;
    vtss_vcap_entry_t           *cur;
    vtss_vcap_obj_t             *obj, *obj_lpm = &vtss_state->vcap.lpm.obj;
    vtss_vcap_user_t             user, user_lpm = VTSS_LPM_USER_ACL;
    vtss_res_t                   res;
    vtss_res_chg_t              *chg;
    vtss_vcap_data_t             data;
    vtss_is2_data_t             *is2 = &data.u.is2;
    vtss_is2_entry_t             entry, *e = &entry;
    vtss_lpm_entry_t             entry_lpm, *l = &entry_lpm;
    const vtss_hace_key_t       *key = &hace->key;
    vtss_hace_frame_ipv4_t      *ipv4 = &entry.ace.key.ipv4;
    vtss_hace_frame_ipv6_t      *ipv6 = &entry.ace.key.ipv6;
    vtss_ace_udp_tcp_t          *sport = NULL, *dport = NULL;
    vtss_vcap_range_chk_table_t *range_old, range_new;
    vtss_vcap_key_size_t         key_size = VTSS_VCAP_KEY_SIZE_HALF;
#if defined(VTSS_ARCH_LAN932X)
    vtss_vcap_key_size_t key_lpm = VTSS_VCAP_KEY_SIZE_QUARTER;
#else
    vtss_vcap_key_size_t key_lpm = VTSS_VCAP_KEY_SIZE_TWELFTH;
#endif
    int                 j;
    u32                 i, add_cnt = 0U, del_cnt = 0U, max, mod;
    u16                 cnt_id = 0U;
    u8                  lookup = vtss_state->vcap.lookup;
    BOOL                racl = FALSE, vacl = FALSE, first;
    BOOL                sip_smac_old = FALSE, sip_smac_new = FALSE, found = FALSE;
    vtss_port_mask_t    pmask;
    vtss_fa_prl_range_t prl_range[FA_HACE_RULE_MAX], *prl;
    vtss_vcap_id_t      id, id_next = ace_id_next;
    vtss_port_no_t      port_no;

    /* Check ACE ID */
    if (hace->id == VTSS_ACE_ID_LAST || hace->id == ace_id_next) {
        VTSS_E("illegal ace id: %u", hace->id);
        return VTSS_RC_ERROR;
    }

    /* Check ACL type */
    switch (type) {
    case VTSS_HACL_TYPE_IPACL:
    case VTSS_HACL_TYPE_IVACL:
        obj = &vtss_state->vcap.is2.obj;
        chg = &res.is2;
        if (type == VTSS_HACL_TYPE_IPACL) {
            first = ((lookup & 1U) == 0U);
            user = VTSS_IS2_USER_IPACL;
            if (lookup > 1U) {
                // IPACL rule in lookup 2/3
                obj = &vtss_state->vcap.is2_b.obj;
                chg = &res.is2_b;
            }
        } else {
            vacl = TRUE;
            first = FALSE;
            user = VTSS_IS2_USER_IVACL;
        }
        break;
    case VTSS_HACL_TYPE_IRACL:
    case VTSS_HACL_TYPE_ERACL:
        racl = TRUE;
        obj = &vtss_state->vcap.is2_b.obj;
        chg = &res.is2_b;
        if (type == VTSS_HACL_TYPE_IRACL) {
            first = TRUE;
            user = VTSS_IS2_USER_IRACL;
        } else {
            first = FALSE;
            user = VTSS_IS2_USER_ERACL;
        }
        break;
#if defined(VTSS_FEATURE_ES2)
    case VTSS_HACL_TYPE_EVACL:
    case VTSS_HACL_TYPE_EPACL:
        obj = &vtss_state->vcap.es2.obj;
        chg = &res.es2;
        if (type == VTSS_HACL_TYPE_EVACL) {
            vacl = TRUE;
            first = TRUE;
            user = VTSS_ES2_USER_EVACL;
        } else {
            first = FALSE;
            user = VTSS_ES2_USER_EPACL;
        }
        break;
#endif
    default:
        VTSS_E("illegal HACL type");
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    /* Check frame type */
    switch (key->type) {
    case VTSS_ACE_TYPE_ANY:
    case VTSS_ACE_TYPE_ETYPE:
    case VTSS_ACE_TYPE_LLC:
    case VTSS_ACE_TYPE_SNAP:
        if (racl) {
            VTSS_E("illegal frame type, only IPv4/IPv6 valid for RACL");
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_ACE_TYPE_ARP:
        if (vacl || racl) {
            VTSS_E("illegal frame type, ARP only valid for PACL");
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_ACE_TYPE_IPV4:
    case VTSS_ACE_TYPE_IPV6:
        if (vacl) {
            VTSS_E("illegal frame type, IPv4/IPv6 not valid for VACL");
            return VTSS_RC_ERROR;
        }
        break;
    default:
        VTSS_E("illegal frame type: %d", hace->key.type);
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    /* Check ingress flow */
    if (key->iflow_enable && key->iflow_id != VTSS_IFLOW_ID_NONE &&
        vtss_iflow_lookup(vtss_state, key->iflow_id) == NULL) {
        VTSS_E("illegal iflow_id: %u", key->iflow_id);
        return VTSS_RC_ERROR;
    }

    /* Look for old rules */
    range_old = fa_vcap_range_get(vtss_state, obj->type);
    range_new = *range_old;
    vtss_cmn_res_init(&res);
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        if (cur->user == user && (cur->id & FA_ACE_ID_MASK) == hace->id) {
            data = cur->data;
            chg->del_key[data.key_size]++;
            del_cnt++;
            if (del_cnt == 1U) {
                /* Main entry */
                /* Free any old range checkers */
                VTSS_RC(vtss_vcap_range_free(&range_new, is2->srange));
                VTSS_RC(vtss_vcap_range_free(&range_new, is2->drange));

                /* Store counter ID */
                cnt_id = is2->cnt_id;
            }
        }
    }

    if (type == VTSS_HACL_TYPE_IPACL) {
        if (vtss_vcap_lookup(vtss_state, obj_lpm, user_lpm, hace->id, &data, NULL) == VTSS_RC_OK) {
            /* SIP/SMAC rule already exists */
            sip_smac_old = TRUE;
            res.lpm.del_key[data.key_size] = 1U;
        }
        if (key->type == VTSS_ACE_TYPE_IPV4 && key->ipv4.sip_smac.enable) {
            /* SIP/SMAC rule is needed */
            sip_smac_new = TRUE;
            res.lpm.add_key[key_lpm] = 1U;
        }
        if (key->type == VTSS_ACE_TYPE_IPV6 && key->ipv6.sip_smac.enable) {
            /* SIP/SMAC rule is needed */
            sip_smac_new = TRUE;
            key_lpm = VTSS_VCAP_KEY_SIZE_QUARTER;
            res.lpm.add_key[key_lpm] = 1U;
        }
    }

    /* Calculate number of new rules port masks */
    VTSS_MEMSET(prl_range, 0, sizeof(prl_range));
    if (racl) {
        if (key->type == VTSS_ACE_TYPE_IPV6) {
            /* IPv6 uses X12 rules with 64 router legs each */
            max = 64;
            key_size = VTSS_VCAP_KEY_SIZE_FULL;
        } else {
            /* IPv4 uses X6 rules with 32 router legs each */
            max = 32;
        }

        for (i = 0; i < VTSS_RLEG_CNT; i++) {
            mod = (i % max);
            if (mod == 0U) {
                found = FALSE;
            }
            if (vtss_rleg_list_get(&key->rleg_list, i)) {
                if (!found) {
                    found = TRUE;
                    add_cnt++;
                }
                prl = &prl_range[add_cnt - 1U];
                prl->rng = (u8)(i / max);
                prl->mask[mod / 32U] |= VTSS_BIT(i % 32U);
            }
        }
    } else {
        if (type == VTSS_HACL_TYPE_IPACL &&
#if !defined(VTSS_FEATURE_ACL_EXT_ETYPE)
            (key->type == VTSS_ACE_TYPE_IPV4 || key->type == VTSS_ACE_TYPE_IPV6) &&
#endif
            key->type_ext) {
            /* I-PACL: Encode as IPv4/IPv6 full rule */
            key_size = VTSS_VCAP_KEY_SIZE_FULL;
        }
        vtss_port_mask_get(vtss_state, key->port_list, &pmask);
        for (i = 0U; i < 3U; i++) {
            prl = &prl_range[add_cnt];
            if (key_size == VTSS_VCAP_KEY_SIZE_FULL) {
                prl->mask[i] = pmask.m[i];
            } else if (pmask.m[i] != 0U) {
                prl->rng = (u8)i;
                prl->mask[0] = pmask.m[i];
                add_cnt++;
            } else {
                // Empty on purpose
            }
        }
    }
    /* At least one rule is added */
    if (add_cnt == 0U) {
        add_cnt = 1U;
    }
    chg->add_key[key_size] = add_cnt;

    /* Check resources */
    VTSS_RC(vtss_cmn_res_check(vtss_state, &res));

    vtss_vcap_is2_init(&data, &entry);
    e->first = first;
    e->type = type;
    e->ace = *hace;
    data.key_size = key_size;
#if defined(VTSS_FEATURE_ES2)
    if (obj->type == VTSS_VCAP_TYPE_ES2 && hace->action.mirror) {
        is2->action.mirror = TRUE;
    }
#endif
    if (hace->action.port_action == VTSS_ACL_PORT_ACTION_REDIR ||
        hace->action.port_action == VTSS_ACL_PORT_ACTION_ADD) {
        is2->action.redir = TRUE;
        for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
            if (hace->action.port_list[port_no]) {
                VTSS_PORT_BF_SET(is2->action.member, port_no, TRUE);
            }
        }
    }
    if (sip_smac_new) {
        e->host_match = TRUE;
        if (key->type == VTSS_ACE_TYPE_IPV4) {
            ipv4->sip.value = ipv4->sip_smac.sip;
            ipv4->sip.mask = 0xffffffffU;
        } else {
            for (i = 0; i < 16U; i++) {
                ipv6->sip.value[i] = ipv6->sip_smac.sip.addr[i];
                ipv6->sip.mask[i] = 0xffU;
            }
        }
    }

    /* Allocate and commit new range checkers */
    if (key->type == VTSS_ACE_TYPE_IPV4 && vtss_vcap_udp_tcp_rule(&ipv4->proto)) {
        sport = &ipv4->sport;
        dport = &ipv4->dport;
    } else if (key->type == VTSS_ACE_TYPE_IPV6 && vtss_vcap_udp_tcp_rule(&ipv6->proto)) {
        sport = &ipv6->sport;
        dport = &ipv6->dport;
    } else {
        // Empty on purpose
    }
    if (sport != NULL) {
        VTSS_RC(vtss_vcap_udp_tcp_range_alloc(&range_new, &is2->srange, sport, TRUE));
    }
    if (dport != NULL) {
        VTSS_RC(vtss_vcap_udp_tcp_range_alloc(&range_new, &is2->drange, dport, FALSE));
    }

    /* Allocate counter for a new entry */
    if (cnt_id == 0U) {
        if ((cnt_id = fa_ace_cnt_id_alloc(vtss_state, obj->type)) == 0U) {
            VTSS_E("no ACE counter free");
            return VTSS_RC_ERROR;
        }
    }
    is2->cnt_id = cnt_id;
    VTSS_RC(fa_vcap_range_commit(vtss_state, obj->type, &range_new));

    /* Add/delete rules */
    max = MAX(add_cnt, del_cnt);
    for (j = ((int)max - 1); j >= 0; j--) {
        i = (u32)j;
        id = (hace->id + i * FA_ACE_ID_OFFSET);
        if (i < add_cnt) {
            prl = &prl_range[i];
            e->rng = prl->rng;
            e->mask[0] = prl->mask[0];
            e->mask[1] = prl->mask[1];
            e->mask[2] = prl->mask[2];
            VTSS_RC(vtss_vcap_add(vtss_state, obj, user, id, id_next, &data, FALSE));
            id_next = id;
        } else {
            VTSS_RC(vtss_vcap_del(vtss_state, obj, user, id));
        }
    }

    /* Add/delete SIP/SMAC entry */
    if (sip_smac_new) {
        VTSS_MEMSET(&data, 0, sizeof(data));
        VTSS_MEMSET(&entry_lpm, 0, sizeof(entry_lpm));
        data.u.lpm.entry = l;
        data.key_size = key_lpm;
        if (key->type == VTSS_ACE_TYPE_IPV4) {
            l->key.type = VTSS_LPM_KEY_SGL_IP4;
            l->key.data.sgl_ip4.xip = ipv4->sip;
            l->action.data.arp_entry.mac = ipv4->sip_smac.smac;
        } else {
            l->key.type = VTSS_LPM_KEY_SGL_IP6;
            l->key.data.sgl_ip6.xip = ipv6->sip;
            l->action.data.arp_entry.mac = ipv6->sip_smac.smac;
        }
        l->action.type = LPM_X1_TYPE_ARP_ENTRY;
        l->action.data.arp_entry.secur_match_mac_ena = TRUE;
        rc =
            vtss_vcap_add(vtss_state, obj_lpm, user_lpm, hace->id, VTSS_VCAP_ID_LAST, &data, FALSE);
    } else if (sip_smac_old) {
        rc = vtss_vcap_del(vtss_state, obj_lpm, user_lpm, hace->id);
    } else {
        // Empty on purpose
    }
    return rc;
}

/* Delete/get/clear HACE */
static vtss_rc fa_hace_cmd(vtss_state_t             *vtss_state,
                           const vtss_hacl_type_t    type,
                           const vtss_ace_id_t       ace_id,
                           vtss_ace_counter_t *const counter,
                           BOOL                      clear)
{
    vtss_rc                      rc = VTSS_RC_OK;
    vtss_vcap_obj_t             *obj;
    vtss_vcap_user_t             user;
    vtss_vcap_entry_t           *cur;
    vtss_vcap_idx_t              idx;
    vtss_vcap_id_t               id_table[FA_HACE_RULE_MAX];
    u32                          i, cnt = 0U;
    vtss_is2_data_t             *is2;
    vtss_vcap_range_chk_table_t *range;

    /* Check ACL type */
    switch (type) {
    case VTSS_HACL_TYPE_IPACL:
    case VTSS_HACL_TYPE_IVACL:
        if (vtss_state->vcap.lookup > 1U) {
            obj = &vtss_state->vcap.is2_b.obj;
        } else {
            obj = &vtss_state->vcap.is2.obj;
        }
        user = (type == VTSS_HACL_TYPE_IPACL ? VTSS_IS2_USER_IPACL : VTSS_IS2_USER_IVACL);
        break;
    case VTSS_HACL_TYPE_IRACL:
    case VTSS_HACL_TYPE_ERACL:
        obj = &vtss_state->vcap.is2_b.obj;
        user = (type == VTSS_HACL_TYPE_IRACL ? VTSS_IS2_USER_IRACL : VTSS_IS2_USER_ERACL);
        break;
#if defined(VTSS_FEATURE_ES2)
    case VTSS_HACL_TYPE_EVACL:
    case VTSS_HACL_TYPE_EPACL:
        obj = &vtss_state->vcap.es2.obj;
        user = (type == VTSS_HACL_TYPE_EVACL ? VTSS_ES2_USER_EVACL : VTSS_ES2_USER_EPACL);
        break;
#endif
    default:
        VTSS_E("illegal HACL type");
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    if (counter == NULL) {
        /* Find all VCAP rules for HACE */
        range = fa_vcap_range_get(vtss_state, obj->type);
        for (cur = obj->used_list; cur != NULL; cur = cur->next) {
            if (cur->user == user && (cur->id & FA_ACE_ID_MASK) == ace_id) {
                if (cur->id == ace_id) {
                    /* Free counter and range checkers for main entry */
                    is2 = &cur->data.u.is2;
                    VTSS_RC(fa_ace_cnt_id_free(vtss_state, obj->type, is2->cnt_id));
                    VTSS_RC(vtss_vcap_range_free(range, is2->srange));
                    VTSS_RC(vtss_vcap_range_free(range, is2->drange));
                }
                id_table[cnt] = cur->id;
                cnt++;
            }
        }

        /* Delete rules */
        for (i = 0U; i < cnt; i++) {
            VTSS_RC(vtss_vcap_del(vtss_state, obj, user, id_table[i]));
        }
    } else {
        /* Get/clear HACE counter */
        if (vtss_vcap_lookup(vtss_state, obj, user, ace_id, NULL, &idx) != VTSS_RC_OK) {
            VTSS_E("ace_id: %u not found", ace_id);
            return VTSS_RC_ERROR;
        }
        VTSS_RC(obj->entry_get(vtss_state, &idx, counter, clear));
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_vcap_hace_del(struct vtss_state_s   *vtss_state,
                               const vtss_hacl_type_t type,
                               const vtss_ace_id_t    ace_id)
{
    VTSS_RC(fa_hace_cmd(vtss_state, type, ace_id, NULL, FALSE));

    /* Delete SIP/SMAC entry */
    if (type == VTSS_HACL_TYPE_IPACL) {
        VTSS_RC(vtss_vcap_del(vtss_state, &vtss_state->vcap.lpm.obj, VTSS_LPM_USER_ACL, ace_id));
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_vcap_hace_counter_get(struct vtss_state_s      *vtss_state,
                                       const vtss_hacl_type_t    type,
                                       const vtss_ace_id_t       ace_id,
                                       vtss_ace_counter_t *const counter)
{
    return fa_hace_cmd(vtss_state, type, ace_id, counter, FALSE);
}

vtss_rc vtss_cil_vcap_hace_counter_clear(struct vtss_state_s   *vtss_state,
                                         const vtss_hacl_type_t type,
                                         const vtss_ace_id_t    ace_id)
{
    vtss_ace_counter_t counter;

    return fa_hace_cmd(vtss_state, type, ace_id, &counter, TRUE);
}

vtss_rc vtss_cil_vcap_acl_policer_set(struct vtss_state_s        *vtss_state,
                                      const vtss_acl_policer_no_t policer_no)
{
    u32                      rate, i = (policer_no - VTSS_ACL_POLICER_NO_START);
    vtss_acl_policer_conf_t *conf = &vtss_state->vcap.acl_policer_conf[i];

    /* TBD_CPJ: Check core clock and POL_UPD_INT setting */
    if (conf->bit_rate_enable) {
        /* Bit rate in 25040 bps, API rate in 1000 bps, 1000/25040 = 25/626,
         * round up */
        rate = (((conf->bit_rate + 1U) * 25U) / 626U);
    } else {
        /* Frame rate in 10 fps */
        rate = (conf->rate / 10U);
    }
    rate = MIN(VTSS_M_ANA_AC_POL_POL_ALL_CFG_POL_ACL_RATE_CFG_ACL_RATE, rate);
    REG_WR(VTSS_ANA_AC_POL_POL_ALL_CFG_POL_ACL_RATE_CFG(i),
           VTSS_F_ANA_AC_POL_POL_ALL_CFG_POL_ACL_RATE_CFG_ACL_RATE(rate));

    /* Minimum threshold, a zero rate is always closed */
    REG_WR(VTSS_ANA_AC_POL_POL_ALL_CFG_POL_ACL_THRES_CFG(i),
           VTSS_F_ANA_AC_POL_POL_ALL_CFG_POL_ACL_THRES_CFG_ACL_THRES(rate == 0U ? 0U : 1U));

    /* Frame or line rate policing */
    REG_WR(VTSS_ANA_AC_POL_POL_ALL_CFG_POL_ACL_CTRL(i),
           VTSS_F_ANA_AC_POL_POL_ALL_CFG_POL_ACL_CTRL_GAP_VALUE(20) |
               VTSS_F_ANA_AC_POL_POL_ALL_CFG_POL_ACL_CTRL_ACL_TRAFFIC_TYPE_MASK(3) |
               VTSS_F_ANA_AC_POL_POL_ALL_CFG_POL_ACL_CTRL_FRAME_RATE_ENA(conf->bit_rate_enable
                                                                             ? 0
                                                                             : 1));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_vcap_acl_sip_set(struct vtss_state_s *vtss_state, const vtss_acl_sip_idx_t idx)
{
    vtss_ip_addr_t *sip = &vtss_state->vcap.acl_sip_table[idx].sip;
    u32             i, j, addr, u;

    if (sip->type == VTSS_IP_TYPE_IPV4) {
        REG_WR(VTSS_ANA_ACL_SWAP_SIP(idx), sip->addr.ipv4);
    } else {
        for (i = 0U; i < 4U; i++) {
            addr = 0U;
            for (j = 0U; j < 4U; j++) {
                u = sip->addr.ipv6.addr[15U - 4U * i - j];
                u <<= (j * 8U);
                addr += u;
            }
            REG_WR(VTSS_ANA_ACL_SWAP_SIP(idx + i), addr);
        }
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_vcap_acl_port_conf_set(struct vtss_state_s *vtss_state,
                                        const vtss_port_no_t port_no)
{
    vtss_acl_port_conf_t *conf = &vtss_state->vcap.acl_port_conf[port_no];
    fa_vcap_data_t        vcap_data, *data = &vcap_data;
    u32                   i, addr, ip4_uc, ip4_mc, ip6_uc, ip6_mc, value;
    u32                   port = VTSS_CHIP_PORT(port_no);
    BOOL                  enable = (conf->policy_no != VTSS_ACL_POLICY_NO_NONE);
    vtss_hacl_action_t    action;
    vtss_acl_frame_key_t *k;

    /* Policy */
    REG_WRM(VTSS_ANA_CL_PORT_ID_CFG(port),
            VTSS_F_ANA_CL_PORT_ID_CFG_PAG_VAL(enable ? conf->policy_no : 0U),
            VTSS_M_ANA_CL_PORT_ID_CFG_PAG_VAL);

    /* Enable/disable IS2 lookup */
    value = (enable ? 0xfU : 0xeU);
    REG_WR(VTSS_ANA_ACL_VCAP_S2_CFG(port), VTSS_F_ANA_ACL_VCAP_S2_CFG_SEC_ENA(value));

    /* Key generation */
    for (i = 0U; i < 4U; i++) {
        k = (i == 0U ? &conf->key : &conf->lookup[i - 1U]);
        ip4_uc = (k->ipv4 == VTSS_ACL_KEY_EXT ? 2U : k->ipv4 == VTSS_ACL_KEY_DEFAULT ? 1U : 0U);
        ip6_uc = (k->ipv6 == VTSS_ACL_KEY_EXT ? 1U : k->ipv6 == VTSS_ACL_KEY_DEFAULT ? 3U : 0U);
        if (i == 3U) {
            // For lookup 3, IP4_MC/IP6_MC are fixed to IP4_VID/IP6_VID for IPMC
            ip4_mc = 3U;
            ip6_mc = 2U;
        } else {
            ip4_mc = ip4_uc;
            ip6_mc = (ip6_uc == 3U ? 4U : ip6_uc);
        }
        value =
            (VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP4_MC_KEY_SEL(ip4_mc) |
             VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP4_UC_KEY_SEL(ip4_uc) |
             VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP6_MC_KEY_SEL(ip6_mc) |
             VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP6_UC_KEY_SEL(ip6_uc) |
             VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_ARP_KEY_SEL(k->arp == VTSS_ACL_KEY_ETYPE ? 0U : 1U));
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
        value |=
            VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_ARP_7TUPLE_ENA(k->arp == VTSS_ACL_KEY_EXT ? 1U : 0U);
        value |= VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_MAC_KEY_SEL(k->etype == VTSS_ACL_KEY_EXT ? 1U : 0U);
#endif
        REG_WR(VTSS_ANA_ACL_VCAP_S2_KEY_SEL(port, i), value);
    }

    /* Setup action */
    VTSS_MEMSET(data, 0, sizeof(*data));
    fa_action_old2new(&conf->action, &action);
    data->vcap_type = VTSS_VCAP_TYPE_IS2;
    VTSS_RC(fa_is2_action_set(vtss_state, data, &action, fa_acl_port_cnt_id(port), 0));
    addr = fa_vcap_action_addr(vtss_state, data->vcap_type, port, 0U);
    return fa_vcap_entry_cmd(vtss_state, data, addr, data->type, FA_VCAP_CMD_WRITE,
                             FA_VCAP_SEL_ACTION);
}

vtss_rc vtss_cil_vcap_acl_port_cnt_get(struct vtss_state_s           *vtss_state,
                                       const vtss_port_no_t           port_no,
                                       vtss_acl_port_counter_t *const counter)
{
    u32 cnt_id = fa_acl_port_cnt_id(VTSS_CHIP_PORT(port_no));

    return fa_is2_cnt_get(vtss_state, VTSS_VCAP_TYPE_IS2, cnt_id, counter);
}

vtss_rc vtss_cil_vcap_acl_port_cnt_clear(struct vtss_state_s *vtss_state,
                                         const vtss_port_no_t port_no)
{
    u32 cnt_id = fa_acl_port_cnt_id(VTSS_CHIP_PORT(port_no));

    return fa_is2_cnt_set(vtss_state, VTSS_VCAP_TYPE_IS2, cnt_id, 0U);
}

vtss_rc vtss_cil_vcap_ace_add(struct vtss_state_s    *vtss_state,
                              const vtss_ace_id_t     ace_id,
                              const vtss_ace_t *const ace)
{
    vtss_rc                       rc;
    vtss_hace_t                   hace;
    vtss_hace_key_t              *key = &hace.key;
    vtss_port_no_t                port_no;
    const vtss_ace_frame_any_t   *any = &ace->frame.any;
    const vtss_ace_frame_etype_t *etype = &ace->frame.etype;
    const vtss_ace_frame_llc_t   *llc = &ace->frame.llc;
    const vtss_ace_frame_snap_t  *snap = &ace->frame.snap;
    const vtss_ace_frame_arp_t   *arp = &ace->frame.arp;
    const vtss_ace_frame_ipv4_t  *ipv4 = &ace->frame.ipv4;
    const vtss_ace_frame_ipv6_t  *ipv6 = &ace->frame.ipv6;

    /* Convert from ACE to HACE structure */
    VTSS_RC(vtss_hace_init(NULL, ace->type, &hace));
    hace.id = ace->id;
    for (port_no = 0U; port_no < VTSS_PORTS; port_no++) {
        key->port_list[port_no] = ace->port_list[port_no];
    }
    key->policy = ace->policy;
    key->vlan = ace->vlan;
    key->dmac_mc = ace->dmac_mc;
    key->dmac_bc = ace->dmac_bc;
    key->type_ext = ace->type_ext;
    switch (ace->type) {
    case VTSS_ACE_TYPE_ANY:
        key->dmac = any->dmac;
        key->smac = any->smac;
        break;
    case VTSS_ACE_TYPE_ETYPE:
        key->dmac = etype->dmac;
        key->smac = etype->smac;
        key->etype.etype = etype->etype;
        key->etype.data = etype->data;
        key->etype.mel = etype->mel;
        key->ptp = etype->ptp;
        break;
    case VTSS_ACE_TYPE_LLC:
        key->dmac = llc->dmac;
        key->smac = llc->smac;
        key->llc.llc = llc->llc;
        key->llc.llc_ext = llc->llc_ext;
        break;
    case VTSS_ACE_TYPE_SNAP:
        key->dmac = snap->dmac;
        key->smac = snap->smac;
        key->snap.snap = snap->snap;
        break;
    case VTSS_ACE_TYPE_ARP:
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
        key->dmac = arp->dmac;
#endif
        key->smac = arp->smac;
        key->arp.arp = arp->arp;
        key->arp.req = arp->req;
        key->arp.unknown = arp->unknown;
        key->arp.smac_match = arp->smac_match;
        key->arp.dmac_match = arp->dmac_match;
        key->arp.length = arp->length;
        key->arp.ip = arp->ip;
        key->arp.ethernet = arp->ethernet;
        key->arp.sip = arp->sip;
        key->arp.dip = arp->dip;
        break;
    case VTSS_ACE_TYPE_IPV4:
        key->dmac = ipv4->dmac;
        key->smac = ipv4->smac;
        key->ipv4.ttl = ipv4->ttl;
        key->ipv4.fragment = ipv4->fragment;
        key->ipv4.options = ipv4->options;
        key->ipv4.ds = ipv4->ds;
        key->ipv4.proto = ipv4->proto;
        key->ipv4.sip = ipv4->sip;
        key->ipv4.dip = ipv4->dip;
        key->ipv4.data = ipv4->data;
        key->ipv4.sport = ipv4->sport;
        key->ipv4.dport = ipv4->dport;
        key->ipv4.tcp_fin = ipv4->tcp_fin;
        key->ipv4.tcp_syn = ipv4->tcp_syn;
        key->ipv4.tcp_rst = ipv4->tcp_rst;
        key->ipv4.tcp_psh = ipv4->tcp_psh;
        key->ipv4.tcp_ack = ipv4->tcp_ack;
        key->ipv4.tcp_urg = ipv4->tcp_urg;
        key->ipv4.sip_smac = ipv4->sip_smac;
        key->ptp = ipv4->ptp;
        break;
    case VTSS_ACE_TYPE_IPV6:
        key->dmac = ipv6->dmac;
        key->smac = ipv6->smac;
        key->ipv6.ttl = ipv6->ttl;
        key->ipv6.ds = ipv6->ds;
        key->ipv6.proto = ipv6->proto;
        key->ipv6.sip = ipv6->sip;
        key->ipv6.dip = ipv6->dip;
        key->ipv6.data = ipv6->data;
        key->ipv6.sport = ipv6->sport;
        key->ipv6.dport = ipv6->dport;
        key->ipv6.tcp_fin = ipv6->tcp_fin;
        key->ipv6.tcp_syn = ipv6->tcp_syn;
        key->ipv6.tcp_rst = ipv6->tcp_rst;
        key->ipv6.tcp_psh = ipv6->tcp_psh;
        key->ipv6.tcp_ack = ipv6->tcp_ack;
        key->ipv6.tcp_urg = ipv6->tcp_urg;
        key->ipv6.sip_smac = ipv6->sip_smac;
        key->ptp = ipv6->ptp;
        break;
    default:
        // Empty on purpose
        break;
    }
    fa_action_old2new(&ace->action, &hace.action);
    vtss_state->vcap.lookup = ace->lookup;
    rc = vtss_cil_vcap_hace_add(vtss_state, VTSS_HACL_TYPE_IPACL, ace_id, &hace);
    vtss_state->vcap.lookup = 0U;
    return rc;
}

static u8 fa_ace_lookup_get(vtss_state_t *vtss_state, const vtss_ace_id_t ace_id)
{
    vtss_vcap_obj_t *obj = &vtss_state->vcap.is2_b.obj;
    vtss_vcap_user_t user = VTSS_IS2_USER_IPACL;

    // We just need to know if it is lookup 0/1 (IS2_A) or lookup 2/3 (IS2_B)
    if (vtss_vcap_lookup(vtss_state, obj, user, ace_id, NULL, NULL) == VTSS_RC_OK) {
        return 2U;
    }
    return 0U;
}

vtss_rc vtss_cil_vcap_ace_del(struct vtss_state_s *vtss_state, const vtss_ace_id_t ace_id)
{
    vtss_rc rc;

    /* Delete rules */
    vtss_state->vcap.lookup = fa_ace_lookup_get(vtss_state, ace_id);
    rc = vtss_cil_vcap_hace_del(vtss_state, VTSS_HACL_TYPE_IPACL, ace_id);
    vtss_state->vcap.lookup = 0U;
    return rc;
}

vtss_rc vtss_cil_vcap_ace_counter_get(struct vtss_state_s      *vtss_state,
                                      const vtss_ace_id_t       ace_id,
                                      vtss_ace_counter_t *const counter)
{
    vtss_rc rc;

    vtss_state->vcap.lookup = fa_ace_lookup_get(vtss_state, ace_id);
    rc = vtss_cil_vcap_hace_counter_get(vtss_state, VTSS_HACL_TYPE_IPACL, ace_id, counter);
    vtss_state->vcap.lookup = 0U;
    return rc;
}

vtss_rc vtss_cil_vcap_ace_counter_clear(struct vtss_state_s *vtss_state, const vtss_ace_id_t ace_id)
{
    vtss_rc rc;

    vtss_state->vcap.lookup = fa_ace_lookup_get(vtss_state, ace_id);
    rc = vtss_cil_vcap_hace_counter_clear(vtss_state, VTSS_HACL_TYPE_IPACL, ace_id);
    vtss_state->vcap.lookup = 0U;
    return rc;
}
#endif // VTSS_FEATURE_IS2

/* - ES0 ----------------------------------------------------------- */

/* (Selection, value) pair */
typedef struct {
    u32 sel;
    u32 val;
} fa_es0_sel_t;

/* ES0 tag related fields */
typedef struct {
    u32          tag_sel;
    u32          tpid_sel;
    fa_es0_sel_t vid;
    fa_es0_sel_t pcp;
    fa_es0_sel_t dei;
} fa_es0_tag_t;

static void fa_es0_tag_get(vtss_es0_action_t *action, BOOL inner, fa_es0_tag_t *tag)
{
    vtss_es0_tag_conf_t *conf;

    if (inner) {
        conf = &action->inner_tag;
        tag->tag_sel = (conf->tag == VTSS_ES0_TAG_NONE ? 0U : 1U);
    } else {
        conf = &action->outer_tag;
        tag->tag_sel = (conf->tag == VTSS_ES0_TAG_NONE  ? ES0_ACT_PUSH_OT_NONE
                        : conf->tag == VTSS_ES0_TAG_ES0 ? ES0_ACT_PUSH_OT_ES0
                                                        : ES0_ACT_PUSH_OT_PORT_ENA);
    }
    tag->tpid_sel = (conf->tpid == VTSS_ES0_TPID_C   ? ES0_ACT_TPID_SEL_C
                     : conf->tpid == VTSS_ES0_TPID_S ? ES0_ACT_TPID_SEL_S
                                                     : ES0_ACT_TPID_SEL_CUSTOM_1);
    tag->vid.sel = (conf->vid.sel ? ES0_ACT_VID_SEL_VID_ES0 : ES0_ACT_VID_SEL_CL_VID);
    tag->vid.val = (conf->vid.sel ? conf->vid.val : 0U);
    /* Mapped PCP (VTSS_ES0_PCP_MAPPED) is not supported by the device */
    tag->pcp.sel =
        (conf->pcp.sel == VTSS_ES0_PCP_CLASS ? ES0_ACT_PCP_SEL_CL_PCP : ES0_ACT_PCP_SEL_PCP_ES0);
    tag->pcp.val = conf->pcp.val;
    tag->dei.sel = (conf->dei.sel == VTSS_ES0_DEI_CLASS ? ES0_ACT_DEI_SEL_CL_DEI
                    : conf->dei.sel == VTSS_ES0_DEI_ES0 ? ES0_ACT_DEI_SEL_DEI_ES0
                                                        : ES0_ACT_DEI_SEL_MAPPED);
    tag->dei.val = (conf->dei.val ? 1U : 0U);
}

typedef struct {
    u32 idx;
    u32 res;
    u32 key;
    u32 act;
} fa_es0_map_t;

#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
static BOOL fa_es0_map_update(vtss_state_t            *vtss_state,
                              vtss_qos_egress_map_id_t map_id,
                              fa_es0_map_t            *map)
{
    VTSS_MEMSET(map, 0, sizeof(*map));
    if (map_id < VTSS_QOS_EGRESS_MAP_IDS) {
        const vtss_qos_map_adm_t *const m = &vtss_state->qos.emap;

        map->idx = m->id.entry[map_id].ix; // Index bits 11:3 in VCAP_ES0 MAP_n_IDX

        if (map->idx == VTSS_QOS_EGRESS_MAP_ID_NONE) {
            map->idx = 0;
            return FALSE; // Trying to use an undefined map
        }

        map->res = m->id.entry[map_id].res; // 0 = Resource A, 1 = Resource B

        switch (m->ix[map->res]
                    .entry[map->idx]
                    .key) { // Remap to index bits 2:0 in VCAP_ES0 MAP_n_KEY
        case VTSS_QOS_EGRESS_MAP_KEY_COSID:       map->key = 13; break;
        case VTSS_QOS_EGRESS_MAP_KEY_COSID_DPL:   map->key = 14; break;
        case VTSS_QOS_EGRESS_MAP_KEY_DSCP:        map->key = 2; break;
        case VTSS_QOS_EGRESS_MAP_KEY_DSCP_DPL:    map->key = 3; break;
        case VTSS_QOS_EGRESS_MAP_KEY_MPLS_TC:     map->key = 8; break;
        case VTSS_QOS_EGRESS_MAP_KEY_MPLS_TC_DPL: map->key = 9; break;
        default:                                  VTSS_E("illegal egress map key"); return FALSE;
        }

        map->act = m->ix[map->res].entry[map->idx].flags; // Actions from configuration defined by
                                                          // VTSS_QOS_EGRESS_MAP_ACTION_xxxx
        return TRUE;
    }
    return FALSE;
}
#endif // VTSS_FEATURE_QOS_EGRESS_MAP

static vtss_rc fa_es0_action_update(vtss_state_t    *vtss_state,
                                    fa_vcap_data_t  *data,
                                    vtss_es0_data_t *es0)
{
    vtss_es0_action_t *action = &es0->entry->action;
    fa_es0_map_t       map = {0U};
#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
    vtss_qos_egress_map_id_t map_id;
#endif
    u32          dscp_sel = ES0_ACT_DSCP_SEL_PORT;
    fa_es0_tag_t tag;

    fa_es0_tag_get(action, FALSE, &tag);
#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
    map_id =
        (es0->flags & VTSS_ES0_FLAG_MAP_ID_OT ? es0->map_id_ot
         : es0->flags & VTSS_ES0_FLAG_OT_QOS  ? vtss_state->qos.port_conf[es0->port_no].egress_map
                                              : VTSS_QOS_EGRESS_MAP_ID_NONE);

    VTSS_I("ot map: %u", map_id);
    if (fa_es0_map_update(vtss_state, map_id, &map)) {
        /* Outer tag map ID used */
        if ((map.act & VTSS_QOS_EGRESS_MAP_ACTION_PCP) &&
            (es0->flags & (VTSS_ES0_FLAG_MAP_OT_PCP | VTSS_ES0_FLAG_OT_PCP))) {
            tag.pcp.sel = (map.res ? ES0_ACT_PCP_SEL_MAP_2 : ES0_ACT_PCP_SEL_MAP_0);
        }
        if ((map.act & VTSS_QOS_EGRESS_MAP_ACTION_DEI) &&
            (es0->flags & (VTSS_ES0_FLAG_MAP_OT_DEI | VTSS_ES0_FLAG_OT_DEI))) {
            tag.dei.sel = (map.res ? ES0_ACT_DEI_SEL_MAP_2 : ES0_ACT_DEI_SEL_MAP_0);
        }
        if (map.act & VTSS_QOS_EGRESS_MAP_ACTION_DSCP) {
            dscp_sel = (map.res ? ES0_ACT_DSCP_SEL_MAP_2 : ES0_ACT_DSCP_SEL_MAP_0);
        }
    }
#endif
    FA_ACT_SET(ES0, ES0_TAG_A_PCP_SEL, tag.pcp.sel);
    FA_ACT_SET(ES0, ES0_TAG_A_DEI_SEL, tag.dei.sel);
    FA_ACT_SET(ES0, ES0_MAP_0_IDX, map.idx);
    FA_ACT_SET(ES0, ES0_MAP_0_KEY, map.key);
    FA_ACT_SET(ES0, ES0_MAP_2_IDX, map.idx);
    FA_ACT_SET(ES0, ES0_MAP_2_KEY, map.key);
    FA_ACT_SET(ES0, ES0_DSCP_SEL, dscp_sel);
    FA_ACT_SET(ES0, ES0_ESDX_BASE,
               es0->esdx > 0U ? es0->esdx : 1U); // Avoid using esdx_base 0 as default

    fa_es0_tag_get(action, TRUE, &tag);
#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
    map_id =
        (es0->flags & VTSS_ES0_FLAG_MAP_ID_IT ? es0->map_id_it
         : es0->flags & VTSS_ES0_FLAG_IT_QOS  ? vtss_state->qos.port_conf[es0->port_no].egress_map
                                              : VTSS_QOS_EGRESS_MAP_ID_NONE);
    VTSS_I("it map: %u", map_id);
    if (fa_es0_map_update(vtss_state, map_id, &map)) {
        /* Inner tag map ID used */
        if ((map.act & VTSS_QOS_EGRESS_MAP_ACTION_PCP) &&
            (es0->flags & (VTSS_ES0_FLAG_MAP_IT_PCP | VTSS_ES0_FLAG_IT_PCP))) {
            tag.pcp.sel = (map.res ? ES0_ACT_PCP_SEL_MAP_3 : ES0_ACT_PCP_SEL_MAP_1);
        }
        if ((map.act & VTSS_QOS_EGRESS_MAP_ACTION_DEI) &&
            (es0->flags & (VTSS_ES0_FLAG_MAP_IT_DEI | VTSS_ES0_FLAG_IT_DEI))) {
            tag.dei.sel = (map.res ? ES0_ACT_DEI_SEL_MAP_3 : ES0_ACT_DEI_SEL_MAP_1);
        }
    }
#endif
    FA_ACT_SET(ES0, ES0_TAG_B_PCP_SEL, tag.pcp.sel);
    FA_ACT_SET(ES0, ES0_TAG_B_DEI_SEL, tag.dei.sel);
    FA_ACT_SET(ES0, ES0_MAP_1_IDX, map.idx);
    FA_ACT_SET(ES0, ES0_MAP_1_KEY, map.key);
    FA_ACT_SET(ES0, ES0_MAP_3_IDX, map.idx);
    FA_ACT_SET(ES0, ES0_MAP_3_KEY, map.key);
    /* TBD_MPLS: TC_SEL setup */

    return VTSS_RC_OK;
}

static void fa_es0_outer_tag_update(vtss_state_t   *vtss_state,
                                    fa_vcap_data_t *data,
                                    fa_es0_tag_t   *tag)
{
    FA_ACT_SET(ES0, ES0_PUSH_OUTER_TAG, tag->tag_sel);
    FA_ACT_SET(ES0, ES0_TAG_A_TPID_SEL, tag->tpid_sel);
    FA_ACT_SET(ES0, ES0_TAG_A_VID_SEL, tag->vid.sel);
    FA_ACT_SET(ES0, ES0_VID_A_VAL, tag->vid.val);
    FA_ACT_SET(ES0, ES0_TAG_A_PCP_SEL, tag->pcp.sel);
    FA_ACT_SET(ES0, ES0_PCP_A_VAL, tag->pcp.val);
    FA_ACT_SET(ES0, ES0_TAG_A_DEI_SEL, tag->dei.sel);
    FA_ACT_SET(ES0, ES0_DEI_A_VAL, tag->dei.val);
}

static vtss_rc fa_es0_entry_add(vtss_state_t     *vtss_state,
                                vtss_vcap_idx_t  *idx,
                                vtss_vcap_data_t *vcap_data,
                                u32               counter)
{
    fa_vcap_data_t     fa_data, *data = &fa_data;
    vtss_es0_data_t   *es0 = &vcap_data->u.es0;
    vtss_es0_key_t    *key = &es0->entry->key;
    vtss_es0_action_t *action = &es0->entry->action;
    fa_es0_tag_t       tag;
    u32                addr, mip_idx = 0U;

    VTSS_MEMSET(data, 0, sizeof(*data));
    data->vcap_type = VTSS_VCAP_TYPE_ES0;
    data->tg = FA_VCAP_TG_X1;
    data->type = FA_VCAP_TG_X1;
    addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, idx);
    VTSS_I("row: %u, col: %u, addr: %u", idx->row, idx->col, addr);

    /* Key fields */
    FA_KEY_SET(ES0, X1_TYPE, ES0_X1_TYPE_ISDX, fa_u32_mask(ES0_KL_X1_TYPE));
    if (key->port_no != VTSS_PORT_NO_NONE) {
        FA_KEY_SET(ES0, X1_EGR_PORT, VTSS_CHIP_PORT(key->port_no), fa_u32_mask(ES0_KL_X1_EGR_PORT));
    }
    FA_BIT_SET(ES0, X1_SERVICE_FRM, key->isdx_neq0);
    FA_KEY_SET(ES0, ISDX_ISDX, key->data.isdx.isdx,
               key->data.isdx.isdx_enable ? fa_u32_mask(ES0_KL_ISDX_ISDX) : 0U);
    FA_KEY_SET(ES0, X1_XVID, key->data.vid.vid,
               key->data.vid.vid == VTSS_VID_ALL || key->vid_any ? 0U
                                                                 : fa_u32_mask(ES0_KL_X1_XVID));
    FA_BIT_SET(ES0, X1_OAM_Y1731, key->oam);
    FA_KEY_SET(ES0, X1_OAM_MEL_FLAGS, key->mel.value, key->mel.mask);

    /* Action fields */
    /* Outer tag */
    vtss_cmn_es0_action_get(vtss_state, es0);
    fa_es0_tag_get(action, FALSE, &tag);
    fa_es0_outer_tag_update(vtss_state, data, &tag);

    /* Inner tag */
    fa_es0_tag_get(action, TRUE, &tag);
    FA_ACT_SET(ES0, ES0_PUSH_INNER_TAG, tag.tag_sel);
    FA_ACT_SET(ES0, ES0_TAG_B_TPID_SEL, tag.tpid_sel);
    FA_ACT_SET(ES0, ES0_TAG_B_VID_SEL, tag.vid.sel);
    FA_ACT_SET(ES0, ES0_VID_B_VAL, tag.vid.val);
    FA_ACT_SET(ES0, ES0_TAG_B_PCP_SEL, tag.pcp.sel);
    FA_ACT_SET(ES0, ES0_PCP_B_VAL, tag.pcp.val);
    FA_ACT_SET(ES0, ES0_TAG_B_DEI_SEL, tag.dei.sel);
    FA_ACT_SET(ES0, ES0_DEI_B_VAL, tag.dei.val);

    FA_ACT_SET(ES0, ES0_POP_VAL, action->pop_cnt);
    fa_act_ena_set(data, ES0_AO_ES0_OAM_MEP_IDX_VLD, ES0_AO_ES0_OAM_MEP_IDX, ES0_AL_ES0_OAM_MEP_IDX,
                   action->mep_idx_enable, action->mep_idx);
    FA_ACT_SET(ES0, ES0_ESDX_COSID_OFFSET, action->esdx_cosid_offset);
#if defined(VTSS_FEATURE_VOP)
    mip_idx = vtss_fa_voi_idx_to_mip_idx(vtss_state, action->voi_idx);
#endif
    FA_ACT_SET(ES0, ES0_MIP_IDX, mip_idx);
    FA_ACT_SET(ES0, ES0_FWD_SEL, action->forward_sel);
    FA_ACT_SET(ES0, ES0_PIPELINE_PT, action->pipe_pt);
    FA_ACT_SET(ES0, ES0_CPU_QU, action->cpu_queue);
    FA_ACT_SET(ES0, ES0_INDEPENDENT_MEL_ENA, action->independent_mel);
    FA_ACT_SET(ES0, ES0_PIPELINE_ACT, action->pipe_act);
    FA_ACT_SET(ES0, ES0_SWAP_MACS_ENA, action->mac_swap_enable);

#if defined(VTSS_FEATURE_FRER)
    if (vtss_state->vtss_features[FEATURE_FRER]) {
        FA_ACT_SET(ES0, ES0_RTAG_POP_ENA, action->rtag.pop);
        FA_ACT_SET(ES0, ES0_RTAG_PUSH_SEL, action->rtag.sel);
    }
#endif

    /* Update action fields based on egress QoS mapping */
    VTSS_RC(fa_es0_action_update(vtss_state, data, es0));

    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE, FA_VCAP_SEL_ALL);
}

static vtss_rc fa_es0_entry_del(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx)
{
    return fa_vcap_entry_del(vtss_state, VTSS_VCAP_TYPE_ES0, idx);
}

static vtss_rc fa_es0_entry_move(vtss_state_t *vtss_state, vtss_vcap_idx_t *idx, u32 count, BOOL up)
{
    return fa_vcap_entry_move(vtss_state, VTSS_VCAP_TYPE_ES0, idx, count, up);
}

static vtss_rc fa_es0_entry_get(vtss_state_t    *vtss_state,
                                vtss_vcap_idx_t *idx,
                                u32             *counter,
                                BOOL             clear)
{
    return fa_vcap_entry_get(vtss_state, VTSS_VCAP_TYPE_ES0, idx, counter, clear);
}

/* Update outer tag TPID for ES0 entry if VLAN port type has changed */
vtss_rc vtss_cil_vcap_es0_entry_update(struct vtss_state_s *vtss_state,
                                       vtss_vcap_idx_t     *idx,
                                       vtss_es0_data_t     *es0)
{
#if VTSS_OPT_TRACE
    const fa_vcap_props_t *vcap = &fa_vcap_info[FA_VCAP_ES0];
#endif
    fa_vcap_data_t     fa_data, *data = &fa_data;
    vtss_es0_action_t *action = &es0->entry->action;
    fa_es0_tag_t       tag;
    u32                addr;

    data->vcap_type = VTSS_VCAP_TYPE_ES0;
    data->tg = FA_VCAP_TG_X1;
    addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, idx);
    VTSS_I("%s, row: %u, col: %u, addr: %u, port_no: %u, flags: 0x%x", vcap->name, idx->row,
           idx->col, addr, es0->port_no, es0->flags);

    /* Read action */
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_ACTION));

    /* Update action fields */
    fa_es0_tag_get(action, FALSE, &tag);
    if ((es0->flags & VTSS_ES0_FLAG_OT_UVID) > 0U) {
        FA_ACT_SET(ES0, ES0_PUSH_OUTER_TAG, tag.tag_sel);
    }
    if ((es0->flags & VTSS_ES0_FLAG_OT_TPID) > 0U) {
        FA_ACT_SET(ES0, ES0_TAG_A_TPID_SEL, tag.tpid_sel);
    }
    if ((es0->flags & VTSS_ES0_FLAG_OT_PCP) > 0U) {
        FA_ACT_SET(ES0, ES0_PCP_A_VAL, tag.pcp.val);
    }
    if ((es0->flags & VTSS_ES0_FLAG_OT_DEI) > 0U) {
        FA_ACT_SET(ES0, ES0_DEI_A_VAL, tag.dei.val);
    }
    fa_es0_tag_get(action, TRUE, &tag);
    if ((es0->flags & VTSS_ES0_FLAG_IT_UVID) > 0U) {
        FA_ACT_SET(ES0, ES0_PUSH_INNER_TAG, tag.tag_sel);
    }
    if ((es0->flags & VTSS_ES0_FLAG_IT_TPID) > 0U) {
        FA_ACT_SET(ES0, ES0_TAG_B_TPID_SEL, tag.tpid_sel);
    }
    if ((es0->flags & VTSS_ES0_FLAG_IT_PCP) > 0U) {
        FA_ACT_SET(ES0, ES0_PCP_B_VAL, tag.pcp.val);
    }
    if ((es0->flags & VTSS_ES0_FLAG_IT_DEI) > 0U) {
        FA_ACT_SET(ES0, ES0_DEI_B_VAL, tag.dei.val);
    }

    /* Update action fields based on egress QoS mapping */
    VTSS_RC(fa_es0_action_update(vtss_state, data, es0));

    /* Write action */
    return fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                             FA_VCAP_SEL_ACTION);
}

vtss_rc vtss_fa_vcap_port_update(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    fa_vcap_data_t vcap_data, *data = &vcap_data;
    u32            addr, port = VTSS_CHIP_PORT(port_no), dscp_sel = ES0_ACT_DSCP_SEL_PORT;
    fa_es0_map_t   map = {0U};
#if VTSS_OPT_TRACE
    vtss_qos_egress_map_id_t map_id = 0;
#endif
    fa_es0_tag_t           tag;
    vtss_vlan_port_conf_t *conf = &vtss_state->l2.vlan_port_conf[port_no];
    u32                    tag_sel = ES0_ACT_PUSH_OT_PORT_ENA;

    /* Egress QoS map setup using ES0 default action */
#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
    map_id = vtss_state->qos.port_conf[port_no].egress_map;
#endif
    VTSS_MEMSET(data, 0, sizeof(*data));
    data->vcap_type = VTSS_VCAP_TYPE_ES0;
    addr = fa_vcap_action_addr(vtss_state, data->vcap_type, port, 0U);
    VTSS_I("port_no: %u, port: %u, addr: %u, map: %u", port_no, port, addr, map_id);
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, FA_VCAP_TG_X1, FA_VCAP_CMD_READ,
                              FA_VCAP_SEL_ACTION));
    data->type = FA_VCAP_TG_X1;

    /* Setup TAG_C */
    VTSS_MEMSET(&tag, 0, sizeof(tag));
#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
    if (fa_es0_map_update(vtss_state, map_id, &map)) {
        VTSS_I("map_act: %u", map.act);
        /* Egress QoS map used, push TAG_C */
        if (conf->untagged_vid != VTSS_VID_ALL) {
            tag.tag_sel = 3;
            tag.vid.val = conf->untagged_vid;
            tag.tpid_sel = (conf->port_type == VTSS_VLAN_PORT_TYPE_S   ? ES0_ACT_TPID_SEL_S
                            : conf->port_type == VTSS_VLAN_PORT_TYPE_C ? ES0_ACT_TPID_SEL_C
                                                                       : ES0_ACT_TPID_SEL_CUSTOM_1);
            if (map.act & VTSS_QOS_EGRESS_MAP_ACTION_PCP) {
                tag.pcp.sel = (map.res ? ES0_ACT_PCP_SEL_MAP_2 : ES0_ACT_PCP_SEL_MAP_0);
            }
            if (map.act & VTSS_QOS_EGRESS_MAP_ACTION_DEI) {
                tag.dei.sel = (map.res ? ES0_ACT_DEI_SEL_MAP_2 : ES0_ACT_DEI_SEL_MAP_0);
            }
        }
        if (map.act & VTSS_QOS_EGRESS_MAP_ACTION_DSCP) {
            dscp_sel = (map.res ? ES0_ACT_DSCP_SEL_MAP_2 : ES0_ACT_DSCP_SEL_MAP_0);
        }
        tag_sel = ES0_ACT_PUSH_OT_NONE;
    }
#endif
    FA_ACT_SET(ES0, ES0_UNTAG_VID_ENA, conf->untagged_vid == VTSS_VID_NULL ? 0 : 1);
    FA_ACT_SET(ES0, ES0_PUSH_CUSTOMER_TAG, tag.tag_sel);
    FA_ACT_SET(ES0, ES0_TAG_C_TPID_SEL, tag.tpid_sel);
    FA_ACT_SET(ES0, ES0_TAG_C_VID_SEL, tag.vid.sel);
    FA_ACT_SET(ES0, ES0_VID_C_VAL, tag.vid.val);
    FA_ACT_SET(ES0, ES0_TAG_C_PCP_SEL, tag.pcp.sel);
    FA_ACT_SET(ES0, ES0_PCP_C_VAL, tag.pcp.val);
    FA_ACT_SET(ES0, ES0_TAG_C_DEI_SEL, tag.dei.sel);
    FA_ACT_SET(ES0, ES0_DEI_C_VAL, tag.dei.val);

    /* Setup TAG_A */
    VTSS_MEMSET(&tag, 0, sizeof(tag));
    tag.tag_sel = tag_sel;
    fa_es0_outer_tag_update(vtss_state, data, &tag);

    FA_ACT_SET(ES0, ES0_MAP_0_IDX, map.idx);
    FA_ACT_SET(ES0, ES0_MAP_0_KEY, map.key);
    FA_ACT_SET(ES0, ES0_MAP_2_IDX, map.idx);
    FA_ACT_SET(ES0, ES0_MAP_2_KEY, map.key);
    FA_ACT_SET(ES0, ES0_DSCP_SEL, dscp_sel);
    FA_ACT_SET(ES0, ES0_ESDX_BASE, 1);
    FA_ACT_SET(ES0, ES0_INDEPENDENT_MEL_ENA,
               1); // By default, get Port VOE to see frames as data frames

    return fa_vcap_entry_cmd(vtss_state, data, addr, data->type, FA_VCAP_CMD_WRITE,
                             FA_VCAP_SEL_ACTION);
}

static void fa_debug_es0_tag(const char     *name,
                             fa_vcap_data_t *data,
                             u32             tpid_sel,
                             u32             vid_sel,
                             u32             pcp_sel,
                             u32             dei_sel,
                             u32             vid_val,
                             u32             pcp_val,
                             u32             dei_val)
{
    lmu_ss_t     *ss = data->ss;
    u32           x;
    lmu_fmt_buf_t buf;
    const char   *str;

    x = fa_act_get(data, tpid_sel, ES0_AL_ES0_TAG_A_TPID_SEL);
    str = (x == ES0_ACT_TPID_SEL_C          ? "c"
           : x == ES0_ACT_TPID_SEL_S        ? "s"
           : x == ES0_ACT_TPID_SEL_CUSTOM_1 ? "c1"
           : x == ES0_ACT_TPID_SEL_CUSTOM_2 ? "c2"
           : x == ES0_ACT_TPID_SEL_CUSTOM_3 ? "c3"
           : x == ES0_ACT_TPID_SEL_INGRESS  ? "ingress"
                                            : "?");
    pr("tpid_%s_sel:%u (%s) ", name, x, str);

    VTSS_FMT(buf, "vid_%s", name);
    x = fa_act_get(data, vid_sel, ES0_AL_ES0_TAG_A_VID_SEL);
    str = (x == ES0_ACT_VID_SEL_CL_VID    ? "cl_vid"
           : x == ES0_ACT_VID_SEL_VID_ES0 ? "vid"
           : x == ES0_ACT_VID_SEL_GVID    ? "gvid"
                                          : "?");
    pr("%s_sel:%u (%s) ", &buf, x, str);
    fa_debug_action(data, buf.s, vid_val, ES0_AL_ES0_VID_A_VAL);
    pr("\n");

    VTSS_FMT(buf, "pcp_%s", name);
    x = fa_act_get(data, pcp_sel, ES0_AL_ES0_TAG_A_PCP_SEL);
    str = (x == ES0_ACT_PCP_SEL_CL_PCP    ? "cl-pcp"
           : x == ES0_ACT_PCP_SEL_PCP_ES0 ? "es0"
           : x == ES0_ACT_PCP_SEL_POPPED  ? "popped"
           : x == ES0_ACT_PCP_SEL_MAP_0   ? "map_0"
           : x == ES0_ACT_PCP_SEL_MAP_1   ? "map_1"
           : x == ES0_ACT_PCP_SEL_MAP_2   ? "map_3"
           : x == ES0_ACT_PCP_SEL_MAP_3   ? "map_3"
                                          : "?");
    pr("%s_sel:%u (%s) ", &buf, x, str);
    fa_debug_action(data, buf.s, pcp_val, ES0_AL_ES0_PCP_A_VAL);

    VTSS_FMT(buf, "dei_%s", name);
    x = fa_act_get(data, dei_sel, ES0_AL_ES0_TAG_A_DEI_SEL);
    str = (x == ES0_ACT_DEI_SEL_CL_DEI    ? "cl-dei"
           : x == ES0_ACT_DEI_SEL_DEI_ES0 ? "es0"
           : x == ES0_ACT_DEI_SEL_MAPPED  ? "mapped"
           : x == ES0_ACT_DEI_SEL_POPPED  ? "popped"
           : x == ES0_ACT_DEI_SEL_MAP_0   ? "map_0"
           : x == ES0_ACT_DEI_SEL_MAP_1   ? "map_1"
           : x == ES0_ACT_DEI_SEL_MAP_2   ? "map_2"
           : x == ES0_ACT_DEI_SEL_MAP_3   ? "map_3"
                                          : "?");
    pr("%s_sel:%u (%s) ", &buf, x, str);
    fa_debug_action(data, buf.s, dei_val, ES0_AL_ES0_DEI_A_VAL);
    pr("\n");
}

static const vtss_vcap_dbg_t fa_es0_dbg_act[] = {
    FA_DBG_VCAP_ACT(ES0, "pop_val", ES0_POP_VAL),
    FA_DBG_VCAP_ACT(ES0, "dscp_sel", ES0_DSCP_SEL),
    FA_DBG_VCAP_ACT(ES0, "dscp_val", ES0_DSCP_VAL),
    FA_DBG_VCAP_ACT(ES0, "pop_cnt", ES0_POP_CNT),
    FA_DBG_VCAP_ACT(ES0, "rtag_pop", ES0_RTAG_POP_ENA),
    FA_DBG_VCAP_ACT_NL(ES0, "rtag_push", ES0_RTAG_PUSH_SEL),
    FA_DBG_VCAP_ACT(ES0, "esdx_base", ES0_ESDX_BASE),
    FA_DBG_VCAP_ACT_BITS_NL(ES0, "esdx_cosid_offs", ES0_ESDX_COSID_OFFSET),
    FA_DBG_VCAP_ACT(ES0, "map_0_idx", ES0_MAP_0_IDX),
    FA_DBG_VCAP_ACT(ES0, "map_1_idx", ES0_MAP_1_IDX),
    FA_DBG_VCAP_ACT(ES0, "map_2_idx", ES0_MAP_2_IDX),
    FA_DBG_VCAP_ACT_NL(ES0, "map_3_idx", ES0_MAP_3_IDX),
    FA_DBG_VCAP_ACT(ES0, "map_0_key", ES0_MAP_0_KEY),
    FA_DBG_VCAP_ACT(ES0, "map_1_key", ES0_MAP_1_KEY),
    FA_DBG_VCAP_ACT(ES0, "map_2_key", ES0_MAP_2_KEY),
    FA_DBG_VCAP_ACT_NL(ES0, "map_3_key", ES0_MAP_3_KEY),
    FA_DBG_VCAP_ACT_ENA(ES0, "mep_idx", ES0_OAM_MEP_IDX_VLD, ES0_OAM_MEP_IDX),
    FA_DBG_VCAP_ACT(ES0, "oam_indep_mel_ena", ES0_INDEPENDENT_MEL_ENA),
    FA_DBG_VCAP_ACT(ES0, "mip_idx", ES0_MIP_IDX),
    FA_DBG_VCAP_ACT_NL(ES0, "fwd_sel", ES0_FWD_SEL),
    FA_DBG_VCAP_ACT(ES0, "cpu_qu", ES0_CPU_QU),
    FA_DBG_VCAP_ACT(ES0, "pipeline_pt", ES0_PIPELINE_PT),
    FA_DBG_VCAP_ACT(ES0, "pipeline_act", ES0_PIPELINE_ACT),
    FA_DBG_VCAP_ACT(ES0, "swap_macs_ena", ES0_SWAP_MACS_ENA),
};

static const vtss_vcap_dbg_t fa_es0_dbg_key[] = {
    FA_DBG_VCAP_BITS(ES0, "cosid", X1_COSID),
    FA_DBG_VCAP_BITS(ES0, "tpid", X1_TPID),
    FA_DBG_VCAP_BITS(ES0, "color", X1_COLOR),
    FA_DBG_VCAP_BITS(ES0, "service_frm", X1_SERVICE_FRM),
    FA_DBG_VCAP_BITS_NL(ES0, "prot_active", X1_PROT_ACTIVE),
    FA_DBG_VCAP_BITS(ES0, "encap_id_ena", X1_ENCAP_ID_ENA),
    FA_DBG_VCAP_BITS(ES0, "oam_y1731", X1_OAM_Y1731),
    FA_DBG_VCAP_BITS_NL(ES0, "oam_mel_flags", X1_OAM_MEL_FLAGS),
};

static vtss_rc fa_debug_es0(vtss_state_t *vtss_state, fa_vcap_data_t *data)
{
    lmu_ss_t   *ss = data->ss;
    u32         x, type;
    i32         i;
    const char *str;

    if (data->is_action) {
        FA_DEBUG_ACT(ES0, "push_outer", ES0_PUSH_OUTER_TAG);
        x = fa_act_get(data, ES0_AO_ES0_PUSH_OUTER_TAG, ES0_AL_ES0_PUSH_OUTER_TAG);
        str = (x == ES0_ACT_PUSH_OT_PORT_ENA ? "port"
               : x == ES0_ACT_PUSH_OT_ES0    ? "tag_a"
               : x == ES0_ACT_PUSH_OT_PORT   ? "port_force"
                                             : "none");
        pr("(%s) ", str);
        FA_DEBUG_ACT(ES0, "push_inner", ES0_PUSH_INNER_TAG);
        x = fa_act_get(data, ES0_AO_ES0_PUSH_INNER_TAG, ES0_AL_ES0_PUSH_INNER_TAG);
        pr("(%s) ", x > 0U ? "tag_b" : "none");
        FA_DEBUG_ACT(ES0, "push_tag_c", ES0_PUSH_CUSTOMER_TAG);
        x = fa_act_get(data, ES0_AO_ES0_PUSH_CUSTOMER_TAG, ES0_AL_ES0_PUSH_CUSTOMER_TAG);
        pr("(%s) ", x > 0U ? "push" : "none");
        FA_DEBUG_ACT(ES0, "untag_vid_ena", ES0_UNTAG_VID_ENA);
        pr("\n");
        fa_debug_es0_tag("a", data, ES0_AO_ES0_TAG_A_TPID_SEL, ES0_AO_ES0_TAG_A_VID_SEL,
                         ES0_AO_ES0_TAG_A_PCP_SEL, ES0_AO_ES0_TAG_A_DEI_SEL, ES0_AO_ES0_VID_A_VAL,
                         ES0_AO_ES0_PCP_A_VAL, ES0_AO_ES0_DEI_A_VAL);
        fa_debug_es0_tag("b", data, ES0_AO_ES0_TAG_B_TPID_SEL, ES0_AO_ES0_TAG_B_VID_SEL,
                         ES0_AO_ES0_TAG_B_PCP_SEL, ES0_AO_ES0_TAG_B_DEI_SEL, ES0_AO_ES0_VID_B_VAL,
                         ES0_AO_ES0_PCP_B_VAL, ES0_AO_ES0_DEI_B_VAL);
        fa_debug_es0_tag("c", data, ES0_AO_ES0_TAG_C_TPID_SEL, ES0_AO_ES0_TAG_C_VID_SEL,
                         ES0_AO_ES0_TAG_C_PCP_SEL, ES0_AO_ES0_TAG_C_DEI_SEL, ES0_AO_ES0_VID_C_VAL,
                         ES0_AO_ES0_PCP_C_VAL, ES0_AO_ES0_DEI_C_VAL);
        FA_DBG_VCAP(fa_es0_dbg_act);
        pr("\ncnt: %u", data->counter);
        return VTSS_RC_OK;
    }
    type = fa_entry_bs_get(data, ES0_KO_X1_TYPE, ES0_KL_X1_TYPE);
    FA_DEBUG_BITS(ES0, "type", X1_TYPE);
    i = (i32)type;
    pr("(%s) ", i == ES0_X1_TYPE_ISDX ? "isdx" : "vid");
    FA_DEBUG_BITS(ES0, "egr_port", X1_EGR_PORT);
    FA_DEBUG_BITS(ES0, "xvid", X1_XVID);
    if (i == ES0_X1_TYPE_ISDX) {
        FA_DEBUG_BITS(ES0, "isdx", ISDX_ISDX);
    } else {
        FA_DEBUG_BITS(ES0, "gvid", VID_GVID);
    }
    pr("\n");
    FA_DBG_VCAP(fa_es0_dbg_key);
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_debug_es0(vtss_state_t                  *vtss_state,
                          lmu_ss_t                      *ss,
                          const vtss_debug_info_t *const info)
{
    vtss_fa_debug_reg_header(ss, "REW");
    vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_REW_ES0_CTRL), "ES0_CTRL");
    pr("\n");

    return fa_debug_vcap(vtss_state, VTSS_VCAP_TYPE_ES0, ss, info, fa_debug_es0);
}

vtss_rc vtss_cil_vcap_es0_esdx_update(struct vtss_state_s *vtss_state,
                                      const u16            esdx_old,
                                      const u16            esdx_new)
{
#if VTSS_OPT_TRACE
    const fa_vcap_props_t *vcap = &fa_vcap_info[FA_VCAP_ES0];
#endif
    fa_vcap_data_t     fa_data, *data = &fa_data;
    u32                addr;
    vtss_vcap_obj_t   *obj = &vtss_state->vcap.es0.obj;
    vtss_es0_data_t   *es0;
    vtss_vcap_idx_t    idx;
    vtss_vcap_entry_t *cur;

    data->vcap_type = VTSS_VCAP_TYPE_ES0;
    data->tg = FA_VCAP_TG_X1;
    VTSS_MEMSET(&idx, 0, sizeof(idx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        es0 = &cur->data.u.es0;
        if (es0->esdx == esdx_old) {
            es0->esdx = esdx_new;

            addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, &idx);
            VTSS_I("%s, row: %u, col: %u, addr: %u, esdx: %u", vcap->name, idx.row, idx.col, addr,
                   esdx_new);

            /* Read action */
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ,
                                      FA_VCAP_SEL_ACTION));

            /* Update action fields */
            FA_ACT_SET(ES0, ES0_ESDX_BASE,
                       es0->esdx > 0U ? es0->esdx : 1U); // Avoid using esdx_base 0 as default

            /* Write action */
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                                      FA_VCAP_SEL_ACTION));
        }
        idx.row++;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_vcap_es0_eflow_update(struct vtss_state_s  *vtss_state,
                                       const vtss_eflow_id_t flow_id)
{
#if VTSS_OPT_TRACE
    const fa_vcap_props_t *vcap = &fa_vcap_info[FA_VCAP_ES0];
#endif
    fa_vcap_data_t      fa_data, *data = &fa_data;
    u32                 addr;
    vtss_vcap_obj_t    *obj = &vtss_state->vcap.es0.obj;
    vtss_es0_data_t    *es0;
    vtss_vcap_idx_t     idx;
    vtss_vcap_entry_t  *cur;
    vtss_eflow_entry_t *eflow = vtss_eflow_lookup(vtss_state, flow_id);
    vtss_xstat_entry_t *stat;
    u32                 cosid, mep_idx = 0U, mip_idx = 0U, offs, cosid_offset = 0U;
    u16                 esdx = 0U;
    BOOL                mep_ena = FALSE, indep_mel = FALSE;

    VTSS_D("Enter");

#if defined(VTSS_FEATURE_VOP_V2)
    indep_mel = TRUE;
#endif
    if (eflow != NULL) {
#if defined(VTSS_FEATURE_VOP)
        /* Do not point to a Port VOE */
        if (eflow->conf.voe_idx < VTSS_PORT_VOE_BASE_IDX) {
            mep_ena = TRUE;
            mep_idx = eflow->conf.voe_idx;
        }
        if (eflow->conf.voi_idx != VTSS_VOI_IDX_NONE) {
            mip_idx = vtss_fa_voi_idx_to_mip_idx(vtss_state, eflow->conf.voi_idx);
        }
#endif
#if defined(VTSS_FEATURE_VOP_V2)
        indep_mel = (eflow->conf.voe_idx == VTSS_VOE_IDX_NONE ? TRUE : FALSE);
#endif
        if (eflow->conf.cnt_enable) {
            if ((stat = vtss_estat_lookup(vtss_state, eflow->conf.cnt_id)) != NULL) {
                esdx = stat->idx;
                for (cosid = 0U; cosid < 8U; cosid++) {
                    if (cosid < stat->cnt) {
                        offs = cosid;
                    } else {
                        offs = stat->cnt;
                        offs--;
                    }
                    offs <<= (cosid * 3U);
                    cosid_offset |= offs;
                }
            }
        }
    }

    data->vcap_type = VTSS_VCAP_TYPE_ES0;
    data->tg = FA_VCAP_TG_X1;
    VTSS_MEMSET(&idx, 0, sizeof(idx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        es0 = &cur->data.u.es0;
        if (es0->flow_id == flow_id) {
            es0->esdx = esdx;
            addr = fa_vcap_entry_addr(vtss_state, data->vcap_type, &idx);
            VTSS_I("%s, row: %u, col: %u, addr: %u, flow_id: %u", vcap->name, idx.row, idx.col,
                   addr, flow_id);

            /* Read action */
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ,
                                      FA_VCAP_SEL_ACTION));

            /* Update action fields */
            fa_act_ena_set(data, ES0_AO_ES0_OAM_MEP_IDX_VLD, ES0_AO_ES0_OAM_MEP_IDX,
                           ES0_AL_ES0_OAM_MEP_IDX, mep_ena, mep_idx);
            FA_ACT_SET(ES0, ES0_MIP_IDX, mip_idx);
            FA_ACT_SET(ES0, ES0_ESDX_BASE,
                       esdx > 0U ? esdx : 1U); // Avoid using esdx_base 0 as default
            FA_ACT_SET(ES0, ES0_ESDX_COSID_OFFSET, cosid_offset);
            FA_ACT_SET(ES0, ES0_INDEPENDENT_MEL_ENA, indep_mel);

            /* Write action */
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                                      FA_VCAP_SEL_ACTION));
        }
        idx.row++;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_vcap_port_key_set(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    vtss_vcl_port_conf_t *c = &vtss_state->l2.vcl_port_conf[port_no];
    u32                   i, etype, ip, port = VTSS_CHIP_PORT(port_no);
    vtss_vcap_key_type_t  key_type;
    BOOL                  dmac_dip;

    // Setup CLM key generation
    for (i = 0; i < 4U; i++) {
        if (i == 0U) {
            key_type = c->key_type;
            dmac_dip = c->dmac_dip;
        } else {
            key_type = c->lookup[i - 1U].key_type;
            dmac_dip = c->lookup[i - 1U].dmac_dip;
        }
        // NORMAL_5TUPLE_IP4 or follow ETYPE
        ip = (key_type == VTSS_VCAP_KEY_TYPE_IP_ADDR ? 10U : 0U);
        if (key_type == VTSS_VCAP_KEY_TYPE_DOUBLE_TAG) {
            etype = 5U; // TRI_VID
        } else if (key_type == VTSS_VCAP_KEY_TYPE_MAC_IP_ADDR) {
            etype = 9U; // NORMAL_7TUPLE
        } else if (dmac_dip) {
            etype = 8U; // NORMAL_DST
        } else {
            etype = 7U; // NORMAL_SRC
        }
        REG_WR(VTSS_ANA_CL_ADV_CL_CFG(port, i),
               VTSS_F_ANA_CL_ADV_CL_CFG_IP4_CLM_KEY_SEL(ip) |
                   VTSS_F_ANA_CL_ADV_CL_CFG_IP6_CLM_KEY_SEL(ip) |
                   VTSS_F_ANA_CL_ADV_CL_CFG_ETYPE_CLM_KEY_SEL(etype) |
                   VTSS_M_ANA_CL_ADV_CL_CFG_LOOKUP_ENA);
    }
    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

#if 0
static vtss_rc fa_vcap_super_test(vtss_state_t *vtss_state)
{
    fa_vcap_data_t         fa_data, *data;
    vtss_vcap_idx_t        idx;
    u32                    addr;
    vtss_vcap_type_t       vcap_type = VTSS_VCAP_TYPE_IS2;
    vtss_vcap_super_obj_t *vcap_super;

    VTSS_D("enter");

    // Map block
    data = &fa_data;
    vcap_super = &vtss_state->vcap.vcap_super;
    vcap_super->block_type[0] = vcap_type;
    vcap_super->block.count++;
    VTSS_RC(fa_vcap_super_block_map(vtss_state, 0, vcap_type));

    // Add rule
    idx.row = 0U;
    idx.col = 0U;
    idx.key_size = VTSS_VCAP_KEY_SIZE_HALF;
    addr = fa_vcap_entry_addr(vtss_state, vcap_type, &idx);
    VTSS_I("row: %u, col: %u, addr: %u", idx.row, idx.col, addr);
    VTSS_MEMSET(data, 0, sizeof(*data));
    data->vcap_type = vcap_type;
    data->tg = FA_VCAP_TG_HALF;
    VTSS_D("write");
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_WRITE,
                              FA_VCAP_SEL_ALL));
    VTSS_D("read");
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->tg, FA_VCAP_CMD_READ, FA_VCAP_SEL_ALL));

    VTSS_D("exit");
    return VTSS_RC_OK;
}
#endif

static vtss_rc fa_vcap_info_init(vtss_state_t *vtss_state)
{
    fa_vcap_info[FA_VCAP_SUPER].sw_count = FA_VCAP_SUPER_SW_COUNT;
    fa_vcap_info[FA_VCAP_SUPER].entry_count = FA_VCAP_SUPER_ENTRY_COUNT;
    fa_vcap_info[FA_VCAP_SUPER].action_count = FA_VCAP_SUPER_ACTION_COUNT;
    fa_vcap_info[FA_VCAP_ES0].entry_count = VTSS_ES0_CNT;
    fa_vcap_info[FA_VCAP_ES0].action_count = (VTSS_ES0_CNT + RT_CHIP_PORTS);
    fa_vcap_info[FA_VCAP_ES2].sw_count = FA_VCAP_SUPER_SW_COUNT;
    fa_vcap_info[FA_VCAP_ES2].entry_count = FA_ES2_CNT;
    fa_vcap_info[FA_VCAP_ES2].action_count = (FA_ES2_CNT + FA_ES2_DEF_PORTS + 1U);
    fa_vcap_info[FA_VCAP_IP6PFX].entry_count = RT_IP6PFX_CNT;
    fa_vcap_info[FA_VCAP_IP6PFX].action_count = RT_IP6PFX_CNT;

    return VTSS_RC_OK;
}

static vtss_rc fa_vcap_init(vtss_state_t *vtss_state)
{
    VTSS_D("enter");
    VTSS_RC(fa_vcap_info_init(vtss_state));
    VTSS_RC(fa_vcap_initialize(vtss_state, FA_VCAP_TYPE_CLM_A)); /* VCAP_SUPER */
    VTSS_RC(fa_vcap_initialize(vtss_state, FA_VCAP_TYPE_ES0));
    VTSS_RC(fa_vcap_initialize(vtss_state, FA_VCAP_TYPE_ES2));
#if !defined(VTSS_ARCH_LAN932X)
    VTSS_RC(fa_vcap_initialize(vtss_state, FA_VCAP_TYPE_IP6PFX));
#endif
    // VTSS_RC(fa_vcap_super_test(vtss_state));
    VTSS_D("exit");

    return VTSS_RC_OK;
}

static vtss_rc fa_vcap_port_map(vtss_state_t *vtss_state)
{
    vtss_port_no_t        port_no;
    u32                   addr, port, idx, i, j, ip4_sel, ip6_sel, arp_sel, mask;
    u32                   ip4_mc, ip4_uc, ip6_mc, ip6_uc;
    vtss_port_mask_t      pmask;
    fa_vcap_data_t        vcap_data, *data = &vcap_data;
    vtss_vcl_port_conf_t *c;
    vtss_acl_frame_key_t *k;

    for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
        // VCL port default configuration.
        c = &vtss_state->l2.vcl_port_conf[port_no];
        c->key_type = VTSS_VCAP_KEY_TYPE_NORMAL;
        for (i = 0U; i < 3U; i++) {
            c->lookup[i].key_type = VTSS_VCAP_KEY_TYPE_MAC_IP_ADDR;
        }
        VTSS_RC(vtss_fa_vcap_port_key_set(vtss_state, port_no));

        // ACL port default configuration, I-VACL values are non-zero
        k = &vtss_state->vcap.acl_port_conf[port_no].lookup[0U];
        k->arp = VTSS_ACL_KEY_ETYPE;
        k->ipv4 = VTSS_ACL_KEY_ETYPE;
        k->ipv6 = VTSS_ACL_KEY_ETYPE;
#if defined(VTSS_FEATURE_IS2)
        VTSS_RC(vtss_cil_vcap_acl_port_conf_set(vtss_state, port_no));
#endif

        port = VTSS_CHIP_PORT(port_no);
        for (i = 0U; i < 2U; i++) {
            /* Select ES2 lookup key per frame type */
            if (i == 0U) {
                /* E-VACL */
                arp_sel = 0U; /* ETYPE */
                ip4_sel = 0U; /* ETYPE */
                ip6_sel = 0U; /* ETYPE */
            } else {
                /* E-PACL */
                arp_sel = 1U; /* ARP */
                ip4_sel = 3U; /* IP4 */
                ip6_sel = 6U; /* IP4 */
            }
            REG_WR(VTSS_EACL_VCAP_ES2_KEY_SEL(port, i),
                   VTSS_F_EACL_VCAP_ES2_KEY_SEL_IP4_KEY_SEL(ip4_sel) |
                       VTSS_F_EACL_VCAP_ES2_KEY_SEL_IP6_KEY_SEL(ip6_sel) |
                       VTSS_F_EACL_VCAP_ES2_KEY_SEL_ARP_KEY_SEL(arp_sel) |
                       VTSS_F_EACL_VCAP_ES2_KEY_SEL_KEY_ENA(1));
        }
#if defined(VTSS_FEATURE_PORT_CPU_MASQUERADING)
        /* Packets injected with a TOFH have their TOFH translated to an IFH when
         * entering the ASM. This IFH use ANA_CLM as its pipeline injection point
         * which means that basic classification is bypassed. This IFH is created
         * with a classified VID of 0 which doesn't get fixed by VLAN
         * classification since it is bypassed.
         * Fix this using the default CLM-A[0] action if the port is a masqueraded
         * port.
         */
        if (vtss_state->port.map[port_no].cpu_masquerade != VTSS_CPU_MASQUERADE_NONE) {
            VTSS_MEMSET(data, 0, sizeof(*data));
            data->type = FA_VCAP_TG_QUARTER;
            data->vcap_type = VTSS_VCAP_TYPE_CLM_A;
            FA_ACT_SET(CLM, FULL_XVID_ADD_REPLACE_SEL, 2);
            FA_ACT_SET(CLM, FULL_VID_VAL, VTSS_VID_DEFAULT);
            addr = fa_vcap_action_addr(vtss_state, data->vcap_type, port, 0);
            VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->type, FA_VCAP_CMD_WRITE,
                                      FA_VCAP_SEL_ACTION));
        }
#endif
    }

    /* IS2 key base at index 70:
       (IS2-2, IRLEG): I-RACL (L3UC or L3MC first pass)
       (IS2-2, VD0)  : IPMC   (L3MC not first pass)
       (IS2-3, ERLEG): E-RACL (L3UC or L3MC not first pass)
       (IS2-3, IRLEG): IPMC   (L3MC first pass)
     */
    for (i = 2U; i < 4U; i++) {
        for (j = 0U; j < 2U; j++) {
            idx = (i == 2U && j == 1U   ? FA_VCAP_IS2_KEY_SEL_VD0
                   : i == 3U && j == 0U ? FA_VCAP_IS2_KEY_SEL_ERLEG
                                        : FA_VCAP_IS2_KEY_SEL_IRLEG);
            if (j == 0U) {
                // RACL
                ip4_mc = 1U; /* IP4 */
                ip4_uc = 1U; /* IP4 */
                ip6_mc = 1U; /* IP_7TUPLE */
                ip6_uc = 1U; /* IP_7TUPLE */
            } else {
                // IPMC
                ip4_mc = 3U; /* IP4_VID */
                ip4_uc = 0U; /* MAC_ETYPE */
                ip6_mc = 2U; /* IP6_VID */
                ip6_uc = 0U; /* MAC_ETYPE */
            }
            REG_WR(VTSS_ANA_ACL_VCAP_S2_KEY_SEL(RT_CHIP_PORTS_ALL + idx, i),
                   VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_KEY_SEL_ENA(1) |
                       VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IGR_PORT_MASK_SEL(1) |
                       VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP4_MC_KEY_SEL(ip4_mc) |
                       VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP4_UC_KEY_SEL(ip4_uc) |
                       VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP6_MC_KEY_SEL(ip6_mc) |
                       VTSS_F_ANA_ACL_VCAP_S2_KEY_SEL_IP6_UC_KEY_SEL(ip6_uc));
        }
    }

    /* Initialize IS2 lookup 1-3 default actions */
    VTSS_MEMSET(data, 0, sizeof(*data));
    data->type = FA_VCAP_TG_QUARTER;
    data->vcap_type = VTSS_VCAP_TYPE_IS2;
    for (port = 0U; port < 3U; port++) {
        FA_ACT_SET(IS2, BASE_TYPE_CNT_ID, FA_ACE_CNT_ID_DEF + port);
        addr = fa_vcap_action_addr(vtss_state, data->vcap_type, port, 1U);
        VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->type, FA_VCAP_CMD_WRITE,
                                  FA_VCAP_SEL_ACTION));
    }

    /* IPMC: Enable IS2-2 and IS2-3 lookup for VD0 */
    port = RT_CHIP_PORT_VD0;
    mask = 3U;
    mask <<= 2U;
    REG_WRM_CTL(VTSS_ANA_ACL_VCAP_S2_CFG(port), TRUE, VTSS_F_ANA_ACL_VCAP_S2_CFG_SEC_ENA(mask));

    /* IPMC: Enable CLM-A0 lookup for VD0 */
    REG_WR(VTSS_ANA_CL_ADV_CL_CFG(port, 0),
           VTSS_F_ANA_CL_ADV_CL_CFG_ETYPE_CLM_KEY_SEL(9) | VTSS_M_ANA_CL_ADV_CL_CFG_LOOKUP_ENA);

    /* IPMC: Setup CLM-A0 default action for VD0 */
    VTSS_MEMSET(data, 0, sizeof(*data));
    data->type = FA_VCAP_TG_QUARTER;
    data->vcap_type = VTSS_VCAP_TYPE_CLM_A;
    addr = fa_vcap_action_addr(vtss_state, data->vcap_type, port, 0U);
    FA_ACT_SET(CLM, FULL_S2_KEY_SEL_ENA, 1);
    FA_ACT_SET(CLM, FULL_S2_KEY_SEL_IDX, FA_VCAP_IS2_KEY_SEL_VD0);
    VTSS_RC(fa_vcap_entry_cmd(vtss_state, data, addr, data->type, FA_VCAP_CMD_WRITE,
                              FA_VCAP_SEL_ACTION));

    /* Enable LPM on all ports */
    vtss_port_mask_get(vtss_state, vtss_state->l2.port_all, &pmask);
    REG_WR_PMASK(VTSS_ANA_L3_SIP_SECURE_ENA, pmask);

    /* Enable ES0 and use VID key for ISDX 0 */
    REG_WRM_SET(VTSS_REW_ES0_CTRL, VTSS_M_REW_ES0_CTRL_ES0_LU_ENA);
    REG_WRM_CLR(VTSS_ANA_L2_SERVICE_CTRL(0), VTSS_M_ANA_L2_SERVICE_CTRL_ES0_ISDX_KEY_ENA);
    REG_WR(VTSS_VCAP_ES0_VCAP_CORE_MAP, VTSS_F_VCAP_ES0_VCAP_CORE_MAP_CORE_MAP(1));

    /* Enable ES2 */
    for (i = 0U; i < 4U; i++) {
        REG_WR(VTSS_VCAP_ES2_VCAP_CORE_IDX, VTSS_F_VCAP_ES2_VCAP_CORE_IDX_CORE_IDX(i));
        REG_WR(VTSS_VCAP_ES2_VCAP_CORE_MAP, VTSS_F_VCAP_ES2_VCAP_CORE_MAP_CORE_MAP(1));
    }

#if defined(VTSS_FEATURE_MAC_SEC)
    for (port = 0; port < FA_ES2_DEF_PORTS; port++) {
        vtss_es2_entry_t es2 = {};
        VTSS_RC(fa_es2_port_action_set(vtss_state, port, &es2));
    }
#endif

    /* Use Jaguar-2 style IPv4 fragment filtering in CLM/IS2/ES2 */
    REG_WRM_SET(VTSS_ANA_ACL_VCAP_S2_FRAGMENT_CFG,
                VTSS_M_ANA_ACL_VCAP_S2_FRAGMENT_CFG_FRAGMENT_OFFSET_THRES_DIS);
    REG_WRM_SET(VTSS_ANA_CL_CLM_FRAGMENT_CFG,
                VTSS_M_ANA_CL_CLM_FRAGMENT_CFG_FRAGMENT_OFFSET_THRES_DIS);
    REG_WRM_SET(VTSS_EACL_VCAP_ES2_FRAGMENT_CFG,
                VTSS_M_EACL_VCAP_ES2_FRAGMENT_CFG_FRAGMENT_OFFSET_THRES_DIS);

    /* Replace 40 MSB of DMAC if enabled in IS2 action */
    REG_WRM(VTSS_ANA_ACL_SWAP_IP_CTRL, VTSS_F_ANA_ACL_SWAP_IP_CTRL_DMAC_REPL_OFFSET_VAL(8),
            VTSS_M_ANA_ACL_SWAP_IP_CTRL_DMAC_REPL_OFFSET_VAL);

    /* I-RACL discard: Disable IRLEG and ERLEG statistics */
    REG_WR(VTSS_ANA_ACL_VCAP_S2_RLEG_STAT(FA_RLEG_STAT_IRACL),
           VTSS_F_ANA_ACL_VCAP_S2_RLEG_STAT_IRLEG_STAT_MASK(0x3f) |
               VTSS_F_ANA_ACL_VCAP_S2_RLEG_STAT_ERLEG_STAT_MASK(0x3f));

    /* E-RACL discard: Disable ERLEG statistics */
    REG_WR(VTSS_ANA_ACL_VCAP_S2_RLEG_STAT(FA_RLEG_STAT_ERACL),
           VTSS_F_ANA_ACL_VCAP_S2_RLEG_STAT_IRLEG_STAT_MASK(0) |
               VTSS_F_ANA_ACL_VCAP_S2_RLEG_STAT_ERLEG_STAT_MASK(0x3f));

    return VTSS_RC_OK;
}

vtss_rc vtss_fa_vcap_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    vtss_vcap_state_t     *state = &vtss_state->vcap;
    vtss_vcap_super_obj_t *vcap_super = &state->vcap_super;
    vtss_vcap_obj_t       *clm_a = &state->clm_a.obj;
    vtss_vcap_obj_t       *clm_b = &state->clm_b.obj;
    vtss_vcap_obj_t       *clm_c = &state->clm_c.obj;
#if defined(VTSS_FEATURE_LPM)
    vtss_vcap_obj_t *lpm = &state->lpm.obj;
#endif
#if defined(VTSS_FEATURE_IS2)
    vtss_vcap_obj_t *is2_a = &state->is2.obj;
    vtss_vcap_obj_t *is2_b = &state->is2_b.obj;
#endif
    vtss_vcap_obj_t *es0 = &state->es0.obj;
#if defined(VTSS_FEATURE_ES2)
    vtss_vcap_obj_t *es2 = &state->es2.obj;
#endif

    switch (cmd) {
    case VTSS_INIT_CMD_CREATE:
        /* VCAP_SUPER */
        vcap_super->block_map = fa_vcap_super_block_map;
        vcap_super->block_move = fa_vcap_super_block_move;

        /* CLM_A */
        clm_a->entry_add = fa_clm_a_entry_add;
        clm_a->entry_del = fa_clm_a_entry_del;
        clm_a->entry_move = fa_clm_a_entry_move;
        clm_a->entry_get = fa_clm_a_entry_get;
        clm_a->vcap_super = vcap_super;

        /* CLM_B */
        clm_b->entry_add = fa_clm_b_entry_add;
        clm_b->entry_del = fa_clm_b_entry_del;
        clm_b->entry_move = fa_clm_b_entry_move;
        clm_b->entry_get = fa_clm_b_entry_get;
        clm_b->vcap_super = vcap_super;

        /* CLM_C */
        clm_c->entry_add = fa_clm_c_entry_add;
        clm_c->entry_del = fa_clm_c_entry_del;
        clm_c->entry_move = fa_clm_c_entry_move;
        clm_c->entry_get = fa_clm_c_entry_get;
        clm_c->vcap_super = vcap_super;
        state->range.max = 8U;

#if defined(VTSS_FEATURE_LPM)
        /* LPM */
        lpm->entry_add = fa_lpm_entry_add;
        lpm->entry_del = fa_lpm_entry_del;
        lpm->entry_move = fa_lpm_entry_move;
        lpm->entry_get = fa_lpm_entry_get;
        lpm->vcap_super = vcap_super;
#endif

#if defined(VTSS_FEATURE_IS2)
        /* IS2_A */
        is2_a->entry_add = fa_is2_a_entry_add;
        is2_a->entry_del = fa_is2_a_entry_del;
        is2_a->entry_move = fa_is2_a_entry_move;
        is2_a->entry_get = fa_is2_a_entry_get;
        is2_a->vcap_super = vcap_super;

        /* IS2_B */
        is2_b->entry_add = fa_is2_b_entry_add;
        is2_b->entry_del = fa_is2_b_entry_del;
        is2_b->entry_move = fa_is2_b_entry_move;
        is2_b->entry_get = fa_is2_b_entry_get;
        is2_b->vcap_super = vcap_super;
        state->is2_range.max = VTSS_VCAP_RANGE_CHK_CNT;
#endif

        /* ES0 */
        es0->entry_add = fa_es0_entry_add;
        es0->entry_del = fa_es0_entry_del;
        es0->entry_move = fa_es0_entry_move;
        es0->entry_get = fa_es0_entry_get;

#if defined(VTSS_FEATURE_ES2)
        /* ES2 */
        es2->max_count = FA_ES2_CNT;
        es2->max_rule_count = VTSS_ES2_CNT;
        es2->entry_add = fa_es2_entry_add;
        es2->entry_del = fa_es2_entry_del;
        es2->entry_move = fa_es2_entry_move;
        es2->entry_get = fa_es2_entry_get;
        state->es2_range.max = VTSS_VCAP_RANGE_CHK_CNT;
#endif
        break;

    case VTSS_INIT_CMD_INIT:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_INIT, 60);
        vtss_state->vcap.acl_user = VTSS_IS2_USER_IPACL;
        VTSS_RC(fa_vcap_init(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_INIT, 60);
        break;

    case VTSS_INIT_CMD_PORT_MAP:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_PMAP, 60);
        VTSS_RC(fa_vcap_port_map(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_PMAP, 60);
        break;

    default:
        // Empty on purpose
        break;
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_ARCH_FA */
