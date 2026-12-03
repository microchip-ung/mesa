// Copyright (c) 2004-2025 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_PORT
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_LAN932X)
#if !defined(VTSS_OPT_FPGA)

/* Hallberg SD10G SerDes driver.
 *
 * Hallberg has two SD10G SerDes. Each has two register targets:
 *   SICR_SERDES_<n>  the SerDes macro itself: PLLs, datapath, power, reset
 *   SD_LANE_<n>      the wrapper around it: lane width, FX100 sampler, SyncE
 *
 * SerDes 0 serves chip ports 0-3, SerDes 1 serves chip ports 4-7. In the
 * single-lane modes (SGMII, 2G5, 100FX, SFI, USXGMII) only the first port of
 * the group (0 or 4) is on the SerDes. The multi-channel modes (QSGMII,
 * QXGMII, DXGMII) carry the whole group over the one SerDes.
 *
 * The lane setup follows the validation bring-up (fflSerDesSD10G22 in
 * ffl_sd10g22.tcl, via fflMain::setup_all_serdes) register for register, so
 * a register dump after MESA configures a port can be compared with one taken
 * after d_init in the validation framework.
 *
 * Call flow:
 *   fa_port_init()            -> vtss_fa_serdes_init()  FX100 bit filter
 *   port conf -> fa_serdes_set()
 *                             -> vtss_fa_sd_cfg()       per SerDes:
 *                                hb_sd_mode_get()       MESA mode -> line rate, width
 *                                hb_sd_lane_cfg()       ref clock, dividers, registers,
 *                                                       PLL lock check
 * The SerDes and PORT_CONF mux (SD_MODES, USXGMII_CFG, QSGMII_CFG) is set
 * separately by hb_port_mux_set() in vtss_fa_port.c.
 *
 * Debugging a port that does not come up:
 *   1. Enable debug trace for the port group: hb_sd_lane_cfg() prints the
 *      reference clock and every divider it selected.
 *   2. Check the PLL lock bits (both should read 1 after configuration):
 *        SICR_SERDES_<n>:TXPLL_STATUS_0.TXPLL_LOCK
 *        SICR_SERDES_<n>:RXA_FREQUENCY_DET_0.RXPLL_LOCKA
 *      TX lock only needs the reference clock. RX lock also needs a signal
 *      from the link partner, so RX unlocked with the cable out is normal.
 *   3. Compare the divider registers with the expected values, e.g.
 *      XFI10G / USXGMII from a 25 MHz reference:
 *        TXPLL_DIVIDER_1 = 0x00000339 (fbdiv 825)
 *        TXPLL_DIVIDER_2 = 0x04000000 (refdiv 4)
 *        RXA_CDR_DIVIDERS_0 = 0x00020339 (refdiv 4, fbdiv 825, range 0)
 *   4. Check the reference clock: CHIP_TOP:HW_STAT.REFCLK_SEL (strap,
 *      0 = 25 MHz, 1 = 100 MHz) and CHIP_TOP:SD_REF_CLK_CFG.SD_REF_DIV2_ENA.
 *      A wrong reference gives the right dividers for the wrong clock, so
 *      the TX PLL may lock while the line rate is off. The SerDes take the
 *      CML reference input: TXPLL_CONTROL_0.TXREFCLK_SEL = 2 and
 *      LANEA_DATAPATH_0.RXPLL_REFCLK_SELA = 1.
 *   5. Check SD_LANE_<n>:SICR_SD_CFG.LANE_40BIT: 0 in XFI modes, 1 otherwise.
 *   6. Check LANEA_DATAPATH_0.TXDATA_INVERTEDA / RXDATA_INVERTEDA against the
 *      board (MEBA_PORT_CAP_SERDES_TX_INVERT / RX_INVERT). A swapped pair
 *      gives a locked SerDes with no PCS sync.
 */

#define HB_SD_CNT        2U        /* Number of SD10G SerDes */
#define HB_SD_LANE_NONE  HB_SD_CNT /* sd28_mode/ctle_done slot for ports without a SerDes */
#define HB_SD_LOCK_POLLS 10U       /* PLL lock polls, 1 ms apart (validation uses 1 poll) */
#define HB_FX_RX_CLK_LEN 3U        /* GUC_SD10G_FX100_FX_RX_CLK_CYCLE_LEN (reset default) */

/* PLL limits from the SD10G hard macro datasheet. All frequencies in kHz. */
#define HB_TXPLL_VCO_MIN    1250000U /* TX PLL VCO band 1.25-5.15625 GHz */
#define HB_RXPLL_VCO_MIN    1250000U /* RX PLL VCO band 1.25-5.15625 GHz */
#define HB_RXPLL_VCO_MAX    5156250U
#define HB_RXPLL_REFDIV_MAX 7U /* RXPLL_REFDIVA values searched: 1..7 */

/* TX driver settings of a port, see hb_sd_mode_get() and hb_sd_tx_eq_get() */
typedef struct {
    u32 ampl; /* DRVR_COEFF_AMPL 0..7: 0 = maximum, ~1000 mVppd */
    u32 cm1;  /* Pre-cursor tap c-1, 0..63 */
    u32 c0;   /* Main tap c0, 0..63 */
    u32 cp1;  /* Post-cursor tap c+1, 0..63 */
} hb_tx_eq_t;

#define HB_SD_TAP_MAX  63U /* c-1, c0 and c+1 are 6 bit codes */
#define HB_SD_AMPL_MAX 7U  /* The amplitude is a 3 bit code */

/* TX driver presets, from the validation framework (sicr_control.py PRESETS). */
static const hb_tx_eq_t hb_tx_eq_dac = {.ampl = 0U, .cm1 = 2U, .c0 = 52U, .cp1 = 4U};
static const hb_tx_eq_t hb_tx_eq_sr10 = {.ampl = 2U, .cm1 = 2U, .c0 = 52U, .cp1 = 6U};
static const hb_tx_eq_t hb_tx_eq_sr5 = {.ampl = 2U, .cm1 = 0U, .c0 = 56U, .cp1 = 7U};
static const hb_tx_eq_t hb_tx_eq_usx10 = {.ampl = 3U, .cm1 = 0U, .c0 = 55U, .cp1 = 8U};
static const hb_tx_eq_t hb_tx_eq_usx5 = {.ampl = 3U, .cm1 = 0U, .c0 = 58U, .cp1 = 5U};
static const hb_tx_eq_t hb_tx_eq_qsgmii = {.ampl = 3U, .cm1 = 0U, .c0 = 58U, .cp1 = 5U};
static const hb_tx_eq_t hb_tx_eq_sgmii25 = {.ampl = 4U, .cm1 = 0U, .c0 = 60U, .cp1 = 3U};
static const hb_tx_eq_t hb_tx_eq_sgmii = {.ampl = 4U, .cm1 = 0U, .c0 = 63U, .cp1 = 0U};

/* What one MESA serdes mode needs from the SerDes (filled by hb_sd_mode_get) */
typedef struct {
    const char *name;     /* Mode name used in trace, same as the validation mode names */
    u32         rate;     /* Line rate in kHz (Mb/s * 1000) */
    u32         bit_mode; /* SERMODEA/DESMODEA: 1=10-bit, 3=20-bit, 4=32-bit */
    BOOL        fx100;    /* Disable the RX phase detector and enable the FX100 sampler */
    BOOL        xfi;      /* XFI uses the 32-bit parallel lane interface */
    BOOL        div2;     /* Wants the SD ref-clk /2 divider on a 100 MHz reference */
    BOOL        tx_inv;   /* Invert the TX data (port conf serdes.tx_invert) */
    BOOL        rx_inv;   /* Invert the RX data (port conf serdes.rx_invert) */
    hb_tx_eq_t  eq;       /* TX driver settings (preset, see hb_sd_tx_eq_get), not 100FX */
} hb_sd_mode_t;

/* PLL divider settings (filled by hb_sd_div_calc). Each field is written
 * as is into the register field named in the comment. */
typedef struct {
    u32 tx_refdiv;      /* TXPLL_DIVIDER_2.TXPLL_REFDIV:   reference divider */
    u32 tx_fbdiv;       /* TXPLL_DIVIDER_1.TXPLL_FBDIV:    feedback divider */
    u32 tx_postdiv_ena; /* LANEA_DATAPATH_0.TXPOSTDIVENA:  serializer post divider on */
    u32 tx_postdiv;     /* LANEA_DATAPATH_0.TXPOSTDIVA:    0..3 = /2, /4, /8, /16 */
    u32 rx_range;       /* RXA_CDR_DIVIDERS_0.RXPLL_RANGEA: VCO = rate/2 * 2^range */
    u32 rx_refdiv;      /* RXA_CDR_DIVIDERS_0.RXPLL_REFDIVA */
    u32 rx_fbdiv;       /* RXA_CDR_DIVIDERS_0.RXPLL_FBDIVA */
} hb_sd_div_t;

/* SerDes index (0/1) -> SICR_SERDES register target */
static u32 hb_sd_tgt(u32 sd) { return (sd == 0U ? VTSS_TO_SICR_SERDES_0 : VTSS_TO_SICR_SERDES_1); }

/* Map an API port to its SerDes. Returns VTSS_RC_ERROR when the port has no
 * SerDes in its current interface mode, which callers use to skip SerDes
 * handling (power save, SyncE, timestamp delays, bulk configuration).
 * Note that the answer depends on port.conf[].if_type: chip port 1 has a
 * SerDes in QSGMII mode but not in SGMII mode. */
vtss_rc vtss_fa_port2sd(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *sd_indx, u32 *sd_type)
{
    u32 p = VTSS_CHIP_PORT(port_no);

    *sd_indx = 0U;
    *sd_type = FA_SERDES_TYPE_UNKNOWN;

    if (p > 7U) {
        return VTSS_RC_ERROR; /* No SerDes on this port */
    }

    switch (vtss_state->port.conf[port_no].if_type) {
    case VTSS_PORT_INTERFACE_QSGMII:
    case VTSS_PORT_INTERFACE_QXGMII:
    case VTSS_PORT_INTERFACE_DXGMII_10G:
    case VTSS_PORT_INTERFACE_DXGMII_5G:  break;
    default:
        if ((p % 4U) != 0U) {
            return VTSS_RC_ERROR;
        }
        break;
    }

    *sd_indx = p / 4U;
    *sd_type = FA_SERDES_TYPE_10G;
    return VTSS_RC_OK;
}

/* SerDes index of a port, 0 when the port has no SerDes */
u32 vtss_fa_port2sd_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 sd_indx = 0U, sd_type;
    (void)vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type);
    return sd_indx;
}

/* Index into port.sd28_mode[] and port.ctle_done for a port.
 * Ports without a SerDes get their own slot (HB_SD_LANE_NONE), so they never
 * share the cached mode of SerDes 0. If they shared it, configuring e.g. an
 * RGMII port would make the port code believe SerDes 0 changed mode. */
u32 vtss_fa_sd_lane_indx(vtss_state_t *vtss_state, vtss_port_no_t port_no)
{
    u32 sd_indx, sd_type;

    if (vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type) != VTSS_RC_OK) {
        return HB_SD_LANE_NONE;
    }
    return sd_indx;
}

/* No SD6G/SD10G28 macros on Hallberg. These must not be used for LAN932X;
 * the shared port code that calls them is compiled out for LAN932X. */
u32 vtss_to_sd6g_lane(vtss_state_t *vtss_state, u32 indx) { return 0; }

u32 vtss_to_sd10g_lane(vtss_state_t *vtss_state, u32 indx) { return 0; }

/* SerDes index -> SD_LANE wrapper target (used by SyncE and this file) */
u32 vtss_to_sd_lane(vtss_state_t *vtss_state, u32 indx)
{
    switch (indx) {
    case 0:  return VTSS_TO_SD_LANE_0;
    case 1:  return VTSS_TO_SD_LANE_1;
    default: VTSS_E("illegal serdes lane index %u", indx); return 0;
    }
}

/* MESA serdes mode -> line rate, parallel width and special handling.
 * Rates and widths are ffl_sd10g22.tcl's mode table. Note the USXGMII
 * family: the lane always runs 10.3125 Gb/s for 'H', 'U' and 'R'; the port
 * speed is selected in the USXGMII extender (PORT_CONF:USXGMII_CFG), not here.
 * 'F' (DXGMII_5G) has no validation reference; it is set up as a 5.15625 Gb/s
 * lane like USXGMII_5G. */
