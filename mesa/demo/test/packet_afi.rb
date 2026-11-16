#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

#---------- Configuration -----------------------------------------------------

$idx_npi = 0
$idx_rx  = 1

test "conf" do
    t_i("NPI port")
    conf = $ts.dut.call("mesa_npi_conf_get")
    conf["enable"] = true
    conf["port_no"] = $ts.dut.port_list[$idx_npi]
    $ts.dut.call("mesa_npi_conf_set", conf)
end

#---------- Frame testing -----------------------------------------------------

def frame_tx(port, prio, id, len, npi = true)
    if (npi)
        f1 = cmd_tx_ifh_push({"dst_port": port, "cos": prio, "afi_id": id}) + "eth data pattern cnt #{len - 20 - 18}"
        $ts.pc.run("sudo ef name f1 #{f1} tx #{$ts.pc.p[$idx_npi]} name f1")
    else
        tx_info = $ts.dut.call("mesa_packet_tx_info_init")
        tx_info["dst_port_mask"] = (1 << port)
        tx_info["cos"] = prio
        tx_info["afi_id"] = id
        frame = []
        for i in 0..(len - 1)
            frame[i] = (i < 6 ? 0xff : i < 11 ? 0 : i == 11 ? 1 : 0xaa)
        end
        $ts.dut.call("mesa_packet_tx_frame", tx_info, frame, len);
    end
end

# Switched frame, analyzed as if received on the masquerade port (up-flow)
def frame_tx_up(masq_port, prio, id, len)
    tx_info = $ts.dut.call("mesa_packet_tx_info_init")
    tx_info["switch_frm"] = true
    tx_info["masquerade_port"] = masq_port
    tx_info["cos"] = prio
    tx_info["afi_id"] = id
    frame = []
    for i in 0..(len - 1)
        frame[i] = (i < 6 ? 0xff : i < 11 ? 0 : i == 11 ? 1 : 0xaa)
    end
    $ts.dut.call("mesa_packet_tx_frame", tx_info, frame, len);
end

def frame_rx(idx, usec)
    cnt = 10
    $ts.pc.run_with_stderr_as_info("sudo ef -c #{$ts.pc.p[idx]},1,adapter_unsynced,,#{cnt}")
    pkts = $ts.pc.get_pcap("#{$ts.pc.p[idx]}.pcap")
    if (pkts.size == cnt)
        t_i("Logged #{cnt} packets, expect #{usec} usec between each")
        t0 = 0
        cnt = 0
        pkts.each_with_index do |p, i|
            t = p[:us_rel]
            txt = "t: #{t}"
            if (i == 0)
                t_i(txt)
            else
                diff = (t - t0)
                txt += ", diff: #{diff}"
                error = false
                if (diff < 0.9*usec or diff > 1.1*usec)
                    cnt = (cnt + 1)
                    if (cnt > 1)
                        # Accept one dropped frame on test PC
                        error = true
                    end
                end
                if (error)
                    t_e(txt)
                else
                    t_i(txt)
                end
            end
            t0 = t
        end
    else
        t_e("Logged #{pkts.size} packets, expected #{cnt}");
    end
end

def check_cnt(port, prio)
    cnt = $ts.dut.call("mesa_port_counters_get", port)
    tx_cnt = cnt["rmon"]["tx_etherStatsPkts"]
    tx_prio = cnt["prio"][prio]["tx"]
    txt = "tx_cnt: #{tx_cnt}, tx_prio[#{prio}]: #{tx_prio}"
    if (tx_cnt == tx_prio)
        t_i(txt)
    else
        t_e(txt)
    end
end

test "frame-io-afi-v1" do
    if (cap_get("AFI_V1") == 0)
        break
    end

    idx = $idx_rx
    prio = 3
    len = 128
    rate = 10 # 10 fps
    usec = 100000
    port = $ts.dut.port_list[idx]
    
    # Clear counters
    $ts.dut.call("mesa_port_counters_clear", port)

    t_i("allocate afi injection")
    id = $ts.dut.call("mesa_afi_alloc", {"fps": rate})[1]

    # Send and hijack frame
    # Hijacking via NPI injection does not seem to work, so manual injection is used.
    t_i("send frame before hijacking")
    frame_tx(port, prio, id, len, false)
    $ts.dut.call("mesa_afi_hijack", id)

    # Check rate of received frames
    frame_rx(idx, usec)

    t_i("stop and free afi")
    $ts.dut.call("mesa_afi_free", id)

    # Check counters
    check_cnt(port, prio)
