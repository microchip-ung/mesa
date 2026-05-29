// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"

#if defined(VTSS_FEATURE_MISC)

/* Read register */
vtss_rc vtss_reg_read(const vtss_inst_t    inst,
                      const vtss_chip_no_t chip_no,
                      const u32            addr,
                      u32 *const           value)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_reg_read(vtss_state, chip_no, addr, value);
        VTSS_N("addr: 0x%08x, value: 0x%08x", addr, *value);
    }
    VTSS_EXIT();

    return rc;
}

/* Write register */
vtss_rc vtss_reg_write(const vtss_inst_t    inst,
                       const vtss_chip_no_t chip_no,
                       const u32            addr,
                       const u32            value)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_reg_write(vtss_state, chip_no, addr, value);
        VTSS_N("addr: 0x%08x, value: 0x%08x", addr, value);
    }
    VTSS_EXIT();

    return rc;
}

/* Write masked to register */
vtss_rc vtss_reg_write_masked(const vtss_inst_t    inst,
                              const vtss_chip_no_t chip_no,
                              const u32            addr,
                              const u32            value,
                              const u32            mask)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;
    u32           val = 0U; /* Please Lint */

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_cil_misc_reg_read(vtss_state, chip_no, addr, &val)) == VTSS_RC_OK) {
            val = ((val & ~mask) | (value & mask));
            rc = vtss_cil_misc_reg_write(vtss_state, chip_no, addr, val);
            VTSS_D("addr: 0x%08x, value: 0x%08x", addr, val);
        }
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_chip_id_get(const vtss_inst_t inst, vtss_chip_id_t *const chip_id)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_chip_id_get(vtss_state, chip_id);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_intr_sticky_clear(const vtss_inst_t inst, u32 ext) { return VTSS_RC_ERROR; }

vtss_rc vtss_poll_1sec(const vtss_inst_t inst)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_poll_1sec(vtss_state);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_mdio_conf_set(const vtss_inst_t             inst,
                           const u8                      ctrl_id,
                           const vtss_mdio_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc = VTSS_RC_ERROR;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_mdio_conf_set(vtss_state, ctrl_id, conf);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ptp_event_poll(const vtss_inst_t inst, vtss_ptp_event_type_t *const ev_mask)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_ptp_event_poll(vtss_state, ev_mask);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ptp_event_enable(const vtss_inst_t           inst,
                              const vtss_ptp_event_type_t ev_mask,
                              const BOOL                  enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if ((u32)ev_mask != 0U) {
            rc = vtss_cil_misc_ptp_event_enable(vtss_state, ev_mask, enable);
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_dev_all_event_poll(const vtss_inst_t                inst,
                                const vtss_dev_all_event_poll_t  poll_type,
                                vtss_dev_all_event_type_t *const ev_mask)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_dev_all_event_poll(vtss_state, poll_type, ev_mask);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_dev_all_event_enable(const vtss_inst_t               inst,
                                  const vtss_port_no_t            port_no,
                                  const vtss_dev_all_event_type_t ev_mask,
                                  const BOOL                      enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK &&
        ((u32)ev_mask != 0U)) {
        rc = vtss_cil_misc_dev_all_event_enable(vtss_state, port_no, ev_mask, enable);
    }
    VTSS_EXIT();
    return rc;
}

#if defined(VTSS_GPIOS)
static vtss_rc vtss_gpio_no_check(vtss_state_t *vtss_state, const vtss_gpio_no_t gpio_no)
{
    if (gpio_no > VTSS_GPIOS) {
        VTSS_E("%s: illegal gpio_no: %u/%u", vtss_func, gpio_no, VTSS_GPIOS);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_gpio_mode_set(const vtss_inst_t      inst,
                           const vtss_chip_no_t   chip_no,
                           const vtss_gpio_no_t   gpio_no,
                           const vtss_gpio_mode_t mode)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_gpio_no_check(vtss_state, gpio_no)) == VTSS_RC_OK) {
            rc = vtss_cil_misc_gpio_mode(vtss_state, chip_no, gpio_no, mode);
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_gpio_direction_set(const vtss_inst_t    inst,
                                const vtss_chip_no_t chip_no,
                                const vtss_gpio_no_t gpio_no,
                                const BOOL           output)
{
    /* Use general form: vtss_gpio_mode_set() */
    return vtss_gpio_mode_set(inst, chip_no, gpio_no, output ? VTSS_GPIO_OUT : VTSS_GPIO_IN);
}

vtss_rc vtss_gpio_read(const vtss_inst_t    inst,
                       const vtss_chip_no_t chip_no,
                       const vtss_gpio_no_t gpio_no,
                       BOOL *const          value)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_gpio_no_check(vtss_state, gpio_no)) == VTSS_RC_OK) {
            rc = vtss_cil_misc_gpio_read(vtss_state, chip_no, gpio_no, value);
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_gpio_write(const vtss_inst_t    inst,
                        const vtss_chip_no_t chip_no,
                        const vtss_gpio_no_t gpio_no,
                        const BOOL           value)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_gpio_no_check(vtss_state, gpio_no)) == VTSS_RC_OK) {
            rc = vtss_cil_misc_gpio_write(vtss_state, chip_no, gpio_no, value);
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_gpio_event_poll(const vtss_inst_t    inst,
                             const vtss_chip_no_t chip_no,
                             BOOL *const          events)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_gpio_event_poll(vtss_state, chip_no, events);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_gpio_event_enable(const vtss_inst_t    inst,
                               const vtss_chip_no_t chip_no,
                               const vtss_gpio_no_t gpio_no,
                               BOOL                 enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_gpio_no_check(vtss_state, gpio_no)) == VTSS_RC_OK) {
            rc = vtss_cil_misc_gpio_event_enable(vtss_state, chip_no, gpio_no, enable);
        }
    }
    VTSS_EXIT();
    return rc;
}

