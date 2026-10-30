#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require 'openssl'

$ts = get_test_setup("mesa_pc_b2b_2x")

# Check if MACsec supported
cap_check_exit("MAC_SEC")

# Convert hex string to binary string
def str_hex2bin(s)
    return [s].pack('H*')
end

# Convert hex string to array of bytes
def str_hex2array(s)
    return [s].pack('H*').bytes
end

def sa_conf_get(key, salt, ssci)
    c = {}
    c["next_pn"] = 0
    s = {}
    # Key
    len = (key.size / 2)
    (32 - len).times do
        key += "00"
    end
    s["key"] = str_hex2array(key)
    s["len"] = len
    # Hash calculated using key on 128 zero bits
    key = key[0, len * 2]
    data = "00000000000000000000000000000000"
    cphr = "aes-#{len * 8}-ecb"
    cipher = OpenSSL::Cipher.new(cphr)
    cipher.encrypt
    cipher.key = str_hex2bin(key)
    hash = cipher.update(str_hex2bin(data)).unpack1('H*')
    s["hash"] = str_hex2array(hash)
    s["salt"] = str_hex2array(salt)
    c["sak"] = s
    c["ssci"] =  { "buf": str_hex2array(ssci) }
    t_i("cphr: #{cphr}")
    t_i("key : #{key}")
    t_i("hash: #{hash}")
    t_i("salt: #{salt}")
    t_i("ssci: #{ssci}")
    return c
end

def macsec_cnt(e)
    s = fld_get(e, :cnt, "")
    return (s == "" ? 1 : cap_get("MAC_SEC_" + s + "_CNT"))
end

$macsec_init_done = nil