static vtss_rc hb_sd_mode_get(vtss_serdes_mode_t mode, vtss_port_speed_t speed, hb_sd_mode_t *m)
{
    m->fx100 = FALSE;
    m->xfi = FALSE;
    m->div2 = FALSE;
    m->eq = (hb_tx_eq_t){0U, 0U, 0U, 0U};

    switch (mode) {
    case VTSS_SERDES_MODE_SGMII:
    case VTSS_SERDES_MODE_1000BaseX:
        m->name = "SGMII";
        m->rate = 1250000U;
        m->bit_mode = 1U;
        m->eq = hb_tx_eq_sgmii;
        break;
    case VTSS_SERDES_MODE_2G5:
        m->name = "SGMII2G5";
        m->rate = 3125000U;
        m->bit_mode = 1U;
        m->eq = hb_tx_eq_sgmii25;
        break;
    case VTSS_SERDES_MODE_100FX:
        m->name = "FX100";
        m->rate = 1250000U;
        m->bit_mode = 1U;
        m->fx100 = TRUE;
        break;
    case VTSS_SERDES_MODE_QSGMII:
        m->name = "QSGMII";
        m->rate = 5000000U;
        m->bit_mode = 3U;
        m->eq = hb_tx_eq_qsgmii;
        break;
    case VTSS_SERDES_MODE_SFI:
    case VTSS_SERDES_MODE_SFI_DAC:
    case VTSS_SERDES_MODE_SFI_SR:
    case VTSS_SERDES_MODE_SFI_ZR:
    case VTSS_SERDES_MODE_SFI_BP:
    case VTSS_SERDES_MODE_SFI_B2B:
    case VTSS_SERDES_MODE_SFI_KR:
    case VTSS_SERDES_MODE_SFI_PR_NONE:
        /* SFI is XFI; the port speed selects 5G or 10G */
        m->xfi = TRUE;
        m->bit_mode = 4U;
        m->eq = hb_tx_eq_dac;
        if (speed == VTSS_SPEED_5G) {
            m->name = "XFI5G";
            m->rate = 5156250U;
            m->div2 = TRUE;
        } else {
            m->name = "XFI10G";
            m->rate = 10312500U;
        }
        break;
    case VTSS_SERDES_MODE_USXGMII:    /* 'H' 1x10G */
    case VTSS_SERDES_MODE_DXGMII_10G: /* 'U' 2x5G  */
    case VTSS_SERDES_MODE_QXGMII:     /* 'R' 4x2G5 */
        m->name = "USXGMII10G";
        m->rate = 10312500U;
        m->bit_mode = 4U;
        m->eq = hb_tx_eq_usx10;
        break;
    case VTSS_SERDES_MODE_DXGMII_5G: /* 'F' 2x2G5 */
        m->name = "USXGMII5G";
        m->rate = 5156250U;
        m->bit_mode = 4U;
        m->eq = hb_tx_eq_usx5;
        m->div2 = TRUE;
        break;
    default: VTSS_E("serdes mode %d not supported", mode); return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

/* TX/RX PLL dividers for a line rate from a reference clock (both in kHz).
 * Same search as ffl_sd10g22.tcl config_lane, in integer arithmetic (the TCL
 * and the Python port use floating point). The results were checked against
 * the Python port for every rate at 25, 50 and 100 MHz.
 *
 * Expected results (ref kHz, rate kHz -> tx refdiv/fbdiv/postdiv, rx range/refdiv/fbdiv):
 *    25000,  1250000 ->  1/ 50/on /2,  1/1/ 25    SGMII, 100FX
 *    25000,  5000000 ->  1/100/off,    0/1/100    QSGMII
 *    25000, 10312500 ->  4/825/off,    0/4/825    XFI10G, USXGMII
 *   100000, 10312500 -> 16/825/off,    0/7/361    XFI10G, USXGMII
 *    50000,  5156250 -> 16/825/off,    0/7/361    XFI5G (100 MHz ref with /2)
 * Returns VTSS_RC_ERROR only when no valid setting exists (never for the
 * rates above); the fields then hold the last values tried. */
static vtss_rc hb_sd_div_calc(u32 ref, u32 rate, hb_sd_div_t *d)
{
    vtss_rc rc = VTSS_RC_OK;
    u32     hsclk = rate / 2U, vco = hsclk, div, refdiv = 0U, fbdiv = 0U, r, c;
    u64     num, den, fb[2], dist, best_dist = 0U, best_num = 0U, vco_r;
    BOOL    found = FALSE;

    /* TX PLL VCO band is 1.25-5.15625 GHz. The serializer runs the VCO at half
     * the line rate; a post divider (/2,/4,/8,/16) lifts slow rates into band. */
    d->tx_postdiv_ena = 0U;
    d->tx_postdiv = 0U;
    for (div = 0U; div < 4U && vco < HB_TXPLL_VCO_MIN; div++) {
        vco = hsclk << (div + 1U);
        d->tx_postdiv_ena = 1U;
        d->tx_postdiv = div;
    }
    if (vco < HB_TXPLL_VCO_MIN) {
        VTSS_E("TX PLL: line rate %u kHz below post divider range", rate);
        rc = VTSS_RC_ERROR;
    }

    /* TX PLL: VCO = ref * fbdiv / refdiv. Take the smallest refdiv giving an
     * exact integer fbdiv >= 16 (the TX PLL has no fractional mode in use). */
    while (fbdiv < 16U && refdiv < 63U) {
        refdiv++;
        fbdiv = ((refdiv * vco) % ref == 0U) ? (refdiv * vco) / ref : 0U;
    }
    if (refdiv == 63U && fbdiv == 0U) {
        VTSS_E("TX PLL: no divider for ref clock %u kHz", ref);
        rc = VTSS_RC_ERROR;
    }
    d->tx_refdiv = refdiv;
    d->tx_fbdiv = fbdiv;

    /* RX PLL range: the CDR VCO runs at rate/2 * 2^range, so slow rates use a
     * higher range to stay in the VCO band (values confirmed by the vendor) */
    d->rx_range = (rate >= 2500000U ? 0U : rate >= 1250000U ? 1U : rate >= 625000U ? 2U : 3U);

    /* RX dividers: the ideal fbdiv = refdiv * rate / (2 * ref) is usually
     * not an integer, so try refdiv 1..7 with floor and ceil of it. A pair is
     * allowed when its VCO is within 1% of the datasheet band (the vendor
     * confirmed a small excursion is fine, and at 10.3125G from 100 MHz
     * recommended refdiv 7 / fbdiv 361 for faster CDR lock). Keep the pair
     * with the smallest data-rate error |num - fbdiv * den| / num; errors are
     * compared by cross-multiplication to stay in integers. */
    den = 2U * (u64)ref;
    d->rx_refdiv = 0U;
    d->rx_fbdiv = 0U;
    for (r = 1U; r <= HB_RXPLL_REFDIV_MAX; r++) {
        num = (u64)r * rate;
        fb[0] = num / den;
        fb[1] = fb[0] + ((num % den) != 0U ? 1U : 0U);
        for (c = 0U; c < 2U; c++) {
            if (fb[c] < 16U || fb[c] > 4095U) {
                continue;
            }
            /* VCO = ref * fbdiv / r * 2^range. Compare 2 * VCO * r against
             * 2 * r * [0.99 * 1250000, 1.01 * 5156250] to avoid division. */
            vco_r = 2U * (u64)ref * fb[c] * (1U << d->rx_range);
            if (vco_r < 2475000U * (u64)r || vco_r > 10415625U * (u64)r) {
                continue;
            }
            dist = (num > fb[c] * den) ? num - fb[c] * den : fb[c] * den - num;
            if (!found || dist * best_num < best_dist * num) {
                found = TRUE;
                best_dist = dist;
                best_num = num;
                d->rx_refdiv = r;
                d->rx_fbdiv = (u32)fb[c];
            }
        }
    }
    if (!found) {
        VTSS_E("RX PLL: no divider for %u kHz from ref clock %u kHz", rate, ref);
        rc = VTSS_RC_ERROR;
    }
    return rc;
}

/* Reference clock seen by the SerDes, in kHz: the strapped 25 or 100 MHz
 * (CHIP_TOP:HW_STAT.REFCLK_SEL), halved to 50 MHz by SD_REF_DIV2_ENA. The
 * divider only applies to the 100 MHz reference. ref100 returns the strap. */
static vtss_rc hb_sd_ref_get(vtss_state_t *vtss_state, BOOL *ref100, u32 *ref)
{
    u32 value = 0U;

    /* Defaults in case REG_RD returns early on an access error */
    *ref100 = FALSE;
    *ref = 25000U;
    REG_RD(VTSS_CHIP_TOP_HW_STAT, &value);
    *ref100 = (VTSS_X_CHIP_TOP_HW_STAT_REFCLK_SEL(value) != 0U);
    REG_RD(VTSS_CHIP_TOP_SD_REF_CLK_CFG, &value);
    *ref = (!*ref100                                                ? 25000U
            : VTSS_X_CHIP_TOP_SD_REF_CLK_CFG_SD_REF_DIV2_ENA(value) ? 50000U
                                                                    : 100000U);
    return VTSS_RC_OK;
}

/* Select the SD ref-clock /2 divider for a mode. XFI5G and USXGMII_5G
 * (div2) run from 50 MHz when the strap is 100 MHz, as in the validation
 * bring-up; all other modes use the reference undivided.
 * SD_REF_DIV2_ENA is common to both SerDes, so it is only changed while the
 * other SerDes is unused (other_busy: configured earlier in the same call).
 * Otherwise the current setting is kept and hb_sd_lane_cfg calculates the
 * dividers for it, so the lane still gets the right line rate. Look for the
 * "SD_REF_DIV2_ENA kept" trace when a 5G lane uses 100 MHz dividers. */
static vtss_rc hb_sd_ref_div2_set(vtss_state_t       *vtss_state,
                                  u32                 sd,
                                  const hb_sd_mode_t *m,
                                  BOOL                other_busy)
{
    BOOL ref100 = FALSE, ena;
    u32  ref = 0U;

    VTSS_RC(hb_sd_ref_get(vtss_state, &ref100, &ref));
    ena = (ref100 && m->div2);
    if (ena == (ref == 50000U)) {
        return VTSS_RC_OK;
    }
    if (other_busy ||
        vtss_state->port.sd28_mode[(sd + 1U) % HB_SD_CNT] != VTSS_SERDES_MODE_DISABLE) {
        VTSS_I("serdes %u: SD_REF_DIV2_ENA kept at %u, other serdes in use", sd, ena ? 0U : 1U);
        return VTSS_RC_OK;
    }
    REG_WRM(VTSS_CHIP_TOP_SD_REF_CLK_CFG, VTSS_F_CHIP_TOP_SD_REF_CLK_CFG_SD_REF_DIV2_ENA(ena),
            VTSS_M_CHIP_TOP_SD_REF_CLK_CFG_SD_REF_DIV2_ENA);
    return VTSS_RC_OK;
}

/* Wait for the TX and RX PLLs to report lock. A timeout is reported but not
 * treated as a failure, as in the validation bring-up:
 *  - TX PLL unlocked is an error (trace level error): only the reference
 *    clock and the TX dividers are involved, check those.
 *  - RX PLL unlocked is only info: the CDR needs a signal from the link
 *    partner, so it is expected to be unlocked with no cable or partner.
 *    The RX PLL keeps trying and locks when the signal arrives. */
static vtss_rc hb_sd_lock_chk(vtss_state_t *vtss_state, u32 sd)
{
    u32 tgt = hb_sd_tgt(sd), value = 0U, i;

    for (i = 0U; i < HB_SD_LOCK_POLLS; i++) {
        REG_RD(VTSS_SICR_SERDES_TXPLL_STATUS_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_TXPLL_STATUS_0_TXPLL_LOCK(value) != 0U) {
            break;
        }
        VTSS_MSLEEP(1);
    }
    if (i == HB_SD_LOCK_POLLS) {
        VTSS_E("serdes %u: TX PLL did not lock", sd);
    }

    for (i = 0U; i < HB_SD_LOCK_POLLS; i++) {
        REG_RD(VTSS_SICR_SERDES_RXA_FREQUENCY_DET_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_RXA_FREQUENCY_DET_0_RXPLL_LOCKA(value) != 0U) {
            break;
        }
        VTSS_MSLEEP(1);
    }
    if (i == HB_SD_LOCK_POLLS) {
        VTSS_I("serdes %u: RX PLL did not lock", sd);
    }
    return VTSS_RC_OK;
}

/* Board override of one tap: init_conf.serdes_tap_get (typically MEBA, which
 * knows the board layout) returns the tap code, or an error for no override. */
static void hb_sd_tap_override(vtss_state_t               *vtss_state,
                               vtss_port_no_t              port_no,
                               vtss_port_speed_t           speed,
                               vtss_port_serdes_tap_enum_t tap,
                               const char                 *name,
                               u32                        *code)
{
    u32 value = 0U;

    if (vtss_state->init_conf.serdes_tap_get(NULL, port_no, speed, tap, &value) != VTSS_RC_OK) {
        return;
    }
    if (value > HB_SD_TAP_MAX) {
        VTSS_E("port %u: board %s tap %u is out of range (max %u), ignored", port_no, name, value,
               HB_SD_TAP_MAX);
        return;
    }
    *code = value;
}

/* Refine the TX settings of a port (m->eq holds the preset of its mode): an XFI
 * port takes the preset of its media type, then the board can override each
 * tap. The override has no amplitude: the amplitude comes from the preset.
 * Pre/main/post map to c-1/c0/c+1 (on SD10G the callout main tap is the
 * amplitude, which Hallberg sets with its own field). */
static void hb_sd_tx_eq_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, hb_sd_mode_t *m)
{
    vtss_port_conf_t *conf = &vtss_state->port.conf[port_no];
    hb_tx_eq_t       *eq = &m->eq;
    BOOL              sr = (conf->serdes.media_type == VTSS_SD10G_MEDIA_SR ||
               conf->serdes.media_type == VTSS_SD10G_MEDIA_ZR);

    if (m->xfi && sr) {
        *eq = (conf->speed == VTSS_SPEED_5G) ? hb_tx_eq_sr5 : hb_tx_eq_sr10;
    }
    if (vtss_state->init_conf.serdes_tap_get != NULL) {
        hb_sd_tap_override(vtss_state, port_no, conf->speed, VTSS_SERDES_PRE_CURSOR, "pre",
                           &eq->cm1);
        hb_sd_tap_override(vtss_state, port_no, conf->speed, VTSS_SERDES_MAIN_CURSOR, "main",
                           &eq->c0);
        hb_sd_tap_override(vtss_state, port_no, conf->speed, VTSS_SERDES_POST_CURSOR, "post",
                           &eq->cp1);
    }
}
#define HB_SD_DONE_POLLS 10U /* TX FSM / RxCal done polls, 1 ms apart */

/* RXCAL_C_CTLE_FREQUENCY, the CTLE lookup band RxCal searches, per line rate
 * (appnote pin list p.214, sicr_rates.py ctle_freq): 0 below 2.5 Gb/s, 1 up to
 * 5.0, 2 up to 8.0 and 3 above. QSGMII (exactly 5.0) is 1, the value SiCr gave
 * at that band edge. */
static u32 hb_sd_ctle_freq(u32 rate)
{
    return (rate > 8000000U ? 3U : rate > 5000000U ? 2U : rate >= 2500000U ? 1U : 0U);
}

/* Write the TX amplitude and taps through the driver coefficient FSM, which
 * starts on a rising edge of UPDATE and reports on the latched DONEL */
static vtss_rc hb_sd_tx_fsm(vtss_state_t *vtss_state, u32 sd, const hb_tx_eq_t *eq)
{
    u32 tgt = hb_sd_tgt(sd), value = 0U, i;
    u32 coeff = (eq->cp1 << 12U) | (eq->c0 << 6U) | eq->cm1;

    REG_WRM(VTSS_SICR_SERDES_TXA_DRVR_FSM_0(tgt),
            VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_ENA(1) |
                VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_VALA(coeff) |
                VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_AMPLA(eq->ampl) |
                VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_UPDATEA(0),
            VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_ENA |
                VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_VALA |
                VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_AMPLA |
                VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_UPDATEA);
    REG_WRM(VTSS_SICR_SERDES_TXA_DRVR_FSM_0(tgt),
            VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_UPDATEA(1),
            VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_UPDATEA);
    for (i = 0U; i < HB_SD_DONE_POLLS; i++) {
        REG_RD(VTSS_SICR_SERDES_TXA_DRVR_FSM_RSP_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_TXA_DRVR_FSM_RSP_0_DRVR_COEFF_DONELA(value) != 0U) {
            break;
        }
        VTSS_MSLEEP(1);
    }
    if (i == HB_SD_DONE_POLLS) {
        VTSS_E("serdes %u: TX driver coefficient update did not complete", sd);
        return VTSS_RC_ERROR;
    }
    if (VTSS_X_SICR_SERDES_TXA_DRVR_FSM_RSP_0_DRVR_COEFF_RJCTA(value) != 0U) {
        VTSS_E("serdes %u: TX driver coefficients rejected", sd);
        return VTSS_RC_ERROR;
    }
    VTSS_D("serdes %u: TX ampl %u, c-1/c0/c+1 %u/%u/%u", sd, eq->ampl, eq->cm1, eq->c0, eq->cp1);
    return VTSS_RC_OK;
}

/* TX emphasis and RX equalization, every mode but 100FX.
 *
 * At 5G/10G XFI the reset values (TX driver without emphasis, CDR receive path,
 * RxCal held in reset) do not give a usable link over a DAC: the CDR locks,
 * but the 10G PCS gets no block lock. The settings follow the SiCr bring-up
 * in the validation framework (sicr_control.bring_up and sicr_init.rx_setup):
 *  - TX: the driver coefficient FSM with the amplitude and FFE taps of
 *    m->eq (hb_sd_mode_get, hb_sd_tx_eq_get). The DAC preset (maximum
 *    amplitude) gave an error free PRBS31 link over the bench DAC.
 *  - RX: the DFE and eye monitor paths powered up, and RxCal enabled and out
 *    of reset, so hb_sd_rx_cal() can tune CTLE and DFE once the CDR has locked.
 *    XFI receives from the DFE path, the other modes from the CDR path (the
 *    framework only selects the DFE path for its 10G presets).
 * Only the XFI DAC settings have been tested. */
static vtss_rc hb_sd_eq_cfg(vtss_state_t *vtss_state, u32 sd, const hb_sd_mode_t *m)
{
    u32 tgt = hb_sd_tgt(sd);
    u32 ctle_freq = hb_sd_ctle_freq(m->rate);

    if (m->fx100) {
        /* 100FX: put back the reset values */
        REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_SELECTA(0),
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_SELECTA);
        REG_WRM(VTSS_SICR_SERDES_LANEA_POWERDOWN_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_PDDFEA(1) |
                    VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_PDEMA(1),
                VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_PDDFEA |
                    VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_PDEMA);
        REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_CFG_0(tgt),
                VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_ENABLEA(0),
                VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_ENABLEA);
        REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_CFG_1(tgt),
                VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA(1),
                VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA);
        REG_WRM(VTSS_SICR_SERDES_TXA_DRVR_FSM_0(tgt),
                VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_ENA(0) |
                    VTSS_F_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_UPDATEA(0),
                VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_ENA |
                    VTSS_M_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_UPDATEA);
        return VTSS_RC_OK;
    }

    /* RX: DFE and eye monitor paths on; XFI receives from the DFE path, the other
     * modes from the CDR path */
    REG_WRM(VTSS_SICR_SERDES_LANEA_POWERDOWN_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_PDDFEA(0) |
                VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_PDEMA(0),
            VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_PDDFEA |
                VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_PDEMA);
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_SELECTA(m->xfi ? 1U : 0U),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_SELECTA);

    /* RxCal owns the CTLE, is enabled for the rate's CTLE band
     * (hb_sd_ctle_freq) and is taken out of reset (the reset value is 1, and a run
     * request is then ignored) */
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_CDRCTLEA(0) |
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_DFEEMCTLEA(0) |
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_RXCAL_C_HVAL_EXT_SELA(0),
            VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_CDRCTLEA |
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_DFEEMCTLEA |
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_RXCAL_C_HVAL_EXT_SELA);
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_CFG_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_ENABLEA(1) |
                VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_CTLE_FREQUENCYA(ctle_freq),
            VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_ENABLEA |
                VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_CTLE_FREQUENCYA);
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_CFG_1(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA(0),
            VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA);

    /* Vertical eye scan as the appnote recommends: upper half, H0 min 0 */
    REG_WRM(VTSS_SICR_SERDES_RXCAL_TRIM_RXCALA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_TRIM_RXCALA_3_RXCAL_C_EYE_HALFMODEA(1),
            VTSS_M_SICR_SERDES_RXCAL_TRIM_RXCALA_3_RXCAL_C_EYE_HALFMODEA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_TRIM_EYEA_0(tgt),
            VTSS_F_SICR_SERDES_RXCAL_TRIM_EYEA_0_RXCAL_C_EYE_H0_MINA(0),
            VTSS_M_SICR_SERDES_RXCAL_TRIM_EYEA_0_RXCAL_C_EYE_H0_MINA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_0(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_0_RXCAL_TC_BYP_CTRLA(0),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_0_RXCAL_TC_BYP_CTRLA);

    /* TX: taps and amplitude through the driver coefficient FSM */
    (void)hb_sd_tx_fsm(vtss_state, sd, &m->eq);
    return VTSS_RC_OK;
}

