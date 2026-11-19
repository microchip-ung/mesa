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

# Stream test case: title and runner from the configuration
def stream_case(entry)
    cfg = entry[:cfg]
    parts = ["ATS stream: cir = #{fmt_bps(cfg[:cir])}, cbs = #{cfg[:cbs]}"]
    parts << "mrt = #{cfg[:mrt]}" if (cfg[:mrt] != nil)
    parts << "and Verify SE" if (cfg[:verify_hsch_se] == true)
    parts << "multi-egress #{cfg[:eg_idx_list]}" if (cfg[:eg_idx_list])
    parts << "empty port_list" if (cfg[:all_ports])
    ig_idx = entry.dig(:chk, :traffic, :ig_idx)
    parts << "ingress idx #{ig_idx}" if (ig_idx != nil)
    entry.merge(txt: parts.join(', '), fun: -> (t) { stream_test_runner(t) })
end

# Burst test case: title and runner from the configuration
def burst_case(entry)
    cfg = entry[:cfg]
    txt = "ATS burst: #{cfg[:n]} x #{cfg[:size]} B, cir = #{fmt_bps(cfg[:cir])}, " \
          "cbs = #{cfg[:cbs]}, mrt = #{cfg[:mrt]}"
    entry.merge(txt: txt, fun: -> (t) { ats_burst_traffic(t[:cfg]) })
end

# IFLOW test case: title and runner from the configuration
def iflow_case(entry)
    cfg = entry[:cfg]
    parts = ["ats_id = #{cfg[:ats_id]}"]
    parts << "hqos_id = #{cfg[:hqos_id]}" if (cfg.key?(:hqos_id))
    entry.merge(txt: "IFLOW #{parts.join(', ')}", fun: -> (t) { iflow_test_runner(t) })
end

