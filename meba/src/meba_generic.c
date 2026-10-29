// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <vtss_phy_api.h>
#include <microchip/ethernet/board/api.h>

#include "meba_generic.h"

mesa_ptp_event_type_t meba_generic_ptp_source_to_event(meba_inst_t inst, meba_event_t event_id)
{
    switch (event_id) {
    case MEBA_EVENT_SYNC:       return MESA_PTP_SYNC_EV;
    case MEBA_EVENT_EXT_SYNC:   return MESA_PTP_EXT_SYNC_EV;
    case MEBA_EVENT_EXT_1_SYNC: return MESA_PTP_EXT_1_SYNC_EV;
    case MEBA_EVENT_CLK_ADJ:    return MESA_PTP_CLK_ADJ_EV;
    case MEBA_EVENT_CLK_TSTAMP: return MESA_PTP_TX_TSTAMP_EV;
    case MEBA_EVENT_PTP_PIN_0:  return MESA_PTP_PIN_0_SYNC_EV;
    case MEBA_EVENT_PTP_PIN_1:  return MESA_PTP_PIN_1_SYNC_EV;
    case MEBA_EVENT_PTP_PIN_2:  return MESA_PTP_PIN_2_SYNC_EV;
    case MEBA_EVENT_PTP_PIN_3:  return MESA_PTP_PIN_3_SYNC_EV;
    case MEBA_EVENT_PTP_PIN_4:  return MESA_PTP_PIN_4_SYNC_EV;
    case MEBA_EVENT_PTP_PIN_5:  return MESA_PTP_PIN_5_SYNC_EV;
    default:                    T_E(inst, "Unknown event %d", event_id); MEBA_ASSERT(0);
    }
    return (mesa_ptp_event_type_t)0;
}

mepa_ts_event_t meba_generic_phy_ts_source_to_event(meba_inst_t inst, meba_event_t event_id)
{
    switch (event_id) {
    case MEBA_EVENT_INGR_ENGINE_ERR:        return MEPA_TS_INGR_ENGINE_ERR;
    case MEBA_EVENT_INGR_RW_PREAM_ERR:      return MEPA_TS_INGR_RW_PREAM_ERR;
    case MEBA_EVENT_INGR_RW_FCS_ERR:        return MEPA_TS_INGR_RW_FCS_ERR;
    case MEBA_EVENT_EGR_ENGINE_ERR:         return MEPA_TS_EGR_ENGINE_ERR;
    case MEBA_EVENT_EGR_RW_FCS_ERR:         return MEPA_TS_EGR_RW_FCS_ERR;
    case MEBA_EVENT_EGR_TIMESTAMP_CAPTURED: return MEPA_TS_EGR_TIMESTAMP_CAPTURED;
    case MEBA_EVENT_EGR_FIFO_OVERFLOW:      return MEPA_TS_EGR_FIFO_OVERFLOW;
    default:                                T_E(inst, "Unknown event %d", event_id); MEBA_ASSERT(0);
    }

    return (mepa_ts_event_t)0;
}

