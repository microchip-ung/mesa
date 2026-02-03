#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")

# Check if MACsec supported
cap_check_exit("MAC_SEC")

def macsec_secy_conf_init(port)
    c = {}
    c["mac"] = { "addr": [0, 0, 0, 0, 0, port] } 
    c["validate_frames"] = "MESA_MAC_SEC_VF_DISABLED"
    c["replay_protect"] = false 
    c["replay_window"] = 0
    c["protect_frames"] = false 
    c["always_include_sci"] = false 
    c["use_es"] = false 
    c["use_scb"] = false 
    c["cipher_suite"] = "MESA_MAC_SEC_CS_GCM_AES_128"
    c["confidentiality_offset"] = 0
    return c
end

test "conf" do
    port = $ts.dut.p[0]
    c = macsec_secy_conf_init(port)
    $ts.dut.call("mesa_mac_sec_secy_conf_add", { port_no: port, port_id: 1}, c)
end

test "macsec-0" do
    run_ef_tx_rx_cmd($ts, 0, [1, 2, 3], "eth")
end

test "macsec-1" do
    run_ef_tx_rx_cmd($ts, 1, [0, 2, 3], "eth")
end

test "dump" do
    $ts.dut.run("mesa-cmd deb api macsec")
end

test_summary
