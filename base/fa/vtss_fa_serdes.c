// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_PORT
#include "vtss_fa_cil.h"

#include "vtss_fa_sd10g28_setup.h"
#include "vtss_fa_sd25g28_setup.h"

#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN969X)

u32 vtss_to_sd6g_lane(vtss_state_t *vtss_state, u32 indx)
{
#if defined(VTSS_ARCH_SPARX5)
    u32 val;

    switch (indx) {
    case 0:  val = VTSS_TO_SD6G_LANE_0; break;
    case 1:  val = VTSS_TO_SD6G_LANE_1; break;
    case 2:  val = VTSS_TO_SD6G_LANE_2; break;
    case 3:  val = VTSS_TO_SD6G_LANE_3; break;
    case 4:  val = VTSS_TO_SD6G_LANE_4; break;
    case 5:  val = VTSS_TO_SD6G_LANE_5; break;
    case 6:  val = VTSS_TO_SD6G_LANE_6; break;
    case 7:  val = VTSS_TO_SD6G_LANE_7; break;
    case 8:  val = VTSS_TO_SD6G_LANE_8; break;
    case 9:  val = VTSS_TO_SD6G_LANE_9; break;
    case 10: val = VTSS_TO_SD6G_LANE_10; break;
    case 11: val = VTSS_TO_SD6G_LANE_11; break;
    case 12: val = VTSS_TO_SD6G_LANE_12; break;
    default:
        VTSS_E("illegal 6G_lane index %d", indx);
        val = 0U;
        break;
    }
    return val;
#else
    VTSS_E("illegal 6G_lane index %d", indx);
    return 0U;
#endif
}

u32 vtss_to_sd10g_lane(vtss_state_t *vtss_state, u32 indx)
{
    u32 val;

    switch (indx) {
    case 0: val = VTSS_TO_SD10G_LANE_0; break;
    case 1: val = VTSS_TO_SD10G_LANE_1; break;
    case 2: val = VTSS_TO_SD10G_LANE_2; break;
    case 3: val = VTSS_TO_SD10G_LANE_3; break;
    case 4: val = VTSS_TO_SD10G_LANE_4; break;
    case 5: val = VTSS_TO_SD10G_LANE_5; break;
    case 6: val = VTSS_TO_SD10G_LANE_6; break;
    case 7: val = VTSS_TO_SD10G_LANE_7; break;
    case 8: val = VTSS_TO_SD10G_LANE_8; break;
    case 9: val = VTSS_TO_SD10G_LANE_9; break;
#if defined(VTSS_ARCH_SPARX5)
    case 10: val = VTSS_TO_SD10G_LANE_10; break;
    case 11: val = VTSS_TO_SD10G_LANE_11; break;
#endif
    default:
        VTSS_E("illegal 10G_lane index %d", indx);
        val = 0U;
        break;
    }
    return val;
}

#if defined(VTSS_FEATURE_SD_25G)
u32 vtss_to_sd25g_lane(vtss_state_t *vtss_state, u32 indx)
{
    switch (indx) {
    case 0:  return VTSS_TO_SD25G_LANE_0;
    case 1:  return VTSS_TO_SD25G_LANE_1;
    case 2:  return VTSS_TO_SD25G_LANE_2;
    case 3:  return VTSS_TO_SD25G_LANE_3;
    case 4:  return VTSS_TO_SD25G_LANE_4;
    case 5:  return VTSS_TO_SD25G_LANE_5;
    case 6:  return VTSS_TO_SD25G_LANE_6;
    case 7:  return VTSS_TO_SD25G_LANE_7;
    default: VTSS_E("illegal 25G_lane index %d", indx);
    }
    return 0;
}
#endif

u32 vtss_to_sd_cmu(vtss_state_t *vtss_state, u32 indx)
{
    u32 val;

    switch (indx) {
    case 0: val = VTSS_TO_SD_CMU_0; break;
    case 1: val = VTSS_TO_SD_CMU_1; break;
    case 2: val = VTSS_TO_SD_CMU_2; break;
    case 3: val = VTSS_TO_SD_CMU_3; break;
    case 4: val = VTSS_TO_SD_CMU_4; break;
    case 5: val = VTSS_TO_SD_CMU_5; break;
#if defined(VTSS_ARCH_SPARX5)
    case 6:  val = VTSS_TO_SD_CMU_6; break;
    case 7:  val = VTSS_TO_SD_CMU_7; break;
    case 8:  val = VTSS_TO_SD_CMU_8; break;
    case 9:  val = VTSS_TO_SD_CMU_9; break;
    case 10: val = VTSS_TO_SD_CMU_10; break;
    case 11: val = VTSS_TO_SD_CMU_11; break;
    case 12: val = VTSS_TO_SD_CMU_12; break;
    case 13: val = VTSS_TO_SD_CMU_13; break;
#endif
    default:
        VTSS_E("illegal sd_cmu index %d", indx);
        val = 0U;
        break;
    }
    return val;
}

u32 vtss_to_sd_cmu_cfg(vtss_state_t *vtss_state, u32 indx)
{
    u32 val;

    switch (indx) {
    case 0: val = VTSS_TO_SD_CMU_CFG_0; break;
    case 1: val = VTSS_TO_SD_CMU_CFG_1; break;
    case 2: val = VTSS_TO_SD_CMU_CFG_2; break;
    case 3: val = VTSS_TO_SD_CMU_CFG_3; break;
    case 4: val = VTSS_TO_SD_CMU_CFG_4; break;
    case 5: val = VTSS_TO_SD_CMU_CFG_5; break;
#if defined(VTSS_ARCH_SPARX5)
    case 6:  val = VTSS_TO_SD_CMU_CFG_6; break;
    case 7:  val = VTSS_TO_SD_CMU_CFG_7; break;
    case 8:  val = VTSS_TO_SD_CMU_CFG_8; break;
    case 9:  val = VTSS_TO_SD_CMU_CFG_9; break;
    case 10: val = VTSS_TO_SD_CMU_CFG_10; break;
    case 11: val = VTSS_TO_SD_CMU_CFG_11; break;
    case 12: val = VTSS_TO_SD_CMU_CFG_12; break;
    case 13: val = VTSS_TO_SD_CMU_CFG_13; break;
#endif
    default:
        VTSS_E("illegal sd_cmu index %d", indx);
        val = 0U;
        break;
    }
    return val;
}

u32 vtss_to_sd_lane(vtss_state_t *vtss_state, u32 indx)
{
    u32 val;

    switch (indx) {
    case 0: val = VTSS_TO_SD_LANE_0; break;
    case 1: val = VTSS_TO_SD_LANE_1; break;
    case 2: val = VTSS_TO_SD_LANE_2; break;
    case 3: val = VTSS_TO_SD_LANE_3; break;
    case 4: val = VTSS_TO_SD_LANE_4; break;
    case 5: val = VTSS_TO_SD_LANE_5; break;
    case 6: val = VTSS_TO_SD_LANE_6; break;
    case 7: val = VTSS_TO_SD_LANE_7; break;
    case 8: val = VTSS_TO_SD_LANE_8; break;
    case 9: val = VTSS_TO_SD_LANE_9; break;
#if defined(VTSS_ARCH_SPARX5)
    case 10: val = VTSS_TO_SD_LANE_10; break;
    case 11: val = VTSS_TO_SD_LANE_11; break;
    case 12: val = VTSS_TO_SD_LANE_12; break;
    case 13: val = VTSS_TO_SD_LANE_13; break;
    case 14: val = VTSS_TO_SD_LANE_14; break;
    case 15: val = VTSS_TO_SD_LANE_15; break;
    case 16: val = VTSS_TO_SD_LANE_16; break;
    case 17: val = VTSS_TO_SD_LANE_17; break;
    case 18: val = VTSS_TO_SD_LANE_18; break;
    case 19: val = VTSS_TO_SD_LANE_19; break;
    case 20: val = VTSS_TO_SD_LANE_20; break;
    case 21: val = VTSS_TO_SD_LANE_21; break;
    case 22: val = VTSS_TO_SD_LANE_22; break;
    case 23: val = VTSS_TO_SD_LANE_23; break;
    case 24: val = VTSS_TO_SD_LANE_24; break;
    case 25: val = VTSS_TO_SD_LANE_25; break;
    case 26: val = VTSS_TO_SD_LANE_26; break;
    case 27: val = VTSS_TO_SD_LANE_27; break;
    case 28: val = VTSS_TO_SD_LANE_28; break;
    case 29: val = VTSS_TO_SD_LANE_29; break;
    case 30: val = VTSS_TO_SD_LANE_30; break;
    case 31: val = VTSS_TO_SD_LANE_31; break;
    case 32: val = VTSS_TO_SD_LANE_32; break;
#endif
    default:
        VTSS_E("illegal sd_lane index %d", indx);
        val = 0U;
        break;
    }
    return val;
}

static vtss_sd10g28_preset_t serdes2preset(vtss_sd10g_media_type_t m)
{
    vtss_sd10g28_preset_t val;

    switch (m) {
    case VTSS_SD10G_MEDIA_SR:
    case VTSS_SD10G_MEDIA_ZR: val = VTSS_SD10G28_SR; break;
    case VTSS_SD10G_MEDIA_DAC:
        val = VTSS_SD10G28_DAC3M; // Default to 3m
        break;
    case VTSS_SD10G_MEDIA_DAC_1M: val = VTSS_SD10G28_DAC1M; break;
    case VTSS_SD10G_MEDIA_DAC_2M: val = VTSS_SD10G28_DAC2M; break;
    case VTSS_SD10G_MEDIA_DAC_3M: val = VTSS_SD10G28_DAC3M; break;
    case VTSS_SD10G_MEDIA_DAC_5M: val = VTSS_SD10G28_DAC5M; break;
    case VTSS_SD10G_MEDIA_BP:
    case VTSS_SD10G_MEDIA_B2B:
    case VTSS_SD10G_MEDIA_10G_KR: val = VTSS_SD10G28_DAC3M; break;
    default:                      val = VTSS_SD10G28_PRESET_NONE; break;
    }
    return val;
}

static const char *vtss_serdes_preset_txt(vtss_sd10g28_preset_t p)
{
    const char *txt;

    switch (p) {
    case VTSS_SD10G28_ATE:         txt = "ATE"; break;
    case VTSS_SD10G28_ZR:          txt = "ZR"; break;
    case VTSS_SD10G28_DAC3M:       txt = "DAC3M"; break;
    case VTSS_SD10G28_DAC5M:       txt = "DAC5M"; break;
    case VTSS_SD10G28_DAC2M:       txt = "DAC2M"; break;
    case VTSS_SD10G28_DAC1M:       txt = "DAC1M"; break;
    case VTSS_SD10G28_DAC3M_PVT:   txt = "DAC3_PVT"; break;
    case VTSS_SD10G28_SR:          txt = "SR"; break;
    case VTSS_SD10G28_KR:          txt = "KR"; break;
    case VTSS_SD10G28_FX100:       txt = "100FX"; break;
    case VTSS_SD10G28_PRESET_NONE: txt = "None"; break;
    default:                       txt = "?   "; break;
    }
    return txt;
}

#if defined(VTSS_FEATURE_SD_25G)
static vtss_sd25g28_preset_t serdes2preset_25g(vtss_sd10g_media_type_t m, vtss_port_speed_t speed)
{
    if (speed == VTSS_SPEED_25G) {
        switch (m) {
        case VTSS_SD10G_MEDIA_SR:
        case VTSS_SD10G_MEDIA_ZR:     return (VTSS_SD25G28_25GSR);
        case VTSS_SD10G_MEDIA_DAC:
        case VTSS_SD10G_MEDIA_DAC_1M:
        case VTSS_SD10G_MEDIA_DAC_2M:
        case VTSS_SD10G_MEDIA_DAC_3M:
        case VTSS_SD10G_MEDIA_DAC_5M:
        case VTSS_SD10G_MEDIA_BP:
        case VTSS_SD10G_MEDIA_B2B:
        case VTSS_SD10G_MEDIA_10G_KR: return (VTSS_SD25G28_25GDAC2M);
        default:                      return (VTSS_SD25G28_PRESET_NONE);
        }
    } else {
        switch (m) {
        case VTSS_SD10G_MEDIA_SR:
        case VTSS_SD10G_MEDIA_ZR:     return (VTSS_SD25G28_10GSR);
        case VTSS_SD10G_MEDIA_DAC:    return (VTSS_SD25G28_10GDAC3M); // Default to 3m
        case VTSS_SD10G_MEDIA_DAC_1M: return (VTSS_SD25G28_10GDAC1M);
        case VTSS_SD10G_MEDIA_DAC_2M: return (VTSS_SD25G28_10GDAC3M);
        case VTSS_SD10G_MEDIA_DAC_3M: return (VTSS_SD25G28_10GDAC3M);
        case VTSS_SD10G_MEDIA_DAC_5M: return (VTSS_SD25G28_10GDAC5M);
        case VTSS_SD10G_MEDIA_BP:
        case VTSS_SD10G_MEDIA_B2B:
        case VTSS_SD10G_MEDIA_10G_KR: return (VTSS_SD25G28_10GDAC3M);
        default:                      return (VTSS_SD25G28_PRESET_NONE);
        }
    }
}

const char *vtss_serdes25g_preset_txt(vtss_sd25g28_preset_t pr)
{
    switch (pr) {
    case VTSS_SD25G28_ATE:          return "ATE";
    case VTSS_SD25G28_ZR:           return "ZR";
    case VTSS_SD25G28_10GDAC3M:     return "10G-DAC3m";
    case VTSS_SD25G28_10GDAC5M:     return "10G-DAC5m";
    case VTSS_SD25G28_10GDAC1M:     return "10G-DAC1m";
    case VTSS_SD25G28_10GDAC3M_PVT: return "10G-DAC3m_PVT";
    case VTSS_SD25G28_10GSR:        return "10G-SR";
    case VTSS_SD25G28_KR_HW:        return "KR";
    case VTSS_SD25G28_25GSR:        return "25G-SR";
    case VTSS_SD25G28_25GDAC2M:     return "25G-DAC2m";
    case VTSS_SD25G28_PRESET_NONE:  return "None";
    }
    return "?   ";
}
#endif

static u32 fa_get_lane_target(vtss_state_t *vtss_state, u32 type, u32 indx)

{
    if (type == FA_SERDES_TYPE_6G) {
        return VTSS_TO_SD6G_LANE(indx);
#if defined(VTSS_FEATURE_SD_25G)
    } else if (type == FA_SERDES_TYPE_25G) {
        return VTSS_TO_SD25G_LANE(indx);
#endif
    } else {
        return VTSS_TO_SD10G_LANE(indx);
    }
}

u32 vtss_fa_sd10g28_get_cmu(vtss_state_t *vtss_state, u8 cmu_type, vtss_port_no_t port_no)
{
    u32 serdes_no = vtss_fa_sd_lane_indx(vtss_state, port_no);

#if defined(VTSS_ARCH_LAN969X)
    if (serdes_no > 9U) {
        VTSS_E("illegal serdes no (%d)", serdes_no);
    }
    if (cmu_type == 0U) {
        if (serdes_no < 8U) {
            return 2U;
        } else {
            return 5U;
        }
    } else if (cmu_type == 1U) {
        if (serdes_no < 2U) {
            return 0U;
        } else {
            return 3U;
        }
    } else {
        if (serdes_no < 4U) {
            return 1U;
        } else {
            return 4U;
        }
    }
#else
    if (cmu_type == 0U) {
        // Main CMU of FA
        if (serdes_no < 8U) {
            return 2U;
        } else if (serdes_no < 16U) {
            return 5U;
        } else if (serdes_no == 16U) {
            return 8U;
        } else {
            return 11U;
        }
    } else if (cmu_type == 1U) {
        // AUX1 CMU of FA
        if (serdes_no < 2U) {
            return 0U;
        } else if (serdes_no < 10U) {
            return 3U;
        } else if (serdes_no < 17U) {
            return 6U;
        } else if (serdes_no < 19U) {
            return 9U;
        } else {
            return 12U;
        }
    } else {
        // AUX2 CMU of FA
        if (serdes_no < 4U) {
            return 1U;
        } else if (serdes_no < 12U) {
            return 4U;
        } else if (serdes_no < 17U) {
            return 7U;
        } else if (serdes_no < 21U) {
            return 10U;
        } else {
            return 13U;
        }
    }
#endif
}

vtss_rc vtss_fa_cmu_cfg_wrm(vtss_state_t *vtss_state, u32 cmu, u32 value, u32 mask)
{
    u32  tgt = VTSS_TO_SD_CMU_CFG(cmu);
    BOOL term;

    // Determine if TERM or NONTERM target
#if defined(VTSS_ARCH_SPARX5)
    term = (cmu == 8 || cmu == 9);
#else
    term = (cmu == 0U);
#endif

    if (term) {
#if defined(VTSS_ARCH_SPARX5)
        REG_WRM(VTSS_SD_CMU_TERM_TARGET_SD_CMU_CFG(tgt), value, mask);
#else
        // Laguna: One register instance
        REG_WRM(VTSS_SD_CMU_TERM_TARGET_SD_CMU_CFG, value, mask);
#endif
    } else {
        REG_WRM(VTSS_SD_CMU_NONTERM_TARGET_SD_CMU_CFG(tgt), value, mask);
    }
    return VTSS_RC_OK;
}

static void buf_set(char *str, u32 *u_ptr)
{
    u32           num, n;
    lmu_fmt_buf_t buf;

    lmu_fmt_buf_init(&buf);
    for (int a = 7; a >= 0; a--) {
        num = u_ptr[a];
        for (int i = 7; i >= 0; i--) {
            n = (u32)i;
            LMU_SS_FMT(&buf.ss, "%d", (num & (1 << n)) >> n);
        }
    }
    lmu_czstrcpy(str, buf.s);
}

static vtss_rc fa_port_kr_tap_validate(const vtss_port_no_t port_no,
                                       u16                  tap_dly,
                                       u16                  tap_adv,
                                       u16                  ampl)
{
    if (tap_dly > 31U || tap_adv > 15U || ampl > 511U) {
        VTSS_E(
            "port %u: TX EQ parameters out of range (tap_dly=%u max=31, tap_adv=%u max=15, ampl=%u max=511)",
            port_no, tap_dly, tap_adv, ampl);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SD_25G)
static void kr_ampcode_2_drv(u32 ampcode, u32 *ipdriver, u32 *vcdriver)
{
    if (ampcode < 16) {
        *ipdriver = 6;
        *vcdriver = ampcode;
    } else if (16 <= ampcode && ampcode < 32) {
        *ipdriver = 5;
        *vcdriver = ampcode - 16;
    } else if (32 <= ampcode && ampcode < 46) {
        *ipdriver = 7;
        *vcdriver = ampcode - 30;
    } else if (46 <= ampcode && ampcode < 58) {
        *ipdriver = 4;
        *vcdriver = ampcode - 42;
    } else if (58 <= ampcode && ampcode < 69) {
        *ipdriver = 3;
        *vcdriver = ampcode - 53;
    } else if (69 <= ampcode && ampcode < 79) {
        *ipdriver = 2;
        *vcdriver = ampcode - 63;
    } else if (79 <= ampcode && ampcode < 88) {
        *ipdriver = 0;
        *vcdriver = ampcode - 72;
    } else if (88 <= ampcode && ampcode < 102) {
        *ipdriver = 1;
        *vcdriver = ampcode - 86;
    }
}

static u32 kr_drv_2_ampcode(u32 ipdriver, u32 vcdriver)
{
    if (ipdriver == 6) {
        return vcdriver;
    } else if (ipdriver == 5) {
        return (vcdriver + 16);
    } else if (ipdriver == 7) {
        return (30 + vcdriver);
    } else if (ipdriver == 4) {
        return (vcdriver + 42);
    } else if (ipdriver == 3) {
        return (vcdriver + 53);
    } else if (ipdriver == 2) {
        return (vcdriver + 63);
    } else if (ipdriver == 0) {
        return (vcdriver + 72);
    } else if (ipdriver == 1) {
        return (vcdriver + 86);
    } else {
        VTSS_E("Should not happend");
        return 0;
    }
}

static vtss_rc fa_port_25g_kr_tap_get(vtss_state_t  *vtss_state,
                                      vtss_port_no_t port_no,
                                      u16           *tap_dly,
                                      u16           *tap_adv,
                                      u16           *ampl)
{
    u32 sd_indx, sd_type, sd25g_tgt, val1, ipdriver, vcdriver;
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    sd25g_tgt = VTSS_TO_SD25G_LANE(sd_indx);

    REG_RD(VTSS_SD25G_TARGET_LANE_03(sd25g_tgt), &val1);
    *tap_dly = VTSS_X_SD25G_TARGET_LANE_03_LN_CFG_TAP_DLY_4_0(val1);

    REG_RD(VTSS_SD25G_TARGET_LANE_06(sd25g_tgt), &val1);
    *tap_adv = VTSS_X_SD25G_TARGET_LANE_06_LN_CFG_TAP_ADV_3_0(val1);

    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
            VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xff),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
    REG_RD(VTSS_SD25G_TARGET_CMU_47(sd25g_tgt), &val1);
    ipdriver = VTSS_X_SD25G_TARGET_CMU_47_L0_CFG_ITX_IPDRIVER_BASE_2_0(val1);

    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
    REG_RD(VTSS_SD25G_TARGET_LANE_00(sd25g_tgt), &val1);
    vcdriver = VTSS_X_SD25G_TARGET_LANE_00_LN_CFG_ITX_VC_DRIVER_3_0(val1);

    *ampl = kr_drv_2_ampcode(ipdriver, vcdriver);

    return VTSS_RC_OK;
}

static vtss_rc fa_port_25g_kr_tap_set(vtss_state_t        *vtss_state,
                                      const vtss_port_no_t port_no,
                                      u16                  tap_dly,
                                      u16                  tap_adv,
                                      u16                  ampl)
{
    u32 sd_indx, sd_type, sd25g_tgt, ipdriver = 0, vcdriver = 0;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    sd25g_tgt = VTSS_TO_SD25G_LANE(sd_indx);

    (void)kr_ampcode_2_drv(ampl, &ipdriver, &vcdriver);

    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
            VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xff),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

    REG_WRM(VTSS_SD25G_TARGET_CMU_47(sd25g_tgt),
            VTSS_F_SD25G_TARGET_CMU_47_L0_CFG_ITX_IPDRIVER_BASE_2_0(ipdriver),
            VTSS_M_SD25G_TARGET_CMU_47_L0_CFG_ITX_IPDRIVER_BASE_2_0);

    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

    REG_WRM(VTSS_SD25G_TARGET_LANE_00(sd25g_tgt),
            VTSS_F_SD25G_TARGET_LANE_00_LN_CFG_ITX_VC_DRIVER_3_0(vcdriver),
            VTSS_M_SD25G_TARGET_LANE_00_LN_CFG_ITX_VC_DRIVER_3_0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_03(sd25g_tgt),
            VTSS_F_SD25G_TARGET_LANE_03_LN_CFG_TAP_DLY_4_0(tap_dly),
            VTSS_M_SD25G_TARGET_LANE_03_LN_CFG_TAP_DLY_4_0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_06(sd25g_tgt),
            VTSS_F_SD25G_TARGET_LANE_06_LN_CFG_TAP_ADV_3_0(tap_adv),
            VTSS_M_SD25G_TARGET_LANE_06_LN_CFG_TAP_ADV_3_0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_07(sd25g_tgt), VTSS_F_SD25G_TARGET_LANE_07_LN_CFG_EN_DLY(1),
            VTSS_M_SD25G_TARGET_LANE_07_LN_CFG_EN_DLY);

    REG_WRM(VTSS_SD25G_TARGET_LANE_07(sd25g_tgt), VTSS_F_SD25G_TARGET_LANE_07_LN_CFG_EN_ADV(1),
            VTSS_M_SD25G_TARGET_LANE_07_LN_CFG_EN_ADV);

    return VTSS_RC_OK;
}
#endif

