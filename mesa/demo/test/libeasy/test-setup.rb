#!/usr/bin/env ruby

# Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

require 'pp'
require 'uri'
require 'json'
require 'open3'
require 'socket'
require "base64"
require 'net/http'
require "packetfu"
require 'yaml'

CMD_TIMEOUT_SECS = (ENV["ET_CMD_TIMEOUT_SECS"] || 300).to_i
# Exit status of the stdin size guard and of a command the DUT shell lost, and how long a DUT command may take to start
STDIN_CORRUPT_EXIT = 222
CMD_LOST_EXIT = 223
CMD_START_TIMEOUT_SECS = (ENV["ET_CMD_START_TIMEOUT_SECS"] || 30).to_i
# How many times a DUT command/stdin is sent or the console resynced before giving up
GENERIC_MAX_ATTEMPTS = 3

class CliIO
    attr_accessor :timeout

    def initialize scheme, istream, ostream
        @scheme = scheme
        @input_buf = ""
        @timeout = 5
        @istream = istream
        @ostream = ostream
        @delim = "#"
    end

    def sanitize_line l
        stack = []
        l.each_byte do |b|
            case b
            when 8
                stack.pop
            else
                stack << b
            end
        end

        return stack.pack("c*")
    end

    def poll_stdin_ timeout_ = nil
        to = @timeout
        if timeout_
            to = timeout_
        end

        rs, ws = IO.select([@istream], [], [], to)
        if rs != nil and r = rs[0]
            x = r.read_nonblock(128)
            @input_buf << x
            return true
        else
            return false
        end
    end

    def poll_stdin timeout_ = nil
        to = @timeout
        if timeout_
            to = timeout_
        end

        if poll_stdin_ to
            @input_buf = sanitize_line @input_buf
            return true
        end
        return false
    end

    def pop_line
        case @scheme
        when "easytest"
            o = @input_buf.partition("\n")
        when "telnet", "termhub"
            o = @input_buf.partition("\r\n")
        else
            raise "scheme not supported"
        end
        if o[1].size >= 1
            @input_buf = o[2]
            return o[0]
        else
            return nil
        end
    end

    def read_one_line
        while true do
            l = pop_line
            if l.nil?
                if !poll_stdin
                    return nil
                end
            else
                return l
            end
        end
    end

    def get_cursor
      @input_buf = ""
      send ""
      sleep 0.1
      poll_stdin 0.1

      while l = pop_line
      end

      x = @input_buf
      @input_buf = ""

      return x
    end

    def read_line_expect_end pattern
      while true
        while l = pop_line
          yield l
        end

        if @input_buf.match pattern
          @input_buf = ""
          return true
        end

        if !poll_stdin
          raise "pattern not found"
        end
      end
    end

    def read_line_expect_out_end pattern
      while true
        while l = pop_line
          yield l
          if l.match pattern
            return true
          end
        end

        if @input_buf.match pattern
          @input_buf = ""
          return true
        end

        if !poll_stdin
          raise "pattern not found"
        end
      end
    end

    def read_line_expect_retry pattern, total_timeout, retry_timeout, retry_cmd = nil
      timeout_before = @timeout
      @timeout = retry_timeout
      match = false

      start = Time.now
      while Time.now - start < total_timeout
        begin
          match = read_line_expect_out_end pattern do |l|
            if block_given?
              yield l
            else
              console l
            end
          end
          if match
            break
          end
        rescue
          if retry_cmd
            send retry_cmd
          end
        end
      end

      @timeout = timeout_before
      if not match
        raise "pattern not found"
      end
    end

    def flush_input
        poll_stdin 0.1
        x = @input_buf
        @input_buf = ""
        return x
    end

    def send s
        @ostream.print s + "\r"
        @ostream.flush
    end

    def write s
        @ostream.write s
        @ostream.flush
    end

    def send_return
        @ostream.print "\r"
        @ostream.flush
    end

    def cmd_delim s
        @delim = s
    end

    def send_break
        if @scheme == "telnet"
            @ostream.write [0xff, 0xf3].pack("C*")
            @ostream.flush
        else
            @ostream.write "\x1b[24~"
            @ostream.flush
        end
        sleep 0.1
    end

    def sysrq cmd
        send_break
        @ostream.write(cmd)
        @ostream.flush
    end

    def cmd s
        send s
        r = []
        first = true
        read_line_expect_end @delim do |l|
            r << l
            if not first
                yield l if block_given?
            end
            first = false
        end

        return r.drop(1)
    end
end


def method_apply_result method, status
    if status != 0
        case method
        when "run"
            raise TestAbortException, ""   # Mark failed test as failed and stop test execution
        when "try"
            $test_stack[-1][:cnt_err] += 1 # Mark failed test as failed and continue
        end
    else
        case method
        when "try_err"
            $test_stack[-1][:cnt_err] += 1 # Mark passed test as failed and continue
        when "run_err"
            raise TestAbortException, ""   # Mark failed test as failed and stop test execution
        end

    end
end