def macsec_test(t)
    # General defaults
    gen = fld_get(t, :gen, {})
    len_def = fld_get(gen, :len, 46)
    cphr_def = fld_get(gen, :cphr, "128")
    offs_def = fld_get(gen, :offs)
    xpn_def = fld_get(gen, :xpn, false)
    port_id_def = fld_get(gen, :port_id, 1)
    mac_def = fld_get(gen, :mac, [0, 0, 0, 0, 0, 1])
    key = "00112233445566778899aabbccddeeff"
    if (cphr_def.include?("256"))
        key += key
    end
    key_def = fld_get(gen, :key, key)
    salt_def = fld_get(gen, :salt, "bbaa99887766554433221100")
    ssci_def = fld_get(gen, :ssci, "11223344")

    if($macsec_init_done == nil)
        $macsec_init_done = true
        $ts.dut.run("mesa-cmd port flow control disable")
        test_sleep(10)
    end

    # NPI port
    idx_npi = fld_get(t, :npi, nil)
    if (idx_npi != nil)
        c = $ts.dut.call("mesa_packet_rx_conf_get")
        q = 0
        c["queue"][q]["npi"]["enable"] = true
        c["map"]["bpdu_queue"] = q
        $ts.dut.call("mesa_packet_rx_conf_set", c)

        # Enable NPI port
        c = $ts.dut.call("mesa_npi_conf_get")
        c["enable"] = true
        c["port_no"] = $ts.dut.p[idx_npi]
        $ts.dut.call("mesa_npi_conf_set", c)
    end

    # Loop port
    idx_loop = fld_get(t, :loop, nil)
    if (idx_loop != nil)
        port = $ts.dut.p[idx_loop]
        c = $ts.dut.call("meba_capability", port, "MEPA_CAP_LOOPBACK")
        if ((c & 0x2) == 0)
            t_i("port #{port} does not support near-end loopback")
            test_skip
            return
        end
        $ts.dut.run("mesa-cmd port loopback #{port + 1} near-end")
        test_sleep(10)
    end

    # Port configuration
    cfg_tab = fld_get(t, :cfg, [])
    cfg_old = {}
    cfg_tab.each do |e|
        port = $ts.dut.p[e[:idx]]
        c = $ts.dut.call("mesa_vlan_port_conf_get", port)
        cfg_old = c.dup
        c["pvid"] = fld_get(e, :pvid, 1)
        c["untagged_vid"] = fld_get(e, :uvid, 1)
        $ts.dut.call("mesa_vlan_port_conf_set", port, c)
    end

    # VLAN configuration
    vln = fld_get(t, :vln, [])
    vln.each do |e|
        $ts.dut.call("mesa_vlan_port_members_set", e[:vid], port_idx_list_str(e[:idx_list]))
    end

    # Send background frames during configuration
    frm_tab = fld_get(t, :frb, [])
    frm_tab.each do |f|
        cmd = "ef name f0 eth et 0xaaaa data pattern cnt #{f[:len]}"
        f[:idx_tx].each do |idx|
            cmd += " tx #{$ts.pc.p[idx]} rep #{f[:rep]} name f0"
        end
        $ts.pc.bg("ef", cmd)
    end

    # Add SecY entries
    secy_cnt = 0
    secy_tab = fld_get(t, :secy, [])
    secy_tab.each do |e|
        cnt = macsec_cnt(e)
        secy_cnt += cnt
        cnt.times do |i|
            port = $ts.dut.p[fld_get(e, :idx)]
            port_id = (fld_get(e, :port_id, port_id_def) + i)
            mport = {port_no: port, port_id: port_id}
            c = {}
            mac = fld_get(e, :mac, mac_def)
            c["mac_addr"] = { "addr": mac }
            c["validate_frames"] = ("MESA_MAC_SEC_VF_" + fld_get(e, :val_frm, "STRICT"))
            c["replay_protect"] = fld_get(e, :rep_prot, true)
            c["replay_window"] = fld_get(e, :rep_win)
            c["protect_frames"] = fld_get(e, :prot_frm, true)
            c["use_sci"] = fld_get(e, :use_sci, false)
            c["use_es"] = fld_get(e, :use_es, true)
            c["use_scb"] = fld_get(e, :use_scb, false)
            c["cipher_suite"] = ("MESA_MAC_SEC_CS_GCM_AES_" + (xpn_def ? "XPN_" : "") + fld_get(e, :cphr, cphr_def))
            c["confidentiality_offset"] = offs_def
            c["vid"] = fld_get(e, :vid)
            c["eapol_tagged"] = fld_get(e, :eapol_tagged, false)
            c["ptp_ctrl"] = fld_get(e, :ptp_ctrl, false)
            $ts.dut.call("mesa_mac_sec_secy_conf_add", mport, c)
            ctrl = fld_get(e, :ctrl, true)
            if (ctrl != nil)
                $ts.dut.call("mesa_mac_sec_secy_ctrl_set", mport, {enable: ctrl})
            end
        end
    end

    # Add Rx SC entries
    rxsc_tab = fld_get(t, :rxsc, [])
    rxsc_tab.each do |e|
        cnt = macsec_cnt(e)
        cnt.times do |i|
            port = $ts.dut.p[fld_get(e, :idx)]
            port_id = fld_get(e, :port_id, port_id_def)
            mport = {port_no: port, port_id: port_id}
            sci = {}
            mac = fld_get(e, :mac, mac_def)
            sci["mac_addr"] = { "addr": mac }
            sci["port_id"] = (fld_get(e, :sci_port_id, port_id_def) + i)
            $ts.dut.call("mesa_mac_sec_rx_sc_add", mport, sci)
        end
    end

    # Add Rx SA entries
    rxsa_tab = fld_get(t, :rxsa, [])
    rxsa_tab.each do |e|
        cnt = macsec_cnt(e)
        if (cnt > secy_cnt)
            # Each SecY consumes one Rx SA
            cnt -= secy_cnt
        end
        cnt.times do |i|
            port = $ts.dut.p[fld_get(e, :idx)]
            port_id = fld_get(e, :port_id, port_id_def)
            mport = {port_no: port, port_id: port_id}
            sci = {}
            mac = fld_get(e, :mac, mac_def)
            sci["mac_addr"] = { "addr": mac }
            sci["port_id"] = (fld_get(e, :sci_port_id, port_id_def) + i / 2)
            an = fld_get(e, :an, i & 1)
            c = sa_conf_get(key_def, salt_def, ssci_def)
            $ts.dut.call("mesa_mac_sec_rx_sa_add", mport, sci, an, c)

            c = {}
            c["enable"] = fld_get(e, :ctrl, true)
            pn = fld_get(e, :next_pn)
            c["upd_next_pn"] = (pn > 0)
            c["next_pn"] = pn
            $ts.dut.call("mesa_mac_sec_rx_sa_ctrl_set", mport, sci, an, c)
        end
    end

    # Add Tx SC entries
    txsc_tab = fld_get(t, :txsc, [])
    txsc_tab.each do |e|
        cnt = macsec_cnt(e)
        cnt.times do |i|
            port = $ts.dut.p[fld_get(e, :idx)]
            port_id = (fld_get(e, :port_id, port_id_def) + i)
            mport = {port_no: port, port_id: port_id}
            $ts.dut.call("mesa_mac_sec_tx_sc_add", mport)
        end
    end

    # Add Tx SA entries
    txsa_tab = fld_get(t, :txsa, [])
    txsa_tab.each do |e|
        cnt = macsec_cnt(e)
        cnt.times do |i|
            port = $ts.dut.p[fld_get(e, :idx)]
            port_id = (fld_get(e, :port_id, port_id_def) + i / 4)
            mport = {port_no: port, port_id: port_id}
            an = fld_get(e, :an, i % 4)
            c = sa_conf_get(key_def, salt_def, ssci_def)
            c["confidentiality"] = fld_get(e, :confid, true)
            $ts.dut.call("mesa_mac_sec_tx_sa_add", mport, an, c)

            c = {}
            c["enable"] = fld_get(e, :ctrl, true)
            $ts.dut.call("mesa_mac_sec_tx_sa_ctrl_set", mport, an, c)
        end
    end

    # Send frames
    frm_tab = fld_get(t, :frm, [])
    frm_tab.each do |f|
        cmd = "ef"
        cmd_add = ""
        rep = fld_get(f, :rep)
        eapol = fld_get(f, :eapol, false)
        ptp = fld_get(f, :ptp, false)
        dmac = fld_get(f, :dmac, eapol ? "0180c2000003" : "ffffffffffff")
        smac = fld_get(f, :smac, "000000000001")
        len = fld_get(f, :len, len_def)
        pl_def = ""
        vid = fld_get(f, :vid)
        if (vid > 0)
            pl_def += ("8100" + ("%04x" % vid))
        end
        pl_def += fld_get(f, :et, eapol ? "888e" : ptp ? "88f7" : "aaaa")
        len.times do |i|
            pl_def += ("%02x" % (i & 0xff))
        end
        idx_list = []
        f[:fwd].each do |e|
            idx = e[:idx_tx]
            dir = "tx"
            if (idx == nil)
                idx = e[:idx_rx]
                dir = "rx"
            end
            if ($ts.dut.p[idx] == nil)
                next
            end
            idx_list.push(idx)
            pl = pl_def
            sec = e[:sec]
            if (sec != nil)
                # MACsec frame
                ver = fld_get(sec, :ver, 0)
                enc = fld_get(sec, :enc, 1)
                chg = fld_get(sec, :chg, enc)
                an = fld_get(sec, :an)
                sci = fld_get(sec, :sci, "")
                # TCI: E/C/AN
                tci = ((ver << 7) + (enc << 3) + (chg << 2) + an)
                case sci
                when "exp"
                    # Experimental, SCI = (BC, 0xffff)
                    sci = ""
                    iv = "0000000000000000"
                when "scb"
                    # TCI.ES = 1, TCI.SCB = 1, SCI = (SMAC, 0x0000)
                    sci = ""
                    tci += ((1 << 6) + (1 << 4))
                    iv = (smac + "0000")
                when ""
                    # TCI.ES = 1, TCI.SCB = 0, SCI = (SMAC, 0x0001)
                    tci += (1 << 6)
                    iv = (smac + "0001")
                else
                    # TCI.SC = 1, SCI added to SecTAG
                    tci += (1 << 5)
                    iv = sci
                end
                pn = ("%08x" % fld_get(sec, :pn, 1))
                if (xpn_def)
                    # XPN: IV is SSCI:PN xor SALT
                    a = str_hex2array(ssci_def + "00000000" + pn)
                    s = str_hex2array(salt_def)
                    a.size.times do |i|
                        a[i] = (a[i] ^ s[i])
                    end
                    iv = a.pack('C*').unpack1('H*')
                else
                    # PN: IV is SCI:PN
                    iv += pn
                end
                tag = "88e5"
                tag += ("%02x" % tci)
                tag += ("%02x" % (len < 46 ? (len + 2) : 0))
                tag += pn
                tag += sci
                key = key_def
                auth = (dmac + smac + tag)
                offs = (2 * offs_def)
                pl_len = pl.size
                if (enc == 0)
                    # No encryption
                    offs = pl_len
                end
                # Clear payload
                pl_clr = pl[0, offs]
                # Secure payload, to be encrypted
                pl_sec = pl[offs, pl_len - offs]
                auth += pl_clr
                cphr = ("aes-" + cphr_def + "-gcm")
                t_i("cphr: #{cphr}")
                t_i("key : #{key}")
                t_i("iv  : #{iv}")
                t_i("auth: #{auth}")
                t_i("pl  : #{pl_sec}")
                c = OpenSSL::Cipher.new(cphr)
                c.encrypt
                c.key = str_hex2bin(key)
                c.iv = str_hex2bin(iv)
                c.auth_data = str_hex2bin(auth)
                pl_sec = (c.update(str_hex2bin(pl_sec)) + c.final).unpack1('H*')
                pl = (tag + pl_clr + pl_sec + c.auth_tag.unpack1('H*'))
            end
            cmd += (" name f#{idx}")
            ifh_rx = fld_get(e, :ifh_rx, nil)
            if (ifh_rx != nil)
                cmd += (" " + cmd_rx_ifh_push({port_idx: ifh_rx}))
            end
            ifh_tx = fld_get(e, :ifh_tx, nil)
            if (ifh_tx != nil)
                info = {dst_port: $ts.dut.p[ifh_tx]}
                vid = fld_get(e, :ifh_vid)
                if (vid > 0)
                    info[:tag] = {"tpid"=>0, "pcp"=>0, "dei"=>false, "vid"=>vid}
                end
                cmd += (" " + cmd_tx_ifh_push(info))
            end
            cmd += (" data hex " + dmac + smac + pl)
            cmd_add += " #{dir} #{$ts.pc.p[idx]}"
            if (rep > 0)
                cmd_add += " rep #{rep}"
            end
            cmd_add += " name f#{idx}"
        end
        drop = fld_get(f, :drop, false)
        $ts.pc.p.each_with_index do |name, idx|
            if (!idx_list.include?(idx) && rep == 0)
                cmd_add += " rx #{name}"
                if (!drop)
                    cmd += (" name f#{idx} data hex " + dmac + smac + pl_def)
                    cmd_add += " name f#{idx}"
                end
            end
        end
        $ts.pc.try(cmd + cmd_add)
    end

    # SecY port status and counters
    secy_tab.each do |e|
        port = $ts.dut.p[fld_get(e, :idx)]
        port_id = fld_get(e, :port_id, port_id_def)
        mport = {port_no: port, port_id: port_id}
        st = fld_get(e, :st, nil)
        if (st != nil)
            s = $ts.dut.call("mesa_mac_sec_secy_port_status_get", mport)
            check_hash("secy(#{port})[:controlled]", s["controlled"], st)
        end
        ct = fld_get(e, :ct, nil)
        if (ct != nil)
            c = $ts.dut.call("mesa_mac_sec_secy_counters_get", mport)
            check_hash_def("cnt(#{port})[:uncontrolled]", c["uncontrolled"], fld_get(ct, :up, {}))
            check_hash_def("cnt(#{port})[:controlled]", c["controlled"], fld_get(ct, :cp, {}))
            check_hash_def("cnt(#{port})[:secy]", c["secy"], fld_get(ct, :sy, {}))
        end
    end

    # Rx SC status and counters
    rxsc_tab.each do |e|
        port = $ts.dut.p[fld_get(e, :idx)]
        port_id = fld_get(e, :port_id, port_id_def)
        mport = {port_no: port, port_id: port_id}
        sci = {}
        mac = fld_get(e, :mac, mac_def)
        sci["mac_addr"] = { "addr": mac }
        sci["port_id"] = fld_get(e, :sci_port_id, port_id_def)
        st = fld_get(e, :st, nil)
        if (st != nil)
            s = $ts.dut.call("mesa_mac_sec_rx_sc_status_get", mport, sci)
            check_hash("rx_sc(#{port})", s, st)
        end
        ct = fld_get(e, :ct, nil)
        if (ct != nil)
            c = $ts.dut.call("mesa_mac_sec_rx_sc_counters_get", mport, sci)
            check_hash_def("cnt(#{port})[:rx_sc]", c, ct)
        end
    end

    # Rx SA status
    rxsa_tab.each do |e|
        st = fld_get(e, :st, nil)
        next if st == nil
        port = $ts.dut.p[fld_get(e, :idx)]
        port_id = fld_get(e, :port_id, port_id_def)
        mport = {port_no: port, port_id: port_id}
        sci = {}
        mac = fld_get(e, :mac, mac_def)
        sci["mac_addr"] = { "addr": mac }
        sci["port_id"] = fld_get(e, :sci_port_id, port_id_def)
        an = fld_get(e, :an)
        s = $ts.dut.call("mesa_mac_sec_rx_sa_status_get", mport, sci, an)
        check_hash("rx_sa(#{port}, #{an})", s, st)
    end

    # Tx SC status and counters
    txsc_tab.each do |e|
        port = $ts.dut.p[fld_get(e, :idx)]
        port_id = fld_get(e, :secy_port_id, port_id_def)
        mport = {port_no: port, port_id: port_id}
        st = fld_get(e, :st, nil)
        if (st != nil)
            s = $ts.dut.call("mesa_mac_sec_tx_sc_status_get", mport)
            check_hash("tx_sc(#{port})", s, st)
        end
        ct = fld_get(e, :ct, nil)
        if (ct != nil)
            c = $ts.dut.call("mesa_mac_sec_tx_sc_counters_get", mport)
            check_hash_def("cnt(#{port})[:tx_sc]", c, ct)
        end
    end

    # Tx SA status
    txsa_tab.each do |e|
        st = fld_get(e, :st, nil)
        next if st == nil
        port = $ts.dut.p[fld_get(e, :idx)]
        port_id = fld_get(e, :secy_port_id, port_id_def)
        mport = {port_no: port, port_id: port_id}
        an = fld_get(e, :an)
        s = $ts.dut.call("mesa_mac_sec_tx_sa_status_get", mport, an)
        check_hash("tx_sa(#{port}, #{an})", s, st)
    end

    # Return here when debugging a test
    #return

    # Restore NPI configuration
    if (idx_npi != nil)
        c = $ts.dut.call("mesa_npi_conf_get")
        c["enable"] = false
        $ts.dut.call("mesa_npi_conf_set", c)
    end

    # Restore loop port
    if (idx_loop != nil)
        $ts.dut.run("mesa-cmd port loopback #{$ts.dut.p[idx_loop] + 1} disable")
        test_sleep(10)
    end

    # Restore VLAN port configuration
    cfg_tab.each do |e|
        port = $ts.dut.p[e[:idx]]
        $ts.dut.call("mesa_vlan_port_conf_set", port, cfg_old)
    end

    # Delete SecY entries
    secy_tab.each do |e|
        cnt = macsec_cnt(e)
        cnt.times do |i|
            port = $ts.dut.p[fld_get(e, :idx)]
            port_id = (fld_get(e, :port_id, port_id_def) + i)
            $ts.dut.call("mesa_mac_sec_secy_conf_del", { port_no: port, port_id: port_id})
        end
    end

    wait = fld_get(t, :wait)
    if (wait > 0)
        # Wait and run some command to get background output processed
        test_sleep(wait)
        $ts.pc.run("ls")
    end
