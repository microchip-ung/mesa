#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

# Internal traffic test on all physically looped port pairs at once.
#
# The AFI injects a few frames out of every looped port. An ACL redirect to the
# ingress port (a hairpin) then sends every frame received on a port straight
# back out of the same port, so each cable carries line rate traffic in both
# directions for the whole run, without any further injection. The number of
# AFI injections is limited (4 on Hallberg), so the ports are seeded in batches.
#
# A looped pair of 10BASE-T1S ports (MESA_PORT_INTERFACE_OA3P in mesa_port_conf_get) is
# half duplex and is not hairpinned. Each of its ports instead sends T1S_FPS frames per
# second from a slow (timed) AFI injection, which the peer receives and drops. The pair
# is checked as plain CSMA/CD. PLCA is not configured by this test.
#
# 25G pairs on DAC cables are trained first with 'mesa-cmd port kr aneg'.
#
# Success is judged from the port counters only:
#   - TX(A) == RX(B) and TX(B) == RX(A) for every pair, after the loops are broken
#   - the achieved rate is close to line rate on every full duplex port
#   - no RX error counters, no pause frames, nothing on the non-looped ports
#   - T1S ports: no excessive and no late collisions
# No PC port is used. The pairs are taken from the 'looped_ports' and
# 'looped_ports_10g' lists of the topology yaml.

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_loop_only", {}, "", "loop")

check_capabilities do
    cap_check_exit("AFI_V2")
    $loop_ports = []
    [$ts.dut.looped_port_list, $ts.dut.looped_port_list_10g].each do |list|
        $loop_ports += list if (list != nil)
    end
    assert($loop_ports.length > 1, "Looped port pairs are required")
    $loop_ports = $loop_ports.take($loop_ports.length & ~1) # Whole pairs only
end

#---------- Configuration -----------------------------------------------------

# The two settings below can be overridden from the environment when the script is run
# directly: TEST_RUN_S and TEST_FRM_LEN
$run_s   = (ENV["TEST_RUN_S"] || 60).to_i     # seconds of traffic
$frm_len = (ENV["TEST_FRM_LEN"] || 1514).to_i # frame length passed to mesa_packet_tx_frame (FCS is added by the chip)

DRAIN_S        = 1.0 # seconds to wait after the loops are broken
SEED_FRAMES    = 4   # frames injected out of each port
LINK_STABLE_S  = 3   # seconds all looped links must stay up together before the test starts
LINK_TIMEOUT_S = 60  # give up waiting for stable links after this many seconds
PRIO           = 5
OVERHEAD       = 4 + 20 # FCS + preamble + IFG, added to the frame length for line rate
ACE_BASE       = 900    # ACE IDs ACE_BASE + index

# 10BASE-T1S (half duplex) ports
T1S_IF_TYPE   = "MESA_PORT_INTERFACE_OA3P" # Interface type that marks a T1S port
T1S_FPS       = 300  # frames per second out of each T1S port (the AFI slow injection maximum)
T1S_FRM_LEN   = 124  # frame length passed to mesa_packet_tx_frame (128 bytes on the wire)
T1S_MIN_RATIO = 0.90 # warn if a T1S port sends less than this share of the injected rate

# Speed name -> bits per second
SPEED_BPS = {
    "MESA_SPEED_10M"   => 10_000_000,
    "MESA_SPEED_100M"  => 100_000_000,
    "MESA_SPEED_1G"    => 1_000_000_000,
    "MESA_SPEED_2500M" => 2_500_000_000,
    "MESA_SPEED_5G"    => 5_000_000_000,
    "MESA_SPEED_10G"   => 10_000_000_000,
    "MESA_SPEED_25G"   => 25_000_000_000
}

# Counters that must stay zero
ERR_CNTS = ["rx_etherStatsCRCAlignErrors", "rx_etherStatsFragments",
            "rx_etherStatsOversizePkts", "rx_etherStatsDropEvents"]

#---------- Helpers -----------------------------------------------------------

def counters(port)
    $ts.dut.call("mesa_port_counters_get", port)
end

def snapshot(port)
    t0 = Time.now
    c = counters(port)
    {:ts => t0 + ((Time.now - t0) / 2), :c => c}
