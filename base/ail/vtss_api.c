// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"

#if defined(VTSS_ARCH_LUTON26)
#include "../luton26/vtss_luton26.h"
#endif

#if defined(VTSS_ARCH_OCELOT)
#include "../ocelot/vtss_ocelot.h"
#endif

#if defined(VTSS_ARCH_JAGUAR_2)
#include "../jaguar2/vtss_jaguar2.h"
#endif

#if defined(VTSS_ARCH_FA)
#include "../fa/vtss_fa.h"
#endif

#if defined(VTSS_ARCH_LAN966X)
#include "../lan966x/vtss_lan966x.h"
#endif

/* Default instance */
vtss_inst_t vtss_default_inst = NULL;

/* Trace group table */
vtss_trace_conf_t vtss_trace_conf[VTSS_TRACE_GROUP_COUNT] = {
    [VTSS_TRACE_GROUP_DEFAULT] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_PORT] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_PHY] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_PACKET] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_AFI] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_QOS] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_HQOS] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_L2] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_L3] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_SECURITY] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_EVC] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_FDMA_NORMAL] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_FDMA_IRQ] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_REG_CHECK] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_MPLS] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_HW_PROT] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_VCAP] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_OAM] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_MRP] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_TS] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_CLOCK] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
    [VTSS_TRACE_GROUP_MACSEC] = {.level = {VTSS_TRACE_LEVEL_ERROR, VTSS_TRACE_LEVEL_ERROR}},
};

/* ================================================================= *
 *  Initialization
 * ================================================================= */

