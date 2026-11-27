// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "microchip/ethernet/board/api.h"

#include "meba_aux.h"
#include "meba_common.h"
#if defined(MEBA_HAS_LAN80XX)
#include "lan80xx_ts.h"
#endif

mesa_rc meba_tod_phy_ts_clk_info(meba_inst_t           inst,
                                 mepa_port_no_t        port,
                                 mepa_ts_clock_freq_t *freq,
                                 mepa_ts_clock_src_t  *src,
                                 mepa_timeinterval_t  *pps_load_delay,
                                 mepa_timeinterval_t  *pps_save_delay)
{
    meba_board_state_t *board;
    board = INST2BOARD(inst);

    switch (board->type) {
    case BOARD_TYPE_LAGUNA_PCB8398:
        T_I(inst, "PCB8398 board with Indy phy");
        *freq = MEPA_TS_CLOCK_FREQ_25M;
        *src = MEPA_TS_CLOCK_SRC_EXT_1588_REF_CLOCK;
        break;
    case BOARD_TYPE_SPARX5_PCB135:
        T_I(inst, "PCB135 board with Indy phy");
        *freq = MEPA_TS_CLOCK_FREQ_250M;
        *src = MEPA_TS_CLOCK_SRC_EXT_1588_REF_CLOCK;
        break;
    case BOARD_TYPE_SPARX5_PCB8415:
        // EDSx plugin modules with LAN80xx: no external 1588 reference clock,
        // so use the PHY's internal 156.25 MHz SYSREFCLK.
        T_I(inst, "PCB8415 board with LAN80xx phy");
        *freq = MEPA_TS_CLOCK_FREQ_15625M;
        *src = MEPA_TS_CLOCK_SRC_INTERNAL;
        break;
    default: T_I(inst, "Board type not supported: %d", board->type);
    }

    /* default 1pps latency for the phy is 2 clock cycles (updated from ocelot) */
    *pps_load_delay = (((mesa_timeinterval_t)MESA_ONE_MIA << 16) * 3LL) / clk_mhz[*freq];
    *pps_save_delay = (((mesa_timeinterval_t)MESA_ONE_MIA << 16) * 2LL) / clk_mhz[*freq];

    return MESA_RC_OK;
}

static mesa_rc meba_tod_phy_ts_init_done(meba_inst_t inst, mepa_port_no_t port)
{
#if defined(MEBA_HAS_LAN80XX)
    meba_board_state_t     *board = INST2BOARD(inst);
    mepa_phy_info_t         phy_info = {};
    phy25g_pps_input_conf_t pin_conf = {};
    mesa_rc                 rc;

    if (board->type != BOARD_TYPE_SPARX5_PCB8415) {
        return MESA_RC_OK;
    }

    // Only LAN80xx. The part numbers must be listed explicitly, because e.g. the
    // Malibu VSC8256/8257/8258 (vtss driver) are also 0x82xx.
    if (meba_phy_info_get(inst, port, &phy_info) != MESA_RC_OK) {
        return MESA_RC_OK;
    }

    switch (phy_info.part_number) {
    case 0x8022:
    case 0x8023:
    case 0x8024:
    case 0x8042:
    case 0x8043:
    case 0x8044:
    case 0x8262:
    case 0x8263:
    case 0x8264:
    case 0x8267:
    case 0x8268: break;
    default:     return MESA_RC_OK;
    }

    // On the plugin modules, the 1PPS from PTP0 (GPIO 8, slot 1) or PTP3 (GPIO
    // 25, slot 2) goes to LSC0, which is used to load and save the PHY time on
    // the active edge of the 1PPS.
    pin_conf.clk_select = LAN80XX_PTP_ASYNC_NO_CLOCK;
    pin_conf.pin_inv_pol = LAN80XX_PTP_LSC_ACTIVE_HIGH;
    pin_conf.pin_sync_mode = LAN80XX_PTP_ACTION_ONE_SHOT_ON_ACTIVE_EDGE;
    pin_conf.lsc_select = LAN80XX_PTP_LSC_PIN_0;
    if ((rc = lan80xx_phy_ts_pps_input_confset(inst->phy_devices[port], port, &pin_conf)) !=
        MESA_RC_OK) {
        T_E(inst, "port %u: lan80xx_phy_ts_pps_input_confset() failed: %d", port, rc);
        return rc;
    }

    T_I(inst, "port %u: LSC0 configured as 1PPS input", port);
#endif
    return MESA_RC_OK;
}

static meba_api_tod_t public_functions = {
#define X(name) .name = name,
    MEBA_LIST_OF_API_TOD_CALLS
#undef X
        .meba_tod_phy_ts_init_done = meba_tod_phy_ts_init_done,
};

meba_api_tod_t *meba_tod_get() { return &public_functions; }