end

test_table =
[
    # Ingress tests
    {
        txt: "rx-no-macsec-forward",
        frm: [{fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-controlled-port-disabled",
        secy: [{ctrl: nil, st: {mac_enabled: false, mac_operational: false}}],
        frm: [{drop: true, fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-controlled-port-enabled",
        secy: [{val_frm: "DISABLED",
                ct: {up: {in_octets: 60, in_bc_pkts: 1},
                     cp: {in_octets: 60, in_bc_pkts: 1},
                     sy: {in_pkts_untagged: 1}}}],
        frm: [{fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-uncontrolled-port",
        npi: 1,
        secy: [{ctrl: nil,
                ct: {up: {in_octets: 60, in_mc_pkts: 1},
                     cp: {in_discards: 1},
                     sy: {in_pkts_no_tag: 1}}}],
        frm: [{drop: true, eapol: true, fwd: [{idx_tx: 0}, {idx_rx: 1, ifh_rx: 0}]}],
    },
    {
        txt: "rx-ptp",
        secy: [{ptp_ctrl: true}],
        frm: [{ptp: true, fwd: [{idx_tx: 0}]}],
    },
    {
        txt: "rx-val-null",
        secy: [{val_frm: "NULL"}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}, {idx_rx: 1, sec: {}}, {idx_rx: 2, sec: {}}, {idx_rx: 3, sec: {}}]}],
    },
    {
        txt: "rx-val-disabled",
        secy: [{val_frm: "DISABLED"}],
        rxsc: [{ct: {pkts_unchecked: 1}}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {enc: 0}}]}],
    },
    {
        txt: "rx-val-check",
        secy: [{cphr: "256", val_frm: "CHECK"}],
        rxsc: [{ct: {pkts_invalid: 1}}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {enc: 0}}]}],
    },
    {
        txt: "rx-sci-def-sec-128",
        secy: [{ct: {up: {in_octets: 168, in_bc_pkts: 2},
                     cp: {in_octets: 120, in_bc_pkts: 2},
                     sy: {in_octets_decrypted: 48, in_octets_validated: 48}}}],
        rxsc: [{st: {receiving: true},
                ct: {pkts_ok: 2}}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]},
              {fwd: [{idx_tx: 0, sec: {enc: 0, pn: 2}}]}],
    },
    {
        txt: "rx-sci-def-sec-128-offset-30",
        gen: {offs: 30},
        secy: [{}],
        rxsc: [{}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]}],
    },
    {
        txt: "rx-sci-scb-sec-128",
        secy: [{}],
        rxsc: [{sci_port_id: 0}],
        rxsa: [{sci_port_id: 0}],
        frm: [{fwd: [{idx_tx: 0, sec: {sci: "scb"}}]}],
    },
    {
        txt: "rx-sci-exp-sec-128",
        secy: [{}],
        rxsc: [{mac: [0xff, 0xff, 0xff, 0xff, 0xff, 0xff], sci_port_id: 0xffff}],
        rxsa: [{mac: [0xff, 0xff, 0xff, 0xff, 0xff, 0xff], sci_port_id: 0xffff}],
        frm: [{fwd: [{idx_tx: 0, sec: {sci: "exp"}}]}],
    },
    {
        txt: "rx-sci-set-sec-128",
        secy: [{}],
        rxsc: [{mac: [0x11, 0x22, 0x33, 0x44, 0x55, 0x66], sci_port_id: 0x7788}],
        rxsa: [{mac: [0x11, 0x22, 0x33, 0x44, 0x55, 0x66], sci_port_id: 0x7788}],
        frm: [{fwd: [{idx_tx: 0, sec: {sci: "1122334455667788"}}]}],
    },
    {
        txt: "rx-sci-def-sec-256",
        gen: {cphr: "256"},
        secy: [{}],
        rxsc: [{}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]}],
    },
    {
        txt: "rx-sci-def-sec-xpn-128",
        gen: {xpn: true},
        secy: [{}],
        rxsc: [{}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]}],
    },
    {
        txt: "rx-sci-def-sec-xpn-256",
        gen: {cphr: "256", xpn: true},
        secy: [{}],
        rxsc: [{}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]}],
    },
    {
        txt: "rx-sci-def-sec-xpn-256-offset-50",
        gen: {cphr: "256", xpn: true, offs: 50, len: 60},
        secy: [{}],
        rxsc: [{}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {}}]}],
    },
    {
        txt: "rx-replay-protect-enable",
        secy: [{rep_win: 3}],
        rxsc: [{ct: {pkts_ok: 2, pkts_late: 1}}],
        rxsa: [{next_pn: 10,
                st: {in_use: true, next_pn: 11, lowest_pn: 8}}],
        frm: [{drop: true, fwd: [{idx_tx: 0, sec: {pn: 6}}]},
              {fwd: [{idx_tx: 0, sec: {pn: 8}}]},
              {fwd: [{idx_tx: 0, sec: {pn: 10}}]}],
    },
    {
        txt: "rx-replay-protect-disable",
        secy: [{rep_prot: false, rep_win: 3}],
        rxsc: [{ct: {pkts_ok: 2, pkts_delayed: 1}}],
        rxsa: [{}],
        frm: [{fwd: [{idx_tx: 0, sec: {pn: 10}}]},
              {fwd: [{idx_tx: 0, sec: {pn: 8}}]},
              {fwd: [{idx_tx: 0, sec: {pn: 7}}]}],
    },

    # Egress tests
    {
        txt: "tx-controlled-port-disabled",
        secy: [{ctrl: nil}],
        frm: [{drop: true, fwd: [{idx_tx: 1}, {idx_rx: 2}, {idx_rx: 3}]}],
    },
    {
        txt: "tx-controlled-port-enabled",
        secy: [{prot_frm: false,
                ct: {cp: {out_octets: 60, out_uc_pkts: 1},
                     sy: {out_pkts_untagged: 1}}}],
        frm: [{dmac: "000000000002", fwd: [{idx_tx: 1}]}],
    },
    {
        txt: "tx-uncontrolled-port",
        npi: 1,
        secy: [{ct: {up: {out_octets: 60, out_mc_pkts: 1}}}],
        frm: [{drop: true, eapol: true, fwd: [{idx_tx: 1, ifh_tx: 0}, {idx_rx: 0}]}],
    },
    {
        txt: "tx-ptp",
        secy: [{ptp_ctrl: true}],
        frm: [{ptp: true, fwd: [{idx_tx: 1}]}],
    },
    {
        txt: "tx-mtu-too-long",
        # Port MTU is 1518 bytes (incl. FCS) by default
        # Use VLAN to avoid forwarding to other ports, limiting test output
        cfg: [{idx: 0, pvid: 2, uvid: 2}, {idx: 1, pvid: 2, uvid: 2}],
        vln: [{vid: 2, idx_list: [0, 1]}],
        secy: [{ct: {cp: {out_octets: 2984, out_bc_pkts: 2, out_errors: 1},
                     sy: {out_octets_encrypted: 2960, out_pkts_too_long: 1}}}],
        txsc: [{}],
        txsa: [{}],
        # MACSec adds 24 bytes, so maximum payload is (1500 - 24) = 1476
        frm: [{len: 1476, drop: true, fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}]},
              {len: 1480, drop: true, fwd: [{idx_tx: 1}]}],
    },
    {
        txt: "tx-sci-def-sec-128",
        secy: [{ct: {cp: {out_octets: 60, out_bc_pkts: 1},
                     sy: {out_octets_encrypted: 48}}}],
        txsc: [{st: {transmitting: true},
                ct: {pkts_encrypted: 1}}],
        txsa: [{st: {in_use: true}}],
        frm: [{fwd: [{idx_tx: 1},{idx_rx: 0, sec: {}}]}],
    },
    {
        txt: "tx-sci-def-sec-128-offset-30",
        gen: {offs: 30},
        secy: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}]}],
    },
    {
        txt: "tx-sci-scb-sec-128",
        secy: [{use_scb: true}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {sci: "scb"}}]}],
    },
    {
        txt: "tx-sci-exp-sec-128",
        secy: [{use_es: false}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {sci: "exp"}}]}],
    },
    {
        txt: "tx-sci-set-sec-128",
        secy: [{use_sci: true, mac: [0x11, 0x22, 0x33, 0x44, 0x55, 0x66], port_id: 0x7788}],
        txsc: [{port_id: 0x7788}],
        txsa: [{port_id: 0x7788}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {sci: "1122334455667788"}}]}],
    },
    {
        txt: "tx-sci-def-sec-256",
        gen: {cphr: "256"},
        secy: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}]}],
    },
    {
        txt: "tx-sci-def-xpn-128",
        gen: {xpn: "true"},
        secy: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}]}],
    },
    {
        txt: "tx-sci-def-xpn-256",
        gen: {cphr: "256", xpn: "true"},
        secy: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}]}],
    },
    {
        txt: "tx-sci-def-xpn-256-offset-50",
        gen: {cphr: "256", xpn: "true", offs: 50, len: 60},
        secy: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}]}],
    },

    # Traffic during reconfiguration
    {
        txt: "rx-tx-reconfig",
        secy: [{val_frm: "NULL", prot_frm: false}],
        frb: [{rep: 200000, len: 1500, idx_tx: [0, 1]}],
        wait: 10,
    },

    # Use cases
    {
        txt: "use-case-port-based",
        cap: true,
        npi: 2,
        secy: [{}],
        rxsc: [{}],
        rxsa: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{drop: true, fwd: [{idx_tx: 0, sec: {}}, {idx_rx: 1}, {idx_rx: 3}]},
              {drop: true, fwd: [{idx_tx: 1}, {idx_rx: 0, sec: {}}, {idx_rx: 3}]},
              {drop: true, eapol: true, fwd: [{idx_tx: 0}, {idx_rx: 2, ifh_rx: 0}]},
              {drop: true, eapol: true, fwd: [{idx_tx: 2, ifh_tx: 0}, {idx_rx: 0}]}],
    },
    {
        txt: "use-case-one-vlan",
        cap: true,
        # Port index 0 is member of VLAN 2, sending untagged
        # Port index 1 is NPI port (automatically excluded from all VLANs)
        # Port index 2 is member of VLAN 2, sending untagged
        # EAPOL frames are tagged
        # PTP frames are in the clear
        npi: 1,
        cfg: [{idx: 0, pvid: 2, uvid: 2}, {idx: 2, pvid: 2, uvid: 2}],
        vln: [{vid: 2, idx_list: [0, 2]}],
        secy: [{vid: 2, eapol_tagged: true, ptp_ctrl: true}],
        rxsc: [{}],
        rxsa: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{drop: true, fwd: [{idx_tx: 0, sec: {}}, {idx_rx: 2}]},
              {drop: true, fwd: [{idx_tx: 2}, {idx_rx: 0, sec: {}}]},
              {drop: true, vid: 2, eapol: true, fwd: [{idx_tx: 0}, {idx_rx: 1, ifh_rx: 0}]},
              {drop: true, eapol: true, fwd: [{idx_tx: 1, ifh_tx: 0, ifh_vid: 2}, {idx_rx: 0}]},
              {drop: true, ptp: true, fwd: [{idx_tx: 0}, {idx_rx: 2}]},
              {drop: true, ptp: true, fwd: [{idx_tx: 2}, {idx_rx: 0}]}],
    },
    {
        txt: "use-case-two-vlans",
        cap: true,
        # Port index 0 is member of VLAN 2 and 3, sending untagged
        # Port index 1 is NPI port (automatically excluded from all VLANs)
        # Port index 2 is member of VLAN 2, sending untagged
        # Port index 3 is member of VLAN 3, sending untagged
        # EAPOL frames are tagged
        npi: 1,
        cfg: [{idx: 0, pvid: 2, uvid: 4096},
              {idx: 2, pvid: 2, uvid: 2},
              {idx: 3, pvid: 3, uvid: 3}],
        vln: [{vid: 2, idx_list: [0, 2]}, {vid: 3, idx_list: [0, 3]}],
        secy: [{},
               {port_id: 4, use_sci: true, vid: 2, eapol_tagged: true},
               {port_id: 5, use_sci: true, vid: 3, eapol_tagged: true}],
        rxsc: [{sci_port_id: 2}, {sci_port_id: 3}],
        rxsa: [{sci_port_id: 2}, {sci_port_id: 3}],
        txsc: [{port_id: 4}, {port_id: 5}],
        txsa: [{port_id: 4}, {port_id: 5}],
        frm: [{drop: true, fwd: [{idx_tx: 0, sec: {sci: "0000000000010002"}}, {idx_rx: 2}]},
              {drop: true, fwd: [{idx_tx: 0, sec: {sci: "0000000000010003"}}, {idx_rx: 2}]},
              {drop: true, fwd: [{idx_tx: 2}, {idx_rx: 0, sec: {sci: "0000000000010004"}}]},
              {drop: true, fwd: [{idx_tx: 3}, {idx_rx: 0, sec: {sci: "0000000000010005"}}]},
              {drop: true, vid: 2, eapol: true, fwd: [{idx_tx: 0}, {idx_rx: 1, ifh_rx: 0}]},
              {drop: true, vid: 3, eapol: true, fwd: [{idx_tx: 0}, {idx_rx: 1, ifh_rx: 0}]},
              {drop: true, eapol: true, fwd: [{idx_tx: 1, ifh_tx: 0, ifh_vid: 2}, {idx_rx: 0}]},
              {drop: true, eapol: true, fwd: [{idx_tx: 1, ifh_tx: 0, ifh_vid: 3}, {idx_rx: 0}]}],
    },
    {
        txt: "tx-loop-rx",
        cfg: [{idx: 0, pvid: 2, uvid: 2}, {idx: 1, pvid: 2, uvid: 2}],
        vln: [{vid: 2, idx_list: [0, 1]}],
        loop: 0,
        secy: [{ct: {up: {in_octets: 84000000, in_bc_pkts: 1000000},
                     cp: {in_octets: 60000000, in_bc_pkts: 1000000, out_octets: 60000000, out_bc_pkts: 1000000},
                     sy: {in_octets_decrypted: 48000000, out_octets_encrypted: 48000000}}}],
        rxsc: [{}],
        rxsa: [{}],
        txsc: [{}],
        txsa: [{}],
        frm: [{drop: true, fwd: [{idx_tx: 1}, {idx_rx: 1}]},
              {rep: 999999, fwd: [{idx_tx: 1}]}],
    },

    # Configuration and status
    {
        # 2xSecY, 4xRxSC, 8xRxSA, 2xTxSC, 4xTxSA
        txt: "rx-tx-conf-status",
        secy: [{idx: 0, st: {mac_enabled: true, mac_operational: true}},
               {idx: 1, st: {mac_enabled: true, mac_operational: true}}],
        rxsc: [{idx: 0, st: {receiving: true}},
               {idx: 0, sci_port_id: 2, st: {receiving: true}},
               {idx: 1, st: {receiving: true}},
               {idx: 1, sci_port_id: 2, st: {receiving: true}}],
        rxsa: [{idx: 0, st: {in_use: true}},
               {idx: 0, an: 1, st: {in_use: true}},
               {idx: 0, sci_port_id: 2, st: {in_use: true}},
               {idx: 0, sci_port_id: 2, an: 1, st: {in_use: true}},
               {idx: 1, st: {in_use: true}},
               {idx: 1, an: 1, st: {in_use: true}},
               {idx: 1, sci_port_id: 2, st: {in_use: true}},
               {idx: 1, sci_port_id: 2, an: 1, st: {in_use: true}}],
        txsc: [{idx: 0, st: {transmitting: true, encoding_sa: 1}},
               {idx: 1, st: {transmitting: true, encoding_sa: 1}}],
        txsa: [{idx: 0, st: {in_use: false}}, {idx: 0, an: 1, st: {in_use: true}},
               {idx: 1, st: {in_use: false}}, {idx: 1, an: 1, st: {in_use: true}}],
    },
    {
        txt: "rx-tx-conf-max",
        secy: [{cnt: "SECY"}],
        rxsc: [{cnt: "RX_SC"}],
        rxsa: [{cnt: "RX_SA"}],
        txsc: [{cnt: "TX_SC"}],
        txsa: [{cnt: "TX_SA"}],
    },
    {
        txt: "rx-strict-counters",
        secy: [{idx: 0,
                ct: {up: {in_octets: 320, in_uc_pkts: 1, in_bc_pkts: 3},
                     cp: {in_discards: 1, in_errors: 3},
                     sy: {in_pkts_no_tag: 1, in_pkts_bad_tag: 1, in_pkts_no_sa_error: 2}}}],
        rxsc: [{ct: {}}],
        rxsa: [{}, {an: 1, ctrl: false}],
        frm: [
            # in_octets: 60+0, uc_pkts: 1+0, in_discards: 1, in_pkts_no_tag: 1
            {drop: true, dmac: "000000000010", fwd: [{idx_tx: 0}]},
            # in_octets: 84+0, bc_pkts: 1+0, in_errors: 1, in_pkts_bad_tag: 1
            {drop: true, fwd: [{idx_tx: 0, sec: {ver: 1}}]},
            # in_octets: 92+0, bc_pkts: 1+0, in_errors: 1, in_pkts_sa_error/no_sci: 1,
            {drop: true, fwd: [{idx_tx: 0, sec: {sci: "1122334455667788"}}]},
            # in_octets: 84+0, bc_pkts: 1+0, in_errors: 1, in_pkts_sa_error/no_sa: 1,
            {drop: true, fwd: [{idx_tx: 0, sec: {an: 1}}]},
        ],
    },
    {
        txt: "rx-no-check-counters",
        secy: [{idx: 0, val_frm: "DISABLED",
                ct: {up: {in_octets: 152, in_bc_pkts: 2, in_pkts_untagged: 1},
                     cp: {in_octets: 120, in_bc_pkts: 2},
                     sy: {in_pkts_untagged: 1, in_pkts_no_sa: 1}}}],
        rxsc: [{ct: {}}],
        rxsa: [{}],
        frm: [
            # in_octets: 60+60, bc_pkts: 1+1, in_pkts_untagged: 1
            {fwd: [{idx_tx: 0}]},
            # in_octets: 92+60, bc_pkts: 1+1, in_pkts_no_sa/unknown_sci: 1
            {fwd: [{idx_tx: 0, sec: {enc: 0, sci: "1122334455667788"}}]},
        ],
    },
]

# Run all or selected test
sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        if (t[:cap] && $ts.dut.p.size < 4)
            # Test requires 4 ports
            test_skip
        else
            macsec_test(t)
        end
    end
end

test_summary

test "dump" do
    break
    $ts.dut.run("mesa-cmd deb api macsec action 0xff")
    port_list = ""
    $ts.dut.p.each do |port|
        if (port_list != "")
            port_list += ","
        end
        port_list += "#{port + 1}"
    end
    #$ts.dut.run("mesa-cmd deb api ci acl #{port_list} action 5")
end

