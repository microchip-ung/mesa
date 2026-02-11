#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require 'openssl'

$ts = get_test_setup("mesa_pc_b2b_4x")

# Check if MACsec supported
cap_check_exit("MAC_SEC")

def macsec_test(t)
    # Add SecY entries
    mac_def = [0, 0, 0, 0, 0, 1]
    port_id_def = 1
    secy_tab = fld_get(t, :secy, [])
    secy_tab.each do |e|
        port = $ts.dut.p[e[:idx]]
        port_id = fld_get(e, :port_id, port_id_def)
        mport = { port_no: port, port_id: port_id}
        c = {}
        mac = fld_get(e, :mac, mac_def)
        c["mac_addr"] = { "addr": mac }
        c["validate_frames"] = ("MESA_MAC_SEC_VF_" + fld_get(e, :val_frm, "STRICT"))
        c["replay_protect"] = false
        c["replay_window"] = 0
        c["protect_frames"] = false
        c["always_include_sci"] = false
        c["use_es"] = false
        c["use_scb"] = false
        c["cipher_suite"] = ("MESA_MAC_SEC_CS_GCM_AES_" + fld_get(e, :cipher, "128"))
        c["confidentiality_offset"] = 0
        $ts.dut.call("mesa_mac_sec_secy_conf_add", mport, c)
        ctrl = e[:ctrl]
        if (ctrl != nil)
            $ts.dut.call("mesa_mac_sec_secy_ctrl_set", mport, {enable: ctrl})
        end
    end

    # Add Rx SC entries
    rxsc_tab = fld_get(t, :rxsc, [])
    rxsc_tab.each do |e|
        port = $ts.dut.p[e[:idx]]
        port_id = fld_get(e, :secy_port_id, port_id_def)
        mport = { port_no: port, port_id: port_id}
        sci = {}
        mac = fld_get(e, :mac, mac_def)
        sci["mac_addr"] = { "addr": mac }
        sci["port_id"] = fld_get(e, :port_id, port_id_def)
        $ts.dut.call("mesa_mac_sec_rx_sc_add", mport, sci)
    end

    # Add Rx SA entries
    def_key = fld_get(t, :key, "00112233445566778899aabbccddeeff")
    rxsa_tab = fld_get(t, :rxsa, [])
    rxsa_tab.each do |e|
        port = $ts.dut.p[e[:idx]]
        port_id = fld_get(e, :secy_port_id, port_id_def)
        mport = { port_no: port, port_id: port_id}
        sci = {}
        mac = fld_get(e, :mac, mac_def)
        sci["mac_addr"] = { "addr": mac }
        sci["port_id"] = fld_get(e, :port_id, port_id_def)
        an = fld_get(e, :an)
        c = {}
        c["xpn"] = false
        c["next_pn"] = { "pn": 0, "xpn": 0}
        c["lowest_pn"] = { "pn": 0, "xpn": 0}
        s = {}
        # Key
        key = fld_get(e, :key, def_key)
        len = (key.size / 2)
        (32 - len).times do
            key += "00"
        end
        s["key"] = [key].pack('H*').bytes
        s["len"] = len
        # Hash calculated using key on 128 zero bits
        key = key[0, 32]
        data = "00000000000000000000000000000000"
        cipher = OpenSSL::Cipher.new("aes-128-ecb")
        cipher.encrypt
        cipher.key = [key].pack('H*')
        hash = cipher.update([data].pack('H*')).unpack1('H*')
        t_i("key : #{key}")
        t_i("hash: #{hash}")
        s["hash"] = [hash].pack('H*').bytes
        s["salt"] = [1,2,3,4,5,6,7,8,9,10,11,12]
        c["sak"] = s
        c["ssci"] =  { "buf": [1,2,3,4] }
        $ts.dut.call("mesa_mac_sec_rx_sa_add", mport, sci, an, c)
    end

    # Send frames
    frm_tab = fld_get(t, :frm, [])
    frm_tab.each do |f|
        cmd = "ef"
        cmd_add = ""
        dmac = fld_get(f, :dmac, "ffffffffffff")
        smac = fld_get(f, :smac, "000000000001")
        len = fld_get(f, :len, 46)
        pl_def = fld_get(f, :et, "aaaa")
        len.times do |i|
            pl_def += ("%02x" % i)
        end
        idx_list = []
        f[:fwd].each do |e|
            idx = e[:idx_tx]
            dir = "tx"
            if (idx == nil)
                idx = e[:idx_rx]
                dir = "rx"
            end
            idx_list.push(idx)
            pl = pl_def
            sec = e[:sec]
            if (sec != nil)
                # MACsec frame
                enc = fld_get(sec, :enc, 1)
                chg = fld_get(sec, :chg, enc)
                an = fld_get(sec, :an)
                sci = fld_get(sec, :sci, "")
                # TCI: E/C/AN
                tci = ((enc << 3) + (chg << 2) + an)
                iv = "0000000000000000"
                case sci
                when "exp"
                    # Experimental, SCI = (BC, 0xffff)
                    sci = ""
                when "scb"
                    # TCI.ES = 1, TCI.SCB = 1, SCI = (SMAC, 0x0000)
                    sci = ""
                    tci += ((1 << 6) + (1 << 4))
                when ""
                    # TCI.ES = 1, TCI.SCB = 0, SCI = (SMAC, 0x0001)
                    tci += (1 << 6)
                else
                    # TCI.SC = 1, SCI added to SecTAG
                    tci += (1 << 5)
                    iv = sci
                end
                pn = ("%08x" % fld_get(sec, :pn, 1))
                iv += pn
                tag = "88e5"
                tag += ("%02x" % tci)
                tag += ("%02x" % (len < 46 ? (len + 2) : 0))
                tag += pn
                tag += sci
                key = fld_get(sec, :key, def_key)
                auth = (dmac + smac + tag)
                if (enc == 0)
                    auth += pl
                end
                t_i("key : #{key}")
                t_i("iv  : #{iv}")
                t_i("auth: #{auth}")
                t_i("pl  : #{pl}")
                cpr = fld_get(sec, :cpr, "128")
                c = OpenSSL::Cipher.new("aes-#{cpr}-gcm")
                c.encrypt
                c.key = [key].pack('H*')
                c.iv = [iv].pack('H*')
                c.auth_data = [auth].pack('H*')
                pl_sec = (c.update([pl].pack('H*')) + c.final).unpack1('H*')
                if (enc == 1)
                    # Secure payload used
                    pl = pl_sec
                end
                pl = (tag + pl + c.auth_tag.unpack1('H*'))
            end
            cmd += (" name f#{idx} data hex " + dmac + smac + pl)
            cmd_add += " #{dir} #{$ts.pc.p[idx]} name f#{idx}"
        end
        drop = fld_get(f, :drop, false)
        $ts.pc.p.each_with_index do |name, idx|
            if (!idx_list.include?(idx))
                cmd_add += " rx #{name}"
                if (!drop)
                    cmd += (" name f#{idx} data hex " + dmac + smac + pl_def)
                    cmd_add += " name f#{idx}"
                end
            end
        end
        $ts.pc.try(cmd + cmd_add)
    end

    # Return here when debugging a test
    #return

    # Delete SecY entries
    secy_tab.each do |e|
        port = $ts.dut.p[e[:idx]]
        $ts.dut.call("mesa_mac_sec_secy_conf_del", { port_no: port, port_id: 1})
    end
