#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_2x")

cfg = {ext_clk_loop: true}
cap_check_ts(cfg)

$external_io_in = ts_ext_io_pins()[:in]

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "tod_external_clock_1pps_test  domain = 0",
        fun: -> (t) { tod_external_clock_1pps_test(0) }
    },
    {
        txt: "tod_external_clock_1pps_test  domain = 1",
        fun: -> (t) { tod_external_clock_1pps_test(1) }
    },
    {
        txt: "tod_external_clock_1pps_test  domain = 2",
        fun: -> (t) { tod_external_clock_1pps_test(2) }
    },
]

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base(polling_off: true)

    $external_clock_mode_restore = $ts.dut.call("mesa_ts_external_clock_mode_get")
    $extern_io_mode_restore_in = $ts.dut.call("mesa_ts_external_io_mode_get", $external_io_in)

    # TOD template, 1PPS input pin conf and external clock conf shared across the per-domain tests below
    $tod_ts1 = ts_tod_get(0)[0]
    $pin_conf = $ts.dut.call("mesa_ts_external_io_mode_get", $external_io_in)
    $pin_conf["pin"] = "MESA_TS_EXT_IO_MODE_ONE_PPS_SAVE"
    $pin_conf["freq"] = 0
    $ext_conf = ts_ext_clock_mode_set(nil, one_pps_mode: "MESA_TS_EXT_CLOCK_MODE_ONE_PPS_DISABLE", enable: false, freq: 0)
end

def tod_external_clock_1pps_test(domain)
    ts_tod_set(domain, $tod_ts1, seconds: 0, nanoseconds: 0)

    # Configure 1PPS input pin to this domain
    ts_ext_io_mode_set($external_io_in, $pin_conf, domain: domain)

    # Get TOD on 1PPS input pin
    pin_ts1 = ts_saved_tod_get($external_io_in)

    sleep(1.6)

    # Get TOD on 1PPS input pin again to check not incremented
    pin_ts2 = ts_saved_tod_get($external_io_in)
    if (pin_ts1["seconds"] != pin_ts2["seconds"])
        t_e("Case 1PPS is not enabled. TOD in domain #{domain} was not as expected.  pin_ts1[seconds] = #{pin_ts1["seconds"]}  pin_ts2[seconds] = #{pin_ts2["seconds"]}")
    end

    t_i "Configure external 1PPS output that is looped back to 1PPS input pin"
    ts_ext_clock_mode_set($ext_conf, one_pps_mode: "MESA_TS_EXT_CLOCK_MODE_ONE_PPS_OUTPUT")
    sleep(0.9)
    t_i "Get TOD on 1PPS input pin"
    pin = nil
    5.times {
        pin = ts_saved_tod_get($external_io_in)
        if (pin["seconds"] > pin_ts1["seconds"])
            break
        end
        sleep(0.8)
    }
    pin_ts1 = pin

    sleep(1.6)

    # Get TOD on 1PPS input pin to check incremented
    pin_ts2 = ts_saved_tod_get($external_io_in)
    if ((pin_ts2["seconds"] > (pin_ts1["seconds"] + 2 + 1)) || (pin_ts2["seconds"] <= pin_ts1["seconds"]))
        t_e("Case 1PPS is enabled. TOD in domain #{domain} was not as expected.  pin_ts1[seconds] = #{pin_ts1["seconds"]}  pin_ts2[seconds] = #{pin_ts2["seconds"]}")
    end

    t_i "Configure external to no 1PPS output"
    ts_ext_clock_mode_set($ext_conf, one_pps_mode: "MESA_TS_EXT_CLOCK_MODE_ONE_PPS_DISABLE")
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

test "clean_up" do
    $ts.dut.call("mesa_ts_external_clock_mode_set", $external_clock_mode_restore)
    $ts.dut.call("mesa_ts_external_io_mode_set", $external_io_in, $extern_io_mode_restore_in)
    ts_polling_enable()
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