/* Run the RxCal sequence on an XFI SerDes once its CDR has locked: DC offset,
 * channel alignment, CTLE, DFE H1, H2-4, H5, full area eye FOM, DFE fine
 * tuning and eye re-centring (the appnote's first example sequence, as the
 * SiCr bring-up uses it). Returns VTSS_RC_INCOMPLETE when the CDR is not
 * locked yet, so the caller tries again later.
 * RXCAL_TS_ERRORS bit 3 is set on every 10G calibration over the bench DAC
 * while the result is good (SiCr open issue B8), so it is only traced. */
static vtss_rc hb_sd_rx_cal(vtss_state_t *vtss_state, u32 sd)
{
    u32 tgt = hb_sd_tgt(sd), value = 0U, i;

    REG_RD(VTSS_SICR_SERDES_RXA_FREQUENCY_DET_0(tgt), &value);
    if (VTSS_X_SICR_SERDES_RXA_FREQUENCY_DET_0_RXPLL_LOCKA(value) == 0U) {
        return VTSS_RC_INCOMPLETE;
    }

    /* Pulse the RxCal core reset, so the errors are from this run only */
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_CFG_1(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA(1),
            VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA);
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_CFG_1(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA(0),
            VTSS_M_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA);

    /* Pulse RESETDES to pre-align the DFE and EM dividers for the channel
     * alignment step (appnote 8.2.1) */
    REG_WRM(VTSS_SICR_SERDES_TOP_PD_RST_0(tgt), VTSS_F_SICR_SERDES_TOP_PD_RST_0_RESETDESA(1),
            VTSS_M_SICR_SERDES_TOP_PD_RST_0_RESETDESA);
    REG_WRM(VTSS_SICR_SERDES_TOP_PD_RST_0(tgt), VTSS_F_SICR_SERDES_TOP_PD_RST_0_RESETDESA(0),
            VTSS_M_SICR_SERDES_TOP_PD_RST_0_RESETDESA);

    /* Run the sequence once: TI_RUN rising edge, then back to 0 */
    REG_WR(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_1(tgt), 0xBD876521U);
    REG_WR(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_2(tgt), 0x00000004U);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA(0),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA(1),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA(0),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA);

    /* A full sequence takes a few ms on silicon */
    for (i = 0U; i < HB_SD_DONE_POLLS; i++) {
        VTSS_MSLEEP(1);
        REG_RD(VTSS_SICR_SERDES_RXCAL_MON_STSA_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_RXCAL_MON_STSA_0_RXCAL_TS_DONEA(value) != 0U) {
            break;
        }
    }
    if (i == HB_SD_DONE_POLLS) {
        VTSS_I("serdes %u: RxCal did not complete", sd);
        return VTSS_RC_INCOMPLETE;
    }
    VTSS_I("serdes %u: RxCal done, errors 0x%x", sd,
           VTSS_X_SICR_SERDES_RXCAL_MON_STSA_0_RXCAL_TS_ERRORSA(value));
    return VTSS_RC_OK;
}

/* Configure one SerDes for a mode. Register sequence and values follow
 * ffl_sd10g22.tcl config_lane (and sd10g_guc_fx100.tcl for FX100).
 * Every field written is listed below; all of them are plain read/write, so
 * the read-modify-writes (REG_WRM) cannot clear any status bits.
 *
 * Unlike the validation bring-up, which only runs once after reset, this
 * also writes the fields d_init leaves at their reset value (LANE_40BIT=1,
 * the FX100 lock override and sampler off), and starts by putting the
 * deserializer in reset and powering down the TX PLL. That makes a mode
 * change (e.g. SFI -> SGMII) end in the same state as configuring the new
 * mode straight after reset. */
