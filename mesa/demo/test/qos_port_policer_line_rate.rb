#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

DEFAULT_LINE_RATE = true

$port = $ts.dut.p[0]

def line_rate_get
    $ts.dut.call("mesa_qos_port_conf_get", $port)["policer_line_rate"]
end

def line_rate_set(value)
    conf = $ts.dut.call("mesa_qos_port_conf_get", $port)
    conf["policer_line_rate"] = value
    $ts.dut.call("mesa_qos_port_conf_set", $port, conf)

    got = line_rate_get
    assert(got == value, "policer_line_rate read back as #{got.inspect}, expected #{value}")
end

test "Default is line rate" do
    got = line_rate_get
    assert(got == DEFAULT_LINE_RATE,
           "default policer_line_rate is #{got.inspect}, expected #{DEFAULT_LINE_RATE}")
end

test "Select data rate" do
    line_rate_set(false)
end

test "Select line rate" do
    line_rate_set(true)
end

test "Rate mode survives a port policer change" do
    line_rate_set(false)

    pol_cnt = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_PORT_POLICER_CNT")
    conf = $ts.dut.call("mesa_qos_port_policer_conf_get", $port, pol_cnt)
    conf[0]["policer"]["rate"] = 1000
    $ts.dut.call("mesa_qos_port_policer_conf_set", $port, pol_cnt, conf)

    got = line_rate_get
    assert(got == false,
           "policer_line_rate became #{got.inspect} after a policer change, expected false")

    conf = $ts.dut.call("mesa_qos_port_policer_conf_get", $port, pol_cnt)
    conf[0]["policer"]["rate"] = 0xffffffff
    $ts.dut.call("mesa_qos_port_policer_conf_set", $port, pol_cnt, conf)
end

test "Restore default" do
    line_rate_set(DEFAULT_LINE_RATE)
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai qos")
end
