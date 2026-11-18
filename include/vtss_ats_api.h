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

/** \brief ATS stream ID type */
typedef uint8_t vtss_ats_id_t;

/** \brief Number of ATS streams */
#define VTSS_ATS_CNT 8 // Number of ATS streams

/** \brief Special ATS ID value meaning "no ATS classification" */
#define VTSS_ATS_ID_NONE 0xFF

/** \brief ATS per-stream configuration */
typedef struct {
    BOOL enable;                          /**< Enable this ATS stream */
    BOOL port_list[VTSS_PORT_ARRAY_SIZE]; /**< Egress ports bound to this ATS stream.
                                  Bit N set binds port N to this stream, port must be in Normal
                                  mode. */
    uint64_t cir; /**< Committed Information Rate (bps): the "bandwidth" allocated to the steam */
    uint32_t
        cbs; /**< Committed Burst Size (bits): the maximum amount of data to hold in the bucket */
    uint32_t max_residence_time; /**< Max Residence Time (nano-sec): the maximum time between
                               ingress and egress of a frame */
    uint32_t gap_val; /**< Inter-frame adjustment bytes added to each frame's length for shaping
                           calculations. HW default is 20 (preamble + IFG). 6-bit field. */
} vtss_ats_conf_t;

/**
 * \brief Get ATS stream configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param ats_id [IN]   ATS stream ID.
 * \param conf [OUT]    ATS stream configuration structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_stream_get(const vtss_inst_t      inst,
                            const vtss_ats_id_t    ats_id,
                            vtss_ats_conf_t *const conf);

/**
 * \brief Set ATS stream configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param ats_id [IN]   ATS stream ID.
 * \param conf [IN]     ATS stream configuration structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_stream_set(const vtss_inst_t            inst,
                            const vtss_ats_id_t          ats_id,
                            const vtss_ats_conf_t *const conf);

/** \brief ATS port counters */
typedef struct {
    uint64_t discarded_frames; /**< Frames discarded by ATS, counted on the ingress port */
} vtss_ats_port_counters_t;

/**
 * \brief Get ATS port counters.
 *
 * \param inst [IN]       Target instance reference.
 * \param port_no [IN]    Ingress port number.
 * \param counters [OUT]  ATS port counters.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_port_counters_get(const vtss_inst_t               inst,
                                   const vtss_port_no_t            port_no,
                                   vtss_ats_port_counters_t *const counters);

/**
 * \brief Clear ATS port counters. vtss_port_counters_clear() also clears them.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Ingress port number.
 *
 * \return Return code.
 **/
vtss_rc vtss_ats_port_counters_clear(const vtss_inst_t inst, const vtss_port_no_t port_no);

#endif /* VTSS_FEATURE_ATS */

#ifdef __cplusplus
}
#endif
#endif /* _VTSS_ATS_API_H_ */
