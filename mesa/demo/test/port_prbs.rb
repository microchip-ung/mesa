#!/usr/bin/env ruby

# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

# Only the looped port pairs are used, so no DUT-to-PC links are needed: this runs on setups
# with and without ports cabled to the PC
$ts = get_test_setup("mesa_loop_only", {}, "", "loop", loops: "10g")

#---------- Capabilities -----------------------------------------------------
cap_check_exit("SERDES_PRBS_TEST")

# Use the loop pairs where both ports support PRBS. PRBS only reaches the link partner
# when the SerDes drives the cable directly (SFP, DAC, backplane), so ports facing a PHY,
# e.g. SGMII or QSGMII, are skipped. The PRBS functions return an error for ports without
# a SerDes BIST engine, e.g. 6G SerDes on FA targets.
loop_port_list = []
check_capabilities do
    dut_loop_ports.each_slice(2) do |pair|
        next if (pair.length < 2)
        ok = true
        pair.each do |port|
            c = $ts.dut.call("mesa_port_conf_get", port)
            if_type = c["if_type"].delete_prefix("MESA_PORT_INTERFACE_")
            if (!["SERDES", "SFI"].include?(if_type))
                t_i("Loop port #{port}: interface #{if_type} not supported")
                ok = false
            elsif ($ts.dut.try_ignore("mesa_port_serdes_prbs_status_get", port) == nil)
                t_i("Loop port #{port}: PRBS not supported")
                ok = false
            end
        end
        if (ok)
            loop_port_list += pair
        end
    end
    assert(loop_port_list.length > 0, "PRBS must be supported on a loop port pair")
end
loop_ports_up_check(loop_port_list)

#---------- Description -------------------------------------------------------
# Purpose:
# Verify the SerDes PRBS test API on each looped port pair supporting PRBS.
# Both loop ports generate and check the same PRBS pattern, so each checker
# receives the pattern sent by the other port.
# - For each pattern, verify that both checkers are active, in sync and see no
#   errors.
# - Inject errors on one port and verify that the other port counts them.
# - Disable the test and verify that it is no longer active.
# - Power down one port of the pair (mesa_port_conf_set with power_down) and verify that the link goes
#   down on both ports, as the link partner loses the signal. Power the port up again after a short
#   time, and verify that the link comes up on both ports.
# - Verify the SerDes loopbacks (mesa_port_test_conf_set) using PRBS:
#   - Near-end/equipment: the port generates and checks PRBS itself, the pattern
#     is looped from TX to RX inside the SerDes.
#   - Far-end/facility: the port loops the received data back to TX. The other port of
#     the pair generates and checks PRBS, so it must see its own pattern.

test_table = [
    {
        txt: "prbs7",
        pattern: "PRBS7"
    },
    {
        txt: "prbs15",
        pattern: "PRBS15"
    },
    {
        txt: "prbs23",
        pattern: "PRBS23"
    },
    {
        txt: "prbs31",
        pattern: "PRBS31"
    },
    {
        txt: "prbs31-error-inject",
        pattern: "PRBS31",
        inject: true
    },
    {
        txt: "prbs31-cli",
        pattern: "PRBS31",
        cli: true
    },
    {
        txt: "prbs31-error-inject-cli",
        pattern: "PRBS31",
        inject: true,
        cli: true
    },
    # Loopback tests. 'lb' is the loopback mode set on the first port of the pair, 'prbs' selects
    # the port running PRBS (0: the port in loopback, 1: the other port of the pair)
    {
        txt: "lb-near-end",
        lb: "NEAR_END",
        prbs: 0
    },
    {
        txt: "lb-equipment",
        lb: "EQUIPMENT",
        prbs: 0
    },
    {
        txt: "lb-far-end",
        lb: "FAR_END",
        prbs: 1
    },
    {
        txt: "lb-facility",
        lb: "FACILITY",
        prbs: 1
    },
    {
        txt: "lb-near-end-cli",
        lb: "NEAR_END",
        prbs: 0,
        cli: true
    },
    {
        txt: "lb-facility-cli",
        lb: "FACILITY",
        prbs: 1,
        cli: true
    },
    # Power down tests. 'dwell' is the time in seconds that the port is powered down
    {
        txt: "powerdown-quick",
        dwell: 0
    },
    {
        txt: "powerdown-1s",
        dwell: 1
    },
]