class MesaDut
    attr_accessor :api, :p, :port_list, :looped_port_list, :looped_port_list_10g, :io, :port_admin, :pcb, :cap

    def initialize api, url, ports, looped_ports, looped_ports_10g, port_admin, pcb, cap
        @api = api
        @p = ports
        @port_list = ports
        @looped_port_list = looped_ports
        @looped_port_list_10g = looped_ports_10g
        @port_admin = port_admin
        @pcb = pcb
        @cap = cap
        @dut_term = URI(url)
        @stream = TCPSocket.open(@dut_term.host, @dut_term.port)

        if @dut_term.scheme == "telnet"
            @stream.write [0xff, 0xfb, 0x03, 0xff, 0xfd, 0x03, 0xff, 0xfd, 0x01].pack("C*")
            IO.select([@stream], nil, nil, 1)
            @stream.recv_nonblock 1024
        end

        @io = CliIO.new @dut_term.scheme, @stream, @stream
        @buf = []
        @background_jobs = {}
    end

    def mute
        @io.send "stty -echo"
        @io.flush_input
        @io.send "export PS1=\"\""
        @io.send "export PS2=\"\""
        @io.send "export PS3=\"\""
        @io.send "export PS4=\"\""
        @io.flush_input
    end

    def unmute
        @io.send "stty echo"
        @io.send "export PS1=\"# \""
        @io.send "export PS2=\"> \""
        @io.send "echo done"
        @io.flush_input
    end

    # Run cli command. Stop test if error.
    def run cmd, *args
        execute cmd, "run", *args
    end

    def run_err cmd
        execute cmd, "run_err"
    end

    # ignore errors
    def run_ignore cmd, *args
        execute cmd, "try_ignore", *args
    end

    # Run cli command wrapped with json. Stop test if error.
    def call cmd, *args
        call_execute cmd, "run", *args
    end

    # Same as 'call' but expect an error.
    def call_err cmd, *args
        call_execute cmd, "run_err", *args
    end

    # Same as 'call' but don't stop if error.
    def try cmd, *args
        call_execute cmd, "try", *args
    end

    # Same as 'try' but expect an error.
    def try_err cmd, *args
        call_execute cmd, "try_err", *args
    end

    # Same as 'try' but ignore errors and always report the test as passed.
    def try_ignore cmd, *args
        call_execute cmd, "try_ignore", *args
    end

    def linux_login
        @io.read_line_expect_retry /login:/, 180, 2, ""
        @io.read_line_expect_retry /#/, 10, 1, "root"
        @io.cmd "echo 4 > /proc/sys/kernel/printk"
    end

    def terminal_alive timeout
        @io.timeout = timeout
        @io.read_one_line
    end

    def poll_input
        # TODO, this should run in a background thread
        @io.poll_stdin_

        while l = @io.pop_line
            ts_now = Time.now
            ts = ts_now.to_f
            msg = nil
            case l
            when /ER-M-(\d+)-(\d+\.\d+)-RUN\s+(.*)/
                msg = {:type => :run, :pid => $1.to_i, :ts => ts, :data => $3}

            when /ER-([LCT])-(\d+)-(\d+\.\d+)-STDOUT\s(.*)/
                # T (timeout) and C (too long) chunks are continued by the next STDOUT line
                @out_partial ||= {}
                data = @out_partial[$2.to_i] ? $4 : $4.lstrip
                @out_partial[$2.to_i] = ($1 != "L")
                msg = {:type => :out, :pid => $2.to_i, :ts => ts, :data => data, :partial => ($1 != "L")}

            when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDERR\s+(.*)/
                msg = {:type => :err, :pid => $1.to_i, :ts => ts, :data => $3}

            when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDIN\s+(.*)/
                msg = {:type => :in, :pid => $1.to_i, :ts => ts, :data => $3}

            when /ER-M-(\d+)-(\d+\.\d+)-EXIT\s+(.*)/
                @out_partial.delete($1.to_i) if @out_partial
                msg = {:type => :res, :pid => $1.to_i, :ts => ts, :data => $3}

            when /^\s*ET-SYNC-(\d+)\s*$/
                msg = {:type => :sync, :pid => nil, :ts => ts, :data => $1.to_i}

            else
                # none-matched lines are matched as console messages in the xml
                # stream
                console l
            end

            next if msg.nil?

            bg_job = @background_jobs[msg[:pid]]
            if bg_job.nil?
                @buf << msg
                next
            end

            # Sink output from background processes to the XML stream such that
            # we can easily see where the messages was emitted
            ts_begin = bg_job[:ts_begin]
            ts = ts_begin + msg[:ts]
            attrs = {"pid" => msg[:pid], "name" => bg_job[:name], "on" => bg_job[:on], "ts_rel" => xml_ts_diff(ts_begin, ts), "ts" => xml_ts(ts_now)}

            case msg[:type]
            when :out
                xml_tag "bg_stdout", msg[:data], attrs
                bg_job[:out] += msg[:data]

            when :err
                xml_tag "bg_stderr", msg[:data], attrs
                bg_job[:err] += msg[:data]

            when :in
                # Does this make any sense??
                xml_tag "bg_stdin", msg[:data], attrs

            when :res
                attrs["exitstatus"] = msg[:data].to_i
                xml_tag "bg_end", nil, attrs
                bg_job[:res] = msg[:data].to_i
            end
        end
    end

    def pid_for_cmd(cmd, timeout)
        # Search for PID, return nil if the command does not start within timeout
        start = Time.now
        while true
            poll_input
            i = @buf.index {|l| l[:type] == :run}

            if i
                res = @buf[i]
                @buf.delete_at i
                return res
            end
            if timeout > 0 and (Time.now - start) > timeout
                # A garbled RUN marker must not cause a resend, so adopt the first output of an unknown pid
                l = @buf.find {|x| [:out, :err, :res].include?(x[:type]) and @background_jobs[x[:pid]].nil?}
                return {:type => :run, :pid => l[:pid], :ts => l[:ts], :data => cmd} if l
                return nil
            end
        end
    end

    # Bring the DUT shell back to a clean prompt (open quote, stuck base64decode, half line)
    def resync
        GENERIC_MAX_ATTEMPTS.times do
            @resync_id = (@resync_id || 0) + 1
            @io.write("\x03")
            sleep(0.2)
            @io.send_return
            @io.send("echo ET-SYNC-#{@resync_id}")
            deadline = Time.now + 5
            while Time.now < deadline
                poll_input
                if @buf.any? {|l| l[:type] == :sync and l[:data] == @resync_id}
                    # Drop anything left over from the lost command
                    @buf.clear
                    @io.flush_input
                    return true
                end
            end
        end
        return false
    end

    # Send a command with the given block, resync and resend if the DUT shell never started it
    def start_cmd(cmd, method = nil)
        GENERIC_MAX_ATTEMPTS.times do |i|
            ts_begin = Time.now
            yield
            pid = pid_for_cmd(cmd, CMD_START_TIMEOUT_SECS)
            return pid if pid
            break if i == GENERIC_MAX_ATTEMPTS - 1
            t_i("DUT console lost '#{cmd}', resyncing and resending (#{i + 1}/#{GENERIC_MAX_ATTEMPTS - 1})")
            if method
                # Log the lost attempt as a resent run, so the reports do not count it as a failure
                xml_tag_start("#{method}", {"on" => "dut", "cmd" => cmd, "ts" => xml_ts(ts_begin), "pid" => 0})
                xml_tag("#{method}_end", nil, {"pid" => 0, "ts_rel" => xml_ts_diff(ts_begin, Time.now), "ts" => xml_ts(Time.now), "on" => "dut",
                                                "exitstatus" => CMD_LOST_EXIT, "resend" => "console lost command"})
                xml_tag_end("#{method}")
            end
            break if !resync
        end
        raise "Console unresponsive: '#{cmd}' did not start within #{CMD_START_TIMEOUT_SECS}s, #{GENERIC_MAX_ATTEMPTS} attempts"
    end

    def poll_cmd_output pid
        res = []

        poll_input if (!@buf.any? {|l| l[:pid] == pid or l[:type] == :other})

        i = @buf.reject! do |l|
            if l[:pid] == pid or l[:type] == :other
                res << l
                true
            else
                false
            end
        end

        return res
    end

    def bg name, cmd, flags = []
        # Issue the command
        pid = start_cmd(cmd) { @io.send("er -b -l /tmp/console-er -- #{cmd}") }
        ts_begin = Time.now
        xml_tag "bg", nil, {"on" => "dut", "name" => name, "cmd" => cmd, "ts" => xml_ts(ts_begin), "pid" => pid[:pid]}
        @background_jobs[pid[:pid]] = {:ts_begin => ts_begin, :out => "", :err => "", :in => "", :name => name, :on => "dut"}

        return pid
    end

    def bg_exitstatus pid
        poll_cmd_output(pid)
        @background_jobs[pid[:pid]][:res]
    end

    def bg_sink pid
        raise "not implemented"
    end

    def execute cmd, method, stdin = nil
        res = nil
        GENERIC_MAX_ATTEMPTS.times do |i|
            res = execute_once(cmd, method, stdin)
            break if (stdin.nil? || res[:res] != STDIN_CORRUPT_EXIT)
            t_i("DUT console corrupted stdin for '#{cmd}', resending (#{i + 1}/#{GENERIC_MAX_ATTEMPTS})")
        end
        raise "DUT console corrupted stdin #{GENERIC_MAX_ATTEMPTS} times for '#{cmd}'" if (stdin && res[:res] == STDIN_CORRUPT_EXIT)
        method_apply_result method, res[:res]
        return res
    end

    def execute_once cmd, method, stdin
        # Issue the command
        pid = start_cmd(cmd, method) do
            if stdin
                data = stdin + "\n"
                lines64 = Base64.encode64(data).split "\n"
                @io.send "base64decode /tmp/input-buf"
                lines64.each do |l|
                    @io.send l
                end
                @io.send ""
                @io.send ""
                # Refuse to run the command if the decoded input does not have the size that was sent
                guard = "[ \\$(wc -c < /tmp/input-buf) -eq #{data.bytesize} ] || exit #{STDIN_CORRUPT_EXIT}; "
                @io.send "er -l /tmp/console-er -- sh -c \"#{guard}#{cmd}\" < /tmp/input-buf"
            else
                @io.send "er -l /tmp/console-er -- sh -c \"#{cmd}\""
            end
        end

        ts_begin = Time.now
        xml_tag_start "#{method}", {"on" => "dut", "cmd" => cmd, "ts" => xml_ts(ts_begin),
                                    "pid" => pid[:pid]}
        res_out = ""
        res_err = ""
        last_io = Time.now   # last time the DUT produced anything for this cmd

        while true
            t = poll_cmd_output(pid[:pid])

            if t.empty?
                if CMD_TIMEOUT_SECS > 0 and (Time.now - last_io) > CMD_TIMEOUT_SECS
                    attrs = {"pid" => pid[:pid], "ts" => xml_ts(Time.now),
                             "on" => "dut", "exitstatus" => "timeout"}
                    xml_tag "#{method}_end", nil, attrs
                    xml_tag_end "#{method}"
                    raise "DUT unresponsive: no output for #{CMD_TIMEOUT_SECS}s waiting for '#{cmd}' (pid #{pid[:pid]})"
                end
                next
            end
            last_io = Time.now

            t.each do |l|
                yield l if block_given?

                ts = ts_begin + (l[:ts] - pid[:ts])
                attrs = {"pid" => pid[:pid], "ts_rel" => xml_ts_diff(ts_begin, ts),
                         "ts" => xml_ts(ts), "on" => "dut"}

                case l[:type]
                when :out
                    data = l[:partial] ? l[:data] : (l[:data] + "\n")
                    xml_tag "#{method}_stdout", data, attrs
                    res_out += data
                when :err
                    xml_tag "#{method}_stderr", l[:data], attrs
                    res_err += l[:data]
                when :in
                    xml_tag "#{method}_stdin", l[:data], attrs
                when :res
                    attrs["exitstatus"] = l[:data].to_i
                    # Tell the log parser that this attempt is resent, so it is not counted as a failure
                    attrs["resend"] = "corrupted stdin" if (stdin && attrs["exitstatus"] == STDIN_CORRUPT_EXIT)
                    xml_tag "#{method}_end", nil, attrs
                    xml_tag_end "#{method}"
                    return { :out => res_out, :err => res_err, :res => l[:data].to_i }
                end
            end
        end
    end

    def call_execute cmd, method, *args
        t_d "#{__LINE__}: #{cmd} #{args.to_json.to_s.size}"
        cli = (cmd.start_with?("mera") ? "mera" : "mesa")
        res = execute "#{cli}-cmd -i call #{cmd}", method, args.to_json

        if res[:res] > 0
            o = {}
        else
            # Extract the outermost {...} object in case stray output got glued onto the reply.
            json_start = res[:out].index("{")
            json_end = res[:out].rindex("}")
            raise "No JSON object found in reply: #{res[:out]}" if json_start.nil? || json_end.nil?
            j = JSON.parse(res[:out][json_start..json_end])
            o = j["result"].reject{|x| x.nil? }
        end

        if o.size == 0
            return nil
        elsif o.size == 1
            return o[0]
        else
            return o
        end
    end
