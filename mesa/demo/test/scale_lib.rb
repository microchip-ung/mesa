# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

# Scale test, the mesa-demo -c option is given by the test script.
# For each scaled feature, one entry is added and deleted. If the resulting scale is zero,
# adding an entry must fail.

$scale_vid = 10

def scale_port
    $ts.dut.port_list[0]
end

# Router leg for routes and neighbours
def scale_rleg(add)
    return if ($scale_status["rleg_cnt"] == 0)
    if (add)
        conf = $ts.dut.call("mesa_l3_common_get")
        conf["rleg_mode"] = "MESA_ROUTING_RLEG_MAC_MODE_SINGLE"
        conf["base_address"] = {addr: [0x00, 0x01, 0xc1, 0x00, 0x00, 0x10]}
        conf["routing_enable"] = true
        $ts.dut.call("mesa_l3_common_set", conf)
        $ts.dut.call("mesa_l3_rleg_add", scale_rleg_conf)
    else
        $ts.dut.call("mesa_l3_rleg_del", $scale_vid)
    end
end

def scale_rleg_conf
    {
        rleg_enable: false,
        rleg_id: 0,
        ipv4_unicast_enable: true,
        ipv6_unicast_enable: false,
        ipv4_multicast_enable: false,
        ipv6_multicast_enable: false,
        ipv4_icmp_redirect_enable: false,
        ipv6_icmp_redirect_enable: false,
        vlan: $scale_vid,
        vrid0_enable: false,
        vrid0: 0,
        vrid1_enable: false,
        vrid1: 0,
        mc_ttl_limit_enable: false,
        mc_ttl_limit: 0
    }
end

def scale_route
    {
        type: "MESA_ROUTING_ENTRY_TYPE_IPV4_UC",
        route: {ipv4_uc: {network: {address: 0x0a0a0a00, prefix_size: 24}, destination: 0}},
        vlan: $scale_vid
    }
end

def scale_neighbour
    {
        dmac: {addr: [0x00, 0x00, 0x00, 0x00, 0x10, 0x02]},
        vlan: $scale_vid,
        dip: {type: "MESA_IP_TYPE_IPV4", addr: {ipv4: 0x0a0a0a02}}
    }
end

def scale_mport
    {port_no: scale_port, port_id: 1}
end

def scale_sci
    {mac_addr: {addr: [0x00, 0x00, 0x00, 0x00, 0x20, 0x01]}, port_id: 1}
end

def scale_secy_conf
    {
        mac_addr: {addr: [0x00, 0x00, 0x00, 0x00, 0x20, 0x02]},
        validate_frames: "MESA_MAC_SEC_VF_STRICT",
        replay_protect: false,
        replay_window: 0,
        protect_frames: true,
        use_sci: true,
        use_es: false,
        use_scb: false,
        cipher_suite: "MESA_MAC_SEC_CS_GCM_AES_128",
        confidentiality_offset: 0,
        vid: 0,
        eapol_tagged: false,
        ptp_ctrl: false
    }
end

def scale_sa_conf(tx)
    c = {
        next_pn: 1,
        sak: {key: Array.new(32, 0x11), hash: Array.new(16, 0x22), salt: Array.new(12, 0x33)},
        ssci: {buf: [0, 0, 0, 1]}
    }
    c[:confidentiality] = true if (tx)
    c
end

# SecY, optionally with Rx SC (:rx) or Tx SC (:tx)
def scale_secy(add, sc = nil)
    return if ($scale_status["mac_sec_secy_cnt"] == 0)
    if (add)
        $ts.dut.call("mesa_mac_sec_secy_conf_add", scale_mport, scale_secy_conf)
        $ts.dut.call("mesa_mac_sec_rx_sc_add", scale_mport, scale_sci) if (sc == :rx)
        $ts.dut.call("mesa_mac_sec_tx_sc_add", scale_mport) if (sc == :tx)
    else
        # Deleting the SecY deletes its SCs and SAs
        $ts.dut.call("mesa_mac_sec_secy_conf_del", scale_mport)
    end
end

def scale_mac
    {
        vid_mac: {vid: 1, mac: {addr: [0x00, 0x00, 0x00, 0x00, 0x10, 0x01]}},
        destination: "#{scale_port}",
        copy_to_cpu: false,
        copy_to_cpu_smac: false,
        locked: true,
        index_table: false,
        aged: false,
        cpu_queue: 0,
    }
end