static vtss_rc hb_sd_lane_cfg(vtss_state_t       *vtss_state,
                              u32                 sd,
                              const hb_sd_mode_t *m,
                              BOOL                other_busy)
{
    u32         tgt = hb_sd_tgt(sd), lane_tgt = VTSS_TO_SD_LANE(sd), ref = 0U;
    BOOL        ref100 = FALSE;
    hb_sd_div_t d = {0};

    VTSS_RC(hb_sd_ref_div2_set(vtss_state, sd, m, other_busy));
    VTSS_RC(hb_sd_ref_get(vtss_state, &ref100, &ref));
    VTSS_RC(hb_sd_div_calc(ref, m->rate, &d));

    VTSS_D("serdes %u: %s, ref %u kHz, tx refdiv %u fbdiv %u postdiv %u/%u, rx range %u refdiv %u "
           "fbdiv %u",
           sd, m->name, ref, d.tx_refdiv, d.tx_fbdiv, d.tx_postdiv_ena, d.tx_postdiv, d.rx_range,
           d.rx_refdiv, d.rx_fbdiv);

    /* 1. Back to the reset state (deserializer in reset, TX PLL powered
     *    down) so a reconfiguration starts like the first configuration does.
     *    The link is down from here until step 6. */
    REG_WRM(VTSS_SICR_SERDES_TOP_PD_RST_0(tgt), VTSS_F_SICR_SERDES_TOP_PD_RST_0_RESETDESA(1),
            VTSS_M_SICR_SERDES_TOP_PD_RST_0_RESETDESA);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt), VTSS_F_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD(1),
            VTSS_M_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD);

    /* 1b. Reference clock: the CML input (REFCMLINP/N_R) for both the TX PLL
     *     (TXREFCLK_SEL=2) and the RX CDR (RXPLL_REFCLK_SELA=1), as d_init
     *     does on silicon (cml_clk_en=1, ffl_sd10g.py config_lane) and as the
     *     SiCr route_clks() default. Written while the TX PLL is powered down
     *     (appnote 4.1 steps 2-3). */
    REG_WRM(VTSS_SICR_SERDES_TXPLL_REFCLK_CTRL_0(tgt),
            VTSS_F_SICR_SERDES_TXPLL_REFCLK_CTRL_0_REFCMLINEN_R(1) |
                VTSS_F_SICR_SERDES_TXPLL_REFCLK_CTRL_0_REFCMLOUTEN_L(1),
            VTSS_M_SICR_SERDES_TXPLL_REFCLK_CTRL_0_REFCMLINEN_R |
                VTSS_M_SICR_SERDES_TXPLL_REFCLK_CTRL_0_REFCMLOUTEN_L);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt),
            VTSS_F_SICR_SERDES_TXPLL_CONTROL_0_TXREFCLK_SEL(2),
            VTSS_M_SICR_SERDES_TXPLL_CONTROL_0_TXREFCLK_SEL);

    /* 2. Parallel interface to the PCS: 32-bit in XFI modes, 40-bit
     *    otherwise. A wrong width gives a locked SerDes with no PCS sync.
     *    Also release the SerDes wrapper reset (SERDES_RST, 1 after chip
     *    reset), as d_init release_all_serdes_rst does. */
    REG_WRM(VTSS_SD_LANE_TARGET_SICR_SD_CFG(lane_tgt),
            VTSS_F_SD_LANE_TARGET_SICR_SD_CFG_LANE_40BIT(m->xfi ? 0 : 1) |
                VTSS_F_SD_LANE_TARGET_SICR_SD_CFG_SERDES_RST(0),
            VTSS_M_SD_LANE_TARGET_SICR_SD_CFG_LANE_40BIT |
                VTSS_M_SD_LANE_TARGET_SICR_SD_CFG_SERDES_RST);

    /* 3. TX PLL: dividers and serializer post divider, then power up */
    REG_WRM(VTSS_SICR_SERDES_TXPLL_DIVIDER_1(tgt),
            VTSS_F_SICR_SERDES_TXPLL_DIVIDER_1_TXPLL_FBDIV(d.tx_fbdiv),
            VTSS_M_SICR_SERDES_TXPLL_DIVIDER_1_TXPLL_FBDIV);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_DIVIDER_2(tgt),
            VTSS_F_SICR_SERDES_TXPLL_DIVIDER_2_TXPLL_REFDIV(d.tx_refdiv),
            VTSS_M_SICR_SERDES_TXPLL_DIVIDER_2_TXPLL_REFDIV);
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TXPOSTDIVA(d.tx_postdiv) |
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TXPOSTDIVENA(d.tx_postdiv_ena),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TXPOSTDIVA |
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TXPOSTDIVENA);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt), VTSS_F_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD(0),
            VTSS_M_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD);

    /* 4. TX datapath: serializer width and polarity, TX driver on, TX
     *    parallel clock on */
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_SERMODEA(m->bit_mode) |
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TXDATA_INVERTEDA(m->tx_inv),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_SERMODEA |
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TXDATA_INVERTEDA);
    REG_WRM(VTSS_SICR_SERDES_LANEA_TXPWR_CTRL_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_TXPWR_CTRL_0_TXPDA(0) |
                VTSS_F_SICR_SERDES_LANEA_TXPWR_CTRL_0_TXPCLK_ENA(1),
            VTSS_M_SICR_SERDES_LANEA_TXPWR_CTRL_0_TXPDA |
                VTSS_M_SICR_SERDES_LANEA_TXPWR_CTRL_0_TXPCLK_ENA);

    /* 5. RX PLL (CDR): reference from the TX PLL CML input
     *    (RXPLL_REFCLK_SELA=1, TXPLL_FREF_TO_CORE, see step 1b), dividers */
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RXPLL_REFCLK_SELA(1),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RXPLL_REFCLK_SELA);
    REG_WRM(VTSS_SICR_SERDES_RXA_CDR_DIVIDERS_0(tgt),
            VTSS_F_SICR_SERDES_RXA_CDR_DIVIDERS_0_RXPLL_FBDIVA(d.rx_fbdiv) |
                VTSS_F_SICR_SERDES_RXA_CDR_DIVIDERS_0_RXPLL_REFDIVA(d.rx_refdiv) |
                VTSS_F_SICR_SERDES_RXA_CDR_DIVIDERS_0_RXPLL_RANGEA(d.rx_range),
            VTSS_M_SICR_SERDES_RXA_CDR_DIVIDERS_0_RXPLL_FBDIVA |
                VTSS_M_SICR_SERDES_RXA_CDR_DIVIDERS_0_RXPLL_REFDIVA |
                VTSS_M_SICR_SERDES_RXA_CDR_DIVIDERS_0_RXPLL_RANGEA);
    /* FX100 (100 Mb/s oversampled at 1.25 Gb/s): override the CDR lock,
     * which disables the phase detector. Cleared again for all other modes.
     * The FX100 data is then recovered by the SD_LANE sampler (step 8). */
    REG_WRM(VTSS_SICR_SERDES_RXA_FREQUENCY_DET_0(tgt),
            VTSS_F_SICR_SERDES_RXA_FREQUENCY_DET_0_LOCK_OVERRIDEA(m->fx100 ? 2 : 0),
            VTSS_M_SICR_SERDES_RXA_FREQUENCY_DET_0_LOCK_OVERRIDEA);
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_LOCK_OVERRIDEA(m->fx100 ? 1 : 0),
            VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_LOCK_OVERRIDEA);

    /* 6. RX datapath: deserializer width and polarity, RX termination on with
     *    trim 4, peak detector on, RX bias and channel powered up, and finally
     *    the deserializer out of reset. The link can come up from here. */
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_DESMODEA(m->bit_mode) |
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_INVERTEDA(m->rx_inv),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_DESMODEA |
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_INVERTEDA);
    REG_WRM(VTSS_SICR_SERDES_LANEA_TRIM_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_TRIM_0_RXTENA(1) | VTSS_F_SICR_SERDES_LANEA_TRIM_0_RXRTRIMA(4),
            VTSS_M_SICR_SERDES_LANEA_TRIM_0_RXTENA | VTSS_M_SICR_SERDES_LANEA_TRIM_0_RXRTRIMA);
    REG_WRM(VTSS_SICR_SERDES_LANEA_POWERDOWN_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_RXPKDETENA(1) |
                VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_RXBIAS_PDA(0) |
                VTSS_F_SICR_SERDES_LANEA_POWERDOWN_0_RXCH_PDA(0),
            VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_RXPKDETENA |
                VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_RXBIAS_PDA |
                VTSS_M_SICR_SERDES_LANEA_POWERDOWN_0_RXCH_PDA);
    REG_WRM(VTSS_SICR_SERDES_TOP_PD_RST_0(tgt), VTSS_F_SICR_SERDES_TOP_PD_RST_0_RESETDESA(0),
            VTSS_M_SICR_SERDES_TOP_PD_RST_0_RESETDESA);

    /* 6b. TX emphasis and the RX equalizer setup (see hb_sd_eq_cfg) */
    VTSS_RC(hb_sd_eq_cfg(vtss_state, sd, m));

    /* 7. PLL lock check (trace only, never fails the configuration) */
    VTSS_RC(hb_sd_lock_chk(vtss_state, sd));

    /* 8. FX100 sampler in SD_LANE (sd10g_guc_fx100.tcl ena): on for FX100,
     *    off for all other modes. FX_RX_CLK_CYCLE_LEN is kept at its default. */
    REG_WRM(VTSS_SD_LANE_TARGET_MISC(lane_tgt),
            VTSS_F_SD_LANE_TARGET_MISC_SD_125_RST_DIS(m->fx100) |
                VTSS_F_SD_LANE_TARGET_MISC_RX_ENA(m->fx100) |
                VTSS_F_SD_LANE_TARGET_MISC_MUX_ENA(m->fx100) |
                VTSS_F_SD_LANE_TARGET_MISC_FX_RX_CLK_CYCLE_LEN(HB_FX_RX_CLK_LEN),
            VTSS_M_SD_LANE_TARGET_MISC_SD_125_RST_DIS | VTSS_M_SD_LANE_TARGET_MISC_RX_ENA |
                VTSS_M_SD_LANE_TARGET_MISC_MUX_ENA |
                VTSS_M_SD_LANE_TARGET_MISC_FX_RX_CLK_CYCLE_LEN);
    return VTSS_RC_OK;
}

/* Configure the SerDes of every port in bulk_port_mask (each SerDes once),
 * or of port_no when the mask is empty. Called from fa_serdes_set() in
 * vtss_fa_port.c, which caches the mode in port.sd28_mode[] afterwards.
 *  - DISABLE/NONE are ignored: the SerDes is left as it is (power down is
 *    handled by fa_sd_power_save, which powers the TX driver down).
 *  - Ports without a SerDes in their current mode are skipped silently.
 *  - In QSGMII/QXGMII/DXGMII several ports share a SerDes; "done" makes sure
 *    it is only configured once per call. */
vtss_rc vtss_fa_sd_cfg(vtss_state_t *vtss_state, vtss_port_no_t port_no, vtss_serdes_mode_t mode)
{
    u64          mask = vtss_state->port.bulk_port_mask;
    u32          sd_indx, sd_type, done = 0U;
    hb_sd_mode_t m;

    if (mode == VTSS_SERDES_MODE_DISABLE || mode == VTSS_SERDES_MODE_NONE) {
        return VTSS_RC_OK;
    }
    if (mask == 0U) {
        mask = VTSS_BIT64(port_no);
    }

    for (vtss_port_no_t p = VTSS_PORT_NO_START; p < vtss_state->port_count; p++) {
        if ((VTSS_BIT64(p) & mask) == 0U ||
            vtss_fa_port2sd(vtss_state, p, &sd_indx, &sd_type) != VTSS_RC_OK ||
            (done & VTSS_BIT(sd_indx)) != 0U) {
            continue;
        }
        VTSS_RC(hb_sd_mode_get(mode, vtss_state->port.conf[p].speed, &m));
        /* In the multi-channel modes the polarity is taken from the port that
         * configures the SerDes, so it must be the same on all of them */
        m.tx_inv = vtss_state->port.conf[p].serdes.tx_invert;
        m.rx_inv = vtss_state->port.conf[p].serdes.rx_invert;
        if (!m.fx100) { /* 100FX has no TX coefficient FSM setup (hb_sd_eq_cfg) */
            hb_sd_tx_eq_get(vtss_state, p, &m);
        }
        VTSS_I("serdes %u (chip port %u): %s, tx_inv %u, rx_inv %u", sd_indx, VTSS_CHIP_PORT(p),
               m.name, m.tx_inv, m.rx_inv);
        /* done != 0: the other SerDes was configured earlier in this call */
        VTSS_RC(hb_sd_lane_cfg(vtss_state, sd_indx, &m, done != 0U));
        done |= VTSS_BIT(sd_indx);
        /* The configuration resets the RX equalization, so XFI runs RxCal
         * again (see fa_serdes_ctle_adjust) */
        vtss_state->port.ctle_done &= ~VTSS_BIT64(vtss_fa_sd_lane_indx(vtss_state, p));
        vtss_state->port.link[p] = FALSE;
    }
    return VTSS_RC_OK;
}

/* One-time SerDes setup at API init (fa_port_init). The SerDes themselves
 * stay in their reset state until a port using them is configured. */
vtss_rc vtss_fa_serdes_init(vtss_state_t *vtss_state)
{
    /* Default FX100 bit filter (sd10g_guc_fx100.tcl config), every SerDes.
     * Written unconditionally, like d_init does; it only has an effect when
     * the SD_LANE FX100 sampler is enabled. Expected value 0x631fe1c6. */
    for (u32 sd = 0U; sd < HB_SD_CNT; sd++) {
        REG_WR(VTSS_SD_LANE_TARGET_FILTER_CFG(VTSS_TO_SD_LANE(sd), 0),
               VTSS_F_SD_LANE_TARGET_FILTER_CFG_FILTER_PATTERN(0x1C6) |
                   VTSS_F_SD_LANE_TARGET_FILTER_CFG_FILTER_MASK(0x1FE) |
                   VTSS_F_SD_LANE_TARGET_FILTER_CFG_FILTER_ENA(1) |
                   VTSS_F_SD_LANE_TARGET_FILTER_CFG_FILTER_INV_ENA(1) |
                   VTSS_F_SD_LANE_TARGET_FILTER_CFG_FILTER_BIT_IDX_INV(6));
    }
    return VTSS_RC_OK;
}

/* TX_DATA_SELECTA / TXCMOSREF_SEL codes used by the loopbacks */
#define HB_SD_TXDATA_CORE     0U /* TX data from the core interface */
#define HB_SD_TXDATA_PRBS     1U /* TX data from the PRBS generator */
#define HB_SD_TXDATA_LPBKFIFO 5U /* TX data from the RX->TX loopback FIFO */
#define HB_SD_TXREF_CORE      2U /* TXREFCLK_SEL: CML reference input (see hb_sd_lane_cfg) */
#define HB_SD_TXREF_RXCLK     0U /* TXREFCLK_SEL with TXCMOSREF_SEL = RXCLK_TO_COREA */
#define HB_SD_TXCMOS_DEFAULT  0U /* TXCMOSREF_SEL reset value: core reference clock */
#define HB_SD_TXCMOS_RXCLK    3U /* TXCMOSREF_SEL: recovered RX clock (RXCLK_TO_COREA) */

#define HB_SD_TXPLL_RXCLK_REFDIV 4U /* Keeps the phase detector well below the 322 MHz RX clock */
#define HB_SD_RXPLL_REF_CORE     1U /* RXPLL_REFCLK_SELA: TX PLL reference (see hb_sd_lane_cfg) */
#define HB_SD_RXPLL_REF_OWN      0U /* RXPLL_REFCLK_SELA: RXPLL_REFCLKA, not the TX PLL reference */

/* TX PLL dividers for the CML reference (the bring-up values) or for the
 * recovered RX clock. That clock is the line rate divided by the parallel
 * width, so VCO / reference = width / 2 (times the post divider). The
 * dividers for the CML reference would not lock to it. */
static vtss_rc hb_sd_txpll_div_get(vtss_state_t        *vtss_state,
                                   const vtss_port_no_t port_no,
                                   BOOL                 rxclk,
                                   u32                 *refdiv,
                                   u32                 *fbdiv)
{
    hb_sd_mode_t m;
    hb_sd_div_t  d = {0};
    BOOL         ref100 = FALSE;
    u32          ref = 0U, width;

    VTSS_RC(hb_sd_mode_get(vtss_state->port.sd28_mode[vtss_fa_sd_lane_indx(vtss_state, port_no)],
                           vtss_state->port.conf[port_no].speed, &m));
    VTSS_RC(hb_sd_ref_get(vtss_state, &ref100, &ref));
    VTSS_RC(hb_sd_div_calc(ref, m.rate, &d));
    *refdiv = d.tx_refdiv;
    *fbdiv = d.tx_fbdiv;
    if (rxclk) {
        width = (m.bit_mode == 1U) ? 10U : ((m.bit_mode == 3U) ? 20U : 32U);
        *refdiv = HB_SD_TXPLL_RXCLK_REFDIV;
        *fbdiv = (HB_SD_TXPLL_RXCLK_REFDIV * width / 2U)
                 << (d.tx_postdiv_ena != 0U ? d.tx_postdiv + 1U : 0U);
    }
    return VTSS_RC_OK;
}

/* Switch the TX PLL reference and its dividers. As in the appnote (4.1 steps
 * 2-3) the select is only changed with the TX PLL powered down; then wait for
 * lock again. */
static vtss_rc hb_sd_txref_set(vtss_state_t        *vtss_state,
                               const vtss_port_no_t port_no,
                               u32                  sd,
                               BOOL                 rxclk)
{
    u32 tgt = hb_sd_tgt(sd), refdiv = 0U, fbdiv = 0U;
    u32 refclk_sel = rxclk ? HB_SD_TXREF_RXCLK : HB_SD_TXREF_CORE;
    u32 cmos_sel = rxclk ? HB_SD_TXCMOS_RXCLK : HB_SD_TXCMOS_DEFAULT;

    VTSS_RC(hb_sd_txpll_div_get(vtss_state, port_no, rxclk, &refdiv, &fbdiv));
    REG_WRM(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt), VTSS_F_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD(1),
            VTSS_M_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD);
    /* The CDR takes the TX PLL reference as its own (RXPLL_REFCLK_SELA=1).
     * With the recovered clock as TX reference that is a loop, and the TX PLL
     * does not lock, so the CDR gets its own reference meanwhile. */
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RXPLL_REFCLK_SELA(rxclk ? HB_SD_RXPLL_REF_OWN
                                                                        : HB_SD_RXPLL_REF_CORE),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RXPLL_REFCLK_SELA);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_DIVIDER_1(tgt),
            VTSS_F_SICR_SERDES_TXPLL_DIVIDER_1_TXPLL_FBDIV(fbdiv),
            VTSS_M_SICR_SERDES_TXPLL_DIVIDER_1_TXPLL_FBDIV);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_DIVIDER_2(tgt),
            VTSS_F_SICR_SERDES_TXPLL_DIVIDER_2_TXPLL_REFDIV(refdiv),
            VTSS_M_SICR_SERDES_TXPLL_DIVIDER_2_TXPLL_REFDIV);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt),
            VTSS_F_SICR_SERDES_TXPLL_CONTROL_0_TXREFCLK_SEL(refclk_sel),
            VTSS_M_SICR_SERDES_TXPLL_CONTROL_0_TXREFCLK_SEL);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_REFCLK_CTRL_0(tgt),
            VTSS_F_SICR_SERDES_TXPLL_REFCLK_CTRL_0_TXCMOSREF_SEL(cmos_sel),
            VTSS_M_SICR_SERDES_TXPLL_REFCLK_CTRL_0_TXCMOSREF_SEL);
    REG_WRM(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt), VTSS_F_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD(0),
            VTSS_M_SICR_SERDES_TXPLL_CONTROL_0_TXPLL_PD);
    return hb_sd_lock_chk(vtss_state, sd);
}