#endif /* GPIOS */

/* - Serial IO control ---------------------------------------------------- */

#if defined(VTSS_FEATURE_SERIAL_GPIO)
static vtss_rc vtss_sgpio_group_check(vtss_state_t *vtss_state, const vtss_sgpio_group_t group)
{
    if (group >= VTSS_SGPIO_GROUPS) {
        VTSS_E("illegal SGPIO group: %u", group);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_sgpio_conf_get(const vtss_inst_t        inst,
                            const vtss_chip_no_t     chip_no,
                            const vtss_sgpio_group_t group,
                            vtss_sgpio_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_sgpio_group_check(vtss_state, group)) == VTSS_RC_OK) {
            *conf = vtss_state->misc.sgpio_conf[chip_no][group];
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_sgpio_conf_set(const vtss_inst_t              inst,
                            const vtss_chip_no_t           chip_no,
                            const vtss_sgpio_group_t       group,
                            const vtss_sgpio_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_sgpio_group_check(vtss_state, group)) == VTSS_RC_OK) {
            if (conf->bit_count == 0U || conf->bit_count > 4U) {
                VTSS_E("illegal bit_count: %u", conf->bit_count);
                rc = VTSS_RC_ERROR;
            } else {
                vtss_state->misc.sgpio_conf[chip_no][group] = *conf;
                rc = vtss_cil_misc_sgpio_conf_set(vtss_state, chip_no, group, conf);
            }
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_sgpio_read(const vtss_inst_t        inst,
                        const vtss_chip_no_t     chip_no,
                        const vtss_sgpio_group_t group,
                        vtss_sgpio_port_data_t   data[VTSS_SGPIO_PORTS])
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_sgpio_group_check(vtss_state, group)) == VTSS_RC_OK) {
            rc = vtss_cil_misc_sgpio_read(vtss_state, chip_no, group, data);
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_sgpio_event_poll(const vtss_inst_t        inst,
                              const vtss_chip_no_t     chip_no,
                              const vtss_sgpio_group_t group,
                              const u32                bit,
                              BOOL *const              events)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_sgpio_group_check(vtss_state, group)) == VTSS_RC_OK) {
            if (bit >= 4U) {
                VTSS_E("illegal parameter  bit: %u", bit);
                rc = VTSS_RC_ERROR;
            } else {
                rc = vtss_cil_misc_sgpio_event_poll(vtss_state, chip_no, group, bit, events);
            }
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_sgpio_event_enable(const vtss_inst_t        inst,
                                const vtss_chip_no_t     chip_no,
                                const vtss_sgpio_group_t group,
                                const vtss_port_no_t     port,
                                const u32                bit,
                                BOOL                     enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, chip_no)) == VTSS_RC_OK) {
        if ((rc = vtss_sgpio_group_check(vtss_state, group)) == VTSS_RC_OK) {
            if ((port >= VTSS_SGPIO_PORTS) || (bit >= 4U)) {
                VTSS_E("illegal parameter  port: %u  bit: %u", port, bit);
                rc = VTSS_RC_ERROR;
            } else {
                vtss_state->misc.sgpio_event_enabled[chip_no][group].enable[port][bit] = enable;
                rc =
                    vtss_cil_misc_sgpio_event_enable(vtss_state, chip_no, group, port, bit, enable);
            }
        }
    }
    VTSS_EXIT();
    return rc;
}
#endif /* VTSS_FEATURE_SERIAL_GPIO */

