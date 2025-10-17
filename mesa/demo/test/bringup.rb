#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

test "vlan" do
    break
    $ts.dut.run("mesa-cmd debug api ai vlan")
    $ts.dut.run("mesa-cmd debug api ci vlan")
end

test "acl-port" do
    break
    port = $ts.dut.p[0]
    conf = $ts.dut.call("mesa_acl_port_conf_get", port)
    conf["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"    
    $ts.dut.call("mesa_acl_port_conf_set", port, conf)

    $ts.dut.run("mesa-cmd debug api ai acl")
    $ts.dut.run("mesa-cmd debug api ci acl action 1")
    $ts.dut.run("mesa-cmd debug api ci acl action 3")
end

test "acl-rule" do
    break
    type_list = ["ANY", "ETYPE", "LLC", "SNAP", "ARP", "IPV4", "IPV6"]
    type_list.each_with_index do |type, idx|
        ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_" + type)
        ace["id"] = (idx + 1)
        #ace["type_ext"] = true
        ace["port_list"] = "#{$ts.dut.p[0]}"
        action = ace["action"]
        action["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
        action["port_list"] = "#{$ts.dut.p[1]}"
        $ts.dut.call("mesa_ace_add", 0, ace)
    end

    $ts.dut.run("mesa-cmd debug api ai acl")
    $ts.dut.run("mesa-cmd debug api ci acl action 3")
end

test "vcl-rule" do
    break
    port = $ts.dut.p[0]
    conf = $ts.dut.call("mesa_vcl_port_conf_get", port)
    conf["key_type"] = "MESA_VCAP_KEY_TYPE_MAC_IP_ADDR"    
    $ts.dut.call("mesa_vcl_port_conf_set", port, conf)

    type_list = ["ANY", "ETYPE", "LLC", "SNAP", "IPV4", "IPV6"]
    type_list.each_with_index do |type, idx|
        vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_" + type)
        vce["id"] = (idx + 1)
        vce["key"]["port_list"] = "#{port}"
        vce["action"]["vid"] = (idx + 100)
        $ts.dut.call("mesa_vce_add", 0, vce)
    end

    $ts.dut.run("mesa-cmd debug api ai vx action 3")
    $ts.dut.run("mesa-cmd debug api ci vx action 3")
end

test "tcl-rule" do
    break
    vid_list = [10, 20]
    vid_list.each_with_index do |vid, idx|
        tce = $ts.dut.call("mesa_tce_init")
        tce["id"] = (idx + 1)
        key = tce["key"]
        key["port_list"] = "#{$ts.dut.p[0]}"
        key["vid"] = vid
        tce["action"]["fwd"] = "MESA_TCE_FWD_LB"
        $ts.dut.call("mesa_tce_add", 0, tce)
    end

    $ts.dut.run("mesa-cmd debug api ai vx action 4")
    $ts.dut.run("mesa-cmd debug api ci vx action 4")
end

test "lpm" do
    break
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV4")
    ace["id"] = 1
    ace["port_list"] = "#{$ts.dut.p[0]}"
    sip_smac = ace["frame"]["ipv4"]["sip_smac"]
    sip_smac["enable"] = true
    sip_smac["sip"] = 0x01020304
    sip_smac["smac"]["addr"][4] = 1
    $ts.dut.call("mesa_ace_add", 0, ace)

    $ts.dut.run("mesa-cmd debug api ai acl")
    $ts.dut.run("mesa-cmd debug api ci l3")
end

test "l3" do
    break
    # Enable routing
    conf = $ts.dut.call("mesa_l3_common_get")
    conf["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
    conf["base_address"]["addr"][4] = 1
    conf["routing_enable"] = true
    conf["mc_routing_enable"] = true
    $ts.dut.call("mesa_l3_common_set", conf)

    # IPv4 unicast route
    vid = 10
    conf = {
        type: "MESA_ROUTING_ENTRY_TYPE_IPV4_UC",
        route: {
            ipv4_uc: {
                network: {address: 0x01020300, prefix_size: 24},
                destination: 0
            }
        },
        vlan: vid
    }
    $ts.dut.call("mesa_l3_route_add", conf)     

    # IPv6 unicast route
    conf = {
        type: "MESA_ROUTING_ENTRY_TYPE_IPV6_UC",
        route: {
            ipv6_uc: {
                network: {address: {addr: [2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]}, prefix_size: 112},
                destination: {addr: [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]}
            }
        },
        vlan: vid
    }
    $ts.dut.call("mesa_l3_route_add", conf)     

    # IPv4 multicast route
    conf = {
        type: false,
        route: {
            ipv4_mc: {group: 0xe1010203, source: 0},
        },
        source_rleg: 0
    }
    $ts.dut.call("mesa_l3_mc_route_add", conf)

    # IPv6 multicast route
    conf = {
        type: true,
        route: {
            ipv6_mc: {
                group: {addr: [0xff,0xff,1,2,3,4,5,6,7,8,9,10,11,12,13,14]},
                source: {addr: [2,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14]}
            },
        },
        source_rleg: 0
    }
    $ts.dut.call("mesa_l3_mc_route_add", conf)

    $ts.dut.run("mesa-cmd debug api ai l3")
    $ts.dut.run("mesa-cmd debug api ci l3")
end

test "racl" do
    break
    ace = $ts.dut.call("mesa_hace_init", "MESA_ACE_TYPE_IPV4")
    ace["id"] = 1
    $ts.dut.call("mesa_hace_add", "MESA_HACL_TYPE_IRACL", 0, ace)

    $ts.dut.run("mesa-cmd debug api ai acl")
    $ts.dut.run("mesa-cmd debug api ci acl action 4")
end

test "eacl" do
    break
    ace = $ts.dut.call("mesa_hace_init", "MESA_ACE_TYPE_IPV4")
    ace["id"] = 1
    $ts.dut.call("mesa_hace_add", "MESA_HACL_TYPE_EPACL", 0, ace)

    $ts.dut.run("mesa-cmd debug api ai acl")
    $ts.dut.run("mesa-cmd debug api ci acl action 5")
end