end

def port_info(port)
    conf = $ts.dut.call("mesa_port_conf_get", port)
    {"link" => $ts.dut.call("mesa_port_state_get", port), "speed" => conf["speed"], "fdx" => conf["fdx"]}
end

# Result per looped pair. $pair_fail maps "a<->b" to the failures found for that pair, and
# $pair_done marks the pairs whose checks have run, so the final report can tell a pair that
# passed from one that was never checked. $pair_of maps a port to its pair.
$pair_fail = {}
$pair_done = {}
$pair_of   = {}
$leaked    = [] # Non-looped ports that transmitted frames

def pair_key(pair)
    "#{pair[0]}<->#{pair[1]}"
end

# Report an error for a pair. It fails the test and is listed in the pair report.
def pair_error(pair, msg)
    t_e("Pair #{pair_key(pair)}: #{msg}")
    $pair_fail[pair_key(pair)] << msg
end

# Like check_counter, and a failure is also recorded for the pair
def pair_check(pair, name, val, exp)
    check_counter(name, val, exp)
    $pair_fail[pair_key(pair)] << "#{name}: #{val}, expected: #{exp}" if (val != exp)
end

# Final conclusion: pass or fail for every looped pair, and the reasons for the failures
def pair_report(pairs)
    state = pairs.map do |pr|
        key = pair_key(pr)
        s = !$pair_fail[key].empty? ? "FAIL" : ($pair_done[key] ? "PASS" : "NOT CHECKED")
        [key, s]
    end
    cnt = Hash.new(0)
    state.each { |_, s| cnt[s] += 1 }
    t_i("=== Pair results: #{cnt["PASS"]} passed, #{cnt["FAIL"]} failed" +
        (cnt["NOT CHECKED"] > 0 ? ", #{cnt["NOT CHECKED"]} not checked" : "") + " ===")
    state.each do |key, s|
        t_i("  #{key.ljust(8)} #{s}")
        $pair_fail[key].each { |f| t_i("      #{f}") }
    end
    ["FAIL", "NOT CHECKED"].each do |s|
        keys = state.select { |_, st| st == s }.map { |k, _| k }
        t_i("#{s.capitalize} pairs: #{keys.join(", ")}") unless keys.empty?
    end
    t_i("Non-looped ports: " + ($leaked.empty? ? "no traffic" : "FAIL, ports #{$leaked.join(", ")} transmitted frames"))
end

# Train the pairs where both ports are 25G on a DAC cable. Other pairs are left alone.
# The CLI port numbers are the API port numbers + 1.
def kr_train(pairs)
    pairs.each do |a, b|
        conf = [a, b].map { |p| $ts.dut.call("mesa_port_conf_get", p) }
        next unless conf.all? { |c| c["speed"] == "MESA_SPEED_25G" &&
                                    c["serdes"]["media_type"].to_s.start_with?("MESA_SD10G_MEDIA_DAC") }
        res = $ts.dut.run_ignore("mesa-cmd port kr aneg #{a + 1},#{b + 1} all")
        pair_error([a, b], "KR training failed, exit status #{res[:res]}") if res[:res] != 0
    end
end

# Wait until all 'ports' have been up at the same time, continuously, for 'stable_s'
# seconds. A link that comes up and bounces right after (seen after a DUT boot) would
# otherwise fail the test or, worse, lose frames in the middle of it. Any port found down
# restarts the stable period. Returns the ports that were down in the last sweep (empty
# when stable), so the caller can report them.
def links_stable_wait(ports, stable_s = LINK_STABLE_S, timeout = LINK_TIMEOUT_S)
    t_start = Time.now
    t_up = nil
    down = ports
    loop do
        down = ports.reject { |p| $ts.dut.call("mesa_port_state_get", p) }
        if down.empty?
            t_up ||= Time.now
            return [] if (Time.now - t_up) >= stable_s
        else
            t_up = nil
        end
        break if (Time.now - t_start) > timeout
        sleep 0.5
    end
    down
end