/* - Interrupts ----------------------------------------------------------- */

#if defined(VTSS_FEATURE_INTERRUPTS)
vtss_rc vtss_intr_cfg(const vtss_inst_t inst, const u32 mask, const BOOL polarity, const BOOL enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK)
        rc = vtss_cil_misc_intr_cfg(vtss_state, mask, polarity, enable);
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_intr_mask_set(const vtss_inst_t inst, vtss_intr_t *mask) { return VTSS_RC_ERROR; }

vtss_rc vtss_intr_status_get(const vtss_inst_t inst, vtss_intr_t *status) { return VTSS_RC_ERROR; }

vtss_rc vtss_intr_pol_negation(const vtss_inst_t inst)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK)
        rc = vtss_cil_misc_intr_pol_negation(vtss_state);
    VTSS_EXIT();
    return rc;
}
#endif /* VTSS_FEATURE_INTERRUPTS  */

#ifdef VTSS_FEATURE_IRQ_CONTROL

/**
 *
 **/
vtss_rc vtss_irq_conf_get(const vtss_inst_t inst, const vtss_irq_t irq, vtss_irq_conf_t *conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc = VTSS_RC_ERROR;

    VTSS_ENTER();
    if (irq < VTSS_IRQ_MAX && (rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *conf = vtss_state->misc.irq_conf[irq];
    }
    VTSS_EXIT();
    return rc;
}

/**
 *
 **/
vtss_rc vtss_irq_conf_set(const vtss_inst_t            inst,
                          const vtss_irq_t             irq,
                          const vtss_irq_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc = VTSS_RC_ERROR;

    VTSS_ENTER();
    if (irq < VTSS_IRQ_MAX && (rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if ((rc = vtss_cil_misc_irq_cfg(vtss_state, irq, conf)) == VTSS_RC_OK) {
            vtss_state->misc.irq_conf[irq] = *conf;
        }
    }
    VTSS_EXIT();
    return rc;
}

/**
 *
 **/
vtss_rc vtss_irq_status_get_and_mask(const vtss_inst_t inst, vtss_irq_status_t *status)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK)
        rc = vtss_cil_misc_irq_status(vtss_state, status);
    VTSS_EXIT();
    return rc;
}

/**
 *
 **/
vtss_rc vtss_irq_enable(const vtss_inst_t inst, vtss_irq_t irq, BOOL enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK)
        rc = vtss_cil_misc_irq_enable(vtss_state, irq, enable);
    VTSS_EXIT();
    return rc;
}

#endif /* VTSS_FEATURE_IRQ_CONTROL */

/* - Temperature Sensor
 * ---------------------------------------------------------- */

#if defined(VTSS_FEATURE_TEMP_SENSOR)
vtss_rc vtss_temp_sensor_init(const vtss_inst_t inst, const BOOL enable)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_chip_temp_init(vtss_state, enable);
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_temp_sensor_get(const vtss_inst_t inst, i16 *temperature)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_chip_temp_get(vtss_state, temperature);
    }
    VTSS_EXIT();

    return rc;
}
#endif

/* - Fan control ---------------------------------------------------------- */
#if defined(VTSS_FEATURE_FAN)
vtss_rc vtss_fan_rotation_get(const vtss_inst_t      inst,
                              vtss_fan_conf_t *const fan_spec,
                              u32 *const             rotation_count)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_fan_rotation_get(vtss_state, fan_spec, rotation_count);
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_fan_controller_init(const vtss_inst_t inst, const vtss_fan_conf_t *const fan_spec)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_fan_controller_init(vtss_state, fan_spec);
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_fan_cool_lvl_set(const vtss_inst_t inst, u8 lvl)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_fan_cool_lvl_set(vtss_state, lvl);
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_fan_cool_lvl_get(const vtss_inst_t inst, u8 *lvl)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_fan_cool_lvl_get(vtss_state, lvl);
    }
    VTSS_EXIT();

    return rc;
}
#endif /* VTSS_FEATURE_FAN */

