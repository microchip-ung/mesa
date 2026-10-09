#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
$ts = get_test_setup("mesa_pc_b2b_4x")

#---------- Description -------------------------------------------------------
# Purpose:
# Test KR functionality
#
# Test procedure:
# 1. Create 2 VLANs with p1 + loop port 1 in VLAN-2 and p2 and loop port 2 in VLAN-3,
#    to allow frame forwarding from port 1 --> loop --> port 2
# 2. Aneg (no training) to 1g, 2g5, 5g, 10g, 25g and verify successful aneg complete + frame FWD
# 3. Aneg and train at 10G/25g and verify successful training + frame FWD
# 4. Parallel detect to 1g, 2g5, 5g, 10g, 25g and verify successful aneg complete + frame FWD
# 5. Disable KR and verify successful link up + frame FWD

#---------- Configuration -----------------------------------------------------
check_capabilities do
    cap_kr = $ts.dut.call("mesa_capability", "MESA_CAP_PORT_KR_IRQ")
    assert(cap_kr != 0, "KR IRQ must be supported")
end

def send_and_verify(tx, rx)
    cmd =  "sudo ef name f-#{tx} eth dmac ff:ff:ff:ff:ff:ff smac ::1 "
    cmd += "tx #{$ts.pc.p[tx]} name f-#{tx} "
    cmd += "rx #{$ts.pc.p[rx]} name f-#{tx} "
    $ts.pc.try cmd
end

# Poll the KR status every second until <grp>.complete is true or <timeout> seconds have passed.
# Sleep before the first poll, so a stale status from the previous configuration is not used.
def kr_status_poll(idx, grp, timeout)
    t_end = Time.now + timeout
    loop do
        sleep 1
        conf = $ts.dut.call "mesa_port_kr_status_get", idx
        return conf if conf[grp]["complete"] == true || Time.now >= t_end
    end
end

plist = []
if $ts.dut.looped_port_list != nil && $ts.dut.looped_port_list_10g != nil
    plist = $ts.dut.looped_port_list + $ts.dut.looped_port_list_10g
elsif $ts.dut.looped_port_list != nil
    plist = $ts.dut.looped_port_list
    $ts.dut.looped_port_list_10g = []
elsif $ts.dut.looped_port_list_10g != nil
    plist = $ts.dut.looped_port_list_10g
    $ts.dut.looped_port_list = []
end

$kr_ports = []
test "Config" do
    plist.each do |idx|
        conf = $ts.dut.call "mesa_port_conf_get", idx
        if conf["serdes"]["media_type"].include? "DAC"
            $kr_ports << idx
        end
    end
end

cap25 = ""
speed = []
speed_cap = []
check_capabilities do
    assert(($kr_ports.count > 0), "DAC based loop ports must be supported (#{$kr_ports.count})")

    conf = $ts.dut.call("mesa_port_conf_get", $kr_ports[0])
    if (conf["speed"] == "MESA_SPEED_25G")
        cap25 = "adv-25g"
        speed = ['25g', '10g', '5g', '2500', '1000fdx', '25g']
        speed_cap = ['adv-1g', 'adv-2g5', 'adv-5g', 'adv-10g', 'adv-25g']
    elsif (conf["speed"] == "MESA_SPEED_10G")
        speed = ['10g', '5g', '2500', '1000fdx', '10g']
        speed_cap = ['adv-1g', 'adv-2g5', 'adv-5g', 'adv-10g']
    end
    assert((speed_cap.count > 0), "Loop ports must be 10G or 25G")
end

###### Create 2 VLANs for frame forwarding  ########
test "Config-vlan" do
    # PC-p1 --> DUT-p1 --VLAN2--> cable-loop --> --VLAN3--> DUT-p2 -> PC-p2
    p1 = $ts.dut.p[0] + 1
    p2 = $kr_ports[0] + 1
    vlan2p = p1.to_s + ',' + p2.to_s
    p1 = $ts.dut.p[1] + 1
    p2 = $kr_ports[1] + 1
    vlan3p = p1.to_s + ',' + p2.to_s
    $ts.dut.run "mesa-cmd vlan add 2 #{vlan2p}"
    $ts.dut.run "mesa-cmd vlan add 3 #{vlan3p}"
    $ts.dut.run "mesa-cmd vlan pvid #{vlan2p} 2"
    $ts.dut.run "mesa-cmd vlan pvid #{vlan3p} 3"
    $ts.dut.run "mesa-cmd vlan uvid #{vlan2p} pvid"
    $ts.dut.run "mesa-cmd vlan uvid #{vlan3p} pvid"
