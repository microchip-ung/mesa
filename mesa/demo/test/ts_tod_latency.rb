#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'ts_lib'

################################################
# Capability & Configuration
################################################

$ts = get_test_setup("mesa_pc_b2b_2x", {}, "", "loop")
$meba_cap = 0

# To change PCB to run 25G Do the following linux commands:
# ps
#               ps-id root     er -b -l /tmp/t_i-er -- mesa-demo -f
# kill ps-id
# fw_setenv pcb_var 9
# mesa-demo
# The NPI port cable must be moved to the responding 25G port
#conf = $ts.dut.call("mesa_port_conf_get", 2)
#if (chip_family_to_id("MESA_CHIP_FAMILY_SPARX5") && conf["speed"] == "MESA_SPEED_25G")
#    $ts.dut.looped_port_list.clear
#    $ts.dut.looped_port_list << 2
#    $ts.dut.looped_port_list << 3
#end

cfg = { cap_array: ["PACKET_TX_IFH_SIZE"], skip_on_fpga: true }
cap_check_ts(cfg)

$loop_ports = ts_loop_ports()
check_capabilities do
    if (ts_family?("JAGUAR2"))
        assert(($ts.dut.looped_port_list_10g != nil) && ($ts.dut.looped_port_list_10g.length > 1),
            "On Jaguar2 two 10G front ports must be looped")
        $loop_port0_10g = $ts.dut.looped_port_list_10g[0]
        $loop_port1_10g = $ts.dut.looped_port_list_10g[1]
    end
end

$npi_port = 1
$cpu_queue = 7

t_i("Core Clock Frequency #{ts_core_clock}")
t_i("----------------------------------------------------")


PTP_LATENCY_MAX = 200

# Loop delay window in ns with egress and ingress latency 0. The loop cable is a 1 meter DAC, giving close to 4 ns.
def loop_delay_win(port0, port1)
    ts_window_lookup({
        default: (($meba_cap[:out].include?("COPPER") ? -11 : -2.1)..(sfp_optical?(port0, port1) ? 25 : 18)),
        family: { "LAN966X" => { default: (-11..11), pcb: { "8281-SVB" => (-11..520), "8290" => (-11..90), "8309" => (-11..15) } } },
    })
end

# Tolerance in ns of the delay change when a latency is configured
LATENCY_DIFF_TOL = { default: 9, pcb: { "8281-SVB" => 20, "8290" => 20 } }

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "10G_FDX - NO FEC",
        fun: -> (t) {
            each_sfp_pair("10G_FDX") do |port0, port1|
                next unless port_mode_setup(port0, port1, "10g", "MESA_SPEED_10G")
                tod_latency_test(port0, port1, t[:txt])
            end
        }
    },
    {
        txt: "10G_FDX - KR aneg overrides forced 10G port mode",
        fun: -> (t) {
            each_sfp_pair("10G_FDX", true) do |port0, port1|
                next unless port_mode_setup(port0, port1, "10g", "MESA_SPEED_10G")
                kr_aneg_set(port0, port1, "all")
                kr_aneg_wait(port0, port1)
                kr_status_check(port0, port1)
                tod_latency_test(port0, port1, t[:txt])
                kr_teardown(port0, port1, "10g")
            end
        }
    },
    {
        txt: "10G_FDX - KR R-FEC",
        fun: -> (t) {
            each_sfp_pair("10G_FDX", true) do |port0, port1|
                next unless port_mode_setup(port0, port1, "10g", "MESA_SPEED_10G")
                kr_aneg_r_fec(port0, port1, "adv-10g")
                tod_latency_test(port0, port1, t[:txt])
                kr_teardown(port0, port1, "10g")
            end
        }
    },
    {
        txt: "5G_FDX",
        fun: -> (t) {
            each_sfp_pair(" 5G_FDX") do |port0, port1|
                port_mode_setup(port0, port1, "5g")
                tod_latency_test(port0, port1, t[:txt])
            end
        }
    },
    {
        txt: "2_5G_FDX",
        fun: -> (t) {
            each_sfp_pair("2_5G_FDX") do |port0, port1|
                port_mode_setup(port0, port1, "2500")
                tod_latency_test(port0, port1, t[:txt])
            end
        }
    },
    {
        txt: "1G_FDX",
        fun: -> (t) {
            each_sfp_pair("1G_FDX") do |port0, port1|
                port_mode_setup(port0, port1, "1000fdx")
                tod_latency_test(port0, port1, t[:txt])
            end
        }
    },
    {
        txt: "25G_FDX - NO FEC",
        fun: -> (t) {
            each_sfp_pair("25G_FDX") do |port0, port1|
                next unless port_mode_setup(port0, port1, "25g", "MESA_SPEED_25G")
                tod_latency_test(port0, port1, t[:txt])
            end
        }
    },
    {
        txt: "25G_FDX - KR RS-FEC",
        fun: -> (t) {
            each_sfp_pair("25G_FDX", true) do |port0, port1|
                next unless port_mode_setup(port0, port1, "25g", "MESA_SPEED_25G")
                kr_aneg_rs_fec(port0, port1, "adv-25g")
                tod_latency_test(port0, port1, t[:txt])
                kr_teardown(port0, port1, "25g")
            end
        }
    },
    {
        txt: "25G_FDX - KR R-FEC",
        fun: -> (t) {
            each_sfp_pair("25G_FDX", true) do |port0, port1|
                next unless port_mode_setup(port0, port1, "25g", "MESA_SPEED_25G")
                kr_aneg_r_fec(port0, port1, "adv-25g")
                tod_latency_test(port0, port1, t[:txt])
                kr_teardown(port0, port1, "25g")
            end
        }
    },
    {
        txt: "10G_FDX - Jaguar2 10G loop ports",
        fun: -> (t) {
            if (!ts_family?("JAGUAR2"))
                test_skip()
                return
            end

            port0 = $loop_port0_10g
            port1 = $loop_port1_10g
            $meba_cap = $ts.dut.run "mesa-cmd deb port cap #{port0+1}"
            unless $meba_cap[:out].include?("10G_FDX")
                test_skip()
                return
            end

            port_mode_setup(port0, port1, "10g")
            tod_latency_test(port0, port1, t[:txt])
        }
    },
]

