// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_L3
#include "vtss_fa_cil.h"

#if defined(VTSS_ARCH_FA) && defined(VTSS_FEATURE_LAYER3)

/* - CIL functions ------------------------------------------------- */

/* L3 counter indices */
#define FA_L3_CNT_IP_UC_PACKETS 0U
#define FA_L3_CNT_IP_UC_BYTES   1U
#define FA_L3_CNT_IP_MC_PACKETS 2U
#define FA_L3_CNT_IP_MC_BYTES   3U
#define FA_L3_CNT_CNT           4U

/* IPv6 counters are at this offset from the IPv4 counters of the router leg */
#if defined(VTSS_ARCH_SPARX5)
#define FA_L3_CNT_IP6_OFFSET 512U
#elif defined(VTSS_OPT_FPGA)
#define FA_L3_CNT_IP6_OFFSET 16U
#elif defined(VTSS_ARCH_LAN932X)
#define FA_L3_CNT_IP6_OFFSET 32U
#else
#define FA_L3_CNT_IP6_OFFSET 128U
#endif

vtss_rc vtss_cil_l3_common_set(struct vtss_state_s               *vtss_state,
                               const vtss_l3_common_conf_t *const conf)
{
    const u8        *addr = conf->base_address.addr;
    u32              msb = vtss_u24_get(&addr[0]);
    u32              lsb = vtss_u24_get(&addr[3]);
    vtss_port_mask_t pmask;

    /* Setup router leg MAC address and type */
    REG_WR(VTSS_ANA_L3_RLEG_CFG_0, VTSS_F_ANA_L3_RLEG_CFG_0_RLEG_MAC_LSB(lsb));
    REG_WR(VTSS_ANA_L3_RLEG_CFG_1, VTSS_F_ANA_L3_RLEG_CFG_1_RLEG_MAC_TYPE_SEL(2) |
                                       VTSS_F_ANA_L3_RLEG_CFG_1_RLEG_MAC_MSB(msb));

    /* Enable/disable routing */
    vtss_port_mask_get(vtss_state, vtss_state->l2.port_all, &pmask);
    REG_WR_PMASK(VTSS_ANA_L3_L3_UC_ENA, pmask);
    REG_WR_PMASK(VTSS_ANA_L3_L3_MC_ENA, pmask);

    return VTSS_RC_OK;
}

