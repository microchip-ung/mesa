#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_2x")

$port0 = 0
$npi_port = 1
$cpu_queue = 7

cfg = { cap_array: ["PACKET_TX_IFH_SIZE", "PACKET_IFH_EPID"] }
cap_check_ts(cfg)

$seq_cntrs = ts_seq_cntrs()

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "tod_sequence_id_test  #{$seq_cntrs[0]}",
        fun: -> (t) { tod_sequence_id_test($seq_cntrs[0]) }
    },
    {
        txt: "tod_sequence_id_test  #{$seq_cntrs[1]}",
        fun: -> (t) { tod_sequence_id_test($seq_cntrs[1]) }
    },
]

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base()
    $npi_restore = ts_npi_setup($npi_port, $cpu_queue)

    $ts.pc.p.each_index do |i|
        $ts.pc.run("sudo ip link set dev #{$ts.pc.p[i]} up")
        $ts.pc.run("sudo sysctl -w net.ipv6.conf.#{$ts.pc.p[i]}.disable_ipv6=1")
    end
end

def tod_sequence_id_test(sec_cntr)
    port = $ts.dut.port_list[$port0]
    sequence = $ts.dut.call("mesa_ts_seq_cnt_get", sec_cntr)    # Get the sequence number indicated by the lowest byte of the timestamp

    frameHdrTx = frame_create("00:02:03:04:05:06", "00:08:09:0a:0b:0c")

    t_i "Transmit a SYNC frame without sequence number update into NPI port with frame check"
    ts_tod_set(nil, nil, seconds: 9, nanoseconds: 0)

    frametx = tx_ifh_create(port, "MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP") + frameHdrTx.dup + sync_pdu_create()
    framerx = frameHdrTx.dup + sync_pdu_rx_create(IGNORE, 9, IGNORE, IGNORE, true)
    frame_cfg = { frame: frametx, port: $npi_port, frame0: framerx, port0: $port0, port1: nil, npi_port: $npi_port }
    frame_tx(frame_cfg)

    t_i "Transmit a SYNC frame into NPI port with no frame check"
    frametx = tx_ifh_create(port, "MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP_SEQ", sec_cntr<<16, 0, sec_cntr) +
              frameHdrTx.dup + sync_pdu_create(0, sec_cntr)
    frame_cfg = { frame: frametx, port: $npi_port, port0: $port0, port1: nil, npi_port: $npi_port }
    frame_tx(frame_cfg)

    test "Inject SYNC frame into NPI port with MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP_SEQ and check the sequence id" do
        framerx = frameHdrTx.dup + sync_pdu_rx_create(IGNORE, IGNORE, (sequence + 1))
        frame_cfg = { frame: frametx, port: $npi_port, frame0: framerx, port0: $port0, port1: nil, npi_port: $npi_port }
        frame_tx(frame_cfg)

        conf = $ts.dut.call("mesa_ts_seq_cnt_get", sec_cntr)    # Get the sequence number indicated by the lowest byte of the timestamp
        if (conf != (sequence + 2))
            t_e("Sequence number is not as expected.  sequence number = #{conf}  expected = #{sequence+2}")
        end
    end

    test "Inject SYNC frame into NPI port with MESA_PACKET_PTP_ACTION_AFI_NONE and check the sequence id" do
        frametx = tx_ifh_create(port, "MESA_PACKET_PTP_ACTION_AFI_NONE", sec_cntr<<16, 0, sec_cntr) +
                  frameHdrTx.dup + sync_pdu_create(0, sec_cntr)
        framerx = frameHdrTx.dup + sync_pdu_rx_create(IGNORE, IGNORE, (sequence + 2), 0)
        frame_cfg = { frame: frametx, port: $npi_port, frame0: framerx, port0: $port0, port1: nil, npi_port: $npi_port }
        frame_tx(frame_cfg)

        conf = $ts.dut.call("mesa_ts_seq_cnt_get", sec_cntr)    # Get the sequence number indicated by the lowest byte of the timestamp
        if (conf != (sequence + 3))
            t_e("Sequence number is not as expected.  sequence number = #{conf}  expected = #{sequence+2}")
        end
    end
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

test "clean_up" do
    ts_npi_restore($npi_restore)
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