/* Power the TX driver of a SerDes down or up (LANEA_TXPWR_CTRL_0.TXPDA). The TX
 * is only released when the lane is configured, which is when its TX PLL is up and
 * locked. Before that the lane is still powered down, and the lane configuration
 * releases the TX once the lane is programmed. Releasing it earlier starts the
 * serializer with the wrong settings. */
vtss_rc hb_sd_tx_power_down(vtss_state_t *vtss_state, u32 sd, BOOL power_down)
{
    u32 pll = 0U;

    if (!power_down) {
        REG_RD(VTSS_SICR_SERDES_TXPLL_STATUS_0(hb_sd_tgt(sd)), &pll);
        if (VTSS_X_SICR_SERDES_TXPLL_STATUS_0_TXPLL_LOCK(pll) == 0U) {
            return VTSS_RC_OK;
        }
    }
    REG_WRM(VTSS_SICR_SERDES_LANEA_TXPWR_CTRL_0(hb_sd_tgt(sd)),
            VTSS_F_SICR_SERDES_LANEA_TXPWR_CTRL_0_TXPDA(power_down ? 1U : 0U),
            VTSS_M_SICR_SERDES_LANEA_TXPWR_CTRL_0_TXPDA);
    return VTSS_RC_OK;
}

/* Signal detect of a SerDes lane: TRUE when the receiver sees a signal on the line
 * (RXA_SIGNAL_DETECT_0.LOSA is 0). The CDR (RXPLL_LOCKA) and the PCS block lock can stay
 * up after the link partner stopped sending, so the link must also follow this bit. */
vtss_rc hb_sd_signal_get(vtss_state_t *vtss_state, u32 sd, BOOL *signal)
{
    u32 value = 0U;

    REG_RD(VTSS_SICR_SERDES_RXA_SIGNAL_DETECT_0(hb_sd_tgt(sd)), &value);
    *signal = (VTSS_X_SICR_SERDES_RXA_SIGNAL_DETECT_0_LOSA(value) == 0U);
    return VTSS_RC_OK;
}

/* SerDes loopback (vtss_cil_port_test_conf_set).
 *  - NEAR_END / EQUIPMENT: serial loopback inside the PMA.
 *  - FAR_END  / FACILITY:  parallel loopback. The TX PLL is clocked from the
 *    recovered RX clock (line rate / parallel width) with its own dividers,
 *    and the RX CDR gets RXPLL_REFCLKA as reference meanwhile, otherwise the
 *    CDR and the TX PLL would take the reference from each other and the TX
 *    PLL does not lock.
 *  - DISABLED: all loopbacks off, and the TX PLL reference and dividers back
 *    to the CML input if the far-end loopback had changed them.
 * All the loopbacks are cleared first, so the modes never stack. Polarity and
 * the PCS signal detect (port conf sd_enable) are left as configured. */
vtss_rc hb_port_loopback_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    vtss_port_lb_t lb = vtss_state->port.test_conf[port_no].loopback;
    u32            sd, sd_type, tgt, test2 = 0U, datapath = 0U, pll = 0U;
    BOOL           parallel;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);

    /* Test for FAR_END enabled */
    REG_RD(VTSS_SICR_SERDES_LANEA_TEST2_0(tgt), &test2);
    parallel = (VTSS_X_SICR_SERDES_LANEA_TEST2_0_LPBKFIFO_ENABLEA(test2) != 0U);
    /* The reference is also checked: a far-end that failed half way has
     * switched it without enabling the FIFO */
    REG_RD(VTSS_SICR_SERDES_TXPLL_CONTROL_0(tgt), &pll);
    parallel =
        parallel || (VTSS_X_SICR_SERDES_TXPLL_CONTROL_0_TXREFCLK_SEL(pll) != HB_SD_TXREF_CORE);

    /* 1. Everything off. TX data goes back to the core only when it was the
     *    loopback FIFO, so a PRBS source selected elsewhere is kept. */
    REG_WRM(VTSS_SICR_SERDES_LANEA_TEST2_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_CDRA(0) |
                VTSS_F_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_DFEEMA(0) |
                VTSS_F_SICR_SERDES_LANEA_TEST2_0_NLPBK_ENA(0) |
                VTSS_F_SICR_SERDES_LANEA_TEST2_0_LPBKFIFO_ENABLEA(0),
            VTSS_M_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_CDRA |
                VTSS_M_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_DFEEMA |
                VTSS_M_SICR_SERDES_LANEA_TEST2_0_NLPBK_ENA |
                VTSS_M_SICR_SERDES_LANEA_TEST2_0_LPBKFIFO_ENABLEA);
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt), &datapath);
    if (VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(datapath) == HB_SD_TXDATA_LPBKFIFO) {
        REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(HB_SD_TXDATA_CORE),
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA);
    }
    if (parallel) {
        /* The loopback FIFO is held in reset again (RESET_FIFOA is set at bring-up) */
        REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RESET_FIFOA(1),
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RESET_FIFOA);
        VTSS_RC(hb_sd_txref_set(vtss_state, port_no, sd, FALSE));
    }

    /* 2. The requested loopback */
    switch (lb) {
    case VTSS_PORT_LB_NEAR_END:
    case VTSS_PORT_LB_EQUIPMENT:
        REG_WRM(VTSS_SICR_SERDES_LANEA_TEST2_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_CDRA(1) |
                    VTSS_F_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_DFEEMA(1),
                VTSS_M_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_CDRA |
                    VTSS_M_SICR_SERDES_LANEA_TEST2_0_HSLPBKEN_DFEEMA);
        break;
    case VTSS_PORT_LB_FAR_END:
    case VTSS_PORT_LB_FACILITY:
        if (hb_sd_txref_set(vtss_state, port_no, sd, TRUE) != VTSS_RC_OK) {
            (void)hb_sd_txref_set(vtss_state, port_no, sd, FALSE); /* Back to the CML reference */
            return VTSS_RC_ERROR;
        }
        REG_WRM(VTSS_SICR_SERDES_LANEA_TEST2_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_TEST2_0_LPBKFIFO_ENABLEA(1),
                VTSS_M_SICR_SERDES_LANEA_TEST2_0_LPBKFIFO_ENABLEA);
        REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(HB_SD_TXDATA_LPBKFIFO) |
                    VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RESET_FIFOA(0),
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA |
                    VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RESET_FIFOA);
        break;
    case VTSS_PORT_LB_DISABLED: break; /* Already off */
    default:                    VTSS_E("serdes %u: illegal loopback %d", sd, lb); return VTSS_RC_ERROR;
    }
    vtss_state->port.link[port_no] = FALSE;
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_SERDES_PRBS_TEST)
/* SerDes PRBS test (vtss_cil_port_serdes_prbs_*), following the validation
 * framework (sicr_test_modes.tx_pattern, prbs_check, prbs_insert_error).
 *
 *  - Generator: TXPRBSMODE selects the pattern and TX_DATA_SELECT = 1 sends it
 *    instead of the core data. Disabling gives the TX back to the core.
 *  - Checker: RXPRBSMODE is set to the same pattern, as the appnote requires
 *    for a loopback. It counts on the path RXDATA_SELECT picks (CDR, DFE or
 *    eye monitor), which is left as configured.
 *  - Counters: the error and sample counters count while READ_ERROR is 0 and
 *    can be read live. READ_ERROR 1 -> 0 clears them and 0 -> 1 freezes them (errors
 *    meanwhile are lost), so a read does not use it. The count is linear.
 *  - Error injection: INSERT_PRBS_ERROR is dual-edge, every toggle sends one
 *    error.
 *  */
#define HB_SD_SERMODE_WIDE 4U /* SERMODE/DESMODE >= 4: 32 and 40 bit lanes */

static vtss_rc hb_prbs_code(vtss_port_serdes_prbs_pattern_t pattern, BOOL wide, u32 *code)
{
    switch (pattern) {
    case VTSS_PORT_SERDES_PATTERN_PRBS7:  *code = 0U; return VTSS_RC_OK;
    case VTSS_PORT_SERDES_PATTERN_PRBS31: *code = 4U; return VTSS_RC_OK;
    case VTSS_PORT_SERDES_PATTERN_PRBS15: *code = 2U; break;
    case VTSS_PORT_SERDES_PATTERN_PRBS23: *code = 3U; break;
    default:                              return VTSS_RC_ERROR;
    }
    if (!wide) {
        VTSS_E("PRBS15/23 need a 32/40 bit lane (XFI/USXGMII)");
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

static vtss_port_serdes_prbs_pattern_t hb_prbs_pattern(u32 code)
{
    return (code == 2U   ? VTSS_PORT_SERDES_PATTERN_PRBS15
            : code == 3U ? VTSS_PORT_SERDES_PATTERN_PRBS23
            : code >= 4U ? VTSS_PORT_SERDES_PATTERN_PRBS31
                         : VTSS_PORT_SERDES_PATTERN_PRBS7);
}

/* Clear the error and sample counters */
static vtss_rc hb_prbs_clear(vtss_state_t *vtss_state, u32 tgt)
{
    u32 i;

    for (i = 0U; i < 3U; i++) { /* 0 -> 1 -> 0 */
        REG_WRM(VTSS_SICR_SERDES_LANEA_TEST3_0(tgt),
                VTSS_F_SICR_SERDES_LANEA_TEST3_0_READ_ERRORA(i == 1U ? 1U : 0U),
                VTSS_M_SICR_SERDES_LANEA_TEST3_0_READ_ERRORA);
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_conf_set(struct vtss_state_s                      *vtss_state,
                                           const vtss_port_no_t                      port_no,
                                           const vtss_port_serdes_prbs_conf_t *const conf)
{
    u32 sd, sd_type, tgt, datapath = 0U, code = 0U;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt), &datapath);
    /* The checker counts errors until the link partner sends PRBS too, so the first
     * status read after enable starts the count again (see status_get) */
    vtss_state->port.prbs_chk_restart[port_no] = conf->enable;

    if (!conf->enable) {
        /* The TX goes back to the core, unless something else owns it */
        if (VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(datapath) == HB_SD_TXDATA_PRBS) {
            REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
                    VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(HB_SD_TXDATA_CORE),
                    VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA);
        }
        return VTSS_RC_OK;
    }

    VTSS_RC(hb_prbs_code(conf->prbs_test_pattern,
                         VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_SERMODEA(datapath) >=
                             HB_SD_SERMODE_WIDE,
                         &code));
    REG_WRM(VTSS_SICR_SERDES_LANEA_TEST3_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_TEST3_0_TXPRBSMODEA(code) |
                VTSS_F_SICR_SERDES_LANEA_TEST3_0_RXPRBSMODEA(code),
            VTSS_M_SICR_SERDES_LANEA_TEST3_0_TXPRBSMODEA |
                VTSS_M_SICR_SERDES_LANEA_TEST3_0_RXPRBSMODEA);
    VTSS_RC(hb_prbs_clear(vtss_state, tgt));
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(HB_SD_TXDATA_PRBS),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA);
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_status_get(struct vtss_state_s                  *vtss_state,
                                             const vtss_port_no_t                  port_no,
                                             vtss_port_serdes_prbs_status_t *const status)
{
    u32  sd, sd_type, tgt, datapath = 0U, test3 = 0U, cnt = 0U, lock = 0U, smp = 0U;
    BOOL restart = vtss_state->port.prbs_chk_restart[port_no];

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);

    /* The checker is enabled before the link partner may send PRBS and counts errors
     * meanwhile. At the first status read after enable, clear the counters and count
     * again, so the read shows the errors of a link that is up */
    vtss_state->port.prbs_chk_restart[port_no] = FALSE;
    if (restart) {
        VTSS_RC(hb_prbs_clear(vtss_state, tgt));
        VTSS_MSLEEP(1);
    }

    /* Read the counters live. READ_ERROR stays 0, as a 1 -> 0 clears them and they
     * do not count while it is 1. They count from enable, as on the other platforms. */
    REG_RD(VTSS_SICR_SERDES_LANEA_TEST4_0(tgt), &cnt);
    REG_RD(VTSS_SICR_SERDES_LANEA_TEST5_0(tgt), &smp);
    REG_RD(VTSS_SICR_SERDES_LANEA_TEST3_0(tgt), &test3);
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt), &datapath);
    REG_RD(VTSS_SICR_SERDES_RXA_FREQUENCY_DET_0(tgt), &lock);

    status->is_active =
        (VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(datapath) == HB_SD_TXDATA_PRBS);
    status->is_sync = FALSE;
    status->is_error = FALSE;
    if (status->is_active) {
        /* The checker has no sync or error flag. Error = an error is counted during a
         * short interval. Sync = the CDR is locked, the checker samples and there is no
         * error. A counter at its maximum is an error. */
        u32 cnt2 = 0U, smp2 = 0U;

        VTSS_MSLEEP(1);
        REG_RD(VTSS_SICR_SERDES_LANEA_TEST4_0(tgt), &cnt2);
        REG_RD(VTSS_SICR_SERDES_LANEA_TEST5_0(tgt), &smp2);
        status->is_error = (cnt2 != cnt || cnt2 == VTSS_M_SICR_SERDES_LANEA_TEST4_0_PRBSERR_COUNTA);
        status->is_sync = (!status->is_error && smp2 != smp &&
                           VTSS_X_SICR_SERDES_RXA_FREQUENCY_DET_0_RXPLL_LOCKA(lock) != 0U);
        cnt = cnt2;
    }
    /* The checker counts whatever is received while the PRBS is off, so report nothing */
    status->prbs_err_cnt =
        (status->is_active ? VTSS_X_SICR_SERDES_LANEA_TEST4_0_PRBSERR_COUNTA(cnt) : 0U);
    status->prbs_test_pattern =
        hb_prbs_pattern(VTSS_X_SICR_SERDES_LANEA_TEST3_0_RXPRBSMODEA(test3));
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_port_serdes_prbs_error_inject(struct vtss_state_s *vtss_state,
                                               const vtss_port_no_t port_no)
{
    u32 sd, sd_type, tgt, datapath = 0U;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt), &datapath);
    if (VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(datapath) != HB_SD_TXDATA_PRBS) {
        return VTSS_RC_ERROR; /* PRBS must be enabled */
    }
    /* Dual-edge: every toggle inserts one error */
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_INSERT_PRBS_ERRORA(
                VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_INSERT_PRBS_ERRORA(datapath) ^ 1U),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_INSERT_PRBS_ERRORA);
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_SERDES_PRBS_TEST */

