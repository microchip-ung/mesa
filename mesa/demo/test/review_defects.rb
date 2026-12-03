#!/usr/bin/env ruby

# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

# Tests for fixed review defects, one test per defect ID (<group>-<subgroup>-<n>).
# One test runs per invocation, so the DUT is freshly initialized and tests don't clean up.
# Select the test with ET_DEFECT, or else with 'sel: true' on one table entry:
#   ET_DEFECT=l2-mac-1 ./do mc review_defects.rb
#   dr "ET_DEFECT=l2-mac-1 ./review_defects.rb | libeasy/xml2console.rb"
# Not part of any suite, so the nightly test doesn't run it.

require_relative 'libeasy/et'

#---------- Test table --------------------------------------------------------
# id:   defect ID, also the test name in the report
# fn:   test function
# txt:  what the test checks
# fam:  chip families where the defect is visible, i.e. where to verify the fix (optional).
#       On other families the test still runs, but with a warning that it can't show the defect.
# cap:  capabilities that must all be non-zero, else the test is skipped (optional)
# sel:  true to select the test when ET_DEFECT is not set (optional)

test_table = [
    {
        id:   "l2-mac-1",
        fn:   :l2_mac_1,
        fam:  ["LAN966X", "OCELOT", "CARACAL"],
        txt:  "IPMC entry with copy_to_cpu keeps CPU copy after aggregation change",
    },
    {
        id:   "l2-mac-3",
        fn:   :l2_mac_3,
        fam:  ["LAN966X", "OCELOT", "CARACAL"],
        txt:  "Locked IPMC entry re-added as dynamic doesn't come back on aggregation change",
    },
    {
        id:   "l2-stp-1",
        fn:   :l2_stp_1,
        fam:  ["SPARX5", "LAN969X", "JAGUAR2", "SERVALT"],
        txt:  "Unauthorized port doesn't learn in a VLAN mapped to MSTI 1",
    },
    {
        id:   "l2-mac-4",
        fn:   :l2_mac_4,
        fam:  ["LAN966X", "LAN969X"],
        cap:  ["L2_MAC_INDEX_TABLE"],
        txt:  "Index table entries in two VLANs don't overwrite each other",
    },
    {
        id:   "l2-aggr-1",
        fn:   :l2_aggr_1,
        fam:  ["LAN966X", "OCELOT", "CARACAL"],
        txt:  "Aggregation on UDP ports spreads IPv6 frames over the LAG members",
    },
    {
        id:   "l2-sflow-1",
        fn:   :l2_sflow_1,
        fam:  ["LAN966X", "OCELOT", "CARACAL"],
        txt:  "sFlow sampling rate 0 stays 0 after conversion and read back",
    },
    {
        id:   "l2-flow-1",
        fn:   :l2_flow_1,
        fam:  ["SPARX5", "LAN969X", "JAGUAR2", "SERVALT"],
        cap:  ["L2_XDLB"],
        txt:  "Policers keep their configuration when a full policer table is compacted",
    },
    {
        id:   "l2-flow-2",
        fn:   :l2_flow_2,
        fam:  ["SPARX5", "LAN969X", "JAGUAR2", "SERVALT", "LAN966X", "OCELOT"],
        cap:  ["L2_XFLOW"],
        txt:  "The last egress flow ID returned by mesa_eflow_alloc can be used and freed",
    },
    {
        id:   "l2-pol-1",
        fn:   :l2_pol_1,
        fam:  ["SPARX5", "LAN969X"],
        cap:  ["L2_XDLB", "L2_XFLOW", "QOS_COSID_CLASSIFICATION"],
        txt:  "COS 0 of an envelope policer still shares its CIR after a lower policer ID is freed",
    },
    {
        id:   "l2-pol-3",
        fn:   :l2_pol_3,
        fam:  ["SPARX5", "LAN969X"],
        cap:  ["L2_XDLB", "L2_XFLOW", "QOS_COSID_CLASSIFICATION"],
        txt:  "COS 0 of an envelope policer shares its CIR when it is configured before the highest COSID",
    },
    {
        id:   "l2-tcl-1",
        fn:   :l2_tcl_1,
        fam:  ["SPARX5", "LAN969X"],
        txt:  "TCE PCP/DEI selection is kept when the port VLAN type changes",
    },
    {
        id:   "l2-tcl-2",
        fn:   :l2_tcl_2,
        fam:  ["SPARX5", "LAN969X", "JAGUAR2", "SERVALT", "OCELOT"],
        cap:  ["VOP", "L2_XFLOW"],
        txt:  "Setting the egress flow before or after its TCE gives the same OAM handling",
    },
    {
        id:   "l3-rleg-1",
        fn:   :l3_rleg_1,
        fam:  ["SPARX5", "LAN969X"],
        cap:  ["L3"],
        txt:  "Router leg counters for routed IPv4 and IPv6 multicast are 0 after a counter reset",
    },
    {
        id:   "l3-rleg-2",
        fn:   :l3_rleg_2,
        fam:  ["SPARX5", "LAN969X", "JAGUAR2", "SERVALT"],
        cap:  ["L3"],
        txt:  "A new router leg starts with zero counters, also when it reuses the ID of a deleted one",
    },
    {
        id:   "l3-rleg-3",
        fn:   :l3_rleg_3,
        fam:  ["SPARX5", "LAN969X", "JAGUAR2", "SERVALT"],
        cap:  ["L3"],
        txt:  "Enabling and disabling multicast routing adds and removes the existing multicast routes",
    },
    {
        id:   "l3-uc-2",
        fn:   :l3_uc_2,
        fam:  ["SPARX5", "LAN969X"],
        cap:  ["L3", "L3_ARP_CNT"],
        txt:  "Routed frames to an unresolved next-hop are redirected to the configured L3 CPU queues",
    },
    {
        id:   "l3-mc-1",
        fn:   :l3_mc_1,
        fam:  ["LAN969X", "JAGUAR2", "SERVALT"],
        cap:  ["L3", "L3_ARP_CNT"],
        txt:  "A multicast route add failing for a full L3MC table doesn't affect other routes",
    },
    {
        id:   "acl-ace-1",
        fn:   :acl_ace_1,
        fam:  ["CARACAL"],
        txt:  "IPv4/IPv6 ACEs with any protocol also match TCP/UDP frames",
    },
    {
        id:   "acl-ace-2",
        fn:   :acl_ace_2,
        fam:  ["JAGUAR2"],
        txt:  "ACE redirect to a port on chip port 41 or above follows the port's link state",
    },
    {
        id:   "acl-ace-6",
        fn:   :acl_ace_6,
        fam:  ["SPARX5", "LAN969X", "LAN932X"],
        cap:  ["ACL_KEY_LOOKUP"],
        txt:  "ACE redirect in IS2 lookup 2 follows the port's link state",
    },
    {
        id:   "acl-ace-11",
        fn:   :acl_ace_11,
        fam:  ["CARACAL"],
        txt:  "Removing the SIP/SMAC binding from an ACE removes the binding",
    },
    {
        id:   "acl-ace-12",
        fn:   :acl_ace_12,
        fam:  ["LAN966X"],
        txt:  "IPv4 PTP ACE matching the PTP domain only matches that domain",
    },
    {
        id:   "acl-hace-1",
        fn:   :acl_hace_1,
        fam:  ["SPARX5", "LAN969X", "LAN932X"],
        cap:  ["ACL_HACL"],
        txt:  "Deleting an I-PACL HACE with SIP/SMAC binding removes the binding",
    },
    {
        id:   "acl-hace-2",
        fn:   :acl_hace_2,
        fam:  ["SPARX5", "LAN969X", "LAN932X"],
        cap:  ["ACL_HACL"],
        txt:  "E-PACL and extended EType ACE for OAM match the MEG level",
    },
    {
        id:   "acl-port-2",
        fn:   :acl_port_2,
        fam:  ["JAGUAR2", "SERVALT", "SPARX5", "LAN969X", "LAN932X"],
        txt:  "ACL policer with rate 0 discards a burst",
    },
    {
        id:   "acl-ace-14",
        fn:   :acl_ace_14,
        fam:  ["LAN932X"],
        txt:  "Extended IPv4 PTP ACE matching the PTP domain only matches that domain",
    },
]