mesa_rc meba_generic_ptp_handler(meba_inst_t inst, meba_event_signal_t signal_notifier)
{
    mesa_ptp_event_type_t ptp_events;
    mesa_rc               rc;

    if ((rc = mesa_ptp_event_poll(NULL, &ptp_events)) != MESA_RC_OK) {
        T_E(inst, "mesa_ptp_event_poll = %d", rc);
    } else {
        int handled = 0;
        if (ptp_events) {
            if ((rc = mesa_ptp_event_enable(NULL, ptp_events, false)) != MESA_RC_OK) {
                T_E(inst, "mesa_ptp_event_enable = %d", rc);
            }

            // Fan out
            if (ptp_events & MESA_PTP_SYNC_EV) {
                signal_notifier(MEBA_EVENT_SYNC, 0);
                handled++;
            }

            if (ptp_events & MESA_PTP_EXT_SYNC_EV) {
                signal_notifier(MEBA_EVENT_EXT_SYNC, 0);
                handled++;
            }

            if (ptp_events & MESA_PTP_CLK_ADJ_EV) {
                signal_notifier(MEBA_EVENT_CLK_ADJ, 0);
                handled++;
            }

            if (ptp_events & MESA_PTP_PIN_0_SYNC_EV) {
                signal_notifier(MEBA_EVENT_PTP_PIN_0, 0);
                handled++;
            }

            if (ptp_events & MESA_PTP_PIN_1_SYNC_EV) {
                signal_notifier(MEBA_EVENT_PTP_PIN_1, 0);
                handled++;
            }

            if (ptp_events & MESA_PTP_PIN_2_SYNC_EV) {
                signal_notifier(MEBA_EVENT_PTP_PIN_2, 0);
                handled++;
            }

            if (ptp_events & MESA_PTP_PIN_3_SYNC_EV) {
                signal_notifier(MEBA_EVENT_PTP_PIN_3, 0);
                handled++;
            }
            if (ptp_events & MESA_PTP_PIN_4_SYNC_EV) {
                signal_notifier(MEBA_EVENT_PTP_PIN_4, 0);
                handled++;
            }
            if (ptp_events & MESA_PTP_PIN_5_SYNC_EV) {
                signal_notifier(MEBA_EVENT_PTP_PIN_5, 0);
                handled++;
            }
        }
        rc = handled ? MESA_RC_OK : MESA_RC_ERROR;
    }

    return rc;
}

mesa_rc meba_generic_phy_timestamp_check(meba_inst_t         inst,
                                         mesa_port_no_t      port_no,
                                         meba_event_signal_t signal_notifier)
{
    mesa_rc             rc;
    mepa_ts_init_conf_t ts_init_conf;

    // poll for TS interrupt only after ts_init is done
    if ((rc = meba_phy_ts_init_conf_get(inst, port_no, &ts_init_conf)) == MESA_RC_OK) {
        mepa_ts_event_t ts_events = 0;
        if ((rc = meba_phy_ts_event_poll(inst, port_no, &ts_events)) == MESA_RC_OK) {
            int handled = 0;

            T_D(inst, "ts_events: 0x%x, port = %u", ts_events, port_no);

            if ((rc = meba_phy_ts_event_set(inst, port_no, false, ts_events)) != MESA_RC_OK) {
                T_E(inst, "meba_phy_ts_event_enable_set = %d", rc);
            }

            if (ts_events & MEPA_TS_INGR_ENGINE_ERR) {
                signal_notifier(MEBA_EVENT_INGR_ENGINE_ERR, port_no);
                handled++;
            }

            if (ts_events & MEPA_TS_INGR_RW_PREAM_ERR) {
                signal_notifier(MEBA_EVENT_INGR_RW_PREAM_ERR, port_no);
                handled++;
            }

            if (ts_events & MEPA_TS_INGR_RW_FCS_ERR) {
                signal_notifier(MEBA_EVENT_INGR_RW_FCS_ERR, port_no);
                handled++;
            }

            if (ts_events & MEPA_TS_EGR_ENGINE_ERR) {
                signal_notifier(MEBA_EVENT_EGR_ENGINE_ERR, port_no);
                handled++;
            }

            if (ts_events & MEPA_TS_EGR_RW_FCS_ERR) {
                signal_notifier(MEBA_EVENT_EGR_RW_FCS_ERR, port_no);
                handled++;
            }

            if (ts_events & MEPA_TS_EGR_TIMESTAMP_CAPTURED) {
                signal_notifier(MEBA_EVENT_EGR_TIMESTAMP_CAPTURED, port_no);
                handled++;
            }

            if (ts_events & MEPA_TS_EGR_FIFO_OVERFLOW) {
                signal_notifier(MEBA_EVENT_EGR_FIFO_OVERFLOW, port_no);
                handled++;
            }

            rc = handled ? MESA_RC_OK : MESA_RC_ERROR;
        }
        T_D(inst, "ts_events: 0x%x, port = %u", ts_events, port_no);
    }

    return rc;
}

