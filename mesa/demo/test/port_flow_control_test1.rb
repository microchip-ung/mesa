#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
$ts = get_test_setup("mesa_pc_b2b_2x")

#---------- Description -------------------------------------------------------
# Purpose:
# Verify that vtss_port_conf_t::flow_control is working as expected.
# vtss_port_conf_t:flow_control:obey     : Obey flow control frames and pause frame transmission
# vtss_port_conf_t:flow_control:generate : Generate flow control frames when the buffer is above some limit
# Change the parameters and verify that the effect is as expected (frameloss / no loss / FC obey / FC gen).
# Also verify flow control counters.
#
# Test procedure:
# Host port 1 transmits unicast frames to host port 2 (through the DUT)
# Host port 2 transmits flowcontrol frames which inhibits the DUT port to forward the frames (when enabled)


#---------- Test parameters ----------------------------------------------------
idx_list = [0, 1]

test_list = [
    { obey:false, generate:false, tx_pause_cnt:false },
    { obey:false, generate:true,  tx_pause_cnt:false },
    { obey:true,  generate:true,  tx_pause_cnt:true },
]

#---------- Configuration -----------------------------------------------------
test "config-mac" do
    e = {
        vid_mac: { vid: 1, mac: { addr: [0,0,0,0,0,2] } },
        destination: "#{$ts.dut.p[idx_list[1]]}",
        copy_to_cpu: false,
        copy_to_cpu_smac: false,
        locked: true,
        index_table: false,
        aged: false,
        cpu_queue: 0,
    }
    $ts.dut.call("mesa_mac_table_add", e)
end

test_list.each do |e|
    test "Obey: #{e[:obey]}, Generate: #{e[:generate]}, tx_pause_cnt: #{e[:tx_pause_cnt]}" do
        max_len = 1567 # Value different from the default used to detect link flaps
        idx_list.each do |idx|
            port = $ts.dut.p[idx]
            c = $ts.dut.call("mesa_port_conf_get", port)
            c["max_frame_length"] = max_len
            c["flow_control"] = {obey: e[:obey],
                                 generate: e[:generate],
                                 smac: {addr: [0,1,2,3,4,5]},
                                 pfc: [false,false,false,false,false,false,false,false]}
            $ts.dut.call("mesa_port_conf_set", port, c)
            $ts.dut.call("mesa_port_counters_clear", port)
        end

        frm_cnt = 10_000
        cmd = "sudo ef "
        idx_list.each do |idx|
            cmd += "name f#{idx} eth dmac "
            if (idx == idx_list[0])
                # Data frame
                cmd += "2 smac 1 et 0x0800 data pattern cnt 1500 "
            else
                # Pause frame
                cmd += "01:80:C2:00:00:01 smac 2 et 0x8808 data hex 00:01:ff:ff "
            end
            cmd += "tx #{$ts.pc.p[idx]} rep #{frm_cnt} name f#{idx} "
        end
        $ts.pc.try cmd

        # In case of link flaps, the application will overwrite the port config, and we skip the test
        skip = false
        idx_list.each do |idx|
            port = $ts.dut.p[idx]
            c = $ts.dut.call("mesa_port_conf_get", port)
            if (c["max_frame_length"] != max_len)
                t_i("port #{port} flapped, skipping")
                skip = true
            end
        end
        if (skip)
            test_skip
            next
        end

        idx_list.each do |idx|
            port = $ts.dut.p[idx]
            c = $ts.dut.call("mesa_port_counters_get", port)
            rx_pause = c['ethernet_like']['dot3InPauseFrames']
            tx_pause = c['ethernet_like']['dot3OutPauseFrames']
            tx_frames = c['if_group']['ifOutUcastPkts']

            t_i("port #{port}, Rx pause: #{rx_pause}, Tx pause: #{tx_pause}, Tx frames: #{tx_frames}")
            if (idx == idx_list[0])
                if (e[:tx_pause_cnt] && tx_pause == 0)
                    t_e("No Tx pause frames")
                end
                if (!e[:tx_pause_cnt] && tx_pause > 0)
                    t_e("Unexpected Tx pause frames")
                end
            else
                if (rx_pause != frm_cnt)
                    t_e("No Rx pause frames seen, port #{port}, #{rx_pause}")
                end
                if (tx_frames != frm_cnt)
                    t_e("Unexpected frameloss, Tx: #{tx_frames}, expected: #{frm_cnt}")
                end
            end
        end
    end
end

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai port")
end