/* Check and get instance */
vtss_rc vtss_inst_check_get(const vtss_inst_t inst, vtss_state_t **vtss_state)
{
    /* Default instance is used if inst is NULL */
    *vtss_state = (inst == NULL ? vtss_default_inst : inst);

    VTSS_N("enter");

    /* Check cookie */
    if (*vtss_state == NULL || (*vtss_state)->cookie != VTSS_STATE_COOKIE) {
        VTSS_E("illegal inst: %p", (uintptr_t)inst);
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}

/* Check instance and save state pointers */
vtss_rc vtss_inst_check(const vtss_inst_t inst, vtss_state_t **vtss_state)
{
    vtss_rc rc;

    if ((rc = vtss_inst_check_get(inst, vtss_state)) == VTSS_RC_OK) {
        /* Select first device by default */
        (*vtss_state)->chip_no = 0U;
    }
    return rc;
}

/* Check instance and return the state pointer */
vtss_state_t *vtss_inst_check_no_persist(const vtss_inst_t inst)
{
    /* Default instance is used if inst is NULL */
    vtss_state_t *state = (inst == NULL ? vtss_default_inst : inst);

    VTSS_N("enter");

    /* Check cookie */
    if (state == NULL || state->cookie != VTSS_STATE_COOKIE) {
        VTSS_E("illegal inst: %p", (uintptr_t)inst);
    }

    return state;
}

vtss_rc vtss_inst_port_no_check(const vtss_inst_t    inst,
                                vtss_state_t       **vtss_state,
                                const vtss_port_no_t port_no)
{
    vtss_rc rc;

    if ((rc = vtss_inst_check(inst, vtss_state)) == VTSS_RC_OK) {
        rc = vtss_port_no_check(*vtss_state, port_no);
    }

    return rc;
}

vtss_rc vtss_inst_port_no_none_check(const vtss_inst_t    inst,
                                     vtss_state_t       **vtss_state,
                                     const vtss_port_no_t port_no)
{
    vtss_rc rc;

    if ((rc = vtss_inst_check(inst, vtss_state)) == VTSS_RC_OK) {
        rc = vtss_port_no_none_check(*vtss_state, port_no);
    }

    return rc;
}

vtss_rc vtss_inst_chip_no_check(const vtss_inst_t    inst,
                                vtss_state_t       **vtss_state,
                                const vtss_chip_no_t chip_no)
{
    vtss_rc rc;

    if ((rc = vtss_inst_check(inst, vtss_state)) == VTSS_RC_OK) {
        if (chip_no >= (*vtss_state)->chip_count) {
            VTSS_E("illegal chip_no: %u", chip_no);
            rc = VTSS_RC_ERROR;
        } else {
            (*vtss_state)->chip_no = chip_no;
        }
    }
    return rc;
}

vtss_rc vtss_inst_get(const vtss_target_type_t target, vtss_inst_create_t *const create)
{
    VTSS_D("enter");
    create->target = target;
    VTSS_D("exit");

    return VTSS_RC_OK;
}

static vtss_rc vtss_ail_create(vtss_state_t *vtss_state, BOOL create_pre)
{
    vtss_state->create_pre = create_pre;

    if (create_pre) {
        // General default constants
        vtss_state->port_count = VTSS_PORTS;
#if defined(VTSS_FEATURE_SYNCE)
        u32 i;
        for (i = 0; i < VTSS_SYNCE_CLK_PORT_ARRAY_SIZE; i++) {
            vtss_state->synce.old_port_no[i] = 0xFFFFFFFF;
        }
#endif /* VTSS_FEATURE_SYNCE*/
    }

#if defined(VTSS_FEATURE_MISC)
    VTSS_RC(vtss_misc_inst_create(vtss_state));
#endif /* VTSS_FEATURE_MISC */

#if defined(VTSS_FEATURE_PORT_CONTROL)
    VTSS_RC(vtss_port_inst_create(vtss_state));
#endif /* VTSS_FEATURE_PORT_CONTROL */

#if defined(VTSS_FEATURE_PACKET)
    VTSS_RC(vtss_packet_inst_create(vtss_state));
#endif /* VTSS_FEATURE_PACKET */

#if defined(VTSS_FEATURE_AFI_SWC) && defined(VTSS_AFI_V2)
    VTSS_RC(vtss_afi_inst_create(vtss_state));
#endif /* VTSS_FEATURE_AFI_SWC && VTSS_AFI_V2 */

#if defined(VTSS_FEATURE_QOS)
    VTSS_RC(vtss_qos_inst_create(vtss_state));
#endif /* VTSS_FEATURE_QOS */

#if defined(VTSS_FEATURE_HQOS)
    VTSS_RC(vtss_hqos_inst_create(vtss_state));
#endif /* VTSS_FEATURE_HQOS */

#if defined(VTSS_FEATURE_ATS)
    VTSS_RC(vtss_ats_inst_create(vtss_state));
#endif /* VTSS_FEATURE_ATS */

#if defined(VTSS_FEATURE_LAYER2)
    VTSS_RC(vtss_l2_inst_create(vtss_state));
#endif /* VTSS_FEATURE_LAYER2 */

#if defined(VTSS_FEATURE_LAYER3)
    VTSS_RC(vtss_l3_inst_create(vtss_state));
#endif /* VTSS_FEATURE_LAYER2 */

#if defined(VTSS_FEATURE_VCAP)
    VTSS_RC(vtss_vcap_inst_create(vtss_state));
#endif /* VTSS_FEATURE_VCAP */

#if defined(VTSS_FEATURE_VOP)
    VTSS_RC(vtss_oam_inst_create(vtss_state));
#endif /* VTSS_FEATURE_VOP */

#if defined(VTSS_FEATURE_MRP)
    VTSS_RC(vtss_mrp_inst_create(vtss_state));
#endif /* VTSS_FEATURE_MRP */

#if defined(VTSS_FEATURE_TIMESTAMP)
    VTSS_RC(vtss_ts_inst_create(vtss_state));
#endif /* VTSS_FEATURE_TIMESTAMP */

#if defined(VTSS_FEATURE_MAC_SEC)
    VTSS_RC(vtss_mac_sec_inst_create(vtss_state));
#endif

    return VTSS_RC_OK;
}

/* - Scale ---------------------------------------------------------- */

void *vtss_scale_mem_get(vtss_scale_mem_t *mem, u32 cnt, size_t size)
{
    void  *p = NULL;
    size_t len = (cnt * size);

    if (len != 0U) {
        // Align to 8 bytes
        mem->size = ((mem->size + 7U) & ~(size_t)7U);
        if (mem->base != NULL) {
            p = &mem->base[mem->size];
        }
        mem->size += len;
    }
    return p;
}

#if VTSS_OPT_LIGHT
// Default scale of LIGHT builds, values up to the maximum may be configured.
// To be removed when the application configures the scale.
#define VTSS_LIGHT_STREAM_CNT 64U
#if defined(VTSS_ARCH_LAN966X)
#define VTSS_LIGHT_VCE_CNT  (4U * VTSS_LIGHT_STREAM_CNT) // Quarter IS1 rules
#define VTSS_LIGHT_ECNT_CNT (VTSS_LIGHT_STREAM_CNT - 1U) // One egress counter is reserved
#else
#define VTSS_LIGHT_VCE_CNT  VTSS_LIGHT_STREAM_CNT
#define VTSS_LIGHT_ECNT_CNT VTSS_LIGHT_STREAM_CNT
#endif

// Use the LIGHT default if the default is requested and it is less than the resolved value
static void vtss_scale_light_def(u32 val, u32 def, u32 *cnt)
{
    if ((val == 0U) && (def < *cnt)) {
        *cnt = def;
    }
}

static void vtss_scale_light(const vtss_inst_scale_t *conf, vtss_inst_scale_t *status)
{
    u32 def = VTSS_LIGHT_STREAM_CNT;

    vtss_scale_light_def(conf->vce_cnt, VTSS_LIGHT_VCE_CNT, &status->vce_cnt);
    vtss_scale_light_def(conf->tce_cnt, def, &status->tce_cnt);
#if defined(VTSS_FEATURE_VCAP_SUPER)
    vtss_scale_light_def(conf->ace_cnt, VTSS_ACE_CNT, &status->ace_cnt);
#endif
#if defined(VTSS_FEATURE_MAC_SEC)
    // Port-based MACsec uses two ES2 rules per port in addition to the E-ACL rules
    vtss_scale_light_def(conf->eace_cnt, def + (VTSS_MAC_SEC_LPORT_CNT * 2U), &status->eace_cnt);
#else
    vtss_scale_light_def(conf->eace_cnt, def, &status->eace_cnt);
#endif
    vtss_scale_light_def(conf->iflow_cnt, def, &status->iflow_cnt);
    vtss_scale_light_def(conf->eflow_cnt, def, &status->eflow_cnt);
    vtss_scale_light_def(conf->icnt_cnt, def, &status->icnt_cnt);
    vtss_scale_light_def(conf->ecnt_cnt, VTSS_LIGHT_ECNT_CNT, &status->ecnt_cnt);
    vtss_scale_light_def(conf->policer_cnt, def, &status->policer_cnt);
    vtss_scale_light_def(conf->psfp_gate_cnt, def, &status->psfp_gate_cnt);
    vtss_scale_light_def(conf->psfp_filter_cnt, def, &status->psfp_filter_cnt);
    vtss_scale_light_def(conf->frer_mstream_cnt, def - 8U, &status->frer_mstream_cnt); // 8 reserved
    vtss_scale_light_def(conf->frer_cstream_cnt, def / 2U, &status->frer_cstream_cnt);
    vtss_scale_light_def(conf->mac_cnt, VTSS_MAC_ADDRS, &status->mac_cnt);
    vtss_scale_light_def(conf->ipmc_cnt, def, &status->ipmc_cnt);
    vtss_scale_light_def(conf->rleg_cnt, 32U, &status->rleg_cnt);
    vtss_scale_light_def(conf->route_cnt, 128U, &status->route_cnt);
    vtss_scale_light_def(conf->neighbour_cnt, 128U, &status->neighbour_cnt);
}
#endif

// Resolve one scale value with a default, a maximum of zero means not supported
static vtss_rc vtss_scale_resolve_def(const char *name, u32 val, u32 def, u32 max, u32 *cnt)
{
    if (val == 0U) {
        *cnt = (def < max ? def : max);
    } else if (val == VTSS_SCALE_NONE) {
        *cnt = 0U;
    } else if (val <= max) {
        *cnt = val;
    } else {
        VTSS_E("%s: %u exceeds maximum: %u", name, val, max);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

// Resolve one scale value, the default is the maximum
static vtss_rc vtss_scale_resolve(const char *name, u32 val, u32 max, u32 *cnt)
{
    return vtss_scale_resolve_def(name, val, max, max, cnt);
}

// Resolve MACsec scale, there are no Rx SCs or SAs without SecYs
static vtss_rc vtss_scale_mac_sec(const vtss_inst_scale_t *conf, vtss_inst_scale_t *s)
{
#if defined(VTSS_FEATURE_MAC_SEC)
    u32 sy_max = VTSS_MAC_SEC_SECY_CNT, sc_max = VTSS_MAC_SEC_RX_SC_CNT;
    u32 rx_max = VTSS_MAC_SEC_RX_SA_CNT, tx_max = VTSS_MAC_SEC_TX_SA_CNT;
#else
    u32 sy_max = 0U, sc_max = 0U, rx_max = 0U, tx_max = 0U;
#endif
    u32 sy, sc;

    VTSS_RC(vtss_scale_resolve("mac_sec_secy_cnt", conf->mac_sec_secy_cnt, sy_max,
                               &s->mac_sec_secy_cnt));
    sy = s->mac_sec_secy_cnt;
    VTSS_RC(vtss_scale_resolve("mac_sec_rx_sc_cnt", conf->mac_sec_rx_sc_cnt,
                               (sy == 0U ? 0U : sc_max), &s->mac_sec_rx_sc_cnt));
    sc = s->mac_sec_rx_sc_cnt;

    // Each SecY uses one internal Rx SA, which is included in the resolved count
    VTSS_RC(vtss_scale_resolve_def("mac_sec_rx_sa_cnt", conf->mac_sec_rx_sa_cnt, (4U * sc),
                                   (sc == 0U ? 0U : (rx_max - sy)), &s->mac_sec_rx_sa_cnt));
    s->mac_sec_rx_sa_cnt += sy;
    return vtss_scale_resolve_def("mac_sec_tx_sa_cnt", conf->mac_sec_tx_sa_cnt, (4U * sy),
                                  (sy == 0U ? 0U : tx_max), &s->mac_sec_tx_sa_cnt);
}

static vtss_rc vtss_scale_check(const vtss_inst_scale_t *conf, vtss_inst_scale_t *status)
{
    u32 max;

    VTSS_MEMSET(status, 0, sizeof(*status));

    // Ports, which cannot be disabled
    if (conf->port_cnt == VTSS_SCALE_NONE) {
        VTSS_E("port_cnt: all ports cannot be disabled");
        return VTSS_RC_ERROR;
    }
    VTSS_RC(vtss_scale_resolve("port_cnt", conf->port_cnt, VTSS_PORTS, &status->port_cnt));

    // VCAP rules
#if defined(VTSS_FEATURE_VCAP_SUPER)
    max = VTSS_VCAP_SUPER_RULE_MAX;
#elif defined(VTSS_FEATURE_IS1)
    max = VTSS_IS1_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("vce_cnt", conf->vce_cnt, max, &status->vce_cnt));
#if defined(VTSS_FEATURE_ES0)
    max = VTSS_ES0_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("tce_cnt", conf->tce_cnt, max, &status->tce_cnt));
#if defined(VTSS_FEATURE_VCAP_SUPER)
    max = VTSS_VCAP_SUPER_RULE_MAX;
#elif defined(VTSS_FEATURE_IS2)
    max = VTSS_IS2_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("ace_cnt", conf->ace_cnt, max, &status->ace_cnt));
#if defined(VTSS_FEATURE_ES2)
    max = VTSS_ES2_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("eace_cnt", conf->eace_cnt, max, &status->eace_cnt));

    // Flows, policers and TSN
