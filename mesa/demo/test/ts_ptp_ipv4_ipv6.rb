#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_4x", {}, "")

cfg = { cap_array: ["PACKET_INJ_ENCAP", "PACKET_TX_IFH_SIZE"] }
cap_check_ts(cfg)
loop_pair_check()

$vlan = 100
$port0 = 0
$port1 = 1
$npi_port = 2
$cpu_queue = 7
$acl_id = 1

################################################
# Test Table
################################################

test_table =
[
    {
        txt: "ORIGIN-TIMESTAMP SYNC and REQUEST check (ipv4)",
        cfg: -> () { {ip: "ipv4"} },
        fun: -> (t) { c = t[:cfg].call; ptp_origin_timestamp_test(c[:ip]) }
    },
    {
        txt: "ONE-STEP REQUEST correction field check (ipv4)",
        cfg: -> () { {ip: "ipv4"} },
        fun: -> (t) { c = t[:cfg].call; ptp_one_step_request_test(c[:ip]) }
    },
    {
        txt: "ONE-STEP SYNC through switch correction field check (ipv4)",
        cfg: -> () { {ip: "ipv4"} },
        chk: {
            max_corr: { default: 3160, family: { "LAN966X" => 3400 } },
            max_corr_phy_offset: 740
        },
        fun: -> (t) { c = t[:cfg].call; ptp_switch_one_step_test(c[:ip], t[:chk]) }
    },
    {
        txt: "ORIGIN-TIMESTAMP SYNC and REQUEST check (ipv6)",
        cfg: -> () { {ip: "ipv6"} },
        fun: -> (t) { c = t[:cfg].call; ptp_origin_timestamp_test(c[:ip]) }
    },
    {
        txt: "ONE-STEP REQUEST correction field check (ipv6)",
        cfg: -> () { {ip: "ipv6"} },
        fun: -> (t) { c = t[:cfg].call; ptp_one_step_request_test(c[:ip]) }
    },
    {
        txt: "ONE-STEP SYNC through switch correction field check (ipv6)",
        cfg: -> () { {ip: "ipv6"} },
        chk: {
            max_corr: { default: 3160, family: { "LAN966X" => 3400 } },
            max_corr_phy_offset: 940
        },
        fun: -> (t) { c = t[:cfg].call; ptp_switch_one_step_test(c[:ip], t[:chk]) }
    },
]

################################################
# General/Helper Functions
################################################

def ptp_domain_tod_set(seconds, domain)
    ts_operation_mode_update($ts.dut.port_list[$port0], domain: domain)
    ts_tod_set(domain, nil, seconds: seconds, nanoseconds: 0)
end

# Transmit a PTP frame through the NPI port and return the PTP fields captured on port0.
def ptp_frame_tx_fields(ip, ptp_act, ptp_ts, pdu)
    p = ts_ptp_offsets(ip)
    time_a = Time.now()

    frameHdrTx = frame_create("00:02:03:04:05:06", "00:08:09:0a:0b:0c", "#{ip} udp")
    frametx = tx_ifh_create($ts.dut.port_list[$port0], ptp_act, ptp_ts, 0, 0, ip) + frameHdrTx.dup + pdu

    frame_cfg = { frame: frametx, port: $npi_port, capture_size: p[:size], port0: $port0, port1: $port1, npi_port: $npi_port }
    frame_tx(frame_cfg)
    time_b = Time.now()

    data = ts_capture_bytes($port0)
    return nil if data.nil?
    t_i("data #{data}")

    origin = ts_origin_ts(data, p[:off])
    {
        corr: ts_cf_ns(data, p[:off]),
        origin_sec: origin[:sec],
        origin_nsec: origin[:nsec],
        origin_f: origin[:f],
        execution: time_b - time_a
    }
end