# Set the SerDes loopback on a port, using the CLI or the JSON API. Returns false if the
# loopback mode is not supported.
def lb_set(port, lb, cli)
    if (cli)
        # Syntax: [near-end|far-end|facility|equipment] [switch|phy] [enable|disable]
        mode = (lb == "DISABLED" ? "" : lb.downcase.tr("_", "-") + " ")
        str = mode + "switch " + (lb == "DISABLED" ? "disable" : "enable")
        out = $ts.dut.run("mesa-cmd port loopback #{port + 1} #{str}")[:out]
        return !out.include?("failed")
    end
    c = $ts.dut.call("mesa_port_test_conf_get", port)
    c["loopback"] = "MESA_PORT_LB_" + lb
    # The call has no return value, so the result is the exit status of the call: a mode that
    # the chip does not support fails the call, but the API still reports the mode afterwards
    res = $ts.dut.run_ignore("mesa-cmd -i call mesa_port_test_conf_set", [port, c].to_json)
    return (res[:res] == 0)
end

# Configure PRBS on ports, using the CLI or the JSON API
def prbs_conf_set(port_list, pattern, enable, cli)
    if (cli)
        # The CLI commands exit with 0, but print 'failed' if a MESA call fails
        ports = port_list.map { |p| p + 1 }.join(",")
        str = (enable ? "enable #{pattern.downcase}" : "disable")
        if ($ts.dut.run("mesa-cmd deb port prbs #{ports} #{str}")[:out].include?("failed"))
            t_e("ports #{ports}: PRBS #{str} failed")
        end
    else
        c = {"prbs_test_pattern": "MESA_PORT_SERDES_PATTERN_" + pattern, "enable": enable}
        port_list.each do |port|
            $ts.dut.call("mesa_port_serdes_prbs_conf_set", port, c)
        end
    end
end

# Inject PRBS errors on a port, using the CLI or the JSON API. Returns false if error
# injection is not supported on the SerDes of the port.
def prbs_error_inject(port, cli)
    if (cli)
        ok = !$ts.dut.run("mesa-cmd deb port prbs #{port + 1} err-inj")[:out].include?("failed")
    else
        # The call returns no data on success, so check the exit code instead of the result
        cmd = "mesa-cmd -i call mesa_port_serdes_prbs_error_inject"
        ok = ($ts.dut.run_ignore(cmd, [port].to_json)[:res] == 0)
    end
    return ok
end

# Get the PRBS status of a port, using the CLI or the JSON API. If the CLI output cannot
# be parsed, an error has been reported and an inactive status is returned.
def prbs_status_get(port, cli)
    if (cli)
        # Map the header names to the values in the row of the port. Columns are found
        # by name, so the CLI may change column order and spacing.
        out = $ts.dut.run("mesa-cmd deb port prbs #{port + 1}")[:out]
        hdr = nil
        v = {}
        out.lines.each do |l|
            f = l.downcase.sub(/error\s+counter/, "error_counter").split
            if (f.include?("port") && f.include?("active"))
                hdr = f
            elsif (hdr != nil && f[0] == "#{port + 1}")
                v = hdr.zip(f).to_h
            end
        end
        if (v.empty?)
            t_e("port #{port}: no PRBS status in CLI output")
        end
        pat = v["active"].to_s[/\((\w+)\)/, 1]
        s = {}
        s["is_active"] = v["active"].to_s.start_with?("true")
        s["is_sync"] = (v["sync"] == "true")
        s["prbs_err_cnt"] = v["error_counter"].to_i
        s["prbs_test_pattern"] = (pat ? "MESA_PORT_SERDES_PATTERN_" + pat.upcase : nil)
    else
        s = $ts.dut.call("mesa_port_serdes_prbs_status_get", port)
    end
    return s
end

def do_test(t, port_list)
    cli = t[:cli]
    pattern = "MESA_PORT_SERDES_PATTERN_" + t[:pattern]

    # Enable generator and checker on both loop ports
    prbs_conf_set(port_list, t[:pattern], true, cli)
    # Wait is the time window for the error check below
    test_sleep(2)

    # Both checkers must be in sync without errors
    port_list.each do |port|
        s = prbs_status_get(port, cli)
        name = "status[#{port}]."
        check_val_str(name + "is_active", s["is_active"], true)
        check_val_str(name + "prbs_test_pattern", s["prbs_test_pattern"], pattern)
        check_val_str(name + "is_sync", s["is_sync"], true)
        check_counter(name + "prbs_err_cnt", s["prbs_err_cnt"], 0)
    end

    # Inject errors on the first port, the second port must count them.
    # Error injection is not supported on all SerDes types.
    if (t[:inject])
        port = port_list[0]
        if (prbs_error_inject(port, cli))
            test_sleep(1)
            port = port_list[1]
            s = prbs_status_get(port, cli)
            cnt = s["prbs_err_cnt"]
            check_val_exp("status[#{port}].prbs_err_cnt", cnt > 0, cnt, "non-zero")
        else
            t_i("port #{port}: PRBS error injection not supported")
            test_skip
        end
    end

    # Disable the test on both loop ports
    prbs_conf_set(port_list, t[:pattern], false, cli)
    port_list.each do |port|
        s = prbs_status_get(port, cli)
        check_val_str("status[#{port}].is_active", s["is_active"], false)
    end

    # Wait for the loop ports to come up again
    if (!dut_port_state_up(port_list))
        t_e("loop ports are not up after the PRBS test")
    end
