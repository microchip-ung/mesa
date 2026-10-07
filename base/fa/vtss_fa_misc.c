// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAN932X)

/* - CIL functions ------------------------------------------------- */

#if defined(VTSS_FEATURE_EEE)
/* =================================================================
 *  EEE - Energy Efficient Ethernet
 * =================================================================*/
vtss_rc vtss_cil_eee_port_conf_set(vtss_state_t                     *vtss_state,
                                   const vtss_port_no_t              port_no,
                                   const vtss_eee_port_conf_t *const conf)
{
    u32            closest_match_index, closest_match, i, requested_time;
    u32            eee_cfg_reg = 0x0; // SYS::EEE_CFG register value.
    vtss_port_no_t chip_port = VTSS_CHIP_PORT(port_no);
    u16            eee_timer_age;
    u32            dev_tgt = vtss_fa_dev_tgt(vtss_state, port_no);

    // The formula for the actual wake-up time given a
    // register value is non-linear (though periodic with
    // increasing base values).
    // The easiest way to find the closest match to a user-specified
    // value is to create a static lookup table that will have to be
    // traversed everytime.
    if (!vtss_state->eee.timer_table_initialized) {
        vtss_state->eee.timer_table_initialized = TRUE;
        for (i = 0; i < VTSS_EEE_TIMER_TABLE_CNT; i++) {
            vtss_state->eee.timer_table[i] = (1 << (2 * (i / 16UL))) * (i % 16UL);
        }
    }

    // EEE enable
    if (conf->eee_ena) {
        // LPI is really an old error code redefined to tell the link partner to
        // go to
        //  lower power or when removed to wakeup.
        //  Some devices are seeing the error code and assuming there is a
        //  problem causing the link to go down. A work around is to only enable
        //  EEE in the MAC (No LPI signal to the PHY) when the PHY has auto
        //  negotiated and have found that the link partner supports EEE.
        if (conf->lp_advertisement == 0) {
            VTSS_D("Link partner doesn't support EEE - Keeping EEE disabled. Port:%u", chip_port);
        } else if (!(vtss_state->port.conf[port_no].fdx)) {
            // EEE and Half duplex are not supposed to work together, so we
            // disables EEE in the case where the port is in HDX mode.
            VTSS_D("EEE disabled due to that port is in HDX mode, port:%u", chip_port);
        } else {
            eee_cfg_reg |= VTSS_M_DEV1G_EEE_CFG_EEE_ENA;
        }
    }

    // EEE wakeup timer (See datasheet for understanding calculation)
    closest_match_index = 0;
    closest_match = 0xFFFFFFFFUL;
    requested_time = conf->tx_tw;
    for (i = 0; i < VTSS_EEE_TIMER_TABLE_CNT; i++) {
        u32 table_val = vtss_state->eee.timer_table[i];
        if (table_val >= requested_time) {
            u32 diff = table_val - requested_time;
            if (diff < closest_match) {
                closest_match = diff;
                closest_match_index = i;
                if (closest_match == 0) {
                    break;
                }
            }
        }
    }

    if (closest_match == 0xFFFFFFFFUL) {
        closest_match_index = 127;
    }

    eee_cfg_reg |= VTSS_F_DEV1G_EEE_CFG_EEE_TIMER_WAKEUP(closest_match_index);

    // Set the latency depending upon what the user prefer (power saving vs. low
    // traffic latency)
    if (conf->optimized_for_power) {
        eee_timer_age = 82; // Set timer age to 263 mSec.
    } else {
        eee_timer_age = 0x23; // Set timer age to 48 uSec.
    }

    // EEE holdoff timer
    eee_cfg_reg |= VTSS_F_DEV1G_EEE_CFG_EEE_TIMER_HOLDOFF(0x5) |
                   VTSS_F_DEV1G_EEE_CFG_EEE_TIMER_AGE(eee_timer_age);

    // EEE fast queues
    VTSS_N("eee_fast_queues:0x%X, to-dev:%d, chip_port:%d", conf->eee_fast_queues, dev_tgt,
           chip_port);
    REG_WRM(VTSS_QSYS_EEE_CFG(chip_port),
            VTSS_F_QSYS_EEE_CFG_EEE_FAST_QUEUES(conf->eee_fast_queues),
            VTSS_M_QSYS_EEE_CFG_EEE_FAST_QUEUES);

    // Registers write
    VTSS_D("chip_port:%d, eee_cfg_reg:0x%X", chip_port, eee_cfg_reg);
    REG_WR(VTSS_DEV1G_EEE_CFG(dev_tgt), eee_cfg_reg);
    VTSS_D("chip_port:%u, eee_cfg_reg = 0x%X, conf->tx_tw = %d, eee_timer_age:%d", chip_port,
           eee_cfg_reg, conf->tx_tw, eee_timer_age);

    // Setting Buffer size to 12.2 Kbyte & 255 frames.
    REG_WR(VTSS_QSYS_EEE_THRES, 0xFFFF);

    // Work-around of Bugzilla#18901
    u32 dummy_reg, prio;
    for (prio = 0; prio < 8; prio++) {
        REG_RD(VTSS_QRES_RES_STAT(2048 + 8 * port_no + prio), &dummy_reg);
    }

    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_EEE */

#if defined(VTSS_FEATURE_FAN)
/* =================================================================
 * FAN speed control
 * =================================================================*/
vtss_rc vtss_cil_fan_controller_init(vtss_state_t *vtss_state, const vtss_fan_conf_t *const spec)
{
    u32                    pwm_freq;
    u32                    system_clock_freq;
    vtss_core_clock_freq_t freq = vtss_state->init_conf.core_clock.freq;

    // Derive the frequency from the clock period so that all supported core
    // clocks are covered, including the Laguna ones (328MHz and 180MHz).
    system_clock_freq = (1000000U / vtss_fa_clk_period(freq)) * 1000000U;

    switch (spec->fan_pwm_freq) {
    case VTSS_FAN_PWM_FREQ_25KHZ: pwm_freq = 25000; break;
    case VTSS_FAN_PWM_FREQ_120HZ: pwm_freq = 120; break;
    case VTSS_FAN_PWM_FREQ_100HZ: pwm_freq = 100; break;
    case VTSS_FAN_PWM_FREQ_80HZ:  pwm_freq = 80; break;
    case VTSS_FAN_PWM_FREQ_60HZ:  pwm_freq = 60; break;
    case VTSS_FAN_PWM_FREQ_40HZ:  pwm_freq = 40; break;
    case VTSS_FAN_PWM_FREQ_20HZ:  pwm_freq = 20; break;
    case VTSS_FAN_PWM_FREQ_10HZ:  pwm_freq = 10; break;
    default:                      return VTSS_RC_ERROR;
    }

#if defined(VTSS_ARCH_LAN969X)
    // On LAN969X the PWM/TACHO pins are muxed by MEBA, which knows which of the
    // two pin pairs offering the 'fan' function the board uses (GPIO_25/26 or
    // GPIO_52/53). Note that the SPARX5 pins below must not be applied on
    // LAN969X, where they belong to eMMC/SD.
#else
    // TBD_FA_POE
    // GPIO initialization is currently done in the API, but it does not really
    // belong here as it is board specific. Furthermore, once we have also PoE
    // support for FA, there will be an overlap between FAN and PoE for GPIO_23
    // Therefore the GPIO configuration should be moved over to the kernel
    // through device trees, as is already done for LAN969X above. Set GPIO
    // alternate functions. PWM is GPIO_23, ALT_0. TACHO is GPIO_21, ALT_1.
    VTSS_RC(vtss_fa_gpio_mode(vtss_state, 0, 23, VTSS_GPIO_ALT_0));
    VTSS_RC(vtss_fa_gpio_mode(vtss_state, 0, 21, VTSS_GPIO_ALT_1));
#endif

    // Set PWM frequency (System clock frequency)/(PWM frequency)/256)
    REG_WRM(VTSS_DEVCPU_GCB_PWM_FREQ,
            VTSS_F_DEVCPU_GCB_PWM_FREQ_PWM_FREQ(system_clock_freq / pwm_freq / 256) |
                VTSS_F_DEVCPU_GCB_PWM_FREQ_CLK_CYCLES_10US(system_clock_freq / 100000),
            VTSS_M_DEVCPU_GCB_PWM_FREQ_PWM_FREQ | VTSS_M_DEVCPU_GCB_PWM_FREQ_CLK_CYCLES_10US);

    // Set PWM polarity
    REG_WRM(VTSS_DEVCPU_GCB_FAN_CFG, spec->fan_low_pol ? VTSS_M_DEVCPU_GCB_FAN_CFG_INV_POL : 0,
            VTSS_M_DEVCPU_GCB_FAN_CFG_INV_POL);

    // Set PWM open collector
    REG_WRM(VTSS_DEVCPU_GCB_FAN_CFG,
            spec->fan_open_col ? VTSS_M_DEVCPU_GCB_FAN_CFG_PWM_OPEN_COL_ENA : 0,
            VTSS_M_DEVCPU_GCB_FAN_CFG_PWM_OPEN_COL_ENA);

    // We always use the one sec update for rotation count.
    REG_WRM(VTSS_DEVCPU_GCB_FAN_CFG, 0, VTSS_M_DEVCPU_GCB_FAN_CFG_FAN_STAT_CFG);

    // Set fan speed measurement
    if (spec->type == VTSS_FAN_3_WIRE_TYPE) {
        // Enable gating for 3-wire fan types.
        REG_WRM(VTSS_DEVCPU_GCB_FAN_CFG, VTSS_M_DEVCPU_GCB_FAN_CFG_GATE_ENA,
                VTSS_M_DEVCPU_GCB_FAN_CFG_GATE_ENA);
    } else {
        //  For 4-wire fan types we need to disable gating (2-wire types doesn't
        //  matter)
        REG_WRM(VTSS_DEVCPU_GCB_FAN_CFG, 0, VTSS_M_DEVCPU_GCB_FAN_CFG_GATE_ENA);
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_fan_cool_lvl_set(vtss_state_t *vtss_state, u8 lvl)
{
    // Set PWM duty cycle (fan speed)
    REG_WRM(VTSS_DEVCPU_GCB_FAN_CFG, VTSS_F_DEVCPU_GCB_FAN_CFG_DUTY_CYCLE(lvl),
            VTSS_M_DEVCPU_GCB_FAN_CFG_DUTY_CYCLE);
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_fan_cool_lvl_get(vtss_state_t *vtss_state, u8 *duty_cycle)
{
    u32 fan_cfg_reg;

    // Read the register
    REG_RD(VTSS_DEVCPU_GCB_FAN_CFG, &fan_cfg_reg);

    // Get PWM duty cycle
    *duty_cycle = VTSS_X_DEVCPU_GCB_FAN_CFG_DUTY_CYCLE(fan_cfg_reg);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_fan_rotation_get(vtss_state_t    *vtss_state,
                                  vtss_fan_conf_t *fan_spec,
                                  u32             *rotation_count)
{
    // Read the register
    REG_RD(VTSS_DEVCPU_GCB_FAN_CNT, rotation_count);

    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_FAN */

/* ================================================================= *
 *  Temperature Sensor
 * ================================================================= */
#if defined(VTSS_FEATURE_TEMP_SENSOR)
vtss_rc vtss_cil_chip_temp_init(struct vtss_state_s *vtss_state, const BOOL enable)
{
    u32                    system_clock_freq_in_1us;
    vtss_core_clock_freq_t freq = vtss_state->init_conf.core_clock.freq;

    // Clock cycles per us, derived from the clock period so that all supported
    // core clocks are covered, including the Laguna ones (328MHz and 180MHz).
    system_clock_freq_in_1us = 1000000U / vtss_fa_clk_period(freq);

#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAN932X)
    // Clock cycles per us
    REG_WRM(VTSS_CHIP_TOP_TEMP_SENSOR_CFG,
            VTSS_F_CHIP_TOP_TEMP_SENSOR_CFG_CLK_CYCLES_1US(system_clock_freq_in_1us),
            VTSS_M_CHIP_TOP_TEMP_SENSOR_CFG_CLK_CYCLES_1US);

    // Enable/Disable
    REG_WRM_CTL(VTSS_CHIP_TOP_TEMP_SENSOR_CFG, enable, VTSS_M_CHIP_TOP_TEMP_SENSOR_CFG_SAMPLE_ENA);
#else
    // Clock cycles per us
    REG_WRM(VTSS_HSIOWRAP_TEMP_SENSOR_CFG,
            VTSS_F_HSIOWRAP_TEMP_SENSOR_CFG_CLK_CYCLES_1US(system_clock_freq_in_1us),
            VTSS_M_HSIOWRAP_TEMP_SENSOR_CFG_CLK_CYCLES_1US);

    // Enable/Disable
    REG_WRM_CTL(VTSS_HSIOWRAP_TEMP_SENSOR_CFG, enable, VTSS_M_HSIOWRAP_TEMP_SENSOR_CFG_SAMPLE_ENA);
#endif

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_chip_temp_get(struct vtss_state_s *vtss_state, i16 *chip_temp)
{
    u32 val;

#if defined(VTSS_ARCH_LAN969X) || defined(VTSS_ARCH_LAN932X)
    REG_RD(VTSS_CHIP_TOP_TEMP_SENSOR_STAT, &val);

    // Check if the data is valid.
    if (VTSS_X_CHIP_TOP_TEMP_SENSOR_STAT_TEMP_VALID(val) == 0U) {
        return VTSS_RC_ERROR;
    }

    // See VML:'
    val = VTSS_X_CHIP_TOP_TEMP_SENSOR_STAT_TEMP(val);
#else
    REG_RD(VTSS_HSIOWRAP_TEMP_SENSOR_STAT, &val);

    // Check if the data is valid.
    if (VTSS_X_HSIOWRAP_TEMP_SENSOR_STAT_TEMP_VALID(val) == 0U) {
        return VTSS_RC_ERROR;
    }

    // See VML:'
    val = VTSS_X_HSIOWRAP_TEMP_SENSOR_STAT_TEMP(val);
#endif
    *chip_temp = (((i16)(val) * 3522 / 4096 - 1094) / 10);

    return VTSS_RC_OK;
}

#endif /* VTSS_FEATURE_TEMP_SENSOR */

/* ================================================================= *
 *  Miscellaneous
 * ================================================================= */

vtss_rc vtss_cil_misc_reg_read(struct vtss_state_s *vtss_state,
                               const vtss_chip_no_t chip_no,
                               const u32            addr,
                               u32 *const           value)
{
    return vtss_fa_rd(vtss_state, addr, value);
}

vtss_rc vtss_cil_misc_reg_write(struct vtss_state_s *vtss_state,
                                const vtss_chip_no_t chip_no,
                                const u32            addr,
                                const u32            value)
{
    return vtss_fa_wr(vtss_state, addr, value);
}

vtss_rc vtss_cil_misc_chip_id_get(struct vtss_state_s *vtss_state, vtss_chip_id_t *const chip_id)
{
    u32 value;

    REG_RD(VTSS_DEVCPU_GCB_CHIP_ID, &value);
    if (value == 0U || value == 0xffffffffU) {
        VTSS_E("CPU interface[%u] error, chipid: 0x%08x", vtss_state->chip_no, value);
        return VTSS_RC_ERROR;
    }
    chip_id->part_number = (u16)VTSS_X_DEVCPU_GCB_CHIP_ID_PART_ID(value);
    chip_id->revision = (u16)VTSS_X_DEVCPU_GCB_CHIP_ID_REV_ID(value);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_ptp_event_poll(struct vtss_state_s         *vtss_state,
                                     vtss_ptp_event_type_t *const ev_mask)
{
    u32 sticky, mask;
    u32 e = (u32)VTSS_PTP_NONE_EV;

    /* PTP events */
    REG_RD(VTSS_DEVCPU_PTP_PTP_PIN_INTR, &sticky);
    REG_WR(VTSS_DEVCPU_PTP_PTP_PIN_INTR, sticky);
    REG_RD(VTSS_DEVCPU_PTP_PTP_PIN_INTR_ENA, &mask);
    sticky &= mask; /* Only handle enabled sources */

    mask = VTSS_X_DEVCPU_PTP_PTP_PIN_INTR_INTR_PTP(1U << 0);
    e |= ((sticky & mask) > 0U ? (u32)VTSS_PTP_PIN_0_SYNC_EV : 0U);

    mask = VTSS_X_DEVCPU_PTP_PTP_PIN_INTR_INTR_PTP(1U << 1);
    e |= ((sticky & mask) > 0U ? (u32)VTSS_PTP_PIN_1_SYNC_EV : 0U);

    mask = VTSS_X_DEVCPU_PTP_PTP_PIN_INTR_INTR_PTP(1U << 2);
    e |= ((sticky & mask) > 0U ? (u32)VTSS_PTP_PIN_2_SYNC_EV : 0U);

    mask = VTSS_X_DEVCPU_PTP_PTP_PIN_INTR_INTR_PTP(1U << 3);
    e |= ((sticky & mask) > 0U ? (u32)VTSS_PTP_PIN_3_SYNC_EV : 0U);

    mask = VTSS_X_DEVCPU_PTP_PTP_PIN_INTR_INTR_PTP(1U << 4);
    e |= ((sticky & mask) > 0U ? (u32)VTSS_PTP_PIN_4_SYNC_EV : 0U);

    mask = VTSS_X_DEVCPU_PTP_PTP_PIN_INTR_INTR_PTP(1U << 5);
    e |= ((sticky & mask) > 0U ? (u32)VTSS_PTP_PIN_5_SYNC_EV : 0U);

    *ev_mask = (vtss_ptp_event_type_t)e;
    VTSS_D("sticky: 0x%x, ev_mask 0x%x", sticky, *ev_mask);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_ptp_event_enable(struct vtss_state_s  *vtss_state,
                                       vtss_ptp_event_type_t ev_mask,
                                       BOOL                  enable)
{
    u32 e = (u32)ev_mask, msk = 0;

    /* PTP masks */
    VTSS_D("ev_mask 0x%x, enable: %d", ev_mask, enable);

    if ((e & (u32)VTSS_PTP_PIN_0_SYNC_EV) > 0U) {
        msk |= VTSS_BIT(0);
    }
    if ((e & (u32)VTSS_PTP_PIN_1_SYNC_EV) > 0U) {
        msk |= VTSS_BIT(1);
    }
    if ((e & (u32)VTSS_PTP_PIN_2_SYNC_EV) > 0U) {
        msk |= VTSS_BIT(2);
    }
    if ((e & (u32)VTSS_PTP_PIN_3_SYNC_EV) > 0U) {
        msk |= VTSS_BIT(3);
    }
    if ((e & (u32)VTSS_PTP_PIN_4_SYNC_EV) > 0U) {
        msk |= VTSS_BIT(4);
    }
    if ((e & (u32)VTSS_PTP_PIN_5_SYNC_EV) > 0U) {
        msk |= VTSS_BIT(5);
    }
    if (msk > 0U) {
        REG_WRM_CTL(VTSS_DEVCPU_PTP_PTP_PIN_INTR_ENA, enable,
                    VTSS_F_DEVCPU_PTP_PTP_PIN_INTR_ENA_INTR_PTP_ENA(msk));
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_dev_all_event_poll(struct vtss_state_s             *vtss_state,
                                         vtss_dev_all_event_poll_t        poll_type,
                                         vtss_dev_all_event_type_t *const ev_mask)
{
    VTSS_E("Not implemented");
    return VTSS_RC_ERROR;
}

vtss_rc vtss_cil_misc_dev_all_event_enable(struct vtss_state_s      *vtss_state,
                                           vtss_port_no_t            port,
                                           vtss_dev_all_event_type_t ev_mask,
                                           BOOL                      enable)
{
    VTSS_E("Not implemented");
    return VTSS_RC_ERROR;
}

#ifdef VTSS_FEATURE_INTERRUPTS
vtss_rc vtss_cil_misc_intr_cfg(vtss_state_t *vtss_state,
                               const u32     intr_mask,
                               const BOOL    polarity,
                               const BOOL    enable)
{
    VTSS_E("Not implemented - use misc_irq_cfg");
    return VTSS_RC_ERROR;
}

vtss_rc vtss_cil_misc_intr_pol_negation(vtss_state_t *vtss_state)
{
    VTSS_E("Not implemented - use misc_irq_cfg");
    return VTSS_RC_OK;
}
#endif

#ifdef VTSS_FEATURE_IRQ_CONTROL

#define FA_IRQ_DEV_ALL    (0)
#define FA_IRQ_EXT0       (3)
#define FA_IRQ_EXT1       (4)
#define FA_IRQ_TIMER0     (9)
#define FA_IRQ_TIMER1     (10)
#define FA_IRQ_TIMER2     (11)
#define FA_IRQ_UART       (12)
#define FA_IRQ_UART2      (13)
#define FA_IRQ_TWI        (14)
#define FA_IRQ_TWI2       (15)
#define FA_IRQ_SIMC       (16)
#define FA_IRQ_SW0        (18)
#define FA_IRQ_SW1        (19)
#define FA_IRQ_SGPIO      (20)
#define FA_IRQ_SGPIO1     (21)
#define FA_IRQ_SGPIO2     (22)
#define FA_IRQ_GPIO       (23)
#define FA_IRQ_MIIM0_INTR (24)
#define FA_IRQ_MIIM1_INTR (25)
#define FA_IRQ_MIIM2_INTR (26)
#define FA_IRQ_ANA        (29)
#define FA_IRQ_PTP_RDY    (30)
#define FA_IRQ_PTP_SYNC   (31)

#define FA_IRQ_DEST_EXT0 0 /* IRQ destination EXT0 */
#define FA_IRQ_DEST_EXT1 1 /* IRQ destination EXT1 */

#define IRQ_DEST(conf) ((u32)(FA_IRQ_DEST_EXT0 + conf->destination))

static vtss_rc fa_misc_irq_remap(vtss_state_t                *vtss_state,
                                 u32                          mask,
                                 const vtss_irq_conf_t *const conf)
{
#if defined(VTSS_ARCH_SPARX5)
    u32 destination = IRQ_DEST(conf);

    /* Map to requested (single) destination */
    REG_WRM_CLR(VTSS_CPU_DST_INTR_MAP(FA_IRQ_DEST_EXT0), mask);
    REG_WRM_CLR(VTSS_CPU_DST_INTR_MAP(FA_IRQ_DEST_EXT1), mask);
    REG_WRM_SET(VTSS_CPU_DST_INTR_MAP(destination), mask);

    /* Always use sticky IRQ's */
    REG_WRM_CLR(VTSS_CPU_INTR_BYPASS, mask);

    /* Set up derived registers - PCIe */
    if (vtss_state->sys_config.using_pcie) {
        u32 external0, external1;
        // Enable PCIe IRQ
        REG_WRM_CLR(VTSS_CPU_PCIE_INTR_COMMON_CFG(0),
                    VTSS_M_CPU_PCIE_INTR_COMMON_CFG_PCIE_INTR_ENA);
        // Read current ext0 / ext1 mapping
        REG_RD(VTSS_CPU_DST_INTR_MAP(FA_IRQ_DEST_EXT0), &external0);
        REG_RD(VTSS_CPU_DST_INTR_MAP(FA_IRQ_DEST_EXT1), &external1);
        // Configure IRQ if external has a dest
        REG_WRM_CTL(VTSS_CPU_PCIE_INTR_CFG(0), (external0 != 0),
                    VTSS_F_CPU_PCIE_INTR_CFG_INTR_FALLING_ENA(1) |
                        VTSS_F_CPU_PCIE_INTR_CFG_INTR_RISING_ENA(1));
        REG_WRM_CTL(VTSS_CPU_PCIE_INTR_CFG(1), (external1 != 0),
                    VTSS_F_CPU_PCIE_INTR_CFG_INTR_FALLING_ENA(1) |
                        VTSS_F_CPU_PCIE_INTR_CFG_INTR_RISING_ENA(1));
        // Select EXT_DST1 if FA_IRQ_DEST_EXT1 non-zero
        REG_WRM_CTL(VTSS_CPU_PCIE_INTR_COMMON_CFG(0), (external1 != 0),
                    VTSS_F_CPU_PCIE_INTR_COMMON_CFG_LEGACY_MODE_INTR_SEL(1));
        // Enable PCIe if
        REG_WRM_CTL(VTSS_CPU_PCIE_INTR_COMMON_CFG(0), (external0 | external1),
                    VTSS_F_CPU_PCIE_INTR_COMMON_CFG_PCIE_INTR_ENA(1));
    }
#endif

    /* TBD - EXT  IRQ */
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_irq_cfg(vtss_state_t                *vtss_state,
                              const vtss_irq_t             irq,
                              const vtss_irq_conf_t *const conf)
{
    vtss_rc rc = VTSS_RC_OK;
    if (conf->destination > 1) {
        rc = VTSS_RC_ERROR;
    } else {
        switch (irq) {
        case VTSS_IRQ_SOFTWARE:
            rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_SW0) | VTSS_BIT(FA_IRQ_SW1), conf);
            break;
        case VTSS_IRQ_PTP_RDY:
            rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_PTP_RDY), conf);
            break;
        case VTSS_IRQ_PTP_SYNC:
            rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_PTP_SYNC), conf);
            break;
        case VTSS_IRQ_EXT0: rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_EXT0), conf); break;
        case VTSS_IRQ_SGPIO:
            rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_SGPIO1), conf);
            break;
        case VTSS_IRQ_SGPIO2:
            rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_SGPIO2), conf);
            break;
        case VTSS_IRQ_EXT1:    rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_EXT1), conf); break;
        case VTSS_IRQ_GPIO:    rc = fa_misc_irq_remap(vtss_state, VTSS_BIT(FA_IRQ_GPIO), conf); break;
        case VTSS_IRQ_DEV_ALL:
        default:               rc = VTSS_RC_ERROR;
        }
    }
    return rc;
}