# Each entry has a scale field, an optional capability required for the feature (cap), an
# optional capability returning the resulting scale (cap_cnt) and either an ID function
# (indexed table, optionally with the last valid ID) or add/delete functions. The functions take the call method, :call or :call_err. The value returned by the
# add function is given to the delete function.
$scale_table = [
    {
        txt: "port counters",
        field: "port_cnt",
        last: -> { $ts.dut.port_list.max },
        id: ->(m, id) { $ts.dut.send(m, "mesa_port_counters_get", id) },
    },
    {
        txt: "QoS port configuration",
        field: "port_cnt",
        last: -> { $ts.dut.port_list.max },
        id: ->(m, id) { $ts.dut.send(m, "mesa_qos_port_conf_get", id) },
    },
    {
        txt: "PSFP stream gates",
        field: "psfp_gate_cnt",
        cap_cnt: "L2_PSFP_GATE_CNT",
        id: ->(m, id) { $ts.dut.send(m, "mesa_psfp_gate_conf_get", id) },
    },
    {
        txt: "PSFP stream filters",
        field: "psfp_filter_cnt",
        cap_cnt: "L2_PSFP_FILTER_CNT",
        id: ->(m, id) { $ts.dut.send(m, "mesa_psfp_filter_conf_get", id) },
    },
    {
        txt: "FRER compound streams",
        field: "frer_cstream_cnt",
        cap_cnt: "L2_FRER_CSTREAM_CNT",
        id: ->(m, id) { $ts.dut.send(m, "mesa_frer_cstream_conf_get", id) },
    },
    {
        txt: "FRER member streams",
        field: "frer_mstream_cnt",
        cap_cnt: "L2_FRER_MSTREAM_CNT",
        add: ->(m) { $ts.dut.send(m, "mesa_frer_mstream_alloc", "#{scale_port}") },
        del: ->(id) { $ts.dut.call("mesa_frer_mstream_free", id) },
    },
    {
        txt: "DLB policers",
        field: "policer_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_dlb_policer_alloc", 1) },
        del: ->(id) { $ts.dut.call("mesa_dlb_policer_free", id) },
    },
    {
        txt: "ingress counters",
        field: "icnt_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_ingress_cnt_alloc", 1) },
        del: ->(id) { $ts.dut.call("mesa_ingress_cnt_free", id) },
    },
    {
        txt: "egress counters",
        field: "ecnt_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_egress_cnt_alloc", 1) },
        del: ->(id) { $ts.dut.call("mesa_egress_cnt_free", id) },
    },
    {
        txt: "ingress flows",
        field: "iflow_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_iflow_alloc") },
        del: ->(id) { $ts.dut.call("mesa_iflow_free", id) },
    },
    {
        txt: "egress flows",
        field: "eflow_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_eflow_alloc") },
        del: ->(id) { $ts.dut.call("mesa_eflow_free", id) },
    },
    {
        txt: "VLAN classification rules",
        field: "vce_cnt",
        add: ->(m) {
            vce = $ts.dut.call("mesa_vce_init", "MESA_VCE_TYPE_ANY")
            vce["id"] = 1
            $ts.dut.send(m, "mesa_vce_add", 0, vce)
            1
        },
        del: ->(id) { $ts.dut.call("mesa_vce_del", id) },
    },
    {
        txt: "egress tagging rules",
        field: "tce_cnt",
        add: ->(m) {
            tce = $ts.dut.call("mesa_tce_init")
            tce["id"] = 1
            tce["key"]["port_list"] = "#{scale_port}"
            $ts.dut.send(m, "mesa_tce_add", 0, tce)
            1
        },
        del: ->(id) { $ts.dut.call("mesa_tce_del", id) },
    },
    {
        txt: "ingress ACL rules",
        field: "ace_cnt",
        add: ->(m) {
            ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ANY")
            ace["id"] = 1
            $ts.dut.send(m, "mesa_ace_add", 0, ace)
            1
        },
        del: ->(id) { $ts.dut.call("mesa_ace_del", id) },
    },
    {
        txt: "egress ACL rules",
        field: "eace_cnt",
        cap: "ACL_HACL",
        add: ->(m) {
            ace = $ts.dut.call("mesa_hace_init", "MESA_ACE_TYPE_ANY")
            ace["id"] = 1
            ace["key"]["port_list"] = "#{scale_port}"
            $ts.dut.send(m, "mesa_hace_add", "MESA_HACL_TYPE_EPACL", 0, ace)
            1
        },
        del: ->(id) { $ts.dut.call("mesa_hace_del", "MESA_HACL_TYPE_EPACL", id) },
    },
    {
        txt: "MAC addresses",
        field: "mac_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_mac_table_add", scale_mac) },
        del: ->(id) { $ts.dut.call("mesa_mac_table_del", scale_mac[:vid_mac]) },
    },
    {
        txt: "IP multicast entries",
        field: "ipmc_cnt",
        add: ->(m) { $ts.dut.send(m, "mesa_ipv4_mc_add", 1, 0x0a000001, 0xe1010101, "#{scale_port}") },
        del: ->(id) { $ts.dut.call("mesa_ipv4_mc_del", 1, 0x0a000001, 0xe1010101) },
    },
    {
        txt: "router legs",
        field: "rleg_cnt",
        cap_cnt: "L3_RLEG_CNT",
        add: ->(m) { $ts.dut.send(m, "mesa_l3_rleg_add", scale_rleg_conf) },
        del: ->(id) { $ts.dut.call("mesa_l3_rleg_del", $scale_vid) },
    },
    {
        txt: "IP routes",
        field: "route_cnt",
        cap_cnt: "L3_LPM_CNT",
        pre: -> { scale_rleg(true) },
        add: ->(m) { $ts.dut.send(m, "mesa_l3_route_add", scale_route) },
        del: ->(id) { $ts.dut.call("mesa_l3_route_del", scale_route) },
        post: -> { scale_rleg(false) },
    },
    {
        txt: "IP neighbours",
        field: "neighbour_cnt",
        pre: -> { scale_rleg(true) },
        add: ->(m) { $ts.dut.send(m, "mesa_l3_neighbour_add", scale_neighbour) },
        del: ->(id) { $ts.dut.call("mesa_l3_neighbour_del", scale_neighbour) },
        post: -> { scale_rleg(false) },
    },
    {
        txt: "MACsec SecYs",
        field: "mac_sec_secy_cnt",
        cap: "MAC_SEC",
        cap_cnt: "MAC_SEC_SECY_CNT",
        add: ->(m) { $ts.dut.send(m, "mesa_mac_sec_secy_conf_add", scale_mport, scale_secy_conf) },
        del: ->(id) { $ts.dut.call("mesa_mac_sec_secy_conf_del", scale_mport) },
    },
    {
        txt: "MACsec Rx SCs",
        field: "mac_sec_rx_sc_cnt",
        cap: "MAC_SEC",
        cap_cnt: "MAC_SEC_RX_SC_CNT",
        pre: -> { scale_secy(true) },
        add: ->(m) { $ts.dut.send(m, "mesa_mac_sec_rx_sc_add", scale_mport, scale_sci) },
        del: ->(id) { $ts.dut.call("mesa_mac_sec_rx_sc_del", scale_mport, scale_sci) },
        post: -> { scale_secy(false) },
    },
    {
        txt: "MACsec Rx SAs",
        field: "mac_sec_rx_sa_cnt",
        cap: "MAC_SEC",
        cap_cnt: "MAC_SEC_RX_SA_CNT",
        pre: -> { scale_secy(true, ($scale_status["mac_sec_rx_sc_cnt"] == 0 ? nil : :rx)) },
        add: ->(m) { $ts.dut.send(m, "mesa_mac_sec_rx_sa_add", scale_mport, scale_sci, 0, scale_sa_conf(false)) },
        del: ->(id) { $ts.dut.call("mesa_mac_sec_rx_sa_del", scale_mport, scale_sci, 0) },
        post: -> { scale_secy(false) },
    },
    {
        txt: "MACsec Tx SAs",
        field: "mac_sec_tx_sa_cnt",
        cap: "MAC_SEC",
        cap_cnt: "MAC_SEC_TX_SA_CNT",
        pre: -> { scale_secy(true, :tx) },
        add: ->(m) { $ts.dut.send(m, "mesa_mac_sec_tx_sa_add", scale_mport, 0, scale_sa_conf(true)) },
        del: ->(id) { $ts.dut.call("mesa_mac_sec_tx_sa_del", scale_mport, 0) },
        post: -> { scale_secy(false) },
    },
]

