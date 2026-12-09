#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'qos-lib.rb'

$ts = get_test_setup("mesa_pc_b2b_2x")

################################################
# Capability & Configuration
################################################

check_capabilities() do
    $dpl_cnt = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_DPL_CNT")
    $gce_cnt = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_TAS_GCE_CNT")
    $tas_support = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_TAS")
    assert(($tas_support == 1), "TAS not supported on this platform")
    if (($ts.dut.looped_port_list != nil) && ($ts.dut.looped_port_list.length > 1))
        loop_pair_check()
        $loop_port0 = $ts.dut.looped_port_list[0]
        $loop_port1 = $ts.dut.looped_port_list[1]
    else
        assert(false, "Two front ports must be looped")
    end
    $cap_family = $ts.dut.call("mesa_capability", "MESA_CAP_MISC_CHIP_FAMILY")
end

MESA_VID_NULL = 0
# A TAS gate is only the rate limiting factor when the port shaper can supply a
# full gate open interval from banked burst credit. Tests that measure a single
# priority behind a gate therefore raise the burst level on the ports they measure.
TAS_SHAPER_BURST_LEVEL = 36000
# All families program the port shaper burst level in whole 4 kB units, capped at
# 63 units, so a shaper can bank slightly more credit than the level asked for.
SHAPER_BURST_UNIT = 4096
SHAPER_BURST_UNIT_CNT_MAX = 63
# Max allowed spread between the number of frames transmitted from each equally gated prio
TAS_EQUAL_PRIO_TX_PERCENT = 2
PRIO_CNT = 8
OPEN_PRIO_CNT = 4
PORT_DOWN_SEC = 4
TAS_START_LEAD_SEC = 2
TAS_START_TIMEOUT_SEC = TAS_START_LEAD_SEC + 3
TAS_STOP_TIMEOUT_SEC = 3
# Long cycle time (max is < 1 s), so "TOD + 5 ms" and "next cycle boundary" differ a lot
TAS_STOP_CYCLE_TIME = 900_000_000
TAS_STOP_ITERATIONS = 3
TAS_NS_PER_SEC = 1_000_000_000
# Only one port is used, so the current list and the stop list are among the first lists
TAS_HW_LIST_SCAN = 4
# Allowed time between the TOD read and the status poll that sees the stop done
TAS_STOP_EARLY_MARGIN = 150_000_000
# The stop is done when the current list reaches its last entry, this long before the stop list base time
TAS_STOP_LAST_ENTRY_TIME = TAS_STOP_CYCLE_TIME / 2
$eg = 0
$ig = [1, 2, 3]

t_i("Test call of TAS global configuration")
$conf = $ts.dut.call("mesa_qos_tas_conf_get")
$conf["always_guard_band"] = false
$conf = $ts.dut.call("mesa_qos_tas_conf_set", $conf)

################################################
# Test Tables
################################################

test_table =
[
    {
        txt: "TAS against PTP Time Jumps - Stop",
        fun: -> (t) {
            dut_four_ports() ? time_jump_test($eg, $ig, 1, true) : test_skip()
        }
    },
    {
        txt: "TAS against PTP Time Jumps - Restart",
        fun: -> (t) {
            dut_four_ports() ? time_jump_test($eg, $ig, 2, false) : test_skip()
        }
    },
    {
        txt: "Frames Per Cycle Accuracy",
        fun: -> (t) {
            frames_per_cycle_accuracy_test()
        }
    },
    {
        txt: "Disable Pending Instance",
        fun: -> (t) {
            disable_pending_instance()
        }
    },
    {
        txt: "Max SDU Size Bigger than Frame Size",
        fun: -> (t) {
            ($cap_family == chip_family_to_id("MESA_CHIP_FAMILY_LAN966X")) ? max_sdu_bigger_than_frame_size() : test_skip()
        }
    },
    {
        txt: "Change config after setting them to minimum cycle time",
        fun: -> (t) {
            change_config_after_minimum_cycle_time()
        }
    },
    {
        txt: "Frame Preemption impact on guard band",
        fun: -> (t) {
            (dut_looped_ports() && ($cap_family != chip_family_to_id("MESA_CHIP_FAMILY_SPARX5"))) ? frame_preemption_on_guard_band() : test_skip()
        }
    },
    {
        txt: "No queue block when disabling TAS with FP enabled",
        fun: -> (t) {
            dut_looped_ports() ? no_queue_block_test() : test_skip()
        }
    },
    {
        txt: "QOS TAS Equal Interval 3 Prio 1 Port Test",
        fun: -> (t) {
            dut_four_ports() ? qos_tas_equal_interval_3_prio_1_port_test($eg, $ig) : test_skip()
        }
    },
    {
        txt: "Equal Interval 1 Prio 3 Port Test",
        fun: -> (t) {
            dut_four_ports() ? equal_interval_1_prio_3_port_test() : test_skip()
        }
    },
    {
        txt: "Equal Interval GCL Reconfig Test",
        fun: -> (t) {
            dut_four_ports() ? equal_interval_gcl_reconfig_test() : test_skip()
        }
    },
    {
        txt: "TAS in Domain 1 Test",
        fun: -> (t) {
            dut_four_ports() ? tas_in_domain_1_test($eg, $ig) : test_skip()
        }
    },
    {
        txt: "TAS stop aligned to current list cycle",
        fun: -> (t) {
            stop_cycle_align_test()
        }
    },
    {
        txt: "TAS schedule kept after port down/up",
        fun: -> (t) {
            port_down_up_test(0, 1)
        }
    },
]

################################################
# General/Helper Functions
################################################

def dut_four_ports
    return ($ts.dut.port_list.length == 4)
end

def dut_looped_ports
    return (($ts.dut.looped_port_list != nil) && ($ts.dut.looped_port_list.length > 1))
end

def set_tsn_domain(domain)
    t_i("Set the TAS TOD Domain to #{domain}")
    ts_conf = $ts.dut.call("mesa_ts_conf_get")
    ts_conf["tsn_domain"] = domain
    $ts.dut.call("mesa_ts_conf_set", ts_conf)
end

def tas_port_list
    port_list = $ts.dut.port_list
    port_list = port_list + $ts.dut.looped_port_list.take(2) if (dut_looped_ports())
    return port_list
end

def tas_base_seconds(tod)
    return (tod["seconds"] + TAS_START_LEAD_SEC + 1)
end

def gcl_pending_wait(port, timeout)
    deadline = Time.now + timeout
    loop do
        status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
        return status if (status["config_pending"] == false)
        if (Time.now > deadline)
            t_e("GCL on port #{port} still config_pending after #{timeout} sec")
            return status
        end
        sleep(0.2)
    end
end

def gcl_cycle_check(port, prio_list)
    seen = []
    40.times do
        status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
        open = status["gate_open"].each_index.select {|i| status["gate_open"][i]}
        seen |= open if (open.length == 1)
        return if ((prio_list - seen).empty?)
    end
    t_e("GCL on port #{port} is not cycling. Prio #{seen.sort} seen open, expected #{prio_list}")
end

def burst_check(ig, eg, pcp, size, cnt)
    port = $ts.dut.p[eg]
    before = $ts.dut.call("mesa_port_counters_get", port)["rmon"]["tx_etherStatsPkts"]
    $ts.pc.run("sudo ef tx #{$ts.pc.p[ig]} rep #{cnt} eth dmac 00:00:00:00:01:01 smac 00:00:00:00:01:10 ctag vid 0 pcp #{pcp} data pattern cnt #{size - (6+6+4+2+4)}")
    sleep(0.5)
    tx = $ts.dut.call("mesa_port_counters_get", port)["rmon"]["tx_etherStatsPkts"] - before
    t_i("Burst of #{cnt} pcp #{pcp} frames, port #{port} transmitted #{tx}")
    t_e("Port #{port} transmitted #{tx} of a #{cnt} frame burst, the queue is blocked") if (tx < cnt)
end

# Expected egress rate for a single priority gated open for interval of every
# cycle, limited by the shaper on port unless it can supply a full interval.
def gate_erate_get(port, interval, cycle)
    shaper = $ts.dut.call("mesa_qos_port_conf_get", port)["shaper"]
    burst_cnt = [(shaper["level"] + SHAPER_BURST_UNIT - 1) / SHAPER_BURST_UNIT, SHAPER_BURST_UNIT_CNT_MAX].min
    shaper_bits = (burst_cnt * SHAPER_BURST_UNIT * 8) + ((shaper["rate"] * 1000 * interval) / 1_000_000_000)
    line_bits = interval    # One bit takes one nano sec to transmit at 1G
    return (([shaper_bits, line_bits].min * 1_000_000_000) / cycle)
end

