#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")
cap_check_exit("ATS")

################################################
# Test Tables
################################################

def fmt_bps(bps)
    case
    when bps >= 1_000_000_000 then "#{bps.fdiv(1_000_000_000).round(1)} Gbps"
    when bps >= 1_000_000     then "#{bps.fdiv(1_000_000).round(1)} Mbps"
    when bps >= 1_000         then "#{bps.fdiv(1_000).round(1)} kbps"
    else "#{bps} bps"
    end
end

# Stream test title generator
def with_stream_title(entry)
    cfg = entry[:cfg]
    parts = ["ATS stream: cir = #{fmt_bps(cfg[:cir])}, cbs = #{cfg[:cbs]}"]
    parts << "mrt = #{cfg[:mrt]}" if (cfg[:mrt] != nil)
    parts << "and Verify SE" if (cfg[:verify_hsch_se] == true)
    parts << "multi-egress #{cfg[:eg_idx_list]}" if (cfg[:eg_idx_list])
    entry.merge(txt: parts.join(', '))
end

# IFLOW test title generator
def with_iflow_title(entry)
    cfg = entry[:cfg]
    parts = ["ats_id = #{cfg[:ats_id]}"]
    parts << "hqos_id = #{cfg[:hqos_id]}" if (cfg.key?(:hqos_id))
    entry.merge(txt: "IFLOW #{parts.join(', ')}")
end

# Stream test table
stream_test_table =
[
    with_stream_title({
        cfg: {ats_id: 0, cir: 250_000, cbs: 1_000, del: false},
        chk: {lrdc: 8_192_000, e2fd: 4_000_000, traffic: {sec: 5, size: 64}},
    }),

    with_stream_title({
        cfg: {ats_id: 0, cir: 500_000, cbs: 8_000, del: true},
        chk: {lrdc: 4_096_000, e2fd: 16_000_000, traffic: {sec: 5, size: 64}},
    }),

    with_stream_title({
        cfg: {ats_id: 0, cir: 1_000_000, cbs: 8_000, del: false},
        chk: {lrdc: 2_048_000, e2fd: 8_000_000, traffic: {sec: 5, size: 64}},
    }),

    with_stream_title({
        cfg: {ats_id: 0, cir: 10_000_000, cbs: 10_000, del: true, verify_hsch_se: true, eg_idx_list: [1, 2, 3]},
        chk: {lrdc: 204_800, e2fd: 1_000_000, traffic: {sec: 5, size: 64, eg_idx_list: [1, 2, 3]}},
    }),

    with_stream_title({
        cfg: {ats_id: 1, cir: 100_000_000, cbs: 15_000, del: true},
        chk: {lrdc: 20_480, e2fd: 150_000, traffic: {}},
    }),

    with_stream_title({
        cfg: {ats_id: 1, cir: 250_000_000, cbs: 10_000, del: true},
        chk: {lrdc: 8_192, e2fd: 40_000, traffic: {sec: 2, size: 64}},
    }),

    with_stream_title({
        cfg: {ats_id: 2, cir: 500_000_000, cbs: 50_000, mrt: 5_000_000, del: true},
        chk: {lrdc: 4_096, e2fd: 100_000, traffic: {}},
    }),

    with_stream_title({
        cfg: {ats_id: 3, cir: 1_000_000_000, cbs: 10_000, del: true},
        chk: {lrdc: 2_048, e2fd: 10_000, traffic: {}},
    }),

    with_stream_title({
        cfg: {ats_id: 4, cir: 2_800_000_000, cbs: 80_000, mrt: 10_000_000, del: false},
        chk: {lrdc: 731, e2fd: 28_570, traffic: {}},
    }),
]

