// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#define VTSS_TRACE_GROUP VTSS_TRACE_GROUP_VCAP
#include "vtss_api.h"
#include "vtss_state.h"
#include "vtss_common.h"
#include "vtss_util.h"

#if defined(VTSS_FEATURE_VCAP)

/* - Resource utilities -------------------------------------------- */

/* Initialize resource change information */
void vtss_cmn_res_init(vtss_res_t *res) { VTSS_MEMSET(res, 0, sizeof(*res)); }

/* Check VCAP resource usage */
vtss_rc vtss_cmn_vcap_res_check(vtss_vcap_obj_t *obj, vtss_res_chg_t *chg)
{
    u32  add_row, del_row, add, del, old, new, key_count, count, max_row = obj->max_count;
    u32  add_rule = 0U, del_rule = 0U;
    BOOL rule_check = TRUE;
    vtss_vcap_key_size_t key_size;

    add_row = chg->add;
    del_row = chg->del;

    /* Calculate added/deleted rows for each key size */
    for (key_size = VTSS_VCAP_KEY_SIZE_FULL; key_size <= VTSS_VCAP_KEY_SIZE_LAST; key_size++) {
        count = vtss_vcap_key_rule_count(key_size);
        add = chg->add_key[key_size];
        del = chg->del_key[key_size];
        add_rule += add;
        del_rule += del;
        key_count = (obj->key_count[key_size] + count - 1U);
        old = (key_count / count);
        new = ((key_count + add - del) / count);

        if (add > del) {
            /* Adding rules may cause addition of rows */
            add_row += (new - old);
        } else {
            /* Deleting rules may cause deletion of rows */
            del_row += (old - new);
        }
    }

#if defined(VTSS_FEATURE_VCAP_SUPER)
    {
        vtss_vcap_super_obj_t *vcap_super = obj->vcap_super;

        if (vcap_super != NULL) {
            /* Rows in super pool may be used */
            max_row +=
                ((vcap_super->block.max_count - vcap_super->block.count) * vcap_super->row_count);
            rule_check = FALSE; // Rules are allocated from the super pool
        }
    }
#endif /* VTSS_FEATURE_VCAP_SUPER */

    // The rule table may be smaller than the hardware, for example if scaled
    if (rule_check && (obj->rule_count + add_rule) > (obj->max_rule_count + del_rule)) {
        VTSS_I("VCAP %s rules exceeded, add: %u, del: %u, count: %u, max: %u", obj->name, add_rule,
               del_rule, obj->rule_count, obj->max_rule_count);
        return VTSS_RC_ERROR;
    }

    if ((obj->count + add_row) > (max_row + del_row)) {
        VTSS_I("VCAP %s exceeded, add: %u, del: %u, count: %u, max: %u", obj->name, add_row,
               del_row, obj->count, max_row);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_EVC_STAT_CNT)
static vtss_rc vtss_ps_res_check(const char *name, vtss_xrow_header_t *hdr, vtss_ps_chg_t *chg)
{
    u32 size, count = 0U;

    /* Calculate number of items needed */
    for (size = 0U; size < 9U; size++) {
        count += ((hdr->count_size[size] + 7U + chg->add_size[size] - chg->del_size[size]) / 8U);
    }
    count *= 8U;
    if (count > hdr->max_count) {
        VTSS_I("%s table exceeded, count: %u, max: %u", name, count, hdr->max_count);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}
#endif

/* Check SDK and VCAP resource usage */
vtss_rc vtss_cmn_res_check(struct vtss_state_s *vtss_state, vtss_res_t *res)
{
#if defined(VTSS_SDX_CNT)
    vtss_sdx_info_t *sdx_info = &vtss_state->l2.sdx_info;

    if ((sdx_info->isdx.count + res->isdx.add - res->isdx.del) > sdx_info->isdx.max_count) {
        VTSS_I("ISDX exceeded  isdx.count %u  isdx.add %u  isdx.del %u  max_count %u",
               sdx_info->isdx.count, res->isdx.add, res->isdx.del, sdx_info->isdx.max_count);
        return VTSS_RC_ERROR;
    }

    if ((sdx_info->esdx.count + res->esdx.add - res->esdx.del) > sdx_info->esdx.max_count) {
        VTSS_I("ESDX exceeded  esdx.count %u  esdx.add %u  esdx.del %u  max_count %u",
               sdx_info->esdx.count, res->esdx.add, res->esdx.del, sdx_info->esdx.max_count);
        return VTSS_RC_ERROR;
    }
#endif /* VTSS_SDX_CNT */

#if defined(VTSS_ARCH_JAGUAR_2)
    vtss_vsi_info_t *vsi_info = &vtss_state->l2.vsi_info;

    if ((vsi_info->count + res->vsi.add - res->vsi.del) > vsi_info->max_count) {
        VTSS_I("VSI exceeded");
        return VTSS_RC_ERROR;
    }
#endif /* VTSS_ARCH_JAGUAR_2 */

#if defined(VTSS_EVC_STAT_CNT)
    VTSS_RC(vtss_ps_res_check("policer", &vtss_state->l2.pol_table.hdr, &res->pol));
    VTSS_RC(vtss_ps_res_check("ingress statistics", &vtss_state->l2.istat_table.hdr, &res->istat));
    VTSS_RC(vtss_ps_res_check("egress statistics", &vtss_state->l2.estat_table.hdr, &res->estat));
#endif

#if defined(VTSS_FEATURE_IS0)
    /* VCAP IS0 */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.is0.obj, &res->is0));
#endif /* VTSS_FEATURE_IS0 */

#if defined(VTSS_FEATURE_IS1)
    /* VCAP IS1 */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.is1.obj, &res->is1));
#endif /* VTSS_FEATURE_IS1 */

#if defined(VTSS_FEATURE_CLM)
    /* VCAP CLM */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.clm_a.obj, &res->clm_a));
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.clm_b.obj, &res->clm_b));
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.clm_c.obj, &res->clm_c));
#endif /* VTSS_FEATURE_CLM */

#if defined(VTSS_FEATURE_LPM)
    /* VCAP LPM */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.lpm.obj, &res->lpm));
#endif /* VTSS_FEATURE_LPM */

#if defined(VTSS_FEATURE_IS2)
    /* VCAP IS2 */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.is2.obj, &res->is2));
#endif /* VTSS_FEATURE_IS2 */

#if defined(VTSS_FEATURE_IS2_B)
    /* VCAP IS2_B */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.is2_b.obj, &res->is2_b));
#endif /* VTSS_FEATURE_IS2_B */

#if defined(VTSS_FEATURE_ES0)
    /* VCAP ES0 */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.es0.obj, &res->es0));
#endif /* VTSS_FEATURE_ES0 */

#if defined(VTSS_FEATURE_ES2)
    /* VCAP ES2 */
    VTSS_RC(vtss_cmn_vcap_res_check(&vtss_state->vcap.es2.obj, &res->es2));
#endif /* VTSS_FEATURE_ES2 */

    return VTSS_RC_OK;
}

/* - Range checkers ------------------------------------------------ */

/* Determine if UDP/TCP rule */
BOOL vtss_vcap_udp_tcp_rule(const vtss_vcap_u8_t *proto)
{
    return (proto->mask == 0xffU && (proto->value == 6U || proto->value == 17U));
}

/* Allocate range checker */
vtss_rc vtss_vcap_range_alloc(vtss_vcap_range_chk_table_t *table,
                              u32                         *range,
                              vtss_vcap_range_chk_type_t   type,
                              u32                          min,
                              u32                          max)
{
    u32                    i, new = VTSS_VCAP_RANGE_CHK_NONE;
    vtss_vcap_range_chk_t *entry;

    for (i = 0U; i < table->max; i++) {
        entry = &table->entry[i];
        if (entry->type == type && entry->min == min && entry->max == max) {
            /* Matching used entry */
            new = i;
            break;
        }

        if (entry->count == 0U && (new == VTSS_VCAP_RANGE_CHK_NONE || i == *range)) {
            /* Free entry found, possibly reuse old range checker */
            new = i;
        }
    }

    if (new == VTSS_VCAP_RANGE_CHK_NONE) {
        VTSS_I("no more range checkers");
        return VTSS_RC_ERROR;
    }

    VTSS_I("alloc range: %u, min: %u, max: %u", new, min, max);

    entry = &table->entry[new];
    entry->count++;
    entry->type = type;
    entry->min = min;
    entry->max = max;
    *range = new;
    return VTSS_RC_OK;
}

/* Free VCAP range checker */
vtss_rc vtss_vcap_range_free(vtss_vcap_range_chk_table_t *table, u32 range)
{
    vtss_vcap_range_chk_t *entry;

    /* Ignore this special value */
    if (range == VTSS_VCAP_RANGE_CHK_NONE) {
        return VTSS_RC_OK;
    }

    if (range >= table->max) {
        VTSS_E("illegal range: %u", range);
        return VTSS_RC_ERROR;
    }

    entry = &table->entry[range];
    if (entry->count == 0U) {
        VTSS_E("illegal range free: %u", range);
        return VTSS_RC_ERROR;
    }

    entry->count--;
    if (entry->count == 0U) {
        entry->type = VTSS_VCAP_RANGE_TYPE_IDLE;
    }

    return VTSS_RC_OK;
}

/* Allocate UDP/TCP range checker */
vtss_rc vtss_vcap_udp_tcp_range_alloc(vtss_vcap_range_chk_table_t *table,
                                      u32                         *range,
                                      vtss_vcap_udp_tcp_t         *port,
                                      BOOL                         sport)
{
    vtss_rc                    rc;
    vtss_vcap_range_chk_type_t type;
    vtss_vcap_vr_t             vr;

    type = (sport ? VTSS_VCAP_RANGE_TYPE_SPORT : VTSS_VCAP_RANGE_TYPE_DPORT);
    vr.type = VTSS_VCAP_VR_TYPE_RANGE_INCLUSIVE;
    vr.vr.r.low = (port->in_range ? port->low : 0U);
    vr.vr.r.high = (port->in_range ? port->high : 0xffffU);
    rc = vtss_vcap_vr_alloc(table, range, type, &vr);
    if (rc == VTSS_RC_OK) {
        // Value/mask is returned in low/high fields
        if (vr.type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
            port->low = vr.vr.v.value;
            port->high = vr.vr.v.mask;
        } else {
            port->low = 0;
            port->high = 0;
        }
    }
    return rc;
}

static u32 vtss_u32_mask(u8 bit, u8 decr)
{
    u32 mask = 1U;

    mask <<= bit;
    mask -= decr;
    return mask;
}

/* Try to convert a range to a value/mask.
 * Conversion is possible if the following conditions are true:
 *  * 'low' and 'high' matches in upper bits.
 *  * lower bits of 'low' are zero.
 *  * lower bits of 'high' are one.
 *
 * Returns TRUE if conversion succeeded.
 */
BOOL vtss_vcap_vr_rng2vm(vtss_vcap_vr_t *vr)
{
    if (vr->type != VTSS_VCAP_VR_TYPE_VALUE_MASK) {
        vtss_vcap_vr_value_t low = vr->vr.r.low;
        vtss_vcap_vr_value_t high = vr->vr.r.high;
        u16                  mask;
        u8                   bit;

        /* Start with most significant bit and find the first bit where 'low'
         * and 'high' differs. */
        for (bit = 16U; bit > 0U; bit--) {
            mask = (u16)vtss_u32_mask(bit - 1U, 0U);
            if ((low & mask) != (high & mask)) {
                break;
            }
        }

        /* Create a mask for the lower and different bits */
        mask = (u16)vtss_u32_mask(bit, 1U);

        if (((low & ~mask) == low) && ((high & mask) == mask)) {
            vr->type = VTSS_VCAP_VR_TYPE_VALUE_MASK;
            vr->vr.v.value = low;
            vr->vr.v.mask = ~mask;
            VTSS_I("range %u-%u converted to value 0x%X, mask 0x%X", low, high, vr->vr.v.value,
                   vr->vr.v.mask);
            return TRUE;
        }
    }

    return FALSE;
}

/* Allocate universal range checker
   NOTE: If it is possible to change an inclusive range to a value/mask,
   the vr is modified here in order to save a range checker.
*/
vtss_rc vtss_vcap_vr_alloc(vtss_vcap_range_chk_table_t *table,
                           u32                         *range,
                           vtss_vcap_range_chk_type_t   type,
                           vtss_vcap_vr_t              *vr)
{
    u8  bits = (type == VTSS_VCAP_RANGE_TYPE_DSCP  ? 6U
                : type == VTSS_VCAP_RANGE_TYPE_VID ? 12U
                                                   : 16U);
    u32 max = vtss_u32_mask(bits, 1U);

    /* Parameter check */
    if (vr->type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
        if (vr->vr.v.value > max) {
            VTSS_E("illegal value: 0x%X (max is 0x%X)", vr->vr.v.value, max);
            return VTSS_RC_ERROR;
        }
    } else {
        if (vr->vr.r.low > max || vr->vr.r.high > max || vr->vr.r.low > vr->vr.r.high) {
            VTSS_E("illegal range: 0x%X-0x%X", vr->vr.r.low, vr->vr.r.high);
            return VTSS_RC_ERROR;
        }
    }

    /* Try to convert a range to value/mask */
    (void)vtss_vcap_vr_rng2vm(vr);

    if (vr->type == VTSS_VCAP_VR_TYPE_VALUE_MASK) {
        /* No range checker required */
        *range = VTSS_VCAP_RANGE_CHK_NONE;
        return VTSS_RC_OK;
    }
    return vtss_vcap_range_alloc(table, range, type, vr->vr.r.low, vr->vr.r.high);
}