end

class TestPCRemote
    attr_accessor :p

    def initialize url, ports, easytest_server
        @p = ports
        @dut_term = URI(url)
        @stream = TCPSocket.open(@dut_term.host, @dut_term.port)
        @io = CliIO.new "easytest", @stream, @stream
        @buf = []
        @background_jobs = {}
        @easytest_server = easytest_server
    end

    def poll_input
        @io.poll_stdin_

        while l = @io.pop_line
            ts_now = Time.now
            ts = ts_now.to_f
            msg = nil
            case l
            when /ER-M-(\d+)-(\d+\.\d+)-RUN\s+(.*)/
                msg = {:type => :run, :pid => $1.to_i, :ts => ts, :data => $3}

            when /ER-([LCT])-(\d+)-(\d+\.\d+)-STDOUT\s(.*)/
                # T (timeout) and C (too long) chunks are continued by the next STDOUT line
                @out_partial ||= {}
                data = @out_partial[$2.to_i] ? $4 : $4.lstrip
                @out_partial[$2.to_i] = ($1 != "L")
                msg = {:type => :out, :pid => $2.to_i, :ts => ts, :data => data, :partial => ($1 != "L")}

            when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDERR\s+(.*)/
                msg = {:type => :err, :pid => $1.to_i, :ts => ts, :data => $3}

            when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDIN\s+(.*)/
                msg = {:type => :in, :pid => $1.to_i, :ts => ts, :data => $3}

            when /ER-M-(\d+)-(\d+\.\d+)-EXIT\s+(.*)/
                @out_partial.delete($1.to_i) if @out_partial
                msg = {:type => :res, :pid => $1.to_i, :ts => ts, :data => $3}

            else
                # none-matched lines are matched as console messages in the xml
                # stream
                console l
            end

            next if msg.nil?

            bg_job = @background_jobs[msg[:pid]]
            if bg_job.nil?
                @buf << msg
                next
            end

            # Sink output from background processes to the XML stream such that
            # we can easily see where the messages was emitted
            ts_begin = bg_job[:ts_begin]
            ts = ts_begin + msg[:ts]
            attrs = {"pid" => msg[:pid], "name" => bg_job[:name], "on" => bg_job[:on], "ts_rel" => xml_ts_diff(ts_begin, ts), "ts" => xml_ts(ts_now)}

            case msg[:type]
            when :out
                xml_tag "bg_stdout", msg[:data], attrs
                bg_job[:out] += msg[:data]

            when :err
                xml_tag "bg_stderr", msg[:data], attrs
                bg_job[:err] += msg[:data]

            when :in
                # Does this make any sense??
                xml_tag "bg_stdin", msg[:data], attrs

            when :res
                attrs["exitstatus"] = msg[:data].to_i
                xml_tag "bg_end", nil, attrs
                bg_job[:res] = msg[:data].to_i
            end
        end
    end

    def pid_for_cmd cmd
        # Search for PID, give up if the command never starts
        start = Time.now
        while true
            poll_input
            i = @buf.index {|l| l[:type] == :run}

            if i
                res = @buf[i]
                @buf.delete_at i
                return res
            end
            if CMD_TIMEOUT_SECS > 0 and (Time.now - start) > CMD_TIMEOUT_SECS
                raise "Console unresponsive: '#{cmd}' did not start within #{CMD_TIMEOUT_SECS}s"
            end
        end
    end

    def poll_cmd_output pid
        res = []

        poll_input if (!@buf.any? {|l| l[:pid] == pid or l[:type] == :other})

        i = @buf.reject! do |l|
            if l[:pid] == pid or l[:type] == :other
                res << l
                true
            else
                false
            end
        end

        return res
    end


    # Run cli command. Stop test if error.
    def run cmd
        execute cmd, "run"
    end

    # Same as 'run' but expect an error.
    def run_err cmd
        execute cmd, "run_err"
    end

    # Same as 'run' but don't stop if error.
    def try cmd
        execute cmd, "try"
    end

    # Same as 'try' but expect an error.
    def try_err cmd
        execute cmd, "try_err"
    end

    # Same as 'try' but ignore errors and always report the test as passed.
    def try_ignore cmd
        execute cmd, "try_ignore"
    end

    # Same as 'run' but stderr is treated as informational (not a test failure).
    def run_with_stderr_as_info cmd
        execute cmd, "run", error_is_info: true
    end

    # Same as 'try' but stderr is treated as informational (not a test failure).
    def try_with_stderr_as_info cmd
        execute cmd, "try", error_is_info: true
    end

    def bash_function cmd
        @io.write "#{cmd}\n"
    end

    def execute cmd, method, error_is_info: false
        #t_i "IO-Write: er -l ./.er.lock -- #{cmd}"
        @io.write "er -l ./.er.lock -- #{cmd}\n"
        #t_i "IO-Write: done"

        pid = pid_for_cmd cmd

        ts_begin = Time.now
        xml_tag_start "#{method}", {"on" => "pc-remote", "cmd" => cmd, "ts" => xml_ts(ts_begin),
                                    "pid" => pid[:pid]}
        res_out = ""
        res_err = ""
        last_io = Time.now   # last time the DUT produced anything for this cmd

        while true
            t = poll_cmd_output(pid[:pid])

            if t.empty?
                if CMD_TIMEOUT_SECS > 0 and (Time.now - last_io) > CMD_TIMEOUT_SECS
                    attrs = {"pid" => pid[:pid], "ts" => xml_ts(Time.now),
                             "on" => "dut", "exitstatus" => "timeout"}
                    xml_tag "#{method}_end", nil, attrs
                    xml_tag_end "#{method}"
                    raise "DUT unresponsive: no output for #{CMD_TIMEOUT_SECS}s waiting for '#{cmd}' (pid #{pid[:pid]})"
                end
                next
            end
            last_io = Time.now

            t.each do |l|
                yield l if block_given?

                ts = ts_begin + (l[:ts] - pid[:ts])
                attrs = {"pid" => pid[:pid], "ts_rel" => xml_ts_diff(ts_begin, ts),
                         "ts" => xml_ts(ts), "on" => "dut"}

                case l[:type]
                when :out
                    data = l[:partial] ? l[:data] : (l[:data] + "\n")
                    xml_tag "#{method}_stdout", data, attrs
                    res_out += data
                when :err
                    xml_tag "#{method}_stderr", l[:data], error_is_info ? attrs.merge({"error_is_info" => true}) : attrs
                    res_err += l[:data]
                when :in
                    xml_tag "#{method}_stdin", l[:data], attrs
                when :res
                    attrs["exitstatus"] = l[:data].to_i
                    xml_tag "#{method}_end", nil, attrs
                    xml_tag_end "#{method}"
                    method_apply_result method, attrs["exitstatus"]
                    return { :out => res_out, :err => res_err, :res => l[:data].to_i }
                end
            end
        end
    end

    def bg name, cmd, flags = []
        @io.write "er -l ./.er.lock -b -- #{cmd}\n"

        pid = pid_for_cmd cmd
        ts_begin = Time.now
        xml_tag "bg", nil, {"on" => "pc-remote", "name" => "#{name}-#{pid[:pid]}", "cmd" => cmd, "ts" => xml_ts(ts_begin), "pid" => pid[:pid]}
        @background_jobs[pid[:pid]] = {:ts_begin => ts_begin, :out => "", :err => "", :in => "", :on => "dut"}

        return pid[:pid]
    end

    def bg_exitstatus pid
        poll_cmd_output(pid)
        @background_jobs[pid][:res]
    end

    # Stderr received from the background job so far. No polling, it blocks when the job is idle
    def bg_stderr pid
        @background_jobs[pid][:err]
    end

    def get name
        src_url = URI("http://#{@easytest_server}/ws/#{name}")
        res = Net::HTTP.get_response(src_url)

        if res.code.to_i == 200
            t_i "Download #{res.body.size} bytes from #{src_url}"
            return res.body
        else
            raise "Failed to download: #{src_url} -> #{res.code}"
        end
    end

    def get_pcap name
        d = get(name)
        pcap = PacketFu::PcapFile.new.read d
        ts_start = 0
        ts_prev = 0
        a = pcap[:body].map do |p|
            us = 0
            us += p[:timestamp][:sec][:value] * 1000000
            us += p[:timestamp][:usec][:value]
            ts_start = us if ts_start == 0
            ts_prev = us if ts_prev == 0
            ts_delta = us - ts_prev
            ts_prev = us
            {:us => us, :us_rel => us - ts_start, :us_delta => ts_delta, :len_on_wire => p[:orig_len][:value], :data => p[:data]}
        end

        return a
    end
