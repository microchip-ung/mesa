#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_4x")

# RedBox ID and port indices are global variables
#
#   C    D
#   |    |
# +--------+
# | Switch |
# +--------+
#     | Interlink (RedBox port C)
# +--------+
# | RedBox |
# +--------+
#   |    |
#   A    B

# Global table of port A/B/C/D combinations
$rb_table = []
$rb = nil
$rb_id = nil

# Global hash for connecting two RedBoxes
$rb_pair = nil

# Global hash for connecting three RedBoxes
$rb_chain = nil

# Global PTP type
$ptp_encap = "etype"
$ptp_encap = "ipv4"
$ptp_encap = "ipv6"

# Check that two ports can be part of a RedBox
check_capabilities do
    cnt = cap_get("L2_REDBOX_CNT")
    port_rb = []
    cnt.times do |rb_id|
        cap = $ts.dut.call("mesa_rb_cap_get", rb_id)
        cap["port_list"].split(",").each do |p|
            port = p.to_i
            t_i("port #{port} -> rb_id #{rb_id}")
            port_rb[port] = rb_id
        end
    end

    # Look for a pair of neighbour RedBoxes, which can be connected
    $ts.dut.p.each_with_index do |port_a, idx_a|
        rb_a = port_rb[port_a]
        next if (rb_a == nil)
        # Look for port B with neighbour RedBox ID
        $ts.dut.p.each_with_index do |port_b, idx_b|
            rb_b = port_rb[port_b]
            next if (rb_b == nil)
            if (rb_b == (rb_a + 1))
                # Pair (A, B) found
                $rb_pair = {rb_a: rb_a, rb_b: rb_b, idx_a: idx_a, idx_b: idx_b}
                break
            end
            if (rb_a == (rb_b + 1))
                # Pair (B, A) found, swapping
                $rb_pair = {rb_a: rb_b, rb_b: rb_a, idx_a: idx_b, idx_b: idx_a}
                break
            end
        end
        if ($rb_pair != nil)
            # Look for port C and D
            $ts.dut.p.each_index do |idx|
                next if (idx == $rb_pair[:idx_a] or idx == $rb_pair[:idx_b])
                if ($rb_pair[:idx_c] == nil)
                    $rb_pair[:idx_c] = idx
                else
                    $rb_pair[:idx_d] = idx
                end
            end
            if ($rb_pair[:idx_d] != nil)
                t_i("$rb_pair: #{$rb_pair}")
                break
            end
            $rb_pair = nil
        end
    end

    # Look for a chain of three RedBoxes, which can be connected
    $ts.dut.p.each_with_index do |port_a, idx_a|
        rb_a = port_rb[port_a]
        next if (rb_a == nil)
        # Look for port B with next-neighbour RedBox ID
        $ts.dut.p.each_with_index do |port_b, idx_b|
            rb_b = port_rb[port_b]
            next if (rb_b == nil)
            if (rb_b == (rb_a + 2))
                # Pair (A, B) found
                $rb_chain = {rb_a: rb_a, rb_m: (rb_a + 1), rb_b: rb_b, idx_a: idx_a, idx_b: idx_b}
                break
            end
            if (rb_a == (rb_b + 2))
                # Pair (B, A) found, swapping
                $rb_chain = {rb_a: rb_b, rb_m: (rb_b + 1), rb_b: rb_a, idx_a: idx_b, idx_b: idx_a}
                break
            end
        end
        if ($rb_chain != nil)
            # Look for port C and D
            $ts.dut.p.each_index do |idx|
                next if (idx == $rb_chain[:idx_a] or idx == $rb_chain[:idx_b])
                if ($rb_chain[:idx_c] == nil)
                    $rb_chain[:idx_c] = idx
                else
                    $rb_chain[:idx_d] = idx
                end
            end
            # Look for port E
            port_rb.each_with_index do |rb, port|
                if (rb == ($rb_chain[:rb_a] + 1))
                    $rb_chain[:port_e] = port
                    break
                end
            end
            if ($rb_chain[:idx_d] != nil)
                t_i("$rb_chain: #{$rb_chain}")
                break
            end
            $rb_chain = nil
        end
    end

    # For each port A, look for port B/C/D
    $ts.dut.p.each_with_index do |port_a, idx_a|
        rb_id = port_rb[port_a]
        next if (rb_id == nil)
        # Look for port B with same RedBox ID
        port_rb[port_a] = nil
        $ts.dut.p.each_with_index do |port_b, idx_b|
            next if (rb_id != port_rb[port_b])
            # Found port B, look for port C and D
            port_rb[port_b] = nil
            idx_c = nil
            $ts.dut.p.each_index do |idx|
                next if (idx == idx_a or idx == idx_b)
                if (idx_c == nil)
                    idx_c = idx
                else
                    # Found port A/B/C/D, save in global table
                    $rb_table << {rb_id: rb_id,
                                  idx_a: idx_a,
                                  idx_b: idx_b,
                                  idx_c: idx_c,
                                  idx_d: idx}
                    break
                end
            end
            break
        end
    end
    assert(($rb_table.size > 0 or $rb_pair != nil or $rb_chain != nil), "RedBox with two ports or RedBox pair/chain must be present")
end

#---------- Configuration -----------------------------------------------------

test "disable-flow-control", false do
    $ts.dut.run("mesa-cmd port maxframe 1524")
    $ts.dut.run("mesa-cmd port flow control disable")
    test_sleep(1)
    dut_port_state_up($ts.dut.p)
end