################################################
# General/Helper Functions
################################################

# True if the pair uses optical SFPs.
def sfp_optical?(port0, port1)
    sfp = $ts.dut.run("mesa-cmd deb sfp #{port0+1},#{port1+1}")
    !!(sfp[:out] =~ /_(SR|LR|LRM|ER|SX|LX|ZX|BX10)\b/)
end

# Yields every looped SFP port pair that supports 'cap_txt', skipping optical pairs when 'kr' is set.
# The test is skipped if the DUT has no such pair. Sets $meba_cap, which tod_latency_test reads.
def each_sfp_pair(cap_txt, kr = false)
    found = false

    $loop_ports.each_slice(2) do |port0, port1|
        next if ((port0 >= cap_get("PORT_CNT")) || (port1 >= cap_get("PORT_CNT")))

        $meba_cap = $ts.dut.run "mesa-cmd deb port cap #{port0+1}"
        unless $meba_cap[:out].include?("SFP_ONLY")
            t_i("Port #{port0+1} is not a SFP port")
            next
        end
        next unless $meba_cap[:out].include?(cap_txt)
        if (kr && sfp_optical?(port0, port1))
            t_i("Port #{port0+1} and #{port1+1} are optical, KR is not supported")
            next
        end

        t_i("*****Testing on loop ports #{port0+1} and #{port1+1}*****")
        found = true
        yield port0, port1
    end

    test_skip() unless found
end

# Wait for the link on both ports. This is the raw link, unlike
# dut_port_state_up() which also requires KR aneg to have completed.
def port_link_wait(ports, timeout = 20)
    ts = Time.now.to_i
    ports.each do |port|
        until $ts.dut.call("mesa_port_status_get", port)["link"]
            return false if ((Time.now.to_i - ts) > timeout)
            sleep 1
        end
    end
    true
end

# Switch both ports to 'mode'. When 'speed' is given, verify the switch took
# effect and return false if it did not.
def port_mode_set(port0, port1, mode, speed = nil)
    $ts.dut.run("mesa-cmd port mode #{port0+1} #{mode}")
    $ts.dut.run("mesa-cmd port mode #{port1+1} #{mode}")
    return true if speed.nil?

    conf = $ts.dut.call("mesa_port_conf_get", port0)
    return true if (conf["speed"] == speed)

    t_i("Port did not switch to #{mode}  port0 #{port0}  port1 #{port1}")
    false
end

# Bring the pair to 'mode' with the link up. Returns false if the port does not
# support 'mode'. KR is deliberately not touched here: disabling KR on a port that
# never ran it also clears the FEC config, which skews the TS latency defaults.
def port_mode_setup(port0, port1, mode, speed = nil)
    return false unless port_mode_set(port0, port1, mode, speed)

    t_e("Link did not come up in #{mode}  port0 #{port0}  port1 #{port1}") unless port_link_wait([port0, port1])
    true
end

# Teardown for a KR test: KR off, then back to a plain 'mode' link.
def kr_teardown(port0, port1, mode)
    kr_aneg_set(port0, port1, "disable")
    port_mode_setup(port0, port1, mode)
end

