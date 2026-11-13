#!/usr/bin/env ruby

# Copyright (c) 2004-2021 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
$ts = get_test_setup("mesa_pc_b2b_2x", {}, "", "loop")

#---------- Description -------------------------------------------------------
# Purpose:
# Verify normal frame forwarding is working over looped SFP ports.
# This test requires looped port setup.
#
# Test procedure:
# 1. Use 2 front ports and 2 looped ports in 2 VLANs. The looped SFP ports connects the 2 VLANs.
# 2. Set front port 1 and loop port 1 in VLAN 2.
# 3. Set front port 2 and loop port 2 in VLAN 3.
# 4. Choose speed for DAC based loop ports. Optical ports only supports the default speed.
# 5. Send frames over the loop ports and verify no frameloss.
# 6. Repeat for each supported speed.
# 7. Repeat for each looped port pair in the setup.
#--------------------------------------------------------------------------------
plist = dut_loop_ports

check_capabilities do
    assert(plist.length > 1, "Two front ports must be looped")
end

def vlan_add(vlan, port)
    $ts.dut.run "mesa-cmd vlan add #{vlan} #{port}"
    $ts.dut.run "mesa-cmd vlan pvid #{port} #{vlan}"
    $ts.dut.run "mesa-cmd vlan uvid #{port} pvid"
end

def send_bulk(port_tx1, port_tx2, frames)
    frame_size    = 64
    sz = frame_size - 14 - 4
    cmd =  "sudo ef name f#{port_tx1} eth smac 1 data pattern cnt #{sz} "
    cmd += "name f#{port_tx2} eth smac 2 data pattern cnt #{sz} "
    cmd += "tx #{$ts.pc.p[port_tx1]} rep #{frames} name f#{port_tx1} "
    cmd += "tx #{$ts.pc.p[port_tx2]} rep #{frames} name f#{port_tx2} "
    $ts.pc.try cmd
end

#---------- Test parameters -------------------------------------------------------

$tx_port = [0, 1]

#---------- Now the test--------------------------------------------------------------

plist.each_index do |i|
    next if i.odd?
    p0 = $ts.dut.p[$tx_port[0]]
    p1 = $ts.dut.p[$tx_port[1]]
    lp0 = plist[i]
    lp1 = plist[i + 1]
    txt = "Loop-port-#{lp0}-#{lp1}-"
    spds = []
    type = ""
    test (txt + "conf") do
        conf = $ts.dut.call("mesa_port_conf_get", lp0)
        type = conf["if_type"]
        if conf["serdes"]["media_type"].include? "DAC"
            if conf["speed"].include? "25G" then spds = ["25g","10g","5g","2500","1000fdx","100fdx"] end
            if conf["speed"].include? "10G" then spds = ["10g","5g","2500","1000fdx","100fdx","1000fdx","2500","5g","10g"] end
            if conf["speed"].include? "2500" then spds = ["2500","1000fdx","100fdx"] end
            if conf["speed"].include? "1G" then spds = ["1000fdx","100fdx"] end

            cap = cap_get("MISC_CHIP_FAMILY")
            if ((cap == chip_family_to_id("MESA_CHIP_FAMILY_SPARX5") && lp0 > 11) ||
                (cap == chip_family_to_id("MESA_CHIP_FAMILY_LAN966X")))
                spds.delete("100fdx") # Remove 100fdx
            end
        else
            if conf["speed"].include? "25G" then spds = ["25g"] end
            if conf["speed"].include? "10G" then spds = ["10g"] end
            if conf["speed"].include? "1G" then spds = ["1000fdx"] end
            if conf["speed"].include? "100M" then spds = ["100fdx"] end

            if (type == "MESA_PORT_INTERFACE_SGMII" || type == "MESA_PORT_INTERFACE_QSGMII")
                spds = ["1000fdx"]
            end
        end

        vlan_add(2, "#{p0 + 1},#{lp0 + 1}")
        vlan_add(3, "#{p1 + 1},#{lp1 + 1}")
        if (i == 0)
            # Disable flow control on front ports
            $ts.dut.run("mesa-cmd port flow control #{p0 + 1},#{p1 + 1} disable")
            test_sleep(5)
            if (!dut_port_state_up([p0, p1]))
                t_e("front ports are down")
            end
        end
    end
    spds.each do |spd|
        test (txt + "speed-#{spd}") do
            if (type != "MESA_PORT_INTERFACE_SGMII" && type != "MESA_PORT_INTERFACE_QSGMII" &&
                type != "MESA_PORT_INTERFACE_INTERNAL_T1")
                $ts.dut.run "mesa-cmd port mode #{lp0 + 1},#{lp1 + 1} #{spd}"
                test_sleep(5)
            end

            if (!dut_port_state_up([lp0, lp1]))
                t_e("loop ports are down")
            else
                frm_cnt = (spd == "100fdx" ? 10 : 1_000_000)
                $ts.dut.run "mesa-cmd port statis clear"
                # Send frames from PC
                send_bulk($tx_port[0], $tx_port[1], frm_cnt)
                # Verify by reading DUT counters
                $tx_port.each do |idx|
                    port = $ts.dut.port_list[idx]
                    cnt = $ts.dut.call("mesa_port_counters_get", port)
                    tx_frames = cnt['if_group']['ifOutBroadcastPkts']
                    str = "Port #{port}, speed: #{spd}, Tx: #{frm_cnt} Rx: #{tx_frames}, "
                    if (tx_frames != frm_cnt)
                        [p0, p1, lp0, lp1].each do |p|
                            if (p != port)
                                cnt = $ts.dut.call("mesa_port_counters_get", p)
                            end
                            c = cnt["rmon"]
                            t_i("port #{p}, Rx: #{c["rx_etherStatsPkts"]}, Tx: #{c["tx_etherStatsPkts"]}")
                        end
                        t_e(str + "frame loss")
                    else
                        t_i(str + "OK (loop pair #{i/2})")
                    end
                end
            end
        end
    end
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai port")
end
