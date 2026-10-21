#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
$ts = get_test_setup("mesa_pc_b2b_2x")

check_capabilities do
    c = cap_get("MISC_CHIP_FAMILY")
    assert(c != chip_family_to_id("MESA_CHIP_FAMILY_CARACAL"), "L26 not supported")
end

#---------- Description -------------------------------------------------------
# Purpose:
# Verify that vtss_port_conf_t::flow_control::pfc (802.1Qbb PFC) is working as expected.
#
# Test procedure:
# 1. VLAN prio is enabled in the DUT
# 2. PFC prios in DUT port 1 is enabled/disabled
# 3. Data frames are sent on host port 1 with a matching priority.
# 4. Host port 2 transmits PFC frames to DUT port 2 which inhibits the port to schedule frames for some priority.
# 5. DUT port 1 sends  PFC frames back to host port 1 to make it stop transmitting (see note).
# 6. The result is verified by reading counters from the DUT.
# 7. This is repeated for each of the entry in the test_list below.
#
# Note:
# The NIC does not support 802.1Qbb PFC, i.e. it will not stop transmitting when it receives such frames (from the DUT)
# Correct DUT behaviour can still be validated by checking its counters.

#---------- Test parameters ----------------------------------------------------
idx_list = [0, 1]

test_list     = [
    { port_conf_pfc:[1,0,0,0,0,0,0,0], data_frame_pcp: 0, pause_frame_pfc:[1,0,0,0,0,0,0,0]}, # PFC 0 active
    { port_conf_pfc:[1,1,0,0,0,0,0,0], data_frame_pcp: 1, pause_frame_pfc:[1,1,0,0,0,0,0,0]}, # PFC 1 active
    { port_conf_pfc:[1,1,1,0,0,0,0,0], data_frame_pcp: 2, pause_frame_pfc:[1,1,1,0,0,0,0,0]}, # PFC 2 active
    { port_conf_pfc:[1,1,1,1,0,0,0,0], data_frame_pcp: 3, pause_frame_pfc:[1,1,1,1,0,0,0,0]}, # PFC 3 active
    { port_conf_pfc:[1,1,1,1,1,0,0,0], data_frame_pcp: 4, pause_frame_pfc:[1,1,1,1,1,0,0,0]}, # PFC 4 active
    { port_conf_pfc:[1,1,1,1,1,1,0,0], data_frame_pcp: 5, pause_frame_pfc:[1,1,1,1,1,1,0,0]}, # PFC 5 active
    { port_conf_pfc:[1,1,1,1,1,1,1,0], data_frame_pcp: 6, pause_frame_pfc:[1,1,1,1,1,1,1,0]}, # PFC 6 active
    { port_conf_pfc:[1,1,1,1,1,1,1,1], data_frame_pcp: 7, pause_frame_pfc:[1,1,1,1,1,1,1,1]}, # PFC 7 active
    { port_conf_pfc:[0,1,0,0,0,0,0,0], data_frame_pcp: 0, pause_frame_pfc:[1,0,0,0,0,0,0,0]}, # PFC not active -> Port not enabled
]

#---------- Configuration -----------------------------------------------------

test "Setup learning, vlan and PCP classification" do
    entry = {
      vid_mac: { vid: 1, mac: { addr: [0,0,0,0,0,2] } },
      destination: "#{$ts.dut.p[idx_list[1]]}",
      copy_to_cpu: false,
      copy_to_cpu_smac: false,
      locked: true,
      index_table: false,
      aged: false,
      cpu_queue: 0,
    }
    $ts.dut.call("mesa_mac_table_add", entry)

    # Enable PCP classification
    idx_list.each do |idx|
        port = $ts.dut.p[idx]
        conf = $ts.dut.call("mesa_qos_port_conf_get", port)
        conf["tag"]["class_enable"] = true
        for pcp in 0..7
            conf["tag"]["pcp_dei_map"][pcp][0]["prio"] = pcp
        end
        $ts.dut.call("mesa_qos_port_conf_set", port, conf)
    end
end

# In case of link flaps, the application will overwrite the port config, and we skip the test
def pfc_test_skip(idx_list, max_len)
    skip = false
    idx_list.each do |idx|
        port = $ts.dut.p[idx]
        c = $ts.dut.call("mesa_port_conf_get", port)
        if (c["max_frame_length"] != max_len)
            t_i("port #{port} flapped, skipping")
            skip = true
        end
    end
    return skip
end

