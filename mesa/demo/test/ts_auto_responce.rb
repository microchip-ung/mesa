#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

DEFAULT_PORT_ID_PORT = 0x9ABC

$port0 = 0
$port1 = 1
$npi_port = 3
$acl_id = 1
$requestClockId = 0xAABBCCDDEEFFAABB
$requestPortNumber = 0xABCD

$ts = get_test_setup("mesa_pc_b2b_4x")

cfg = { cap_array: ["TS_DELAY_REQ_AUTO_RESP"] }
cap_check_ts(cfg)

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "tod_auto_responce_test  domain = 0",
        fun: -> (t) { tod_auto_responce_test(0) }
    },
    {
        txt: "tod_auto_responce_test  domain = 1",
        fun: -> (t) { tod_auto_responce_test(1) }
    },
    {
        txt: "tod_auto_responce_test  domain = 2",
        fun: -> (t) { tod_auto_responce_test(2) }
    },
]

################################################
# General/Helper Functions
################################################

# Transmit the Delay Request on port0 and expect 'framerx' back on port0 only
def delay_req_tx(framerx)
    frame_cfg = {
        frame: $frametx, port: $port0,
        frame0: framerx, frame1: false, framenpi: false,
        port0: $port0, port1: $port1, npi_port: $npi_port }
    frame_tx(frame_cfg)
end

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base(flush: true, polling_off: true)

    $operation_mode_0_restore = $ts.dut.call("mesa_ts_operation_mode_get", $ts.dut.port_list[$port0])

    # Auto delay response save
    $autoresp_dom_cfg_restore = (0..2).map { |domain| $ts.dut.call("mesa_ts_autoresp_dom_cfg_get", domain) }

    # Configure the port SMAC
    conf = $ts.dut.call("mesa_ts_smac_get", $ts.dut.port_list[$port0])
    $ts_smac_0_restore = conf.dup
    conf["addr"] = [00, 0x0d, 0x0e, 0x0f, 0x10, 0x11]
    $ts.dut.call("mesa_ts_smac_set", $ts.dut.port_list[$port0], conf)
end

def tod_auto_responce_test(domain)
    port = $ts.dut.port_list[$port0]

    # Port PTP domain configuration
    ts_operation_mode_update(port, domain: domain)

    test "Create IS2 to automatic Delay Response" do
        $ace_conf = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ETYPE")
        $ace_conf["id"] = $acl_id
        $ace_conf["port_list"] = "#{port}"
        $action = $ace_conf["action"]
        $action["port_action"] = "MESA_ACL_PORT_ACTION_REDIR"
        $action["port_list"] = "#{port}"
        $action["ptp_action"] = "MESA_ACL_PTP_ACTION_ONE_STEP"
        $action["ptp"]["response"] = "MESA_ACL_PTP_RSP_DLY_REQ_RSP_TS_UPD"
        $action["ptp"]["copy_smac_to_dmac"] = false
        $action["ptp"]["set_smac_to_port_mac"] = false
        $action["ptp"]["dom_sel"] = domain
        $action["ptp"]["sport"] = 320
        $action["ptp"]["dport"] = 320
        $action["addr"]["update"] = "MESA_ACL_ADDR_UPDATE_MAC_IP_SWAP_UC"
        $ts.dut.call("mesa_ace_add", 0, $ace_conf)

        # Create the REQUEST frame
        $frametx = frame_create("00:02:03:04:05:06", "00:08:09:0a:0b:0c") + request_pdu_create($requestClockId, $requestPortNumber)

        # Create the RESPONSE frame
        $frameHdrRx = frame_create("00:08:09:0a:0b:0c", "00:02:03:04:05:06")
        #response_pdu_rx_create(controlField=IGNORE, secondsField=IGNORE, reqClockId=IGNORE, srcClockId=IGNORE, reqPortNumber=IGNORE, srcPortNumber=IGNORE, flagField=IGNORE)
        framerx = $frameHdrRx.dup + response_pdu_rx_create(3, 5, $requestClockId, 0, $requestPortNumber, DEFAULT_PORT_ID_PORT, IGNORE)

        ts_tod_set(domain, nil, seconds: 5, nanoseconds: 0)
        delay_req_tx(framerx)
    end

    test "Configure auto delay response" do
        conf = $ts.dut.call("mesa_ts_autoresp_dom_cfg_get", domain)
        conf["ptp_port_individual"] = true
        conf["ptp_port_msb"] = 0xFFFF
        conf["clock_identity"] = [1,2,3,4,5,6,7,8]
        conf["flag_field_update"]["mask"] = 0xFF
        conf["flag_field_update"]["value"] = 0xAA
        $ts.dut.call("mesa_ts_autoresp_dom_cfg_set", domain, conf)

        framerx = $frameHdrRx.dup + response_pdu_rx_create(IGNORE, IGNORE, $requestClockId, 0x0102030405060708, $requestPortNumber, ts_autoresp_src_port_number(port), 0xAA)
        delay_req_tx(framerx)
    end

    test "test the port configured SMAC" do
        $action["ptp"]["set_smac_to_port_mac"] = true
        $ts.dut.call("mesa_ace_add", 0, $ace_conf)

        $frameHdrRx = frame_create("00:08:09:0a:0b:0c", "00:0d:0e:0f:10:11")
        delay_req_tx($frameHdrRx.dup + response_pdu_rx_create())
    end

    # Delete ACE rule
    $ts.dut.call("mesa_ace_del", $acl_id)
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

test "clean_up" do
    $ts.dut.call("mesa_ts_operation_mode_set", $ts.dut.port_list[$port0], $operation_mode_0_restore)
    $autoresp_dom_cfg_restore.each_with_index { |conf, domain| $ts.dut.call("mesa_ts_autoresp_dom_cfg_set", domain, conf) }
    $ts.dut.call("mesa_ts_smac_set", $ts.dut.port_list[$port0], $ts_smac_0_restore)
    ts_polling_enable()
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