test_table =
[
    {
        txt: "ATS config check",
        fun: -> (t) { ats_config_check() }
    },
    {
        txt: "ATS rejected on HQoS port",
        fun: -> (t) { ats_rejected_on_hqos_port() }
    },

    stream_case({
        cfg: {ats_id: 0, cir: 250_000, cbs: 1_000, del: false, verify_hsch_se: true},
        chk: {lrdc: 8_192_000, e2fd: 4_000_000, traffic: {sec: 5, size: 64}},
    }),
    stream_case({
        cfg: {ats_id: 0, cir: 500_000, cbs: 8_000, del: true},
        chk: {lrdc: 4_096_000, e2fd: 16_000_000, traffic: {sec: 5, size: 64}},
    }),
    stream_case({
        cfg: {ats_id: 0, cir: 1_000_000, cbs: 8_000, del: false},
        chk: {lrdc: 2_048_000, e2fd: 8_000_000, traffic: {sec: 5, size: 64}},
    }),
    stream_case({
        cfg: {ats_id: 0, cir: 10_000_000, cbs: 10_000, del: true, verify_hsch_se: true, eg_idx_list: [1, 2, 3]},
        chk: {lrdc: 204_800, e2fd: 1_000_000, traffic: {sec: 5, size: 64, eg_idx_list: [1, 2, 3]}},
    }),
    stream_case({
        cfg: {ats_id: 1, cir: 100_000_000, cbs: 15_000, del: true},
        chk: {lrdc: 20_480, e2fd: 150_000, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 1, cir: 250_000_000, cbs: 10_000, del: true},
        chk: {lrdc: 8_192, e2fd: 40_000, traffic: {sec: 2, size: 64}},
    }),
    stream_case({
        cfg: {ats_id: 2, cir: 500_000_000, cbs: 50_000, mrt: 5_000_000, del: true},
        chk: {lrdc: 4_096, e2fd: 100_000, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 3, cir: 1_000_000_000, cbs: 10_000, del: true},
        chk: {lrdc: 2_048, e2fd: 10_000, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 4, cir: 2_800_000_000, cbs: 80_000, mrt: 10_000_000, del: false},
        chk: {lrdc: 731, e2fd: 28_571, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 5, cir: 20_000_000, cbs: 10_000, del: true},
        chk: {lrdc: 102_400, e2fd: 500_000, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 6, cir: 50_000_000, cbs: 10_000, del: true},
        chk: {lrdc: 40_960, e2fd: 200_000, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 7, cir: 200_000_000, cbs: 10_000, del: true, verify_hsch_se: true},
        chk: {lrdc: 10_240, e2fd: 50_000, traffic: {}},
    }),
    stream_case({
        cfg: {ats_id: 0, cir: 10_000_000, cbs: 10_000, del: true, verify_hsch_se: true, eg_idx_list: [0, 2, 3]},
        chk: {traffic: {ig_idx: 1, sec: 2, eg_idx_list: [0, 2, 3]}},
    }),
    stream_case({
        cfg: {ats_id: 1, cir: 10_000_000, cbs: 10_000, del: true, verify_hsch_se: true, eg_idx_list: [0, 1, 3]},
        chk: {traffic: {ig_idx: 2, sec: 2, eg_idx_list: [0, 1, 3]}},
    }),
    stream_case({
        cfg: {ats_id: 2, cir: 10_000_000, cbs: 10_000, del: true, verify_hsch_se: true, eg_idx_list: [0, 1, 2]},
        chk: {traffic: {ig_idx: 3, sec: 2, eg_idx_list: [0, 1, 2]}},
    }),
    stream_case({
        # Empty port_list: normal L2 forwarding, and the stream is shaped on every egress port
        cfg: {ats_id: 0, cir: 10_000_000, cbs: 10_000, del: true, all_ports: true, verify_hsch_se: true},
        chk: {traffic: {sec: 2, eg_idx_list: [1, 2, 3]}},
    }),

    burst_case({
        cfg: {cir: 10_000_000, cbs: 80_000, mrt: 2_000_000, size: 1000, n: 8},
    }),
    burst_case({
        cfg: {cir: 10_000_000, cbs: 80_000, mrt: 2_000_000, size: 1000, n: 200},
    }),
    burst_case({
        cfg: {cir: 10_000_000, cbs: 80_000, mrt: 8_000_000, size: 1000, n: 200},
    }),
    burst_case({
        cfg: {cir: 10_000_000, cbs: 400_000, mrt: 2_000_000, size: 1000, n: 200},
    }),
    burst_case({
        cfg: {cir: 1_000_000, cbs: 20_000, mrt: 2_000_000, size: 64, n: 200, tol: 5},
    }),
    burst_case({
        cfg: {cir: 10_000_000, cbs: 80_000, mrt: 1_000, size: 1000, n: 50},
    }),

    {
        txt: "ATS non-empty port_list restricts forwarding",
        fun: -> (t) { ats_fwd_restrict_test() }
    },
    {
        txt: "ATS follows the TSN PTP domain",
        fun: -> (t) { ats_ptp_domain_test() }
    },
    {
        txt: "ATS id out of range rejected",
        fun: -> (t) { ats_id_out_of_range() }
    },
    {
        txt: "ATS invalid parameters rejected",
        fun: -> (t) { ats_rejected_params() }
    },
    {
        txt: "ATS stream configured on all ports",
        fun: -> (t) { ats_all_ports_config() }
    },
    {
        txt: "Two ATS streams on one egress port",
        fun: -> (t) { two_streams_one_port() }
    },
    {
        txt: "ATS stream and normal traffic on one egress port",
        fun: -> (t) { ats_and_normal_one_port() }
    },
    {
        txt: "Flow without ATS not policed by ATS 0",
        fun: -> (t) { no_ats_flow_not_policed() }
    },
    {
        txt: "ATS disable restores normal path",
        fun: -> (t) { ats_disable_restores_normal() }
    },

    iflow_case({
        cfg: {ats_id: 3},
    }),

    # TODO: Add tests where ats_id aligns for ats-16/24/32 too.
    # So that we expect ats-8 = QGRP0, ats-16 = QGRP1, ats-24 = QGRP2, ats-32 = QGRP3

    iflow_case({
        cfg: {ats_id: 0xFF},
    }),
    iflow_case({
        cfg: {ats_id: 3, hqos_id: 5},
        chk: {cap_req: "HQOS"},
    }),
]

################################################
# Test Cases
################################################