# Each entry in the test table has these fields:
# - Text string printed during test
# - Configuration of RedBox and switch
# - Table of frames with forwarding properties for each port (A/B/C/D)
# - Counter exceptions (optional)
test_table =
[
    # HSR-SAN tests
    {
        txt: "port A to port B/C/D",
        cfg: {mode: "HSR_SAN"},
        tab: [{fwd: [{idx_tx: "a", hsr: {net_id: 2, lan_id: 1}},
                     {idx_rx: "b", hsr: {net_id: 2, lan_id: 1}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port A to port B/C/D - max-length",
        cfg: {mode: "HSR_SAN"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port B to port A/C/D - burst",
        cfg: {mode: "HSR_SAN"},
        tab: [{node: {mac: 0x0b}},
              {cnt: 10,
               fwd: [{idx_tx: "b", hsr: {net_id: 2, lan_id: 1}},
                     {idx_rx: "a", hsr: {net_id: 2, lan_id: 1}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
              {node: {mac: 0x0b, cmd: "get", cnt: [{port: "b", name: "rx", val: 10}]}}]
    },
    {
        txt: "port C to port A/B/D",
        cfg: {mode: "HSR_SAN", net_id: 7},
        tab: [{proxy: {mac: 0x0c}},
              {fwd: [{idx_tx: "c"},
                     {idx_rx: "a", hsr: {net_id: 7}},
                     {idx_rx: "b", hsr: {net_id: 7, lan_id: 1}},
                     {idx_rx: "d"}]},
              {proxy: {mac: 0x0c, cmd: "get", cnt: 1}}]
    },
    {
        txt: "port C to port A/B/D - max-length",
        cfg: {mode: "HSR_SAN"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "c"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {lan_id: 1}},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port D to port A/B/C - burst",
        cfg: {mode: "HSR_SAN", net_id: 7},
        tab: [{cnt: 10,
               fwd: [{idx_tx: "d"},
                     {idx_rx: "a", hsr: {net_id: 7}},
                     {idx_rx: "b", hsr: {net_id: 7, lan_id: 1}},
                     {idx_rx: "c"}]},
              {proxy: {mac: 0x0d, cmd: "get", cnt: 10}}]
    },
    {
        txt: "port D to port A/B/C - repeated burst",
        cfg: {mode: "HSR_SAN"},
        tab: [{rep: 100,
               fwd: [{idx_tx: "d"},
                     {idx_rx: "a"},
                     {idx_rx: "b"},
                     {idx_rx: "c"}]}],
        # Expect tagged counters
        cnt: [
            {port: "a", name: "tx_untagged", val: 0},
            {port: "a", name: "tx_tagged", val: 100},
            {port: "b", name: "tx_untagged", val: 0},
            {port: "b", name: "tx_tagged", val: 100}
        ]
    },
    {
        txt: "port C to port B/D - port A disabled",
        cfg: {mode: "HSR_SAN", idx_dis: "a"},
        tab: [{fwd: [{idx_tx: "c"},
                     {idx_rx: "b", hsr: {lan_id: 1}},
                     {idx_rx: "d"}]},
              {fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port D to port A/C - port B disabled",
        cfg: {mode: "HSR_SAN", idx_dis: "b"},
        tab: [{fwd: [{idx_tx: "d"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "c"}]},
              {fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "discard HSR-tagged on Interlink",
        cfg: {mode: "HSR_SAN"},
        tab: [{fwd: [{idx_tx: "c", hsr: {}},
                     {idx_rx: "d", hsr: {}}]}]
    },
    {
        txt: "discard non-HSR-tagged on LRE ports",
        cfg: {mode: "HSR_SAN"},
        tab: [{fwd: [{idx_tx: "a"}]}]
    },
    {
        txt: "VLANs, port A to port B/C",
        cfg: {mode: "HSR_SAN",
              vlan: {vid: 10, list: [{idx: "a", type: "C", uvid: 0},
                                     {idx: "c", pvid: 10, uvid: 10}]}},
        tab: [{fwd: [{idx_tx: "a", vid: 10, hsr: {}},
                     {idx_rx: "b", vid: 10, hsr: {}},
                     {idx_rx: "c"}]}]
    },
    {
        txt: "VLANs, port D to port A/B",
        cfg: {mode: "HSR_SAN", net_id: 6,
              vlan: {vid: 10, list: [{idx: "a", type: "C", uvid: 0},
                                     {idx: "d", pvid: 10, uvid: 10}]}},
        tab: [{fwd: [{idx_tx: "d"},
                     {idx_rx: "a", vid: 10, hsr: {net_id: 6}},
                     {idx_rx: "b", vid: 10, hsr: {net_id: 6, lan_id: 1}}]}]
    },
    {
        txt: "DMAC-PNT filtering on Interlink->LRE",
        cfg: {mode: "HSR_SAN"},
        tab: [
            # Learn SMAC in PNT and flush switch port
            {frm: {smac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {lan_id: 1}},
                   {idx_rx: "d"}],
             flush: "c"},
            # Send to DMAC on Interlink, expect discard on LRE
            {frm: {dmac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "d"}]}
        ]
    },
    {
        txt: "DMAC-PNT-STATIC filtering on Interlink->LRE",
        cfg: {mode: "HSR_SAN"},
        # Send to DMAC on Interlink, expect discard on LRE
        tab: [{proxy: {mac: 0xcc},
               frm: {dmac: ":cc"},
               fwd: [{idx_tx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "DMAC-PNT filtering on LRE->LRE",
        cfg: {mode: "HSR_SAN"},
        tab: [
            # Learn SMAC in PNT (and on switch port C)
            {frm: {smac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {lan_id: 1}},
                   {idx_rx: "d"}]},
            # Send to DMAC on LRE, expect discard on LRE
            {frm: {dmac: ":cc"},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "c"}]}
        ]
    },
    {
        txt: "DMAC-PNT-STATIC filtering on LRE->LRE",
        cfg: {mode: "HSR_SAN"},
        # Send to DMAC on LRE, expect discard on LRE
        tab: [{proxy: {mac: 0xcc},
               frm: {dmac: ":cc"},
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "SMAC-PNT filtering/ageing on LRE->interlink",
        cfg: {mode: "HSR_SAN", pnt_age_time: 20},
        tab: [
            # Learn SMAC in PNT
            {frm: {smac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {lan_id: 1}},
                   {idx_rx: "d"}],
             wait: 10},
            # Send from SMAC on LRE, expect discard on Interlink
            {proxy: {mac: 0xcc, cmd: "get", cnt: 1},
             frm: {smac: ":cc"},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}}],
             wait: 10},
            # Send from SMAC on LRE, expect forward on Interlink
            {proxy: {mac: 0xcc, cmd: "get", err: true},
             frm: {smac: ":cc"},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}]},
            {node: {mac: 0xcc, cmd: "get", cnt: [{port: "a", name: "rx", val: 1}]}},
        ],
        # Expect own counter on port A
        cnt: [{port: "a", name: "rx_own", val: 1}]
    },
    {
        txt: "SMAC-PNT-STATIC filtering on LRE->interlink",
        cfg: {mode: "HSR_SAN"},
        # Send from SMAC on LRE, expect discard on Interlink
        tab: [{proxy: {mac: 0xcc},
               frm: {smac: ":cc"},
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "a", hsr: {}}]}],
        # Expect own counter on port B
        cnt: [{port: "b", name: "rx_own", val: 1}]
    },
    {
        txt: "DMAC-NT-STATIC filtering on LRE->interlink",
        cfg: {mode: "HSR_SAN"},
        tab: [{node: {mac: 0xbb},
               frm: {dmac: ":bb"},
               fwd: [{idx_tx: "a", hsr:{}},
                     {idx_rx: "b", hsr: {}}]}]
    },
    {
        txt: "NT operations",
        cfg: {mode: "HSR_SAN"},
        tab: [{node: {mac: 0xbb}},
              {node: {mac: 0xbb, cmd: "get"}},
              {node: {mac: 0xba, cmd: "get", err: true}},
              {node: {mac: 0xba, cmd: "get_next", mac_next: 0xbb}},
              {node: {mac: 0xbb, cmd: "get_next", err: true}},
              {node: {mac: 0xbb, cmd: "del"}},
              {node: {mac: 0xbb, cmd: "get", err: true}},
              {node: {mac: 0x00, cmd: "get_next", err: true}}]
    },
    {
        txt: "PNT operations",
        cfg: {mode: "HSR_SAN"},
        tab: [{proxy: {mac: 0xcc}},
              {proxy: {mac: 0xcc, cmd: "get"}},
              {proxy: {mac: 0xcb, cmd: "get", err: true}},
              {proxy: {mac: 0xcb, cmd: "get_next", mac_next: 0xcc}},
              {proxy: {mac: 0xcc, cmd: "get_next", err: true}},
              {proxy: {mac: 0xcc, cmd: "del"}},
              {proxy: {mac: 0xcc, cmd: "get", err: true}},
              {proxy: {mac: 0x00, cmd: "get_next", err: true}}]
    },
    {
        txt: "BPDU Rx on LRE",
        cfg: {mode: "HSR_SAN", npi: "d", bpdu_queue: 2},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "a"},
                     {idx_rx: "d", ifh_rx: "a"}]}]
    },
    {
        txt: "BPDU Tx to LREs",
        cfg: {mode: "HSR_SAN", npi: "d"},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_tag_dis: true},
                     {idx_rx: "a"},
                     {idx_rx: "b"}]}]
    },
    {
        txt: "Supervision Rx on LRE",
        cfg: {mode: "HSR_SAN", sv: "CPU_ONLY", npi: "d", sv_queue: 3},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d", hsr: {}, ifh_rx: "a"}]},
              {frm: {dmac: "01:15:4e:00:01:ff", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d", hsr: {}, ifh_rx: "a"}]}]
    },
    {
        txt: "Supervision Discard on LRE",
        cfg: {mode: "HSR_SAN", sv: "DISCARD"},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}}]}]
    },
    {
        txt: "Supervision Discard on Interlink",
        cfg: {mode: "HSR_SAN", sv_dis: true},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "Supervision Tx to LREs",
        cfg: {mode: "HSR_SAN", npi: "d"},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_fwd: "BOTH"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {lan_id: 1}}]}]
    },
    {
        txt: "HSR-tag Tx to LRE-A",
        cfg: {mode: "HSR_SAN", npi: "d"},
        tab: [{fwd: [{idx_tx: "d", ifh_tx: "a", rb_fwd: "A", rb_tag_ptp: true, rb_seq_no: 0x6789, rb_path_id: 8},
                     {idx_rx: "a", hsr: {net_id: 4, lan_id: 0, seqn: 0x6789}}]}],
        cnt: [{port: "a", name: "tx_dupl_zero", val: 0},
              {port: "c", name: "rx_untagged", val: 0},
              {port: "c", name: "rx_tagged", val: 1}]
    },
    {
        txt: "HSR-tag Tx to LRE-B",
        cfg: {mode: "HSR_SAN", npi: "d"},
        tab: [{fwd: [{idx_tx: "d", ifh_tx: "a", rb_fwd: "B", rb_tag_ptp: true, rb_seq_no: 0x6789, rb_path_id: 9},
                     {idx_rx: "b", hsr: {net_id: 4, lan_id: 1, seqn: 0x6789}}]}],
        cnt: [{port: "b", name: "tx_dupl_zero", val: 0},
              {port: "c", name: "rx_untagged", val: 0},
              {port: "c", name: "rx_tagged", val: 1}]
    },
    {
        txt: "IGMP frame to CPU",
        cfg: {mode: "HSR_SAN", npi: "d", igmp: true, bpdu_queue: 0},
        tab: [{frm: {dmac: "01:00:5e:00:01:00", cmd: "ipv4 proto 2 data pattern cnt 20"},
               fwd: [{idx_tx: "a", hsr: {seqn: 0x6789}},
                     {idx_rx: "b", hsr: {seqn: 0x6789}},
                     {idx_rx: "d", ifh_rx: "a", ifh_seqn: 0x6789}]}]
    },
    {
        # PTP frames redirected to interlink, duplicates not discarded
        txt: "PTP untagged Ethernet Rx on LRE",
        cfg: {mode: "HSR_SAN", ptp: "ETHERNET"},
        tab: [{frm: {et: 0x88f7},
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
              {frm: {et: 0x88f7},
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
              {frm: {et: 0x88f8},
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 1}]
    },
    {
        # PTP frames redirected to interlink
        txt: "PTP tagged Ethernet Rx on LRE",
        cfg: {mode: "HSR_SAN", ptp: "ETHERNET", vid: 1},
        tab: [{frm: {et: 0x88f7},
               fwd: [{idx_tx: "a", vid: 1, hsr: {}},
                     {idx_rx: "c", vid: 1},
                     {idx_rx: "d", vid: 1}]},
              {frm: {et: 0x88f7},
               fwd: [{idx_tx: "a", vid: 2, hsr: {}},
                     {idx_rx: "b", vid: 2, hsr: {}},
                     {idx_rx: "c", vid: 2},
                     {idx_rx: "d", vid: 2}]},
              {frm: {et: 0x88f7},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 2}]
    },
    {
        # PTP frames redirected to interlink
        txt: "PTP untagged IPv4 Rx on LRE",
        cfg: {mode: "HSR_SAN", ptp: "IPV4"},
        tab: [{frm: {cmd: "ipv4 udp dport 319 data pattern cnt 18"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
              {frm: {cmd: "ipv4 udp dport 320 data pattern cnt 18"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
              {frm: {cmd: "ipv4 udp dport 321 data pattern cnt 18"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 1}]
    },
    {
        # PTP frames redirected to interlink
        txt: "PTP tagged IPv4 Rx on LRE",
        cfg: {mode: "HSR_SAN", ptp: "IPV4", vid: 1},
        tab: [{frm: {cmd: "ipv4 udp dport 319 data pattern cnt 18"},
               fwd: [{idx_tx: "a", vid: 1, hsr: {}},
                     {idx_rx: "c", vid: 1},
                     {idx_rx: "d", vid: 1}]},
              {frm: {cmd: "ipv4 udp dport 319 data pattern cnt 18"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
              {frm: {cmd: "ipv4 udp dport 319 data pattern cnt 18"},
               fwd: [{idx_tx: "a", vid: 2, hsr: {}},
                     {idx_rx: "b", vid: 2, hsr: {}},
                     {idx_rx: "c", vid: 2},
                     {idx_rx: "d", vid: 2}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 2}]
    },
    {
        # PTP frames redirected to interlink
        txt: "PTP untagged IPv6 Rx on LRE",
        cfg: {mode: "HSR_SAN", ptp: "IPV6"},
        tab: [{frm: {len: 48, cmd: "ipv6 udp dport 319"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},

             {frm: {len: 48, cmd: "ipv6 udp dport 320"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},

             {frm: {len: 48, cmd: "ipv6 udp dport 321"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 1}]
    },
    {
        # PTP frames redirected to interlink
        txt: "PTP tagged IPv6 Rx on LRE",
        cfg: {mode: "HSR_SAN", ptp: "IPV6", vid: 1},
        tab: [{frm: {len: 48, cmd: "ipv6 udp dport 320"},
               fwd: [{idx_tx: "a", vid: 1, hsr: {}},
                     {idx_rx: "c", vid: 1},
                     {idx_rx: "d", vid: 1}]},

             {frm: {len: 48, cmd: "ipv6 udp dport 320"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]},
             {frm: {len: 48, cmd: "ipv6 udp dport 320"},
               fwd: [{idx_tx: "a", vid: 2, hsr: {}},
                     {idx_rx: "b", vid: 2, hsr: {}},
                     {idx_rx: "c", vid: 2},
                     {idx_rx: "d", vid: 2}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 2}]
    },
    {
        txt: "port A/B duplicate discard towards port A/B/C/D",
        cfg: {mode: "HSR_SAN", dd_age_time: 20000},
        tab: [
            # Forward and learn default sequence number
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Discard default sequence number from port A to port B/C
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "a", hsr: {}}]},
            # Discard default sequence number from port B to port C
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "b", hsr: {}},
                   {idx_rx: "a", hsr: {}}]},
            # Discard default sequence number from port B to port A/C
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "b", hsr: {}}]},
            # Forward another sequence number
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "a", hsr: {seqn: 2}},
                   {idx_rx: "b", hsr: {seqn: 2}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Forward default sequence number again after timeout
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}]},
        ],
        # Expect duplicate counters on port A/B/C
        cnt: [
            {port: "a", name: "tx_dupl_zero", val: 0},
            {port: "a", name: "tx_dupl_one", val: 1},
            {port: "b", name: "tx_dupl_zero", val: 0},
            {port: "b", name: "tx_dupl_one", val: 1},
            {port: "c", name: "tx_dupl_zero", val: 0},
            {port: "c", name: "tx_dupl_multi", val: 1},
        ]
    },
    {
        # Refer to Laguna DOS section 8.3.3
        txt: "PTP Synchronization",
        cfg: {mode: "HSR_SAN",
              # Type 0: Sync
              # Type 1: Delay_Req
              # Type 9: Delay_Resp
              acl: [{idx_rx: "a", idx_tx: "c", type: 0, srcid: true},
                    {idx_rx: "c", idx_tx: "a", type: 1}]},
        tab: [
            # Sync frame from port A
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", src: (2 << 12)}]},
            # Sync frame from port B
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "b", hsr: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "c", src: (3 << 12)}]},
            # Delay_Req frame from port C
            {frm: {ptp: {type: "request"}},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {lan_id: 1}}]},
        ],
    },

    # PRP-SAN tests
    {
        txt: "port A to port C/D",
        cfg: {mode: "PRP_SAN"},
        tab: [{fwd: [{idx_tx: "a", prp: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port A to port C/D - max-length",
        cfg: {mode: "PRP_SAN"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "a", prp: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port B to port C/D - burst",
        cfg: {mode: "PRP_SAN"},
        tab: [{cnt: 10,
               fwd: [{idx_tx: "b", prp: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port C to port A/B/D",
        cfg: {mode: "PRP_SAN"},
        tab: [{fwd: [{idx_tx: "c"},
                     {idx_rx: "a", prp: {}},
                     {idx_rx: "b", prp: {}},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port C to port A/B/D - max-length",
        cfg: {mode: "PRP_SAN"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "c"},
                     {idx_rx: "a", prp: {}},
                     {idx_rx: "b", prp: {}},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port D to port A/B/C - burst",
        cfg: {mode: "PRP_SAN"},
        tab: [{cnt: 10,
               fwd: [{idx_tx: "d"},
                     {idx_rx: "a", prp: {}},
                     {idx_rx: "b", prp: {}},
                     {idx_rx: "c"}]}]
    },
    {
        txt: "port D to port A/B/C - repeated burst",
        cfg: {mode: "PRP_SAN"},
        tab: [{rep: 100,
               fwd: [{idx_tx: "d"},
                     {idx_rx: "a"},
                     {idx_rx: "b"},
                     {idx_rx: "c"}]}],
        # Expect tagged counters
        cnt: [
            {port: "a", name: "tx_untagged", val: 0},
            {port: "a", name: "tx_tagged", val: 100},
            {port: "b", name: "tx_untagged", val: 0},
            {port: "b", name: "tx_tagged", val: 100}
        ]
    },
    {
        txt: "port A wrong LAN",
        cfg: {mode: "PRP_SAN"},
        tab: [{fwd: [{idx_tx: "a", prp: {lan_id: 1}},
                     {idx_rx: "c", prp: {lan_id: 1}},
                     {idx_rx: "d", prp: {lan_id: 1}}]},
              {node: {mac: 0x0a, cmd: "get", type: "SAN",
                      cnt: [{port: "a", name: "rx", val: 1},
                            {port: "a", name: "rx_wrong_lan", val: 1}]}}],
        cnt: [
            {port: "a", name: "rx_wrong_lan", val: 1},
            {port: "c", name: "tx_untagged", val: 1},
            {port: "c", name: "tx_tagged", val: 0},
            {port: "c", name: "tx_dupl_zero", val: 0},
        ]
    },
    {
        txt: "port B wrong LAN",
        cfg: {mode: "PRP_SAN"},
        tab: [{fwd: [{idx_tx: "b", prp: {lan_id: 0}},
                     {idx_rx: "c", prp: {lan_id: 0}},
                     {idx_rx: "d", prp: {lan_id: 0}}]},
              {node: {mac: 0x0b, cmd: "get", type: "SAN",
                      cnt: [{port: "b", name: "rx", val: 1},
                            {port: "b", name: "rx_wrong_lan", val: 1}]}}],
        cnt: [
            {port: "b", name: "rx_wrong_lan", val: 1},
            {port: "c", name: "tx_untagged", val: 1},
            {port: "c", name: "tx_tagged", val: 0},
            {port: "c", name: "tx_dupl_zero", val: 0},
        ]
    },
    {
        txt: "forward to SAN on port A",
        cfg: {mode: "PRP_SAN", nt_age_time: 20},
        tab: [
            # Learn SAN on port A
            {frm: {smac: ":aa"},
             fwd: [{idx_tx: "a"},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Forward to SAN on port A
            {frm: {dmac: ":aa"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a"}],
             wait: 10},
            # Node timeout, forward to SAN on port A/B
            {frm: {dmac: ":aa"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", prp: {seqn: 2}},
                   {idx_rx: "b", prp: {seqn: 2}}]},
        ],
        # Expect zero counter
        cnt: [{port: "c", name: "tx_dupl_zero", val: 0}]
    },
    {
        txt: "forward to SAN on port B",
        cfg: {mode: "PRP_SAN", nt_age_time: 20},
        tab: [
            # Learn SAN on port B
            {frm: {smac: ":bb"},
             fwd: [{idx_tx: "b"},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Forward to SAN on port B
            {node: {mac: 0xbb, cmd: "get", type: "SAN", cnt: [{port: "b", name: "rx", val: 1}]},
             frm: {dmac: ":bb"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "b"}],
             wait: 10},
            # Node timeout, forward to SAN on port A/B
            {node: {mac: 0xbb, cmd: "get", err: true},
             frm: {dmac: ":bb"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", prp: {seqn: 2}},
                   {idx_rx: "b", prp: {seqn: 2}}]},
        ],
        # Expect zero counter
        cnt: [{port: "c", name: "tx_dupl_zero", val: 0}]
    },
    {
        txt: "forward to DAN on port A/B",
        cfg: {mode: "PRP_SAN", nt_age_time: 20},
        tab: [
            # Learn DAN as SAN on port A
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "a", prp: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Forward to SAN on port A
            {node: {mac: 0xab, cmd: "get", type: "SAN", cnt: [{port: "a", name: "rx", val: 1}]},
             frm: {dmac: ":ab"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a"}]},
            # Learn DAN on port B
            {frm: {smac: ":ab"},
             fwd: [{idx_tx: "b", prp: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}]},
            # Forward to DAN on port A/B
            {node: {mac: 0xab, cmd: "get", cnt: [{port: "a", name: "rx", val: 1},
                                                 {port: "b", name: "rx", val: 1}]},
             frm: {dmac: ":ab"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", prp: {seqn: 2}},
                   {idx_rx: "b", prp: {seqn: 2}}],
             wait: 10},
            # Node timeout on port A, forward to DAN on port A/B
            {node: {mac: 0xab, cmd: "get", cnt: [{port: "a", name: "rx", val: 1},
                                                 {port: "b", name: "rx", val: 1}]},
             frm: {dmac: ":ab"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", prp: {seqn: 3}},
                   {idx_rx: "b", prp: {seqn: 3}}],
             wait: 10},
            # Node timeout on port B, forward to SAN on port A/B
            {node: {mac: 0xab, cmd: "get", err: true},
             frm: {dmac: ":ab"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", prp: {seqn: 4}},
                   {idx_rx: "b", prp: {seqn: 4}}]}
        ],
    },
    {
        txt: "BPDU Rx on LRE",
        cfg: {mode: "PRP_SAN", npi: "d", bpdu_queue: 2},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "a"},
                     {idx_rx: "d", ifh_rx: "a"}]}]
    },
    {
        txt: "BPDU Tx to LREs",
        cfg: {mode: "PRP_SAN", npi: "d"},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_tag_dis: true},
                     {idx_rx: "a"},
                     {idx_rx: "b"}]}]
    },
    {
        txt: "Supervision Rx on LRE",
        cfg: {mode: "PRP_SAN", sv: "CPU_ONLY", npi: "d", sv_queue: 3},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "a", prp: {}},
                     {idx_rx: "d", prp: {}, ifh_rx: "a"}]},
              {frm: {dmac: "01:15:4e:00:01:01", et: 0x88fb},
               fwd: [{idx_tx: "a", prp: {}},
                     {idx_rx: "d", prp: {}, ifh_rx: "a"}]}]
    },
    {
        txt: "Supervision Discard on Interlink",
        cfg: {mode: "PRP_SAN", sv_dis: true},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "Supervision Tx to LREs",
        cfg: {mode: "PRP_SAN", npi: "d"},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_fwd: "BOTH"},
                     {idx_rx: "a", prp: {}},
                     {idx_rx: "b", prp: {}}]}]
    },
    {
        txt: "port A duplicate discard towards port C/D",
        cfg: {mode: "PRP_SAN", dd_age_time: 20000},
        tab: [
            # Forward and learn default sequence number
            {fwd: [{idx_tx: "a", prp: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Discard default sequence number
            {fwd: [{idx_tx: "a", prp: {}}]},
            # Discard default sequence number again
            {fwd: [{idx_tx: "a", prp: {}}]},
            # Forward another sequence number
            {fwd: [{idx_tx: "a", prp: {seqn: 2}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}],
             wait: 10},
            # Forward default sequence number again after timeout
            {fwd: [{idx_tx: "a", prp: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d"}]},
        ],
        # Expect multiple duplicate counters on port C
        cnt: [
            {port: "c", name: "tx_dupl_zero", val: 0},
            {port: "c", name: "tx_dupl_multi", val: 1},
        ]
    },
    {
        # Refer to Laguna DOS section 8.1.3
        txt: "PTP Transparent clock",
        cfg: {mode: "PRP_SAN",
              # Type 0: Sync
              # Type 1: Delay_Req
              # Type 9: Delay_Resp
              acl: [{idx_rx: "c", idx_tx: "a", type: 0},
                    {idx_rx: "a", idx_tx: "c", type: 1, srcid: true},
                    {idx_rx: "c", idx_tx: "a", type: 9, reqid: true},
                    {idx_rx: "a", idx_tx: "c", type: 0, srcid: true},
                    {idx_rx: "c", idx_tx: "a", type: 1},
                    {idx_rx: "a", idx_tx: "c", type: 9, srcid: true, reqid: true}]},
        tab: [
            # Upper Laguna, Sync frame to port A/B
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a"},
                   {idx_rx: "b"}]},
            # Upper Laguna, Delay_Req frame from port A
            {frm: {ptp: {type: "request"}},
             fwd: [{idx_tx: "a"},
                   {idx_rx: "c", src: (2 << 12)}]},
            # Upper Laguna, Delay_Req frame from port B
            {frm: {ptp: {type: "request"}},
             fwd: [{idx_tx: "b"},
                   {idx_rx: "c", src: (3 << 12)}]},
            # Upper Laguna, Delay_Resp frame to port A
            {frm: {ptp: {type: "response", req: (2 << 12)}},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", req: 0}]},
            # Upper Laguna, Delay_Resp frame to port B
            {frm: {ptp: {type: "response", req: (3 << 12)}},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "b", req: 0}]},
            # Lower Laguna, Sync frame from port A
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "a"},
                   {idx_rx: "c", src: (2 << 12)}]},
            # Lower Laguna, Sync frame from port B
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "b"},
                   {idx_rx: "c", src: (3 << 12)}]},
            # Lower Laguna, Delay_Req frame to port A/B
            {frm: {ptp: {type: "request"}},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a"},
                   {idx_rx: "b"}]},
            # Lower Laguna, Delay_Resp frame from port A
            {frm: {ptp: {type: "response"}},
             fwd: [{idx_tx: "a"},
                   {idx_rx: "c", src: (2 << 12)}]},
            # Lower Laguna, Delay_Resp frame from port A (req = 3 discarded)
            {frm: {ptp: {type: "response", req: (3 << 12)}},
             fwd: [{idx_tx: "a"}]},
            # Lower Laguna, Delay_Resp frame from port B
            {frm: {ptp: {type: "response"}},
             fwd: [{idx_tx: "b"},
                   {idx_rx: "c", src: (3 << 12)}]},
            # Lower Laguna, Delay_Resp frame from port B (req = 2 discarded)
            {frm: {ptp: {type: "response", req: (2 << 12)}},
             fwd: [{idx_tx: "b"}]},
        ],
        cnt: [
            {port: "c", name: "tx_dupl_zero", val: 0},
            {port: "c", name: "tx_untagged", val: 8}]
    },

    # HSR-PRP tests
    {
        txt: "port A to port B/C/D",
        cfg: {mode: "HSR_PRP", lan_id: 1},
        tab: [{fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", prp: {lan_id: 1}},
                     {idx_rx: "d", prp: {lan_id: 1}}]}]
    },
    {
        txt: "port A to port B/C/D - max-length",
        cfg: {mode: "HSR_PRP"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", prp: {}},
                     {idx_rx: "d", prp: {}}]}]
    },
    {
        txt: "port B to port A/C/D - burst",
        cfg: {mode: "HSR_PRP"},
        tab: [{cnt: 10,
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "c", prp: {}},
                     {idx_rx: "d", prp: {}}]}]
    },
    {
        txt: "port C to port A/B/D",
        cfg: {mode: "HSR_PRP"},
        tab: [{proxy: {mac: 0x0c, type: "DAN"},
               fwd: [{idx_tx: "c", prp: {seqn: 10}},
                     {idx_rx: "a", hsr: {seqn: 10}},
                     {idx_rx: "b", hsr: {seqn: 10}},
                     {idx_rx: "d", prp: {seqn: 10}}]}]
    },
    {
        txt: "port C to port A/B/D - max-length",
        cfg: {mode: "HSR_PRP"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "c", prp: {seqn: 7}},
                     {idx_rx: "a", hsr: {seqn: 7}},
                     {idx_rx: "b", hsr: {seqn: 7}},
                     {idx_rx: "d", prp: {seqn: 7}}]}]
    },
    {
        txt: "port D to port A/B/C - burst",
        cfg: {mode: "HSR_PRP"},
        tab: [{proxy: {mac: 0x0d, type: "DAN"},
               cnt: 10,
               fwd: [{idx_tx: "d", prp: {}},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", prp: {}}]}]
    },
    {
        txt: "port C to port A/B/D - untagged SAN",
        cfg: {mode: "HSR_PRP"},
        tab: [{fwd: [{idx_tx: "c"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "port D to port A/B/C - untagged burst",
        cfg: {mode: "HSR_PRP"},
        tab: [{cnt: 10,
               fwd: [{idx_tx: "d"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c"}]}]
    },
    {
        txt: "port D to port A/B/C - untagged repeated burst",
        cfg: {mode: "HSR_PRP"},
        tab: [{rep: 100,
               fwd: [{idx_tx: "d"},
                     {idx_rx: "a"},
                     {idx_rx: "b"},
                     {idx_rx: "c"}]}],
        # Expect tagged counters
        cnt: [
            {port: "a", name: "tx_untagged", val: 0},
            {port: "a", name: "tx_tagged", val: 100},
            {port: "b", name: "tx_untagged", val: 0},
            {port: "b", name: "tx_tagged", val: 100}
        ]
    },
    {
        txt: "discard HSR-tagged on Interlink",
        cfg: {mode: "HSR_PRP"},
        tab: [{fwd: [{idx_tx: "c", hsr: {}},
                     {idx_rx: "d", hsr: {}}]}]
    },
    {
        txt: "discard non-HSR-tagged on LRE ports",
        cfg: {mode: "HSR_PRP"},
        tab: [{fwd: [{idx_tx: "a"}]}]
    },
    {
        txt: "DMAC-PNT filtering on Interlink->LRE",
        cfg: {mode: "HSR_PRP"},
        tab: [
            # Learn SMAC in PNT and flush switch port
            {frm: {smac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "d"}],
             flush: "c"},
            # Send to DMAC on Interlink, expect discard on LRE
            {frm: {dmac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "d"}]}
        ]
    },
    {
        txt: "DMAC-PNT filtering on LRE->LRE",
        cfg: {mode: "HSR_PRP"},
        tab: [
            # Learn SMAC in PNT (and on switch port C)
            {frm: {smac: ":cc"},
             fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "d"}]},
            # Send to DMAC on LRE, expect discard on LRE
            {frm: {dmac: :":cc"},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "c", prp: {}}]}
        ]
    },
    {
        txt: "DMAC-NT-STATIC filtering on LRE->interlink",
        cfg: {mode: "HSR_PRP"},
        tab: [{node: {mac: 0xbb},
               frm: {dmac: ":bb"},
               fwd: [{idx_tx: "a", hsr:{}},
                     {idx_rx: "b", hsr: {}}]}]
    },
    {
        txt: "BPDU Rx on LRE",
        cfg: {mode: "HSR_PRP", npi: "d", bpdu_queue: 2},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "a"},
                     {idx_rx: "d", ifh_rx: "a"}]}]
    },
    {
        txt: "BPDU Tx to LREs",
        cfg: {mode: "HSR_PRP", npi: "d"},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_tag_dis: true},
                     {idx_rx: "a"},
                     {idx_rx: "b"}]}]
    },
    {
        txt: "Supervision Rx on LRE",
        cfg: {mode: "HSR_PRP", sv: "CPU_ONLY", npi: "d", sv_queue: 3},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d", hsr: {}, ifh_rx: "a"}]},
              {frm: {dmac: "01:15:4e:00:01:07", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d", hsr: {}, ifh_rx: "a"}]}]
    },
    {
        txt: "Supervision Discard on Interlink",
        cfg: {mode: "HSR_PRP", sv_dis: true},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "c"},
                     {idx_rx: "d"}]}]
    },
    {
        txt: "Supervision Tx to LREs",
        cfg: {mode: "HSR_PRP", npi: "d"},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_fwd: "BOTH"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}}]}]
    },
    {
        # PTP frames redirected to interlink, duplicates not discarded
        txt: "PTP untagged Ethernet Rx on LRE",
        cfg: {mode: "HSR_PRP", ptp: "ETHERNET"},
        tab: [{frm: {et: 0x88f7},
               fwd: [{idx_tx: "b", hsr: {}},
                     {idx_rx: "c"},
                     {idx_rx: "d"}]}],
        cnt: [{port: "c", name: "tx_dupl_zero", val: 0}]
    },
    {
        txt: "port A duplicate discard towards port B/C/D",
        cfg: {mode: "HSR_PRP", dd_age_time: 20000},
        tab: [
            # Forward and learn default sequence number
            {fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", prp: {}},
                   {idx_rx: "d", prp: {}}],
             wait: 10},
            # Discard default sequence number from port A to port B/C
            {fwd: [{idx_tx: "a", hsr: {}}]},
            # Forward another sequence number
            {fwd: [{idx_tx: "a", hsr: {seqn: 2}},
                   {idx_rx: "b", hsr: {seqn: 2}},
                   {idx_rx: "c", prp: {seqn: 2}},
                   {idx_rx: "d", prp: {seqn: 2}}],
             wait: 10},
            # Forward default sequence number again after timeout
            {fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", prp: {}},
                   {idx_rx: "d", prp: {}}]},
        ],
        # Expect duplicate counters on port B/C
        cnt: [
            {port: "b", name: "tx_dupl_zero", val: 0},
            {port: "b", name: "tx_dupl_one", val: 1},
            {port: "c", name: "tx_dupl_zero", val: 0},
            {port: "c", name: "tx_dupl_one", val: 1},
        ]
    },
    {
        txt: "port C duplicate discard towards port A/B",
        cfg: {mode: "HSR_PRP", dd_age_time: 20000},
        tab: [
            # Forward and learn default sequence number
            {proxy: {mac: 0x0c, type: "DAN"},
             fwd: [{idx_tx: "c", prp: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "d", prp: {}}],
             wait: 10},
            # Discard default sequence number from port C to port A/B
            {fwd: [{idx_tx: "c", prp: {}},
                   {idx_rx: "d", prp: {}}]},
            # Forward another sequence number
            {fwd: [{idx_tx: "c", prp: {seqn: 2}},
                   {idx_rx: "a", hsr: {seqn: 2}},
                   {idx_rx: "b", hsr: {seqn: 2}},
                   {idx_rx: "d", prp: {seqn: 2}}],
             wait: 10},
            # Forward default sequence number again after timeout
            {fwd: [{idx_tx: "c", prp: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "d", prp: {}}]},
        ],
        # Expect duplicate counters on port A/B
        cnt: [
            {port: "a", name: "tx_dupl_zero", val: 0},
            {port: "a", name: "tx_dupl_one", val: 1},
            {port: "b", name: "tx_dupl_zero", val: 0},
            {port: "b", name: "tx_dupl_one", val: 1},
        ]
    },
    {
        # Refer to Laguna DOS section 8.3.2
        txt: "PTP Synchronization",
        cfg: {mode: "HSR_PRP", ptp: ($ptp_encap == "etype" ? "ETHERNET" : $ptp_encap.upcase),
              # Type 0: Sync
              acl: [{idx_rx: "a", idx_tx: "c", type: 0, srcid: true}],
              ts: [{idx: "c", srcid: true}]},
        tab: [
            # Sync frame from port A, redirect to interlink
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "c", src: (2 << 14)}]},
            # Sync frame from port B, redirect to interlink
            {frm: {ptp: {type: "sync"}},
             fwd: [{idx_tx: "b", hsr: {}},
                   {idx_rx: "c", src: (3 << 14)}]},
        ],
        cnt: [
            {port: "c", name: "tx_dupl_zero", val: 0},
            {port: "c", name: "tx_untagged", val: 2}]
    },

    # HSR-HSR tests
    {
        txt: "port A to port B/C/D",
        cfg: {mode: "HSR_HSR"},
        tab: [{fwd: [{idx_tx: "a", hsr: {net_id: 3}},
                     {idx_rx: "b", hsr: {net_id: 3}},
                     {idx_rx: "c", hsr: {net_id: 3}},
                     {idx_rx: "d", hsr: {net_id: 3}}]}]
    },
    {
        txt: "port A to port B/C/D - max-length",
        cfg: {mode: "HSR_HSR"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", hsr: {}},
                     {idx_rx: "d", hsr: {}}]}]
    },
    {
        txt: "port C to port A/B/D",
        cfg: {mode: "HSR_HSR"},
        tab: [{fwd: [{idx_tx: "c", hsr: {net_id: 3}},
                     {idx_rx: "a", hsr: {net_id: 3}},
                     {idx_rx: "b", hsr: {net_id: 3}},
                     {idx_rx: "d", hsr: {net_id: 3}}]}]
    },
    {
        txt: "port C to port A/B/D - max-length",
        cfg: {mode: "HSR_HSR"},
        tab: [{frm: {len: 1500},
               fwd: [{idx_tx: "c", hsr: {}},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d", hsr: {}}]}]
    },
    {
        txt: "discard non-HSR-tagged on LRE ports",
        cfg: {mode: "HSR_HSR"},
        tab: [{fwd: [{idx_tx: "a"}]}]
    },
    {
        txt: "DMAC-NT-STATIC filtering on LRE->interlink",
        cfg: {mode: "HSR_HSR"},
        tab: [{node: {mac: 0xbb},
               frm: {dmac: ":bb"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}}]}]
    },
    {
        txt: "DMAC-NT-STATIC filtering disabled on LRE->interlink",
        cfg: {mode: "HSR_HSR", nt_dmac_dis: true},
        tab: [{node: {mac: 0xbb},
               frm: {dmac: ":bb"},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", hsr: {}},
                     {idx_rx: "d", hsr: {}}]}]
    },
    {
        txt: "NetId filtering/translation",
        cfg: {mode: "HSR_HSR", net_id: 4},
        tab: [
            # NetId 3 forwarded to Interlink
            {fwd: [{idx_tx: "a", hsr: {net_id: 3}},
                   {idx_rx: "b", hsr: {net_id: 3}},
                   {idx_rx: "c", hsr: {net_id: 3}},
                   {idx_rx: "d", hsr: {net_id: 3}}]},
            # NetId 4 not forwarded to Interlink
            {fwd: [{idx_tx: "a", hsr: {net_id: 4}},
                   {idx_rx: "b", hsr: {net_id: 4}}]},
            # NetId 3 translated to 4 from Interlink
            {fwd: [{idx_tx: "c", hsr: {net_id: 3}},
                   {idx_rx: "a", hsr: {net_id: 4}},
                   {idx_rx: "b", hsr: {net_id: 4}},
                   {idx_rx: "d", hsr: {net_id: 3}}]},
            # NetId 4 translated to 4 from Interlink
            {fwd: [{idx_tx: "c", hsr: {net_id: 4}},
                   {idx_rx: "a", hsr: {net_id: 4}},
                   {idx_rx: "b", hsr: {net_id: 4}},
                   {idx_rx: "d", hsr: {net_id: 4}}]},
            # NetId 0 translated to 4 from Interlink
            {fwd: [{idx_tx: "c", hsr: {}},
                   {idx_rx: "a", hsr: {net_id: 4}},
                   {idx_rx: "b", hsr: {net_id: 4}},
                   {idx_rx: "d", hsr: {}}]},
        ]
    },
    {
        txt: "BPDU Rx on LRE",
        cfg: {mode: "HSR_HSR", npi: "d", bpdu_queue: 2},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "a"},
                     {idx_rx: "d", ifh_rx: "a"}]}]
    },
    {
        txt: "BPDU Tx to LREs",
        cfg: {mode: "HSR_HSR", npi: "d"},
        tab: [{frm: {dmac: "01:80:c2:00:00:00"},
               fwd: [{idx_tx: "d", ifh_tx: "a", rb_tag_dis: true},
                     {idx_rx: "a"},
                     {idx_rx: "b"}]}]
    },
    {
        txt: "Supervision Rx on LRE",
        cfg: {mode: "HSR_HSR", sv: "CPU_COPY", npi: "d", sv_queue: 3},
        tab: [{frm: {dmac: "01:15:4e:00:01:01", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", hsr: {}},
                     {idx_rx: "d", hsr: {}, ifh_rx: "a"}]},
             {frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "c", hsr: {}},
                     {idx_rx: "d", hsr: {}, ifh_rx: "a"}]}]
    },
    {
        txt: "Supervision Forward on Interlink",
        cfg: {mode: "HSR_HSR"},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "c", hsr: {}},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}},
                     {idx_rx: "d", hsr: {}}]}]
    },
    {
        txt: "Supervision Tx to LREs",
        cfg: {mode: "HSR_HSR", npi: "d"},
        tab: [{frm: {dmac: "01:15:4e:00:01:00", et: 0x88fb},
               fwd: [{idx_tx: "d", hsr: {}, ifh_tx: "a"},
                     {idx_rx: "a", hsr: {}},
                     {idx_rx: "b", hsr: {}}]}]
    },
    {
        txt: "port A duplicate discard towards port B/C/D",
        cfg: {mode: "HSR_HSR", dd_age_time: 20000},
        tab: [
            # Forward and learn default sequence number
            {fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", hsr: {}},
                   {idx_rx: "d", hsr: {}}],
             wait: 10},
            # Discard default sequence number from port A to port B/C
            {fwd: [{idx_tx: "a", hsr: {}}]},
            # Forward another sequence number
            {fwd: [{idx_tx: "a", hsr: {seqn: 2}},
                   {idx_rx: "b", hsr: {seqn: 2}},
                   {idx_rx: "c", hsr: {seqn: 2}},
                   {idx_rx: "d", hsr: {seqn: 2}}],
             wait: 10},
            # Forward default sequence number again after timeout
            {fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", hsr: {}},
                   {idx_rx: "d", hsr: {}}]},
        ],
        # Expect duplicate counters on port B/C
        cnt: [
            {port: "b", name: "tx_dupl_zero", val: 0},
            {port: "b", name: "tx_dupl_one", val: 1},
            {port: "c", name: "tx_dupl_zero", val: 0},
            {port: "c", name: "tx_dupl_one", val: 1},
        ]
    },
    {
        txt: "port C duplicate discard towards port A/B",
        cfg: {mode: "HSR_HSR", dd_age_time: 20000},
        tab: [
            # Forward and learn default sequence number
            {fwd: [{idx_tx: "c", hsr: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "d", hsr: {}}],
             wait: 10},
            # Discard default sequence number from port C to port A/B
            {fwd: [{idx_tx: "c", hsr: {}},
                   {idx_rx: "d", hsr: {}}]},
            # Forward another sequence number
            {fwd: [{idx_tx: "c", hsr: {seqn: 2}},
                   {idx_rx: "a", hsr: {seqn: 2}},
                   {idx_rx: "b", hsr: {seqn: 2}},
                   {idx_rx: "d", hsr: {seqn: 2}}],
             wait: 10},
            # Forward default sequence number again after timeout
            {fwd: [{idx_tx: "c", hsr: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "d", hsr: {}}]},
        ],
        # Expect duplicate counters on port A/B
        cnt: [
            {port: "a", name: "tx_dupl_zero", val: 0},
            {port: "a", name: "tx_dupl_one", val: 1},
            {port: "b", name: "tx_dupl_zero", val: 0},
            {port: "b", name: "tx_dupl_one", val: 1},
        ]
    },
]

