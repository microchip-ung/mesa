#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require_relative 'libeasy/et'
require_relative 'scale_lib'

$ts = get_test_setup("mesa_pc_b2b_2x", {}, "-c less")

scale_test_run

test_summary
