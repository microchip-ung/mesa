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

$loop_ports = ts_loop_ports()

$port0 = 0
$npi_port = 1
$cpu_queue = 7

# Difference in ns between the compensated RX TC and the TX TC. 200 ns is the delay_comp below, 17 ns latency is seen on Fireant Jenkins.
RX_TC_DIFF_WIN = { default: (-202..-182), family: { "LAN966X" => { pcb: { "8281-SVB" => (280..320), "8290" => (-200..-125) } } } }

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "TOD Domain Shift (Config and Increment TOD)",
        fun: -> (t) {
            tod_domain_shift_test()
        }
    },
    {
        txt: "TOD Domain 0 configuration, PPS and SYNC timestamp check (seconds = 10)",
        fun: -> (t) {
            tod_domain_test(0, 10)
        }
    },
    {
        txt: "TOD Domain 1 configuration, PPS and SYNC timestamp check (seconds = 100)",
        fun: -> (t) {
            tod_domain_test(1, 100)
        }
    },
    {
        txt: "TOD Domain 2 configuration, PPS and SYNC timestamp check (seconds = 1000)",
        fun: -> (t) {
            tod_domain_test(2, 1000)
        }
    },
    {
        txt: "TOD default domain (bypass domain API) configuration, PPS and SYNC timestamp check (seconds = 0)",
        fun: -> (t) {
            tod_domain_test(3, 0)
        }
    },
]

################################################
# General/Helper Functions
################################################

def tod_domain_config_and_pps_check(domain, seconds, domain_def)
    dom = domain_def ? nil : domain

    # Port PTP domain configuration
    ts_operation_mode_update($ts.dut.port_list[$port0], domain: domain)

    #Check that TOD in a domain can be configured and is incremented
    # Set TOD to 'second'
    $tod_ts = ts_tod_get(dom)
    ts_tod_set(dom, $tod_ts[0], seconds: seconds, nanoseconds: 0)

    # Get TOD to check configuration
    $tod_ts = ts_tod_get(dom)
    t_e("TOD in domain #{domain} was not configured as expected.  seconds = #{seconds}  tod_ts[seconds] = #{$tod_ts[0]["seconds"]}") if ($tod_ts[0]["seconds"] != seconds)

    # Get previous PPS TOD. Only default domain call possible - there is no domain interface for this !!!
    if (domain_def)
        ts_tod_set(nil, nil, seconds: seconds, nanoseconds: 100)
        prev_ts = ts_tod_prev_pps()
        if (prev_ts["seconds"] != seconds) || (prev_ts["nanoseconds"] != 0)
            t_e("Previous TOD in domain #{domain} was not configured as expected.  seconds = #{seconds}  seconds = #{prev_ts["seconds"]}  nanoseconds = #{prev_ts["nanoseconds"]}")
        end
    end

    # Get next PPS TOD.
    ts_tod_set(dom, $tod_ts[0], seconds: seconds, nanoseconds: 0)
    next_ts = ts_tod_next_pps(dom)
    if (next_ts["seconds"] > (seconds + 2))   # It has been seen that two seconds has passed since mesa_ts_timeofday_set()
        t_e("next TOD in domain #{domain} was not configured as expected.  seconds = #{seconds}  next_ts[seconds] = #{next_ts["seconds"]}")
    end

    t_i("Sleep one second and check that TOD seconds is incremented - do a new TOD set first")
    ts_tod_set(dom, $tod_ts[0], seconds: seconds, nanoseconds: 0)
    sleep(1)


    $tod_ts = ts_tod_get(dom)
    if ($tod_ts[0]["seconds"] != (seconds + 1))
        t_e("TOD in domain #{domain} is not incrementing as expected.  expected seconds = #{seconds+1}  tod_ts[seconds] = #{$tod_ts[0]["seconds"]}")
    end

    $tod_ts[0]["seconds"] = seconds
    $tod_ts[0]["nanoseconds"] = 0
end

def sync_frame_check(domain, action, rx_seconds)
    frameHdrTx = frame_create("00:02:03:04:05:06", "00:08:09:0a:0b:0c")
    frametx = tx_ifh_create($ts.dut.port_list[$port0], action, 0xFEFEFEFE0000, domain) + frameHdrTx.dup + sync_pdu_create()
    framerx = frameHdrTx.dup + sync_pdu_rx_create(IGNORE, rx_seconds)

    ts_tod_set(domain, $tod_ts[0])
    frame_cfg = { frame: frametx, port: $npi_port, frame0: framerx , port0: $port0, port1: nil, npi_port: $npi_port }
    frame_tx(frame_cfg)
end

