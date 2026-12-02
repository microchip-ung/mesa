#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

PTP_REQUEST_MESSAGE = 1
PTP_RESPOND_MESSAGE = 9
IGNORE = 0xFFFFFFFF

def nano_corr_lowest_measure(ip: "", port0:, port1:)
    nano_corr_lowest = 0xFFFFFFFFFFFFFFFF
    nano_corr_highest = 0
    range = 0

    t_i("nano_corr_lowest_measure")

    # Create the SYNC frame
    p = ts_ptp_offsets(ip)
    off = p[:off]
    frametx = frame_create("01:80:C2:00:00:30", "00:00:00:00:05:07", (ip != "") ? "#{ip} udp" : "") + sync_pdu_create(0)

    for i in 0..5
        # Transmit SYNC frame into port0
        frame_cfg = { frame: frametx, port: port0, frame0: false, capture_size: p[:size], port0: port0, port1: port1, npi_port: nil }
        frame_tx(frame_cfg)
        data = ts_capture_bytes(port1)
        next if data.nil?

        # Calculate the lowest correction value based on frame timestamp
        nano_correction = ts_cf_ns(data, off)
        if (nano_correction < nano_corr_lowest)
            nano_corr_lowest = nano_correction
        end
        if (nano_correction > nano_corr_highest)
            nano_corr_highest = nano_correction
        end
    end
    range = nano_corr_highest-nano_corr_lowest

    t_i("nano_corr_lowest = #{nano_corr_lowest}")
    t_i("nano_corr_highest = #{nano_corr_highest}")
    t_i("range = #{range}")

    return nano_corr_lowest, range
end

def tc_to_tod_nano(tc, tod)
    tod_nano_ret = 0

    if (ts_family?("JAGUAR2"))
        tc = tc >> 16
        t_i("tc_to_tod_nano: tc = #{tc}")
    
        tod_tc = (tod[1] >> 16)
        if (tod_tc > tc)
            t_i("tc has wrapped. tc #{tc}  tod_tc #{tod_tc}  diff #{tod_tc - tc}")
            tc += 0xFFFFFFFF    # Add 0xFFFFFFFF to tc
        end
        diff_tc = tc - tod_tc
        diff_ns = diff_tc % 1000000000
        tod_ns = tod[0]["nanoseconds"] + diff_ns
        tod_nano_ret = tod_ns % 1000000000
        t_i("diff_tc #{diff_tc}  diff_ns #{diff_ns}  tod_ns #{tod_ns}  tod_nano_ret #{tod_nano_ret}")
    end

    return tod_nano_ret << 16
end

def frame_tx(cfg)
    frame = cfg[:frame]
    port = cfg[:port]
    frame0 = fld_get(cfg, :frame0, nil)
    frame1 = fld_get(cfg, :frame1, nil)
    framenpi = fld_get(cfg, :framenpi, nil)
    capture_size = fld_get(cfg, :capture_size, 0)
    port0 = cfg[:port0]
    port1 = cfg[:port1]
    npi_port = cfg[:npi_port]

    if (capture_size != 0)
        cap = $ts.links.collect{|x| "-c #{x[:pc]},#{capture_size},adapter_unsynced,,20"}.join(" ")
        cmd = "ef #{cap} name ftx #{frame}"
    else
        cmd = "ef name ftx #{frame}"
    end

    {frx0: frame0, frx1: frame1, frxn: framenpi}
    .each do |name, f|
        cmd += "name #{name} #{f}" if f.is_a?(String)
    end

    cmd += "tx #{$ts.pc.p[port]} name ftx "

    [[frame0, port0, "frx0"],
    [frame1, port1, "frx1"],
    [framenpi, npi_port, "frxn"]]
    .each do |f, p, name|
        next if (f.nil? || p.nil?)  # skip check entirely
        
        port_value = $ts.pc.p[p]

        if (f == false)             # expect no frame
            cmd += "rx #{port_value} "
        else                        # expect specific frame
            cmd += "rx #{port_value} name #{name} "
        end
    end

    $ts.pc.try_with_stderr_as_info cmd
end

def rx_ifh_extract(frame)
    data = frame[:data].each_byte.map{|c| c.to_i}

    ifh = data[16..16+36]
    for i in 37..39
        ifh << 0
    end

    return ifh
end

