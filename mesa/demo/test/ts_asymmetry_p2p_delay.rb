#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_2x")
cap_check_ts()

$port0 = 0
$port1 = 1
$vlan = 100

# Expected baseline correction field in ns without asymmetry delay. Board 135 has a copper PHY.
EXP_CF_WIN = {
    default: (0...2000),
    pcb: { 135 => (1830..3000), "8281-SVB" => (0..7010), "6849-Sunrise" => (0..7010) },
    clock: { "MESA_CORE_CLOCK_250MHZ" => (0...3000), "MESA_CORE_CLOCK_328MHZ" => (0...4000), "MESA_CORE_CLOCK_144MHZ" => (5000...6000) },
    family: { "JAGUAR2" => (0...3000), "LAN966X" => (0...3000) },
}

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "No asymmetry delay check of correction field",
        fun: -> (t) {
            no_asym_delay_check_cf()
        }
    },
    {
        txt: "Substract asymmetry delay from CF on egress",
        fun: -> (t) {
            sub_asym_delay_from_cf_egress()
        }
    },
    {
        txt: "Add asymmetry delay to CF on ingress",
        fun: -> (t) {
            add_asym_delay_to_cf_ingress()
        }
    },
    {
        txt: "Add asymmetry and p2p delay to CF on ingress",
        fun: -> (t) {
            add_asym_p2p_delay_to_cf_ingress()
        }
    }
]

################################################
# General/Helper Functions
################################################

def config_ptp_action(ptp_action)
    ts_acl_ptp_action_set(ptp_action, port: $ts.dut.port_list[$port0])
end

# Configure the IS2 rule for the ONE-STEP action (no delay) and measure the
# resulting baseline lowest correction field over the port0/port1 loop.
def corr_none_measure
    config_ptp_action("MESA_ACL_PTP_ACTION_ONE_STEP")
    return nano_corr_lowest_measure(port0: $port0, port1: $port1)
end

# Configure a delay asymmetry on both ports, as large as possible but
# smaller than 'lowest_corr_none', and return the value used.
def asymmetry_delay_configure(lowest_corr_none)
    t_i("Configure asymmetry delay. It is selected to be as large as possible but smaller than the lowest measured correction")
    asymmetry = (lowest_corr_none - 200)
    $ts.dut.call("mesa_ts_delay_asymmetry_set", $ts.dut.port_list[$port0], asymmetry<<16)
    $ts.dut.call("mesa_ts_delay_asymmetry_set", $ts.dut.port_list[$port1], asymmetry<<16)

    return asymmetry
end

# Tolerance for the difference of two lowest-of-N measurements: the larger of the two ranges plus a margin.
def corr_diff_max(range1, margin = 20)
    return [$range_none, range1].max + margin
end

# Report a correction-field check result.
def cf_check(bad_cf, msg = "Unexpected correction field including egress delay.")
    return bad_cf ? t_e(msg) : t_i("CF ok")
end

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base(flush: true)
    ts_vlan_unaware_setup([$ts.dut.port_list[$port0], $ts.dut.port_list[$port1]], $vlan)

    # Measure the baseline correction once and configure the asymmetry delay once, reused by all tests below
    $lowest_corr_none, $range_none = corr_none_measure()
    $asymmetry = asymmetry_delay_configure($lowest_corr_none)
end

def no_asym_delay_check_cf
    t_i("Test: No asymmetry delay check of correction field")
    win = ts_window_lookup(EXP_CF_WIN)
    cf_check(!win.cover?($lowest_corr_none), "Unexpected CF including egress delay. lowest_corr_none = #{$lowest_corr_none}  expected #{win} ns")
end

def sub_asym_delay_from_cf_egress
    config_ptp_action("MESA_ACL_PTP_ACTION_ONE_STEP_ADD_DELAY")

    t_i("Measure lowest with asymmetry deducted")
    lowest_corr_eg, range_eg = nano_corr_lowest_measure(port0: $port0, port1: $port1)
    diff = (lowest_corr_eg - ($lowest_corr_none - $asymmetry))
    diff_max = corr_diff_max(range_eg)

    t_i("Test: The asymmetry delay is subtracted from correction on egress")
    t_i("lowest_corr_none = #{$lowest_corr_none}  lowest_corr_eg = #{lowest_corr_eg}  diff #{diff}  diff_max #{diff_max}")
    cf_check( ($lowest_corr_none < lowest_corr_eg) || (diff < -diff_max) || (diff > diff_max) )
end

def add_asym_delay_to_cf_ingress
    config_ptp_action("MESA_ACL_PTP_ACTION_ONE_STEP_SUB_DELAY_1")
    lowest_corr_ig1, range_ig1 = nano_corr_lowest_measure(port0: $port0, port1: $port1)
    diff = (lowest_corr_ig1 - ($lowest_corr_none + $asymmetry))
    diff_max = corr_diff_max(range_ig1)

    t_i("Test: The asymmetry delay is added to correction on ingress")
    t_i("lowest_corr_none = #{$lowest_corr_none}  lowest_corr_ig1 = #{lowest_corr_ig1}  diff #{diff}  diff_max #{diff_max}")
    cf_check( (lowest_corr_ig1 < $lowest_corr_none) || (diff < -diff_max) || (diff > diff_max) )
end

def add_asym_p2p_delay_to_cf_ingress
    config_ptp_action("MESA_ACL_PTP_ACTION_ONE_STEP_SUB_DELAY_1")
    lowest_corr_ig1, range_ig1 = nano_corr_lowest_measure(port0: $port0, port1: $port1)

    config_ptp_action("MESA_ACL_PTP_ACTION_ONE_STEP_SUB_DELAY_2")
    lowest_corr_ig2, range_ig2 = nano_corr_lowest_measure(port0: $port0, port1: $port1)
    diff2 = (lowest_corr_ig2 - ($lowest_corr_none + $asymmetry))
    diff_max = corr_diff_max(range_ig2, 15)

    t_i("Test: The asymmetry + p2p delay is added to correction on ingress. The p2p delay is zero at this point")
    t_i("lowest_corr_none = #{$lowest_corr_none}  lowest_corr_ig2 = #{lowest_corr_ig2}  diff #{diff2}  diff_max #{diff_max}")
    cf_check( (lowest_corr_ig2 < $lowest_corr_none) || (diff2 < -diff_max) || (diff2 > diff_max) )

    # Configure p2p delay. It is selected to be as large as possible but smaller than the lowest measured correction
    $ts.dut.call("mesa_ts_p2p_delay_set", $ts.dut.port_list[$port0], $asymmetry<<16)

    lowest_corr_ig2, range_ig2 = nano_corr_lowest_measure(port0: $port0, port1: $port1)
    diff3 = (lowest_corr_ig2 - ($lowest_corr_none + 2*$asymmetry))
    diff_max = corr_diff_max(range_ig2, 15)

    t_i("Test: The asymmetry + p2p delay is added to correction on ingress")
    t_i("lowest_corr_ig1 = #{lowest_corr_ig1}  lowest_corr_ig2 = #{lowest_corr_ig2}  diff #{diff3}  diff_max #{diff_max}")
    cf_check( (lowest_corr_ig2 < lowest_corr_ig1) || (diff3 < -diff_max) || (diff3 > diff_max) )

    t_i("lowest_corr_none #{$lowest_corr_none}  lowest_corr_ig1 #{lowest_corr_ig1}  lowest_corr_ig2 #{lowest_corr_ig2}")
    t_i("diff_max #{diff_max}  diff2 #{diff2}  diff3 #{diff3}")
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

