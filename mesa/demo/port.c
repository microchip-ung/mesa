// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <ctype.h>
#include "microchip/ethernet/switch/api.h"
#include "microchip/ethernet/board/api.h"
#include "main.h"
#include "trace.h"
#include "cli.h"
#include "port.h"
// #include "sfp.h"

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

static mscc_appl_trace_module_t trace_module = {.name = "port"};

enum { TRACE_GROUP_DEFAULT, TRACE_GROUP_CNT };

static mscc_appl_trace_group_t trace_groups[TRACE_GROUP_CNT] = {
    // TRACE_GROUP_DEFAULT
    {.name = "default", .level = MESA_TRACE_LEVEL_ERROR},
};
meba_inst_t meba_global_inst;
#define LOOP_PORT_INVALID 0xFFFFFFFF
static uint32_t loop_port = LOOP_PORT_INVALID;

static meba_sfp_driver_t *sfp_drivers = NULL;
/* ================================================================= *
 *  Port control
 * ================================================================= */

static port_entry_t *port_table;
static mesa_bool_t   port_polling = 1;
static uint32_t      port_poll_cnt;
static mesa_bool_t   port_bulk_setup = TRUE;

const char *mesa_port_if2txt(mesa_port_interface_t if_type)
{
    switch (if_type) {
    case MESA_PORT_INTERFACE_NO_CONNECTION: return "N/C";
    case MESA_PORT_INTERFACE_LOOPBACK:      return "LOOPBACK";
    case MESA_PORT_INTERFACE_INTERNAL:      return "INTERNAL";
    case MESA_PORT_INTERFACE_MII:           return "MII";
    case MESA_PORT_INTERFACE_GMII:          return "GMII";
    case MESA_PORT_INTERFACE_RGMII:         return "RGMII";
    case MESA_PORT_INTERFACE_RGMII_ID:      return "RGMII_ID";
    case MESA_PORT_INTERFACE_RGMII_RXID:    return "RGMII_RXID";
    case MESA_PORT_INTERFACE_RGMII_TXID:    return "RGMII_TXID";
    case MESA_PORT_INTERFACE_TBI:           return "TBI";
    case MESA_PORT_INTERFACE_RTBI:          return "RTBI";
    case MESA_PORT_INTERFACE_SGMII:         return "SGMII";
    case MESA_PORT_INTERFACE_SGMII_2G5:     return "SGMII_2G5";
    case MESA_PORT_INTERFACE_SERDES:        return "SERDES";
    case MESA_PORT_INTERFACE_VAUI:          return "VAUI";
    case MESA_PORT_INTERFACE_100FX:         return "100FX";
    case MESA_PORT_INTERFACE_XAUI:          return "XAUI";
    case MESA_PORT_INTERFACE_RXAUI:         return "RXAUI";
    case MESA_PORT_INTERFACE_XGMII:         return "XGMII";
    case MESA_PORT_INTERFACE_SPI4:          return "SPI4";
    case MESA_PORT_INTERFACE_SGMII_CISCO:   return "SGMII_CISCO";
    case MESA_PORT_INTERFACE_QSGMII:        return "QSGMII";
    case MESA_PORT_INTERFACE_SFI:           return "SFI";
    case MESA_PORT_INTERFACE_USXGMII:       return "USXGMII";
    case MESA_PORT_INTERFACE_USGMII:        return "USGMII";
    case MESA_PORT_INTERFACE_QXGMII:        return "USX-QXGMII";
    case MESA_PORT_INTERFACE_DXGMII_5G:     return "DXGMII_5G";
    case MESA_PORT_INTERFACE_DXGMII_10G:    return "DXGMII_10G";
    case MESA_PORT_INTERFACE_CPU:           return "CPU";
    case MESA_PORT_INTERFACE_MASQUERADING:  return "MASQUERADING";
    case MESA_PORT_INTERFACE_RMII:          return "RMII";
    case MESA_PORT_INTERFACE_OA3P:          return "OA3P";
    case MESA_PORT_INTERFACE_INTERNAL_T1:   return "INTERNAL_T1";
    }
    return "?   ";
}

char *mesa_port_spd2txt(mesa_port_speed_t speed)
{
    switch (speed) {
    case MESA_SPEED_UNDEFINED: return "Undefined";
    case MESA_SPEED_10M:       return "10M";
    case MESA_SPEED_100M:      return "100M";
    case MESA_SPEED_1G:        return "1G";
    case MESA_SPEED_2500M:     return "2G5";
    case MESA_SPEED_5G:        return "5G";
    case MESA_SPEED_10G:       return "10G";
    case MESA_SPEED_12G:       return "12G";
    case MESA_SPEED_25G:       return "25G";
    case MESA_SPEED_AUTO:      return "Auto";
    }
    return "?   ";
}

const char *mesa_sfp_if2txt(meba_sfp_transreceiver_t sfp)
{
    switch (sfp) {
    case MEBA_SFP_TRANSRECEIVER_NONE:          return "None";
    case MEBA_SFP_TRANSRECEIVER_NOT_SUPPORTED: return "Not supported";
    case MEBA_SFP_TRANSRECEIVER_100FX:         return "100FX";
    case MEBA_SFP_TRANSRECEIVER_100BASE_LX:    return "100BASE_LX";
    case MEBA_SFP_TRANSRECEIVER_100BASE_ZX:    return "100BASE_ZX";
    case MEBA_SFP_TRANSRECEIVER_100BASE_SX:    return "100BASE_SX";
    case MEBA_SFP_TRANSRECEIVER_100BASE_BX10:  return "100BASE_BX10";
    case MEBA_SFP_TRANSRECEIVER_100BASE_T:     return "100BASE_T";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_BX10: return "1000BASE_BX10";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_T:    return "1000BASE_T";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_CX:   return "1000BASE_CX";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_SX:   return "1000BASE_SX";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_LX:   return "1000BASE_LX";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_ZX:   return "1000BASE_ZX";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_LR:   return "1000BASE_LR";
    case MEBA_SFP_TRANSRECEIVER_1000BASE_X:    return "1000BASE_X";
    case MEBA_SFP_TRANSRECEIVER_2G5:           return "2G5";
    case MEBA_SFP_TRANSRECEIVER_2G5_T:         return "2G5_T";
    case MEBA_SFP_TRANSRECEIVER_5G:            return "5G";
    case MEBA_SFP_TRANSRECEIVER_10G:           return "10G";
    case MEBA_SFP_TRANSRECEIVER_10G_SR:        return "10G_SR";
    case MEBA_SFP_TRANSRECEIVER_10G_LR:        return "10G_LR";
    case MEBA_SFP_TRANSRECEIVER_10G_LRM:       return "10G_LRM";
    case MEBA_SFP_TRANSRECEIVER_10G_ER:        return "10G_ER";
    case MEBA_SFP_TRANSRECEIVER_10G_DAC:       return "10G_DAC";
    case MEBA_SFP_TRANSRECEIVER_10GBASE_T:     return "10GBASE_T";
    case MEBA_SFP_TRANSRECEIVER_25G:           return "25G";
    case MEBA_SFP_TRANSRECEIVER_25G_SR:        return "25G_SR";
    case MEBA_SFP_TRANSRECEIVER_25G_LR:        return "25G_LR";
    case MEBA_SFP_TRANSRECEIVER_25G_LRM:       return "25G_LRM";
    case MEBA_SFP_TRANSRECEIVER_25G_ER:        return "25G_ER";
    case MEBA_SFP_TRANSRECEIVER_25G_DAC:       return "25G_DAC";
    }
    return "?   ";
}

mesa_trace_level_t meba_to_mesa_level(meba_trace_level_t level)
{
    switch (level) {
    case MEBA_TRACE_LVL_RACKET:
    case MEBA_TRACE_LVL_NOISE:   return MESA_TRACE_LEVEL_NOISE;
    case MEBA_TRACE_LVL_DEBUG:   return MESA_TRACE_LEVEL_DEBUG;
    case MEBA_TRACE_LVL_INFO:
    case MEBA_TRACE_LVL_WARNING: return MESA_TRACE_LEVEL_INFO;
    case MEBA_TRACE_LVL_ERROR:   return MESA_TRACE_LEVEL_ERROR;
    case MEBA_TRACE_LVL_NONE:    return MESA_TRACE_LEVEL_NONE;
    }
    return MESA_TRACE_LEVEL_NONE;
}

static mesa_rc port_speed_adjust(mesa_port_no_t        port_no,
                                 mesa_port_interface_t if_type,
                                 mesa_port_speed_t     speed_in,
                                 mesa_port_speed_t    *speed_out)
{
    port_entry_t   *entry = &port_table[port_no];
    meba_port_cap_t cap = entry->meba.cap;

    /* Adjust the speed to the interface type */
    switch (if_type) {
    case MESA_PORT_INTERFACE_100FX:
        *speed_out = MESA_SPEED_100M;
        return MESA_RC_OK;
        break;
    case MESA_PORT_INTERFACE_SERDES:
    case MESA_PORT_INTERFACE_VAUI:
        if (cap & MEBA_PORT_CAP_2_5G_FDX) {
            if (speed_in == MESA_SPEED_1G || speed_in == MESA_SPEED_2500M) {
                *speed_out = speed_in;
                return MESA_RC_OK;
            } else if (entry->sfp_type == MEBA_SFP_TRANSRECEIVER_2G5 ||
                       entry->sfp_type == MEBA_SFP_TRANSRECEIVER_2G5_T) {
                *speed_out = MESA_SPEED_2500M;
                return MESA_RC_OK;
            }
        }
        *speed_out = MESA_SPEED_1G;
        return MESA_RC_OK;
        break;
    case MESA_PORT_INTERFACE_SGMII_CISCO:
        if (speed_in == MESA_SPEED_10M || speed_in == MESA_SPEED_100M ||
            speed_in == MESA_SPEED_1G) {
            *speed_out = speed_in;
        } else {
            *speed_out = MESA_SPEED_1G;
        }
        return MESA_RC_OK;
    case MESA_PORT_INTERFACE_SFI:
    case MESA_PORT_INTERFACE_XAUI:
        if (entry->sfp_type == MEBA_SFP_TRANSRECEIVER_10G_DAC ||
            entry->sfp_type == MEBA_SFP_TRANSRECEIVER_10G_SR) {
            if ((speed_in == MESA_SPEED_25G) && (cap & MEBA_PORT_CAP_10G_FDX)) {
                *speed_out = MESA_SPEED_10G;
                return MESA_RC_OK;
            }
        }
        if (((cap & MEBA_PORT_CAP_5G_FDX) && (speed_in == MESA_SPEED_5G)) ||
            ((cap & MEBA_PORT_CAP_10G_FDX) && (speed_in == MESA_SPEED_10G))) {
            *speed_out = speed_in;
            return MESA_RC_OK;
        }
        if (cap & MEBA_PORT_CAP_25G_FDX) {
            *speed_out = MESA_SPEED_25G;
            return MESA_RC_OK;
        } else if (cap & MEBA_PORT_CAP_10G_FDX) {
            *speed_out = MESA_SPEED_10G;
            return MESA_RC_OK;
        } else if (cap & MEBA_PORT_CAP_5G_FDX) {
            *speed_out = MESA_SPEED_5G;
            return MESA_RC_OK;
        }
        break;
    case MESA_PORT_INTERFACE_USXGMII: *speed_out = speed_in; return MESA_RC_OK;
    default:                          break;
    }

    return MESA_RC_ERROR;
}

static mesa_rc port_setup_sfp(mesa_port_no_t port_no, port_entry_t *entry, mesa_port_conf_t *conf)
{

    mscc_appl_port_conf_t        *p_conf = &entry->conf;
    mesa_port_interface_t         mac_if = entry->meba.mac_if;
    meba_sfp_device_t            *device = entry->sfp_device;
    meba_port_cap_t               cap = entry->meba.cap;
    mesa_port_clause_37_control_t control;
    mesa_port_clause_37_adv_t    *adv;
    meba_port_admin_state_t       meba_admin;

    if (device != NULL) {
        device->drv->meba_sfp_driver_if_get(device, p_conf->speed, &mac_if);
    } else {
        if (mac_if == MESA_PORT_INTERFACE_USXGMII) {
            // Do nothing
        } else if ((mac_if != MESA_PORT_INTERFACE_SGMII_CISCO) &&
                   (p_conf->speed == MESA_SPEED_1G || p_conf->speed == MESA_SPEED_2500M)) {
            mac_if = MESA_PORT_INTERFACE_SERDES;
        } else if (p_conf->speed == MESA_SPEED_100M) {
            mac_if = MESA_PORT_INTERFACE_100FX;
        } else {
            // Fallback to MEBA interface type
        }
    }
    conf->if_type = mac_if;

    if (p_conf->admin.enable && (cap & MEBA_PORT_CAP_AUTONEG) &&
        (conf->if_type == MESA_PORT_INTERFACE_SERDES) &&
        (p_conf->speed == MESA_SPEED_1G || p_conf->autoneg)) {
        /* IEEE 802.3 clause 37 auto-negotiation */
        T_N("Port:%d, Clause 37 setup", port_no);
        /* PCS auto negotiation */
        memset(&control, 0, sizeof(control));
        control.enable = p_conf->autoneg;
        adv = &control.advertisement;
        adv->fdx = TRUE;
        adv->hdx = FALSE;
        adv->symmetric_pause = p_conf->flow_control;
        adv->asymmetric_pause = p_conf->flow_control;
        adv->remote_fault = (p_conf->admin.enable ? MESA_PORT_CLAUSE_37_RF_LINK_OK
                                                  : MESA_PORT_CLAUSE_37_RF_OFFLINE);
        adv->acknowledge = FALSE;
        adv->next_page = FALSE;

        T_D("Port: %d set port via clause_37, ena:%d %s%s%s", port_no, control.enable,
            adv->fdx ? "FDX " : "HDX ", p_conf->flow_control ? ", Flow control" : "",
            adv->remote_fault ? ", remote_fault" : "");
        if (mesa_port_clause_37_control_set(NULL, port_no, &control) != MESA_RC_OK) {
            T_E("mesa_port_clause_37_control_set(%u) failed", port_no);
            return MESA_RC_ERROR;
        }
    } else if ((cap & MEBA_PORT_CAP_AUTONEG) && (p_conf->speed == MESA_SPEED_2500M)) {
        // Disable clause 37 aneg for 2G5 ports
        mesa_port_clause_37_control_t ctrl;
        if (mesa_port_clause_37_control_get(NULL, port_no, &ctrl) != MESA_RC_OK) {
            T_E("mesa_port_clause_37_control_get(%u) failed", port_no);
        }
        if (ctrl.enable) {
            ctrl.enable = FALSE;
            if (mesa_port_clause_37_control_set(NULL, port_no, &ctrl) != MESA_RC_OK) {
                T_E("mesa_port_clause_37_control_set(%u) failed", port_no);
            }
        }
    }

    if (port_speed_adjust(port_no, mac_if, p_conf->speed, &conf->speed) == MESA_RC_ERROR) {
        cli_printf("Port:%d, SFP type:%d, cannot support the requested speed:%d\n", port_no,
                   entry->sfp_type, p_conf->speed);
        return MESA_RC_ERROR;
    }
    meba_admin.enable = p_conf->admin.enable;
    MEBA_WRAP(meba_port_admin_state_set, meba_global_inst, port_no, &meba_admin);

    if (mac_if == MESA_PORT_INTERFACE_SGMII_CISCO) {
        mesa_port_conf_t       api;
        meba_sfp_driver_conf_t sfp_conf = {};
        sfp_conf.admin.enable = 1;

        (void)mesa_port_conf_get(NULL, port_no, &api);
        if (api.power_down && p_conf->admin.enable) {
            // Re-configure the CuPHY as it has be down
            (void)entry->sfp_device->drv->meba_sfp_driver_conf_set(entry->sfp_device, &sfp_conf);
        }
    }

    return MESA_RC_OK;
}