# tx_ifh_create: Be careful when adding here as it can affect time-sensitive tests like ts_sequence_id.rb, Calls that take long time should be avoided.
def tx_ifh_create(port=0, ptp_act="MESA_PACKET_PTP_ACTION_ORIGIN_TIMESTAMP_SEQ", ptp_ts=0xFEFEFEFE0000, domain=0, seq_idx=0, proto="")
    t_i("tx_ifh_create.  port = #{port}  ptp_act = #{ptp_act}  ptp_ts #{ptp_ts}  domain #{domain}  seq_idx #{seq_idx} proto #{proto}")

    tx_info = {
        "dst_port" => port,
        "switch_frm" => false,
        "masquerade_port" => 0xFFFFFFFF,
        "pdu_offset" => 14,
        "sequence_idx" => seq_idx,
        "ptp_action" => ptp_act,
        "ptp_domain" => domain,
        "ptp_timestamp" => ptp_ts,
        "inj_encap" => {
            "type" => case proto
                when "ipv4" then "MESA_PACKET_ENCAP_TYPE_IP4"
                when "ipv6" then "MESA_PACKET_ENCAP_TYPE_IP6"
                else "MESA_PACKET_ENCAP_TYPE_NONE"
            end,
            "tag_count" => 0
        }
    }
        
    return cmd_tx_ifh_push(tx_info)
end

def rx_ifh_create(port=IGNORE)
    cmd = cmd_rx_ifh_push({ port: port })
    return cmd
end

def frame_create(dmac, smac, proto="")
    frame = ""

    t_i("frame_create.  dmac = #{dmac}  smac = #{smac}  proto #{proto}")

    if (proto == "")
        frame = "eth dmac #{dmac} smac #{smac} et 0x88F7 "
    else
        frame = "eth dmac #{dmac} smac #{smac} #{proto} "
    end

    return frame
end

def sync_pdu_create(header_rsv=0, hdr_sequenceId=0)
    sync_pdu = ""

    t_i("sync_pdu_create header_rsv #{header_rsv}")

    sync_pdu = "ptp-sync hdr-reserved2 #{header_rsv} hdr-sequenceId #{hdr_sequenceId} data repeat 2 0x00 "

    return sync_pdu
end

def sync_pdu_rx_create(header_rsv=IGNORE, secondsField=IGNORE, sequenceId=IGNORE, cf_org=IGNORE, all=false)
    sync_pdu = ""

    t_i("sync_pdu_rx_create  header_rsv #{header_rsv} secondsField #{secondsField}")

    sync_pdu = "ptp-sync ign "

    if (all)
        sync_pdu = "ptp-sync ign "
        sync_pdu += "hdr-transportSpecific 0 "
        sync_pdu += "hdr-messageType 0 "
        sync_pdu += "hdr-minorVersionPTP 0 "
        sync_pdu += "hdr-versionPTP 0 "
        sync_pdu += "hdr-messageLength 46 "
        sync_pdu += "hdr-domainNumber 0 "
        sync_pdu += "hdr-reserved1 0 "
        sync_pdu += "hdr-flagField 0 "
        sync_pdu += "hdr-reserved2 0 "
        sync_pdu += "hdr-clockId 0 "
        sync_pdu += "hdr-portNumber 0 "
        sync_pdu += "hdr-controlField 0 "
        sync_pdu += "hdr-logMessageInterval 0 "
    end

    if (header_rsv != IGNORE)
        sync_pdu += "hdr-reserved2 #{header_rsv} "
    end
    if (sequenceId != IGNORE)
        sync_pdu += "hdr-sequenceId #{sequenceId} "
    end
    if (secondsField != IGNORE)
        sync_pdu += "ots-secondsField #{secondsField} "
    end
    if (cf_org != IGNORE)
        sync_pdu += "hdr-correctionField 0 ots-secondsField 0 ots-nanosecondsField 0 "
    end
    sync_pdu += "data repeat 2 0x00 "

    return sync_pdu
end

def request_pdu_create(requestClockId, requestPortNumber)
    request_pdu = ""

    t_i("request_pdu_create requestClockId #{requestClockId} requestPortNumber #{requestPortNumber}")

    request_pdu = "ptp-request hdr-clockId #{requestClockId} hdr-portNumber #{requestPortNumber} data repeat 2 0x00 "

    return request_pdu
end

def response_pdu_rx_create(controlField=IGNORE, secondsField=IGNORE, reqClockId=IGNORE, srcClockId=IGNORE, reqPortNumber=IGNORE, srcPortNumber=IGNORE, flagField=IGNORE)
    response_pdu = ""

    t_i("response_pdu_rx_create requestClockId #{controlField} #{controlField} secondsField #{secondsField} reqClockId #{reqClockId} srcClockId #{srcClockId} reqPortNumber #{reqPortNumber} srcPortNumber #{srcPortNumber} flagField #{flagField}")

    response_pdu = "ptp-response ign hdr-messageType #{PTP_RESPOND_MESSAGE} "
    if (flagField != IGNORE)
        response_pdu += "hdr-flagField #{flagField} "
    end
    if (srcClockId != IGNORE)
        response_pdu += "hdr-clockId #{srcClockId} "
    end
    if (srcPortNumber != IGNORE)
        response_pdu += "hdr-portNumber #{srcPortNumber} "
    end
    if (controlField != IGNORE)
        response_pdu += "hdr-controlField #{controlField} "
    end
    if (secondsField != IGNORE)
        response_pdu += "rts-secondsField #{secondsField} "
    end
    if (reqClockId != IGNORE)
        response_pdu += "rpi-clockId #{reqClockId} "
    end
    if (reqPortNumber != IGNORE)
        response_pdu += "rpi-portNumber #{reqPortNumber} "
    end

    if (ts_family?("JAGUAR2", "SPARX5"))
        response_pdu += "data repeat 2 0 "
    end

    return response_pdu