#---------- Tests, one self-contained function per defect ---------------------

def l2_mac_1
    p = $ts.dut.port_list
    vid_mac = { vid: 1, mac: { addr: [0x01, 0x00, 0x5e, 0x01, 0x02, 0x03] } }

    t_i("Add entry to port index 1 with CPU copy")
    $ts.dut.call("mesa_mac_table_add", { vid_mac: vid_mac, destination: "#{p[1]}",
        copy_to_cpu: true, copy_to_cpu_smac: false, locked: true,
        index_table: false, aged: false, cpu_queue: 0 })

    t_i("Aggregation change must keep the CPU copy")
    $ts.dut.call("mesa_aggr_port_members_set", 1, "#{p[2]}")
    r = $ts.dut.call("mesa_mac_table_get", vid_mac)
    check_val_str("copy_to_cpu", r["copy_to_cpu"], true)
end

def l2_mac_3
    p = $ts.dut.port_list
    vid_mac = { vid: 1, mac: { addr: [0x01, 0x00, 0x5e, 0x01, 0x02, 0x03] } }
    e = { vid_mac: vid_mac, copy_to_cpu: false, copy_to_cpu_smac: false,
          index_table: false, aged: false, cpu_queue: 0 }

    t_i("Add as locked to port index 1,2, then re-add as dynamic to port index 3")
    $ts.dut.call("mesa_mac_table_add", e.merge(locked: true, destination: "#{p[1]},#{p[2]}"))
    $ts.dut.call("mesa_mac_table_add", e.merge(locked: false, destination: "#{p[3]}"))

    t_i("An aggregation change must not re-install the old locked entry")
    $ts.dut.call("mesa_aggr_port_members_set", 1, "#{p[0]}")
    run_ef_tx_rx_cmd($ts, 0, [3], "eth dmac 01:00:5e:01:02:03 ipv4 dip 225.1.2.3 udp")
end

def l2_stp_1
    p = $ts.dut.port_list
    vid = 10

    t_i("Map VID #{vid} to MSTI 1, port index 0,1 forwarding, port index 0 unauthorized")
    $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[0]},#{p[1]}")
    [0, 1].each do |i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
    end
    $ts.dut.call("mesa_mstp_vlan_msti_set", vid, 1)
    [0, 1].each { |i| $ts.dut.call("mesa_mstp_port_msti_state_set", p[i], 1, "MESA_STP_STATE_FORWARDING") }
    $ts.dut.call("mesa_auth_port_state_set", p[0], "MESA_AUTH_STATE_NONE")

    t_i("Send from port index 1 (authorized) and port index 0 (unauthorized)")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[1]} eth smac 00:00:00:00:00:0b")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[0]} eth smac 00:00:00:00:00:0a")

    e = $ts.dut.try_ignore("mesa_mac_table_get", { vid: vid, mac: { addr: [0, 0, 0, 0, 0, 0x0b] } })
    check_val_str("SMAC learned on authorized port", !e.nil?, true)
    e = $ts.dut.try_ignore("mesa_mac_table_get", { vid: vid, mac: { addr: [0, 0, 0, 0, 0, 0x0a] } })
    check_val_str("SMAC learned on unauthorized port", !e.nil?, false)
end

def l2_mac_4
    p = $ts.dut.port_list
    e = { copy_to_cpu: false, copy_to_cpu_smac: false, locked: true,
          index_table: true, aged: false, cpu_queue: 0 }

    t_i("VID 10 index 4 to port index 1, then VID 20 index 0 to port index 2")
    p.each do |port|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", port)
        conf["port_type"] = "MESA_VLAN_PORT_TYPE_C"
        $ts.dut.call("mesa_vlan_port_conf_set", port, conf)
    end
    [10, 20].each { |vid| $ts.dut.call("mesa_vlan_port_members_set", vid, p.join(",")) }
    $ts.dut.call("mesa_mac_table_add", e.merge(destination: "#{p[1]}",
        vid_mac: { vid: 10, mac: { addr: [2, 4, 6, 0, 0, 4] } }))
    $ts.dut.call("mesa_mac_table_add", e.merge(destination: "#{p[2]}",
        vid_mac: { vid: 20, mac: { addr: [2, 4, 6, 0, 0, 0] } }))

    t_i("Each entry must forward to its own port")
    run_ef_tx_rx_cmd($ts, 0, [1], "eth dmac 02:04:06:00:00:04 ctag vid 10 data pattern cnt 46")
    run_ef_tx_rx_cmd($ts, 0, [2], "eth dmac 02:04:06:00:00:00 ctag vid 20 data pattern cnt 46")
end

def l2_aggr_1
    p = $ts.dut.port_list

    t_i("Aggregate port index 2,3 and use only UDP/TCP ports for the aggregation code")
    $ts.dut.call("mesa_aggr_port_members_set", 1, "#{p[2]},#{p[3]}")
    conf = $ts.dut.call("mesa_aggr_mode_get")
    conf["smac_enable"] = false
    conf["sport_dport_enable"] = true
    $ts.dut.call("mesa_aggr_mode_set", conf)

    t_i("Two IPv6 frames with different UDP source ports must use different LAG members")
    pattern = "x_packets"
    base = ethtool_stat($ts, nil, [], pattern)
    [16, 17].each { |sport| $ts.pc.run("sudo ef tx #{$ts.pc.p[0]} eth ipv6 udp sport #{sport}") }
    base, diff = ethtool_stat($ts, base, [], pattern)
    exp = {}
    $ts.pc.p.each_with_index do |name, i|
        exp["#{name}-rx"] = [0, 2, 1, 1][i]
        exp["#{name}-tx"] = (i == 0 ? 2 : 0)
    end
    eval_stats(diff, $ts.pc.p, exp)
end

def l2_sflow_1
    p = $ts.dut.port_list

    t_i("Converting sampling rate 0 must give 0")
    rate = $ts.dut.call("mesa_sflow_sampling_rate_convert", false, 0)
    check_val_str("converted rate", rate, 0)

    t_i("Port index 0 with Rx sampling and rate 0 must read back rate 0")
    $ts.dut.call("mesa_sflow_port_conf_set", p[0], { type: "MESA_SFLOW_TYPE_RX", sampling_rate: 0 })
    conf = $ts.dut.call("mesa_sflow_port_conf_get", p[0])
    check_val_str("read back rate", conf["sampling_rate"], 0)
end

def l2_flow_1
    t_i("Allocate single-class policers until the table is full, with a CIR per policer")
    t0 = Time.now
    pol = []
    conf = nil
    while (id = $ts.dut.try_ignore("mesa_dlb_policer_alloc", 1)) != nil
        conf = $ts.dut.call("mesa_dlb_policer_conf_get", id, 0) if conf.nil?
        conf["enable"] = true
        conf["cir"] = 1000 * (pol.size + 1)
        $ts.dut.call("mesa_dlb_policer_conf_set", id, 0, conf)
        pol << { id: id, cir: conf["cir"] }
    end
    t_i("#{pol.size} policers allocated in #{(Time.now - t0).round} s")

    t_i("Free the first policer of 8 rows, then allocate an 8-class policer")
    [0, 8, 16, 24, 32, 40, 48, 56].each { |i| $ts.dut.call("mesa_dlb_policer_free", pol[i][:id]) }
    pol = pol.each_with_index.reject { |_, i| i < 64 && (i % 8) == 0 }.map(&:first)
    $ts.dut.call("mesa_dlb_policer_alloc", 8)

    t_i("All other policers must keep their CIR")
    err = pol.select { |p| $ts.dut.call("mesa_dlb_policer_conf_get", p[:id], 0)["cir"] != p[:cir] }
    check_val_str("policers with changed CIR", err.size, 0)
    t_i("Test done in #{(Time.now - t0).round} s")