static void sfp_drivers_prepend(meba_sfp_drivers_t drivers)
{
    for (int i = 0; i < drivers.count; ++i) {
        drivers.sfp_drv[i].next = sfp_drivers;
        sfp_drivers = &drivers.sfp_drv[i];
    }
}

static void port_setup(mesa_port_no_t port_no, mesa_bool_t aneg, mesa_bool_t init)
{
    port_entry_t          *entry = &port_table[port_no];
    mscc_appl_port_conf_t *pc = &entry->conf;
    mesa_port_status_t    *ps = &entry->status;
    mesa_port_conf_t       conf, old_conf;
    mepa_conf_t            phy = {};
    meba_port_cap_t        cap = entry->meba.cap;
    mesa_bool_t            host_follows_line =
        (meba_capability(meba_global_inst, port_no, MEPA_CAP_HOST_RATE_FOLLOWS_LINE) != 0);

    if (mesa_port_conf_get(NULL, port_no, &conf) != MESA_RC_OK) {
        T_E("mesa_port_conf_get(%u) failed", port_no);
        return;
    }
    memcpy(&old_conf, &conf, sizeof(conf));
    conf.power_down = (pc->admin.enable ? 0 : 1);
    conf.flow_control.smac.addr[5] = port_no;
    conf.max_frame_length = pc->max_length;
    conf.fdx = pc->fdx;
    conf.flow_control.obey = pc->flow_control;
    conf.flow_control.generate = pc->flow_control;
    conf.sd_enable = (cap & MEBA_PORT_CAP_SD_ENABLE ? 1 : 0);
    conf.sd_active_high = (cap & MEBA_PORT_CAP_SD_HIGH ? 1 : 0);
    conf.sd_internal = (cap & MEBA_PORT_CAP_SD_INTERNAL ? 1 : 0);
    conf.xaui_rx_lane_flip = (cap & MEBA_PORT_CAP_XAUI_LANE_FLIP ? 1 : 0);
    conf.xaui_tx_lane_flip = (cap & MEBA_PORT_CAP_XAUI_LANE_FLIP ? 1 : 0);
    conf.serdes.rx_invert = (cap & MEBA_PORT_CAP_SERDES_RX_INVERT ? 1 : 0);
    conf.serdes.tx_invert = (cap & MEBA_PORT_CAP_SERDES_TX_INVERT ? 1 : 0);
    if (entry->media_type == MSCC_PORT_TYPE_CU || entry->media_type == MSCC_PORT_TYPE_NONE) {
        conf.if_type = entry->meba.mac_if;

        /* The board entry names one interface for the port, which cannot be right at every speed
         * when the host has to track the line. Ask the PHY which one it needs for the speed that
         * was negotiated. */
        if (host_follows_line && aneg && ps->speed != MESA_SPEED_UNDEFINED) {
            if (meba_phy_if_get(meba_global_inst, port_no, ps->speed, &conf.if_type) !=
                MESA_RC_OK) {
                T_E("meba_phy_if_get(%u) failed", port_no);
                return;
            }
        }
    }
    if (entry->sfp_device != NULL) {
        if (entry->sfp_device->drv->meba_sfp_driver_mt_get != NULL) {
            (void)entry->sfp_device->drv->meba_sfp_driver_mt_get(entry->sfp_device,
                                                                 &conf.serdes.media_type);
        }
    } else {
        // Not SFP, get media type from meba
        (void)meba_port_media_type_get(meba_global_inst, port_no, conf.if_type,
                                       &conf.serdes.media_type);
    }
    if (aneg) {
        /* Setup port based on auto negotiation status */
        /* SFI ports normally keep their configured rate, so that a 10G-SFI switch can sit in front
         * of a copper PHY that adapts internally. A PHY whose host follows the line cannot do that
         * - the two sides have to agree, so take the negotiated speed here too. */
        conf.speed = ((conf.if_type == MESA_PORT_INTERFACE_SFI && !host_follows_line) ? pc->speed
                                                                                      : ps->speed);
        conf.fdx = ps->fdx;
        conf.flow_control.obey = ps->aneg.obey_pause;
        conf.flow_control.generate = ps->aneg.generate_pause;
    } else {
        /* Setup port based on configuration */
        if (entry->media_type == MSCC_PORT_TYPE_CU) {
            if (pc->admin.enable) {
                phy.admin.enable = 1;
                phy.man_neg = pc->man_neg;
                if (pc->autoneg || pc->speed == MESA_SPEED_1G) {
                    // Auto negotiation
                    phy.speed = (pc->autoneg ? MESA_SPEED_AUTO : MESA_SPEED_1G);
                    phy.fdx = pc->fdx;
                    phy.flow_control = pc->flow_control;
                    phy.adv_dis = pc->adv_dis;
                } else if (pc->speed == MESA_SPEED_10G) {
                    // This is to handle AQR Cu phy in aneg mode and switch in
                    // unchangeble 10G SFI mode
                    phy.speed = MESA_SPEED_AUTO;
                } else {
                    // Forced speed
                    phy.speed = pc->speed;
                    phy.fdx = pc->fdx;
                }
            }
            if (meba_phy_conf_set(meba_global_inst, port_no, &phy) != MESA_RC_OK) {
                T_E("meba_phy_conf_set(%u) failed", port_no);
                return;
            }

            conf.speed = pc->speed;

        } else if (entry->media_type == MSCC_PORT_TYPE_SFP) {
            /* Get interface and speed from SFP */
            if (port_setup_sfp(port_no, entry, &conf) != MESA_RC_OK) {
                T_E("Could not configure SFP port(%u)", port_no);
            }
            if (cap & MEBA_PORT_CAP_VTSS_10G_PHY) {
                // We only consider speed (1G-forced/1G-auto/10G) for VTSS 10G phys
                if (meba_phy_conf_get(meba_global_inst, port_no, &phy) != MESA_RC_OK) {
                    T_E("meba_phy_conf_get(%u) failed", port_no);
                    return;
                }
                phy.admin.enable = pc->admin.enable;
                phy.speed = pc->autoneg ? MESA_SPEED_AUTO : pc->speed;
                phy.conf_10g.oper_mode =
                    (phy.speed == MESA_SPEED_10G) ? MEPA_PHY_LAN_MODE : MEPA_PHY_1G_MODE;
                if (meba_phy_if_set(meba_global_inst, port_no, conf.if_type)) {
                    T_E("meba_phy_if_set(%u) failed", port_no);
                    return;
                }
                if (meba_phy_conf_set(meba_global_inst, port_no, &phy) != MESA_RC_OK) {
                    T_E("meba_phy_conf_set(%u) failed", port_no);
                    return;
                }
            }
        } else {
            conf.speed = pc->speed;
        }
    }

    if (port_no == loop_port) { // This port is the active loop port
        conf.loop = 1;
    }
    T_I("Port: %d if_type = %s, speed:%s %s %s %s, loop %u", port_no,
        mesa_port_if2txt(conf.if_type), mesa_port_spd2txt(conf.speed), conf.fdx ? "FDX" : "HDX",
        conf.flow_control.obey ? "OBEY" : "", conf.flow_control.generate ? "GENERATE" : "",
        conf.loop);

    if ((memcmp(&old_conf, &conf, sizeof(conf)) != 0) || init) {
        if (mesa_port_conf_set(NULL, port_no, &conf) != MESA_RC_OK) {
            T_E("mesa_port_conf_set(%u) failed", port_no);
            /* Do not tell the PHY the MAC has moved when it has not - it would align its host side
             * to a rate this end is not running and drop the link. */
            return;
        }
    }

    /* Outside the compare above on purpose: the MAC may already have been at the right rate, and
     * the PHY still needs to be told. */
    if (host_follows_line) {
        if (meba_phy_if_set(meba_global_inst, port_no, conf.if_type) != MESA_RC_OK) {
            T_E("meba_phy_if_set(%u) failed", port_no);
        }
    }
}

static mesa_rc port_status_poll(mesa_port_no_t port_no)
{
    mesa_rc             rc;
    port_entry_t       *entry = &port_table[port_no];
    mesa_port_status_t *ps = &entry->status;
    ;

    T_N("Enter, port %d", port_no);
    if ((rc = meba_port_status_get(meba_global_inst, port_no, ps)) != MESA_RC_OK) {
        T_E("meba_port_status_get(%u) failed", port_no);
    }
    T_N("Exit, port %d", port_no);
    return rc;
}

/* ================================================================= *
 *  CLI
 * ================================================================= */

typedef struct {
    mesa_port_speed_t               speed;
    mesa_bool_t                     fdx;
    uint32_t                        max_length;
    uint32_t                        adv_dis;
    phy10g_oper_mode_t              oper_mode_10g;
    mesa_port_serdes_prbs_pattern_t prbs_test_pattern;

    mepa_manual_neg_t man_neg;

    mesa_bool_t auto_keyword;
    mesa_bool_t bytes;
    mesa_bool_t clear;
    mesa_bool_t errors;
    mesa_bool_t packets;
    mesa_bool_t discards;
    mesa_bool_t equipment;
    mesa_bool_t facility;
    mesa_bool_t far_end;
    mesa_bool_t near_end;
    mesa_bool_t lb_switch;
    mesa_bool_t lb_phy;

    mesa_bool_t optical;
    mesa_bool_t dac1m;
    mesa_bool_t dac2m;
    mesa_bool_t dac3m;
    mesa_bool_t dac5m;
    mesa_bool_t compact;
    mesa_bool_t full;
    mesa_bool_t force;
    mesa_bool_t ctrl0;
    mesa_bool_t ctrl1;
    mesa_bool_t ctrl2;
    mesa_bool_t ctrl3;
    mesa_bool_t err_inj;
    phy_media_t trace_media;
    mesa_bool_t trace_set;

    uint32_t link_id;      /* mesa_link_id_t */
    uint32_t tunable_type; /* mesa_tunable_type_t */
    uint32_t tunable_val;  /* Value written straight into the PHY */
} port_cli_req_t;

static const char *port_mode_txt(mesa_port_speed_t speed, mesa_bool_t fdx)
{
    switch (speed) {
    case MESA_SPEED_10M:   return (fdx ? "10fdx" : "10hdx");
    case MESA_SPEED_100M:  return (fdx ? "100fdx" : "100hdx");
    case MESA_SPEED_1G:    return (fdx ? "1Gfdx" : "1Ghdx");
    case MESA_SPEED_2500M: return (fdx ? "2.5Gfdx" : "2.5Ghdx");
    case MESA_SPEED_5G:    return (fdx ? "5Gfdx" : "5Ghdx");
    case MESA_SPEED_10G:   return (fdx ? "10Gfdx" : "10Ghdx");
    case MESA_SPEED_25G:   return (fdx ? "25Gfdx" : "25Ghdx");
    default:               return "?";
    }
}

typedef enum {
    CLI_CMD_PORT_STATE,
    CLI_CMD_PORT_MODE,
    CLI_CMD_PORT_ADV,
    CLI_CMD_PORT_FC,
    CLI_CMD_PORT_MAXLEN,
    CLI_CMD_PORT_ROLE
} port_cli_cmd_t;

#define PR_ADV(x, s)                                                                               \
    {                                                                                              \
        if (!(pc->adv_dis & MEPA_ADV_DIS_##x)) {                                                   \
            cli_printf("%s  ", s);                                                                 \
            cnt = 1;                                                                               \
        }                                                                                          \
    }

/* Port configuration */
static void cli_cmd_port_conf(cli_req_t *req, port_cli_cmd_t cmd)
{
    mesa_port_no_t         uport, iport;
    port_entry_t          *entry;
    mscc_appl_port_conf_t *pc;
    mesa_port_status_t    *ps;
    mesa_bool_t            first = 1, cnt;
    mesa_bool_t            rx, tx, init;
    port_cli_req_t        *mreq = req->module_req;

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }
        entry = &port_table[iport];
        pc = &entry->conf;
        ps = &entry->status;

        if (req->set) {
            init = 0;
            switch (cmd) {
            case CLI_CMD_PORT_STATE: pc->admin.enable = req->enable; break;
            case CLI_CMD_PORT_MODE:
                if (entry->meba.cap & MEBA_PORT_CAP_NO_FORCE) {
                    continue;
                }
                pc->autoneg = mreq->auto_keyword;
                if (!pc->autoneg) {
                    pc->speed = mreq->speed;
                    pc->fdx = mreq->fdx;
                }
                break;
            case CLI_CMD_PORT_ADV:
                if (req->disable) {
                    pc->adv_dis |= mreq->adv_dis;
                } else {
                    pc->adv_dis &= ~mreq->adv_dis;
                }
                break;
            case CLI_CMD_PORT_FC: pc->flow_control = req->enable; break;
            case CLI_CMD_PORT_MAXLEN:
                pc->max_length = mreq->max_length;
                init = 1;
                break;
            case CLI_CMD_PORT_ROLE:
                pc->man_neg = (mreq->auto_keyword ? MEPA_MANUAL_NEG_DISABLED : mreq->man_neg);
                break;
            default: return;
            }
            port_setup(iport, FALSE, init);
        } else if (cmd == CLI_CMD_PORT_ROLE) {
            if (first) {
                cli_table_header("Port  Role    ");
                first = 0;
            }
            cli_printf("%-6u%s\n", uport,
                       pc->man_neg == MEPA_MANUAL_NEG_REF      ? "Master"
                       : pc->man_neg == MEPA_MANUAL_NEG_CLIENT ? "Slave"
                                                               : "Auto");
        } else if (cmd == CLI_CMD_PORT_ADV) {
            if (first) {
                cli_table_header("Port  Advertisements");
                first = 0;
            }
            cli_printf("%-6u", uport);
            cnt = 0;
            PR_ADV(HDX, "hdx");
            PR_ADV(FDX, "fdx");
            PR_ADV(10M, "10");
            PR_ADV(100M, "100");
            PR_ADV(1G, "1000");
            PR_ADV(2500M, "2500");
            PR_ADV(5G, "5g");
            PR_ADV(10G, "10g");
            cli_printf("%s\n", cnt ? "" : "-");
        } else {
            if (first) {
                cli_table_header(
                    "Port  State     Mode    Flow Control  Rx Pause  Tx Pause  MaxFrame  Link      ");
                first = 0;
            }
            rx = pc->flow_control;
            tx = pc->flow_control;
            if (pc->autoneg) {
                rx = 0;
                tx = 0;
                if (ps->link) {
                    rx = ps->aneg.obey_pause;
                    tx = ps->aneg.generate_pause;
                }
            }
            cli_printf("%-6u%-10s%-8s%-14s%s  %s  %-10u%-10s\n", uport,
                       cli_bool_txt(pc->admin.enable),
                       pc->autoneg ? "Auto" : port_mode_txt(pc->speed, pc->fdx),
                       cli_bool_txt(pc->flow_control), cli_bool_txt(rx), cli_bool_txt(tx),
                       pc->max_length, ps->link ? port_mode_txt(ps->speed, ps->fdx) : "Down");
        }
    }
}