def kr_aneg_wait(port0, port1, stage = "train")
    t_e("Link did not come up after KR aneg #{stage}  port0 #{port0}  port1 #{port1}") unless dut_port_state_up([port0, port1])
end

# Wait for KR aneg and training to complete on both ports, and log what was
# negotiated. Two consecutive reads must agree: the state machine can still be
# settling just after aneg completes, while a link that keeps retraining never
# gives two good reads in a row.
def kr_status_check(port0, port1, timeout = 20)
    [port0, port1].each do |port|
        ts = Time.now.to_i
        good = 0
        sts = $ts.dut.call("mesa_port_kr_status_get", port)
        until (good == 2)
            good = (sts["aneg"]["complete"] && sts["train"]["complete"]) ? (good + 1) : 0
            break if (good == 2)
            if ((Time.now.to_i - ts) > timeout)
                t_e("KR aneg/training did not complete  port #{port}  aneg #{sts["aneg"]["complete"]}  train #{sts["train"]["complete"]}")
                break
            end
            sleep 1
            sts = $ts.dut.call("mesa_port_kr_status_get", port)
        end
        conf = $ts.dut.call("mesa_port_conf_get", port)
        t_i("KR port #{port}  speed #{conf["speed"]}  r_fec #{sts["fec"]["r_fec_enable"]}  rs_fec #{sts["fec"]["rs_fec_enable"]}")
    end
end

# Both ends are configured in one command. Two commands leave a window where one
# end anegs against a partner that is not anegging yet.
def kr_aneg_set(port0, port1, args)
    $ts.dut.run("mesa-cmd Port KR aneg #{port0+1},#{port1+1} #{args}")
end

# RS-FEC (Clause 108) is 25G only, so 'adv' must advertise 25G.
def kr_aneg_rs_fec(port0, port1, adv)
    kr_aneg_set(port0, port1, "#{adv} rsfec train")
    kr_aneg_wait(port0, port1)
    kr_status_check(port0, port1)
end

# R-FEC is requested on a link that is already anegging, as the KR state machine
# does not train when it is enabled straight into a narrow advertisement.
def kr_aneg_r_fec(port0, port1, adv)
    kr_aneg_set(port0, port1, "all")
    kr_aneg_wait(port0, port1, "warm-up")
    kr_aneg_set(port0, port1, "#{adv} rfec train")
    kr_aneg_wait(port0, port1)
    kr_status_check(port0, port1)
end