#if defined(VTSS_SDX_CNT)
    max = VTSS_SDX_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("iflow_cnt", conf->iflow_cnt, max, &status->iflow_cnt));
    VTSS_RC(vtss_scale_resolve("eflow_cnt", conf->eflow_cnt, max, &status->eflow_cnt));
#if defined(VTSS_EVC_STAT_CNT)
    max = (VTSS_EVC_STAT_CNT - VTSS_ISTAT_RSV);
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("icnt_cnt", conf->icnt_cnt, max, &status->icnt_cnt));
#if defined(VTSS_EVC_STAT_CNT)
    max = (VTSS_EVC_STAT_CNT - VTSS_ESTAT_RSV);
#endif
    VTSS_RC(vtss_scale_resolve("ecnt_cnt", conf->ecnt_cnt, max, &status->ecnt_cnt));
#if defined(VTSS_EVC_POL_CNT)
    max = (VTSS_EVC_POL_CNT - VTSS_POL_RSV);
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("policer_cnt", conf->policer_cnt, max, &status->policer_cnt));
#if defined(VTSS_FEATURE_PSFP)
    max = VTSS_PSFP_GATE_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("psfp_gate_cnt", conf->psfp_gate_cnt, max, &status->psfp_gate_cnt));
#if defined(VTSS_FEATURE_PSFP)
    max = VTSS_PSFP_FILTER_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("psfp_filter_cnt", conf->psfp_filter_cnt, max,
                               &status->psfp_filter_cnt));
#if defined(VTSS_FEATURE_FRER)
    max = (VTSS_MSTREAM_CNT - VTSS_MSTREAM_RSV);
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("frer_mstream_cnt", conf->frer_mstream_cnt, max,
                               &status->frer_mstream_cnt));
#if defined(VTSS_FEATURE_FRER)
    max = VTSS_CSTREAM_CNT;
#endif
    VTSS_RC(vtss_scale_resolve("frer_cstream_cnt", conf->frer_cstream_cnt, max,
                               &status->frer_cstream_cnt));

    // Layer 2
#if defined(VTSS_FEATURE_LAYER2)
    max = VTSS_MAC_ADDRS_MAX;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("mac_cnt", conf->mac_cnt, max, &status->mac_cnt));
#if defined(VTSS_FEATURE_IPV4_MC_SIP) || defined(VTSS_FEATURE_IPV6_MC_SIP)
    VTSS_RC(vtss_scale_resolve("ipmc_cnt", conf->ipmc_cnt, VTSS_IPMC_DST_MAX, &status->ipmc_cnt));
#else
    VTSS_RC(vtss_scale_resolve("ipmc_cnt", conf->ipmc_cnt, 0U, &status->ipmc_cnt));
#endif

    // Layer 3
#if defined(VTSS_FEATURE_LAYER3)
    max = VTSS_RLEG_CNT;
#else
    max = 0U;
#endif
    VTSS_RC(vtss_scale_resolve("rleg_cnt", conf->rleg_cnt, max, &status->rleg_cnt));
#if defined(VTSS_FEATURE_LAYER3)
    max = VTSS_L3_NET_CNT;
#endif
    VTSS_RC(vtss_scale_resolve("route_cnt", conf->route_cnt, max, &status->route_cnt));
#if defined(VTSS_FEATURE_LAYER3)
    max = VTSS_L3_NB_CNT;
#endif
    VTSS_RC(vtss_scale_resolve("neighbour_cnt", conf->neighbour_cnt, max, &status->neighbour_cnt));

    // MACsec
    VTSS_RC(vtss_scale_mac_sec(conf, status));
#if VTSS_OPT_LIGHT
    vtss_scale_light(conf, status);
#endif
    return VTSS_RC_OK;
}

// Get or calculate memory for scaled tables
static void vtss_scale_init(vtss_state_t *vtss_state, vtss_scale_mem_t *mem)
{
#if defined(VTSS_FEATURE_PORT_CONTROL)
    vtss_port_scale_init(vtss_state, mem);
#endif
#if defined(VTSS_FEATURE_QOS)
    vtss_qos_scale_init(vtss_state, mem);
#endif
#if defined(VTSS_FEATURE_LAYER2)
    vtss_l2_scale_init(vtss_state, mem);
#endif
#if defined(VTSS_FEATURE_VCAP)
    vtss_vcap_scale_init(vtss_state, mem);
#endif
#if defined(VTSS_FEATURE_LAYER3)
    vtss_l3_scale_init(vtss_state, mem);
#endif
#if defined(VTSS_FEATURE_MAC_SEC)
    vtss_mac_sec_scale_init(vtss_state, mem);
#endif
}

// Allocate scaled tables in one block
static vtss_rc vtss_scale_alloc(vtss_state_t *vtss_state)
{
    vtss_scale_mem_t mem = {NULL, 0U};

    // Calculate size
    vtss_scale_init(vtss_state, &mem);
    if (mem.size != 0U) {
        if ((mem.base = VTSS_OS_MALLOC(mem.size, VTSS_MEM_FLAGS_NONE)) == NULL) {
            VTSS_E("scale allocation failed, size: %zu", mem.size);
            return VTSS_RC_ERROR;
        }
        VTSS_MEMSET(mem.base, 0, mem.size);
        vtss_state->scale.mem = mem.base;
        mem.size = 0U;
    }

    // Assign tables
    vtss_scale_init(vtss_state, &mem);
    VTSS_D("scale size: %zu", mem.size);
    return VTSS_RC_OK;
}

