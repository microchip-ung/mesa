#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'
require 'time'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_2x")
cap_check_ts()

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "tod_external_clock_frequence_test",
        fun: -> (t) { tod_external_clock_frequence_test() }
    },
]

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base()
    $external_clock_mode_restore = $ts.dut.call("mesa_ts_external_clock_mode_get")
end

def tod_external_clock_frequence_test
    ts_ext_clock_mode_set(nil, one_pps_mode: "MESA_TS_EXT_CLOCK_MODE_ONE_PPS_DISABLE", enable: true, freq: 24000000)

    for domain in 0..2
        ts_tod_set(domain, nil, seconds: 10, nanoseconds: 0)
        a = Time.now()

        # Get TOD after to check configuration
        tod_ts = ts_tod_get(domain)[0]
        if (tod_ts["seconds"] != 10)
            t_e("TOD in domain #{domain} was not configured as expected.  tod_ts[seconds] = #{tod_ts["seconds"]}  expected_seconds = 10")
        end

        sleep(1)

        # Get TOD to check TOD incremented
        tod_f = ts_tod_f(ts_tod_get(domain)[0])
        execution = Time.now() - a
        diff_f = tod_f - 10.0 - execution
        t_i "tod_f #{tod_f}  diff_f #{diff_f}  diff_f.to_i #{diff_f.to_i}  execution #{execution}"

        if (diff_f.to_i != 0)
            t_e("TOD in domain #{domain} was not configured as expected.")
        end
    end

    # Check if TOD set is ongoing
    if ($ts.dut.call("mesa_ts_ongoing_adjustment"))
        t_e("TOD set ongoing must not be true")
    end
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

test "clean_up" do
    $ts.dut.call("mesa_ts_external_clock_mode_set", $external_clock_mode_restore)
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