mesa_rc meba_generic_phy_event_check(meba_inst_t         inst,
                                     mesa_port_no_t      port_no,
                                     meba_event_signal_t signal_notifier)
{
    mepa_event_t events;
    mesa_rc      rc;

    if ((rc = meba_phy_event_poll(inst, port_no, &events)) != MESA_RC_OK) {
        T_E(inst, "meba_phy_event_poll = %d", rc);
    } else {
        int handled = 0;
        if (events) {
            T_D(inst, "Port %u, event: 0x%x", port_no, events);

            if ((rc = meba_phy_event_enable_set(inst, port_no, events, false)) != MESA_RC_OK) {
                T_E(inst, "meba_phy_event_enable_set = %d", rc);
            }

            if (events & VTSS_PHY_LINK_FFAIL_EV) {
                signal_notifier(MEBA_EVENT_FLNK, port_no);
                handled++;
            }

            if (events & VTSS_PHY_LINK_LOS_EV) {
                signal_notifier(MEBA_EVENT_LOS, port_no);
                handled++;
            }

            if (events & VTSS_PHY_LINK_AMS_EV) {
                signal_notifier(MEBA_EVENT_AMS, port_no);
                handled++;
            }
        }
        rc = handled ? MESA_RC_OK : MESA_RC_ERROR;
    }
    return rc;
}

mepa_rc meba_mmd_read(struct mepa_callout_ctx *ctx,
                      const uint8_t            mmd,
                      const uint16_t           addr,
                      uint16_t *const          value)
{
    return mesa_mmd_read(ctx->inst, ctx->chip_no, ctx->miim_controller, ctx->miim_addr, mmd, addr,
                         value);
}

mepa_rc meba_mmd_read_inc(struct mepa_callout_ctx *ctx,
                          const uint8_t            mmd,
                          const uint16_t           addr,
                          uint16_t *const          buf,
                          uint8_t                  count)
{
    return mesa_port_mmd_read_inc(ctx->inst, ctx->port_no, mmd, addr, buf, count);
}

mepa_rc meba_mmd_write(struct mepa_callout_ctx *ctx,
                       const uint8_t            mmd,
                       const uint16_t           addr,
                       const uint16_t           value)
{
    return mesa_mmd_write(ctx->inst, ctx->chip_no, ctx->miim_controller, ctx->miim_addr, mmd, addr,
                          value);
}

mepa_rc meba_miim_read(struct mepa_callout_ctx *ctx, const uint8_t addr, uint16_t *const value)
{
    return mesa_miim_read(ctx->inst, ctx->chip_no, ctx->miim_controller, ctx->miim_addr, addr,
                          value);
}

mepa_rc meba_miim_write(struct mepa_callout_ctx *ctx, const uint8_t addr, const uint16_t value)
{
    return mesa_miim_write(ctx->inst, ctx->chip_no, ctx->miim_controller, ctx->miim_addr, addr,
                           value);
}

// APB offsets are byte addresses while mesa_reg_read/write take 32-bit word addresses
static mepa_rc meba_apb_addr_get(struct mepa_callout_ctx *ctx,
                                 mepa_regacc_apb_idx_t    idx,
                                 const uint32_t           offset,
                                 uint32_t                *addr)
{
    // A zero base address means the port has no PHY on the APB bus
    if (idx >= MEPA_REGACC_APB_BASE_ADDR_IDX_MAX || ctx->apb_base_addr[idx] == 0) {
        return MESA_RC_ERROR;
    }
    *addr = ctx->apb_base_addr[idx] + offset;
    if ((*addr & 0x3) != 0) {
        return MESA_RC_ERROR;
    }
    *addr >>= 2;
    return MESA_RC_OK;
}

mepa_rc meba_apb_read(struct mepa_callout_ctx *ctx,
                      mepa_regacc_apb_idx_t    idx,
                      const uint32_t           offset,
                      uint32_t *const          data)
{
    uint32_t addr;

    if (meba_apb_addr_get(ctx, idx, offset, &addr) != MESA_RC_OK) {
        return MESA_RC_ERROR;
    }
    return mesa_reg_read(ctx->inst, ctx->chip_no, addr, data);
}