static vtss_rc fa_port_10g_kr_tap_set(vtss_state_t        *vtss_state,
                                      const vtss_port_no_t port_no,
                                      u16                  tap_dly,
                                      u16                  tap_adv,
                                      u16                  ampl)
{
    u32 sd_indx, sd_type, sd_tgt;

    VTSS_RC(fa_port_kr_tap_validate(port_no, tap_dly, tap_adv, ampl));
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, sd_indx);

    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_04(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_04_CFG_TAP_DLY_4_0(tap_dly),
            VTSS_M_SD10G_LANE_TARGET_LANE_04_CFG_TAP_DLY_4_0);

    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_02(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_02_CFG_TAP_ADV_3_0(tap_adv) |
                VTSS_F_SD10G_LANE_TARGET_LANE_02_CFG_EN_DLY(1) |
                VTSS_F_SD10G_LANE_TARGET_LANE_02_CFG_EN_MAIN(1) |
                VTSS_F_SD10G_LANE_TARGET_LANE_02_CFG_EN_ADV(1),
            VTSS_M_SD10G_LANE_TARGET_LANE_02_CFG_TAP_ADV_3_0 |
                VTSS_M_SD10G_LANE_TARGET_LANE_02_CFG_EN_DLY |
                VTSS_M_SD10G_LANE_TARGET_LANE_02_CFG_EN_MAIN |
                VTSS_M_SD10G_LANE_TARGET_LANE_02_CFG_EN_ADV);

    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_33(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_33_CFG_ITX_IPDRIVER_BASE_2_0((u32)ampl >> 6U),
            VTSS_M_SD10G_LANE_TARGET_LANE_33_CFG_ITX_IPDRIVER_BASE_2_0);

    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_52(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_52_CFG_IBIAS_TUNE_RESERVE_5_0((u32)ampl & 0x3FU),
            VTSS_M_SD10G_LANE_TARGET_LANE_52_CFG_IBIAS_TUNE_RESERVE_5_0);

    return VTSS_RC_OK;
}

static vtss_rc fa_port_10g_kr_tap_get(vtss_state_t  *vtss_state,
                                      vtss_port_no_t port_no,
                                      u16           *tap_dly,
                                      u16           *tap_adv,
                                      u16           *ampl)
{
    u32 sd_indx = 0U, sd_type, sd_tgt, val1, val2;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, sd_indx);

    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_04(sd_tgt), &val1);
    *tap_dly = (u16)VTSS_X_SD10G_LANE_TARGET_LANE_04_CFG_TAP_DLY_4_0(val1);

    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_02(sd_tgt), &val1);
    *tap_adv = (u16)VTSS_X_SD10G_LANE_TARGET_LANE_02_CFG_TAP_ADV_3_0(val1);

    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_33(sd_tgt), &val1);
    val1 = VTSS_X_SD10G_LANE_TARGET_LANE_33_CFG_ITX_IPDRIVER_BASE_2_0(val1) << 6U;
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_52(sd_tgt), &val2);
    *ampl = (u16)(val1 + val2);

    return VTSS_RC_OK;
}

vtss_rc fa_port_kr_tap_set(vtss_state_t        *vtss_state,
                           const vtss_port_no_t port_no,
                           u16                  tap_dly,
                           u16                  tap_adv,
                           u16                  ampl)
{
    u32 sd_indx = 0U, sd_type;
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    if (sd_type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
        VTSS_RC(fa_port_25g_kr_tap_set(vtss_state, port_no, tap_dly, tap_adv, ampl));
#endif
    } else {
        VTSS_RC(fa_port_10g_kr_tap_set(vtss_state, port_no, tap_dly, tap_adv, ampl));
    }

    return VTSS_RC_OK;
}

vtss_rc fa_port_kr_tap_get(vtss_state_t        *vtss_state,
                           const vtss_port_no_t port_no,
                           u16                 *tap_dly,
                           u16                 *tap_adv,
                           u16                 *ampl)
{
    u32 sd_indx = 0U, sd_type;
    // CM = tap_adv, CP = tap_dly, C0 = ampl
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    if (sd_type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
        VTSS_RC(fa_port_25g_kr_tap_get(vtss_state, port_no, tap_dly, tap_adv, ampl));
#endif
    } else {
        VTSS_RC(fa_port_10g_kr_tap_get(vtss_state, port_no, tap_dly, tap_adv, ampl));
    }

    return VTSS_RC_OK;
}
#if defined(VTSS_FEATURE_PORT_KR_IRQ)
/** \brief 10G KR coefficient types */
typedef enum {
    VTSS_COEF_PRESET,
    VTSS_COEF_INIT,
    VTSS_COEF_CP1,
    VTSS_COEF_C0,
    VTSS_COEF_CM1,
} vtss_port_kr_coef_type_t;

/** \brief 10G KR coefficient action types */
typedef enum { VTSS_COEF_HOLD, VTSS_COEF_INCR, VTSS_COEF_DECR } vtss_port_kr_coef_update_t;

typedef enum {
    VTSS_COEF_NOT_UPDATED = 0,
    VTSS_COEF_UPDATED = 1,
    VTSS_COEF_MINIMUM = 2,
    VTSS_COEF_MAXIMUM = 3
} vtss_port_kr_coef_status_t;

#define BT(x) (1 << (x))

// vtss_port_kr_temp_storage_t kr_coef_store[VTSS_PORTS] = {0};

const char *raw_sts2txt(u32 frm_in)
{
    u32 action = 0;

    if ((frm_in & 0x3) > 0) {
        action = frm_in & 0x3;
    } else if ((frm_in & 0xc) > 0) {
        action = (frm_in >> 2) & 3;
    } else if ((frm_in & 0x30) > 0) {
        action = (frm_in >> 4) & 3;
    } else if ((frm_in & 0x3f) == 0) {
        action = 0;
    }
    if (action == 0) {
        return "NOT_UPDATED";
    } else if (action == 1) {
        return "UPDATED";
    } else if (action == 2) {
        return "MINUMUN";
    } else {
        return "MAXIMUM";
    }
}

vtss_port_kr_coef_status_t raw_sts2enum(u32 frm_in)
{
    u32 action = 0;

    if ((frm_in & 0x3) > 0) {
        action = frm_in & 0x3;
    } else if ((frm_in & 0xc) > 0) {
        action = (frm_in >> 2) & 3;
    } else if ((frm_in & 0x30) > 0) {
        action = (frm_in >> 4) & 3;
    } else if ((frm_in & 0x3f) == 0) {
        action = 0;
    }
    if (action == 0) {
        return VTSS_COEF_NOT_UPDATED;
    } else if (action == 1) {
        return VTSS_COEF_UPDATED;
    } else if (action == 2) {
        return VTSS_COEF_MINIMUM;
    } else {
        return VTSS_COEF_MAXIMUM; // must be 3
    }
}

const char *vtss_kr_status2txt(vtss_port_kr_coef_status_t sts)
{
    switch (sts) {
    case VTSS_COEF_NOT_UPDATED: return "NOT_UPDATED";
    case VTSS_COEF_UPDATED:     return "UPDATED";
    case VTSS_COEF_MINIMUM:     return "MINIMUM";
    case VTSS_COEF_MAXIMUM:     return "MAXIMUM";
    }
    return "?   ";
}

const char *vtss_kr_upd2txt(vtss_port_kr_coef_update_t upd)
{
    switch (upd) {
    case VTSS_COEF_HOLD: return "HOLD";
    case VTSS_COEF_INCR: return "INCR";
    case VTSS_COEF_DECR: return "DECR";
    }
    return "?   ";
}

const char *vtss_kr_coef2txt(vtss_port_kr_coef_type_t coef)
{
    switch (coef) {
    case VTSS_COEF_PRESET: return "PRESET";
    case VTSS_COEF_INIT:   return "INIT";
    case VTSS_COEF_CP1:    return "CP1";
    case VTSS_COEF_C0:     return "C0";
    case VTSS_COEF_CM1:    return "CM1";
    }
    return "?   ";
}

typedef enum {
    VTSS_KR_STS_UPDATED,
    VTSS_KR_STS_PCS2PMA_BELOW_30,
    VTSS_KR_STS_PCS2PMA_ABOVE_255,
    VTSS_KR_STS_TAP_DLY_BELOW_0,
    VTSS_KR_STS_TAP_DLY_ABOVE_31,
    VTSS_KR_STS_TAP_ADV_BELOW_0,
    VTSS_KR_STS_TAP_ADV_ABOVE_15,
    VTSS_KR_STS_ADV_DLY_ABOVE_LIMIT,
    VTSS_KR_STS_TAP_ADV_ABOVE_LIMIT,
    VTSS_KR_STS_ADV_DLY_OUT_OF_RANGE,
    VTSS_KR_STS_TAP_ADV_ABOVE_14,
    VTSS_KR_STS_TAP_AMP_BELOW_48,
    VTSS_KR_STS_AMP_CODE_BELOW_16,
    VTSS_KR_STS_AMP_CODE_ABOVE_94,
} vtss_port_kr_status_codes_t;

const char *vtss_kr_sts_code2txt(vtss_port_kr_status_codes_t sts)
{
    switch (sts) {
    case VTSS_KR_STS_UPDATED:              return "OK";
    case VTSS_KR_STS_PCS2PMA_BELOW_30:     return "PCS2PMA_BELOW_30";
    case VTSS_KR_STS_PCS2PMA_ABOVE_255:    return "PCS2PMA_ABOVE_255";
    case VTSS_KR_STS_TAP_DLY_BELOW_0:      return "TAP_DLY_BELOW_0";
    case VTSS_KR_STS_TAP_DLY_ABOVE_31:     return "TAP_DLY_ABOVE_31";
    case VTSS_KR_STS_TAP_ADV_BELOW_0:      return "TAP_ADV_BELOW_0";
    case VTSS_KR_STS_TAP_ADV_ABOVE_15:     return "TAP_ADV_ABOVE_15";
    case VTSS_KR_STS_ADV_DLY_ABOVE_LIMIT:  return "SUM_ADV_DLY_ABOVE_LIMIT";
    case VTSS_KR_STS_TAP_ADV_ABOVE_LIMIT:  return "TAP_ADV_ABOVE_LIMIT";
    case VTSS_KR_STS_ADV_DLY_OUT_OF_RANGE: return "SUM_ADV_DLY_OUT_OF_RANGE";
    case VTSS_KR_STS_TAP_ADV_ABOVE_14:     return "SUM_TAP_ADV_ABOVE_14";
    case VTSS_KR_STS_TAP_AMP_BELOW_48:     return "TAP_DLY_BELOW_48";
    case VTSS_KR_STS_AMP_CODE_BELOW_16:    return "AMP_CODE_BELOW_16";
    case VTSS_KR_STS_AMP_CODE_ABOVE_94:    return "AMP_CODE_ABOVE_94";
    }
    return "?   ";
}

static vtss_port_kr_coef_type_t coef2tap(u16 frm_in)
{
    if (BT(13) & frm_in) {
        return VTSS_COEF_PRESET;
    } else if (BT(12) & frm_in) {
        return VTSS_COEF_INIT;
    } else if ((frm_in & 0x3) > 0) {
        return VTSS_COEF_CM1;
    } else if ((frm_in & 0xc) > 0) {
        return VTSS_COEF_C0;
    } else if ((frm_in & 0x30) > 0) {
        return VTSS_COEF_CP1;
    }
    return VTSS_COEF_CM1;
}

static vtss_port_kr_coef_update_t coef2act(u16 frm_in)
{
    u32 action = 0;

    if ((frm_in & 0x3) > 0) {
        action = frm_in & 0x3;
    } else if ((frm_in & 0xc) > 0) {
        action = (frm_in >> 2) & 3;
    } else if ((frm_in & 0x30) > 0) {
        action = (frm_in >> 4) & 3;
    } else if ((frm_in & 0xf) == 0) {
        action = 0;
    }

    if (action == 1) {
        return VTSS_COEF_INCR;
    } else if (action == 2) {
        return VTSS_COEF_DECR;
    } else {
        return VTSS_COEF_HOLD;
    }
}

static vtss_port_kr_coef_status_t coef2sts(u16 frm_in)
{
    u16 action = 0;

    if ((frm_in & 0xc) > 0) {
        action = (frm_in >> 2) & 3;
    } else if ((frm_in & 0x30) > 0) {
        action = (frm_in >> 4) & 3;
    } else if ((frm_in & 0x3) > 0) {
        action = frm_in & 0x3;
    }
    if (action == 1) {
        return VTSS_COEF_UPDATED;
    } else if (action == 2) {
        return VTSS_COEF_MINIMUM;
    } else if (action == 3) {
        return VTSS_COEF_MAXIMUM;
    }
    return VTSS_COEF_NOT_UPDATED;
}

static u16 sts2rawsts(vtss_port_kr_coef_type_t tap, vtss_port_kr_coef_status_t status, u16 sts_out)
{
    if ((tap == VTSS_COEF_PRESET) || (tap == VTSS_COEF_INIT)) {
        return (sts_out);
    } else if (tap == VTSS_COEF_CP1) {
        return (status = status << 4);
    } else if (tap == VTSS_COEF_C0) {
        return (status = status << 2);
    }
    return status;
}

// GUC algorithm for 10G TxEQ KR tuning
static vtss_port_kr_status_codes_t fa_coef_status_10g_calc(u32       p,
                                                           const u16 coef_in,
                                                           u32      *pcs2pma,
                                                           u32      *tap_dly,
                                                           u32      *tap_adv,
                                                           u16      *status_out,
                                                           BOOL      verify_only)
{
    u32                         dG = 0, dCd = 0, dCa = 0, adv_dly_sum = 99, tap_adv_max = 99;
    int                         _pcs2pma = *pcs2pma, _tap_dly = *tap_dly, _tap_adv = *tap_adv;
    vtss_port_kr_coef_status_t  status = VTSS_COEF_UPDATED;
    vtss_port_kr_status_codes_t sts_code = VTSS_KR_STS_UPDATED;
    vtss_port_kr_coef_type_t    tap = coef2tap(coef_in);
    vtss_port_kr_coef_update_t  action = coef2act(coef_in);

    switch (tap) {
    case VTSS_COEF_PRESET:
        _pcs2pma = 192;
        _tap_adv = 0;
        _tap_dly = 0;
        *status_out = ((VTSS_COEF_UPDATED << 4) | (VTSS_COEF_MAXIMUM << 2) | VTSS_COEF_UPDATED);
        break;
    case VTSS_COEF_INIT:
        _pcs2pma = 192;
        _tap_adv = 4;
        _tap_dly = 22;
        *status_out = ((VTSS_COEF_UPDATED << 4) | (VTSS_COEF_UPDATED << 2) | VTSS_COEF_UPDATED);
        break;
    case VTSS_COEF_CP1:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (30 <= _pcs2pma && _pcs2pma <= 75) {
            if (0 <= _tap_dly && _tap_dly <= 11) {
                dG = 9;
                dCd = 3;
            } else if (12 <= _tap_dly && _tap_dly <= 31) {
                dG = 6;
                dCd = 2;
            }
        } else if (76 <= _pcs2pma && _pcs2pma <= 115) {
            dG = 7;
            dCd = 2;
        } else if (116 <= _pcs2pma && _pcs2pma <= 145) {
            dG = 9;
            dCd = 2;
        } else if (146 <= _pcs2pma && _pcs2pma <= 175) {
            if (0 <= _tap_dly && _tap_dly <= 11) {
                dG = 10;
                dCd = 2;
            } else if (12 <= _tap_dly && _tap_dly <= 31) {
                dG = 5;
                dCd = 1;
                tap_adv_max = 14;
            }
        } else if (176 <= _pcs2pma && _pcs2pma <= 199) {
            if (0 <= _tap_dly && _tap_dly <= 11) {
                dG = 11;
                dCd = 2;
            } else if (12 <= _tap_dly && _tap_dly <= 31) {
                dG = 5;
                dCd = 1;
                tap_adv_max = 14;
            }
        } else if (200 <= _pcs2pma && _pcs2pma <= 255) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 5;
                dCd = 1;
                tap_adv_max = 14;
            }
        } else {
            VTSS_E("Should not occur (pcs2pma=%d)", _pcs2pma);
        }
        if (!verify_only) {
            _tap_dly = (action == VTSS_COEF_INCR) ? _tap_dly - dCd : _tap_dly + dCd;
            _pcs2pma = (action == VTSS_COEF_INCR) ? _pcs2pma - dG : _pcs2pma + dG;
        }

        if (_pcs2pma < 30) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_PCS2PMA_BELOW_30;
        } else if (_pcs2pma > 255) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_PCS2PMA_ABOVE_255;
        } else if (_tap_dly < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        } else if (_tap_adv > tap_adv_max) {
            status = (action == VTSS_COEF_INCR) ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_ABOVE_14;
        }
        break;
    case VTSS_COEF_C0:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }

        if (30 <= _pcs2pma && _pcs2pma <= 200) {
            if (0 <= _tap_dly && _tap_dly <= 14) {
                dG = 12;
                dCd = 0;
            } else if (15 <= _tap_dly && _tap_dly <= 31) {
                dG = 7;
                dCd = 1;
                tap_adv_max = 14;
            }
        } else if (201 <= _pcs2pma && _pcs2pma <= 255) {
            if (0 <= _tap_dly && _tap_dly <= 14) {
                dG = 12;
                dCd = 0;
            } else if (15 <= _tap_dly && _tap_dly <= 31) {
                dG = 5;
                dCd = 1;
                tap_adv_max = 14;
            }
        } else {
            VTSS_E("Should not occur (pcs2pma=%d)", _pcs2pma);
        }
        if (!verify_only) {
            _tap_dly = (action == VTSS_COEF_INCR) ? _tap_dly - dCd : _tap_dly + dCd;
            _pcs2pma = (action == VTSS_COEF_INCR) ? _pcs2pma + dG : _pcs2pma - dG;
        }

        if (_pcs2pma < 30) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_PCS2PMA_BELOW_30;
        } else if (_pcs2pma > 255) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_PCS2PMA_ABOVE_255;
        } else if (_tap_dly < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        } else if (_tap_adv > tap_adv_max) {
            status = action == VTSS_COEF_INCR ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_ABOVE_LIMIT;
        }

        break;
    case VTSS_COEF_CM1:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (30 <= _pcs2pma && _pcs2pma <= 75) {
            if (0 <= _tap_dly && _tap_dly <= 11) {
                dG = 9;
                dCa = 3;
                dCd = 0;
            } else if (12 <= _tap_dly && _tap_dly <= 31) {
                dG = 6;
                dCa = 3;
                dCd = 1;
            }
        } else if (76 <= _pcs2pma && _pcs2pma <= 149) {
            if (0 <= _tap_dly && _tap_dly <= 19) {
                dG = 7;
                dCa = 2;
                dCd = 0;
            } else if (20 <= _tap_dly && _tap_dly <= 31) {
                dG = 4;
                dCa = 2;
                dCd = 1;
            }
        } else if (150 <= _pcs2pma && _pcs2pma <= 187) {
            if (0 <= _tap_dly && _tap_dly <= 13) {
                dG = 10;
                dCa = 2;
                dCd = 0;
            } else if (14 <= _tap_dly && _tap_dly <= 31) {
                dG = 6;
                dCa = 2;
                dCd = 1;
            }
        } else if (188 <= _pcs2pma && _pcs2pma <= 200) {
            if (0 <= _tap_dly && _tap_dly <= 10) {
                dG = 10;
                dCa = 2;
                dCd = 0;
            } else if (11 <= _tap_dly && _tap_dly <= 31) {
                dG = 6;
                dCa = 2;
                dCd = 1;
            }
        } else if (201 <= _pcs2pma && _pcs2pma <= 220) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 12;
                dCa = 2;
                dCd = 0;
                adv_dly_sum = 22;
            }
        } else if (221 <= _pcs2pma && _pcs2pma <= 255) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 12;
                dCa = 2;
                dCd = 0;
                adv_dly_sum = 18;
            }
        } else {
            VTSS_E("Should not occur (pcs2pma=%d)", _pcs2pma);
        }
        if (!verify_only) {
            _tap_dly = (action == VTSS_COEF_INCR) ? _tap_dly + dCd : _tap_dly - dCd;
            _pcs2pma = (action == VTSS_COEF_INCR) ? _pcs2pma - dG : _pcs2pma + dG;
            _tap_adv = (action == VTSS_COEF_INCR) ? _tap_adv - dCa : _tap_adv + dCa;
        }
        if (_pcs2pma < 30) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_PCS2PMA_BELOW_30;
        } else if (_pcs2pma > 255) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_PCS2PMA_ABOVE_255;
        } else if (_tap_dly < 0) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        } else if (_tap_adv < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_BELOW_0;
        } else if ((_tap_adv + _tap_dly) >= adv_dly_sum) {
            status =
                (action == VTSS_COEF_INCR) ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM; // Workaround
            sts_code = VTSS_KR_STS_ADV_DLY_ABOVE_LIMIT;
        }

        break;
    default: {
        VTSS_E("COEF tap not supported");
    }
    }

    if (status == VTSS_COEF_UPDATED) {
        // Common restrictions
        if (214 <= _pcs2pma && _pcs2pma <= 250) {
            if (_tap_adv + _tap_dly > 37) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (129 <= _pcs2pma && _pcs2pma <= 213) {
            if (_tap_adv + _tap_dly > 36) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (77 <= _pcs2pma && _pcs2pma <= 128) {
            if (_tap_adv + _tap_dly > 35) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (43 <= _pcs2pma && _pcs2pma <= 76) {
            if (_tap_adv + _tap_dly > 34) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (30 <= _pcs2pma && _pcs2pma <= 42) {
            if (_tap_adv + _tap_dly > 33) {
                status = VTSS_COEF_MINIMUM;
            }
        }
        if (status != VTSS_COEF_UPDATED) {
            sts_code = VTSS_KR_STS_ADV_DLY_OUT_OF_RANGE;
        }
    }

    if (((action == VTSS_COEF_INCR) && (status == VTSS_COEF_MINIMUM)) ||
        ((action == VTSS_COEF_DECR) && (status == VTSS_COEF_MAXIMUM))) {
        VTSS_E(
            "FAILURE! p:%d Tap:%s Action:%s  _pcs2pma=%d (in:%d) _tap_dly=%d (in:%d)  _tap_adv=%d (in:%d) (dly+adv=%d) -> Status:%s (Reason:%s)\n",
            p, vtss_kr_coef2txt(tap), vtss_kr_upd2txt(action), _pcs2pma, *pcs2pma, _tap_dly,
            *tap_dly, _tap_adv, *tap_adv, _tap_adv + _tap_dly, vtss_kr_status2txt(status),
            vtss_kr_sts_code2txt(sts_code));
    }

    *status_out = sts2rawsts(tap, status, *status_out);
    *tap_dly = _tap_dly;
    *pcs2pma = _pcs2pma;
    *tap_adv = _tap_adv;

    return sts_code;
}

#if defined(VTSS_FEATURE_SD_25G)
// GUC algorithm for 25G TxEQ KR tuning
static vtss_port_kr_status_codes_t fa_coef_status_25g_calc(u32       p,
                                                           const u16 coef_in,
                                                           u32      *amp_code,
                                                           u32      *tap_dly,
                                                           u32      *tap_adv,
                                                           u16      *status_out,
                                                           BOOL      verify_only)
{
    int                         _amp_code = *amp_code, _tap_dly = *tap_dly, _tap_adv = *tap_adv;
    vtss_port_kr_coef_status_t  status = VTSS_COEF_UPDATED;
    vtss_port_kr_status_codes_t sts_code = VTSS_KR_STS_UPDATED;
    vtss_port_kr_coef_type_t    tap = coef2tap(coef_in);
    vtss_port_kr_coef_update_t  action = coef2act(coef_in);

    switch (tap) {
    case VTSS_COEF_PRESET:
        _amp_code = 80;
        _tap_adv = 0;
        _tap_dly = 0;
        *status_out = ((VTSS_COEF_UPDATED << 4) | (VTSS_COEF_MAXIMUM << 2) | VTSS_COEF_UPDATED);
        break;
    case VTSS_COEF_INIT:
        _amp_code = 80;
        _tap_adv = 4;
        _tap_dly = 22;
        *status_out = ((VTSS_COEF_UPDATED << 4) | (VTSS_COEF_UPDATED << 2) | VTSS_COEF_UPDATED);
        break;
    case VTSS_COEF_CP1:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (0 <= _tap_dly && _tap_dly <= 31) {
            if (!verify_only) {
                if (action == VTSS_COEF_INCR) {
                    _tap_dly -= 2;
                } else {
                    _tap_dly += 2;
                }
            }
        } else {
            VTSS_E("Should not occur (_tap_dly=%d)", _tap_dly);
        }
        if (_tap_dly < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        }
        break;
    case VTSS_COEF_C0:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (48 <= _amp_code && _amp_code <= 94) {
            if (!verify_only) {
                if (action == VTSS_COEF_INCR) {
                    _amp_code += 1;
                } else {
                    _amp_code -= 1;
                }
            }
        } else {
            VTSS_E("Should not occur (_amp_code=%d)", _amp_code);
        }
        if (_amp_code < 48) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_AMP_BELOW_48;
        } else if (_amp_code > 94) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_ABOVE_94;
        }
        break;
    case VTSS_COEF_CM1:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (0 <= _tap_adv && _tap_adv <= 15) {
            if (!verify_only) {
                if (action == VTSS_COEF_INCR) {
                    _tap_adv -= 2;
                } else {
                    _tap_adv += 2;
                }
            }
        } else {
            VTSS_E("Should not occur (_tap_adv=%d)", _tap_adv);
        }
        if (_tap_adv < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_BELOW_0;
        } else if (_tap_adv > 15) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_ABOVE_15;
        }
        break;
    default: {
        VTSS_E("COEF tap not supported");
    }
    }

    if (((action == VTSS_COEF_INCR) && (status == VTSS_COEF_MINIMUM)) ||
        ((action == VTSS_COEF_DECR) && (status == VTSS_COEF_MAXIMUM))) {
        VTSS_E(
            "FAILURE! p:%d Tap:%s Action:%s  _pcs2pma=%d (in:%d) _tap_dly=%d (in:%d)  _tap_adv=%d (in:%d) (dly+adv=%d) -> Status:%s (Reason:%s)\n",
            p, vtss_kr_coef2txt(tap), vtss_kr_upd2txt(action), _amp_code, *amp_code, _tap_dly,
            *tap_dly, _tap_adv, *tap_adv, _tap_adv + _tap_dly, vtss_kr_status2txt(status),
            vtss_kr_sts_code2txt(sts_code));
    }

    *status_out = sts2rawsts(tap, status, *status_out);

    *tap_dly = _tap_dly;
    *amp_code = _amp_code;
    *tap_adv = _tap_adv;

    return sts_code;
}