# The gate opens for the same interval per prio, so the DUT must transmit the same number of frames from each.
# Reads the DUT counters, an even split here with an uneven pcap means the capture lost frames
def check_equal_prio_tx(counters, eg, prio_list)
    return if (counters == nil)
    tx = prio_list.map {|prio| counters[:prio_tx][eg].fetch(prio, 0)}
    return if (tx.min <= 0)     # No prio counters on this family, nothing to compare

    spread = ((tx.max - tx.min) * 100.0) / tx.max
    t_i("Egress port #{eg} prio #{prio_list} transmitted #{tx}. Spread #{'%.2f' % spread} %")
    if (spread > TAS_EQUAL_PRIO_TX_PERCENT)
        t_e("Uneven prio tx from the gate. Spread #{'%.2f' % spread} % is above #{TAS_EQUAL_PRIO_TX_PERCENT} %  tx #{tx}")
    end
end

# Report TAS lists that are active in HW but not owned by any port in the driver SW state
def tas_zombie_check(where)
    return if ($cap_family != chip_family_to_id("MESA_CHIP_FAMILY_SPARX5"))
    out = $ts.dut.run("mesa-cmd deb api cil qos action 7")[:out]
    sw = []
    hw = {}
    section = nil
    cur = nil
    out.each_line do |l|
        section = :sw if (l.start_with?("GCLs allocated:"))
        section = :hw if (l.start_with?("GCL register configuration:"))
        f = l.split
        if ((section == :sw) && (f.length >= 4) && (f[0] =~ /^\d+$/) && (f[3] =~ /^\d+$/))
            sw << f[3].to_i
        elsif ((section == :sw) && (f[0] =~ /^(trunk|next)$/) && (f[1] =~ /^\d+$/))
            sw << f[1].to_i
        elsif ((section == :hw) && (l =~ /^GCL Index: (\d+)/))
            cur = $1.to_i
            hw[cur] = "?"
        elsif ((section == :hw) && cur && (l =~ /LIST_STATE: (\S+)/))
            hw[cur] = $1
        end
    end
    zombies = hw.keys - sw
    t_i("TAS lists after #{where}: SW #{sw.uniq.sort} HW #{hw}")
    t_e("TAS zombie list(s) #{zombies} after #{where}: active in HW, free in SW") if (zombies.length > 0)
    return zombies
end

def tas_ts_to_ns(ts)
    return ((ts["sec_msb"].to_i << 32) + ts["seconds"].to_i) * TAS_NS_PER_SEC + ts["nanoseconds"].to_i
end

def tas_tod_ns
    return tas_ts_to_ns($ts.dut.call("mesa_ts_timeofday_get")[0])
end

# Parse the TAS register dump into list_idx => {state:, obsolete:, base_ns:}
# Without list_idx only non-ADMIN lists are printed, with list_idx that list is printed in any state
def tas_hw_lists_get(list_idx = nil)
    action = (list_idx == nil) ? "7" : "7#{list_idx}"
    out = $ts.dut.run("mesa-cmd deb api ci qos action #{action}")[:out]
    lists = {}
    cur = nil
    sec = 0
    out.each_line do |line|
        if (line =~ /GCL Index:\s*(\d+)/)
            cur = $1.to_i
            lists[cur] = {}
        elsif (cur != nil)
            if (line =~ /BASE_TIME_NSEC:\s*(\d+)/)
                lists[cur][:nsec] = $1.to_i
            elsif (line =~ /BASE_TIME_SEC_LSB:\s*(\d+)/)
                sec = $1.to_i
            elsif (line =~ /BASE_TIME_SEC_MSB:\s*(\d+)/)
                lists[cur][:base_ns] = (($1.to_i << 32) + sec) * TAS_NS_PER_SEC + lists[cur][:nsec].to_i
            elsif (line =~ /OBSOLETE_IDX:\s*(\d+)/)
                lists[cur][:obsolete] = $1.to_i
            elsif (line =~ /LIST_STATE:\s*(\w+)/)
                lists[cur][:state] = $1
            end
        end
    end
    return lists
end

def tas_reset
    tas_port_list().each do |port|
        conf = $ts.dut.call("mesa_qos_tas_port_conf_get", port)
        next if ((conf["gate_enabled"] == false) && (conf["config_change"] == false))
        t_i("TAS reset: stop gate on port #{port}")
        conf["gate_enabled"] = false
        conf["config_change"] = false
        $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)
    end

    tas_port_list().each {|port| gcl_pending_wait(port, TAS_STOP_TIMEOUT_SEC)}

    if (cap_get("QOS_FRAME_PREEMPTION") > 0)
        tas_port_list().each do |port|
            fp = $ts.dut.call("mesa_qos_fp_port_conf_get", port)
            next if ((fp["enable_tx"] == false) && (fp["admin_status"].include?(true) == false))
            t_i("TAS reset: disable frame preemption on port #{port}")
            fp["admin_status"].each_index {|i| fp["admin_status"][i] = false}
            fp["enable_tx"] = false
            $ts.dut.call("mesa_qos_fp_port_conf_set", port, fp)
        end
    end

    set_tsn_domain(0)
rescue => e
    t_e("TAS reset failed: #{e}")
end

def port_shaper_set(port_list, rate, level)
    t_i("Set port shaper on #{port_list} to rate #{rate} level #{level}")
    previous = {}
    port_list.each do |port|
        conf = $ts.dut.call("mesa_qos_port_conf_get", port)
        previous[port] = [conf["shaper"]["rate"], conf["shaper"]["level"]]
        conf["shaper"]["rate"] = rate
        conf["shaper"]["level"] = level
        $ts.dut.call("mesa_qos_port_conf_set", port, conf)
    end
    return previous
end

def port_shaper_restore(previous)
    previous.each do |port, shaper|
        conf = $ts.dut.call("mesa_qos_port_conf_get", port)
        conf["shaper"]["rate"] = shaper[0]
        conf["shaper"]["level"] = shaper[1]
        $ts.dut.call("mesa_qos_port_conf_set", port, conf)
    end
end

# Record all output from DUT background jobs (e.g. "api" = mesa-demo) as it is
# written to the log, so driver error traces can be checked by the test
$bg_output = ""
alias xml_tag_orig xml_tag
def xml_tag(tag, body = nil, attr = nil)
    $bg_output += body + "\n" if (((tag == "bg_stdout") || (tag == "bg_stderr")) && body)
    xml_tag_orig(tag, body, attr)
end

def api_output
    return $bg_output
end

# Run a port command on the DUT and fail if the driver reported a port flush timeout
def port_cmd_run(cmd)
    start = api_output().length
    $ts.dut.run(cmd)
    new_out = api_output()[start..-1] || ""
    if (new_out.include?("Flush timeout"))
        t_e("Port flush timeout reported by the driver during '#{cmd}'")
    end
    if (new_out.include?("mesa_port_conf_set") && new_out.include?("failed"))
        t_e("mesa_port_conf_set failed during '#{cmd}'")
    end
end

def start_gcl(conf, eg, ig, frame_size, cycle_time, domain, measure)
    t_i("*************Start GCL")
    tod = $ts.dut.call("mesa_ts_domain_timeofday_get", domain)
    conf["base_time"]["nanoseconds"] = 0
    conf["base_time"]["seconds"] = tas_base_seconds(tod[0])
    conf["gate_enabled"] = true
    conf["config_change"] = true
    begin
        $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)
    ensure
        tas_zombie_check("start GCL base #{conf["base_time"]["seconds"]}")
    end

    base_time_seconds = conf["base_time"]["seconds"]

    t_i("Check GCL is pending")
    status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
    t_e("GCL unexpected config_pending = #{status["config_pending"]}") if (status["config_pending"] != true)

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)
    tas_zombie_check("GCL started")

    if (!measure)
        gcl_cycle_check($ts.dut.p[eg], [0,3,7])
        return base_time_seconds
    end

    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    erate = (DUT_TEST_RATE*1000)/3
    counters = check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, erate: [erate,erate,erate], etolerance: [5,5,5],
        with_pre_tx: true, pcp: [0,3,7], cycle_time: [cycle_time,cycle_time,cycle_time]
    })
    check_equal_prio_tx(counters, eg, [0,3,7])

    return base_time_seconds
end

def stop_gcl(conf, eg)
    t_i("*************Stop GCL")
    conf["gate_enabled"] = false
    conf["config_change"] = false
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to stop")
    gcl_pending_wait($ts.dut.p[eg], TAS_STOP_TIMEOUT_SEC)
    tas_zombie_check("GCL stopped")
end

################################################
# Test Section
################################################