vtss_rc vtss_inst_scale_status_get(const vtss_inst_t inst, vtss_inst_scale_t *const status)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("enter");
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *status = vtss_state->scale.status;

        // Rx SAs for the application, excluding the internal Rx SA per SecY
        status->mac_sec_rx_sa_cnt -= status->mac_sec_secy_cnt;
    }
    VTSS_D("exit");
    return rc;
}

vtss_rc vtss_inst_create(const vtss_inst_create_t *const create, vtss_inst_t *const inst)
{
    vtss_rc       rc = VTSS_RC_OK;
    vtss_state_t *vtss_state;
    vtss_arch_t   arch;
    VTSS_D("enter, sizeof(*vtss_state): %zu", sizeof(*vtss_state));

    if ((vtss_state = VTSS_OS_MALLOC(sizeof(*vtss_state), VTSS_MEM_FLAGS_NONE)) == NULL) {
        return VTSS_RC_ERROR;
    }

    VTSS_MEMSET(vtss_state, 0, sizeof(*vtss_state));
    vtss_state->cookie = VTSS_STATE_COOKIE;
    vtss_state->create = *create;
    vtss_state->chip_count = 1U;

    // Create AIL, preprocessing
    VTSS_RC(vtss_ail_create(vtss_state, TRUE));

    // Create CIL
    switch (create->target) {
#if defined(VTSS_ARCH_OCELOT)
    case VTSS_TARGET_7511:
    case VTSS_TARGET_7512:
    case VTSS_TARGET_7513:
    case VTSS_TARGET_7514:
        arch = VTSS_ARCH_SRVL;
        VTSS_RC(vtss_serval_inst_create(vtss_state));
        break;
#endif /* VTSS_ARCH_OCELOT */
#if defined(VTSS_ARCH_LUTON26)
    case VTSS_TARGET_SPARX_III_10_UM:
    case VTSS_TARGET_SPARX_III_17_UM:
    case VTSS_TARGET_SPARX_III_25_UM:
    case VTSS_TARGET_SPARX_III_10:
    case VTSS_TARGET_SPARX_III_18:
    case VTSS_TARGET_SPARX_III_24:
    case VTSS_TARGET_SPARX_III_26:
    case VTSS_TARGET_SPARX_III_10_01:
    case VTSS_TARGET_CARACAL_LITE:
    case VTSS_TARGET_CARACAL_1:
    case VTSS_TARGET_CARACAL_2:
        arch = VTSS_ARCH_L26;
        VTSS_RC(vtss_luton26_inst_create(vtss_state));
        break;
#endif /* VTSS_ARCH_LUTON26 */
#if defined(VTSS_ARCH_JAGUAR_2)
    case VTSS_TARGET_SERVAL_T:
    case VTSS_TARGET_SERVAL_TP:
    case VTSS_TARGET_SERVAL_TE:
    case VTSS_TARGET_SERVAL_TEP:
    case VTSS_TARGET_SERVAL_2_LITE:
    case VTSS_TARGET_SERVAL_TE10:
    case VTSS_TARGET_SPARX_IV_34:
    case VTSS_TARGET_SERVAL_2:
    case VTSS_TARGET_LYNX_2:
    case VTSS_TARGET_JAGUAR_2:
    case VTSS_TARGET_SPARX_IV_44:
    case VTSS_TARGET_SPARX_IV_52:
    case VTSS_TARGET_SPARX_IV_80:
    case VTSS_TARGET_SPARX_IV_90:
        arch = VTSS_ARCH_JR2;
        VTSS_RC(vtss_jaguar2_inst_create(vtss_state));
        break;
#endif /* VTSS_ARCH_JAGUAR_2 */
#if defined(VTSS_ARCH_FA)
    case VTSS_TARGET_P64H:
    case VTSS_TARGET_7546:
    case VTSS_TARGET_7549:
    case VTSS_TARGET_7552:
    case VTSS_TARGET_7556:
    case VTSS_TARGET_7558:
    case VTSS_TARGET_7546TSN:
    case VTSS_TARGET_7549TSN:
    case VTSS_TARGET_7552TSN:
    case VTSS_TARGET_7556TSN:
    case VTSS_TARGET_7558TSN:
    case VTSS_TARGET_LAN9694RED:
    case VTSS_TARGET_LAN9694TSN:
    case VTSS_TARGET_LAN9691VAO:
    case VTSS_TARGET_LAN9694:
    case VTSS_TARGET_LAN9696RED:
    case VTSS_TARGET_LAN9696TSN:
    case VTSS_TARGET_LAN9692VAO:
    case VTSS_TARGET_LAN9696:
    case VTSS_TARGET_LAN9698RED:
    case VTSS_TARGET_LAN9698TSN:
    case VTSS_TARGET_LAN9693VAO:
    case VTSS_TARGET_LAN9698:
    case VTSS_TARGET_LAN9691REDVAO:
    case VTSS_TARGET_LAN9692REDVAO:
    case VTSS_TARGET_LAN9693REDVAO:
    case VTSS_TARGET_LAN93240:
    case VTSS_TARGET_LAN93241:
    case VTSS_TARGET_LAN93220:
    case VTSS_TARGET_LAN93221:
        arch = VTSS_ARCH_ANT;
        VTSS_RC(vtss_fa_inst_create(vtss_state));
        break;
#endif /* VTSS_ARCH_FA */
#if defined(VTSS_ARCH_LAN966X)
    case VTSS_TARGET_LAN9662:
    case VTSS_TARGET_LAN9668:
        arch = VTSS_ARCH_LAN_966X;
        VTSS_RC(vtss_lan966x_inst_create(vtss_state));
        break;
#endif
    default:
        VTSS_E("unknown target: 0x%05x", create->target);
        rc = VTSS_RC_ERROR;
        break;
    }
    VTSS_RC(rc);

    vtss_state->arch = arch;

    // Default scale
    VTSS_RC(vtss_scale_check(&vtss_state->init_conf.scale, &vtss_state->scale.status));

    // Create AIL, postprocessing
    VTSS_RC(vtss_ail_create(vtss_state, FALSE));

    /* Setup default instance */
    if (vtss_default_inst == NULL) {
        vtss_default_inst = vtss_state;
    }

    /* Return instance to application */
    if (inst != NULL) {
        *inst = vtss_state;
    }

    VTSS_D("exit");

    return VTSS_RC_OK;
}