static void cli_cmd_port_state(cli_req_t *req) { cli_cmd_port_conf(req, CLI_CMD_PORT_STATE); }

static void cli_cmd_port_mode(cli_req_t *req) { cli_cmd_port_conf(req, CLI_CMD_PORT_MODE); }

static void cli_cmd_port_adv(cli_req_t *req) { cli_cmd_port_conf(req, CLI_CMD_PORT_ADV); }

static void cli_cmd_port_flow_control(cli_req_t *req) { cli_cmd_port_conf(req, CLI_CMD_PORT_FC); }

static void cli_cmd_port_max_frame(cli_req_t *req) { cli_cmd_port_conf(req, CLI_CMD_PORT_MAXLEN); }

static void cli_cmd_port_role(cli_req_t *req) { cli_cmd_port_conf(req, CLI_CMD_PORT_ROLE); }

static void setup_rx_reg(mesa_bool_t enable)
{
    mesa_packet_rx_conf_t conf;
    mesa_queue_t          q, qcnt = mesa_capability(NULL, MESA_CAP_PACKET_RX_QUEUE_CNT);

    // Get Rx packet configuration
    if (mesa_packet_rx_conf_get(NULL, &conf) != MESA_RC_OK) {
        T_E("mesa_packet_rx_conf_get failed");
        return;
    }

    for (q = 0; q < qcnt; q++) {
        conf.queue[q].npi.enable = enable;
    }

    // Setup CPU rx registration for BPDU
#define RXQ(_e, _q, _max) (_e ? (_q < _max ? _q : _max - 1) : -1)
    conf.map.bpdu_queue = RXQ(enable, 0, qcnt);
    conf.map.garp_queue = RXQ(enable, 1, qcnt);
    conf.map.learn_queue = RXQ(enable, 2, qcnt);
    conf.map.igmp_queue = RXQ(enable, 3, qcnt);
    conf.map.ipmc_ctrl_queue = RXQ(enable, 4, qcnt);
    conf.map.mac_vid_queue = RXQ(enable, 5, qcnt);

    // Set Rx packet configuration
    if (mesa_packet_rx_conf_set(NULL, &conf) != MESA_RC_OK) {
        T_E("mesa_packet_rx_conf_set failed");
    }
}

static void cli_cmd_port_npi(cli_req_t *req)
{
    mesa_npi_conf_t conf;
    mesa_port_no_t  port_no = 1;
    if (mesa_npi_conf_get(NULL, &conf) == MESA_RC_OK) {
        if (req->parm_parsed) {
            conf.enable = req->enable;
            conf.port_no = req->port_no;
            if (mesa_npi_conf_set(NULL, &conf) != MESA_RC_OK) {
                T_E("mesa_npi_conf_set(%u) failed", port_no);
            }
            setup_rx_reg(req->enable);
        }
        cli_printf("NPI: port %u, %s\n", iport2uport(conf.port_no),
                   conf.enable ? "enabled" : "disabled");
    } else {
        T_E("mesa_npi_conf_get(%u) failed", port_no);
    }
}

static void cli_cmd_port_polling(cli_req_t *req)
{
    if (req->set) {
        port_polling = req->enable;
    } else {
        cli_printf("Port Polling: %s\n", cli_bool_txt(port_polling));
    }
}

static const char *lb_txt(mesa_port_lb_t lb)
{
    return lb == MESA_PORT_LB_NEAR_END    ? "Near-End"
           : lb == MESA_PORT_LB_FAR_END   ? "Far-End"
           : lb == MESA_PORT_LB_FACILITY  ? "Facility"
           : lb == MESA_PORT_LB_EQUIPMENT ? "Equipment"
                                          : "Disabled";
}

static void cli_cmd_port_loopback(cli_req_t *req)
{
    mesa_port_no_t        uport, iport;
    mesa_port_test_conf_t conf;
    mesa_bool_t           first = 1;
    port_cli_req_t       *mreq = req->module_req;
    mesa_bool_t           both = !mreq->lb_switch && !mreq->lb_phy;
    mesa_bool_t           do_switch = mreq->lb_switch || both;
    mesa_bool_t           do_phy = mreq->lb_phy || both;
    mesa_port_lb_t        lb_val = (!req->enable      ? MESA_PORT_LB_DISABLED
                                    : mreq->near_end  ? MESA_PORT_LB_NEAR_END
                                    : mreq->far_end   ? MESA_PORT_LB_FAR_END
                                    : mreq->facility  ? MESA_PORT_LB_FACILITY
                                    : mreq->equipment ? MESA_PORT_LB_EQUIPMENT
                                                      : MESA_PORT_LB_DISABLED);

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0 ||
            mesa_port_test_conf_get(NULL, iport, &conf) != MESA_RC_OK) {
            continue;
        }

        mesa_bool_t is_cu = (port_table[iport].media_type == MSCC_PORT_TYPE_CU);
        if (req->set) {
            if (do_switch || (do_phy && !is_cu)) {
                conf.loopback = lb_val;
                if (mesa_port_test_conf_set(NULL, iport, &conf) != MESA_RC_OK) {
                    cli_printf("Switch loopback set failed for port %u\n", uport);
                }
            }
            if (do_phy && is_cu) {
                mepa_loopback_t lb = {};
                lb.near_end_ena = !req->disable && mreq->near_end;
                lb.far_end_ena = !req->disable && mreq->far_end;
                if (meba_phy_loopback_set(meba_global_inst, iport, &lb) != MESA_RC_OK) {
                    cli_printf("PHY loopback set failed for port %u\n", uport);
                }
            }
        } else {
            if (first) {
                if (do_switch && do_phy)
                    cli_table_header("Port  Switch-LB   PHY-LB");
                else if (do_switch)
                    cli_table_header("Port  Switch-LB");
                else
                    cli_table_header("Port  PHY-LB");
                first = 0;
            }
            if (do_switch && do_phy) {
                mepa_loopback_t phy_lb = {};
                const char     *phy_str = "N/A";
                if (is_cu &&
                    meba_phy_loopback_get(meba_global_inst, iport, &phy_lb) == MESA_RC_OK) {
                    phy_str = (phy_lb.near_end_ena  ? "Near-End"
                               : phy_lb.far_end_ena ? "Far-End"
                                                    : "Disabled");
                }
                cli_printf("%-6u%-12s%s\n", uport, lb_txt(conf.loopback), phy_str);
            } else if (do_switch) {
                cli_printf("%-6u%s\n", uport, lb_txt(conf.loopback));
            } else {
                /* phy-only filter: CU ports show PHY LB, non-CU show switch LB */
                if (is_cu) {
                    mepa_loopback_t phy_lb = {};
                    const char     *phy_str = "Disabled";
                    if (meba_phy_loopback_get(meba_global_inst, iport, &phy_lb) == MESA_RC_OK) {
                        phy_str = (phy_lb.near_end_ena  ? "Near-End"
                                   : phy_lb.far_end_ena ? "Far-End"
                                                        : "Disabled");
                    }
                    cli_printf("%-6u%s\n", uport, phy_str);
                } else {
                    cli_printf("%-6u%s (sw)\n", uport, lb_txt(conf.loopback));
                }
            }
        }
    }
}

static void cli_cmd_deb_port_prbs(cli_req_t *req)
{
    mesa_rc                        rc;
    port_cli_req_t                *mreq = req->module_req;
    mesa_port_no_t                 uport, iport;
    mesa_bool_t                    status_header_printed = FALSE;
    mesa_port_serdes_prbs_status_t status = {0};
    mesa_port_serdes_prbs_conf_t   conf = {.enable = req->enable,
                                           .prbs_test_pattern = mreq->prbs_test_pattern};

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }

        if (mreq->err_inj) {
            if ((rc = mesa_port_serdes_prbs_error_inject(NULL, iport)) != MESA_RC_OK) {
                cli_printf("mesa_port_serdes_prbs_error_inject failed for port %u, err_code: %d\n",
                           uport, rc);
            }
        } else if (req->set) {
            if ((rc = mesa_port_serdes_prbs_conf_set(NULL, iport, &conf)) != MESA_RC_OK) {
                cli_printf("mesa_port_serdes_prbs_conf_set failed for port %u, err_code: %d\n",
                           uport, rc);
            }

        } else {
            if ((rc = mesa_port_serdes_prbs_status_get(NULL, iport, &status)) == MESA_RC_OK) {
                if (!status_header_printed) {
                    status_header_printed = TRUE;
                    cli_table_header("Port  Active          Sync    Error   Error Counter");
                }

                char active_str[16];
                if (status.is_active) {
                    const char *pat =
                        status.prbs_test_pattern == MESA_PORT_SERDES_PATTERN_PRBS7    ? "prbs7"
                        : status.prbs_test_pattern == MESA_PORT_SERDES_PATTERN_PRBS15 ? "prbs15"
                        : status.prbs_test_pattern == MESA_PORT_SERDES_PATTERN_PRBS23 ? "prbs23"
                                                                                      : "prbs31";
                    sprintf(active_str, "True(%s)", pat);
                } else {
                    sprintf(active_str, "False");
                }
                cli_printf("%-6u%-16s%-8s%-8s%-8u\n", uport, active_str,
                           status.is_sync ? "True" : "False", status.is_error ? "True" : "False",
                           status.prbs_err_cnt);
            } else {
                T_E("mesa_port_serdes_prbs_status_get failed for port %u, err_code: %d\n", uport,
                    rc);
            }
        }
    }
}

static void cli_cmd_port_cable(cli_req_t *req)
{
    mesa_port_no_t   uport, iport;
    mesa_bool_t      first = 1;
    port_cli_req_t  *mreq = req->module_req;
    mesa_port_conf_t conf;

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0 || mesa_port_conf_get(NULL, iport, &conf) != MESA_RC_OK) {
            continue;
        }
        if (req->set) {
            conf.serdes.media_type = (mreq->optical ? MESA_SD10G_MEDIA_SR
                                      : mreq->dac1m ? MESA_SD10G_MEDIA_DAC_1M
                                      : mreq->dac2m ? MESA_SD10G_MEDIA_DAC_2M
                                      : mreq->dac3m ? MESA_SD10G_MEDIA_DAC_3M
                                      : mreq->dac5m ? MESA_SD10G_MEDIA_DAC_5M
                                                    : MESA_SD10G_MEDIA_SR);
            if (mesa_port_conf_set(NULL, iport, &conf) != MESA_RC_OK) {
                printf("Loopback set failed for port %u\n", uport);
            }
        } else {
            if (first) {
                cli_table_header("SFP cable type");
                first = 0;
            }
            cli_printf("%-6u%s\n", uport,
                       conf.serdes.media_type == MESA_SD10G_MEDIA_SR       ? "Optical"
                       : conf.serdes.media_type == MESA_SD10G_MEDIA_DAC_1M ? "DAC-1M"
                       : conf.serdes.media_type == MESA_SD10G_MEDIA_DAC_2M ? "DAC-2M"
                       : conf.serdes.media_type == MESA_SD10G_MEDIA_DAC_3M ? "DAC-3M"
                       : conf.serdes.media_type == MESA_SD10G_MEDIA_DAC_5M ? "DAC-5M"
                       : conf.serdes.media_type == MESA_SD10G_MEDIA_DAC ? "DAC (unspecified length)"
                       : conf.serdes.media_type == MESA_SD10G_MEDIA_PR_NONE ? "None"
                                                                            : "?");
        }
    }
}

static meba_sfp_driver_t *sfp_driver_search(meba_sfp_device_info_t *device_info)
{
    meba_sfp_driver_t *driver = sfp_drivers;

    while (driver) {
        if (strcmp(device_info->vendor_pn, driver->product_name) != 0) {
            driver = driver->next;
            continue;
        }
        return driver;
    }
    // No existing driver found
    return NULL;
}

