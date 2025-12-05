#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/suite'

$suite_name = "l2_basics"

run %w{./check_wireing.rb}, {:name => "check_wireing@vcap", :abort_on_err => true}
run %w{./l2_evlan.rb}
run %w{./l2_vcl.rb}
run %w{./l2_tcl.rb}
run %w{./qos_qcl.rb}
run %w{./sec_acl.rb}
run %w{./sec_hacl.rb}
run %w{./sec_racl.rb}
run %w{./l3_ip_uc.rb}
run %w{./l3_ip_mc.rb}
run %w{./l3_ipv6_mc.rb}

