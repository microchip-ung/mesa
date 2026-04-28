// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef MSCC_ETHERNET_SWITCH_API_ATS
#define MSCC_ETHERNET_SWITCH_API_ATS

#include <microchip/ethernet/switch/api/types.h>
#include <microchip/ethernet/hdr_start.h> // ALL INCLUDE ABOVE THIS LINE

#define MESA_ATS_CNT 8 // Number of ATS schedulers per port

// ATS per-scheduler configuration
typedef struct {
    mesa_bool_t    enable;             // Enable this ATS scheduler
    mesa_port_no_t port_no;            // Egress port bound to this ATS stream (must be Normal mode)
    uint64_t       cir;                // Committed Information Rate (bps)
    uint32_t       cbs;                // Committed Burst Size (bits)
    uint32_t       max_residence_time; // Max Residence Time (nano-sec)
    uint32_t       gap_val;            // Inter-frame adjustment bytes (preamble+IFG, 6-bit)
} mesa_ats_conf_t CAP(ATS);

// Get ATS scheduler configuration.
//
// inst [IN]     Target instance reference.
// ats_id [IN]   ATS scheduler ID.
// conf [OUT]    ATS scheduler configuration structure.
mesa_rc mesa_ats_stream_get(const mesa_inst_t      inst,
                            const mesa_ats_id_t    ats_id,
                            mesa_ats_conf_t *const conf) CAP(ATS);

// Set ATS scheduler configuration.
//
// inst [IN]     Target instance reference.
// ats_id [IN]   ATS scheduler ID.
// conf [IN]     ATS scheduler configuration structure.
mesa_rc mesa_ats_stream_add(const mesa_inst_t            inst,
                            const mesa_ats_id_t          ats_id,
                            const mesa_ats_conf_t *const conf) CAP(ATS);

// Delete ATS scheduler configuration.
//
// inst [IN]     Target instance reference.
// ats_id [IN]   ATS scheduler ID.
mesa_rc mesa_ats_stream_del(const mesa_inst_t inst, const mesa_ats_id_t ats_id) CAP(ATS);

#include <microchip/ethernet/hdr_end.h>
#endif // MSCC_ETHERNET_SWITCH_API_ATS