def nano_delay_measure(port0, port1)
    t_i("running nano_delay_measure")

    t_i("transmit SYNC frame on NPI against loop port and receive again on NPI port")
    $ts.dut.run("mesa-cmd port statis clear")
    r = ts_two_step_loop(port0, port1, $npi_port)

    if (r == nil)
        # Dump TX and RX side state to show where the frame was lost
        [port0, port1].each do |port|
            $ts.dut.run("mesa-cmd port statis #{port+1}")
            $ts.dut.try("mesa_port_status_get", port)
            $ts.dut.try("mesa_port_kr_status_get", port)
        end
        $ts.dut.run_ignore("mesa-cmd Port KR status #{port0+1},#{port1+1} all")
        dump = {}
        ["kr", "serdes", "port"].each do |group|
            dump[group] = $ts.dut.run_ignore("mesa-cmd deb api cil #{group} #{port0+1},#{port1+1}")
        end
        # Device registers on the TX path: rate-adapt FIFO flush (bit 28) and its under/overflow stickies (bits 3/2)
        [port0, port1].each do |port|
            next unless (dump["serdes"][:out] =~ /\(API #{port}\) Dev(10G|25G)_(\d+)/)
            idx = $2
            dev = "DEV#{$1}[#{idx}]"
            $ts.dut.run_ignore("mesa-cmd deb sym read #{dev}:DEV_CFG_STATUS:USXGMII_TX_RADAPT_CFG")
            $ts.dut.run_ignore("mesa-cmd deb sym read #{dev}:DEV_CFG_STATUS:DEV_STICKY")
            # 25G PCS/RS-FEC config and status. The PCS25G_RSFEC instance uses the same index as the device.
            $ts.dut.run_ignore("mesa-cmd deb sym read #{dev}:PCS25G_CFG_STATUS:*")
            ["PCS_REGISTERS:STATUS1", "PCS_REGISTERS:BASER_STATUS1", "PCS_REGISTERS:BASER_STATUS2",
             "PCS_REGISTERS:MULTILANE_ALIGN_STAT1", "RS_FEC_REGISTERS:RS_FEC_CONTROL", "RS_FEC_REGISTERS:RS_FEC_STATUS",
             "RS_FEC_REGISTERS:RS_FEC_LANEMAP"].each do |reg|
                $ts.dut.run_ignore("mesa-cmd deb sym read PCS25G_RSFEC[#{idx}]:#{reg}")
            end
        end

        # Send the other way to tell a one-direction fault from a dead link
        rev = ts_sync_frame_loop(port1, port0, $npi_port, "MESA_PACKET_PTP_ACTION_NONE", 0)
        t_i("Reverse direction port #{port1+1} -> #{port0+1}: frame #{(rev[1] == nil) ? "lost" : "received"}")
        return nil
    end

    tod_nano_tx = r[:ts_tx]["ts"] / 65536.0
    tod_nano_rx = r[:frame_info]["hw_tstamp"] / 65536.0

    # Calculate the delay as the difference between RX and TX TOD nanoseconds
    nano_delay = tod_nano_rx - tod_nano_tx
    t_i("nano_delay = #{nano_delay}  tod_nano_tx = #{tod_nano_tx}  tod_nano_rx = #{tod_nano_rx}")

    return nano_delay
end

################################################
# Test Section
################################################

test "conf" do
    ts_conf_base(flush: true)
    ts_npi_setup($npi_port, $cpu_queue, learn_disable: true)
    ts_mac_cpu_copy_add($loop_port1, $cpu_queue)
end

def tod_latency_test(port0, port1, text)
    ts_operation_mode_update(port0, domain: 0)
    ts_operation_mode_update(port1, domain: 0)
    ts_ext_clock_mode_set(one_pps_mode: "MESA_TS_EXT_CLOCK_MODE_ONE_PPS_DISABLE", enable: false, freq: 0)

    # Zero egress latency on the loop TX port and ingress latency on the loop RX port
    $ts.dut.call("mesa_ts_egress_latency_set", port0, 0)
    $ts.dut.call("mesa_ts_ingress_latency_set", port1, 0)

    # The default delay is calculated in the API and remembered, so it only changes on the first run after boot
    ts_status_change(port0, port1)

    t_i "Measure nanosecond delay with egress latency 0 and ingress latency 0"
    nano_delay_0 = nano_delay_measure(port0, port1)
    win = loop_delay_win(port0, port1)
    if (!nano_delay_0.nil?)
        ts_window_check(nano_delay_0, win, "#{text}  port0 #{port0}  port1 #{port1}  Unexpected delay with egress latency 0 and ingress latency 0.")
    end
    diff_tolerance = ts_window_lookup(LATENCY_DIFF_TOL)

    # Set Port egress latency to max
    latency = PTP_LATENCY_MAX << 16
    $ts.dut.call("mesa_ts_egress_latency_set", port0, latency)

    t_i "Measure nanosecond delay with egress latency #{PTP_LATENCY_MAX} and ingress latency 0"
    nano_delay_1 = nano_delay_measure(port0, port1)
    diff = (nano_delay_0.nil? || nano_delay_1.nil?) ? nil : (nano_delay_0 - nano_delay_1)
    t_i("delay difference #{diff}")
    if (!diff.nil? && ((diff > (PTP_LATENCY_MAX + diff_tolerance)) || (diff < (PTP_LATENCY_MAX - diff_tolerance))))
        t_e("#{text}  port0 #{port0}  port1 #{port1}")
        t_e("Unexpected delay with egress latency #{PTP_LATENCY_MAX} and ingress latency 0.  Delay = #{nano_delay_1}  tolerance #{diff_tolerance}")
    end

    # Set Port ingress latency to max
    latency = PTP_LATENCY_MAX << 16
    $ts.dut.call("mesa_ts_ingress_latency_set", port1, latency)

    t_i "Measure nanosecond delay with egress latency #{PTP_LATENCY_MAX} and ingress latency #{PTP_LATENCY_MAX}"
    nano_delay_2 = nano_delay_measure(port0, port1)
    diff = (nano_delay_0.nil? || nano_delay_2.nil?) ? nil : (nano_delay_0 - nano_delay_2)
    t_i("delay difference #{diff}")
    if (!diff.nil? && ((diff > (PTP_LATENCY_MAX*2 + diff_tolerance)) || (diff < (PTP_LATENCY_MAX*2 - diff_tolerance))))
        t_e("#{text}  port0 #{port0}  port1 #{port1}")
        t_e("Unexpected delay with egress latency #{PTP_LATENCY_MAX} and ingress latency #{PTP_LATENCY_MAX}.  Delay = #{nano_delay_2}  tolerance #{diff_tolerance}")
    end

    t_i("#{text}  port0 #{port0}  port1 #{port1}")
    t_i("nano_delay_0 = #{nano_delay_0}  nano_delay_1 = #{nano_delay_1}  nano_delay_2 = #{nano_delay_2}  ")
end

################################################
# Test Runners
################################################

ts_test_table_run(test_table)

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci ts")
end