end

test_table =
[
    {
        txt: "rx-no-macsec-forward",
        frm: [{fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-controlled-port-disabled",
        secy: [{idx: 0}],
        frm: [{drop: true, fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-controlled-port-enabled",
        secy: [{idx: 0, val_frm: "DISABLED", ctrl: true}],
        frm: [{fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-uncontrolled-port",
        secy: [{idx: 0}],
        frm: [{et: "888e", fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-unsec-data",
        secy: [{idx: 0, val_frm: "DISABLED", ctrl: true}],
        frm: [{fwd: [{idx_tx: 0, sec: {enc: 0}}]}],
    },
    {
        txt: "rx-sci-def-sec-data",
        secy: [{idx: 0, ctrl: true}],
        rxsc: [{idx: 0}],
        rxsa: [{idx: 0}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]}],
    },
    {
        txt: "rx-sci-scb-sec-data",
        secy: [{idx: 0, ctrl: true}],
        rxsc: [{idx: 0, port_id: 0}],
        rxsa: [{idx: 0, port_id: 0}],
        frm: [{fwd: [{idx_tx: 0, sec: {sci: "scb"}}]}],
    },
    {
        txt: "rx-sci-exp-sec-data",
        secy: [{idx: 0, ctrl: true}],
        rxsc: [{idx: 0, mac: [0xff, 0xff, 0xff, 0xff, 0xff, 0xff], port_id: 0xffff}],
        rxsa: [{idx: 0, mac: [0xff, 0xff, 0xff, 0xff, 0xff, 0xff], port_id: 0xffff}],
        frm: [{fwd: [{idx_tx: 0, sec: {sci: "exp"}}]}],
    },
    {
        txt: "rx-sci-set-sec-data",
        secy: [{idx: 0, ctrl: true}],
        rxsc: [{idx: 0, mac: [0x11, 0x22, 0x33, 0x44, 0x55, 0x66], port_id: 0x7788}],
        rxsa: [{idx: 0, mac: [0x11, 0x22, 0x33, 0x44, 0x55, 0x66], port_id: 0x7788}],
        frm: [{fwd: [{idx_tx: 0, sec: {sci: "1122334455667788"}}]}],
    },
]

# Run all or selected test
sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        macsec_test(t)
    end
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api macsec action 0x00000000")
end