def loop_two_step_sync_check(domain, domain_def)
    t_i("Test: Inject SYNC into NPI port to be transmitted on loop0 port and receive SYNC frame from NPI port")
    ts_operation_mode_update($loop_port0, domain: domain)
    ts_operation_mode_update($loop_port1, domain: domain)
    ts_status_change($loop_port0, $loop_port1)

    r = ts_two_step_loop($loop_port0, $loop_port1, $npi_port, domain: domain, port0: $port0) { $tod_ts = ts_tod_get(domain_def ? nil : domain) }
    return false if (r == nil)
    $frame_info = r[:frame_info]
    $hw_tstamp = $frame_info["hw_tstamp"] >> 16
    $tx_tc = r[:ts_tx]["ts"] >> 16

    if ((domain == 0) && (cap_get("PHY_TS") != 0))    #Port with timestamping PHY is assumed by API to be in domain 0 always
        t_i("Get the frame RX tc based on a 32 bit ns counter from frame content inserted by timestamping PHY")
        tx_props = { ts_feature_is_PTS: true, phy_ts_mode: "MESA_PACKET_INTERNAL_TC_MODE_32BIT", backplane_port: false, delay_comp: {delay_cnt: 100<<16, asymmetry_cnt: 100<<16} }
        phy_ts = ($tod_ts[0]["seconds"] * 1_000_000_000) + $tod_ts[0]["nanoseconds"] # The TS inserted in frame by PHY is a 32 bit wrapping TOD nanoseconds. Current TOD TS is used as PHY TS
        timestamp = [((phy_ts & 0xFF000000) >> 24), ((phy_ts & 0xFF0000) >> 16), ((phy_ts & 0xFF00) >> 8), (phy_ts & 0xFF)]
        frame_ts = $ts.dut.call("mesa_ptp_get_timestamp", timestamp, $frame_info, "MESA_PACKET_PTP_MESSAGE_TYPE_SYNC", tx_props)
        rx_tc = frame_ts[0]

        if (rx_tc != $tod_ts[1])
            t_e("RX TC is not as expected.  rx_tc: #{rx_tc}  tod_ts[1]: #{$tod_ts[1]}")
        end
    end
    return true
end

def loop_calculated_rx_tc_check
    t_i("Test: Check the calculated received frame tc value")
    t_i("Get the delay and asymmetry compensated frame RX tc from frame_info")
    tx_props = { ts_feature_is_PTS: false, phy_ts_mode: "MESA_PACKET_INTERNAL_TC_MODE_32BIT", backplane_port: false, delay_comp: {delay_cnt: 100<<16, asymmetry_cnt: 100<<16} }
    rx_ts = $ts.dut.call("mesa_ptp_get_timestamp", [0,1,2,3], $frame_info, "MESA_PACKET_PTP_MESSAGE_TYPE_SYNC", tx_props)
    rx_tc = rx_ts[0] >> 16
    diff = rx_tc - $tx_tc
    t_i("tx_tc: #{$tx_tc}  hw_tstamp: #{$hw_tstamp}  rx_tc: #{rx_tc}  difference: #{diff}")
    ts_window_check(diff, ts_window_lookup(RX_TC_DIFF_WIN), "Difference between TX TC and RX TC is unexpected.")

    if (($hw_tstamp - (tx_props[:delay_comp][:delay_cnt]>>16) - (tx_props[:delay_comp][:asymmetry_cnt]>>16)) != rx_tc)  # Check that the calculated frame tc is correctly compensated
        t_e("Frame TC is not as expected. rx_tc: #{rx_tc}  hw_tstamp: #{$hw_tstamp}  expected rx_tc #{$hw_tstamp - (tx_props[:delay_comp][:delay_cnt]>>16) - (tx_props[:delay_comp][:asymmetry_cnt]>>16)}")
    end
end

def tod_domain_test(domain, seconds)
    t_i("Test: tod_domain_test  domain = #{domain}  seconds = #{seconds}")
    $tod_ts = 0
    $tx_tc = 0
    $frame_info = ""

    #domain == 3 indicates use of default domain API
    domain_def = (domain == 3) ? true : false
    domain = 0 if domain_def    # The default domain is 0

    tod_domain_config_and_pps_check(domain, seconds, domain_def)
    t_i("Test: Inject SYNC frame with PTP action NONE AFI into NPI port and receive SYNC frame from front port and check the origin timestamp")
    sync_frame_check(domain, "MESA_PACKET_PTP_ACTION_AFI_NONE", 0)  # Frame should not be updated
    t_i("Test: Inject SYNC frame into NPI port and receive SYNC frame from front port and check the origin timestamp")
    sync_frame_check(domain, "MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP_SEQ", seconds)

    return if ($loop_port0 == nil)

    return if (!loop_two_step_sync_check(domain, domain_def))
    loop_calculated_rx_tc_check()
end

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base()
    ts_npi_setup($npi_port, $cpu_queue, learn_disable: true)
    ts_mac_cpu_copy_add($loop_port1, $cpu_queue)
    $ts.dut.run "mesa-cmd Debug Port Polling disable"
    $loop_port0, $loop_port1 = ts_sfp_loop_pair($loop_ports)
end

def tod_domain_shift_test
    t_i("Test: tod_domain_shift_test")

    #Check that TOD in a domain can be configured and is incremented
    # Set TOD to 'second'
    ts_tod_set(0, nil, seconds: 1, nanoseconds: 0)
    ts_tod_set(1, nil, seconds: 10, nanoseconds: 0)
    ts_tod_set(2, nil, seconds: 100, nanoseconds: 0)

    tod_0 = ts_tod_get(0)
    tod_1 = ts_tod_get(1)
    tod_2 = ts_tod_get(2)

    if ((tod_0[0]["seconds"] != 1) && (tod_0[0]["seconds"] != 2))
        t_e("TOD in domain 0 was not configured as expected.")
    end
    if ((tod_1[0]["seconds"] != 10) && (tod_1[0]["seconds"] != 11))
        t_e("TOD in domain 1 was not configured as expected.")
    end
    if ((tod_2[0]["seconds"] != 100) && (tod_2[0]["seconds"] != 101))
        t_e("TOD in domain 2 was not configured as expected.")
    end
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