# Testing ATS config
def ats_config_check
    ats_id = 0
    port_no = $ts.dut.port_list[0]

    t_i("Get default ATS conf for stream #{ats_id}")
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
    t_e("Default enable should be false") if (conf["enable"] != false)

    t_i("Enable ATS stream #{ats_id} on port #{port_no}")
    conf["enable"] = true
    conf["port_list"] = "#{port_no}"
    $ts.dut.call("mesa_ats_stream_set", ats_id, conf)

    t_i("Read back and verify enable is true")
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
    t_e("Enable should be true after set") if (conf["enable"] != true)

    t_i("Disable ATS stream #{ats_id}")
    conf["enable"] = false
    $ts.dut.call("mesa_ats_stream_set", ats_id, conf)

    t_i("Read back and verify enable is false")
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
    t_e("Enable should be false after disable") if (conf["enable"] != false)
end

# Testing ATS must be rejected on a port in HQoS mode
def ats_rejected_on_hqos_port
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

        t_i("An empty port_list includes the HQoS port")
        conf["port_list"] = ""
        $ts.dut.call_err("mesa_ats_stream_set", ats_id, conf)

        t_i("Disable is allowed on the HQoS port")
        conf["enable"] = false
        conf["port_list"] = "#{port_no}"
        $ts.dut.call("mesa_ats_stream_set", ats_id, conf)
    ensure
        t_i("Restore port #{port_no} to Normal mode")
        $ts.dut.call("mesa_hqos_port_conf_set", port_no,
                     { "sch_mode" => "MESA_HQOS_SCH_MODE_NORMAL" })
    end
end

# A non-empty port_list forwards the stream only to those ports
def ats_fwd_restrict_test
    ats_all_disable()
    others = [$ts.dut.port_list[2], $ts.dut.port_list[3]]
    ats_stream_set({ats_id: 0, cir: 10_000_000, cbs: 10_000})
    $ts.dut.call("mesa_port_counters_clear", $ts.dut.port_list[1])
    others.each { |port| $ts.dut.call("mesa_port_counters_clear", port) }

    ats_stream_traffic({ats_id: 0, cir: 10_000_000}, {traffic: {sec: 2}})

    tx = $ts.dut.call("mesa_port_counters_get", $ts.dut.port_list[1])["rmon"]["tx_etherStatsPkts"]
    others.each do |port|
        other = $ts.dut.call("mesa_port_counters_get", port)["rmon"]["tx_etherStatsPkts"]
        t_i("Port #{port} (not in port_list) sent #{other} frames, port #{$ts.dut.port_list[1]} sent #{tx}")
        t_e("Port #{port} is not in port_list, but sent #{other} frames") if (other * 100 > tx)
    end
    ats_all_disable()
end

# ATS uses the TSN PTP domain, and works in every domain
def ats_ptp_domain_test
    begin
        cap_get("TS_DOMAIN_CNT").times do |domain|
            ats_ptp_domain(domain)
            got = ats_common_ptp_domain()
            t_e("ATS_COMMON_CFG.PTP_DOMAIN should be #{domain}, got #{got}") if (got != domain)
            ats_burst_traffic({cir: 10_000_000, cbs: 80_000, mrt: 2_000_000, size: 1000, n: 200})
        end
    ensure
        ats_ptp_domain(0)
    end
end

# The first ats_id after the supported number of streams must be rejected
def ats_id_out_of_range
    cnt = cap_get("ATS_CNT")
    t_i("ATS_CNT = #{cnt}")
    $ts.dut.call_err("mesa_ats_stream_get", cnt)
    conf = $ts.dut.call("mesa_ats_stream_get", 0)
    conf["enable"] = true
    conf["port_list"] = "#{$ts.dut.port_list[1]}"
    $ts.dut.call_err("mesa_ats_stream_set", cnt, conf)

    iflow_id = $ts.dut.call("mesa_iflow_alloc")
    [cnt, 64].each do |ats_id|
        t_i("IFLOW ats_id #{ats_id} must be rejected")
        iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
        iflow["ats_id"] = ats_id
        $ts.dut.call_err("mesa_iflow_conf_set", iflow_id, iflow)
    end
    iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
    t_e("IFLOW ats_id should still be 0xFF, got #{iflow["ats_id"]}") if (iflow["ats_id"] != 0xFF)
    $ts.dut.call("mesa_iflow_free", iflow_id)
end

