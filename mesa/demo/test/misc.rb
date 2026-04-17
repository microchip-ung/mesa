#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

#---------- Configuration -----------------------------------------------------

test "chip_id" do
    break
    t_i("Read chip ID")
    id = $ts.dut.call("mesa_chip_id_get")
    part_no = id["part_number"]
    rev = id["revision"]
    t_i("part_no: 0x#{part_no.to_s(16)}, revision: #{rev}")
end

test "forward" do
    break
    t_i("Forward one frame from each port to all other ports")
    idx_list = []
    $ts.dut.p.each_index do |idx|
        idx_list << idx
    end
    $ts.dut.p.each_index do |idx|
        port = $ts.dut.p[idx]
        t_i("Tx idx: #{idx}, #{$ts.pc.p[idx]} -> port #{port}")
        run_ef_tx_rx_cmd($ts, idx, idx_list - [idx], "eth smac #{port + 1}")
    end
    $ts.dut.run("mesa-cmd mac dump")
    $ts.dut.run("mesa-cmd port stati pa")
end

test "forward-length" do
    break
    t_i("Forward frames of different sizes from port index 1 to 0")
    [64, 128, 256].each do |len|
        t_i("Tx #{len} bytes, port #{$ts.dut.p[1]} -> #{$ts.dut.p[0]}")
        $ts.pc.run("sudo ef name f1 eth et 0xaaaa data pattern cnt #{len - 18} tx #{$ts.pc.p[1]} name f1 rx #{$ts.pc.p[0]} name f1")
    end
    $ts.dut.run("mesa-cmd port stati pa")
end