def vlan_port_conf_set(port, e)
    conf = $ts.dut.call("mesa_vlan_port_conf_get", port)
    conf["port_type"] = ("MESA_VLAN_PORT_TYPE_" + fld_get(e, :type, "UNAWARE"))
    conf["pvid"] = fld_get(e, :pvid, 1)
    conf["untagged_vid"] = fld_get(e, :uvid, 1)
    $ts.dut.call("mesa_vlan_port_conf_set", port, conf)
end

def vlan_idx_conf_set(idx, e)
    vlan_port_conf_set($ts.dut.p[idx], e)
end

def cnt_incr(c, port_name, cnt_name, incr = 1)
    if (c != nil)
        c[port_name][cnt_name] = (c[port_name][cnt_name] + incr)
    end
end

def queue_set(cfg, conf, name, fld)
    q = fld_get(cfg, fld, nil)
    if (q != nil)
        conf["queue"][q]["npi"]["enable"] = true
    end
    conf["map"][name] = (q == nil ? 0 : q)
end

def rb_idx(name)
    idx = (name == "a" ? $rb[:idx_a] :
               name == "b" ? $rb[:idx_b] :
                   name == "c" ? $rb[:idx_c] : $rb[:idx_d])
end

# Frame test
def rb_frame_test(mode, entry, exp, dupl_incr, index)
    cmd = "sudo ef"
    cmd_add = ""
    idx_list = []
    idx_tx = nil
    idx_tx_name = nil
    f = fld_get(entry, :frm, {})
    dmac = fld_get(f, :dmac, nil)
    smac = "01"
    et = fld_get(f, :et, 0xeeee)
    ptp = fld_get(f, :ptp, nil)
    add_cmd = fld_get(f, :cmd, nil)
    len = fld_get(f, :len, 46)
    fwd = fld_get(entry, :fwd, [])
    rep = fld_get(entry, :rep, 1)
    if (ptp != nil)
        dmac = "01:1b:19:00:00:00"
        if ($ptp_encap == "ipv4")
            len += 28
        elsif ($ptp_encap == "ipv6")
            len += 48
        end
    end
    port_c_done = false
    fwd.each_with_index do |e, i|
        idx_name = e[:idx_tx]
        dir = "rx"
        if (idx_name == nil)
            idx_name = e[:idx_rx]
        else
            smac = fld_get(f, :smac, ":0#{idx_name}")
            dir = "tx"
            idx_tx_name = idx_name
            idx_tx = rb_idx(idx_name)
        end
        name = " name f_#{idx_name}"
        idx = rb_idx(idx_name)
        idx_list.push(idx)
        if (index > 0)
            name += "_#{index + 1}"
        end
        bpdu = false
        if (rep == 1 or dir == "tx")
            cmd_add += " #{dir} #{$ts.pc.p[idx]}"
            if (rep > 1)
                cmd_add += " rep #{rep}"
            end
            cmd_add += name
            cmd += name
            ifh_rx = fld_get(e, :ifh_rx, nil)
            if (ifh_rx != nil)
                ifh_rx = rb_idx(ifh_rx)
                cmd += (" " + cmd_rx_ifh_push({port_idx: ifh_rx}))
                ifh_seqn = fld_get(e, :ifh_seqn, nil)
                if (ifh_seqn != nil)
                    cmd += " t-seq-no #{ifh_seqn}"
                end
            end
            ifh_tx = fld_get(e, :ifh_tx, nil)
            if (ifh_tx != nil)
                info = {}
                ifh_tx = rb_idx(ifh_tx)
                info[:dst_port] = $ts.dut.p[ifh_tx]
                rb_tag_dis = fld_get(e, :rb_tag_dis, false)
                info[:rb_tag_disable] = rb_tag_dis
                info[:rb_dd_disable] = rb_tag_dis
                rb_fwd = fld_get(e, :rb_fwd, "DEFAULT")
                info[:rb_fwd] = ("MESA_PACKET_RB_FWD_" + rb_fwd)
                rb_tag_ptp = fld_get(e, :rb_tag_ptp, false)
                info[:rb_tag_ptp] = rb_tag_ptp
                info[:rb_seq_no] = fld_get(e, :rb_seq_no)
                info[:rb_path_id] = fld_get(e, :rb_path_id)
                cmd += (" " + cmd_tx_ifh_push(info))
            end
            cmd += " eth"
            if (dmac != nil)
                cmd += " dmac #{dmac}"
                bpdu = (dmac == "01:80:c2:00:00:00")
            end
            cmd += " smac #{smac}"
            if (e.key?:vid)
                cmd += " ctag vid #{e[:vid]}"
            end
            hsr = fld_get(e, :hsr, nil)
            prp = fld_get(e, :prp, nil)
            if (hsr != nil)
                net_id = fld_get(hsr, :net_id, 0)
                lan_id = fld_get(hsr, :lan_id, 0)
                path_id = ((net_id << 1) + lan_id)
                size = fld_get(hsr, :size, len + 6 + (prp == nil ? 0 : 6))
                seqn = fld_get(hsr, :seqn, 1)
                cmd += " htag pathid #{path_id} size #{size} seqn #{seqn + index}"
            end
            if (ptp != nil)
                if ($ptp_encap != "etype")
                    cmd += " #{$ptp_encap} udp dport 320 chksum 0"
                end
                type = fld_get(ptp, :type, "?")
                cmd += " ptp-#{type}"
                req = fld_get(ptp, :req, nil)
                req = fld_get(e, :req, req)
                if (req != nil)
                    cmd += (" rpi-portNumber 0x%04x" % req)
                end
                src = fld_get(e, :src, src)
                if (src != nil)
                    cmd += (" hdr-portNumber 0x%04x" % src)
                end
                cmd += " data hex 1122"
            elsif (add_cmd != nil)
                cmd += " #{add_cmd}"
            else
                cmd += " et 0x#{et.to_s(16)} data pattern cnt #{len}"
            end
            if (prp != nil)
                seqn = fld_get(prp, :seqn, 1)
                net_id = fld_get(prp, :net_id, 5)
                lan_id = fld_get(prp, :lan_id, idx_name == "b" ? 1 : 0)
                path_id = ((net_id << 1) + lan_id)
                size = fld_get(prp, :size, len + 6)
                cmd += " prp seqn #{seqn + index} lanid #{path_id} size #{size}"
            end
        end

        # Update expected counters
        cnt = rep
        type = (bpdu ? "local" : (prp == nil and hsr == nil) ? "untagged" : "tagged")
        dd = !bpdu
        case idx_name
        when "a", "b"
            # In PRP-SAN mode, no duplicate discard towards LRE ports
            if (mode == "PRP_SAN")
                dd = false
            end
        else
            # Count RedBox port C for switch port C/D
            idx_name = "c"
            if (port_c_done)
                cnt = 0
            else
                port_c_done = true
            end
        end
        port_name = ("port_" + idx_name)
        if (dir == "tx")
            cnt_incr(exp, port_name, "rx_" + type, cnt)
        else
            cnt_incr(exp, port_name, "tx_" + type, cnt)
            cnt_incr(exp, port_name, "tx_dupl_zero", dd ? (cnt * dupl_incr) : 0)
        end
    end
    cmd += cmd_add
    $ts.dut.p.each_index do |idx|
        if (!idx_list.include?idx)
            cmd += " rx #{$ts.pc.p[idx]}"
        end
    end
    if (idx_tx != nil)
        $ts.pc.try(cmd)
    end

    flush_idx = fld_get(entry, :flush, nil)
    if (flush_idx != nil)
        # Flush switch core port
        flush_idx = rb_idx(flush_idx)
        $ts.dut.call("mesa_mac_table_port_flush", $ts.dut.p[flush_idx])
    end

    wait = fld_get(entry, :wait)
    if (wait > 0)
        # Wait a number of seconds
        test_sleep(wait)
    end