# Invalid parameters are rejected, and the stream keeps its previous configuration
def ats_rejected_params
    ats_id = 0
    ats_all_disable()
    [{cir: 10_000_000, cbs: 80_000, mrt: 16_777_216}, {cir: 100_000, cbs: 8_000, mrt: 2_000_000}].each do |p|
        conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
        conf["enable"] = true
        conf["port_list"] = "#{$ts.dut.port_list[1]}"
        conf["cir"] = p[:cir]
        conf["cbs"] = p[:cbs]
        conf["max_residence_time"] = p[:mrt]
        t_i("Set must be rejected: cir=#{p[:cir]} cbs=#{p[:cbs]} mrt=#{p[:mrt]}")
        $ts.dut.call_err("mesa_ats_stream_set", ats_id, conf)

        conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
        t_e("Rejected set: stream should stay disabled") if (conf["enable"])
        t_e("Rejected set: ATS_CFG.ENABLE should be 0") if (ats_regs_get(ats_id)["ATS_CFG"] & 0x1 != 0)
    end
end

# One ATS stream on every front port, including the loop ports without PC traffic
def ats_all_ports_config
    ats_all_disable()
    ports = ($ts.dut.port_list + ($ts.dut.looped_port_list || [])).sort
    t_i("ATS stream 0 on ports #{ports}")

    conf = $ts.dut.call("mesa_ats_stream_get", 0)
    conf["enable"] = true
    conf["port_list"] = ports.join(",")
    conf["cir"] = 10_000_000
    conf["cbs"] = 10_000
    conf["max_residence_time"] = 2_000_000
    conf["gap_val"] = 20
    $ts.dut.call("mesa_ats_stream_set", 0, conf)

    got = $ts.dut.call("mesa_ats_stream_get", 0)["port_list"].to_s.split(",").map(&:to_i).sort
    t_e("port_list: expected #{ports}, got #{got}") if (got != ports)

    ports.each { |port| ats_verify_hsch_se(port) }
    ats_all_disable()
end

# Two ATS streams on one egress port must be shaped independently
def two_streams_one_port
    ats_all_disable()
    ats_stream_set({ats_id: 0, cir: 10_000_000, cbs: 10_000})
    ats_stream_set({ats_id: 1, cir: 50_000_000, cbs: 10_000})
    ats_verify_hsch_se($ts.dut.port_list[1])
    ats_multi_traffic([{ig_idx: 0, iflow_ats_id: 0, pcp: 0, erate: 10_000_000, ats_drops: :some},
                       {ig_idx: 2, iflow_ats_id: 1, pcp: 1, erate: 50_000_000, ats_drops: :some}], 1, 1000, 2)
    ats_all_disable()
end

# An ATS stream and normal traffic share one egress port without starving each other
def ats_and_normal_one_port
    ats_all_disable()
    ats_stream_set({ats_id: 0, cir: 10_000_000, cbs: 10_000})
    ats_multi_traffic([{ig_idx: 0, iflow_ats_id: 0, pcp: 0, erate: 10_000_000, ats_drops: :some},
                       {ig_idx: 2, pcp: 1, erate: 990_000_000, ats_drops: :none}], 1, 1000, 2)
    ats_all_disable()
end

# A flow without ATS must not be policed by ATS instance 0 (TSN_ATSID defaults to 0)
def no_ats_flow_not_policed
    ats_all_disable()
    ats_stream_set({ats_id: 0, cir: 10_000_000, cbs: 10_000})
    ats_multi_traffic([{ig_idx: 0, iflow_ats_id: 0xFF, pcp: 0, erate: 1_000_000_000, ats_drops: :none}], 1, 1000, 2)
    ats_all_disable()
end