static vtss_rc fa_l3_rleg_counter_update(struct vtss_state_s *vtss_state,
                                         BOOL                 rx,
                                         u32                  i,
                                         u32                  j,
                                         u64                 *prev,
                                         u64                 *counter)
{
    vtss_chip_counter_t chip_counter;
    u32                 lsb, msb;

    /* Copy counter state */
    chip_counter.prev = *prev;
    chip_counter.value = *counter;

    if (rx) {
        /* Read IRLEG counter */
        REG_RD(VTSS_ANA_AC_STAT_CNT_CFG_IRLEG_STAT_LSB_CNT(i, j), &lsb);
        REG_RD(VTSS_ANA_AC_STAT_CNT_CFG_IRLEG_STAT_MSB_CNT(i, j), &msb);
    } else {
        /* Read ERLEG counter */
        REG_RD(VTSS_ANA_AC_STAT_CNT_CFG_ERLEG_STAT_LSB_CNT(i, j), &lsb);
        REG_RD(VTSS_ANA_AC_STAT_CNT_CFG_ERLEG_STAT_MSB_CNT(i, j), &msb);
    }

    /* Update counter */
    vtss_cmn_counter_40_update(lsb, msb, &chip_counter, FALSE);
    *prev = chip_counter.prev;
    *counter = chip_counter.value;

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_l3_rleg_counters_get(struct vtss_state_s *vtss_state, vtss_l3_rleg_id_t rleg)
{
    u32                 idx = vtss_l3_rleg_stat_idx(vtss_state, rleg);
    vtss_l3_counters_t *prev, *counter;
    BOOL                ena = TRUE, dis = FALSE;

    if (idx == VTSS_L3_STAT_IDX_NONE) {
        return VTSS_RC_ERROR;
    }
    prev = &vtss_state->l3.statistics.interface_shadow_counter[idx];
    counter = &vtss_state->l3.statistics.interface_counter[idx];

    /* IPv4 counters */
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_UC_PACKETS,
                                      &prev->ipv4uc_received_frames,
                                      &counter->ipv4uc_received_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_UC_BYTES,
                                      &prev->ipv4uc_received_octets,
                                      &counter->ipv4uc_received_octets));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_UC_PACKETS,
                                      &prev->ipv4uc_transmitted_frames,
                                      &counter->ipv4uc_transmitted_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_UC_BYTES,
                                      &prev->ipv4uc_transmitted_octets,
                                      &counter->ipv4uc_transmitted_octets));

    /* IPv4 MC counters */
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_MC_PACKETS,
                                      &prev->ipv4mc_received_frames,
                                      &counter->ipv4mc_received_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_MC_BYTES,
                                      &prev->ipv4mc_received_octets,
                                      &counter->ipv4mc_received_octets));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_MC_PACKETS,
                                      &prev->ipv4mc_transmitted_frames,
                                      &counter->ipv4mc_transmitted_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_MC_BYTES,
                                      &prev->ipv4mc_transmitted_octets,
                                      &counter->ipv4mc_transmitted_octets));

    /* IPv6 counters */
    rleg += FA_L3_CNT_IP6_OFFSET;

    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_UC_PACKETS,
                                      &prev->ipv6uc_received_frames,
                                      &counter->ipv6uc_received_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_UC_BYTES,
                                      &prev->ipv6uc_received_octets,
                                      &counter->ipv6uc_received_octets));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_UC_PACKETS,
                                      &prev->ipv6uc_transmitted_frames,
                                      &counter->ipv6uc_transmitted_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_UC_BYTES,
                                      &prev->ipv6uc_transmitted_octets,
                                      &counter->ipv6uc_transmitted_octets));

    /* IPv6 MC counters */
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_MC_PACKETS,
                                      &prev->ipv6mc_received_frames,
                                      &counter->ipv6mc_received_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, ena, rleg, FA_L3_CNT_IP_MC_BYTES,
                                      &prev->ipv6mc_received_octets,
                                      &counter->ipv6mc_received_octets));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_MC_PACKETS,
                                      &prev->ipv6mc_transmitted_frames,
                                      &counter->ipv6mc_transmitted_frames));
    VTSS_RC(fa_l3_rleg_counter_update(vtss_state, dis, rleg, FA_L3_CNT_IP_MC_BYTES,
                                      &prev->ipv6mc_transmitted_octets,
                                      &counter->ipv6mc_transmitted_octets));

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_l3_rleg_counters_reset(struct vtss_state_s *vtss_state)
{
    u32 rleg, i, j;

    for (rleg = 0U; rleg < VTSS_RLEG_STAT_CNT; rleg++) {
        /* IPv4 and IPv6 counters */
        for (i = rleg; i <= (rleg + FA_L3_CNT_IP6_OFFSET); i += FA_L3_CNT_IP6_OFFSET) {
            for (j = 0U; j < FA_L3_CNT_CNT; j++) {
                REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_IRLEG_STAT_MSB_CNT(i, j), 0);
                REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_IRLEG_STAT_LSB_CNT(i, j), 0);
                REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_ERLEG_STAT_MSB_CNT(i, j), 0);
                REG_WR(VTSS_ANA_AC_STAT_CNT_CFG_ERLEG_STAT_LSB_CNT(i, j), 0);
            }
        }
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_cil_l3_rleg_set(struct vtss_state_s             *vtss_state,
                             const vtss_l3_rleg_id_t          rleg,
                             const vtss_l3_rleg_conf_t *const conf)
{
    BOOL vrid_enable = (conf->vrid0_enable || conf->vrid1_enable);
    u32  i, vrid, mask;

    REG_WR(VTSS_ANA_L3_RLEG_CTRL(rleg),
           VTSS_F_ANA_L3_RLEG_CTRL_RLEG_EVID(conf->vlan) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP6_STAT_IP_ONLY_ENA(1) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP4_STAT_IP_ONLY_ENA(1) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP6_UC_ENA(conf->ipv6_unicast_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP4_UC_ENA(conf->ipv4_unicast_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP6_MC_ENA(conf->ipv6_multicast_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP4_MC_ENA(conf->ipv4_multicast_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP6_ICMP_REDIR_ENA(conf->ipv6_icmp_redirect_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP4_ICMP_REDIR_ENA(conf->ipv4_icmp_redirect_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP6_VRID_ENA(vrid_enable) |
               VTSS_F_ANA_L3_RLEG_CTRL_RLEG_IP4_VRID_ENA(vrid_enable));

    mask = (conf->mc_ttl_limit_enable ? conf->mc_ttl_limit : 0U);
    REG_WRM(VTSS_ANA_L3_VMID_MC(rleg),
            VTSS_F_ANA_L3_VMID_MC_RLEG_IP6_MC_TTL(mask) |
                VTSS_F_ANA_L3_VMID_MC_RLEG_IP4_MC_TTL(mask),
            VTSS_M_ANA_L3_VMID_MC_RLEG_IP6_MC_TTL | VTSS_M_ANA_L3_VMID_MC_RLEG_IP4_MC_TTL);

    /* If only one VRID is enabled, both are set to the same value */
    for (i = 0U; i < 2U; i++) {
        vrid = (i == 0U ? (conf->vrid0_enable ? conf->vrid0 : conf->vrid1)
                        : (conf->vrid1_enable ? conf->vrid1 : conf->vrid0));
        REG_WR(VTSS_ANA_L3_VRRP_CFG(rleg, i), VTSS_F_ANA_L3_VRRP_CFG_RLEG_IP6_VRID(vrid) |
                                                  VTSS_F_ANA_L3_VRRP_CFG_RLEG_IP4_VRID(vrid));
    }

    REG_WR(VTSS_ANA_L3_VMID_MISC(rleg),
           VTSS_F_ANA_L3_VMID_MISC_IRLEG_S2_KEY_SEL_IDX(FA_VCAP_IS2_KEY_SEL_IRLEG) |
               VTSS_F_ANA_L3_VMID_MISC_ERLEG_S2_KEY_SEL_IDX(FA_VCAP_IS2_KEY_SEL_ERLEG));

    REG_WR(VTSS_REW_RLEG_CTRL(rleg), VTSS_F_REW_RLEG_CTRL_RLEG_EVID(conf->vlan));

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_l3_vlan_set(struct vtss_state_s    *vtss_state,
                             const vtss_l3_rleg_id_t rleg,
                             const vtss_vid_t        vid,
                             const BOOL              enable)
{
    vtss_vlan_entry_t *vlan_entry = &vtss_state->l2.vlan_table[vid];

    vlan_entry->rl_id = (enable ? (u16)rleg : VTSS_RL_ID_NONE);
    return vtss_fa_vlan_update(vtss_state, vid);
}

// CPU queue for frames redirected because the DMAC of the ARP entry is zero
static u32 fa_l3_cpu_queue(vtss_state_t *vtss_state, const vtss_ip_addr_t *dip)
{
    vtss_packet_rx_queue_map_t *map = &vtss_state->packet.rx_conf.map;
    BOOL                        dip_zero = TRUE;
    u32                         i;

    if (dip->type == VTSS_IP_TYPE_IPV6) {
        for (i = 0U; i < 16U; i++) {
            if (dip->addr.ipv6.addr[i] != 0U) {
                dip_zero = FALSE;
                break;
            }
        }
    } else if (dip->addr.ipv4 != 0U) {
        dip_zero = FALSE;
    } else {
        // Empty on purpose
    }
    // Use L3 UC queue for a direct route
    return (dip_zero ? map->l3_uc_queue : map->l3_other_queue);
}

vtss_rc vtss_cil_l3_mc_rt_rleg_add(struct vtss_state_s *vtss_state, vtss_l3_mc_rt_t *grp)
{
    vtss_l3_mc_tbl_t *tbl = &vtss_state->l3.mc_tbl[grp->tbl];

    for (u16 i = 0; i < 4U; i++) {
#if defined(VTSS_ARCH_LAN932X)
        REG_WRM(VTSS_ANA_L3_EVMID_MASK_CFG(grp->tbl),
                VTSS_F_ANA_L3_EVMID_MASK_CFG_EVMID_MASK(tbl->rlegs[0]),
                VTSS_M_ANA_L3_EVMID_MASK_CFG_EVMID_MASK);
#else
        REG_WRM(VTSS_ANA_L3_EVMID_MASK_CFG(grp->tbl, i),
                VTSS_F_ANA_L3_EVMID_MASK_CFG_EVMID_MASK(tbl->rlegs[i]),
                VTSS_M_ANA_L3_EVMID_MASK_CFG_EVMID_MASK);
#endif
    }
    REG_WRM(VTSS_ANA_L3_L3MC_CTRL(grp->tbl),
            VTSS_F_ANA_L3_L3MC_CTRL_EVMID_MASK_MODE(1) | /* mask mode = router leg bit mask (max 128
                                                            rlegs) */
                VTSS_F_ANA_L3_L3MC_CTRL_RPF_VMID(tbl->rpf == VTSS_L3_MC_RPF_DIS ? 0U : tbl->rpf) |
                VTSS_F_ANA_L3_L3MC_CTRL_RPF_CHK_ENA(tbl->rpf == VTSS_L3_MC_RPF_DIS ? 0 : 1),
            VTSS_M_ANA_L3_L3MC_CTRL_EVMID_MASK_MODE | VTSS_M_ANA_L3_L3MC_CTRL_RPF_VMID |
                VTSS_M_ANA_L3_L3MC_CTRL_RPF_CHK_ENA);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_l3_mc_rt_add(struct vtss_state_s *vtss_state, vtss_l3_mc_rt_t *rt)
{
    vtss_vcap_obj_t   *obj = &vtss_state->vcap.lpm.obj;
    vtss_vcap_data_t   data;
    vtss_lpm_entry_t   entry;
    vtss_lpm_key_t    *key = &entry.key;
    vtss_lpm_action_t *action = &entry.action;
    vtss_ip_addr_t    *addr = &rt->network;
    vtss_ip_addr_t    *sip = &rt->sip;
    u32                i, sum = 0U;
    u8                 sip_mask;

    VTSS_MEMSET(&data, 0, sizeof(data));
    VTSS_MEMSET(&entry, 0, sizeof(entry));
    data.u.lpm.entry = &entry;

    VTSS_RC(vtss_cil_l3_mc_rt_rleg_add(vtss_state, rt));

    /* Key */
    if (addr->type == VTSS_IP_TYPE_IPV4) {
        /* IPv4 multicast */
#if defined(VTSS_ARCH_LAN932X)
        data.key_size = VTSS_VCAP_KEY_SIZE_QUARTER;
#else
        data.key_size = VTSS_VCAP_KEY_SIZE_SIXTH;
#endif
        key->type = VTSS_LPM_KEY_DBL_IP4;
        key->data.dbl_ip4.dip.value = addr->addr.ipv4;
        key->data.dbl_ip4.dip.mask = 0xFFFFFFFFU;
        key->data.dbl_ip4.sip.value = sip->addr.ipv4;
        key->data.dbl_ip4.sip.mask = (sip->addr.ipv4 == 0U) ? 0U : 0xFFFFFFFFU;
    } else {
        /* IPv6 multicast */
        data.key_size = VTSS_VCAP_KEY_SIZE_HALF;
        key->type = VTSS_LPM_KEY_DBL_IP6;
        for (i = 0U; i < 16U; i++) {
            sum += sip->addr.ipv6.addr[i];
        }
        sip_mask = sum == 0U ? 0U : 0xFFU;
        for (i = 0U; i < 16U; i++) {
            key->data.dbl_ip6.dip.value[i] = addr->addr.ipv6.addr[i];
            key->data.dbl_ip6.dip.mask[i] = 0xFF;
            key->data.dbl_ip6.sip.value[i] = sip->addr.ipv6.addr[i];
            key->data.dbl_ip6.sip.mask[i] = sip_mask;
        }
    }

    /* Action */
    action->type = LPM_X1_TYPE_L3MC_PTR;
    action->data.l3mc_idx = rt->tbl;

    return vtss_vcap_add(vtss_state, obj, VTSS_LPM_USER_L3_MC, rt->id,
                         rt->next == NULL ? VTSS_VCAP_ID_LAST : rt->next->id, &data, FALSE);
}

vtss_rc vtss_cil_l3_rt_add(struct vtss_state_s *vtss_state,
                           vtss_l3_net_t       *net,
                           vtss_l3_nb_t        *nb,
                           u32                  cnt)
{
    vtss_vcap_obj_t   *obj = &vtss_state->vcap.lpm.obj;
    vtss_vcap_data_t   data;
    vtss_lpm_entry_t   entry;
    vtss_lpm_key_t    *key = &entry.key;
    vtss_lpm_action_t *action = &entry.action;
    vtss_ip_addr_t    *addr = &net->network;
    u32                i, j, n, mask = 0U, len = net->prefix_size;

    VTSS_MEMSET(&data, 0, sizeof(data));
    VTSS_MEMSET(&entry, 0, sizeof(entry));
    data.u.lpm.entry = &entry;

    if (addr->type == VTSS_IP_TYPE_IPV4) {
#if defined(VTSS_ARCH_LAN932X)
        data.key_size = VTSS_VCAP_KEY_SIZE_QUARTER;
#else
        data.key_size = VTSS_VCAP_KEY_SIZE_TWELFTH;
#endif
        key->type = VTSS_LPM_KEY_SGL_IP4;
        key->data.sgl_ip4.dst_ena = TRUE;
        key->data.sgl_ip4.xip.value = addr->addr.ipv4;
        for (i = 0U; i < 32U; i++) {
            mask <<= 1;
            if (i < len) {
                mask |= 1U;
            }
        }
        key->data.sgl_ip4.xip.mask = mask;
    } else {
        data.key_size = VTSS_VCAP_KEY_SIZE_QUARTER;
        key->type = VTSS_LPM_KEY_SGL_IP6;
        key->data.sgl_ip6.dst_ena = TRUE;
        for (i = 0U; i < 16U; i++) {
            key->data.sgl_ip6.xip.value[i] = addr->addr.ipv6.addr[i];
            n = 8U * i;
            mask = 0U;
            for (j = 0U; j < 8U; j++) {
                mask <<= 1;
                if ((n + j) < len) {
                    mask |= 1U;
                }
            }
            key->data.sgl_ip6.xip.mask[i] = (u8)mask;
        }
    }
    if (net->grp == NULL) {
        action->type = LPM_X1_TYPE_ARP_ENTRY;
        action->data.arp_entry.mac = nb->dmac;
        action->data.arp_entry.vmid = (u16)nb->rleg;
        action->data.arp_entry.cpu_queue = (u8)fa_l3_cpu_queue(vtss_state, &net->nh.dip);
        action->data.arp_entry.arp_ena = TRUE;
    } else {
        action->type = LPM_X1_TYPE_ARP_PTR;
        action->data.arp_ptr.arp_ptr = net->grp->idx;
        action->data.arp_ptr.ecmp_cnt = (u8)(cnt - 1U);
    }
    return vtss_vcap_add(vtss_state, obj, VTSS_LPM_USER_L3, net->id,
                         net->next == NULL ? VTSS_VCAP_ID_LAST : net->next->id, &data, FALSE);
}

vtss_rc vtss_cil_l3_mc_rt_del(struct vtss_state_s *vtss_state, vtss_l3_mc_rt_t *rt)
{
    vtss_vcap_obj_t *obj = &vtss_state->vcap.lpm.obj;
    return vtss_vcap_del(vtss_state, obj, VTSS_LPM_USER_L3_MC, rt->id);
}

vtss_rc vtss_cil_l3_rt_del(struct vtss_state_s *vtss_state, vtss_l3_net_t *net)
{
    vtss_vcap_obj_t *obj = &vtss_state->vcap.lpm.obj;
    return vtss_vcap_del(vtss_state, obj, VTSS_LPM_USER_L3, net->id);
}

vtss_rc vtss_cil_l3_arp_set(struct vtss_state_s *vtss_state, u32 idx, vtss_l3_nb_t *nb)
{
    const u8 *addr = nb->dmac.addr;
    u32       msb = vtss_u16_get(&addr[0]);
    u32       lsb = vtss_u32_get(&addr[2]);
    u32       queue = vtss_state->packet.rx_conf.map.l3_other_queue;

    REG_WR(VTSS_ANA_L3_ARP_CFG_0(idx), VTSS_F_ANA_L3_ARP_CFG_0_MAC_MSB(msb) |
                                           VTSS_F_ANA_L3_ARP_CFG_0_ARP_VMID(nb->rleg) |
                                           VTSS_F_ANA_L3_ARP_CFG_0_ZERO_DMAC_CPU_QU(queue) |
                                           VTSS_F_ANA_L3_ARP_CFG_0_ARP_ENA(1));
    REG_WR(VTSS_ANA_L3_ARP_CFG_1(idx), lsb);

    return VTSS_RC_OK;
}

vtss_rc vtss_cil_l3_debug_sticky_clear(struct vtss_state_s *vtss_state)
{
    u32 value = 0xffffffffU;

    REG_WR(VTSS_ANA_L3_L3_LPM_REMAP_STICKY, value);
    REG_WR(VTSS_ANA_L3_VLAN_STICKY, value);
    REG_WR(VTSS_ANA_L3_L3_ARP_IPMC_STICKY, value);

    return VTSS_RC_OK;
}

/* - Debug print --------------------------------------------------- */

static void fa_l3_debug_cnt(lmu_ss_t *ss, const char *name, u64 rx_cnt, u64 tx_cnt)
{
    vtss_chip_counter_t c1, c2;

    c1.value = rx_cnt;
    c2.value = tx_cnt;

    vtss_fa_debug_cnt(ss, name, "", &c1, &c2);
}

vtss_rc vtss_fa_l3_debug_print(vtss_state_t                  *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
    vtss_l3_state_t    *l3 = &vtss_state->l3;
    BOOL                header = TRUE;
    vtss_vid_t          vid;
    u32                 i, value, enable, cfg0, cfg1;
    lmu_fmt_buf_t       buf;
    vtss_l3_counters_t *cnt;

    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_L3)) {
        return VTSS_RC_OK;
    }

    vtss_fa_debug_reg_header(ss, "ANA_L3");
    vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_ANA_L3_ROUTING_CFG), "ROUTING_CFG");
    vtss_fa_debug_reg(vtss_state, ss, REG_ADDR(VTSS_ANA_L3_ROUTING_CFG2), "ROUTING_CFG2");
    pr("\n");

    REG_RD(VTSS_ANA_L3_RLEG_CFG_0, &cfg0);
    REG_RD(VTSS_ANA_L3_RLEG_CFG_1, &cfg1);
    pr("Router MAC: %06x-%06x (Type %u)\n\n", VTSS_X_ANA_L3_RLEG_CFG_1_RLEG_MAC_MSB(cfg1),
       VTSS_X_ANA_L3_RLEG_CFG_0_RLEG_MAC_LSB(cfg0),
       VTSS_X_ANA_L3_RLEG_CFG_1_RLEG_MAC_TYPE_SEL(cfg1));

    for (i = 0U; i < VTSS_RLEG_STAT_CNT; i++) {
        if (i < VTSS_RLEG_CNT &&
            (i >= VTSS_SCALE(rleg_cnt) || (l3->rleg_conf[i].vlan == 0U && !info->full))) {
            continue;
        }

        if (header) {
            pr("RLEG  VID   IP4_UC  IP6_UC  IP4_MC  IP6_MC  IP4_REDIR  IP6_REDIR  IP4_VRID     IP6_VRID    MC_TTL\n");
            header = FALSE;
        }
        REG_RD(VTSS_ANA_L3_RLEG_CTRL(i), &value);
        REG_RD(VTSS_ANA_L3_VRRP_CFG(i, 0), &cfg0);
        REG_RD(VTSS_ANA_L3_VRRP_CFG(i, 1), &cfg1);
        pr("%-6u%-6u%-8u%-8u%-8u%-8u%-11u%-11u", i, VTSS_X_ANA_L3_RLEG_CTRL_RLEG_EVID(value),
           VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP4_UC_ENA(value),
           VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP6_UC_ENA(value),
           VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP4_MC_ENA(value),
           VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP6_MC_ENA(value),
           VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP4_ICMP_REDIR_ENA(value),
           VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP6_ICMP_REDIR_ENA(value));
        VTSS_FMT(buf, "%u (%u/%u)", VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP4_VRID_ENA(value),
                 VTSS_X_ANA_L3_VRRP_CFG_RLEG_IP4_VRID(cfg0),
                 VTSS_X_ANA_L3_VRRP_CFG_RLEG_IP4_VRID(cfg1));
        pr("%-13s", &buf);
        VTSS_FMT(buf, "%u (%u/%u)", VTSS_X_ANA_L3_RLEG_CTRL_RLEG_IP6_VRID_ENA(value),
                 VTSS_X_ANA_L3_VRRP_CFG_RLEG_IP6_VRID(cfg0),
                 VTSS_X_ANA_L3_VRRP_CFG_RLEG_IP6_VRID(cfg1));
        pr("%-13s", &buf);
        REG_RD(VTSS_ANA_L3_VMID_MC(i), &value);
        pr("%-12d\n", VTSS_X_ANA_L3_VMID_MC_RLEG_IP4_MC_TTL(value));
    }
    if (!header) {
        pr("\n");
        header = TRUE;
    }

    for (vid = VTSS_VID_NULL; vid < VTSS_VIDS; vid++) {
        if ((vtss_state->l2.vlan_table[vid].flags & VLAN_FLAGS_ENABLED) == 0U && !info->full) {
            continue;
        }

        if (header) {
            pr("VID   RLEG_ENA  VMID\n");
            header = FALSE;
        }
        REG_RD(VTSS_ANA_L3_VLAN_CFG(vid), &value);
        enable = VTSS_X_ANA_L3_VLAN_CFG_VLAN_RLEG_ENA(value);
        REG_RD(VTSS_ANA_L3_VMID_CFG(vid), &value);
        pr("%-6u%-10u%-4u\n", vid, enable, VTSS_X_ANA_L3_VMID_CFG_VMID(value));

        /* Leave critical region briefly */
        VTSS_EXIT_ENTER();
    }
    if (!header) {
        pr("\n");
    }
    VTSS_RC(vtss_fa_debug_lpm(vtss_state, ss, info));

#if VTSS_ARP_CNT
    header = TRUE;
    for (i = 0U; i < VTSS_ARP_CNT; i++) {
        REG_RD(VTSS_ANA_L3_ARP_CFG_0(i), &cfg0);
        if (VTSS_X_ANA_L3_ARP_CFG_0_ARP_ENA(cfg0) == 0U && !info->full) {
            continue;
        }

        REG_RD(VTSS_ANA_L3_ARP_CFG_1(i), &cfg1);
        if (header) {
            pr("IDX   MAC           VMID\n");
            header = 0;
        }
        pr("%-6u%04x%08x  %u\n", i, VTSS_X_ANA_L3_ARP_CFG_0_MAC_MSB(cfg0), cfg1,
           VTSS_X_ANA_L3_ARP_CFG_0_ARP_VMID(cfg0));
    }
    if (!header) {
        pr("\n");
    }
#endif

    for (i = 0U; i < VTSS_RLEG_STAT_CNT; i++) {
        if ((i < VTSS_SCALE(rleg_cnt) && l3->rleg_conf[i].vlan == 0U && !info->full) ||
            vtss_cil_l3_rleg_counters_get(vtss_state, i) != VTSS_RC_OK) {
            continue;
        }

        pr("RLEG %u counters:\n\n", i);
        cnt = &l3->statistics.interface_counter[vtss_l3_rleg_stat_idx(vtss_state, i)];
        fa_l3_debug_cnt(ss, "ipv4_uc_packets", cnt->ipv4uc_received_frames,
                        cnt->ipv4uc_transmitted_frames);
        fa_l3_debug_cnt(ss, "ipv4_uc_bytes", cnt->ipv4uc_received_octets,
                        cnt->ipv4uc_transmitted_octets);
        fa_l3_debug_cnt(ss, "ipv6_uc_packets", cnt->ipv6uc_received_frames,
                        cnt->ipv6uc_transmitted_frames);
        fa_l3_debug_cnt(ss, "ipv6_uc_bytes", cnt->ipv6uc_received_octets,
                        cnt->ipv6uc_transmitted_octets);

        fa_l3_debug_cnt(ss, "ipv4_mc_packets", cnt->ipv4mc_received_frames,
                        cnt->ipv4mc_transmitted_frames);
        fa_l3_debug_cnt(ss, "ipv4_mc_bytes", cnt->ipv4mc_received_octets,
                        cnt->ipv4mc_transmitted_octets);
        fa_l3_debug_cnt(ss, "ipv6_mc_packets", cnt->ipv6mc_received_frames,
                        cnt->ipv6mc_transmitted_frames);
        fa_l3_debug_cnt(ss, "ipv6_mc_bytes", cnt->ipv6mc_received_octets,
                        cnt->ipv6mc_transmitted_octets);
        pr("\n");
    }

    if (info->clear || info->full) {
        /* Read and clear sticky bits */
        vtss_fa_debug_reg_header(ss, "ANA_L3:STICKY");
        vtss_fa_debug_sticky(vtss_state, ss, REG_ADDR(VTSS_ANA_L3_L3_LPM_REMAP_STICKY),
                             "LPM_REMAP_STICKY");
        vtss_fa_debug_sticky(vtss_state, ss, REG_ADDR(VTSS_ANA_L3_VLAN_STICKY), "VLAN_STICKY");
        vtss_fa_debug_sticky(vtss_state, ss, REG_ADDR(VTSS_ANA_L3_L3_ARP_IPMC_STICKY),
                             "ARP_IPMC_STICKY");
    }

    vtss_l3_integrity_update(vtss_state);

    return VTSS_RC_OK;
}

/* - Initialization ------------------------------------------------ */

static vtss_rc fa_l3_init_counter(vtss_state_t *vtss_state,
                                  u32           idx,
                                  BOOL          cnt_byte,
                                  u32           event_ir,
                                  u32           event_er)
{
    u32 frame_type = 1U; /* Events with no FCS errors */
    u32 u = 1U;

    /* IRLEG counters */
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_IRLEG_GLOBAL_CNT_FRM_TYPE_CFG(idx),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_IRLEG_GLOBAL_CNT_FRM_TYPE_CFG_GLOBAL_CFG_CNT_FRM_TYPE(
               frame_type));
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_IRLEG_STAT_GLOBAL_CFG(idx),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_IRLEG_STAT_GLOBAL_CFG_GLOBAL_CFG_CNT_BYTE(cnt_byte));
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_IRLEG_STAT_GLOBAL_EVENT_MASK(idx),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_IRLEG_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(
               u << event_ir)); /* IP unicast */

    /* ERLEG counters */
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_ERLEG_GLOBAL_CNT_FRM_TYPE_CFG(idx),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_ERLEG_GLOBAL_CNT_FRM_TYPE_CFG_GLOBAL_CFG_CNT_FRM_TYPE(
               frame_type));
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_ERLEG_STAT_GLOBAL_CFG(idx),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_ERLEG_STAT_GLOBAL_CFG_GLOBAL_CFG_CNT_BYTE(cnt_byte));
    REG_WR(VTSS_ANA_AC_STAT_GLOBAL_CFG_ERLEG_STAT_GLOBAL_EVENT_MASK(idx),
           VTSS_F_ANA_AC_STAT_GLOBAL_CFG_ERLEG_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(
               u << event_er)); /* IP unicast */

    return VTSS_RC_OK;
}

