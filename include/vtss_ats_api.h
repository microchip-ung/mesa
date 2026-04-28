// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

/**
 * \file
 * \brief ATS API
 * \details This header file describes 802.1Qcr Asynchronous Traffic Shaping (ATS) API features
 */

#ifndef _VTSS_ATS_API_H_
#define _VTSS_ATS_API_H_

#include <vtss/api/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(VTSS_FEATURE_ATS)

/* - Asynchronous Traffic Shaping ------------------------------------ */

/** \brief ATS scheduler ID type */
typedef uint8_t vtss_ats_id_t;

/** \brief Number of ATS schedulers */
#define VTSS_ATS_CNT 8 // Number of ATS schedulers per port

/** \brief Special ATS ID value meaning "no ATS classification" */
#define VTSS_ATS_ID_NONE 0xFF

/** \brief ATS per-scheduler configuration */
typedef struct {
    BOOL           enable;  /**< Enable this ATS stream */
    vtss_port_no_t port_no; /**< Egress port bound to this ATS stream. Must be in Normal mode. */
    uint64_t cir; /**< Committed Information Rate (bps): the "bandwidth" allocated to the steam */
    uint32_t
        cbs; /**< Committed Burst Size (bits): the maximum amount of data to hold in the bucket */
    uint32_t max_residence_time; /**< Max Residence Time (nano-sec): the maximum time between
                               ingress and egress of a frame */
    uint32_t gap_val; /**< Inter-frame adjustment bytes added to each frame's length for shaping
                           calculations. HW default is 20 (preamble + IFG). 6-bit field. */
} vtss_ats_conf_t;

/**
 * \brief Get ATS scheduler configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param ats_id [IN]   ATS scheduler ID.
 * \param conf [OUT]    ATS scheduler configuration structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_stream_get(const vtss_inst_t      inst,
                            const vtss_ats_id_t    ats_id,
                            vtss_ats_conf_t *const conf);

/**
 * \brief Set ATS scheduler configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param ats_id [IN]   ATS scheduler ID.
 * \param conf [IN]     ATS scheduler configuration structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_stream_add(const vtss_inst_t            inst,
                            const vtss_ats_id_t          ats_id,
                            const vtss_ats_conf_t *const conf);

/**
 * \brief Delete ATS scheduler configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param ats_id [IN]   ATS scheduler ID.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_stream_del(const vtss_inst_t inst, const vtss_ats_id_t ats_id);

#endif /* VTSS_FEATURE_ATS */

#ifdef __cplusplus
}
#endif
#endif /* _VTSS_ATS_API_H_ */