test "conf" do
    t_i("Testing correct config")
    if ($ts.dut.port_list.length == 4)
        t_i("Only forward on relevant ports ")
        port_list = "#{$ts.dut.port_list[0]},#{$ts.dut.port_list[1]},#{$ts.dut.port_list[2]},#{$ts.dut.port_list[3]}"
        $ts.dut.call("mesa_vlan_port_members_set", 1, port_list)
    end

    port_list = tas_port_list()
    t_i("Configure all ports to disable flow control")
    $ts.dut.run("mesa-cmd port flow control #{port_list.map {|i| i + 1}.join(",")} disable")
    mode_list = port_list.select {|i| $ts.dut.call("mesa_port_conf_get", i)["if_type"] != "MESA_PORT_INTERFACE_INTERNAL_T1"}
    $ts.dut.run("mesa-cmd port mode #{mode_list.map {|i| i + 1}.join(",")} 1000fdx") if (mode_list.length > 0)

    t_i("Configure all ports to C tag aware.  port_list #{port_list}")
    port_list.each do |i|
        t_i("Configure all ports to C tag aware")
        conf = $ts.dut.call("mesa_vlan_port_conf_get", i)
        conf["port_type"] = "MESA_VLAN_PORT_TYPE_C"
        conf["untagged_vid"] = MESA_VID_NULL
        $ts.dut.call("mesa_vlan_port_conf_set", i, conf)

        t_i("Configure ingress prio classification and prio and dpl mapping to 1:1")
        t_i("Configure egress prio and dpl tagging to mapped. Also enable port shaper to assure queues are never emptied")
        conf = $ts.dut.call("mesa_qos_port_conf_get", i)
        conf["tag"]["class_enable"] = true
        conf["tag"]["remark_mode"] = "MESA_TAG_REMARK_MODE_MAPPED"
        conf["tag"]["pcp_dei_map"][0][0]["prio"] = 0
        conf["tag"]["pcp_dei_map"][0][0]["dpl"] = 0
        conf["tag"]["pcp_dei_map"][0][1]["prio"] = 0
        conf["tag"]["pcp_dei_map"][0][1]["dpl"] = 1
        conf["tag"]["pcp_dei_map"][1][0]["prio"] = 1
        conf["tag"]["pcp_dei_map"][1][0]["dpl"] = 0
        conf["tag"]["pcp_dei_map"][1][1]["prio"] = 1
        conf["tag"]["pcp_dei_map"][1][1]["dpl"] = 1
        conf["default_prio"] = (i < 8) ? i : 7
        conf["default_dpl"] = 0
        conf["shaper"]["level"] = 10000    # Shaper must have "large" burst size level in order to shape correctly at "high" rates
        conf["shaper"]["rate"] = DUT_TEST_RATE
        conf["shaper"]["mode"] = "MESA_SHAPER_MODE_LINE"
        $ts.dut.call("mesa_qos_port_conf_set", i, conf)

        t_i("Configure egress prio and dpl mapping to 1:1")
        dconf = $ts.dut.call("mesa_qos_port_dpl_conf_get", i, $dpl_cnt)
        dconf[0]["pcp"] = [0,1,2,3,4,5,6,7]
        dconf[0]["dei"] = [0,0,0,0,0,0,0,0]
        dconf[1]["pcp"] = [0,1,2,3,4,5,6,7]
        dconf[1]["dei"] = [1,1,1,1,1,1,1,1]
        $ts.dut.call("mesa_qos_port_dpl_conf_set", i, $dpl_cnt, dconf)
    end
    sleep 5
    dut_port_state_up(port_list)
end

def time_jump_test(eg, ig, domain, stop_before_restart)
    # Based on JIRA MESA-977
    frame_size = 1000
    frame_tx_time_nano = (frame_size+20)*8    # One bit takes one nano sec to transmit at 1G
    frame_tx_interval_count = 1000            # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano
    cycle_time = 3*time_interval

    set_tsn_domain(domain)

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,false,false,false,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,true,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,true],
            "time_interval":time_interval}]

    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 3, gcl)

    t_i("Get TOD of domain #{domain}")
    tod = $ts.dut.call("mesa_ts_domain_timeofday_get", domain)
    tod[0]["seconds"] = 100_000
    tod[0]["nanoseconds"] = 555_555
    $ts.dut.call("mesa_ts_domain_timeofday_set", domain, tod[0])

    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"][0] = frame_size + (frame_size/2)
    conf["max_sdu"][3] = frame_size + (frame_size/2)
    conf["max_sdu"][7] = frame_size + (frame_size/2)
    conf["ot"] = false
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = cycle_time
    conf["cycle_time_ext"] = 256
    conf["base_time"]["sec_msb"] = 0

    base_time_seconds = start_gcl(conf, eg, ig, frame_size, cycle_time, domain, true)

    time_jumps =
    [
        {txt: "back in time before current base time",               min_tod: 0, sec: -> (base, now) {base - 10}},
        {txt: "back in time after base time but before current TOD", min_tod: 3, sec: -> (base, now) {base + 1}},
        {txt: "after current TOD",                                   min_tod: 0, sec: -> (base, now) {now + 10}},
    ]

    time_jumps.each_with_index do |jump, idx|
        tod = $ts.dut.call("mesa_ts_domain_timeofday_get", domain)
        wait = base_time_seconds + jump[:min_tod] - tod[0]["seconds"]
        sleep(wait) if (wait > 0)

        t_i("*************Set TOD #{jump[:txt]}")
        tod = $ts.dut.call("mesa_ts_domain_timeofday_get", domain)
        tod[0]["seconds"] = jump[:sec].call(base_time_seconds, tod[0]["seconds"])
        $ts.dut.call("mesa_ts_domain_timeofday_set", domain, tod[0])

        sleep 1
        tas_zombie_check("TOD jump #{jump[:txt]}")

        stop_gcl(conf, eg) if (stop_before_restart)

        base_time_seconds = start_gcl(conf, eg, ig, frame_size, cycle_time, domain, (idx == (time_jumps.length - 1)))
    end

    stop_gcl(conf, eg)
end

def frames_per_cycle_accuracy_test
    # Based on JIRA MESA-1013
    eg = 0
    ig = [1]
    frame_size = 1230
    max_sdu = 1250
    cycle_time = 1000000
    # In each cycle 10 frames are transmitted.
    # One cycle is 1 us, so in one second 10.000 frames is transmitted
    frame_rate = 10000

    set_tsn_domain(0)

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,true],
            "time_interval":900000},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,true,true,true,true,true,true,false],
            "time_interval":100000}]

    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 2, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Start GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"].each_index {|i| conf["max_sdu"][i] = max_sdu}
    conf["gate_enabled"] = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = cycle_time
    conf["cycle_time_ext"] = 256
    conf["base_time"]["nanoseconds"] = 0
    conf["base_time"]["seconds"] = TAS_START_LEAD_SEC
    conf["base_time"]["sec_msb"] = 0
    conf["gate_enabled"] = true
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Check GCL is pending")
    conf = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
    if (conf["config_pending"] != true)
        t_e("GCL unexpected config_pending = #{conf["config_pending"]}")
    end

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)

    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ctag vid 0 ipv4 dscp 0")

    check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, frame_rate: true, erate: [frame_rate], etolerance: [5],
        with_pre_tx: true, pcp: [4]
    })

    t_i("Stop GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to stop")
    gcl_pending_wait($ts.dut.p[eg], TAS_STOP_TIMEOUT_SEC)
end

def disable_pending_instance
    # Based on JIRA MESA-899
    eg = 0
    ig = [1]

    set_tsn_domain(0)

    t_i("Stop GCL even though no is active")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = false
    conf["config_change"] = false
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to stop")
    gcl_pending_wait($ts.dut.p[eg], TAS_STOP_TIMEOUT_SEC)

    t_i("Create GCL gce_cnt #{$gce_cnt}")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,true,true,true,true,true,true,true],
            "time_interval":10000},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,true,true,true,true,true,true,true],
            "time_interval":1000}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 2, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Start GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = 20000
    conf["cycle_time_ext"] = 256
    conf["base_time"]["nanoseconds"] = 0
    conf["base_time"]["seconds"] = 3
    conf["base_time"]["sec_msb"] = 0
    conf["gate_enabled"] = true
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    pending = true
    for i in 1..60
        status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
        if (status["config_pending"] == false)
            pending = false
            break;
        end
        sleep 0.1
    end
    if (pending == true)
        t_e("Pending never cleared after stop GCL")
    end
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    if (tod[0]["seconds"] != 3)
        t_e ("TOD is not as expected #{tod[0]["seconds"]}")
    end

    t_i("Start new GCL to take over")
    conf["base_time"]["seconds"] = 5
    # This is the gap between the two lists but it is less than cycle_time_ext so no extension happens
    conf["base_time"]["nanoseconds"] = 150
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    pending = true
    for i in 1..60
        status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
        if (status["config_pending"] == false)
            pending = false
            break;
        end
        sleep 0.1
    end
    if (pending == true)
        t_e("Pending never cleared after stop GCL")
    end
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    if (tod[0]["seconds"] != 5)
        t_e ("TOD is not as expected #{tod[0]["seconds"]}")
    end

    t_i("Stop GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = false
    conf["config_change"] = false
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    pending = true
    for i in 1..60
        status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
        if (status["config_pending"] == false)
            pending = false
            break;
        end
        sleep 0.1
    end
    if (pending == true)
        t_e("Pending never cleared after stop GCL")
    end

    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)
