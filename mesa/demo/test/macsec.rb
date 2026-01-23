#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")

# Check if MACsec supported
cap_check_exit("MACSEC")

test "macsec" do
end

test "dump" do
    $ts.dut.run("mesa-cmd deb api macsec")
end