# IFLOW test table
iflow_test_table =
[
    with_iflow_title({
        cfg: {ats_id: 3},
    }),

    # TODO: Add tests where ats_id aligns for ats-16/24/32 too.
    # So that we expect ats-8 = QGRP0, ats-16 = QGRP1, ats-24 = QGRP2, ats-32 = QGRP3

    with_iflow_title({
        cfg: {ats_id: 0xFF},
    }),

    with_iflow_title({
        cfg: {ats_id: 3, hqos_id: 5},
        chk: {cap_req: "HQOS"},
    }),
]

################################################
# Test Runners
################################################

# ATS stream test runner
def stream_test_runner(t)
    cfg = fld_get(t, :cfg)
    chk = fld_get(t, :chk)

    ats_stream_set(cfg)
    ats_stream_get(cfg, chk)
    ats_stream_traffic(cfg, chk) if (chk.key?(:traffic))
    ats_stream_del(cfg)
end

# IFLOW test runner
def iflow_test_runner(t)
    cfg = fld_get(t, :cfg)
    chk = fld_get(t, :chk, nil)
    cap_req = fld_get(chk, :cap_req, nil)

    if (cap_req && cap_get(cap_req) == 0)
        t_i("#{cap_req} not supported, skipping")
        test_skip()
        return
    end

    iflow_id = $ts.dut.call("mesa_iflow_alloc")

    iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
    t_e("Default ats_id should be 0xFF, got #{iflow["ats_id"]}") if (iflow["ats_id"] != 0xFF)

    cfg.each { |k, v| iflow[k.to_s] = v }
    $ts.dut.call("mesa_iflow_conf_set", iflow_id, iflow)

    # $ts.dut.run("mesa-cmd deb api ats act 4") # Dump per-ISDX ATS/QGRP Regs
    # $ts.dut.run("mesa-cmd deb api ats act 5") # Dump HSCH L0 SE Mapping

    iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
    cfg.each do |k, v|
        t_e("Round-trip #{k}: expected #{v}, got #{iflow[k.to_s]}") if (iflow[k.to_s] != v)
    end
end

################################################
# General/Helper Functions
################################################

# Run the traffic via the ATS stream.
def ats_stream_traffic(cfg, chk)
    ats_id = fld_get(cfg, :ats_id)
    cir = fld_get(cfg, :cir)

    traffic = fld_get(chk, :traffic)
    ig_idx = fld_get(traffic, :ig_idx, 0)
    eg_idx_list = fld_get(traffic, :eg_idx_list, [fld_get(traffic, :eg_idx, 1)])
    size = fld_get(traffic, :size, 1000)
    sec = fld_get(traffic, :sec, 1)
    etolerance = fld_get(traffic, :etolerance, 5)
    data_rate = fld_get(traffic, :data_rate, false) # TODO: Do something about data_rate/frame_rate

    ingress_port = $ts.dut.port_list[ig_idx]
    $ts.dut.run("mesa-cmd port flow control #{ingress_port + 1} disable")
    sleep 2

    iflow_id = $ts.dut.call("mesa_iflow_alloc")
    iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
    iflow["ats_id"] = ats_id
    $ts.dut.call("mesa_iflow_conf_set", iflow_id, iflow)

    # Stream identification per IEEE 802.1Qcr: CLM classifies ISDX (via flow_id)
    # and COSID (scheduler-element input within the assigned QGRP).
    cosid = ats_id % 8
    vce_id = 1000 + ats_id
    vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
    vce["id"] = vce_id
    vce["key"]["port_list"] = "#{ingress_port}"
    vce["action"]["flow_id"] = iflow_id
    vce["action"]["cosid"] = cosid
    $ts.dut.call("mesa_vce_add", 0, vce)

    # Verify CLM-B action: expect isdx_sel=1, isdx_val=iflow_id, cosid_ena=1, cosid_val=cosid.
    # t_i("CLM-B actions (expect isdx_sel=1, isdx_val=#{iflow_id}, cosid_ena=1, cosid_val=#{cosid} for ats_id=#{ats_id}):")
    # $ts.dut.run("mesa-cmd deb api vxlat act 3") # Dump VCAP / ISDX

    # Verify ATS was directed to the expected HSCH L0 SE for the egress port.
    if (fld_get(cfg, :verify_hsch_se, false) == true)
        eg_idx_list.each { |eg_idx| ats_verify_hsch_se($ts.dut.port_list[eg_idx]) }
    end

    erate = [cir, 1_000_000_000].min

    begin
        eg_idx_list.each do |eg_idx|
            egress_port = $ts.dut.port_list[eg_idx]
            $ts.dut.call("mesa_port_counters_clear", ingress_port)
            t_i("ATS traffic: ats_id=#{ats_id} eg_idx=#{eg_idx} (port #{egress_port}) " \
                "cir=#{fmt_bps(cir)} erate=#{fmt_bps(erate)} size=#{size} sec=#{sec} data_rate=#{data_rate}")
            check_rate({ig: [ig_idx], eg: eg_idx, size: size, sec: sec,
                        erate: [erate], etolerance: [etolerance], data_rate: data_rate})
            discards = $ts.dut.call("mesa_port_counters_get", ingress_port)["bridge"]["dot1dTpPortInDiscards"]
            t_i("ATS discards (ingress port #{ingress_port}, eg #{egress_port}): dot1dTpPortInDiscards=#{discards}")
        end
    ensure
        $ts.dut.call("mesa_vce_del", vce_id)
    end