end

def max_sdu_bigger_than_frame_size
    # Based on JIRA MESA-898
    eg = 0
    ig = [1]

    frame_size = 500
    frame_tx_time_nano = (frame_size+20)*8    # One bit takes one nano sec to transmit at 1G
    frame_tx_interval_count = 1000            # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano
    cycle_time = 3*time_interval

    set_tsn_domain(0)

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,false,false,false,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,true,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,true],
            "time_interval":time_interval}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 3, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Start GCL with max SDU size smaller than the frame size")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"][0] = frame_size - 50
    conf["max_sdu"][3] = frame_size - 50
    conf["max_sdu"][7] = frame_size - 50
    conf["gate_enabled"] = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = cycle_time
    conf["cycle_time_ext"] = 256
    conf["base_time"]["nanoseconds"] = 0
    conf["base_time"]["seconds"] = TAS_START_LEAD_SEC
    conf["base_time"]["sec_msb"] = 0
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)

    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    t_i "Measure that no frames are transmitted due to frame size too big"
    erate = 0
    check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, erate: [erate], etolerance: [5], with_pre_tx: true,
        pcp: [3], cycle_time: [cycle_time]
    })

    t_i("Stop GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to stop")
    gcl_pending_wait($ts.dut.p[eg], TAS_STOP_TIMEOUT_SEC)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")

    t_i("Start GCL with max SDU size bigger than the frame size")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"][0] = frame_size + (frame_size/2)
    conf["max_sdu"][3] = frame_size + (frame_size/2)
    conf["max_sdu"][7] = frame_size + (frame_size/2)
    conf["gate_enabled"] = true
    conf["base_time"]["seconds"] = tas_base_seconds(tod[0])
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)

    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    # pcp 3 only owns one of the three intervals, so the shaper is idle two thirds of the cycle
    erate = gate_erate_get($ts.dut.p[eg], time_interval, cycle_time)
    check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, erate: [erate], etolerance: [5], with_pre_tx: true,
        pcp: [3], cycle_time: [cycle_time]
    })

    t_i("Stop GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)
end

def change_config_after_minimum_cycle_time
    # Based on JIRA APPL-3396
    eg = 0

    set_tsn_domain(0)

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,true,true,true,false,false,false,false],
            "time_interval":128},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,true,true,true,true],
            "time_interval":128}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 2, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Start GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"][0] = 64
    conf["max_sdu"][3] = 64
    conf["max_sdu"][7] = 64
    conf["gate_enabled"] = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = 256
    conf["cycle_time_ext"] = 256
    conf["base_time"]["nanoseconds"] = 303697500
    conf["base_time"]["seconds"] = TAS_START_LEAD_SEC
    conf["base_time"]["sec_msb"] = 0
    conf["gate_enabled"] = true
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Check GCL is pending")
    status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
    if (status["config_pending"] != true)
        t_e("GCL unexpected config_pending = #{status["config_pending"]}")
    end

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)

    t_i("Start GCL again")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    conf["base_time"]["seconds"] = tas_base_seconds(tod[0])
    conf["base_time"]["nanoseconds"] += 128    #Move the start time out less than cycle_time_ext
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Check GCL is pending")
    status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
    if (status["config_pending"] != true)
        t_e("GCL unexpected config_pending = #{status["config_pending"]}")
    end

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)

    t_i("Stop GCL")
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to stop")
    gcl_pending_wait($ts.dut.p[eg], TAS_STOP_TIMEOUT_SEC)
end

def frame_preemption_on_guard_band
    # Based on JIRA APPL-3433
    ig = 0
    eg = $loop_port0
    eg_measure = 1
    frame_size = 500
    frame_tx_time_nano = (frame_size+20)*8    # One bit takes one nano sec to transmit at 1G
    max_sdu = 10240
    guard_band_nano = max_sdu*8
    interval1 = 50*frame_tx_time_nano
    interval2 = 700_000
    cycle_time = (interval1 * 2_000_000) / DUT_TEST_RATE
    interval3 = cycle_time - interval1 - interval2
    preempt_erate = (DUT_TEST_RATE*1000)/2
    preempt_guard_band_erate = (preempt_erate * (interval1 - guard_band_nano)) / interval1

    set_tsn_domain(0)

    oper_up0 = $ts.dut.call("mesa_port_state_get", $loop_port0)
    oper_up1 = $ts.dut.call("mesa_port_state_get", $loop_port1)
    if ((oper_up0 == false) || (oper_up1 == false))
        t_e ("Loop ports are not up. oper_up0 #{oper_up0} oper_up1 #{oper_up1}")
    end

    # Port-to-port forwarding via loop ports
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{$ts.dut.port_list[1]},#{$ts.dut.port_list[0]},#{$loop_port0},#{$loop_port1}")
    pvlan = $ts.dut.call("mesa_pvlan_port_members_get", 0)
    $ts.dut.call("mesa_pvlan_port_members_set", 0, "#{$ts.dut.port_list[0]},#{$loop_port0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 1, "#{$ts.dut.port_list[1]},#{$loop_port1}")

    shaper = port_shaper_set([$loop_port0, $ts.dut.port_list[eg_measure]], DUT_TEST_RATE, TAS_SHAPER_BURST_LEVEL)

    t_i("Measure initially")
    $ts.dut.run("mesa-cmd mac flush")
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
        etolerance: [5], with_pre_tx: true, pcp: [2]
    })

    t_i("Enable Frame preemption")
    fp = $ts.dut.call("mesa_qos_fp_port_conf_get", $loop_port0)
    fp["admin_status"].each_index {|i| fp["admin_status"][i] = false}
    fp["admin_status"][2] = true
    fp["enable_tx"] = true
    fp["verify_disable_tx"] = false
    fp["add_frag_size"] = 1
    $ts.dut.call("mesa_qos_fp_port_conf_set", $loop_port0, fp)
    sleep 1
    port_status = $ts.dut.call("mesa_qos_fp_port_status_get", $loop_port0)

    t_i("Measure before creating TAS")
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
        etolerance: [5], with_pre_tx: true, pcp: [2]
    })

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_AND_RELEASE_MAC",
            "gate_open":[false,false,true,false,false,false,false,false],
            "time_interval":interval1},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_AND_HOLD_MAC",
            "gate_open":[true,true,false,true,true,true,true,true],
            "time_interval":interval2},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_AND_HOLD_MAC",
            "gate_open":[false,false,false,false,false,false,false,false],
            "time_interval":interval3}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $loop_port0, 3, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])
    base_time = tod[0].dup

    t_i("Start GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $loop_port0)
    conf["max_sdu"].each_index {|i| conf["max_sdu"][i] = max_sdu}     # Note that the MAXSDU size is very high
    conf["gate_enabled"] = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = cycle_time
    conf["cycle_time_ext"] = 256
    conf["base_time"]["nanoseconds"] = 303697500
    conf["base_time"]["seconds"] = TAS_START_LEAD_SEC
    conf["base_time"]["sec_msb"] = 0
    conf["gate_enabled"] = true
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $loop_port0, conf)

    t_i("Check GCL is pending")
    status = $ts.dut.call("mesa_qos_tas_port_status_get", $loop_port0)
    if (status["config_pending"] != true)
        t_e("GCL unexpected config_pending = #{status["config_pending"]}")
    end

    t_i("Wait for GCL to start")
    gcl_pending_wait($loop_port0, TAS_START_TIMEOUT_SEC)

    t_i("Measure preemptable traffic after TAS created  pcb #{$ts.dut.pcb}")
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [preempt_erate],
        etolerance: [5], with_pre_tx: true, pcp: [2]
    })

    t_i("Measure non-preemptable traffic after TAS created  pcb #{$ts.dut.pcb}")
    if ($ts.dut.pcb == 135)
        # Why is is a tolerance of 15% needed? Is the queue system able to hold 47000 frames?
        check_rate({
            ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
            etolerance: [15.0], with_pre_tx: true, pcp: [4]
        })
    else
        check_rate({
            ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
            etolerance: [5], with_pre_tx: true, pcp: [4]
        })
    end

    t_i("Disable Frame Preemption")
    fp["admin_status"][2] = false
    fp["enable_tx"] = false
    $ts.dut.call("mesa_qos_fp_port_conf_set", $loop_port0, fp)

    t_i("Measure preemptable traffic after Frame Preemption disabled")
    # Guard band is based on the "large" max SDU configuration and eats into interval1
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [preempt_guard_band_erate],
        etolerance: [8], with_pre_tx: true, pcp: [2], cycle_time: [cycle_time]
    })

    # Throughput of non-preemptable traffic should not be affected by enabling/disabling preemption
    t_i("Measure non-preemptable traffic after Frame Preemption disabled pcb #{$ts.dut.pcb}")
    if ($ts.dut.pcb == 135)
        # Why is is a tolerance of 15% needed? Is the queue system able to hold 47000 frames?
        check_rate({
            ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
            etolerance: [15.0], with_pre_tx: true, pcp: [4]
        })
    else
        check_rate({
            ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
            etolerance: [5], with_pre_tx: true, pcp: [4]
        })
    end

    t_i("Enable Frame Preemption again")
    fp["enable_tx"] = true
    fp["admin_status"][2] = true
    $ts.dut.call("mesa_qos_fp_port_conf_set", $loop_port0, fp)

    t_i("Measure preemptable traffic after FP enabled")
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [preempt_erate],
        etolerance: [5], with_pre_tx: true, pcp: [2]
    })

    t_i("Measure non-preemptable traffic after TAS created  pcb #{$ts.dut.pcb}")
    if ($ts.dut.pcb == 135)
        # Why is is a tolerance of 15% needed? Is the queue system able to hold 47000 frames?
        check_rate({
            ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
            etolerance: [15.0], with_pre_tx: true, pcp: [4]
        })
    else
        check_rate({
            ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
            etolerance: [5], with_pre_tx: true, pcp: [4]
        })
    end

    t_i("Stop GCL")
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $loop_port0, conf)

    t_i("Wait for GCL to stop")
    status = gcl_pending_wait($loop_port0, TAS_STOP_TIMEOUT_SEC)

    #$ts.dut.run("mesa-cmd deb api cil qos act 7")
    #$ts.dut.run("symreg read SYS:PSTATE:FPORT_STATE[0-7].MAC_HOLD")

    open = 0
    status["gate_open"].each do |value|
        if (value == true)
            open += 1
        end
    end
    if (open != 8)
        t_e("GCL unexpected number of open gates #{open}")
    end

     t_i("Measure after stopping TAS")
     check_rate({
         ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
         etolerance: [5], with_pre_tx: true, pcp: [2]
     })

    t_i("Disable Frame Preemption")
    fp["enable_tx"] = false
    $ts.dut.call("mesa_qos_fp_port_conf_set", $loop_port0, fp)

    t_i("Measure after disable FP")
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
        etolerance: [5], with_pre_tx: true, pcp: [2]
    })
