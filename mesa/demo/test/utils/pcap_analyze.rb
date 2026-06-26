#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require 'pp'
require 'open3'
require 'optparse'

$options = {}
OptionParser.new do |opts|
    opts.banner = "Usage: pcap_analyze.rb [options] pcap-file"

    opts.on("-h", "--help", "This message") do |v|
        puts opts
        exit 0
    end

    opts.on("--frame-count [TYPE]", [:all, :pcp], "Counting (all or per PCP) frames in 'count-sec' seconds after 'pre-tx-sec' seconds") do |f|
        $options[:frame_count] = f
    end

    opts.on("-p", "--pre-tx-sec seconds", "Pre TX in seconds before counting frames") do |p|
        $options[:pre_tx_sec] = p.to_i
    end

    opts.on("-c", "--count-sec seconds", "Counting frames in seconds after Pre TX") do |c|
        $options[:count_sec] = c.to_i
    end

    opts.on("--pcp-values x,y,z", Array, "List of PCP values to count") do |p|
        $options[:pcp_values] = p
    end

    opts.on("--exp-count x,y,z", Array, "List of expected frame count per PCP") do |e|
        $options[:exp_count] = e
    end

    opts.on("--exp-tolerance x,y,z", Array, "List of expected tolerance in frame count per PCP") do |t|
        $options[:exp_tolerance] = t
    end

    opts.on("--exp-cycle microsec", "Expected TAS cycle time") do |cyc|
        $options[:exp_cycle] = cyc.to_i
    end

    opts.on("--exp-open-ratio x,y,z", Array, "List of expected PCP gate-open percentage (0-100) of the cycle, used to size the hole-vs-new-interval threshold") do |r|
        $options[:exp_open_ratio] = r
    end

    opts.on("--strict-priority", "Strict-priority invariant instead of per-PCP tolerances: the highest-rate PCP must keep the egress (within its --exp-tolerance) and the combined count of the zero-expected PCPs (the 'leak') must not exceed the highest PCP's shortfall (+ --sp-slack). Robust to host tx jitter that briefly gaps the highest-priority stream.") do
        $options[:strict_priority] = true
    end

    opts.on("--sp-slack N", "Extra frames of slack on the strict-priority leak<=shortfall check (counting-window edge effects)") do |n|
        $options[:sp_slack] = n.to_i
    end
end.parse!

RATE_MATCH_MIN_WINDOW = 0.25

if $options[:frame_count].nil?
    $stderr.puts "--frame-count is missing"
    exit 1
end

if $options[:frame_count] == :pcp
    if $options[:pcp_values].nil?
        $stderr.puts "--pcp-values is missing"
        exit 2
    end
end

if $options[:count_sec].nil?
    $stderr.puts "--count-sec is missing"
    exit 3
end

if $options[:exp_count].nil?
    $stderr.puts "--exp-count is missing"
    exit 3
end

if ARGV.size == 0
    $stderr.puts "pcap-file parameter is missing"
    exit 4
end

if !File.exist? ARGV[0]
    $stderr.puts "pcap file: #{ARGV[0]} does not exist"
    exit 5
end

$pcap_file = ARGV[0]
size = File.size?($pcap_file)

puts "Analyze #{$pcap_file} size #{size}"

pre_tx_sec = 0
if ($options[:pre_tx_sec] != nil)
    pre_tx_sec = $options[:pre_tx_sec]
end

exp_tolerance = Array.new(8,"0")
if ($options[:exp_tolerance] != nil)
    exp_tolerance = $options[:exp_tolerance]
end

exp_cycle_f = 0.0
max_diff_percent = 2.0
max_diff_floor_sec = 0.000160
new_interval_gap = Array.new(8, 0.0)
if ($options[:exp_cycle] != nil)
    exp_cycle_f = $options[:exp_cycle].to_f / 1000000  # Convert expected cycle from micro seconds to floating point seconds
    max_diff = [((exp_cycle_f / 100) * max_diff_percent), max_diff_floor_sec].max
    # A new gate interval is a PCP change or a gap past half that PCP's closed-gate time.
    # Falls back to half the cycle when the open ratio is unknown.
    ($options[:pcp_values] || []).each_index do |pcp_idx|
        open_ratio = $options[:exp_open_ratio] ? ($options[:exp_open_ratio][pcp_idx].to_f / 100) : 0.5
        new_interval_gap[pcp_idx] = (exp_cycle_f * (1.0 - open_ratio)) / 2
    end