# Origin is the live TOD written by HW, so its upper bound must track the
# measured console round trip, not a fixed window.
def ptp_origin_check(name, r, seconds)
    tolerance_s = 0.5

    t_i("#{name} origin_f #{r[:origin_f]}")
    t_i("#{name} execution #{r[:execution]}  tolerance_s #{tolerance_s}")
    if ((r[:origin_f] > (seconds + r[:execution] + tolerance_s)) || (r[:origin_f] < seconds))
        t_e("#{name}: origin not as expected.  origin_sec #{r[:origin_sec]}  origin_nsec #{r[:origin_nsec]}")
    end
end

################################################
# Test Section
################################################

test "test_conf" do
    ts_conf_base()
    ts_npi_setup($npi_port, $cpu_queue)
    ts_vlan_unaware_setup([$ts.dut.port_list[$port0], $ts.dut.port_list[$port1]], $vlan)

    # Ports backed by a PHY add delay to the one-step correction
    $phy_ports = [$port0, $port1].any? { |i| $ts.dut.try_ignore("meba_phy_status_poll", $ts.dut.port_list[i]) != nil }
    t_i("phy_ports #{$phy_ports}")
end

def ptp_origin_timestamp_test(ip)
    seconds = 10
    domain = 0
    requestClockId = 0xAABBCCDDEEFFAABB
    requestPortNumber = 0xABCD

    # SYNC frame carrying the origin timestamp of the sequence action
    ptp_domain_tod_set(seconds, domain)
    r = ptp_frame_tx_fields(ip, "MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP_SEQ", 0xFEFEFEFE0000, sync_pdu_create())
    ptp_origin_check("SYNC", r, seconds) if (r != nil)

    # REQUEST frame carrying both the origin timestamp and the correction field
    ptp_domain_tod_set(seconds, domain)
    r = ptp_frame_tx_fields(ip, "MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP", 0xFEFEFEFE0000, request_pdu_create(requestClockId, requestPortNumber))
    return if (r == nil)

    t_i("REQUEST nano_correction #{r[:corr]}")
    ts_window_check(r[:corr], (300..1000), "REQUEST: correction not as expected")
    ptp_origin_check("REQUEST", r, seconds)
end

def ptp_one_step_request_test(ip)
    seconds = 10
    domain = 0
    requestClockId = 0xAABBCCDDEEFFAABB
    requestPortNumber = 0xABCD
    ptp_domain_tod_set(seconds, domain)

    r = ptp_frame_tx_fields(ip, "MESA_PACKET_PTP_ACTION_ONE_STEP", (seconds * 1_000_000_000) << 16, request_pdu_create(requestClockId, requestPortNumber))
    return if (r == nil)

    # Correction is the live TOD minus the fixed IFH timestamp, so its expected
    # value must track the measured console round trip, not a fixed window.
    execution = r[:execution]
    expected_ns = execution * 1_000_000_000
    tolerance_ns = 500_000_000
    floor_ns = 300

    t_i("nano_correction #{r[:corr]}")
    t_i("origin_f #{r[:origin_f]}")
    t_i("execution #{execution}  expected_ns #{expected_ns}  tolerance_ns #{tolerance_ns}")
    ts_window_check(r[:corr], (floor_ns..(expected_ns + tolerance_ns)), "Correction not as expected")
    if (r[:origin_f] != 0)
        t_e("Origin not as expected.  origin_sec #{r[:origin_sec]}  origin_nsec #{r[:origin_nsec]}")
    end
end

def ptp_switch_one_step_test(ip, chk)
    max_corr = ts_window_lookup(fld_get(chk, :max_corr, 3160))
    max_corr += fld_get(chk, :max_corr_phy_offset, 0) if $phy_ports
    t_i("max_corr #{max_corr}")

    type = (ip == "ipv4") ? "MESA_ACE_TYPE_IPV4" : "MESA_ACE_TYPE_IPV6"
    ts_acl_ptp_action_set("MESA_ACL_PTP_ACTION_ONE_STEP", port: $ts.dut.port_list[$port0], type: type, id: $acl_id)

    lowest_corr_none,range = nano_corr_lowest_measure(ip: ip, port0: $port0, port1: $port1)
    ts_window_check(lowest_corr_none, (0..max_corr), "Unexpected correction field including egress delay.")
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