int vtss_vcap_range_cmp(vtss_vcap_range_chk_table_t *a, vtss_vcap_range_chk_table_t *b)
{
    u32                    i;
    vtss_vcap_range_chk_t *c, *d;

    if (a->max != b->max) {
        return 1;
    }
    for (i = 0; i < a->max; i++) {
        c = &a->entry[i];
        d = &b->entry[i];
        if (c->type != d->type || c->count != d->count || c->min != d->min || c->max != d->max) {
            return 1;
        }
    }
    return 0;
}

vtss_rc vtss_vcap_range_commit(struct vtss_state_s         *vtss_state,
                               vtss_vcap_range_chk_table_t *range_new)
{
    if (vtss_vcap_range_cmp(&vtss_state->vcap.range, range_new) != 0) {
        /* The temporary working copy has changed - Save it and commit */
        vtss_state->vcap.range = *range_new;
        return vtss_cil_vcap_range_commit(vtss_state);
    }
    return VTSS_RC_OK;
}

/* - VCAP table functions ------------------------------------------ */

/* Return number of rules per row for a given key */
u32 vtss_vcap_key_rule_count(vtss_vcap_key_size_t key_size)
{
    if (key_size > VTSS_VCAP_KEY_SIZE_LAST) {
        VTSS_E("illegal key_size");
    }
    return (key_size == VTSS_VCAP_KEY_SIZE_SIXTEENTH ? 16U
            : key_size == VTSS_VCAP_KEY_SIZE_TWELFTH ? 12U
            : key_size == VTSS_VCAP_KEY_SIZE_EIGHTH  ? 8U
            : key_size == VTSS_VCAP_KEY_SIZE_SIXTH   ? 6U
            : key_size == VTSS_VCAP_KEY_SIZE_QUARTER ? 4U
            : key_size == VTSS_VCAP_KEY_SIZE_HALF    ? 2U
                                                     : 1U);
}

const char *vtss_vcap_key_size2txt(vtss_vcap_key_size_t key_size)
{
    return (key_size == VTSS_VCAP_KEY_SIZE_FULL        ? "Full"
            : key_size == VTSS_VCAP_KEY_SIZE_HALF      ? "Half"
            : key_size == VTSS_VCAP_KEY_SIZE_QUARTER   ? "Quarter"
            : key_size == VTSS_VCAP_KEY_SIZE_SIXTH     ? "Sixth"
            : key_size == VTSS_VCAP_KEY_SIZE_EIGHTH    ? "Eighth"
            : key_size == VTSS_VCAP_KEY_SIZE_TWELFTH   ? "Twelfth"
            : key_size == VTSS_VCAP_KEY_SIZE_SIXTEENTH ? "Sixteenth"
                                                       : "?");
}

const char *vtss_vcap_key_type2txt(vtss_vcap_key_type_t key_type)
{
    return (key_type == VTSS_VCAP_KEY_TYPE_NORMAL        ? "NORMAL"
            : key_type == VTSS_VCAP_KEY_TYPE_DOUBLE_TAG  ? "DOUBLE_TAG"
            : key_type == VTSS_VCAP_KEY_TYPE_IP_ADDR     ? "IP_ADDR"
            : key_type == VTSS_VCAP_KEY_TYPE_MAC_IP_ADDR ? "MAC_IP_ADDR"
                                                         : "?");
}

vtss_vcap_key_size_t vtss_vcap_key_type2size(vtss_vcap_key_type_t key_type)
{
    vtss_vcap_key_size_t key_size;
#if defined(VTSS_ARCH_OCELOT) || defined(VTSS_ARCH_LAN966X) || defined(VTSS_ARCH_LAN932X)
    key_size = VTSS_VCAP_KEY_SIZE_QUARTER;
#elif defined(VTSS_ARCH_FA)
    key_size = VTSS_VCAP_KEY_SIZE_SIXTH;
#else
    key_size = VTSS_VCAP_KEY_SIZE_EIGHTH;
#endif

    return (key_type == VTSS_VCAP_KEY_TYPE_MAC_IP_ADDR  ? VTSS_VCAP_KEY_SIZE_FULL
            : key_type == VTSS_VCAP_KEY_TYPE_DOUBLE_TAG ? key_size
                                                        : VTSS_VCAP_KEY_SIZE_HALF);
}

/* Get (row, col) position of rule */
static void vtss_vcap_pos_get(vtss_vcap_obj_t *obj, vtss_vcap_idx_t *idx, u32 ndx)
{
    u32                  cnt;
    vtss_vcap_key_size_t key_size;

    /* Use index to find (row, col) within own block */
    cnt = vtss_vcap_key_rule_count(idx->key_size);
    idx->row = (ndx / cnt);
    idx->col = (ndx % cnt);

    /* Include rows for previous blocks */
    for (key_size = (idx->key_size + 1U); key_size < VTSS_VCAP_KEY_SIZE_MAX; key_size++) {
        cnt = vtss_vcap_key_rule_count(key_size);
        idx->row += ((obj->key_count[key_size] + cnt - 1U) / cnt);
    }
}

char *vtss_vcap_id_txt(struct vtss_state_s *vtss_state, vtss_vcap_id_t id)
{
    u32           low, high;
    char         *txt;
    lmu_fmt_buf_t buf;

    low = (u32)id;
    id >>= 32;
    high = (u32)id;
    vtss_state->txt_buf_index = (vtss_state->txt_buf_index == 0 ? 1 : 0);
    txt = &vtss_state->txt_buf[vtss_state->txt_buf_index == 1 ? 0 : 32];
    VTSS_FMT(buf, "0x%08x:0x%08x", high, low);
    lmu_czstrcpy(txt, buf.s);
    return txt;
}

/* Lookup VCAP entry */
vtss_rc vtss_vcap_lookup(struct vtss_state_s *vtss_state,
                         vtss_vcap_obj_t     *obj,
                         vtss_vcap_user_t     user,
                         vtss_vcap_id_t       id,
                         vtss_vcap_data_t    *data,
                         vtss_vcap_idx_t     *idx)
{
    u32                  ndx[VTSS_VCAP_KEY_SIZE_MAX];
    vtss_vcap_entry_t   *cur;
    vtss_vcap_key_size_t key_size;

    VTSS_D("VCAP %s, id: %s", obj->name, vtss_vcap_id_txt(vtss_state, id));

    VTSS_MEMSET(ndx, 0, sizeof(ndx));

    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        key_size = cur->data.key_size;
        if (cur->user == user && cur->id == id) {
            if (idx != NULL) {
                idx->key_size = key_size;
                vtss_vcap_pos_get(obj, idx, ndx[key_size]);
            }
            if (data != NULL) {
                *data = cur->data;
            }
            return VTSS_RC_OK;
        }
        ndx[key_size]++;
    }
    return VTSS_RC_ERROR;
}

#if defined(VTSS_FEATURE_VCAP_SUPER)
static vtss_rc vtss_vcap_super_add(vtss_state_t *vtss_state, vtss_vcap_obj_t *obj)
{
    vtss_vcap_super_obj_t *vcap_super = obj->vcap_super;
    vtss_vcap_type_t       type;
    u32                    i, count = 0U;
    BOOL                   found = FALSE;

    if (obj->count < obj->max_count) {
        /* No need to allocate super block */
        return VTSS_RC_OK;
    }

    if (vcap_super == NULL || vcap_super->block.count >= vcap_super->block.max_count) {
        VTSS_I("no more VCAP super blocks for %s", obj->name);
        return VTSS_RC_ERROR;
    }

    /* Look for free blocks */
    for (i = 0U; i < vcap_super->block.max_count; i++) {
        type = vcap_super->block_type[i];
        if (type == VTSS_VCAP_TYPE_NONE) {
            /* Free block found */
            break;
        } else if (type == obj->type) {
            /* Same type found, start couting blocks to move */
            found = TRUE;
        } else if (found) {
            /* Count blocks to move */
            count++;
        } else {
            // Empty on purpose
        }
    }

    if (i == vcap_super->block.max_count) {
        VTSS_E("VCAP super blocks are used");
        return VTSS_RC_ERROR;
    }

    /* Move blocks down to make room for new block */
    for (; count > 0U; count--) {
        type = vcap_super->block_type[i - 1U];
        VTSS_RC(vcap_super->block_map(vtss_state, i, type));
        vcap_super->block_type[i] = type;
        VTSS_RC(vcap_super->block_move(vtss_state, i - 1U, 0));
        i--;
    }

    /* Allocate new block */
    VTSS_I("VCAP super block %u used by %s", i, obj->name);
    VTSS_RC(vcap_super->block_map(vtss_state, i, obj->type));
    vcap_super->block_type[i] = obj->type;
    vcap_super->block.count++;
    obj->max_count += vcap_super->row_count;

    return VTSS_RC_OK;
}