end

def cap_check_ts(cfg = {})
    cap_array = fld_get(cfg, :cap_array, [])
    ext_clk_loop = fld_get(cfg, :ext_clk_loop, false)
    ext_rs422_clk_loop = fld_get(cfg, :ext_rs422_clk_loop, false)
    skip_on_fpga = fld_get(cfg, :skip_on_fpga, false)
    skipped_families = fld_get(cfg, :skipped_families, [
        "MESA_CHIP_FAMILY_CARACAL", "MESA_CHIP_FAMILY_SERVAL", "MESA_CHIP_FAMILY_SERVALT", "MESA_CHIP_FAMILY_OCELOT"])

    check_capabilities() do
        tslib_assert_supported_chip(cap_get("MISC_CHIP_FAMILY"), skipped_families)
        cap_check_exit("TS")

        assert($ts.ts_external_clock_looped == true, "External clock must be looped") if ext_clk_loop
        assert(($ts.ts_rs422 == true), "External RS422 clock must be looped") if ext_rs422_clk_loop
        assert(cap_get("MISC_FPGA") == 0, "FPGA is not supported") if skip_on_fpga
    end
    
    cap_array.each do |cap|
        t_i("Checking capability for #{cap}")
        cap_check_exit(cap)
    end
end

# Generic function to check supported chip families in the timestamping tests
def tslib_assert_supported_chip(chip_family_id, unsupported_array)
    chip_family = chip_id_to_family(chip_family_id)

    if unsupported_array.include?(chip_family)
        assert(false, "#{chip_family} is not supported in this test")
    end
end

################################################
# Device dependencies
################################################

# True if the DUT chip family is one of the given short names, e.g. ts_family?("LAN966X", "SPARX5")
def ts_family?(*names)
    return names.any? { |name| cap_get("MISC_CHIP_FAMILY") == chip_family_to_id("MESA_CHIP_FAMILY_#{name}") }
end

def ts_core_clock
    return $ts_core_clock ||= $ts.dut.call("mesa_misc_get")["core_clock_freq"]
end

# Value of the first family in 'families' that the DUT belongs to, or nil
def ts_family_value(families)
    families.each { |name, value| return value if ts_family?(name) }
    return nil
end

# Pick the per-device value from {pcb:, clock:, family:, default:}; the first entry that matches wins, in that order. Entries may nest.
def ts_window_lookup(tbl)
    return tbl unless tbl.is_a?(Hash)

    pcb    = tbl.fetch(:pcb, {})[$ts.dut.pcb]
    clock  = (cap_get("INIT_CORE_CLOCK") != 0) ? tbl.fetch(:clock, {})[ts_core_clock] : nil
    family = ts_family_value(tbl.fetch(:family, {}))

    [pcb, clock, family, tbl[:default]].each do |entry|
        val = ts_window_lookup(entry)
        return val unless val.nil?
    end
    return nil
end

# Report an error if 'val' is outside the Range 'win'.
def ts_window_check(val, win, msg)
    return true if win.cover?(val)
    t_e("#{msg}  value #{val}  expected #{win}")
    return false
end

# Loop delay in ns with egress and ingress latency 0 over a 1 meter DAC loop; copper and optical ports widen it
def ts_loop_delay_win(copper: false, optical: false)
    return {
        default: ((copper ? -11 : -2.1)..(optical ? 25 : 18)),
        family: { "LAN966X" => { default: (-11..11), pcb: { "8281-SVB" => (-11..520), "8290" => (-11..90), "8309" => (-11..15) } } },
    }
end

# Tolerance in ns of the loop delay change when an egress or ingress latency is configured
TS_LATENCY_DIFF_TOL = { default: 9, pcb: { "8281-SVB" => 20, "8290" => 20 } }

# RX TC minus TX TC in ns over the loop with a 200 ns delay_comp; the same loop delay as ts_loop_delay_win(), offset by -200 ns
TS_RX_TC_DIFF_WIN = { default: (-202..-182), family: { "LAN966X" => { pcb: { "8281-SVB" => (280..320), "8290" => (-200..-125) } } } }