/* - EEE ------------------------------------------------------------------ */

#if defined(VTSS_FEATURE_EEE)
vtss_rc vtss_eee_port_conf_set(const vtss_inst_t                 inst,
                               vtss_port_no_t                    port_no,
                               const vtss_eee_port_conf_t *const eee_conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        VTSS_D("eee.port_conf_set(%u)", port_no);
        rc = vtss_cil_eee_port_conf_set(vtss_state, port_no, eee_conf);
    }
    VTSS_EXIT();
    return rc;
}
#endif /* VTSS_FEATURE_EEE */

/* - Instance create and initialization ---------------------------- */

vtss_rc vtss_misc_inst_create(struct vtss_state_s *vtss_state)
{
    if (vtss_state->create_pre) {
        // Preprocessing
        return VTSS_RC_OK;
    }

#if defined(VTSS_FEATURE_SERIAL_GPIO)
    {
        vtss_misc_state_t *state = &vtss_state->misc;
        vtss_sgpio_group_t group;

        for (group = 0U; group < VTSS_SGPIO_GROUPS; group++) {
            state->sgpio_conf[0][group].bit_count = 4U;
            state->sgpio_conf[1][group].bit_count = 4U;
        }
    }
#endif /* VTSS_FEATURE_SERIAL_GPIO */

    return VTSS_RC_OK;
}

/* - Debug print --------------------------------------------------- */

static void vtss_debug_print_misc(vtss_state_t                  *vtss_state,
                                  lmu_ss_t                      *ss,
                                  const vtss_debug_info_t *const info)
{
    vtss_chip_id_t chip_id;

    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_MISC)) {
        return;
    }

    if (vtss_cil_misc_chip_id_get(vtss_state, &chip_id) == VTSS_RC_OK) {
        pr("Chip ID : 0x%04x\n", chip_id.part_number);
        pr("Revision: 0x%04x\n", chip_id.revision);
    }
    pr("\n");
}

#if defined(VTSS_FEATURE_SERIAL_GPIO)
static void vtss_debug_print_ser_gpio(vtss_state_t                  *vtss_state,
                                      lmu_ss_t                      *ss,
                                      const vtss_debug_info_t *const info)
{
    vtss_chip_no_t          chip_no;
    vtss_sgpio_group_t      group;
    lmu_fmt_buf_t           buf;
    vtss_sgpio_conf_t      *conf;
    vtss_sgpio_port_conf_t *port_conf;
    u32                     port;
    u8                      i, cnt;

    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_SER_GPIO)) {
        return;
    }

    /* Print CIL information for all devices and groups */
    for (chip_no = 0U; chip_no < vtss_state->chip_count; chip_no++) {
        for (group = 0U; group < VTSS_SGPIO_GROUPS; group++) {
            VTSS_FMT(buf, "Device %u, Group %u", chip_no, group);
            vtss_debug_print_header(ss, buf.s);

            conf = &vtss_state->misc.sgpio_conf[chip_no][group];
            pr("Bit Count   : %u\n", conf->bit_count);

            // Print out blink mode
            for (i = 0U; i < 2U; i++) {
                vtss_sgpio_bmode_t m = conf->bmode[i];
                pr("Blink Mode_%u: %s\n", i,
                   m == VTSS_SGPIO_BMODE_TOGGLE  ? "Burst Toggle (mode 1)"
                   : m == VTSS_SGPIO_BMODE_0_625 ? "0.625 Hz (mode 0)"
                   : m == VTSS_SGPIO_BMODE_1_25  ? "1.25 Hz"
                   : m == VTSS_SGPIO_BMODE_2_5   ? "2.5 Hz"
                   : m == VTSS_SGPIO_BMODE_5     ? "5 Hz"
                                                 : "?");
            }

            pr("\n");
            pr("Port  Status    ");
            cnt = (info->full ? 4U : conf->bit_count);
            for (i = 0U; i < cnt; i++) {
                pr("Mode_%u     ", i);
            }
            for (i = 0U; i < cnt; i++) {
                pr("Pol_High_%u  ", i);
            }
            pr("\n");
            for (port = 0U; port < VTSS_SGPIO_PORTS; port++) {
                port_conf = &conf->port_conf[port];
                if (port_conf->enabled && info->full) {
                    continue;
                }
                pr("%-4u  %-10s", port, vtss_bool_txt(port_conf->enabled));
                for (i = 0U; i < cnt; i++) {
                    vtss_sgpio_mode_t m = port_conf->mode[i];
                    pr("%-11s", m == VTSS_SGPIO_MODE_OFF              ? "Off"
                                : m == VTSS_SGPIO_MODE_ON             ? "On"
                                : m == VTSS_SGPIO_MODE_0              ? "0"
                                : m == VTSS_SGPIO_MODE_1              ? "1"
                                : m == VTSS_SGPIO_MODE_0_ACTIVITY     ? "0_ACT"
                                : m == VTSS_SGPIO_MODE_1_ACTIVITY     ? "1_ACT"
                                : m == VTSS_SGPIO_MODE_0_ACTIVITY_INV ? "0_ACT_INV"
                                : m == VTSS_SGPIO_MODE_1_ACTIVITY_INV ? "1_ACT_INV"
                                                                      : "?");
                }
                for (i = 0U; i < cnt; i++) {
                    pr("%-12s", vtss_bool_txt(port_conf->int_pol_high[i]));
                }
                pr("\n");
            }
            pr("\n");
        }
    }
}
#endif /* VTSS_FEATURE_SERIAL_GPIO */