end

############ ANEG only ################
speed_cap.each_with_index do |cap, i|
    test "Aneg - #{cap}" do
        if (i == 0)
            cli_port = $kr_ports[0]+1
            $ts.dut.run "mesa-cmd port kr aneg #{cli_port} adv-1g adv-2g5 adv-5g adv-10g #{cap25}"
        end
        cli_port = $kr_ports[1]+1
        $ts.dut.run "mesa-cmd port kr aneg #{cli_port} #{cap}"
        [$kr_ports[0], $kr_ports[1]].each do |idx|
            conf = kr_status_poll(idx, "aneg", 6)
            str = "Port #{idx} aneg to '#{cap}' "
            if conf["aneg"]["complete"]
                t_i(str + "complete")
                t_i("=============================")
            else
                t_e(str + "incomplete")
            end
        end

        # Frame test
        send_and_verify(0, 1)
        send_and_verify(1, 0)
    end
end

############ TRAINING ################
spds = []
spds << "adv-10g"
if cap25 != ""
    spds << "adv-25g"
end
spds.each_with_index do |spd, i|
    test "Training - #{spd}" do
        if (i == 0)
            $ts.dut.run "mesa-cmd port kr aneg dis"
        end
        [$kr_ports[0], $kr_ports[1]].each do |idx|
            cli_port = idx+1
            $ts.dut.run "mesa-cmd port kr aneg #{cli_port} #{spd} rfec rsfec train"
        end
        [$kr_ports[0], $kr_ports[1]].each do |idx|
            conf = kr_status_poll(idx, "train", 10)
            eye = $ts.dut.call "mesa_port_kr_eye_get", idx
            str = "Port #{idx} training (#{spd}) "
            if conf["train"]["complete"]
                t_i(str + "complete, height:#{eye["height"]}")
                t_i("=====================================================")
            else
                t_e(str + "incomplete")
            end

            if eye["height"] < 10
                t_e("Eye height is small");
            end
            if spd == "adv-10g"
                if conf["fec"]["r_fec_enable"] != true
                    t_e("Base R-FEC not enabled");
                end
            else
                if conf["fec"]["rs_fec_enable"] != true
                    t_e("Base RS-FEC not enabled");
                end
            end
        end

        # Frame test
        send_and_verify(0, 1)
        send_and_verify(1, 0)
    end
end

############ PARALLEL DETECT ################
speed.each_with_index do |cap, i|
    test "Parallel detect - #{cap}" do
        if (i == 0)
            $ts.dut.run "mesa-cmd port kr aneg dis"
            cli_port = $kr_ports[0]+1
            $ts.dut.run "mesa-cmd port kr aneg #{cli_port} all"
        end
        cli_port = $kr_ports[1]+1
        $ts.dut.run "mesa-cmd port mode #{cli_port} #{cap}"
        idx = $kr_ports[0]
        conf = kr_status_poll(idx, "aneg", 16)
        str = "Port #{idx}, parallel detect aneg to '#{cap}' "
        if conf["aneg"]["complete"]
            t_i(str + "complete")
            t_i("=================================")
        else
            t_e(str + "incomplete")
        end

        # Aneg complete does not mean forwarding, the forced port has no aneg
        if !dut_port_state_up([$kr_ports[0], $kr_ports[1]])
            t_e("Port state is down")
        end

        # Frame test
        send_and_verify(0, 1)
        send_and_verify(1, 0)
    end
end

test "Disable KR" do
    $ts.dut.run "mesa-cmd port kr aneg dis"
    [$kr_ports[0], $kr_ports[1]].each do |idx|
        status = $ts.dut.call "mesa_port_status_get", idx
        str = "Port #{idx} after KR disable is "
        if status["link"]
            t_i(str + "up")
            t_i("===========================")
        else
            t_e(str + "down")
        end
    end

    # Frame
    send_and_verify(0, 1)
    send_and_verify(1, 0)
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai port")
end