# Frame sent by the AFI: multicast destination, source MAC identifies the port,
# local experimental ethertype, port number as first payload byte, then a fixed pattern.
def frame_build(port, len = $frm_len)
    frame = [0x03, 0x00, 0x00, 0x00, 0x1f, 0x01]
    frame += [0x02, 0x00, 0x00, 0x00, 0x1f, port & 0xff]
    frame += [0x88, 0xb5]
    frame << (port & 0xff)
    frame << 0 while frame.length < 15
    (frame.length...len).each { |i| frame << ((i & 1) == 0 ? 0xff : 0x00) }
    frame
end

# Capture one frame in the AFI for 'port' and return the injection ID
def afi_capture(port)
    conf = {}
    conf["port_no"] = port
    conf["prio"] = PRIO
    conf["frm_cnt"] = 1
    conf["masquerade_port_no"] = 0
    id = $ts.dut.call("mesa_afi_fast_inj_alloc", conf)

    tx_info = $ts.dut.call("mesa_packet_tx_info_init")
    tx_info["dst_port_mask"] = (1 << port)
    tx_info["cos"] = PRIO
    tx_info["afi_id"] = id
    $ts.dut.call("mesa_packet_tx_frame", tx_info, frame_build(port), $frm_len)

    conf = {}
    conf["frm_size"] = $frm_len + OVERHEAD
    $ts.dut.call("mesa_afi_fast_inj_frm_hijack", id, conf)
    id
end

# Inject SEED_FRAMES frames out of every port in 'batch' (one AFI injection each), wait until done
def afi_seed(batch, speed_bps)
    ids = {}
    begin
        batch.each { |p| ids[p] = afi_capture(p) }
        batch.each do |p|
            conf = {}
            conf["bps"] = speed_bps[p]
            conf["seq_cnt"] = SEED_FRAMES
            $ts.dut.call("mesa_afi_fast_inj_start", ids[p], conf)
        end
        # seq_cnt is the number of sequences left when the injection was started with a count
        left = nil
        20.times do
            left = batch.map { |p| $ts.dut.call("mesa_afi_fast_inj_seq_cnt_get", ids[p]).to_i }
            break if left.all? { |n| n == 0 }
            sleep 0.1
        end
        unless left.all? { |n| n == 0 }
            batch.map { |p| $pair_of[p] }.uniq.each do |pr|
                pair_error(pr, "AFI seeding of ports #{batch} did not finish, frames left #{left}")
            end
        end
    ensure
        ids.each_value do |id|
            $ts.dut.try_ignore("mesa_afi_fast_inj_stop", id)
            $ts.dut.try_ignore("mesa_afi_fast_inj_free", id)
        end
    end
end

# Capture one frame in a slow (timed) AFI injection for 'port' and start it at 'fph'
# frames per hour. Returns the injection ID.
def slow_start(port, fph)
    conf = {}
    conf["port_no"] = port
    conf["prio"] = PRIO
    conf["masquerade_port_no"] = 0
    id = $ts.dut.call("mesa_afi_slow_inj_alloc", conf)

    tx_info = $ts.dut.call("mesa_packet_tx_info_init")
    tx_info["dst_port_mask"] = (1 << port)
    tx_info["cos"] = PRIO
    tx_info["afi_id"] = id
    $ts.dut.call("mesa_packet_tx_frame", tx_info, frame_build(port, T1S_FRM_LEN), T1S_FRM_LEN)
    $ts.dut.call("mesa_afi_slow_inj_frm_hijack", id)

    conf = {}
    conf["fph"] = fph
    conf["jitter_mode"] = 0
    conf["first_frame_urgent"] = false # Spread the first frames, so the ports do not start in step
    $ts.dut.call("mesa_afi_slow_inj_start", id, conf)
    id
end

#---------- Test --------------------------------------------------------------