end

def check_mac(name, val, exp)
    v = mac_to_txt(val["addr"])
    e = mac_to_txt(exp[:addr])
    msg = "#{name}: #{v}, expected: #{e}"
    if (v == e)
        t_i(msg)
    else
        t_e(msg)
    end
end

def check_str(name, val, exp)
    msg = "#{name}: #{val}, expected: #{exp}"
    if (val == exp)
        t_i(msg)
    else
        t_e(msg)
    end
end

def rb_conf_set(rb_id, mode, port_a, port_b, cfg)
    conf = $ts.dut.call("mesa_rb_conf_get", rb_id)
    conf["mode"] = ("MESA_RB_MODE_" + mode)
    conf["port_a"] = port_a
    conf["port_b"] = port_b
    conf["port_c"] = fld_get(cfg, :port_c)
    conf["net_id"] = fld_get(cfg, :net_id)
    conf["lan_id"] = fld_get(cfg, :lan_id)
    conf["nt_dmac_disable"] = fld_get(cfg, :nt_dmac_dis, false)
    conf["nt_age_time"] = fld_get(cfg, :nt_age_time)
    conf["pnt_age_time"] = fld_get(cfg, :pnt_age_time)
    conf["sv"] = ("MESA_RB_SV_" + fld_get(cfg, :sv, "FORWARD"))
    conf["sv_discard"] = fld_get(cfg, :sv_dis, false)
    dd_age_time = fld_get(cfg, :dd_age_time)
    if (conf["dd_age_time"] > 1000 and dd_age_time > 1000)
        # Briefly use minimum age to flush DD table from previous test
        conf["dd_age_time"] = 1
        $ts.dut.call("mesa_rb_conf_set", rb_id, conf)
    end
    conf["dd_age_time"] = dd_age_time
    $ts.dut.call("mesa_rb_conf_set", rb_id, conf)