// BOOL c0_done[VTSS_PORTS] = {0};
//  GUC algorithm for 25G @ 10G TxEQ KR tuning
static vtss_port_kr_status_codes_t fa_coef_status_25g_10g_calc(vtss_state_t *vtss_state,
                                                               u32           p,
                                                               const u16     coef_in,
                                                               u32          *amp_code,
                                                               u32          *tap_dly,
                                                               u32          *tap_adv,
                                                               u16          *status_out,
                                                               BOOL          verify_only)
{
    u32                         dG = 0, dCd = 0, dCa = 0, adv_dly_sum = 99, tap_adv_max = 99;
    int                         _amp_code = *amp_code, _tap_dly = *tap_dly, _tap_adv = *tap_adv;
    vtss_port_kr_coef_status_t  status = VTSS_COEF_UPDATED;
    vtss_port_kr_status_codes_t sts_code = VTSS_KR_STS_UPDATED;
    vtss_port_kr_coef_type_t    tap = coef2tap(coef_in);
    vtss_port_kr_coef_update_t  action = coef2act(coef_in);
    BOOL                       *c0_done = &vtss_state->port.kr_store[p].c0_done;

    switch (tap) {
    case VTSS_COEF_PRESET:
        _amp_code = 80;
        _tap_adv = 0;
        _tap_dly = 0;
        *c0_done = FALSE;
        *status_out = ((VTSS_COEF_UPDATED << 4) | (VTSS_COEF_MAXIMUM << 2) | VTSS_COEF_UPDATED);
        break;
    case VTSS_COEF_INIT:
        _amp_code = 80;
        _tap_adv = 4;
        _tap_dly = 22;
        *c0_done = FALSE;
        *status_out = ((VTSS_COEF_UPDATED << 4) | (VTSS_COEF_UPDATED << 2) | VTSS_COEF_UPDATED);
        break;
    case VTSS_COEF_CP1:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (16 <= _amp_code && _amp_code <= 35) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCd = 3;
            }
        } else if (36 <= _amp_code && _amp_code <= 48) {
            if (0 <= _tap_dly && _tap_dly <= 9) {
                dG = 4;
                dCd = 3;
            } else if (10 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCd = 2;
            }
        } else if (49 <= _amp_code && _amp_code <= 58) {
            if (0 <= _tap_dly && _tap_dly <= 4) {
                dG = 4;
                dCd = 3;
            } else if (5 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCd = 2;
            }
        } else if (59 <= _amp_code && _amp_code <= 66) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCd = 2;
            }
        } else if (67 <= _amp_code && _amp_code <= 70) {
            if (0 <= _tap_dly && _tap_dly <= 17) {
                dG = 3;
                dCd = 2;
            } else if (18 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 1;
            }
        } else if (71 <= _amp_code && _amp_code <= 76) {
            if (0 <= _tap_dly && _tap_dly <= 18) {
                dG = 3;
                dCd = 2;
                adv_dly_sum = 28;
            } else if (19 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 1;
                adv_dly_sum = 28;
            }
        } else if (77 <= _amp_code && _amp_code <= 82) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCd = 2;
                adv_dly_sum = 28;
            }
        } else if (83 <= _amp_code && _amp_code <= 88) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 2;
                if (!*c0_done) {
                    adv_dly_sum = 17;
                } else {
                    adv_dly_sum = _tap_dly + _tap_dly;
                }
            }
        } else if (89 <= _amp_code && _amp_code <= 94) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 1;
                dCd = 1;
                tap_adv_max = 13;
            }
        } else {
            VTSS_E("Should not occur (amp_code=%d)", _amp_code);
        }
        if (!verify_only) {
            _tap_dly = (action == VTSS_COEF_INCR) ? _tap_dly - dCd : _tap_dly + dCd;
            _amp_code = (action == VTSS_COEF_INCR) ? _amp_code - dG : _amp_code + dG;
        }
        if (_amp_code < 16) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_BELOW_16;
        } else if (_amp_code > 94) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_ABOVE_94;
        } else if (_tap_dly < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        } else if (_tap_adv > tap_adv_max) {
            status = (action == VTSS_COEF_INCR) ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_ABOVE_LIMIT;
        } else if ((_tap_adv + _tap_dly) > adv_dly_sum) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_ADV_DLY_ABOVE_LIMIT;
        }
        break;
    case VTSS_COEF_C0:
        *c0_done = TRUE;
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (16 <= _amp_code && _amp_code <= 28) {
            if (0 <= _tap_dly && _tap_dly <= 12) {
                dG = 5;
                dCd = 0;
            } else if (13 <= _tap_dly && _tap_dly <= 31) {
                dG = 5;
                dCd = 1;
            }
        } else if (29 <= _amp_code && _amp_code <= 55) {
            if (0 <= _tap_dly && _tap_dly <= 9) {
                dG = 4;
                dCd = 0;
            } else if (10 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCd = 1;
            }
        } else if (56 <= _amp_code && _amp_code <= 71) {
            if (0 <= _tap_dly && _tap_dly <= 9) {
                dG = 3;
                dCd = 0;
            } else if (10 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 1;
            }
        } else if (72 <= _amp_code && _amp_code <= 78) {
            if (0 <= _tap_dly && _tap_dly <= 12) {
                dG = 3;
                dCd = 0;
            } else if (13 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 1;
            }
        } else if (79 <= _amp_code && _amp_code <= 84) {
            if (0 <= _tap_dly && _tap_dly <= 18) {
                dG = 3;
                dCd = 0;
                adv_dly_sum = 27;
            } else if (19 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 1;
            }
        } else if (85 <= _amp_code && _amp_code <= 94) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCd = 0;
                adv_dly_sum = 25; // 24 Workaround
            }
        } else {
            VTSS_E("Should not occur (amp_code=%d)", _amp_code);
        }
        if (!verify_only) {
            _tap_dly = (action == VTSS_COEF_INCR) ? _tap_dly - dCd : _tap_dly + dCd;
            _amp_code = (action == VTSS_COEF_INCR) ? _amp_code + dG : _amp_code - dG;
        }
        if (_amp_code < 16) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_BELOW_16;
        } else if (_amp_code > 94) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_ABOVE_94;
        } else if (_tap_dly < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        } else if ((_tap_adv + _tap_dly) > adv_dly_sum) {
            status =
                (action == VTSS_COEF_INCR) ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM; // Workaround
            sts_code = VTSS_KR_STS_ADV_DLY_ABOVE_LIMIT;
        }
        break;
    case VTSS_COEF_CM1:
        if (action == VTSS_COEF_HOLD) {
            status = VTSS_COEF_NOT_UPDATED;
            break;
        }
        if (16 <= _amp_code && _amp_code <= 47) {
            if (0 <= _tap_dly && _tap_dly <= 8) {
                dG = 3;
                dCa = 3;
                dCd = 0;
            } else if (9 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCa = 3;
                dCd = 1;
            }
        } else if (48 <= _amp_code && _amp_code <= 53) {
            if (0 <= _tap_dly && _tap_dly <= 8) {
                dG = 4;
                dCa = 3;
                dCd = 0;
            } else if (9 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCa = 3;
                dCd = 1;
            }
        } else if (54 <= _amp_code && _amp_code <= 69) {
            if (0 <= _tap_dly && _tap_dly <= 20) {
                dG = 3;
                dCa = 2;
                dCd = 0;
            } else if (31 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCa = 2;
                dCd = 1;
            }
        } else if (70 <= _amp_code && _amp_code <= 74) {
            if (0 <= _tap_dly && _tap_dly <= 17) {
                dG = 3;
                dCa = 2;
                dCd = 0;
            } else if (18 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCa = 2;
                dCd = 1;
            }
        } else if (75 <= _amp_code && _amp_code <= 82) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 3;
                dCa = 2;
                dCd = 0;
                adv_dly_sum = 27;
            }
        } else if (83 <= _amp_code && _amp_code <= 90) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 2;
                dCa = 2;
                dCd = 0;
                adv_dly_sum = 17;
            }
        } else if (91 <= _amp_code && _amp_code <= 94) {
            if (0 <= _tap_dly && _tap_dly <= 31) {
                dG = 1;
                dCa = 1;
                dCd = 0;
                tap_adv_max = 13;
            }
        } else {
            VTSS_E("Should not occur (amp_code=%d)", _amp_code);
        }
        if (!verify_only) {
            _tap_dly = (action == VTSS_COEF_INCR) ? _tap_dly + dCd : _tap_dly - dCd;
            _amp_code = (action == VTSS_COEF_INCR) ? _amp_code - dG : _amp_code + dG;
            _tap_adv = (action == VTSS_COEF_INCR) ? _tap_adv - dCa : _tap_adv + dCa;
        }
        if (_amp_code < 16) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_BELOW_16;
        } else if (_amp_code > 94) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_AMP_CODE_ABOVE_94;
        } else if (_tap_dly < 0) {
            status = VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_BELOW_0;
        } else if (_tap_dly > 31) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_DLY_ABOVE_31;
        } else if (_tap_adv < 0) {
            status = VTSS_COEF_MAXIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_BELOW_0;
        } else if ((_tap_adv + _tap_dly) > adv_dly_sum) {
            status = (action == VTSS_COEF_INCR) ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_ADV_DLY_ABOVE_LIMIT;
        } else if (_tap_adv > tap_adv_max) {
            status = (action == VTSS_COEF_INCR) ? VTSS_COEF_MAXIMUM : VTSS_COEF_MINIMUM;
            sts_code = VTSS_KR_STS_TAP_ADV_ABOVE_LIMIT;
        }

        break;
    default: {
        VTSS_E("COEF tap not supported");
    }
    }

    if (status == VTSS_COEF_UPDATED) {
        // Common restrictions
        if (86 <= _amp_code && _amp_code <= 94) {
            if (_tap_adv + _tap_dly > 37) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (61 <= _amp_code && _amp_code <= 85) {
            if (_tap_adv + _tap_dly > 36) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (44 <= _amp_code && _amp_code <= 60) {
            if (_tap_adv + _tap_dly > 35) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (30 <= _amp_code && _amp_code <= 43) {
            if (_tap_adv + _tap_dly > 34) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (18 <= _amp_code && _amp_code <= 29) {
            if (_tap_adv + _tap_dly > 33) {
                status = VTSS_COEF_MINIMUM;
            }
        } else if (16 <= _amp_code && _amp_code <= 17) {
            if (_tap_adv + _tap_dly > 32) {
                status = VTSS_COEF_MINIMUM;
            }
        }
        if (status != VTSS_COEF_UPDATED) {
            sts_code = VTSS_KR_STS_ADV_DLY_OUT_OF_RANGE;
        }
    }
    if (tap == VTSS_COEF_CP1 || tap == VTSS_COEF_C0 || tap == VTSS_COEF_CM1) {
        if (((action == VTSS_COEF_INCR) && (status == VTSS_COEF_MINIMUM)) ||
            ((action == VTSS_COEF_DECR) && (status == VTSS_COEF_MAXIMUM))) {
            VTSS_E(
                "FAILURE! p:%d Tap:%s Action:%s amp_code=%d->%d tap_dly=%d->%d tap_adv=%d->%d (dly+adv=%d) --> Status:%s (Reason:%s) (verify:%d)\n",
                p, vtss_kr_coef2txt(tap), vtss_kr_upd2txt(action), *amp_code, _amp_code, *tap_dly,
                _tap_dly, *tap_adv, _tap_adv, _tap_adv + _tap_dly, vtss_kr_status2txt(status),
                vtss_kr_sts_code2txt(sts_code), verify_only);
        }
    }

    *status_out = sts2rawsts(tap, status, *status_out);
    *tap_dly = _tap_dly;
    *amp_code = _amp_code;
    *tap_adv = _tap_adv;

    return sts_code;
    ;
}
#endif // VTSS_FEATURE_SD_25G

#if defined(VTSS_FEATURE_PORT_KR_IRQ)
vtss_rc fa_kr_coef2status(vtss_state_t                   *vtss_state,
                          const vtss_port_no_t            port_no,
                          const u16                       coef_in,
                          vtss_kr_status_results_t *const status_out)
{
    u32                          port = VTSS_CHIP_PORT(port_no);
    u16                          sts_tmp = 0;
    vtss_port_kr_temp_storage_t *st = &vtss_state->port.kr_store[port_no];
    vtss_port_kr_status_codes_t  int_status;
    vtss_port_kr_conf_t         *kr = &vtss_state->port.kr_conf[port_no];
    u32 amplitude = st->amplitude, tap_dly = st->tap_dly, tap_adv = st->tap_adv;

    // 1. Calculate next settings based on coeficent request
    // INIT/PRESET/INCR/DECR
    // 2. Verify calculated settings
    // 3. If PRESET/INIT or status == UPDATED: Apply calculated settings to the
    // Tx-EQ
    // 4. Return Status report incl actual TxEq settings

    if (VTSS_PORT_IS_10G(port)) { // 10GSD @ 10G
        int_status = fa_coef_status_10g_calc(port_no, coef_in, &amplitude, &tap_dly, &tap_adv,
                                             &sts_tmp, 0); // 10G Calculate
        if (int_status == VTSS_KR_STS_UPDATED) {
            int_status = fa_coef_status_10g_calc(port_no, coef_in, &amplitude, &tap_dly, &tap_adv,
                                                 &sts_tmp, 1); // 10G Verify
        }
    } else { // 25GSD @ 25GG
#if defined(VTSS_FEATURE_SD_25G)
        if (vtss_state->port.current_speed[port_no] == VTSS_SPEED_25G) {
            int_status = fa_coef_status_25g_calc(port_no, coef_in, &amplitude, &tap_dly, &tap_adv,
                                                 &sts_tmp, 0); // 25G Calculate
            if (int_status == VTSS_KR_STS_UPDATED) {
                int_status = fa_coef_status_25g_calc(port_no, coef_in, &amplitude, &tap_dly,
                                                     &tap_adv, &sts_tmp,
                                                     1); // 25G Verify
            }
        } else { // 25GSD @ 10G
            int_status =
                fa_coef_status_25g_10g_calc(vtss_state, port_no, coef_in, &amplitude, &tap_dly,
                                            &tap_adv, &sts_tmp, 0); // 25GSD@10G Calculate
            if (int_status == VTSS_KR_STS_UPDATED) {
                int_status = fa_coef_status_25g_10g_calc(vtss_state, port_no, coef_in, &amplitude,
                                                         &tap_dly, &tap_adv, &sts_tmp,
                                                         1); // 25GSD@10G Verify
            }
        }
#endif
    }

    if (coef2sts(sts_tmp) == VTSS_COEF_UPDATED || coef2tap(coef_in) == VTSS_COEF_PRESET ||
        coef2tap(coef_in) == VTSS_COEF_INIT) {
        st->amplitude = amplitude;
        st->tap_dly = tap_dly;
        st->tap_adv = tap_adv;
        if (!kr->train.no_eq_apply) { // for debug support
            VTSS_RC(fa_port_kr_tap_set(vtss_state, port_no, tap_dly, tap_adv,
                                       amplitude)); // Apply the settings
        }
    }
    status_out->status = sts_tmp; // Return status report
    status_out->cm1 = tap_adv;    // Also return the EQ values for debug purposes
    status_out->cp1 = tap_dly;
    status_out->c0 = amplitude;

    return VTSS_RC_OK;
}
#endif

#if defined(VTSS_FEATURE_SD_25G)
vtss_rc fa_serdes_40b_mode(vtss_state_t *vtss_state, u32 port_no)
{
    u32 indx = vtss_fa_port2sd_indx(vtss_state, port_no);
    u32 sd25g_tgt = VTSS_TO_SD25G_LANE(indx);

    // Change back to 25G 40 bit mode

    REG_WR(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt), 0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_40(sd25g_tgt), VTSS_F_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN(1),
            VTSS_M_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN);
    REG_WR(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt), 0xFF);

    REG_WRM(VTSS_SD25G_TARGET_CMU_01(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_01_CFG_TX_RSTB_15_8(0),
            VTSS_M_SD25G_TARGET_CMU_01_CFG_TX_RSTB_15_8);

    REG_WRM(VTSS_SD25G_TARGET_CMU_00(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_00_CFG_TX_RSTB_7_0(0),
            VTSS_M_SD25G_TARGET_CMU_00_CFG_TX_RSTB_7_0);

    REG_WRM(VTSS_SD25G_TARGET_CMU_1A(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_1A_R_DWIDTHCTRL_2_0(4),
            VTSS_M_SD25G_TARGET_CMU_1A_R_DWIDTHCTRL_2_0);

    REG_WRM(VTSS_SD25G_TARGET_CMU_30(sd25g_tgt),
            VTSS_F_SD25G_TARGET_CMU_30_R_TXFIFO_CK_DIV_PMAD_2_0(0) |
                VTSS_F_SD25G_TARGET_CMU_30_R_RXFIFO_CK_DIV_PMAD_2_0(0),
            VTSS_M_SD25G_TARGET_CMU_30_R_TXFIFO_CK_DIV_PMAD_2_0 |
                VTSS_M_SD25G_TARGET_CMU_30_R_RXFIFO_CK_DIV_PMAD_2_0);

    REG_WR(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt), 0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_18(sd25g_tgt),
            VTSS_F_SD25G_TARGET_LANE_18_LN_CFG_RXDIV_SEL_2_0(3),
            VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_RXDIV_SEL_2_0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_0C(sd25g_tgt),
            VTSS_F_SD25G_TARGET_LANE_0C_LN_CFG_PMA_TX_CK_BITWIDTH_2_0(3),
            VTSS_M_SD25G_TARGET_LANE_0C_LN_CFG_PMA_TX_CK_BITWIDTH_2_0);

    REG_WRM(VTSS_SD25G_TARGET_LANE_40(sd25g_tgt), VTSS_F_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN(0),
            VTSS_M_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN);

    REG_WRM(VTSS_SD25G_TARGET_LANE_40(sd25g_tgt), VTSS_F_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN(1),
            VTSS_M_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN);

    REG_WR(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt), 0xFF);

    REG_WRM(VTSS_SD25G_TARGET_CMU_01(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_01_CFG_TX_RSTB_15_8(0xFF),
            VTSS_M_SD25G_TARGET_CMU_01_CFG_TX_RSTB_15_8);

    REG_WRM(VTSS_SD25G_TARGET_CMU_00(sd25g_tgt), VTSS_F_SD25G_TARGET_CMU_00_CFG_TX_RSTB_7_0(0xFF),
            VTSS_M_SD25G_TARGET_CMU_00_CFG_TX_RSTB_7_0);

    return VTSS_RC_OK;
}
#endif

vtss_rc fa_serdes_tx_eq_tune(vtss_state_t              *vtss_state,
                             lmu_ss_t                  *ss,
                             u32                        port_no,
                             vtss_port_kr_coef_type_t   coef,
                             vtss_port_kr_coef_update_t action)
{
    vtss_kr_status_results_t status_out;
    u16                      coef_in = 0;
    u16                      action_sts = 0;
    const char              *action_out;

    if (coef == VTSS_COEF_PRESET) {
        coef_in = BT(13);
    } else if (coef == VTSS_COEF_INIT) {
        coef_in = BT(12);
    } else if ((coef == VTSS_COEF_CM1) && (action == VTSS_COEF_INCR)) {
        coef_in = 0x1;
    } else if ((coef == VTSS_COEF_CM1) && (action == VTSS_COEF_DECR)) {
        coef_in = 0x2;
    } else if ((coef == VTSS_COEF_C0) && (action == VTSS_COEF_INCR)) {
        coef_in = 2 << 0x1;
    } else if ((coef == VTSS_COEF_C0) && (action == VTSS_COEF_DECR)) {
        coef_in = 2 << 0x2;
    } else if ((coef == VTSS_COEF_CP1) && (action == VTSS_COEF_INCR)) {
        coef_in = 4 << 0x1;
    } else if ((coef == VTSS_COEF_CP1) && (action == VTSS_COEF_DECR)) {
        coef_in = 4 << 0x2;
    } else {
        pr("unsupported choice\n");
        return VTSS_RC_OK;
    }

    fa_kr_coef2status(vtss_state, port_no, coef_in, &status_out);

    if ((status_out.status & 0x3) > 0) {
        action_sts = status_out.status & 0x3;
    } else if ((status_out.status & 0xc) > 0) {
        action_sts = (status_out.status >> 2) & 3;
    } else if ((status_out.status & 0x30) > 0) {
        action_sts = (status_out.status >> 4) & 3;
    } else {
        action_sts = 0;
    }

    if (action_sts == 0) {
        action_out = "NOT_UPDATED";
    } else if (action_sts == 1) {
        action_out = "UPDATED";
    } else if (action_sts == 2) {
        action_out = "MIN";
    } else if (action_sts == 3) {
        action_out = "MAX";
    }
    pr("Results: %s [CM(tap_adv):%d CP(tap_dly):%d C0(amp):%d]\n", action_out, status_out.cm1,
       status_out.cp1, status_out.c0);

    return VTSS_RC_OK;
}

#endif /* VTSS_FEATURE_PORT_KR_IRQ */

static vtss_rc fa_port_kr_square_wave(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no, BOOL ena)
{
    u32 indx, type, sd_tgt;
    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        // User define square wave
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_96(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_97(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_98(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_99(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_9A(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_9B(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_9C(sd_tgt), 0xAA);
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_9D(sd_tgt), 0xAA);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_76(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_76_R_BIST_EN(ena),
                VTSS_M_SD10G_LANE_TARGET_LANE_76_R_BIST_EN);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_77(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK(ena),
                VTSS_M_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_74(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_74_R_BIST_TIMER_7_0(0),
                VTSS_M_SD10G_LANE_TARGET_LANE_74_R_BIST_TIMER_7_0);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_75(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_75_R_BIST_TIMER_15_8(0),
                VTSS_M_SD10G_LANE_TARGET_LANE_75_R_BIST_TIMER_15_8);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_76(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_76_R_BIST_MODE_2_0(7) | // User defined pattern
                    VTSS_F_SD10G_LANE_TARGET_LANE_76_R_FREE_RUN_MODE(1) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_76_R_BIST_ERRINJEC(0),
                VTSS_M_SD10G_LANE_TARGET_LANE_76_R_BIST_MODE_2_0 |
                    VTSS_M_SD10G_LANE_TARGET_LANE_76_R_FREE_RUN_MODE |
                    VTSS_M_SD10G_LANE_TARGET_LANE_76_R_BIST_ERRINJEC);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_77(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_77_R_BIST_ERRSTOP(0) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK_ZERO(1),
                VTSS_M_SD10G_LANE_TARGET_LANE_77_R_BIST_ERRSTOP |
                    VTSS_M_SD10G_LANE_TARGET_LANE_77_R_BIST_CHK_ZERO);

    } else {
#if defined(VTSS_FEATURE_SD_25G)
        // FA_SERDES_TYPE_25G
        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

        // User define square wave
        REG_WR(VTSS_SD25G_TARGET_CMU_21(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_22(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_23(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_24(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_25(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_26(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_27(sd_tgt), 0xAA);
        REG_WR(VTSS_SD25G_TARGET_CMU_28(sd_tgt), 0xAA);

        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

        REG_WRM(VTSS_SD25G_TARGET_LANE_33(sd_tgt), VTSS_F_SD25G_TARGET_LANE_33_LN_R_BIST_EN(ena),
                VTSS_M_SD25G_TARGET_LANE_33_LN_R_BIST_EN);

        REG_WRM(VTSS_SD25G_TARGET_LANE_34(sd_tgt), VTSS_F_SD25G_TARGET_LANE_34_LN_R_BIST_CHK(ena),
                VTSS_M_SD25G_TARGET_LANE_34_LN_R_BIST_CHK);

        REG_WRM(VTSS_SD25G_TARGET_LANE_46(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_46_LN_R_BIST_TIMER_7_0(0),
                VTSS_M_SD25G_TARGET_LANE_46_LN_R_BIST_TIMER_7_0);

        REG_WRM(VTSS_SD25G_TARGET_LANE_47(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_47_LN_R_BIST_TIMER_15_8(0),
                VTSS_M_SD25G_TARGET_LANE_47_LN_R_BIST_TIMER_15_8);

        REG_WRM(VTSS_SD25G_TARGET_LANE_33(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_33_LN_R_BIST_MODE_2_0(7),
                VTSS_M_SD25G_TARGET_LANE_33_LN_R_BIST_MODE_2_0);

        REG_WRM(VTSS_SD25G_TARGET_LANE_34(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_34_LN_R_FREE_RUN_MODE(1),
                VTSS_M_SD25G_TARGET_LANE_34_LN_R_FREE_RUN_MODE);

        REG_WRM(VTSS_SD25G_TARGET_LANE_33(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_33_LN_R_BIST_ERRINJEC(0),
                VTSS_M_SD25G_TARGET_LANE_33_LN_R_BIST_ERRINJEC);

        REG_WRM(VTSS_SD25G_TARGET_LANE_34(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_34_LN_R_BIST_ERRSTOP(0) |
                    VTSS_F_SD25G_TARGET_LANE_34_LN_R_BIST_CHK_ZERO(1),
                VTSS_M_SD25G_TARGET_LANE_34_LN_R_BIST_ERRSTOP |
                    VTSS_M_SD25G_TARGET_LANE_34_LN_R_BIST_CHK_ZERO);

        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
#endif
    }

    pr("Square wave %s\n", ena ? "started" : "stopped");
    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_dfe_set(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no, BOOL ena)
{
    u32 indx, type, sd_tgt, sd_lane_tgt = 0U;
    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);
    if (type == FA_SERDES_TYPE_6G) {
        sd_lane_tgt = VTSS_TO_SD_LANE(indx);
    } else if (type == FA_SERDES_TYPE_10G) {
        sd_lane_tgt = VTSS_TO_SD_LANE(indx + RT_SERDES_10G_START);
    } else {
        sd_lane_tgt = VTSS_TO_SD_LANE(indx + RT_SERDES_25G_START);
    }

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_EN_DFEDIG(ena) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_DFECK_EN(ena) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_ERRAMP_PD(!ena) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_DFE_PD(!ena),
                VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_EN_DFEDIG |
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_DFECK_EN |
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_ERRAMP_PD |
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_DFE_PD);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_22(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_22_CFG_DFETAP_EN_5_1(ena ? 0x1f : 0),
                VTSS_M_SD10G_LANE_TARGET_LANE_22_CFG_DFETAP_EN_5_1);
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1A(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_1A_CFG_PI_DFE_EN(ena),
                VTSS_M_SD10G_LANE_TARGET_LANE_1A_CFG_PI_DFE_EN);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_31(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_31_CFG_RSTN_DFEDIG(ena),
                VTSS_M_SD10G_LANE_TARGET_LANE_31_CFG_RSTN_DFEDIG);

        if (!ena) {
            REG_WRM_SET(VTSS_SD_LANE_TARGET_SD_LANE_CFG(sd_lane_tgt),
                        VTSS_M_SD_LANE_TARGET_SD_LANE_CFG_LANE_RST);
            VTSS_MSLEEP(1);
            REG_WRM_CLR(VTSS_SD_LANE_TARGET_SD_LANE_CFG(sd_lane_tgt),
                        VTSS_M_SD_LANE_TARGET_SD_LANE_CFG_LANE_RST);
        }
        if (ena) {
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1C(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_1C_CFG_DFEDIG_BYP_5_0(0),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1C_CFG_DFEDIG_BYP_5_0);
        }

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_31(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_31_CFG_RSTN_DFEDIG(ena),
                VTSS_M_SD10G_LANE_TARGET_LANE_31_CFG_RSTN_DFEDIG);

    } else {
#if defined(VTSS_FEATURE_SD_25G)
        REG_WRM(VTSS_SD25G_TARGET_LANE_0E(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_0E_LN_CFG_EN_DFEDIG(ena),
                VTSS_M_SD25G_TARGET_LANE_0E_LN_CFG_EN_DFEDIG);
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_0D(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0D_LN_CFG_DFECK_EN);
        REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD(!ena),
                VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD);
        REG_WRM(VTSS_SD25G_TARGET_LANE_0F(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_0F_LN_CFG_DFETAP_EN_5_1(ena ? 0x1F : 0),
                VTSS_M_SD25G_TARGET_LANE_0F_LN_CFG_DFETAP_EN_5_1);
        REG_WRM(VTSS_SD25G_TARGET_LANE_18(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_18_LN_CFG_ERRAMP_PD(!ena),
                VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_ERRAMP_PD);
        REG_WRM(VTSS_SD25G_TARGET_LANE_1D(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_1D_LN_CFG_PI_DFE_EN(ena),
                VTSS_M_SD25G_TARGET_LANE_1D_LN_CFG_PI_DFE_EN);
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_0D(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_0D_LN_CFG_SUMMER_EN);
        REG_WRM(VTSS_SD25G_TARGET_LANE_2E(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG(ena),
                VTSS_M_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG);
        REG_WRM_SET(VTSS_SD25G_CFG_TARGET_SD_LANE_CFG(sd_lane_tgt),
                    VTSS_M_SD25G_CFG_TARGET_SD_LANE_CFG_LANE_RST);
        VTSS_MSLEEP(1);
        REG_WRM_CLR(VTSS_SD25G_CFG_TARGET_SD_LANE_CFG(sd_lane_tgt),
                    VTSS_M_SD25G_CFG_TARGET_SD_LANE_CFG_LANE_RST);
#endif
    }

    pr("DFE %s\n", ena ? "enabled" : "disabled");
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SD_25G)
static vtss_rc fa_serdes_oscal_set(vtss_state_t *vtss_state, u32 sd_tgt, u32 port_no)
{
    u32 val;
    REG_WRM_CLR(VTSS_SD25G_TARGET_CMU_FF(sd_tgt), VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
    REG_WRM_SET(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD);
    REG_RD(VTSS_SD25G_TARGET_LANE_44(sd_tgt), &val);
    u32 read_cfg_reserve = VTSS_X_SD25G_TARGET_LANE_44_LN_CFG_RX_RESERVE_7_0(val);
    REG_WRM(VTSS_SD25G_TARGET_LANE_44(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_44_LN_CFG_RX_RESERVE_7_0(read_cfg_reserve & 0xbf),
            VTSS_M_SD25G_TARGET_LANE_44_LN_CFG_RX_RESERVE_7_0);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_0D(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0D_LN_CFG_DMUX_PD);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_0E(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0E_LN_CFG_DMUX_CLK_PD);
    REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD(0),
            VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD);
    REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD(1),
            VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD);
    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt), VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_oscal_ena(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no)
{
    u32 indx, type, sd_tgt;
    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);
    VTSS_RC(fa_serdes_oscal_set(vtss_state, sd_tgt, port_no));

    pr("Offset calibration done\n");
    return VTSS_RC_OK;
}
#endif

static vtss_rc fa_serdes_dfe_read(vtss_state_t *vtss_state,
                                  lmu_ss_t     *ss,
                                  u32           port_no,
                                  u32          *h1,
                                  u32          *h2,
                                  u32          *h3,
                                  u32          *h4,
                                  u32          *h5,
                                  u32          *dlev)
{
    u32 indx, type, val, sd_tgt;
    u32 h1_val, h2_val, h3_val, h4_val, h5_val, dlev_val;

    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C5(sd_tgt), &val);
        h1_val = val;
        if (ss != NULL) {
            pr("ln_h1 (max 0x1F)  :0x%x\n", val);
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C6(sd_tgt), &val);
        h2_val = val;
        if (ss != NULL) {
            pr("ln_h2 (max 0x1F)  :0x%x\n", val);
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C7(sd_tgt), &val);
        h3_val = val;
        if (ss != NULL) {
            pr("ln_h3 (max 0xF)   :0x%x\n", val);
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C8(sd_tgt), &val);
        h4_val = val;
        if (ss != NULL) {
            pr("ln_h4 (max 0xF)   :0x%x\n", val);
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C9(sd_tgt), &val);
        h5_val = val;
        if (ss != NULL) {
            pr("ln_h5 (max 0xF)   :0x%x\n", val);
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_CA(sd_tgt), &val);
        dlev_val = val;
        if (ss != NULL) {
            pr("ln_dlev (max 0x7F):0x%x\n", val);
        }
    } else {
#if defined(VTSS_FEATURE_SD_25G)
        REG_RD(VTSS_SD25G_TARGET_LANE_CA(sd_tgt), &val);
        h1_val = val;
        if (ss != NULL) {
            pr("ln_h1 (max 0x1F)  :0x%x\n", val);
        }
        REG_RD(VTSS_SD25G_TARGET_LANE_CB(sd_tgt), &val);
        h2_val = val;
        if (ss != NULL) {
            pr("ln_h2 (max 0x1F)  :0x%x\n", val);
        }
        REG_RD(VTSS_SD25G_TARGET_LANE_CC(sd_tgt), &val);
        h3_val = val;
        if (ss != NULL) {
            pr("ln_h3 (max 0xF)   :0x%x\n", val);
        }
        REG_RD(VTSS_SD25G_TARGET_LANE_CD(sd_tgt), &val);
        h4_val = val;
        if (ss != NULL) {
            pr("ln_h4 (max 0xF)   :0x%x\n", val);
        }
        REG_RD(VTSS_SD25G_TARGET_LANE_CE(sd_tgt), &val);
        h5_val = val;
        if (ss != NULL) {
            pr("ln_h5 (max 0xF)   :0x%x\n", val);
        }
        REG_RD(VTSS_SD25G_TARGET_LANE_CF(sd_tgt), &val);
        dlev_val = val;
        if (ss != NULL) {
            pr("ln_dlev (max 0x7F):0x%x\n", val);
        }
#else
        h1_val = h2_val = h3_val = h4_val = h5_val = dlev_val = 0;
#endif
    }

    /* Return values via output parameters if provided */
    if (h1 != NULL) {
        *h1 = h1_val;
    }
    if (h2 != NULL) {
        *h2 = h2_val;
    }
    if (h3 != NULL) {
        *h3 = h3_val;
    }
    if (h4 != NULL) {
        *h4 = h4_val;
    }
    if (h5 != NULL) {
        *h5 = h5_val;
    }
    if (dlev != NULL) {
        *dlev = dlev_val;
    }

    return VTSS_RC_OK;
}

#define CTLE_PRM_RANGE   16U
#define EYE_NUM_MEASURES 3U

static u32 fa_get_best_eye_indx(u16 *array, u32 len)
{
    u32 max_height = 0U, equals = 0U, found_hig = 0U;
    u32 i, indx = 0U, repl = 0U, max_repl = 0U;

    for (i = 0U; i < len; i++) {
        if (array[i] > max_height) {
            max_height = array[i];
        }
    }
    // Find the midfield of the identcial max height posistions in a row
    i = 0U;
    while (i < len) {
        if (array[i] == max_height) {
            for (u32 a = i; a < len; a++) {
                if (array[a] == max_height) {
                    repl++;
                    if (a + 1U != len) {
                        continue;
                    }
                }
                if (repl > max_repl) {
                    max_repl = repl;
                    indx = i;
                    i = a;
                }
                repl = 0U;
                if (max_repl == 1U) {
                    equals++;
                }
                break;
            }
        }
        i++;
    }
    // Find the midfield of identcial single height posistions
    if (max_repl == 1U && equals > 1U) {
        for (indx = 0U; indx < len; indx++) {
            if (array[indx] == max_height) {
                found_hig++;
            }
            if (found_hig == equals / 2U) {
                break;
            }
        }
    }

    return indx + (max_repl / 2U);
}

u32 fa_eye_height_num(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 num)
{
    u32 eye[5] = {}, eye_sum = 0U;

    if (num > 5U) {
        return 0U;
    }
    for (u8 i = 0; i < num; i++) {
        if (fa_kr_eye_height(vtss_state, port_no, 3U, &eye[i]) == VTSS_RC_OK) {
            eye_sum += eye[i];
        }
        VTSS_NSLEEP(10000); // 10usec
    }

    return eye_sum / num;
}

static vtss_rc fa_serdes_vga_adjust(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no)
{
    u32 indx, type, sd_tgt;
    u32 eye_height = 0U;
    u16 eye_arr[CTLE_PRM_RANGE] = {}, reg_val[CTLE_PRM_RANGE] = {};

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    if (ss != NULL) {
        pr("Adjust %s VGA\n", type == FA_SERDES_TYPE_10G  ? "10G"
                              : type == FA_SERDES_TYPE_6G ? "6G"
                                                          : "25G");
    }

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        int cfg_eq_res = 0xf;

        while (cfg_eq_res >= 0) {
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_0B(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0(cfg_eq_res),
                    VTSS_M_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0);
            eye_height = fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES);
            if (ss != NULL) {
                pr("cfg_eq_res:%d eye_height:%d\n", cfg_eq_res, eye_height);
            }
            eye_arr[cfg_eq_res] = (u16)eye_height;
            reg_val[cfg_eq_res] = (u16)cfg_eq_res;
            cfg_eq_res--;
        }
        indx = fa_get_best_eye_indx(eye_arr, CTLE_PRM_RANGE);
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_0B(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0(reg_val[indx]),
                VTSS_M_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0);
        if (ss != NULL) {
            pr("Using cfg_eq_res:%d \n", reg_val[indx]);
        }
    } else if (type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
        u32 ln_cfg_vga_ctrl = 6;
        u16 eye_arr[CTLE_PRM_RANGE] = {}, reg_val[CTLE_PRM_RANGE] = {}, indx;

        while (ln_cfg_vga_ctrl < CTLE_PRM_RANGE) {
            REG_WRM(VTSS_SD25G_TARGET_LANE_21(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0(ln_cfg_vga_ctrl),
                    VTSS_M_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0);
            eye_height = fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES);
            if (ss) {
                pr("ln_cfg_vga_ctrl:%d eye_height:%d\n", ln_cfg_vga_ctrl, eye_height);
            }
            eye_arr[ln_cfg_vga_ctrl] = eye_height;
            reg_val[ln_cfg_vga_ctrl] = ln_cfg_vga_ctrl;
            ln_cfg_vga_ctrl++;
        }
        indx = fa_get_best_eye_indx(eye_arr, CTLE_PRM_RANGE);
        REG_WRM(VTSS_SD25G_TARGET_LANE_21(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0(reg_val[indx]),
                VTSS_M_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0);

        if (ss) {
            pr("Using ln_cfg_vga_ctrl:%d \n", reg_val[indx]);
        }
#endif
    } else {
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_eqr_adjust(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no)
{
    u32 indx, type, sd_tgt;
    u32 cfg_vga_ctrl;
    u32 eye_height = 0U;
    u16 eye_arr[CTLE_PRM_RANGE] = {}, reg_val[CTLE_PRM_RANGE] = {};

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        cfg_vga_ctrl = 0x8U;
    } else {
        cfg_vga_ctrl = 0x6U;
    }

    if (ss != NULL) {
        pr("Adjust %s EQR, start from %d :\n",
           type == FA_SERDES_TYPE_10G  ? "10G"
           : type == FA_SERDES_TYPE_6G ? "6G"
                                       : "25G",
           cfg_vga_ctrl);
    }

    while (cfg_vga_ctrl < CTLE_PRM_RANGE) {
        if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_2F(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0(cfg_vga_ctrl),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0);
        } else {
#if defined(VTSS_FEATURE_SD_25G)
            REG_WRM(VTSS_SD25G_TARGET_LANE_22(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0(cfg_vga_ctrl),
                    VTSS_M_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0);
#endif
        }
        eye_height = fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES);
        if (ss != NULL) {
            pr("eqr_val:%d eye_height:%d\n", cfg_vga_ctrl, eye_height);
        }

        eye_arr[cfg_vga_ctrl] = (u16)eye_height;
        reg_val[cfg_vga_ctrl] = (u16)cfg_vga_ctrl;
        cfg_vga_ctrl++;
    }
    indx = fa_get_best_eye_indx(eye_arr, CTLE_PRM_RANGE);
    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_2F(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0(reg_val[indx]),
                VTSS_M_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0);
    } else {
#if defined(VTSS_FEATURE_SD_25G)
        REG_WRM(VTSS_SD25G_TARGET_LANE_22(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0(reg_val[indx]),
                VTSS_M_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0);
#endif
    }

    if (ss != NULL) {
        pr("Using eqr_ctrl:%d \n", reg_val[indx]);
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_eqc_adjust(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no)
{
    u32 indx, type, sd_tgt;
    u32 cfg_eqc_force;
    u32 eye_height = 0U;
    u16 eye_arr[CTLE_PRM_RANGE] = {}, reg_val[CTLE_PRM_RANGE] = {};

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        cfg_eqc_force = 0xAU;
    } else {
        cfg_eqc_force = 0x8U;
    }

    if (ss != NULL) {
        pr("Adjust %s EQC, start from %d :\n",
           type == FA_SERDES_TYPE_10G  ? "10G"
           : type == FA_SERDES_TYPE_6G ? "6G"
                                       : "25G",
           cfg_eqc_force);
    }

    while (cfg_eqc_force < CTLE_PRM_RANGE) {
        if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_0E(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0(cfg_eqc_force),
                    VTSS_M_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0);
        } else {
#if defined(VTSS_FEATURE_SD_25G)
            REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0(cfg_eqc_force),
                    VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0);
#endif
        }
        eye_height = fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES);
        if (ss != NULL) {
            pr("cfg_eqc_force:%d eye_height:%d\n", cfg_eqc_force, eye_height);
        }
        eye_arr[cfg_eqc_force] = (u16)eye_height;
        reg_val[cfg_eqc_force] = (u16)cfg_eqc_force;
        cfg_eqc_force++;
    }
    indx = fa_get_best_eye_indx(eye_arr, CTLE_PRM_RANGE);
    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_0E(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0(reg_val[indx]),
                VTSS_M_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0);
    } else {
#if defined(VTSS_FEATURE_SD_25G)
        REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0(reg_val[indx]),
                VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0);
#endif
    }

    if (ss != NULL) {
        pr("Using cfg_eqc_force:%d \n", reg_val[indx]);
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_ctle_read(vtss_state_t *vtss_state, u32 port_no, u32 *eqr, u32 *eqc, u32 *vga)
{
    u32 indx, type, sd_tgt, val;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_0B(sd_tgt), &val);
        *vga = VTSS_X_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0(val);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_2F(sd_tgt), &val);
        *eqr = VTSS_X_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0(val);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_0E(sd_tgt), &val);
        *eqc = VTSS_X_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0(val);
    } else {
#if defined(VTSS_FEATURE_SD_25G)
        REG_RD(VTSS_SD25G_TARGET_LANE_21(sd_tgt), &val);
        *vga = VTSS_X_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0(val);
        REG_RD(VTSS_SD25G_TARGET_LANE_22(sd_tgt), &val);
        *eqr = VTSS_X_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0(val);
        REG_RD(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), &val);
        *eqc = VTSS_X_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0(val);
#endif
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_ctle_write(vtss_state_t *vtss_state, u32 port_no, u32 eqr, u32 eqc, u32 vga)
{
    u32 indx, type, sd_tgt;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &type));
    sd_tgt = fa_get_lane_target(vtss_state, type, indx);

    /* Validate parameters against hardware limits */
    if (type == FA_SERDES_TYPE_6G || type == FA_SERDES_TYPE_10G) {
        if (eqr > 15U || eqc > 15U || vga > 15U) {
            VTSS_E(
                "port %u: RX CTLE parameters out of range (eqr=%u max=15, eqc=%u max=15, vga=%u max=15)",
                port_no, eqr, eqc, vga);
            return VTSS_RC_ERROR;
        }
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_0B(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0(vga),
                VTSS_M_SD10G_LANE_TARGET_LANE_0B_CFG_EQ_RES_3_0);
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_2F(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0(eqr),
                VTSS_M_SD10G_LANE_TARGET_LANE_2F_CFG_VGA_CTRL_3_0);
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_0E(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0(eqc),
                VTSS_M_SD10G_LANE_TARGET_LANE_0E_CFG_EQC_FORCE_3_0);
    } else {
#if defined(VTSS_FEATURE_SD_25G)
        if (eqr > 15U || eqc > 15U || vga > 31U) {
            VTSS_E(
                "port %u: RX CTLE parameters out of range (eqr=%u max=15, eqc=%u max=15, vga=%u max=31)",
                port_no, eqr, eqc, vga);
            return VTSS_RC_ERROR;
        }
        REG_WRM(VTSS_SD25G_TARGET_LANE_21(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0(vga),
                VTSS_M_SD25G_TARGET_LANE_21_LN_CFG_VGA_CTRL_BYP_4_0);
        REG_WRM(VTSS_SD25G_TARGET_LANE_22(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0(eqr),
                VTSS_M_SD25G_TARGET_LANE_22_LN_CFG_EQR_FORCE_3_0);
        REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0(eqc),
                VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_EQC_FORCE_3_0);
#endif
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_ctle_pr(vtss_state_t *vtss_state, lmu_ss_t *ss, u32 port_no)
{
    u32 eqr = 0U, eqc = 0U, vga = 0U;

    (void)fa_ctle_read(vtss_state, port_no, &eqr, &eqc, &vga);
    pr("VGA                  :%d\n", vga);
    pr("EQR                  :%d\n", eqr);
    pr("EQC                  :%d\n", eqc);

    return VTSS_RC_OK;
}

vtss_rc fa_serdes_ctle_adjust(vtss_state_t *vtss_state,
                              lmu_ss_t     *ss,
                              u32           port_no,
                              BOOL          ro,
                              u32          *vga,
                              u32          *eqr,
                              u32          *eqc)
{
    vtss_rc rc;
    u32     i, eye_now, eye_old, eqr_old = 0U, eqc_old = 0U, vga_old = 0U;

    for (i = 0U; i < 3U; i++) {
        if ((eye_old = fa_eye_height_num(vtss_state, port_no, 1U)) > 0U) {
            break;
        }
    }
    if (eye_old == 0U) {
        // No eye seen, cannot continue;
        return VTSS_RC_INCOMPLETE;
    }
    rc = fa_ctle_read(vtss_state, port_no, &eqr_old, &eqc_old, &vga_old);
    VTSS_RC(rc);
    if (ss != NULL || ro) {
        if (ro) {
            *eqr = eqr_old;
            *eqc = eqc_old;
            *vga = vga_old;
            return VTSS_RC_OK;
        } else {
            pr("Before CTLE tuning:\n");
            (void)fa_serdes_ctle_pr(vtss_state, ss, port_no);
            pr("Eye height        :%d\n", fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES));
        }
    }

    rc = fa_serdes_vga_adjust(vtss_state, ss, port_no);
    VTSS_RC(rc);
    rc = fa_serdes_eqr_adjust(vtss_state, ss, port_no);
    VTSS_RC(rc);
    rc = fa_serdes_eqc_adjust(vtss_state, ss, port_no);
    VTSS_RC(rc);
    rc = fa_serdes_vga_adjust(vtss_state, ss, port_no);
    VTSS_RC(rc);

    eye_now = fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES);
    if (eye_now < eye_old) {
        (void)fa_ctle_write(vtss_state, port_no, eqr_old, eqc_old, vga_old);
    };

    if (ss == NULL) {
        return VTSS_RC_OK;
    }

    pr("After CTLE tuning:\n");
    (void)fa_serdes_ctle_pr(vtss_state, ss, port_no);
    pr("Eye height        :%d\n", fa_eye_height_num(vtss_state, port_no, EYE_NUM_MEASURES));

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_10g_eye_dimension(vtss_state_t  *vtss_state,
                                           u32            sd_tgt,
                                           u32           *height,
                                           vtss_port_no_t port_no)
{
    u32 val, cnt = 0U;

    while (cnt <= 500U) {
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D0(sd_tgt), &val);
        if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) > 0U) {
            break;
        }
        VTSS_NSLEEP(1000); // 1 us
        cnt++;
    }
    if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) == 0U) {
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_EN);
        VTSS_E("Timed out after %d ms - bailing out", cnt);
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D0(sd_tgt), &val);

    if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_FAST_EYE_SCAN_FAIL(val) > 0U) {
        *height = 0U;
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D1(sd_tgt), height);

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_10g_normal_eye(vtss_state_t *vtss_state, u32 sd_tgt, lmu_ss_t *ss)
{
    u32  indx;
    u32  vref;
    u32  val;
    u32  cnt = 0U;
    u32  eye_res[140][10] = {0U};
    u32  vref_cnt = 0U;
    char buf[100];
    u32  bottom = 0U;
    BOOL top_found = FALSE;
    BOOL bottom_found = FALSE;

    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_DB(sd_tgt), &vref);

    while (TRUE) {
        while (cnt <= 500U) {
            REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D0(sd_tgt), &val);
            if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) > 0U) {
                break;
            }
            VTSS_MSLEEP(1);
            cnt++;
        }

        if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) == 0U) {
            REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                        VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_EN);
            VTSS_E("Timed out after %d ms - bailing out", cnt);
            return VTSS_RC_ERROR;
        }

        indx = 0U;
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D1(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D2(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D3(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D4(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D5(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D6(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D7(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D8(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D9(sd_tgt), &eye_res[vref_cnt][indx]);

        if (vref_cnt > 1U) {
            u32 sum = 0U;
            u16 a;
            for (a = 0U; a < 8U; a++) {
                sum += eye_res[vref_cnt][a];
            }

            if ((bottom_found == FALSE) && (sum != 2040U)) {
                bottom = vref_cnt;
                bottom_found = TRUE;
            }

            if ((top_found == FALSE) && (bottom_found == TRUE) && (sum == 2040U)) {
                if ((vref_cnt - bottom) > 5U) {
                    top_found = TRUE;
                }
            }
        }

        /* EYE scan enable */
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ADD_VOLT);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ADD_VOLT);
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_DB(sd_tgt), &vref);

        if (vref_cnt == 127U) {
            break;
        }
        vref_cnt++;
    }

    if (ss != NULL) {
        for (int i = (int)vref_cnt; i >= 0; i--) {
            if (((u32)i % 4U) == 0U || ((u32)i == 127U)) {
                (void)buf_set(buf, eye_res[i]);
                pr("%-5d %s\n", i, buf);
            }
        }
    }

    return VTSS_RC_OK;
}

#define FA_EYE_ACTION_ROW 31U /* One row of the eye as 64 bits, see VTSS_SERDES_EYE_ROW */

/* Read one row (one voltage level) of the SD10G eye as 64 bits. The data is
 * the eight 8-bit words LANE_D1..D8 that fa_serdes_10g_normal_eye() prints,
 * packed so that bit 63 is the first character of the printed row. The level
 * is selected with the manual voltage select, so no scan state is kept
 * between rows. The ISCAN engine must already be enabled. */
static vtss_rc fa_serdes_10g_eye_row(vtss_state_t *vtss_state, u32 sd_tgt, u32 row, u64 *bits)
{
    u32 w[8] = {0U}, val = 0U, cnt = 0U, i;
    u64 word;

    *bits = 0U;
    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_2D(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_2D_CFG_MAN_VOLT_SEL_6_0(row),
            VTSS_M_SD10G_LANE_TARGET_LANE_2D_CFG_MAN_VOLT_SEL_6_0);
    REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_MAN_VOLT_EN);
    while (cnt <= 500U) {
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D0(sd_tgt), &val);
        if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) > 0U) {
            break;
        }
        VTSS_MSLEEP(1);
        cnt++;
    }
    if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) == 0U) {
        VTSS_E("Eye row %u: timed out after %u ms", row, cnt);
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D1(sd_tgt), &w[0]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D2(sd_tgt), &w[1]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D3(sd_tgt), &w[2]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D4(sd_tgt), &w[3]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D5(sd_tgt), &w[4]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D6(sd_tgt), &w[5]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D7(sd_tgt), &w[6]);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D8(sd_tgt), &w[7]);
    for (i = 0U; i < 8U; i++) {
        word = (u64)w[i];
        *bits |= (word & 0xFFU) << (8U * i);
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_10g_kr_vref_incr(vtss_state_t *vtss_state, u32 sd_tgt, u32 inc)
{

    for (u32 m = 0U; m < inc; m++) {
        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
               VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_EN(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_SEL(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_RSTN(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_STEPSIZE(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_FOM_SEL(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ADD_VOLT(0) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_MAN_VOLT_EN(0));

        REG_WR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
               VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_EN(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_SEL(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_RSTN(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_STEPSIZE(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_FOM_SEL(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_ADD_VOLT(1) |
                   VTSS_F_SD10G_LANE_TARGET_LANE_2B_CFG_MAN_VOLT_EN(0));
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_10g_kr_eye(vtss_state_t *vtss_state, u32 sd_tgt, lmu_ss_t *ss, u32 *height)
{
    u32  val, cnt = 0U;
    u32  eye_res[10] = {0U};
    u32  vref_cnt = 0U;
    u32  top = 0U;
    u32  bottom = 0U;
    BOOL bottom_found = FALSE;
    BOOL top_found = FALSE;
    BOOL first = TRUE;
    u32  repeat;

    for (u32 y = 0U; y < 9U; y++) {
        eye_res[y] = 0xffU;
    }

    for (;;) {
        cnt = 0U;
        while (cnt <= 500U) {
            REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D0(sd_tgt), &val);
            if (VTSS_X_SD10G_LANE_TARGET_LANE_D0_ISCAN_DONE(val) > 0U) {
                break;
            }
            VTSS_NSLEEP(1000); // 1us
            cnt++;
        }

        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D3(sd_tgt), &eye_res[2]);
        if (bottom_found) {
            if (eye_res[2] != 0xFFU) {
                if (first) {
                    first = FALSE;
                    repeat = 10U;
                } else if (eye_res[2] == 0U) {
                    repeat = 5U;
                } else {
                    repeat = 2U;
                }
                (void)fa_10g_kr_vref_incr(vtss_state, sd_tgt, repeat);
                vref_cnt += repeat;
                continue;
            } else {
                (void)fa_10g_kr_vref_incr(vtss_state, sd_tgt, 2U);
                vref_cnt += 2U;
            }
        }
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_D4(sd_tgt), &eye_res[3]);

        if (!bottom_found) {
            u32 sum = 0U;
            for (u16 a = 0; a < 8U; a++) {
                sum += eye_res[a];
            }

            if (sum != 2040U) {
                bottom = vref_cnt;
                bottom_found = TRUE;
            }
        }

        if (!top_found) {
            u32 sum = 0U;
            for (u16 a = 0; a < 8U; a++) {
                sum += eye_res[a];
            }

            if (sum == 2040U) {
                if (vref_cnt - bottom > 3U) {
                    top = vref_cnt;
                    top_found = TRUE;
                }
            }
        }

        if (top_found && bottom_found) {
            *height = top - bottom;
            break;
        }

        if (vref_cnt < 40U) {
            (void)fa_10g_kr_vref_incr(vtss_state, sd_tgt, 40U);
            vref_cnt += 40U;
        }

        if (!bottom_found) {
            (void)fa_10g_kr_vref_incr(vtss_state, sd_tgt, 2U);
            vref_cnt += 2U;
        }

        if (vref_cnt >= 127U) {
            break;
        }
    }

    return VTSS_RC_OK;
}

static u32 two_complement(u32 val, u32 mask)
{
    val = val & mask;
    val = ~val & mask;
    if (val == mask) {
        val = 1U;
    } else {
        val++;
    }
    return val;
}

#if defined(VTSS_FEATURE_SD_25G)
static vtss_rc fa_serdes_25g_normal_eye(vtss_state_t *vtss_state, u32 sd_tgt, lmu_ss_t *ss)
{
    u32  vref = 0, indx, cnt = 0, val;
    u32  eye_res[140][10] = {0};
    char buf[100];
    u32  vref_cnt = 0;

    REG_RD(VTSS_SD25G_TARGET_LANE_DA(sd_tgt), &vref);
    while (TRUE) {
        while (cnt <= 500) {
            REG_RD(VTSS_SD25G_TARGET_LANE_DD(sd_tgt), &val);
            if (VTSS_X_SD25G_TARGET_LANE_DD_LN_ISCAN_DONE(val)) {
                break;
            }
            VTSS_MSLEEP(1);
            cnt++;
        }
        if (VTSS_X_SD25G_TARGET_LANE_DD_LN_ISCAN_DONE(val) == 0) {
            VTSS_E("Timed out after %d ms - bailing out", cnt);
            break;
            ;
        }
        indx = 0;
        REG_RD(VTSS_SD25G_TARGET_LANE_D0(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D1(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D2(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D3(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D4(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D5(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D6(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D7(sd_tgt), &eye_res[vref_cnt][indx++]);
        REG_RD(VTSS_SD25G_TARGET_LANE_D8(sd_tgt), &eye_res[vref_cnt][indx++]);

        REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_18(sd_tgt), VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_ADD_VOLT);
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_18(sd_tgt), VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_ADD_VOLT);
        REG_RD(VTSS_SD25G_TARGET_LANE_DA(sd_tgt), &vref);

        if (vref_cnt == 127) {
            break;
        }
        vref_cnt++;
    }

    if (ss != NULL) {
        for (int i = vref_cnt; i >= 0; i--) {
            if ((i % 4 == 0) || i == 127) {
                (void)buf_set(buf, eye_res[i]);
                pr("%-5d %s\n", i, buf);
            }
        }
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_25g_eye_dimension(vtss_state_t  *vtss_state,
                                           u32            sd_tgt,
                                           u32           *height,
                                           vtss_port_no_t port_no)
{
    u32 val, cnt = 0;

    while (cnt <= 500) {
        REG_RD(VTSS_SD25G_TARGET_LANE_DD(sd_tgt), &val);
        if (VTSS_X_SD25G_TARGET_LANE_DD_LN_ISCAN_DONE(val)) {
            break;
        }
        VTSS_NSLEEP(1000); // 1 us
        cnt++;
    }
    if (VTSS_X_SD25G_TARGET_LANE_DD_LN_ISCAN_DONE(val) == 0) {
        *height = 0;
        VTSS_E("Timed out after %d ms - bailing out", cnt);
        return VTSS_RC_ERROR;
    }

    REG_RD(VTSS_SD25G_TARGET_LANE_C3(sd_tgt), &val);

    if (VTSS_X_SD25G_TARGET_LANE_C3_LN_FAST_EYE_SCAN_FAIL(val) > 0) {
        *height = 0;
        return VTSS_RC_OK;
    }
    REG_RD(VTSS_SD25G_TARGET_LANE_D0(sd_tgt), &val);
    *height = val;

    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SD_25G)
/* Read one row (one voltage level) of the SD25G eye as 64 bits: the eight 8-bit
 * words LANE_D0..D7 that fa_serdes_25g_normal_eye() prints, packed so that bit
 * 63 is the first character of the printed row. The level is selected with the
 * manual voltage select, so no scan state is kept between rows. The ISCAN
 * engine must already be enabled. */
static vtss_rc fa_serdes_25g_eye_row(vtss_state_t *vtss_state, u32 sd_tgt, u32 row, u64 *bits)
{
    u32 w[8] = {0U}, val = 0U, cnt = 0U, i;
    u64 word;

    *bits = 0U;
    REG_WRM(VTSS_SD25G_TARGET_LANE_20(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_20_LN_CFG_MAN_VOLT_SEL_6_0(row),
            VTSS_M_SD25G_TARGET_LANE_20_LN_CFG_MAN_VOLT_SEL_6_0);
    REG_WRM_SET(VTSS_SD25G_TARGET_LANE_18(sd_tgt), VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_MAN_VOLT_EN);
    while (cnt <= 500U) {
        REG_RD(VTSS_SD25G_TARGET_LANE_DD(sd_tgt), &val);
        if (VTSS_X_SD25G_TARGET_LANE_DD_LN_ISCAN_DONE(val) > 0U) {
            break;
        }
        VTSS_MSLEEP(1);
        cnt++;
    }
    if (VTSS_X_SD25G_TARGET_LANE_DD_LN_ISCAN_DONE(val) == 0U) {
        VTSS_E("Eye row %u: timed out after %u ms", row, cnt);
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SD25G_TARGET_LANE_D0(sd_tgt), &w[0]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D1(sd_tgt), &w[1]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D2(sd_tgt), &w[2]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D3(sd_tgt), &w[3]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D4(sd_tgt), &w[4]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D5(sd_tgt), &w[5]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D6(sd_tgt), &w[6]);
    REG_RD(VTSS_SD25G_TARGET_LANE_D7(sd_tgt), &w[7]);
    for (i = 0U; i < 8U; i++) {
        word = (u64)w[i];
        *bits |= (word & 0xFFU) << (8U * i);
    }
    return VTSS_RC_OK;
}
#endif

static vtss_rc fa_serdes_25g_eye_setup(vtss_state_t  *vtss_state,
                                       lmu_ss_t      *ss,
                                       u32            action,
                                       vtss_port_no_t port_no,
                                       u32           *ret_val,
                                       BOOL           ignore_error,
                                       u32            row,
                                       u64           *row_bits)
{

    u32 sd_type, indx, sd_tgt, val, dfe_pd, dfedmx_pd, dfe;
    u32 rstn_dfedig, height = 0;
    //    u32 dlev_6_0, h1_4_0, h2_4_0, h3_3_0, h4_3_0, h5_3_0;
    vtss_rc rc = VTSS_RC_OK;

    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &sd_type));
    sd_tgt = VTSS_TO_SD25G_LANE(indx);

    REG_RD(VTSS_SD25G_TARGET_LANE_0D(sd_tgt), &dfe);
    if (!VTSS_X_SD25G_TARGET_LANE_0D_LN_CFG_DFECK_EN(dfe)) {
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_0D(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0D_LN_CFG_DFECK_EN);
    }
#if 0
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_0E(sd_tgt),
                VTSS_M_SD25G_TARGET_LANE_0E_LN_CFG_EN_DFEDIG);

    REG_RD(VTSS_SD25G_TARGET_LANE_CA(sd_tgt), &h1_4_0);
    REG_RD(VTSS_SD25G_TARGET_LANE_CB(sd_tgt), &h2_4_0);
    REG_RD(VTSS_SD25G_TARGET_LANE_CC(sd_tgt), &h3_3_0);
    REG_RD(VTSS_SD25G_TARGET_LANE_CD(sd_tgt), &h4_3_0);
    REG_RD(VTSS_SD25G_TARGET_LANE_CE(sd_tgt), &h5_3_0);
    REG_RD(VTSS_SD25G_TARGET_LANE_CF(sd_tgt), &dlev_6_0);


    REG_WR(VTSS_SD25G_TARGET_LANE_10(sd_tgt), dlev_6_0);
    REG_WR(VTSS_SD25G_TARGET_LANE_14(sd_tgt), h1_4_0);

    if (h2_4_0 & 0x10) { // If bit 5
        val = two_complement(h2_4_0, 0xF) | 0x10;
    } else {
        val = h2_4_0;
    }
    REG_WRM(VTSS_SD25G_TARGET_LANE_13(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_13_LN_CFG_DFE_BYP_H2_4_0(val),
            VTSS_M_SD25G_TARGET_LANE_13_LN_CFG_DFE_BYP_H2_4_0);

    if (h3_3_0 & 0x8) { // If bit 4
        val = two_complement(h3_3_0, 0x7) | 0x8;
    } else {
        val = h3_3_0;
    }
    REG_WRM(VTSS_SD25G_TARGET_LANE_12(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_12_LN_CFG_DFE_BYP_H3_3_0(val),
            VTSS_M_SD25G_TARGET_LANE_12_LN_CFG_DFE_BYP_H3_3_0);

    if (h4_3_0 & 0x8) { // If bit 4
        val = two_complement(h4_3_0, 0x7) | 0x8;
    } else {
        val = h4_3_0;
    }
    REG_WRM(VTSS_SD25G_TARGET_LANE_11(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H4_3_0(val),
            VTSS_M_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H4_3_0);

    if (h5_3_0 & 0x8) { // If bit 4
        val = two_complement(h5_3_0, 0x7) | 0x8;
    } else {
        val = h5_3_0;
    }
    REG_WRM(VTSS_SD25G_TARGET_LANE_11(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H5_3_0(val),
            VTSS_M_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H5_3_0);
#endif

    REG_WRM_CLR(VTSS_SD25G_TARGET_CMU_FF(sd_tgt), VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
    REG_RD(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), &val);
    dfe_pd = VTSS_X_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD(val);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD);
    REG_WRM_SET(VTSS_SD25G_TARGET_LANE_19(sd_tgt), VTSS_M_SD25G_TARGET_LANE_19_LN_CFG_ISCAN_SEL);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_18(sd_tgt), VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_ERRAMP_PD);

    if (action == 3 || action == 4) {
        REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_18(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_MAN_VOLT_EN);
    }

    REG_RD(VTSS_SD25G_TARGET_LANE_1C(sd_tgt), &val);
    dfedmx_pd = VTSS_X_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD(val);

#if 0
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_1C(sd_tgt),
                VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD);

#endif
    REG_RD(VTSS_SD25G_TARGET_LANE_2E(sd_tgt), &val);
    rstn_dfedig = VTSS_X_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG(val);

    if (action == 3 || action == 4) {
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_2E(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG);

        if (action == 3) {
            REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_28(sd_tgt),
                        VTSS_F_SD25G_TARGET_LANE_28_LN_CFG_FIGMERIT_SEL(0)); // Report eye height
        } else {
            REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_28(sd_tgt),
                        VTSS_F_SD25G_TARGET_LANE_28_LN_CFG_FIGMERIT_SEL(1)); // Report eye area
        }
    } else {
        REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_2E(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG);
    }

    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt), VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xff),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
    REG_WRM_SET(VTSS_SD25G_TARGET_CMU_1A(sd_tgt), VTSS_M_SD25G_TARGET_CMU_1A_R_REG_MANUAL);
    REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt), VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0),
            VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

    if (action == 2 || action == 3 || action == FA_EYE_ACTION_ROW) { // 2 = Draw eye, 3 = Eye height
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_28(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_28_LN_CFG_ISCAN_MODE_EN);
    }

    if (action == 2 || action == FA_EYE_ACTION_ROW) {
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_0E(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0E_LN_CFG_ISCAN_EN);
    }
    if (action == 3 || action == 4) {
        REG_WRM_SET(VTSS_SD25G_TARGET_LANE_2E(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_2E_LN_CFG_EN_FAST_ISCAN);
    }

    if (action == FA_EYE_ACTION_ROW) {
        rc = fa_serdes_25g_eye_row(vtss_state, sd_tgt, row, row_bits);
    } else if (action == 2) {
        rc = fa_serdes_25g_normal_eye(vtss_state, sd_tgt, ss);
        VTSS_RC(rc);
    } else {
        rc = fa_serdes_25g_eye_dimension(vtss_state, sd_tgt, &height, port_no);
        if (ret_val != NULL) {
            *ret_val = height;
        }
        if (ss != NULL) {
            if (rc == VTSS_RC_ERROR) {
                if (!ignore_error) {
                    VTSS_E("Eye scan fails to complete");
                }
            } else {
                pr("Eye height = %d\n", height);
            }
        }
    }

    // Disable eye scan
    REG_WRM(VTSS_SD25G_TARGET_LANE_1C(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD(dfe_pd) |
                VTSS_F_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD(dfedmx_pd),
            VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFEDMX_PD |
                VTSS_M_SD25G_TARGET_LANE_1C_LN_CFG_DFE_PD);
    REG_WRM(VTSS_SD25G_TARGET_LANE_2E(sd_tgt),
            VTSS_F_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG(rstn_dfedig),
            VTSS_M_SD25G_TARGET_LANE_2E_LN_CFG_RSTN_DFEDIG);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_28(sd_tgt),
                VTSS_M_SD25G_TARGET_LANE_28_LN_CFG_ISCAN_MODE_EN);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_19(sd_tgt), VTSS_M_SD25G_TARGET_LANE_19_LN_CFG_ISCAN_SEL);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_0E(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0E_LN_CFG_ISCAN_EN);
    REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_2E(sd_tgt),
                VTSS_M_SD25G_TARGET_LANE_2E_LN_CFG_EN_FAST_ISCAN);
    if (action == FA_EYE_ACTION_ROW) {
        REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_18(sd_tgt),
                    VTSS_M_SD25G_TARGET_LANE_18_LN_CFG_MAN_VOLT_EN);
    }
    /* REG_WRM_SET(VTSS_SD25G_TARGET_LANE_0E(sd_tgt), */
    /*             VTSS_M_SD25G_TARGET_LANE_0E_LN_CFG_EN_DFEDIG); */
    if (!VTSS_X_SD25G_TARGET_LANE_0D_LN_CFG_DFECK_EN(dfe)) {
        REG_WRM_CLR(VTSS_SD25G_TARGET_LANE_0D(sd_tgt), VTSS_M_SD25G_TARGET_LANE_0D_LN_CFG_DFECK_EN);
    }

    return VTSS_RC_OK;
}
#endif // VTSS_FEATURE_SD_25G

#define FA_DEBUG_LANE(ss, addr, i, name)                                                           \
    FA_TGT                                                                                         \
    ? vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_SD10G_LANE_TARGET_##addr), i,           \
                             (sd_type == FA_SERDES_TYPE_10G) ? "VTSS_SD10G_LANE_TARGET_LANE_" name \
                                                             : "VTSS_SD6G_LANE_TARGET_LANE_" name) \
    : vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_SD10G_LANE_TARGET_##addr), i,           \
                             "VTSS_SD10G_LANE_TARGET_LANE_" name)
#define FA_DEBUG_25G_LANE(ss, addr, i, name)                                                       \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_SD25G_TARGET_##addr), i,                  \
                           "VTSS_SD25G_TARGET_CMU_" name)

static vtss_rc fa_serdes_dump(vtss_state_t *vtss_state, lmu_ss_t *ss, vtss_port_no_t port_no)
{

    u32 sd_type, indx, sd_tgt;

    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, indx);

    if (sd_type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
        FA_DEBUG_25G_LANE(ss, CMU_01(sd_tgt), indx, "01");
        FA_DEBUG_25G_LANE(ss, CMU_03(sd_tgt), indx, "03");
        FA_DEBUG_25G_LANE(ss, CMU_04(sd_tgt), indx, "04");
        FA_DEBUG_25G_LANE(ss, CMU_05(sd_tgt), indx, "05");
        FA_DEBUG_25G_LANE(ss, CMU_06(sd_tgt), indx, "06");
        FA_DEBUG_25G_LANE(ss, CMU_07(sd_tgt), indx, "07");
        FA_DEBUG_25G_LANE(ss, CMU_09(sd_tgt), indx, "09");
        FA_DEBUG_25G_LANE(ss, CMU_1B(sd_tgt), indx, "09");
        FA_DEBUG_25G_LANE(ss, CMU_0A(sd_tgt), indx, "0A");
        FA_DEBUG_25G_LANE(ss, CMU_0B(sd_tgt), indx, "0B");
        FA_DEBUG_25G_LANE(ss, CMU_0C(sd_tgt), indx, "0C");
        FA_DEBUG_25G_LANE(ss, CMU_0D(sd_tgt), indx, "0D");
        FA_DEBUG_25G_LANE(ss, CMU_0E(sd_tgt), indx, "0E");
        FA_DEBUG_25G_LANE(ss, CMU_0F(sd_tgt), indx, "0F");
        FA_DEBUG_25G_LANE(ss, CMU_13(sd_tgt), indx, "13");
        FA_DEBUG_25G_LANE(ss, CMU_18(sd_tgt), indx, "18");
        FA_DEBUG_25G_LANE(ss, CMU_19(sd_tgt), indx, "19");
        FA_DEBUG_25G_LANE(ss, CMU_1A(sd_tgt), indx, "1A");
        FA_DEBUG_25G_LANE(ss, CMU_1D(sd_tgt), indx, "1D");
        FA_DEBUG_25G_LANE(ss, CMU_1C(sd_tgt), indx, "1C");
        FA_DEBUG_25G_LANE(ss, CMU_1E(sd_tgt), indx, "1E");
        FA_DEBUG_25G_LANE(ss, CMU_22(sd_tgt), indx, "22");
        FA_DEBUG_25G_LANE(ss, CMU_25(sd_tgt), indx, "25");
        FA_DEBUG_25G_LANE(ss, CMU_26(sd_tgt), indx, "26");
        FA_DEBUG_25G_LANE(ss, CMU_28(sd_tgt), indx, "28");
        FA_DEBUG_25G_LANE(ss, CMU_2C(sd_tgt), indx, "2C");
        FA_DEBUG_25G_LANE(ss, CMU_2E(sd_tgt), indx, "2E");
        FA_DEBUG_25G_LANE(ss, CMU_30(sd_tgt), indx, "30");
        FA_DEBUG_25G_LANE(ss, CMU_31(sd_tgt), indx, "31");
        FA_DEBUG_25G_LANE(ss, CMU_40(sd_tgt), indx, "40");
        FA_DEBUG_25G_LANE(ss, CMU_43(sd_tgt), indx, "43");
        FA_DEBUG_25G_LANE(ss, CMU_43(sd_tgt), indx, "42");
        FA_DEBUG_25G_LANE(ss, CMU_44(sd_tgt), indx, "44");
        FA_DEBUG_25G_LANE(ss, CMU_45(sd_tgt), indx, "45");
        FA_DEBUG_25G_LANE(ss, CMU_46(sd_tgt), indx, "46");
        FA_DEBUG_25G_LANE(ss, CMU_C0(sd_tgt), indx, "C0");
        FA_DEBUG_25G_LANE(ss, CMU_FF(sd_tgt), indx, "FF");
        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
#endif
    } else {
        FA_DEBUG_LANE(ss, LANE_01(sd_tgt), indx, "01");
        FA_DEBUG_LANE(ss, LANE_02(sd_tgt), indx, "02");
        FA_DEBUG_LANE(ss, LANE_03(sd_tgt), indx, "03");
        FA_DEBUG_LANE(ss, LANE_04(sd_tgt), indx, "04");
        FA_DEBUG_LANE(ss, LANE_06(sd_tgt), indx, "06");
        FA_DEBUG_LANE(ss, LANE_0B(sd_tgt), indx, "0B");
        FA_DEBUG_LANE(ss, LANE_0C(sd_tgt), indx, "0C");
        FA_DEBUG_LANE(ss, LANE_0D(sd_tgt), indx, "0D");
        FA_DEBUG_LANE(ss, LANE_0E(sd_tgt), indx, "0E");
        FA_DEBUG_LANE(ss, LANE_0F(sd_tgt), indx, "0F");
        FA_DEBUG_LANE(ss, LANE_13(sd_tgt), indx, "13");
        FA_DEBUG_LANE(ss, LANE_14(sd_tgt), indx, "14");
        FA_DEBUG_LANE(ss, LANE_15(sd_tgt), indx, "15");
        FA_DEBUG_LANE(ss, LANE_16(sd_tgt), indx, "16");
        FA_DEBUG_LANE(ss, LANE_1A(sd_tgt), indx, "1A");
        FA_DEBUG_LANE(ss, LANE_22(sd_tgt), indx, "22");
        FA_DEBUG_LANE(ss, LANE_23(sd_tgt), indx, "23");
        FA_DEBUG_LANE(ss, LANE_24(sd_tgt), indx, "24");
        FA_DEBUG_LANE(ss, LANE_26(sd_tgt), indx, "26");
        FA_DEBUG_LANE(ss, LANE_2F(sd_tgt), indx, "2F");
        FA_DEBUG_LANE(ss, LANE_30(sd_tgt), indx, "30");
        FA_DEBUG_LANE(ss, LANE_31(sd_tgt), indx, "31");
        FA_DEBUG_LANE(ss, LANE_32(sd_tgt), indx, "32");
        FA_DEBUG_LANE(ss, LANE_33(sd_tgt), indx, "33");
        FA_DEBUG_LANE(ss, LANE_34(sd_tgt), indx, "34");
        FA_DEBUG_LANE(ss, LANE_35(sd_tgt), indx, "35");
        FA_DEBUG_LANE(ss, LANE_36(sd_tgt), indx, "36");
        FA_DEBUG_LANE(ss, LANE_37(sd_tgt), indx, "37");
        FA_DEBUG_LANE(ss, LANE_39(sd_tgt), indx, "39");
        FA_DEBUG_LANE(ss, LANE_3A(sd_tgt), indx, "3A");
        FA_DEBUG_LANE(ss, LANE_3C(sd_tgt), indx, "3C");
        FA_DEBUG_LANE(ss, LANE_41(sd_tgt), indx, "41");
        FA_DEBUG_LANE(ss, LANE_42(sd_tgt), indx, "42");
        FA_DEBUG_LANE(ss, LANE_48(sd_tgt), indx, "48");
        FA_DEBUG_LANE(ss, LANE_50(sd_tgt), indx, "50");
        FA_DEBUG_LANE(ss, LANE_52(sd_tgt), indx, "52");
        FA_DEBUG_LANE(ss, LANE_83(sd_tgt), indx, "83");
        FA_DEBUG_LANE(ss, LANE_93(sd_tgt), indx, "93");
        FA_DEBUG_LANE(ss, LANE_94(sd_tgt), indx, "94");
        FA_DEBUG_LANE(ss, LANE_9E(sd_tgt), indx, "9E");
        FA_DEBUG_LANE(ss, LANE_A1(sd_tgt), indx, "A1");
        FA_DEBUG_LANE(ss, LANE_A2(sd_tgt), indx, "A2");
    }
    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_pol_update(vtss_state_t        *vtss_state,
                                    const vtss_port_no_t port_no,
                                    BOOL                 tx_inv,
                                    BOOL                 rx_inv)
{
    u32 sd_indx, sd_type, sd_tgt;

    // Silence unused-var warning on VTSS_ARCH_LAIKA builds without
    // VTSS_FEATURE_SD_25G — both register blocks below compile out.
    (void)sd_tgt;
    (void)tx_inv;
    (void)rx_inv;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, sd_indx);

#if defined(VTSS_FEATURE_SD_25G)
    if (sd_type == FA_SERDES_TYPE_25G) {
        REG_WRM(VTSS_SD25G_TARGET_LANE_40(sd_tgt),
                VTSS_F_SD25G_TARGET_LANE_40_LN_R_TX_POL_INV(tx_inv) |
                    VTSS_F_SD25G_TARGET_LANE_40_LN_R_RX_POL_INV(!rx_inv),
                VTSS_M_SD25G_TARGET_LANE_40_LN_R_TX_POL_INV |
                    VTSS_M_SD25G_TARGET_LANE_40_LN_R_RX_POL_INV);
    } else
#endif
#if !defined(VTSS_ARCH_LAIKA)
        if (sd_type == FA_SERDES_TYPE_10G || sd_type == FA_SERDES_TYPE_6G) {
        /* SD6G shares the SD10G lane register layout; sd_tgt already mapped via fa_get_lane_target */
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_83(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_83_R_TX_POL_INV(tx_inv) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_83_R_RX_POL_INV(!rx_inv),
                VTSS_M_SD10G_LANE_TARGET_LANE_83_R_TX_POL_INV |
                    VTSS_M_SD10G_LANE_TARGET_LANE_83_R_RX_POL_INV);
    }
#endif
    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_pol_get(vtss_state_t        *vtss_state,
                                 const vtss_port_no_t port_no,
                                 u32                 *tx_inv,
                                 u32                 *rx_inv)
{
    u32 sd_indx, sd_type, sd_tgt, value = 0U;

    // Silence unused-var warning on VTSS_ARCH_LAIKA builds without
    // VTSS_FEATURE_SD_25G — both register blocks below compile out.
    (void)sd_tgt;
    (void)value;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, sd_indx);

#if defined(VTSS_FEATURE_SD_25G)
    if (sd_type == FA_SERDES_TYPE_25G) {
        REG_RD(VTSS_SD25G_TARGET_LANE_40(sd_tgt), &value);
        *tx_inv = VTSS_X_SD25G_TARGET_LANE_40_LN_R_TX_POL_INV(value);
        *rx_inv = (VTSS_X_SD25G_TARGET_LANE_40_LN_R_RX_POL_INV(value) == 0U) ? 1U : 0U;
        return VTSS_RC_OK;
    }
#endif
#if !defined(VTSS_ARCH_LAIKA)
    if (sd_type == FA_SERDES_TYPE_10G || sd_type == FA_SERDES_TYPE_6G) {
        REG_RD(VTSS_SD10G_LANE_TARGET_LANE_83(sd_tgt), &value);
        *tx_inv = VTSS_X_SD10G_LANE_TARGET_LANE_83_R_TX_POL_INV(value);
        *rx_inv = (VTSS_X_SD10G_LANE_TARGET_LANE_83_R_RX_POL_INV(value) == 0U) ? 1U : 0U;
        return VTSS_RC_OK;
    }
#endif
    return VTSS_RC_ERROR;
}

vtss_rc fa_debug_serdes_set(vtss_state_t                         *vtss_state,
                            const vtss_port_no_t                  port_no,
                            const vtss_port_serdes_debug_t *const conf)

{
    u32 sd_type, indx, sd_tgt;
    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, indx);

    if (conf->debug_type == VTSS_SERDES_DFE_PRM) {

        if (sd_type == FA_SERDES_TYPE_6G || sd_type == FA_SERDES_TYPE_10G) {
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1D(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_1D_CFG_DFE_BYP_H1_4_0(conf->serdes_prm[0]),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1D_CFG_DFE_BYP_H1_4_0);
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1E(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_1E_CFG_DFE_BYP_H2_4_0(conf->serdes_prm[1]),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1E_CFG_DFE_BYP_H2_4_0);
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1F(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H3_3_0(conf->serdes_prm[2]),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H3_3_0);
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1F(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H4_3_0(conf->serdes_prm[3]),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H3_3_0);
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_20(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_20_CFG_DFE_BYP_H5_3_0(conf->serdes_prm[4]),
                    VTSS_M_SD10G_LANE_TARGET_LANE_20_CFG_DFE_BYP_H5_3_0);
            REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1C(sd_tgt),
                    VTSS_F_SD10G_LANE_TARGET_LANE_1C_CFG_DFEDIG_BYP_5_0(0x3E),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1C_CFG_DFEDIG_BYP_5_0);
            REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_83(sd_tgt),
                        VTSS_M_SD10G_LANE_TARGET_LANE_83_R_DFE_RSTN);
        } else {
#if defined(VTSS_FEATURE_SD_25G)
            u32 sd_lane_tgt = VTSS_TO_SD_LANE(indx + RT_SERDES_25G_START);

            REG_WRM(VTSS_SD25G_TARGET_LANE_14(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_14_LN_CFG_DFE_BYP_H1_4_0(conf->serdes_prm[0]),
                    VTSS_M_SD25G_TARGET_LANE_14_LN_CFG_DFE_BYP_H1_4_0);
            REG_WRM(VTSS_SD25G_TARGET_LANE_13(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_13_LN_CFG_DFE_BYP_H2_4_0(conf->serdes_prm[1]),
                    VTSS_M_SD25G_TARGET_LANE_13_LN_CFG_DFE_BYP_H2_4_0);
            REG_WRM(VTSS_SD25G_TARGET_LANE_12(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_12_LN_CFG_DFE_BYP_H3_3_0(conf->serdes_prm[2]),
                    VTSS_M_SD25G_TARGET_LANE_12_LN_CFG_DFE_BYP_H3_3_0);
            REG_WRM(VTSS_SD25G_TARGET_LANE_11(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H4_3_0(conf->serdes_prm[3]) |
                        VTSS_F_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H5_3_0(conf->serdes_prm[4]),
                    VTSS_M_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H5_3_0 |
                        VTSS_M_SD25G_TARGET_LANE_11_LN_CFG_DFE_BYP_H4_3_0);
            REG_WRM(VTSS_SD25G_TARGET_LANE_10(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_10_LN_CFG_DFE_DLEV_6_0(conf->serdes_prm[5]),
                    VTSS_M_SD25G_TARGET_LANE_10_LN_CFG_DFE_DLEV_6_0);
            REG_WRM(VTSS_SD25G_TARGET_LANE_15(sd_tgt),
                    VTSS_F_SD25G_TARGET_LANE_15_LN_CFG_DFEDIG_BYP_7_0(0x3E),
                    VTSS_M_SD25G_TARGET_LANE_15_LN_CFG_DFEDIG_BYP_7_0);
            REG_WRM_SET(VTSS_SD25G_TARGET_LANE_40(sd_tgt),
                        VTSS_M_SD25G_TARGET_LANE_40_LN_R_DFE_RSTN);
            REG_WRM_SET(VTSS_SD25G_CFG_TARGET_SD_LANE_CFG(sd_lane_tgt),
                        VTSS_M_SD25G_CFG_TARGET_SD_LANE_CFG_LANE_RST);
            VTSS_MSLEEP(1);
            REG_WRM_CLR(VTSS_SD25G_CFG_TARGET_SD_LANE_CFG(sd_lane_tgt),
                        VTSS_M_SD25G_CFG_TARGET_SD_LANE_CFG_LANE_RST);
#endif
        }
    } else if (conf->debug_type == VTSS_SERDES_CTLE_PRM) {
        /* CTLE parameters: r (eqr), c (eqc), vga */
        VTSS_RC(fa_ctle_write(vtss_state, port_no, conf->serdes_prm[0], conf->serdes_prm[1],
                              conf->serdes_prm[2]))
    } else if (conf->debug_type == VTSS_SERDES_TXEQ_PRM) {
        VTSS_RC(fa_port_kr_tap_set(vtss_state, port_no, (u16)conf->serdes_prm[0],
                                   (u16)conf->serdes_prm[1],
                                   (u16)conf->serdes_prm[2])); // TxEQ set
    } else if (conf->debug_type == VTSS_SERDES_POL_INV) {
        /* Direct bit flip: serdes_prm[0]=tx_inv, serdes_prm[1]=rx_inv */
        VTSS_RC(fa_serdes_pol_update(vtss_state, port_no, (conf->serdes_prm[0] != 0U),
                                     (conf->serdes_prm[1] != 0U)));
    } else {
        // Empty on purpose
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_10g_eye_setup(vtss_state_t  *vtss_state,
                                       lmu_ss_t      *ss,
                                       u32            action,
                                       vtss_port_no_t port_no,
                                       u32           *ret_val,
                                       BOOL           ignore_error,
                                       u32            row,
                                       u64           *row_bits);

vtss_rc fa_debug_serdes_get(vtss_state_t                   *vtss_state,
                            const vtss_port_no_t            port_no,
                            vtss_port_serdes_debug_t *const conf)
{
    if (conf->debug_type == VTSS_SERDES_DFE_PRM) {
        VTSS_RC(fa_serdes_dfe_read(vtss_state, NULL, port_no, &conf->serdes_prm[0], /* h1 */
                                   &conf->serdes_prm[1],                            /* h2 */
                                   &conf->serdes_prm[2],                            /* h3 */
                                   &conf->serdes_prm[3],                            /* h4 */
                                   &conf->serdes_prm[4],                            /* h5 */
                                   &conf->serdes_prm[5]));                          /* dlev */
        conf->serdes_prm[9] = 6U; /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_CTLE_PRM) {
        u32 eqr, eqc, vga;
        VTSS_RC(fa_ctle_read(vtss_state, port_no, &eqr, &eqc, &vga));
        conf->serdes_prm[0] = eqr; /* r (EQR) */
        conf->serdes_prm[1] = eqc; /* c (EQC) */
        conf->serdes_prm[2] = vga; /* vga */
        conf->serdes_prm[9] = 3U;  /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_TXEQ_PRM) {
        u16 tap_dly, tap_adv, ampl;
        VTSS_RC(fa_port_kr_tap_get(vtss_state, port_no, &tap_dly, &tap_adv, &ampl));
        conf->serdes_prm[0] = tap_dly;
        conf->serdes_prm[1] = tap_adv;
        conf->serdes_prm[2] = ampl;
        conf->serdes_prm[9] = 3U; /* Number of values returned, the amplitude is C0 */
    } else if (conf->debug_type == VTSS_SERDES_EYE_HEIGHT) {
        VTSS_RC(fa_kr_eye_height(vtss_state, port_no, 3, &conf->serdes_prm[0]));
        conf->serdes_prm[9] = 1U; /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_EYE_ROW) {
        u64  bits = 0U;
        u32  sd_indx = 0U, sd_type = 0U, dummy = 0U;
        BOOL no_err_trace = FALSE;

        if (conf->serdes_prm[0] > 127U) {
            return VTSS_RC_ERROR;
        }
        VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
        if (sd_type == FA_SERDES_TYPE_10G || sd_type == FA_SERDES_TYPE_6G) {
            VTSS_RC(fa_serdes_10g_eye_setup(vtss_state, NULL, FA_EYE_ACTION_ROW, port_no, &dummy,
                                            no_err_trace, conf->serdes_prm[0], &bits));
#if defined(VTSS_FEATURE_SD_25G)
        } else if (sd_type == FA_SERDES_TYPE_25G) {
            VTSS_RC(fa_serdes_25g_eye_setup(vtss_state, NULL, FA_EYE_ACTION_ROW, port_no, &dummy,
                                            no_err_trace, conf->serdes_prm[0], &bits));
#endif
        } else {
            return VTSS_RC_ERROR;
        }
        conf->serdes_prm[1] = (u32)(bits & 0xFFFFFFFFU);
        conf->serdes_prm[2] = (u32)(bits >> 32U);
        conf->serdes_prm[3] = 128U;
    } else if (conf->debug_type == VTSS_SERDES_POL_INV) {
        VTSS_RC(fa_serdes_pol_get(vtss_state, port_no, &conf->serdes_prm[0], /* tx_inv */
                                  &conf->serdes_prm[1]));                    /* rx_inv */
        conf->serdes_prm[9] = 2U; /* Number of values returned */
    } else {
        /* Empty on purpose */
    }

    return VTSS_RC_OK;
}

static vtss_rc fa_serdes_10g_eye_setup(vtss_state_t  *vtss_state,
                                       lmu_ss_t      *ss,
                                       u32            action,
                                       vtss_port_no_t port_no,
                                       u32           *ret_val,
                                       BOOL           ignore_error,
                                       u32            row,
                                       u64           *row_bits)
{
    u32     sd_type, indx, sd_tgt;
    u32     lane_1a, lane_23;
    u32     dlev_6_0, h1_4_0, h2_4_0, h3_3_0, h4_3_0, h5_3_0, val;
    vtss_rc rc = VTSS_RC_OK;

    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &indx, &sd_type));
    sd_tgt = fa_get_lane_target(vtss_state, sd_type, indx);

    REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_EN_DFEDIG);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_CA(sd_tgt), &dlev_6_0);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C5(sd_tgt), &h1_4_0);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C6(sd_tgt), &h2_4_0);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C7(sd_tgt), &h3_3_0);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C8(sd_tgt), &h4_3_0);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_C9(sd_tgt), &h5_3_0);
    REG_WR(VTSS_SD10G_LANE_TARGET_LANE_21(sd_tgt), dlev_6_0);
    REG_WR(VTSS_SD10G_LANE_TARGET_LANE_1D(sd_tgt), h1_4_0);

    if ((h2_4_0 & 0x10U) > 0U) { // If bit 5
        val = two_complement(h2_4_0, 0xFU) | 0x10U;
    } else {
        val = h2_4_0;
    }
    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1E(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_1E_CFG_DFE_BYP_H2_4_0(val),
            VTSS_M_SD10G_LANE_TARGET_LANE_1E_CFG_DFE_BYP_H2_4_0);

    if ((h3_3_0 & 0x8U) > 0U) { // If bit 4
        val = two_complement(h3_3_0, 0x7U) | 0x8U;
    } else {
        val = h3_3_0;
    }
    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1F(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H3_3_0(val),
            VTSS_M_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H3_3_0);

    if ((h4_3_0 & 0x8U) > 0U) { // If bit 4
        val = two_complement(h4_3_0, 0x7U) | 0x8U;
    } else {
        val = h4_3_0;
    }
    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1F(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H4_3_0(val),
            VTSS_M_SD10G_LANE_TARGET_LANE_1F_CFG_DFE_BYP_H4_3_0);

    if ((h5_3_0 & 0x8U) > 0U) { // If bit 4
        val = two_complement(h5_3_0, 0x7U) | 0x8U;
    } else {
        val = h5_3_0;
    }
    REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_20(sd_tgt),
            VTSS_F_SD10G_LANE_TARGET_LANE_20_CFG_DFE_BYP_H5_3_0(val),
            VTSS_M_SD10G_LANE_TARGET_LANE_20_CFG_DFE_BYP_H5_3_0);

    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt), &lane_23);
    REG_RD(VTSS_SD10G_LANE_TARGET_LANE_1A(sd_tgt), &lane_1a);
    if (action == 2U || action == 10U || action == FA_EYE_ACTION_ROW) {
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_93(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_93_R_REG_MANUAL);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_94(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_94_R_ISCAN_REG);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_9E(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_9E_R_RXEQ_REG);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_FOM_SEL);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_1B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1B_CFG_VCM_SEL);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_SEL);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_DFE_PD);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_DFECK_EN);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_ERRAMP_PD);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_1A(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1A_CFG_PI_DFE_EN);
    } else {

        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_49(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_49_CFG_FIGMERIT_SEL);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_FOM_SEL);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_MAN_VOLT_EN);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2D(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2D_CFG_MAN_VOLT_SEL_6_0);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2C(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2C_CFG_OS_MAN_EN);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2E(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2E_CFG_OS_5_0);
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_1B(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_1B_CFG_VCM_SEL(3),
                VTSS_M_SD10G_LANE_TARGET_LANE_1B_CFG_VCM_SEL);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_SEL);
        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_DFE_PD(0) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_DFECK_EN(1) |
                    VTSS_F_SD10G_LANE_TARGET_LANE_23_CFG_ERRAMP_PD(0),
                VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_DFE_PD |
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_DFECK_EN |
                    VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_ERRAMP_PD);
        REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_1A(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_1A_CFG_PI_DFE_EN);
    }
    VTSS_NSLEEP(1000); // 1 us
    REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_EN);

    u32 height = 0U;
    if (action == FA_EYE_ACTION_ROW) {
        rc = fa_serdes_10g_eye_row(vtss_state, sd_tgt, row, row_bits);
    } else if (action == 2U) {
        rc = fa_serdes_10g_normal_eye(vtss_state, sd_tgt, ss);
        VTSS_RC(rc);
    } else if (action == 10U) {
        rc = fa_serdes_10g_kr_eye(vtss_state, sd_tgt, ss, &height);
        VTSS_RC(rc);
        if (ret_val != NULL) {
            *ret_val = height;
        }
        if (ss != NULL) {
            pr("Eye height = %d\n", height);
        }
    } else {
        rc = fa_serdes_10g_eye_dimension(vtss_state, sd_tgt, &height, port_no);
        if (ret_val != NULL) {
            *ret_val = height;
        }
        if (ss != NULL) {
            if (rc == VTSS_RC_ERROR) {
                if (!ignore_error) {
                    VTSS_E("Eye scan fails to complete");
                }
            } else {
                pr("Eye height = %d\n", height);
            }
        }
    }

    REG_WR(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt), lane_23);
    REG_WR(VTSS_SD10G_LANE_TARGET_LANE_1A(sd_tgt), lane_1a);
    REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_SEL);
    REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_ISCAN_EN);
    if (action == FA_EYE_ACTION_ROW) {
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_2B(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_2B_CFG_MAN_VOLT_EN);
    }

    REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_23(sd_tgt),
                VTSS_M_SD10G_LANE_TARGET_LANE_23_CFG_EN_DFEDIG);

    if (ignore_error) {
        return VTSS_RC_OK;
    }
    return rc;
}