end

class TestPC
    attr_accessor :p

    def initialize ports
        @p = ports
    end

    # Run cli command. Stop test if error.
    def run cmd
        execute cmd, "run"
    end

    # Same as 'run' but expect an error.
    def run_err cmd
        execute cmd, "run_err"
    end

    # Same as 'run' but don't stop if error.
    def try cmd
        execute cmd, "try"
    end

    # Same as 'try' but expect an error.
    def try_err cmd
        execute cmd, "try_err"
    end

    # Same as 'try' but ignore errors and always report the test as passed.
    def try_ignore cmd
        execute cmd, "try_ignore"
    end


    def execute cmd, method

        c = "er -- #{cmd}"
        ts_begin = Time.now
        pid = nil
        res_out = ""
        res_err = ""

        Open3::popen2(c) do |i, o, t|
            i.close
            o.each do |l|
                ll = nil

                case l
                when /ER-M-(\d+)-(\d+\.\d+)-RUN\s+(.*)/
                    ll = {:type => :run, :pid => $1.to_i, :ts => $2.to_f, :data => $3}
                    pid = ll[:pid]

                when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDOUT\s+(.*)/
                    ll = {:type => :out, :pid => $1.to_i, :ts => $2.to_f, :data => $3}

                when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDERR\s+(.*)/
                    ll = {:type => :err, :pid => $1.to_i, :ts => $2.to_f, :data => $3}

                when /ER-[LCT]-(\d+)-(\d+\.\d+)-STDIN\s+(.*)/
                    ll = {:type => :in, :pid => $1.to_i, :ts => $2.to_f, :data => $3}

                when /ER-M-(\d+)-(\d+\.\d+)-EXIT\s+(.*)/
                    ll = {:type => :res, :pid => $1.to_i, :ts => $2.to_f, :data => $3}
                else
                    t_d l
                end

                next if pid.nil? or ll[:pid] != pid

                ts = ts_begin + ll[:ts]
                attrs = {"pid" => pid, "ts_rel" => xml_ts_diff(ts_begin, ts), "ts" => xml_ts(ts)}

                case ll[:type]
                when :run
                    attrs["on"] = "pc"
                    attrs["cmd"] = cmd
                    xml_tag_start "#{method}", attrs
                when :out
                    xml_tag "#{method}_stdout", ll[:data], attrs
                    res_out += ll[:data]
                when :err
                    xml_tag "#{method}_stderr", ll[:data], attrs
                    res_err += ll[:data]
                when :in
                    xml_tag "#{method}_stdin", ll[:data], attrs
                when :res
                    attrs["exitstatus"] = ll[:data].to_i
                    xml_tag "#{method}_end", nil, attrs
                    xml_tag_end "#{method}"
                    method_apply_result method, attrs["exitstatus"]
                    return { :out => res_out, :err => res_err, :res => ll[:data].to_i }
                end
            end
        end
    end