end

def redbox_test(t)
    cfg = t[:cfg]

    # Disable the previous RedBox configuration, if needed
    rb_id = $rb[:rb_id]
    if (rb_id != $rb_id and $rb_id != nil)
        conf = $ts.dut.call("mesa_rb_conf_get", $rb_id)
        conf["mode"] = "MESA_RB_MODE_DISABLED"
        $ts.dut.call("mesa_rb_conf_set", $rb_id, conf)
    end
    $rb_id = rb_id

    # RedBox configuration
    mode = fld_get(cfg, :mode, "DISABLED")
    rb_conf_set(rb_id, mode, $ts.dut.p[$rb[:idx_a]], $ts.dut.p[$rb[:idx_b]], cfg);
    dd_age_time = fld_get(cfg, :dd_age_time)

    # PTP configuration
    ptp = fld_get(cfg, :ptp, nil)
    if (ptp != nil)
        conf = $ts.dut.call("mesa_rb_ptp_conf_get", $rb_id)
        conf["mode"] = ("MESA_RB_PTP_MODE_" + ptp)
        conf["vid"] = fld_get(cfg, :vid)
        $ts.dut.call("mesa_rb_ptp_conf_set", $rb_id, conf)
    end

    # Timestamp configuration
    ts = fld_get(cfg, :ts, [])
    ts.each do |e|
        idx = rb_idx(fld_get(e, :idx))
        port = $ts.dut.p[idx]
        c = $ts.dut.call("mesa_ts_operation_mode_get", port)
        c["rb_srcid"] = fld_get(e, :srcid, false)
        $ts.dut.call("mesa_ts_operation_mode_set", port, c)
    end

    # Remove nodes and proxy nodes from previous tests
    $ts.dut.call("mesa_rb_node_table_clear", rb_id, "MESA_RB_CLEAR_ALL")
    $ts.dut.call("mesa_rb_proxy_node_table_clear", rb_id, "MESA_RB_CLEAR_ALL")

    # Flush MAC addresses learned previously
    $ts.dut.call("mesa_mac_table_flush")

    # VLAN configuration
    vlan = fld_get(cfg, :vlan, nil)
    vlan_idx_list = []
    if (vlan != nil)
        vid = fld_get(vlan, :vid)
        list = fld_get(vlan, :list, [])
        list.each do |e|
            idx = rb_idx(fld_get(e, :idx))
            vlan_idx_list.push(idx)
            vlan_idx_conf_set(idx, e)
        end
        $ts.dut.call("mesa_vlan_port_members_set", vid, port_idx_list_str(vlan_idx_list))
    end

    # ACE/PTP configuration
    acl = fld_get(cfg, :acl, [])
    acl.each_with_index do |ace, i|
        conf = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_" + $ptp_encap.upcase)
        conf["id"] = (i + 1)
        idx = rb_idx(ace[:idx_rx])
        conf["port_list"] = "#{$ts.dut.p[idx]}"
        frame = conf["frame"][$ptp_encap]
        if ($ptp_encap != "etype")
            proto = frame["proto"]
            proto["value"] = 17
            proto["mask"] = 0xff
        end
        ptp = frame["ptp"]
        ptp["enable"] = true
        h = ptp["header"]
        h["value"][0] = ace[:type]
        h["mask"][0] = 0xff
        a = conf["action"]
        a["port_action"] = "MESA_ACL_PORT_ACTION_FILTER"
        idx = rb_idx(ace[:idx_tx])
        a["port_list"] = "#{$ts.dut.p[idx]}"
        a["ptp_action"] = "MESA_ACL_PTP_ACTION_NONE"
        fwd = a["ptp"]["rb_fwd"]
        fwd["enable"] = true
        fwd["srcid"] = fld_get(ace, :srcid, false)
        fwd["reqid"] = fld_get(ace, :reqid, false)
        $ts.dut.call("mesa_ace_add", 0, conf)
    end

    # NPI port
    idx_npi = fld_get(cfg, :npi, nil)
    if (idx_npi != nil)
        # Map one CPU queue to NPI port
        idx_npi = rb_idx(idx_npi)
        conf = $ts.dut.call("mesa_packet_rx_conf_get")
        8.times do |q|
            conf["queue"][q]["npi"]["enable"] = false
        end
        queue_set(cfg, conf, "bpdu_queue", :bpdu_queue)
        queue_set(cfg, conf, "sv_queue", :sv_queue)
        conf["reg"]["igmp_cpu_only"] = fld_get(cfg, :igmp, false)
        $ts.dut.call("mesa_packet_rx_conf_set", conf)

        # Enable NPI port
        conf = $ts.dut.call("mesa_npi_conf_get")
        conf["enable"] = true
        conf["port_no"] = $ts.dut.p[idx_npi]
        $ts.dut.call("mesa_npi_conf_set", conf)
    end

    # Disable port
    idx_dis = fld_get(cfg, :idx_dis, nil)
    if (idx_dis != nil)
        idx_dis = rb_idx(idx_dis)
        $ts.dut.run("mesa-cmd port state #{$ts.dut.p[idx_dis] + 1} disable")
        test_sleep(5)
    end

    # Clear counters
    $ts.dut.call("mesa_rb_counters_clear", rb_id)
    exp = $ts.dut.call("mesa_rb_counters_get", rb_id)

    # Frame test
    tab = fld_get(t, :tab, [])
    tab.each do |entry|
        # Node entry
        node = fld_get(entry, :node, nil)
        if (node != nil)
            mac = fld_get(node, :mac, 0xee)
            mac = {addr: [0,0,0,0,0,mac]}
            type = ("MESA_RB_NODE_TYPE_" + fld_get(node, :type, "DAN"))
            san_a = fld_get(node, :san_a, false)
            conf = {type: type, san_a: san_a, locked: true}
            cmd = fld_get(node, :cmd, "add")
            cnt = fld_get(node, :cnt, [])
            err = fld_get(node, :err, false)
            if (cmd == "add")
                $ts.dut.call("mesa_rb_node_add", rb_id, mac, conf)
            elsif (cmd == "del")
                $ts.dut.call("mesa_rb_node_del", rb_id, mac)
            elsif (cmd == "get")
                if (err)
                    $ts.dut.try_err("mesa_rb_node_get", rb_id, mac)
                else
                    e = $ts.dut.try("mesa_rb_node_get", rb_id, mac)
                    if (e != nil)
                        check_mac("node_get", e["mac"], mac)
                        check_str("node_get", e["type"], type)
                    end
                    ["a", "b"].each do |port_name|
                        ["rx", "rx_wrong_lan"].each do |cnt_name|
                            x = 0
                            cnt.each do |c|
                                if (c[:port] == port_name and c[:name] == cnt_name)
                                    x = c[:val]
                                end
                            end
                            pname = ("port_" + port_name)
                            name = "#{pname}[#{cnt_name}]"
                            check_counter(name, e[pname]["cnt"][cnt_name], x)
                        end
                    end
                end
            elsif (cmd == "get_next")
                if (err)
                    $ts.dut.try_err("mesa_rb_node_get_next", rb_id, mac)
                else
                    e = $ts.dut.try("mesa_rb_node_get_next", rb_id, mac)
                    if (e != nil)
                        mac_next = fld_get(node, :mac_next, 0xee)
                        mac_next = {addr: [0,0,0,0,0,mac_next]}
                        check_mac("node_get_next", e["mac"], mac_next)
                    end
                end
            end
        end

        # Proxy Node entry
        proxy = fld_get(entry, :proxy, nil)
        if (proxy != nil)
            mac = fld_get(proxy, :mac, 0xee)
            mac = {addr: [0,0,0,0,0,mac]}
            type = ("MESA_RB_PROXY_NODE_TYPE_" + fld_get(proxy, :type, "SAN"))
            cmd = fld_get(proxy, :cmd, "add")
            err = fld_get(proxy, :err, false)
            if (cmd == "add")
                $ts.dut.call("mesa_rb_proxy_node_add", rb_id, mac, {type: type, locked: true})
            elsif (cmd == "del")
                $ts.dut.call("mesa_rb_proxy_node_del", rb_id, mac)
            elsif (cmd == "get")
                if (err)
                    $ts.dut.try_err("mesa_rb_proxy_node_get", rb_id, mac)
                else
                    e = $ts.dut.try("mesa_rb_proxy_node_get", rb_id, mac)
                    if (e != nil)
                        check_mac("proxy_node_get", e["mac"], mac)
                        check_str("proxy_node_get", e["type"], type)
                    end
                    x = fld_get(proxy, :cnt)
                    check_counter("rx", e["cnt"]["rx"], x)
                end
            elsif (cmd == "get_next")
                if (err)
                    $ts.dut.try_err("mesa_rb_proxy_node_get_next", rb_id, mac)
                else
                    e = $ts.dut.try("mesa_rb_proxy_node_get_next", rb_id, mac)
                    if (e != nil)
                        mac_next = fld_get(proxy, :mac_next, 0xee)
                        mac_next = {addr: [0,0,0,0,0,mac_next]}
                        check_mac("proxy_node_get_next", e["mac"], mac_next)
                    end
                end
            end
        end

        cnt = fld_get(entry, :cnt, 1)
        cnt.times do |index|
            rb_frame_test(mode, entry, exp, dd_age_time > 1000 ? 0 : 1, index)
        end
    end

    # Check RedBox counters
    cnt = fld_get(t, :cnt, [])
    cnt.each do |c|
        # Override default expected counters
        exp["port_" + c[:port]][c[:name]] = c[:val]
    end
    cnt = $ts.dut.call("mesa_rb_counters_get", rb_id)
    ["port_a", "port_b", "port_c"].each do |port_name|
        ["rx_local", "rx_untagged", "rx_tagged", "rx_wrong_lan", "rx_own",
         "tx_local", "tx_untagged", "tx_tagged",
         "tx_dupl_zero", "tx_dupl_one", "tx_dupl_multi"].each do |cnt_name|
            name = "#{port_name}[#{cnt_name}]"
            check_counter(name, cnt[port_name][cnt_name], exp[port_name][cnt_name])
        end
    end

    # Restore PTP configuration
    ptp = fld_get(cfg, :ptp, nil)
    if (ptp != nil)
        conf = $ts.dut.call("mesa_rb_ptp_conf_get", $rb_id)
        conf["mode"] = "MESA_RB_PTP_MODE_DISABLED"
        $ts.dut.call("mesa_rb_ptp_conf_set", $rb_id, conf)
    end

    # Restore VLAN port configuration
    vlan_idx_list.each do |idx|
        vlan_idx_conf_set(idx, {})
    end

    # Delete ACL
    acl.each_index do |i|
        id = (i + 1)
        cnt = $ts.dut.call("mesa_ace_counter_get", id)
        t_i("ace[#{id}]: #{cnt}")
        $ts.dut.call("mesa_ace_del", id)
    end

    # Restore NPI configuration
    if (idx_npi != nil)
        conf = $ts.dut.call("mesa_npi_conf_get")
        conf["enable"] = false
        $ts.dut.call("mesa_npi_conf_set", conf)
    end

    # Enable port again
    if (idx_dis != nil)
        $ts.dut.run("mesa-cmd port state #{$ts.dut.p[idx_dis] + 1} enable")
        test_sleep(5)
    end