mepa_rc meba_apb_write(struct mepa_callout_ctx *ctx,
                       mepa_regacc_apb_idx_t    idx,
                       const uint32_t           offset,
                       const uint32_t           data)
{
    uint32_t addr;

    if (meba_apb_addr_get(ctx, idx, offset, &addr) != MESA_RC_OK) {
        return MESA_RC_ERROR;
    }
    return mesa_reg_write(ctx->inst, ctx->chip_no, addr, data);
}

mesa_rc meba_spi_read(struct mepa_callout_ctx *ctx,
                      mepa_port_no_t           port_no,
                      uint8_t                  dev,
                      uint16_t                 reg_num,
                      uint32_t *const          data)
{
    meba_inst_t inst = ctx->meba_inst;

    return inst->api.meba_phy_spi_read(inst, port_no, dev, reg_num, data);
}

mesa_rc meba_spi_write(struct mepa_callout_ctx *ctx,
                       mepa_port_no_t           port_no,
                       uint8_t                  dev,
                       uint16_t                 reg_num,
                       uint32_t *const          data)
{
    meba_inst_t inst = ctx->meba_inst;

    return inst->api.meba_phy_spi_write(inst, port_no, dev, reg_num, data);
}

void *mem_alloc(struct mepa_callout_ctx *ctx, size_t size) { return malloc(size); }

void mem_free(struct mepa_callout_ctx *ctx, void *ptr) { free(ptr); }

// The meba_port_entry_get returns the MAC if-type
// The RGMII Internal Delay cannot be identical between MAC and Phy
static mepa_port_interface_t rgmii_id_convert(mepa_port_interface_t interface)
{
    switch (interface) {
    case MESA_PORT_INTERFACE_RGMII:      return MESA_PORT_INTERFACE_RGMII_ID;
    case MESA_PORT_INTERFACE_RGMII_ID:   return MESA_PORT_INTERFACE_RGMII;
    case MESA_PORT_INTERFACE_RGMII_RXID: return MESA_PORT_INTERFACE_RGMII_TXID;
    case MESA_PORT_INTERFACE_RGMII_TXID: return MESA_PORT_INTERFACE_RGMII_RXID;
    default:                             return interface;
    }
}

// Same callouts as meba_inst->mepa_callout, but without APB access. Used for
// the PHYs which have no APB base address, so that the PHY drivers access
// them over MDIO.
static mepa_callout_t meba_mdio_callout;

// Same callouts as meba_inst->mepa_callout, but without MDIO access. Used for
// the PHYs which have an APB base address, as they are not on a MDIO bus, so
// the PHY ID is not probed over MDIO first.
static mepa_callout_t meba_apb_callout;

