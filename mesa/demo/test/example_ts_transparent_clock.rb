#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_4x")
cap_check_ts()

$ig_port = 0
$eg_port = 1

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "Transparent clock correction field without asymmetry delay",
        fun: -> (t) { tc_no_asym_test() }
    },
    {
        txt: "Transparent clock correction field with asymmetry delay",
        fun: -> (t) { tc_asym_test() }
    },
]

################################################
# General/Helper Functions
################################################

# Set up the transparent clock example between the ingress and egress port with the given 'delay_mode' options
def tc_example_init(args)
    $ts.dut.run("mesa-cmd example init transparent_clock ing-port #{$ts.dut.p[$ig_port]+1} eg-port #{$ts.dut.p[$eg_port]+1} #{args}")
end

def tc_example_uninit
    $ts.dut.run("mesa-cmd example uninit")
end

################################################
# Test Section
################################################

def tc_no_asym_test
    t_i("Configure the test by calling the example code command. No asymmetry delay")
    tc_example_init("delay_mode 0")

    t_i("Measure the lowest correction value")
    $lowest_corr_none, $range_none = nano_corr_lowest_measure(port0: $ig_port, port1: $eg_port)
    ts_window_check($lowest_corr_none, ts_window_lookup(TS_ONE_STEP_CF_WIN), "Unexpected correction field including egress delay.")

    tc_example_uninit()
end

def tc_asym_test
    t_i("Configure the test by calling the example code command. Add asymmetry delay")
    asymmetry = $lowest_corr_none - 200
    tc_example_init("delay_mode 1 asymmetry #{asymmetry}")

    t_i("Measure the lowest correction value with added asymmetry delay")
    lowest_corr_add, range_add = nano_corr_lowest_measure(port0: $ig_port, port1: $eg_port)
    range = [$range_none, range_add].max
    diff_max = range + 7

    t_i("Check that the correction value has the added asymmetry delay")
    diff = (lowest_corr_add - ($lowest_corr_none - asymmetry))
    t_i("lowest_corr_none = #{$lowest_corr_none}  lowest_corr_add = #{lowest_corr_add}  diff #{diff}  diff_max #{diff_max}  range #{range}")
    if (($lowest_corr_none < lowest_corr_add) || (diff < -diff_max) || (diff > diff_max))
        t_e("Unexpected correction field including egress delay.")
    end

    tc_example_uninit()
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
    #$ts.dut.run("mesa-cmd deb api ai ts")
end
