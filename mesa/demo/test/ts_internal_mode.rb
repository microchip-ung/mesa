#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_2x", {}, "", "loop")

cfg = { cap_array: ["PACKET_TX_IFH_SIZE"] }
cap_check_ts(cfg)

loop_pair_check()
$loop_port0 = $ts.dut.looped_port_list[0]
$loop_port1 = $ts.dut.looped_port_list[1]

$port0 = 0
$npi_port = 1
$port1 = 2
$cpu_queue = 7
$vlan = 100

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "PCH Operation Mode - Default",
        cfg: nil,
        chk: { port_id: 0, tx_mode: 0, rx_mode: 0, err_mode: 3 },
        fun: -> (t) { pch_operation_mode_test(t[:cfg], t[:chk]) }
    },
    {
        txt: "PCH Operation Mode - Encrypt Bit / 28-4",
        cfg: { tx_pch_mode: "MESA_TS_PCH_TX_MODE_ENCRYPT_BIT", rx_pch_mode: "MESA_TS_PCH_RX_MODE_28_4", pch_port_id: 0x05 },
        chk: { port_id: 0x05, tx_mode: 2, rx_mode: 2, err_mode: 3 },
        fun: -> (t) { pch_operation_mode_test(t[:cfg], t[:chk]) }
    },
    {
        txt: "PCH Operation Mode - Encrypt Bit Invert SMAC / 16-16",
        cfg: { tx_pch_mode: "MESA_TS_PCH_TX_MODE_ENCRYPT_BIT_INVERT_SMAC", rx_pch_mode: "MESA_TS_PCH_RX_MODE_16_16", pch_port_id: 0x0A },
        chk: { port_id: 0x0A, tx_mode: 3, rx_mode: 4, err_mode: 3 },
        fun: -> (t) { pch_operation_mode_test(t[:cfg], t[:chk]) }
    },
    {
        txt: "PCH Operation Mode - Disabled",
        cfg: { tx_pch_mode: "MESA_TS_PCH_TX_MODE_NONE", rx_pch_mode: "MESA_TS_PCH_RX_MODE_NONE", pch_port_id: 0 },
        chk: { port_id: 0, tx_mode: 0, rx_mode: 0, err_mode: 3 },
        fun: -> (t) { pch_operation_mode_test(t[:cfg], t[:chk]) }
    },
    {
        txt: "Internal Mode - Ingress Node",
        cfg: { port_internal: $ts.dut.port_list[$port0], port_none: $loop_port1, header_rsv: 0 },
        chk: -> (data, tod_nano_tx, header_rsv) { check_reserved2_field(data, tod_nano_tx) },
        fun: -> (t) { tod_internal_mode_test(t[:cfg], t[:chk]) }
    },
    {
        txt: "Internal Mode - Egress Node",
        cfg: { port_internal: $loop_port1, port_none: $ts.dut.port_list[$port0], header_rsv: 35_000_000 },
        chk: -> (data, tod_nano_tx, header_rsv) { check_correction_field(data, tod_nano_tx, header_rsv) },
        fun: -> (t) { tod_internal_mode_test(t[:cfg], t[:chk]) }
    },
]

################################################
# General/Helper Functions
################################################

def check_pch_cfg(pch, port_id_chk, tx_mode_chk, rx_mode_chk, err_mode_chk)
    chk = { port_id: port_id_chk, tx_mode: tx_mode_chk, rx_mode: rx_mode_chk, err_mode: err_mode_chk }
    t_i("check_pch_cfg")
    chk.each do |key, expect|
        t_e("Unexpected #{key} #{pch[key]}  #{key}_chk #{expect}") if (pch[key] != expect)
    end
end

def check_ts_diff(diff, err_msg)
    win = ts_window_lookup(TS_INTERNAL_DIFF_WIN)
    ts_window_check(diff, (win.first..(win.last + ($t1_rx_latency || 0))), err_msg)
end

# Forcing the port mode restarts the loop link: wait for it to drop and come back, PHY ports via the PHY, others via forwarding
def wait_loop_ports_up
    ports = [$loop_port0, $loop_port1]
    phy_ports = ports.select { |p| $ts.dut.try_ignore("meba_phy_status_poll", p) != nil }
    ts_begin = Time.now
    while (Time.now - ts_begin) < 5
        break if phy_ports.empty? || phy_ports.any? { |p| $ts.dut.call("meba_phy_status_poll", p)["link"] != true }
        sleep(0.2)
    end

    # The forwarding state lags the PHY, so a stale "up" is only trusted once the PHY link is back
    ts_begin = Time.now
    while (Time.now - ts_begin) < 20
        return if ports.all? { |p| (!phy_ports.include?(p) || $ts.dut.call("meba_phy_status_poll", p)["link"] == true) && $ts.dut.call("mesa_port_state_get", p) }
        sleep(0.2)
    end
    t_e("Loop ports did not come back up")
end

