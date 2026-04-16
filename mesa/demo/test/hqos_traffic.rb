#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")
cap_check_exit("HQOS")

#---------- Configuration -----------------------------------------------------

# VLANs used in this test
$port_list = $ts.dut.port_list
$vid_members = [0, 1, 2, 3]
$vid = 100
$unknown_vid = 200
$priority_vid = 300

# One port is ingress
# One port in normal mode that is part of the VLAN
# One port is in hierarchical mode but without any HQOS entry - hqos_id is unknown
# One port is in hierarchical mode with HQOS entry
$ingress_idx = 0
$normal_idx = 1
$priority_idx = 1
$hier_unknown_idx = 2
$hier_idx = 3

$ingress_port = $ts.dut.p[$ingress_idx]
$normal_port = $ts.dut.p[$normal_idx]
$priority_port = $ts.dut.p[$priority_idx]
$hier_unknown_port = $ts.dut.p[$hier_unknown_idx]
$hier_port = $ts.dut.p[$hier_idx]

$norma1_vport = {}
$norma1_se = {}

MESA_HQOS_ID_NONE = 0xffff
VCE_ID_LAST = 0
HQOS_PORT_MAX_CNT = cap_get("HQOS_PORT_MAX")

test "conf" do
    $ts.dut.run("mesa-cmd port flow control #{$ingress_port + 1} disable")
    sleep(5)
    dut_port_state_up([$ingress_port])

    t_i("Set VLAN port configuration")
    t_i("Enable ingress tag pcp mapping")
    $port_list.each_with_index do |port, idx|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", port)
        conf["port_type"] = "MESA_VLAN_PORT_TYPE_C"
        conf["pvid"] = 1000
        conf["untagged_vid"] = 0
        conf["frame_type"] = "MESA_VLAN_FRAME_ALL"
        $ts.dut.call("mesa_vlan_port_conf_set", port, conf)

        conf = $ts.dut.call("mesa_qos_port_conf_get", port)
        conf["tag"]["class_enable"] = true
        conf["default_prio"] = 0
        conf["default_dpl"] = 0
        $ts.dut.call("mesa_qos_port_conf_set", port, conf)
    end

    $vid = 1
    hqos_id = 0
    vlan = $ts.dut.call("mesa_vlan_vid_conf_get", $vid);
    HQOS_PORT_MAX_CNT.times do
        $ts.dut.call("mesa_vlan_port_members_set", $vid, port_idx_list_str($vid_members))
        vlan["fid"] = $vid
        vlan["hqos_id"] = hqos_id
        $ts.dut.call("mesa_vlan_vid_conf_set", $vid, vlan);
        $vid += 1
        hqos_id += 1
    end

    t_i("Set to Hierarchical mode")
    conf = $ts.dut.call("mesa_hqos_port_conf_get", $hier_port)
    conf["sch_mode"] = "MESA_HQOS_SCH_MODE_HIERARCHICAL"
    $ts.dut.call("mesa_hqos_port_conf_set", $hier_port, conf)

    # Create HQOS entries with rates that scale dynamically based on HQOS_PORT_MAX_CNT
    # Total min_rate across all entries adds up to ~1,000,000 (1 Gbps)
    # Rate weights preserve a slow-to-fast ratio across 10 tiers
    tier_rate_weights = [1, 2, 4, 10, 16, 28, 100, 140, 200, 300]
    target_total = 1_000_000

    # Calculate group sizes: divide entries among 10 tiers
    base_size = HQOS_PORT_MAX_CNT / 10
    remainder = HQOS_PORT_MAX_CNT % 10
    group_sizes = Array.new(10) { |i| i < remainder ? base_size + 1 : base_size }

    # Calculate scaling factor to hit target_total
    weighted_sum = group_sizes.each_with_index.sum { |size, i| size * tier_rate_weights[i] }
    scale = target_total.to_f / weighted_sum

    # Calculate actual rates for each tier
    rates = tier_rate_weights.map { |w| (w * scale).round }

    # Build cumulative boundaries for tier lookup
    boundaries = group_sizes.each_with_object([]) { |size, arr| arr << (arr.last || 0) + size }

    hqos_id = 0
    conf = $ts.dut.call("mesa_hqos_get", $hier_port, hqos_id)
    total = 0

    HQOS_PORT_MAX_CNT.times do
        tier = boundaries.index { |b| hqos_id < b }
        rate = rates[tier]

        conf["min_rate"] = rate
        total += rate

        $ts.dut.call("mesa_hqos_add", $hier_port, hqos_id, conf)
        hqos_id += 1
    end

    status = []
    hqos_id = 0
    HQOS_PORT_MAX_CNT.times do
        status[hqos_id] = $ts.dut.call("mesa_hqos_status_get", $hier_port, hqos_id)
        hqos_id += 1
    end

    hqos_id = 0
    HQOS_PORT_MAX_CNT.times do
        t_i("HQOS-ID #{hqos_id}  ACT-RATE #{status[hqos_id]["min_rate"]}")
        hqos_id += 1
    end

    sleep (2)
    t_i("----- Rate Total #{total}")
end