#define PR_CAP(x)                                                                                  \
    {                                                                                              \
        if (cap_all & MEBA_PORT_CAP_##x)                                                           \
            cli_printf("%-*s  ", strlen(#x), cap & MEBA_PORT_CAP_##x ? #x : "-");                  \
    }

static void cli_cmd_port_cap(cli_req_t *req)
{
    mesa_port_no_t  uport, iport;
    meba_port_cap_t cap, cap_all = 0;
    int             i;
    mesa_bool_t     header = 1;
    port_cli_req_t *mreq = req->module_req;

    for (i = 0; i < 2; i++) {
        for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
            uport = iport2uport(iport);
            if (req->port_list[uport] == 0) {
                continue;
            }
            cap = port_table[iport].meba.cap;
            if (i == 0) {
                cap_all |= cap;
                continue;
            }
            if (header) {
                header = 0;
                cli_printf("Port  Capabilities\n");
            }
            if (mreq->compact) {
                cap_all = cap;
            }
            cli_printf("%-6u", uport);
            PR_CAP(AUTONEG);
            PR_CAP(10M_HDX);
            PR_CAP(10M_FDX);
            PR_CAP(100M_HDX);
            PR_CAP(100M_FDX);
            PR_CAP(1G_FDX);
            PR_CAP(2_5G_FDX);
            PR_CAP(5G_FDX);
            PR_CAP(10G_FDX);
            PR_CAP(25G_FDX);
            PR_CAP(FLOW_CTRL);
            PR_CAP(COPPER);
            PR_CAP(FIBER);
            PR_CAP(DUAL_COPPER);
            PR_CAP(DUAL_FIBER);
            PR_CAP(SD_ENABLE);
            PR_CAP(SD_HIGH);
            PR_CAP(SD_INTERNAL);
            PR_CAP(XAUI_LANE_FLIP);
            PR_CAP(VTSS_10G_PHY);
            PR_CAP(SFP_DETECT);
            PR_CAP(STACKING);
            PR_CAP(DUAL_SFP_DETECT);
            PR_CAP(SFP_ONLY);
            PR_CAP(DUAL_NO_COPPER);
            PR_CAP(SERDES_RX_INVERT);
            PR_CAP(SERDES_TX_INVERT);
            PR_CAP(INT_PHY);
            PR_CAP(NO_FORCE);
            PR_CAP(CPU);
            PR_CAP(SFP_INACCESSIBLE);
            PR_CAP(DYNAMIC);
            PR_CAP(OUT_BAND_STATUS);
            cli_printf("%s\n", cap_all == 0 ? "None" : "");
        }
    }
}
#define MAX(a, b) ((a) > (b) ? (a) : (b))
char *misc_mem_print(const uint8_t *in_buf, size_t in_sz, char *out_buf, size_t out_sz)
{
    int i = 0, j, out_cnt = 0;
#define P(_fmt_, ...)                                                                              \
    out_cnt += snprintf(out_buf + out_cnt, MAX(out_sz - out_cnt, 0), _fmt_, ##__VA_ARGS__)
    while (i < in_sz) {
        P("%04x:", i);
        j = 0;
        while (j + i < in_sz && j < 16) {
            P("%c%02x", j == 8 ? '-' : ' ', in_buf[i + j]);
            j++;
        }
        while (j++ < 16) {
            P("   ");
        }
        j = 0;
        P(" ");
        while (j + i < in_sz && j < 16) {
            P("%c", isprint(in_buf[i + j]) ? in_buf[i + j] : '.');
            j++;
        }
        P("\n");
        i += 16;
    }
#undef P
    return out_buf;
}

// Print the SFF-8472 alarm/warning flag byte pair (Table 9-17) as the names
// of the bits that are set, e.g. "RxPowerLo", or "none" if none are set.
static void sfp_ddm_print_flags(const char *label, const uint8_t bytes[2])
{
    static const struct {
        int         byte; // Index into 'bytes'
        uint8_t     mask;
        const char *name;
    } aw_bits[] = {
        {0, MEBA_SFP_DDM_AW0_TEMP_HI,     "TempHi"   },
        {0, MEBA_SFP_DDM_AW0_TEMP_LO,     "TempLo"   },
        {0, MEBA_SFP_DDM_AW0_VCC_HI,      "VccHi"    },
        {0, MEBA_SFP_DDM_AW0_VCC_LO,      "VccLo"    },
        {0, MEBA_SFP_DDM_AW0_TX_BIAS_HI,  "TxBiasHi" },
        {0, MEBA_SFP_DDM_AW0_TX_BIAS_LO,  "TxBiasLo" },
        {0, MEBA_SFP_DDM_AW0_TX_POWER_HI, "TxPowerHi"},
        {0, MEBA_SFP_DDM_AW0_TX_POWER_LO, "TxPowerLo"},
        {1, MEBA_SFP_DDM_AW1_RX_POWER_HI, "RxPowerHi"},
        {1, MEBA_SFP_DDM_AW1_RX_POWER_LO, "RxPowerLo"},
    };
    int any = 0;

    cli_printf("  %s:", label);
    for (size_t i = 0; i < sizeof(aw_bits) / sizeof(aw_bits[0]); i++) {
        if (bytes[aw_bits[i].byte] & aw_bits[i].mask) {
            cli_printf(" %s", aw_bits[i].name);
            any = 1;
        }
    }
    cli_printf(any ? "\n" : " none\n");
}

static void cli_cmd_sfp_dump(cli_req_t *req)
{
    uint32_t                port_cnt = mesa_port_cnt(NULL);
    mesa_port_no_t          uport, iport;
    mesa_port_status_t      ps;
    mesa_port_conf_t        conf;
    port_entry_t           *entry;
    meba_sfp_device_info_t *info;
    meba_sfp_ddm_info_t     ddm;
    int                     found = 0, pre;
    uint8_t                 rom[255] = {};
    char                    out_buf[4096] = {};
    port_cli_req_t         *mreq = req->module_req;

    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        entry = &port_table[iport];
        if (req->port_list[uport] == 0 || entry->media_type != MSCC_PORT_TYPE_SFP ||
            entry->sfp_status.present == 0 ||
            mesa_port_status_get(NULL, iport, &ps) != MESA_RC_OK ||
            mesa_port_conf_get(NULL, iport, &conf) != MESA_RC_OK) {
            continue;
        }

        if (!found) {
            cli_printf(
                "Port(cli)  SFP-type        Known Vendor          Product Name    Rev     SN              Los   API-IF      Speed Link\n");
            found = 1;
        }

        info = (entry->sfp_device ? &entry->sfp_device->info : NULL);
        if (info != NULL) {
            pre = sfp_driver_search(info) == NULL ? 0 : 1;
        }

        cli_printf("%-10d %-15s %-5s %-15s %-15s %-7s %-15s %-5s %-11s %-5s %-5s\n", uport,
                   mesa_sfp_if2txt(entry->sfp_type), info ? pre ? "yes" : "no" : "-",
                   info ? info->vendor_name : "-", info ? info->vendor_pn : "-",
                   info ? info->vendor_rev : "-", info ? info->vendor_sn : "-",
                   entry->sfp_type == MEBA_SFP_TRANSRECEIVER_10G_DAC ||
                           entry->sfp_type == MEBA_SFP_TRANSRECEIVER_25G_DAC
                       ? "-"
                   : entry->sfp_status.los ? "yes"
                                           : "no",
                   mesa_port_if2txt(conf.if_type), mesa_port_spd2txt(conf.speed),
                   ps.link ? "yes" : "no");

        if (mreq->full) {
            if (meba_global_inst->api.meba_sfp_i2c_xfer(meba_global_inst, iport, FALSE, 0x50, 0,
                                                        rom, sizeof(rom), FALSE) == MESA_RC_OK) {
                cli_printf("Rom content at 0x50:\n%s\n",
                           misc_mem_print(rom, sizeof(rom), out_buf, sizeof(out_buf)));

                if (info != NULL && info->ddm_implemented &&
                    meba_sfp_ddm_info_get(meba_global_inst, iport, info->ddm_int_cal,
                                          info->ddm_ext_cal, &ddm)) {
                    const char *cal_str = info->ddm_int_cal   ? "internal"
                                          : info->ddm_ext_cal ? "external"
                                                              : "unknown";

                    cli_printf("DDM: cal=%s\n", cal_str);
                    cli_printf("  alarm/warn=%s\n", info->ddm_alarm_warn_impl ? "yes" : "no");
                    cli_printf("  a2h-read=%s\n", ddm.valid ? "ok" : "failed");
                    // 0 only when neither ddm_int_cal nor ddm_ext_cal is set.
                    // Sign handled separately: |value| < 1 whole unit would
                    // otherwise print e.g. -0.4C as "0.4C".
                    int32_t t = ddm.temp_mc, t_abs = t < 0 ? -t : t;
                    int32_t v = ddm.vcc_uv, v_abs = v < 0 ? -v : v;
                    int32_t b = ddm.tx_bias_ua, b_abs = b < 0 ? -b : b;
                    int32_t tp = ddm.tx_power_nw, tp_abs = tp < 0 ? -tp : tp;
                    int32_t rp = ddm.rx_power_nw, rp_abs = rp < 0 ? -rp : rp;

                    cli_printf("  temp=%s%d.%03dC\n", t < 0 ? "-" : "", t_abs / 1000, t_abs % 1000);
                    cli_printf("  vcc=%s%d.%03dmV\n", v < 0 ? "-" : "", v_abs / 1000, v_abs % 1000);
                    cli_printf("  tx_bias=%s%d.%03dmA\n", b < 0 ? "-" : "", b_abs / 1000,
                               b_abs % 1000);
                    cli_printf("  tx_power=%s%d.%03dmW\n", tp < 0 ? "-" : "", tp_abs / 1000000,
                               (tp_abs % 1000000) / 1000);
                    cli_printf("  rx_power=%s%d.%03dmW\n", rp < 0 ? "-" : "", rp_abs / 1000000,
                               (rp_abs % 1000000) / 1000);
                    cli_printf("  status=0x%02x\n", ddm.status);
                    cli_printf("  alarm=0x%02x%02x\n", ddm.alarm[0], ddm.alarm[1]);
                    cli_printf("  warning=0x%02x%02x\n", ddm.warning[0], ddm.warning[1]);
                    sfp_ddm_print_flags("Alarm", ddm.alarm);
                    sfp_ddm_print_flags("Warning", ddm.warning);
                } else {
                    cli_printf("DDM: not supported\n");
                }

                if (entry->sfp_type == MEBA_SFP_TRANSRECEIVER_1000BASE_T ||
                    entry->sfp_type == MEBA_SFP_TRANSRECEIVER_2G5_T ||
                    entry->sfp_type == MEBA_SFP_TRANSRECEIVER_10GBASE_T) {
                    if (meba_global_inst->api.meba_sfp_i2c_xfer(meba_global_inst, iport, FALSE,
                                                                0x56, 0, rom, 128,
                                                                FALSE) == MESA_RC_OK) {
                        cli_printf("Phy content at 0x56:\n%s\n",
                                   misc_mem_print(rom, 128, out_buf, 128));
                    } else {
                        cli_printf("Could i2c read SFP PHY\n");
                    }
                }
            } else {
                cli_printf("Could i2c read SFP ROM\n");
            }
        }
    }
    if (!found) {
        cli_printf("No SFPs found\n");
    }
}

static void cli_cmd_phy_scan(cli_req_t *req)
{
    uint16_t               value, adr;
    mesa_bool_t            found = FALSE, found_mmd = FALSE;
    port_cli_req_t        *mreq = req->module_req;
    mesa_miim_controller_t miim_ctrl, miim_start = MESA_MIIM_CONTROLLER_0,
                                      miim_end = MESA_MIIM_CONTROLLERS;
    int ctrl_cnt = mesa_capability(NULL, MESA_CAP_PORT_MIIM_CTRL_CNT);

    if (mreq->ctrl0) {
        miim_start = MESA_MIIM_CONTROLLER_0;
        miim_end = MESA_MIIM_CONTROLLER_0;
    } else if (mreq->ctrl1) {
        miim_start = MESA_MIIM_CONTROLLER_1;
        miim_end = MESA_MIIM_CONTROLLER_1;
    } else if (mreq->ctrl2) {
        miim_start = MESA_MIIM_CONTROLLER_2;
        miim_end = MESA_MIIM_CONTROLLER_2;
    } else if (mreq->ctrl3) {
        miim_start = MESA_MIIM_CONTROLLER_3;
        miim_end = MESA_MIIM_CONTROLLER_3;
    }

    for (miim_ctrl = miim_start; miim_ctrl <= miim_end; miim_ctrl++) {
        if (miim_ctrl >= ctrl_cnt) {
            return;
        }

        for (adr = 0; adr < 32; adr++) {
            if (mesa_miim_read(NULL, 0, miim_ctrl, adr, 3, &value) == MESA_RC_OK) {
                cli_printf("Clause 28: Ctrl:%d MIIM addr:%-2d - Found Phy 0x%x (reg 3)\n",
                           miim_ctrl, adr, value);
                found = TRUE;
            }
        }
        for (adr = 0; adr < 32; adr++) {
            if (mesa_mmd_read(NULL, 0, miim_ctrl, adr, 1, 3, &value) == MESA_RC_OK) {
                cli_printf("Clause 45: Ctrl:%d MMD addr:1,%-2d - Found Phy 0x%x (reg 3)\n",
                           miim_ctrl, adr, value);
                found_mmd = TRUE;
            }
        }
    }
    if (!found) {
        cli_printf("No clause 28 phys found\n");
    }
    if (!found_mmd) {
        cli_printf("No clause 45 phys found\n");
    }
}

static void cli_cmd_phy_id(cli_req_t *req)
{
    mesa_port_interface_t mac_if;
    mepa_phy_info_t       phy_id;
    mesa_rc               rc;
    char                  spd[80];
    char                  part_str[20], rev_str[20];

    cli_printf("%-10s %-16s %-14s %-10s %s\n", "Port", "Part-ID", "Rev", "Speed", "Host IF");
    cli_printf("---------------------------------------------------------------\n");

    for (uint32_t port_no = 0; port_no < mesa_port_cnt(NULL); port_no++) {
        if ((rc = meba_phy_info_get(meba_global_inst, port_no, &phy_id)) == MESA_RC_OK) {
            // A PHY is allowed to report that it has no host interface for the configured speed,
            // and does so for MESA_SPEED_AUTO since that is not a link rate. Only print what it
            // resolved to when it actually resolved.
            if (meba_phy_if_get(meba_global_inst, port_no, port_table[port_no].conf.speed,
                                &mac_if) != MESA_RC_OK) {
                mac_if = MESA_PORT_INTERFACE_NO_CONNECTION;
            }
            sprintf(spd, "%s",
                    phy_id.cap & MEPA_CAP_SPEED_MASK_2G5   ? "2G5"
                    : phy_id.cap & MEPA_CAP_SPEED_MASK_10G ? "10G"
                    : phy_id.cap & MEPA_CAP_SPEED_MASK_25G ? "25G"
                                                           : "1G");

            snprintf(part_str, sizeof(part_str), "%u(0x%04x)", phy_id.part_number,
                     phy_id.part_number);
            snprintf(rev_str, sizeof(rev_str), "%u(0x%02x)", phy_id.revision, phy_id.revision);
            cli_printf("%-10u %-16s %-14s %-10s %s\n", (port_no + 1), part_str, rev_str, spd,
                       mesa_port_if2txt(mac_if));
        }
    }
}

/* Print counters in two columns with header */
static void cli_cmd_stat_port(mesa_port_no_t port,
                              mesa_bool_t   *first,
                              const char    *name,
                              uint64_t       c1,
                              uint64_t       c2)
{
    char buf[80], *p;

    if (*first) {
        *first = 0;
        p = &buf[0];
        p += sprintf(p, "Port  Rx %-17sTx %-17s", name, name);
        cli_table_header(buf);
    }
    cli_printf("%-2u    %-20llu%-20llu\n", port, c1, c2);
}

/* Print two counters in columns */
static void cli_cmd_stats(const char *col1, const char *col2, uint64_t c1, uint64_t c2)
{
    char buf[80];

    sprintf(buf, "Rx %s:", col1);
    cli_printf("%-19s%19llu   ", buf, c1);
    if (col2 != NULL) {
        sprintf(buf, "Tx %s:", strlen(col2) ? col2 : col1);
        cli_printf("%-19s%19llu", buf, c2);
    }
    cli_printf("\n");
}

/* Port statistics */
static void cli_cmd_port_stats(cli_req_t *req)
{
    mesa_port_no_t                      uport, iport, i;
    mesa_port_counters_t                counters;
    mesa_port_rmon_counters_t          *rmon = &counters.rmon;
    mesa_port_if_group_counters_t      *if_group = &counters.if_group;
    mesa_port_ethernet_like_counters_t *elike = &counters.ethernet_like;
    mesa_port_prio_counters_t          *prio;
    mesa_bool_t                         first = 1;
    char                                buf[32];
    uint32_t                            rmon_frame_max =
        (mesa_capability(NULL, MESA_CAP_MISC_CHIP_FAMILY) == MESA_CHIP_FAMILY_CARACAL ? 1526
                                                                                      : 1518);
    port_cli_req_t *mreq = req->module_req;

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        // Do only change setting for ports in the port list
        if (req->port_list[uport] == 0) {
            continue;
        }
        /* Handle 'clear' command */
        if (mreq->clear) {
            mesa_port_counters_clear(NULL, iport);
            continue;
        }

        /* Get counters */
        if (mesa_port_counters_get(NULL, iport, &counters) != MESA_RC_OK)
            continue;

        /* Handle 'packet' command */
        if (mreq->packets) {
            cli_cmd_stat_port(uport, &first, "Packets", rmon->rx_etherStatsPkts,
                              rmon->tx_etherStatsPkts);
            continue;
        }

        /* Handle 'bytes' command */
        if (mreq->bytes) {
            cli_cmd_stat_port(uport, &first, "Octets", rmon->rx_etherStatsOctets,
                              rmon->tx_etherStatsOctets);
            continue;
        }

        /* Handle 'errors' command */
        if (mreq->errors) {
            cli_cmd_stat_port(uport, &first, "Errors", if_group->ifInErrors, if_group->ifOutErrors);
            continue;
        }

        /* Handle 'discards' command */
        if (mreq->discards) {
            cli_cmd_stat_port(uport, &first, "Discards", if_group->ifInDiscards,
                              if_group->ifOutDiscards);
            continue;
        }

        /* Handle default command */
        cli_printf("%sPort %u Statistics:\n\n", first ? "" : "\n", uport);
        first = 0;
        cli_cmd_stats("Packets", "", rmon->rx_etherStatsPkts, rmon->tx_etherStatsPkts);
        cli_cmd_stats("Octets", "", rmon->rx_etherStatsOctets, rmon->tx_etherStatsOctets);
        cli_cmd_stats("Unicast", "", if_group->ifInUcastPkts, if_group->ifOutUcastPkts);
        cli_cmd_stats("Multicast", "", rmon->rx_etherStatsMulticastPkts,
                      rmon->tx_etherStatsMulticastPkts);
        cli_cmd_stats("Broadcast", "", rmon->rx_etherStatsBroadcastPkts,
                      rmon->tx_etherStatsBroadcastPkts);
        cli_cmd_stats("Pause", "", elike->dot3InPauseFrames, elike->dot3OutPauseFrames);
        cli_printf("\n");
        cli_cmd_stats("64", "", rmon->rx_etherStatsPkts64Octets, rmon->tx_etherStatsPkts64Octets);
        cli_cmd_stats("65-127", "", rmon->rx_etherStatsPkts65to127Octets,
                      rmon->tx_etherStatsPkts65to127Octets);
        cli_cmd_stats("128-255", "", rmon->rx_etherStatsPkts128to255Octets,
                      rmon->tx_etherStatsPkts128to255Octets);
        cli_cmd_stats("256-511", "", rmon->rx_etherStatsPkts256to511Octets,
                      rmon->tx_etherStatsPkts256to511Octets);
        cli_cmd_stats("512-1023", "", rmon->rx_etherStatsPkts512to1023Octets,
                      rmon->tx_etherStatsPkts512to1023Octets);
        sprintf(buf, "1024-%u", rmon_frame_max);
        cli_cmd_stats(buf, "", rmon->rx_etherStatsPkts1024to1518Octets,
                      rmon->tx_etherStatsPkts1024to1518Octets);
        sprintf(buf, "%u-    ", rmon_frame_max + 1);
        cli_cmd_stats(buf, "", rmon->rx_etherStatsPkts1519toMaxOctets,
                      rmon->tx_etherStatsPkts1519toMaxOctets);
        cli_printf("\n");

        // The priority queues does not apply to the host interface
        for (i = 0; i < MESA_PRIO_CNT; i++) {
            prio = &counters.prio[i];
            sprintf(buf, "Packets_%u", i);
            cli_cmd_stats(buf, "", prio->rx, prio->tx);
        }
        cli_printf("\n");

        cli_cmd_stats("Drops", "", rmon->rx_etherStatsDropEvents, rmon->tx_etherStatsDropEvents);
        if (mesa_capability(NULL, MESA_CAP_PORT_CNT_ETHER_LIKE)) {
            cli_cmd_stats("CRC/Alignment", "Late Collisions", rmon->rx_etherStatsCRCAlignErrors,
                          elike->dot3StatsLateCollisions);
            cli_cmd_stats("Symbol", "Excessive Coll.", elike->dot3StatsSymbolErrors,
                          elike->dot3StatsExcessiveCollisions);
            cli_cmd_stats("Undersize", "Carrier Sense", rmon->rx_etherStatsUndersizePkts,
                          elike->dot3StatsCarrierSenseErrors);
        } else {
            cli_cmd_stats("CRC/Alignment", "Late/Exc. Coll.", rmon->rx_etherStatsCRCAlignErrors,
                          if_group->ifOutErrors);
            cli_cmd_stats("Undersize", NULL, rmon->rx_etherStatsUndersizePkts, 0);
        }
        cli_cmd_stats("Oversize", NULL, rmon->rx_etherStatsOversizePkts, 0);
        cli_cmd_stats("Fragments", NULL, rmon->rx_etherStatsFragments, 0);
        cli_cmd_stats("Jabbers", NULL, rmon->rx_etherStatsJabbers, 0);
        cli_cmd_stats("Filtered", NULL, counters.bridge.dot1dTpPortInDiscards, 0);
    } /* Port loop */
}

static void dynamic_phy_setup(mesa_port_no_t port_no)
{
    mepa_reset_param_t phy_reset = {};
    mepa_conf_t        phy_conf = {};
    mesa_rc            rc;

    // Pre reset PHY
    phy_reset.reset_point = MEPA_RESET_POINT_PRE;
    phy_reset.media_intf = MESA_PHY_MEDIA_IF_CU;
    rc = (meba_phy_reset(meba_global_inst, port_no, &phy_reset));
    if (rc == MESA_RC_NOT_IMPLEMENTED || rc == MESA_RC_ERR_PHY_BASE_NO_NOT_FOUND ||
        rc == MESA_RC_OK) {
        // We don't care if its not implemented (third party) or if its not the
        // base port (only one of them is)
    } else {
        T_E("meba_pre_phy_reset(%u) failed: %d", port_no, rc);
    }

    // Normal reset PHY
    phy_reset.reset_point = MEPA_RESET_POINT_DEFAULT;
    rc = (meba_phy_reset(meba_global_inst, port_no, &phy_reset));
    if (rc == MESA_RC_NOT_IMPLEMENTED || rc == MESA_RC_OK) {
        // We don't care if its not implemented (third party)
    } else {
        T_E("meba_phy_reset(%u) failed: %d", port_no, rc);
    }

    // Setup PHY to default
    phy_conf.speed = MESA_SPEED_AUTO;
    phy_conf.admin.enable = TRUE;
    if (meba_phy_conf_set(meba_global_inst, port_no, &phy_conf) != MESA_RC_OK) {
        T_E("meba_phy_conf_set(%u) failed", port_no);
        return;
    }
}

static void cli_cmd_deb_port_dynamic(cli_req_t *req)
{
    mesa_port_no_t   uport, iport;
    port_entry_t    *entry;
    mesa_bool_t      first = TRUE, phy_probed = FALSE;
    port_cli_req_t  *mreq = req->module_req;
    mesa_port_conf_t conf;
    mepa_phy_info_t  phy_id;
    uint32_t         dyna_group_set = 0;
    char             capa[100] = {}, *p;
    char             bw_buf[20];
    uint32_t port_cnt = MEBA_WRAP(meba_capability, meba_global_inst, MEBA_CAP_BOARD_PORT_COUNT);
    uint32_t port_max_cnt = mesa_port_cnt(NULL);
    mesa_port_map_t map[port_max_cnt];

    if (mesa_port_map_get(NULL, port_cnt, map) != MESA_RC_OK) {
        cli_printf("Error:Could not get port map");
    }

    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }
        entry = &port_table[iport];
        if (!mreq->force) {
            if (!(entry->meba.cap & MEBA_PORT_CAP_DYNAMIC)) {
                continue;
            }
        }

        if (mesa_port_conf_get(NULL, iport, &conf) != MESA_RC_OK) {
            cli_printf("Error: mesa_port_conf_get(%u) failed", iport);
            return;
        }

        if (req->set) {
            if (!mreq->force) {
                if (((mreq->speed == MESA_SPEED_2500M) &&
                     !(entry->meba.cap & MEBA_PORT_CAP_2_5G_FDX)) ||
                    ((mreq->speed == MESA_SPEED_10G) &&
                     !(entry->meba.cap & MEBA_PORT_CAP_10G_FDX))) {
                    cli_printf("Speed not supported\n");
                    return;
                }
            }
            conf.speed = mreq->speed;
            if (mreq->speed == MESA_SPEED_1G) {
                conf.if_type = MESA_PORT_INTERFACE_QSGMII;
            } else if (mreq->speed == MESA_SPEED_2500M) {
                conf.if_type = MESA_PORT_INTERFACE_QXGMII;
            } else if (mreq->speed == MESA_SPEED_10G || mreq->speed == MESA_SPEED_5G) {
                conf.if_type = MESA_PORT_INTERFACE_SFI;
            }

            if (mesa_port_conf_set(NULL, iport, &conf) != MESA_RC_OK) {
                cli_printf("Error: mesa_port_conf_set(%u) failed %d\n", iport);
            }

            dyna_group_set = entry->meba.map.chip_port / 4;
        } else {
            if (first) {
                cli_table_header(
                    "Port  chip-port  Group  Interface  Poll?  Phy?     Capability     Max-bw");
                first = 0;
            }

            if ((meba_phy_info_get(meba_global_inst, iport, &phy_id)) == MESA_RC_OK) {
                phy_probed = TRUE;
            } else {
                phy_probed = FALSE;
            }
            p = &capa[0];
            p += sprintf(p, "%s", entry->meba.cap & MEBA_PORT_CAP_1G_FDX ? "1G" : "");
            p += sprintf(p, "%s", entry->meba.cap & MEBA_PORT_CAP_2_5G_FDX ? " 2G5" : "");
            p += sprintf(p, "%s", entry->meba.cap & MEBA_PORT_CAP_5G_FDX ? " 5G" : "");
            p += sprintf(p, "%s", entry->meba.cap & MEBA_PORT_CAP_10G_FDX ? " 10G" : "");

            sprintf(&bw_buf[0], "%-8s",
                    map[iport].max_bw == MESA_BW_1G     ? "BW-1G"
                    : map[iport].max_bw == MESA_BW_2G5  ? "BW-2G5"
                    : map[iport].max_bw == MESA_BW_5G   ? "BW-5G"
                    : map[iport].max_bw == MESA_BW_10G  ? "BW-10G"
                    : map[iport].max_bw == MESA_BW_25G  ? "BW-25G"
                    : map[iport].max_bw == MESA_BW_40G  ? "BW-40G"
                    : map[iport].max_bw == MESA_BW_NONE ? "BW-None"
                                                        : "N/A");

            cli_printf("%-6u%-11d%-7d%-11s%-7s%-9s%-15s%-10s\n", uport, entry->meba.map.chip_port,
                       entry->meba.map.chip_port / 4, mesa_port_if2txt(conf.if_type),
                       entry->valid ? "Yes" : "No", phy_probed ? "Yes" : "No-Phy", capa, bw_buf);
        }
    }

    // Now handle the phys (if they exist)
    // Based on what occured above, the phys need to be removed or added to/from
    // the meba driver
    if (req->set) {

        for (iport = 0; iport < port_cnt; iport++) {
            entry = &port_table[iport];

            if (!mreq->force) {
                // If port has not dynamic CAP or phy CAP then skip
                if (!(entry->meba.cap & MEBA_PORT_CAP_DYNAMIC) ||
                    (!(entry->meba.cap & MEBA_PORT_CAP_COPPER))) {
                    continue;
                }
            }

            // Only handle the dynamic group from above
            if (dyna_group_set != entry->meba.map.chip_port / 4) {
                continue;
            }

            if (mesa_port_conf_get(NULL, iport, &conf) != MESA_RC_OK) {
                cli_printf("Error: mesa_port_conf_get (%u) failed", iport);
                return;
            }

            // Phys are added
            if (conf.if_type == MESA_PORT_INTERFACE_QSGMII ||
                conf.if_type == MESA_PORT_INTERFACE_QXGMII) {
                if (meba_global_inst->phy_devices[iport] == NULL) {
                    MEBA_WRAP(meba_reset, meba_global_inst, MEBA_PHY_INITIALIZE);
                    cli_printf("Re-initilize (probe) phys instances - done\n");
                }
                // Reset and setup phy
                dynamic_phy_setup(iport);

            } else {
                // Phys are removed
                if (meba_global_inst->phy_devices[iport] != NULL) {
                    if (meba_phy_delete(meba_global_inst, iport) != MESA_RC_OK) {
                        cli_printf("Error: Could not delete phy instance %d\n", iport);
                    }
                    cli_printf("Phy %d instance deleted\n", iport);
                }
            }
            if (conf.if_type == MESA_PORT_INTERFACE_NO_CONNECTION) {
                entry->valid = FALSE;
            } else {
                entry->valid = TRUE;
            }
        }
    }
}