static vtss_rc vtss_vcap_super_del(vtss_state_t *vtss_state, vtss_vcap_obj_t *obj)
{
    vtss_vcap_super_obj_t *vcap_super = obj->vcap_super;
    vtss_vcap_type_t       type;
    u32                    i;
    BOOL                   found = FALSE;

    if (vcap_super == NULL || (obj->count % vcap_super->row_count) != 0U) {
        VTSS_I("nothing to free for %s", obj->name);
        return VTSS_RC_OK;
    }

    VTSS_I("free %s, count: %u", obj->name, obj->count);

    /* Look for blocks to move */
    for (i = 0U; i < vcap_super->block.max_count; i++) {
        type = vcap_super->block_type[i];
        if (type == VTSS_VCAP_TYPE_NONE) {
            /* Free block found */
            break;
        } else if (type == obj->type) {
            /* Same type found */
            found = TRUE;
        } else if (found) {
            /* Move block up */
            VTSS_I("block %u now %s", i - 1, vtss_vcap_type_txt(type));
            VTSS_RC(vcap_super->block_map(vtss_state, i - 1U, type));
            vcap_super->block_type[i - 1U] = type;
            VTSS_RC(vcap_super->block_move(vtss_state, i, 1));
        } else {
            // Empty on purpose
        }
    }

    if (found) {
        i--;
        VTSS_I("block %u now free", i);
        type = VTSS_VCAP_TYPE_NONE;
        VTSS_RC(vcap_super->block_map(vtss_state, i, type));
        vcap_super->block_type[i] = type;
        if (obj->max_count < vcap_super->row_count) {
            VTSS_E("max_count: %u, row_count: %u", obj->max_count, vcap_super->row_count);
            return VTSS_RC_ERROR;
        }
        obj->max_count -= vcap_super->row_count;
        vcap_super->block.count--;
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_VCAP_SUPER */

/* Delete rule found in list */
static vtss_rc vtss_vcap_del_rule(vtss_state_t      *vtss_state,
                                  vtss_vcap_obj_t   *obj,
                                  vtss_vcap_entry_t *cur,
                                  vtss_vcap_entry_t *prev,
                                  u32                ndx)
{
    vtss_vcap_key_size_t key_size;
    vtss_vcap_idx_t      idx;
    u32                  cnt;
    vtss_vcap_entry_t  **free_list = &obj->free_list;
    u32                 *rule_count = &obj->rule_count;

    VTSS_D("VCAP %s, ndx: %u", obj->name, ndx);

    /* Move rule to free list */
    if (prev == NULL) {
        obj->used_list = cur->next;
    } else {
        prev->next = cur->next;
    }
#if defined(VTSS_FEATURE_VCAP_SUPER)
    if (obj->vcap_super != NULL) {
        /* Use VCAP_SUPER free list if valid */
        free_list = &obj->vcap_super->free_list;
        rule_count = &obj->vcap_super->rule_count;
    }
#endif /* VTSS_FEATURE_VCAP_SUPER */
    cur->next = *free_list;
    *free_list = cur;
    *rule_count = (*rule_count - 1U);

    /* Delete VCAP entry from block */
    key_size = cur->data.key_size;
    idx.key_size = key_size;
    obj->key_count[key_size]--;
    cnt = obj->key_count[key_size];
    if (!vtss_state->warm_start_cur) {
        /* Avoid VCAP update in warm start mode */
        if (ndx == cnt) {
            /* Last rule in block, just delete */
            vtss_vcap_pos_get(obj, &idx, ndx);
            VTSS_RC(obj->entry_del(vtss_state, &idx));
        } else {
            /* Delete and contract by moving rules up */
            vtss_vcap_pos_get(obj, &idx, ndx + 1U);
            VTSS_RC(obj->entry_move(vtss_state, &idx, cnt - ndx, 1));
        }
    }

    /* Get position of the entry after the last entry in block */
    vtss_vcap_pos_get(obj, &idx, cnt);
    if (idx.col > 0U) {
        /* Done, there are more rules on the last row */
        return VTSS_RC_OK;
    }

    /* Delete and contract by moving rows up */
    obj->count--;
    if (!vtss_state->warm_start_cur && idx.row != obj->count) {
        cnt = (obj->count - idx.row);
        idx.key_size = VTSS_VCAP_KEY_SIZE_FULL;
        idx.row++;
        VTSS_RC(obj->entry_move(vtss_state, &idx, cnt, 1));
    }
#if defined(VTSS_FEATURE_VCAP_SUPER)
    VTSS_RC(vtss_vcap_super_del(vtss_state, obj));
#endif /* VTSS_FEATURE_VCAP_SUPER */
    return VTSS_RC_OK;
}

u32 vtss_vcap_count_get(vtss_vcap_obj_t *obj, vtss_vcap_user_t user)
{
    u32                count = 0U;
    vtss_vcap_entry_t *cur;

    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        if (cur->user == user) {
            count++;
        }
    }
    return count;
}

/* Delete VCAP rule */
vtss_rc vtss_vcap_del(struct vtss_state_s *vtss_state,
                      vtss_vcap_obj_t     *obj,
                      vtss_vcap_user_t     user,
                      vtss_vcap_id_t       id)
{
    vtss_vcap_entry_t   *cur, *prev = NULL;
    vtss_vcap_key_size_t key_size;
    u32                  ndx[VTSS_VCAP_KEY_SIZE_MAX];

    VTSS_D("VCAP %s, id: %s", obj->name, vtss_vcap_id_txt(vtss_state, id));

    VTSS_MEMSET(ndx, 0, sizeof(ndx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        key_size = cur->data.key_size;
        if (cur->user == user && cur->id == id) {
            /* Found rule, delete it */
            return vtss_vcap_del_rule(vtss_state, obj, cur, prev, ndx[key_size]);
        }
        ndx[key_size]++;
        prev = cur;
    }

    /* Silently ignore if rule not found */
    return VTSS_RC_OK;
}

vtss_rc vtss_vcap_add(struct vtss_state_s *vtss_state,
                      vtss_vcap_obj_t     *obj,
                      vtss_vcap_user_t     user,
                      vtss_vcap_id_t       id,
                      vtss_vcap_id_t       ins_id,
                      vtss_vcap_data_t    *data,
                      BOOL                 dont_add)
{
    u32                  cnt = 0U, ndx_ins = 0U, ndx_old = 0U, ndx_old_key[VTSS_VCAP_KEY_SIZE_MAX];
    vtss_vcap_entry_t   *cur, *prev = NULL;
    vtss_vcap_entry_t   *old = NULL, *old_prev = NULL, *ins = NULL, *ins_prev = NULL;
    vtss_vcap_idx_t      idx;
    vtss_vcap_key_size_t key_size, key_size_new;
    vtss_res_chg_t       chg;
    vtss_vcap_id_t       cur_id;
    vtss_vcap_entry_t  **free_list = &obj->free_list;
    u32                 *rule_count = &obj->rule_count;

    key_size_new = (data != NULL ? data->key_size : VTSS_VCAP_KEY_SIZE_FULL);
    VTSS_MEMSET(ndx_old_key, 0, sizeof(ndx_old_key));

    VTSS_D("VCAP %s, key_size: %s, id: %s, ins_id: %s", obj->name,
           vtss_vcap_key_size2txt(key_size_new), vtss_vcap_id_txt(vtss_state, id),
           vtss_vcap_id_txt(vtss_state, ins_id));

    if (id == VTSS_VCAP_ID_LAST || id == VTSS_VCAP_ID_GT) {
        VTSS_E("VCAP %s, illegal id: %s", obj->name, vtss_vcap_id_txt(vtss_state, id));
        return VTSS_RC_ERROR;
    }

    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        /* No further processing if bigger user found */
        if (cur->user > user) {
            break;
        }

        /* Look for existing ID and next ID */
        if (cur->user == user) {
            cur_id = cur->id;
            if (cur_id == id) {
                /* Found ID */
                VTSS_D("found old id");
                old = cur;
                old_prev = prev;
            }

            if (ins == NULL && (cur_id == ins_id || (ins_id == VTSS_VCAP_ID_GT && cur_id > id))) {
                /* Found place to insert */
                VTSS_D("found ins_id");
                ins = cur;
                ins_prev = prev;
            }
        }

        /* Count entries depending on key size */
        key_size = cur->data.key_size;
        if (key_size > VTSS_VCAP_KEY_SIZE_LAST) {
            VTSS_E("VCAP %s key size exceeded", obj->name);
            return VTSS_RC_ERROR;
        }

        /* Count number of rules smaller than insert entry */
        if (ins == NULL && key_size == key_size_new) {
            ndx_ins++;
        }

        /* Count number of rules smaller than old entry */
        if (old == NULL) {
            ndx_old_key[key_size]++;
        }
        prev = cur;
    }

    /* Check if insert ID is valid */
    if (ins == NULL) {
        if (ins_id != VTSS_VCAP_ID_LAST && ins_id != VTSS_VCAP_ID_GT) {
            VTSS_E("VCAP %s: Could not find Insert ID: %s, ID: %s", obj->name,
                   vtss_vcap_id_txt(vtss_state, ins_id), vtss_vcap_id_txt(vtss_state, id));
            return VTSS_RC_ERROR;
        }
        ins_prev = prev;
    }

    /* Check if resources are available */
    if (old == NULL || old->data.key_size != key_size_new) {
        VTSS_MEMSET(&chg, 0, sizeof(chg));

        /* Calculate added resources */
        if ((obj->key_count[key_size_new] % vtss_vcap_key_rule_count(key_size_new)) == 0U) {
            chg.add++;
        }

        /* Calculate deleted resources, a full rule always uses its own row */
        if (old != NULL) {
            key_size = old->data.key_size;
            if (key_size == VTSS_VCAP_KEY_SIZE_FULL ||
                (obj->key_count[key_size] % vtss_vcap_key_rule_count(key_size)) == 1U) {
                chg.del++;
            }
        }
        VTSS_RC(vtss_cmn_vcap_res_check(obj, &chg));
    }

    /* Return here if only checking if entry can be added */
    if (data == NULL || dont_add) {
        return VTSS_RC_OK;
    }

    /* Read counter */
    if (old == NULL) {
        key_size = key_size_new; /* Just to please Lint */
    } else {
        key_size = old->data.key_size;
        ndx_old = ndx_old_key[key_size];
        idx.key_size = key_size;
        vtss_vcap_pos_get(obj, &idx, ndx_old);
        if (!vtss_state->warm_start_cur) {
            /* No need to read counter in warm start mode */
            VTSS_RC(obj->entry_get(vtss_state, &idx, &cnt, 0));
        }
    }

    if (old == NULL || key_size != key_size_new || (ndx_old + 1U) != ndx_ins) {
        /* New entry or changed key size/position, delete/add is required */
        if (old == NULL) {
            VTSS_D("new rule, ndx_ins: %u", ndx_ins);
        } else {
            VTSS_D("changed key_size/position");
            VTSS_RC(vtss_vcap_del_rule(vtss_state, obj, old, old_prev, ndx_old));
            if (key_size == key_size_new) {
                VTSS_D("new position, ndx_ins: %u, ndx_old: %u", ndx_ins, ndx_old);
                if (ndx_ins > ndx_old) {
                    /* The deleted old entry was before the new index, adjust
                     * for that */
                    ndx_ins--;
                }
            } else {
                VTSS_D("new key_size, ndx_ins: %u", ndx_ins);
            }
            if (ins_prev == old) {
                /* Old entry was just deleted, adjust for that */
                ins_prev = old_prev;
            }
        }

        /* Insert new rule in used list */
#if defined(VTSS_FEATURE_VCAP_SUPER)
        if (obj->vcap_super != NULL) {
            /* Use VCAP_SUPER free list if valid */
            free_list = &obj->vcap_super->free_list;
            rule_count = &obj->vcap_super->rule_count;
        }
#endif /* VTSS_FEATURE_VCAP_SUPER */
        if ((cur = *free_list) == NULL) {
            VTSS_E("VCAP %s: No more free rules", obj->name);
            return VTSS_RC_ERROR;
        }
        *free_list = cur->next;
        *rule_count = (*rule_count + 1U);
        if (ins_prev == NULL) {
            cur->next = obj->used_list;
            obj->used_list = cur;
        } else {
            cur->next = ins_prev->next;
            ins_prev->next = cur;
        }
        cur->user = user;
        cur->id = id;

        /* Get position of the entry after the last entry in block */
        key_size = key_size_new;
        idx.key_size = key_size;
        vtss_vcap_pos_get(obj, &idx,
                          key_size == VTSS_VCAP_KEY_SIZE_FULL ? ndx_ins : obj->key_count[key_size]);
        if (idx.col == 0U) {
#if defined(VTSS_FEATURE_VCAP_SUPER)
            VTSS_RC(vtss_vcap_super_add(vtss_state, obj));
#endif /* VTSS_FEATURE_VCAP_SUPER */
            if (!vtss_state->warm_start_cur && idx.row < obj->count) {
                /* Move rows down */
                idx.key_size = VTSS_VCAP_KEY_SIZE_FULL;
                VTSS_RC(obj->entry_move(vtss_state, &idx, obj->count - idx.row, 0));
            }
            obj->count++;
        }

        /* Move rules down */
        if (!vtss_state->warm_start_cur && key_size != VTSS_VCAP_KEY_SIZE_FULL &&
            obj->key_count[key_size] > ndx_ins) {
            idx.key_size = key_size;
            vtss_vcap_pos_get(obj, &idx, ndx_ins);
            VTSS_RC(obj->entry_move(vtss_state, &idx, obj->key_count[key_size] - ndx_ins, 0));
        }
        obj->key_count[key_size]++;
    } else {
        VTSS_D("rule unchanged");
        cur = old;
        ndx_ins = ndx_old;
    }

    cur->data = *data;

    /* Save a copy if storage is provided. Used for warm start and key size
     * changes */
    data = &cur->data;
#if !VTSS_OPT_LIGHT
    if (obj->type == VTSS_VCAP_TYPE_IS0) {
#if defined(VTSS_FEATURE_IS0)
        vtss_is0_entry_t *copy = cur->copy;
        if (copy) {
            *copy = *data->u.is0.entry;
        }
#endif /* VTSS_FEATURE_IS0 */
    } else if (obj->type == VTSS_VCAP_TYPE_IS1) {
#if defined(VTSS_FEATURE_IS1)
        vtss_is1_entry_t *copy = cur->copy;
        if (copy) {
            *copy = *data->u.is1.entry;
        }
#endif /* VTSS_FEATURE_IS1 */
    } else if (obj->type == VTSS_VCAP_TYPE_IS2) {
#if defined(VTSS_FEATURE_IS2)
        vtss_is2_entry_t *copy = cur->copy;
        if (copy) {
            *copy = *data->u.is2.entry;
        }
#endif /* VTSS_FEATURE_IS2 */
    } else if (obj->type == VTSS_VCAP_TYPE_ES0) {
#if defined(VTSS_FEATURE_ES0)
        vtss_es0_entry_t *copy = cur->copy;
        if (copy) {
            *copy = *data->u.es0.entry;
        }
#endif /* VTSS_FEATURE_ES0 */
    }
#endif // VTSS_OPT_LIGHT

    /* Write entry */
    if (vtss_state->warm_start_cur) {
        return VTSS_RC_OK;
    } else {
        idx.key_size = key_size_new;
        vtss_vcap_pos_get(obj, &idx, ndx_ins);
        return obj->entry_add(vtss_state, &idx, data, cnt);
    }
}

/* Get next ID for one user based on another user (special function for PTP) */
vtss_rc vtss_vcap_get_next_id(vtss_vcap_obj_t *obj,
                              vtss_vcap_user_t user1,
                              vtss_vcap_user_t user2,
                              vtss_vcap_id_t   id,
                              vtss_vcap_id_t  *ins_id)
{
    vtss_vcap_entry_t *cur, *next;

    /* Look for entry in user1 list */
    *ins_id = VTSS_VCAP_ID_LAST;
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        if (cur->user == user1 && cur->id == id) {
            /* Found entry */
            break;
        }
    }

    if (cur == NULL) {
        VTSS_E("VCAP %s: ID not found", obj->name);
        return VTSS_RC_ERROR;
    }

    /* Look for entry in user2 list */
    for (next = cur->next; next != NULL && next->user == user1; next = next->next) {
        for (cur = obj->used_list; cur != NULL; cur = cur->next) {
            if (cur->user == user2 && cur->id == next->id) {
                *ins_id = cur->id;
                return VTSS_RC_OK;
            }
        }
    }
    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_IS0)
void vtss_vcap_is0_init(vtss_vcap_data_t *data, vtss_is0_entry_t *entry)
{
    vtss_is0_data_t *is0 = &data->u.is0;

    VTSS_MEMSET(data, 0, sizeof(*data));
    VTSS_MEMSET(entry, 0, sizeof(*entry));
    is0->entry = entry;
}
#endif /* VTSS_FEATURE_IS0 */

#if defined(VTSS_FEATURE_IS1) || defined(VTSS_FEATURE_CLM)
vtss_vcap_obj_t *vtss_vcap_is1_obj_get(struct vtss_state_s *vtss_state)
{
#if defined(VTSS_FEATURE_IS1)
    return &vtss_state->vcap.is1.obj;
#elif defined(VTSS_ARCH_FA)
    return &vtss_state->vcap.clm_a.obj;
#else
    return &vtss_state->vcap.clm_b.obj;
#endif /* VTSS_FEATURE_CLM */
}

void vtss_vcap_is1_init(vtss_vcap_data_t *data, vtss_is1_entry_t *entry)
{
    vtss_is1_data_t *is1 = &data->u.is1;

    VTSS_MEMSET(data, 0, sizeof(*data));
    VTSS_MEMSET(entry, 0, sizeof(*entry));
    is1->vid_range = VTSS_VCAP_RANGE_CHK_NONE;
    is1->dscp_range = VTSS_VCAP_RANGE_CHK_NONE;
    is1->sport_range = VTSS_VCAP_RANGE_CHK_NONE;
    is1->dport_range = VTSS_VCAP_RANGE_CHK_NONE;
    is1->port_no = VTSS_PORT_NO_NONE;
    is1->entry = entry;
}