end

def l2_flow_2
    t_i("Allocate egress flows until the table is full")
    t0 = Time.now
    last = nil
    cnt = 0
    while (id = $ts.dut.try_ignore("mesa_eflow_alloc")) != nil
        last = id
        cnt += 1
    end
    t_i("#{cnt} egress flows allocated in #{(Time.now - t0).round} s, last ID #{last}")

    t_i("The last ID must be usable and freeable")
    $ts.dut.call("mesa_eflow_conf_get", last)
    $ts.dut.call("mesa_eflow_free", last)
end

def l2_pol_1
    p = $ts.dut.port_list
    cir0 = 100_000 # kbps, CIR of COS 0, shared to the EIR of COS 1
    eir1 = 50_000  # kbps, EIR of COS 1

    t_i("Forward from port index 0 to 1 only, frames from port index 0 get COSID 1 and are yellow (DP 1)")
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{p[0]},#{p[1]}")
    conf = $ts.dut.call("mesa_qos_port_conf_get", p[0])
    conf["cosid"] = 1
    conf["default_prio"] = 1
    conf["default_dpl"] = 1
    $ts.dut.call("mesa_qos_port_conf_set", p[0], conf)

    t_i("Allocate a 1-class policer (ID 0) and a 2-class policer (ID 1), map port index 0 to ID 1")
    pol0 = $ts.dut.call("mesa_dlb_policer_alloc", 1)
    pol = $ts.dut.call("mesa_dlb_policer_alloc", 2)
    iflow = $ts.dut.call("mesa_iflow_alloc")
    conf = $ts.dut.call("mesa_iflow_conf_get", iflow)
    conf["dlb_enable"] = true
    conf["dlb_id"] = pol
    $ts.dut.call("mesa_iflow_conf_set", iflow, conf)
    vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
    vce["id"] = 1
    vce["key"]["port_list"] = "#{p[0]}"
    vce["action"]["flow_id"] = iflow
    $ts.dut.call("mesa_vce_add", 0, vce)

    t_i("COS 1 inherits EIR, COS 0 shares its unused CIR to the EIR of COS 1 (highest COSID first)")
    c1 = $ts.dut.call("mesa_dlb_policer_conf_get", pol, 1)
    { enable: true, type: "MESA_POLICER_TYPE_MEF", line_rate: true, cm: true,
      cir: 0, cbs: 0, eir: eir1, ebs: 2048, inherit_eir: cir0 }.each { |k, v| c1[k.to_s] = v }
    c0 = $ts.dut.call("mesa_dlb_policer_conf_get", pol, 0)
    { enable: true, type: "MESA_POLICER_TYPE_MEF", line_rate: true, cm: true,
      cir: cir0, cbs: 2048, share_cir: true }.each { |k, v| c0[k.to_s] = v }
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 1, c1)
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 0, c0)
    t_i("Yellow COS 1 frames must pass at EIR + the inherited CIR of COS 0")
    check_rate(ig: [0], eg: 1, size: 1000, sec: 1, erate: [(eir1 + cir0) * 1000], etolerance: [3],
               with_pre_tx: true)

    t_i("Free policer ID 0 and set the same configuration on policer ID 1 again, the rate must not change")
    $ts.dut.call("mesa_dlb_policer_free", pol0)
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 1, c1)
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 0, c0)
    check_rate(ig: [0], eg: 1, size: 1000, sec: 1, erate: [(eir1 + cir0) * 1000], etolerance: [3],
               with_pre_tx: true)
end

def l2_pol_3
    p = $ts.dut.port_list
    cir0 = 100_000 # kbps, CIR of COS 0, shared to the EIR of COS 1
    eir1 = 50_000  # kbps, EIR of COS 1

    t_i("Forward from port index 0 to 1 only, frames from port index 0 get COSID 1 and are yellow (DP 1)")
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{p[0]},#{p[1]}")
    conf = $ts.dut.call("mesa_qos_port_conf_get", p[0])
    conf["cosid"] = 1
    conf["default_prio"] = 1
    conf["default_dpl"] = 1
    $ts.dut.call("mesa_qos_port_conf_set", p[0], conf)

    t_i("Allocate a 2-class policer and map port index 0 to it with an ingress flow")
    pol = $ts.dut.call("mesa_dlb_policer_alloc", 2)
    iflow = $ts.dut.call("mesa_iflow_alloc")
    conf = $ts.dut.call("mesa_iflow_conf_get", iflow)
    conf["dlb_enable"] = true
    conf["dlb_id"] = pol
    $ts.dut.call("mesa_iflow_conf_set", iflow, conf)
    vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
    vce["id"] = 1
    vce["key"]["port_list"] = "#{p[0]}"
    vce["action"]["flow_id"] = iflow
    $ts.dut.call("mesa_vce_add", 0, vce)

    t_i("COS 0 shares its unused CIR to the EIR of COS 1, COS 0 is configured first")
    c0 = $ts.dut.call("mesa_dlb_policer_conf_get", pol, 0)
    { enable: true, type: "MESA_POLICER_TYPE_MEF", line_rate: true, cm: true,
      cir: cir0, cbs: 2048, share_cir: true }.each { |k, v| c0[k.to_s] = v }
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 0, c0)
    c1 = $ts.dut.call("mesa_dlb_policer_conf_get", pol, 1)
    { enable: true, type: "MESA_POLICER_TYPE_MEF", line_rate: true, cm: true,
      cir: 0, cbs: 0, eir: eir1, ebs: 2048, inherit_eir: cir0 }.each { |k, v| c1[k.to_s] = v }
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 1, c1)

    t_i("Yellow COS 1 frames must pass at EIR + the inherited CIR of COS 0")
    check_rate(ig: [0], eg: 1, size: 1000, sec: 1, erate: [(eir1 + cir0) * 1000], etolerance: [3],
               with_pre_tx: true)
end

def l2_tcl_1
    p = $ts.dut.port_list

    t_i("Forward from port index 0 to 1 and 2, port index 1 and 2 are C-ports tagging all frames")
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{p[0]},#{p[1]},#{p[2]}")
    [1, 2].each do |i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["port_type"] = "MESA_VLAN_PORT_TYPE_C"
        conf["untagged_vid"] = 0
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
    end

    t_i("TCE on port index 1 with fixed PCP 7/DEI 1, on port index 2 with classified PCP/DEI, port TPID")
    [[1, "FIXED"], [2, "CLASSIFIED"]].each do |i, sel|
        tce = $ts.dut.call("mesa_tce_init")
        tce["id"] = i
        tce["key"]["port_list"] = "#{p[i]}"
        tce["key"]["vid"] = 1
        tag = tce["action"]["tag"]
        tag["tpid"] = "MESA_TPID_SEL_PORT"
        tag["pcp_sel"] = "MESA_PCP_SEL_#{sel}"
        tag["pcp"] = 7
        tag["dei_sel"] = "MESA_DEI_SEL_#{sel}"
        tag["dei"] = 1
        $ts.dut.call("mesa_tce_add", 0, tce)
    end

    tx = "eth dmac 02:00:00:00:00:01 smac 02:00:00:00:00:02"
    [["C", "ctag"], ["S", "stag"]].each do |type, ef_tag|
        if type == "S"
            t_i("Change port index 1 and 2 to S-ports, this updates the TCE rules")
            [1, 2].each do |i|
                conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
                conf["port_type"] = "MESA_VLAN_PORT_TYPE_S"
                $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
            end
        end
        t_i("#{type}-ports: PCP 7/DEI 1 on port index 1, classified PCP 0/DEI 0 on port index 2")
        pc = $ts.pc.p
        cmd = "sudo ef name f0 #{tx} data pattern cnt 46"
        cmd += " name f1 #{tx} #{ef_tag} vid 1 pcp 7 dei 1 data pattern cnt 46"
        cmd += " name f2 #{tx} #{ef_tag} vid 1 pcp 0 dei 0 data pattern cnt 46"
        cmd += " tx #{pc[0]} name f0 rx #{pc[0]} rx #{pc[1]} name f1 rx #{pc[2]} name f2 rx #{pc[3]}"
        $ts.pc.run(cmd)
    end