static void cli_cmd_phy_dump(cli_req_t *req)
{
    uint32_t                port_cnt = mesa_port_cnt(NULL);
    mesa_port_no_t          iport, uport;
    const mepa_debug_info_t info = {};

    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }

        if (meba_global_inst->phy_devices[iport] == NULL) {
            continue;
        }

        if (mepa_debug_info_dump(meba_global_inst->phy_devices[iport], cli_printf, &info) ==
            MESA_RC_NOT_IMPLEMENTED) {
            printf("Phy:%d not implemented\n", iport);
        }
    }
}

static void cli_cmd_phy_sqi(cli_req_t *req)
{
    mesa_rc        rc;
    uint32_t       sqi;
    mesa_port_no_t iport, uport;
    mesa_bool_t    first = TRUE;
    uint32_t       port_cnt = mesa_port_cnt(NULL);

    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0 || meba_global_inst->phy_devices[iport] == NULL) {
            continue;
        }

        rc = meba_phy_sqi_read(meba_global_inst, iport, &sqi);
        if (rc != MESA_RC_OK) {
            cli_printf("Port %u: %s\n", uport,
                       rc == MESA_RC_NOT_IMPLEMENTED ? "SQI not supported"
                                                     : "SQI read failed (link down?)");
            continue;
        }

        if (first) {
            cli_table_header("Port SQI");
            first = FALSE;
        }
        cli_printf("Port %u: %u\n", uport, sqi);
    }
}

static void cli_cmd_phy_temp(cli_req_t *req)
{
    uint32_t       port_cnt = mesa_port_cnt(NULL);
    mesa_port_no_t iport, uport;
    mesa_bool_t    first = TRUE;
    int16_t        temp;
    mesa_rc        rc;

    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }

        // Skip ports without a PHY, otherwise every such port reports
        // "not supported"
        if (meba_global_inst->phy_devices[iport] == NULL) {
            continue;
        }

        rc = meba_phy_chip_temp_get(meba_global_inst, iport, &temp);
        if (rc != MESA_RC_OK) {
            cli_printf("Port %u: %s\n", uport,
                       rc == MESA_RC_NOT_IMPLEMENTED ? "temperature not supported"
                                                     : "temperature read failed");
            continue;
        }

        if (first) {
            cli_table_header("Port  Temperature");
            first = FALSE;
        }
        cli_printf("%-6u%d (C)\n", uport, temp);
    }
}