# Disabling the last ATS stream restores the normal queue path on the egress port
def ats_disable_restores_normal
    ats_all_disable()
    port = $ts.dut.port_list[1]
    ats_stream_set({ats_id: 0, cir: 10_000_000, cbs: 10_000})
    ats_verify_hsch_se(port)
    ats_all_disable()

    h = ats_hsch_get(port)
    if (h != nil)
        t_i("Port #{port} after disable: QGRP #{h[:qgrp]} -> VPORT #{h[:qvport]}, QSHP=#{h[:qmin]}..#{h[:qmax]}")
        t_e("ATS QGRP should be released after disable, got #{h[:qgrp]}") if (h[:qgrp] != 0)
        t_e("Port #{port}: queue shapers should be released, got #{h[:qmin]}..#{h[:qmax]}") if (h[:qmax] >= h[:qmin])
    end

    ats_multi_traffic([{ig_idx: 0, iflow_ats_id: 0, pcp: 0, erate: 1_000_000_000, ats_drops: :none}], 1, 1000, 2)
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

    vce_id = 1000 + ats_id
    vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
    vce["id"] = vce_id
    vce["key"]["port_list"] = "#{ingress_port}"
    vce["action"]["flow_id"] = iflow_id
    $ts.dut.call("mesa_vce_add", 0, vce)

    # Verify CLM-B action: expect isdx_sel=1, isdx_val=iflow_id, cosid_ena=1, cosid_val=ats_id%8.
    # t_i("CLM-B actions (expect isdx_sel=1, isdx_val=#{iflow_id}, cosid_ena=1, cosid_val=#{ats_id % 8} for ats_id=#{ats_id}):")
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
            $ts.dut.call("mesa_ats_port_counters_clear", ingress_port)
            t_i("ATS traffic: ats_id=#{ats_id} eg_idx=#{eg_idx} (port #{egress_port}) " \
                "cir=#{fmt_bps(cir)} erate=#{fmt_bps(erate)} size=#{size} sec=#{sec} data_rate=#{data_rate}")
            check_rate({ig: [ig_idx], eg: eg_idx, size: size, sec: sec,
                        erate: [erate], etolerance: [etolerance], data_rate: data_rate})
            discards = $ts.dut.call("mesa_port_counters_get", ingress_port)["bridge"]["dot1dTpPortInDiscards"]
            ats_drops = ats_port_drops(ingress_port)
            t_i("ATS discards (ingress port #{ingress_port}, eg #{egress_port}): " \
                "dot1dTpPortInDiscards=#{discards} ATS discarded_frames=#{ats_drops}")
            t_e("ATS discarded_frames should count the excess traffic, got 0") if (cir < 1_000_000_000 && ats_drops == 0)
            t_e("ATS discarded_frames #{ats_drops} > dot1dTpPortInDiscards #{discards}") if (ats_drops > discards)
        end
    ensure
        $ts.dut.call("mesa_vce_del", vce_id)
        $ts.dut.call("mesa_iflow_free", iflow_id)
    end
end

# Run several ingress streams to one egress port, each one optionally through an ATS stream.
# Streams are told apart by PCP, so the egress port is made C-tagged for the duration.
def ats_multi_traffic(streams, eg_idx, size, sec)
    egress_port = $ts.dut.port_list[eg_idx]
    vlan_conf = $ts.dut.call("mesa_vlan_port_conf_get", egress_port)
    c = vlan_conf.dup
    c["port_type"] = "MESA_VLAN_PORT_TYPE_C"
    c["untagged_vid"] = 0
    $ts.dut.call("mesa_vlan_port_conf_set", egress_port, c)

    vce_ids = []
    iflow_ids = []
    begin
        streams.each_with_index do |s, i|
            ingress_port = $ts.dut.port_list[s[:ig_idx]]
            $ts.dut.run("mesa-cmd port flow control #{ingress_port + 1} disable")
            next if (!s.key?(:iflow_ats_id))

            iflow_id = $ts.dut.call("mesa_iflow_alloc")
            iflow_ids << iflow_id
            iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
            iflow["ats_id"] = s[:iflow_ats_id]
            $ts.dut.call("mesa_iflow_conf_set", iflow_id, iflow)

            vce_id = 2000 + i
            vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
            vce["id"] = vce_id
            vce["key"]["port_list"] = "#{ingress_port}"
            vce["action"]["flow_id"] = iflow_id
            $ts.dut.call("mesa_vce_add", 0, vce)
            vce_ids << vce_id
        end
        sleep(2)

        streams.each { |s| $ts.dut.call("mesa_ats_port_counters_clear", $ts.dut.port_list[s[:ig_idx]]) }
        streams.each do |s|
            t_i("Stream: ingress port #{$ts.dut.port_list[s[:ig_idx]]} pcp #{s[:pcp]} " \
                "iflow ats_id #{s.fetch(:iflow_ats_id, "-")} expected #{fmt_bps(s[:erate])}")
        end
        check_rate({ig: streams.map { |s| s[:ig_idx] }, eg: eg_idx, size: size, sec: sec,
                    pcp: streams.map { |s| s[:pcp] }, erate: streams.map { |s| s[:erate] },
                    etolerance: streams.map { |s| s.fetch(:etolerance, 5) }})

        streams.each do |s|
            port = $ts.dut.port_list[s[:ig_idx]]
            drops = ats_port_drops(port)
            t_i("Ingress port #{port}: ATS discarded_frames=#{drops}")
            t_e("Ingress port #{port}: expected ATS discards, got 0") if (s[:ats_drops] == :some && drops == 0)
            t_e("Ingress port #{port}: expected no ATS discards, got #{drops}") if (s[:ats_drops] == :none && drops != 0)
        end
    ensure
        vce_ids.each { |id| $ts.dut.call("mesa_vce_del", id) }
        iflow_ids.each { |id| $ts.dut.call("mesa_iflow_free", id) }
        $ts.dut.call("mesa_vlan_port_conf_set", egress_port, vlan_conf)
    end