vtss_rc vtss_inst_destroy(const vtss_inst_t inst)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("enter");
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (vtss_state == vtss_default_inst) {
            vtss_default_inst = NULL;
        }
        if (vtss_state->scale.mem != NULL) {
            VTSS_OS_FREE(vtss_state->scale.mem, VTSS_MEM_FLAGS_NONE);
        }
        VTSS_OS_FREE(vtss_state, VTSS_MEM_FLAGS_NONE);
    }
    VTSS_D("exit");

    return rc;
}

/* Get initialization configuration */
vtss_rc vtss_init_conf_get(const vtss_inst_t inst, vtss_init_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("enter");
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *conf = vtss_state->init_conf;
    }
    VTSS_D("exit");

    return rc;
}

/* Set initialization configuration */
vtss_rc vtss_init_conf_set(const vtss_inst_t inst, const vtss_init_conf_t *const conf)
{
    vtss_state_t     *vtss_state;
    vtss_inst_scale_t status;
    vtss_rc           rc;

    VTSS_PROF_ENTER(LM_PROF_ID_MESA_INIT, 0);
    VTSS_D("enter");
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        // Resolve the scale and allocate the scaled tables
        if ((rc = vtss_scale_check(&conf->scale, &status)) == VTSS_RC_OK) {
            vtss_state->scale.status = status;
            vtss_state->init_conf = *conf;

            // Ports beyond the scaled port count are not used
            vtss_state->port_count = status.port_cnt;
            if ((rc = vtss_scale_alloc(vtss_state)) == VTSS_RC_OK) {
                rc = vtss_cil_init_conf_set(vtss_state);
            }
        }
        vtss_state->warm_start_prev = vtss_state->warm_start_cur;
    } else {
        VTSS_E("Initialization check failed");
    }
    VTSS_D("exit");
    VTSS_PROF_EXIT(LM_PROF_ID_MESA_INIT, 0);

    return rc;
}

vtss_rc vtss_register_access_mode_get(const vtss_inst_t inst, BOOL *spi_bus)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    if (spi_bus == NULL) {
        return VTSS_RC_ERROR;
    }

    VTSS_ENTER();

    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *spi_bus = vtss_state->init_conf.spi_bus;
    }

    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_register_access_mode_set(const vtss_inst_t inst, BOOL spi_bus)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();

    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        vtss_state->init_conf.spi_bus = spi_bus;
        rc = vtss_cil_register_access_mode_set(vtss_state);
    }

    VTSS_EXIT();
    return rc;
}

/* SPI slave initialization configuration */
vtss_rc vtss_spi_slave_init(const vtss_spi_slave_init_t *const conf)
{
#if defined(VTSS_ARCH_LUTON26)
    u32 si = 0, value;
    u32 base_addr = 0x70000 >> 2;

    VTSS_D("enter endian %u  bit_order %u  padding %u", conf->endian, conf->bit_order,
           conf->padding);

    if (conf->endian == VTSS_SPI_ENDIAN_BIG) {
        si |= 0x10;
    }

    if (conf->bit_order == VTSS_SPI_BIT_ORDER_LSB_FIRST) {
        si |= 0x20;
    }

    si |= (conf->padding & 0xf);

    VTSS_RC(conf->reg_write(0, base_addr + 1, si));
    VTSS_RC(conf->reg_read(0, base_addr + 1, &value));

    if (si != value) {
        VTSS_E("Read back of SI register failed 0x%08x != 0x%08x", si, value);
        return VTSS_RC_ERROR;
    }
#else // Not VTSS_ARCH_LUTON26
    u32 if_ctrl = 0U, if_cfgstat, value;
#if defined(VTSS_ARCH_SPARX5)
    u32 base_addr = 0x40406A;
    u32 chip_id;
#elif defined(VTSS_ARCH_LAN932X)
    u32 base_addr = 0U;
    u32 chip_id;
#else
    u32 base_addr = 0U;
#endif

    VTSS_D("enter");

#if defined(VTSS_ARCH_SPARX5)
    conf->reg_read(0, 0x404000, &chip_id);
    VTSS_D("chipid: 0x%08x", chip_id);
#elif defined(VTSS_ARCH_LAN932X)
    conf->reg_read(0, 0x604000, &chip_id);
    VTSS_D("lan932x/chipid: 0x%08x", chip_id);
#endif

    if (conf->endian == VTSS_SPI_ENDIAN_BIG) {
        if_ctrl |= 0x01U;
    }

    if (conf->bit_order == VTSS_SPI_BIT_ORDER_LSB_FIRST) {
        if_ctrl |= 0x02U;
    }

    if_cfgstat = conf->padding;
    if_cfgstat &= 0xfU;

    VTSS_RC(conf->reg_write(0, base_addr + 0U, if_ctrl));
    VTSS_RC(conf->reg_write(0, base_addr + 1U, if_cfgstat));

    VTSS_RC(conf->reg_read(0, base_addr + 0U, &value));
    if (if_ctrl != value) {
        VTSS_E("Wrong if_ctrl 0x%08x |= 0x%08x", if_ctrl, value);
        return VTSS_RC_ERROR;
    }

    VTSS_RC(conf->reg_read(0, base_addr + 1U, &value));
    if (if_cfgstat != (value & 0x0000000fU)) {
        VTSS_E("Wrong if_cfgstat 0x%08x |= 0x%08x", if_cfgstat, value);
        return VTSS_RC_ERROR;
    }
#endif
    VTSS_D("exit");
    return VTSS_RC_OK;
}

/* ================================================================= *
 *  Miscellaneous
 * ================================================================= */

static void vtss_trace_buf_init(lmu_fmt_state_buf128_t *buf, const char *fmt)
{
    lmu_fmt_state_buf128_init(buf, fmt);
    buf->ss.buf.end--;
    *buf->ss.buf.end = '\0';
}

/* Flush any trailing format text (after the last conversion specifier) and
 * forward the finished buffer to the trace callout. Kept type-independent so
 * the per-type trace functions don't each inline this tail. */
static void vtss_trace_fmt_finish(const vtss_trace_layer_t layer,
                                  const vtss_trace_group_t group,
                                  const vtss_trace_level_t level,
                                  const char              *file,
                                  const int                line,
                                  const char              *func,
                                  lmu_fmt_state_t         *state)
{
    lmu_ss_fmt_last(state);
    vtss_callout_trace_printf(layer, group, level, file, line, func, state->ss->buf.begin);
}

