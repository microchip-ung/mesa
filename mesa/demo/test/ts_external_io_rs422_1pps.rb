#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_4x")
cfg = { ext_clk_loop: true, ext_rs422_clk_loop: true }
cap_check_ts(cfg)

$rs422 = ts_rs422_cfg()
$rs422_in_pin = $rs422[:in_pin]
$rs422_out_pin = $rs422[:out_pin]

# Max saved 1PPS nanoseconds, found by experiment
SAVED_NANO_MAX = { family: { "JAGUAR2" => 50, "SPARX5" => 85, "LAN969X" => 95 } }
$saved_nano_max = ts_window_lookup(SAVED_NANO_MAX)

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "tod_external_io_rs422_1pps_test  domain = 0",
        fun: -> (t) { tod_external_io_rs422_1pps_test(0) }
    },
    {
        txt: "tod_external_io_rs422_1pps_test  domain = 1",
        fun: -> (t) { tod_external_io_rs422_1pps_test(1) }
    },
    {
        txt: "tod_external_io_rs422_1pps_test  domain = 2",
        fun: -> (t) { tod_external_io_rs422_1pps_test(2) }
    },
]

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base()
    ts_rs422_buffer_enable($rs422)

    # TOD template and RS422 pin conf shared/mutated across the per-domain tests below
    $tod_ts = ts_tod_get(0)[0]
    $pin_conf = ts_ext_io_mode_set($rs422_out_pin, nil, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_DISABLE", freq: 0)
end

def tod_external_io_rs422_1pps_test(domain)
    if (domain == 0)
        conf = $ts.dut.call("mesa_ts_alt_clock_mode_get")
        conf["one_pps_out"] = true
        conf["one_pps_in"] = true
        conf["save"] = true
        $ts.dut.call("mesa_ts_alt_clock_mode_set", conf)
    else
        # Configure RS422 1PPS input and output pins to this domain
        ts_ext_io_mode_set($rs422_in_pin, $pin_conf, domain: domain, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_SAVE")
        ts_ext_io_mode_set($rs422_out_pin, $pin_conf, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_OUTPUT")
    end

    ts_tod_set(domain, $tod_ts, seconds: 0, nanoseconds: 0)
    ts_saved_tod_get($rs422_in_pin)

    sleep(1)

    # Get TOD on 1PPS input pin and the saved TOD nanoseconds
    in_pin_tod1 = ts_saved_tod_get($rs422_in_pin)
    saved_nano1 = $ts.dut.call("mesa_ts_alt_clock_saved_get") >> 16

    sleep(0.9)

    in_pin_tod2 = ts_saved_tod_get($rs422_in_pin)
    saved_nano2 = $ts.dut.call("mesa_ts_alt_clock_saved_get") >> 16

    if (in_pin_tod2["seconds"] <= in_pin_tod1["seconds"])
        t_e("TOD is not incremented as expected.  in_pin_tod1[seconds] = #{in_pin_tod1["seconds"]}  in_pin_tod2[seconds] = #{in_pin_tod2["seconds"]}")
    end

    nano_diff = in_pin_tod1["nanoseconds"] - in_pin_tod2["nanoseconds"]
    if ((nano_diff.abs > 2) || (in_pin_tod2["nanoseconds"] > $saved_nano_max))
        t_e("Difference in nanoseconds is not as expected.  nano_diff = #{nano_diff}  in_pin_tod2[nanoseconds] = #{in_pin_tod2["nanoseconds"]}")
    end

    saved_diff = saved_nano1 - saved_nano2
    if ((saved_diff.abs > 2) || (saved_nano2 > $saved_nano_max))
        t_e("Saved nanoseconds is not as expected.  saved_diff = #{saved_diff}  saved_nano2 = #{saved_nano2}")
    end

    # Configure RS422 1PPS output pin to DISABLE
    ts_ext_io_mode_set($rs422_out_pin, $pin_conf, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_DISABLE")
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