end

# Frames of a line-rate burst that pass ATS, per the 802.1Qcr ProcessFrame() with a full bucket
def ats_burst_expected(n, size, cir, cbs, mrt)
    len = (size + 20) * 8
    pass = 0
    n.times do |k|
        arrival = k * len / 1e9
        eligibility = [arrival, ((pass + 1) * len - cbs).to_f / cir].max
        pass += 1 if (eligibility <= arrival + mrt / 1e9)
    end
    pass
end

# Send a line-rate burst of n frames from the PC port of ingress index ig_idx
def ats_send_burst(ig_idx, size, n)
    $ts.pc.run("sudo ef tx #{$ts.pc.p[ig_idx]} rep #{n} eth dmac 00:00:00:00:01:01 smac 00:00:00:00:01:10 " \
               "data pattern cnt #{size - 18}")
    sleep(1)
end

# Send a line-rate burst through an ATS stream and check how many frames pass
def ats_burst_traffic(cfg)
    cir, cbs, mrt, size, n = cfg.values_at(:cir, :cbs, :mrt, :size, :n)
    ingress_port = $ts.dut.port_list[0]
    egress_port = $ts.dut.port_list[1]
    expected = ats_burst_expected(n, size, cir, cbs, mrt)
    t_i("Burst of #{n} frames: #{expected} expected to pass, #{n - expected} to be discarded")

    rate_lock = rate_lock_acquire
    return if (rate_lock == nil)
    iflow_id = nil
    vce_added = false
    begin
        ats_all_disable()
        ats_stream_set({ats_id: 0, cir: cir, cbs: cbs, mrt: mrt})
        $ts.dut.run("mesa-cmd port flow control #{ingress_port + 1} disable")

        iflow_id = $ts.dut.call("mesa_iflow_alloc")
        iflow = $ts.dut.call("mesa_iflow_conf_get", iflow_id)
        iflow["ats_id"] = 0
        $ts.dut.call("mesa_iflow_conf_set", iflow_id, iflow)

        vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
        vce["id"] = 3000
        vce["key"]["port_list"] = "#{ingress_port}"
        vce["action"]["flow_id"] = iflow_id
        $ts.dut.call("mesa_vce_add", 0, vce)
        vce_added = true

        t_i("Warm up with one burst, then let the bucket fill")
        ats_send_burst(0, size, n)

        $ts.dut.call("mesa_port_counters_clear", ingress_port)
        sleep(1)
        idle = $ts.dut.call("mesa_port_counters_get", ingress_port)["rmon"]["rx_etherStatsPkts"]
        if (idle > 2)
            t_e("Ingress port #{ingress_port} is not idle: #{idle} frames in 1 s from another traffic source on #{$ts.pc.p[0]}")
            return
        end

        [ingress_port, egress_port].each { |port| $ts.dut.call("mesa_port_counters_clear", port) }
        $ts.dut.call("mesa_ats_port_counters_clear", ingress_port)
        ats_send_burst(0, size, n)

        drops = ats_port_drops(ingress_port)
        rx = $ts.dut.call("mesa_port_counters_get", ingress_port)["rmon"]["rx_etherStatsPkts"]
        tx = $ts.dut.call("mesa_port_counters_get", egress_port)["rmon"]["tx_etherStatsPkts"]
        tol = cfg.fetch(:tol, 3)
        t_i("Ingress port #{ingress_port} rx #{rx}, ATS discarded #{drops}, egress port #{egress_port} tx #{tx} " \
            "(expected #{expected} +/- #{tol})")

        t_e("Ingress port #{ingress_port} received #{rx} frames, expected #{n}") if (rx < n)
        t_e("Egress port #{egress_port} sent #{tx} frames, expected #{expected} +/- #{tol}") if ((tx - expected).abs > tol)
        t_e("ATS discarded #{drops} frames, expected #{n - expected} +/- #{tol}") if ((drops - (n - expected)).abs > tol)
        t_e("ATS discarded #{drops} frames, but rx - tx = #{rx - tx}") if ((drops - (rx - tx)).abs > tol)
    ensure
        rate_lock_release(rate_lock)
        $ts.dut.call("mesa_vce_del", 3000) if (vce_added)
        $ts.dut.call("mesa_iflow_free", iflow_id) if (iflow_id != nil)
        ats_all_disable()
    end