vtss_rc vtss_cil_misc_irq_status(vtss_state_t *vtss_state, vtss_irq_status_t *status)
{
#if defined(VTSS_ARCH_SPARX5)
    u32 val, uio_irqs, dest;

    VTSS_MEMSET(status, 0, sizeof(*status));

    // Which interrupts are taken care of in user-space?
    if (vtss_state->sys_config.using_pcie) {
        // If running on an external CPU connected via PCIe, either external
        // IRQ0 or external IRQ1 may be routed through the PCIe interrupt. Which
        // one can be read from
        // CPU_CFG:PCIE:PCIE_INTR_COMMON_CFG.LEGACY_MODE_INTR_SEL.
        REG_RD(VTSS_CPU_PCIE_INTR_COMMON_CFG(0), &val);
        dest = VTSS_X_CPU_PCIE_INTR_COMMON_CFG_LEGACY_MODE_INTR_SEL(val) == 0 ? FA_IRQ_DEST_EXT0
                                                                              : FA_IRQ_DEST_EXT1;
    } else {
        // Internal CPU interrupts are handled directly in the kernel through
        // device tree
        return VTSS_RC_OK;
    }

    REG_RD(VTSS_CPU_DST_INTR_MAP(dest), &uio_irqs);

    // Who's interrupting?
    REG_RD(VTSS_CPU_INTR_IDENT, &val);

    // Only consider UIO interrupts
    val &= uio_irqs;

    status->raw_ident = val;
    REG_RD(VTSS_CPU_INTR_RAW, &status->raw_status);
    REG_RD(VTSS_CPU_INTR_ENA, &status->raw_mask);
    REG_WR(VTSS_CPU_INTR_ENA_CLR, val);
    status->raw_status &= uio_irqs;
    status->raw_mask &= uio_irqs;

    if (val & (VTSS_BIT(FA_IRQ_SGPIO1))) {
        status->active |= VTSS_BIT(VTSS_IRQ_SGPIO);
    }

    if (val & (VTSS_BIT(FA_IRQ_SGPIO2))) {
        status->active |= VTSS_BIT(VTSS_IRQ_SGPIO2);
    }

    if (val & (VTSS_BIT(FA_IRQ_EXT0))) {
        status->active |= VTSS_BIT(VTSS_IRQ_EXT0);
    }

    if (val & (VTSS_BIT(FA_IRQ_EXT1))) {
        status->active |= VTSS_BIT(VTSS_IRQ_EXT1);
    }

    if (val & (VTSS_BIT(FA_IRQ_SW0) | VTSS_BIT(FA_IRQ_SW1))) {
        status->active |= VTSS_BIT(VTSS_IRQ_SOFTWARE);
    }

    if (val & (VTSS_BIT(FA_IRQ_PTP_RDY))) {
        status->active |= VTSS_BIT(VTSS_IRQ_PTP_RDY);
    }

    if (val & (VTSS_BIT(FA_IRQ_PTP_SYNC))) {
        status->active |= VTSS_BIT(VTSS_IRQ_PTP_SYNC);
    }

    if (val & (VTSS_BIT(FA_IRQ_GPIO))) {
        status->active |= VTSS_BIT(VTSS_IRQ_GPIO);
    }
#endif

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_irq_enable(vtss_state_t *vtss_state, const vtss_irq_t irq, const BOOL enable)
{
    u32 mask = 0;
    switch (irq) {
    case VTSS_IRQ_SOFTWARE: mask = VTSS_BIT(FA_IRQ_SW0) | VTSS_BIT(FA_IRQ_SW1); break;
    case VTSS_IRQ_PTP_RDY:  mask = VTSS_BIT(FA_IRQ_PTP_RDY); break;
    case VTSS_IRQ_PTP_SYNC: mask = VTSS_BIT(FA_IRQ_PTP_SYNC); break;
    case VTSS_IRQ_EXT0:     mask = VTSS_BIT(FA_IRQ_EXT0); break;
    case VTSS_IRQ_EXT1:
        mask = VTSS_BIT(FA_IRQ_EXT1);
        VTSS_D("enable:%d, mask:0x%X", enable, mask);
        break;
    case VTSS_IRQ_SGPIO:
        mask = VTSS_BIT(FA_IRQ_SGPIO1);
        VTSS_D("enable:%d, mask:0x%X", enable, mask);
        break;
    case VTSS_IRQ_SGPIO2:
        mask = VTSS_BIT(FA_IRQ_SGPIO2);
        VTSS_D("enable:%d, mask:0x%X", enable, mask);
        break;
    case VTSS_IRQ_GPIO: mask = VTSS_BIT(FA_IRQ_GPIO); break;
    default:            return VTSS_RC_ERROR;
    }
    /* Ack sticky bits */
    REG_WR(VTSS_CPU_INTR_STICKY, mask);
    if (irq == VTSS_IRQ_FDMA_XTR) {
        /* VML files not available */
        /* REG_WRM_CTL(VTSS_CPU_CFG_FDMA_FDMA_INTR_ENA, enable, 1); /\* Always
         * using ch 1 *\/ */
        /* REG_WR(VTSS_CPU_INTR_ENA_SET, mask); /\* Always enable top FDMA
         * (cascading) IRQ *\/ */
    } else {
        if (enable) {
            REG_WR(VTSS_CPU_INTR_ENA_SET, mask);
        } else {
            REG_WR(VTSS_CPU_INTR_ENA_CLR, mask);
        }
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_IRQ_CONTROL */

vtss_rc vtss_cil_misc_poll_1sec(struct vtss_state_s *vtss_state)
{
    return vtss_fa_init_groups(vtss_state, VTSS_INIT_CMD_POLL);
}

vtss_rc vtss_cil_misc_mdio_conf_set(struct vtss_state_s          *vtss_state,
                                    const u8                      ctrl_id,
                                    const vtss_mdio_conf_t *const conf)
{
    u32 val, clk;

    if (ctrl_id >= (u8)VTSS_MIIM_CONTROLLERS) {
        VTSS_E("controller id not supported");
        return VTSS_RC_ERROR;
    }

    switch (vtss_state->init_conf.core_clock.freq) {
    case VTSS_CORE_CLOCK_180MHZ: clk = 180000000U; break;
    case VTSS_CORE_CLOCK_250MHZ: clk = 250000000U; break;
    case VTSS_CORE_CLOCK_328MHZ: clk = 328000000U; break;
    case VTSS_CORE_CLOCK_500MHZ: clk = 500000000U; break;
    case VTSS_CORE_CLOCK_625MHZ: clk = 625000000U; break;
    default:                     clk = 0U; break;
    }

    val = clk / (conf->miim_freq * 2U) - 1U;
    REG_WRM(VTSS_DEVCPU_GCB_MII_CFG(ctrl_id), VTSS_F_DEVCPU_GCB_MII_CFG_MIIM_CFG_PRESCALE(val),
            VTSS_M_DEVCPU_GCB_MII_CFG_MIIM_CFG_PRESCALE);

    return VTSS_RC_OK;
}

/* =================================================================
 *  Miscellaneous - GPIO
 * =================================================================*/

#if defined(VTSS_ARCH_LAN932X) && (VTSS_GPIOS != 0)
/* On LAN932X the GPIOs are the lines of the application subsystem PIO4
 * controller. GPIO4-35 are lines 0-31 of the first register group and
 * GPIO36-39 are lines 0-3 of the second group. GPIO0-3 belong to the
 * security subsystem PIO, which is not accessible.
 * The PIO is outside the switch core, so it is accessed through the VCore
 * shared bus at its CPU address. */
#define HB_PIO_GPIO_FIRST 4U
#define HB_APP_PIO4_BASE  0x50005000U
#define HB_PIO_GRP_SIZE   0x40U /* Bytes between the two register groups */
#define HB_PIO_MSKR       0x00U
#define HB_PIO_CFGR       0x04U
#define HB_PIO_PDSR       0x08U
#define HB_PIO_SODR       0x10U
#define HB_PIO_CODR       0x14U

static vtss_rc hb_pio_line_get(const vtss_gpio_no_t gpio_no, u32 *group, u32 *mask)
{
    u32 line;

    if (gpio_no < HB_PIO_GPIO_FIRST || gpio_no >= VTSS_GPIOS) {
        VTSS_E("gpio_no %u not supported", gpio_no);
        return VTSS_RC_ERROR;
    }
    line = gpio_no - HB_PIO_GPIO_FIRST;
    *group = line / 32U;
    *mask = VTSS_BIT(line % 32U);
    return VTSS_RC_OK;
}

static vtss_rc hb_pio_rd(vtss_state_t *vtss_state, u32 group, u32 reg, u32 *value)
{
    return lag_reg_indirect_access(vtss_state, HB_APP_PIO4_BASE + group * HB_PIO_GRP_SIZE + reg,
                                   value, FALSE);
}

static vtss_rc hb_pio_wr(vtss_state_t *vtss_state, u32 group, u32 reg, u32 value)
{
    return lag_reg_indirect_access(vtss_state, HB_APP_PIO4_BASE + group * HB_PIO_GRP_SIZE + reg,
                                   &value, TRUE);
}

/* Select the line(s) in PIO_MSKR, then apply the configuration in PIO_CFGR.
 * FUNC 0 is GPIO mode, FUNC 1-5 select the peripheral functions ALT1-5. */
static vtss_rc hb_pio_cfg_set(vtss_state_t *vtss_state, u32 group, u32 mask, u32 val, u32 msk)
{
    u32 cfg;

    VTSS_RC(hb_pio_wr(vtss_state, group, HB_PIO_MSKR, mask));
    VTSS_RC(hb_pio_rd(vtss_state, group, HB_PIO_CFGR, &cfg));
    cfg = (cfg & ~msk) | (val & msk);
    return hb_pio_wr(vtss_state, group, HB_PIO_CFGR, cfg);
}
#endif

vtss_rc vtss_fa_gpio_mode(vtss_state_t          *vtss_state,
                          const vtss_chip_no_t   chip_no,
                          const vtss_gpio_no_t   gpio_no,
                          const vtss_gpio_mode_t mode)
{
#if defined(VTSS_ARCH_LAN932X) && (VTSS_GPIOS != 0)
    u32 group, mask, func;

    VTSS_RC(hb_pio_line_get(gpio_no, &group, &mask));
    switch (mode) {
    case VTSS_GPIO_ALT_0:
    case VTSS_GPIO_IN:
        return hb_pio_cfg_set(vtss_state, group, mask, VTSS_F_PIO4_N_PIO_CFGR_NPCFGR(0U),
                              VTSS_M_PIO4_N_PIO_CFGR_NPCFGR | VTSS_M_PIO4_N_PIO_CFGR_NPDIR);
    case VTSS_GPIO_OUT:
        return hb_pio_cfg_set(vtss_state, group, mask,
                              VTSS_F_PIO4_N_PIO_CFGR_NPCFGR(0U) | VTSS_M_PIO4_N_PIO_CFGR_NPDIR,
                              VTSS_M_PIO4_N_PIO_CFGR_NPCFGR | VTSS_M_PIO4_N_PIO_CFGR_NPDIR);
    case VTSS_GPIO_ALT_1: func = 1U; break;
    case VTSS_GPIO_ALT_2: func = 2U; break;
    case VTSS_GPIO_ALT_3: func = 3U; break;
    case VTSS_GPIO_ALT_4: func = 4U; break;
    case VTSS_GPIO_ALT_5: func = 5U; break;
    default:              VTSS_E("illegal mode"); return VTSS_RC_ERROR;
    }
    return hb_pio_cfg_set(vtss_state, group, mask, VTSS_F_PIO4_N_PIO_CFGR_NPCFGR(func),
                          VTSS_M_PIO4_N_PIO_CFGR_NPCFGR);
#elif (VTSS_GPIOS != 0)
    vtss_rc rc = VTSS_RC_OK;
    u32     mask, alt_0 = 0U, alt_1 = 0U;
#if defined(VTSS_ARCH_LAN969X)
    u32 alt_2 = 0U;
#endif

    if (gpio_no >= 64U) {
        mask = VTSS_BIT(gpio_no - 64U);
    } else if (gpio_no >= 32U) {
        mask = VTSS_BIT(gpio_no - 32U);
    } else {
        mask = VTSS_BIT(gpio_no);
    }

    // Disable IRQ
    if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
        REG_WRM_CLR(VTSS_DEVCPU_GCB_GPIO_INTR_ENA2, mask);
#endif
    } else if (gpio_no >= 32U) {
        REG_WRM_CLR(VTSS_DEVCPU_GCB_GPIO_INTR_ENA1, mask);
    } else {
        REG_WRM_CLR(VTSS_DEVCPU_GCB_GPIO_INTR_ENA, mask);
    }
    switch (mode) {
    case VTSS_GPIO_OUT:
    case VTSS_GPIO_IN:
    case VTSS_GPIO_IN_INT:
        if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
            REG_WRM_CTL(VTSS_DEVCPU_GCB_GPIO_OE2, mode == VTSS_GPIO_OUT, mask);
#endif
        } else if (gpio_no >= 32U) {
            REG_WRM_CTL(VTSS_DEVCPU_GCB_GPIO_OE1, mode == VTSS_GPIO_OUT, mask);
        } else {
            REG_WRM_CTL(VTSS_DEVCPU_GCB_GPIO_OE, mode == VTSS_GPIO_OUT, mask);
        }
        break;
    case VTSS_GPIO_ALT_0: alt_0 = mask; break;
    case VTSS_GPIO_ALT_1: alt_1 = mask; break;
    case VTSS_GPIO_ALT_2:
        alt_0 = mask;
        alt_1 = mask;
        break;
    case VTSS_GPIO_ALT_3:
#if defined(VTSS_ARCH_LAN969X)
        alt_2 = mask;
#else
        VTSS_E("illegal mode");
        rc = VTSS_RC_ERROR;
#endif
        break;
    default:
        VTSS_E("illegal mode");
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);
    if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT2(0), alt_0, mask);
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT2(1), alt_1, mask);
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT2(2), alt_2, mask);
#endif
    } else if (gpio_no >= 32U) {
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT1(0), alt_0, mask);
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT1(1), alt_1, mask);
#if defined(VTSS_ARCH_LAN969X)
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT1(2), alt_2, mask);
#endif
    } else {
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT(0), alt_0, mask);
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT(1), alt_1, mask);
#if defined(VTSS_ARCH_LAN969X)
        REG_WRM(VTSS_DEVCPU_GCB_GPIO_ALT(2), alt_2, mask);