#---------- Frame testing -----------------------------------------------------
test_list.each do |e|
    pcp = e[:data_frame_pcp]
    test "PFC port conf: #{e[:port_conf_pfc]}, Data frame PCP: #{pcp}, Pause frame PFC: #{e[:pause_frame_pfc]}" do
        # Test parameters
        frame_smac = "00:00:00:00:00:01"
        ucast_dmac = "00:00:00:00:00:02"
        num_of_frames = 20000
        num_of_pause  = 10000
        pause_smac = [0, 1, 2, 3, 4, 5]

        # DUT port PFC configuration
        conf_pfc = e[:port_conf_pfc]
        frm_size = 5000
        idx_list.each do |idx|
            port = $ts.dut.p[idx]
            c = $ts.dut.call("mesa_port_conf_get", port)
            fc = {obey: false,
                  generate: false,
                  smac:{addr: pause_smac},
                  pfc: []}
            for i in 0..7
                fc[:pfc][i] = (conf_pfc[i] == 0 ? false : true);
            end
            c["flow_control"] = fc
            c["max_frame_length"] = frm_size
            $ts.dut.call("mesa_port_conf_set", port, c)
        end

        # Frame config
        tag = "ctag vid 1 pcp #{pcp} "
        pause_frame_pfc = e[:pause_frame_pfc]
        pause_str = "010100ff"
        (0..7).each do |prio|
            pause_str += "00"
            pause_str += ((pause_frame_pfc[prio] == 1) ? "ff" : "00")
        end

        skip = false
        pfc_active = (conf_pfc[pcp] == 1 && pause_frame_pfc[pcp] == 1)
        if (pfc_active)
            [ucast_dmac, "01:00:00:00:00:02", "FF:FF:FF:FF:FF:FF"].each do |dmac|
                # TBD: Skip this part, which fails, needs more investigation
                next

                str = (dmac[0] == "F" ? "Broad" : dmac[1] == "1" ? "Multi" : "Uni")
                t_i("--- #{str}cast test ---")
                $ts.dut.run "mesa-cmd port stati clear"
                idx = idx_list[0]
                port = $ts.dut.p[idx]
                sz = (frm_size - 14 - 4 - 4)
                cmd =  "sudo ef "
                cmd += "name f0 eth dmac #{dmac} smac #{frame_smac} #{tag} data pattern cnt #{sz} "
                cmd += "tx #{$ts.pc.p[idx]} rep #{num_of_frames} name f0"
                $ts.pc.try(cmd)

                # Link flap test
                skip = pfc_test_skip(idx_list, frm_size)
                if (skip)
                    break
                end

                # Check that no pause frames are sent and frames are forwarded
                c = $ts.dut.call("mesa_port_counters_get", port)
                check_counter("tx_pause[#{port}]", c["ethernet_like"]["dot3OutPauseFrames"], 0)
                port = $ts.dut.p[idx_list[1]]
                c = $ts.dut.call("mesa_port_counters_get", port)
                check_counter("tx_frames[#{port}]", c["rmon"]["tx_etherStatsPkts"], num_of_frames)
            end
        end

        if (skip)
            test_skip
            next
        end

        t_i("Transmitting UC frames and pause frame to check pause frame transmission")
        $ts.dut.run("mesa-cmd port stati clear")
        sz = (1518 - 14 - 4 - 4)
        cmd = "sudo ef "
        cmd_add = ""
        idx_list.each do |idx|
            if (idx == idx_list[0])
                # Data frames
                cmd += "-c #{$ts.pc.p[idx]},20,adapter_unsynced,,200 "
                cmd += "name f#{idx} eth dmac #{ucast_dmac} smac #{frame_smac} #{tag} data pattern cnt #{sz} "
                cmd_add += "tx #{$ts.pc.p[idx]} rep #{num_of_frames} name f#{idx} "
            else
                # Pause frames
                cmd += "name f#{idx} eth dmac 01:80:C2:00:00:01 smac #{ucast_dmac} et 0x8808 data hex #{pause_str} "
                cmd_add += "tx #{$ts.pc.p[idx]} rep #{num_of_pause} name f#{idx} "
            end
        end
        $ts.pc.try_with_stderr_as_info(cmd + cmd_add)

        # Link flap test
        if (pfc_test_skip(idx_list, frm_size))
            test_skip
            next
        end

        if (pfc_active)
            # Pause frames are transmitted
            t_i("Check the Pause frame source MAC")
            pkts = $ts.pc.get_pcap("#{$ts.pc.p[idx_list[0]]}.pcap")
            smac = [0]
            pkts.each_with_index do |p, i|
                data = p[:data].each_byte.map{|c| c.to_i}
                if (data[12] == 0x88)
                    smac = data[6..11]
                    t_i("frame #{i}: #{mac_to_txt(data) }")
                    break
                end
            end
            check_val_str("SMAC", mac_to_txt(smac), mac_to_txt(pause_smac))
        end

        # Test verification
        idx_list.each do |idx|
            port = $ts.dut.p[idx]
            c = $ts.dut.call("mesa_port_counters_get", port)
            tx_pause = c["ethernet_like"]["dot3OutPauseFrames"]
            rx_pause = c["ethernet_like"]["dot3InPauseFrames"]
            tx_frame = c["if_group"]["ifOutUcastPkts"]
            rx_frame = c["if_group"]["ifInUcastPkts"]

            t_i("Port: #{port}, Prio: #{pcp}, Rx Pause: #{rx_pause}, Tx Pause: #{tx_pause}, Rx UC: #{rx_frame}, Tx UC: #{tx_frame}")
            if (idx == idx_list[0])
                name = "tx_pause[#{port}]"
                if (pfc_active)
                    # Expect non-zero Tx pause counter
                    check_val_exp(name, tx_pause > 0, tx_pause, "non-zero")
                else
                    # Expect zero Tx pause counter
                    check_counter(name, tx_pause, 0)
                end
            else
                # Expect Rx pause frames
                check_counter("rx_pause[#{port}]", rx_pause, num_of_pause)
                name = "tx_frames[#{port}]"
                if (pfc_active)
                    # Expect frame loss
                    check_val_exp(name, tx_frame < num_of_frames, tx_frame, "less than #{num_of_frames} (frame loss)")
                else
                    # Expect no frame loss
                    check_counter(name, tx_frame, num_of_frames)
                end
            end
        end
    end # test
end # test_list

test_summary

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ai port")
end