#define VTSS_TRACE_TYPE_X(TYPE, BASE, SINGLE, FIRST, LAST)                                         \
    void SINGLE(const vtss_trace_layer_t layer, const vtss_trace_group_t group,                    \
                const vtss_trace_level_t level, const char *file, const int line,                  \
                const char *func, const char *fmt, const TYPE val)                                 \
    {                                                                                              \
        lmu_fmt_state_buf128_t lmu_fmt_state__;                                                    \
        if (vtss_trace_conf[group].level[layer] >= level) {                                        \
            vtss_trace_buf_init(&lmu_fmt_state__, fmt);                                            \
            BASE(&lmu_fmt_state__.state, val);                                                     \
            vtss_trace_fmt_finish(layer, group, level, file, line, func, &lmu_fmt_state__.state);  \
        }                                                                                          \
    }                                                                                              \
    BOOL FIRST(const vtss_trace_layer_t layer, const vtss_trace_group_t group,                     \
               const vtss_trace_level_t level, const char *fmt, lmu_fmt_state_buf128_t *state,     \
               const TYPE val)                                                                     \
    {                                                                                              \
        if (vtss_trace_conf[group].level[layer] >= level) {                                        \
            vtss_trace_buf_init(state, fmt);                                                       \
            BASE(&state->state, val);                                                              \
            return TRUE;                                                                           \
        }                                                                                          \
        return FALSE;                                                                              \
    }                                                                                              \
    void LAST(const vtss_trace_layer_t layer, const vtss_trace_group_t group,                      \
              const vtss_trace_level_t level, const char *file, const int line, const char *func,  \
              lmu_fmt_state_t *state, const TYPE val)                                              \
    {                                                                                              \
        BASE(state, val);                                                                          \
        vtss_trace_fmt_finish(layer, group, level, file, line, func, state);                       \
    }
VTSS_TRACE_TYPES
#undef VTSS_TRACE_TYPE_X

/* Get trace configuration */
vtss_rc vtss_trace_conf_get(const vtss_trace_group_t group, vtss_trace_conf_t *const conf)
{
    if (group >= VTSS_TRACE_GROUP_COUNT) {
        VTSS_E("illegal group: %d", group);
        return VTSS_RC_ERROR;
    }

    *conf = vtss_trace_conf[group];
    return VTSS_RC_OK;
}

/* Set trace configuration */
vtss_rc vtss_trace_conf_set(const vtss_trace_group_t group, const vtss_trace_conf_t *const conf)
{
    if (group >= VTSS_TRACE_GROUP_COUNT) {
        VTSS_E("illegal group: %d", group);
        return VTSS_RC_ERROR;
    }

    vtss_trace_conf[group] = *conf;
    return VTSS_RC_OK;
}

const char *vtss_port_if_txt(vtss_port_interface_t if_type)
{
    const char *txt;

    switch (if_type) {
    case VTSS_PORT_INTERFACE_NO_CONNECTION: txt = "N/C"; break;
    case VTSS_PORT_INTERFACE_LOOPBACK:      txt = "LOOPBACK"; break;
    case VTSS_PORT_INTERFACE_INTERNAL:      txt = "INTERNAL"; break;
    case VTSS_PORT_INTERFACE_MII:           txt = "MII"; break;
    case VTSS_PORT_INTERFACE_GMII:          txt = "GMII"; break;
    case VTSS_PORT_INTERFACE_RGMII:         txt = "RGMII"; break;
    case VTSS_PORT_INTERFACE_RGMII_ID:      txt = "RGMII_ID"; break;
    case VTSS_PORT_INTERFACE_RGMII_RXID:    txt = "RGMII_RXID"; break;
    case VTSS_PORT_INTERFACE_RGMII_TXID:    txt = "RGMII_TXID"; break;
    case VTSS_PORT_INTERFACE_TBI:           txt = "TBI"; break;
    case VTSS_PORT_INTERFACE_RTBI:          txt = "RTBI"; break;
    case VTSS_PORT_INTERFACE_SGMII:         txt = "SGMII"; break;
    case VTSS_PORT_INTERFACE_SGMII_2G5:     txt = "SGMII_2G5"; break;
    case VTSS_PORT_INTERFACE_SERDES:        txt = "SERDES"; break;
    case VTSS_PORT_INTERFACE_VAUI:          txt = "VAUI"; break;
    case VTSS_PORT_INTERFACE_100FX:         txt = "100FX"; break;
    case VTSS_PORT_INTERFACE_XAUI:          txt = "XAUI"; break;
    case VTSS_PORT_INTERFACE_RXAUI:         txt = "RXAUI"; break;
    case VTSS_PORT_INTERFACE_XGMII:         txt = "XGMII"; break;
    case VTSS_PORT_INTERFACE_SPI4:          txt = "SPI4"; break;
    case VTSS_PORT_INTERFACE_SGMII_CISCO:   txt = "SGMII_CISCO"; break;
    case VTSS_PORT_INTERFACE_QSGMII:        txt = "QSGMII"; break;
    case VTSS_PORT_INTERFACE_SFI:           txt = "SFI"; break;
    case VTSS_PORT_INTERFACE_USGMII:        txt = "USGMII"; break;
    case VTSS_PORT_INTERFACE_USXGMII:       txt = "USXGMII"; break;
    case VTSS_PORT_INTERFACE_QXGMII:        txt = "USX_QXGMII"; break;
    case VTSS_PORT_INTERFACE_DXGMII_10G:    txt = "DXGMII_10G"; break;
    case VTSS_PORT_INTERFACE_DXGMII_5G:     txt = "DXGMII_5G"; break;
    case VTSS_PORT_INTERFACE_CPU:           txt = "CPU"; break;
    case VTSS_PORT_INTERFACE_MASQUERADING:  txt = "MASQUERADING"; break;
    case VTSS_PORT_INTERFACE_RMII:          txt = "RMII"; break;
    case VTSS_PORT_INTERFACE_OA3P:          txt = "OA3P"; break;
    case VTSS_PORT_INTERFACE_INTERNAL_T1:   txt = "INTERNAL_T1"; break;
    default:                                txt = "?   "; break;
    }
    return txt;
}

const char *vtss_port_spd_txt(vtss_port_speed_t speed)
{
    const char *txt;

    switch (speed) {
    case VTSS_SPEED_UNDEFINED: txt = "Undefined"; break;
    case VTSS_SPEED_10M:       txt = "10M"; break;
    case VTSS_SPEED_100M:      txt = "100M"; break;
    case VTSS_SPEED_1G:        txt = "1G"; break;
    case VTSS_SPEED_2500M:     txt = "2G5"; break;
    case VTSS_SPEED_5G:        txt = "5G"; break;
    case VTSS_SPEED_10G:       txt = "10G"; break;
    case VTSS_SPEED_12G:       txt = "12G"; break;
    case VTSS_SPEED_25G:       txt = "25G"; break;
    case VTSS_SPEED_AUTO:      txt = "Auto"; break;
    default:                   txt = "?   "; break;
    }
    return txt;
}

#if defined(VTSS_FEATURE_PORT_CONTROL)