# Frame timestamp minus TX FIFO timestamp in ns in internal mode. LAN969X is longer as its FPGA forwards slower.
# The 144 MHz core clock limit is based on 50 runs of the ingress and egress node tests.
TS_INTERNAL_DIFF_WIN = { default: (0..4000), clock: { "MESA_CORE_CLOCK_144MHZ" => (0..7000) }, family: { "LAN969X" => (0..7650) } }

# Lowest one-step SYNC correction field in ns through the switch, raw Ethernet. Board 135 has a copper PHY, board 8290 external PHYs.
TS_ONE_STEP_CF_WIN = {
    default: (0...2000),
    pcb: { 135 => (1830..3000), "8281-SVB" => (0..7010), "6849-Sunrise" => (0..7010), "8290" => (0..3300) },
    clock: { "MESA_CORE_CLOCK_250MHZ" => (0...3000), "MESA_CORE_CLOCK_328MHZ" => (0...4000), "MESA_CORE_CLOCK_144MHZ" => (0...6000) },
    family: { "JAGUAR2" => (0...3000), "LAN966X" => (0...3000) },
}

# Max lowest one-step SYNC correction field in ns through the switch over UDP, plus the extra delay per IP version on PHY ports
TS_ONE_STEP_UDP_CF_MAX = { default: 3160, clock: { "MESA_CORE_CLOCK_144MHZ" => 5600 }, family: { "LAN966X" => 3400 } }
TS_ONE_STEP_UDP_CF_PHY_OFFSET = { "ipv4" => 740, "ipv6" => 940 }

# Tolerance [high, low] in ns of a TOD offset seen on the 1PPS input pin
TS_1PPS_DIFF_TOL = {
    default: [2, 2],
    pcb: { "6849-Sunrise" => [8, 5], "8291-EndNode" => [2, 3], 134 => [2, 3], "8290" => [2, 3], 111 => [16, 25], "6813-Adaro" => [10, 10], "8398" => [2, 2] },
}

# Max TOD nanoseconds saved on the RS422 1PPS input
TS_RS422_SAVED_NANO_MAX = { family: { "JAGUAR2" => 50, "SPARX5" => 85, "LAN969X" => 95 } }

# External 1PPS loop pins {in:, out:} per board
TS_EXT_IO_PINS = {
    "6813-Adaro"   => { in: 0, out: 1 },
    111            => { in: 2, out: 0 },
    "8291-EndNode" => { in: 4, out: 1 },
    "8290"         => { in: 0, out: 3 },
    "8398"         => { in: 5, out: 4 },
    "HB-SVB1-25047" => { in: 0, out: 1 },
}

def ts_ext_io_pins
    pins = TS_EXT_IO_PINS.fetch($ts.dut.pcb, { in: 2, out: 1 })
    t_i("external_io_in #{pins[:in]}  external_io_out #{pins[:out]}")
    return pins
end

# RS422 1PPS loop pins and the GPIOs driving the RS422 buffer output enables
def ts_rs422_cfg
    cfg = ($ts.dut.pcb == "8398") ? { in_pin: 5, out_pin: 4 } : { in_pin: 2, out_pin: 3 }
    cfg.merge!(mstoen_gpio: 55, slvoen_gpio: 54) if ts_family?("JAGUAR2")
    cfg.merge!(mstoen_gpio: 49, slvoen_gpio: 48) if ts_family?("SPARX5")
    return cfg
end

# Enable the RS422 buffer outputs
def ts_rs422_buffer_enable(cfg)
    if (ts_family?("JAGUAR2", "SPARX5"))
        $ts.dut.call("mesa_gpio_mode_set", 0, cfg[:mstoen_gpio], "MESA_GPIO_OUT")
        $ts.dut.call("mesa_gpio_mode_set", 0, cfg[:slvoen_gpio], "MESA_GPIO_OUT")
        $ts.dut.call("mesa_gpio_write", 0, cfg[:mstoen_gpio], true)
        $ts.dut.call("mesa_gpio_write", 0, cfg[:slvoen_gpio], false)
    end
    if (ts_family?("LAN969X"))
        conf = $ts.dut.call("mesa_sgpio_conf_get", 0, 0)
        conf["port_conf"][1]["mode"][2] = "MESA_SGPIO_MODE_OFF"
        conf["port_conf"][1]["mode"][3] = "MESA_SGPIO_MODE_OFF"
        $ts.dut.call("mesa_sgpio_conf_set", 0, 0, conf)
    end
end