vtss_rc fa_debug_chip_serdes(vtss_state_t                  *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info,
                             vtss_port_no_t                 port_no)
{
    u32           indx = 0U, sd_type = 0U, ret_val;
    lmu_fmt_buf_t buf;
    u32           sd_indx = vtss_fa_sd_lane_indx(vtss_state, port_no);
    u32           port = VTSS_CHIP_PORT(port_no);

    if (vtss_fa_port2sd(vtss_state, port_no, &indx, &sd_type) != VTSS_RC_OK) {
        return VTSS_RC_OK;
    }
    if (vtss_fa_port_is_high_speed(vtss_state, port)) {
        VTSS_FMT(buf, "Chip port %-2u (API %-2u) Dev%s_%d", port, port_no,
                 VTSS_PORT_IS_25G(port)   ? "25G"
                 : VTSS_PORT_IS_10G(port) ? "10G"
                 : VTSS_PORT_IS_5G(port)  ? "5G"
                                          : "2G5",
                 vtss_port_dev_index(vtss_state, port));
    } else {
        VTSS_FMT(buf, "Chip port %-2u (API %-2u) Dev%s_%d", port, port_no, "2G5", port);
    }
    if (info->action == 1U) {
        vtss_fa_debug_reg_header(ss, buf.s);
    } else {
        if (info->action < 3U) {
            pr("%-31s -> ", &buf);
            VTSS_FMT(buf, "SD%-2d ", sd_indx);
            if (sd_type == FA_SERDES_TYPE_10G) {
                LMU_SS_FMT(&buf.ss, "(10G_SD_%d)", indx);
            } else if (sd_type == FA_SERDES_TYPE_25G) {
                LMU_SS_FMT(&buf.ss, "(25G_SD_%d)", indx);
            } else {
                LMU_SS_FMT(&buf.ss, "(5G_SD_%d)", indx);
            }
            pr("%-16s ", &buf);
            pr("%-6s ", vtss_serdes_if_txt(vtss_state->port.sd28_mode[sd_indx]));
            if (vtss_fa_port_is_high_speed(vtss_state, port)) {
                vtss_sd10g_media_type_t mtype = vtss_state->port.conf[port_no].serdes.media_type;

                if (sd_type == FA_SERDES_TYPE_10G) {
                    pr(": %s", vtss_serdes_preset_txt(serdes2preset(mtype)));
                }
#if defined(VTSS_FEATURE_SD_25G)
                if (sd_type == FA_SERDES_TYPE_25G) {
                    vtss_port_speed_t speed = vtss_state->port.conf[port_no].speed;
                    pr(": %s", vtss_serdes25g_preset_txt(serdes2preset_25g(mtype, speed)));
                }
#endif
            }
            pr("\n");
        }
    }

    if (info->action == 1U) {
        VTSS_RC(fa_serdes_dump(vtss_state, ss, port_no));
    } else if (info->action >= 2U && info->action <= 4U) {
        if (sd_type == FA_SERDES_TYPE_10G || sd_type == FA_SERDES_TYPE_6G) {
            vtss_rc rc;

            rc = fa_serdes_10g_eye_setup(vtss_state, ss, info->action, port_no, &ret_val, FALSE, 0U,
                                         NULL);
            VTSS_RC(rc);
        } else if (VTSS_PORT_IS_25G(VTSS_CHIP_PORT(port_no))) {
#if defined(VTSS_FEATURE_SD_25G)
            VTSS_RC(fa_serdes_25g_eye_setup(vtss_state, ss, info->action, port_no, &ret_val, FALSE,
                                            0U, NULL));
#endif
        } else {
            // Empty on purpose
        }
    } else if (info->action == 5U) {
        // Read DFE settings
        VTSS_RC(fa_serdes_dfe_read(vtss_state, ss, port_no, NULL, NULL, NULL, NULL, NULL, NULL));
    } else if (info->action == 6U) {
        VTSS_RC(fa_serdes_ctle_pr(vtss_state, ss, port_no));
    } else if (info->action == 7U) {
#if defined(VTSS_FEATURE_SD_25G)
        VTSS_RC(fa_serdes_oscal_ena(vtss_state, ss, port_no));
#endif
    } else if (info->action == 8U) {
        VTSS_RC(fa_serdes_dfe_set(vtss_state, ss, port_no, FALSE)); // DFE Disable
    } else if (info->action == 9U) {
        VTSS_RC(fa_serdes_dfe_set(vtss_state, ss, port_no, TRUE)); // DFE Enable
    } else if (info->action == 10U) {
        u16 tap_dly = 0, tap_adv = 0, ampl = 0;
        VTSS_RC(fa_port_kr_tap_get(vtss_state, port_no, &tap_dly, &tap_adv,
                                   &ampl)); // TxEQ read
        pr("Pre       (C-1):%d\n", tap_adv);
        pr("Main      (C0) :%d\n", ampl);
        pr("Post      (C+1):%d\n", tap_dly);
    } else if (info->action == 11U) {
        VTSS_RC(fa_port_kr_square_wave(vtss_state, ss, port_no, TRUE));
    } else if (info->action == 12U) {
        VTSS_RC(fa_port_kr_square_wave(vtss_state, ss, port_no, FALSE));
    } else if (info->action == 13U) {
        VTSS_RC(fa_serdes_vga_adjust(vtss_state, ss, port_no));
    } else if (info->action == 14U) {
        VTSS_RC(fa_serdes_eqr_adjust(vtss_state, ss, port_no));
    } else if (info->action == 15U) {
        VTSS_RC(fa_serdes_eqc_adjust(vtss_state, ss, port_no));
    } else if (info->action == 16U) {
        VTSS_RC(fa_serdes_ctle_adjust(vtss_state, ss, port_no, FALSE, NULL, NULL, NULL));
    } else if (info->action >= 20U && info->action <= 26U) {
#if defined(VTSS_FEATURE_PORT_KR_IRQ)
        vtss_port_kr_coef_type_t   coef = VTSS_COEF_INIT;
        vtss_port_kr_coef_update_t action = 0;

        switch (info->action) {
        case 20:
            pr("Request: INIT\n");
            coef = VTSS_COEF_INIT;
            action = 0;
            break;
        case 21:
            pr("Request: CM DECR\n");
            coef = VTSS_COEF_CM1;
            action = VTSS_COEF_DECR;
            break;
        case 22:
            pr("Request: CM INCR\n");
            coef = VTSS_COEF_CM1;
            action = VTSS_COEF_INCR;
            break;
        case 23:
            pr("Request: CP DECR\n");
            coef = VTSS_COEF_CP1;
            action = VTSS_COEF_DECR;
            break;
        case 24:
            pr("Request: CP INCR\n");
            coef = VTSS_COEF_CP1;
            action = VTSS_COEF_INCR;
            break;
        case 25:
            pr("Request: C0 DECR\n");
            coef = VTSS_COEF_C0;
            action = VTSS_COEF_DECR;
            break;
        case 26:
            coef = VTSS_COEF_C0;
            action = VTSS_COEF_INCR;
            break;
        }
        fa_serdes_tx_eq_tune(vtss_state, ss, port_no, coef, action);
#endif /* VTSS_FEATURE_PORT_KR_IRQ */
    } else {
        // Empty on purpose
    }

    return VTSS_RC_OK;
}