const char *vtss_serdes_if_txt(vtss_serdes_mode_t serdes)
{
    const char *txt;

    switch (serdes) {
    case VTSS_SERDES_MODE_DISABLE:     txt = "Disabled"; break;
    case VTSS_SERDES_MODE_NONE:        txt = "None"; break;
    case VTSS_SERDES_MODE_XAUI_12G:    txt = "XAUI_12G"; break;
    case VTSS_SERDES_MODE_XAUI:        txt = "XAUI"; break;
    case VTSS_SERDES_MODE_RXAUI:       txt = "RXAUI"; break;
    case VTSS_SERDES_MODE_RXAUI_12G:   txt = "RXAUI_12G"; break;
    case VTSS_SERDES_MODE_2G5:         txt = "2G5"; break;
    case VTSS_SERDES_MODE_QSGMII:      txt = "QSGMII"; break;
    case VTSS_SERDES_MODE_SGMII:       txt = "SGMII"; break;
    case VTSS_SERDES_MODE_100FX:       txt = "100FX"; break;
    case VTSS_SERDES_MODE_1000BaseX:   txt = "1000BaseX"; break;
    case VTSS_SERDES_MODE_SFI:         txt = "SFI"; break;
    case VTSS_SERDES_MODE_SFI_SR:      txt = "SFI_SR"; break;
    case VTSS_SERDES_MODE_SFI_DAC:     txt = "SFI_DAC"; break;
    case VTSS_SERDES_MODE_SFI_ZR:      txt = "SFI_ZR"; break;
    case VTSS_SERDES_MODE_SFI_BP:      txt = "SFI_BP"; break;
    case VTSS_SERDES_MODE_SFI_B2B:     txt = "SFI_B2B"; break;
    case VTSS_SERDES_MODE_SFI_KR:      txt = "SFI_KR"; break;
    case VTSS_SERDES_MODE_SFI_PR_NONE: txt = "SFI_PR_NONE"; break;
    case VTSS_SERDES_MODE_IDLE:        txt = "IDLE"; break;
    case VTSS_SERDES_MODE_TEST_MODE:   txt = "TEST"; break;
    case VTSS_SERDES_MODE_USXGMII:     txt = "USXGMII"; break;
    case VTSS_SERDES_MODE_USGMII:      txt = "USGMII"; break;
    case VTSS_SERDES_MODE_QXGMII:      txt = "QXGMII"; break;
    case VTSS_SERDES_MODE_DXGMII_10G:  txt = "DXGMII_10G"; break;
    case VTSS_SERDES_MODE_DXGMII_5G:   txt = "DXGMII_5G"; break;
    default:                           txt = "?   "; break;
    }
    return txt;
}

const char *vtss_media_type_if_txt(vtss_sd10g_media_type_t mt)
{
    const char *txt;

    switch (mt) {
    case VTSS_SD10G_MEDIA_SR:      txt = "SR"; break;
    case VTSS_SD10G_MEDIA_ZR:      txt = "ZR"; break;
    case VTSS_SD10G_MEDIA_DAC:     txt = "DAC"; break;
    case VTSS_SD10G_MEDIA_DAC_1M:  txt = "DAC1m"; break;
    case VTSS_SD10G_MEDIA_DAC_2M:  txt = "DAC2m"; break;
    case VTSS_SD10G_MEDIA_DAC_3M:  txt = "DAC3m"; break;
    case VTSS_SD10G_MEDIA_DAC_5M:  txt = "DAC5m"; break;
    case VTSS_SD10G_MEDIA_BP:      txt = "BP"; break;
    case VTSS_SD10G_MEDIA_B2B:     txt = "B2B"; break;
    case VTSS_SD10G_MEDIA_10G_KR:  txt = "KR"; break;
    case VTSS_SD10G_MEDIA_PR_NONE: txt = "None"; break;
    default:                       txt = "?   "; break;
    }
    return txt;
}

#endif

#if defined(VTSS_FEATURE_PORT_CPU_MASQUERADING)

const char *vtss_cpu_masquerade_txt(vtss_cpu_masquerade_t cpu)
{
    switch (cpu) {
    case VTSS_CPU_MASQUERADE_NONE: return "-";
    case VTSS_CPU_MASQUERADE_CPU0: return "CPU0";
    case VTSS_CPU_MASQUERADE_CPU1: return "CPU1";
    }
    return "?   ";
}

#endif

/* - API tod functions -------------------------------------- */

/*
 * If an external ns read function must be called, this variable holds a pointer
 * to the function, otherwise it is NULL.
 */
static tod_get_ns_cnt_cb_t hw_get_ns_callout = NULL;

void vtss_tod_set_ns_cnt_cb(tod_get_ns_cnt_cb_t cb) { hw_get_ns_callout = cb; }

/**
 * \brief Get the current hw nanosec time
 *
 * \returns actual ns counter
 */
u32 vtss_tod_get_ns_cnt(void)
{
    if (hw_get_ns_callout != NULL) {
        return hw_get_ns_callout();
    }
#if defined(VTSS_FEATURE_TIMESTAMP)
    return vtss_cil_ts_ns_cnt_get(vtss_default_inst);
#else
    return 0; /* currently no HW support */
#endif
}

/* - API SYNCE functions -------------------------------------- */

#if defined(VTSS_FEATURE_SYNCE)
#define clk_port_inx ((clk_port == VTSS_SYNCE_CLK_A) ? 0 : 1)
/* Set the configuration of a selected output clock port - against external
 * clock controller. */
vtss_rc vtss_synce_clock_out_set(const vtss_inst_t                   inst,
                                 const vtss_synce_clk_port_t         clk_port,
                                 const vtss_synce_clock_out_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (clk_port < VTSS_SYNCE_CLK_MAX) {
            vtss_state->synce.out_conf[clk_port] = *conf;
            rc = vtss_cil_synce_clock_out_set(vtss_state, clk_port);
        } else
            rc = VTSS_RC_ERROR;
    }
    VTSS_EXIT();
    return rc;
}

/* Get the configuration of a selected output clock port - against external
 * clock controller. */
vtss_rc vtss_synce_clock_out_get(const vtss_inst_t             inst,
                                 const vtss_synce_clk_port_t   clk_port,
                                 vtss_synce_clock_out_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (clk_port < VTSS_SYNCE_CLK_MAX) {
            *conf = vtss_state->synce.out_conf[clk_port];
        } else {
            rc = VTSS_RC_ERROR;
        }
    }
    VTSS_EXIT();
    return rc;
}

/* Set the configuration of input port for a selected output clock port */
vtss_rc vtss_synce_clock_in_set(const vtss_inst_t                  inst,
                                const vtss_synce_clk_port_t        clk_port,
                                const vtss_synce_clock_in_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (clk_port < VTSS_SYNCE_CLK_MAX) {
            vtss_state->synce.in_conf[clk_port] = *conf;
            rc = vtss_cil_synce_clock_in_set(vtss_state, clk_port);
        } else {
            rc = VTSS_RC_ERROR;
        }
    }
    VTSS_EXIT();
    return rc;
}

/* Get the configuration of input port for a selected output clock port */
vtss_rc vtss_synce_clock_in_get(const vtss_inst_t            inst,
                                const vtss_synce_clk_port_t  clk_port,
                                vtss_synce_clock_in_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (clk_port < VTSS_SYNCE_CLK_MAX) {
            *conf = vtss_state->synce.in_conf[clk_port];
        } else {
            rc = VTSS_RC_ERROR;
        }
    }
    VTSS_EXIT();
    return rc;
}