# Maximum frequency adjustment and the expected 1PPS nanosecond drift with it {adj_max:, diff_high:, diff_low:, diff_no_adj:}
def ts_adjtimer_limits
    lim = { diff_no_adj: 2 }
    if (cap_get("INIT_CORE_CLOCK") != 0)
        adj_max, diff_high, diff_low = {
            "MESA_CORE_CLOCK_625MHZ" => [11874999, 1190000, 1185000],
            "MESA_CORE_CLOCK_500MHZ" => [9499999, 951500, 948000],
            "MESA_CORE_CLOCK_328MHZ" => [6231998, 624184, 621888],
            "MESA_CORE_CLOCK_250MHZ" => [4749999, 476000, 474000],
            "MESA_CORE_CLOCK_144MHZ" => [2749999, 276000, 274000],
        }[ts_core_clock]
    else
        adj_max, diff_high, diff_low = 11874999, 1190000, 1185000
    end
    lim.merge!(adj_max: adj_max, diff_high: diff_high, diff_low: diff_low)
    case $ts.dut.pcb
        when "6813-Adaro"
            lim.merge!(diff_no_adj: 8, adj_max: 1200000, diff_high: 120114, diff_low: 119885)
        when "8290", "8291"
            lim.merge!(diff_no_adj: 8, adj_max: 2400000, diff_high: 240114, diff_low: 239885)
        when "6849-Sunrise"
            lim.merge!(diff_no_adj: 12, adj_max: 1300000, diff_high: 130100, diff_low: 129900)
    end
    t_i("diff_high #{lim[:diff_high]}  diff_low #{lim[:diff_low]}  adj_max #{lim[:adj_max]}")
    return lim
end

# Source port number the auto delay response inserts for 'port'
def ts_autoresp_src_port_number(port)
    return (ts_family?("JAGUAR2") ? 0xFFC0 : 0xFF80) + port + 1
end

# Two sequence counter indexes to test, within the number of counters the chip has
def ts_seq_cntrs
    return ts_family?("LAN966X") ? [3, 6] : [0x55, 0x77]
end

# Read the PCH configuration {port_id:, tx_mode:, rx_mode:, err_mode:} of 'port' from the device registers
def ts_pch_read(port)
    chip_port = $ts.port_map[port]["chip_port"]
    t_i("port #{port} chip_port #{chip_port}")
    reg = -> (cmd, idx, base = 10) { $ts.dut.run(cmd)[:out].split(" ")[idx].to_i(base) }
    fld = -> (regval, mask, shift) { (regval & mask) >> shift }
    ret = {}

    if (ts_family?("LAN966X"))
        regval = reg.call("symreg_lan966x SYS:PTPPORT[#{chip_port}]:PCH_CFG", 2, 16)
        ret = { port_id: fld.call(regval, 0x780, 7), tx_mode: fld.call(regval, 0x60, 5), rx_mode: fld.call(regval, 0x1C, 2), err_mode: fld.call(regval, 0x03, 0) }
    end

    if (ts_family?("LAN969X", "LAN932X", "SPARX5"))
        regval = reg.call("mesa-cmd deb sym read DEV2G5[#{chip_port}]:PTP_CFG_STATUS:PTP_CFG", 13)
        ret = { port_id: fld.call(regval, 0xF00, 8), tx_mode: fld.call(regval, 0x18, 3), rx_mode: fld.call(regval, 0x07, 0), err_mode: fld.call(regval, 0x6000, 13) }
        ret[:err_mode] = 3 if ts_family?("SPARX5")
    end

    return ret
end

################################################
# DUT configuration
################################################

# Remove VLAN 1 members to avoid looping, optionally flush the MAC table and stop port polling
def ts_conf_base(flush: false, polling_off: false)
    $ts.dut.call("mesa_vlan_port_members_set", 1, "")
    $ts.dut.call("mesa_mac_table_flush") if flush
    $ts.dut.run("mesa-cmd Debug Port Polling disable") if polling_off
end

def ts_polling_enable
    $ts.dut.run("mesa-cmd Debug Port Polling enable")
end

# Send CPU queue 'cpu_queue' to the NPI port 'npi_port' and return the confs to restore
def ts_npi_setup(npi_port, cpu_queue, learn_disable: false)
    # Read the conf again instead of a dup, which would share the nested queue confs with the restore copy
    restore = { rx_conf: $ts.dut.call("mesa_packet_rx_conf_get") }
    conf = $ts.dut.call("mesa_packet_rx_conf_get")
    conf["queue"][cpu_queue]["npi"]["enable"] = true
    $ts.dut.call("mesa_packet_rx_conf_set", conf)

    restore[:npi_conf] = $ts.dut.call("mesa_npi_conf_get")
    conf = restore[:npi_conf].dup
    conf["enable"] = true
    conf["port_no"] = $ts.dut.port_list[npi_port]
    $ts.dut.call("mesa_npi_conf_set", conf)

    if (learn_disable)
        conf = $ts.dut.call("mesa_learn_port_mode_get", $ts.dut.port_list[npi_port])
        conf["automatic"] = false
        $ts.dut.call("mesa_learn_port_mode_set", $ts.dut.port_list[npi_port], conf)
    end
    return restore
