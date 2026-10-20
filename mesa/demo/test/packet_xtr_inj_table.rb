#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

$idx_tx    = 0     # PC/DUT port index used to send the trapped frames
$idx_redir = 1     # DUT front port that a CPU queue is redirected to
$frm_cnt   = 10    # Frames sent per traffic check

$qu_cnt    = 0     # Number of CPU Rx queues
$fam_name  = ""    # Readable chip family name
$has_frmc  = false # Architecture has QFWD:FRAME_COPY_CFG
$redir_cp  = 0     # Chip port of the redirect front port
$saved     = []    # Original FRAME_COPY_CFG values, for cleanup
$base      = []    # Per-queue destination as found at startup
$probe_ok  = false # Probe completed, later tests may run

test_table = [
    {
        txt: "tx-frame-port-redirect",
        qu: 7, redir: :port,
        act: [:tx, :rx_conf, :port_conf],
    },
    {
        txt: "tx-frame-afi-port-redirect",
        qu: 6, redir: :port,
        act: [:tx_afi, :rx_conf],
    },
    {
        txt: "tx-frame-repeated",
        qu: 5, redir: :port,
        act: [:tx, :tx, :tx, :port_conf],
    },
    {
        txt: "tx-frame-npi-redirect",
        qu: 4, redir: :npi,
        act: [:tx, :rx_conf, :npi_off],
    },
    {
        txt: "tx-frame-default-queue",
        qu: 3, redir: :none,
        act: [:tx, :rx_conf, :port_conf],
    },
]

#---------- Register access ----------------------------------------------------

def family_has_frmc(fam)
    ![chip_family_to_id("MESA_CHIP_FAMILY_CARACAL"), chip_family_to_id("MESA_CHIP_FAMILY_OCELOT"),
      chip_family_to_id("MESA_CHIP_FAMILY_LAN966X")].include?(fam)
end

def frmc_get
    val = []
    cmd = "mesa-cmd debug sym read 'QFWD:SYSTEM:FRAME_COPY_CFG[0-#{$qu_cnt - 1}]'"
    out = $ts.dut.run(cmd)[:out]
    out.split("\n").each do |line|
        if (line =~ /FRAME_COPY_CFG\[(\d+)\]\s+0x([0-9a-fA-F]+)/)
            val[$1.to_i] = $2.to_i(16)
        end
    end
    val
end

def frmc_write(qu, value)
    $ts.dut.run("mesa-cmd debug sym write 'QFWD:SYSTEM:FRAME_COPY_CFG[#{qu}]' 0x%08x" % value)
end

def frmc_port_get(value)
    (value >> 6) & 0x7f
end

def port_name(port)
    if (port == $redir_cp)
        "redir(#{port})"
    else
        "port#{port}"
    end
end

# Destinations expected while queue #qu is redirected to #dst_cp. Every other
# queue must still hold whatever the board booted with.
def frmc_expect(qu, dst_cp)
    e = $base.dup
    e[qu] = dst_cp if (dst_cp != nil)
    e
end

def frmc_check(txt, qu, dst_cp)
    return if (!$has_frmc)
    ports = frmc_get
    if (ports.compact.size != $qu_cnt)
        t_e("Could not read FRAME_COPY_CFG (got #{ports.compact.size}/#{$qu_cnt})")
        return
    end
    ports = ports.collect { |v| frmc_port_get(v) }
    expect = frmc_expect(qu, dst_cp)
    t_i("  #{txt}: " +
        ports.each_with_index.collect { |p, q| "qu#{q}=#{port_name(p)}" }.join(" "))
    ports.each_with_index do |p, q|
        if (p != expect[q])
            t_e("#{txt}: CPU queue #{q} points at #{port_name(p)}, " \
                "expected #{port_name(expect[q])}")
        end
    end
end

#---------- Traffic witness ----------------------------------------------------