ensure
    port_shaper_restore(shaper) if (shaper)

    if (pvlan)
        $ts.dut.call("mesa_pvlan_port_members_set", 0, pvlan)
        $ts.dut.call("mesa_pvlan_port_members_set", 1, "")
    end
    if ($ts.dut.port_list.length == 4)
        t_i("Only forward on relevant ports ")
        port_list = "#{$ts.dut.port_list[0]},#{$ts.dut.port_list[1]},#{$ts.dut.port_list[2]},#{$ts.dut.port_list[3]}"
        $ts.dut.call("mesa_vlan_port_members_set", 1, port_list)
    end
end

def no_queue_block_test
    # Based on JIRA MESA-1047
    ig = 0
    eg = $loop_port0
    eg_measure = 1
    frame_size = 1000
    frame_tx_time_nano = (frame_size+20)*8    # One bit takes one nano sec to transmit at 1G
    cycle_time = 100*frame_tx_time_nano
    interval1 = cycle_time * DUT_TEST_RATE / (2 * 1_000_000)
    interval2 = cycle_time - interval1

    set_tsn_domain(0)

    oper_up0 = $ts.dut.call("mesa_port_state_get", $loop_port0)
    oper_up1 = $ts.dut.call("mesa_port_state_get", $loop_port1)
    if ((oper_up0 == false) || (oper_up1 == false))
        t_e ("Loop ports are not up. oper_up0 #{oper_up0} oper_up1 #{oper_up1}")
    end

    # Port-to-port forwarding via loop ports
    $ts.dut.call("mesa_vlan_port_members_set", 1, "#{$ts.dut.port_list[1]},#{$ts.dut.port_list[0]},#{$loop_port0},#{$loop_port1}")
    pvlan = $ts.dut.call("mesa_pvlan_port_members_get", 0)
    $ts.dut.call("mesa_pvlan_port_members_set", 0, "#{$ts.dut.port_list[0]},#{$loop_port0}")
    $ts.dut.call("mesa_pvlan_port_members_set", 1, "#{$ts.dut.port_list[1]},#{$loop_port1}")

    shaper = port_shaper_set([$loop_port0, $ts.dut.port_list[eg_measure]], DUT_TEST_RATE, TAS_SHAPER_BURST_LEVEL)

    t_i("Measure initially")
    $ts.dut.run("mesa-cmd mac flush")
    check_rate({
        ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
        etolerance: [5], with_pre_tx: true, pcp: [2]
    })

    t_i("Enable Frame preemption")
    fp = $ts.dut.call("mesa_qos_fp_port_conf_get", $loop_port0)
    fp["admin_status"].each_index {|i| fp["admin_status"][i] = false}
    fp["admin_status"][0] = true
    fp["admin_status"][1] = true
    fp["admin_status"][2] = true
    fp["admin_status"][3] = true
    fp["enable_tx"] = true
    fp["verify_disable_tx"] = false
    fp["add_frag_size"] = 1
    $ts.dut.call("mesa_qos_fp_port_conf_set", $loop_port0, fp)
    port_status = nil
    verified = false
    50.times do
        sleep 0.1
        port_status = $ts.dut.call("mesa_qos_fp_port_status_get", $loop_port0)
        if (port_status["status_verify"] == "MESA_MM_STATUS_VERIFY_SUCCEEDED")
            verified = true
            break
        end
    end
    t_e("FP verify did not complete: status_verify = #{port_status["status_verify"]}") if (!verified)

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_AND_RELEASE_MAC",
            "gate_open":[true,true,true,true,false,false,false,false],
            "time_interval":interval1},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_AND_HOLD_MAC",
            "gate_open":[false,false,false,false,true,true,true,true],
            "time_interval":interval2}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $loop_port0, 2, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])
    base_time = tod[0].dup

    for iter in 1..10 do
                  
      t_i("Start GCL")
      tod = $ts.dut.call("mesa_ts_timeofday_get")
      conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $loop_port0)
      conf["max_sdu"].each_index {|i| conf["max_sdu"][i] = 1536}     # Note that the MAXSDU size is very high
      conf["gate_enabled"] = true
      conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
      conf["cycle_time"] = cycle_time
      conf["cycle_time_ext"] = 256
      conf["base_time"]["nanoseconds"] = 303697500
      conf["base_time"]["seconds"] = tas_base_seconds(tod[0])
      conf["base_time"]["sec_msb"] = 0
      conf["gate_enabled"] = true
      conf["config_change"] = true
      $ts.dut.call("mesa_qos_tas_port_conf_set", $loop_port0, conf)

      t_i("Check GCL is pending")
      status = $ts.dut.call("mesa_qos_tas_port_status_get", $loop_port0)
      if (status["config_pending"] != true)
          t_e("GCL unexpected config_pending = #{status["config_pending"]}")
      end

      t_i("Wait for GCL to start")
      gcl_pending_wait($loop_port0, TAS_START_TIMEOUT_SEC)

      if (iter == 1)
          t_i("Measure preemptable traffic after TAS created  pcb #{$ts.dut.pcb}")
          check_rate({
              ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)/2],
              etolerance: [5], with_pre_tx: true, pcp: [2]
          })
      end


      t_i("Stop GCL")
      conf["gate_enabled"] = false
      conf["config_change"] = false
      conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $loop_port0, conf)

      t_i("Wait for GCL to stop")
      gcl_pending_wait($loop_port0, TAS_STOP_TIMEOUT_SEC)

      if ((iter == 1) || (iter == 10))
          t_i("Measure after stopping TAS")
          check_rate({
              ig: [ig], eg: eg_measure, size: frame_size, sec: 1, erate: [(DUT_TEST_RATE*1000)],
              etolerance: [5], with_pre_tx: true, pcp: [2]
          })
      else
          burst_check(ig, eg_measure, 2, frame_size, 100)
      end

    end
    t_i("Disable Frame Preemption")
    fp["enable_tx"] = false
    $ts.dut.call("mesa_qos_fp_port_conf_set", $loop_port0, fp)