end

def show_rb_ports
    ["a", "b", "c", "d"].each do |name|
        idx = rb_idx(name)
        port = $ts.dut.p[idx]
        chip_port = $ts.port_map[port]["chip_port"]
        t_i("Port #{name}: #{port}(#{chip_port}) - #{$ts.pc.p[idx]}")
    end
end

# Run all or selected test
sel = table_lookup(test_table, :sel)
$rb_table.each_with_index do |rb, rb_idx|
    # Only run on the first setup
    next if rb_idx != 0
    $rb = rb
    test_table.each do |t|
        next if (t[:sel] != sel)
        txt = ("RedBox #{$rb[:rb_id]}-#{rb_idx}: " + t[:cfg][:mode] + ", " + t[:txt])
        test txt do
            show_rb_ports
            redbox_test(t)
        end
    end
end

def vlan_conf_set(vid, port_list)
    port_list.each do |port|
        vlan_port_conf_set(port, {pvid: vid, uvid: vid})
    end
    $ts.dut.call("mesa_vlan_port_members_set", vid, port_list.join(","))
end

if $rb_pair != nil and sel == nil
    test "RedBox pair: HSR-SAN and HSR-PRP" do
        # Extract global RedBox pair
        $rb = $rb_pair
        rb_a = $rb[:rb_a]
        rb_b = $rb[:rb_b]
        idx_a = $rb[:idx_a]
        idx_b = $rb[:idx_b]
        idx_c = $rb[:idx_c]
        idx_d = $rb[:idx_d]
        port_a = $ts.dut.p[idx_a]
        port_b = $ts.dut.p[idx_b]
        port_c = $ts.dut.p[idx_c]
        port_d = $ts.dut.p[idx_d]
        port_none = 0xffffffff

        # Print setup
        show_rb_ports
        t_i("    C          D")
        t_i("    |          |")
        t_i("+------------------+")
        t_i("|      Switch      |")
        t_i("+------------------+")
        t_i("    | A        | B")
        t_i("+-------+  +-------+")
        t_i("| RB_A  |  | RB_B  |")
        t_i("|HSR-SAN|  |HSR-PRP|")
        t_i("+-------+  +-------+")
        t_i("  |   |      |   |")
        t_i("  A   +------+   B")
        t_i("")

        # Port A and C are in VLAN 1
        vlan_conf_set(1, [port_a, port_c])

        # Port B and D are in VLAN 2
        vlan_conf_set(2, [port_b, port_d])

        # Setup RedBox A
        rb_conf_set(rb_a, "HSR_SAN", port_a, port_none, {})

        # Setup RedBox B
        rb_conf_set(rb_b, "HSR_PRP", port_none, port_b, {})

        # Forwarding test
        tab = [
            {fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d", prp: {}}]},
            {fwd: [{idx_tx: "b", hsr: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "c"},
                   {idx_rx: "d", prp: {}}]},
            {fwd: [{idx_tx: "c"},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {lan_id: 1}},
                   {idx_rx: "d", prp: {}}]},
            {fwd: [{idx_tx: "d", prp: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {lan_id: 0}},
                   {idx_rx: "c"}]},
        ]
        tab.each do |entry|
            rb_frame_test("", entry, nil, 1, 0)
        end
    end