test "forward-loop" do
    break
    loop_pair_check
    t_i("Forward frames via loop ports and change mode")
    p0 = $ts.dut.p[0]
    p1 = $ts.dut.p[1]
    lp0 = $ts.dut.looped_port_list[0]
    lp1 = $ts.dut.looped_port_list[1]

    vid = 2
    $ts.dut.call("mesa_vlan_port_members_set", vid, "#{p0},#{p1},#{lp0},#{lp1}")
    [p0,p1,lp0,lp1].each do |port|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", port)
        conf["pvid"] = vid
        conf["untagged_vid"] = vid
        $ts.dut.call("mesa_vlan_port_conf_set", port, conf)
    end
    $ts.dut.call("mesa_pvlan_port_members_set", 0, "#{p0},#{lp0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 1, "#{p1},#{lp1}")

    cnt = 10000000
    cmd = "ef name f1 eth smac 1 name f2 eth smac 2"
    cmd += " tx #{$ts.pc.p[0]} rep #{cnt} name f1"
    cmd += " tx #{$ts.pc.p[1]} rep #{cnt} name f2"
    $ts.pc.bg("ef", cmd)

    10.times do |i|
        t_i("--- Iteration #{i} ---")
        sleep(1)
        mode = (i.odd? ? "auto" : "100fdx")
        $ts.dut.run("mesa-cmd port mode #{lp0 + 1} #{mode}")
        sleep(5)
        $ts.dut.run("mesa-cmd port stati packets")
    end
end

test "forward-loop-2.5G" do
    break
    loop_pair_check
    idx_tx = 0
    idx_rx = 1
    p0 = $ts.dut.p[idx_tx]
    p1 = $ts.dut.p[idx_rx]
    lp0 = $ts.dut.looped_port_list[0]
    lp1 = $ts.dut.looped_port_list[1]

    # Loop ports are 2.5G
    [lp0, lp1].each do |port|
        $ts.dut.run("mesa-cmd port mode #{port + 1} 2500")
    end

    # Port-to-port forwarding via loop ports
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{p1},#{lp0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 0, "#{p0},#{lp0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 1, "#{p1},#{lp1}")

    # Forwarding via loop ports
    cmd = "sudo ef name f1 eth "
    cmd += "tx #{$ts.pc.p[idx_tx]} name f1 "
    cmd += "rx #{$ts.pc.p[idx_rx]} name f1 "
    $ts.pc.run(cmd)
    $ts.dut.run("mesa-cmd port mode")
    $ts.dut.run("mesa-cmd port stati pa")
end

test "forward-loop-aqr" do
    break
    idx_tx = 0
    idx_rx = 1
    p0 = $ts.dut.p[idx_tx]
    p1 = $ts.dut.p[idx_rx]

    # Hard-coded loop ports
    lp0 = 48
    lp1 = 49
    #$ts.dut.run("mesa-cmd port adv #{lp0 + 1} 10g dis")
    sleep(3)
    dut_port_state_up([lp0, lp1])

    # Port-to-port forwarding via loop ports
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{p1},#{lp0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 0, "#{p0},#{lp0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 1, "#{p1},#{lp1}")

    # Forwarding via loop ports
    cmd = "sudo ef name f1 eth "
    cmd += "tx #{$ts.pc.p[idx_tx]} name f1 "
    cmd += "rx #{$ts.pc.p[idx_rx]} name f1 "
    $ts.pc.run(cmd)
    $ts.dut.run("mesa-cmd port mode")
    $ts.dut.run("mesa-cmd port stati pa")
end

test "led-control" do
    break
    $ts.dut.p.each_with_index do |port, i|
        mode = (i == 0 ? "100fdx" : i == 1 ? "100hdx" : i == 2 ? "10fdx" : "10hdx")
        $ts.dut.run("mesa-cmd port mode #{port + 1} #{mode}")
    end
    sleep(5)
    $ts.dut.run("mesa-cmd debug phy cls read 1,8 5 0")
    $ts.dut.run("mesa-cmd debug phy cls read 1,8 5 1")
    $ts.dut.run("mesa-cmd debug phy cls read 1,8 4 32")
    $ts.dut.run("mesa-cmd debug phy cls read 1,8 4 33")
    $ts.dut.run("mesa-cmd port mode")
end

test "timestamp" do
    break
    idx_tx = 0
    idx_rx = 1

    # Send learn frame to ensure forwarding to a single port
    mac = 10
    $ts.pc.run("sudo ef tx #{$ts.pc.p[idx_rx]} eth smac #{mac}")

    a = []
    10.times do
        # Send two frames and capture Rx/Tx timestamps
        cmd = "sudo ef name f0 eth dmac #{mac} "
        2.times do
            cmd += "tx #{$ts.pc.p[idx_tx]} name f0 "
        end
        idx_list = [idx_tx, idx_rx]
        idx_list.each do |idx|
            cmd += "-c #{$ts.pc.p[idx]},1,adapter_unsynced,,2 "
        end
        $ts.pc.run_with_stderr_as_info(cmd)

        # Calculate timestamp difference between the two frames on Tx and Rx port
        t = []
        ok = true
        idx_list.each do |idx|
            p = $ts.pc.get_pcap("#{$ts.pc.p[idx]}.pcap")
            if (p.size == 2)
                t[idx] = (p[1][:us] - p[0][:us])
            else
                ok = false
            end
        end
        if (ok)
            a << t
        end
        sleep(1)
    end

    a.each_with_index do |t, i|
        tx = t[idx_tx]
        rx = t[idx_rx]
        t_i("Index #{i}: tx: #{tx}, rx: #{rx}, tx - rx: #{tx - rx}")
    end
end

test "acl-port-counter" do
    break
    idx = 0
    port = $ts.dut.p[idx]
    conf = $ts.dut.call("mesa_acl_port_conf_get", port)
    conf["action"]["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    $ts.dut.call("mesa_acl_port_conf_set", port, conf)
    m = {
        vid_mac: { vid: 1, mac: { addr: [255,255,255,255,255,255] } },
        destination: "#{$ts.dut.p[1]}",
        copy_to_cpu: true,
        copy_to_cpu_smac: false,
        locked: true,
        index_table: false,
        aged: false,
        cpu_queue: 0,
    }
    $ts.dut.call("mesa_mac_table_add", m)
    run_ef_tx_rx_cmd($ts, idx, [], "eth")
    $ts.dut.run("mesa-cmd port stati pa")
    cnt = $ts.dut.call("mesa_port_counters_get", port)["bridge"]["dot1dTpPortInDiscards"]
    check_counter("Filtered", cnt, 1)
end

test "fwd-drop-count" do
    break
    # If a frame is dropped for one egress port, the ingress port drop counter increments
    idx = 0
    $ts.dut.run("mesa-cmd port flow control disable")
    $ts.dut.run("mesa-cmd port adv #{$ts.dut.p[1] + 1} 1000 dis")
    sleep(5)
    $ts.pc.run("ef name f1 eth tx #{$ts.pc.p[idx]} rep 1000000 name f1")
    $ts.dut.run("mesa-cmd port stati pac")
    $ts.dut.run("mesa-cmd port stati #{$ts.dut.p[idx] + 1}")
end

test "acl-cpu-queue" do
    break
    idx_tx = 0
    idx_rx = 1
    queue = 6
    port = $ts.dut.p[idx_tx]
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ETYPE")
    ace["id"] = 1
    ace["port_list"] = "#{port}"
    action = ace["action"]
    action["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
    action["cpu"] = true
    action["cpu_queue"] = queue
    action["ptp_action"] = "MESA_ACL_PTP_ACTION_ONE_STEP_SUB_DELAY_2"
    $ts.dut.call("mesa_ace_add", 0, ace)
    $ts.dut.run("mesa-cmd packet forward #{queue} #{$ts.dut.p[idx_rx] + 1}")
    run_ef_tx_rx_cmd($ts, idx_tx, [idx_rx], "eth")
end

test "dlb-policer" do
    break
    idx = 0

    # Ingress counters
    istat = $ts.dut.call("mesa_ingress_cnt_alloc", 1)

    # DLB policer
    pol = $ts.dut.call("mesa_dlb_policer_alloc", 1)
    conf = $ts.dut.call("mesa_dlb_policer_conf_get", pol, 0)
    conf["enable"] = true
    conf["cir"] = 100  # Current minimum rate in DLB API
    conf["cbs"] = 1024 # Room for one frame
    $ts.dut.call("mesa_dlb_policer_conf_set", pol, 0, conf)

    # Ingress flow
    iflow = $ts.dut.call("mesa_iflow_alloc")
    conf = $ts.dut.call("mesa_iflow_conf_get", iflow)
    conf["cnt_enable"] = true
    conf["cnt_id"] = istat
    conf["dlb_enable"] = true
    conf["dlb_id"] = pol
    $ts.dut.call("mesa_iflow_conf_set", iflow, conf)

    # VCE
    port = $ts.dut.p[idx]
    vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
    vce["id"] = 1
    vce["key"]["port_list"] = "#{port}"
    action = vce["action"]
    action["flow_id"] = iflow
    $ts.dut.call("mesa_vce_add", 0, vce)

    # Frame Tx
    len = 1024
    $ts.pc.run("sudo ef name f1 eth et 0xaaaa data pattern cnt #{len - 18} tx #{$ts.pc.p[idx]} rep 10 name f1")
    $ts.dut.run("mesa-cmd port stati pac")
end

test "acl-etype-counter" do
    break
    idx = 0
    port = $ts.dut.p[idx]
    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ETYPE")
    ace["id"] = 1
    ace["port_list"] = "#{port}"
    etype = ace["frame"]["etype"]["etype"]
    etype["value"] = [0x89,0x02]
    etype["mask"] = [0xff,0xff]
    $ts.dut.call("mesa_ace_add", 0, ace)
    run_ef_tx_rx_cmd($ts, idx, [1,2,3], "eth et 0x8902")
    cnt = $ts.dut.call("mesa_ace_counter_get", ace["id"])
    check_counter("ace", cnt, 1)
end

test "redbox" do
    break
    rb_id = 0
    cap = $ts.dut.call("mesa_rb_cap_get", rb_id)
    conf = $ts.dut.call("mesa_rb_conf_get", rb_id)
    conf["mode"] = "MESA_RB_MODE_HSR_SAN"
    conf["port_a"] = 0
    conf["port_b"] = 1
    $ts.dut.call("mesa_rb_conf_set", rb_id, conf)
    $ts.dut.run("mesa-cmd deb api ai redbox")
end

test "acl-frame-policer" do
    break
    idx = 0
    pol = 0
    port = $ts.dut.p[idx]
    conf = $ts.dut.call("mesa_acl_port_conf_get", port)
    action = conf["action"]
    action["police"] = true
    action["policer_no"] = pol
    $ts.dut.call("mesa_acl_port_conf_set", port, conf)
    conf = $ts.dut.call("mesa_acl_policer_conf_get", pol)
    conf["rate"] = 30
    $ts.dut.call("mesa_acl_policer_conf_set", pol, conf)
    $ts.pc.run("ef name f1 eth tx #{$ts.pc.p[idx]} rep 100 name f1")
    $ts.dut.run("mesa-cmd port stati #{port + 1}")
    $ts.dut.run("mesa-cmd port stati pac")
end

test "vlan-ot" do
    break
    vid = 1
    conf = $ts.dut.call("mesa_vlan_vid_conf_get", vid)
    conf["ot"] = true
    conf = $ts.dut.call("mesa_vlan_vid_conf_set", vid, conf)
    $ts.dut.run("mesa-cmd deb api vlan")
end

test "mrp-enable" do
    break
    vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
    vce["id"] = 1
    vce["key"]["port_list"] = "#{$ts.dut.p[0]}"
    vce["action"]["mrp_enable"] = true
    $ts.dut.call("mesa_vce_add", 0, vce)
    vce["id"] = 2
    vce["action"]["mrp_enable"] = false
    $ts.dut.call("mesa_vce_add", 0, vce)
    $ts.dut.run("mesa-cmd deb api ci vx")
end

test "ip-intf" do
    break
    $ts.dut.run("mesa-cmd interface ip add 1")
    $ts.dut.run("ip addr add 1.1.1.1/24 dev vtss.vlan.1")
    e = $ts.dut.call("mesa_mac_table_get_next", {vid: 1, mac: {addr: [0,0,0,0,0,0]}})
    mac = e["vid_mac"]["mac"]["addr"].collect{|i| i.to_s(16)}.join(":")
    cmd = "ef name f1 eth smac 2 arp oper 1 sha 2 spa 1.1.1.2 tpa 1.1.1.1"
    cmd += " name f2 eth dmac 2 smac #{mac} arp oper 2 sha #{mac} tha 2 spa 1.1.1.1 tpa 1.1.1.2"
    name = $ts.pc.p[0]
    cmd += " tx #{name} name f1"
    cmd += " rx #{name} name f2"
    $ts.pc.run(cmd)
end

test "pause-cnt-25g" do
    break
    idx_tx = 0
    idx_rx = 1
    p0 = $ts.dut.p[idx_tx]
    p1 = $ts.dut.p[idx_rx]
    p = $ts.dut.looped_port_list_10g
    lp0 = p[0]
    lp1 = p[1]
    if (false)
        # 1G operation
        $ts.dut.run("mesa-cmd port mode #{lp0 + 1},#{lp1 + 1} 1000fdx")
        sleep(3)
    end
    $ts.dut.run("mesa-cmd port mode #{p0 + 1},#{p1 + 1},#{lp0 + 1},#{lp1 + 1}")
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{p0},#{p1},#{lp0},#{lp1}")
    $ts.dut.call("mesa_pvlan_port_members_set", 0, "#{p0},#{lp0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 1, "#{p1},#{lp1}")
    if (false)
        # Normal flow control
        $ts.dut.run("mesa-cmd port flow control #{lp0 + 1},#{lp1 + 1} enable")
    else
        # Priority flow control
        [lp0,lp1].each do |port|
            conf = $ts.dut.call("mesa_port_conf_get", port)
            for i in 0..7
                conf["flow_control"]["pfc"][i] = true;
            end
            $ts.dut.call("mesa_port_conf_set", port, conf)
        end
    end
    conf = $ts.dut.call("mesa_qos_port_conf_get", p1)
    conf["shaper"]["level"] = 5
    conf["shaper"]["rate"] = 100
    conf["shaper"]["mode"] = "MESA_SHAPER_MODE_FRAME"
    $ts.dut.call("mesa_qos_port_conf_set", p1, conf)
    # Send frames to trigger flow control
    cmd = "sudo ef name f1 eth "
    cmd += "tx #{$ts.pc.p[idx_tx]} rep 1000 name f1"
    $ts.pc.run(cmd)
    $ts.dut.run("mesa-cmd port stati pa")
    $ts.dut.run("mesa-cmd debug api ai counters #{lp0 + 1},#{lp1 + 1}")
end

test "qos-map" do
    break
    map = $ts.dut.call("mesa_qos_egress_map_init", "MESA_QOS_EGRESS_MAP_KEY_DSCP_DPL")
    map["id"] = 3
    $ts.dut.call("mesa_qos_egress_map_add", map)
end

test "policer-counter" do
    break
    idx = 0
    port = $ts.dut.p[idx]
    cnt = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_PORT_POLICER_CNT")
    conf = $ts.dut.call("mesa_qos_port_policer_conf_get", port, cnt)
    pol = conf[0]
    pol["frame_rate"] = false
    pol["policer"]["level"] = 0
    pol["policer"]["rate"] = 1000000
    $ts.dut.call("mesa_qos_port_policer_conf_set", port, cnt, conf)
    cmd = "sudo ef name f1 eth "
    cmd += "tx #{$ts.pc.p[idx]} rep 1000 name f1"
    $ts.pc.run(cmd)
    $ts.dut.run("mesa-cmd port stati #{port + 1}")
    $ts.dut.run("mesa-cmd port stati pa")
end

test "api-dump" do
    break
    layer_table = [ "ail", "cil"]
    group_table = [
     "init",
     "misc",
     "port",
     "counters",
#     "phy",
     "vlan",
     "pvlan",
     "mac_table",
     "acl",
     "qos",
     "aggr",
     "stp",
     "mirror",
     "erps",
     "eps",
     "redbox",
     "packet",
#     "fdma",
      "ts",
#      "phy_ts",
      "wm",
#      "lrn",
      "ipmc",
      "vxlat",
      "oam",
      "mrp",
      "sgpio",
      "l3",
      "afi",
#      "macsec",
      "serdes",
      "kr",
      "mux",
    ]
    group_table.each do |g|
        layer_table.each do |l|
            $ts.dut.run("mesa-cmd debug api #{l} #{g}")
        end
    end
end

test "vlan-translation-resources" do
    break
    port = $ts.dut.p[0]

    if (false)
        # Laguna
        # Consume 5 other VCAP super blocks
        ace = $ts.dut.call("mesa_hace_init", "MESA_ACE_TYPE_IPV4")
        ace["id"] = 1
        $ts.dut.call("mesa_hace_add", "MESA_HACL_TYPE_IRACL", 0, ace)
        513.times do |i|
            ace["id"] = (i + 1)
            ace["key"]["type_ext"] = true
            ace["key"]["ipv4"]["sip_smac"]["enable"] = (i == 1)
            $ts.dut.call("mesa_hace_add", "MESA_HACL_TYPE_IPACL", 0, ace)
        end

        # One VCE in the same block as translations
        vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
        vce["id"] = 1
        $ts.dut.call("mesa_vce_add", 0, vce)

        # Use full keys
        c = $ts.dut.call("mesa_vcl_port_conf_get", port)
        c["key_type"] = "MESA_VCAP_KEY_TYPE_MAC_IP_ADDR"
        $ts.dut.call("mesa_vcl_port_conf_set", port, c)
    else
        # Maserati, use full keys
        c = $ts.dut.call("mesa_vcap_port_conf_get", port)
        c["key_type_is1_1"] = "MESA_VCAP_KEY_TYPE_MAC_IP_ADDR"
        $ts.dut.call("mesa_vcap_port_conf_set", port, c)
    end

    # Add translations
    group = 1
    c = {}
    c[:group_id] = group
    c[:trans_vid] = 1000
    c[:dir] = "MESA_VLAN_TRANS_DIR_INGRESS"
    256.times do |i|
        c[:vid] = (i + 1)
        $ts.dut.call("mesa_vlan_trans_group_add", c)
    end

    # Map port to group
    c = {}
    c[:group_id] =  group
    c[:port_list] = "#{port}"
    $ts.dut.call("mesa_vlan_trans_group_to_port_set", c)
    #$ts.dut.run("mesa-cmd debug api ai vx")
end

test "port-move-cpu" do
    break
    # Setup NPI port
    idx_npi = 0
    port = $ts.dut.p[0]
    c = $ts.dut.call("mesa_npi_conf_get")
    c["enable"] = true
    c["port_no"] = port
    $ts.dut.call("mesa_npi_conf_set", c)

    # Add static CPU MAC address
    e = {}
    e[:vid_mac] = {vid: 1, mac: {addr: [0, 0, 0, 0, 0, 1]}}
    e[:destination] = ""
    e[:copy_to_cpu] = true
    e[:copy_to_cpu_smac] = false
    e[:locked] = true
    e[:index_table] = false
    e[:aged] = false
    e[:cpu_queue] = 0
    $ts.dut.call("mesa_mac_table_add", e)

    # CPU/NPI Tx to VLAN
    f_base = "eth"
    f_end = "data pattern cnt 46"
    cmd = "ef name f_tx "
    cmd += cmd_tx_ifh_push({switch_frm: true})
    cmd += " eth"
    cmd += cmd_tag_push({tpid: 0x8100, vid: 1})
    cmd += " data pattern cnt 46"
    cmd += " tx #{$ts.pc.p[idx_npi]} name f_tx"
    $ts.pc.try(cmd)

    # Check that no port moves are seen
    s = $ts.dut.call("mesa_mac_table_status_get")
    check_counter("status[:moved]", s["moved"], 0)
end

test "pc-counters" do
    break
    if_list = [$ts.pc.p[0]]
    base = ethtool_stat($ts, nil, if_list)
    run_ef_tx_rx_cmd($ts, 0, [1, 2, 3], "eth")
    base, diff = ethtool_stat($ts, base, if_list)
    ethtool_show(if_list, diff)
end

test "ipmc-cpu-join" do
    break
    idx_tx = 0
    idx_rx = 1
    idx_npi = 2

    # NPI port
    c = $ts.dut.call("mesa_npi_conf_get")
    c["enable"] = true
    c["port_no"] = $ts.dut.p[idx_npi]
    $ts.dut.call("mesa_npi_conf_set", c)
    queue = 7
    c = $ts.dut.call("mesa_packet_rx_conf_get")
    c["queue"][queue]["npi"]["enable"] = true
    $ts.dut.call("mesa_packet_rx_conf_set", c)

    # ACL rule matching DIP, ignoring bit 23-27 like a MAC address entry
    c = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_IPV4")
    c["id"] = 1
    c["port_list"] = "#{$ts.dut.p[idx_tx]}"
    dip = c["frame"]["ipv4"]["dip"]
    dip["value"] = 0xe0010203
    dip["mask"] = 0xf07fffff
    a = c["action"]
    a["cpu"] = true
    a["cpu_queue"] = queue
    $ts.dut.call("mesa_ace_add", 0, c)

    # IP multicast ASM/SSM forwarding entries
    [0, 0x01020304].each do |sip|
        $ts.dut.call("mesa_ipv4_mc_add", 1, sip, 0xe1010203, "#{$ts.dut.p[idx_rx]}")
    end

    # Frame test
    ["1.2.3.4", "1.2.3.5"].each do |sip|
        f = "eth dmac 01:00:5e:01:02:03 ipv4 sip #{sip} dip 225.1.2.3 data pattern cnt 26"
        cmd = "ef name f1 #{f} name f2 "
        cmd += cmd_rx_ifh_push({port_idx: idx_tx})
        cmd += "#{f} "
        cmd += "tx #{$ts.pc.p[idx_tx]} name f1 "
        cmd += "rx #{$ts.pc.p[idx_rx]} name f1 "
        cmd += "rx #{$ts.pc.p[idx_npi]} name f2 "
        $ts.pc.try(cmd)
    end
end

test "MESA-1179-x2-pag-action-slots" do
    break # Commented out for now (exits here)
    iport = $ts.dut.p[0]
    eport = $ts.dut.p[1]
    rules = 6
    vid = 10
    clvid = 34
    pag = 1
    frames = 10
    ace_id = 1

    $ts.dut.p.each do |port|
        c = $ts.dut.call("mesa_vlan_port_conf_get", port)
        c["port_type"] = "MESA_VLAN_PORT_TYPE_UNAWARE"
        c["pvid"] = 4096
        c["untagged_vid"] = 4096
        $ts.dut.call("mesa_vlan_port_conf_set", port, c)
    end
    $ts.dut.call("mesa_vlan_port_members_set", clvid, port_idx_list_str([0, 1]))

    c = $ts.dut.call("mesa_vcl_port_conf_get", iport)
    c["key_type"] = "MESA_VCAP_KEY_TYPE_DOUBLE_TAG"
    c["dmac_dip"] = true
    $ts.dut.call("mesa_vcl_port_conf_set", iport, c)

    cnt = []
    iflow = []
    rules.times do |k|
        cnt[k] = $ts.dut.call("mesa_ingress_cnt_alloc", 1)
        iflow[k] = $ts.dut.call("mesa_iflow_alloc")
        c = $ts.dut.call("mesa_iflow_conf_get", iflow[k])
        c["cnt_enable"] = true
        c["cnt_id"] = cnt[k]
        $ts.dut.call("mesa_iflow_conf_set", iflow[k], c)
    end

    ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ANY")
    ace["id"] = ace_id
    ace["port_list"] = "#{iport}"
    ace["policy"]["value"] = pag
    ace["policy"]["mask"] = 0xff
    $ts.dut.call("mesa_ace_add", 0, ace)

    [nil, 0, 1, 2, 3, 4, 5].each do |pag_rule|
        t_i("PAG on rule #{pag_rule.nil? ? 'none' : pag_rule}")

        rules.times do |k|
            vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
            vce["id"] = (k + 1)
            vce["key"]["port_list"] = "#{iport}"
            tag = vce["key"]["tag"]
            tag["tagged"] = "MESA_VCAP_BIT_1"
            tag["s_tag"] = "MESA_VCAP_BIT_ANY"
            tag["vid"]["value"] = (vid + k)
            tag["vid"]["mask"] = 0xfff
            vce["action"]["vid"] = clvid
            vce["action"]["flow_id"] = iflow[k]
            vce["action"]["policy_no"] = pag if (k == pag_rule)
            $ts.dut.call("mesa_vce_add", 0, vce)
        end

        rules.times do |k|
            rules.times { |j| $ts.dut.call("mesa_ingress_cnt_clear", cnt[j], 0) }
            $ts.dut.call("mesa_port_counters_clear", eport)
            $ts.dut.call("mesa_ace_counter_clear", ace_id)
            $ts.pc.run("sudo ef tx #{$ts.pc.p[0]} rep #{frames} eth dmac 2 smac 1 ctag vid #{vid + k}")
            flows = []
            rules.times do |j|
                n = $ts.dut.call("mesa_ingress_cnt_get", cnt[j], 0)["rx_green"]["frames"]
                flows.push("#{j}:#{n}") if (n > 0)
            end
            tx = $ts.dut.call("mesa_port_counters_get", eport)["rmon"]["tx_etherStatsPkts"]
            hits = $ts.dut.call("mesa_ace_counter_get", ace_id)
            ok = (flows == ["#{k}:#{frames}"] && tx == frames &&
                  hits == ((k == pag_rule) ? frames : 0))
            msg = "rule #{k}: #{ok ? 'works' : 'BROKEN'}, iflow [#{flows.join(', ')}], " \
                  "eport tx #{tx}, PAG #{pag} hits #{hits}"
            if (ok)
                t_i(msg)
            else
                t_e(msg)
            end
        end

        rules.times { |k| $ts.dut.call("mesa_vce_del", k + 1) }
    end

    $ts.dut.call("mesa_ace_del", ace_id)
    rules.times do |k|
        $ts.dut.call("mesa_iflow_free", iflow[k])
        $ts.dut.call("mesa_ingress_cnt_free", cnt[k])
    end
end

test "tc10" do
    break
    c = $ts.dut.call("mesa_tc10_conf_get")
    c["inh_mode"] = "MESA_TC10_INH_MODE_HIGH"
    $ts.dut.call("mesa_tc10_conf_set", c)
    $ts.dut.run("mesa-cmd debug api cil misc")
end