# Trapped frames that reach a front port are counted on the DUT, so no capture on
# the test PC is needed. Only usable when the queue is redirected to a front port.
def egress_count(idx)
    port = $ts.dut.p[idx]
    $ts.dut.call("mesa_port_counters_clear", port)
    cmd = "sudo ef name f1 eth dmac 01:80:c2:00:00:00 data pattern cnt 46 "
    cmd += "tx #{$ts.pc.p[$idx_tx]} rep #{$frm_cnt} name f1"
    $ts.pc.run(cmd)
    $ts.dut.call("mesa_port_counters_get", port)["rmon"]["tx_etherStatsPkts"]
end

def traffic_check(txt, redir)
    return if (redir == :none)
    cnt = egress_count($idx_redir)
    msg = "#{txt}: #{cnt} of #{$frm_cnt} trapped frames egressed port " \
          "#{$ts.dut.p[$idx_redir]}"
    # Tolerate one frame lost on the test PC, but not silence.
    if (cnt >= $frm_cnt - 1)
        t_i("  #{msg}")
    else
        t_e("#{msg} - expected #{$frm_cnt}")
    end
end

#---------- Configuration ------------------------------------------------------

# Trap frames cpu_only to #qu and apply the redirect selected by #redir.
def redirect_set(qu, redir)
    conf = $ts.dut.call("mesa_packet_rx_conf_get")
    conf["reg"]["bpdu_cpu_only"] = true
    conf["map"]["bpdu_queue"] = qu
    q = conf["queue"][qu]["npi"]
    q["enable"] = (redir == :npi)
    q["port_enable"] = (redir == :port)
    q["port_no"] = $ts.dut.p[$idx_redir]
    $ts.dut.call("mesa_packet_rx_conf_set", conf)

    if (redir == :npi)
        c = $ts.dut.call("mesa_npi_conf_get")
        c["enable"] = true
        c["port_no"] = $ts.dut.p[$idx_redir]
        $ts.dut.call("mesa_npi_conf_set", c)
    end
    conf
end

def redirect_clear(qu, redir)
    if (redir == :npi)
        c = $ts.dut.call("mesa_npi_conf_get")
        c["enable"] = false
        $ts.dut.call("mesa_npi_conf_set", c)
    end
    conf = $ts.dut.call("mesa_packet_rx_conf_get")
    conf["reg"]["bpdu_cpu_only"] = false
    conf["map"]["bpdu_queue"] = 0
    q = conf["queue"][qu]["npi"]
    q["enable"] = false
    q["port_enable"] = false
    $ts.dut.call("mesa_packet_rx_conf_set", conf)
end

# Chip port the queue is expected to point at, or nil when the queue keeps the
# default CPU destination and the expected value is whatever was booted.
def redirect_chip_port(redir)
    (redir == :none) ? nil : $redir_cp
end

#---------- Actions ------------------------------------------------------------

def tx_frame_build
    frame = []
    for i in 0..63
        frame[i] = (i < 6 ? 0xff : i < 12 ? 0 : 0xaa)
    end
    frame
end

def act_tx
    port = $ts.dut.p[$idx_tx]
    tx_info = $ts.dut.call("mesa_packet_tx_info_init")
    tx_info["dst_port_mask"] = (1 << port)
    $ts.dut.call("mesa_packet_tx_frame", tx_info, tx_frame_build, 64)
end

def act_tx_afi
    if (cap_get("AFI_V1") == 0)
        t_i("  no AFI_V1 on this chip, injecting without an AFI id")
        return act_tx
    end
    port = $ts.dut.p[$idx_tx]
    id = $ts.dut.call("mesa_afi_alloc", {"fps": 10})[1]
    tx_info = $ts.dut.call("mesa_packet_tx_info_init")
    tx_info["dst_port_mask"] = (1 << port)
    tx_info["afi_id"] = id
    $ts.dut.call("mesa_packet_tx_frame", tx_info, tx_frame_build, 64)
    $ts.dut.call("mesa_afi_hijack", id)
    $ts.dut.call("mesa_afi_free", id)