end

def upload_utils conf
    path = File.expand_path(File.dirname(__FILE__))
    path = File.expand_path("#{path}/../utils")
    out_r, out_w  = IO.pipe
    opts = { :in => :close,
             :out => out_w,
             :err => $stderr,
             :chdir => path,
    }

    pid = Process.spawn("tar -C #{path} -czf - .", opts)
    out_w.close
    t = Process.detach pid
    out_r.binmode
    data = out_r.read
    t.join
    out_r.close
    raise "tar exit code: #{t.value}" if t.value != 0

    uri = URI.parse("http://#{conf["easytest_server"]}/utils");
    request = Net::HTTP::Post.new(uri)
    request.body = data
    response = Net::HTTP.start(uri.hostname, uri.port) do |http|
        res = http.request(request)
    end

    if response.code.to_i != 200
        puts "Error uploading utils: #{response.code}"
        if response.body
            puts "Message: #{response.body}"
        end
    end

end

$easyframes_sha = "14c98e827fda79e0fe825976a549783bbe596141"

UBOOT_PROMPTS = ["m => ", "ocelot # ", "luton # ", "jr2 # ", "servalt # ", "=> "]

def topo_resolve(conf, topo_name)
    t = {
        :dut_ports        => conf["dut"]["ports"],
        :looped_ports     => conf["dut"]["looped_ports"],
        :looped_ports_10g => conf["dut"]["looped_ports_10g"],
        :pc_ports         => (conf["pc"] == nil ? nil : conf["pc"]["ports"]),
        :cap              => conf["dut"]["cap"],
    }

    #Check for any multi topology overwriting
    if (conf["Multi_topo"] != nil)
        conf["Multi_topo"].each do |topo|
            next if (topo["#{topo_name}"] == nil)
            name = topo["#{topo_name}"]
            if (name["dut"] != nil)
                if (name["dut"]["ports"] != nil)
                    t[:dut_ports] = name["dut"]["ports"]
                end
                if (name["dut"]["looped_ports"] != nil)
                    t[:looped_ports] = name["dut"]["looped_ports"]
                end
            end
            if (name["pc"] != nil)
                if (name["pc"]["ports"] != nil)
                    t[:pc_ports] = name["pc"]["ports"]
                end
            end
        end
    end
    return t
end

def topo_check(setup, conf, topo_name, loops)
    t = topo_resolve(conf, topo_name)
    loops = "any" if (loops == nil && setup == "mesa_loop_only")
    check_capabilities do
        case setup
        when "mesa_pc_b2b_2x", "mesa_pc_b2b_4x"
            n = (setup == "mesa_pc_b2b_4x" ? 4 : 2)
            cnt = [(t[:dut_ports] || []).length, (t[:pc_ports] || []).length].min
            assert(cnt >= n, "Setup '#{setup}' requires #{n} DUT-to-PC links, topology has #{cnt}")
        end
        if (loops != nil)
            list = {"1g" => "looped_ports", "10g" => "looped_ports_10g", "any" => "looped_ports or looped_ports_10g"}[loops]
            assert(list != nil, "Loop requirement '#{loops}' must be 1g, 10g or any")
            cnt = 0
            cnt += (t[:looped_ports] || []).length if (loops != "10g")
            cnt += (t[:looped_ports_10g] || []).length if (loops != "1g")
            assert(cnt >= 2, "Setup '#{setup}' requires a looped port pair in #{list} of the topology")
        end
    end
end