ensure
    port_shaper_restore(shaper) if (shaper)

    if (pvlan)
        $ts.dut.call("mesa_pvlan_port_members_set", 0, pvlan)
        $ts.dut.call("mesa_pvlan_port_members_set", 1, "")
    end
    if ($ts.dut.port_list.length == 4)
        t_i("Only forward on relevant ports ")
        port_list = "#{$ts.dut.port_list[0]},#{$ts.dut.port_list[1]},#{$ts.dut.port_list[2]},#{$ts.dut.port_list[3]}"
        $ts.dut.call("mesa_vlan_port_members_set", 1, port_list)
    end
end

def equal_interval_1_prio_3_port_test
    ig = 3
    eg = [0,1,2]

    frame_size = 500
    frame_tx_time_nano = (frame_size+20)*8    # One bit takes one nano sec to transmit at 1G
    frame_tx_interval_count = 150             # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano
    cycle_time = 3*time_interval
    # Only one priority is measured per egress port, so the port shaper is not shared
    # between priorities. At one open interval out of three the gate and a full rate
    # shaper limit within one percent of each other, leaving the measured rate decided
    # by burst credit. Halve the shaper to keep it the rate limiting factor.
    shaper_rate = DUT_TEST_RATE/2
    gated_erate = shaper_rate*1000

    set_tsn_domain(0)

    shaper = port_shaper_set(eg.map {|eg_idx| $ts.dut.port_list[eg_idx]}, shaper_rate, TAS_SHAPER_BURST_LEVEL)

    t_i("Initialize GCL configuration")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,false],
            "time_interval":time_interval}]

    t_i("Create GCL on all egress ports")
    eg.each do |eg_idx|
        gcl[1][:gate_open][eg_idx] = true  #Enable this prio
        $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg_idx], 3, gcl)
        gcl[1][:gate_open][eg_idx] = false     #This prio must be false in next loop
    end

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Start TAS on all egress ports")
    eg.each do |eg_idx|
        t_i("Start GCL")
        conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg_idx])
        conf["max_sdu"][eg_idx] = frame_size + (frame_size/2)
        conf["gate_enabled"] = true
        conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
        conf["cycle_time"] = cycle_time
        conf["cycle_time_ext"] = 256
        conf["base_time"]["nanoseconds"] = 0
        conf["base_time"]["seconds"] = TAS_START_LEAD_SEC
        conf["base_time"]["sec_msb"] = 0
        conf["gate_enabled"] = true
        conf["config_change"] = true
        conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg_idx], conf)
    end

    t_i("Wait for GCL to start")
    eg.each {|eg_idx| gcl_pending_wait($ts.dut.p[eg_idx], TAS_START_TIMEOUT_SEC)}

    t_i("Test TAS on all egress ports")
    eg.each do |eg_idx|
        $ts.dut.run("mesa-cmd mac flush")
        $ts.pc.run("sudo ef tx #{$ts.pc.p[eg_idx]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
        check_rate({
            ig: [ig], eg: eg_idx, size: frame_size, sec: 1, erate: [gated_erate],
            etolerance: [5], with_pre_tx: true, pcp: [eg_idx], cycle_time: [cycle_time]
        })
    end

    t_i("Stop TAS on all egress ports")
    eg.each do |eg_idx|
        t_i("Stop GCL")
        conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg_idx])
        conf["gate_enabled"] = false
        conf["config_change"] = false
        conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg_idx], conf)
    end

    t_i("Wait for GCL to stop")
    eg.each {|eg_idx| gcl_pending_wait($ts.dut.p[eg_idx], TAS_STOP_TIMEOUT_SEC)}

    t_i("Test without TAS on all egress ports")
    eg.each do |eg_idx|
        $ts.dut.run("mesa-cmd mac flush")
        $ts.pc.run("sudo ef tx #{$ts.pc.p[eg_idx]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
        check_rate({
            ig: [ig], eg: eg_idx, size: frame_size, erate: [gated_erate], etolerance: [5],
            with_pre_tx: true, pcp: [eg_idx]
        })
    end
ensure
    port_shaper_restore(shaper) if (shaper)
end

def equal_interval_gcl_reconfig_test
    eg = 0
    ig = [1,2,3]

    frame_size = 1000
    frame_tx_time_nano = (frame_size+20)*8                       # One bit takes one nano sec to transmit at 1G
    frame_tx_interval_count = 1000                               # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano # number of nano for each interval
    cycle_time = 3*time_interval                                 # GCL cycle time
    cycle_time_ext = time_interval / 2                           # GCL cycle time extension

    set_tsn_domain(0)

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,false,false,false,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,true,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,true],
            "time_interval":time_interval}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 3, gcl)

    t_i("Get TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Start GCL")
    base_time = tod[0].dup
    base_time["seconds"] = TAS_START_LEAD_SEC
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"][0] = frame_size + (frame_size/2)
    conf["max_sdu"][3] = frame_size + (frame_size/2)
    conf["max_sdu"][7] = frame_size + (frame_size/2)
    conf["gate_enabled"] = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = cycle_time
    conf["cycle_time_ext"] = cycle_time_ext
    conf["base_time"] = base_time
    conf["gate_enabled"] = true
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)

    t_i("Measure the frame rate and cycle time")
    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    erate = (DUT_TEST_RATE*1000)/3
    counters = check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, erate: [erate,erate,erate], etolerance: [5,5,5],
        with_pre_tx: true, pcp: [0,3,7], cycle_time: [cycle_time,cycle_time,cycle_time]
    })
    check_equal_prio_tx(counters, eg, [0,3,7])

    t_i("-----------Create new GCL with new interval time for cycle extension----------------")
    frame_tx_interval_count = 700                                # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano # number of nano for each interval
    cycle_time_1 = 3*time_interval                                 # GCL cycle time
    cycle_time_ext_1 = time_interval / 2                       # GCL cycle time extension
    gcl[0]["time_interval"] = time_interval
    gcl[1]["time_interval"] = time_interval
    gcl[2]["time_interval"] = time_interval
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 3, gcl)

    t_i("Re-configurate GCL with cycle extension")
    # Calculate a new base time two seconds away at cycle end time
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    seconds = tod[0]["seconds"] + 2
    base_time_1 = base_time.dup
    while true
        base_time_1["nanoseconds"] += cycle_time
        if (base_time_1["nanoseconds"] >= 1_000_000_000)
            base_time_1["seconds"] += 1
            base_time_1["nanoseconds"] -= 1_000_000_000
        end

        if (base_time_1["seconds"] > seconds)
            break;
        end
    end
    # Add half a extension time to assure extension
    base_time_1["nanoseconds"] += (cycle_time_ext_1/2)
    if (base_time_1["nanoseconds"] >= 1_000_000_000)
        base_time_1["seconds"] += 1
        base_time_1["nanoseconds"] -= 1_000_000_000
    end
    # Start new GCL
    conf["cycle_time"] = cycle_time_1
    conf["cycle_time_ext"] = cycle_time_ext_1
    conf["base_time"] = base_time_1
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC + 1)

    t_i("Measure the frame rate and cycle time")
    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    erate = (DUT_TEST_RATE*1000)/3
    counters = check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, erate: [erate,erate,erate], etolerance: [5,5,5],
        with_pre_tx: true, pcp: [0,3,7], cycle_time: [cycle_time_1,cycle_time_1,cycle_time_1]
    })
    check_equal_prio_tx(counters, eg, [0,3,7])

    t_i("------------Create new GCL with new interval time for cycle truncation----------")
    frame_tx_interval_count = 400                                # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano # number of nano for each interval
    cycle_time_2 = 3*time_interval                                 # GCL cycle time
    cycle_time_ext_2 = time_interval / 2                           # GCL cycle time extension
    gcl[0]["time_interval"] = time_interval
    gcl[1]["time_interval"] = time_interval
    gcl[2]["time_interval"] = time_interval
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 3, gcl)

    t_i("Re-configurate GCL with cycle trunkation")
    # Calculate a new base time two seconds away at cycle end time
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    seconds = tod[0]["seconds"] + 2
    base_time_2 = base_time_1.dup
    while true
        base_time_2["nanoseconds"] += cycle_time_1
        if (base_time_2["nanoseconds"] >= 1_000_000_000)
            base_time_2["seconds"] += 1
            base_time_2["nanoseconds"] -= 1_000_000_000
        end

        if (base_time_2["seconds"] > seconds)
            break;
        end
    end
    # Add two extension time to assure trunkation
    base_time_2["nanoseconds"] += (2*cycle_time_ext_2)
    if (base_time_2["nanoseconds"] >= 1_000_000_000)
        base_time_2["seconds"] += 1
        base_time_2["nanoseconds"] -= 1_000_000_000
    end
    # Start new GCL
    conf["cycle_time"] = cycle_time_2
    conf["cycle_time_ext"] = cycle_time_ext_2
    conf["base_time"] = base_time_2
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to start")
    gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC + 1)

    t_i("Measure the frame rate and cycle time")
    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    erate = (DUT_TEST_RATE*1000)/3
    counters = check_rate({
        ig: ig, eg: eg, size: frame_size, sec: 1, erate: [erate,erate,erate], etolerance: [5,5,5],
        with_pre_tx: true, pcp: [0,3,7], cycle_time: [cycle_time_2,cycle_time_2,cycle_time_2]
    })
    check_equal_prio_tx(counters, eg, [0,3,7])

    t_i("Stop GCL")
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Wait for GCL to stop")
    gcl_pending_wait($ts.dut.p[eg], TAS_STOP_TIMEOUT_SEC)

    pcp0 = 770
    pcp3 = 850
    pcp7 = 5
    if ($cap_family == chip_family_to_id("MESA_CHIP_FAMILY_LAN966X"))
        pcp0 = 1100
        pcp3 = 1300
    end
    if ($cap_family == chip_family_to_id("MESA_CHIP_FAMILY_SPARX5"))
        pcp0 = 900
        pcp3 = 1600
    end
    if ($cap_family == chip_family_to_id("MESA_CHIP_FAMILY_LAN969X"))
        pcp0 = 10
        pcp3 = 5500
    end

    t_i("Strict scheduling test from #{$ts.dut.p[ig[0]]},#{$ts.dut.p[ig[1]]},#{$ts.dut.p[ig[2]]} to #{$ts.dut.p[eg]}")
    # Only expect frames in the highest priority queue when running strict scheduling
    $ts.dut.run("mesa-cmd mac flush")
    $ts.pc.run("sudo ef tx #{$ts.pc.p[eg]} eth dmac 00:00:00:00:01:02 smac 00:00:00:00:01:01 ipv4 dscp 0")
    check_rate({
        ig: ig, eg: eg, size: 500, erate: [0,0,(DUT_TEST_RATE*1000)], etolerance: [pcp0,pcp3,pcp7],    # Tolerances are frame counts at this size
        with_pre_tx: true, pcp: [0,3,7]
    }) # On SparX-5 some lower priority frames are slipping through