end

if $rb_chain != nil and sel == nil
    test "RedBox chain: HSR-SAN and HSR-PRP" do
        # Extract global RedBox chain
        $rb = $rb_chain
        rb_a = $rb[:rb_a]
        rb_m = $rb[:rb_m]
        rb_b = $rb[:rb_b]
        idx_a = $rb[:idx_a]
        idx_b = $rb[:idx_b]
        idx_c = $rb[:idx_c]
        idx_d = $rb[:idx_d]
        port_a = $ts.dut.p[idx_a]
        port_b = $ts.dut.p[idx_b]
        port_c = $ts.dut.p[idx_c]
        port_d = $ts.dut.p[idx_d]
        port_e = $rb[:port_e]
        port_none = 0xffffffff

        # Print setup
        show_rb_ports
        t_i("Port e: #{port_e}(#{$ts.port_map[port_e]["chip_port"]})")
        t_i("               C          D")
        t_i("               |          |")
        t_i("+-----------------------------+")
        t_i("|           Switch            |")
        t_i("+-----------------------------+")
        t_i("    | A        | E        | B")
        t_i("+-------+  +-------+  +-------+")
        t_i("| RB_A  |  | RB_M  |  | RB_B  |")
        t_i("|HSR-SAN|  |HSR-PRP|  |HSR-PRP|")
        t_i("+-------+  +-------+  +-------+")
        t_i("  |   |      |   |      |   |")
        t_i("  A   +------+   +------+   B")
        t_i("")

        # Port A is in VLAN 1 (isolated)
        vlan_conf_set(1, [port_a])

        # Port C and E are in VLAN 2
        vlan_conf_set(2, [port_c, port_e])

        # Port B and D are in VLAN 3
        vlan_conf_set(3, [port_b, port_d])

        # Setup RedBox A
        rb_conf_set(rb_a, "HSR_SAN", port_a, port_none, {})

        # Setup RedBox M: Switch port E is RedBox port C (interlink)
        rb_conf_set(rb_m, "HSR_PRP", port_none, port_none, {port_c: port_e, lan_id: 1})

        # Setup RedBox B
        rb_conf_set(rb_b, "HSR_PRP", port_none, port_b, {})

        # Forwarding test
        tab = [
            {fwd: [{idx_tx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", prp: {lan_id: 1}},
                   {idx_rx: "d", prp: {}}]},
            {fwd: [{idx_tx: "b", hsr: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "c", prp: {lan_id: 1}},
                   {idx_rx: "d", prp: {}}]},
            {fwd: [{idx_tx: "c", prp: {lan_id: 1}},
                   {idx_rx: "a", hsr: {lan_id: 1}},
                   {idx_rx: "b", hsr: {lan_id: 1}},
                   {idx_rx: "d", prp: {}}]},
            {fwd: [{idx_tx: "d", prp: {}},
                   {idx_rx: "a", hsr: {}},
                   {idx_rx: "b", hsr: {}},
                   {idx_rx: "c", prp: {lan_id: 1}}]},
        ]
        tab.each do |entry|
            rb_frame_test("", entry, nil, 1, 0)
        end
    end
end

test_summary(false)

test "dump" do
    break
    $ts.dut.run("mesa-cmd deb api ail redbox")
    #$ts.dut.run("mesa-cmd deb api ai vlan")
    #$ts.dut.run("mesa-cmd port stati pac")
    #$ts.dut.run("mesa-cmd mac dump")
end