static void cli_cmd_phy_trace(cli_req_t *req)
{
    uint32_t        port_cnt = mesa_port_cnt(NULL);
    mesa_port_no_t  iport, uport;
    port_cli_req_t *mreq = req->module_req;
    mepa_conf_t     conf;

    if (!mreq->trace_set) {
        cli_printf("usage: Debug phy trace <port_list> [short|medium|long|custom]\n");
        return;
    }
    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0)
            continue;
        if (meba_global_inst->phy_devices[iport] == NULL)
            continue;
        if (meba_phy_conf_get(meba_global_inst, iport, &conf) != MESA_RC_OK) {
            cli_printf("port %u: meba_phy_conf_get failed\n", uport);
            continue;
        }
        conf.conf_10g.h_media = mreq->trace_media;
        if (meba_phy_conf_set(meba_global_inst, iport, &conf) != MESA_RC_OK) {
            cli_printf("port %u: meba_phy_conf_set failed\n", uport);
            continue;
        }
    }
}

static const char *phy10g_mode_txt(phy10g_oper_mode_t m)
{
    switch (m) {
    case MEPA_PHY_LAN_MODE:      return "lan (10G)";
    case MEPA_PHY_1G_MODE:       return "1g non-repeater";
    case MEPA_PHY_REPEATER_MODE: return "repeater";
    default:                     return "?";
    }
}

static void cli_cmd_deb_port_10g_mode(cli_req_t *req)
{
    port_cli_req_t *mreq = req->module_req;
    mesa_port_no_t  uport, iport;
    mepa_conf_t     conf;
    mepa_phy_info_t info;
    mesa_bool_t     first = TRUE;

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }

        if (meba_phy_info_get(meba_global_inst, iport, &info) != MEPA_RC_OK) {
            if (!(info.cap & MEPA_CAP_SPEED_MASK_10G)) {
                continue; /* not a 10G PHY — command does not apply */
            }
        }

        if (meba_phy_conf_get(meba_global_inst, iport, &conf) != MESA_RC_OK) {
            cli_printf("Port %u: meba_phy_conf_get failed\n", uport);
            continue;
        }

        if (req->set) {
            phy10g_oper_mode_t old = conf.conf_10g.oper_mode;
            conf.conf_10g.oper_mode = mreq->oper_mode_10g;
            cli_printf("Port %u: oper_mode %s -> %s\n", uport, phy10g_mode_txt(old),
                       phy10g_mode_txt(mreq->oper_mode_10g));
            if (meba_phy_conf_set(meba_global_inst, iport, &conf) != MESA_RC_OK) {
                cli_printf("Port %u: meba_phy_conf_set FAILED\n", uport);
                continue;
            }
        } else {
            if (first) {
                cli_table_header("Port  Oper Mode");
                first = FALSE;
            }
            cli_printf("%-6u%s\n", uport, phy10g_mode_txt(conf.conf_10g.oper_mode));
        }
    }
}

static const char *link_id_txt(mepa_link_id_t link)
{
    switch (link) {
    case MESA_LINK_ID_SWITCH:   return "switch";
    case MESA_LINK_ID_PHY_HOST: return "phy-host";
    case MESA_LINK_ID_PHY_LINE: return "phy-line";
    default:                    return "unknown";
    }
}

static const char *tunable_type_txt(mepa_tunable_type_t type)
{
    switch (type) {
    case MESA_TUNABLE_TX_AMPL:           return "tx-ampl";
    case MESA_TUNABLE_RGMII_RX_CLK_SKEW: return "rx-clk-skew";
    case MESA_TUNABLE_RGMII_TX_CLK_SKEW: return "tx-clk-skew";
    default:                             return "unknown";
    }
}

/* Set or show a PHY tunable. Tunables are not wrapped by MEBA, so the MEPA
 * device is used directly, the same way cli_cmd_phy_dump does. */
static void cli_cmd_port_tunable(cli_req_t *req)
{
    uint32_t            port_cnt = mesa_port_cnt(NULL);
    mesa_port_no_t      iport, uport;
    port_cli_req_t     *mreq = req->module_req;
    mepa_link_id_t      link = (mepa_link_id_t)mreq->link_id;
    mepa_tunable_type_t type = (mepa_tunable_type_t)mreq->tunable_type;
    mesa_bool_t         first = TRUE;
    mepa_tunable_t      tunable = {};
    mesa_rc             rc;

    /* Tunables are a PHY API, so only the PHY sides are handled here.
     * MESA_LINK_ID_SWITCH does not address a PHY at all. */
    if ((link != MESA_LINK_ID_PHY_HOST) && (link != MESA_LINK_ID_PHY_LINE)) {
        cli_printf("Link id %u (%s) does not address a PHY\n", link, link_id_txt(link));
        return;
    }

    for (iport = 0; iport < port_cnt; iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }

        if (meba_global_inst->phy_devices[iport] == NULL) {
            continue;
        }

        if (req->set) {
            tunable.link_id = link;
            tunable.type = type;
            tunable.val = mreq->tunable_val;

            rc = mepa_tunable_bulk_set(meba_global_inst->phy_devices[iport], 1, &tunable);
            if (rc != MESA_RC_OK) {
                cli_printf("Port %u: %s %s set failed (%s)\n", uport, link_id_txt(link),
                           tunable_type_txt(type),
                           rc == MESA_RC_NOT_IMPLEMENTED ? "not implemented" : "error");
            }
        } else {
            uint32_t val = 0;

            rc = mepa_tunable_get(meba_global_inst->phy_devices[iport], link, type, &val);
            if (rc != MESA_RC_OK) {
                cli_printf("Port %u: %s %s get failed (%s)\n", uport, link_id_txt(link),
                           tunable_type_txt(type),
                           rc == MESA_RC_NOT_IMPLEMENTED ? "not implemented" : "error");
                continue;
            }
            if (first) {
                cli_table_header("Port  Link-Id   Tunable   Value");
                first = FALSE;
            }
            cli_printf("%-6u%-10s%-10s%u\n", uport, link_id_txt(link), tunable_type_txt(type), val);
        }
    }
}

static cli_cmd_t cli_cmd_table[] = {
    {"Port State [<port_list>] [enable|disable]", "Set or show the port administrative state",
     cli_cmd_port_state},
    {"Port Mode [<port_list>] [10hdx|10fdx|100hdx|100fdx|1000fdx|2500|5g|10g|25g|auto]",
     "Set or show the port speed and duplex mode", cli_cmd_port_mode},
    {"Port Advertisement [<port_list>] [hdx|fdx|10|100|1000|2500|5g|10g] [enable|disable]",
     "Set or show the advertised speed and duplex mode", cli_cmd_port_adv},
    {"Port Flow Control [<port_list>] [enable|disable]", "Set or show the port flow control mode",
     cli_cmd_port_flow_control},
    {"Port MaxFrame [<port_list>] [<max_frame>]", "Set or show the port maximum frame size",
     cli_cmd_port_max_frame},
    {"Port Role [<port_list>] [master|slave|auto]", "Set or show the port master/slave role",
     cli_cmd_port_role},
    {"Port Statistics [<port_list>] [clear|packets|bytes|errors|discards]", "Show port statistics",
     cli_cmd_port_stats},
    {
     "Port NPI [<port_no>] [enable|disable]", "Enable/disable NPI port",
     cli_cmd_port_npi, },
    {"Port Loopback [<port_list>] [near-end|far-end|facility|equipment] [switch|phy] [enable|disable]",
     "Set or show the port loopback mode", cli_cmd_port_loopback},
    {"Debug Port PRBS [<port_list>] [enable|disable] [err-inj] [prbs31|prbs23|prbs15|prbs7]",
     "PRBS test settings", cli_cmd_deb_port_prbs},
    {"Debug Port cable [<port_list>] [optical|dac-1m|dac-2m|dac-3m|dac-5m]",
     "Set or show the port forwarding mode", cli_cmd_port_cable},
    {"Debug Port Capabilities [<port_list>] [compact]", "Show port capabilities", cli_cmd_port_cap},
    {"Debug Port Polling [enable|disable]", "Set or show the port polling mode",
     cli_cmd_port_polling},
    {"Debug Port dynamic [<port_list>] [1000fdx|2500|5g|10g] [force]", "Dynamic port mode setting",
     cli_cmd_deb_port_dynamic},
    {"Debug SFP [<port_list>] [full]", "Shows all detected SFPs", cli_cmd_sfp_dump},
    {"Debug phy scan [ctrl0|ctrl1|ctrl2|ctrl3]", "Shows all detected phys (over all controllers)",
     cli_cmd_phy_scan},
    {"Debug phy id", "Shows all probed phys", cli_cmd_phy_id},
    {"Debug phy dump [<port_list>]", "Dumps debug info for phy", cli_cmd_phy_dump},
    {"Debug phy temp [<port_list>]", "Shows the chip temperature of the phy", cli_cmd_phy_temp},
    {"Debug phy sqi [<port_list>]", "Shows the signal quality index (SQI) of the phy",
     cli_cmd_phy_sqi},
    {"Debug phy trace [<port_list>] [short|medium|long|custom]",
     "Set SerDes trace-length tuning profile", cli_cmd_phy_trace},
    {"Debug Port 10G oper-mode [<port_list>] [lan|1g|repeater]",
     "Get or set 10G PHY operating mode (lan=10G, 1g=non-repeater, repeater)", cli_cmd_deb_port_10g_mode},
    {"Debug Port Tunable [<port_list>] <link_id> <tunable> [<tunable_val>]",
     "Set or show a PHY tunable", cli_cmd_port_tunable},
};

static int cli_parm_max_frame(cli_req_t *req)
{
    port_cli_req_t *mreq = req->module_req;
    return cli_parm_u32(req, &mreq->max_length, MESA_MAX_FRAME_LENGTH_STANDARD,
                        mesa_capability(NULL, MESA_CAP_PORT_FRAME_LENGTH_MAX));
}

static int cli_parm_link_id(cli_req_t *req)
{
    port_cli_req_t *mreq = req->module_req;
    return cli_parm_u32(req, &mreq->link_id, 0, MESA_LINK_ID_LAST - 1);
}

static int cli_parm_tunable(cli_req_t *req)
{
    port_cli_req_t *mreq = req->module_req;
    return cli_parm_u32(req, &mreq->tunable_type, 0, MESA_TUNABLE_LAST - 1);
}

static int cli_parm_tunable_val(cli_req_t *req)
{
    port_cli_req_t *mreq = req->module_req;
    /* The value goes straight into the PHY, so the range is driver specific.
     * VSC8574 TX_AMPL is 4 bits, other drivers may accept more. */
    return cli_parm_u32(req, &mreq->tunable_val, 0, 0xff);
}

static int cli_parm_keyword(cli_req_t *req)
{
    const char     *found;
    port_cli_req_t *mreq = req->module_req;

    if ((found = cli_parse_find(req->cmd, req->stx)) == NULL)
        return 1;

    if (!strncasecmp(found, "auto", 4))
        mreq->auto_keyword = 1;
    else if (!strncasecmp(found, "bytes", 5))
        mreq->bytes = 1;
    else if (!strncasecmp(found, "clear", 5))
        mreq->clear = 1;
    else if (!strncasecmp(found, "compact", 7))
        mreq->compact = 1;
    else if (!strncasecmp(found, "force", 5))
        mreq->force = 1;
    else if (!strncasecmp(found, "discards", 8))
        mreq->discards = 1;
    else if (!strncasecmp(found, "errors", 6))
        mreq->errors = 1;
    else if (!strncasecmp(found, "packets", 7))
        mreq->packets = 1;
    else if (!strncasecmp(found, "10hdx", 5))
        mreq->speed = MESA_SPEED_10M;
    else if (!strncasecmp(found, "10fdx", 5)) {
        mreq->speed = MESA_SPEED_10M;
        mreq->fdx = 1;
    } else if (!strncasecmp(found, "100hdx", 6))
        mreq->speed = MESA_SPEED_100M;
    else if (!strncasecmp(found, "100fdx", 6)) {
        mreq->speed = MESA_SPEED_100M;
        mreq->fdx = 1;
    } else if (!strncasecmp(found, "1000fdx", 7)) {
        mreq->speed = MESA_SPEED_1G;
        mreq->fdx = 1;
    } else if (!strncasecmp(found, "2500", 4)) {
        mreq->speed = MESA_SPEED_2500M;
        mreq->fdx = 1;
        mreq->adv_dis = MEPA_ADV_DIS_2500M;
    } else if (!strncasecmp(found, "5g", 2)) {
        mreq->speed = MESA_SPEED_5G;
        mreq->fdx = 1;
        mreq->adv_dis = MEPA_ADV_DIS_5G;
    } else if (!strncasecmp(found, "10g", 3)) {
        mreq->speed = MESA_SPEED_10G;
        mreq->fdx = 1;
        mreq->adv_dis = MEPA_ADV_DIS_10G;
    } else if (!strncasecmp(found, "25g", 3)) {
        mreq->speed = MESA_SPEED_25G;
        mreq->fdx = 1;
    } else if (!strncasecmp(found, "equipment", 9)) {
        mreq->equipment = 1;
    } else if (!strncasecmp(found, "facility", 8)) {
        mreq->facility = 1;
    } else if (!strncasecmp(found, "far-end", 7)) {
        mreq->far_end = 1;
    } else if (!strncasecmp(found, "near-end", 8)) {
        mreq->near_end = 1;
    } else if (!strncasecmp(found, "switch", 6)) {
        mreq->lb_switch = 1;
    } else if (!strncasecmp(found, "phy", 3)) {
        mreq->lb_phy = 1;
    } else if (!strncasecmp(found, "optical", 7)) {
        mreq->optical = 1;
    } else if (!strncasecmp(found, "dac-1m", 6)) {
        mreq->dac1m = 1;
    } else if (!strncasecmp(found, "dac-2m", 6)) {
        mreq->dac2m = 1;
    } else if (!strncasecmp(found, "dac-3m", 6)) {
        mreq->dac3m = 1;
    } else if (!strncasecmp(found, "dac-5m", 6)) {
        mreq->dac5m = 1;
    } else if (!strncasecmp(found, "full", 4)) {
        mreq->full = 1;
    } else if (!strncasecmp(found, "hdx", 3)) {
        mreq->adv_dis = MEPA_ADV_DIS_HDX;
    } else if (!strncasecmp(found, "fdx", 3)) {
        mreq->adv_dis = MEPA_ADV_DIS_FDX;
    } else if (!strncasecmp(found, "1000", 4)) {
        mreq->adv_dis = MEPA_ADV_DIS_1G;
    } else if (!strncasecmp(found, "100", 3)) {
        mreq->adv_dis = MEPA_ADV_DIS_100M;
    } else if (!strncasecmp(found, "10", 2)) {
        mreq->adv_dis = MEPA_ADV_DIS_10M;
    } else if (!strncasecmp(found, "ctrl0", 5)) {
        mreq->ctrl0 = 1;
    } else if (!strncasecmp(found, "ctrl1", 5)) {
        mreq->ctrl1 = 1;
    } else if (!strncasecmp(found, "ctrl2", 5)) {
        mreq->ctrl2 = 1;
    } else if (!strncasecmp(found, "ctrl3", 5)) {
        mreq->ctrl3 = 1;
    } else if (!strncasecmp(found, "prbs31", 6)) {
        mreq->prbs_test_pattern = MESA_PORT_SERDES_PATTERN_PRBS31;
    } else if (!strncasecmp(found, "prbs23", 6)) {
        mreq->prbs_test_pattern = MESA_PORT_SERDES_PATTERN_PRBS23;
    } else if (!strncasecmp(found, "prbs15", 6)) {
        mreq->prbs_test_pattern = MESA_PORT_SERDES_PATTERN_PRBS15;
    } else if (!strncasecmp(found, "prbs7", 5)) {
        mreq->prbs_test_pattern = MESA_PORT_SERDES_PATTERN_PRBS7;
    } else if (!strncasecmp(found, "err-inj", 7)) {
        mreq->err_inj = 1;
    } else if (!strncasecmp(found, "lan", 3)) {
        mreq->oper_mode_10g = MEPA_PHY_LAN_MODE;
    } else if (!strncasecmp(found, "repeater", 8)) {
        mreq->oper_mode_10g = MEPA_PHY_REPEATER_MODE;
    } else if (!strncasecmp(found, "1g", 2)) {
        mreq->oper_mode_10g = MEPA_PHY_1G_MODE;
    } else if (!strncasecmp(found, "short", 5)) {
        mreq->trace_media = MEPA_MEDIA_TYPE_DAC;
        mreq->trace_set = 1;
    } else if (!strncasecmp(found, "medium", 6)) {
        mreq->trace_media = MEPA_MEDIA_TYPE_DAC2M;
        mreq->trace_set = 1;
    } else if (!strncasecmp(found, "long", 4)) {
        mreq->trace_media = MEPA_MEDIA_TYPE_DAC3M;
        mreq->trace_set = 1;
    } else if (!strncasecmp(found, "custom", 6)) {
        mreq->trace_media = MEPA_MEDIA_TYPE_NONE;
        mreq->trace_set = 1;
    } else if (!strncasecmp(found, "master", 6)) {
        mreq->man_neg = MEPA_MANUAL_NEG_REF;
    } else if (!strncasecmp(found, "slave", 5)) {
        mreq->man_neg = MEPA_MANUAL_NEG_CLIENT;
    } else {
        cli_printf("no match: %s\n", found);
    }
    return 0;
}