end

def act_rx_conf
    conf = $ts.dut.call("mesa_packet_rx_conf_get")
    $ts.dut.call("mesa_packet_rx_conf_set", conf)
end

def act_port_conf
    port = $ts.dut.p[$idx_tx]
    conf = $ts.dut.call("mesa_packet_rx_port_conf_get", port)
    $ts.dut.call("mesa_packet_rx_port_conf_set", port, conf)
end

def act_npi_off
    c = $ts.dut.call("mesa_npi_conf_get")
    c["enable"] = false
    $ts.dut.call("mesa_npi_conf_set", c)
    c["enable"] = true
    c["port_no"] = $ts.dut.p[$idx_redir]
    $ts.dut.call("mesa_npi_conf_set", c)
end

def act_run(act)
    case act
    when :tx        then act_tx
    when :tx_afi    then act_tx_afi
    when :rx_conf   then act_rx_conf
    when :port_conf then act_port_conf
    when :npi_off   then act_npi_off
    else t_e("unknown action #{act}")
    end
end

#---------- Test runner --------------------------------------------------------

def xtr_inj_test(t)
    qu = fld_get(t, :qu, 7)
    redir = fld_get(t, :redir, :port)
    dst_cp = redirect_chip_port(redir)

    redirect_set(qu, redir)
    t_i("CPU queue #{qu}, redirect #{redir}")
    frmc_check("after redirect", qu, dst_cp)
    traffic_check("after redirect", redir)

    fld_get(t, :act, []).each do |act|
        t_i("action #{act}")
        act_run(act)
        frmc_check("after #{act}", qu, dst_cp)
        traffic_check("after #{act}", redir)
    end

    redirect_clear(qu, redir)
end

# Report the destinations without asserting them.
#---------- Tests --------------------------------------------------------------

test "probe" do
    $qu_cnt = cap_get("PACKET_RX_QUEUE_CNT")
    $fam_name = chip_id_to_family(cap_get("MISC_CHIP_FAMILY"))
    $has_frmc = family_has_frmc(cap_get("MISC_CHIP_FAMILY"))
    $redir_cp = $ts.port_map[$ts.dut.p[$idx_redir]]["chip_port"]

    t_i("Family #{$fam_name}, #{$qu_cnt} CPU Rx queues")
    t_i("Redirect port #{$ts.dut.p[$idx_redir]} (chip port #{$redir_cp})")
    t_i($has_frmc ? "QFWD:FRAME_COPY_CFG present, register checks enabled"
                  : "No QFWD:FRAME_COPY_CFG on #{$fam_name}, traffic checks only")

    if ($has_frmc)
        $saved = frmc_get
        if ($saved.compact.size != $qu_cnt)
            t_e("Could not read FRAME_COPY_CFG on #{$fam_name}")
            break
        end
        $base = $saved.collect { |v| frmc_port_get(v) }
        t_i("FRAME_COPY_CFG as found: " +
            $base.each_with_index.collect { |p, q| "qu#{q}=#{port_name(p)}" }.join(" "))
        if ($base.include?($redir_cp))
            t_e("A CPU queue already points at the redirect port. Restart mesa-demo.")
            break
        end
    end

    $probe_ok = true
end

sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        break if (!$probe_ok)
        xtr_inj_test(t)
    end
end

test "cleanup" do
    if ($has_frmc && $saved.compact.size == $qu_cnt)
        $saved.each_with_index { |v, q| frmc_write(q, v) }
        t_i("FRAME_COPY_CFG restored: " +
            frmc_get.collect { |v| port_name(frmc_port_get(v)) }.join(" "))
    end
    t_i("Manual mode stays enabled in the API, restart mesa-demo before the next run.")
end

test_summary