end

def tas_in_domain_1_test(eg, ig)
    t_i("Time aware scheduling in domain 1 with equal time slots test from #{$ts.dut.p[ig[0]]},#{$ts.dut.p[ig[1]]},#{$ts.dut.p[ig[2]]} to #{$ts.dut.p[eg]}")
    set_tsn_domain(1)

    frame_size = 500
    frame_tx_time_nano = (frame_size+20)*8    # One bit takes one nano sec to transmit at 1G
    frame_tx_interval_count = 1000            # Number of frame transmitted in a GCL entry time interval
    time_interval = frame_tx_interval_count * frame_tx_time_nano
    cycle_time = 3*time_interval

    t_i("Create GCL")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[true,false,false,false,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,true,false,false,false,false],
            "time_interval":time_interval},
           {"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":[false,false,false,false,false,false,false,true],
            "time_interval":time_interval}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", $ts.dut.p[eg], 3, gcl)

    t_i("Set TOD of domain 0")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"] = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Set TOD of domain 1")
    tod[0]["seconds"] = 5000
    $ts.dut.call("mesa_ts_domain_timeofday_set", 1, tod[0])

    t_i("Start GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["max_sdu"][0] = frame_size + (frame_size/2)
    conf["max_sdu"][3] = frame_size + (frame_size/2)
    conf["max_sdu"][7] = frame_size + (frame_size/2)
    conf["gate_enabled"] = true
    conf["ot"] = false
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"] = cycle_time
    conf["cycle_time_ext"] = 256
    conf["base_time"]["nanoseconds"] = 0
    conf["base_time"]["seconds"] = 5000 + TAS_START_LEAD_SEC
    conf["base_time"]["sec_msb"] = 0
    conf["gate_enabled"] = true
    conf["config_change"] = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)

    t_i("Check GCL is pending")
    conf = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
    if (conf["config_pending"] != true)
        t_e("GCL unexpected config_pending = #{conf["config_pending"]}")
    end

    t_i("Wait for GCL to start")
    conf = gcl_pending_wait($ts.dut.p[eg], TAS_START_TIMEOUT_SEC)
    time = conf["config_change_time"]
    if ((time["nanoseconds"] != 0) || (time["seconds"] != (5000 + TAS_START_LEAD_SEC)) || (time["sec_msb"] != 0))
        t_e("GCL unexpected config_change_time = nanoseconds #{time["nanoseconds"]} seconds #{time["seconds"]} sec_msb #{time["sec_msb"]}")
    end
    open = 0
    conf["gate_open"].each do |value|
        if (value == true)
            open += 1
        end
    end
    if (open != 1)
        t_e("GCL unexpected number of open gates #{open}")
    end

    t_i("Stop GCL")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", $ts.dut.p[eg])
    conf["gate_enabled"] = false
    conf["config_change"] = false
    conf = $ts.dut.call("mesa_qos_tas_port_conf_set", $ts.dut.p[eg], conf)
end

def stop_cycle_align(port, iteration)
    t_i("--- Iteration #{iteration} of #{TAS_STOP_ITERATIONS} ---")

    t_i("Program GCL: two entries, cycle #{TAS_STOP_CYCLE_TIME} ns")
    gcl = [{"gate_operation" => "MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open"      => [true, true, true, true, true, true, true, true],
            "time_interval"  => TAS_STOP_CYCLE_TIME / 2},
           {"gate_operation" => "MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open"      => [false, true, true, true, true, true, true, true],
            "time_interval"  => TAS_STOP_CYCLE_TIME / 2}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", port, gcl.length, gcl)

    tod = $ts.dut.call("mesa_ts_timeofday_get")[0]
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", port)
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"]               = TAS_STOP_CYCLE_TIME
    conf["cycle_time_ext"]           = 256
    conf["base_time"]["sec_msb"]     = tod["sec_msb"]
    conf["base_time"]["seconds"]     = tod["seconds"] + 3
    conf["base_time"]["nanoseconds"] = 0
    conf["gate_enabled"]             = true
    conf["config_change"]            = true
    base_ns = tas_ts_to_ns(conf["base_time"])

    t_i("Enable GCL with base_time #{conf["base_time"]["seconds"]}.000000000")
    $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)
    gcl_pending_wait(port, TAS_START_TIMEOUT_SEC + 5)

    lists = tas_hw_lists_get()
    curr = lists.select {|_, l| l[:state] == "OPERATING"}.keys
    if (curr.length != 1)
        t_e("Expected one OPERATING list before disable, got #{lists}")
        return
    end
    curr_idx = curr[0]
    t_i("Current list #{curr_idx} is OPERATING")

    # Disable just after a cycle boundary, so the stop is pending for most of a cycle
    phase = (tas_tod_ns() - base_ns) % TAS_STOP_CYCLE_TIME
    wait_ns = (TAS_STOP_CYCLE_TIME - phase + 50_000_000) % TAS_STOP_CYCLE_TIME
    sleep(wait_ns.to_f / TAS_NS_PER_SEC)

    t_i("Disable GCL")
    now_ns = tas_tod_ns()
    conf["gate_enabled"]  = false
    conf["config_change"] = false
    $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)

    status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
    if (status["config_pending"] != true)
        t_e("config_pending should be true right after disable (stop done already or stop list rejected)")
        return
    end

    lists = tas_hw_lists_get()
    t_i("Active hardware lists while stop is pending: #{lists}")
    if ((lists[curr_idx] == nil) || !["OPERATING", "TERMINATING"].include?(lists[curr_idx][:state]))
        t_e("Current list #{curr_idx} must still be running until the stop list takes over")
    end
    after_ns = tas_tod_ns()

    # The stop list is the list with a base time written by this disable. Registers are kept in ADMIN state
    regs = {}
    TAS_HW_LIST_SCAN.times {|idx| regs.merge!(tas_hw_lists_get(idx))}
    t_i("List registers after disable: #{regs}")
    stop_base_ns = nil
    stop = regs.select {|idx, l| (lists[idx] != nil) && (l[:base_ns] != nil) && (l[:base_ns] > now_ns) &&
                                 (l[:base_ns] <= (after_ns + 2 * TAS_STOP_CYCLE_TIME + 10_000_000))}
    if (stop.length != 1)
        t_e("Expected one list with a base time written by the disable, got #{stop}")
    else
        stop_idx, stop_list = stop.first
        stop_base_ns = stop_list[:base_ns]
        obsolete = (lists[stop_idx] != nil) ? lists[stop_idx][:obsolete] : stop_list[:obsolete]
        offset = (stop_base_ns - base_ns) % TAS_STOP_CYCLE_TIME
        t_i("Stop list #{stop_idx}: base #{stop_base_ns} ns, #{stop_base_ns - now_ns} ns from disable, cycle offset #{offset} ns, OBSOLETE_IDX #{obsolete}")
        t_e("Stop list uses the index of the current list #{curr_idx}") if (stop_idx == curr_idx)
        t_e("Stop list base time not aligned to the current list cycle (offset #{offset} ns)") if (offset != 0)
        t_e("Stop list OBSOLETE_IDX is #{obsolete}, expected #{curr_idx}") if (obsolete != curr_idx)
    end

    stop_ns = tas_ts_to_ns(status["config_change_time"])
    if ((stop_base_ns != nil) && (stop_ns != stop_base_ns))
        t_e("config_change_time #{stop_ns} != stop list base time #{stop_base_ns}")
    end

    # TOD is read before each status poll, so a stop done before the last entry minus the margin is too early
    t_i("Wait for the stop to complete")
    status = nil
    40.times do
        t = tas_tod_ns()
        s = $ts.dut.call("mesa_qos_tas_port_status_get", port)
        if (s["config_pending"] == false)
            status = s
            t_i("Stop done, TOD before poll #{t} ns, stop list base #{stop_base_ns} ns")
            if ((stop_base_ns != nil) && (t < (stop_base_ns - TAS_STOP_LAST_ENTRY_TIME - TAS_STOP_EARLY_MARGIN)))
                t_e("Stop done #{stop_base_ns - t} ns before the stop list base time - last cycle of the current list cut")
            end
            break
        end
        sleep(0.1)
    end
    t_e("config_pending did not become false after the stop") if (status == nil)
    if (status != nil)
        open_cnt = status["gate_open"].count(true)
        t_e("Expected 8 open gates after stop, got #{open_cnt}") if (open_cnt != 8)
    end

    lists = tas_hw_lists_get()
    t_e("Lists left active in hardware after stop: #{lists}") if (lists.length != 0)
