// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef MSCC_ETHERNET_SWITCH_API_ATS
#define MSCC_ETHERNET_SWITCH_API_ATS

#include <microchip/ethernet/switch/api/types.h>
#include <microchip/ethernet/switch/api/port_list.h>
#include <microchip/ethernet/hdr_start.h> // ALL INCLUDE ABOVE THIS LINE

#define MESA_ATS_CNT 8 // Number of ATS streams, see MESA_CAP_ATS_CNT

// ATS per-stream configuration
// Only forwarded to and shaped on port_list. Empty: forwarded as normal, shaped on all ports.
typedef struct {
    mesa_bool_t      enable;    // Enable this ATS stream
    mesa_port_list_t port_list; // Egress ports bound to this ATS stream (must be Normal mode)
    uint64_t         cir;       // Committed Information Rate (bps)
    uint32_t         cbs;       // Committed Burst Size (bits)
    uint32_t         max_residence_time; // Max Residence Time (nano-sec)
    uint32_t         gap_val;            // Inter-frame adjustment bytes (preamble+IFG, 6-bit)
} mesa_ats_conf_t CAP(ATS);

// Get ATS stream configuration.
//
// inst [IN]     Target instance reference.
// ats_id [IN]   ATS stream ID.
// conf [OUT]    ATS stream configuration structure.
mesa_rc mesa_ats_stream_get(const mesa_inst_t      inst,
                            const mesa_ats_id_t    ats_id,
                            mesa_ats_conf_t *const conf) CAP(ATS);

// Set ATS stream configuration.
//
// inst [IN]     Target instance reference.
// ats_id [IN]   ATS stream ID.
// conf [IN]     ATS stream configuration structure.
mesa_rc mesa_ats_stream_set(const mesa_inst_t            inst,
                            const mesa_ats_id_t          ats_id,
                            const mesa_ats_conf_t *const conf) CAP(ATS);

// ATS port counters
typedef struct {
    uint64_t discarded_frames; // Frames discarded by ATS, counted on the ingress port
} mesa_ats_port_counters_t CAP(ATS);

// Get ATS port counters.
//
// inst [IN]       Target instance reference.
// port_no [IN]    Ingress port number.
// counters [OUT]  ATS port counters.
mesa_rc mesa_ats_port_counters_get(const mesa_inst_t               inst,
                                   const mesa_port_no_t            port_no,
                                   mesa_ats_port_counters_t *const counters) CAP(ATS);

// Clear ATS port counters. mesa_port_counters_clear() also clears them.
//
// inst [IN]     Target instance reference.
// port_no [IN]  Ingress port number.
mesa_rc mesa_ats_port_counters_clear(const mesa_inst_t inst, const mesa_port_no_t port_no) CAP(ATS);

#include <microchip/ethernet/hdr_end.h>
#endif // MSCC_ETHERNET_SWITCH_API_ATS