#endif
    }
    if (mode == VTSS_GPIO_IN_INT) {
        if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
            REG_WRM_SET(VTSS_DEVCPU_GCB_GPIO_INTR_ENA2, mask);
#endif
        } else if (gpio_no >= 32U) {
            REG_WRM_SET(VTSS_DEVCPU_GCB_GPIO_INTR_ENA1, mask);
        } else {
            REG_WRM_SET(VTSS_DEVCPU_GCB_GPIO_INTR_ENA, mask);
        }
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_gpio_mode(struct vtss_state_s   *vtss_state,
                                const vtss_chip_no_t   chip_no,
                                const vtss_gpio_no_t   gpio_no,
                                const vtss_gpio_mode_t mode)
{
    return vtss_fa_gpio_mode(vtss_state, chip_no, gpio_no, mode);
}

vtss_rc vtss_cil_misc_gpio_read(struct vtss_state_s *vtss_state,
                                const vtss_chip_no_t chip_no,
                                const vtss_gpio_no_t gpio_no,
                                BOOL *const          value)
{
#if defined(VTSS_ARCH_LAN932X) && (VTSS_GPIOS != 0)
    u32 val, group, mask;

    VTSS_RC(hb_pio_line_get(gpio_no, &group, &mask));
    VTSS_RC(hb_pio_rd(vtss_state, group, HB_PIO_PDSR, &val));
    *value = VTSS_BOOL(val & mask);
#elif (VTSS_GPIOS != 0)
    u32 val = 0U, mask = 0U;

    if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
        mask = VTSS_BIT(gpio_no - 64U);
        REG_RD(VTSS_DEVCPU_GCB_GPIO_IN2, &val);
#endif
    } else if (gpio_no >= 32U) {
        mask = VTSS_BIT(gpio_no - 32U);
        REG_RD(VTSS_DEVCPU_GCB_GPIO_IN1, &val);
    } else {
        mask = VTSS_BIT(gpio_no);
        REG_RD(VTSS_DEVCPU_GCB_GPIO_IN, &val);
    }

    *value = VTSS_BOOL(val & mask);
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_gpio_write(struct vtss_state_s *vtss_state,
                                 const vtss_chip_no_t chip_no,
                                 const vtss_gpio_no_t gpio_no,
                                 const BOOL           value)
{
#if defined(VTSS_ARCH_LAN932X) && (VTSS_GPIOS != 0)
    u32 group, mask;

    VTSS_RC(hb_pio_line_get(gpio_no, &group, &mask));
    VTSS_RC(hb_pio_wr(vtss_state, group, value ? HB_PIO_SODR : HB_PIO_CODR, mask));
#elif (VTSS_GPIOS != 0)
    u32 mask;

    if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
        mask = VTSS_BIT(gpio_no - 64U);
        if (value) {
            REG_WR(VTSS_DEVCPU_GCB_GPIO_OUT_SET2, mask);
        } else {
            REG_WR(VTSS_DEVCPU_GCB_GPIO_OUT_CLR2, mask);
        }
#endif
    } else if (gpio_no >= 32U) {
        mask = VTSS_BIT(gpio_no - 32U);
        if (value) {
            REG_WR(VTSS_DEVCPU_GCB_GPIO_OUT_SET1, mask);
        } else {
            REG_WR(VTSS_DEVCPU_GCB_GPIO_OUT_CLR1, mask);
        }
    } else {
        mask = VTSS_BIT(gpio_no);
        if (value) {
            REG_WR(VTSS_DEVCPU_GCB_GPIO_OUT_SET, mask);
        } else {
            REG_WR(VTSS_DEVCPU_GCB_GPIO_OUT_CLR, mask);
        }
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_gpio_event_poll(struct vtss_state_s *vtss_state,
                                      const vtss_chip_no_t chip_no,
                                      BOOL *const          events)
{
#if defined(VTSS_ARCH_LAN932X)
    // GPIO interrupts are not supported on LAN932X
#elif (VTSS_GPIOS != 0)
    u32 pending, mask, i;

    REG_RD(VTSS_DEVCPU_GCB_GPIO_INTR, &pending);
    REG_RD(VTSS_DEVCPU_GCB_GPIO_INTR_ENA, &mask);
    pending &= mask;
    REG_WR(VTSS_DEVCPU_GCB_GPIO_INTR, pending);

    for (i = 0U; i < 32U; i++) {
        events[i] = ((pending & VTSS_BIT(i)) > 0U);
    }

    REG_RD(VTSS_DEVCPU_GCB_GPIO_INTR1, &pending);
    REG_RD(VTSS_DEVCPU_GCB_GPIO_INTR_ENA1, &mask);
    pending &= mask;
    REG_WR(VTSS_DEVCPU_GCB_GPIO_INTR1, pending);

    for (i = 32U; i < 64U; i++) {
        events[i] = ((pending & VTSS_BIT(i - 32U)) > 0U);
    }

#if defined(VTSS_ARCH_LAN969X)
    REG_RD(VTSS_DEVCPU_GCB_GPIO_INTR2, &pending);
    REG_RD(VTSS_DEVCPU_GCB_GPIO_INTR_ENA2, &mask);
    pending &= mask;
    REG_WR(VTSS_DEVCPU_GCB_GPIO_INTR2, pending);

    for (i = 64U; i < VTSS_GPIOS; i++) {
        events[i] = ((pending & VTSS_BIT(i - 64U)) > 0U);
    }
#endif
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_gpio_event_enable(struct vtss_state_s *vtss_state,
                                        const vtss_chip_no_t chip_no,
                                        const vtss_gpio_no_t gpio_no,
                                        const BOOL           enable)
{
#if defined(VTSS_ARCH_LAN932X)
    // GPIO interrupts are not supported on LAN932X
    return VTSS_RC_ERROR;
#elif (VTSS_GPIOS != 0)
    u32 mask;

    if (gpio_no >= 64U) {
#if defined(VTSS_ARCH_LAN969X)
        mask = VTSS_BIT(gpio_no - 64U);
        REG_WRM_CTL(VTSS_DEVCPU_GCB_GPIO_INTR_ENA2, enable, mask);
#endif
    } else if (gpio_no >= 32U) {
        mask = VTSS_BIT(gpio_no - 32U);
        REG_WRM_CTL(VTSS_DEVCPU_GCB_GPIO_INTR_ENA1, enable, mask);
    } else {
        mask = VTSS_BIT(gpio_no);
        REG_WRM_CTL(VTSS_DEVCPU_GCB_GPIO_INTR_ENA, enable, mask);
    }
#endif
    return VTSS_RC_OK;
}

static vtss_rc fa_sgpio_init(vtss_state_t *vtss_state)
{
    u32 bit;

#if defined(VTSS_ARCH_SPARX5)
    // Gotta change the interrupt type for all SGPIOs from its default,
    // which is level, to something else to avoid spurious interrupts
    // when failing or unable (due to board layout) to initialize the
    // polarity of the level interrupts correct.
    for (u32 grp = 0; grp < VTSS_SGPIO_GROUPS; grp++) {
        for (bit = 0; bit < 4; bit++) {
            // Enable rising edge triggered interrupt
            REG_WR(VTSS_DEVCPU_GCB_SIO_INTR_TRIGGER0(grp, bit), 0xFFFFFFFF);
            REG_WR(VTSS_DEVCPU_GCB_SIO_INTR_TRIGGER1(grp, bit), 0xFFFFFFFF);
        }
    }
#else
    for (bit = 0U; bit < 4U; bit++) {
        // Enable rising edge triggered interrupt
        REG_WR(VTSS_DEVCPU_GCB_SIO_INTR_TRIGGER0(bit), 0xFFFFFFFFU);
        REG_WR(VTSS_DEVCPU_GCB_SIO_INTR_TRIGGER1(bit), 0xFFFFFFFFU);
    }
#endif
    return VTSS_RC_OK;
}

// Switch Device PCS signal detect to SGPIO bit mapping.
// FA: 1) Bit 0 for sio ports (SD) are statically mapped to a port device
//        The SIO to DEV mapping can be found in the datasheet
//     2) The mapping can be overridden by manual mapping in the below function
// LA: No static routing.
//     The SIO to DEV (SD) mapping must be set in the below function
static vtss_rc fa_sgpio_sd_map_set(vtss_state_t *vtss_state)
{
    vtss_port_no_t         port_no;
    vtss_port_sgpio_map_t *sd_map;
    u32                    bit_index;

    for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
        sd_map = &vtss_state->port.map[port_no].sd_map;
#if defined(VTSS_ARCH_SPARX5)
        if (sd_map->action == VTSS_SD_SGPIO_MAP_IGNORE) {
            // Static mapping is used
            continue;
        }
        /* Enable/disable mapping globally */
        BOOL ena = sd_map->action == VTSS_SD_SGPIO_MAP_ENABLE ? TRUE : FALSE;
        REG_WRM(VTSS_DEVCPU_GCB_HW_SGPIO_SD_CFG, VTSS_F_DEVCPU_GCB_HW_SGPIO_SD_CFG_SD_MAP_SEL(ena),
                VTSS_M_DEVCPU_GCB_HW_SGPIO_SD_CFG_SD_MAP_SEL);
        if (!ena) {
            return VTSS_RC_OK;
        }
#endif
        /* Each device can be mapped to any of the bit in the SGPIOs which
           consist of: 1 (la) or 3 (fa) groups, 32 ports in each group and 4
           bits for each port = 384 bits */
        bit_index = sd_map->group * 32U * 4U + sd_map->port * 4U + sd_map->bit;
#if defined(VTSS_ARCH_SPARX5)
        if (bit_index > 384) {
            VTSS_E("sgpio index %d out of bounds", bit_index);
            return VTSS_RC_ERROR;
        }
#else
        if (sd_map->action == VTSS_SD_SGPIO_MAP_IGNORE) {
            // Igonore means default, SD is bit 0 for each SGPIO port
            bit_index = VTSS_CHIP_PORT(port_no) * 4U;
        } else if (bit_index > 128U) {
            VTSS_E("sgpio index %d out of bounds", bit_index);
            return VTSS_RC_ERROR;
        } else {
            // Empty on purpose
        }
#endif
        REG_WR(VTSS_DEVCPU_GCB_HW_SGPIO_TO_SD_MAP_CFG(VTSS_CHIP_PORT(port_no)), bit_index);
    }
    return VTSS_RC_OK;
}

/* PCS signal detect to GPIO SD mapping  */
/* Note the map functionality needs to be enabled through GPIO ALT mode */
static vtss_rc fa_gpio_sd_map_set(vtss_state_t *vtss_state)
{
#if (VTSS_GPIOS != 0) && !defined(VTSS_ARCH_LAN932X)
    vtss_port_no_t      port_no;
    vtss_gpio_sd_map_t *sd_map;
    u32                 port;

    for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
        sd_map = &vtss_state->port.map[port_no].sd_gpio_map;
        if (!sd_map->enable) {
            continue;
        }
        port = VTSS_CHIP_PORT(port_no);
#if defined(VTSS_ARCH_SPARX5)
        if (sd_map->sfp_sd > 31) {
            VTSS_E("SD index %d not supported", sd_map->sfp_sd);
            return VTSS_RC_ERROR;
        }
        REG_WR(VTSS_DEVCPU_GCB_GPIO_SD_MAP(sd_map->sfp_sd), port);
#else // Laguna
        if (sd_map->sfp_sd > 9U) {
            VTSS_E("SD index %d not supported", sd_map->sfp_sd);
            return VTSS_RC_ERROR;
        }
        REG_WR(VTSS_DEVCPU_GCB_GPIO_SD_DEV_MAP(sd_map->sfp_sd), port);
#endif
    }
#endif
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_sgpio_event_poll(struct vtss_state_s     *vtss_state,
                                       const vtss_chip_no_t     chip_no,
                                       const vtss_sgpio_group_t group,
                                       const u32                bit,
                                       BOOL *const              events)
{
    u32 i, val;

#if defined(VTSS_ARCH_SPARX5)
    REG_RD(VTSS_DEVCPU_GCB_SIO_INTR_IDENT(group, bit), &val);
    REG_WR(VTSS_DEVCPU_GCB_SIO_INTR(group, bit), val); /* Clear pending */
#else
    REG_RD(VTSS_DEVCPU_GCB_SIO_INTR_IDENT(bit), &val);
    REG_WR(VTSS_DEVCPU_GCB_SIO_INTR(bit), val); /* Clear pending */
#endif

    VTSS_I("SGPIO%u Interrupt ident for bit %u: 0x%08x", group, bit, val);

    /* Setup serial IO port enable register */
    for (i = 0U; i < VTSS_SGPIO_PORTS; i++) {
        events[i] = ((val & VTSS_BIT(i)) > 0U);
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_sgpio_event_enable(struct vtss_state_s     *vtss_state,
                                         const vtss_chip_no_t     chip_no,
                                         const vtss_sgpio_group_t group,
                                         const u32                port,
                                         const u32                bit,
                                         const BOOL               enable)
{
    u32 mask = VTSS_BIT(port);

    if (enable) {
        VTSS_D("group:%d mask:0x%X, bit:0x%X, 0x%X", group, mask, bit,
               VTSS_F_DEVCPU_GCB_SIO_INTR_ENA_SIO_INTR_ENA(1 << bit));
#if defined(VTSS_ARCH_SPARX5)
        REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR(group, bit), mask,
                mask); // Clear any pending interrupts, so we don't get any
                       // spurious interrupt when we enable.
        REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR_ENA(group, bit), mask,
                mask); // Enable only the group/bit in question.
#else
        REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR(bit), mask, mask);
        REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR_ENA(bit), mask, mask);
#endif
    } else {
        VTSS_D("Disable port:%d, group:%d, bit:%d", port, group, bit);
#if defined(VTSS_ARCH_SPARX5)
        REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR_ENA(group, bit), 0, mask);
