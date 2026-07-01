#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")

cap_check_exit("HQOS")

$port_list = $ts.dut.port_list
$ig = [0, 1, 2]
$eg = 3

test "conf" do
    $ts.dut.run("mesa-cmd port flow control #{$port_list[0] + 1} disable")
    $ts.dut.run("mesa-cmd port flow control #{$port_list[1] + 1} disable")
    $ts.dut.run("mesa-cmd port flow control #{$port_list[2] + 1} disable")
    $ts.dut.run("mesa-cmd port flow control #{$port_list[3] + 1} disable")
    sleep(5)
    dut_port_state_up($port_list)

    t_i("Configure the test to HQOS by calling the example code command")
    $ts.dut.run("mesa-cmd example init hqos port_eg #{$port_list[3] + 1} port_ig1 #{$port_list[0] + 1} port_ig2 #{$port_list[1] + 1} port_ig3 #{$port_list[2] + 1}")
    sleep(2)

    t_i("Read the actual minimum rate for the three normal HQOS entries")
    res = $ts.dut.run("mesa-cmd example run hqos hqos-id 1 command 3")
    $act1 = res[:out].split(" ")[2].to_i * 1000
    res = $ts.dut.run("mesa-cmd example run hqos hqos-id 2 command 3")
    $act2 = res[:out].split(" ")[2].to_i * 1000
    res = $ts.dut.run("mesa-cmd example run hqos hqos-id 3 command 3")
    $act3 = res[:out].split(" ")[2].to_i * 1000
    t_i("act1 #{$act1}  act2 #{$act2}  act3 #{$act3}")
end

test "normal_run" do
    t_i("Map ingress ports to VID 200-300-400 hitting normal HQOS-ID 1-2-3")
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[0])
    conf["pvid"] = 200
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[0], conf)
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[1])
    conf["pvid"] = 300
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[1], conf)
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[2])
    conf["pvid"] = 400
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[2], conf)
    sleep(2)

    t_i("Each stream should get its guaranteed minimum rate")
    measure($ig, $eg, 1000, 1, false, false, [$act1, $act2, $act3], [4, 4, 4], true, [0, 3, 7])
end

test "priority_run" do
    t_i("Map ingress port 0 to VID 100 hitting the Priority HQOS-ID 0")
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[0])
    conf["pvid"] = 100
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[0], conf)
    sleep(2)

    t_i("The Priority entry strictly starves the two normal entries")
    measure($ig, $eg, 1000, 1, false, false, [1000000000, 0, 0], [4, 600, 350], true, [0, 3, 7])
end

test "dwrr_run" do
    t_i("Map all ingress ports to VID 200 hitting normal HQOS-ID 1")
    $ig.each do |idx|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[idx])
        conf["pvid"] = 200
        $ts.dut.call("mesa_vlan_port_conf_set", $port_list[idx], conf)
    end

    t_i("Configure the HQOS Priority DWRR by calling the example code command")
    $ts.dut.run("mesa-cmd example run hqos hqos-id 1 command 2")
    sleep(2)

    t_i("The three priorities should get 10-30-60 percent of the port rate")
    erate0 = 100000000
    erate1 = 300000000
    erate2 = 600000000
    measure($ig, $eg, 1000, 1, false, false, [erate0, erate1, erate2], [4, 7, 13], true, [0, 1, 2])
end

test "shaper_run" do
    t_i("Map ingress ports back to VID 200-300-400 hitting normal HQOS-ID 1-2-3")
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[0])
    conf["pvid"] = 200
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[0], conf)
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[1])
    conf["pvid"] = 300
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[1], conf)
    conf = $ts.dut.call("mesa_vlan_port_conf_get", $port_list[2])
    conf["pvid"] = 400
    $ts.dut.call("mesa_vlan_port_conf_set", $port_list[2], conf)

    t_i("Configure the HQOS shaper by calling the example code command")
    $ts.dut.run("mesa-cmd example run hqos hqos-id 1 command 1")
    $ts.dut.run("mesa-cmd example run hqos hqos-id 2 command 1")
    $ts.dut.run("mesa-cmd example run hqos hqos-id 3 command 1")
    sleep(2)

    t_i("Each stream should be shaped to its configured rate")
    measure($ig, $eg, 1000, 1, false, false, [10000000, 190000000, 700000000], [3, 3, 3], false, [0, 3, 7])
end

test "clean_up" do
    t_i("Clean up the test by calling the example code command")
    $ts.dut.run("mesa-cmd example uninit")
end

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai vx")
end