static cli_parm_t cli_parm_table[] = {
    {"lan|1g|repeater",
     "lan        : 10G LAN mode\n"
     "1g         : 1G non-repeater mode (Line/Host MAC + MACsec/1588 engaged)\n"
     "repeater   : Bit-level SerDes repeater (PHY features bypassed)\n"
     "(default: Show current oper mode)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"10hdx|10fdx|100hdx|100fdx|1000fdx|2500|5g|10g|25g|auto",
     "10hdx      : 10 Mbps, half duplex\n"
     "10fdx      : 10 Mbps, full duplex\n"
     "100hdx     : 100 Mbps, half duplex\n"
     "100fdx     : 100 Mbps, full duplex\n"
     "1000fdx    : 1 Gbps, full duplex\n"
     "2500       : 2.5 Gbps, full duplex\n"
     "5g         : 5 Gbps, full duplex\n"
     "10g        : 10 Gbps, full duplex\n"
     "25g        : 25 Gbps, full duplex\n"
     "auto       : Auto negotiation of speed and duplex\n"
     "(default: Show configured and current mode)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"hdx|fdx|10|100|1000|2500|5g|10g",
     "hdx        : Half duplex (10/100 Mbps)\n"
     "fdx        : Full duplex (10/100 Mbps)\n"
     "10         : 10 Mbps\n"
     "100        : 100 Mbps\n"
     "1000       : 1 Gbps\n"
     "2500       : 2.5 Gbps\n"
     "5g         : 5 Gbps\n"
     "10g        : 10 Gbps\n"
     "(default: Show advertisements)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"clear|packets|bytes|errors|discards",
     "clear      : Clear port statistics\n"
     "packets    : Show packet statistics\n"
     "bytes      : Show byte statistics\n"
     "errors     : Show error statistics\n"
     "discards   : Show discard statistics\n"
     "(default: Show all port statistics)", CLI_PARM_FLAG_NO_TXT, cli_parm_keyword},
    {"master|slave|auto",
     "master     : Configure the PHY as master\n"
     "slave      : Configure the PHY as slave\n"
     "auto       : Let the auto-negotiation decide the role\n"
     "(default: Show role)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"short|medium|long|custom",
     "short      : Tx+Rx EQ preset for short trace\n"
     "medium     : Tx+Rx EQ preset for medium trace\n"
     "long       : Tx+Rx EQ preset for long trace\n"
     "custom     : Honour explicit Tx/Rx tap values currently configured", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"<max_frame>", "Port maximum frame size, default: Show maximum frame size",
     CLI_PARM_FLAG_NONE | CLI_PARM_FLAG_SET, cli_parm_max_frame},
    {"<link_id>",
     "Link id (mesa_link_id_t):\n"
     "0          : switch\n"
     "1          : PHY host (MAC) side\n"
     "2          : PHY line (media) side", CLI_PARM_FLAG_NONE, cli_parm_link_id},
    {"<tunable>",
     "Tunable type (mesa_tunable_type_t):\n"
     "0          : Tx amplitude\n"
     "1          : RGMII RX clock pad skew (link_id 1)\n"
     "2          : RGMII TX clock pad skew (link_id 1)", CLI_PARM_FLAG_NONE, cli_parm_tunable},
    {"<tunable_val>", "Tunable value written directly into the PHY, default: Show current value",
     CLI_PARM_FLAG_NONE | CLI_PARM_FLAG_SET, cli_parm_tunable_val},
    {"near-end|far-end|facility|equipment",
     "near-end   : Loopback from Tx to Rx in PHY\n"
     "far-end    : Loopback from Rx to Tx in PHY\n"
     "equipment  : Loopback from Tx to Rx in SerDes\n"
     "facility   : Loopback from Rx to Tx in SerDes\n"
     "(default: Show loopback mode)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"switch|phy",
     "switch     : Apply loopback to the switch (SerDes)\n"
     "phy        : Apply loopback to the PHY\n"
     "(default: Apply to both switch and PHY)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"prbs31|prbs23|prbs15|prbs7",
     "PRBS31 : x^31 + x^28 + 1\n"
     "PRBS23 : x^23 + x^18 + 1\n"
     "PRBS15 : x^15 + x^14 + 1\n"
     "PRBS7  : x^7  + x^6  + 1\n"
     "(default: PRBS7 : x^7  + x^6  + 1)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"err-inj", "Inject errors into the transmitted PRBS sequence (one-shot burst)",
     CLI_PARM_FLAG_NONE, cli_parm_keyword},
    {"optical|dac-1m|dac-2m|dac-3m|dac-5m",
     "optical    : Optical/fiber cable\n"
     "dac-1m     : 1m DAC\n"
     "dac-2m     : 2m DAC\n"
     "dac-3m     : 3m DAC\n"
     "dac-5m     : 5m DAC\n", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"compact", "Show compact view", CLI_PARM_FLAG_NONE, cli_parm_keyword},
    {"full", "Show all", CLI_PARM_FLAG_NONE, cli_parm_keyword, cli_cmd_sfp_dump},
    {"1000fdx|2500|5g|10g",
     "1000       : 1 Gbps\n"
     "2500       : 2.5 Gbps\n"
     "10g        : 5g Gbps\n"
     "10g        : 10 Gbps\n"
     "(default: Show dynamic settings)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
    {"force", "Force config even though capabilities are not there", CLI_PARM_FLAG_NONE,
     cli_parm_keyword},
    {"ctrl0|ctrl1|ctrl2|ctrl3",
     "ctrl0      : miim controller 0\n"
     "ctrl1      : miim controller 1\n"
     "ctrl2      : miim controller 2\n"
     "ctrl3      : miim controller 3\n"
     "(default: all controllers)", CLI_PARM_FLAG_NO_TXT | CLI_PARM_FLAG_SET, cli_parm_keyword},
};

static void port_cli_init(void)
{
    int i;

    /* Register commands */
    for (i = 0; i < sizeof(cli_cmd_table) / sizeof(cli_cmd_t); i++) {
        mscc_appl_cli_cmd_reg(&cli_cmd_table[i]);
    }

    /* Register parameters */
    for (i = 0; i < sizeof(cli_parm_table) / sizeof(cli_parm_t); i++) {
        mscc_appl_cli_parm_reg(&cli_parm_table[i]);
    }
}

/* ================================================================= *
 *  Initialization
 * ================================================================= */

static void port_init(meba_inst_t inst)
{
    uint32_t               port_cnt = mesa_capability(NULL, MESA_CAP_PORT_CNT);
    mesa_port_no_t         port_no;
    port_entry_t          *entry;
    mscc_appl_port_conf_t *pc;
    mesa_rc                rc;

    // Free old port table
    if (port_table != NULL) {
        free(port_table);
    }
    // Initialize ports
    if ((port_table = calloc(port_cnt, sizeof(*port_table))) == NULL) {
        T_E("port_table calloc() failed");
        return;
    }
    /* Store the meba inst globally */
    meba_global_inst = inst;

    /* Set front status LED */
    MEBA_WRAP(meba_status_led_set, inst, MEBA_LED_TYPE_FRONT, MEBA_LED_COLOR_GREEN);

    // Port reset
    MEBA_WRAP(meba_reset, inst, MEBA_PHY_INITIALIZE);
    // meba_reset() includes MEPA_RESET_POINT_PRE
    MEBA_WRAP(meba_reset, inst, MEBA_PORT_RESET);

    if (mesa_capability(NULL, MESA_CAP_PORT_CONF_BULK) && port_bulk_setup) {
        // Save port config to internal state
        if (mesa_port_conf_bulk_set(NULL, MESA_PORT_BULK_ENABLED) != MESA_RC_OK) {
            T_E("mesa_port_conf_bulk_set failed");
        }
    }

    for (port_no = 0; port_no < port_cnt; port_no++) {

        entry = &port_table[port_no];
        pc = &entry->conf;
        if (MEBA_WRAP(meba_port_entry_get, inst, port_no, &entry->meba) != MESA_RC_OK) {
            continue;
        }
        meba_port_cap_t cap = entry->meba.cap;
        entry->valid = 1;
        pc->admin.enable = 1;
        pc->fdx = 1;
        pc->max_length = MESA_MAX_FRAME_LENGTH_STANDARD;
        switch (entry->meba.mac_if) {
        case MESA_PORT_INTERFACE_100FX:
            entry->media_type = MSCC_PORT_TYPE_CU;
            pc->speed = MESA_SPEED_100M;
            break;
        case MESA_PORT_INTERFACE_SGMII_CISCO:
            if (cap & MEBA_PORT_CAP_COPPER) {
                entry->media_type = MSCC_PORT_TYPE_CU; // Indy phys
            } else {
                entry->media_type = MSCC_PORT_TYPE_SFP;
            }
            pc->speed = MESA_SPEED_1G;
            pc->autoneg = 1;
            break;
        case MESA_PORT_INTERFACE_XAUI:
        case MESA_PORT_INTERFACE_SFI:
            if (cap & MEBA_PORT_CAP_COPPER) {
                entry->media_type = MSCC_PORT_TYPE_CU; // AQR phys in SFI mode
            } else if (cap & MEBA_PORT_CAP_CU_BP) {
                entry->media_type = MSCC_PORT_TYPE_NONE;
            } else {
                entry->media_type = MSCC_PORT_TYPE_SFP;
            }
            pc->speed = (cap & MEBA_PORT_CAP_25G_FDX) ? MESA_SPEED_25G : MESA_SPEED_10G;
            pc->autoneg = ((cap & MEBA_PORT_CAP_NO_FORCE) ? 1 : 0);
            break;
        case MESA_PORT_INTERFACE_GMII:
        case MESA_PORT_INTERFACE_SGMII:
        case MESA_PORT_INTERFACE_SGMII_2G5:
        case MESA_PORT_INTERFACE_RGMII:
        case MESA_PORT_INTERFACE_RGMII_ID:
        case MESA_PORT_INTERFACE_RGMII_RXID:
        case MESA_PORT_INTERFACE_RGMII_TXID:
        case MESA_PORT_INTERFACE_QSGMII:
            entry->media_type = MSCC_PORT_TYPE_CU;
            pc->speed = (cap & MEBA_PORT_CAP_2_5G_FDX) ? MESA_SPEED_2500M : MESA_SPEED_1G;
            pc->autoneg = 1;
            pc->flow_control = 1;
            break;
        case MESA_PORT_INTERFACE_SERDES:
            entry->media_type = MSCC_PORT_TYPE_SFP;
            pc->speed = MESA_SPEED_1G;
            break;
        case MESA_PORT_INTERFACE_NO_CONNECTION:
        case MESA_PORT_INTERFACE_MASQUERADING:
            entry->media_type = MSCC_PORT_TYPE_NONE;
            pc->speed = MESA_SPEED_1G;
            break;
        case MESA_PORT_INTERFACE_QXGMII:
            entry->media_type = MSCC_PORT_TYPE_CU;
            pc->speed = MESA_SPEED_2500M;
            pc->autoneg = 1;
            break;
        case MESA_PORT_INTERFACE_VAUI:
            entry->media_type = MSCC_PORT_TYPE_SFP;
            pc->speed = MESA_SPEED_2500M;
            break;
        case MESA_PORT_INTERFACE_USXGMII:
            entry->media_type =
                (cap & MEBA_PORT_CAP_COPPER) ? MSCC_PORT_TYPE_CU : MSCC_PORT_TYPE_SFP;
            pc->speed = (cap & MEBA_PORT_CAP_10G_FDX)  ? MESA_SPEED_10G
                        : (cap & MEBA_PORT_CAP_5G_FDX) ? MESA_SPEED_5G
                                                       : MESA_SPEED_2500M;
            pc->autoneg = 1;
            break;
        case MESA_PORT_INTERFACE_OA3P:
            /* 10BASE-T1S via external PHY (e.g. LAN867A). Route through the CU
             * path so meba_phy_reset/meba_phy_conf_set reach the PHY driver. */
            entry->media_type = MSCC_PORT_TYPE_CU;
            pc->speed = MESA_SPEED_10M;
            pc->fdx = 0;
            break;
        case MESA_PORT_INTERFACE_INTERNAL_T1:
            /* Internal 100/1000BASE-T1 PHY; driver handled by chip-internal MEPA */
            entry->media_type = MSCC_PORT_TYPE_CU;
            pc->speed = (cap & MEBA_PORT_CAP_1G_FDX) ? MESA_SPEED_1G : MESA_SPEED_100M;
            pc->autoneg = 1;
            break;
        case MESA_PORT_INTERFACE_RMII:
            /* RMII: 10/100M only */
            entry->media_type = MSCC_PORT_TYPE_CU;
            pc->speed = MESA_SPEED_100M;
            break;
        default: T_E("unknown if_type on port %u", port_no); break;
        }
        if ((entry->media_type == MSCC_PORT_TYPE_CU) || (cap & MEBA_PORT_CAP_VTSS_10G_PHY)) {
            mepa_reset_param_t phy_reset = {};
            phy_reset.media_intf = MESA_PHY_MEDIA_IF_CU;
            phy_reset.reset_point = MEPA_RESET_POINT_DEFAULT;
            T_I("phy_reset: %u", port_no);
            rc = (meba_phy_reset(inst, port_no, &phy_reset));
            if (rc == MESA_RC_NOT_IMPLEMENTED || rc == MESA_RC_OK) {
                // Reset is not always implemented in e.g. third party phys
            } else {
                T_E("meba_phy_reset(%u) failed: %d", port_no, rc);
                continue;
            }
        } else {
            /* Disable Clause 37 per default */
            mesa_port_clause_37_control_t ctrl = {0};
            if (mesa_port_clause_37_control_set(NULL, port_no, &ctrl) != MESA_RC_OK) {
                T_E("mesa_port_clause_37_control_set(%u) failed", port_no);
            }
        }

        port_setup(port_no, FALSE, TRUE);

        // Post Mac configuration phy reset in case of Lan8814.
        if (entry->media_type == MSCC_PORT_TYPE_CU) {
            mepa_reset_param_t phy_reset = {};
            phy_reset.media_intf = MESA_PHY_MEDIA_IF_CU;
            phy_reset.reset_point = MEPA_RESET_POINT_POST_MAC;
            rc = (meba_phy_reset(inst, port_no, &phy_reset));
        }

        if (port_no == loop_port) { // This port is the active loop port
            cli_printf("Using port %u as loop-port\n", loop_port + 1);

            /* Enable injection header */
            mesa_port_ifh_t ifh_conf;
            ifh_conf.ena_inj_header = TRUE;
            ifh_conf.ena_xtr_header = FALSE;
            (void)mesa_port_ifh_conf_set(NULL, port_no, &ifh_conf);

            /* Force operational state up */
            mesa_port_state_set(NULL, port_no, 1);

            /* Disable CPU copy/redirect on loop port */
            mesa_packet_rx_port_conf_t packet_port_conf;
            if (mesa_packet_rx_port_conf_get(NULL, port_no, &packet_port_conf) == MESA_RC_OK) {
                int j;

                packet_port_conf.ipmc_ctrl_reg = MESA_PACKET_REG_FORWARD;
                packet_port_conf.igmp_reg = MESA_PACKET_REG_FORWARD;
                packet_port_conf.mld_reg = MESA_PACKET_REG_FORWARD;
                for (j = 0; j < 16; j++) {
                    packet_port_conf.bpdu_reg[j] = MESA_PACKET_REG_FORWARD;
                    packet_port_conf.garp_reg[j] = MESA_PACKET_REG_FORWARD;
                }
                (void)mesa_packet_rx_port_conf_set(NULL, port_no, &packet_port_conf);
            }

            // The loop_port is not member of any VLAN. No forwarding to this port
            mesa_port_list_t port_list;
            for (uint16_t i = 1; i <= 0xFFF; ++i) {
                if (MESA_RC_OK != mesa_vlan_port_members_get(NULL, i, &port_list)) {
                    cli_printf("mesa_vlan_port_members_get(%u) failed\n", i);
                    break;
                }
                mesa_port_list_set(&port_list, loop_port, 0);
                if (MESA_RC_OK != mesa_vlan_port_members_set(NULL, i, &port_list)) {
                    cli_printf("mesa_vlan_port_members_set(%u) failed\n", i);
                    break;
                }
            }
        }

        if (entry->meba.mac_if == MESA_PORT_INTERFACE_MASQUERADING) {
            /* Force operational state up */
            mesa_port_state_set(NULL, port_no, 1);
        }
    }

    if (mesa_capability(NULL, MESA_CAP_PORT_CONF_BULK) && port_bulk_setup) {
        // Apply config to HW
        if (mesa_port_conf_bulk_set(NULL, MESA_PORT_BULK_APPLY) != MESA_RC_OK) {
            T_E("mesa_port_conf_bulk_set failed");
        }
    }

    if (mesa_capability(NULL, MESA_CAP_TS)) {
        for (port_no = 0; port_no < port_cnt; port_no++) {
            if (mesa_ts_status_change(NULL, port_no) != MESA_RC_OK) {
                cli_printf("mesa_ts_status_change(%u) failed\n", port_no);
            }
        }
    }

    // Install known SFPs (used for comparision when a SFP is insterted)
    sfp_drivers_prepend(meba_cisco_driver_init());
    sfp_drivers_prepend(meba_axcen_driver_init());
    sfp_drivers_prepend(meba_finisar_driver_init());
    sfp_drivers_prepend(meba_hp_driver_init());
    sfp_drivers_prepend(meba_d_link_driver_init());
    sfp_drivers_prepend(meba_oem_driver_init());
    sfp_drivers_prepend(meba_wavesplitter_driver_init());
    sfp_drivers_prepend(meba_avago_driver_init());
    sfp_drivers_prepend(meba_excom_driver_init());
    sfp_drivers_prepend(meba_mac_to_mac_driver_init());
    sfp_drivers_prepend(meba_fs_driver_init());

    // MEBA_PORT_RESET_POST includes MEPA_RESET_POINT_POST
    MEBA_WRAP(meba_reset, inst, MEBA_PORT_RESET_POST);
    MEBA_WRAP(meba_reset, inst, MEBA_PORT_LED_INITIALIZE);
}

static meba_sfp_device_t *create_device(meba_inst_t             inst,
                                        meba_sfp_driver_t      *driver,
                                        mesa_port_no_t          port_no,
                                        meba_sfp_device_info_t *sfp_info)
{
    meba_sfp_driver_address_t address_mode;
    address_mode.mode = mscc_sfp_driver_address_mode;
    address_mode.val.mscc_address.inst = NULL;
    address_mode.val.mscc_address.port_no = port_no;
    address_mode.val.mscc_address.meba_inst = inst;

    meba_sfp_device_info_t device_info = *sfp_info;
    meba_sfp_device_t *device = driver->meba_sfp_driver_probe(driver, &address_mode, &device_info);
    return device;
}

static void check_sfp_drv_status(meba_inst_t    inst,
                                 mesa_port_no_t port_no,
                                 mesa_bool_t    sfp_is_inserted)
{
    meba_sfp_device_info_t info;
    port_entry_t          *entry = &port_table[port_no];
    meba_sfp_driver_t     *sfp_driver = &entry->sfp_driver, *drv;

    if (!sfp_is_inserted) {
        // Remove the SFP
        if (entry->sfp_device == NULL) {
            T_E("Port:%u Cannot remove, device not installed", port_no);
            return;
        }
        if (entry->sfp_device->drv->meba_sfp_driver_delete(entry->sfp_device) != MESA_RC_OK) {
            T_E("Port:%u Could not delete SFP device", port_no);
        }
        memset(sfp_driver, 0, sizeof(meba_sfp_driver_t));
        entry->sfp_type = MEBA_SFP_TRANSRECEIVER_NONE;
        entry->sfp_status.tx_fault = TRUE;
        entry->sfp_status.los = TRUE;
        entry->sfp_device = NULL;
        return;
    }
    // Read SFP ROM
    if (!meba_sfp_device_info_get(inst, port_no, &info)) {
        T_E("Port:%u SFP read (i2c) failed", port_no);
        entry->sfp_device = NULL;
        return;
    }

    // Search for pre-installed drivers (based on product name)
    // If not found then install the driver according to the MSA standard
    if ((drv = sfp_driver_search(&info)) == NULL) {
        if (meba_fill_driver(inst, port_no, sfp_driver, &info) == FALSE) {
            T_E("Port:%u Could not read from SFP", port_no);
            entry->sfp_device = NULL;
            return;
        }
    } else {
        sfp_driver = drv;
    }

    T_I("SFP vendor:'%s' pn:'%s'", info.vendor_name, info.vendor_pn);

    meba_sfp_device_t *sfp_device = create_device(inst, sfp_driver, port_no, &info);
    if (sfp_device == NULL) {
        entry->sfp_device = NULL;
        T_E("Port:%u Could not create SFP device", port_no);
        return;
    }
    entry->sfp_device = sfp_device;

    if (sfp_device->drv->meba_sfp_driver_tr_get(sfp_device, &entry->sfp_type) != MESA_RC_OK) {
        T_E("Port:%u Could not get SFP tranceiver type", port_no);
    }

    meba_sfp_driver_conf_t sfp_conf = {};
    sfp_conf.admin.enable = 1;
    (void)entry->sfp_device->drv->meba_sfp_driver_conf_set(entry->sfp_device, &sfp_conf);
}

static mesa_bool_t port_is_aneg_mode(port_entry_t *entry)
{
    if (entry->conf.autoneg || (entry->sfp_type == MEBA_SFP_TRANSRECEIVER_1000BASE_T) ||
        (entry->sfp_type == MEBA_SFP_TRANSRECEIVER_10GBASE_T)) {
        return TRUE;
    }
    return FALSE;
}

void port_kr_status(mesa_port_no_t port_no, mesa_bool_t *link)
{
    /* If KR is enabled then aneg must be complete to signal a linkup */
    mesa_port_kr_status_t kr_status;
    mesa_port_kr_conf_t   kr_conf;

    if (mesa_port_kr_conf_get(NULL, port_no, &kr_conf) != MESA_RC_OK) {
        T_E("P:%d could not get KR conf", port_no);
    }
    if (kr_conf.aneg.enable) {
        if (mesa_port_kr_status_get(NULL, port_no, &kr_status) != MESA_RC_OK) {
            T_E("P:%d could not get KR status", port_no);
        }
        if (!kr_status.aneg.complete) {
            *link = FALSE;
        }
    }
}

void port_poll(meba_inst_t inst)
{
    uint32_t               port_cnt = mesa_capability(NULL, MESA_CAP_PORT_CNT);
    mesa_port_no_t         port_no;
    port_entry_t          *entry;
    mesa_port_status_t    *ps;
    mesa_bool_t            link_old;
    mscc_appl_port_conf_t *pc;
    mesa_port_counters_t   counters;

    // Poll port status
    T_N("enter");

    // One sec poll of the MESA API
    if (mesa_poll_1sec(NULL) != MESA_RC_OK) {
        T_E("mesa_poll_1sec() failed");
    }

    // Poll port status
    for (port_no = 0; port_no < port_cnt; port_no++) {
        if (port_no == loop_port) {
            continue;
        }
        entry = &port_table[port_no];
        if (!entry->valid) {
            continue;
        }

        ps = &entry->status;
        pc = &entry->conf;
        link_old = ps->link;
        memset(&counters, 0, sizeof(counters));

        if (entry->media_type == MSCC_PORT_TYPE_SFP &&
            (entry->meba.cap & MEBA_PORT_CAP_SFP_DETECT)) {
            meba_sfp_status_t old_sfp_status = entry->sfp_status;
            /* Fetch SFP port status (presence, Tx fault and LoS) using MEBA via sfp_driver */
            if (meba_sfp_cage_status_get(inst, port_no, &entry->sfp_status) != MESA_RC_OK) {
                T_D("Failed to read SFP port %u cage status.", port_no);
            } else if (old_sfp_status.present != entry->sfp_status.present) {
                T_I("SFP was %s port %d",
                    entry->sfp_status.present ? "inserted in" : "removed from", port_no);
                check_sfp_drv_status(inst, port_no, entry->sfp_status.present);
                if (entry->sfp_status.present) {
                    port_setup(port_no, FALSE, FALSE);
                    ps->link = FALSE;
                } else {
                    // Go back to board defaults
                    MEBA_WRAP(meba_port_entry_get, inst, port_no, &entry->meba);
                    port_setup(port_no, FALSE, FALSE);
                }
            }
        }

        /* Poll port status and update the status data structure */
        if (port_status_poll(port_no) != MESA_RC_OK) {
            entry->valid = FALSE;
            continue;
        }

        if (mesa_capability(NULL, MESA_CAP_PORT_KR_IRQ)) {
            /* Verify KR aneg complete */
            port_kr_status(port_no, &ps->link);
        }

        /* Detect link down and disable forwarding on port */
        if ((!ps->link || ps->link_down) && link_old) {
            T_I("link down event on port_no: %u", port_no);
            link_old = 0;
            mesa_port_state_set(NULL, port_no, FALSE);
            mesa_mac_table_port_flush(NULL, port_no);
        }

        /* Detect link up and setup port */
        if (ps->link && !link_old) {
            T_I("link up event on port_no: %u spd:%s fdx:%d", port_no, mesa_port_spd2txt(ps->speed),
                ps->fdx);
            mesa_port_state_set(NULL, port_no, TRUE);
            if (port_is_aneg_mode(entry)) {
                port_setup(port_no, TRUE, FALSE);
            }
            if (mesa_capability(NULL, MESA_CAP_TS)) {
                mesa_ts_status_change(NULL, port_no);
            }
        }

        /* Get port counters from the API */
        mesa_port_counters_get(NULL, port_no, &counters);
        /* Update port LED  through MEBA */
        MEBA_WRAP(meba_port_led_update, inst, port_no, ps, &counters, &pc->admin);
    }
    port_poll_cnt++;
    if (port_poll_cnt == 5) {
        // Assume warm start ready
        T_I("mesa_restart_conf_end");
        mesa_restart_conf_end(NULL);
    }
    T_N("exit");
}

void mscc_appl_port_init(mscc_appl_init_t *init)
{
    mesa_rc rc;
    size_t  ret_len = 0;
    char    port_buf[100] = {};

    switch (init->cmd) {
    case MSCC_INIT_CMD_REG:
        mscc_appl_trace_register(&trace_module, trace_groups, TRACE_GROUP_CNT);
        break;

    case MSCC_INIT_CMD_INIT:
        rc = init->board_inst->iface.conf_get("mep_loop_port", port_buf, (size_t)sizeof(port_buf),
                                              &ret_len);
        if (rc == MESA_RC_OK && ret_len) {
            loop_port = atoi(port_buf);
        }

        port_init(init->board_inst);
        port_cli_init();
        break;

    case MSCC_INIT_CMD_INIT_WARM: port_init(init->board_inst); break;

    case MSCC_INIT_CMD_POLL:
        if (port_polling) {
            port_poll(init->board_inst);
        }
        break;

    default: break;
    }
}

mesa_rc mscc_appl_port_status_get(const mesa_port_no_t port_no, mesa_port_status_t *const status)
{
    T_D("enter");
    *status = port_table[port_no].status;
    return MESA_RC_OK;
}
