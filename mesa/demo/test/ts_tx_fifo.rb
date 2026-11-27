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

check_capabilities do
    loop_pair_check()
    $loop_port0 = $ts.dut.looped_port_list[0]
    $loop_port1 = $ts.dut.looped_port_list[1]
end

loop_pair_check()

$port0 = 0
$npi_port = 1
$cpu_queue = 7

# Max ns between the TX timestamp and the RX timestamp of the loop, found by experiment
TX_RX_DIFF_MAX = 1000

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "TX FIFO timestamp of a two-step SYNC",
        fun: -> (t) { tx_fifo_timestamp_test() }
    },
    {
        txt: "TX timestamp id allocation and age out",
        fun: -> (t) { tx_idx_alloc_test() }
    },
]

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base(flush: true, polling_off: true)
    $npi_restore = ts_npi_setup($npi_port, $cpu_queue, learn_disable: true)

    # MAC address entry on loop1 interface to copy frame to CPU
    ts_mac_cpu_copy_add($loop_port1, $cpu_queue)
end

def tx_fifo_timestamp_test
    ts_status_change($loop_port0, $loop_port1)

    r = ts_two_step_loop($loop_port0, $loop_port1, $npi_port, port0: $port0)
    return if (r == nil)

    diff = r[:frame_info]["hw_tstamp"] - r[:ts_tx]["ts"]
    t_i("difference between RX and TX timestamp  #{diff>>16}")
    if (diff > (TX_RX_DIFF_MAX<<16))
        t_e("Not the expected difference between RX and TX timestamp. ts_tx[ts] = #{r[:ts_tx]["ts"]}  frame_info[hw_tstamp] = #{r[:frame_info]["hw_tstamp"]}  diff = #{diff>>16}")
    end
end

def tx_idx_alloc_test
    ts_timestamp_age_out()

    idx1 = ts_tx_idx_alloc($loop_port0, skip_first: false)
    idx2 = ts_tx_idx_alloc($loop_port0, skip_first: false)
    idx3 = ts_tx_idx_alloc($loop_port0, skip_first: false)
    if ((idx2["ts_id"] != (idx1["ts_id"] + 1)) || (idx3["ts_id"] != (idx2["ts_id"] + 1)))
        t_e("Not the expected timestamp id's. idx1 = #{idx1["ts_id"]}  idx2 = #{idx2["ts_id"]}  idx3 = #{idx3["ts_id"]}")
    end

    ts_timestamp_age_out()

    idx = ts_tx_idx_alloc($loop_port0, skip_first: false)
    if (idx["ts_id"] != 0)
        t_e("After age Not the expected timestamp id. idx = #{idx["ts_id"]}")
    end
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

test "clean_up" do
    ts_npi_restore($npi_restore)
    ts_mac_cpu_copy_del()
    ts_timestamp_age_out()
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