end

# AFI v2 tests: slow/fast injection, down-flow to the rx port or up-flow through VD1
test_table =
[
    {
        txt: "frame-io-afi-v2-slow",
        cfg: {fast: false, up: false, prio: 4, len: 256},
    },
    {
        txt: "frame-io-afi-v2-fast",
        cfg: {fast: true, up: false, prio: 5, len: 125}, # 1000 bits per frame
    },
    {
        txt: "frame-io-afi-v2-slow-up",
        cfg: {fast: false, up: true, prio: 4, len: 256},
    },
    {
        txt: "frame-io-afi-v2-fast-up",
        cfg: {fast: true, up: true, prio: 5, len: 125},
    },
]

def do_test(t)
    cfg = t[:cfg]
    fast = cfg[:fast]
    up = cfg[:up]
    prio = cfg[:prio]
    len = cfg[:len]

    # Masqueraded injection to the AFI is not supported on JR2 and LAN966x
    family = chip_id_to_family(cap_get("MISC_CHIP_FAMILY"), true)
    if (up && ["SERVALT", "JAGUAR2", "LAN966X"].include?(family))
        test_skip
        return
    end

    type = (fast ? "fast" : "slow")
    idx = $idx_rx
    port = $ts.dut.port_list[idx]
    masq_port = $ts.dut.port_list[$idx_npi]
    fph = 36000 # 10 fps
    bps = 1000*1000
    usec = (fast ? (bps / (len * 8)) : 100000)

    # Clear counters
    $ts.dut.call("mesa_port_counters_clear", port)

    if (up)
        # Up-flow: the AFI injects into VD1, the frames loop back to the analyzer
        # as if received on the masquerade port and are flooded to the rx port.
        t_i("allocate afi #{type} up-flow injection, masquerade port #{masq_port}")
    else
        t_i("allocate afi #{type} injection")
    end
    conf = {}
    conf["port_no"] = (up ? 0xffffffff : port) # MESA_PORT_NO_NONE selects VD1
    conf["prio"] = prio
    conf["frm_cnt"] = 1 if (fast)
    conf["masquerade_port_no"] = (up ? masq_port : 0)
    id = $ts.dut.call("mesa_afi_#{type}_inj_alloc", conf)

    # Send and hijack frame
    t_i("send frame before hijacking")
    if (up)
        frame_tx_up(masq_port, prio, id, len)
    else
        frame_tx(port, prio, id, len)
    end
    if (fast)
        conf = {}
        conf["frm_size"] = len
        $ts.dut.call("mesa_afi_fast_inj_frm_hijack", id, conf)
    else
        $ts.dut.call("mesa_afi_slow_inj_frm_hijack", id)
    end

    t_i("start afi")
    conf = {}
    if (fast)
        conf["bps"] = bps
        conf["seq_cnt"] = 0 # Forever
    else
        conf["fph"] = fph
        conf["jitter_mode"] = 0
        conf["first_frame_urgent"] = false
    end
    $ts.dut.call("mesa_afi_#{type}_inj_start", id, conf)

    # Check rate of received frames
    frame_rx(idx, usec)

    t_i("stop and free afi")
    $ts.dut.call("mesa_afi_#{type}_inj_stop", id)
    $ts.dut.call("mesa_afi_#{type}_inj_free", id)

    # Check counters
    if (up)
        # The egress priority is classified after the loop, so only the tx count is checked
        cnt = $ts.dut.call("mesa_port_counters_get", port)
        tx_cnt = cnt["rmon"]["tx_etherStatsPkts"]
        check_val_exp("tx_cnt[#{port}]", tx_cnt > 0, tx_cnt, "non-zero")
    else
        check_cnt(port, prio)
    end
end

# Run all or selected test
if (cap_get("AFI_V2") != 0)
    sel = table_lookup(test_table, :sel)
    test_table.each do |t|
        next if (t[:sel] != sel)
        test t[:txt] do
            do_test(t)
        end
    end
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd debug api afi")
end