static vtss_rc fa_l3_init(vtss_state_t *vtss_state)
{
    u32 mask;

    VTSS_RC(fa_l3_init_counter(vtss_state, FA_L3_CNT_IP_UC_PACKETS, FALSE, 3, 1));
    VTSS_RC(fa_l3_init_counter(vtss_state, FA_L3_CNT_IP_UC_BYTES, TRUE, 3, 1));
    VTSS_RC(fa_l3_init_counter(vtss_state, FA_L3_CNT_IP_MC_PACKETS, FALSE, 4, 2));
    VTSS_RC(fa_l3_init_counter(vtss_state, FA_L3_CNT_IP_MC_BYTES, TRUE, 4, 2));

    mask = (VTSS_M_ANA_L3_ROUTING_CFG_RT_SMAC_UPDATE_ENA |
            VTSS_M_ANA_L3_ROUTING_CFG_CPU_RLEG_IP_HDR_FAIL_REDIR_ENA |
            VTSS_M_ANA_L3_ROUTING_CFG_CPU_IP6_HOPBYHOP_REDIR_ENA |
            VTSS_M_ANA_L3_ROUTING_CFG_CPU_IP4_OPTIONS_REDIR_ENA);
    REG_WRM(VTSS_ANA_L3_ROUTING_CFG, mask, mask);
    REG_WRM(VTSS_ANA_ACL_VCAP_S2_MISC_CTRL, VTSS_F_ANA_ACL_VCAP_S2_MISC_CTRL_ACL_RT_SEL(1),
            VTSS_M_ANA_ACL_VCAP_S2_MISC_CTRL_ACL_RT_SEL);

    return VTSS_RC_OK;
}