def do_test(t)
    n = $scale_status[t[:field]]
    t_i("#{t[:txt]}: #{n}")

    if (t[:cap] != nil and cap_get(t[:cap]) == 0)
        t_i("#{t[:cap]} not supported")
        return
    end

    # The capability returns the resulting scale
    if (t[:cap_cnt] != nil and (cnt = cap_get(t[:cap_cnt])) != n)
        t_e("#{t[:cap_cnt]}: #{cnt}, expected: #{n}")
    end

    if (t[:id] != nil)
        # Indexed table, the last index is valid and the next one is not
        last = (t[:last] != nil ? t[:last].call : n - 1)
        t[:id].call(:call, last) if (n > 0)
        t[:id].call(:call_err, n)
    else
        # Add and delete one entry, adding must fail if the resulting scale is zero
        t[:pre].call if (t[:pre] != nil)
        if (n > 0)
            t[:del].call(t[:add].call(:call))
        else
            t[:add].call(:call_err)
        end
        t[:post].call if (t[:post] != nil)
    end
end

def scale_test_run
    $scale_status = $ts.dut.call("mesa_inst_scale_status_get")

    test "forwarding" do
        # Broadcast frame flooded to the other ports
        rx_list = (1...$ts.dut.port_list.size).to_a
        run_ef_tx_rx_cmd($ts, 0, rx_list, "eth dmac ff:ff:ff:ff:ff:ff smac 00:00:00:00:00:01")
    end

    $scale_table.each do |t|
        test t[:txt] do
            do_test(t)
        end
    end

    test "poll" do
        t_i("Let the periodic polling run with the scaled tables")
        sleep(5)
        $ts.dut.call("mesa_inst_scale_status_get")
    end
end