vtss_rc fa_kr_eye_height(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 action, u32 *ret_val)
{
    vtss_rc rc = VTSS_RC_OK;
    u32     indx, sd_type;

    if (vtss_fa_port2sd(vtss_state, port_no, &indx, &sd_type) != VTSS_RC_OK) {
        return VTSS_RC_ERROR;
    }
    if (sd_type == FA_SERDES_TYPE_10G || sd_type == FA_SERDES_TYPE_6G) {
        rc = fa_serdes_10g_eye_setup(vtss_state, NULL, action, port_no, ret_val, TRUE, 0U, NULL);
    } else {
#if defined(VTSS_FEATURE_SD_25G)
        rc = fa_serdes_25g_eye_setup(vtss_state, NULL, action, port_no, ret_val, TRUE, 0U, NULL);
#endif // VTSS_FEATURE_SD_25G
    }

    return rc;
}

/*  In:  API port
    Out: Index (sd_indx) of the Serdes:
      0-12 for 6G ports
      0-11 for 10G ports
      0-7  for 25G ports
    Out: Type (sd_type) of the Serdes:
      FA_SERDES_TYPE_6G
      FA_SERDES_TYPE_10G
      FA_SERDES_TYPE_25G

    To get target of SD_LANE which is numbered 0-32:
    target = VTSS_TO_SD_LANE(sd_indx + VTSS_SERDES_xxG_START)

    On other targets indx can be used directly:
    E.g. target = VTSS_TO_SD25G_LANE(sd_indx)
 */