test "afi-loopback-test" do
    # Split the looped pairs by interface type. Full duplex pairs are hairpinned,
    # T1S pairs (half duplex) get a low rate stream.
    if_type = {}
    $loop_ports.each { |p| if_type[p] = $ts.dut.call("mesa_port_conf_get", p)["if_type"] }
    pairs = []
    t1s_pairs = []
    $loop_ports.each_slice(2) do |a, b|
        t1s_a = (if_type[a] == T1S_IF_TYPE)
        t1s_b = (if_type[b] == T1S_IF_TYPE)
        assert(t1s_a == t1s_b, "Ports #{a} (#{if_type[a]}) and #{b} (#{if_type[b]}) are looped " +
                               "together, but only one of them is a T1S port")
        (t1s_a ? t1s_pairs : pairs) << [a, b]
    end
    ports = pairs.flatten         # Full duplex ports (hairpin)
    t1s_ports = t1s_pairs.flatten # 10BASE-T1S ports (low rate stream)
    loop_all = ports + t1s_ports
    t_i("Full duplex pairs: #{pairs.map { |a, b| "#{a}<->#{b}" }.join(", ")}")
    t_i("T1S pairs: #{t1s_pairs.map { |a, b| "#{a}<->#{b}" }.join(", ")}") unless t1s_pairs.empty?

    # Every looped pair is reported at the end, also those that fail before any traffic
    all_pairs = pairs + t1s_pairs
    all_loop = loop_all
    all_pairs.each do |pr|
        $pair_fail[pair_key(pr)] = []
        pr.each { |p| $pair_of[p] = pr }
    end

    # Train the 25G DAC pairs. The wait below covers the links coming up again.
    kr_train(pairs)

    # All looped links must be up and stay up before anything is configured. A pair with
    # a link that does not come up fails, and the other pairs are still tested.
    t_link = Time.now
    down = links_stable_wait(loop_all)
    t_i("Links stable for #{LINK_STABLE_S} s after #{'%.1f' % (Time.now - t_link)} s")
    all_pairs.each do |pr|
        bad = pr & down
        unless bad.empty?
            pair_error(pr, "port #{bad.join(", ")} did not stay up for #{LINK_STABLE_S} s " +
                           "within #{LINK_TIMEOUT_S} s")
        end
    end

    # Link and speed of every port. Both ends of a pair must agree.
    speed_bps = {}
    all_pairs.each do |a, b|
        next unless $pair_fail[pair_key([a, b])].empty?
        info = {}
        [a, b].each do |p|
            info[p] = port_info(p)
            t_i("Port #{p}: link #{info[p]["link"]}, speed #{info[p]["speed"]}, fdx #{info[p]["fdx"]}")
        end
        if !(info[a]["link"] && info[b]["link"])
            pair_error([a, b], "link is down")
        elsif !([a, b].all? { |p| SPEED_BPS.key?(info[p]["speed"]) })
            pair_error([a, b], "unknown speed #{info[a]["speed"]} / #{info[b]["speed"]}")
        elsif info[a]["speed"] != info[b]["speed"]
            pair_error([a, b], "speed differs: #{info[a]["speed"]} / #{info[b]["speed"]}")
        else
            [a, b].each { |p| speed_bps[p] = SPEED_BPS[info[p]["speed"]] }
        end
    end

    # Only the usable pairs take part in the traffic
    usable = lambda { |pr| $pair_fail[pair_key(pr)].empty? }
    pairs = pairs.select(&usable)
    t1s_pairs = t1s_pairs.select(&usable)
    ports = pairs.flatten
    t1s_ports = t1s_pairs.flatten
    loop_all = ports + t1s_ports
    if loop_all.empty?
        pair_report(all_pairs)
        assert(false, "No looped pair is usable")
    end

    batch_size = cap_get("AFI_FAST_INJ_CNT")
    assert(batch_size > 0, "AFI fast injections are required")
    t_i("AFI fast injections: #{batch_size}, frames per port: #{SEED_FRAMES}, run: #{$run_s} s, " +
        "frame: #{$frm_len + 4} bytes on the wire")

    other = $ts.dut.p - all_loop

    ace_ids = []
    t1s_ids = []
    vlan_orig = {}
    learn_orig = {}
    pconf_orig = {}
    begin
        # Configure every looped port. The original settings are restored at the end.
        #  - ingress filtering: the loop ports are not VLAN members, so a frame that
        #    leaves the hairpin is dropped instead of being flooded
        #  - learning off: the frames bounce between ports and would move the station
        #  - flow control off: a pause frame would be sent to the sender, which is
        #    the same port, and stall the hairpin
        loop_all.each do |p|
            vlan_orig[p] = $ts.dut.call("mesa_vlan_port_conf_get", p)
            conf = Marshal.load(Marshal.dump(vlan_orig[p]))
            conf["ingress_filter"] = true
            $ts.dut.call("mesa_vlan_port_conf_set", p, conf)

            learn_orig[p] = $ts.dut.call("mesa_learn_port_mode_get", p)
            learn = Marshal.load(Marshal.dump(learn_orig[p]))
            learn["automatic"] = false
            $ts.dut.call("mesa_learn_port_mode_set", p, learn)

            next unless ports.include?(p) # Flow control only matters for the hairpin
            pconf_orig[p] = $ts.dut.call("mesa_port_conf_get", p)
            pconf = Marshal.load(Marshal.dump(pconf_orig[p]))
            pconf["flow_control"]["obey"] = false
            pconf["flow_control"]["generate"] = false
            $ts.dut.call("mesa_port_conf_set", p, pconf)
        end

        # Counters of all ports, looped or not
        ($ts.dut.p + loop_all).uniq.each { |p| $ts.dut.call("mesa_port_counters_clear", p) }

        # Hairpin: redirect every frame received on a port back out of the same port
        ports.each_with_index do |p, i|
            ace = $ts.dut.call("mesa_ace_init", "MESA_ACE_TYPE_ANY")
            ace["id"] = ACE_BASE + i
            ace["port_list"] = "#{p}"
            ace["action"]["port_action"] = "MESA_ACL_PORT_ACTION_REDIR"
            ace["action"]["port_list"] = "#{p}"
            $ts.dut.call("mesa_ace_add", 0, ace)
            ace_ids << ace["id"]
        end
        t_i("Hairpin ACEs added for ports #{ports}")

        # Seed the loops, in batches of the available AFI injections
        t_i("Seed #{SEED_FRAMES} frames out of every port")
        ports.each_slice(batch_size) do |batch|
            afi_seed(batch, speed_bps)
        end

        # T1S ports: a low rate stream from a slow injection, started once the hairpinned
        # ports are running, so all ports are active together in the rate window
        unless t1s_ports.empty?
            t_i("Start #{T1S_FPS} fps out of every T1S port: #{t1s_ports}")
            t1s_ports.each { |p| t1s_ids << slow_start(p, T1S_FPS * 3600) }
        end

        # Rate window per port, with a timestamp for each read
        sleep 1
        c0 = {}
        loop_all.each { |p| c0[p] = snapshot(p) }
        t_i("Running traffic for #{$run_s} s")
        sleep $run_s
        c1 = {}
        loop_all.each { |p| c1[p] = snapshot(p) }

        # Stop the T1S streams and break the loops. Without the redirect the frames
        # left in the hairpins are dropped by the ingress filtering.
        t_i("Stop the T1S streams, break the loops")
        t1s_ids.each { |id| $ts.dut.call("mesa_afi_slow_inj_stop", id) }
        ace_ids.each { |id| $ts.dut.call("mesa_ace_del", id) }
        ace_ids.clear
        sleep DRAIN_S

        final = {}
        ($ts.dut.p + loop_all).uniq.each { |p| final[p] = counters(p) }

        # Rate on each port
        ports.each do |p|
            secs = c1[p][:ts] - c0[p][:ts]
            tx = c1[p][:c]["rmon"]["tx_etherStatsPkts"].to_i - c0[p][:c]["rmon"]["tx_etherStatsPkts"].to_i
            fps = tx / secs
            line_fps = speed_bps[p].to_f / (($frm_len + OVERHEAD) * 8)
            min_util = (speed_bps[p] >= 5_000_000_000) ? 0.95 : 0.98
            util = fps / line_fps
            txt = "Port #{p}: TX #{fps.to_i} fps = #{'%.2f' % (util * 100)}% of line rate (#{line_fps.to_i} fps)"
            if (util >= min_util)
                t_i(txt)
            else
                pair_error($pair_of[p], "#{txt} (< #{(min_util * 100).to_i}%)")
            end
        end

        # T1S ports: rate against the injected rate, and collisions. The rate is only a
        # warning, a CSMA/CD segment may defer frames. Excessive and late collisions
        # lose frames and fail the test, ordinary collisions are retransmitted.
        t1s_ports.each do |p|
            secs = c1[p][:ts] - c0[p][:ts]
            tx = c1[p][:c]["rmon"]["tx_etherStatsPkts"].to_i - c0[p][:c]["rmon"]["tx_etherStatsPkts"].to_i
            fps = tx / secs
            txt = "T1S port #{p}: TX #{'%.1f' % fps} fps = #{'%.0f' % (100 * fps / T1S_FPS)}% of the injected #{T1S_FPS} fps"
            if (fps >= T1S_FPS * T1S_MIN_RATIO)
                t_i(txt)
            else
                t_i("WARNING: #{txt}, below #{(100 * T1S_MIN_RATIO).to_i}%")
            end
            el = final[p]["ethernet_like"]
            t_i("T1S port #{p}: collisions #{final[p]["rmon"]["tx_etherStatsCollisions"]}, " +
                "single #{el["dot3StatsSingleCollisionFrames"]}, multiple #{el["dot3StatsMultipleCollisionFrames"]}, " +
                "deferred #{el["dot3StatsDeferredTransmissions"]}")
            ["dot3StatsExcessiveCollisions", "dot3StatsLateCollisions"].each do |name|
                if el.key?(name)
                    pair_check($pair_of[p], "T1S port #{p} #{name}", el[name].to_i, 0)
                else
                    t_i("T1S port #{p}: #{name} is not available")
                end
            end
        end

        # Pair balance after the loops are broken. The seed is inside the loop, so the
        # counters are only equal once the frames in flight have been dropped.
        (pairs + t1s_pairs).each do |a, b|
            [[a, b], [b, a]].each do |s, d|
                tx = final[s]["rmon"]["tx_etherStatsPkts"].to_i
                rx = final[d]["rmon"]["rx_etherStatsPkts"].to_i
                t_i("Port #{s} -> #{d}: TX #{tx}, RX #{rx}")
                pair_error([a, b], "port #{s} sent nothing") if (tx == 0)
                pair_check([a, b], "Port #{s} -> #{d} lost frames", tx - rx, 0)
            end
        end

        # Errors on all looped ports, flow control on the hairpinned ports
        loop_all.each do |p|
            ERR_CNTS.each do |name|
                pair_check($pair_of[p], "Port #{p} #{name}", final[p]["rmon"][name].to_i, 0)
            end
        end
        ports.each do |p|
            pair_check($pair_of[p], "Port #{p} pause frames", final[p]["ethernet_like"]["dot3InPauseFrames"].to_i +
                                                              final[p]["ethernet_like"]["dot3OutPauseFrames"].to_i, 0)
        end

        # Nothing may leak to the other ports
        other.each do |p|
            check_counter("Port #{p} (not looped) TX frames", final[p]["rmon"]["tx_etherStatsPkts"].to_i, 0)
            $leaked << p if (final[p]["rmon"]["tx_etherStatsPkts"].to_i != 0)
        end

        # Links must still be up
        (pairs + t1s_pairs).each do |pr|
            down_now = pr.reject { |p| $ts.dut.call("mesa_port_state_get", p) }
            pair_error(pr, "port #{down_now.join(", ")} is down after the test") unless down_now.empty?
        end

        # All checks of the usable pairs have run
        (pairs + t1s_pairs).each { |pr| $pair_done[pair_key(pr)] = true }
    ensure
        t1s_ids.each do |id|
            $ts.dut.try_ignore("mesa_afi_slow_inj_stop", id)
            $ts.dut.try_ignore("mesa_afi_slow_inj_free", id)
        end
        ace_ids.each { |id| $ts.dut.try_ignore("mesa_ace_del", id) }
        vlan_orig.each { |p, c| $ts.dut.try_ignore("mesa_vlan_port_conf_set", p, c) }
        learn_orig.each { |p, m| $ts.dut.try_ignore("mesa_learn_port_mode_set", p, m) }
        pconf_orig.each { |p, c| $ts.dut.try_ignore("mesa_port_conf_set", p, c) }

        # The conclusion comes last, also when the test was aborted
        pair_report(all_pairs)
    end
end

test_summary
