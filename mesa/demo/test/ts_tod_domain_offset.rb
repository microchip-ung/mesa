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

# Domain 3 is an illegal domain indicating use of the default domain (0) API
test_table =
[
    {
        txt: "tod_domain_offset_test  domain = 0  seconds = 10",
        fun: -> (t) { tod_domain_offset_test(0, 10) }
    },
    {
        txt: "tod_domain_offset_test  domain = 1  seconds = 100",
        fun: -> (t) { tod_domain_offset_test(1, 100) }
    },
    {
        txt: "tod_domain_offset_test  domain = 2  seconds = 1000",
        fun: -> (t) { tod_domain_offset_test(2, 1000) }
    },
    {
        txt: "tod_domain_offset_test  domain = 3  seconds = 20",
        fun: -> (t) { tod_domain_offset_test(3, 20) }
    },
]

################################################
# General/Helper Functions
################################################

# Run the block and check that TOD moved by 'win' seconds from 'base_f' (TOD read before the block when nil), net of execution time
def tod_step_check(dom, domain, win, base_f = nil)
    base_f ||= ts_tod_f(ts_tod_get(dom)[0])
    a = Time.now()
    yield
    new_f = ts_tod_f(ts_tod_get(dom)[0])
    execution = Time.now() - a
    diff_f = new_f - base_f - execution

    t_i("diff_f = #{diff_f}  base_f = #{base_f}  new_f = #{new_f}  execution = #{execution}")
    t_e("TOD in domain #{domain} was not read as expected.  expected #{win}") unless win.cover?(diff_f)
end

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base(polling_off: true)
end

def tod_domain_offset_test(domain, seconds)
    dom = (domain == 3) ? nil : domain
    domain = 0 if dom.nil?    # The default domain is 0

    t_i("Test delta TOD in seconds")

    ts = ts_tod_set(dom, nil, seconds: seconds, nanoseconds: 0, nanosecondsfrac: 0)
    t_i("Set TOD delta 10 seconds - positive")
    tod_step_check(dom, domain, (9.7..10.3), seconds.to_f) { ts["seconds"] = 10; ts_tod_set_delta(dom, ts, false) }

    ts_tod_set(dom, ts, seconds: seconds)
    t_i("Set TOD delta 10 seconds - negative")
    tod_step_check(dom, domain, (-10.2..-9.8), seconds.to_f) { ts["seconds"] = 10; ts_tod_set_delta(dom, ts, true) }

    t_i("Test delta TOD in nanoseconds")

    t_i("Set TOD delta 0.5 seconds - positive")
    tod_step_check(dom, domain, (0.39..0.6)) { ts["seconds"] = 0; ts["nanoseconds"] = 500000000; ts_tod_set_delta(dom, ts, false) }

    t_i("Set TOD delta 0.5 seconds - negative")
    tod_step_check(dom, domain, (-0.6..-0.4)) { ts_tod_set_delta(dom, ts, true) }

    t_i("Test TOD offset in nanoseconds")

    t_i("Set TOD offset 0.5 seconds - positive")
    tod_step_check(dom, domain, (0.4..0.6)) { ts_tod_offset_set(dom, -500000000) }

    t_i("Set TOD offset 0.5 seconds - negative")
    tod_step_check(dom, domain, (-0.6..-0.4)) { ts_tod_offset_set(dom, 500000000) }
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

test "clean_up" do
    ts_polling_enable()
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