vtss_rc vtss_fa_port2sd(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *sd_indx, u32 *sd_type)
{
    *sd_indx = 0U;
    *sd_type = FA_SERDES_TYPE_UNKNOWN;

    u32 p = VTSS_CHIP_PORT(port_no);

#if defined(VTSS_ARCH_SPARX5)
    switch (vtss_state->port.conf[port_no].if_type) {
    case VTSS_PORT_INTERFACE_QSGMII:
        if (p <= 47U) {
            u32 Q = (p - p % 4U) / 4U;
            *sd_indx = Q;
            *sd_type = FA_SERDES_TYPE_10G;
            VTSS_N("(Q QUAD 1G SD) QSGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_USGMII:
        if (p <= 47U) {
            u32 X = (p - p % 8U) / 8U;
            *sd_indx = X + 4U;
            *sd_type = FA_SERDES_TYPE_10G;
            VTSS_N("(X OCTAL 1G SD) USGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_QXGMII: /* QXGMII:    4x2G5 devices. Mode 'R'. */
        if (p <= 63U) {
            u32 R = (p < 16U) ? p : (p < 32U) ? p - 16U : (p < 48U) ? p - 32U : p - 48U;
            if (R < 8U) {
                *sd_indx = R + 4U;
                *sd_type = FA_SERDES_TYPE_10G;
                VTSS_N("(R QUAD 2G5 SD) 10USXGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
            } else {
                *sd_indx = R - 8U;
                *sd_type = FA_SERDES_TYPE_25G;
                VTSS_N("(R QUAD 2G5 SD) 10USXGMII p:%d SD25G_LANE index: %d", p, *sd_indx);
            }
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_DXGMII_10G: /* DXGMII_10G: 2x5G devices. Mode
                                            'U'.*/
        if (p <= 63U && (p <= 15U || p >= 48U)) {
            u32 U = (p < 16U) ? p : p - 48U;
            if (U < 8U) {
                *sd_indx = U + 4U;
                *sd_type = FA_SERDES_TYPE_10G;
                VTSS_N("(U DUAL 5G SD) 10USXGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
            } else {
                *sd_indx = U - 8U;
                *sd_type = FA_SERDES_TYPE_25G;
                VTSS_N("(U DUAL 5G SD) 10USXGMII p:%d SD25G_LANE index: %d", p, *sd_indx);
            }
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_DXGMII_5G: /* DXGMII_5G: 2x2G5 devices. Mode
                                           'F'.*/
        if (p <= 63U) {
            u32 F = (p < 32U) ? p : p - 32U;
            if (F < 12U) {
                *sd_indx = F + 1U;
                *sd_type = FA_SERDES_TYPE_6G;
                VTSS_N("(F DUAL 2G5 SD) 5USXGMII p:%d SD6G_LANE index: %d", p, *sd_indx);
            } else if (F < 24U) {
                *sd_indx = F - 12U;
                *sd_type = FA_SERDES_TYPE_10G;
                VTSS_N("(F DUAL 2G5 SD) 5USXGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
            } else {
                *sd_indx = F - 24U;
                *sd_type = FA_SERDES_TYPE_25G;
                VTSS_N("(F DUAL 2G5 SD) 5USXGMII p:%d SD25G_LANE index: %d", p, *sd_indx);
            }
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    default:
        if ((p <= 47U) && (vtss_state->port.serdes_mode[port_no] == VTSS_SERDES_MODE_QSGMII)) {
            *sd_indx = (p - p % 4U) / 4U;
            *sd_type = FA_SERDES_TYPE_10G;
            VTSS_N("(shared quad SD10G_LANE) p:%d SD10G_LANE index: %d", p, *sd_indx);
        } else if ((p <= 63U) &&
                   (vtss_state->port.serdes_mode[port_no] == VTSS_SERDES_MODE_QXGMII)) {
            u32 R = (p < 16U) ? p : (p < 32U) ? p - 16U : (p < 48U) ? p - 32U : p - 48U;

            if (R < 8U) {
                *sd_indx = R + 4U;
                *sd_type = FA_SERDES_TYPE_10G;
            } else {
                *sd_indx = R - 8U;
                *sd_type = FA_SERDES_TYPE_25G;
            }
            VTSS_N("(shared quad SD lane) p:%d index: %d type: %d", p, *sd_indx, *sd_type);
        } else if (p < 12U) {
            *sd_indx = p + 1U;
            *sd_type = FA_SERDES_TYPE_6G;
            VTSS_N("Single Serdes p:%d SD6G_LANE index: %d", p, *sd_indx);
        } else if (p >= 12U && p < 16U) {
            *sd_indx = p - 12U;
            *sd_type = FA_SERDES_TYPE_10G;
            VTSS_N("Single Serdes p:%d SD10_LANE index: %d", p, *sd_indx);
        } else if (p >= 48U && p < 56U) {
            *sd_indx = p - 44U;
            *sd_type = FA_SERDES_TYPE_10G;
            VTSS_N("Single Serdes p:%d SD10_LANE index: %d", p, *sd_indx);
        } else if (p >= 56U && p < 64U) {
            *sd_indx = p - 56U;
            *sd_type = FA_SERDES_TYPE_25G;
            VTSS_N("Single Serdes p:%d SD25_LANE index: %d", p, *sd_indx);
        } else if (p == 64U) {
            *sd_indx = 0U;
            *sd_type = FA_SERDES_TYPE_6G;
            VTSS_N("Single Serdes p:%d SD6G_LANE index: %d", p, *sd_indx);
        } else {
            VTSS_D("illegal port/interface mode %d/%d", p, vtss_state->port.conf[port_no].if_type);
            return VTSS_RC_ERROR;
        }
        break;
    }
#else
    switch (vtss_state->port.conf[port_no].if_type) {
    case VTSS_PORT_INTERFACE_QSGMII:
        if (p <= 23U) {
            u32 Q = (p - p % 4U) / 4U;
            *sd_indx = Q;
            VTSS_N("(Q QUAD 1G SD) QSGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_QXGMII: /* QXGMII:    4x2G5 devices. Mode 'R'. */
        if (p >= 8U && p <= 23U) {
            u32 R = (p - p % 4U) / 4U;
            *sd_indx = R;
            VTSS_N("(R QUAD 2G5 SD) QXGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    case VTSS_PORT_INTERFACE_DXGMII_10G: /* DXGMII_10G: 2x5G devices. Mode
                                            'U'.*/
        if (p >= 8U && p <= 21U) {
            u32 U = p <= 9U ? 2U : p <= 13U ? 3U : p <= 17U ? 4U : 5U;
            *sd_indx = U;
            VTSS_N("(U DUAL 5G SD) 10USXGMII p:%d SD10G_LANE index: %d", p, *sd_indx);
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    default:
        if (p == 0U || p == 4U || p == 8U || p == 12U || p == 16U || p == 20U || p == 24U) {
            *sd_indx = p / 4U;
            VTSS_N("Single Serdes p:%d SD10_LANE index: %d", p, *sd_indx);
        } else if (p > 24U && p < 28U) {
            *sd_indx = 6U + p - 24U;
            VTSS_N("Single Serdes p:%d SD10_LANE index: %d", p, *sd_indx);
        } else if (p < 24U && (vtss_state->port.serdes_mode[port_no] == VTSS_SERDES_MODE_QSGMII ||
                               vtss_state->port.serdes_mode[port_no] == VTSS_SERDES_MODE_QXGMII)) {
            *sd_indx = p / 4U;
            VTSS_N("(shared quad SD10G_LANE) p:%d SD10_LANE index: %d", p, *sd_indx);
        } else {
            return VTSS_RC_ERROR;
        }
        break;
    }
    *sd_type = FA_SERDES_TYPE_10G;
#endif
    return VTSS_RC_OK;
}

/* Returns index 0-12 for 6G ports, FA only  */
/* Returns index 0-11 for 10G ports, 0-9 for Laguna */
/* Returns index 0-7  for 25G ports, FA only  */
u32 vtss_fa_port2sd_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 sd_indx = 0U, sd_type;
    (void)vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type);
    return sd_indx;
}

/* Returns serdes LANE index 0-33 for FA and 0-9 for Laguna */
u32 vtss_fa_sd_lane_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 indx = 0U, type;

    (void)vtss_fa_port2sd(vtss_state, port_no, &indx, &type);
    if (type == FA_SERDES_TYPE_6G) {
        return indx;
    } else if (type == FA_SERDES_TYPE_10G) {
        return indx + RT_SERDES_10G_START;
    } else {
        return (indx + RT_SERDES_25G_START);
    }
}

#if defined(VTSS_FEATURE_SD_25G)
static vtss_rc fa_sd25g_cfg(vtss_state_t      *vtss_state,
                            vtss_port_no_t     port_no,
                            vtss_serdes_mode_t mode)
{
    vtss_sd25g28_setup_args_t sd_cfg = {0};
    vtss_port_speed_t         speed = vtss_state->port.conf[port_no].speed;
#if defined(VTSS_FEATURE_PORT_KR_IRQ)
    vtss_port_kr_conf_t *kr = &vtss_state->port.kr_conf[port_no];

    if (kr->train.enable && (speed == VTSS_SPEED_25G) &&
        vtss_state->port.kr_store[port_no].compl_ack) {
        mode = VTSS_SERDES_MODE_SFI_KR;
    }
#endif
    sd_cfg.chip_name = VTSS_SD25G28_CHIP_ANT;
    sd_cfg.txinvert = vtss_state->port.conf[port_no].serdes.tx_invert;
    sd_cfg.rxinvert = !vtss_state->port.conf[port_no].serdes.rx_invert; /* inverted in substrate */
    sd_cfg.txswing = 240;
    sd_cfg.reg_ctrl = 1;
    sd_cfg.preset = serdes2preset_25g(vtss_state->port.conf[port_no].serdes.media_type, speed);
    if (vtss_state->port.serdes_mode[port_no] == VTSS_SERDES_MODE_DISABLE) {
        sd_cfg.reg_rst = 1; // Must start with RST
    }
#if defined(VTSS_FEATURE_PORT_CONF_BULK)
    if (vtss_state->port.bulk_state == VTSS_PORT_BULK_APPLY) {
        sd_cfg.reg_rst = 1;
    }
#endif
    /* Apply the serdes mode */
    switch (mode) {
    case VTSS_SERDES_MODE_IDLE:
    case VTSS_SERDES_MODE_SFI_DAC:
    case VTSS_SERDES_MODE_SFI_SR:
    case VTSS_SERDES_MODE_SFI_ZR:
    case VTSS_SERDES_MODE_SFI_BP:
    case VTSS_SERDES_MODE_SFI_B2B:
    case VTSS_SERDES_MODE_SFI_PR_NONE:
    case VTSS_SERDES_MODE_SFI:         {
        if (speed == VTSS_SPEED_25G) {
            sd_cfg.mode = VTSS_SD25G28_MODE_25G_LAN;
        } else if (speed == VTSS_SPEED_10G) {
            sd_cfg.mode = VTSS_SD25G28_MODE_10G_LAN;
        } else if (speed == VTSS_SPEED_5G) {
            sd_cfg.mode = VTSS_SD25G28_MODE_5G_LAN;
        } else {
            VTSS_E("Illegal speed");
        }
        break;
    }
    case VTSS_SERDES_MODE_SFI_KR:
        sd_cfg.mode = VTSS_SD25G28_MODE_25G_KR; // KR 64bit mode for now
        break;
    case VTSS_SERDES_MODE_DXGMII_10G: { // 2x5G, mode 'U'
        sd_cfg.mode = VTSS_SD25G28_MODE_10G_DSXGMII;
        break;
    }
    case VTSS_SERDES_MODE_USGMII: { // 8x1G, mode 'X'
        sd_cfg.mode = VTSS_SD10G28_MODE_10G_USGMII;
        break;
    }
    case VTSS_SERDES_MODE_QXGMII: { // 4x2G5, mode 'R'
        sd_cfg.mode = VTSS_SD25G28_MODE_10G_QSXGMII;
        break;
    }
    case VTSS_SERDES_MODE_DXGMII_5G: { // 2x2G5, mode 'F'
        sd_cfg.mode = VTSS_SD25G28_MODE_5G_USXGMII;
        break;
    }
    case VTSS_SERDES_MODE_2G5: {
        sd_cfg.mode = VTSS_SD25G28_MODE_SGMII2G5;
        break;
    }
    case VTSS_SERDES_MODE_SGMII:
    case VTSS_SERDES_MODE_1000BaseX: {
        sd_cfg.mode = VTSS_SD25G28_MODE_SGMII;
        break;
    }
    default: {
        VTSS_E("Serdes mode (%d) not supported", mode);
        return VTSS_RC_ERROR;
    }
    }

    if (vtss_ant_sd25g28_setup_lane(vtss_state, sd_cfg, port_no) != VTSS_RC_OK) {
        VTSS_E("Could not configure Serdes mode (%d) at port:%d", mode, port_no);
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}
#endif // VTSS_FEATURE_SD_25G

static vtss_rc fa_sd10g_cfg(vtss_state_t      *vtss_state,
                            vtss_port_no_t     port_no,
                            vtss_serdes_mode_t mode,
                            u32                sd_type)
{
    vtss_rc                   rc = VTSS_RC_OK;
    vtss_port_speed_t         speed = vtss_state->port.conf[port_no].speed;
    vtss_sd10g28_setup_args_t sd_cfg = {0};

    sd_cfg.chip_name = VTSS_SD10G28_CHIP_ANT;
    sd_cfg.is_6g = sd_type == FA_SERDES_TYPE_6G ? TRUE : FALSE;
    sd_cfg.txinvert = vtss_state->port.conf[port_no].serdes.tx_invert;
    sd_cfg.rxinvert = !vtss_state->port.conf[port_no].serdes.rx_invert; /* inverted in substrate */
    sd_cfg.txswing = 240;
    sd_cfg.preset = VTSS_SD10G28_PRESET_NONE;

    /* Apply the serdes mode */
    switch (mode) {
    case VTSS_SERDES_MODE_IDLE:
    case VTSS_SERDES_MODE_SFI_DAC:
    case VTSS_SERDES_MODE_SFI_SR:
    case VTSS_SERDES_MODE_SFI_ZR:
    case VTSS_SERDES_MODE_SFI_BP:
    case VTSS_SERDES_MODE_SFI_B2B:
    case VTSS_SERDES_MODE_SFI_PR_NONE:
    case VTSS_SERDES_MODE_SFI_KR:
    case VTSS_SERDES_MODE_SFI:         {
        sd_cfg.preset = serdes2preset(vtss_state->port.conf[port_no].serdes.media_type);
        if (speed == VTSS_SPEED_10G) {
            sd_cfg.mode = VTSS_SD10G28_MODE_10G_LAN;
        } else if (speed == VTSS_SPEED_5G) {
            sd_cfg.mode = VTSS_SD10G28_MODE_5G_LAN;
        } else {
            VTSS_E("Illegal speed");
        }
        break;
    }
    case VTSS_SERDES_MODE_USXGMII: {
        sd_cfg.preset = serdes2preset(vtss_state->port.conf[port_no].serdes.media_type);
        sd_cfg.mode = VTSS_SD10G28_MODE_10G_LAN;
#if defined(VTSS_ARCH_LAN969X)
        /* On Laguna the multi-port USXGMII extender (chip-ports 8/12/16/20)
         * is always in the SerDes-to-DEV data path, with a fixed 32->64
         * bit adapter, while chip-ports 0/4/24..27) are wired direct
         * to the 64-bit DEV10G Rx. */
        {
            u32 p = VTSS_CHIP_PORT(port_no);
            if (p == 8U || p == 12U || p == 16U || p == 20U) {
                sd_cfg.mode = VTSS_SD10G28_MODE_10G_QSXGMII;
            }
        }
#endif
        break;
    }
    case VTSS_SERDES_MODE_2G5: {
        sd_cfg.mode = VTSS_SD10G28_MODE_SGMII2G5;
        break;
    }
    case VTSS_SERDES_MODE_SGMII:
    case VTSS_SERDES_MODE_1000BaseX: {
        sd_cfg.mode = VTSS_SD10G28_MODE_SGMII;
        break;
    }
    case VTSS_SERDES_MODE_DXGMII_10G: { // 2x5G, mode 'U'
        sd_cfg.mode = VTSS_SD10G28_MODE_10G_DSXGMII;
        break;
    }
    case VTSS_SERDES_MODE_USGMII: { // 8x1G, mode 'X'
        sd_cfg.mode = VTSS_SD10G28_MODE_10G_USGMII;
        break;
    }
    case VTSS_SERDES_MODE_QXGMII: { // 4x2G5, mode 'R'
        sd_cfg.preset = serdes2preset(vtss_state->port.conf[port_no].serdes.media_type);
        sd_cfg.mode = VTSS_SD10G28_MODE_10G_QSXGMII;
        break;
    }
    case VTSS_SERDES_MODE_DXGMII_5G: { // 2x2G5, mode 'F'
        sd_cfg.mode = VTSS_SD10G28_MODE_5G_USXGMII;
        break;
    }
    case VTSS_SERDES_MODE_QSGMII: {
        sd_cfg.mode = VTSS_SD10G28_MODE_QSGMII;
        break;
    }
    case VTSS_SERDES_MODE_100FX: {
        sd_cfg.preset = VTSS_SD10G28_FX100;
        sd_cfg.mode = VTSS_SD10G28_MODE_FX100;
        break;
    }
    default: {
        VTSS_E("Serdes mode (%d) not supported", mode);
        rc = VTSS_RC_ERROR;
        break;
    }
    }
    if (rc == VTSS_RC_OK &&
        vtss_ant_sd10g28_setup_lane(vtss_state, sd_cfg, port_no) != VTSS_RC_OK) {
        VTSS_E("Could not configure Serdes mode (%d) at port:%d", mode, port_no);
        return VTSS_RC_ERROR;
    }

    return rc;
}

// Apply board specific TX equalizer settings
static vtss_rc vtss_fa_sd_board_settings(vtss_state_t  *vtss_state,
                                         vtss_port_no_t port_no,
                                         u32            sd_indx,
                                         u32            sd_type)
{
    vtss_rc           rc = VTSS_RC_OK;
    vtss_port_speed_t speed = vtss_state->port.conf[port_no].speed;
    u32               value;
    u16               tap_dly = 0, tap_adv = 0, ampl = 0;
    BOOL              changed = FALSE;

    if (vtss_state->init_conf.serdes_tap_get == NULL) {
        return VTSS_RC_OK; // Not available
    }

    rc = fa_port_kr_tap_get(vtss_state, port_no, &tap_dly, &tap_adv, &ampl);

    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, VTSS_SERDES_POST_CURSOR,
                                             &value) == VTSS_RC_OK) {
        if (tap_dly != value) {
            changed = TRUE;
            tap_dly = (u16)value;
        }
    }

    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, VTSS_SERDES_PRE_CURSOR,
                                             &value) == VTSS_RC_OK) {
        if (tap_adv != value) {
            changed = TRUE;
            tap_adv = (u16)value;
        }
    }

    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, VTSS_SERDES_MAIN_CURSOR,
                                             &value) == VTSS_RC_OK) {
        if (ampl != value) {
            changed = TRUE;
            ampl = (u16)value;
        }
    }

    if (changed && rc == VTSS_RC_OK) {
        rc = fa_port_kr_tap_set(vtss_state, port_no, tap_dly, tap_adv, ampl);
    }

    return rc;
}

vtss_rc vtss_fa_sd_cfg(vtss_state_t *vtss_state, vtss_port_no_t port_no, vtss_serdes_mode_t mode)
{
    u32 sd_indx, sd_type;
    /* Map API port to Serdes instance */
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));
    if (sd_type == FA_SERDES_TYPE_25G) {
#if defined(VTSS_FEATURE_SD_25G)
        VTSS_RC(fa_sd25g_cfg(vtss_state, port_no, mode));
#endif
    } else {
        VTSS_RC(fa_sd10g_cfg(vtss_state, port_no, mode, sd_type));
    }

    /*  Apply board specific TX equalizer settings */
    for (u32 p = VTSS_PORT_NO_START; p < vtss_state->port_count; p++) {
        if ((VTSS_BIT64(p) & vtss_state->port.bulk_port_mask) > 0U) {
            VTSS_RC(vtss_fa_port2sd(vtss_state, p, &sd_indx, &sd_type));
            VTSS_RC(vtss_fa_sd_board_settings(vtss_state, p, sd_indx, sd_type));
            if (mode == VTSS_SERDES_MODE_QXGMII || mode == VTSS_SERDES_MODE_USXGMII) {
                vtss_state->port.ctle_done &= ~VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, p));
                (void)vtss_cil_port_kr_ctle_adjust(vtss_state, p);
            }
        }
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_fa_serdes_init(vtss_state_t *vtss_state)
{
#if defined(VTSS_ARCH_SPARX5)
    u32 sd25g_tgt, sd_lane_tgt, cmu_tgt;

    /* MESA-853: Disable reference clock termination on 25G Serdeses */
    for (u32 p = 0; p < 8; p++) {
        sd25g_tgt = VTSS_TO_SD25G_LANE(p);
        sd_lane_tgt = VTSS_TO_SD_LANE(RT_SERDES_25G_START + p);

        REG_WRM(VTSS_SD25G_CFG_TARGET_SD_LANE_CFG(sd_lane_tgt),
                VTSS_F_SD25G_CFG_TARGET_SD_LANE_CFG_EXT_CFG_RST(1),
                VTSS_M_SD25G_CFG_TARGET_SD_LANE_CFG_EXT_CFG_RST);

        REG_WRM(VTSS_SD25G_CFG_TARGET_SD_LANE_CFG(sd_lane_tgt),
                VTSS_F_SD25G_CFG_TARGET_SD_LANE_CFG_EXT_CFG_RST(0),
                VTSS_M_SD25G_CFG_TARGET_SD_LANE_CFG_EXT_CFG_RST);

        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);

        REG_WRM(VTSS_SD25G_TARGET_CMU_31(sd25g_tgt),
                VTSS_F_SD25G_TARGET_CMU_31_CFG_COMMON_RESERVE_7_0(1),
                VTSS_M_SD25G_TARGET_CMU_31_CFG_COMMON_RESERVE_7_0);

        REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
                VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0),
                VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
    }

    /* MESA-901: Serdes's are default powered up, start with power all down */
    for (u32 s = 0; s < RT_SERDES_CNT; s++) {
        sd_lane_tgt = VTSS_TO_SD_LANE(s);
        /* Optimal power down settings from GUC */
        if (s < RT_SERDES_25G_START) {
            REG_WR(VTSS_SD_LANE_TARGET_QUIET_MODE_6G(sd_lane_tgt), 0x1EF4E0C);
        } else {
            REG_WR(VTSS_SD25G_CFG_TARGET_QUIET_MODE_6G(sd_lane_tgt), 0x1EF4E0C);
        }
    }

    /* MESA-901: CMUs are default powered up, start with power all down */
    for (u32 cmu = 0; cmu < RT_CMU_CNT; cmu++) {
        cmu_tgt = VTSS_TO_SD_CMU(cmu);
        VTSS_RC(vtss_fa_cmu_cfg_wrm(vtss_state, cmu,
                                    VTSS_F_SD_CMU_TERM_TARGET_SD_CMU_CFG_EXT_CFG_RST(0),
                                    VTSS_M_SD_CMU_TERM_TARGET_SD_CMU_CFG_EXT_CFG_RST));

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_05(cmu_tgt),
                VTSS_F_SD10G_CMU_TARGET_CMU_05_CFG_REFCK_TERM_EN(0),
                VTSS_M_SD10G_CMU_TARGET_CMU_05_CFG_REFCK_TERM_EN);

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_09(cmu_tgt),
                VTSS_F_SD10G_CMU_TARGET_CMU_09_CFG_EN_TX_CK_DN(0),
                VTSS_M_SD10G_CMU_TARGET_CMU_09_CFG_EN_TX_CK_DN);

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_06(cmu_tgt), VTSS_F_SD10G_CMU_TARGET_CMU_06_CFG_VCO_PD(1),
                VTSS_M_SD10G_CMU_TARGET_CMU_06_CFG_VCO_PD);

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_09(cmu_tgt),
                VTSS_F_SD10G_CMU_TARGET_CMU_09_CFG_EN_TX_CK_UP(0),
                VTSS_M_SD10G_CMU_TARGET_CMU_09_CFG_EN_TX_CK_UP);

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_08(cmu_tgt),
                VTSS_F_SD10G_CMU_TARGET_CMU_08_CFG_CK_TREE_PD(1),
                VTSS_M_SD10G_CMU_TARGET_CMU_08_CFG_CK_TREE_PD);

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_0D(cmu_tgt),
                VTSS_F_SD10G_CMU_TARGET_CMU_0D_CFG_REFCK_PD(1) |
                    VTSS_F_SD10G_CMU_TARGET_CMU_0D_CFG_PD_DIV64(1) |
                    VTSS_F_SD10G_CMU_TARGET_CMU_0D_CFG_PD_DIV66(1),
                VTSS_M_SD10G_CMU_TARGET_CMU_0D_CFG_REFCK_PD |
                    VTSS_M_SD10G_CMU_TARGET_CMU_0D_CFG_PD_DIV64 |
                    VTSS_M_SD10G_CMU_TARGET_CMU_0D_CFG_PD_DIV66);

        REG_WRM(VTSS_SD10G_CMU_TARGET_CMU_06(cmu_tgt),
                VTSS_F_SD10G_CMU_TARGET_CMU_06_CFG_CTRL_LOGIC_PD(1),
                VTSS_M_SD10G_CMU_TARGET_CMU_06_CFG_CTRL_LOGIC_PD);
    }