end

# Set the TSN PTP domain, used by TAS, PSFP and ATS
def ats_ptp_domain(domain)
    t_i("Set the TSN PTP domain to #{domain}")
    ts_conf = $ts.dut.call("mesa_ts_conf_get")
    ts_conf["tsn_domain"] = domain
    $ts.dut.call("mesa_ts_conf_set", ts_conf)
end

# PTP_DOMAIN field of ANA_AC:ATS_ACCESS:ATS_COMMON_CFG, from 'deb api ats act 3'
def ats_common_ptp_domain
    out = $ts.dut.run("mesa-cmd deb api ats act 3")[:out]
    line = out.lines.find { |l| l.include?("ATS_COMMON_CFG") }
    if (line.nil?)
        t_e("No ATS_COMMON_CFG line in 'deb api ats act 3' output")
        return nil
    end
    line[/0x([0-9a-fA-F]{8})\s*$/, 1].to_i(16) & 0x3
end

# ATS per-ID register values from 'deb api ats act 2'
def ats_regs_get(ats_id)
    out = $ts.dut.run("mesa-cmd deb api ats act 2")[:out]
    regs = {}
    ["ATS_CFG", "ATS_LRDC_CFG", "ATS_E2FD_CFG", "ATS_MAX_RES_CFG"].each do |name|
        line = out.lines.find { |l| l =~ /\b#{name}_#{ats_id}\s/ }
        t_e("No #{name}_#{ats_id} line in 'deb api ats act 2' output") if (line.nil?)
        regs[name] = line.nil? ? 0 : line[/0x([0-9a-fA-F]{8})\s*$/, 1].to_i(16)
    end
    regs
end

# ATS discarded frames counted on an ingress port
def ats_port_drops(port)
    $ts.dut.call("mesa_ats_port_counters_get", port)["discarded_frames"]
end

# Read the ATS QMAP/HSCH state of one port from 'deb api ats act 5'
def ats_hsch_get(port)
    out = $ts.dut.run("mesa-cmd deb api ats act 5")[:out]

    # Columns: PORT CPORT SE VPORT QVPORT QOS_SEL QOS_SIZE QSHP_MIN QSHP_MAX NEXT_LAYER NEXT_IDX NEXT_INP
    line = out.lines.find { |l| l =~ /^\s*#{port}(\s+\d+){11}\s*$/ }
    if (line.nil?)
        t_e("Port #{port}: no matching line in 'deb api ats act 5' output")
        return nil
    end
    keys = [:cp, :se, :vport, :qvport, :qsel, :qsize, :qmin, :qmax, :nlayer, :nidx, :ninp]
    h = keys.zip(line.split[1..].map(&:to_i)).to_h
    h[:qgrp] = out[/ATS QGRP: (\d+)/, 1].to_i
    h
end

# Check if ATS stream goes into correct SE
def ats_verify_hsch_se(port)
    h = ats_hsch_get(port)
    return if (h.nil?)

    cp, se, vport, qvport, qsel, qsize, qmin, qmax, nlayer, nidx, ninp = h.values_at(:cp, :se, :vport, :qvport, :qsel, :qsize, :qmin, :qmax, :nlayer, :nidx, :ninp)
    expected_se = 640 + cp + (cp / 3)

    t_i("Port #{port} (chip #{cp}): SE=#{se} VPORT=#{vport} QGRP->VPORT=#{qvport} QOS_SEL=#{qsel} " \
        "QOS_SIZE=#{qsize} QSHP=#{qmin}..#{qmax} NEXT=#{nlayer}/#{nidx}/#{ninp}")

    t_e("Port #{port}: expected SE=#{expected_se}, got #{se}") if (se != expected_se)
    t_e("Port #{port}: ATS QGRP should map to VPORT #{vport}, got #{qvport}") if (qvport != vport)
    t_e("Port #{port}: expected QOS_SEL=1 (COSID), got #{qsel}") if (qsel != 1)
    t_e("Port #{port}: expected QOS_SIZE=0, got #{qsize}") if (qsize != 0)
    t_e("Port #{port}: expected queue shapers 0..7, got #{qmin}..#{qmax}") if (qmin != 0 || qmax != 7)
    t_e("Port #{port}: ATS L0 should go to L2 (NEXT_LAYER=1), got #{nlayer}") if (nlayer != 1)
    t_e("Port #{port}: expected NEXT_IDX=#{cp} (L2 SE = chip port), got #{nidx}") if (nidx != cp)
end

# ATS stream create
def ats_stream_set(cfg)
    ats_id = fld_get(cfg, :ats_id)
    conf = $ts.dut.call("mesa_ats_stream_get", ats_id)

    eg_idx_list = fld_get(cfg, :eg_idx_list, nil)
    ports = eg_idx_list ?
                eg_idx_list.map { |i| $ts.dut.port_list[i] } :
                [fld_get(cfg, :port_no, $ts.dut.port_list[1])]
    ports = [] if (fld_get(cfg, :all_ports, false))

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

    t_e("cir: expected #{fld_get(cfg, :cir)}, got #{conf["cir"]}") if (conf["cir"] != fld_get(cfg, :cir))
    t_e("cbs: expected #{fld_get(cfg, :cbs)}, got #{conf["cbs"]}") if (conf["cbs"] != fld_get(cfg, :cbs))

    regs = ats_regs_get(ats_id)
    if (chk.key?(:lrdc))
        lrdc_expected = fld_get(chk, :lrdc)
        lrdc = regs["ATS_LRDC_CFG"] & 0x7FFFFF
        t_e("LRDC: expected #{lrdc_expected}, got #{lrdc}") if (lrdc != lrdc_expected)
    end

    if (chk.key?(:e2fd))
        e2fd_expected = fld_get(chk, :e2fd)
        e2fd = regs["ATS_E2FD_CFG"] & 0x1FFFFFFF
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
        regs = ats_regs_get(ats_id)
        t_e("After del: ATS_CFG.ENABLE should be 0") if (regs["ATS_CFG"] & 0x1 != 0)
        t_e("After del: LRDC should be 0, got #{regs["ATS_LRDC_CFG"]}") if (regs["ATS_LRDC_CFG"] != 0)
        t_e("After del: E2FD should be 0, got #{regs["ATS_E2FD_CFG"]}") if (regs["ATS_E2FD_CFG"] != 0)
    end
end

# Disable all ATS streams
def ats_all_disable
    cap_get("ATS_CNT").times do |ats_id|
        conf = $ts.dut.call("mesa_ats_stream_get", ats_id)
        next if (!conf["enable"])
        conf["enable"] = false
        $ts.dut.call("mesa_ats_stream_set", ats_id, conf)
    end
end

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
    begin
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
    ensure
        $ts.dut.call("mesa_iflow_free", iflow_id)
    end
end

def test_runner(t)
    fun = fld_get(t, :fun, nil)

    fun.call(t) if (fun != nil)
end

# Run all or selected test
sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    rep = fld_get(t, :rep, 1)
    rep.times do |i|
        txt = (rep == 1) ? t[:txt] : "#{t[:txt]} (#{i + 1}/#{rep})"
        test(txt) do
            test_runner(t)
        end
    end
end

################################################
# Test Dump & Summary
################################################

# Dump
# $ts.dut.run("mesa-cmd deb api ats")

test_summary()