end

def l2_tcl_2
    p = $ts.dut.port_list
    pc = $ts.pc.p
    vid_svc = 10  # Egress flow with a service VOE (MEG level 3)
    vid_port = 20 # Egress flow with the port VOE

    t_i("Forward VID #{vid_svc} and #{vid_port} from port index 0 to 1 and 2, VID #{vid_port} untagged on egress")
    [vid_svc, vid_port].each { |vid| $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[0]},#{p[1]},#{p[2]}") }
    [0, 1, 2].each do |i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["port_type"] = "MESA_VLAN_PORT_TYPE_C"
        conf["untagged_vid"] = (i == 0 ? 0 : vid_port)
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
    end
    conf = $ts.dut.call("mesa_vop_conf_get")
    conf["multicast_dmac"]["addr"] = [0x01, 0x80, 0xc2, 0x00, 0x00, 0x30]
    $ts.dut.call("mesa_vop_conf_set", conf)

    t_i("Detect OAM frames behind one tag on port index 0")
    [vid_svc, vid_port].each do |vid|
        vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ETYPE")
        vce["id"] = vid
        key = vce["key"]
        key["port_list"] = "#{p[0]}"
        key["tag"]["tagged"] = "MESA_VCAP_BIT_1"
        key["tag"]["vid"]["value"] = vid
        key["tag"]["vid"]["mask"] = 0xfff
        etype = key["frame"]["etype"]["etype"]
        etype["value"] = [0x89, 0x02]
        etype["mask"] = [0xff, 0xff]
        vce["action"]["oam_detect"] = "MESA_OAM_DETECT_SINGLE_TAGGED"
        $ts.dut.call("mesa_vce_add", 0, vce)
    end

    t_i("Service VOE (OAM behind one tag) and port VOE (untagged OAM), MEG level 3, on port index 1 and 2")
    voe = {}
    [1, 2].each do |i|
        voe[i] = {}
        [[:svc, "SERVICE"], [:port, "PORT"]].each do |k, type|
            idx = $ts.dut.call("mesa_voe_alloc", { type: "MESA_VOE_TYPE_#{type}", port: p[i],
                                                   direction: "MESA_OAM_DIRECTION_DOWN" })
            conf = $ts.dut.call("mesa_voe_conf_get", idx)
            conf["enable"] = true
            conf["meg_level"] = 3
            conf["dmac_check_type"] = "MESA_VOE_DMAC_CHECK_NONE"
            conf["tagging"] = (k == :svc ? "MESA_PORT_MAX_TAGS_ONE" : "MESA_PORT_MAX_TAGS_NONE")
            $ts.dut.call("mesa_voe_conf_set", idx, conf)
            voe[i][k] = idx
        end
    end

    t_i("Port index 1: egress flow set before the TCE, port index 2: TCE added before the egress flow is set")
    tce_id = 1
    [[vid_svc, :svc], [vid_port, :port]].each do |vid, k|
        [1, 2].each do |i|
            eflow = $ts.dut.call("mesa_eflow_alloc")
            conf = $ts.dut.call("mesa_eflow_conf_get", eflow)
            conf["voe_idx"] = voe[i][k]
            $ts.dut.call("mesa_eflow_conf_set", eflow, conf) if i == 1
            tce = $ts.dut.call("mesa_tce_init")
            tce["id"] = tce_id
            tce["key"]["port_list"] = "#{p[i]}"
            tce["key"]["vid"] = vid
            tce["action"]["tag"]["tpid"] = "MESA_TPID_SEL_PORT"
            tce["action"]["flow_id"] = eflow
            $ts.dut.call("mesa_tce_add", 0, tce)
            $ts.dut.call("mesa_eflow_conf_set", eflow, conf) if i == 2
            tce_id += 1
        end
    end

    t_i("Data and CCM frames at MEG level 1, 3 and 5 must be handled the same on port index 1 and 2")
    pattern = "x_packets"
    cnt = 10
    [[vid_svc, :svc], [vid_port, :port]].each do |vid, k|
        ["data pattern cnt 46", "oam-ccm mel 1", "oam-ccm mel 3", "oam-ccm mel 5"].each do |frm|
            txt = "VID #{vid}, #{frm.start_with?("data") ? "data" : frm}"
            voe_base = [1, 2].map { |i| $ts.dut.call("mesa_voe_counters_get", voe[i][k]) }
            base = ethtool_stat($ts, nil, [pc[1], pc[2]], pattern)
            $ts.pc.run("sudo ef tx #{pc[0]} rep #{cnt} eth dmac 01:80:c2:00:00:33 smac 02:00:00:00:00:02 ctag vid #{vid} #{frm}")
            base, diff = ethtool_stat($ts, base, [pc[1], pc[2]], pattern)
            rx = [1, 2].map { |i| diff[pc[i]]["rx"]["packets"] }
            t_i("#{txt}: received #{rx[0]} on port index 1, #{rx[1]} on port index 2")
            check_val_str("#{txt}, received on port index 2", rx[1], rx[0])
            voe_cnt = [1, 2].map { |i| $ts.dut.call("mesa_voe_counters_get", voe[i][k]) }
            voe_cnt[0].each_key do |c|
                next unless voe_cnt[0][c].is_a?(Integer)
                d = [0, 1].map { |j| voe_cnt[j][c] - voe_base[j][c] }
                check_val_str("#{txt}, #{k} VOE #{c} on port index 2", d[1], d[0]) if d.any? { |v| v != 0 }
            end
        end
    end
end