end

def do_lb_test(t, port_list)
    cli = t[:cli]
    pattern = "MESA_PORT_SERDES_PATTERN_PRBS31"
    lb_port = port_list[0]
    prbs_port = port_list[t[:prbs]]

    # MESA-1225: The SerDes equipment loopback on the 10G ports of Serval-T does not carry data
    if (t[:lb] == "EQUIPMENT" &&
        cap_get("MISC_CHIP_FAMILY") == chip_family_to_id("MESA_CHIP_FAMILY_SERVALT"))
        t_i("port #{lb_port}: loopback #{t[:lb]} is not working on Serval-T")
        test_skip
        return
    end

    # Set the loopback, an unsupported mode skips the test
    if (!lb_set(lb_port, t[:lb], cli))
        t_i("port #{lb_port}: loopback #{t[:lb]} not supported")
        lb_set(lb_port, "DISABLED", cli)
        test_skip
        return
    end

    begin
        # The loopback may disturb the link, so PRBS is only enabled on the checking port
        prbs_conf_set([prbs_port], "PRBS31", true, cli)
        test_sleep(2)

        s = prbs_status_get(prbs_port, cli)
        name = "status[#{prbs_port}]."
        check_val_str(name + "is_active", s["is_active"], true)
        check_val_str(name + "prbs_test_pattern", s["prbs_test_pattern"], pattern)
        check_val_str(name + "is_sync", s["is_sync"], true)
        check_counter(name + "prbs_err_cnt", s["prbs_err_cnt"], 0)

        # The loopback must be reported by the API
        c = $ts.dut.call("mesa_port_test_conf_get", lb_port)
        check_val_str("test_conf[#{lb_port}].loopback", c["loopback"], "MESA_PORT_LB_" + t[:lb])
    ensure
        # Always restore the ports, also when the checks above fail
        prbs_conf_set([prbs_port], "PRBS31", false, cli)
        lb_set(lb_port, "DISABLED", cli)
    end

    s = prbs_status_get(prbs_port, cli)
    check_val_str("status[#{prbs_port}].is_active", s["is_active"], false)
    c = $ts.dut.call("mesa_port_test_conf_get", lb_port)
    check_val_str("test_conf[#{lb_port}].loopback", c["loopback"], "MESA_PORT_LB_DISABLED")

    # Wait for the loop ports to come up again
    if (!dut_port_state_up(port_list))
        t_e("loop ports are not up after the loopback test")
    end
end

# Wait until the link of all ports is up or down. Returns the wait time, or nil on timeout.
def link_wait(port_list, up, secs)
    t0 = Time.now
    while (Time.now - t0 < secs)
        if (port_list.all? { |p| $ts.dut.call("mesa_port_status_get", p)["link"] == up })
            return (Time.now - t0)
        end
        sleep 0.1
    end
    return nil
end

def port_power_down_set(port, power_down)
    c = $ts.dut.call("mesa_port_conf_get", port)
    c["power_down"] = power_down
    $ts.dut.call("mesa_port_conf_set", port, c)
end

def do_pd_test(t, port_list)
    pd_port = port_list[0]

    # The link must be up before the test
    if (link_wait(port_list, true, 10) == nil)
        t_e("loop ports #{port_list} are not up before the power down")
        return
    end

    begin
        port_power_down_set(pd_port, true)
        # The link partner loses the signal, so both ports must go down
        port_list.each do |p|
            if (link_wait([p], false, 5) == nil)
                t_e("port #{p}: link is still up #{t[:dwell]} s after port #{pd_port} was powered down")
            end
        end
        test_sleep(t[:dwell])
    ensure
        # Always power the port up again, also when the checks above fail
        port_power_down_set(pd_port, false)
    end

    port_list.each do |p|
        tm = link_wait([p], true, 10)
        if (tm == nil)
            t_e("port #{p}: no link after port #{pd_port} was powered up again")
        else
            t_i("port #{p}: link up #{'%.2f' % tm} s after power up")
        end
    end
end

# Run all enabled or selected tests on each loop port pair
sel = table_lookup(test_table, :sel)
loop_port_list.each_slice(2) do |pair|
    txt = "Loop-port-#{pair[0]}-#{pair[1]}-"
    test_table.each do |t|
        next if (t[:sel] != sel)
        test (txt + t[:txt]) do
            if (t[:lb])
                do_lb_test(t, pair)
            elsif (t[:dwell])
                do_pd_test(t, pair)
            else
                do_test(t, pair)
            end
        end
    end
end

test_summary

test "dump" do
    break
    ports = loop_port_list.map { |p| p + 1 }.join(",")
    $ts.dut.run("mesa-cmd deb port prbs #{ports}")
end