end

# Check if ATS stream goes into correct SE
def ats_verify_hsch_se(port)
    expected_se = 640 + port + (port / 3)

    out = $ts.dut.run("mesa-cmd deb api ats act 5")[:out] # Dump HSCH L0 SE Mapping

    # Column order from vtss_fa_ats.c fa_debug_ats:
    #   PORT  SE  NEXT_LAYER  NEXT_IDX  NEXT_INP
    line = out.lines.find { |l| l =~ /^\s*#{port}\s+\d+\s+\d+\s+\d+\s+\d+\s*$/ }
    if (line.nil?)
        t_i("Port #{port}: no matching line in 'deb api ats act 5' output") # TODO: t_i or t_e
        return
    end

    cols = line.split
    dumped_se, next_layer, next_idx, next_inp = cols[1].to_i, cols[2].to_i, cols[3].to_i, cols[4].to_i

    t_i("Port #{port}: SE=#{dumped_se} NEXT_LAYER=#{next_layer} NEXT_IDX=#{next_idx} NEXT_INP=#{next_inp}")

    t_e("Port #{port}: expected SE=#{expected_se}, dumped SE=#{dumped_se}") if (dumped_se != expected_se)
    t_e("Port #{port}: Normal-mode ATS L0 should go L0->L2 (NEXT_LAYER=1), got #{next_layer}") if (next_layer != 1)
    t_e("Port #{port}: expected NEXT_IDX=#{port} (L2 SE = chip_port), got #{next_idx}") if (next_idx != port)
end

# ATS stream create
def ats_stream_set(cfg)
    ats_id = fld_get(cfg, :ats_id)
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)

    eg_idx_list = fld_get(cfg, :eg_idx_list, nil)
    ports = eg_idx_list ?
                eg_idx_list.map { |i| $ts.dut.port_list[i] } :
                [fld_get(cfg, :port_no, $ts.dut.port_list[0])]

    conf["enable"] = true
    conf["port_list"] = ports.join(",")
    conf["cir"] = fld_get(cfg, :cir)
    conf["cbs"] = fld_get(cfg, :cbs)
    conf["max_residence_time"] = fld_get(cfg, :mrt, 2_000_000)
    conf["gap_val"] = fld_get(cfg, :gap_val, 20)
    $ts.dut.call("mesa_ats_stream_set", ats_id, conf)
end