end

count_sec = $options[:count_sec]

pre_tx_time = 0
last_time = 0
old_last_time = 0
count = 0
pcp_count = Array.new(8,0)
rx_time = Array.new(8,1000.000000)
min_cycle = Array.new(8,100.000000)
max_cycle = Array.new(8,0.000000)
frame_size = 500
frame_time = ((frame_size + 20) * 8).to_f / 1000000000
$short_cycle = Array.new(8,0)
$long_cycle = Array.new(8,0)
$ok_cycle = Array.new(8,0)
$hole_count = Array.new(8,0)
curr_pcp = 8    # 8 is not a valid PCP
distance_count = 0

Open3.popen2e("tcpdump -ttttt -en -r #{$pcap_file}") do |stdin, stdout, wait_thr|
    pid = wait_thr.pid # pid of the started process.
    stdin.close
    stdout.each_line do |line|
        if ($options[:frame_count] == :all)
            if /\d\d:\d\d:(\d\d\.\d+)\s/ =~ line
                last_time = $1.to_f # relative time from first line in seconds (floating)
                if (pre_tx_sec != 0)    # count the 'pre-tx' seconds - if any
                    count += 1
                    if (last_time > pre_tx_sec)
                        puts "Pre TX time has elapsed counted #{count} frames. Duration  #{last_time}"
                        count = 0
                        pre_tx_sec = 0
                        pre_tx_time = last_time
                    end
                else                # count the 'counting' seconds
                    count += 1
                    if (last_time > (pre_tx_time + count_sec))
                        puts "count_sec time has elapsed counted #{count} frames. Duration #{last_time - pre_tx_time} count_sec #{count_sec}"
                        break
                    end
                end
            end
        end
        if ($options[:frame_count] == :pcp)
            if /\d\d:\d\d:(\d\d\.\d+) .+ vlan \d+, p (\d+)/ =~ line
                pcp_value = $2 # The PCP value
                if ((pcp_idx = $options[:pcp_values].index(pcp_value.to_s)) != nil)   # Check if this PCP is an expected value
                    last_time = $1.to_f # Relative time from first line in seconds (floating)
                    if (pre_tx_sec != 0)    # Count the 'pre-tx' seconds - if any
                        count += 1
                        if (last_time > pre_tx_sec)
                            puts "Pre TX time has elapsed counted #{count} frames. Duration  #{last_time}"
                            pre_tx_sec = 0
                            pre_tx_time = last_time
                        end
                    else                # Count the 'count_sec' seconds
                        pcp_count[pcp_idx] += 1
                        if ($options[:exp_cycle] != nil)  # Check if TAS cycle time must be checked
                            distance = (old_last_time != 0) ? (last_time - old_last_time) : 0  # Distance to previous frame
                            if ((distance > (frame_time * 2)) && (distance < (frame_time * 50)))
                                distance_count += 1
                            end
                            if ((curr_pcp == pcp_value) && (distance > (frame_time * 50)) && (distance <= new_interval_gap[pcp_idx]))
                                # A hole inside an open interval - not a new interval, most likely a lossy capture
                                $hole_count[pcp_idx] += 1
                                puts("hole  pcp_idx #{pcp_idx}  last_time #{last_time}  gap #{distance}") if ($hole_count.sum <= 10)
                            end
                            old_last_time = last_time

                            if ((curr_pcp != pcp_value) || (distance > new_interval_gap[pcp_idx]))  # This is a new PCP or "long" time since last received - new SAT interval. Cycle time for this PCP can possibly be calculated
                                if (rx_time[pcp_idx] != 1000.000000)    # A previous time for this PCP is valid - calculate the TAS cycle time
                                    cycle_time = last_time - rx_time[pcp_idx]  # Calculate cycle time
                                    if (cycle_time < (exp_cycle_f - max_diff)) # Count cycles too short
                                        $short_cycle[pcp_idx] += 1
                                        puts("short  pcp_idx #{pcp_idx}  last_time #{last_time}  cycle_time #{cycle_time}  diff #{exp_cycle_f - cycle_time}  max_diff #{max_diff}  percent #{((exp_cycle_f - cycle_time) / exp_cycle_f) * 100}")
                                    elsif (cycle_time > (exp_cycle_f + max_diff)) # Count cycles too long
                                        $long_cycle[pcp_idx] += 1
                                        puts("long  pcp_idx #{pcp_idx}  last_time #{last_time}  cycle_time #{cycle_time}  diff #{cycle_time - exp_cycle_f}  max_diff #{max_diff}  percent #{((cycle_time - exp_cycle_f) / exp_cycle_f) * 100}")
                                    else
                                        $ok_cycle[pcp_idx] += 1
                                    end
                                    max_cycle[pcp_idx] = (cycle_time > max_cycle[pcp_idx]) ? cycle_time : max_cycle[pcp_idx]
                                    min_cycle[pcp_idx] = (cycle_time < min_cycle[pcp_idx]) ? cycle_time : min_cycle[pcp_idx]
                                end
                                rx_time[pcp_idx] = last_time
                            end
                        end
                        if (last_time > (pre_tx_time + count_sec))
                            puts "count_sec time has elapsed counted #{pcp_count} frames. Duration #{last_time - pre_tx_time} count_sec #{count_sec}"
                            break
                        end
                    end
                    curr_pcp = pcp_value    # Also during 'pre-tx', so counting starting mid interval is not a new interval
                end
            end
        end
    end