void vtss_misc_debug_print(struct vtss_state_s           *vtss_state,
                           lmu_ss_t                      *ss,
                           const vtss_debug_info_t *const info)
{
    vtss_debug_print_misc(vtss_state, ss, info);

#if defined(VTSS_FEATURE_SERIAL_GPIO)
    vtss_debug_print_ser_gpio(vtss_state, ss, info);
#endif
}

vtss_rc vtss_misc_appdata_get(const vtss_inst_t inst, void **data)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    // Do not take the mutex (VTSS_ENTER()) here, because it might end up with a
    // deadlock, if the caller has another mutex that someone else who currently
    // has the VTSS_ENTER()-mutex possesses.
    // It is not a great risk, because the app_data member is set just once.
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *data = vtss_state->app_data;
    }

    return rc;
}

vtss_rc vtss_misc_appdata_set(const vtss_inst_t inst, void *data)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    // See comment in vtss_misc_appdata_get() on VTSS_ENTER().
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        vtss_state->app_data = data;
    }

    return rc;
}

#if defined(VTSS_ARCH_LAN966X) && defined(VTSS_OPT_SYMREG)
vtss_rc vtss_symreg_data_get(const vtss_inst_t inst, vtss_symreg_data_t *const data)
{
    return VTSS_RC_OK;
}
#endif

#if defined(VTSS_FEATURE_VSCOPE)
vtss_rc vtss_vscope_conf_set(const vtss_inst_t               inst,
                             const vtss_port_no_t            port_no,
                             const vtss_vscope_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        vtss_state->misc.vscope_conf[port_no] = *conf;
        rc = vtss_cil_misc_vscope_conf_set(vtss_state, port_no, conf);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_vscope_conf_get(const vtss_inst_t         inst,
                             const vtss_port_no_t      port_no,
                             vtss_vscope_conf_t *const conf)
{
    vtss_rc       rc;
    vtss_state_t *vtss_state;
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        *conf = vtss_state->misc.vscope_conf[port_no];
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_vscope_scan_status_get(const vtss_inst_t                inst,
                                    const vtss_port_no_t             port_no,
                                    vtss_vscope_scan_status_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_vscope_scan_status_get(vtss_state, port_no, conf);
    }
    VTSS_EXIT();
    return rc;
}
#endif /* VTSS_FEATURE_VSCOPE */

/* - TC10 ------------------------------------------------------------------- */

#if defined(VTSS_FEATURE_TC10)
vtss_rc vtss_tc10_conf_get(const vtss_inst_t inst, vtss_tc10_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *conf = vtss_state->misc.tc10_conf;
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_tc10_conf_set(const vtss_inst_t inst, const vtss_tc10_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        vtss_state->misc.tc10_conf = *conf;
        rc = vtss_cil_misc_tc10_conf_set(vtss_state);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_tc10_ctrl_set(const vtss_inst_t inst, const vtss_tc10_ctrl_t *const ctrl)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_misc_tc10_ctrl_set(vtss_state, ctrl);
    }
    VTSS_EXIT();
    return rc;
}

#endif

#endif /* VTSS_FEATURE_MISC */