end

def ts_npi_restore(restore)
    $ts.dut.call("mesa_packet_rx_conf_set", restore[:rx_conf])
    $ts.dut.call("mesa_npi_conf_set", restore[:npi_conf])
end

TS_CPU_COPY_MAC = [0x00, 0x02, 0x03, 0x04, 0x05, 0x06]

# Static MAC entry that copies frames to TS_CPU_COPY_MAC to 'cpu_queue' only, without forwarding them
def ts_mac_cpu_copy_add(cpu_queue)
    entry = {
        vid_mac: { vid: 1, mac: { addr: TS_CPU_COPY_MAC } },
        destination: "",
        copy_to_cpu: true,
        copy_to_cpu_smac: false,
        locked: true,
        index_table: false,
        aged: false,
        cpu_queue: cpu_queue,
    }
    $ts.dut.call("mesa_mac_table_add", entry)
end

def ts_mac_cpu_copy_del
    $ts.dut.call("mesa_mac_table_del", { vid: 1, mac: { addr: TS_CPU_COPY_MAC } })
end

# Make API ports 'ports' VLAN unaware members of 'vlan'
def ts_vlan_unaware_setup(ports, vlan)
    ports.each do |port|
        conf = $ts.dut.call("mesa_vlan_port_conf_get", port)
        conf["port_type"] = "MESA_VLAN_PORT_TYPE_UNAWARE"
        conf["pvid"] = vlan
        conf["untagged_vid"] = vlan
        conf["frame_type"] = "MESA_VLAN_FRAME_ALL"
        $ts.dut.call("mesa_vlan_port_conf_set", port, conf)
    end
    $ts.dut.call("mesa_vlan_port_members_set", vlan, ports.join(","))
end

# Update the given fields of the TS operation mode of 'port'
def ts_operation_mode_update(port, **fields)
    conf = $ts.dut.call("mesa_ts_operation_mode_get", port)
    fields.each { |k, v| conf[k.to_s] = v }
    $ts.dut.call("mesa_ts_operation_mode_set", port, conf)
end

# Update the given fields of io pin 'io' conf ('conf' is fetched when nil) and apply it, returns the conf
def ts_ext_io_mode_set(io, conf = nil, **fields)
    conf ||= $ts.dut.call("mesa_ts_external_io_mode_get", io)
    fields.each { |k, v| conf[k.to_s] = v }
    $ts.dut.call("mesa_ts_external_io_mode_set", io, conf)
    return conf
end

# Update the given fields of the external clock conf ('conf' is fetched when nil) and apply it, returns the conf
def ts_ext_clock_mode_set(conf = nil, **fields)
    conf ||= $ts.dut.call("mesa_ts_external_clock_mode_get")
    fields.each { |k, v| conf[k.to_s] = v }
    $ts.dut.call("mesa_ts_external_clock_mode_set", conf)
    return conf
end

# Add IS2 rule 'id' with 'ptp_action' on API port 'port', or re-add 'conf' with the new action, returns the conf
def ts_acl_ptp_action_set(ptp_action, port: nil, conf: nil, type: "MESA_ACE_TYPE_ETYPE", id: 1)
    t_i("Create IS2 to #{ptp_action} frame")
    if (conf.nil?)
        conf = $ts.dut.call("mesa_ace_init", type)
        conf["id"] = id
        conf["port_list"] = "#{port}"
    end
    conf["action"]["ptp_action"] = ptp_action
    $ts.dut.call("mesa_ace_add", 0, conf)
    return conf
end

# Make the API pick up the default ingress/egress latency, which can differ after link up
def ts_status_change(*ports)
    ports.each { |port| $ts.dut.call("mesa_ts_status_change", port) }
end

# All looped 1G and 10G front port pairs, which must be up
def ts_loop_ports
    ports = []
    check_capabilities do
        [$ts.dut.looped_port_list, $ts.dut.looped_port_list_10g].each do |list|
            next if (list.nil? || list.length.odd?)
            ports += list
        end
        t_i("*********loop_ports #{ports}  #{ports.length}*********")
    end
    loop_ports_up_check(ports)
    return ports
end

