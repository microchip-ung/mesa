#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
$ts = get_test_setup("mesa_pc_b2b_2x")

idx_list = [0, 1]

test_table = [
    {mode: "10hdx"},
    {mode: "10fdx"},
    {mode: "100hdx"},
    {mode: "100fdx"},
    {mode: "auto"},
]

#---------- Capabilities -----------------------------------------------------
check_capabilities do
    port = $ts.dut.p[idx_list[0]]
    c = $ts.dut.call("mesa_port_conf_get", port)
    if_type = c["if_type"]
    assert(if_type == "MESA_PORT_INTERFACE_SGMII" || if_type == "MESA_PORT_INTERFACE_QSGMII",
           "SGMII support is required on port #{port}")

    c = cap_get("MISC_FPGA")
    assert(c == 0, "Feature not supported on FPGA")
end

#---------- Description -------------------------------------------------------
# Purpose:
# Verify that the speed and duplex settings can be changed to all legal values.
# Change the speed and duplex of a port and verify normal switch functionality with
# frame transmission/reception on host ports.
# Note that forcing the switch port speed will cause the host port to go to
# half duplex mode.

def do_test(t, idx_list)
    mode = t[:mode]
    if (mode.include?("hdx") && cap_get("MISC_CHIP_FAMILY") == chip_family_to_id("MESA_CHIP_FAMILY_SERVALT"))
        t_i("Skipping HDX for Serval-T")
        test_skip
        return
    end

    # Setup port
    port = $ts.dut.p[idx_list[0]]
    $ts.dut.run "mesa-cmd port mode #{port + 1} #{mode}"
    t_i("wait until port is operational")
    test_sleep(5)

    # Send frames when the port is up
    if (dut_port_state_up([port]))
        $ts.dut.run("mesa-cmd port stati clear")
        idx_list.each_with_index do |idx, i|
            cmd = "sudo ef name f#{idx} eth et 0xaabb data pattern cnt 46 "
            cmd += "tx #{$ts.pc.p[idx]} name f#{idx} "
            cmd += "rx #{$ts.pc.p[idx_list[1 - i]]} name f#{idx} "
            $ts.pc.try(cmd)
        end
        port_list = $ts.dut.p.map { |p| p + 1 }
        $ts.dut.run("mesa-cmd port stati #{port_list.join(",")} pac")
    else
        t_e("port does not come up")
    end
end

# Run all or selected test
sel = table_lookup(test_table, :sel)
test_table.each do |t|
    if (t[:sel] == sel)
        test "mode-#{t[:mode]}" do
            do_test(t, idx_list)
        end
    end
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai port")
end