void meba_phy_driver_init(meba_inst_t inst)
{
    mepa_rc               rc;
    mesa_port_no_t        port_no;
    meba_port_entry_t     entry;
    mepa_device_t        *phy_dev;
    const mepa_callout_t *callout;
    uint32_t              apb_base;

    inst->phy_device_ctx = calloc(inst->phy_device_cnt, sizeof(mepa_callout_ctx_t));
    inst->mepa_callout.mmd_read = meba_mmd_read;
    inst->mepa_callout.mmd_read_inc = meba_mmd_read_inc;
    inst->mepa_callout.mmd_write = meba_mmd_write;
    inst->mepa_callout.miim_read = meba_miim_read;
    inst->mepa_callout.miim_write = meba_miim_write;
    inst->mepa_callout.apb_read = meba_apb_read;
    inst->mepa_callout.apb_write = meba_apb_write;
    inst->mepa_callout.lock_enter = inst->iface.lock_enter;
    inst->mepa_callout.lock_exit = inst->iface.lock_exit;
    inst->mepa_callout.spi_read = inst->iface.spi_read ? meba_spi_read : NULL;
    inst->mepa_callout.spi_write = inst->iface.spi_write ? meba_spi_write : NULL;
    inst->mepa_callout.mem_alloc = mem_alloc;
    inst->mepa_callout.mem_free = mem_free;

    meba_mdio_callout = inst->mepa_callout;
    meba_mdio_callout.apb_read = NULL;
    meba_mdio_callout.apb_write = NULL;

    meba_apb_callout = inst->mepa_callout;
    meba_apb_callout.mmd_read = NULL;
    meba_apb_callout.mmd_read_inc = NULL;
    meba_apb_callout.mmd_write = NULL;
    meba_apb_callout.miim_read = NULL;
    meba_apb_callout.miim_write = NULL;

    MEPA_TRACE_FUNCTION = inst->iface.trace;

    memset(&entry, 0, sizeof(meba_port_entry_t));
    for (port_no = 0; port_no < inst->phy_device_cnt; port_no++) {

        // Identify and initialize PHYs (no CuSFPs at this point)
        // This PHY initialization needs to take place before the
        // port interface is initialized.
        // Reason for that is that some PHYs perform calibration
        // steps during their initialization that require no
        // activity on the MAC interface as it interferes with
        // the calibration.
        if (inst->phy_devices[port_no] != NULL) {
            continue; // Already probed
        }

        inst->api.meba_port_entry_get(inst, port_no, &entry);
        mepa_port_interface_t mac_if = rgmii_id_convert(entry.mac_if);
        meba_port_cap_t       port_cap = entry.cap;

        if ((port_cap & (MEBA_PORT_CAP_COPPER | MEBA_PORT_CAP_DUAL_COPPER)) ||
            (port_cap & MEBA_PORT_CAP_VTSS_10G_PHY) || (port_cap & MEBA_PORT_CAP_25G_PHY)) {

            mepa_board_conf_t board_conf = {};
            board_conf.numeric_handle = port_no;
            board_conf.rmii_ref_clk = entry.rmii_ref_clk;

            if (port_cap & MEBA_PORT_CAP_DUMMY_PHY) {
                board_conf.dummy_phy_cap = port_cap;
            }

            inst->phy_device_ctx[port_no].inst = 0;
            inst->phy_device_ctx[port_no].port_no = port_no;
            inst->phy_device_ctx[port_no].meba_inst = inst;
            inst->phy_device_ctx[port_no].miim_controller = entry.map.miim_controller;
            inst->phy_device_ctx[port_no].miim_addr = entry.map.miim_addr;
            inst->phy_device_ctx[port_no].chip_no = entry.map.chip_no;
            if (entry.apb_offsets != NULL) {
                memcpy(inst->phy_device_ctx[port_no].apb_base_addr, entry.apb_offsets,
                       sizeof(inst->phy_device_ctx[port_no].apb_base_addr));
            }

            // Only the PHYs with an APB base address are accessed over APB
            apb_base =
                inst->phy_device_ctx[port_no].apb_base_addr[MEPA_REGACC_APB_PORT_BASE_ADDR_IDX];
            callout = (apb_base != 0) ? &meba_apb_callout : &meba_mdio_callout;

            inst->phy_devices[port_no] =
                mepa_create(callout, &(inst->phy_device_ctx[port_no]), &board_conf);

            if (inst->phy_devices[port_no]) {
                T_I(inst, "Phy has been probed on port %d, MAC I/F = %d", port_no, mac_if);
                rc = mepa_if_set(inst->phy_devices[port_no], mac_if);
                if (rc != MESA_RC_OK && rc != MESA_RC_NOT_IMPLEMENTED) {
                    T_E(inst,
                        "Failed to set MAC interface on PHY: %d (MAC I/F = %d), rc = %d = 0x%x",
                        port_no, mac_if, rc, rc);
                }

            } else {
                T_I(inst, "Probe failed on %d", port_no);
            }
        }
    }

    // Enable accessing the shared resources by linking the base port on each port
    for (port_no = 0; port_no < inst->phy_device_cnt; port_no++) {
        inst->api.meba_port_entry_get(inst, port_no, &entry);
        phy_dev = inst->phy_devices[port_no];
        if (phy_dev && inst->phy_devices[entry.phy_base_port]) {
            (void)mepa_link_base_port(phy_dev, inst->phy_devices[entry.phy_base_port],
                                      entry.map.chip_port);
        }
    }
}