/* SerDes eye, one row at a time (VTSS_SERDES_EYE_ROW). the EM (eye monitor)
 * sampler is moved in phase and in H0 (the slicer DC level) and the on-chip
 * data comparator counts mismatches against the main sampler at every point.
 * Only the EM path moves, so the live DFE data path is not disturbed.
 *
 * Every call is self-contained: it sweeps the row and puts the phase, H0 and the
 * control bits back, so nothing is kept in the API between rows. The eye centre
 * (RxCal area compute) is measured unless the caller passes one back
 * (serdes_prm[4] = 1, serdes_prm[5] = centre); the centre used is always
 * returned. A caller scanning a whole eye passes the centre of its first row
 * on, so all rows share one reference.
 *
 * A small example (error level of each point: 0 = no mismatches, 1..3 = more
 * mismatches, about a decade of BER each, 3 = most samples wrong):
 *   H0 (slicer DC level, vertical)
 *    ^   row   H0 offset      phase (horizontal), steps from the sampling point
 *    |                        -32 -24 -16  -8   0  +8 +16 +24 +31
 *    |   127     +63            3   3   3   3   3   3   3   3   3   above the eye:
 *    |   112     +48            3   3   3   2   1   2   3   3   3   the EM sampler
 *    |    96     +32            3   3   2   1   0   1   2   3   3   reads wrong
 *    |    80     +16            3   2   1   0   0   0   1   2   3   bits, the
 *    |    64       0  <- centre 3   2   1   0   0   0   1   2   3   comparator
 *    |    48     -16            3   2   1   0   0   0   1   2   3   counts errors
 *    |    32     -32            3   3   2   1   0   1   2   3   3
 *    |    16     -48            3   3   3   2   1   2   3   3   3
 *    |     0     -64            3   3   3   3   3   3   3   3   3
 *    +--------------------------------------------------------------> phase
 * The open eye is the 0 points. The levels come back in serdes_prm[6..9] and
 * the bits in serdes_prm[1..2] are 1 wherever the level is not 0.
 */
#define HB_EYE_ROWS      128U
#define HB_EYE_COLS      64U
#define HB_EYE_PH_BACK   32U   /* Phase steps from the sampling point to the first column */
#define HB_EYE_SMPL_CNT  4095U /* DATACMP sample count (12 bit field, 10 samples per count) */
#define HB_EYE_LVL_WORDS 4U    /* 64 columns of 2 bit error levels */
#define HB_EYE_LVL1_MAX  40U   /* Level 1: 1..40 mismatches, BER below about 1e-3 */
#define HB_EYE_LVL2_MAX  4095U /* Level 2: up to 4095, BER below about 1e-1, level 3 above */
#define HB_EYE_POLLS     1000U /* Done polls, about 1 us apart */
#define HB_EYE_FOM_POLLS 50U   /* Area compute done polls, 1 ms apart */
#define HB_EYE_FOM_SEQ   0x3dU /* RxCal: force full area (D), then single eye FOM (3) */
#define HB_EYE_H0_MAX    63

static i32 hb_sm_to_dec(u32 sm)
{
    i32 mag = (i32)(sm & 0x3FU);
    return ((sm & 0x40U) != 0U) ? -mag : mag;
}

/* As dec_to_sign_mag() in the validation code: 0 becomes the negative zero */
static u32 hb_dec_to_sm(i32 dec) { return (dec > 0) ? (u32)dec : (u32)(-dec) + 0x40U; }

/* Register values for the pulses of the eye sweep. They are read once per
 * sweep, so that every pulse is a single write and not a read-modify-write. */
typedef struct {
    u32 tgt;
    u32 step0, step1; /* RXA_DESCAL_ENABLES_0 with PHSTEP_I_RUN_EM = 0 / 1 */
    u32 cmp0, cmp1;   /* RXA_EM_CFG_0 with RXCAL_I_RUN_DATACMP = 0 / 1 */
} hb_eye_ctx_t;

/* One phase step of the EM sampler in the direction set by hb_eye_phase_dir() */
static vtss_rc hb_eye_phase_step(vtss_state_t *vtss_state, const hb_eye_ctx_t *c)
{
    u32 tgt = c->tgt, value = 0U, i;

    REG_WR(VTSS_SICR_SERDES_RXA_DESCAL_ENABLES_0(tgt), c->step0);
    REG_WR(VTSS_SICR_SERDES_RXA_DESCAL_ENABLES_0(tgt), c->step1);
    for (i = 0U; i < HB_EYE_POLLS; i++) {
        REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_STS_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_RXA_DESCAL_STS_0_PHSTEP_O_DONE_EMA(value) != 0U) {
            return VTSS_RC_OK;
        }
        VTSS_NSLEEP(1000);
    }
    VTSS_E("EM phase step did not complete");
    return VTSS_RC_ERROR;
}

/* Error level of one point: 0 = no mismatch, 1..3 = about a decade of BER each */
static u32 hb_eye_grade(u32 errors)
{
    if (errors == 0U) {
        return 0U;
    }
    return errors <= HB_EYE_LVL1_MAX ? 1U : (errors <= HB_EYE_LVL2_MAX ? 2U : 3U);
}

static vtss_rc hb_eye_phase_dir(vtss_state_t *vtss_state, u32 tgt, BOOL up)
{
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_PHSTEP_C_DIRECT_EMA(up ? 1U : 0U),
            VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_PHSTEP_C_DIRECT_EMA);
    return VTSS_RC_OK;
}

/* One data comparison at the current phase and H0: number of mismatches */
static vtss_rc hb_eye_compare(vtss_state_t *vtss_state, const hb_eye_ctx_t *c, u32 *errors)
{
    u32 tgt = c->tgt, value = 0U, i;

    REG_WR(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt), c->cmp0);
    REG_WR(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt), c->cmp1);
    for (i = 0U; i < HB_EYE_POLLS; i++) {
        REG_RD(VTSS_SICR_SERDES_RXA_EM_STS_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_RXA_EM_STS_0_RXCAL_S_DATACMP_DONEA(value) != 0U) {
            *errors = VTSS_X_SICR_SERDES_RXA_EM_STS_0_RXCAL_S_DATACMP_VALUEA(value);
            return VTSS_RC_OK;
        }
        VTSS_NSLEEP(1000);
    }
    VTSS_E("EM data comparison did not complete");
    return VTSS_RC_ERROR;
}

/* Measure the eye (RxCal area compute, no re-centring) and return the
 * vertical centre code. The sampler must be under RxCal control. */
static vtss_rc hb_eye_centre(vtss_state_t *vtss_state, u32 tgt, u32 *vcenter)
{
    u32 value = 0U, i;

    REG_WR(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_1(tgt), HB_EYE_FOM_SEQ);
    REG_WR(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_2(tgt), 0U);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA(0),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA(1),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_RXCAL_CTRLA_3(tgt),
            VTSS_F_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA(0),
            VTSS_M_SICR_SERDES_RXCAL_RXCAL_CTRLA_3_RXCAL_TI_RUNA);
    for (i = 0U; i < HB_EYE_FOM_POLLS; i++) {
        VTSS_MSLEEP(1); /* also lets a stale done flag from an earlier run drop */
        REG_RD(VTSS_SICR_SERDES_RXCAL_MON_STSA_0(tgt), &value);
        if (VTSS_X_SICR_SERDES_RXCAL_MON_STSA_0_RXCAL_TS_DONEA(value) != 0U) {
            REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_RSLT_0(tgt), &value);
            *vcenter = VTSS_X_SICR_SERDES_RXA_DESCAL_RSLT_0_RXCAL_S_EYE_VERTICAL_CENTERA(value);
            return VTSS_RC_OK;
        }
    }
    VTSS_E("Eye area compute did not complete");
    return VTSS_RC_ERROR;
}

/* Sweep the phase for one H0 level. The EM sampler is put under user control
 * with H0 = h0a/h0b (decimal codes) and everything is put back afterwards: the
 * phase, the H0 override values (raw0/raw1, written while the override is still
 * on, as the core keeps the override value) and the control bits. */
static vtss_rc hb_eye_sweep(vtss_state_t *vtss_state,
                            u32           tgt,
                            u32           raw0,
                            u32           raw1,
                            i32           h0a,
                            i32           h0b,
                            u64          *bits,
                            u32          *lvl)
{
    vtss_rc      rc = VTSS_RC_OK;
    i32          net = 0; /* Net phase steps taken, up is positive */
    u32          value = 0U, errors = 0U, i, n;
    BOOL         dir_up;
    hb_eye_ctx_t c = {0};

    c.tgt = tgt;
    REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_ENABLES_0(tgt), &value);
    c.step0 = value & ~VTSS_M_SICR_SERDES_RXA_DESCAL_ENABLES_0_PHSTEP_I_RUN_EMA;
    c.step1 = c.step0 | VTSS_F_SICR_SERDES_RXA_DESCAL_ENABLES_0_PHSTEP_I_RUN_EMA(1);
    REG_RD(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt), &value);
    c.cmp0 = value & ~VTSS_M_SICR_SERDES_RXA_EM_CFG_0_RXCAL_I_RUN_DATACMPA;
    c.cmp1 = c.cmp0 | VTSS_F_SICR_SERDES_RXA_EM_CFG_0_RXCAL_I_RUN_DATACMPA(1);

    REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt), &value);
    dir_up = (VTSS_X_SICR_SERDES_RXA_DESCAL_OVR_0_PHSTEP_C_DIRECT_EMA(value) != 0U);

    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_RUN_DATACMPA(1) |
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_H0EMA(1),
            VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_RUN_DATACMPA |
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_H0EMA);
    REG_WRM(VTSS_SICR_SERDES_RXA_CTLE_OFFSET_1(tgt),
            VTSS_F_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM0A(hb_dec_to_sm(h0a)) |
                VTSS_F_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM1A(hb_dec_to_sm(h0b)),
            VTSS_M_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM0A |
                VTSS_M_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM1A);

    /* Down to the first column, then up one step per column */
    rc = hb_eye_phase_dir(vtss_state, tgt, FALSE);
    for (i = 0U; rc == VTSS_RC_OK && i < HB_EYE_PH_BACK; i++) {
        net--;
        rc = hb_eye_phase_step(vtss_state, &c);
    }
    if (rc == VTSS_RC_OK) {
        rc = hb_eye_phase_dir(vtss_state, tgt, TRUE);
    }
    for (i = 0U; rc == VTSS_RC_OK && i < HB_EYE_COLS; i++) {
        rc = hb_eye_compare(vtss_state, &c, &errors);
        if (rc == VTSS_RC_OK && errors != 0U) {
            *bits |= (u64)1U << (HB_EYE_COLS - 1U - i);
            lvl[i / 16U] |= hb_eye_grade(errors) << (2U * (i % 16U));
        }
        if (rc == VTSS_RC_OK && (i + 1U) < HB_EYE_COLS) {
            net++;
            rc = hb_eye_phase_step(vtss_state, &c);
        }
    }

    /* Back to the sampling phase, also after a failure */
    if (net != 0) {
        vtss_rc rr = hb_eye_phase_dir(vtss_state, tgt, net < 0);
        for (n = (u32)(net < 0 ? -net : net); rr == VTSS_RC_OK && n > 0U; n--) {
            rr = hb_eye_phase_step(vtss_state, &c);
        }
        rc = (rc == VTSS_RC_OK) ? rr : rc;
    }
    REG_WRM(VTSS_SICR_SERDES_RXA_CTLE_OFFSET_1(tgt),
            VTSS_F_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM0A(raw0) |
                VTSS_F_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM1A(raw1),
            VTSS_M_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM0A |
                VTSS_M_SICR_SERDES_RXA_CTLE_OFFSET_1_H0EM1A);
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_RUN_DATACMPA(0) |
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_H0EMA(0) |
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_PHSTEP_C_DIRECT_EMA(dir_up ? 1U : 0U),
            VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_RUN_DATACMPA |
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_H0EMA |
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_PHSTEP_C_DIRECT_EMA);
    REG_WRM(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt),
            VTSS_F_SICR_SERDES_RXA_EM_CFG_0_RXCAL_I_RUN_DATACMPA(0),
            VTSS_M_SICR_SERDES_RXA_EM_CFG_0_RXCAL_I_RUN_DATACMPA);
    return rc;
}

/* State changed by hb_eye_begin() and put back by hb_eye_end() */
typedef struct {
    u32 smpl;     /* RXCAL_C_DATACMP_SMPLCNT */
    u32 dfe_only; /* RXCAL_I_EM_DFE_ONLY */
} hb_eye_save_t;

/* The CDR must be locked and the EM path and RxCal powered and enabled. Only
 * the EM path then moves (EM_DFE_ONLY = 0), and the comparator uses the sample
 * count above. hb_eye_end() puts both back. */