class Mesa_Pc_b2b
    attr_accessor :dut, :pc, :links, :ts_rs422, :ts_external_clock_looped, :port_admin, :port_map, :labels, :pc_links

    # pc_links: false when the DUT ports are not cabled to the PC (a loop-only setup). The PC
    # is still used (power control, DUT reboot), but the DUT-to-PC port links are not used, and
    # 'dut.ports' and 'pc.ports' may be missing in the topology file.
    def initialize conf, mesa_args, port_cnt, topo_name, labels, pc_links = true
        @pc_links = pc_links
        #Default topology
        pc_conf = conf["pc"]
        pc_conf ||= {} unless pc_links
        if conf["external_controller"]
            # The external controller owns the DUT console, so MUP1 is spoken
            # on its terminal and not on the one wired to the DUT itself.
            dut_url = conf["dut"]["terminal_external"]
            assert(!dut_url.nil?, "external_controller is set, but " \
                                  "dut/terminal_external is missing in the " \
                                  "topology file")
        else
            dut_url = conf["dut"]["terminal"]
        end
        dut_args = conf["dut"]["mesa_demo_args"]
        topo = topo_resolve(conf, topo_name)
        dut_ports = topo[:dut_ports]
        dut_ports ||= [] unless pc_links
        dut_looped_ports = topo[:looped_ports]
        dut_looped_ports_10g = topo[:looped_ports_10g]
        port_admin = conf["dut"]["port_admin"]
        pcb = conf["dut"]["pcb"]
        cap = topo[:cap]
        pc_ports = topo[:pc_ports]
        pc_ports ||= [] unless pc_links

        check_capabilities do
            cnt = dut_ports.length
            if (cnt < port_cnt)
                assert(false, "setup has #{cnt} ports, test requires #{port_cnt}")
            end
        end

        #Create the DUT
        @dut = MesaDut.new :mesa, dut_url, dut_ports, dut_looped_ports, dut_looped_ports_10g, port_admin, pcb, cap
        @labels = labels

        if conf.key?("easytest_cmd_server")
            @pc = TestPCRemote.new conf["easytest_cmd_server"], pc_ports, conf["easytest_server"]
            upload_utils conf
            @pc.run "lazy-ef-install.rb #{$easyframes_sha}" # TODO, find a better place to store this data
        else
            @pc = TestPC.new pc_ports
        end

        @links = dut_ports.zip(pc_ports).map{|e| {:dut => e[0], :pc => e[1]}}
        @ts_external_clock_looped = (conf["ts_external_clock_looped"] == true) ? true : false
        @ts_rs422 = (conf["ts_rs422"] == true) ? true : false
        if pc_conf.key?("et_idx")
            @pc.bash_function "export IDX=#{pc_conf["et_idx"]}"
        end

        #Check for any multi topology commands
        if (conf["Multi_topo"] != nil)
            conf["Multi_topo"].each do |topo|
                if (topo["#{topo_name}"] != nil)
                    name = topo["#{topo_name}"]
                    name["command"].each do |command|  #Do all required server PC commands
                        @pc.run command
                        sleep 1
                    end
                end
            end
        end

        if $options[:no_init]
            @pc.run "/easytest/local/if-setup-l2-test.rb"
            @dut.mute
        else
            t_i "Preparing PC for network load"
            @pc.run "/easytest/local/if-setup-dhcp.rb"

            reboot_dut conf

            t_i "Prepare for test run"
            @pc.run "/easytest/local/if-setup-l2-test.rb"
            @dut.mute

            t = ""
            t = $options[:dut_trace]

            @dut.run "echo 0 > /proc/sys/kernel/printk"
            @dut.bg "api", "mesa-demo -f #{dut_args} #{t} #{mesa_args}"
            @dut.bg "rte", "mera-demo -f #{dut_args}"
        end

        if !$options[:no_init] && pc_links
            @pc.run "poll_interface_state.rb -t 60 #{pc_ports.join " "}"

            t_i "Wait until DUT ports are operational"
            ts = Time.now.to_i
            dut_ports.each do |port|
                loop do
                    oper_up = @dut.call "mesa_port_state_get", port
                    break if oper_up
                    sleep 1
                    if ((Time.now.to_i - ts) > 60)
                        t_f "DUT port #{port} not operational"
                        break;
                    end
                end
            end
        end

        if !$options[:no_init] && !pc_links
            # No DUT ports to wait for (see above), so wait until the mesa-demo application
            # answers instead. It is started in the background and needs a moment.
            t_i "Wait until the DUT application is ready"
            ts = Time.now.to_i
            loop do
                ready = begin
                    @dut.try_ignore("mesa_capability", "MESA_CAP_PORT_CNT")
                rescue
                    nil
                end
                break if ready.is_a?(Integer) && ready > 0
                sleep 1
                if ((Time.now.to_i - ts) > 60)
                    t_f "DUT application not ready"
                    break
                end
            end
        end

        cnt = @dut.call("mesa_capability", "MESA_CAP_PORT_CNT")
        @port_map = @dut.call("mesa_port_map_get", cnt)
    end

    def uboot_break
      begin
        t_i "try to reach uboot prompt"
        @dut.io.read_line_expect_retry /(Hit any key to stop autoboot|Press SPACE to abort autoboot)/, 30, 1
        @dut.io.send " "
        sleep 0.1
        cur  = @dut.io.get_cursor
        if not UBOOT_PROMPTS.include? cur
          t_i "Cursor: #{cur} does not look like UBoot"
          return false
        end
        t_i "Reached to UBoot console"
        return true

      rescue
        t_i "Could not reach uboot prompt"
        return false
      end
    end

    def trigger_reboot_dut conf
      again = 10
      while again > 0
        t_i "Detect environment and trigger a reboot"
        l = @dut.io.get_cursor
        t_i "Got: #{l}"

        if UBOOT_PROMPTS.include? l
          t_i "Looks like uboot"
          @dut.io.send "reset"
          again = 0
        elsif l =~ /#/
          t_i "Looks linux shell - try reboot cmd"
          @dut.io.sysrq("b")
          @dut.io.send ""
          @dut.io.send "reboot"
          again = 0

        elsif l =~ /login:/
          t_i "Looks login shell"
          @dut.io.send "root"
          again -= 1
          sleep 1
        elsif l =~ /Password:/
          t_i "Looks linux login prompt"
          # root does not use any password - maybe some garbage was entered
          @dut.io.send ""
          sleep 5
          again -= 1
        else
          if again > 8
            t_i "Unexpected prompt: #{l} - try reset tty"
            @dut.io.send("stty echo")
            sleep(0.1)
            @dut.io.send("export PS1=\"# \"")
            sleep(0.1)
            @dut.io.send("export PS2=\"> \"")
            sleep(0.1)
            @dut.io.send("")
            again -= 1
          else
            t_i "Unexpected prompt: #{l} - do power-cycle"
            @pc.run conf["power_control"]
            again = 0
            t_i "Unexpected prompt: #{l} - do power-cycle"
          end
        end
      end
    end

    def trigger_laguna_reboot_dut conf
      again = 10
      while again > 0
        t_i "Detect environment and trigger a reboot"
        l = @dut.io.get_cursor
        t_i "Got: #{l}"

        if l =~ /#/
          t_i "Do not attempt to SW-reset Laguna"
          @dut.io.send("echo 16 >/sys/class/gpio/export")
          sleep 0.1
          @dut.io.send("echo out >/sys/class/gpio/gpio16/direction")
          sleep 0.1
          @dut.io.send("echo 0 >/sys/class/gpio/gpio16/value")
          sleep 0.1
          @dut.io.send("echo 1 >/sys/class/gpio/gpio16/value")
          t_i "Do not attempt to SW-reset Laguna - DONE"
          return

        elsif l =~ /login:/
          t_i "Looks login shell"
          @dut.io.send "root"
          again -= 1
          sleep 1
        elsif l =~ /Password:/
          t_i "Looks linux login prompt"
          # root does not use any password - maybe some garbage was entered
          @dut.io.send ""
          sleep 5
          again -= 1
        else
          t_i "Unexpected prompt: #{l} - do power-cycle"
          @dut.io.send("stty echo")
          sleep(0.1)
          @dut.io.send("export PS1=\"# \"")
          sleep(0.1)
          @dut.io.send("export PS2=\"> \"")
          sleep(0.1)
          @dut.io.send("")
          again -= 1
        end
      end
    end

    def reboot_dut conf
      if ((conf["dut"]["pcb"] == "6849-Sunrise") && (conf["dut"]["family"] == "laguna"))
        trigger_laguna_reboot_dut conf
      elsif conf["power_control"].include?("gpio")
        t_i "Power cycle board (usb/gpio)"
        @pc.run conf["power_control"]
      elsif conf["external_controller"]
        t_i "Power cycle board from external controller"
        @pc.run conf["power_control"]
        # for some reason we need this delay, need to figure out why
        sleep 1
        return
      else
        trigger_reboot_dut conf
      end

      if not uboot_break()
        @pc.run conf["power_control"]
        if not uboot_break()
          t_i "Give up reach UBoot prompt"
          raise "Give up reach UBoot prompt"
        end

      end

      @dut.io.send "run bootcmd"
      @dut.linux_login
    end

    def uninit
        @pc.run "/easytest/local/if-setup-dhcp.rb"
        @dut.unmute
    end
