#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

################################################
# Capability & Configuration
################################################

check_capabilities() do
    $tas_support = $ts.dut.call("mesa_capability", "MESA_CAP_QOS_TAS")
    assert(($tas_support == 1), "TAS not supported on this platform")
    $cap_family = $ts.dut.call("mesa_capability", "MESA_CAP_MISC_CHIP_FAMILY")
    assert(($cap_family == chip_family_to_id("MESA_CHIP_FAMILY_LAN966X")),
           "Test targets LAN966X hardware TAS list management")
end

################################################
# Test Table
################################################

test_table =
[
    {
        txt: "GCL list reuse after OPERATING->TERMINATING transition",
        fun: -> (t) {
            gcl_list_reuse_after_transition()
        }
    },
]

################################################
# Helper Functions
################################################

def set_tsn_domain(domain)
    t_i("Set TAS TOD domain to #{domain}")
    ts_conf = $ts.dut.call("mesa_ts_conf_get")
    ts_conf["tsn_domain"] = domain
    $ts.dut.call("mesa_ts_conf_set", ts_conf)
end

def tas_reset
    port = $ts.dut.p[0]
    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", port)
    return if ((conf["gate_enabled"] == false) && (conf["config_change"] == false))
    t_i("TAS reset: stop gate on port #{port}")
    conf["gate_enabled"] = false
    conf["config_change"] = false
    $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)
    sleep 2
    status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
    t_e("TAS reset: gate not stopped") if (status["config_pending"] == true)
rescue => e
    t_e("TAS reset failed: #{e}")
end

# Wait for config_pending to become false.
# Each call to mesa_qos_tas_port_status_get also drives tas_gcl_state_update()
# inside the driver, which detects list ADVANCING -> OPERATING and frees the
# old current list index.  It is therefore essential to poll via this function
# before issuing the next config_change -- it is exactly this moment (old list
# freed in software while still TERMINATING in hardware) that the bug appears.
def wait_gcl_started(port, timeout_s: 10)
    (timeout_s * 10).times do
        sleep 0.1
        status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
        return if (status["config_pending"] == false)
    end
    t_e("config_pending still true after #{timeout_s}s")
end

################################################
# Test Section
################################################

test "conf" do
    t_i("Basic port setup")
    $ts.dut.run("mesa-cmd port flow control #{$ts.dut.p[0] + 1} disable")
    $ts.dut.run("mesa-cmd port mode #{$ts.dut.p[0] + 1} 1000fdx")
end

def gcl_list_reuse_after_transition
    # Regression test for the bug fixed in tas_gcl_state_update()
    # (vtss_api/base/lan966x/vtss_lan966x_qos.c).
    #
    # Root cause
    # ----------
    # When tas_gcl_state_update() detects that a pending (ADVANCING) list has
    # become OPERATING, it promoted it to "current" and freed the previous
    # current list via tas_list_free().  tas_list_free() only clears the
    # software in_use flag -- it does NOT write ADMIN to the hardware list
    # register.  The hardware has already transitioned the previous list to
    # TERMINATING at the same moment (it was programmed as OBSOLETE_IDX when
    # the new list was started).
    #
    # When the very next config_change is issued, tas_list_allocate() finds the
    # just-freed list index (in_use=FALSE) and returns it.  tas_list_start()
    # then reads the hardware state and finds TERMINATING (not ADMIN), returns
    # an error, and the port enters a 1-second retry loop that repeats
    # indefinitely.
    #
    # Fix
    # ---
    # tas_gcl_state_update() now calls tas_list_cancel() instead of
    # tas_list_free() for the displaced current and trunk lists.
    # tas_list_cancel() writes ADMIN to the hardware list register before
    # clearing in_use, ensuring that the list is in a clean state when it is
    # re-allocated.
    #
    # Test sequence
    # -------------
    # config_change 1: list A allocated (no previous list)
    #                  list A: ADVANCING -> OPERATING
    #
    # config_change 2: list B allocated, A set as OBSOLETE_IDX
    #                  list B: ADVANCING -> OPERATING
    #                  list A: -> TERMINATING  (hardware transition)
    #                  tas_gcl_state_update frees A (software only -- bug: A is
    #                  still TERMINATING in hardware)
    #
    # config_change 3: tas_list_allocate returns A (in_use=FALSE)
    #                  tas_list_start(A): without fix -> TERMINATING != ADMIN -> FAIL
    #                                    with fix    -> ADMIN (tas_list_cancel wrote it) -> OK

    port = $ts.dut.p[0]

    set_tsn_domain(0)

    cycle_time = 200_000_000  # 200 ms -- long enough that the TERMINATING state
                              # of the displaced list outlasts the ~5 ms delay
                              # between wait_gcl_started returning and change 3
                              # issuing mesa_qos_tas_port_conf_set.  With a 2 ms
                              # cycle the TERMINATING window closes before change 3
                              # reaches tas_list_start, masking the bug.

    t_i("Program GCL: one entry, all queues open, cycle #{cycle_time} ns")
    gcl = [{"gate_operation" => "MESA_QOS_TAS_GCO_SET_GATE_STATES",
             "gate_open"     => [true, true, true, true, true, true, true, true],
             "time_interval" => cycle_time}]
    $ts.dut.call("mesa_qos_tas_port_gcl_conf_set", port, 1, gcl)

    conf = $ts.dut.call("mesa_qos_tas_port_conf_get", port)
    conf["gate_open"].each_index {|i| conf["gate_open"][i] = true}
    conf["cycle_time"]     = cycle_time
    conf["cycle_time_ext"] = 0
    conf["base_time"]["sec_msb"] = 0
    conf["gate_enabled"]   = true

    # Three successive config_changes are required to trigger the bug:
    #   - change 1: cold start, no TERMINATING list possible
    #   - change 2: list transition, previous list -> TERMINATING, freed (sw only) by gcl_state_update
    #   - change 3: re-allocates the TERMINATING list -> fails without fix
    3.times do |i|
        t_i("--- Config change #{i + 1} of 3 ---")
        tod = $ts.dut.call("mesa_ts_timeofday_get")
        conf["base_time"]["seconds"]     = tod[0]["seconds"] + 4
        conf["base_time"]["nanoseconds"] = 0
        conf["config_change"] = true

        t_i("Apply config_change #{i + 1}")
        $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)

        t_i("Check config is pending after config_change #{i + 1}")
        status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
        if (status["config_pending"] != true)
            t_e("config_pending should be true immediately after config_change #{i + 1}")
        end

        # This poll is critical: each call to mesa_qos_tas_port_status_get
        # drives tas_gcl_state_update() which detects the ADVANCING -> OPERATING
        # transition and frees the previous list.  After this returns, the
        # re-allocated list index (next config_change) will be TERMINATING in
        # hardware if the bug is present.
        t_i("Wait for config_change #{i + 1} to become active")
        wait_gcl_started(port)
        t_i("Config change #{i + 1} active")
    end

    t_i("Stop GCL")
    conf["gate_enabled"] = false
    conf["config_change"] = false
    $ts.dut.call("mesa_qos_tas_port_conf_set", port, conf)
    sleep 2
    status = $ts.dut.call("mesa_qos_tas_port_status_get", port)
    t_e("GCL not stopped (config_pending=#{status["config_pending"]})") \
        if (status["config_pending"] == true)
end

################################################
# Test Runner
################################################

sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        begin
            t[:fun].call(t)
        ensure
            tas_reset()
        end
    end
end

################################################
# Test Summary
################################################

test_summary()