static vtss_rc fa_l3_poll(vtss_state_t *vtss_state)
{
    /* Poll counters for one router leg every second to avoid counter wrapping.
       The worst case is a 40-bit byte counter, which would wrap in about 900
       seconds at 10 Gbps */
    vtss_l3_statistics_t *stat = &vtss_state->l3.statistics;

    if (stat->rleg < VTSS_SCALE(rleg_cnt)) {
        VTSS_RC(vtss_cil_l3_rleg_counters_get(vtss_state, stat->rleg));
    }
    stat->rleg++;
    if (stat->rleg >= VTSS_SCALE(rleg_cnt)) {
        stat->rleg = 0U;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_fa_l3_init(vtss_state_t *vtss_state, vtss_init_cmd_t cmd)
{
    switch (cmd) {
    case VTSS_INIT_CMD_CREATE: vtss_l3_integrity_update(vtss_state); break;
    case VTSS_INIT_CMD_INIT:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_INIT, 50);
        vtss_l3_integrity_check(vtss_state, __FILE__, __LINE__);
        VTSS_RC(fa_l3_init(vtss_state));
        vtss_l3_integrity_update(vtss_state);
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_INIT, 50);
        break;
    case VTSS_INIT_CMD_POLL:
        VTSS_PROF_ENTER(LM_PROF_ID_MESA_PMAP, 50);
        vtss_l3_integrity_check(vtss_state, __FILE__, __LINE__);
        VTSS_RC(fa_l3_poll(vtss_state));
        vtss_l3_integrity_update(vtss_state);
        VTSS_PROF_EXIT(LM_PROF_ID_MESA_PMAP, 50);
        break;
    default:
        // Empty on purpose
        break;
    }
    return VTSS_RC_OK;
}

#endif /* VTSS_ARCH_FA && VTSS_FEATURE_LAYER3 */