# ATS stream read and verify
def ats_stream_get(cfg, chk)
    ats_id = fld_get(cfg, :ats_id)
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)

    eg_idx_list = fld_get(cfg, :eg_idx_list, nil)
    if (eg_idx_list)
        expected = eg_idx_list.map { |i| $ts.dut.port_list[i] }.sort
        got = conf["port_list"].to_s.split(",").map(&:to_i).sort
        t_e("port_list: expected #{expected}, got #{got}") if (got != expected)
    end

    if (chk.key?(:lrdc))
        lrdc_expected = fld_get(chk, :lrdc)
        cir = conf["cir"]
        lrdc = cir > 0 ? (256 * 8 * 1_000_000_000 / cir) : 0
        t_e("LRDC: expected #{lrdc_expected}, got #{lrdc}") if (lrdc != lrdc_expected)
    end

    if (chk.key?(:e2fd))
        e2fd_expected = fld_get(chk, :e2fd)
        cir = conf["cir"]
        cbs = conf["cbs"]
        e2fd = cir > 0 ? (1_000_000_000 * cbs / cir) : 0
        t_e("E2FD: expected #{e2fd_expected}, got #{e2fd}") if (e2fd != e2fd_expected)
    end
end

# ATS stream delete and verify state is cleared
def ats_stream_del(cfg)
    delete = fld_get(cfg, :del, false)

    if (delete == true)
        ats_id = fld_get(cfg, :ats_id)
        conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
        conf["enable"] = false
        $ts.dut.call("mesa_ats_stream_set", ats_id, conf)

        conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
        t_e("After del: enable should be false, got #{conf["enable"]}") if (conf["enable"])
        t_e("After del: cir should be 0, got #{conf["cir"]}")           if (conf["cir"] != 0)
        t_e("After del: cbs should be 0, got #{conf["cbs"]}")           if (conf["cbs"] != 0)
    end
end

################################################
# Test Section
################################################

# Testing ATS config
test "ATS config check" do
    ats_id = 0
    port_no = $ts.dut.port_list[0]

    t_i("Get default ATS conf for stream #{ats_id}")
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
    assert(conf["enable"] == false, "Default enable should be false")

    t_i("Enable ATS stream #{ats_id} on port #{port_no}")
    conf["enable"] = true
    conf["port_list"] = "#{port_no}"
    $ts.dut.call("mesa_ats_stream_set", ats_id, conf)

    t_i("Read back and verify enable is true")
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
    assert(conf["enable"] == true, "Enable should be true after set")

    t_i("Disable ATS stream #{ats_id}")
    conf["enable"] = false
    $ts.dut.call("mesa_ats_stream_set", ats_id, conf)

    t_i("Read back and verify enable is false")
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
    assert(conf["enable"] == false, "Enable should be false after disable")
end

# Testing ATS must be rejected on a port in HQoS mode
test "ATS rejected on HQoS port" do
    ats_id = 0
    port_no = $ts.dut.port_list[0]

    t_i("Switch port #{port_no} to HQoS mode")
    $ts.dut.call("mesa_hqos_port_conf_set", port_no,
                 { "sch_mode" => "MESA_HQOS_SCH_MODE_HIERARCHICAL" })

    begin
        conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
        conf["enable"] = true
        conf["port_list"] = "#{port_no}"
        $ts.dut.call_err("mesa_ats_stream_set", ats_id, conf)
    ensure
        t_i("Restore port #{port_no} to Normal mode")
        $ts.dut.call("mesa_hqos_port_conf_set", port_no,
                     { "sch_mode" => "MESA_HQOS_SCH_MODE_NORMAL" })
    end
end

# Run ATS stream tests
sel = table_lookup(stream_test_table, :sel)
stream_test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        stream_test_runner(t)
    end
end

# Run IFLOW tests
sel = table_lookup(iflow_test_table, :sel)
iflow_test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        iflow_test_runner(t)
    end
end

################################################
# Test Dump & Summary
################################################

# Dump
# $ts.dut.run("mesa-cmd deb api ats")

test_summary()