#else
    // fixme (Add serdes power down)
#endif
    return VTSS_RC_OK;
}

vtss_rc fla_port_loopback_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_lb_t    lb = vtss_state->port.test_conf[port_no].loopback;
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];
    u32               port = VTSS_CHIP_PORT(port_no);
    u32               pcs = 0;
    u32               sd_indx, sd_type, sd_tgt;

    if (VTSS_PORT_IS_10G(port) || VTSS_PORT_IS_25G(port)) {
        pcs = VTSS_TO_PCS_TGT(port);
    }
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type));

    if (sd_type == FA_SERDES_TYPE_10G) {
        sd_tgt = VTSS_TO_SD10G_LANE(sd_indx);

        // Clear the loopback
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_06(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_06_CFG_TX2RX_LP_EN |
                        VTSS_M_SD10G_LANE_TARGET_LANE_06_CFG_RX2TX_LP_EN);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_0E(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_0E_CFG_TXLB_EN |
                        VTSS_M_SD10G_LANE_TARGET_LANE_0E_CFG_RXLB_EN);
        REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_91(sd_tgt),
                    VTSS_M_SD10G_LANE_TARGET_LANE_91_R_LBSLV_IN_PMAD);

        REG_WRM(VTSS_SD10G_LANE_TARGET_LANE_83(sd_tgt),
                VTSS_F_SD10G_LANE_TARGET_LANE_83_R_RX_POL_INV(!conf->serdes.rx_invert),
                VTSS_M_SD10G_LANE_TARGET_LANE_83_R_RX_POL_INV);

        if (VTSS_PORT_IS_10G(port)) {
            REG_WRM(VTSS_PCS_10GBASE_R_PCS_SD_CFG(pcs),
                    VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA(conf->sd_enable),
                    VTSS_M_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA);
        }

        switch (lb) {
        case VTSS_PORT_LB_NEAR_END:
        case VTSS_PORT_LB_EQUIPMENT:
            REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_06(sd_tgt),
                        VTSS_M_SD10G_LANE_TARGET_LANE_06_CFG_TX2RX_LP_EN);
            REG_WRM_SET(VTSS_SD10G_LANE_TARGET_LANE_0E(sd_tgt),
                        VTSS_M_SD10G_LANE_TARGET_LANE_0E_CFG_TXLB_EN);
            /*  LM1 loopback */
            REG_WRM_CLR(VTSS_SD10G_LANE_TARGET_LANE_83(sd_tgt),
                        VTSS_M_SD10G_LANE_TARGET_LANE_83_R_RX_POL_INV);

            if (VTSS_PORT_IS_10G(port)) {
                // Ignore Signal detect
                REG_WRM(VTSS_PCS_10GBASE_R_PCS_SD_CFG(pcs),
                        VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA(0),
                        VTSS_M_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA);
            }
            break;
        case VTSS_PORT_LB_FAR_END:
        case VTSS_PORT_LB_FACILITY:
            REG_WR(VTSS_SD10G_LANE_TARGET_LANE_91(sd_tgt),
                   VTSS_F_SD10G_LANE_TARGET_LANE_91_R_LBSLV_IN_PMAD(1));
            break;
        default: {
            /* Loopback disabled.
             * Re-initialize SerDes through a different CMU to
             * force full analog reset after LS3 loopback.
             * SGMII/1000BaseX/100FX use AUX1 -> intermediate via SFI (MAIN).
             * All other modes use MAIN -> intermediate via SGMII (AUX1). */
            vtss_serdes_mode_t m = vtss_state->port.sd28_mode[sd_indx];
            vtss_port_conf_t  *pcf = &vtss_state->port.conf[port_no];
            /* MESA-1181: The lane setup adds port_no to bulk_port_mask and
             * does not remove it. Limit the mask to this port during the
             * re-init and restore it after, so a later re-init does not also
             * reprogram the SerDes of this port. */
            u64     bulk_port_mask = vtss_state->port.bulk_port_mask;
            vtss_rc rc;
            vtss_state->port.bulk_port_mask = VTSS_BIT64(port_no);
            if (m == VTSS_SERDES_MODE_SGMII || m == VTSS_SERDES_MODE_1000BaseX ||
                m == VTSS_SERDES_MODE_100FX) {
                vtss_port_speed_t saved_speed = pcf->speed;
                pcf->speed = VTSS_SPEED_10G;
                rc = vtss_fa_sd_cfg(vtss_state, port_no, VTSS_SERDES_MODE_SFI);
                pcf->speed = saved_speed;
            } else {
                rc = vtss_fa_sd_cfg(vtss_state, port_no, VTSS_SERDES_MODE_SGMII);
            }
            if (rc == VTSS_RC_OK) {
                rc = vtss_fa_sd_cfg(vtss_state, port_no, m);
            }
            vtss_state->port.bulk_port_mask = bulk_port_mask;
            VTSS_RC(rc);
            break;
        }
        }