# First loop pair in 'loop_ports' that is SFP only, or [nil, nil]
def ts_sfp_loop_pair(loop_ports)
    loop_ports.each_slice(2) do |port0, port1|
        next if (port1.nil? || (port0 >= cap_get("PORT_CNT")) || (port1 >= cap_get("PORT_CNT")))
        next unless $ts.dut.run("mesa-cmd deb port cap #{port0+1}")[:out].include?("SFP_ONLY")
        t_i("Prefer SFP port  port0 #{port0} port1 #{port1}")
        return [port0, port1]
    end
    return [nil, nil]
end

# Run the :sel entry of 'test_table', or all entries, :rep times each
def ts_test_table_run(test_table)
    sel = table_lookup(test_table, :sel)
    test_table.each do |t|
        next if (t[:sel] != sel)
        txt = t[:txt].respond_to?(:call) ? t[:txt].call(t) : t[:txt]
        rep = fld_get(t, :rep, 1)
        rep.times do |i|
            test((rep == 1) ? txt : "#{txt} (#{i + 1}/#{rep})") do
                fun = fld_get(t, :fun, nil)
                fun.call(t) if (fun != nil)
            end
        end
    end
end

################################################
# Time of day. A nil 'domain' uses the default-domain API.
################################################

def ts_tod_get(domain = nil)
    return domain.nil? ? $ts.dut.call("mesa_ts_timeofday_get") : $ts.dut.call("mesa_ts_domain_timeofday_get", domain)
end

# Update the given fields of timestamp 'ts' ('ts' is fetched when nil) and set it as TOD, returns 'ts'
def ts_tod_set(domain, ts = nil, **fields)
    ts ||= ts_tod_get(domain)[0]
    fields.each { |k, v| ts[k.to_s] = v }
    domain.nil? ? $ts.dut.call("mesa_ts_timeofday_set", ts) : $ts.dut.call("mesa_ts_domain_timeofday_set", domain, ts)
    return ts
end

def ts_tod_set_delta(domain, ts, negative)
    domain.nil? ? $ts.dut.call("mesa_ts_timeofday_set_delta", ts, negative) : $ts.dut.call("mesa_ts_domain_timeofday_set_delta", domain, ts, negative)
end

# The API always subtracts 'offset', so a negative offset moves TOD forward
def ts_tod_offset_set(domain, offset)
    domain.nil? ? $ts.dut.call("mesa_ts_timeofday_offset_set", offset) : $ts.dut.call("mesa_ts_domain_timeofday_offset_set", domain, offset)
end

def ts_tod_prev_pps(domain = nil)
    return domain.nil? ? $ts.dut.call("mesa_ts_timeofday_prev_pps_get") : $ts.dut.call("mesa_ts_domain_timeofday_prev_pps_get", domain)
end

def ts_tod_next_pps(domain = nil)
    return domain.nil? ? $ts.dut.call("mesa_ts_timeofday_next_pps_get") : $ts.dut.call("mesa_ts_domain_timeofday_next_pps_get", domain)
end

def ts_adjtimer_get(domain = nil)
    return domain.nil? ? $ts.dut.call("mesa_ts_adjtimer_get") : $ts.dut.call("mesa_ts_domain_adjtimer_get", domain)
end

def ts_adjtimer_set(domain, adj)
    domain.nil? ? $ts.dut.call("mesa_ts_adjtimer_set", adj) : $ts.dut.call("mesa_ts_domain_adjtimer_set", domain, adj)
end

# TOD saved on 1PPS input pin 'io'
def ts_saved_tod_get(io)
    return $ts.dut.call("mesa_ts_saved_timeofday_get", io)[0]
end

# Timestamp 'ts' in seconds as a float
def ts_tod_f(ts)
    return ts["seconds"].to_f + (ts["nanoseconds"].to_f / 1_000_000_000.0)
end

################################################
# Timestamps and correction field
################################################

# Capture size and PTP header offset of a PTP frame, raw Ethernet or UDP over 'ip' ("ipv4"/"ipv6")
def ts_ptp_offsets(ip = "")
    return { size: 40, off: 14 } if (ip == "")
    size = 44+28+17
    off = 14+28
    if (ip == "ipv6")
        size += 20
        off += 20
    end
    return { size: size, off: off }
end

# Bytes of frame 'idx' captured on the PC side of 'port', or nil
def ts_capture_bytes(port, idx = 0)
    pkts = $ts.pc.get_pcap("#{$ts.links[port][:pc]}.pcap")
    if (pkts.nil? || pkts[idx].nil?)
        t_e("get_pcap did not return any received frame on #{$ts.links[port][:pc]}")
        return nil
    end
    return pkts[idx][:data].each_byte.map { |c| c.to_i }
end

# Unsigned big-endian field of 'len' bytes at 'off'
def ts_ptp_field(data, off, len)
    return data[off, len].inject(0) { |val, byte| (val << 8) | byte }