#    exit_status = wait_thr.value # Process::Status object returned.
end

$pcap_saved = false
def save_pcap_file
    if (!$pcap_saved)
        copy_file_name = "#{$pcap_file}.#{Time.now.nsec}"
        puts"Saved #{$pcap_file} to #{copy_file_name}"
        system("date")
        system("cp #{$pcap_file} #{copy_file_name}")
    end
    $pcap_saved = true
end

# Collect failures instead of exiting at the first one, so a failing check does not hide the hole and cycle statistics
$analyze_failed = false
def analyze_failed(msg)
    $stderr.puts msg
    $analyze_failed = true
end

# Keep a copy of the capture whatever failed. It is the only evidence left
def analyze_exit(success_msg)
    if ($analyze_failed)
        save_pcap_file
        exit 7
    end
    puts success_msg
    exit 0
end

if (last_time < (pre_tx_time + count_sec))
    actual_window = last_time - pre_tx_time
    if ($options[:rate_match] && $options[:frame_count] == :all && pre_tx_sec == 0 && actual_window >= RATE_MATCH_MIN_WINDOW)
        scaled = (count.to_f * count_sec / actual_window).round
        puts "count_sec time has NOT elapsed. rate-match scales counted #{count} over #{actual_window} to #{scaled} for count_sec #{count_sec}"
        count = scaled
    else
        if ($options[:frame_count] == :all)
            puts "count_sec time has NOT elapsed. counted #{count}. pre_tx_time #{pre_tx_time} last_time #{last_time} count_sec #{count_sec}"
        end
        if ($options[:frame_count] == :pcp)
            puts "count_sec time has NOT elapsed. counted #{pcp_count}. pre_tx_time #{pre_tx_time} last_time #{last_time} count_sec #{count_sec}"
        end
        save_pcap_file
    end
end

if ($options[:frame_count] == :all)
    exp = $options[:exp_count][0].to_i
    tolerance = exp_tolerance[0].to_i
    off = 0.to_f
    off = (exp) ? (((count.to_f - exp) / exp) * 100).to_f : 99999
    if ((count > (exp + tolerance)) || (count < (exp - tolerance)))
        analyze_failed("Analyze failed. Not expected number of frames counted.  off #{off}  Counted: #{count}  Expected: #{exp}  Tolerance: #{tolerance}")
    end

    analyze_exit("------Analyze succeeded.  off #{off}------")
end

