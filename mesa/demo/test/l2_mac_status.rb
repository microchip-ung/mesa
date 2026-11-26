#!/usr/bin/env ruby

# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'

$ts = get_test_setup("mesa_pc_b2b_2x")

#---------- Configuration -----------------------------------------------------

test_table =
[
    {
        txt: "learned",
        frm: [0],
        exp: {learned: 1}
    },
    {
        txt: "moved",
        pre: [0],
        frm: [0],
        frm_idx: 1,
        exp: {moved: 1}
    },
    {
        txt: "aged",
        pre: [0],
        age: 2,
        exp: {aged: 1}
    },
    {
        txt: "replaced",
        pre: [0, 1, 2, 3],
        frm: [4],
        exp: {learned: 1, replaced: 1}
    },
    {
        txt: "learn-failed-static",
        locked: [0, 1, 2, 3],
        frm: [4],
        exp: {learn_failed: 1}
    },
    {
        txt: "learn-failed-dynamic",
        replace_disable: true,
        pre: [0, 1, 2, 3],
        frm: [4],
        exp: {learn_failed: 1}
    },
]

# Send broadcast frame with SMAC, only to make the switch learn the SMAC
def frame_tx(mac, idx)
    $ts.pc.try("sudo ef name f1 eth smac #{mac_to_txt(mac)} tx #{$ts.pc.p[idx]} name f1")
end

def do_test(t)
    # MAC table hash width, the number of bits in the row index
    fam = chip_id_to_family(cap_get("MISC_CHIP_FAMILY"), true)
    n = 11 # Including CARACAL (Luton26), LAN966X and LAN932X (Hallberg)
    case fam
    when "JAGUAR2", "SPARX5"
        n = 13
    when "SERVALT", "LAN969X"
        n = 12
    when "OCELOT"
        n = 10
    end

    # Five MAC addresses, all in the same MAC table row for VID 1.
    # The row is the XOR of N-bit chunks of (VID, MAC), so MAC bits k and N + k cancel.
    macs = (0..4).map do |k|
        mac = ((1 << k) | (1 << (n + k)))
        (0..5).map { |i| (mac >> (8 * (5 - i))) & 0xff }
    end

    # Disable replacing of learned entries
    replace_disable = fld_get(t, :replace_disable, false)
    if (replace_disable)
        if ["CARACAL", "OCELOT", "LAN966X"].include?(fam)
            t_i("Skipped, learned entries are always replaced")
            return
        end
        conf = $ts.dut.call("mesa_mac_table_conf_get")
        conf_org = conf.dup
        conf["replace_disable"] = true
        $ts.dut.call("mesa_mac_table_conf_set", conf)
    end

    # Setup, events are cleared afterwards
    $ts.dut.call("mesa_mac_table_flush")
    locked = fld_get(t, :locked, []).map { |k| macs[k] }
    locked.each do |mac|
        e = { vid_mac: { vid: 1, mac: { addr: mac } }, destination: "#{$ts.dut.p[0]}",
              copy_to_cpu: false, copy_to_cpu_smac: false, locked: true, index_table: false,
              aged: false, cpu_queue: 0 }
        $ts.dut.call("mesa_mac_table_add", e)
    end
    fld_get(t, :pre, []).each do |k|
        frame_tx(macs[k], 0)
    end
    $ts.dut.call("mesa_mac_table_status_get")

    # Events
    idx = fld_get(t, :frm_idx)
    fld_get(t, :frm, []).each do |k|
        frame_tx(macs[k], idx)
    end
    age = fld_get(t, :age)
    if (age > 0)
        # Automatic ageing with short age time
        age_time = $ts.dut.call("mesa_mac_table_age_time_get")
        $ts.dut.call("mesa_mac_table_age_time_set", age)
        test_sleep(3 * age)
        $ts.dut.call("mesa_mac_table_age_time_set", age_time)
    end

    # Check all events
    s = $ts.dut.call("mesa_mac_table_status_get")
    exp = fld_get(t, :exp, {})
    ["learned", "replaced", "moved", "aged", "learn_failed"].each do |fld|
        val = ((s[fld] == true || s[fld] == 1) ? 1 : 0)
        check_counter(fld, val, fld_get(exp, fld.to_sym))
    end

    # Latest address not learned, only reported on LAN932x
    if (fam == "LAN932X" && fld_get(exp, :learn_failed) == 1)
        a = s["vid_mac"]
        check_counter("vid_mac[vid]", a["vid"], 1)
        mac = macs[t[:frm].last]
        check_val_exp("vid_mac[mac]", a["mac"]["addr"] == mac,
                      mac_to_txt(a["mac"]["addr"]), mac_to_txt(mac))
    end

    # Cleanup
    locked.each do |mac|
        $ts.dut.call("mesa_mac_table_del", { vid: 1, mac: { addr: mac } })
    end
    $ts.dut.call("mesa_mac_table_flush")
    if (replace_disable)
        $ts.dut.call("mesa_mac_table_conf_set", conf_org)
    end
end

# Run all or selected test
sel = table_lookup(test_table, :sel)
test_table.each do |t|
    next if (t[:sel] != sel)
    test t[:txt] do
        do_test(t)
    end
end

test_summary