end

# Signed correction field in nanoseconds of the PTP header at 'off'
def ts_cf_ns(data, off)
    return data[off+8, 8].pack("C*").unpack1("q>") >> 16
end

# Origin timestamp {sec:, nsec:, f:} of the PTP message at 'off'
def ts_origin_ts(data, off)
    sec = ts_ptp_field(data, off+34, 6)
    nsec = ts_ptp_field(data, off+40, 4)
    return { sec: sec, nsec: nsec, f: sec.to_f + nsec/1_000_000_000.0 }
end

def ts_timestamp_age_out
    4.times { $ts.dut.call("mesa_timestamp_age") }
end

# Allocate a TX timestamp id on 'port'; one is allocated first by default, so tests work with an id other than 0
def ts_tx_idx_alloc(port, skip_first: true)
    conf = { port_mask: 1<<port, context: 0, cb: 0 }
    $ts.dut.call("mesa_tx_timestamp_idx_alloc", conf) if skip_first
    return $ts.dut.call("mesa_tx_timestamp_idx_alloc", conf)
end

# Read the TX FIFO and return the TX timestamp, which must belong to 'idx'
def ts_tx_timestamp_get(idx)
    t_i("Update the TX FIFO in AIL. This will cause callback to json with the TX timestamp")
    $ts.dut.call("mesa_tx_timestamp_update")

    # Not a MESA API function, only a json implementation to get the TX timestamp delivered through callback
    ts_tx = $ts.dut.call("mesa_tx_timestamp_get")
    if ((ts_tx["id"] != idx["ts_id"]) || (ts_tx["ts_valid"] != true))
        t_e("Not the expected TX timestamp. ts_tx[id] = #{ts_tx["id"]}  idx[ts_id] = #{idx["ts_id"]}  ts_tx[ts_valid] = #{ts_tx["ts_valid"]}")
    end
    return ts_tx
end

# TX timestamp as TOD nanoseconds << 16; 'tod' is the TOD read just before TX
def ts_tx_tod_nano(ts_tx, tod)
    return ts_family?("JAGUAR2") ? tc_to_tod_nano(ts_tx["ts"], tod) : ts_tx["ts"]
end

# Decode the RX IFH of a frame received on the NPI port
def ts_rx_hdr_decode(pkt)
    meta = { no_wait: false, chip_no: 0, xtr_qu: 0, etype: 0, fcs: 0, sw_tstamp: { hw_cnt: 0 }, length: 0 }
    return $ts.dut.call("mesa_packet_rx_hdr_decode", meta, rx_ifh_extract(pkt))
end

# Inject a SYNC from the NPI port out of 'port_tx' and capture it on the NPI port after it is received on 'port_rx'.
# The block, if given, runs right before transmit. Returns the NPI captured frames.
def ts_sync_frame_loop(port_tx, port_rx, npi_port, ptp_act, ptp_ts, domain: 0, port0: nil)
    hdr = frame_create("00:02:03:04:05:06", "00:08:09:0a:0b:0c")
    frametx = tx_ifh_create(port_tx, ptp_act, ptp_ts, domain) + hdr.dup + sync_pdu_create()
    framerx = rx_ifh_create(port_rx) + hdr.dup + sync_pdu_rx_create()
    yield if block_given?
    frame_cfg = { frame: frametx, port: npi_port, framenpi: framerx, capture_size: 60, port0: port0, port1: nil, npi_port: npi_port }
    frame_tx(frame_cfg)
    return $ts.pc.get_pcap("#{$ts.links[npi_port][:pc]}.pcap")
end

# Two-step SYNC through the 'port_tx' -> 'port_rx' loop. Returns {frame_info:, ts_tx:}, or nil if the frame is lost.
# The block, if given, runs right before transmit.
def ts_two_step_loop(port_tx, port_rx, npi_port, domain: 0, port0: nil, &blk)
    ts_timestamp_age_out()
    idx = ts_tx_idx_alloc(port_tx)

    t_i("Transmit a Two-Step SYNC frame into NPI port with the allocated timestamp id on NPI against loop port and receive again on NPI port")
    pkts = ts_sync_frame_loop(port_tx, port_rx, npi_port, "MESA_PACKET_PTP_ACTION_TWO_STEP", idx["ts_id"]<<16, domain: domain, port0: port0, &blk)
    if (pkts[1] == nil)
        t_e("get_pcap did not return any received frame")
        return nil
    end

    t_i("Calculate the IFH and decode it")
    frame_info = ts_rx_hdr_decode(pkts[1])  # both transmitted and received frame is in 'pkts'
    return { frame_info: frame_info, ts_tx: ts_tx_timestamp_get(idx) }
end