#else
        REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR_ENA(bit), 0, mask);
#endif
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_sgpio_conf_set(struct vtss_state_s           *vtss_state,
                                     const vtss_chip_no_t           chip_no,
                                     const vtss_sgpio_group_t       group,
                                     const vtss_sgpio_conf_t *const conf)
{
    vtss_rc rc = VTSS_RC_OK;
    u32     i, port, val = 0U, pol = 0U, bmode[2], bit_idx, value, mask, offs, width;
    BOOL    pol_high;
    u32     clk_period_ps = vtss_fa_clk_period(vtss_state->init_conf.core_clock.freq);
    u32     sys_clk_period = clk_period_ps / 100U;
    u32     sio_clk_freq_div;

    if (conf->clock_freq_khz != 0U) {
        sio_clk_freq_div = (u32)(1000000000ULL / ((u64)clk_period_ps * (u64)conf->clock_freq_khz));
    } else {
#if defined(VTSS_ARCH_SPARX5)
        sio_clk_freq_div = 50U; /* 5,10,12.5 MHz (250/500/625Mhz core clock)*/
#else
        sio_clk_freq_div = 65U; /* 5 Mhz (328Mhz core clock) */
#endif
    }

    /* Setup serial IO port enable register */
    for (port = 0U; port < 32U; port++) {
        if (conf->port_conf[port].enabled) {
            val |= VTSS_BIT(port);
        }
    }

    /*
     * Setup general configuration register
     *
     * The burst gap is 0x1f(33.55ms)
     * The load signal is active low
     * The auto burst repeat function is on
     * The SIO reverse output is off
     */
    for (i = 0U; i < 2U; i++) {
        switch (conf->bmode[i]) {
        case VTSS_SGPIO_BMODE_TOGGLE:
            if (i == 0U) {
                VTSS_E("blink mode 0 does not support TOGGLE (group:%d)", group);
                return VTSS_RC_ERROR;
            }
            bmode[i] = 3U;
            break;
        case VTSS_SGPIO_BMODE_0_625:
            if (i == 1U) {
                VTSS_E("blink mode 1 does not support 0.625 Hz");
                return VTSS_RC_ERROR;
            }
            bmode[i] = 3U;
            break;
        case VTSS_SGPIO_BMODE_1_25: bmode[i] = 2U; break;
        case VTSS_SGPIO_BMODE_2_5:  bmode[i] = 1U; break;
        case VTSS_SGPIO_BMODE_5:    bmode[i] = 0U; break;
        default:                    rc = VTSS_RC_ERROR; break;
        }
        VTSS_RC(rc);
    }

    value = (VTSS_F_DEVCPU_GCB_SIO_CFG_SIO_BMODE_0(bmode[0]) |
             VTSS_F_DEVCPU_GCB_SIO_CFG_SIO_BMODE_1(bmode[1]) |
             VTSS_F_DEVCPU_GCB_SIO_CFG_SIO_BURST_GAP(0) |
             VTSS_F_DEVCPU_GCB_SIO_CFG_SIO_PORT_WIDTH((u32)conf->bit_count - 1U) |
             VTSS_F_DEVCPU_GCB_SIO_CFG_SIO_AUTO_REPEAT(1));
    mask = (VTSS_M_DEVCPU_GCB_SIO_CFG_SIO_BMODE_0 | VTSS_M_DEVCPU_GCB_SIO_CFG_SIO_BMODE_1 |
            VTSS_M_DEVCPU_GCB_SIO_CFG_SIO_BURST_GAP | VTSS_M_DEVCPU_GCB_SIO_CFG_SIO_PORT_WIDTH |
            VTSS_M_DEVCPU_GCB_SIO_CFG_SIO_AUTO_REPEAT);
#if defined(VTSS_ARCH_SPARX5)
    REG_WR(VTSS_DEVCPU_GCB_SIO_PORT_ENA(group), val);
    REG_WRM(VTSS_DEVCPU_GCB_SIO_CFG(group), value, mask);
    REG_WRM(VTSS_DEVCPU_GCB_SIO_CLOCK(group),
            VTSS_F_DEVCPU_GCB_SIO_CLOCK_SIO_CLK_FREQ(sio_clk_freq_div) |
                VTSS_F_DEVCPU_GCB_SIO_CLOCK_SYS_CLK_PERIOD(sys_clk_period),
            VTSS_M_DEVCPU_GCB_SIO_CLOCK_SIO_CLK_FREQ | VTSS_M_DEVCPU_GCB_SIO_CLOCK_SYS_CLK_PERIOD);
#else
    REG_WR(VTSS_DEVCPU_GCB_SIO_PORT_ENA, val);
    REG_WRM(VTSS_DEVCPU_GCB_SIO_CFG, value, mask);
    REG_WRM(VTSS_DEVCPU_GCB_SIO_CLOCK,
            VTSS_F_DEVCPU_GCB_SIO_CLOCK_SIO_CLK_FREQ(sio_clk_freq_div) |
                VTSS_F_DEVCPU_GCB_SIO_CLOCK_SYS_CLK_PERIOD(sys_clk_period),
            VTSS_M_DEVCPU_GCB_SIO_CLOCK_SIO_CLK_FREQ | VTSS_M_DEVCPU_GCB_SIO_CLOCK_SYS_CLK_PERIOD);
#endif

    /*
     * Configuration of output data values
     * The placement of the source select bits for each output bit in the
     * register: Output bit0 : (2 downto 0) Output bit1 : (5 downto 3) Output
     * bit2 : (8 downto 6) Output bit3 : (11 downto 9)
     */

    /* The VTSS_SGPIO_MODE_*_ACTIVITY_INV modes are not directly supported in
     * the BIT_SOURCE field */
    /* Instead, the INV can be accomplished through the polarity bit */

    for (port = 0U; port < 32U; port++) {
        mask = VTSS_BIT(port);
#if defined(VTSS_ARCH_SPARX5)
        REG_RD(VTSS_DEVCPU_GCB_SIO_PORT_CFG(group, port), &val);
#else
        REG_RD(VTSS_DEVCPU_GCB_SIO_PORT_CFG(port), &val);
#endif
        pol = 0U;
        for (bit_idx = 0U; bit_idx < 4U; bit_idx++) {
            if (conf->port_conf[port].mode[bit_idx] == VTSS_SGPIO_MODE_NO_CHANGE) {
                continue;
            }
            /* Set output bit n */
            offs = (bit_idx * 3U);
            width = 3U;
            if (conf->port_conf[port].mode[bit_idx] == VTSS_SGPIO_MODE_0_ACTIVITY_INV) {
                val |= VTSS_ENCODE_BITFIELD(VTSS_SGPIO_MODE_0_ACTIVITY, offs, width);
                pol |= VTSS_BIT(bit_idx); // Inversed polarity
            } else if (conf->port_conf[port].mode[bit_idx] == VTSS_SGPIO_MODE_1_ACTIVITY_INV) {
                val |= VTSS_ENCODE_BITFIELD(VTSS_SGPIO_MODE_1_ACTIVITY, offs, width);
                pol |= VTSS_BIT(bit_idx); // Inversed polarity
            } else {
                val |= VTSS_ENCODE_BITFIELD(conf->port_conf[port].mode[bit_idx], offs, width);
            }

            // Setup the interrupt polarity
            pol_high = conf->port_conf[port].int_pol_high[bit_idx];
            value = (pol_high ? 0U : mask);
#if defined(VTSS_ARCH_SPARX5)
            REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR_POL(group, bit_idx), value, mask);
#else
            REG_WRM(VTSS_DEVCPU_GCB_SIO_INTR_POL(bit_idx), value, mask);
#endif
            VTSS_N("group:%d, port:%d, bit_idx:%d, int_pol_high:%d", group, port, bit_idx,
                   pol_high);
        }
        value = (VTSS_F_DEVCPU_GCB_SIO_PORT_CFG_PWM_SOURCE(0) | // While PCB-134
                                                                // is unstable
                 VTSS_F_DEVCPU_GCB_SIO_PORT_CFG_BIT_POLARITY(pol) |
                 VTSS_F_DEVCPU_GCB_SIO_PORT_CFG_BIT_SOURCE(val));
        mask = (VTSS_M_DEVCPU_GCB_SIO_PORT_CFG_PWM_SOURCE |
                VTSS_M_DEVCPU_GCB_SIO_PORT_CFG_BIT_POLARITY |
                VTSS_M_DEVCPU_GCB_SIO_PORT_CFG_BIT_SOURCE);
#if defined(VTSS_ARCH_SPARX5)
        REG_WRM(VTSS_DEVCPU_GCB_SIO_PORT_CFG(group, port), value, mask);
#else
        REG_WRM(VTSS_DEVCPU_GCB_SIO_PORT_CFG(port), value, mask);
#endif
    }

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_sgpio_read(struct vtss_state_s     *vtss_state,
                                 const vtss_chip_no_t     chip_no,
                                 const vtss_sgpio_group_t group,
                                 vtss_sgpio_port_data_t   data[VTSS_SGPIO_PORTS])
{
    u32 i, port, value;

    for (i = 0U; i < 4U; i++) {
#if defined(VTSS_ARCH_SPARX5)
        REG_RD(VTSS_DEVCPU_GCB_SIO_INPUT_DATA(group, i), &value);
#else
        REG_RD(VTSS_DEVCPU_GCB_SIO_INPUT_DATA(i), &value);
#endif
        for (port = 0U; port < 32U; port++) {
            data[port].value[i] = ((value & VTSS_BIT(port)) > 0U);
        }
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_TC10)
vtss_rc vtss_cil_misc_tc10_conf_set(struct vtss_state_s *vtss_state)
{
    vtss_tc10_inh_mode_t m = vtss_state->misc.tc10_conf.inh_mode;
    u32                  val;

    if (m == VTSS_TC10_INH_MODE_NORMAL) {
        val = 1;
    } else if (m == VTSS_TC10_INH_MODE_HIGH) {
        val = 2;
    } else {
        val = 0;
    }
    REG_WRM(VTSS_TC10_WKP_COM_CTL0, VTSS_F_TC10_WKP_COM_CTL0_INH_EN(val),
            VTSS_M_TC10_WKP_COM_CTL0_INH_EN);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_misc_tc10_ctrl_set(struct vtss_state_s          *vtss_state,
                                    const vtss_tc10_ctrl_t *const ctrl)
{
    if (ctrl->wake_out_exec) {
        REG_WRM(VTSS_TC10_WKP_COM_CTL3, VTSS_F_TC10_WKP_COM_CTL3_WK_OUT_PIN_REQ(1),
                VTSS_M_TC10_WKP_COM_CTL3_WK_OUT_PIN_REQ);
    }

    return VTSS_RC_OK;
}
#endif

/* - Debug print --------------------------------------------------- */

#define FA_DEBUG_GPIO(ss, addr, name) FA_DEBUG_REG_NAME(ss, DEVCPU_GCB, GPIO_##addr, "GPIO_" name)
#define FA_DEBUG_SIO(ss, addr, name)  FA_DEBUG_REG_NAME(ss, DEVCPU_GCB, SIO_##addr, "SIO_" name)
#define FA_DEBUG_SIO_INST(ss, addr, i, name)                                                       \
    vtss_fa_debug_reg_inst(vtss_state, ss, REG_ADDR(VTSS_DEVCPU_GCB_SIO_##addr), i, "SIO_" name)
#define FA_DEBUG_TGT(ss, name) jr_debug_tgt(ss, #name, VTSS_TO_##name)

static vtss_rc fa_debug_misc(vtss_state_t                  *vtss_state,
                             lmu_ss_t                      *ss,
                             const vtss_debug_info_t *const info)
{
    u32           i, g;
    lmu_fmt_buf_t buf;

    pr("Name          Target\n");
#if (VTSS_GPIOS != 0) && !defined(VTSS_ARCH_LAN932X)
    vtss_fa_debug_reg_header(ss, "GPIOs");
    FA_DEBUG_GPIO(ss, OUT, "OUT");
    FA_DEBUG_GPIO(ss, OUT1, "OUT1");
    FA_DEBUG_GPIO(ss, OE, "OE");
    FA_DEBUG_GPIO(ss, OE1, "OE1");
    FA_DEBUG_GPIO(ss, IN, "IN");
    FA_DEBUG_GPIO(ss, IN1, "IN1");
    FA_DEBUG_GPIO(ss, INTR, "INTR");
    FA_DEBUG_GPIO(ss, INTR_ENA, "INTR_ENA");
    FA_DEBUG_GPIO(ss, INTR_IDENT, "INTR_IDENT");
    FA_DEBUG_GPIO(ss, ALT(0), "ALT_0(0-31)");
    FA_DEBUG_GPIO(ss, ALT(1), "ALT_1(0-31)");
    FA_DEBUG_GPIO(ss, ALT1(0), "ALT1_0(32-63)");
    FA_DEBUG_GPIO(ss, ALT1(1), "ALT1_1(32-63)");
    pr("\n");
#endif
    for (g = 0U; g < VTSS_SGPIO_GROUPS; g++) {
        VTSS_FMT(buf, "SGPIOs Group:%u", g);
        vtss_fa_debug_reg_header(ss, buf.s);
        for (i = 0U; i < 4U; i++) {
#if defined(VTSS_ARCH_SPARX5)
            FA_DEBUG_SIO_INST(ss, INPUT_DATA(g, i), i, "INPUT_DATA");
            FA_DEBUG_SIO_INST(ss, INTR_POL(g, i), i, "INTR_POL");
            FA_DEBUG_SIO_INST(ss, INTR(g, i), i, "INTR");
            FA_DEBUG_SIO_INST(ss, INPUT_DATA(g, i), i, "INPUT_DATA");
            FA_DEBUG_SIO_INST(ss, INTR_POL(g, i), i, "INTR_POL");
            FA_DEBUG_SIO_INST(ss, INTR(g, i), i, "INTR");
#else
            FA_DEBUG_SIO_INST(ss, INPUT_DATA(i), i, "INPUT_DATA");
            FA_DEBUG_SIO_INST(ss, INTR_POL(i), i, "INTR_POL");
            FA_DEBUG_SIO_INST(ss, INTR(i), i, "INTR");
            FA_DEBUG_SIO_INST(ss, INPUT_DATA(i), i, "INPUT_DATA");
            FA_DEBUG_SIO_INST(ss, INTR_POL(i), i, "INTR_POL");
            FA_DEBUG_SIO_INST(ss, INTR(i), i, "INTR");
#endif
        }
#if defined(VTSS_ARCH_SPARX5)
        FA_DEBUG_SIO(ss, PORT_ENA(g), "PORT_ENA");
        FA_DEBUG_SIO(ss, CFG(g), "CFG");
        FA_DEBUG_SIO(ss, CLOCK(g), "CLOCK");
#else
        FA_DEBUG_SIO(ss, PORT_ENA, "PORT_ENA");
        FA_DEBUG_SIO(ss, CFG, "CFG");
        FA_DEBUG_SIO(ss, CLOCK, "CLOCK");
#endif
        for (i = 0U; i < 32U; i++) {
#if defined(VTSS_ARCH_SPARX5)
            FA_DEBUG_SIO_INST(ss, PORT_CFG(g, i), i, "PORT_CFG");
#else
            FA_DEBUG_SIO_INST(ss, PORT_CFG(i), i, "PORT_CFG");
#endif
        }
        pr("\n");
    }

#if defined(VTSS_CPU_INTR_RAW)
    vtss_fa_debug_reg_header(ss, "IRQs");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_RAW, "INTR_RAW");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_TRIGGER(0), "INTR_TRIGGER(0)");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_FORCE, "INTR_FORCE");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_STICKY, "INTR_STICKY");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_BYPASS, "INTR_BYPASS");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_ENA, "INTR_ENA");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_ENA_CLR, "INTR_ENA_CLR");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_ENA_SET, "INTR_ENA_SET");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_IDENT, "INTR_IDENT");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_ENA, "DEV_INTR_ENA");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_STICKY, "DEV_INTR_STICKY");
    FA_DEBUG_REG_NAME(ss, CPU, INTR_IDENT, "DEV_INTR_IDENT");
    FA_DEBUG_REG_NAME(ss, CPU, EXT_SRC_INTR_POL, "EXT_SRC_INTR_POL");
    FA_DEBUG_REG_NAME(ss, CPU, EXT_DST_INTR_POL, "EXT_DST_INTR_POL");
    FA_DEBUG_REG_NAME(ss, CPU, EXT_DST_INTR_DRV, "EXT_DST_INTR_DRV");
#endif

#if defined(VTSS_FEATURE_TC10)
    vtss_fa_debug_reg_header(ss, "TC10");
    FA_DEBUG_REG_NAME(ss, TC10, WKP_COM_CTL0, "COM_CTRL0");
#endif

    return VTSS_RC_OK;
}

vtss_rc vtss_fa_misc_debug_print(vtss_state_t                  *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    VTSS_RC(vtss_debug_print_group(VTSS_DEBUG_GROUP_MISC, fa_debug_misc, vtss_state, ss, info));
    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

vtss_rc vtss_fa_misc_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    if (cmd == VTSS_INIT_CMD_INIT) {
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_INIT, 20);
        VTSS_RC(fa_sgpio_init(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_INIT, 20);
    } else if (cmd == VTSS_INIT_CMD_PORT_MAP) {
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_PMAP, 20);
        VTSS_RC(fa_sgpio_sd_map_set(vtss_state));
        VTSS_RC(fa_gpio_sd_map_set(vtss_state));
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_PMAP, 20);
    } else {
        // Empty on purpose
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_ARCH_SPARX5 || VTSS_ARCH_LAN969X */