#if defined(VTSS_ARCH_LAN966X)
vtss_rc vtss_vcap_is1_update(vtss_state_t *vtss_state, vtss_is1_action_t *act)
{
    vtss_vcap_obj_t     *obj = &vtss_state->vcap.is1.obj;
    vtss_vcap_entry_t   *cur;
    vtss_vcap_data_t    *data;
    vtss_vcap_key_size_t key_size;
    vtss_vcap_idx_t      idx;
    u32                  ndx[VTSS_VCAP_KEY_SIZE_MAX];

    VTSS_MEMSET(ndx, 0, sizeof(ndx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        data = &cur->data;
        key_size = data->key_size;
        if (data->u.is1.isdx == act->isdx) {
            idx.key_size = key_size;
            vtss_vcap_pos_get(obj, &idx, ndx[key_size]);
            VTSS_RC(vtss_cil_vcap_is1_entry_update(vtss_state, &idx, act));
        }
        ndx[key_size]++;
    }
    return VTSS_RC_OK;
}
#endif

#if defined(VTSS_FEATURE_QOS_INGRESS_MAP)
vtss_rc vtss_vcap_clm_update(vtss_state_t *vtss_state, const vtss_qos_egress_map_id_t id)
{
    u32                  i, ndx[VTSS_VCAP_KEY_SIZE_MAX];
    vtss_vcap_obj_t     *obj;
    vtss_vcap_type_t     type;
    vtss_vcap_entry_t   *cur;
    vtss_is1_data_t     *data;
    vtss_vcap_key_size_t key_size;
    vtss_vcap_idx_t      idx;

    /* Avoid updating CLM in warm start mode */
    if (vtss_state->warm_start_cur)
        return VTSS_RC_OK;

    /* Update CLM_A, CLM_B and CLM_C */
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            obj = &vtss_state->vcap.clm_a.obj;
            type = VTSS_VCAP_TYPE_CLM_A;
            break;
        case 1:
            obj = &vtss_state->vcap.clm_b.obj;
            type = VTSS_VCAP_TYPE_CLM_B;
            break;
        case 2:
            obj = &vtss_state->vcap.clm_c.obj;
            type = VTSS_VCAP_TYPE_CLM_C;
            break;
        }
        VTSS_MEMSET(ndx, 0, sizeof(ndx));
        for (cur = obj->used_list; cur != NULL; cur = cur->next) {
            key_size = cur->data.key_size;
            data = &cur->data.u.is1;
            if ((data->flags & VTSS_IS1_FLAG_MAP_ID) && data->map_id == id) {
                idx.key_size = key_size;
                vtss_vcap_pos_get(obj, &idx, ndx[key_size]);
                VTSS_RC(vtss_cil_vcap_clm_entry_update(vtss_state, type, &idx, data));
            }
            ndx[key_size]++;
        }
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_QOS_INGRESS_MAP */

#if defined(VTSS_FEATURE_CLM) && defined(VTSS_ARCH_JAGUAR_2)
vtss_rc vtss_vcap_clm_update_masq_hit_ena(vtss_state_t    *vtss_state,
                                          vtss_vcap_obj_t *obj,
                                          int              user,
                                          vtss_vcap_id_t   id,
                                          BOOL             enable)
{
    vtss_vcap_entry_t   *cur;
    vtss_vcap_key_size_t key_size;
    vtss_vcap_type_t     type;
    u32                  ndx[VTSS_VCAP_KEY_SIZE_MAX];
    vtss_vcap_idx_t      idx;

    VTSS_D("VCAP %s, id: %s  enable %u", obj->name, vtss_vcap_id_txt(vtss_state, id), enable);

    if (obj == &vtss_state->vcap.clm_a.obj) {
        type = VTSS_VCAP_TYPE_CLM_A;
    } else if (obj == &vtss_state->vcap.clm_b.obj) {
        type = VTSS_VCAP_TYPE_CLM_B;
    } else if (obj == &vtss_state->vcap.clm_c.obj) {
        type = VTSS_VCAP_TYPE_CLM_C;
    } else {
        type = VTSS_VCAP_TYPE_CLM_B;
        VTSS_E("VCAP %s, id: %s  VCAP type not detected", obj->name,
               vtss_vcap_id_txt(vtss_state, id));
    }
    VTSS_MEMSET(ndx, 0, sizeof(ndx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        key_size = cur->data.key_size;
        if (cur->user == user && cur->id == id) {
            /* Found rule */
            idx.key_size = key_size;
            vtss_vcap_pos_get(obj, &idx, ndx[key_size]);
            VTSS_RC(vtss_cil_vcap_clm_entry_update_masq_hit_ena(vtss_state, type, &idx, &cur->data,
                                                                enable));
        }
        ndx[key_size]++;
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_CLM */
#endif /* VTSS_FEATURE_IS1/CLM */

#if defined(VTSS_FEATURE_IS2)
void vtss_vcap_is2_init(vtss_vcap_data_t *data, vtss_is2_entry_t *entry)
{
    vtss_is2_data_t *is2 = &data->u.is2;

    VTSS_MEMSET(data, 0, sizeof(*data));
    VTSS_MEMSET(entry, 0, sizeof(*entry));
    is2->srange = VTSS_VCAP_RANGE_CHK_NONE;
    is2->drange = VTSS_VCAP_RANGE_CHK_NONE;
    is2->entry = entry;
}
#endif /* VTSS_FEATURE_IS2 */

#if defined(VTSS_FEATURE_ES0)
void vtss_vcap_es0_init(vtss_vcap_data_t *data, vtss_es0_entry_t *entry)
{
    VTSS_MEMSET(data, 0, sizeof(*data));
    VTSS_MEMSET(entry, 0, sizeof(*entry));
    data->u.es0.entry = entry;
    entry->key.rx_port_no = VTSS_PORT_NO_NONE;
}

/* Update ES0 action fields based on VLAN and QoS port configuration */
void vtss_cmn_es0_action_get(struct vtss_state_s *vtss_state, vtss_es0_data_t *es0)
{
    vtss_es0_action_t *action = &es0->entry->action;

    if ((es0->flags & (VTSS_ES0_FLAG_OT_VLAN | VTSS_ES0_FLAG_IT_VLAN)) > 0U) {
        /* Update VLAN action */
        vtss_vlan_port_conf_t *conf = &vtss_state->l2.vlan_port_conf[es0->port_no];
        vtss_vid_t             uvid = conf->untagged_vid;
        vtss_vlan_port_type_t  type = conf->port_type;
        vtss_es0_tag_t         tag =
            (uvid == VTSS_VID_ALL || uvid == es0->vid ? VTSS_ES0_TAG_NONE : VTSS_ES0_TAG_ES0);
        vtss_es0_tpid_t tpid = (type == VTSS_VLAN_PORT_TYPE_S          ? VTSS_ES0_TPID_S
                                : type == VTSS_VLAN_PORT_TYPE_S_CUSTOM ? VTSS_ES0_TPID_PORT
                                                                       : VTSS_ES0_TPID_C);

#if defined(VTSS_ARCH_LUTON26)
        if ((es0->flags & VTSS_ES0_FLAG_OT_UVID) > 0U) {
            action->tag = tag;
        }
        if ((es0->flags & VTSS_ES0_FLAG_OT_TPID) > 0U) {
            action->tpid = tpid;
        }
#else
        if ((es0->flags & VTSS_ES0_FLAG_OT_UVID) > 0U) {
            action->outer_tag.tag = tag;
        }
        if ((es0->flags & VTSS_ES0_FLAG_OT_TPID) > 0U) {
            action->outer_tag.tpid = tpid;
        }
        if ((es0->flags & VTSS_ES0_FLAG_IT_TPID) > 0U) {
            action->inner_tag.tpid = tpid;
        }
        if ((es0->flags & VTSS_ES0_FLAG_IT_UVID) > 0U) {
            action->inner_tag.tag = tag;
        }
#endif
    }

#if defined(VTSS_ARCH_JAGUAR_2) || defined(VTSS_ARCH_FA)
    /* Default values for PCP/DEI selection, may be overwritten by port or QoS
     * mapping */
    action->outer_tag.pcp.sel = es0->ot.pcp;
    action->outer_tag.dei.sel = es0->ot.dei;
    action->inner_tag.pcp.sel = es0->it.pcp;
    action->inner_tag.dei.sel = es0->it.dei;
#endif

    if ((es0->flags & (VTSS_ES0_FLAG_OT_QOS | VTSS_ES0_FLAG_IT_QOS)) > 0U) {
        /* Update QoS action */
        vtss_qos_port_conf_t  *conf = &vtss_state->qos.port_conf[es0->port_no];
        vtss_tag_remark_mode_t mode = conf->tag_remark_mode;

#if defined(VTSS_ARCH_LUTON26)
        if ((es0->flags & VTSS_ES0_FLAG_OT_QOS) > 0U) {
            action->qos = (mode == VTSS_TAG_REMARK_MODE_CLASSIFIED ? VTSS_ES0_QOS_CLASS
                           : mode == VTSS_TAG_REMARK_MODE_MAPPED   ? VTSS_ES0_QOS_MAPPED
                                                                   : VTSS_ES0_QOS_ES0);
        }
        if ((es0->flags & VTSS_ES0_FLAG_OT_PCP) > 0U) {
            action->pcp = conf->tag_default_pcp;
        }
        if ((es0->flags & VTSS_ES0_FLAG_OT_DEI) > 0U) {
            action->dei = conf->tag_default_dei;
        }
#else
        vtss_es0_pcp_t pcp;
        vtss_es0_dei_t dei;

        switch (mode) {
        case VTSS_TAG_REMARK_MODE_CLASSIFIED:
            pcp.sel = VTSS_ES0_PCP_CLASS;
            dei.sel = VTSS_ES0_DEI_CLASS;
            break;
        case VTSS_TAG_REMARK_MODE_MAPPED:
            pcp.sel = VTSS_ES0_PCP_MAPPED;
            dei.sel = VTSS_ES0_DEI_MAPPED;
            break;
        default:
            pcp.sel = VTSS_ES0_PCP_ES0;
            dei.sel = VTSS_ES0_DEI_ES0;
            break;
        }
        pcp.val = conf->tag_default_pcp;
        dei.val = conf->tag_default_dei;

        if ((es0->flags & VTSS_ES0_FLAG_OT_PCP) > 0U) {
            action->outer_tag.pcp = pcp;
        }
        if ((es0->flags & VTSS_ES0_FLAG_OT_DEI) > 0U) {
            action->outer_tag.dei = dei;
        }
        if ((es0->flags & VTSS_ES0_FLAG_IT_PCP) > 0U) {
            action->inner_tag.pcp = pcp;
        }
        if ((es0->flags & VTSS_ES0_FLAG_IT_DEI) > 0U) {
            action->inner_tag.dei = dei;
        }
#endif
    }
}

#if defined(VTSS_FEATURE_QOS_EGRESS_MAP)
vtss_rc vtss_vcap_es0_emap_update(vtss_state_t *vtss_state, vtss_qos_egress_map_id_t map_id)
{
    vtss_vcap_entry_t *cur;
    vtss_es0_data_t   *data;
    vtss_vcap_idx_t    idx;
    vtss_es0_entry_t   entry;

    /* Avoid updating ES0 in warm start mode */
    if (vtss_state->warm_start_cur)
        return VTSS_RC_OK;

    VTSS_MEMSET(&idx, 0, sizeof(idx));
    for (cur = vtss_state->vcap.es0.obj.used_list; cur != NULL; cur = cur->next, idx.row++) {
        data = &cur->data.u.es0;
        if (((data->flags & VTSS_ES0_FLAG_MAP_ID_OT) && data->map_id_ot == map_id) ||
            ((data->flags & VTSS_ES0_FLAG_MAP_ID_IT) && data->map_id_it == map_id) ||
            ((data->flags & (VTSS_ES0_FLAG_OT_QOS | VTSS_ES0_FLAG_IT_QOS)) &&
             vtss_state->qos.port_conf[data->port_no].egress_map == map_id)) {
            data->entry = &entry;
            vtss_cmn_es0_action_get(vtss_state, data);
            VTSS_RC(vtss_cil_vcap_es0_entry_update(vtss_state, &idx, data));
        }
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_QOS_EGRESS_MAP */

vtss_rc vtss_vcap_es0_update(struct vtss_state_s *vtss_state,
                             const vtss_port_no_t port_no,
                             u16                  flags)
{
    vtss_vcap_entry_t *cur;
    vtss_es0_data_t   *data;
    vtss_vcap_idx_t    idx = {};
    vtss_es0_entry_t   entry;
    u32                f;

    /* Avoid updating ES0 in warm start mode */
    if (vtss_state->warm_start_cur) {
        return VTSS_RC_OK;
    }

    for (cur = vtss_state->vcap.es0.obj.used_list; cur != NULL; cur = cur->next) {
        data = &cur->data.u.es0;
        f = (data->flags & flags);
        if ((data->port_no == port_no && (f & VTSS_ES0_FLAG_MASK_PORT) > 0U) ||
            (data->nni == port_no && (f & VTSS_ES0_FLAG_MASK_NNI) > 0U)) {
            data->entry = &entry;
            vtss_cmn_es0_action_get(vtss_state, data);
            VTSS_RC(vtss_cil_vcap_es0_entry_update(vtss_state, &idx, data));
        }
        idx.row++;
    }
    return VTSS_RC_OK;
}
#endif /* VTSS_FEATURE_ES0 */

/* - ACL ----------------------------------------------------------- */

#if defined(VTSS_FEATURE_IS2)
/* Update ACL port redirect */
// Update redirect port masks of IS2 rules
static vtss_rc vtss_vcap_is2_obj_update(vtss_state_t *vtss_state, vtss_vcap_obj_t *obj)
{
    vtss_vcap_entry_t *cur;
    vtss_is2_data_t   *is2;
    vtss_vcap_idx_t    idx;
    u32                ndx[VTSS_VCAP_KEY_SIZE_MAX];

    VTSS_MEMSET(ndx, 0, sizeof(ndx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        idx.key_size = cur->data.key_size;
        is2 = &cur->data.u.is2;
        if (is2->action.redir) {
            vtss_vcap_pos_get(obj, &idx, ndx[idx.key_size]);
            VTSS_I("update row: %u, col: %u", idx.row, idx.col);
            VTSS_RC(vtss_cil_vcap_is2_entry_update(vtss_state, obj->type, &idx, is2));
        }
        ndx[idx.key_size]++;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_vcap_is2_update(struct vtss_state_s *vtss_state)
{
    vtss_vcap_state_t    *vcap = &vtss_state->vcap;
    vtss_port_no_t        port_no;
    vtss_acl_port_conf_t *conf;

    /* Update port actions */
    for (port_no = 0U; port_no < vtss_state->port_count; port_no++) {
        conf = &vcap->acl_port_conf[port_no];
        if (conf->action.port_action == VTSS_ACL_PORT_ACTION_REDIR ||
            conf->action.port_action == VTSS_ACL_PORT_ACTION_ADD) {
            VTSS_I("update port_no: %u", port_no);
            vcap->acl_old_port_conf = *conf;
            VTSS_RC(vtss_cil_vcap_acl_port_conf_set(vtss_state, port_no));
        }
    }

    /* Update IS2 rules */
    VTSS_RC(vtss_vcap_is2_obj_update(vtss_state, &vcap->is2.obj));
#if defined(VTSS_FEATURE_IS2_B)
    VTSS_RC(vtss_vcap_is2_obj_update(vtss_state, &vcap->is2_b.obj));
#endif

#if defined(VTSS_FEATURE_CLM)
    // Update CLM rules
    for (int i = 0; i < 2; i++) {
        vtss_vcap_obj_t   *obj = (i == 0 ? &vcap->clm_a.obj : &vcap->clm_b.obj);
        vtss_vcap_entry_t *cur;
        vtss_vcap_idx_t    idx;
        u32                ndx[VTSS_VCAP_KEY_SIZE_MAX];

        VTSS_MEMSET(ndx, 0, sizeof(ndx));
        for (cur = obj->used_list; cur != NULL; cur = cur->next) {
            vtss_is1_data_t *is1 = &cur->data.u.is1;
            idx.key_size = cur->data.key_size;
            if ((is1->flags & VTSS_IS1_FLAG_REDIR) > 0U) {
                vtss_vcap_pos_get(obj, &idx, ndx[idx.key_size]);
                VTSS_I("update row: %u, col: %u", idx.row, idx.col);
                VTSS_RC(vtss_cil_vcap_clm_entry_update(vtss_state, obj->type, &idx, is1));
            }
            ndx[idx.key_size]++;
        }
    }
#endif

    return VTSS_RC_OK;
}

/* Add ACE check */
vtss_rc vtss_cmn_ace_add(struct vtss_state_s    *vtss_state,
                         const vtss_ace_id_t     ace_id,
                         const vtss_ace_t *const ace)
{
    /* Check ACE ID */
    if (ace->id == VTSS_ACE_ID_LAST || ace->id == ace_id) {
        VTSS_E("illegal ace id: %u", ace->id);
        return VTSS_RC_ERROR;
    }

    /* Check frame type */
    if (ace->type > VTSS_ACE_TYPE_IPV6) {
        VTSS_E("illegal type: %d", ace->type);
        return VTSS_RC_ERROR;
    }

    return VTSS_RC_OK;
}

/* Delete ACE */
vtss_rc vtss_cmn_ace_del(struct vtss_state_s *vtss_state, const vtss_ace_id_t ace_id)
{
    vtss_vcap_obj_t *obj = &vtss_state->vcap.is2.obj;
    vtss_vcap_data_t data;

    if (vtss_vcap_lookup(vtss_state, obj, vtss_state->vcap.acl_user, ace_id, &data, NULL) !=
        VTSS_RC_OK) {
        VTSS_E("ace_id: %u not found", ace_id);
        return VTSS_RC_ERROR;
    }

    /* Delete range checkers and main entry */
    VTSS_RC(vtss_vcap_range_free(&vtss_state->vcap.range, data.u.is2.srange));
    VTSS_RC(vtss_vcap_range_free(&vtss_state->vcap.range, data.u.is2.drange));
    VTSS_RC(vtss_vcap_del(vtss_state, obj, vtss_state->vcap.acl_user, ace_id));

    return VTSS_RC_OK;
}

/* Get/clear ACE counter */
static vtss_rc vtss_cmn_ace_get(vtss_state_t             *vtss_state,
                                const vtss_ace_id_t       ace_id,
                                vtss_ace_counter_t *const counter,
                                BOOL                      clear)
{
    vtss_vcap_idx_t  idx;
    vtss_vcap_obj_t *obj = &vtss_state->vcap.is2.obj;

    if (vtss_vcap_lookup(vtss_state, obj, vtss_state->vcap.acl_user, ace_id, NULL, &idx) !=
        VTSS_RC_OK) {
        VTSS_E("ace_id: %u not found", ace_id);
        return VTSS_RC_ERROR;
    }
    VTSS_RC(obj->entry_get(vtss_state, &idx, counter, clear));

    return VTSS_RC_OK;
}

/* Get ACE counter */
vtss_rc vtss_cmn_ace_counter_get(struct vtss_state_s      *vtss_state,
                                 const vtss_ace_id_t       ace_id,
                                 vtss_ace_counter_t *const counter)
{
    return vtss_cmn_ace_get(vtss_state, ace_id, counter, FALSE);
}

/* Clear ACE counter */
vtss_rc vtss_cmn_ace_counter_clear(struct vtss_state_s *vtss_state, const vtss_ace_id_t ace_id)
{
    vtss_ace_counter_t counter;

    return vtss_cmn_ace_get(vtss_state, ace_id, &counter, TRUE);
}

/* - Access Control Lists ------------------------------------------ */

static vtss_rc vtss_acl_policer_no_check(const vtss_acl_policer_no_t policer_no)
{
    if (policer_no >= VTSS_ACL_POLICERS) {
        VTSS_E("illegal policer_no: %u", policer_no);
        return VTSS_RC_ERROR;
    }
    return VTSS_RC_OK;
}

vtss_rc vtss_acl_policer_conf_get(const vtss_inst_t              inst,
                                  const vtss_acl_policer_no_t    policer_no,
                                  vtss_acl_policer_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("policer_no: %u", policer_no);
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_acl_policer_no_check(policer_no);
        if (rc == VTSS_RC_OK) {
            *conf = vtss_state->vcap.acl_policer_conf[policer_no];
        }
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_acl_policer_conf_set(const vtss_inst_t                    inst,
                                  const vtss_acl_policer_no_t          policer_no,
                                  const vtss_acl_policer_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("policer_no: %u", policer_no);
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_acl_policer_no_check(policer_no);
        if (rc == VTSS_RC_OK) {
            vtss_state->vcap.acl_policer_conf[policer_no] = *conf;
            rc = vtss_cil_vcap_acl_policer_set(vtss_state, policer_no);
        }
    }
    VTSS_EXIT();
    return rc;
}

#if defined(VTSS_ARCH_JAGUAR_2) || defined(VTSS_ARCH_FA)
vtss_rc vtss_acl_sip_conf_set(const vtss_inst_t                inst,
                              const vtss_acl_sip_idx_t         idx,
                              const vtss_acl_sip_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("idx: %u", idx);
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        if (idx < VTSS_ACL_SIP_CNT && (conf->sip.type == VTSS_IP_TYPE_IPV4 || (idx % 4U) == 0U)) {
            vtss_state->vcap.acl_sip_table[idx] = *conf;
            rc = vtss_cil_vcap_acl_sip_set(vtss_state, idx);
        } else {
            VTSS_E("illegal idx: %u", idx);
            rc = VTSS_RC_ERROR;
        }
    }
    VTSS_EXIT();
    return rc;
}
#endif

vtss_rc vtss_acl_port_conf_get(const vtss_inst_t           inst,
                               const vtss_port_no_t        port_no,
                               vtss_acl_port_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("port_no: %u", port_no);
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        *conf = vtss_state->vcap.acl_port_conf[port_no];
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_acl_port_conf_set(const vtss_inst_t                 inst,
                               const vtss_port_no_t              port_no,
                               const vtss_acl_port_conf_t *const conf)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("port_no: %u", port_no);
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        vtss_state->vcap.acl_old_port_conf = vtss_state->vcap.acl_port_conf[port_no];
        vtss_state->vcap.acl_port_conf[port_no] = *conf;
        rc = vtss_cil_vcap_acl_port_conf_set(vtss_state, port_no);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_acl_port_counter_get(const vtss_inst_t              inst,
                                  const vtss_port_no_t           port_no,
                                  vtss_acl_port_counter_t *const counter)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("port_no: %u", port_no);
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_acl_port_cnt_get(vtss_state, port_no, counter);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_acl_port_counter_clear(const vtss_inst_t inst, const vtss_port_no_t port_no)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("port_no: %u", port_no);
    VTSS_ENTER();
    if ((rc = vtss_inst_port_no_check(inst, &vtss_state, port_no)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_acl_port_cnt_clear(vtss_state, port_no);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ace_init(const vtss_inst_t inst, const vtss_ace_type_t type, vtss_ace_t *const ace)
{
    vtss_rc rc = VTSS_RC_OK;

    VTSS_D("type: %d", type);
    VTSS_MEMSET(ace, 0, sizeof(*ace));
    ace->type = type;
    ace->action.learn = TRUE;

    switch (type) {
    case VTSS_ACE_TYPE_ANY:
    case VTSS_ACE_TYPE_ETYPE:
    case VTSS_ACE_TYPE_LLC:
    case VTSS_ACE_TYPE_SNAP:
    case VTSS_ACE_TYPE_ARP:   break;
    case VTSS_ACE_TYPE_IPV4:
        ace->frame.ipv4.sport.high = 0xffff;
        ace->frame.ipv4.sport.in_range = TRUE;
        ace->frame.ipv4.dport.high = 0xffff;
        ace->frame.ipv4.dport.in_range = TRUE;
        break;
    case VTSS_ACE_TYPE_IPV6:
        ace->frame.ipv6.sport.high = 0xffff;
        ace->frame.ipv6.sport.in_range = TRUE;
        ace->frame.ipv6.dport.high = 0xffff;
        ace->frame.ipv6.dport.in_range = TRUE;
        break;
    default:
        VTSS_E("unknown type: %d", type);
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}

vtss_rc vtss_ace_add(const vtss_inst_t       inst,
                     const vtss_ace_id_t     ace_id_next,
                     const vtss_ace_t *const ace)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("ace_id: %u before %u %s", ace->id, ace_id_next,
           ace_id_next == VTSS_ACE_ID_LAST ? "(last)" : "");

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_ace_add(vtss_state, ace_id_next, ace);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ace_del(const vtss_inst_t inst, const vtss_ace_id_t ace_id)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("ace_id: %u", ace_id);

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_ace_del(vtss_state, ace_id);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ace_counter_get(const vtss_inst_t         inst,
                             const vtss_ace_id_t       ace_id,
                             vtss_ace_counter_t *const counter)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("ace_id: %u", ace_id);

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_ace_counter_get(vtss_state, ace_id, counter);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_ace_counter_clear(const vtss_inst_t inst, const vtss_ace_id_t ace_id)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("ace_id: %u", ace_id);

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_ace_counter_clear(vtss_state, ace_id);
    }
    VTSS_EXIT();
    return rc;
}

#if defined(VTSS_ARCH_LUTON26)
vtss_rc vtss_ace_status_get(const vtss_inst_t        inst,
                            const vtss_ace_id_t      ace_id,
                            vtss_ace_status_t *const status)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("ace_id: %u", ace_id);

    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_ace_status_get(vtss_state, ace_id, status);
    }
    VTSS_EXIT();
    return rc;
}
#endif /* VTSS_ARCH_LUTON26 */
#endif // VTSS_FEATURE_IS2
#endif // VTSS_FEATURE_VCAP

/* - Hierarchical ACLs --------------------------------------------- */

void vtss_rleg_list_set(vtss_rleg_list_t *l, vtss_l3_rleg_id_t rleg, BOOL val)
{
    u32 i = (rleg / 8U);
    u8  m = (1U << (rleg % 8U));

    if (i < VTSS_RLEG_LIST_ARRAY_SIZE) {
        if (val) {
            l->private[i] |= m;
        } else {
            l->private[i] &= ~m;
        }
    }
}

BOOL vtss_rleg_list_get(const vtss_rleg_list_t *l, vtss_l3_rleg_id_t rleg)
{
    u32 i = (rleg / 8U);
    u8  m = (1U << (rleg % 8U));

    return (i < VTSS_RLEG_LIST_ARRAY_SIZE && (l->private[i] & m) > 0U);
}

#if defined(VTSS_FEATURE_VCAP)
#if defined(VTSS_FEATURE_HACL)
vtss_rc vtss_hace_init(const vtss_inst_t inst, const vtss_ace_type_t type, vtss_hace_t *const hace)
{
    vtss_rc          rc = VTSS_RC_OK;
    vtss_hace_key_t *key = &hace->key;

    VTSS_D("type: %d", type);

    VTSS_MEMSET(hace, 0, sizeof(*hace));
    key->type = type;

    switch (type) {
    case VTSS_ACE_TYPE_ANY:
    case VTSS_ACE_TYPE_ETYPE:
    case VTSS_ACE_TYPE_LLC:
    case VTSS_ACE_TYPE_SNAP:
    case VTSS_ACE_TYPE_ARP:   break;
    case VTSS_ACE_TYPE_IPV4:
        key->ipv4.sport.high = 0xffff;
        key->ipv4.sport.in_range = TRUE;
        key->ipv4.dport.high = 0xffff;
        key->ipv4.dport.in_range = TRUE;
        break;
    case VTSS_ACE_TYPE_IPV6:
        key->ipv6.sport.high = 0xffff;
        key->ipv6.sport.in_range = TRUE;
        key->ipv6.dport.high = 0xffff;
        key->ipv6.dport.in_range = TRUE;
        break;
    default:
        VTSS_E("unknown type: %d", type);
        rc = VTSS_RC_ERROR;
        break;
    }
    return rc;
}

#if VTSS_OPT_TRACE
static const char *vtss_hacl_type_txt(const vtss_hacl_type_t type)
{
    return (type == VTSS_HACL_TYPE_IPACL   ? "I-PACL"
            : type == VTSS_HACL_TYPE_IVACL ? "I-VACL"
            : type == VTSS_HACL_TYPE_IRACL ? "I-RACL"
            : type == VTSS_HACL_TYPE_ERACL ? "E-RACL"
            : type == VTSS_HACL_TYPE_EVACL ? "E-VACL"
            : type == VTSS_HACL_TYPE_EPACL ? "E-PACL"
                                           : "?");
}
#endif

vtss_rc vtss_hace_add(const vtss_inst_t        inst,
                      const vtss_hacl_type_t   type,
                      const vtss_ace_id_t      ace_id_next,
                      const vtss_hace_t *const hace)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("type: %s, id: %u before %u %s", vtss_hacl_type_txt(type), hace->id, ace_id_next,
           ace_id_next == VTSS_ACE_ID_LAST ? "(last)" : "");
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_hace_add(vtss_state, type, ace_id_next, hace);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_hace_del(const vtss_inst_t      inst,
                      const vtss_hacl_type_t type,
                      const vtss_ace_id_t    ace_id)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("type: %s, ace_id: %u", vtss_hacl_type_txt(type), ace_id);
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_hace_del(vtss_state, type, ace_id);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_hace_counter_get(const vtss_inst_t         inst,
                              const vtss_hacl_type_t    type,
                              const vtss_ace_id_t       ace_id,
                              vtss_ace_counter_t *const counter)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("type: %s, ace_id: %u", vtss_hacl_type_txt(type), ace_id);
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_hace_counter_get(vtss_state, type, ace_id, counter);
    }
    VTSS_EXIT();
    return rc;
}

vtss_rc vtss_hace_counter_clear(const vtss_inst_t      inst,
                                const vtss_hacl_type_t type,
                                const vtss_ace_id_t    ace_id)
{
    vtss_state_t *vtss_state;
    vtss_rc       rc;

    VTSS_D("type: %s, ace_id: %u", vtss_hacl_type_txt(type), ace_id);
    VTSS_ENTER();
    if ((rc = vtss_inst_check(inst, &vtss_state)) == VTSS_RC_OK) {
        rc = vtss_cil_vcap_hace_counter_clear(vtss_state, type, ace_id);
    }
    VTSS_EXIT();
    return rc;
}
#endif /* VTSS_FEATURE_HACL */

/* - Warm start synchronization ------------------------------------ */

static vtss_rc vtss_vcap_sync_obj(vtss_state_t *vtss_state, vtss_vcap_obj_t *obj)
{
#if defined(VTSS_OPT_WARM_START)
    vtss_vcap_entry_t   *cur;
    vtss_vcap_data_t    *data;
    vtss_vcap_idx_t      idx;
    vtss_vcap_key_size_t key_size;
    u32                  ndx[VTSS_VCAP_KEY_SIZE_MAX];

    VTSS_I("VCAP %s", obj->name);

    /* Add/update entries */
    VTSS_MEMSET(ndx, 0, sizeof(ndx));
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        if (cur->copy == NULL) {
            VTSS_E("VCAP %s: No saved copy", obj->name);
            return VTSS_RC_ERROR;
        }
        data = &cur->data;
        key_size = data->key_size;
        if (obj->type == VTSS_VCAP_TYPE_IS0) {
#if defined(VTSS_FEATURE_IS0)
            data->u.is0.entry = (vtss_is0_entry_t *)cur->copy;
#endif /* VTSS_FEATURE_IS0 */
        } else if (obj->type == VTSS_VCAP_TYPE_IS1) {
#if defined(VTSS_FEATURE_IS1)
            data->u.is1.entry = (vtss_is1_entry_t *)cur->copy;
#endif /* VTSS_FEATURE_IS1 */
        } else if (obj->type == VTSS_VCAP_TYPE_IS2) {
#if defined(VTSS_FEATURE_IS2)
            data->u.is2.entry = (vtss_is2_entry_t *)cur->copy;
#endif /* VTSS_FEATURE_IS2 */
        } else if (obj->type == VTSS_VCAP_TYPE_ES0) {
#if defined(VTSS_FEATURE_ES0)
            data->u.es0.entry = (vtss_es0_entry_t *)cur->copy;
#endif /* VTSS_FEATURE_ES0 */
        }
        idx.key_size = key_size;
        vtss_vcap_pos_get(obj, &idx, ndx[key_size]);
        VTSS_RC(obj->entry_add(vtss_state, &idx, data, 0));
        ndx[key_size]++;
    }

    /* Delete trailing entries */
    for (key_size = VTSS_VCAP_KEY_SIZE_FULL; key_size <= VTSS_VCAP_KEY_SIZE_LAST; key_size++) {
        idx.key_size = key_size;
        while (1) {
            vtss_vcap_pos_get(obj, &idx, ndx[key_size]);
            if (idx.row >= obj->max_count || (key_size != VTSS_VCAP_KEY_SIZE_FULL && idx.col == 0))
                break;
            VTSS_RC(obj->entry_del(vtss_state, &idx));
            ndx[key_size]++;
        }
    }
#endif /* VTSS_OPT_WARM_START */

    return VTSS_RC_OK;
}

#if defined(VTSS_FEATURE_WARM_START)
vtss_rc vtss_vcap_restart_sync(struct vtss_state_s *vtss_state)
{
#if defined(VTSS_FEATURE_IS2)
    vtss_port_no_t        port_no;
    vtss_acl_policer_no_t policer_no;

    for (port_no = VTSS_PORT_NO_START; port_no < vtss_state->port_count; port_no++) {
        VTSS_RC(vtss_cil_vcap_acl_port_conf_set(vtss_state, port_no));
    }

    for (policer_no = 0U; policer_no < VTSS_ACL_POLICERS; policer_no++) {
        VTSS_RC(vtss_cil_vcap_acl_policer_set(vtss_state, policer_no));
    }
#endif // VTSS_FEATURE_IS2
#if defined(VTSS_FEATURE_IS0)
    VTSS_RC(vtss_vcap_sync_obj(vtss_state, &vtss_state->vcap.is0.obj));
#endif /* VTSS_FEATURE_IS0 */
#if defined(VTSS_FEATURE_IS1)
    VTSS_RC(vtss_vcap_sync_obj(vtss_state, &vtss_state->vcap.is1.obj));
#endif /* VTSS_FEATURE_IS1 */
#if defined(VTSS_FEATURE_IS2)
    VTSS_RC(vtss_vcap_sync_obj(vtss_state, &vtss_state->vcap.is2.obj));
#endif /* VTSS_FEATURE_IS2 */
#if defined(VTSS_FEATURE_ES0)
    VTSS_RC(vtss_vcap_sync_obj(vtss_state, &vtss_state->vcap.es0.obj));
#endif /* VTSS_FEATURE_ES0 */

    /* Commit range checkers */
    return vtss_cil_vcap_range_commit(vtss_state);
}
#endif /* VTSS_FEATURE_WARM_START */

/* - Instance create and initialization ---------------------------- */

void vtss_vcap_scale_init(struct vtss_state_s *vtss_state, vtss_scale_mem_t *mem)
{
    vtss_inst_scale_t *scale = &vtss_state->scale.status;

#if defined(VTSS_FEATURE_VCAP_SUPER)
    {
        // The pool is shared by CLM, IS2, IS2_B and LPM rules
        vtss_vcap_super_obj_t *vcap_super = &vtss_state->vcap.vcap_super;
        vtss_vcap_entry_t     *entry;
        u32                    i, cnt;

        cnt = (scale->vce_cnt + scale->ace_cnt + scale->ipmc_cnt + scale->route_cnt);
        cnt = MIN(cnt, VTSS_VCAP_SUPER_RULE_MAX);
        vcap_super->max_rule_count = cnt;
        vcap_super->table = vtss_scale_mem_get(mem, cnt, sizeof(vtss_vcap_entry_t));
        if (vcap_super->table != NULL) {
            // Add VCAP_SUPER entries to free list
            for (i = 0U; i < cnt; i++) {
                entry = &vcap_super->table[i];
                entry->next = vcap_super->free_list;
                vcap_super->free_list = entry;
            }
        }
    }
#endif /* VTSS_FEATURE_VCAP_SUPER */

#if defined(VTSS_FEATURE_IS1)
    {
        // IS1 is shared by VCL, QCL, VLAN translation and RCL rules
        vtss_is1_info_t   *is1 = &vtss_state->vcap.is1;
        vtss_vcap_obj_t   *obj = &is1->obj;
        vtss_vcap_entry_t *entry;
        u32                i, cnt = scale->vce_cnt;

        is1->table = vtss_scale_mem_get(mem, cnt, sizeof(vtss_vcap_entry_t));
#if defined(VTSS_OPT_WARM_START) || defined(VTSS_ARCH_OCELOT) || defined(VTSS_ARCH_LAN966X)
#if !VTSS_OPT_LIGHT
        is1->copy = vtss_scale_mem_get(mem, cnt, sizeof(vtss_is1_entry_t));
#endif
#endif
        obj->max_rule_count = cnt;
        if (is1->table != NULL) {
            // Add IS1 entries to free list
            for (i = 0U; i < cnt; i++) {
                entry = &is1->table[i];
                entry->next = obj->free_list;
                obj->free_list = entry;
#if defined(VTSS_OPT_WARM_START) || defined(VTSS_ARCH_OCELOT) || defined(VTSS_ARCH_LAN966X)
#if !VTSS_OPT_LIGHT
                entry->copy = &is1->copy[i];
#endif
#endif
            }
        }
    }
#endif /* VTSS_FEATURE_IS1 */

#if defined(VTSS_FEATURE_IS2) && VTSS_IS2_CNT > 0
    {
        // IS2 is shared by ACL, IPMC and internal rules
        vtss_is2_info_t   *is2 = &vtss_state->vcap.is2;
        vtss_vcap_obj_t   *obj = &is2->obj;
        vtss_vcap_entry_t *entry;
        u32 i, cnt = MIN(scale->ace_cnt + scale->ipmc_cnt + VTSS_IS2_RSV, VTSS_IS2_CNT);

        is2->table = vtss_scale_mem_get(mem, cnt, sizeof(vtss_vcap_entry_t));
#if defined(VTSS_OPT_WARM_START)
        is2->copy = vtss_scale_mem_get(mem, cnt, sizeof(vtss_is2_entry_t));
#endif /* VTSS_OPT_WARM_START */
        obj->max_rule_count = cnt;
        if (is2->table != NULL) {
            // Add IS2 entries to free list
            for (i = 0U; i < cnt; i++) {
                entry = &is2->table[i];
                entry->next = obj->free_list;
                obj->free_list = entry;
#if defined(VTSS_OPT_WARM_START)
                entry->copy = &is2->copy[i];
#endif /* VTSS_OPT_WARM_START */
            }
        }
    }
#endif /* VTSS_FEATURE_IS2 */

#if defined(VTSS_FEATURE_ES0)
    {
        vtss_es0_info_t   *es0 = &vtss_state->vcap.es0;
        vtss_vcap_obj_t   *obj = &es0->obj;
        vtss_vcap_entry_t *entry;
        u32                i, cnt = scale->tce_cnt;

        es0->table = vtss_scale_mem_get(mem, cnt, sizeof(vtss_vcap_entry_t));
#if defined(VTSS_OPT_WARM_START)
        es0->copy = vtss_scale_mem_get(mem, cnt, sizeof(vtss_es0_entry_t));
#endif /* VTSS_OPT_WARM_START */
        obj->max_rule_count = cnt;
        if (es0->table != NULL) {
            // Add ES0 entries to free list
            for (i = 0U; i < cnt; i++) {
                entry = &es0->table[i];
                entry->next = obj->free_list;
                obj->free_list = entry;
#if defined(VTSS_OPT_WARM_START)
                entry->copy = &es0->copy[i];
#endif /* VTSS_OPT_WARM_START */
            }
        }
    }
#endif /* VTSS_FEATURE_ES0 */

#if defined(VTSS_FEATURE_ES2)
    vtss_es2_info_t   *es2 = &vtss_state->vcap.es2;
    vtss_vcap_obj_t   *obj = &es2->obj;
    vtss_vcap_entry_t *entry;
    u32                i, cnt = scale->eace_cnt;

    es2->table = vtss_scale_mem_get(mem, cnt, sizeof(vtss_vcap_entry_t));
#if defined(VTSS_OPT_WARM_START)
    es2->copy = vtss_scale_mem_get(mem, cnt, sizeof(vtss_es0_entry_t));
#endif /* VTSS_OPT_WARM_START */
    obj->max_rule_count = cnt;
    if (es2->table != NULL) {
        // Add ES2 entries to free list
        for (i = 0U; i < cnt; i++) {
            entry = &es2->table[i];
            entry->next = obj->free_list;
            obj->free_list = entry;
#if defined(VTSS_OPT_WARM_START)
            entry->copy = &es2->copy[i];
#endif /* VTSS_OPT_WARM_START */
        }
    }
#endif /* VTSS_FEATURE_ES2 */
}

vtss_rc vtss_vcap_inst_create(struct vtss_state_s *vtss_state)
{
    vtss_vcap_state_t *state = &vtss_state->vcap;
    vtss_vcap_obj_t   *obj;

    if (vtss_state->create_pre) {
        // Preprocessing
#if defined(VTSS_FEATURE_VCAP_SUPER)
        vtss_vcap_super_obj_t *vcap_super = &vtss_state->vcap.vcap_super;

        vcap_super->block.max_count = VTSS_VCAP_SUPER_BLK_CNT;
        vcap_super->max_rule_count = VTSS_VCAP_SUPER_RULE_MAX;
#endif /* VTSS_FEATURE_VCAP_SUPER */
#if defined(VTSS_FEATURE_IS0)
        state->is0.obj.max_count = VTSS_IS0_CNT;
#endif
#if defined(VTSS_FEATURE_IS1)
        state->is1.obj.max_count = VTSS_IS1_CNT;
#endif
#if defined(VTSS_FEATURE_IS2)
        state->is2.obj.max_count = VTSS_IS2_CNT;
#endif
#if defined(VTSS_FEATURE_ES0)
        state->es0.obj.max_count = VTSS_ES0_CNT;
#endif
#if defined(VTSS_FEATURE_ES2)
        state->es2.obj.max_count = VTSS_ES2_CNT;
#endif
        state->range.max = VTSS_VCAP_RANGE_CHK_CNT;
        return VTSS_RC_OK;
    }

#if defined(VTSS_FEATURE_IS2)
    for (vtss_port_no_t port_no = VTSS_PORT_NO_START; port_no < VTSS_PORT_NO_END; port_no++) {
        vtss_state->vcap.acl_port_conf[port_no].action.learn = TRUE;
    }
#endif

#if defined(VTSS_FEATURE_VCAP_SUPER)
    {
        vtss_vcap_super_obj_t *vcap_super = &vtss_state->vcap.vcap_super;

        // VCAP_SUPER entries are added to the free list in vtss_vcap_scale_init()
        vcap_super->row_count = VTSS_VCAP_SUPER_ROW_CNT;
    }
#endif /* VTSS_FEATURE_VCAP_SUPER */

#if defined(VTSS_FEATURE_IS0)
    {
        vtss_is0_info_t   *is0 = &vtss_state->vcap.is0;
        vtss_vcap_entry_t *entry;
        u32                i;

        /* Add IS0 entries to free list */
        obj = &is0->obj;
        obj->type = VTSS_VCAP_TYPE_IS0;
        obj->name = "IS0";
        if (obj->max_rule_count == 0)
            obj->max_rule_count = obj->max_count;
        for (i = 0; i < obj->max_rule_count; i++) {
            entry = &is0->table[i];
            entry->next = obj->free_list;
            obj->free_list = entry;
#if defined(VTSS_OPT_WARM_START)
            entry->copy = &is0->copy[i];
#endif /* VTSS_OPT_WARM_START */
        }
    }
#endif /* VTSS_FEATURE_IS0 */

#if defined(VTSS_FEATURE_IS1)
    {
        vtss_is1_info_t *is1 = &vtss_state->vcap.is1;

        // IS1 entries are added to the free list in vtss_vcap_scale_init()
        obj = &is1->obj;
        obj->type = VTSS_VCAP_TYPE_IS1;
        obj->name = "IS1";
    }
#endif /* VTSS_FEATURE_IS1 */

    vtss_state->vcap.acl_user = VTSS_IS2_USER_ACL;
#if defined(VTSS_FEATURE_IS2)
    {
        vtss_is2_info_t *is2 = &vtss_state->vcap.is2;

        // IS2 entries are added to the free list in vtss_vcap_scale_init()
        obj = &is2->obj;
        obj->type = VTSS_VCAP_TYPE_IS2;
        obj->name = "IS2";
    }
#endif /* VTSS_FEATURE_IS2 */

#if defined(VTSS_FEATURE_IS2_B)
    obj = &vtss_state->vcap.is2_b.obj;
    obj->type = VTSS_VCAP_TYPE_IS2_B;
    obj->name = "IS2_B";
#endif /* VTSS_FEATURE_IS2_B */

#if defined(VTSS_FEATURE_ES0)
    // ES0 entries are added to the free list in vtss_vcap_scale_init()
    obj = &vtss_state->vcap.es0.obj;
    obj->type = VTSS_VCAP_TYPE_ES0;
    obj->name = "ES0";
#endif /* VTSS_FEATURE_ES0 */

#if defined(VTSS_FEATURE_ES2)
    // ES2 entries are added to the free list in vtss_vcap_scale_init()
    obj = &vtss_state->vcap.es2.obj;
    obj->type = VTSS_VCAP_TYPE_ES2;
    obj->name = "ES2";
#endif /* VTSS_FEATURE_ES2 */

#if defined(VTSS_FEATURE_CLM)
    vtss_state->vcap.clm_a.obj.type = VTSS_VCAP_TYPE_CLM_A;
    vtss_state->vcap.clm_a.obj.name = "CLM_A";
    vtss_state->vcap.clm_b.obj.type = VTSS_VCAP_TYPE_CLM_B;
    vtss_state->vcap.clm_b.obj.name = "CLM_B";
    vtss_state->vcap.clm_c.obj.type = VTSS_VCAP_TYPE_CLM_C;
    vtss_state->vcap.clm_c.obj.name = "CLM_C";
#endif /* VTSS_FEATURE_CLM */

#if defined(VTSS_FEATURE_LPM)
    vtss_state->vcap.lpm.obj.type = VTSS_VCAP_TYPE_LPM;
    vtss_state->vcap.lpm.obj.name = "LPM";
#endif /* VTSS_FEATURE_LPM */

    return VTSS_RC_OK;
}

/* - Debug print --------------------------------------------------- */

static void vtss_debug_range_checkers(vtss_vcap_range_chk_table_t   *table,
                                      const char                    *name,
                                      lmu_ss_t                      *ss,
                                      const vtss_debug_info_t *const info)
{
    u32                    i;
    vtss_vcap_range_chk_t *entry;

    vtss_debug_print_header(ss, name);
    pr("Index  Type  Count  Range\n");
    for (i = 0U; i < table->max; i++) {
        entry = &table->entry[i];
        pr("%-5u  %-4s  %-5u  %u-%u\n", i,
           entry->type == VTSS_VCAP_RANGE_TYPE_IDLE     ? "IDLE"
           : entry->type == VTSS_VCAP_RANGE_TYPE_SPORT  ? "S"
           : entry->type == VTSS_VCAP_RANGE_TYPE_DPORT  ? "D"
           : entry->type == VTSS_VCAP_RANGE_TYPE_SDPORT ? "SD"
           : entry->type == VTSS_VCAP_RANGE_TYPE_VID    ? "VID"
           : entry->type == VTSS_VCAP_RANGE_TYPE_DSCP   ? "DSCP"
                                                        : "?",
           entry->count, entry->min, entry->max);
    }
    pr("\n");
}

void vtss_vcap_debug_print_range_checkers(struct vtss_state_s           *vtss_state,
                                          lmu_ss_t                      *ss,
                                          const vtss_debug_info_t *const info)
{
    vtss_debug_range_checkers(&vtss_state->vcap.range, "Range Checkers", ss, info);
}

#if defined(VTSS_FEATURE_VCAP_SUPER)
const char *vtss_vcap_type_txt(vtss_vcap_type_t type)
{
    return (type == VTSS_VCAP_TYPE_NONE    ? "NONE"
            : type == VTSS_VCAP_TYPE_IS0   ? "IS0"
            : type == VTSS_VCAP_TYPE_IS1   ? "IS1"
            : type == VTSS_VCAP_TYPE_IS2   ? "IS2"
            : type == VTSS_VCAP_TYPE_IS2_B ? "IS2_B"
            : type == VTSS_VCAP_TYPE_ES0   ? "ES0"
            : type == VTSS_VCAP_TYPE_ES2   ? "ES2"
            : type == VTSS_VCAP_TYPE_CLM_A ? "CLM-A"
            : type == VTSS_VCAP_TYPE_CLM_B ? "CLM-B"
            : type == VTSS_VCAP_TYPE_CLM_C ? "CLM-C"
            : type == VTSS_VCAP_TYPE_LPM   ? "LPM"
                                           : "?");
}
#endif /* VTSS_FEATURE_VCAP_SUPER */

static void vtss_vcap_debug_print(lmu_ss_t                      *ss,
                                  const vtss_debug_info_t *const info,
                                  vtss_vcap_obj_t               *obj,
                                  size_t                         data_size,
                                  size_t                         obj_size)
{
    u32                  i, low, high;
    vtss_vcap_id_t       id;
    vtss_vcap_entry_t   *cur;
    BOOL                 header = TRUE, resources = FALSE;
    vtss_vcap_user_t     user;
    const char          *name;
    vtss_vcap_key_size_t key_size;
#if defined(VTSS_FEATURE_VCAP_SUPER)
    vtss_vcap_super_obj_t *vcap_super = obj->vcap_super;

    if (info->has_action) { /* Action parameter is present */
        resources = (info->action == 5U) ? TRUE : FALSE;
    }

    if (vcap_super != NULL) {
        vtss_debug_print_header(ss, "VCAP_SUPER");

        pr("obj_size       : %zu\n", sizeof(*vcap_super));
        pr("row_count      : %u\n", vcap_super->row_count);
        pr("max_rule_count : %u\n", vcap_super->max_rule_count);
        pr("rule_count     : %u\n", vcap_super->rule_count);
        pr("block.max_count: %u\n", vcap_super->block.max_count);
        pr("block.count    : %u\n", vcap_super->block.count);
        pr("\n");

        pr("Block  Type\n");
        for (i = 0U; i < vcap_super->block.max_count; i++) {
            pr("%-7u%s\n", i, vtss_vcap_type_txt(vcap_super->block_type[i]));
        }
        pr("\n");
    }
#endif /* VTSS_FEATURE_VCAP_SUPER */

    vtss_debug_print_header(ss, obj->name);

    pr("obj_size        : %zu\n", obj_size);
    pr("data_size       : %zu\n", data_size);
    pr("max_count       : %u\n", obj->max_count);
    pr("count           : %u\n", obj->count);
    pr("max_rule_count  : %u\n", obj->max_rule_count);
    pr("rule_count      : %u\n", obj->rule_count);
    pr("full_count      : %u\n", obj->key_count[VTSS_VCAP_KEY_SIZE_FULL]);
    pr("half_count      : %u\n", obj->key_count[VTSS_VCAP_KEY_SIZE_HALF]);
    pr("quarter_count   : %u\n", obj->key_count[VTSS_VCAP_KEY_SIZE_QUARTER]);
    pr("eighth_count    : %u\n", obj->key_count[VTSS_VCAP_KEY_SIZE_EIGHTH]);
    pr("twelfth_count   : %u\n", obj->key_count[VTSS_VCAP_KEY_SIZE_TWELFTH]);
    pr("sixteenth_count : %u\n", obj->key_count[VTSS_VCAP_KEY_SIZE_SIXTEENTH]);

    if (resources) { /* Only VCAP SUPER and CLM_C resources must be printed */
        return;
    }

    i = 0U;
    for (cur = obj->used_list; cur != NULL; cur = cur->next) {
        if (header) {
            pr("\nIndex  Key Size  User  Name           ID\n");
        }
        header = FALSE;
        id = cur->id;
        low = (u32)id;
        id >>= 32;
        high = (u32)id;
        user = cur->user;
        name = (user == VTSS_IS1_USER_VCL             ? "VCL"
                : user == VTSS_IS1_USER_VLAN          ? "VLAN"
                : user == VTSS_IS1_USER_QOS           ? "QoS"
                : user == VTSS_IS1_USER_ACL           ? "ACL"
                : user == VTSS_IS1_USER_SSM           ? "SSM"
                : user == VTSS_IS1_USER_RCL           ? "RCL"
                : user == VTSS_IS2_USER_SSM           ? "SSM"
                : user == VTSS_IS2_USER_ASM           ? "ASM"
                : user == VTSS_IS2_USER_ACL_PTP       ? "ACL_PTP"
                : user == VTSS_IS2_USER_ACL_SIP       ? "ACL_SIP"
                : user == VTSS_IS2_USER_ACL           ? "ACL"
                : user == VTSS_IS2_USER_IPACL         ? "I-PACL"
                : user == VTSS_IS2_USER_IVACL         ? "I-VACL"
                : user == VTSS_IS2_USER_IRACL         ? "I-RACL"
                : user == VTSS_IS2_USER_ERACL         ? "E-RACL"
                : user == VTSS_ES0_USER_TCL           ? "TCL"
                : user == VTSS_ES0_USER_VLAN          ? "VLAN"
                : user == VTSS_ES0_USER_TX_TAG        ? "TX_TAG"
                : user == VTSS_LPM_USER_ACL           ? "ACL"
                : user == VTSS_LPM_USER_L3            ? "L3_UC"
                : user == VTSS_LPM_USER_L3_MC         ? "L3_MC"
                : user == VTSS_ES2_USER_EVACL         ? "E-VACL"
                : user == VTSS_ES2_USER_EPACL         ? "E-PACL"
                : user == VTSS_ES2_USER_MS_EAPOL_VLAN ? "MS_EAPOL_VLAN"
                : user == VTSS_ES2_USER_MS_EAPOL_PORT ? "MS_EAPOL_PORT"
                : user == VTSS_ES2_USER_MS_DATA_VLAN  ? "MS_DATA_VLAN"
                : user == VTSS_ES2_USER_MS_DATA_PORT  ? "MS_DATA_PORT"
                                                      : "?");
        key_size = cur->data.key_size;
        pr("%-7u%-10s%-6d%-15s0x%08x:0x%08x (%u:%u)\n", i, vtss_vcap_key_size2txt(key_size), user,
           name, high, low, high, low);
        i++;
    }
    pr("\n");
}

#if defined(VTSS_FEATURE_IS1) || defined(VTSS_FEATURE_CLM)
void vtss_vcap_debug_print_is1(struct vtss_state_s           *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
#if defined(VTSS_FEATURE_IS1)
    vtss_vcap_debug_print(ss, info, &vtss_state->vcap.is1.obj, sizeof(vtss_is1_data_t),
                          sizeof(vtss_is1_info_t));
#endif /* VTSS_FEATURE_IS1 */
#if defined(VTSS_ARCH_FA)
    vtss_vcap_debug_print_clm_a(vtss_state, ss, info);
#endif
#if defined(VTSS_FEATURE_CLM)
    vtss_vcap_debug_print_clm_b(vtss_state, ss, info);
#endif /* VTSS_FEATURE_CLM */
}
#endif /* VTSS_FEATURE_IS1/CLM */

#if defined(VTSS_FEATURE_CLM)
void vtss_vcap_debug_print_clm_a(struct vtss_state_s           *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    vtss_vcap_debug_print(ss, info, &vtss_state->vcap.clm_a.obj, sizeof(vtss_is1_data_t),
                          sizeof(vtss_clm_info_t));
}

void vtss_vcap_debug_print_clm_b(struct vtss_state_s           *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    vtss_vcap_debug_print(ss, info, &vtss_state->vcap.clm_b.obj, sizeof(vtss_is1_data_t),
                          sizeof(vtss_clm_info_t));
}

void vtss_vcap_debug_print_clm_c(struct vtss_state_s           *vtss_state,
                                 lmu_ss_t                      *ss,
                                 const vtss_debug_info_t *const info)
{
    vtss_vcap_debug_print(ss, info, &vtss_state->vcap.clm_c.obj, sizeof(vtss_is1_data_t),
                          sizeof(vtss_clm_info_t));
}
#endif /* VTSS_FEATURE_CLM */

#if defined(VTSS_FEATURE_IS2)
void vtss_vcap_debug_print_is2(struct vtss_state_s           *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
    vtss_vcap_debug_print(ss, info, &vtss_state->vcap.is2.obj, sizeof(vtss_is2_data_t),
                          sizeof(vtss_is2_info_t));
}
#endif /* VTSS_FEATURE_IS2 */

#if defined(VTSS_FEATURE_ES0)
void vtss_vcap_debug_print_es0(struct vtss_state_s           *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
    vtss_vcap_debug_print(ss, info, &vtss_state->vcap.es0.obj, sizeof(vtss_es0_data_t),
                          sizeof(vtss_es0_info_t));
}
#endif /* VTSS_FEATURE_ES0 */

#if defined(VTSS_FEATURE_IS2)
static const char *vtss_acl_key_txt(vtss_acl_key_t key)
{
    return (key == VTSS_ACL_KEY_DEFAULT ? "DEF"
            : key == VTSS_ACL_KEY_EXT   ? "EXT"
            : key == VTSS_ACL_KEY_ETYPE ? "ETYPE"
                                        : "?");
}
#endif

void vtss_vcap_debug_print_acl(struct vtss_state_s           *vtss_state,
                               lmu_ss_t                      *ss,
                               const vtss_debug_info_t *const info)
{
#if defined(VTSS_FEATURE_IS2)
    vtss_port_no_t        port_no;
    BOOL                  header = TRUE;
    vtss_acl_port_conf_t *conf;
    vtss_acl_action_t    *act;
    vtss_acl_policer_no_t policer_no;
    vtss_acl_frame_key_t *k;
    lmu_fmt_buf_t         buf;
    u32                   cnt, a = info->action;
    const char           *txt;
#endif

    if (!vtss_debug_group_enabled(ss, info, VTSS_DEBUG_GROUP_ACL)) {
        return;
    }

#if defined(VTSS_FEATURE_IS2)
    if (info->has_action && a == 0U) {
        pr("ACL debug group actions:\n");
        pr("1: ACL port configuration\n");
        pr("2: ACL policers\n");
        pr("3: IS2 rules\n");
#if defined(VTSS_FEATURE_IS2_B)
        pr("4: IS2_B rules\n");
#endif
#if defined(VTSS_FEATURE_ES2)
        pr("5: ES2 rules\n");
#endif
        return;
    }

    cnt = (a < 2U ? vtss_state->port_count : 0U);
    for (port_no = VTSS_PORT_NO_START; port_no < cnt; port_no++) {
        if (!info->port_list[port_no]) {
            continue;
        }
        conf = &vtss_state->vcap.acl_port_conf[port_no];
        act = &conf->action;
        if (header) {
            header = FALSE;
            pr("Port  Policy  CPU  Once  Queue  Policer  Learn  IPV4/IPV6/ARP/ETYPE      ");
            vtss_debug_print_port_header(vtss_state, ss, "Mirror  PTP  Port  ", 0U, TRUE);
        }
        if (conf->policy_no == VTSS_ACL_POLICY_NO_NONE) {
            VTSS_FMT(buf, "None");
        } else {
            VTSS_FMT(buf, "%u", conf->policy_no);
        }
        pr("%-6u%-8s%-5u%-6u%-7u", port_no, &buf, act->cpu, act->cpu_once, act->cpu_queue);
        if (act->police) {
            VTSS_FMT(buf, "%u (ACL)", act->policer_no);
#if defined(VTSS_FEATURE_EVC_POLICERS)
        } else if (act->evc_police) {
            VTSS_FMT(buf, "%u (EVC)", act->evc_policer_id);
#endif /* VTSS_FEATURE_EVC_POLICERS */
        } else {
            VTSS_FMT(buf, "Disabled");
        }
        pr("%-9s%-7u", &buf, act->learn);
        k = &conf->key;
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
        txt = vtss_acl_key_txt(k->etype);
#else
        txt = "-";
#endif
        VTSS_FMT(buf, "%s/%s/%s/%s", vtss_acl_key_txt(k->ipv4), vtss_acl_key_txt(k->ipv6),
                 vtss_acl_key_txt(k->arp), txt);
        pr("%-25s", &buf);
        pr("%-8u%-5s%-6s", act->mirror,
           act->ptp_action == VTSS_ACL_PTP_ACTION_NONE       ? "None"
           : act->ptp_action == VTSS_ACL_PTP_ACTION_ONE_STEP ? "One"
           : act->ptp_action == VTSS_ACL_PTP_ACTION_TWO_STEP ? "Two"
                                                             : "?",
           act->port_action == VTSS_ACL_PORT_ACTION_NONE     ? "None"
           : act->port_action == VTSS_ACL_PORT_ACTION_FILTER ? "Filt"
           : act->port_action == VTSS_ACL_PORT_ACTION_REDIR  ? "Redir"
                                                             : "?");
        vtss_debug_print_port_members(vtss_state, ss, act->port_list, TRUE);
#if defined(VTSS_ARCH_FA)
        for (u8 i = 0U; i < 3U; i++) {
            k = &conf->lookup[i];
#if defined(VTSS_FEATURE_ACL_EXT_ETYPE)
            txt = vtss_acl_key_txt(k->etype);
#else
            txt = "-";
#endif
            VTSS_FMT(buf, "%s/%s/%s/%s", vtss_acl_key_txt(k->ipv4), vtss_acl_key_txt(k->ipv6),
                     vtss_acl_key_txt(k->arp), txt);
            pr("%48s%s\n", "", &buf);
        }
#endif
    }
    if (!header) {
        header = TRUE;
        pr("\n");
    }

    cnt = (a == 0U || a == 2U ? VTSS_ACL_POLICERS : 0U);
    for (policer_no = 0U; policer_no < cnt; policer_no++) {
        vtss_acl_policer_conf_t *pol_conf = &vtss_state->vcap.acl_policer_conf[policer_no];
        vtss_packet_rate_t       rate;

        if (header) {
            header = FALSE;
            pr("Policer  Rate        ");
#if defined(VTSS_ARCH_LUTON26)
            pr("Count  L26 Policer");
#endif /* VTSS_ARCH_LUTON26 */
            pr("\n");
        }

        if (pol_conf->bit_rate_enable) {
            rate = pol_conf->bit_rate;
            if (rate == VTSS_BITRATE_DISABLED) {
                VTSS_FMT(buf, "Disabled");
            } else if (rate < 100000U) {
                VTSS_FMT(buf, "%u kbps", rate);
            } else if (rate < 100000000U) {
                VTSS_FMT(buf, "%u Mbps", rate / 1000U);
            } else {
                VTSS_FMT(buf, "%u Gbps", rate / 1000000U);
            }
        } else {
            rate = pol_conf->rate;
            if (rate == VTSS_PACKET_RATE_DISABLED) {
                VTSS_FMT(buf, "Disabled");
            } else if (rate < 100000U) {
                VTSS_FMT(buf, "%u pps", rate);
            } else if (rate < 100000000U) {
                VTSS_FMT(buf, "%u kpps", rate / 1000U);
            } else {
                VTSS_FMT(buf, "%u Mpps", rate / 1000000U);
            }
        }
        pr("%-9u%-12s", policer_no, &buf);
#if defined(VTSS_ARCH_LUTON26)
        {
            vtss_policer_alloc_t *pol_alloc = &vtss_state->vcap.acl_policer_alloc[policer_no];
            pr("%-7u%u", pol_alloc->count, pol_alloc->policer);
        }
#endif /* VTSS_ARCH_LUTON26 */
        pr("\n");
    }
    if (!header) {
        pr("\n");
    }

#if defined(VTSS_ARCH_FA)
    if (a == 0U || a == 3U || a == 4U) {
        vtss_debug_range_checkers(&vtss_state->vcap.is2_range, "IS2 Range Checkers", ss, info);
    }
    if (a == 0U || a == 5U) {
        vtss_debug_range_checkers(&vtss_state->vcap.es2_range, "ES2 Range Checkers", ss, info);
    }
#endif
#endif // VTSS_FEATURE_IS2

#if defined(VTSS_FEATURE_VCAP)
    if (a == 0U) {
        vtss_vcap_debug_print_range_checkers(vtss_state, ss, info);
    }
#endif /* VTSS_FEATURE_VCAP */

#if defined(VTSS_ARCH_JAGUAR_2) || defined(VTSS_ARCH_FA)
    if (a == 0U || a == 3U) {
        u32             i, j;
        vtss_ip_addr_t *sip;

        vtss_debug_print_header(ss, "SIP Table");
        pr("IDX  Address\n");
        for (i = 0U; i < VTSS_ACL_SIP_CNT; i++) {
            sip = &vtss_state->vcap.acl_sip_table[i].sip;
            if (sip->type == VTSS_IP_TYPE_IPV4) {
                pr("0x%08x", sip->addr.ipv4);
            } else {
                for (j = 0U; j < 16U; j++) {
                    pr("%02x%s", sip->addr.ipv6.addr[j], (j & 1) && j != 15U ? ":" : "");
                }
            }
            pr("\n");
        }
        pr("\n");
    }
#endif /* VTSS_ARCH_JAGUAR_2 */

#if defined(VTSS_ARCH_LUTON26)
    vtss_vcap_debug_print_is1(vtss_state, ss, info);
#endif /* VTSS_ARCH_LUTON26 */

#if defined(VTSS_FEATURE_IS2)
    if (a == 0U || a == 3U) {
        vtss_vcap_debug_print_is2(vtss_state, ss, info);
    }
#endif /* VTSS_FEATURE_IS2 */

#if defined(VTSS_FEATURE_LPM)
    if (a == 0U) {
        vtss_vcap_debug_print(ss, info, &vtss_state->vcap.lpm.obj, sizeof(vtss_lpm_data_t),
                              sizeof(vtss_lpm_info_t));
    }
#endif /* VTSS_FEATURE_LPM */

#if defined(VTSS_FEATURE_IS2_B)
    if (a == 0U || a == 4U) {
        vtss_vcap_debug_print(ss, info, &vtss_state->vcap.is2_b.obj, sizeof(vtss_is2_data_t),
                              sizeof(vtss_is2_info_t));
    }
#endif /* VTSS_FEATURE_IS2_B */

#if defined(VTSS_FEATURE_ES2)
    if (a == 0U || a == 5U) {
        vtss_vcap_debug_print(ss, info, &vtss_state->vcap.es2.obj, sizeof(vtss_is2_data_t),
                              sizeof(vtss_is2_info_t));
    }
#endif /* VTSS_FEATURE_ES2 */
}
#endif /* VTSS_FEATURE_VCAP */
