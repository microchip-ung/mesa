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

pins = ts_ext_io_pins()
$external_io_in, $external_io_out = pins[:in], pins[:out]
$diff_high, $diff_low = ts_window_lookup(TS_1PPS_DIFF_TOL)

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "1PPS External I/O: Domain = 0",
        fun: -> (t) { tod_external_io_1pps_test(0) }
    },
    {
        txt: "1PPS External I/O: Domain = 1",
        fun: -> (t) { tod_external_io_1pps_test(1) }
    },
    {
        txt: "1PPS External I/O: Domain = 2",
        fun: -> (t) { tod_external_io_1pps_test(2) }
    },
    {
        txt: "1PPS External I/O: TOD Offset",
        fun: -> (t) { tod_external_io_1pps_tod_offset_test() }
    }
]

################################################
# General/Helper Functions
################################################

# Check that a nanosecond difference is within expect +/- $diff_high/$diff_low.
def diff_check(diff, expect)
    t_i("Difference #{diff} in TOD nanoseconds must be approx #{expect}")
    if ((diff > (expect + $diff_high)) || (diff < (expect - $diff_low)))
        t_e("Difference is not as expected")
    end
end

################################################
# Test Section
################################################

test("conf") do
    ts_conf_base(polling_off: true)

    # TOD template and 1PPS output pin conf shared/mutated across the per-domain tests below
    $tod_ts = ts_tod_get(0)[0]
    $pin_conf = ts_ext_io_mode_set($external_io_out, nil, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_DISABLE", freq: 0)
end

def tod_external_io_1pps_test(domain)
    t_i("Test: tod_external_io_1pps  domain = #{domain}")

    t_i("Set TOD to zero")
    ts_tod_set(domain, $tod_ts, seconds: 0, nanoseconds: 0)

    t_i("Configure 1PPS input pin to this domain")
    ts_ext_io_mode_set($external_io_in, $pin_conf, domain: domain, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_SAVE")

    t_i("Get TOD on 1PPS input pin")
    pin_ts1 = ts_saved_tod_get($external_io_in)

    sleep(1.6)

    if (cap_get("MISC_FPGA") == 0) # On the Laguna FPGA it seems that the GPIO output is unstable when 1PPS is disabled
        t_i("Get TOD on 1PPS input pin again to check not incremented")
        pin_ts2 = ts_saved_tod_get($external_io_in)
        if (pin_ts1["seconds"] != pin_ts2["seconds"])
            t_e("Case 1PPS is not enabled. TOD in domain #{domain} was not as expected.  pin_ts1[seconds] = #{pin_ts1["seconds"]}  pin_ts2[seconds] = #{pin_ts2["seconds"]}")
        end
    end

    t_i("Configure 1PPS output pin to this domain")
    ts_ext_io_mode_set($external_io_out, $pin_conf, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_OUTPUT")

    t_i("Get TOD on 1PPS input pin")
    pin = nil
    5.times do
        pin = ts_saved_tod_get($external_io_in)
        break if (pin["seconds"] > pin_ts1["seconds"])
        sleep(0.8)
    end
    pin_ts1 = pin

    sleep(0.8)

    t_i("Get TOD on 1PPS input pin to check incremented")
    pin_ts2 = ts_saved_tod_get($external_io_in)
    if (pin_ts2["seconds"] == pin_ts1["seconds"])
        sleep(0.2)
        pin_ts2 = ts_saved_tod_get($external_io_in)
    end

    if ((pin_ts2["seconds"] > (pin_ts1["seconds"] + 2)) || (pin_ts2["seconds"] <= pin_ts1["seconds"]))
        t_e("Case 1PPS is enabled. TOD in domain #{domain} was not as expected.  pin_ts1[seconds] = #{pin_ts1["seconds"]}  pin_ts2[seconds] = #{pin_ts2["seconds"]}")
    end

    t_i("Configure 1PPS output pin to no 1PPS output")
    ts_ext_io_mode_set($external_io_out, $pin_conf, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_DISABLE")
end

# Wait for the 1PPS input pin TOD to be saved twice more and return the second, settled one
def saved_tod_settled_get
    tod = ts_saved_tod_get($external_io_in)
    2.times do
        prev = tod
        15.times do
            sleep(0.2)
            tod = ts_saved_tod_get($external_io_in)
            break if (tod["seconds"] != prev["seconds"])
        end
        t_e("1PPS input pin TOD not saved again") if (tod["seconds"] == prev["seconds"])
    end
    return tod
end

def tod_external_io_1pps_tod_offset_test
    t_i("Test: tod_external_io_1pps_tod_offset")

    domain_out = 0
    domain_in = 1
    offset = 10_000_000

    t_i("Init Set TOD")
    ts = ts_tod_get(domain_out)[0]

    t_i("Configure 1PPS input pin")
    ts_ext_io_mode_set($external_io_in, nil, domain: domain_in, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_SAVE")

    t_i("Set TOD to zero for both domains")
    ts_tod_set(domain_in, ts, seconds: 1, nanoseconds: 0)
    ts_tod_set(domain_out, ts, seconds: 1, nanoseconds: 0)

    t_i("Configure 1PPS output pin")
    ts_ext_io_mode_set($external_io_out, nil, domain: domain_out, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_OUTPUT", freq: 0)

    # Get base line TOD on 1PPS input pin
    ts1 = saved_tod_settled_get()

    t_i("Set TOD offset 0.1 seconds - positive. Its weird - offset parameter is signed but always subtracted in the API, so in order to add an offset it has to be negative")
    ts_tod_offset_set(domain_out, -offset)
    ts2 = saved_tod_settled_get()
    diff_check(ts1["nanoseconds"] - ts2["nanoseconds"], offset)

    t_i("Set TOD offset 0.1 seconds - negative. Its weird - offset parameter is signed but always subtracted in the API, so in order to subtract an offset it has to be positive")
    ts_tod_offset_set(domain_out, offset)
    ts2 = saved_tod_settled_get()
    diff_check(ts2["nanoseconds"] - ts1["nanoseconds"], 0)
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
