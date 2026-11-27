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

DEFAULT_DOMAIN = 0
DEFAULT_DOMAIN_API = 3

pins = ts_ext_io_pins()
$external_io_in, $external_io_out = pins[:in], pins[:out]

lim = ts_adjtimer_limits()
$adj_max, $diff_high, $diff_low, $diff_no_adj = lim[:adj_max], lim[:diff_high], lim[:diff_low], lim[:diff_no_adj]


################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "domain_out = 0, domain_in = 1",
        fun: -> (t) { tod_adj_timer_test(0, 1) }
    },
    {
        txt: "domain_out = 1, domain_in = 2",
        fun: -> (t) { tod_adj_timer_test(1, 2) }
    },
    {
        txt: "domain_out = 2, domain_in = 0",
        fun: -> (t) { tod_adj_timer_test(2, 0) }
    },
    {
        txt: "domain_out = 3, domain_in = 1",
        fun: -> (t) { tod_adj_timer_test(3, 1) }
    },
]

################################################
# General/Helper Functions
################################################

def check_saved_ts_diff(diff_high, diff_low = 0)
    t_i("Sub-test: check_saved_ts_diff")

    tod0 = ts_saved_tod_get($external_io_in)
    tod1 = nil
    (0..20).each do |i|
        tod1 = ts_saved_tod_get($external_io_in)
        if (tod1["seconds"] == (tod0["seconds"] + 1))
            break;
        end
        if ((tod1["seconds"] > (tod0["seconds"] + 1)) ||
            (tod1["seconds"] < (tod0["seconds"])))
            # When seconds has incremented more than once we take a new sample
            tod0 = tod1.dup
        end
        if (i == 10)
            t_e("TOD seconds not incrementing correctly")
        end
    end
    diff = tod1["nanoseconds"] - tod0["nanoseconds"]
    t_i("Difference #{diff}")
    t_e("Difference is not as expected") if ((diff.abs > diff_high) || (diff.abs < diff_low))
end


################################################
# Test Section
################################################

test("conf") do
    ts_conf_base()
end

def tod_adj_timer_test(domain_out, domain_in)
    t_i("Test: tod_adj_timer_test  domain = #{domain_out}")

    domain_def = (domain_out == DEFAULT_DOMAIN_API) ? true : false
    domain_out = DEFAULT_DOMAIN if (domain_def)
    adj_dom = domain_def ? nil : domain_out

    t_i("Get and save current frequency adjustment")
    adjtimer = ts_adjtimer_get(adj_dom)

    ts = ts_tod_get(domain_out)[0]

    t_i("Configure 1PPS input pin")
    ts_ext_io_mode_set($external_io_in, nil, domain: domain_in, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_SAVE")

    t_i("Set TOD to zero for both domains")
    ts_tod_set(domain_in, ts, seconds: 1, nanoseconds: 0)
    ts_tod_set(domain_out, ts, seconds: 1, nanoseconds: 0)

    t_i("Configure 1PPS output pin")
    ts_ext_io_mode_set($external_io_out, nil, domain: domain_out, pin: "MESA_TS_EXT_IO_MODE_ONE_PPS_OUTPUT", freq: 0)
    sleep(1.5)

    check_saved_ts_diff($diff_no_adj)

    t_i("Set frequency adjustment to maximum positive")
    ts_adjtimer_set(adj_dom, $adj_max)
    sleep(1.5)

    check_saved_ts_diff($diff_high, $diff_low)

    t_i("Set frequency adjustment to maximum negative")
    ts_adjtimer_set(adj_dom, -$adj_max)
    sleep(1.5)

    check_saved_ts_diff($diff_high, $diff_low)

    t_i("Set frequency adjustment to saved")
    ts_adjtimer_set(adj_dom, adjtimer)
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