#if defined(VTSS_FEATURE_SD_25G)
    } else if (sd_type == FA_SERDES_TYPE_25G) {
        u32 sd25g_tgt = VTSS_TO_SD25G_LANE(sd_indx);
        u32 tgt = vtss_to_dev10g(vtss_state, port);
        switch (lb) {
        case VTSS_PORT_LB_NEAR_END:
        case VTSS_PORT_LB_EQUIPMENT:
            REG_WR(VTSS_SD25G_TARGET_LANE_04(sd25g_tgt),
                   VTSS_F_SD25G_TARGET_LANE_04_LN_CFG_TX2RX_LP_EN(1) |
                       VTSS_F_SD25G_TARGET_LANE_04_LN_CFG_TAP_MAIN(1));
            REG_WR(VTSS_SD25G_TARGET_LANE_19(sd25g_tgt),
                   VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_ECDR_PD(1) |
                       VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_TXLB_EN(1) |
                       VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_RX_REG_PU(1) |
                       VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_PD_RMS_DET(1));
            REG_WR(VTSS_SD25G_TARGET_LANE_40(sd25g_tgt),
                   VTSS_F_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN(1) |
                       VTSS_F_SD25G_TARGET_LANE_40_LN_R_DFE_RSTN(1) |
                       VTSS_F_SD25G_TARGET_LANE_40_LN_R_CTLE_RSTN(1));
            REG_WRM(VTSS_DEV10G_PCS25G_SD_CFG(tgt), VTSS_F_DEV10G_PCS25G_SD_CFG_SD_ENA(0),
                    VTSS_M_DEV10G_PCS25G_SD_CFG_SD_ENA);
            if (VTSS_PORT_IS_25G(port)) {
                REG_WRM(VTSS_PCS_10GBASE_R_PCS_SD_CFG(pcs),
                        VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA(0),
                        VTSS_M_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA);
            }
            break;
        case VTSS_PORT_LB_FAR_END:
        case VTSS_PORT_LB_FACILITY:
            REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
                    VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
                    VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
            REG_WRM(VTSS_SD25G_TARGET_CMU_17(sd25g_tgt),
                    VTSS_F_SD25G_TARGET_CMU_17_R_LBSLV_IN_PMAD(1),
                    VTSS_M_SD25G_TARGET_CMU_17_R_LBSLV_IN_PMAD);
            REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
                    VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0x00),
                    VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
            break;
        default:
            REG_WR(VTSS_SD25G_TARGET_LANE_04(sd25g_tgt),
                   VTSS_F_SD25G_TARGET_LANE_04_LN_CFG_TAP_MAIN(1));
            REG_WR(VTSS_SD25G_TARGET_LANE_19(sd25g_tgt),
                   VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_ECDR_PD(1) |
                       VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_RX_REG_PU(1) |
                       VTSS_F_SD25G_TARGET_LANE_19_LN_CFG_PD_RMS_DET(1));
            REG_WR(VTSS_SD25G_TARGET_LANE_40(sd25g_tgt),
                   VTSS_F_SD25G_TARGET_LANE_40_LN_R_TX_POL_INV(conf->serdes.tx_invert) |
                       VTSS_F_SD25G_TARGET_LANE_40_LN_R_RX_POL_INV(!conf->serdes.rx_invert) |
                       VTSS_F_SD25G_TARGET_LANE_40_LN_R_CDR_RSTN(1) |
                       VTSS_F_SD25G_TARGET_LANE_40_LN_R_DFE_RSTN(1) |
                       VTSS_F_SD25G_TARGET_LANE_40_LN_R_CTLE_RSTN(1));
            REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
                    VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0xFF),
                    VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
            REG_WRM(VTSS_SD25G_TARGET_CMU_17(sd25g_tgt),
                    VTSS_F_SD25G_TARGET_CMU_17_R_LBSLV_IN_PMAD(0),
                    VTSS_M_SD25G_TARGET_CMU_17_R_LBSLV_IN_PMAD);
            REG_WRM(VTSS_SD25G_TARGET_CMU_FF(sd25g_tgt),
                    VTSS_F_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX(0x00),
                    VTSS_M_SD25G_TARGET_CMU_FF_REGISTER_TABLE_INDEX);
            REG_WRM(VTSS_DEV10G_PCS25G_SD_CFG(tgt),
                    VTSS_F_DEV10G_PCS25G_SD_CFG_SD_ENA(conf->sd_enable),
                    VTSS_M_DEV10G_PCS25G_SD_CFG_SD_ENA);
            if (VTSS_PORT_IS_25G(port)) {
                REG_WRM(VTSS_PCS_10GBASE_R_PCS_SD_CFG(pcs),
                        VTSS_F_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA(conf->sd_enable),
                        VTSS_M_PCS_10GBASE_R_PCS_SD_CFG_SD_ENA);
            }
            break;
        }
#endif
    } else {
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}

#endif /* VTSS_ARCH_SPARX5 || VTSS_ARCH_LAN969X */