end

def stop_cycle_align_test
    set_tsn_domain(0)
    TAS_STOP_ITERATIONS.times {|i| stop_cycle_align($ts.dut.p[$eg], i + 1)}
end

def port_down_up_conf(ig, eg, saved)
    t_i("Reset TOD to 0 so base_time offsets are predictable")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    tod[0]["seconds"]     = 0
    tod[0]["nanoseconds"] = 0
    $ts.dut.call("mesa_ts_timeofday_set", tod[0])

    t_i("Only forward VLAN 1 between ingress and egress port")
    saved[:members] = $ts.dut.call("mesa_vlan_port_members_get", 1)
    $ts.dut.call("mesa_vlan_port_members_set", 1, port_idx_list_str([ig, eg]))

    [ig, eg].each do |idx|
        port = $ts.dut.p[idx]

        t_i("Configure port #{port} to C tag aware, all frames egress tagged")
        conf = $ts.dut.call("mesa_vlan_port_conf_get", port)
        saved[:vlan][port] = Marshal.load(Marshal.dump(conf))
        conf["port_type"]    = "MESA_VLAN_PORT_TYPE_C"
        conf["untagged_vid"] = MESA_VID_NULL
        $ts.dut.call("mesa_vlan_port_conf_set", port, conf)

        t_i("Configure port #{port} ingress PCP to prio mapping to 1:1")
        conf = $ts.dut.call("mesa_qos_port_conf_get", port)
        saved[:qos][port] = Marshal.load(Marshal.dump(conf))
        conf["tag"]["class_enable"] = true
        PRIO_CNT.times do |pcp|
            2.times do |dei|
                conf["tag"]["pcp_dei_map"][pcp][dei]["prio"] = pcp
                conf["tag"]["pcp_dei_map"][pcp][dei]["dpl"]  = dei
            end
        end
        $ts.dut.call("mesa_qos_port_conf_set", port, conf)
    end
end

def port_down_up_restore(saved)
    saved[:vlan].each {|p, c| $ts.dut.call("mesa_vlan_port_conf_set", p, c)}
    $ts.dut.call("mesa_vlan_port_members_set", 1, saved[:members]) if (saved[:members] != nil)
    saved[:qos].each {|p, c| $ts.dut.call("mesa_qos_port_conf_set", p, c)}
end

def port_down_up_tas_start(eg)
    port = $ts.dut.p[eg]
    gate_open = Array.new(PRIO_CNT) {|prio| prio < OPEN_PRIO_CNT}

    t_i("Create a GCL - one entry, only gates of prio 0-#{OPEN_PRIO_CNT - 1} open")
    gcl = [{"gate_operation":"MESA_QOS_TAS_GCO_SET_GATE_STATES",
            "gate_open":gate_open,
            "time_interval":1000000}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", port, 1, gcl)

    t_i("Enable TAS with base_time = current TOD + 2 s")
    tod = $ts.dut.call("mesa_ts_timeofday_get")
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", port)
    conf["gate_enabled"]              = true
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"]                = 1000000
    conf["cycle_time_ext"]            = 256
    conf["base_time"]["sec_msb"]      = 0
    conf["base_time"]["seconds"]      = tod[0]["seconds"] + 2
    conf["base_time"]["nanoseconds"]  = tod[0]["nanoseconds"]
    conf["config_change"]             = true
    $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)

    t_i("Poll for config_pending to clear (allow up to 10 s)")
    pending = true
    100.times do
        status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
        if (status["config_pending"] == false)
            pending = false
            break
        end
        sleep(0.1)
    end
    if (pending == true)
        t_e("config_pending never cleared after enabling TAS")
    end
end

def port_down_up_tas_check(ig, eg, where)
    t_i("Check gate status #{where}")
    status = $ts.dut.call("mesa_qos_tas_port_status_get", $ts.dut.p[eg])
    PRIO_CNT.times do |prio|
        expect = (prio < OPEN_PRIO_CNT)
        if (status["gate_open"][prio] != expect)
            t_e("#{where}: Expected gate_open[#{prio}] = #{expect}, got #{status["gate_open"][prio]}")
        end
    end

    $ts.dut.run("mesa-cmd mac flush")
    PRIO_CNT.times do |prio|
        rx = (prio < OPEN_PRIO_CNT) ? [eg] : []
        t_i("#{where}: Send prio #{prio} frame, expect it #{(rx.length > 0) ? "forwarded" : "not forwarded"}")
        frame = "eth dmac ff:ff:ff:ff:ff:ff smac 00:00:00:00:01:01 ctag vid 1 pcp #{prio} data pattern cnt 64"
        run_ef_tx_rx_cmd($ts, ig, rx, frame)
    end
end

# The GCL only opens prio 0-3. Check only prio 0-3 are forwarded before and after an egress port down/up
def port_down_up_test(ig, eg)
    port = $ts.dut.p[eg]
    saved = {vlan: {}, qos: {}, members: nil}

    set_tsn_domain(0)
    port_down_up_conf(ig, eg, saved)
    port_down_up_tas_start(eg)
    port_down_up_tas_check(ig, eg, "Before port down")

    t_i("Shut down port #{port} for #{PORT_DOWN_SEC} s")
    port_cmd_run("mesa-cmd port state #{port + 1} disable")
    sleep(PORT_DOWN_SEC)

    t_i("Bring up port #{port}")
    port_cmd_run("mesa-cmd port state #{port + 1} enable")
    if (dut_port_state_up([port]) == false)
        t_e("Port #{port} did not come up again")
    end
    sleep(1)

    port_down_up_tas_check(ig, eg, "After port up")
ensure
    port_down_up_restore(saved) if (saved)
end

################################################
# Test Runners
################################################

def test_runner(t)
    cfg = fld_get(t, :cfg, {})
    chk = fld_get(t, :chk, {})
    fun = fld_get(t, :fun, nil)

    begin
        fun.call(t) if (fun != nil)
    ensure
        tas_reset()
    end
end

# Run all or selected test
sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    rep = fld_get(t, :rep, 1)
    rep.times do |i|
        txt = (rep == 1) ? t[:txt] : "#{t[:txt]} (#{i + 1}/#{rep})"
        test(txt) do
            test_runner(t)
        end
    end
end

################################################
# Test Dump & Summary
################################################

test_summary()

test "dump" do
    #$ts.dut.run("mesa-cmd deb api ci qos action 7")
end