if ($options[:frame_count] == :pcp && $options[:strict_priority])
    # Strict-priority invariant, robust to host tx jitter. The highest-rate PCP
    # (largest exp-count) must carry the egress within its tolerance; the
    # combined "leak" of the zero-expected PCPs must not exceed the highest
    # PCP's shortfall (+ slack). This tolerates a work-conserving scheduler
    # handing an idle egress slot to the next queue when the highest stream
    # momentarily gaps, but still fails a real bug (highest under-delivering
    # below its tolerance, or a leak larger than the egress the highest left).
    exp = $options[:exp_count].map { |x| x.to_i }
    exp_high = exp.max
    high_idx = exp.index(exp_high)
    if (exp_high == 0)
        $stderr.puts "Analyze failed (strict-priority): no highest-rate PCP (all exp-count are zero)"
        exit 7
    end
    counted_high = pcp_count[high_idx]
    high_tol = exp_tolerance[high_idx].to_i
    shortfall = exp_high - counted_high
    slack = ($options[:sp_slack] != nil) ? $options[:sp_slack] : 0
    leak = 0
    exp.each_with_index { |e, i| leak += pcp_count[i] if (e == 0) }
    high_pcp = $options[:pcp_values][high_idx]
    problem = false
    if (counted_high < (exp_high - high_tol))
        $stderr.puts "Analyze failed (strict-priority): highest PCP #{high_pcp} under-delivered. Counted: #{counted_high}  Expected: #{exp_high}  Tolerance: #{high_tol}"
        problem = true
    end
    if (leak > (shortfall + slack))
        $stderr.puts "Analyze failed (strict-priority): low-priority leak #{leak} exceeds PCP #{high_pcp} shortfall #{shortfall} + slack #{slack}"
        problem = true
    end
    if (problem)
        save_pcap_file
        exit 7
    end
    puts "------strict-priority OK. highest PCP #{high_pcp} #{counted_high}/#{exp_high} (tol #{high_tol})  shortfall #{shortfall}  leak #{leak} (slack #{slack})  counts #{pcp_count}------"
    exit 0
end

if ($options[:frame_count] == :pcp)
    $options[:pcp_values].each_with_index do |pcp_value, pcp_idx|
        count = pcp_count[pcp_idx]
        exp = $options[:exp_count][pcp_idx].to_i
        tolerance = exp_tolerance[pcp_idx].to_i
        off = 0.to_f
        off = (exp != 0) ? (((count.to_f - exp) / exp) * 100) : 99999
        if ((count > (exp + tolerance)) || (count < (exp - tolerance)))
            analyze_failed("Analyze failed. Not expected number of frames counted. pcp #{pcp_value}  off #{off}  Counted: #{count}  Expected: #{exp}  Tolerance: #{tolerance}")
        else
            puts "------Expected number of frames counted. pcp #{pcp_value}  off #{off}------"
        end
    end

    if ($options[:exp_cycle] != nil)
        $options[:pcp_values].each_with_index do |pcp_value, pcp_idx|
            min = min_cycle[pcp_idx]
            max = max_cycle[pcp_idx]
            short = $short_cycle[pcp_idx]
            long = $long_cycle[pcp_idx]
            if ((short > 6) || (long > 8))
                analyze_failed("Analyze failed.  Cycle time is not as expected. pcp #{pcp_value}  exp_cycle_f #{exp_cycle_f}")
                puts "min #{min}  max #{max}  min_lim #{exp_cycle_f - max_diff}  max_lim #{exp_cycle_f + max_diff}\n\
                      min_percent #{((exp_cycle_f - min) / exp_cycle_f) * 100}  max_percent #{((max - exp_cycle_f) / exp_cycle_f) * 100}"
                puts "short #{short}  long #{long}  distance_count #{distance_count}  frame_time #{frame_time}"
            end
            # No cycle at all was measured. Do not report an unchecked cycle time as expected
            if (($options[:exp_count][pcp_idx].to_i != 0) && (($ok_cycle[pcp_idx] + short + long) == 0))
                analyze_failed("Analyze failed.  No cycle measured. pcp #{pcp_value}  exp_cycle_f #{exp_cycle_f}  counted #{pcp_count[pcp_idx]}")
            end
        end
        cycle_txt = "distance_count #{distance_count}  ok_cycle #{$ok_cycle}  short_cycle #{$short_cycle}  long_cycle #{$long_cycle}  hole_count #{$hole_count}"
        # A hole is a gap inside an open gate interval. Print the statistics also when something failed
        if ($analyze_failed)
            puts "Cycle length measured. #{cycle_txt}"
        else
            puts "------Expected cycle length measured. #{cycle_txt}------"
        end
    end

    analyze_exit("------Analyze succeeded.------")
end