end

def show_mesa_setup(ts)
    test("show-setup", false) do
        pmap = ts.port_map

        max = 0
        cnt = ts.pc_links ? ts.dut.p.length : 0 # No DUT-to-PC port links to show in a loop-only setup
        cnt.times do |idx|
            len = ts.pc.p[idx].length
            if (len > max)
                max = len
            end
        end

        # Show diagram of PC and DUT with port links
        cnt.times do |idx|
            port = ts.dut.p[idx]
            chip_port = pmap[port]["chip_port"]
            name = ts.pc.p[idx]
            str = "|       #{idx} |- #{name} "
            (max - name.length).times do
                str += "-"
            end
            str += "---"
            str += "-" if (port < 10)
            str += " #{port} -| #{chip_port}"
            str += " " if (chip_port < 10)
            str += "      |"

            txt = ""
            len = (str.length - 22)
            len.times do
                txt += " "
            end

            if (idx == 0)
                a = ts.labels["platform"].split("_t3")
                if (a.size == 2)
                    len = (txt.length + 12)
                    l = ("   t3" + a[1])
                    while (l.length < len)
                        l += " "
                    end
                    l += a[0]
                    t_i(l)
                end
                t_i("+---------+" + txt + "+---------+")
            end
            t_i(str)
            if (idx == ((cnt / 2) - 1))
                t_i("|   PC    |" + txt + "|   DUT   |")
            elsif (idx == (cnt - 1))
                t_i("+---------+" + txt + "+---------+") if (idx == (cnt - 1))
            else
                t_i("|         |" + txt + "|         |")
            end
        end

        # Show looped ports
        [ts.dut.looped_port_list, ts.dut.looped_port_list_10g].each_with_index do |port_list, idx|
            cnt = (port_list == nil ? 0 : (port_list.length / 2))
            cnt.times do |i|
                p1 = port_list[2 * i]
                p2 = port_list[2 * i + 1]
                cp1 = pmap[p1]["chip_port"]
                cp2 = pmap[p2]["chip_port"]
                str = (idx == 0 ? "1G_#{i} " : "10G_#{i}")
                t_i("Loop_#{str}: #{p1}-#{p2} (#{cp1}-#{cp2})")
            end
        end
    end
end