static vtss_rc hb_eye_begin(vtss_state_t *vtss_state, u32 sd, hb_eye_save_t *sv)
{
    u32 tgt = hb_sd_tgt(sd), value = 0U;

    REG_RD(VTSS_SICR_SERDES_LANEA_POWERDOWN_0(tgt), &value);
    if (VTSS_X_SICR_SERDES_LANEA_POWERDOWN_0_PDEMA(value) != 0U) {
        VTSS_I("serdes %u: eye needs the EM path (XFI), it is powered down", sd);
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SICR_SERDES_RXA_FREQUENCY_DET_0(tgt), &value);
    if (VTSS_X_SICR_SERDES_RXA_FREQUENCY_DET_0_RXPLL_LOCKA(value) == 0U) {
        VTSS_I("serdes %u: eye needs a locked CDR", sd);
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_CFG_0(tgt), &value);
    if (VTSS_X_SICR_SERDES_RXA_DESCAL_CFG_0_RXCAL_C_ENABLEA(value) == 0U) {
        VTSS_I("serdes %u: eye needs RxCal enabled", sd);
        return VTSS_RC_ERROR;
    }
    REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_CFG_1(tgt), &value);
    if (VTSS_X_SICR_SERDES_RXA_DESCAL_CFG_1_RXCAL_RESETA(value) != 0U) {
        VTSS_I("serdes %u: eye needs RxCal out of reset", sd);
        return VTSS_RC_ERROR;
    }

    REG_RD(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt), &value);
    sv->smpl = VTSS_X_SICR_SERDES_RXA_EM_CFG_0_RXCAL_C_DATACMP_SMPLCNTA(value);
    REG_RD(VTSS_SICR_SERDES_RXCAL_TRIM_RXCALA_4(tgt), &value);
    sv->dfe_only = VTSS_X_SICR_SERDES_RXCAL_TRIM_RXCALA_4_RXCAL_I_EM_DFE_ONLYA(value);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_TRIM_RXCALA_4(tgt),
            VTSS_F_SICR_SERDES_RXCAL_TRIM_RXCALA_4_RXCAL_I_EM_DFE_ONLYA(0),
            VTSS_M_SICR_SERDES_RXCAL_TRIM_RXCALA_4_RXCAL_I_EM_DFE_ONLYA);
    REG_WRM(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt),
            VTSS_F_SICR_SERDES_RXA_EM_CFG_0_RXCAL_C_DATACMP_SMPLCNTA(HB_EYE_SMPL_CNT),
            VTSS_M_SICR_SERDES_RXA_EM_CFG_0_RXCAL_C_DATACMP_SMPLCNTA);
    return VTSS_RC_OK;
}

static vtss_rc hb_eye_end(vtss_state_t *vtss_state, u32 tgt, const hb_eye_save_t *sv)
{
    REG_WRM(VTSS_SICR_SERDES_RXA_EM_CFG_0(tgt),
            VTSS_F_SICR_SERDES_RXA_EM_CFG_0_RXCAL_C_DATACMP_SMPLCNTA(sv->smpl),
            VTSS_M_SICR_SERDES_RXA_EM_CFG_0_RXCAL_C_DATACMP_SMPLCNTA);
    REG_WRM(VTSS_SICR_SERDES_RXCAL_TRIM_RXCALA_4(tgt),
            VTSS_F_SICR_SERDES_RXCAL_TRIM_RXCALA_4_RXCAL_I_EM_DFE_ONLYA(sv->dfe_only),
            VTSS_M_SICR_SERDES_RXCAL_TRIM_RXCALA_4_RXCAL_I_EM_DFE_ONLYA);
    return VTSS_RC_OK;
}

static vtss_rc hb_sd_eye_row(vtss_state_t *vtss_state,
                             u32           sd,
                             u32           row,
                             BOOL          have_centre,
                             i32          *centre_io,
                             u64          *bits,
                             u32          *lvl)
{
    u32           tgt = hb_sd_tgt(sd), value = 0U, vcenter = 0U, raw0, raw1;
    i32           centre, h0a, h0b;
    hb_eye_save_t sv;
    vtss_rc       rc;

    *bits = 0U;
    VTSS_MEMSET(lvl, 0, HB_EYE_LVL_WORDS * sizeof(u32));
    VTSS_RC(hb_eye_begin(vtss_state, sd, &sv));

    /* The centre is measured unless the caller passes one measured earlier */
    rc = VTSS_RC_OK;
    if (have_centre) {
        centre = *centre_io;
    } else {
        rc = hb_eye_centre(vtss_state, tgt, &vcenter);
        centre = (i32)vcenter - 63;
    }
    if (rc == VTSS_RC_OK) {
        REG_RD(VTSS_SICR_SERDES_HM_MONA_1(tgt), &value);
        raw0 = VTSS_X_SICR_SERDES_HM_MONA_1_HM_MON_H0EM0A(value);
        REG_RD(VTSS_SICR_SERDES_HM_MONA_2(tgt), &value);
        raw1 = VTSS_X_SICR_SERDES_HM_MONA_2_HM_MON_H0EM1A(value);
        *centre_io = centre;
        h0a = hb_sm_to_dec(raw0) + centre + ((i32)row - 64);
        h0b = hb_sm_to_dec(raw1) + centre + ((i32)row - 64);
        if (h0a > HB_EYE_H0_MAX || h0a < -HB_EYE_H0_MAX || h0b > HB_EYE_H0_MAX ||
            h0b < -HB_EYE_H0_MAX) {
            *bits = ~(u64)0U; /* Beyond the H0 range: closed */
            VTSS_MEMSET(lvl, 0xFF, HB_EYE_LVL_WORDS * sizeof(u32));
        } else {
            rc = hb_eye_sweep(vtss_state, tgt, raw0, raw1, h0a, h0b, bits, lvl);
        }
    }

    (void)hb_eye_end(vtss_state, tgt, &sv);
    return rc;
}

/* Eye height (H0 codes) and width (phase steps) from the RxCal area compute.
 * The height is limited to the +-63 H0 range, like the rows. */
static vtss_rc hb_sd_eye_height(vtss_state_t *vtss_state, u32 sd, u32 *height, u32 *width)
{
    u32           tgt = hb_sd_tgt(sd), vcenter = 0U, value = 0U;
    hb_eye_save_t sv;
    vtss_rc       rc;

    VTSS_RC(hb_eye_begin(vtss_state, sd, &sv));
    rc = hb_eye_centre(vtss_state, tgt, &vcenter);
    if (rc == VTSS_RC_OK) {
        REG_RD(VTSS_SICR_SERDES_RXA_DESCAL_RESULT_0(tgt), &value);
        *height = VTSS_X_SICR_SERDES_RXA_DESCAL_RESULT_0_RXCAL_S_EYE_HEIGHTA(value);
        *width = VTSS_X_SICR_SERDES_RXA_DESCAL_RESULT_0_RXCAL_S_EYE_WIDTHA(value);
    }
    (void)hb_eye_end(vtss_state, tgt, &sv);
    return rc;
}

/* One row of the eye, see above */
static vtss_rc hb_eye_row(vtss_state_t  *vtss_state,
                          vtss_port_no_t port_no,
                          u32            row,
                          BOOL           have_centre,
                          i32           *centre,
                          u64           *bits,
                          u32           *lvl)
{
    u32 sd, sd_type;

    *bits = 0U;
    VTSS_MEMSET(lvl, 0, HB_EYE_LVL_WORDS * sizeof(u32));
    if (row >= HB_EYE_ROWS || vtss_state->port.conf[port_no].if_type != VTSS_PORT_INTERFACE_SFI ||
        vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type) != VTSS_RC_OK) {
        return VTSS_RC_ERROR;
    }
    return hb_sd_eye_row(vtss_state, sd, row, have_centre, centre, bits, lvl);
}

/* Eye height (H0 codes) and width (phase steps), XFI ports with a locked CDR */
static vtss_rc hb_eye_height(vtss_state_t  *vtss_state,
                             vtss_port_no_t port_no,
                             u32           *height,
                             u32           *width)
{
    u32 sd, sd_type;

    if (vtss_state->port.conf[port_no].if_type != VTSS_PORT_INTERFACE_SFI ||
        vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type) != VTSS_RC_OK) {
        return VTSS_RC_ERROR;
    }
    return hb_sd_eye_height(vtss_state, sd, height, width);
}

/* The TX settings in use: tap_dly = c+1, tap_adv = c-1, ampl is the amplitude
 * code and c0 the main tap. Read from the TX driver coefficient FSM, which
 * hb_sd_eq_cfg enables in every mode but 100FX; zeros are returned when it is
 * off. */
static vtss_rc hb_txeq_get(vtss_state_t  *vtss_state,
                           vtss_port_no_t port_no,
                           u32           *tap_dly,
                           u32           *tap_adv,
                           u32           *ampl,
                           u32           *c0)
{
    u32 sd, sd_type, value = 0U, coeff;

    *tap_dly = 0U;
    *tap_adv = 0U;
    *ampl = 0U;
    *c0 = 0U;
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    REG_RD(VTSS_SICR_SERDES_TXA_DRVR_FSM_0(hb_sd_tgt(sd)), &value);
    if (VTSS_X_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_ENA(value) != 0U) {
        coeff = VTSS_X_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_VALA(value);
        *tap_adv = coeff & HB_SD_TAP_MAX;
        *tap_dly = (coeff >> 12U) & HB_SD_TAP_MAX;
        *c0 = (coeff >> 6U) & HB_SD_TAP_MAX;
        *ampl = VTSS_X_SICR_SERDES_TXA_DRVR_FSM_0_DRVR_COEFF_AMPLA(value);
    }
    return VTSS_RC_OK;
}

/* TX taps and amplitude. prm[0] = c+1, prm[1] = c-1, prm[3] = c0, and prm[2] =
 * amplitude, which is only taken when prm[9] (the number of values) is 4 or
 * more, otherwise the amplitude in use is kept. Runtime only: the next port
 * configuration writes the preset again. */
static vtss_rc hb_txeq_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, const u32 *prm)
{
    u32        sd, sd_type, dly = 0U, adv = 0U, ampl = 0U, c0 = 0U;
    hb_tx_eq_t eq;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    VTSS_RC(hb_txeq_get(vtss_state, port_no, &dly, &adv, &ampl, &c0));
    if (prm[9] >= 4U) {
        ampl = prm[2];
    }
    if (prm[0] > HB_SD_TAP_MAX || prm[1] > HB_SD_TAP_MAX || prm[3] > HB_SD_TAP_MAX ||
        ampl > HB_SD_AMPL_MAX) {
        VTSS_E("port %u: TX EQ out of range (taps max %u, amplitude max %u)", port_no,
               HB_SD_TAP_MAX, HB_SD_AMPL_MAX);
        return VTSS_RC_ERROR;
    }
    eq.ampl = ampl;
    eq.cp1 = prm[0];
    eq.cm1 = prm[1];
    eq.c0 = prm[3];
    return hb_sd_tx_fsm(vtss_state, sd, &eq);
}

/* TX and RX data inversion (0/1) */
static vtss_rc hb_pol_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *tx_inv, u32 *rx_inv)
{
    u32 sd, sd_type, datapath = 0U;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(hb_sd_tgt(sd)), &datapath);
    *tx_inv = VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_TXDATA_INVERTEDA(datapath);
    *rx_inv = VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_INVERTEDA(datapath);
    return VTSS_RC_OK;
}

/* TX and RX data inversion, taken as given (0/1). Runtime only: the next port
 * configuration writes the polarity of the port configuration again. */
static vtss_rc hb_pol_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 tx_inv, u32 rx_inv)
{
    u32 sd, sd_type;

    if (tx_inv > 1U || rx_inv > 1U) {
        return VTSS_RC_ERROR;
    }
    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    REG_WRM(VTSS_SICR_SERDES_LANEA_DATAPATH_0(hb_sd_tgt(sd)),
            VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_TXDATA_INVERTEDA(tx_inv) |
                VTSS_F_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_INVERTEDA(rx_inv),
            VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_TXDATA_INVERTEDA |
                VTSS_M_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_INVERTEDA);
    return VTSS_RC_OK;
}

/* The CTLE settings of the receive path in use (hard-macro monitor): the DFE/EM
 * path when it feeds the data (XFI), otherwise the CDR path.
 * prm[0..3] = cst1, cst2, rst1, rst2 (2 bits each) */
static vtss_rc hb_ctle_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *prm)
{
    u32 sd, sd_type, tgt, mon0 = 0U, mon3 = 0U, datapath = 0U;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt), &datapath);
    REG_RD(VTSS_SICR_SERDES_HM_MONA_0(tgt), &mon0);
    REG_RD(VTSS_SICR_SERDES_HM_MONA_3(tgt), &mon3);
    if (VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_SELECTA(datapath) != 0U) {
        prm[0] = VTSS_X_SICR_SERDES_HM_MONA_0_HM_MON_CST1_DFEEMA(mon0);
        prm[1] = VTSS_X_SICR_SERDES_HM_MONA_0_HM_MON_CST2_DFEEMA(mon0);
        prm[2] = VTSS_X_SICR_SERDES_HM_MONA_3_HM_MON_RST1_DFEEMA(mon3);
        prm[3] = VTSS_X_SICR_SERDES_HM_MONA_3_HM_MON_RST2_DFEEMA(mon3);
    } else {
        prm[0] = VTSS_X_SICR_SERDES_HM_MONA_0_HM_MON_CST1_CDRA(mon0);
        prm[1] = VTSS_X_SICR_SERDES_HM_MONA_0_HM_MON_CST2_CDRA(mon0);
        prm[2] = VTSS_X_SICR_SERDES_HM_MONA_3_HM_MON_RST1_CDRA(mon3);
        prm[3] = VTSS_X_SICR_SERDES_HM_MONA_3_HM_MON_RST2_CDRA(mon3);
    }
    return VTSS_RC_OK;
}

#define HB_SD_CTLE_AUTO 255U /* CTLE set: hand the CTLE back to RxCal and run it again */

/* CTLE of the receive path in use (see hb_ctle_get): prm[0..3] = cst1, cst2,
 * rst1, rst2 (0..3). The override keeps RxCal from changing them, until the port
 * is configured again or prm[0] is HB_SD_CTLE_AUTO: then the CTLE is handed back
 * to RxCal, which is run again (it tunes the DFE too). */