def transmit_sync_frame(ts_id, header_rsv)
    frame_hdr = frame_create("00:02:03:04:05:06", "00:08:09:0a:0b:0c")
    frame = tx_ifh_create($loop_port0, "MESA_PACKET_PTP_ACTION_TWO_STEP", ts_id << 16) + frame_hdr.dup + sync_pdu_create(header_rsv)

    # Reset TOD to zero right before transmitting, after the frame is already built, so none of
    # the frame-build RPC round trips land in the reset-to-TX window and inflate/skew it.
    ts_tod_set(nil, nil, seconds: 0, nanoseconds: 0)
    tod_ret = ts_tod_get()

    frame_cfg = { frame: frame, port: $npi_port, capture_size: 60, port0: $port0, port1: $port1, npi_port: $npi_port }
    frame_tx(frame_cfg)
    return tod_ret
end

def check_reserved2_field(data, tod_nano_tx)
    frame_ts = ts_ptp_field(data, 14+16, 4)

    diff = frame_ts - (tod_nano_tx >> 16)
    t_i("Difference between frame and TX-FIFO #{diff}  frame_ts #{frame_ts}  tod_nano_tx #{tod_nano_tx >> 16}")
    check_ts_diff(diff, "SYNC PDU reserved field not as expected.")
end

def check_correction_field(data, tod_nano_tx, header_rsv)
    nano_correction = ts_cf_ns(data, 14)

    smallest_corr_value = (tod_nano_tx >> 16) - header_rsv
    diff = nano_correction - smallest_corr_value
    t_i("Difference between frame and TX-FIFO #{diff}  nano_correction #{nano_correction}  tod_nano_tx #{tod_nano_tx >> 16}  smallest_corr_value #{smallest_corr_value}")
    check_ts_diff(diff, "SYNC PDU correction field not as expected.")
end

################################################
# Test Section
################################################

test "conf" do
    loop_port_mode_set($loop_port0 + 1, "1000fdx")
    loop_port_mode_set($loop_port1 + 1, "1000fdx")
    wait_loop_ports_up()

    # The measured path includes the RX PHY of an internal T1 loop port, add half the T1 loop latency
    $t1_rx_latency = 0
    conf = $ts.dut.call("mesa_port_conf_get", $loop_port1)
    if (conf["if_type"] == "MESA_PORT_INTERFACE_INTERNAL_T1")
        $t1_rx_latency = { "MESA_SPEED_1G" => 2631, "MESA_SPEED_100M" => 907 }.fetch(conf["speed"], 0)
        t_i("Loop port #{$loop_port1} is internal T1 at #{conf["speed"]}, RX PHY latency #{$t1_rx_latency}")
    end

    ts_conf_base(flush: true)
    ts_npi_setup($npi_port, $cpu_queue)
    ts_vlan_unaware_setup([$ts.dut.port_list[$port0], $loop_port1], $vlan)
    ts_acl_ptp_action_set("MESA_ACL_PTP_ACTION_ONE_STEP", port: $loop_port1)
end

def pch_operation_mode_test(cfg, chk)
    t_i("Test: PCH Operation Mode")
    if (cap_get("TS_PCH") == 0)
        test_skip()
        return
    end
    port = $ts.dut.port_list[$port0]

    if (cfg != nil)
        ts_operation_mode_update(port, domain: 0, mode: "MESA_TS_MODE_NONE", tx_pch_mode: cfg[:tx_pch_mode], rx_pch_mode: cfg[:rx_pch_mode], pch_port_id: cfg[:pch_port_id])
    end

    pch = ts_pch_read(port)
    check_pch_cfg(pch, chk[:port_id], chk[:tx_mode], chk[:rx_mode], chk[:err_mode])
end

def tod_internal_mode_test(cfg, chk)
    t_i("Test: Internal Mode")

    ts_operation_mode_update(cfg[:port_none], domain: 0, mode: "MESA_TS_MODE_NONE")

    # Configure internal mode format. This must be called before 'ts_operation_mode'
    conf = $ts.dut.call("mesa_ts_internal_mode_get")
    conf["int_fmt"] = "MESA_TS_INTERNAL_FMT_RESERVED_LEN_30BIT"
    $ts.dut.call("mesa_ts_internal_mode_set", conf)

    ts_operation_mode_update(cfg[:port_internal], domain: 0, mode: "MESA_TS_MODE_INTERNAL")

    ts_timestamp_age_out()
    idx = ts_tx_idx_alloc($loop_port0)

    t_i("Transmit a Two-Step SYNC frame into NPI port with the allocated timestamp id")
    tod_ret = transmit_sync_frame(idx["ts_id"], cfg[:header_rsv])

    ts_tx = ts_tx_timestamp_get(idx)
    t_i("Calculate the TX TOD nanoseconds based on TX time stamp")
    tod_nano_tx = ts_tx_tod_nano(ts_tx, tod_ret)

    data = ts_capture_bytes($port0)
    chk.call(data, tod_nano_tx, cfg[:header_rsv]) if data

    # age out the allocated timestamps id's
    ts_timestamp_age_out()
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

################################################
# Test Dump & Summary
################################################

test_summary()

test("dump") do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