def dut_init_block name
    ts_begin = Time.now
    has_err = false

    begin
        xml_tag_start "init", {"name" => name, "ts" => xml_ts(ts_begin)}
        yield

    rescue => e
        attrs = {}
        attrs["ts"] = xml_ts(Time.now)
        xml_tag "backtrace", e.backtrace.join("\n\t").sub("\n\t", ": #{e}#{e.class ? " (#{e.class})" : ''}\n\t"), attrs
        has_err = true
        $global_errors += 1
    else

    ensure
        ts_end = Time.now
        attrs = {}
        attrs["ts"] = xml_ts(ts_end)
        attrs["time_elapsed"] = xml_ts_diff(ts_begin, ts_end)
        xml_tag "init-end", nil, attrs
        xml_tag_end "init"
    end

    exit -1 if has_err
end

def get_test_setup_inner(setup, conf, mesa_args, topo_name, labels)
    case setup
    when "mesa_pc_b2b_4x"
        ts = Mesa_Pc_b2b.new(conf, mesa_args, 4, topo_name, labels)
        show_mesa_setup(ts)
        return ts
    when "mesa_pc_b2b_2x"
        ts = Mesa_Pc_b2b.new(conf, mesa_args, 2, topo_name, labels)
        show_mesa_setup(ts)
        return ts
    when "mesa_loop_only"
        ts = Mesa_Pc_b2b.new(conf, mesa_args, 0, topo_name, labels, false)
        show_mesa_setup(ts)
        return ts
    else
        raise "No such setup in inventory"
    end
end

def git_info cmd, env = nil, default = "UNKNOWN"
    if env and ENV[env]
        return ENV[env]
    end

    begin
        v = %x(#{cmd}).chop
        raise if $?.exitstatus != 0 or v.empty?
        return v
    rescue
        return default
    end
end

$FPGAs = {
    # To promote a new FPGA such that it can be installed go to soft00 and use
    # the promote-lan969x-fpga.sh <version> command
    "9698@6849-Sunrise" => { :v => "H21228AAA", :t => "lan969x-fpga", :n => "lan969-sr", :f => "sunrise_top_"}
}

def get_test_setup(setup, labels= {}, mesa_args = "", topo_name = "default", loops: nil)
    # URI:
    #    telnet://  -> if using a terminal server
    #    termhub:// -> if using termhub
    #
    # Keep the topology file .mscc-libeasy-topology.yaml in the home directory of the test PC
    if (File.exist?('.mscc-libeasy-topology.yaml'))
        conf = YAML.load_file ".mscc-libeasy-topology.yaml"
    else
        conf = YAML.load_file "#{ENV["HOME"]}/.mscc-libeasy-topology.yaml"
    end
    xml_tag_start "labels"
    file_base_name = File.basename($0, ".rb")

    if conf["platform_name"]
        labels["platform"]  = conf["platform_name"]
    else
        labels["platform"]  = "Name_missing_in_topology_file"
    end

    # Git/Jenkins version info
    labels["git_sha"]      = git_info "git rev-parse --short HEAD",       "GIT_SHA_SHORT"
    labels["git_sha_full"] = git_info "git rev-parse HEAD",               "GIT_SHA_FULL"
    labels["git_id"]       = git_info "git describe --tags --long",       "GIT_ID",          labels["git_sha"]
    labels["git_branch"]   = git_info "git symbolic-ref --short -q HEAD", "GIT_BRANCH_NAME"
    if ENV["BUILD_ID"]
        labels["build_id"] = ENV["BUILD_ID"]
    else
        labels["build_id"] = "0"
    end

    # Qualify the ids with a non-master branch, like the parentSuite label in xml2allure.rb
    plat_id = labels["platform"]
    plat_id += "@#{labels["git_branch"]}" if labels["git_branch"] != "master"

    hist_name = "#{file_base_name}@#{plat_id}_history"

    # default values - if not explictly defined
    labels["name"]      = "#{file_base_name}@#{Time.now.to_i}"   if labels["name"].nil?
    labels["historyid"] = hist_name        if labels["historyid"].nil?
    labels["full_name"] = labels["name"]   if labels["full_name"].nil?
    labels["severity"]  = "normal"         if labels["severity"].nil?
    labels["owner"]     = "none"           if labels["owner"].nil?
    labels["desc"]      = "no description" if labels["desc"].nil?

    # Can not be overwritten
    labels["filename"]  = file_base_name

    if not $options[:test_suite].nil?
        labels["test_suite"]  = $options[:test_suite]
    else
        labels["test_suite"]  = "No_test_suite"
    end

    if $options[:test_uuid]
        labels["uuid"] = $options[:test_uuid]
        labels["historyid"] = "#{$options[:test_uuid]}@#{plat_id}_history"
    end

    labels["uuid"] = "#{labels["filename"]}@#{labels["test_suite"]}@#{plat_id}@#{Time.now.to_i}"

    labels.each do |k, v|
        xml_tag "label", v.to_s, {"name" => k}
    end

    xml_tag_end "labels"

    topo_check(setup, conf, topo_name, loops)

    fpga_key = "#{conf["dut"]["vsc"].to_i.to_s(16)}@#{conf["dut"]["pcb"]}"
    if $FPGAs[fpga_key]
        ver = ""
        if ENV["FPGA"]
            ver = ENV["FPGA"]
        else
            ver = $FPGAs[fpga_key][:v]
        end

        type = "#{$FPGAs[fpga_key][:t]}/#{ver}"
        name = "#{$FPGAs[fpga_key][:n]}-#{ver}"
        run "mscc-install-pkg -t #{type} #{name}", ["no_nest"]
        run "/easytest/easytest/test-setup-server/et fpga-upload /opt/mscc/#{$FPGAs[fpga_key][:n]}-#{ver}/#{$FPGAs[fpga_key][:f]}#{ver}.bit", ["no_nest"]
    end

    dut_init_block setup do
        ts = get_test_setup_inner(setup, conf, mesa_args, topo_name, labels)
        $global_test_setup = ts

        if (defined? ts.dut) and ts.dut.api == :mesa
            # Only include DUT normal ports in VLAN 1 (loop ports and admin port excluded)
            ports = ts.dut.p.join(',')
            ts.dut.call("mesa_vlan_port_members_set", 1, ports)

            cl = ts.dut.call("mesa_capability", "MESA_CAP_INIT_CORE_CLOCK")
            if (cl != 0)
                misc_conf = ts.dut.call("mesa_misc_get")
                t_i("Core Clock Frequency #{misc_conf["core_clock_freq"]}")
            end
        end

        return ts
    end
end

def basic_br_init()
    if $ts.dut.p[0].is_a? Integer
        $eth0 = $ts.dut.p[0] ? "eth#{$ts.dut.p[0]}" : nil
        $eth1 = $ts.dut.p[1] ? "eth#{$ts.dut.p[1]}" : nil
        $eth2 = $ts.dut.p[2] ? "eth#{$ts.dut.p[2]}" : nil
        $eth3 = $ts.dut.p[3] ? "eth#{$ts.dut.p[3]}" : nil
    else
        $eth0 = $ts.dut.p[0] ? "#{$ts.dut.p[0]}" : nil
        $eth1 = $ts.dut.p[1] ? "#{$ts.dut.p[1]}" : nil
        $eth2 = $ts.dut.p[2] ? "#{$ts.dut.p[2]}" : nil
        $eth3 = $ts.dut.p[3] ? "#{$ts.dut.p[3]}" : nil
    end

    # name the bridge the same as the index of the PC NIC that is used
    # in this way in case the test fails we can clean up before the new
    # test is started
    $br   = "br#{$ts.pc.p[0][3..3]}"

    $eth0_mac      = "::1:0:0"
    $eth0_mac_peer = "::1:1:0"
    $eth1_mac      = "::1:0:1"
    $eth1_mac_peer = "::1:1:1"
    $eth2_mac      = "::1:0:2"
    $eth2_mac_peer = "::1:1:2"
    $eth3_mac      = "::1:0:3"
    $eth3_mac_peer = "::1:1:3"
    $br_mac        = "::1:0:0"

    # try to delete the bridge on PC in case one exists
    $ts.pc.try_ignore "ip link del dev #{$br}"

    $ts.dut.run "ip link set dev #{$eth0} address 00:00:00:01:00:00" if $eth0
    $ts.dut.run "ip link set dev #{$eth1} address 00:00:00:01:00:01" if $eth1
    $ts.dut.run "ip link set dev #{$eth2} address 00:00:00:01:00:02" if $eth2
    $ts.dut.run "ip link set dev #{$eth3} address 00:00:00:01:00:03" if $eth3

    $ts.dut.run "ip link add name #{$br} type bridge"
    $ts.dut.run "ip link set dev #{$br} up"

    $ts.dut.run "ip link set #{$eth0} master #{$br}" if $eth0
    $ts.dut.run "ip link set #{$eth1} master #{$br}" if $eth1
    $ts.dut.run "ip link set #{$eth2} master #{$br}" if $eth2
    $ts.dut.run "ip link set #{$eth3} master #{$br}" if $eth3
end