/* Set the configuration of a station clock output */
vtss_rc vtss_synce_synce_station_clk_out_set(const vtss_inst_t                           inst,
                                             const vtss_synce_clk_port_t                 clk_port,
                                             const vtss_synce_station_clock_out_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (clk_port < VTSS_SYNCE_CLK_MAX) {
            vtss_state->synce.station_clk_out_conf[clk_port] = *conf;
            rc = vtss_cil_synce_station_clk_out_set(vtss_state, clk_port);
        } else
            rc = VTSS_RC_ERROR;
    }
    VTSS_EXIT();
    return rc;
}

#if defined(VTSS_ARCH_SERVAL_T)
/* Get the configuration of a station clock output */
vtss_rc vtss_synce_synce_station_clk_out_get(const vtss_inst_t                     inst,
                                             const vtss_synce_clk_port_t           clk_port,
                                             vtss_synce_station_clock_out_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (clk_port < VTSS_SYNCE_CLK_MAX) {
            *conf = vtss_state->synce.station_clk_out_conf[clk_port];
        } else {
            rc = VTSS_RC_ERROR;
        }
    }
    VTSS_EXIT();
    return rc;
}

#endif
#endif /* VTSS_FEATURE_SYNCE */

/* - Warm start functions -------------------------------------- */
#if defined(VTSS_FEATURE_WARM_START)
static vtss_rc vtss_restart_sync(vtss_state_t *vtss_state)
{
#if defined(VTSS_FEATURE_PORT_CONTROL)
    VTSS_RC(vtss_port_restart_sync(vtss_state));
#endif /* VTSS_FEATURE_PORT_CONTROL */

#if defined(VTSS_FEATURE_QOS)
    VTSS_RC(vtss_qos_restart_sync(vtss_state));
#endif /* VTSS_FEATURE_QOS */

#if defined(VTSS_FEATURE_HQOS)
    VTSS_RC(vtss_hqos_restart_sync(vtss_state));
#endif /* VTSS_FEATURE_HQOS */

#if defined(VTSS_FEATURE_LAYER2)
    VTSS_RC(vtss_l2_restart_sync(vtss_state));
#endif /* VTSS_FEATURE_LAYER2 */

#if defined(VTSS_FEATURE_VCAP)
    VTSS_RC(vtss_vcap_restart_sync(vtss_state));
#endif /* VTSS_FEATURE_VCAP */

    return VTSS_RC_OK;
}

static vtss_rc vtss_restart_cur_set(vtss_state_t *vtss_state, const vtss_restart_t restart)
{
    vtss_rc rc = VTSS_RC_OK;

    vtss_state->restart_cur = restart;
    rc = vtss_cil_restart_conf_set(vtss_state);
    return rc;
}

vtss_rc vtss_restart_conf_end(const vtss_inst_t inst)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (vtss_state->warm_start_cur) {
            /* Leave warm start mode */
            vtss_state->warm_start_cur = FALSE;

            /* Apply configuration */
            VTSS_I("warm start sync start");
            rc = vtss_restart_sync(vtss_state);
            VTSS_I("warm start sync done");
        } else {
            VTSS_I("cold/cool start end");
        }
        /* Next restart is warm */
        if (rc == VTSS_RC_OK) {
            rc = vtss_restart_cur_set(vtss_state, VTSS_RESTART_WARM);
        }
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_restart_status_get(const vtss_inst_t inst, vtss_restart_status_t *const status)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        status->restart = vtss_state->restart_prev;
        status->prev_version = vtss_state->version_prev;
        status->cur_version = vtss_state->version_cur;
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_restart_conf_get(const vtss_inst_t inst, vtss_restart_t *const restart)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        *restart = vtss_state->restart_cur;
    }
    VTSS_EXIT();

    return rc;
}

vtss_rc vtss_restart_conf_set(const vtss_inst_t inst, const vtss_restart_t restart)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK &&
        vtss_state->warm_start_cur == FALSE) {
        rc = vtss_restart_cur_set(vtss_state, restart);
    }
    VTSS_EXIT();

    return rc;
}
#endif /* VTSS_FEATURE_WARM_START */

/* - Debug information functions ------------------------------- */

vtss_rc vtss_debug_info_get(vtss_debug_info_t *const info)
{
    vtss_port_no_t port_no;

    VTSS_MEMSET(info, 0, sizeof(*info));
    info->chip_no = VTSS_CHIP_NO_ALL;
    for (port_no = VTSS_PORT_NO_START; port_no < VTSS_PORT_NO_END; port_no++) {
        info->port_list[port_no] = TRUE;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_debug_info_print(const vtss_inst_t              inst,
                              const vtss_debug_printf_t      prntf,
                              const vtss_debug_info_t *const info)
{
    vtss_rc rc;
    int     i = 0, j = 0, len = (1024 * 1024);
    char    c, *buf = VTSS_OS_MALLOC((size_t)len, VTSS_MEM_FLAGS_NONE);

    if (buf == NULL) {
        return VTSS_RC_ERROR;
    }

    *buf = '\0';
    len--;
    rc = vtss_debug_info_print_buf(inst, info, len, buf);
    // Print in chunks for backward compatibility
    while (i < len) {
        c = buf[i++];
        if (c == '\0') {
            VTSS_ENTER();
            (void)prntf(buf + j);
            VTSS_EXIT();
            break;
        } else if (i == (j + 128)) {
            c = buf[i];
            buf[i] = '\0';
            VTSS_ENTER();
            (void)prntf(buf + j);
            VTSS_EXIT();
            buf[i] = c;
            j = i;
        } else {
            // Empty on purpose
        }
    }
    if (i >= len) {
        VTSS_ENTER();
        (void)prntf("\n--- Truncated due to buffer size ---\n");
        VTSS_EXIT();
    }
    VTSS_OS_FREE(buf, VTSS_MEM_FLAGS_NONE);
    return rc;
}

vtss_rc vtss_debug_info_print_buf(const vtss_inst_t              inst,
                                  const vtss_debug_info_t *const info,
                                  const int                      len,
                                  char                          *buf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;
    lmu_ss_t      ss = {};

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        ss.buf.begin = buf;
        ss.buf.end = (buf + len);
        rc = vtss_cmn_debug_info_print(vtss_state, &ss, info);
        if (ss.overflow != 0) {
            rc = LM_RC_ERROR;
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_debug_lock(const vtss_inst_t inst, const vtss_debug_lock_t *const lock)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    /*lint --e{454, 456} */
    VTSS_ENTER();
    /* Lock API and set context to chip number */
    if ((rc = vtss_inst_chip_no_check(inst, &vtss_state, lock->chip_no)) != VTSS_RC_OK) {
        VTSS_EXIT();
    }
    return rc;
}

vtss_rc vtss_debug_unlock(const vtss_inst_t inst, vtss_debug_lock_t *const lock)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    /*lint --e{455} */
    if ((rc = vtss_inst_check_get(inst, &vtss_state)) == VTSS_RC_OK) {
        /* Unlock API and return current chip number */
        lock->chip_no = vtss_state->chip_no;
        VTSS_EXIT();
    }
    return rc;
}