def l3_rleg_1
    p = $ts.dut.port_list
    pc = $ts.pc.p
    vids = [2, 3]

    t_i("Port index 0 in VID 2, port index 1 in VID 3, multicast routing enabled")
    vids.each_with_index do |vid, i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
        $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[i]}")
    end
    $ts.dut.call("mesa_vlan_port_members_set", 1, "")
    conf = $ts.dut.call("mesa_l3_common_get")
    conf["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
    conf["base_address"] = { addr: [0, 1, 2, 3, 4, 5] }
    conf["mc_routing_enable"] = true
    $ts.dut.call("mesa_l3_common_set", conf)

    t_i("Router legs in VID 2 and 3, IPv4 and IPv6 multicast routes from VID 2 to VID 3")
    vids.each do |vid|
        rleg = { rleg_enable: false, rleg_id: 0, vlan: vid,
                 ipv4_unicast_enable: false, ipv6_unicast_enable: false,
                 ipv4_multicast_enable: true, ipv6_multicast_enable: true,
                 ipv4_icmp_redirect_enable: false, ipv6_icmp_redirect_enable: false,
                 vrid0_enable: false, vrid0: 0, vrid1_enable: false, vrid1: 0,
                 mc_ttl_limit_enable: false, mc_ttl_limit: 0 }
        $ts.dut.call("mesa_l3_rleg_add", rleg)
    end
    routes = [
        { type: false, source_rleg: 0,
          route: { ipv4_mc: { source: IPAddr.new("10.1.1.1").to_i, group: IPAddr.new("230.1.1.1").to_i } } },
        { type: true, source_rleg: 0,
          route: { ipv6_mc: { source: { addr: ipv6_str2arr("2001::1") },
                              group: { addr: ipv6_str2arr("ff0e::1") } } } },
    ]
    routes.each do |rt|
        $ts.dut.call("mesa_l3_mc_route_add", rt)
        $ts.dut.call("mesa_l3_mc_route_rleg_add", rt, vids[1])
    end

    cnt = 10
    t_i("Send #{cnt} IPv4 and #{cnt} IPv6 multicast frames into VID 2, IPv6 with UDP (no hop-by-hop header)")
    smac = "smac 02:00:00:00:00:02"
    $ts.pc.run("sudo ef tx #{pc[0]} rep #{cnt} eth dmac 01:00:5e:01:01:01 #{smac} " +
               "ipv4 sip 10.1.1.1 dip 230.1.1.1 ttl 64 data pattern cnt 46")
    $ts.pc.run("sudo ef tx #{pc[0]} rep #{cnt} eth dmac 33:33:00:00:00:01 #{smac} " +
               "ipv6 sip 2001::1 dip ff0e::1 hlim 64 udp data pattern cnt 46")

    flds = ["ipv4mc_received_frames", "ipv6mc_received_frames"]
    c = $ts.dut.call("mesa_l3_counters_rleg_get", vids[0])
    flds.each { |f| check_counter("VID 2 #{f} before reset", c[f], cnt) }

    t_i("Reset the counters, the multicast counters must read 0")
    $ts.dut.call("mesa_l3_counters_reset")
    c = $ts.dut.call("mesa_l3_counters_rleg_get", vids[0])
    flds.each { |f| check_counter("VID 2 #{f} after reset", c[f], 0) }
end

def l3_rleg_2
    p = $ts.dut.port_list
    pc = $ts.pc.p
    vids = [2, 3]

    t_i("Port index 0 in VID 2, port index 1 in VID 3, multicast routing enabled")
    vids.each_with_index do |vid, i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
        $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[i]}")
    end
    $ts.dut.call("mesa_vlan_port_members_set", 1, "")
    conf = $ts.dut.call("mesa_l3_common_get")
    conf["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
    conf["base_address"] = { addr: [0, 1, 2, 3, 4, 5] }
    conf["mc_routing_enable"] = true
    $ts.dut.call("mesa_l3_common_set", conf)

    t_i("Router legs in VID 2 (first free ID) and 3, IPv4 multicast route from VID 2 to VID 3")
    rleg = { rleg_enable: false, rleg_id: 0, vlan: 0,
             ipv4_unicast_enable: false, ipv6_unicast_enable: false,
             ipv4_multicast_enable: true, ipv6_multicast_enable: false,
             ipv4_icmp_redirect_enable: false, ipv6_icmp_redirect_enable: false,
             vrid0_enable: false, vrid0: 0, vrid1_enable: false, vrid1: 0,
             mc_ttl_limit_enable: false, mc_ttl_limit: 0 }
    vids.each do |vid|
        rleg[:vlan] = vid
        $ts.dut.call("mesa_l3_rleg_add", rleg)
    end
    rt = { type: false, source_rleg: 0,
           route: { ipv4_mc: { source: IPAddr.new("10.1.1.1").to_i, group: IPAddr.new("230.1.1.1").to_i } } }
    $ts.dut.call("mesa_l3_mc_route_add", rt)
    $ts.dut.call("mesa_l3_mc_route_rleg_add", rt, vids[1])

    cnt = 10
    t_i("Send #{cnt} IPv4 multicast frames into VID 2")
    $ts.pc.run("sudo ef tx #{pc[0]} rep #{cnt} eth dmac 01:00:5e:01:01:01 smac 02:00:00:00:00:02 " +
               "ipv4 sip 10.1.1.1 dip 230.1.1.1 ttl 64 data pattern cnt 46")
    c = $ts.dut.call("mesa_l3_counters_rleg_get", vids[0])
    check_counter("VID 2 ipv4mc_received_frames", c["ipv4mc_received_frames"], cnt)

    vid = 4
    t_i("Delete the router leg in VID 2 and add one in VID #{vid}, which gets the freed ID")
    $ts.dut.call("mesa_l3_rleg_del", vids[0])
    rleg[:vlan] = vid
    $ts.dut.call("mesa_l3_rleg_add", rleg)
    c = $ts.dut.call("mesa_l3_counters_rleg_get", vid)
    c.each { |f, v| check_counter("VID #{vid} #{f}", v, 0) }
end

def l3_rleg_3
    p = $ts.dut.port_list
    pc = $ts.pc.p
    vids = [2, 3]
    rmac = "00:01:02:03:04:05"

    t_i("Port index 0 in VID 2, port index 1 in VID 3, multicast routing disabled")
    vids.each_with_index do |vid, i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
        $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[i]}")
    end
    $ts.dut.call("mesa_vlan_port_members_set", 1, "")
    common = $ts.dut.call("mesa_l3_common_get")
    common["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
    common["base_address"] = { addr: rmac.split(":").map { |b| b.to_i(16) } }
    common["mc_routing_enable"] = false
    $ts.dut.call("mesa_l3_common_set", common)

    t_i("Router legs in VID 2 and 3")
    vids.each do |vid|
        rleg = { rleg_enable: false, rleg_id: 0, vlan: vid,
                 ipv4_unicast_enable: false, ipv6_unicast_enable: false,
                 ipv4_multicast_enable: true, ipv6_multicast_enable: false,
                 ipv4_icmp_redirect_enable: false, ipv6_icmp_redirect_enable: false,
                 vrid0_enable: false, vrid0: 0, vrid1_enable: false, vrid1: 0,
                 mc_ttl_limit_enable: false, mc_ttl_limit: 0 }
        $ts.dut.call("mesa_l3_rleg_add", rleg)
    end

    # IPv4 multicast route for a group from VID 2 to VID 3
    route_add = lambda do |grp|
        rt = { type: false, source_rleg: 0,
               route: { ipv4_mc: { source: IPAddr.new("10.1.1.1").to_i, group: IPAddr.new(grp).to_i } } }
        $ts.dut.call("mesa_l3_mc_route_add", rt)
        $ts.dut.call("mesa_l3_mc_route_rleg_add", rt, vids[1])
    end

    # Send a frame to a group into VID 2 and check if it is routed to VID 3
    frame_check = lambda do |grp, routed|
        ip = "ipv4 sip 10.1.1.1 dip #{grp}"
        dmac = "01:00:5e:01:01:0#{grp.split(".").last}"
        cmd = "sudo ef name f0 eth dmac #{dmac} smac 02:00:00:00:00:02 #{ip} ttl 64 data pattern cnt 46"
        cmd += " name f1 eth dmac #{dmac} smac #{rmac} #{ip} ttl 63 data pattern cnt 46"
        cmd += " tx #{pc[0]} name f0 rx #{pc[1]}#{routed ? " name f1" : ""}"
        t_i("Group #{grp} #{routed ? "routed" : "not routed"}")
        $ts.pc.try(cmd)
    end

    grp = ["230.1.1.1", "230.1.1.2"]
    t_i("Add a route for #{grp[0]} while disabled, then enable multicast routing")
    route_add.call(grp[0])
    common["mc_routing_enable"] = true
    $ts.dut.call("mesa_l3_common_set", common)
    frame_check.call(grp[0], true)

    t_i("Add a route for #{grp[1]} while enabled, then disable multicast routing")
    route_add.call(grp[1])
    frame_check.call(grp[1], true)
    common["mc_routing_enable"] = false
    $ts.dut.call("mesa_l3_common_set", common)
    grp.each { |g| frame_check.call(g, false) }
end

def l3_uc_2
    p = $ts.dut.port_list
    pc = $ts.pc.p
    vids = [2, 3]
    rmac = "00:01:02:03:04:05"
    idx_npi = 3
    uc_queue = 5
    other_queue = 6

    t_i("Port index 0 in VID 2, port index 1 in VID 3, NPI port index #{idx_npi}")
    vids.each_with_index do |vid, i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
        $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[i]}")
    end
    $ts.dut.call("mesa_vlan_port_members_set", 1, "")
    npi = $ts.dut.call("mesa_npi_conf_get")
    npi["enable"] = true
    npi["port_no"] = p[idx_npi]
    $ts.dut.call("mesa_npi_conf_set", npi)

    t_i("L3 unicast CPU queue #{uc_queue}, other L3 CPU queue #{other_queue}")
    rx_conf = $ts.dut.call("mesa_packet_rx_conf_get")
    rx_conf["map"]["l3_uc_queue"] = uc_queue
    rx_conf["map"]["l3_other_queue"] = other_queue
    $ts.dut.call("mesa_packet_rx_conf_set", rx_conf)

    t_i("Routing enabled, router legs in VID 2 and 3")
    common = $ts.dut.call("mesa_l3_common_get")
    common["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
    common["base_address"] = { addr: rmac.split(":").map { |b| b.to_i(16) } }
    common["routing_enable"] = true
    $ts.dut.call("mesa_l3_common_set", common)
    vids.each do |vid|
        rleg = { rleg_enable: false, rleg_id: 0, vlan: vid,
                 ipv4_unicast_enable: true, ipv6_unicast_enable: false,
                 ipv4_multicast_enable: false, ipv6_multicast_enable: false,
                 ipv4_icmp_redirect_enable: false, ipv6_icmp_redirect_enable: false,
                 vrid0_enable: false, vrid0: 0, vrid1_enable: false, vrid1: 0,
                 mc_ttl_limit_enable: false, mc_ttl_limit: 0 }
        $ts.dut.call("mesa_l3_rleg_add", rleg)
    end

    t_i("Direct route 3.3.3.0/24, route 4.4.4.0/24 via 3.3.3.1, ECMP route 5.5.5.0/24 via 3.3.3.1 and 3.3.3.2, no neighbours")
    [["3.3.3.0", "0.0.0.0"], ["4.4.4.0", "3.3.3.1"], ["5.5.5.0", "3.3.3.1"], ["5.5.5.0", "3.3.3.2"]].each do |net, nh|
        rt = { type: "MESA_ROUTING_ENTRY_TYPE_IPV4_UC", vlan: vids[1],
               route: { ipv4_uc: { network: { address: IPAddr.new(net).to_i, prefix_size: 24 },
                                   destination: IPAddr.new(nh).to_i } } }
        $ts.dut.call("mesa_l3_route_add", rt)
    end

    # Frames to the CPU are seen on the NPI port only if their queue is redirected to it
    [[uc_queue, ["3.3.3.9"], ["4.4.4.9", "5.5.5.9"]],
     [other_queue, ["4.4.4.9", "5.5.5.9"], ["3.3.3.9"]]].each do |queue, seen, not_seen|
        t_i("Only CPU queue #{queue} to the NPI port: #{seen.join(", ")} seen, #{not_seen.join(", ")} not")
        rx_conf = $ts.dut.call("mesa_packet_rx_conf_get")
        rx_conf["queue"].each_with_index { |q, i| q["npi"]["enable"] = (i == queue) }
        $ts.dut.call("mesa_packet_rx_conf_set", rx_conf)
        (seen + not_seen).each do |dip|
            f1 = "eth dmac #{rmac} smac 02:00:00:00:00:02 ipv4 sip 2.2.2.2 dip #{dip} ttl 64 udp data pattern cnt 46"
            f2 = cmd_rx_ifh_push({ port_idx: 0 }) + " #{f1}"
            cmd = "sudo ef name f1 #{f1} name f2 #{f2} tx #{pc[0]} name f1 rx #{pc[1]}"
            cmd += " rx #{pc[idx_npi]}#{seen.include?(dip) ? " name f2" : ""}"
            $ts.pc.try(cmd)
        end
    end
end

def l3_mc_1
    p = $ts.dut.port_list
    pc = $ts.pc.p
    vids = [2, 3]
    rmac = "00:01:02:03:04:05"

    t_i("Port index 0 in VID 2, port index 1 in VID 3, multicast routing enabled")
    vids.each_with_index do |vid, i|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", p[i])
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", p[i], conf)
        $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p[i]}")
    end
    $ts.dut.call("mesa_vlan_port_members_set", 1, "")
    common = $ts.dut.call("mesa_l3_common_get")
    common["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
    common["base_address"] = { addr: rmac.split(":").map { |b| b.to_i(16) } }
    common["mc_routing_enable"] = true
    $ts.dut.call("mesa_l3_common_set", common)
    vids.each do |vid|
        rleg = { rleg_enable: false, rleg_id: 0, vlan: vid,
                 ipv4_unicast_enable: false, ipv6_unicast_enable: false,
                 ipv4_multicast_enable: true, ipv6_multicast_enable: false,
                 ipv4_icmp_redirect_enable: false, ipv6_icmp_redirect_enable: false,
                 vrid0_enable: false, vrid0: 0, vrid1_enable: false, vrid1: 0,
                 mc_ttl_limit_enable: false, mc_ttl_limit: 0 }
        $ts.dut.call("mesa_l3_rleg_add", rleg)
    end

    # IPv4 multicast route for any source, a route without router legs uses its own L3MC table
    route = lambda do |grp|
        { type: false, source_rleg: 0, route: { ipv4_mc: { source: 0, group: grp } } }
    end
    grp = IPAddr.new("230.1.1.1").to_i
    rt = route.call(grp)
    t_i("Route for 230.1.1.1 from VID 2 to VID 3")
    $ts.dut.call("mesa_l3_mc_route_add", rt)
    $ts.dut.call("mesa_l3_mc_route_rleg_add", rt, vids[1])

    ip = "ipv4 sip 10.1.1.1 dip 230.1.1.1"
    dmac = "01:00:5e:01:01:01"
    cmd = "sudo ef name f0 eth dmac #{dmac} smac 02:00:00:00:00:02 #{ip} ttl 64 data pattern cnt 46"
    cmd += " name f1 eth dmac #{dmac} smac #{rmac} #{ip} ttl 63 data pattern cnt 46"
    cmd += " tx #{pc[0]} name f0 rx #{pc[1]} name f1"
    t_i("Frames to 230.1.1.1 are routed")
    $ts.pc.try(cmd)

    t_i("Add routes without router legs until the L3MC table is full")
    base = IPAddr.new("230.2.0.0").to_i
    cnt = 0
    max = 4096
    while (cnt < max)
        # The call has no output, so check the exit code
        res = $ts.dut.execute("mesa-cmd -i call mesa_l3_mc_route_add", "try_ignore",
                              [route.call(base + cnt)].to_json)
        break if (res[:res] != 0)
        cnt += 1
    end
    if (cnt == max)
        t_e("No route add failed after #{max} routes")
        return
    end
    t_i("#{cnt} routes added, adding route #{cnt + 1} failed")

    t_i("Delete the route that failed and add a new one, both must fail")
    $ts.dut.try_err("mesa_l3_mc_route_del", route.call(base + cnt))
    $ts.dut.try_err("mesa_l3_mc_route_add", route.call(base + max))

    t_i("Frames to 230.1.1.1 are still routed")
    $ts.pc.try(cmd)
end

def acl_ace_1
    p = $ts.dut.port_list

    t_i("IPv4 and IPv6 ACEs with any protocol from port index 0, forward only to port index 1")
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV4")
    ace["id"] = 1
    ace["port_list"] = "#{p[0]}"
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    ace["action"]["port_list"] = "#{p[1]}"
    ace["frame"]["ipv4"]["sip"] = { value: 0x0a000001, mask: 0xffffffff }
    $ts.dut.call("mesa_ace_add", 0, ace)
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV6")
    ace["id"] = 2
    ace["port_list"] = "#{p[0]}"
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    ace["action"]["port_list"] = "#{p[1]}"
    sip = [0x20, 0x01, 0x0d, 0xb8] + Array.new(11, 0) + [1]
    ace["frame"]["ipv6"]["sip"] = { value: sip, mask: Array.new(16, 0xff) }
    $ts.dut.call("mesa_ace_add", 0, ace)

    t_i("Frames without and with UDP (non-zero ports) must only go to port index 1")
    ["ipv4 sip 10.0.0.1", "ipv4 sip 10.0.0.1 udp sport 1000 dport 2000",
     "ipv6 sip 2001:db8::1 udp sport 1000 dport 2000"].each do |f|
        run_ef_tx_rx_cmd($ts, 0, [1], "eth #{f}")
    end
end

def acl_ace_2
    p = $ts.dut.port_list
    map = $ts.dut.call("mesa_port_map_get", cap_get("PORT_CNT"))
    high = ->(port) { map[port]["chip_port"] >= 41 }
    pair = dut_loop_ports.each_slice(2).find { |l| l.size == 2 && l.any?(&high) }
    if pair.nil?
        t_i("No loop pair with a port on chip port 41 or above")
        test_skip
        return
    end
    a = pair.find(&high)
    b = (pair - [a])[0]
    t_i("Loop pair: port #{a} (chip port #{map[a]["chip_port"]}), port #{b} (chip port #{map[b]["chip_port"]})")
    loop_ports_up_check(pair)

    t_i("Disable port #{a}, then redirect port index 0 to port #{a} and port #{b} to port index 1")
    $ts.dut.run("mesa-cmd port state #{a + 1} disable")
    t0 = Time.now
    sleep(1) while $ts.dut.call("mesa_port_state_get", a) && (Time.now - t0) < 20
    [[1, p[0], a], [2, b, p[1]]].each do |id, rx, tx|
        ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ANY")
        ace["id"] = id
        ace["port_list"] = "#{rx}"
        ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_REDIR"
        ace["action"]["port_list"] = "#{tx}"
        $ts.dut.call("mesa_ace_add", 0, ace)
    end

    t_i("Enable port #{a}, frames from port index 0 must loop through port #{a} to port index 1")
    $ts.dut.run("mesa-cmd port state #{a + 1} enable")
    loop_ports_up_check(pair)
    run_ef_tx_rx_cmd($ts, 0, [1], "eth")
end

def acl_ace_6
    p = $ts.dut.port_list

    t_i("Disable port index 2, then add an ACE in lookup 2 redirecting port index 0 to it")
    $ts.dut.run("mesa-cmd port state #{p[2] + 1} disable")
    t0 = Time.now
    sleep(1) while $ts.dut.call("mesa_port_state_get", p[2]) && (Time.now - t0) < 20
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ANY")
    ace["id"] = 1
    ace["lookup"] = 2
    ace["port_list"] = "#{p[0]}"
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_REDIR"
    ace["action"]["port_list"] = "#{p[2]}"
    $ts.dut.call("mesa_ace_add", 0, ace)

    t_i("Enable port index 2, frames from port index 0 must be redirected to it")
    $ts.dut.run("mesa-cmd port state #{p[2] + 1} enable")
    check_val_str("port index 2 up", dut_port_state_up([p[2]]), true)
    run_ef_tx_rx_cmd($ts, 0, [2], "eth")
end

def acl_ace_11
    p = $ts.dut.port_list
    m1 = [0, 0, 0, 0, 0, 0xa1]
    m2 = [0, 0, 0, 0, 0, 0xa2]
    add = ->(id, rx, conf) {
        ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV4")
        ace["id"] = id
        ace["port_list"] = "#{p[0]}"
        ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
        ace["action"]["port_list"] = "#{p[rx]}"
        ace["frame"]["ipv4"].merge!(conf)
        $ts.dut.call("mesa_ace_add", 0, ace)
    }

    t_i("ACE 1 binds SIP 10.0.0.1 to MAC #{m1}, then it is updated to SIP 10.0.0.99 only")
    add.call(1, 1, { "sip_smac" => { enable: true, sip: 0x0a000001, smac: { addr: m1 } } })
    add.call(1, 1, { "sip" => { value: 0x0a000063, mask: 0xffffffff } })

    t_i("ACE 2 binds SIP 10.0.0.1 to MAC #{m2}, forward only to port index 2")
    add.call(2, 2, { "sip_smac" => { enable: true, sip: 0x0a000001, smac: { addr: m2 } } })

    t_i("The new binding matches, the old one must not")
    run_ef_tx_rx_cmd($ts, 0, [2], "eth smac 00:00:00:00:00:a2 ipv4 sip 10.0.0.1")
    run_ef_tx_rx_cmd($ts, 0, [1, 2, 3], "eth smac 00:00:00:00:00:a1 ipv4 sip 10.0.0.1")
end

def acl_ace_12
    p = $ts.dut.port_list

    t_i("IPv4 PTP ACE for domain 1 from port index 0, forward only to port index 1")
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV4")
    ace["id"] = 1
    ace["port_list"] = "#{p[0]}"
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    ace["action"]["port_list"] = "#{p[1]}"
    ipv4 = ace["frame"]["ipv4"]
    ipv4["proto"] = { value: 17, mask: 0xff }
    ipv4["dport"] = { low: 319, high: 319, in_range: true }
    ipv4["ptp"] = { enable: true, header: { value: [0, 0, 1, 0], mask: [0, 0, 0xff, 0] } }
    $ts.dut.call("mesa_ace_add", 0, ace)

    t_i("PTP Sync for domain 1 must only go to port index 1, domain 2 must be flooded")
    [[1, [1]], [2, [1, 2, 3]]].each do |dom, rx|
        hdr = "0002002c%02x" % dom + "00" * 29
        run_ef_tx_rx_cmd($ts, 0, rx, "eth ipv4 udp sport 319 dport 319 data hex #{hdr}")
    end
end

def acl_hace_1
    p = $ts.dut.port_list
    add = ->(id, rx, mac) {
        hace = $ts.dut.call("mesa_hace_init", "MESA_ACE_TYPE_IPV4")
        hace["id"] = id
        hace["key"]["port_list"] = "#{p[0]}"
        hace["key"]["ipv4"]["sip_smac"] = { enable: true, sip: 0x0a000001, smac: { addr: mac } }
        hace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
        hace["action"]["port_list"] = "#{p[rx]}"
        $ts.dut.call("mesa_hace_add", "MESA_HACL_TYPE_IPACL", 0, hace)
    }

    t_i("HACE 1 binds SIP 10.0.0.1 to MAC 00:00:00:00:00:a1 and is deleted")
    add.call(1, 1, [0, 0, 0, 0, 0, 0xa1])
    $ts.dut.call("mesa_hace_del", "MESA_HACL_TYPE_IPACL", 1)

    t_i("HACE 2 binds SIP 10.0.0.1 to MAC 00:00:00:00:00:a2, forward only to port index 2")
    add.call(2, 2, [0, 0, 0, 0, 0, 0xa2])

    t_i("The new binding matches, the deleted one must not")
    run_ef_tx_rx_cmd($ts, 0, [2], "eth smac 00:00:00:00:00:a2 ipv4 sip 10.0.0.1")
    run_ef_tx_rx_cmd($ts, 0, [1, 2, 3], "eth smac 00:00:00:00:00:a1 ipv4 sip 10.0.0.1")
end

def acl_hace_2
    p = $ts.dut.port_list
    et = { value: [0x89, 0x02], mask: [0xff, 0xff] }
    mel = { value: 0x07, mask: 0x7f } # MEL 3 flags
    oam = ->(lvl) { "eth et 0x8902 data hex %02x010446" % (lvl << 5) + "00" * 42 }

    t_i("E-PACL on port index 1 discards OAM frames with MEL 3")
    hace = $ts.dut.call("mesa_hace_init", "MESA_ACE_TYPE_ETYPE")
    hace["id"] = 1
    hace["key"]["port_list"] = "#{p[1]}"
    hace["key"]["etype"]["etype"] = et
    hace["key"]["etype"]["mel"] = mel
    hace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    $ts.dut.call("mesa_hace_add", "MESA_HACL_TYPE_EPACL", 0, hace)
    run_ef_tx_rx_cmd($ts, 0, [2, 3], oam.call(3))
    run_ef_tx_rx_cmd($ts, 0, [1, 2, 3], oam.call(5))
    $ts.dut.call("mesa_hace_del", "MESA_HACL_TYPE_EPACL", 1)

    fam = chip_id_to_family(cap_get("MISC_CHIP_FAMILY"), true)
    return if !["LAN969X", "LAN932X"].include?(fam)

    t_i("Extended EType key on port index 0, ACE forwards OAM frames with MEL 3 to port index 2")
    conf = $ts.dut.call("mesa_acl_port_conf_get", p[0])
    conf["key"]["etype"] = "MESA_ACL_KEY_EXT"
    $ts.dut.call("mesa_acl_port_conf_set", p[0], conf)
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ETYPE")
    ace["id"] = 1
    ace["type_ext"] = true
    ace["port_list"] = "#{p[0]}"
    ace["frame"]["etype"]["etype"] = et
    ace["frame"]["etype"]["mel"] = mel
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    ace["action"]["port_list"] = "#{p[2]}"
    $ts.dut.call("mesa_ace_add", 0, ace)
    run_ef_tx_rx_cmd($ts, 0, [2], oam.call(3))
    run_ef_tx_rx_cmd($ts, 0, [1, 2, 3], oam.call(5))
end

def acl_port_2
    p = $ts.dut.port_list

    t_i("ACL policer 0 with frame rate 1000, then 0")
    conf = $ts.dut.call("mesa_acl_policer_conf_get", 0)
    conf["bit_rate_enable"] = false
    [1000, 0].each do |rate|
        conf["rate"] = rate
        $ts.dut.call("mesa_acl_policer_conf_set", 0, conf)
    end

    t_i("ACE from port index 0 using ACL policer 0, forward only to port index 1")
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ANY")
    ace["id"] = 1
    ace["port_list"] = "#{p[0]}"
    ace["action"]["police"] = true
    ace["action"]["policer_no"] = 0
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    ace["action"]["port_list"] = "#{p[1]}"
    $ts.dut.call("mesa_ace_add", 0, ace)

    t_i("At most one frame of a burst of 100 may pass, the first one fills the empty bucket")
    $ts.dut.call("mesa_port_counters_clear", p[1])
    $ts.pc.run("sudo ef name f1 eth tx #{$ts.pc.p[0]} rep 100 name f1")
    sleep(1)
    cnt = $ts.dut.call("mesa_port_counters_get", p[1])["rmon"]["tx_etherStatsPkts"]
    check_val_str("at most one frame sent on port index 1 (#{cnt})", cnt <= 1, true)
end

def acl_ace_14
    p = $ts.dut.port_list

    t_i("Extended IPv4 key on port index 0")
    conf = $ts.dut.call("mesa_acl_port_conf_get", p[0])
    conf["key"]["ipv4"] = "MESA_ACL_KEY_EXT"
    $ts.dut.call("mesa_acl_port_conf_set", p[0], conf)

    t_i("Extended IPv4 PTP ACE for domain 1 from port index 0, forward only to port index 1")
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV4")
    ace["id"] = 1
    ace["type_ext"] = true
    ace["port_list"] = "#{p[0]}"
    ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    ace["action"]["port_list"] = "#{p[1]}"
    ipv4 = ace["frame"]["ipv4"]
    ipv4["proto"] = { value: 17, mask: 0xff }
    ipv4["dport"] = { low: 319, high: 319, in_range: true }
    ipv4["ptp"] = { enable: true, header: { value: [0, 0, 1, 0], mask: [0, 0, 0xff, 0] } }
    $ts.dut.call("mesa_ace_add", 0, ace)

    t_i("PTP Sync for domain 1 must only go to port index 1, domain 2 must be flooded")
    [[1, [1]], [2, [1, 2, 3]]].each do |dom, rx|
        hdr = "0002002c%02x" % dom + "00" * 29
        run_ef_tx_rx_cmd($ts, 0, rx, "eth ipv4 udp sport 319 dport 319 data hex #{hdr}")
    end
end

#---------- Run the selected test ---------------------------------------------

# Check the table and selection before get_test_setup, so a mistake doesn't cost a DUT reboot
def usage(err)
    $stderr.puts err
    $stderr.puts "Usage: ET_DEFECT=<id> #{$0}, or 'sel: true' on one table entry. <id> is one of:"
    yield
    $global_aborted = true # Else the END block in et.rb exits with 0
    exit 1
end

list = proc { test_table.each { |t| $stderr.puts "  #{t[:id].ljust(12)} #{t[:txt]}#{t[:fam] ? " [#{t[:fam].join(", ")}]" : ""}" } }
missing = test_table.reject { |t| respond_to?(t[:fn], true) }
usage("Test function missing: #{missing.map { |t| t[:fn] }.join(", ")}", &list) if missing.any?
bad = test_table.flat_map { |t| t[:fam] || [] }.reject { |f| CHIP_FAMILY_MAP.key?("MESA_CHIP_FAMILY_#{f}") }
usage("Unknown chip family: #{bad.join(", ")}", &list) if bad.any?

sel = ENV["ET_DEFECT"]
if sel.nil?
    s = test_table.select { |t| t[:sel] }
    usage("More than one entry has 'sel: true'", &list) if s.size > 1
    sel = s[0]&.dig(:id)
end
usage("No test selected", &list) if sel.nil?
usage("Unknown defect ID: #{sel}", &list) if test_table.none? { |t| t[:id] == sel }

$ts = get_test_setup("mesa_pc_b2b_4x")

test_table.each do |t|
    next if (t[:id] != sel)
    test t[:id] do
        t_i(t[:txt])
        fam = (t[:fam] ? chip_id_to_family(cap_get("MISC_CHIP_FAMILY"), true) : nil)
        if fam && !t[:fam].include?(fam)
            t_w("Defect not visible on #{fam}, only on #{t[:fam].join(", ")}")
        end
        cap = (t[:cap] || []).select { |c| cap_get(c) == 0 }
        if cap.any?
            t_i("Missing capabilities: #{cap.join(", ")}")
            test_skip
        else
            send(t[:fn])
        end
    end
end

test_summary