static vtss_rc hb_ctle_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, const u32 *prm)
{
    u32 sd, sd_type, tgt, datapath = 0U, i;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);
    if (prm[0] == HB_SD_CTLE_AUTO) {
        REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_CDRCTLEA(0) |
                    VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_DFEEMCTLEA(0),
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_CDRCTLEA |
                    VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_DFEEMCTLEA);
        return (hb_sd_rx_cal(vtss_state, sd) == VTSS_RC_OK) ? VTSS_RC_OK : VTSS_RC_ERROR;
    }
    for (i = 0U; i < 4U; i++) {
        if (prm[i] > 3U) {
            return VTSS_RC_ERROR;
        }
    }
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(tgt), &datapath);
    if (VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_RXDATA_SELECTA(datapath) != 0U) {
        REG_WRM(VTSS_SICR_SERDES_RXA_DFEEM_CTLE_0(tgt),
                VTSS_F_SICR_SERDES_RXA_DFEEM_CTLE_0_CST1_DFEEMA(prm[0]) |
                    VTSS_F_SICR_SERDES_RXA_DFEEM_CTLE_0_CST2_DFEEMA(prm[1]) |
                    VTSS_F_SICR_SERDES_RXA_DFEEM_CTLE_0_RST1_DFEEMA(prm[2]) |
                    VTSS_F_SICR_SERDES_RXA_DFEEM_CTLE_0_RST2_DFEEMA(prm[3]),
                VTSS_M_SICR_SERDES_RXA_DFEEM_CTLE_0_CST1_DFEEMA |
                    VTSS_M_SICR_SERDES_RXA_DFEEM_CTLE_0_CST2_DFEEMA |
                    VTSS_M_SICR_SERDES_RXA_DFEEM_CTLE_0_RST1_DFEEMA |
                    VTSS_M_SICR_SERDES_RXA_DFEEM_CTLE_0_RST2_DFEEMA);
        REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_DFEEMCTLEA(1),
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_DFEEMCTLEA);
    } else {
        REG_WRM(VTSS_SICR_SERDES_RXA_CDR_CTLE_0(tgt),
                VTSS_F_SICR_SERDES_RXA_CDR_CTLE_0_CST1_CDRA(prm[0]) |
                    VTSS_F_SICR_SERDES_RXA_CDR_CTLE_0_CST2_CDRA(prm[1]) |
                    VTSS_F_SICR_SERDES_RXA_CDR_CTLE_0_RST1_CDRA(prm[2]) |
                    VTSS_F_SICR_SERDES_RXA_CDR_CTLE_0_RST2_CDRA(prm[3]),
                VTSS_M_SICR_SERDES_RXA_CDR_CTLE_0_CST1_CDRA |
                    VTSS_M_SICR_SERDES_RXA_CDR_CTLE_0_CST2_CDRA |
                    VTSS_M_SICR_SERDES_RXA_CDR_CTLE_0_RST1_CDRA |
                    VTSS_M_SICR_SERDES_RXA_CDR_CTLE_0_RST2_CDRA);
        REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_CDRCTLEA(1),
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_SEL_CDRCTLEA);
    }
    return VTSS_RC_OK;
}

/* The DFE taps in use (hard-macro monitor), as 5 bit sign-magnitude values
 * (bit 4 = sign): prm[0..4] = h1..h5 */
static vtss_rc hb_dfe_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *prm)
{
    u32 sd, sd_type, mon = 0U;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    REG_RD(VTSS_SICR_SERDES_HM_MONA_2(hb_sd_tgt(sd)), &mon);
    prm[0] = VTSS_X_SICR_SERDES_HM_MONA_2_HM_MON_H1A(mon);
    prm[1] = VTSS_X_SICR_SERDES_HM_MONA_2_HM_MON_H2A(mon);
    prm[2] = VTSS_X_SICR_SERDES_HM_MONA_2_HM_MON_H3A(mon);
    prm[3] = VTSS_X_SICR_SERDES_HM_MONA_2_HM_MON_H4A(mon);
    prm[4] = VTSS_X_SICR_SERDES_HM_MONA_2_HM_MON_H5A(mon);
    return VTSS_RC_OK;
}

#define HB_SD_DFE_AUTO 255U /* DFE set: hand the taps back to RxCal and run it again */

/* DFE taps: prm[0..4] = h1..h5 as 5 bit sign-magnitude (0..31), the same values
 * as the get returns. They are applied by the external control of the H taps
 * (RXCAL_C_HVAL_EXT_SEL), which RxCal does not change, until the port is
 * configured again or prm[0] is HB_SD_DFE_AUTO: then the taps are handed back to
 * RxCal, which is run again (it tunes the CTLE too). prm[5] (dlev) is not used. */
static vtss_rc hb_dfe_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, const u32 *prm)
{
    u32 sd, sd_type, tgt, i;

    VTSS_RC(vtss_fa_port2sd(vtss_state, port_no, &sd, &sd_type));
    tgt = hb_sd_tgt(sd);
    if (prm[0] == HB_SD_DFE_AUTO) {
        REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
                VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_RXCAL_C_HVAL_EXT_SELA(0),
                VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_RXCAL_C_HVAL_EXT_SELA);
        return (hb_sd_rx_cal(vtss_state, sd) == VTSS_RC_OK) ? VTSS_RC_OK : VTSS_RC_ERROR;
    }
    for (i = 0U; i < 5U; i++) {
        if (prm[i] > 31U) {
            return VTSS_RC_ERROR;
        }
    }
    REG_WRM(VTSS_SICR_SERDES_RXA_DFEEM_TAPCTRL_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H1A(prm[0]) |
                VTSS_F_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H2A(prm[1]) |
                VTSS_F_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H3A(prm[2]) |
                VTSS_F_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H4A(prm[3]) |
                VTSS_F_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H5A(prm[4]),
            VTSS_M_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H1A |
                VTSS_M_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H2A |
                VTSS_M_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H3A |
                VTSS_M_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H4A |
                VTSS_M_SICR_SERDES_RXA_DFEEM_TAPCTRL_0_H5A);
    REG_WRM(VTSS_SICR_SERDES_RXA_DESCAL_OVR_0(tgt),
            VTSS_F_SICR_SERDES_RXA_DESCAL_OVR_0_RXCAL_C_HVAL_EXT_SELA(0x1FU),
            VTSS_M_SICR_SERDES_RXA_DESCAL_OVR_0_RXCAL_C_HVAL_EXT_SELA);
    return VTSS_RC_OK;
}

#else /* VTSS_OPT_FPGA: the FPGA uses its own transceivers (gtwizard), there are                   \
       * no SICR_SERDES/SD_LANE targets, and every port reports no SerDes */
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

vtss_rc hb_sd_tx_power_down(vtss_state_t *vtss_state, u32 sd, BOOL power_down)
{
    return VTSS_RC_OK;
}

vtss_rc hb_sd_signal_get(vtss_state_t *vtss_state, u32 sd, BOOL *signal)
{
    *signal = TRUE;
    return VTSS_RC_OK;
}

vtss_rc hb_port_loopback_set(vtss_state_t *vtss_state, const vtss_port_no_t port_no)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_eye_row(vtss_state_t  *vtss_state,
                          vtss_port_no_t port_no,
                          u32            row,
                          BOOL           have_centre,
                          i32           *centre,
                          u64           *bits,
                          u32           *lvl)
{
    *bits = 0U;
    return VTSS_RC_ERROR;
}

static vtss_rc hb_eye_height(vtss_state_t  *vtss_state,
                             vtss_port_no_t port_no,
                             u32           *height,
                             u32           *width)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_txeq_get(vtss_state_t  *vtss_state,
                           vtss_port_no_t port_no,
                           u32           *tap_dly,
                           u32           *tap_adv,
                           u32           *ampl,
                           u32           *c0)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_txeq_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, const u32 *prm)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_pol_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *tx_inv, u32 *rx_inv)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_pol_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 tx_inv, u32 rx_inv)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_ctle_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *prm)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_ctle_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, const u32 *prm)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_dfe_get(vtss_state_t *vtss_state, vtss_port_no_t port_no, u32 *prm)
{
    return VTSS_RC_ERROR;
}

static vtss_rc hb_dfe_set(vtss_state_t *vtss_state, vtss_port_no_t port_no, const u32 *prm)
{
    return VTSS_RC_ERROR;
}

#if defined(VTSS_FEATURE_SERDES_PRBS_TEST)
vtss_rc vtss_cil_port_serdes_prbs_conf_set(struct vtss_state_s                      *vtss_state,
                                           const vtss_port_no_t                      port_no,
                                           const vtss_port_serdes_prbs_conf_t *const conf)
{
    return VTSS_RC_ERROR;
}

vtss_rc vtss_cil_port_serdes_prbs_status_get(struct vtss_state_s                  *vtss_state,
                                             const vtss_port_no_t                  port_no,
                                             vtss_port_serdes_prbs_status_t *const status)
{
    return VTSS_RC_ERROR;
}

vtss_rc vtss_cil_port_serdes_prbs_error_inject(struct vtss_state_s *vtss_state,
                                               const vtss_port_no_t port_no)
{
    return VTSS_RC_ERROR;
}
#endif
#endif /* VTSS_OPT_FPGA */

/* Not supported on Hallberg: no KR, no CTLE tuning and no SerDes debug
 * commands yet, except the eye rows (VTSS_SERDES_EYE_ROW). These return OK without doing anything. */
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

#if defined(VTSS_OPT_FPGA)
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
#else
/* RX equalization of the SerDes of an XFI (5G/10G) port: runs RxCal, see
 * hb_sd_rx_cal(). The other modes have no RX equalization, and the read-only
 * request (ro) has no CTLE values to report on Hallberg. Returns
 * VTSS_RC_INCOMPLETE until the calibration has run, so the caller tries again. */
vtss_rc fa_serdes_ctle_adjust(vtss_state_t *vtss_state,
                              lmu_ss_t     *ss,
                              u32           port_no,
                              BOOL          ro,
                              u32          *vga,
                              u32          *eqr,
                              u32          *eqc)
{
    u32 sd_indx, sd_type, datapath = 0U;

    /* XFI is SFI at 5G or 10G (see hb_sd_mode_get) */
    if (ro || vtss_state->port.conf[port_no].if_type != VTSS_PORT_INTERFACE_SFI ||
        vtss_fa_port2sd(vtss_state, port_no, &sd_indx, &sd_type) != VTSS_RC_OK) {
        return VTSS_RC_OK;
    }

    /* Not while a loopback is on or the TX sends a PRBS,
     * the calibration would disturb the test data. */
    REG_RD(VTSS_SICR_SERDES_LANEA_DATAPATH_0(hb_sd_tgt(sd_indx)), &datapath);
    if (vtss_state->port.test_conf[port_no].loopback != VTSS_PORT_LB_DISABLED ||
        VTSS_X_SICR_SERDES_LANEA_DATAPATH_0_TX_DATA_SELECTA(datapath) == HB_SD_TXDATA_PRBS) {
        return VTSS_RC_INCOMPLETE;
    }
    return hb_sd_rx_cal(vtss_state, sd_indx);
}
#endif

vtss_rc fa_debug_serdes_set(vtss_state_t                         *vtss_state,
                            const vtss_port_no_t                  port_no,
                            const vtss_port_serdes_debug_t *const conf)

{
    if (conf->debug_type == VTSS_SERDES_TXEQ_PRM) {
        return hb_txeq_set(vtss_state, port_no, conf->serdes_prm);
    }
    if (conf->debug_type == VTSS_SERDES_POL_INV) {
        return hb_pol_set(vtss_state, port_no, conf->serdes_prm[0], conf->serdes_prm[1]);
    }
    if (conf->debug_type == VTSS_SERDES_CTLE_PRM) {
        return hb_ctle_set(vtss_state, port_no, conf->serdes_prm);
    }
    if (conf->debug_type == VTSS_SERDES_DFE_PRM) {
        return hb_dfe_set(vtss_state, port_no, conf->serdes_prm);
    }
    return VTSS_RC_OK;
}

vtss_rc fa_debug_serdes_get(vtss_state_t                   *vtss_state,
                            const vtss_port_no_t            port_no,
                            vtss_port_serdes_debug_t *const conf)
{
    if (conf->debug_type == VTSS_SERDES_EYE_ROW) {
        u64 bits = 0U;
        u32 lvl[4], i;
        i32 centre = (i32)conf->serdes_prm[5];
        VTSS_RC(hb_eye_row(vtss_state, port_no, conf->serdes_prm[0], conf->serdes_prm[4] != 0U,
                           &centre, &bits, lvl));
        for (i = 0U; i < 4U; i++) {
            conf->serdes_prm[6U + i] = lvl[i];
        }
        conf->serdes_prm[4] = 1U;
        conf->serdes_prm[5] = (u32)centre;
        conf->serdes_prm[1] = (u32)(bits & 0xFFFFFFFFU);
        conf->serdes_prm[2] = (u32)(bits >> 32U);
        conf->serdes_prm[3] = 128U;
    } else if (conf->debug_type == VTSS_SERDES_EYE_HEIGHT) {
        /* serdes_prm[0] = height (H0 codes), serdes_prm[1] = width (phase steps) */
        VTSS_RC(hb_eye_height(vtss_state, port_no, &conf->serdes_prm[0], &conf->serdes_prm[1]));
        conf->serdes_prm[9] = 2U; /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_TXEQ_PRM) {
        /* serdes_prm[0] = c+1, [1] = c-1, [2] = amplitude, [3] = c0 */
        VTSS_RC(hb_txeq_get(vtss_state, port_no, &conf->serdes_prm[0], &conf->serdes_prm[1],
                            &conf->serdes_prm[2], &conf->serdes_prm[3]));
        conf->serdes_prm[9] = 4U; /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_POL_INV) {
        /* serdes_prm[0] = tx_inv, serdes_prm[1] = rx_inv */
        VTSS_RC(hb_pol_get(vtss_state, port_no, &conf->serdes_prm[0], &conf->serdes_prm[1]));
        conf->serdes_prm[9] = 2U; /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_CTLE_PRM) {
        /* serdes_prm[0..3] = cst1, cst2, rst1, rst2 */
        VTSS_RC(hb_ctle_get(vtss_state, port_no, conf->serdes_prm));
        conf->serdes_prm[9] = 4U; /* Number of values returned */
    } else if (conf->debug_type == VTSS_SERDES_DFE_PRM) {
        /* serdes_prm[0..4] = h1..h5 */
        VTSS_RC(hb_dfe_get(vtss_state, port_no, conf->serdes_prm));
        conf->serdes_prm[9] = 5U; /* Number of values returned */
    }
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
