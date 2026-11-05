#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")

check_capabilities() do
    $tas_support = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_TAS")
    assert(($tas_support == 1), "TAS not supported on this platform")
    $pol_cnt = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_PORT_POLICER_CNT")
    $cap_family = $ts.dut.call("mesa_capability", "MESA_CAP_MISC_CHIP_FAMILY")
    $police = ($cap_family != chip_family_to_id("MESA_CHIP_FAMILY_LAN966X")) && ($cap_family != chip_family_to_id("MESA_CHIP_FAMILY_LAN969X"))
end

eg = 0
ig = [1]

# LAN932X has a smaller buffer, so a shorter cycle keeps the closed gate backlog below the queue limit
CYCLE_FRAMES = ($cap_family == chip_family_to_id("MESA_CHIP_FAMILY_LAN932X") ? 3000 : 6000)
FRAME_SIZE = 500
CYCLE_TIME = CYCLE_FRAMES * (FRAME_SIZE + 20) * 8    # One bit takes one nano sec to transmit at 1G
SHAPER_RATE = 500_000
SHAPER_LEVEL = (9 * 4096)

################################################
# General/Helper Functions
################################################

def policer_set(port, erate)
    t_i("Setup ingress port policer to avoid queue aging")
    pconf = $ts.dut.call("mesa_qos_port_policer_conf_get", port, $pol_cnt)
    pconf[0]["frame_rate"] = false
    pconf[0]["policer"]["level"] = 1
    pconf[0]["policer"]["rate"] = erate/999
    $ts.dut.call("mesa_qos_port_policer_conf_set", port, $pol_cnt, pconf)
end

def test_run(ig, eg)
    # Loop through PCP and share of line rate in percent
    [[0, 10], [4, 30], [7, 60]].each do |pcp, pct|
        test "Priority #{pcp} test" do
            # Shaped share of the cycle plus the burst credit banked while the gate is closed
            erate = ((SHAPER_RATE * 1000 * pct) / 100) + ((SHAPER_LEVEL * 8 * 1_000_000_000) / CYCLE_TIME)
            policer_set($ts.dut.p[ig[0]], erate) if ($police)
            check_rate({
                ig: ig, eg: eg, size: FRAME_SIZE, sec: 2, erate: [erate], etolerance: [5],
                with_pre_tx: true, pcp: [pcp], cycle_time: [CYCLE_TIME]
            })
        end
    end

    test "Priority 1 test" do
        check_rate({
            ig: ig, eg: eg, size: FRAME_SIZE, sec: 2, erate: [0], etolerance: [0],
            with_pre_tx: true, pcp: [1], cycle_time: [0]
        })
    end
end

################################################
# Test Section
################################################

test "test_conf" do
    t_i("Configure the test by calling the example code command")
    $ts.dut.run("mesa-cmd example init tas ing-port #{$ts.dut.p[ig[0]]+1} eg-port #{$ts.dut.p[eg]+1} cycle #{CYCLE_FRAMES} size #{FRAME_SIZE} rate #{SHAPER_RATE}")

    $pconf_save = $ts.dut.call("mesa_qos_port_policer_conf_get", $ts.dut.p[ig[0]], $pol_cnt)
end

test_run(ig, eg) # Main test is called

test "test_clean_up" do
    pconf = $ts.dut.call("mesa_qos_port_policer_conf_set", $ts.dut.p[ig[0]], $pol_cnt, $pconf_save)

    t_i("Clean up the test by calling the example code command")
    $ts.dut.run("mesa-cmd example uninit")

    t_i("Check that TAS not active")
    # Shape egress below line rate so the check does not depend on the generator holding full line rate
    qconf_save = $ts.dut.call("mesa_qos_port_conf_get", $ts.dut.p[eg])
    qconf = $ts.dut.call("mesa_qos_port_conf_get", $ts.dut.p[eg])
    qconf["shaper"]["level"] = SHAPER_LEVEL
    qconf["shaper"]["rate"] = SHAPER_RATE
    qconf["shaper"]["mode"] = "MESA_SHAPER_MODE_LINE"
    $ts.dut.call("mesa_qos_port_conf_set", $ts.dut.p[eg], qconf)

    erate = SHAPER_RATE * 1000
    check_rate({
        ig: ig, eg: eg, size: FRAME_SIZE, sec: 2, erate: [erate], etolerance: [2],
        with_pre_tx: true, pcp: [0]
    })

    $ts.dut.call("mesa_qos_port_conf_set", $ts.dut.p[eg], qconf_save)
end

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci qos action 7")
end
