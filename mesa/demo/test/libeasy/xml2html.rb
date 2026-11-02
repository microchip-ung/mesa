#!/usr/bin/env ruby

# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

# Renders a session of *_ET.xml files (one per suite and system) as a static HTML report,
# with a suite/file x system matrix and per-test history from earlier runs.

require 'ox'
require 'cgi'
require 'etc'
require 'json'
require 'zlib'
require 'optparse'
require 'fileutils'
require 'pathname'

HIST_FILE = "history.jsonl.gz"

$options = { :hist_runs => 30, :jobs => [Etc.nprocessors, 8].min }
OptionParser.new do |opts|
    opts.banner = "Usage: xml2html.rb -o OUTDIR -d SESSION_DIR [options]"
    opts.on('-o', '--output DIR', 'output directory for the static site') { |v| $options[:out] = v }
    opts.on('-d', '--dir DIR', 'session directory to scan for <system>/<branch>/*_ET.xml') { |v| $options[:dir] = v }
    opts.on('-t', '--title TITLE', 'report title shown on the index headline') { |v| $options[:title] = v }
    opts.on('-L', '--link URL', 'make the index headline link to this URL (e.g. the Jenkins build)') { |v| $options[:link] = v }
    opts.on('--history-in FILE', "history of earlier runs (#{HIST_FILE} from the previous published report)") { |v| $options[:hist_in] = v }
    opts.on('--history-runs N', Integer, 'keep the last N runs in history, this one included (default 30)') { |v| $options[:hist_runs] = v }
    opts.on('--run-id ID', 'identifier for this run, e.g. the Jenkins build number') { |v| $options[:run_id] = v }
    opts.on('--run-url-template TPL', 'URL of another run\'s report, {run} replaced by its run id, e.g. ../nightly-{run}/') { |v| $options[:run_url_tpl] = v }
    opts.on('--back-url URL', 'link target of the "all runs" button on every page, e.g. ../') { |v| $options[:back_url] = v }
    opts.on('-j', '--jobs N', Integer, 'parallel workers (default min(nproc, 8))') { |v| $options[:jobs] = v }
end.parse!

$RUN_URL_TPL = $options[:run_url_tpl]

def esc(s)
    CGI.escapeHTML(s.to_s)
end

def slugify(s)
    s.to_s.downcase.gsub(/[^a-z0-9]+/, '-').gsub(/(^-|-$)/, '')
end

def status_word(st)
    case st
    when "ok" then "PASS"
    when "skip" then "SKIP"
    when "broken" then "BROKEN"
    when "unknown" then "UNKNOWN"
    else "FAIL"
    end
end

def status_cls(st)
    case st
    when "ok" then "pass"
    when "skip" then "skip"
    when "broken" then "broken"
    when "unknown" then "unknown"
    else "fail"
    end
end

def short_status(st)
    case st
    when "ok" then "p"
    when "skip" then "s"
    when "broken" then "b"
    when "unknown" then "u"
    else "f"
    end
end

# Chip family and board of a DUT from its platform label, e.g. "lan9668_t35-0" -> "lan9668".
def family(plat)
    plat.to_s.sub(/_t\d+[-_]\d+\z/, "")
end

# How a run is named on the pages: its start time.
def when_s(ts)
    Time.at(ts.to_i).strftime('%Y-%m-%d %H:%M')
end

class HtmlDoc < ::Ox::Sax
    RUN_KINDS = [:run, :try, :try_ignore, :try_err, :run_err]

    # on_run is called with each finished <test_run>, so its log can be written and dropped.
    def initialize(&on_run)
        @on_run = on_run
        @stack = [{ :name => :document, :attr => {} }]
        @time_now = nil
        reset_run
    end

    def reset_run
        @indent = 0
        @time_start = nil
        @rel = ""
        @log = []
        @seen_ids = {}
        @seen_hist = {}
        @labels = {}
        @cmds_dut = []
        @cmds_pc = []
        @sum_root = nil
        @sum_stack = []
        @file = nil
        @status = nil
        @start_ns = nil
        @dur = nil
        @cap_fail = false
        @timed_out = false
        @crashed = false
        @in_run = false
        @run_buf = []
    end

    # Anchor id for a test block, from its path of test names so older runs can link to it.
    def block_id(name)
        ancestors = @sum_stack[1..-1] || []
        parts = (ancestors.map { |n| n[:name] } + [name]).map { |s| slugify(s) }
        base = parts.reject(&:empty?).join("/")
        base = "n" if base.empty?
        base = base[0, 120] if base.length > 120
        uniq_in(@seen_ids, base)
    end

    def uniq_in(seen, key)
        if seen[key]
            seen[key] += 1
            "#{key}~#{seen[key]}"
        else
            seen[key] = 1
            key
        end
    end

    def update_ts(ts)
        return if ts.nil?
        return unless /(\d+).(\d{9})/ =~ ts
        @time_now = (($1.to_i + Rational($2.to_i, 1000000000)) * 1000000000).to_i
        @time_start = @time_now if @time_start.nil?
        diff = @time_now - @time_start
         h, diff = diff.divmod(60 * 60 * 1000 * 1000 * 1000)
         m, diff = diff.divmod(     60 * 1000 * 1000 * 1000)
         s, diff = diff.divmod(          1000 * 1000 * 1000)
        ms,    _ = diff.divmod(                 1000 * 1000)
        @rel = "%02d:%02d:%02d.%03d" % [h, m, s, ms]
    end

    def fmt_line(tag, cls, msg, is_html = false)
        body = is_html ? msg.to_s : esc(msg)
        "<div class=\"ln #{cls}\" style=\"--i:#{@indent}\">" \
        "<span class=\"ts\">#{@rel}</span>" \
        "<span class=\"content\"><span class=\"tag\">#{tag}</span>" \
        "<span class=\"msg\">#{body}</span></span></div>"
    end

    def emit(tag, cls, msg)
        line = fmt_line(tag, cls, msg)
        if @in_run
            @run_buf << line
        else
            @log << line
        end
    end

    def start_element(name)
        @stack.push({ :name => name, :attr => {} })
    end

    def attr(name, value)
        @stack[-1][:attr][name] = value
    end

    def value(str)
        @stack[-1][:data] = str.as_s
    end

    def attrs_done()
        e = @stack[-1]
        a = e[:attr]
        reset_run if e[:name] == :test_run
        update_ts(a[:ts])

        case e[:name]
        when :test_run
            @file = a[:file].to_s.sub(%r{\A\./}, "")
            @start_ns = @time_now
            emit("TC", "tag-tc", @file)
            @indent += 1
            @sum_root = { :name => @file, :children => [], :status => nil,
                          :errors => [], :stderr => [], :warns => [], :id => nil }
            @sum_stack = [@sum_root]

        when *RUN_KINDS
            @run_head_indent = @indent
            @run_head_ts = @rel
            @run_head = { :on => a[:on], :cmd => a[:cmd], :tag => e[:name].to_s.upcase }
            @run_kind = e[:name]
            if a[:cmd]
                if a[:on] == "dut"
                    @cmds_dut << a[:cmd]
                elsif a[:on].to_s.start_with?("pc")
                    @cmds_pc << a[:cmd]
                end
            end
            @in_run = true
            @run_buf = []
            @run_exit = nil
            @run_resend = false
            @indent += 1

        when :test
            id = block_id(a[:name])
            ancestors = @sum_stack[1..-1] || []
            histkey = uniq_in(@seen_hist, (ancestors.map { |n| n[:name] } + [a[:name]]).join(" / "))
            @log << "<div class=\"blk\" id=\"#{esc(id)}\">"
            @log << fmt_line("TST", "tag-tst", a[:name])
            @indent += 1
            node = { :name => a[:name], :children => [], :status => nil, :skipped => false,
                     :errors => [], :stderr => [], :warns => [], :id => id, :histkey => histkey }
            @sum_stack[-1][:children] << node
            @sum_stack.push(node)

        when :check_capability
            emit("CAP", "tag-cap", "Check Capabilities")
            @indent += 1
        end
    end

    def end_element(name)
        e = @stack.pop
        a = e[:attr]
        update_ts(a[:ts])

        case e[:name]
        when :label
            @labels[a[:name]] = e[:data]

        when :trace
            case a[:level]
            when "noice" then emit("T_N", "t-noice", e[:data])
            when "debug" then emit("T_D", "t-dbg", e[:data])
            when "info"
                emit("T_I", "t-info", e[:data])
                @sum_stack[-1][:skipped] = true if e[:data] == "test skipped" && @sum_stack.size > 1
            when "warn"
                emit("T_W", "t-warn", e[:data])
                sum_add(:warns, e[:data])
            when "error"
                emit("T_E", "t-err", e[:data])
                sum_add(:errors, e[:data])
            when "fatal"
                emit("T_F", "t-fatal", e[:data])
                sum_add(:errors, e[:data])
            else
                emit("T", "", e[:data])
            end

        when :poll
            emit("POL", "t-noice", "#{e[:data]} NOT-OK") if a[:val] != "ok"

        when :assert, :assert_poll
            if a[:val] == "ok"
                emit("AST", "ast-ok", "OK: #{a[:msg]}")
            else
                # Written by the SIGTERM trap in et.rb when the suite timed out.
                @timed_out = true if a[:msg].to_s.start_with?("SUITE TIMED OUT")
                emit("AST", "ast-fail", "NOT-OK: #{a[:msg]}")
                sum_add(:errors, "assert: #{a[:msg]}")
            end

        when :check, :check_poll
            if a[:val] == "ok"
                emit("CHK", "ast-ok", "OK: #{a[:msg]}")
            else
                emit("CHK", "ast-fail", "NOT-OK: #{a[:msg]}")
                sum_add(:errors, "check: #{a[:msg]}")
            end

        when :backtrace
            emit("BUG", "t-err", "Test script crash in:\n#{e[:data]}")
            # Same as xml2allure.rb: a script exception makes the test, and so the script, unknown.
            @crashed = true
            @sum_stack[-1][:crashed] = true if @sum_stack.size > 1
            first = e[:data].to_s.lines.first.to_s.strip
            sum_add(:errors, "CRASH: #{first}") if first.size > 0

        when :run_stdin, :try_stdin, :try_ignore_stdin, :try_err_stdin, :run_err_stdin
            emit("IN", "io-in", e[:data])

        when :run_stdout, :try_stdout, :try_ignore_stdout, :try_err_stdout, :run_err_stdout
            emit("OUT", "io-out", e[:data])

        when :run_stderr, :try_stderr, :try_ignore_stderr, :try_err_stderr, :run_err_stderr
            emit("ERR", "io-err", e[:data])
            sum_add(:stderr, e[:data])

        when :run_end, :try_end, :try_ignore_end, :try_err_end, :run_err_end
            @run_exit = a[:exitstatus] == "timeout" ? "timeout" : a[:exitstatus].to_i
            msg = "Exit #{@run_exit}, took #{a[:ts_rel]} secs"
            # Attempt is resent by the test framework, so it is not a failure
            @run_resend = (@run_exit != 0 && a[:resend] != nil)
            if @run_resend
                emit("RES", "res-warn", "#{msg} (#{a[:resend] == "1" ? "corrupted stdin" : a[:resend]}, resent)")
            else
                emit("RES", (@run_exit == 0 ? "res-ok" : "res-fail"), msg)
            end

        when *RUN_KINDS
            @indent -= 1
            flush_run

        when :console
            emit("CON", "io-con", e[:data])

        when :bg
            emit("BG", "io-bg", "#{a[:name]}: #{a[:cmd]}")

        when :bg_stdout
            emit("BG", "io-bg", "#{a[:name]}-OUT: #{e[:data]}")

        when :bg_stderr
            emit("BG", "bg-err", "#{a[:name]}-ERR: #{e[:data]}")

        when :test_end
            st = a[:status]
            st = "skip" if st == "ok" && @sum_stack.size > 1 && @sum_stack[-1][:skipped]
            st = "unknown" if @sum_stack.size > 1 && @sum_stack[-1][:crashed]
            if st == "unknown"
                emit("TST", "tst-unknown", "Unknown (test script crashed)")
            elsif st == "skip"
                emit("TST", "tst-skip", "Skipped")
            elsif st != "ok"
                emit("TST", "tst-fail", "Test failed")
            end
            @sum_stack[-1][:status] = st if @sum_stack.size > 1

        when :test
            @indent -= 1
            @sum_stack.pop if @sum_stack.size > 1
            @log << "</div>"

        when :check_capability_end
            if a[:status] == "ok"
                emit("CAP", "ast-ok", "Capability OK")
            else
                emit("CAP", "ast-fail", "Capability NOT OK, file skipped")
                @cap_fail = true
            end

        when :check_capability
            @indent -= 1

        when :test_run_end
            @status = a[:status]
            if @timed_out
                emit("TC", "tc-broken", "Broken (suite timed out): #{@file}")
            else
                emit("TC", (a[:status] == "ok" ? "tc-ok" : "tc-fail"), "#{a[:status] == "ok" ? "OK" : "Not-OK"}: #{@file}")
            end
            @sum_root[:status] = a[:status] if @sum_root
            @dur = (@time_now - @start_ns) / 1_000_000_000.0 if @start_ns && @time_now

        when :test_run
            @indent -= 1
            finish_run
        end
    end

    # Hands the current test_run to the callback; also closes one cut short by a truncated XML.
    def finish_run
        return if @file.nil?
        flush_run if @in_run
        # Tests still open when the run was cut off or killed never finished: they are broken, not failed.
        mark_broken(@sum_root[:children]) if @timed_out || @status.nil?
        if @status.nil?
            @indent = 0
            @log << fmt_line("TC", "tc-broken", "Broken (cut off before it finished): #{@file}")
        end
        @on_run.call({ :file => @file, :status => @status, :log => @log, :nodes => @sum_root[:children],
                       :dur => @dur, :labels => @labels, :cmds_dut => @cmds_dut, :cmds_pc => @cmds_pc,
                       :start_ns => @start_ns, :cap_fail => @cap_fail, :timed_out => @timed_out, :crashed => @crashed })
        @file = nil
    end

    def flush_run
        real_fail = (@run_kind == :run && @run_exit && @run_exit != 0 && !@run_resend) ||
                    (@run_kind == :run_err && @run_exit == 0)
        det = real_fail ? " open" : ""
        cls = real_fail ? "run-fail" : ""
        exit_badge = if @run_exit.nil?
            ""
        elsif @run_exit == 0
            "<span class=\"exit ok\">exit 0</span>"
        elsif @run_resend
            "<span class=\"exit warn\">exit #{@run_exit} resent</span>"
        else
            "<span class=\"exit bad\">exit #{@run_exit}</span>"
        end
        head_msg = "#{exit_badge}<span class=\"cmd\">#{esc(@run_head[:cmd])}</span>"
        saved = @indent
        @indent = @run_head_indent
        rel_saved = @rel
        @rel = @run_head_ts
        summary = "<summary>" + fmt_line("#{@run_head[:tag]}-#{@run_head[:on]}", "tag-run", head_msg, true) + "</summary>"
        @rel = rel_saved
        @indent = saved

        @in_run = false
        @log << "<details class=\"run #{cls}\"#{det}>"
        @log << summary
        @log.concat(@run_buf)
        @log << "</details>"
        @run_buf = []
    end

    def mark_broken(nodes)
        nodes.each do |n|
            n[:status] = "broken" if n[:status].nil?
            mark_broken(n[:children])
        end
    end

    def sum_add(key, msg)
        return unless @sum_stack.size > 0 && msg
        @sum_stack[-1][key] << msg.to_s
    end

    def instruct(t); end
    def end_instruct(t); end
    def doctype(s); end
    def comment(s); end
    def cdata(s); end
    def error(m, l, c); end
    def abort(n); end
end

def leaf?(n)
    n[:children].empty?
end

def sum_count(nodes)
    ok = fail = skip = broken = unknown = 0
    nodes.each do |n|
        if leaf?(n)
            case n[:status]
            when "ok" then ok += 1
            when "skip" then skip += 1
            when "broken" then broken += 1
            when "unknown" then unknown += 1
            else fail += 1
            end
        else
            co, cf, cs, cb, cu = sum_count(n[:children])
            ok += co; fail += cf; skip += cs; broken += cb; unknown += cu
        end
    end
    [ok, fail, skip, broken, unknown]
end

def collect_leaves(nodes, acc = [])
    nodes.each { |n| leaf?(n) ? acc << n : collect_leaves(n[:children], acc) }
    acc
end

# ---------------------------------------------------------------------------------------------------------------------
# History
# ---------------------------------------------------------------------------------------------------------------------

# A record is one run: "fs" file status, "pg" file page, "r" per-file test statuses.
# Files are keyed "<system>/<branch>::<suite>/<file>", statuses are p/f/s.
def load_history(path)
    return [] unless path && File.file?(path)
    recs = []
    Zlib::GzipReader.open(path) do |gz|
        gz.each_line do |line|
            line = line.strip
            next if line.empty?
            begin
                recs << JSON.parse(line)
            rescue JSON::ParserError
            end
        end
    end
    recs.sort_by { |r| r["ts"].to_i }
rescue Zlib::Error => e
    STDERR.puts "history: ignoring unreadable #{path}: #{e}"
    []
end

def window(recs, now_ts)
    recs.select { |r| r["ts"].to_i < now_ts }.last($options[:hist_runs] - 1)
end

# Records written without a run URL template (e.g. a local backfill) have no published report to link to.
def run_url(rec)
    return nil if $RUN_URL_TPL.nil? || rec["run"].nil? || rec["nolink"]
    $RUN_URL_TPL.gsub("{run}", rec["run"].to_s)
end

# One entry per window run, oldest first: [record, status or nil, whether the file ran].
def hist_series(filekey, path = nil)
    $HIST.map do |rec|
        ran = (rec["fs"] || {}).key?(filekey)
        st = path ? rec.dig("r", filekey, path) : rec.dig("fs", filekey)
        [rec, ran ? st : nil, ran]
    end
end

def prev_status(series)
    last = series.reverse.find { |_, _, ran| ran }
    last && last[1]
end

# Classifies a current failure from its history: [:new | :flaky | :persistent, description], or :fail with no earlier run.
def fail_class(series)
    return [:fail, "FAIL"] if $HIST.empty?
    hist = series.select { |_, st, _| st }.map { |rec, st, _| [when_s(rec["ts"]), st == "b" || st == "u" ? "f" : st] }
    return [:new, "first run"] if hist.empty?
    streak = hist.reverse.take_while { |_, st| st == "f" }.size
    before = hist[0, hist.size - streak]
    n = hist.size + 1
    nf = hist.count { |_, st| st == "f" } + 1
    if before.empty?
        [:persistent, "failed all #{n} runs"]
    elsif before.none? { |_, st| st == "f" }
        [:new, streak == 0 ? "NEW FAIL" : "failing since #{hist[hist.size - streak][0]} (#{streak + 1} runs)"]
    else
        [:flaky, "failed #{nf} of #{n} runs"]
    end
end

def flaky?(series, cur)
    vals = series.map { |_, st, _| st }.compact + [cur]
    vals.include?("p") && vals.include?("f")
end

# Flaky as shown in the report: a current failure only when fail_class says so, so a new failure is not also flaky.
def flaky_now?(series, cur)
    cur == "f" ? fail_class(series)[0] == :flaky : flaky?(series, cur)
end

SPARK_WORD = { "p" => "PASS", "f" => "FAIL", "s" => "SKIP", "b" => "BROKEN", "u" => "UNKNOWN" }.freeze

# History statuses as one char per window run, "-" where the test did not run; the page script reads these.
def series_str(series)
    series.map { |_, st, _| st || "-" }.join
end

def spark_html(series, cur, filekey, anchor)
    return "" if series.empty?
    cells = series.each_with_index.map do |(rec, st, ran), i|
        page = rec.dig("pg", filekey)
        href = st == "f" && page && run_url(rec) ? "#{run_url(rec)}#{page}#{anchor ? "##{anchor}" : ''}" : nil
        tip = +"#{when_s(rec["ts"])}: #{SPARK_WORD[st] || (ran ? 'not run' : 'file not run')}"
        tip << " -- click to open" if href
        bar = "<i class=\"sp-#{st || 'n'}\" data-i=\"#{i}\" title=\"#{esc(tip)}\"></i>"
        href ? "<a class=\"sp-lnk\" href=\"#{esc(href)}\">#{bar}</a>" : bar
    end
    cells << "<i class=\"sp-#{cur || 'n'} cur\" title=\"#{when_s($RUN_TS)} (this run): #{SPARK_WORD[cur] || 'not run'}\"></i>"
    " <span class=\"spark\">#{cells.join}</span>"
end

# Verdict tags for the full window; the page script redraws them for the selected runs.
def trend_tags(series, cur)
    out = +"<span class=\"trs\" data-s=\"#{series_str(series)}\" data-c=\"#{cur}\">"
    prev = prev_status(series)
    if cur == "u"
        out << " <span class=\"tr unknown\">UNKNOWN</span>"
    elsif cur == "b"
        out << " <span class=\"tr broken\">BROKEN</span>"
    elsif cur == "f"
        cls, txt = fail_class(series)
        out << " <span class=\"tr #{cls}\">#{esc(txt)}</span>"
    elsif cur == "p" && prev == "f"
        out << " <span class=\"tr fixed\">FIXED</span>"
    end
    out << " <span class=\"tr flaky\">flaky</span>" if cur != "f" && cur != "b" && cur != "u" && flaky_now?(series, cur)
    out << "</span>"
end

# ---------------------------------------------------------------------------------------------------------------------
# Pages
# ---------------------------------------------------------------------------------------------------------------------

def render_sum(nodes, ctx)
    return "" if nodes.empty?
    out = +"<ul class=\"sum\">"
    nodes.each do |n|
        badge = "<span class=\"badge #{status_cls(n[:status])}\">#{status_word(n[:status])}</span>"
        jump = "<a href=\"##{esc(n[:id])}\">#{esc(n[:name])}</a>"
        trend = ""
        if leaf?(n)
            series = hist_series(ctx[:filekey], n[:histkey])
            cur = short_status(n[:status])
            trend = trend_tags(series, cur) + spark_html(series, cur, ctx[:filekey], n[:id])
        end
        out << "<li class=\"#{status_cls(n[:status])}\">#{badge} #{jump}#{trend}"
        if n[:status] != "ok" && n[:status] != "skip"
            n[:errors].each { |x| out << "<div class=\"detail err-line\">&gt; #{esc(x)}</div>" }
            if n[:errors].empty?
                n[:stderr].each { |x| out << "<div class=\"detail err-line\">&gt; stderr: #{esc(x)}</div>" }
            end
        end
        n[:warns].each { |x| out << "<div class=\"detail warn-line\">&gt; #{esc(x)}</div>" }
        out << render_sum(n[:children], ctx)
        out << "</li>"
    end
    out << "</ul>"
    out
end

def labels_table(rows)
    out = +"<table class=\"env\"><tbody>"
    rows.each { |k, v| out << "<tr><td class=\"ek\">#{k}</td><td>#{v}</td></tr>" }
    out << "</tbody></table>"
    out
end

def counts_html(ok, fail, skip, broken, unknown)
    out = +"<span class=\"c-pass\">#{ok} pass</span>"
    out << "<span class=\"c-fail\">#{fail} fail</span>" if fail > 0
    out << "<span class=\"c-broken\">#{broken} broken</span>" if broken > 0
    out << "<span class=\"c-unknown\">#{unknown} unknown</span>" if unknown > 0
    out << "<span class=\"c-skip\">#{skip} skip</span>" if skip > 0
    out
end

def write_file_page(run, e, outdir)
    nodes = run[:nodes]
    dur = run[:dur] ? "#{run[:dur].round(0).to_i}s" : "?"
    fseries = hist_series(e[:filekey])

    head = +"<header class=\"run\">"
    head << "<nav class=\"top\">#{back_html(true)}</nav>"
    head << "<span class=\"badge #{status_cls(e[:status])}\">#{e[:fst] == "s" ? "N/A" : status_word(e[:status])}</span> "
    head << "<b>#{esc(e[:suite])}/#{esc(e[:file])}</b> on <b>#{esc(e[:col])}</b>"
    head << " <span class=\"note\">(#{esc(run[:labels]["platform"])})</span>" if run[:labels]["platform"]
    head << trend_tags(fseries, e[:fst]) + spark_html(fseries, e[:fst], e[:filekey], nil)
    head << "<div class=\"tools hdr\">#{range_html}</div>" if $HIST.any?
    head << "<div class=\"counts\">#{counts_html(e[:ok], e[:fail], e[:skip], e[:broken], e[:unknown])}"
    head << "<span>#{e[:ok] + e[:fail] + e[:skip] + e[:broken] + e[:unknown]} tests</span><span>#{dur}</span></div>"
    head << "<div class=\"repro\">"
    head << "<button class=\"copy\" data-target=\"cmds-dut\">copy DUT script (#{run[:cmds_dut].size})</button>" if run[:cmds_dut].any?
    head << "<button class=\"copy\" data-target=\"cmds-pc\">copy PC script (#{run[:cmds_pc].size})</button>" if run[:cmds_pc].any?
    head << "</div></header>"

    body = +head
    body << "<pre id=\"cmds-dut\" hidden>#{esc((["#!/bin/sh"] + run[:cmds_dut]).join("\n"))}\n</pre>" if run[:cmds_dut].any?
    body << "<pre id=\"cmds-pc\" hidden>#{esc((["#!/bin/sh"] + run[:cmds_pc]).join("\n"))}\n</pre>" if run[:cmds_pc].any?
    if run[:labels].any?
        body << "<details class=\"labels\"><summary>labels (#{run[:labels].size})</summary>"
        body << labels_table(run[:labels].map { |k, v| [esc(k), esc(v)] })
        body << "</details>"
    end
    body << "<p class=\"note\">Capabilities not met on this system, the file was skipped.</p>" if run[:cap_fail]
    body << "<p class=\"note c-broken\">The script was cut off before it finished (suite timeout or killed), so it is broken.</p>" if e[:fst] == "b"
    body << "<p class=\"note c-unknown\">The test script crashed (exception), so its result is unknown.</p>" if e[:fst] == "u"
    body << "<h2>Summary</h2>"
    body << render_sum(nodes, e)
    body << "<section class=\"log\"><h2>Full log</h2>"
    # Stored gzipped and base64 encoded, the page script unpacks it.
    body << "<script type=\"application/gzip\" id=\"logz\">#{[Zlib.gzip(run[:log].join("\n"))].pack('m0')}</script>"
    body << "</section>"

    File.write(File.join(outdir, e[:page]), page_html("#{e[:col]} #{e[:suite]}/#{e[:file]}", body))
end

# File status for history and the matrix, same rules and order as combine_status in xml2allure.rb:
# u unknown (test script crashed), b broken (cut off by a timeout or killed), f fail, s skipped, p pass.
def file_status(run, ok, fail, skip)
    return "u" if run[:crashed]
    return "b" if run[:timed_out] || run[:status].nil?
    return "f" if fail > 0 || run[:status] != "ok"
    return "s" if run[:cap_fail]
    return "s" if ok == 0 && skip > 0
    "p"
end

# One entry of the failure list; cur is "f" failed, "b" cut off before it finished, "u" test script crashed.
def fail_item(e, cls, txt, path, id, series, cur = "f")
    { :cls => cls, :txt => txt, :col => e[:col], :sys => e[:sys], :br => e[:br], :suite => e[:suite],
      :file => e[:file], :page => e[:page], :path => path, :id => id,
      :href => "#{e[:page]}#{id ? "##{id}" : ''}",
      :tags => trend_tags(series, cur), :spark => spark_html(series, cur, e[:filekey], id) }
end

# Parses one *_ET.xml, writes a page per test_run and returns their index entries.
def process_xml(xml, info, outdir)
    entries = []
    seen_pages = {}
    doc = HtmlDoc.new do |run|
        suite = run[:labels]["test_suite"] || info[:suite]
        sys = info[:sys] || run[:labels]["platform"] || "unknown"
        br = run[:labels]["git_branch"] || info[:branch] || "unknown"
        col = "#{sys}/#{br}"
        filekey = "#{col}::#{suite}/#{run[:file]}"
        page = slugify("#{col}--#{suite}--#{run[:file].sub(/\.rb\z/, '')}")
        seen_pages[page] = (seen_pages[page] || 0) + 1
        page = "#{page}~#{seen_pages[page]}" if seen_pages[page] > 1
        page = "#{page}.html"

        ok, fail, skip, broken, unknown = sum_count(run[:nodes])
        fst = file_status(run, ok, fail, skip)
        leaves = collect_leaves(run[:nodes])
        e = { :col => col, :sys => sys, :br => br, :fam => family(run[:labels]["platform"]), :suite => suite, :file => run[:file], :filekey => filekey, :page => page,
              :status => { "s" => "skip", "f" => "not-ok", "b" => "broken", "u" => "unknown" }.fetch(fst, "ok"), :fst => fst,
              :ok => ok, :fail => fail, :skip => skip, :broken => broken, :unknown => unknown, :dur => run[:dur], :start_ns => run[:start_ns],
              :labels => run[:labels], :results => {}, :failing => [], :rel => [], :new_fail => 0, :fixed => 0, :flaky => 0 }

        leaves.each do |n|
            cur = short_status(n[:status])
            e[:results][n[:histkey]] = cur
            series = hist_series(filekey, n[:histkey])
            prev = prev_status(series)
            e[:fixed] += 1 if cur == "p" && prev == "f"
            e[:flaky] += 1 if flaky_now?(series, cur)
            # Tests whose verdict can change with the selected runs: failing now, or passing with a failure in history.
            e[:rel] << "#{series_str(series)}#{cur}" if cur == "f" || cur == "b" || cur == "u" || (cur == "p" && series_str(series).include?("f"))
            if cur == "b" || cur == "u"
                e[:failing] << fail_item(e, cur == "u" ? :unknown : :broken, cur == "u" ? "UNKNOWN" : "BROKEN", n[:histkey], n[:id], series, cur)
                next
            end
            next unless cur == "f"
            cls, txt = fail_class(series)
            e[:new_fail] += 1 if cls == :new
            e[:failing] << fail_item(e, cls, txt, n[:histkey], n[:id], series)
        end
        if (fst == "f" || fst == "b" || fst == "u") && e[:failing].empty?
            # Failed, cut off or crashed outside any test (setup or teardown), so track the file itself.
            series = hist_series(filekey)
            if fst == "b" || fst == "u"
                e[:rel] << "#{series_str(series)}#{fst}"
                e[:failing] << fail_item(e, fst == "u" ? :unknown : :broken, fst == "u" ? "UNKNOWN" : "BROKEN", "(whole file)", nil, series, fst)
            else
                cls, txt = fail_class(series)
                e[:new_fail] += 1 if cls == :new
                e[:rel] << "#{series_str(series)}f"
                e[:failing] << fail_item(e, cls, txt, "(whole file)", nil, series)
            end
        end
        e[:fhist] = hist_series(filekey).map { |_, st, _| st }.compact
        write_file_page(run, e, outdir)
        e.delete(:labels) unless entries.empty?
        entries << e
    end
    File.open(xml) { |f| Ox.sax_parse(doc, f, :skip => :skip_none) }
    doc.finish_run
    entries
end

# Runs blk on each item in forked workers and returns the results in order.
def par_map(items, jobs, &blk)
    return items.map(&blk) if jobs <= 1 || !Process.respond_to?(:fork)
    out = Array.new(items.size)
    q = Queue.new
    items.each_with_index { |x, i| q << [x, i] }
    workers = Array.new([jobs, items.size].min) do
        Thread.new do
            loop do
                begin
                    x, i = q.pop(true)
                rescue ThreadError
                    break
                end
                rd, wr = IO.pipe
                pid = fork do
                    rd.close
                    wr.write(Marshal.dump(blk.call(x)))
                    wr.close
                    exit!(0)
                end
                wr.close
                data = rd.read
                rd.close
                _, st = Process.wait2(pid)
                out[i] = st.success? && !data.empty? ? Marshal.load(data) : nil
            end
        end
    end
    workers.each(&:join)
    out
end

# ---------------------------------------------------------------------------------------------------------------------
# Index
# ---------------------------------------------------------------------------------------------------------------------

FAIL_GROUPS = [[:new, "new", "failed now, passed in the selected runs or never ran before"],
               [:fail, "failed", "failed now; shown instead of new / flaky / persistent when no earlier run is compared"],
               [:broken, "broken", "cut off before it finished (suite timeout or killed)"],
               [:unknown, "unknown", "the test script crashed (exception), as unknown in Allure"],
               [:flaky, "flaky", "failed now, and both passed and failed in the selected runs"],
               [:persistent, "persistent", "failed now and in every selected run"]].freeze

# Chip a failing script counts in: broken or unknown by its file status, else the most urgent class of its failed tests.
def script_class(e)
    return :broken if e[:fst] == "b"
    return :unknown if e[:fst] == "u"
    cls = e[:failing].map { |x| x[:cls] }
    [:new, :flaky, :persistent, :fail].find { |c| cls.include?(c) } || :fail
end

# Failures grouped per DUT/branch/file; each test expands into its run history (filled in by the page script).
def fail_lists(entries)
    groups = entries.select { |e| e[:failing].any? }
    groups = groups.sort_by { |e| [-e[:failing].count { |x| x[:cls] == :new }, -e[:failing].size, e[:suite], e[:file], e[:col]] }
    out = +"<div class=\"ftools\"><span class=\"cl\">show</span>"
    FAIL_GROUPS.each do |cls, word, desc|
        n = groups.count { |e| cls == :fail ? ![:broken, :unknown].include?(script_class(e)) : script_class(e) == cls }
        hide = cls == :fail ? $HIST.any? : [:new, :flaky, :persistent].include?(cls) && $HIST.empty?
        out << "<label class=\"fchip #{cls}\"#{hide ? " hidden" : ""} title=\"#{esc(desc)}\"><input type=\"checkbox\" class=\"fk\" value=\"#{cls}\" checked>" \
               "<span class=\"fw\">#{word}</span><b id=\"s-#{cls}\">#{n}</b><span class=\"fu\" id=\"sw-#{cls}\">#{n == 1 ? "script" : "scripts"}</span></label>"
    end
    out << "</div><div class=\"mtools\"><button id=\"fexp\" class=\"copy\">expand all</button><button id=\"fcol\" class=\"copy\">collapse all</button>"
    out << " <span class=\"note\">click a file to list its failing, broken or unknown tests, click a test for its run history</span></div>"
    out << "<div id=\"fails\">"
    groups.each_with_index do |e, i|
        out << "<details class=\"fg\" data-o=\"#{i}\" data-fst=\"#{e[:fst]}\" #{col_attrs(e)}><summary>" \
               "<span class=\"gcol\">#{esc(e[:sys])} <span class=\"fam\">#{esc(e[:fam])}</span> <span class=\"br\">#{esc(e[:br])}</span></span> " \
               "<a href=\"#{esc(e[:page])}\">#{esc(e[:suite])}/#{esc(e[:file])}</a> <span class=\"gc\"></span>" \
               "#{spark_html(hist_series(e[:filekey]), e[:fst], e[:filekey], nil)}</summary><div class=\"fgb\">"
        e[:failing].each do |x|
            out << "<details class=\"ft\"><summary><span class=\"tn\">#{esc(x[:path])}</span>#{x[:tags]}#{x[:spark]} " \
                   "<a class=\"lg\" href=\"#{esc(x[:href])}\" title=\"open this test in the log\">log</a></summary>" \
                   "<div class=\"hist\"></div></details>"
        end
        out << "</div></details>"
    end
    out << "</div>"
    out
end

def col_attrs(e)
    "data-dut=\"#{esc(e[:sys])}\" data-br=\"#{esc(e[:br])}\""
end

def col_head(e, main_branch)
    sub = e[:br] != main_branch ? "<br><span class=\"br\">#{esc(e[:br].sub(/\A#{Regexp.escape(main_branch.to_s)}\./, ''))}</span>" : ""
    "<th class=\"sys\" #{col_attrs(e)} title=\"#{esc(e[:col])}\">#{esc(e[:sys])}<br><span class=\"fam\">#{esc(e[:fam])}</span>#{sub}</th>"
end

def cell_marks(e)
    out = +""
    out << "<b class=\"mn\">N</b>" if e[:failing].any? { |x| x[:cls] == :new }
    out << "<b class=\"mf\">~</b>" if e[:flaky] > 0
    out
end

def cell_html(e, idx)
    return "<td class=\"c c-n\"></td>" if e.nil?
    txt = case e[:fst]
          when "f" then e[:fail] > 0 ? e[:fail].to_s : "!"
          when "b" then "B"
          when "u" then "U"
          when "s" then "-"
          else ""
          end
    nf = e[:fhist].count("f")
    nb = e[:fhist].count("b")
    nu = e[:fhist].count("u")
    word = { "f" => "FAILED, #{e[:fail]} test(s)", "b" => "BROKEN, cut off before it finished", "u" => "UNKNOWN, test script crashed",
             "s" => "skipped" }.fetch(e[:fst], "passed")
    tip = +"#{e[:col]} #{e[:suite]}/#{e[:file]}: #{word}"
    if e[:fhist].any?
        tip << "; script failed in #{[nf.to_s, nb > 0 ? "broken in #{nb}" : nil, nu > 0 ? "unknown in #{nu}" : nil].compact.join(", ")} of #{e[:fhist].size} earlier runs"
    end
    "<td class=\"c c-#{e[:fst]}\" data-x=\"#{idx}\" data-h=\"#{series_str(hist_series(e[:filekey]))}\">" \
    "<a href=\"#{esc(e[:page])}\" title=\"#{esc(tip)}\">#{txt}<span class=\"mk\">#{cell_marks(e)}</span>" \
    "<span class=\"cb spark\"></span></a></td>"
end

# Failed, broken and unknown script counts of a matrix cell: red, purple and grey numbers, and the cell class
# (c-f, c-b or c-u for one kind; several kinds split the background, one equal part per kind).
def fb_cell(f, b, u = 0)
    parts = [[f, "nf", "f"], [b, "nb", "b"], [u, "nu", "u"]].select { |n, _, _| n > 0 }
    txt = parts.map { |n, c, _| "<span class=\"#{c}\">#{n}</span>" }.join
    cls = parts.empty? ? nil : "c-#{parts.map { |_, _, k| k }.join}"
    [txt, cls]
end

def fb_word(f, b, u = 0)
    [f > 0 ? "#{f} failed" : nil, b > 0 ? "#{b} broken" : nil, u > 0 ? "#{u} unknown" : nil].compact.join(", ")
end

# Matrix grouped per suite: a suite row with failing files per system, expanding into its file rows.
def matrix_html(entries)
    cols = entries.map { |e| e[:col] }.uniq.sort
    head = cols.to_h { |c| [c, entries.find { |e| e[:col] == c }] }
    main_branch = entries.map { |e| e[:br] }.tally.max_by { |_, n| n }&.first
    idx = entries.each_with_index.to_h { |e, i| [[e[:suite], e[:file], e[:col]], i] }

    out = +"<div class=\"mtools\"><input id=\"mfilter\" type=\"search\" placeholder=\"filter suite/file\"> " \
           "<label><input id=\"mfail\" type=\"checkbox\"> only rows with failed, broken or unknown scripts</label> " \
           "<button id=\"mexp\" class=\"copy\">expand all</button><button id=\"mcol\" class=\"copy\">collapse all</button> " \
           "<span class=\"note\">script cell: colour is this run, number is failed tests, B broken, U unknown, bars are the selected earlier runs; " \
           "<b class=\"mn\">N</b> new failure, <b class=\"mf\">~</b> flaky test, - skipped (capabilities), blank: not run. " \
           "Suite row: failed scripts in red, broken in purple, unknown in grey, split when several; orange if one failed only in the selected earlier runs.</span></div>"
    out << "<table id=\"matrix\"><thead><tr><th>Suite / script</th><th></th>"
    cols.each { |c| out << col_head(head[c], main_branch) }
    out << "</tr><tr class=\"tot\"><th></th><th></th>"
    cols.each do |c|
        es = entries.select { |e| e[:col] == c }
        f = es.count { |e| e[:fst] == "f" }
        b = es.count { |e| e[:fst] == "b" }
        u = es.count { |e| e[:fst] == "u" }
        txt, cls = fb_cell(f, b, u)
        tip = "#{f + b + u > 0 ? fb_word(f, b, u) : "no failed, broken or unknown"} of #{es.size} scripts in this run"
        txt = txt.gsub("</span><span", "</span>+<span")
        out << "<th #{col_attrs(head[c])} class=\"tc #{cls || 'c-p'}\" title=\"#{esc(tip)}\">#{txt.empty? ? "0" : txt}/#{es.size}</th>"
    end
    out << "</tr></thead>"
    entries.group_by { |e| e[:suite] }.sort.each do |suite, es|
        files = es.map { |e| e[:file] }.uniq.sort
        nf = files.count { |f| es.any? { |e| e[:file] == f && %w[f b u].include?(e[:fst]) } }
        out << "<tbody class=\"ms\" data-s=\"#{esc(suite.downcase)}\"><tr class=\"sh\">" \
               "<td class=\"suite\"><span class=\"tw\">&#9656;</span> #{esc(suite)}</td>" \
               "<td class=\"note\">#{files.size} scripts</td>"
        cols.each do |c|
            ce = es.select { |e| e[:col] == c }
            f = ce.count { |e| e[:fst] == "f" }
            b = ce.count { |e| e[:fst] == "b" }
            u = ce.count { |e| e[:fst] == "u" }
            txt, cls = fb_cell(f, b, u)
            cls ||= ce.empty? ? "c-n" : (ce.all? { |e| e[:fst] == "s" } ? "c-s" : "c-p")
            tip = ce.empty? ? "" : " title=\"#{esc("#{suite} on #{c}: #{f + b + u > 0 ? fb_word(f, b, u) : "none failed, broken or unknown"} of #{ce.size} files")}\""
            out << "<td class=\"c sc #{cls}\"#{tip}>#{txt}</td>"
        end
        out << "</tr>"
        files.each do |file|
            out << "<tr class=\"mr\" data-k=\"#{esc("#{suite}/#{file}".downcase)}\"><td class=\"fn\">#{esc(file)}</td><td></td>"
            cols.each do |c|
                i = idx[[suite, file, c]]
                out << cell_html(i && entries[i], i)
            end
            out << "</tr>"
        end
        out << "</tbody>"
    end
    out << "</table>"
    out
end

def pct_pass(ok, fail)
    ok + fail == 0 ? 100 : (ok * 100 / (ok + fail))
end

# Toggle chips for a multi-select filter; none selected means all.
def chips_html(id, label, values, sub = {})
    out = +"<div class=\"chips\" id=\"#{id}\"><span class=\"cl\">#{label}</span><button class=\"chip all on\">all</button>"
    values.each do |v|
        extra = sub[v] ? " <span class=\"fam\">#{esc(sub[v])}</span>" : ""
        out << "<button class=\"chip\" data-v=\"#{esc(v)}\">#{esc(v)}#{extra}</button>"
    end
    out << "</div>"
end

def back_html(files = false)
    out = +""
    out << "<a class=\"back\" href=\"#{esc($options[:back_url])}\">&larr; all runs</a>" if $options[:back_url]
    out << "<a class=\"back\" href=\"index.html\">&larr; this run</a>" if files
    out
end

# Earlier runs to compare against: a slider with a start and an end handle over the runs, oldest left.
def range_html
    return "" if $HIST.empty?
    last = [$HIST.size - 1, 1].max
    ticks = $HIST.each_index.map { |i| "<i data-i=\"#{i}\" style=\"left:#{(i * 100.0 / last).round(2)}%\" title=\"#{when_s($HIST[i]["ts"])}\"></i>" }.join
    "<div class=\"range\"><span class=\"cl\">compare with</span>" \
    "<label class=\"only\"><input id=\"ronly\" type=\"checkbox\"> this run only</label><div class=\"rs\"><div class=\"trk\"><div class=\"sel\"></div></div>" \
    "<div class=\"tk\">#{ticks}</div>" \
    "<input id=\"rfrom\" type=\"range\" min=\"0\" max=\"#{$HIST.size - 1}\" value=\"#{$HIST.size - 1}\" aria-label=\"start\">" \
    "<input id=\"rto\" type=\"range\" min=\"0\" max=\"#{$HIST.size - 1}\" value=\"#{$HIST.size - 1}\" aria-label=\"end\"></div>" \
    "<span id=\"rlbl\"></span></div>"
end

def write_index(entries, outdir, title, link)
    labels = entries.map { |e| e[:labels] }.compact.first || {}

    head = link ? "<a class=\"jenkins\" href=\"#{esc(link)}\">#{esc(title)} &#8599;</a>" : esc(title)
    body = +"<nav class=\"top\">#{back_html}</nav><h1>#{head}</h1>"
    rows = []
    rows << ["commit", "#{esc(labels["git_id"] || labels["git_sha"])} <span class=\"br\">#{esc(labels["git_sha_full"])}</span>"] if labels["git_sha"]
    rows << ["started", Time.at($RUN_TS).strftime('%Y-%m-%d %H:%M')] if $RUN_TS > 0
    if $HIST.any?
        rows << ["history", "#{$HIST.size} earlier run(s), " \
                            "#{when_s($HIST.first["ts"])} .. #{when_s($HIST.last["ts"])}"]
    else
        rows << ["history", "none (first run, or no earlier report found)"]
    end
    body << labels_table(rows)

    body << "<div class=\"tools\">"
    body << chips_html("fdut", "DUT", entries.map { |e| e[:sys] }.uniq.sort, entries.to_h { |e| [e[:sys], e[:fam]] })
    body << chips_html("fbr", "branch", entries.map { |e| e[:br] }.uniq.sort)
    body << range_html
    body << "</div>"

    body << "<div class=\"counts\" id=\"totals\" style=\"font-size:14px;margin:.6em 0\">"
    n = entries.map { |e| e[:fst] }.tally
    body << "<span>#{entries.size} scripts</span><span class=\"c-pass\">#{n["p"].to_i} passed</span><span class=\"c-fail\">#{n["f"].to_i} failed</span>" \
            "<span class=\"c-broken\">#{n["b"].to_i} broken</span><span class=\"c-skip\">#{n["s"].to_i} skipped</span>" \
            "<span class=\"c-unknown\">#{n["u"].to_i} unknown</span></div>"
    if $HIST.any?
        body << "<div class=\"diff\" id=\"vsline\">scripts vs #{when_s($HIST.last["ts"])}: "
        body << "<a href=\"#fails\"><span class=\"tr new\"><span id=\"ds-new\">#{entries.count { |e| e[:failing].any? && script_class(e) == :new }}</span> new fail</span></a> "
        body << "<a href=\"#fails\"><span class=\"tr broken\"><span id=\"ds-broken\">#{entries.count { |e| e[:fst] == "b" }}</span> broken</span></a> "
        body << "<a href=\"#fails\"><span class=\"tr unknown\"><span id=\"ds-unknown\">#{entries.count { |e| e[:fst] == "u" }}</span> unknown</span></a> "
        body << "<a href=\"#fails\"><span class=\"tr flaky\"><span id=\"ds-flaky\">#{entries.count { |e| e[:failing].any? && script_class(e) == :flaky }}</span> flaky fail</span></a> "
        body << "<span class=\"tr fixed\"><span id=\"ds-fixed\">#{entries.count { |e| e[:fixed] > 0 }}</span> fixed</span></div>"
    end
    body << "<h2>Failures</h2>"
    body << fail_lists(entries)
    body << "<h2>Matrix</h2>"
    body << matrix_html(entries)
    cells = JSON.generate(entries.map { |e| e[:rel] }).gsub("</", "<\\/")

    File.write(File.join(outdir, "index.html"), page_html(title, body, "var XC=#{cells};"))
end

STYLE = <<~CSS
  :root { color-scheme: dark;
    /* Status colours of the Allure report; -bg and -row are the same colours darkened for the dark page. */
    --pass:#97cc64; --pass-bg:#405031; --pass-row:#343e2a;
    --fail:#fd5a3e; --fail-bg:#5f2e26; --fail-row:#482822;
    --broken:#ffd050; --broken-bg:#5f512b; --broken-row:#493f26;
    --skip:#aaaaaa; --skip-bg:#464646; --skip-row:#383838;
    --unknown:#d35ebe; --unknown-bg:#522f4c; --unknown-row:#40283c;
    --flaky:#ff9f43; --flaky-bg:#5c3b1f; }
  body { background:#1b1b1b; color:#d6d6d6; font:13px/1.5 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace; margin:0; padding:1.2em; }
  a { color:#6cc8ff; text-decoration:none; }
  a:hover { text-decoration:underline; }
  h1,h2 { font-weight:600; }
  h1 a.jenkins { color:#e8e8e8; }
  h1 a.jenkins:hover { color:#6cc8ff; }
  .badge { display:inline-block; min-width:3.2em; text-align:center; padding:0 .45em; border-radius:3px; font-weight:700; font-size:12px; }
  .badge.pass { background:var(--pass-bg); color:var(--pass); }
  .badge.fail { background:var(--fail-bg); color:var(--fail); }
  .badge.skip { background:var(--skip-bg); color:var(--skip); }
  .badge.broken { background:var(--broken-bg); color:var(--broken); }
  .badge.unknown { background:var(--unknown-bg); color:var(--unknown); }
  .counts span { margin-right:1em; }
  .c-pass { color:var(--pass); } .c-fail { color:var(--fail); } .c-skip { color:var(--skip); } .c-broken { color:var(--broken); } .c-unknown { color:var(--unknown); }
  .fn-fail { color:var(--fail); }
  table { border-collapse:collapse; }
  th,td { text-align:left; padding:.22em .9em .22em 0; border-bottom:1px solid #2a2a2a; white-space:nowrap; }
  th { color:#888; font-weight:600; }
  table.env { margin:.4em 0 .8em; border:0; }
  table.env td { border:0; padding:.05em .9em .05em 0; vertical-align:top; white-space:pre-wrap; }
  table.env td.ek { white-space:nowrap; color:#888; }
  .br { color:#8a8a8a; font-weight:400; }
  details.labels { margin:.6em 0; }
  details.labels > summary { cursor:pointer; color:#888; }
  .tr { display:inline-block; font-size:10px; font-weight:700; padding:0 .35em; border-radius:3px; margin-left:.3em; vertical-align:middle; }
  .tr.new { background:var(--fail-bg); color:var(--fail); }
  .tr.fixed { background:var(--pass-bg); color:var(--pass); }
  .tr.flaky { background:var(--flaky-bg); color:var(--flaky); }
  .tr.persistent { background:#3a3a3a; color:#c8c8c8; }
  .tr.broken { background:var(--broken-bg); color:var(--broken); }
  .tr.unknown { background:var(--unknown-bg); color:var(--unknown); }
  .tr.fail { background:var(--fail-bg); color:var(--fail); }
  label.only { margin-right:.8em; white-space:nowrap; }
  .spark { display:inline-flex; gap:1px; margin-left:.4em; vertical-align:middle; }
  .spark i { width:5px; height:11px; border-radius:1px; display:inline-block; }
  .spark .sp-p { background:var(--pass); } .spark .sp-f { background:var(--fail); }
  .spark .sp-s { background:var(--skip); } .spark .sp-b { background:var(--broken); } .spark .sp-u { background:var(--unknown); } .spark .sp-n { background:#3a3a3a; }
  .spark i.cur { outline:1px solid #d6d6d6; outline-offset:1px; margin-left:3px; }
  .spark a.sp-lnk { display:inline-flex; cursor:pointer; }
  .spark [hidden], .spark a.sp-lnk[hidden] { display:none; }
  .tools { margin:.6em 0; padding:.4em .6em; background:#242424; border:1px solid #333; border-radius:4px; display:flex; flex-wrap:wrap; gap:.4em 1.4em; align-items:center; }
  .tools { flex-direction:column; align-items:flex-start; }
  .tools.hdr { margin:.4em 0 0; padding:.2em .5em; }
  .tools select { background:#1b1b1b; color:#d6d6d6; border:1px solid #3f3f3f; border-radius:3px; font:inherit; }
  .cl { display:inline-block; min-width:7.5em; color:#888; }
  .chips, .range { display:flex; flex-wrap:wrap; gap:.3em; align-items:center; }
  button.chip { background:#1b1b1b; color:#aab; border:1px solid #3f3f3f; border-radius:10px; padding:0 .6em; font:inherit; font-size:12px; cursor:pointer; }
  button.chip:hover { border-color:#6cc8ff; }
  button.chip.on { background:#22406a; color:#e6efff; border-color:#4a78b8; }
  .rs { position:relative; width:32em; max-width:100%; height:2em; margin:0 .8em 0 .2em; }
  .rs .trk { position:absolute; left:8px; right:8px; top:.7em; height:4px; background:#333; border-radius:2px; }
  .rs .sel { position:absolute; top:0; height:4px; min-width:2px; background:#6cc8ff; border-radius:2px; }
  .rs .tk { position:absolute; left:8px; right:8px; top:1.3em; height:6px; }
  .rs .tk i { position:absolute; width:1px; height:6px; background:#555; }
  .rs .tk i.in { background:#6cc8ff; }
  .rs input[type=range] { position:absolute; left:0; top:.25em; width:100%; height:1.1em; margin:0; background:none; pointer-events:none; -webkit-appearance:none; appearance:none; }
  .rs input[type=range]::-webkit-slider-runnable-track { background:none; }
  .rs input[type=range]::-moz-range-track { background:none; }
  .rs input[type=range]::-webkit-slider-thumb { pointer-events:auto; -webkit-appearance:none; width:16px; height:16px; border-radius:50%; background:#e6efff; border:2px solid #4a78b8; cursor:grab; }
  .rs input[type=range]::-moz-range-thumb { pointer-events:auto; width:12px; height:12px; border-radius:50%; background:#e6efff; border:2px solid #4a78b8; cursor:grab; }
  #rlbl b { color:#888; font-weight:400; }
  nav.top { margin:0 0 .4em; }
  a.back { display:inline-block; background:#2a2a2a; color:#cde; border:1px solid #3f3f3f; border-radius:4px; padding:.1em .7em; margin-right:.5em; }
  a.back:hover { background:#333; border-color:#557; text-decoration:none; }
  details.fg { border-bottom:1px solid #2a2a2a; }
  details.fg > summary { cursor:pointer; padding:.15em 0; }
  details.fg > summary:hover, details.ft > summary:hover { background:#242424; }
  .gcol { display:inline-block; min-width:26em; color:#cfe0ff; }
  .fam { color:#e6c07b; font-weight:400; }
  #totals .tl { display:inline-block; min-width:17em; color:#888; }
  #totals span.tc { display:inline-block; min-width:9em; margin-right:.4em; }
  #totals span.tc b { display:inline-block; min-width:4ch; text-align:right; }
  #totals span.tc.z { color:#5a5a5a; }
  #matrix th .fam { font-size:10px; }
  button.chip.on .fam { color:#ffe2a8; }
  .gc { margin-left:.6em; }
  .gc b { color:var(--fail); } .gc b.c-broken { color:var(--broken); } .gc b.c-unknown { color:var(--unknown); }
  .fgb { padding:.1em 0 .5em 2.2em; }
  details.ft > summary { cursor:pointer; }
  .tn { display:inline-block; min-width:28em; }
  a.lg { margin-left:.6em; font-size:11px; }
  .hist { margin:.3em 0 .6em 1.6em; padding:.3em .6em; border-left:2px solid #3a3a3a; }
  .hist table td { padding:.05em .9em .05em 0; border:0; }
  .hist tr.out { opacity:.35; }
  .hist tr.cur td { font-weight:700; }
  .hist .st-p { color:var(--pass); } .hist .st-f { color:var(--fail); } .hist .st-s { color:var(--skip); } .hist .st-b { color:var(--broken); } .hist .st-u { color:var(--unknown); } .hist .st-n { color:#666; }
  header.run .range { font-size:12px; }
  .spark a.sp-lnk:hover i { outline:1px solid #6cc8ff; outline-offset:1px; }
  .diff { margin:.4em 0 .8em; }
  .diff .tr { font-size:12px; }
  .note { color:#8a8a8a; }
  .repro { margin-top:.5em; }
  button.copy { background:#2a2a2a; color:#cde; border:1px solid #3f3f3f; border-radius:4px; padding:.2em .7em; margin-right:.5em; cursor:pointer; font:inherit; }
  button.copy:hover { background:#333; border-color:#557; }
  header.run { position:sticky; top:0; background:#1b1b1b; padding:.4em 0 .8em; border-bottom:1px solid #3a3a3a; z-index:5; }
  ul.sum { list-style:none; margin:.2em 0; padding-left:1.3em; }
  ul.sum > li { border-left:1px solid #2f2f2f; padding-left:.5em; }
  .detail { margin-left:4.4em; white-space:pre-wrap; }
  .err-line { color:var(--fail); }
  .warn-line { color:#e6c07b; }
  details.fl { margin:.3em 0; }
  details.fl > summary { cursor:pointer; }
  details.fl > summary .tr { font-size:12px; min-width:2.5em; text-align:center; }
  table.fl { margin:.3em 0 .8em 1.4em; }
  table.fl tr:hover td { background:#242424; }
  .mtools { margin:.4em 0 .6em; }
  .ftools { display:flex; flex-wrap:wrap; align-items:center; gap:.5em; margin:.5em 0 .2em; }
  .fchip { display:inline-flex; align-items:center; gap:.45em; padding:.3em .7em; border:1px solid #3f3f3f; border-radius:4px; cursor:pointer; font-size:13px; user-select:none; }
  .fchip[hidden] { display:none; }
  .fchip input { margin:0; }
  .fchip b { font-size:14px; }
  .fchip .fu { color:#8a8a8a; }
  .fchip:has(input:not(:checked)) { opacity:.45; }
  .fchip.new { border-color:var(--fail-bg); } .fchip.new .fw, .fchip.new b { color:var(--fail); }
  .fchip.flaky { border-color:var(--flaky-bg); } .fchip.flaky .fw, .fchip.flaky b { color:var(--flaky); }
  .fchip.persistent { border-color:#555; } .fchip.persistent .fw, .fchip.persistent b { color:#c8c8c8; }
  .fchip.broken { border-color:var(--broken-bg); } .fchip.broken .fw, .fchip.broken b { color:var(--broken); }
  .fchip.unknown { border-color:var(--unknown-bg); } .fchip.unknown .fw, .fchip.unknown b { color:var(--unknown); }
  .fchip.fail { border-color:var(--fail-bg); } .fchip.fail .fw, .fchip.fail b { color:var(--fail); }
  .mtools input[type=search] { background:#242424; color:#d6d6d6; border:1px solid #3f3f3f; border-radius:3px; padding:.15em .4em; font:inherit; }
  #matrix th.sys { text-align:center; padding:.2em .25em; font-size:11px; }
  #matrix thead th { position:sticky; top:0; background:#1b1b1b; z-index:2; }
  #matrix tr.tot th { top:2.6em; text-align:center; font-size:11px; }
  #matrix td.suite { color:#cfe0ff; font-weight:700; }
  #matrix tr.sh td { background:#202a36; cursor:pointer; border-top:2px solid #1b1b1b; }
  #matrix tr.sh:hover td { background:#26364a; }
  #matrix tr.sh td.c-p { background:var(--pass-row); } #matrix tr.sh td.c-f { background:var(--fail-row); } #matrix tr.sh td.c-s { background:var(--skip-row); }
  #matrix tr.sh td.c-n { background:#202020; }
  #matrix tr.sh td.c-w { background:var(--flaky-bg); }
  #matrix tr.sh td.c-b { background:var(--broken-row); } #matrix tr.sh td.c-u { background:var(--unknown-row); }
  #matrix tr.sh td.c-fb { background:linear-gradient(to right, var(--fail-row) 50%, var(--broken-row) 50%); }
  #matrix tr.sh td.c-fu { background:linear-gradient(to right, var(--fail-row) 50%, var(--unknown-row) 50%); }
  #matrix tr.sh td.c-bu { background:linear-gradient(to right, var(--broken-row) 50%, var(--unknown-row) 50%); }
  #matrix tr.sh td.c-fbu { background:linear-gradient(to right, var(--fail-row) 33.3%, var(--broken-row) 33.3% 66.6%, var(--unknown-row) 66.6%); }
  #matrix .nf { color:var(--fail); } #matrix .nb { color:var(--broken); } #matrix .nu { color:var(--unknown); }
  #matrix tr.sh td.c-fb, #matrix tr.sh td.c-fu, #matrix tr.sh td.c-bu, #matrix tr.sh td.c-fbu { padding:0; }
  #matrix tr.sh td.c-fb span, #matrix tr.sh td.c-fu span, #matrix tr.sh td.c-bu span { display:inline-block; width:50%; text-align:center; }
  #matrix tr.sh td.c-fbu span { display:inline-block; width:33.3%; text-align:center; }
  #matrix tr.tot th.c-p { color:var(--pass); }
  #matrix tr.tot th.c-b, #matrix tr.tot th.c-u, #matrix tr.tot th.c-fb, #matrix tr.tot th.c-fu, #matrix tr.tot th.c-bu, #matrix tr.tot th.c-fbu { color:#c8c8c8; }
  #matrix td.c .cb { display:flex; margin:1px 0 0; gap:1px; justify-content:center; }
  #matrix td.c .cb i { flex:0 1 5px; min-width:1px; height:5px; }
  #totals div.cur { font-weight:700; }
  #matrix td.sc { font-size:11px; font-weight:700; }
  #matrix td.fn { padding-left:1.8em; }
  .tw { display:inline-block; width:1em; transition:transform .1s; }
  tbody.ms.open .tw, tbody.ms.q .tw { transform:rotate(90deg); }
  tbody.ms:not(.open):not(.q) tr.mr { display:none; }
  #matrix tbody tr:hover td { background:#242424; }
  #matrix td.c { padding:1px; border:1px solid #1b1b1b; text-align:center; min-width:3.6em; }
  #matrix td.c a { display:block; color:inherit; padding:0 .2em; font-weight:700; }
  #matrix td.c-p { background:var(--pass-bg); color:var(--pass); }
  #matrix td.c-f { background:var(--fail-bg); color:var(--fail); }
  #matrix td.c-s { background:var(--skip-bg); color:var(--skip); }
  #matrix td.c-b { background:var(--broken-bg); color:var(--broken); }
  #matrix td.c-u { background:var(--unknown-bg); color:var(--unknown); }
  #matrix td.c-n { background:#222; }
  b.mn { color:#fff; background:var(--fail); border-radius:2px; font-size:9px; padding:0 2px; margin-left:2px; }
  b.mf { color:var(--flaky); margin-left:2px; }
  .mtools b.mn, .mtools b.mf { font-size:11px; }
  section.log { margin-top:1em; border-top:2px solid #3a3a3a; padding-top:.6em; }
  .ln { display:flex; align-items:flex-start; }
  .ln .ts { flex:0 0 auto; width:12ch; color:#666; user-select:none; }
  .ln .content { flex:1 1 auto; white-space:pre-wrap; padding-left:calc(var(--i,0) * 1.4em); overflow-wrap:anywhere; }
  .ln .tag { display:inline-block; min-width:3.4ch; text-align:center; margin-right:.55em; border-radius:2px; padding:0 .2em; color:#bbb; }
  .blk { border-left:3px solid transparent; }
  .blk:target, .blk.tgt { border-left:3px solid #b9b34a; background:rgba(185,179,74,.07); margin-left:-3px; scroll-margin-top:5em; }
  .t-info .tag { background:#1f4d2b; color:#cdeccd; }
  .t-warn .tag { background:#5a4a1f; color:#ffd98a; }
  .t-err .tag, .t-fatal .tag { background:var(--fail-bg); color:var(--fail); }
  .t-fatal .tag { font-weight:700; }
  .t-dbg .tag { color:#8fd18f; }
  .t-noice .tag { color:#888; }
  .io-out .tag { color:#7fc77f; }
  .io-err .tag, .bg-err .tag { color:var(--fail); }
  .io-in .tag { color:#8a8a8a; }
  .io-con .tag { color:#5fc9c9; }
  .io-bg .tag { color:#c98ac9; }
  .res-ok .tag { color:var(--pass); }
  .res-fail .tag { background:var(--fail-bg); color:var(--fail); }
  .res-warn .tag { background:#5a4a1f; color:#ffd98a; }
  .ast-ok .tag { background:var(--pass-bg); color:var(--pass); }
  .ast-fail .tag { background:var(--fail-bg); color:var(--fail); }
  .tag-tst .tag { background:#22406a; color:#cfe0ff; }
  .tag-tc .tag { background:#2456a8; color:#fff; }
  .tc-ok .tag { background:var(--pass-bg); color:var(--pass); }
  .tc-fail .tag { background:var(--fail-bg); color:var(--fail); }
  .tc-broken .tag { background:var(--broken-bg); color:var(--broken); }
  .tst-unknown .tag { background:var(--unknown-bg); color:var(--unknown); }
  .tag-cap .tag { background:#4a2a55; color:#e9c7f2; }
  .tag-run .tag { background:#1d4a52; color:#bfe9f0; }
  .tst-fail .tag { background:var(--fail-bg); color:var(--fail); }
  .tst-skip .tag { background:var(--skip-bg); color:var(--skip); }
  details.run { margin:0; }
  details.run > summary { list-style:none; cursor:pointer; }
  details.run > summary::-webkit-details-marker { display:none; }
  details.run > summary .cmd { color:#bfe9f0; }
  details.run > summary:hover .cmd { text-decoration:underline; }
  details.run.run-fail > summary .cmd { color:#ffb3b3; }
  details.run.run-fail > summary .tag { background:var(--fail-bg); color:var(--fail); }
  details.run .exit.ok { color:var(--pass); margin-right:.6em; }
  details.run .exit.bad { color:var(--fail); margin-right:.6em; font-weight:700; }
  details.run .exit.warn { color:#ffd98a; margin-right:.6em; }
CSS

APP_JS = <<~'JS'
  document.addEventListener("click", function (ev) {
    var b = ev.target.closest("button.copy");
    if (!b) return;
    var el = document.getElementById(b.dataset.target);
    if (!el) return;
    var t = b.textContent;
    function done(ok) {
      b.textContent = ok ? "copied!" : "copy failed";
      setTimeout(function () { b.textContent = t; }, 1200);
    }
    // The clipboard API only exists on https or localhost; over plain http copy through a hidden textarea.
    function fallback() {
      var ta = document.createElement("textarea");
      ta.value = el.textContent;
      ta.style.position = "fixed"; ta.style.opacity = "0";
      document.body.appendChild(ta);
      ta.select();
      var ok = false;
      try { ok = document.execCommand("copy"); } catch (e) {}
      document.body.removeChild(ta);
      done(ok);
    }
    if (navigator.clipboard && window.isSecureContext) navigator.clipboard.writeText(el.textContent).then(function () { done(true); }, fallback);
    else fallback();
  });

  // Unpacks the gzipped full log of a file page, then jumps to the #anchor that may point into it.
  (function () {
    var z = document.getElementById("logz");
    if (!z) return;
    if (!window.DecompressionStream) {
      z.insertAdjacentHTML("afterend", "<p class='note'>This browser cannot unpack the log.</p>");
      return;
    }
    var bin = atob(z.textContent), buf = new Uint8Array(bin.length);
    for (var i = 0; i < bin.length; i++) buf[i] = bin.charCodeAt(i);
    new Response(new Blob([buf]).stream().pipeThrough(new DecompressionStream("gzip"))).text().then(function (html) {
      z.insertAdjacentHTML("afterend", html);
      var t = location.hash && document.getElementById(decodeURIComponent(location.hash.slice(1)));
      if (t) { t.classList.add("tgt"); t.scrollIntoView(); }
    });
  })();

  (function () {
    var H = (window.XH || {}).h || [], C = window.XC || [];
    function $(id) { return document.getElementById(id); }
    function each(sel, fn) { Array.prototype.forEach.call(document.querySelectorAll(sel), fn); }
    function store(k, v) {
      try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) {}
      return null;
    }

    // n is the selected range {a, b} of history indexes. Runs of a test inside it; when it ran in none of
    // them, its last run before the range, so it is not "new".
    function inR(i, n) { return i >= n.a && i <= n.b; }
    function runs(s, n) {
      if (n.none) return [];
      var h = [], last = null;
      for (var i = 0; i < H.length; i++) {
        if (s[i] === "-") continue;
        if (inR(i, n)) h.push([H[i].r, s[i], i]); else if (i < n.a) last = [H[i].r, s[i], i];
      }
      return h.length || !last ? h : [last];
    }
    // Same verdict as fail_class in xml2html.rb, over runs().
    function failClass(s, n) {
      if (n.none) return ["fail", "FAIL"];
      var h = runs(s, n).map(function (x) { return x[1] === "b" || x[1] === "u" ? [x[0], "f", x[2]] : x; });
      if (!h.length) return ["new", "first run"];
      var st = 0;
      while (st < h.length && h[h.length - 1 - st][1] === "f") st++;
      var before = h.slice(0, h.length - st), tot = h.length + 1;
      var nf = h.filter(function (x) { return x[1] === "f"; }).length + 1;
      if (!before.length) return ["persistent", "failed all " + tot + " runs"];
      if (!before.some(function (x) { return x[1] === "f"; }))
        return ["new", st === 0 ? "NEW FAIL" : "failing since " + h[h.length - st][0] + " (" + (st + 1) + " runs)"];
      return ["flaky", "failed " + nf + " of " + tot + " runs"];
    }
    function prev(s, n) {
      var h = runs(s, n);
      return h.length ? h[h.length - 1][1] : null;
    }
    function mixed(s, c, n) {
      var p = c === "p", f = c === "f";
      runs(s, n).forEach(function (x) { p = p || x[1] === "p"; f = f || x[1] === "f"; });
      return p && f;
    }
    // Verdict of one test: new / flaky / persistent for a failure, broken for a cut-off test, unknown for a crashed one,
    // fixed or flakyp for a pass.
    function verdict(s, c, n) {
      if (c === "b") return { k: "broken", t: "BROKEN" };
      if (c === "u") return { k: "unknown", t: "UNKNOWN" };
      if (c === "f") { var fc = failClass(s, n); return { k: fc[0], t: fc[1] }; }
      if (c === "p" && prev(s, n) === "f") return { k: "fixed", t: "FIXED", fl: mixed(s, c, n) };
      return { k: mixed(s, c, n) ? "flakyp" : null };
    }
    function tags(v) {
      var o = "";
      if (v.k === "new" || v.k === "flaky" || v.k === "persistent" || v.k === "fail" || v.k === "broken" || v.k === "unknown") o += ' <span class="tr ' + v.k + '">' + v.t + "</span>";
      if (v.k === "fixed") o += ' <span class="tr fixed">FIXED</span>';
      if (v.k === "flakyp" || v.fl) o += ' <span class="tr flaky">flaky</span>';
      return o;
    }

    var rfrom = $("rfrom"), rto = $("rto"), fdut = $("fdut"), fbr = $("fbr"), mf = $("mfilter"), mo = $("mfail");
    var ronly = $("ronly");
    // With "this run only", or no earlier run at all, the range is empty: no earlier run is shown or used for a verdict.
    function range() {
      if (!rfrom || (ronly && ronly.checked)) return { a: H.length, b: H.length - 1, none: true };
      var a = +rfrom.value, b = +rto.value;
      return a <= b ? { a: a, b: b } : { a: b, b: a };
    }
    var groups = Array.prototype.slice.call(document.querySelectorAll("details.fg"));
    var WORD = { p: "pass", f: "FAIL", s: "skip", b: "BROKEN", u: "UNKNOWN", "-": "not run" };
    function fmt(t) {
      var d = new Date(t * 1000);
      function z(x) { return (x < 10 ? "0" : "") + x; }
      return d.getFullYear() + "-" + z(d.getMonth() + 1) + "-" + z(d.getDate()) + " " + z(d.getHours()) + ":" + z(d.getMinutes());
    }

    // Run history of one test, newest first, with a one-line summary of when it last passed and started failing.
    function histHtml(det) {
      var t = det.querySelector(".trs"), s = t.dataset.s, c = t.dataset.c, cur = (window.XH || {}).cur || {};
      var rows = [], i, lastPass = null, ran = 0, nf = 0, nb = 0, nu = 0;
      for (i = 0; i < H.length; i++) {
        if (s[i] !== "-") { ran++; if (s[i] === "f") nf++; if (s[i] === "b") nb++; if (s[i] === "u") nu++; }
        if (s[i] === "p") lastPass = H[i];
      }
      if (c === "f") nf++;
      if (c === "b") nb++;
      if (c === "u") nu++;
      var streak = c === "f" ? 1 : 0;
      for (i = H.length - 1; c === "f" && i >= 0; i--) { if (s[i] === "-") continue; if (s[i] !== "f") break; streak++; }
      var sum = c === "b" ? "Cut off before it finished in this run (suite timeout or killed). " :
        c === "u" ? "The test script crashed in this run (exception). " : "";
      sum += "failed " + nf + (nb ? ", broken " + nb : "") + (nu ? ", unknown " + nu : "") + " of the " + (ran + 1) + " runs it ran in (last " + (H.length + 1) + " runs). ";
      sum += lastPass ? "Last pass: " + fmt(lastPass.t) + ". " : "No pass in the history. ";
      if (streak > 1) sum += "Failing " + streak + " runs in a row.";
      return '<div class="note">' + sum + "</div>" + histRows(det, s, c, cur);
    }
    function histRows(det, s, c, cur) {
      var rows = [];
      rows.push('<tr class="cur"><td>' + fmt(cur.t) + ' (this run)</td><td class="st-' + c + '">' + WORD[c] + "</td><td></td></tr>");
      for (var i = H.length - 1; i >= 0; i--) {
        var b = det.querySelector('summary .spark i[data-i="' + i + '"]'), a = b && b.parentNode.classList.contains("sp-lnk") ? b.parentNode : null;
        rows.push('<tr data-i="' + i + '"><td>' + fmt(H[i].t) + '</td><td class="st-' + (s[i] === "-" ? "n" : s[i]) + '">' +
          WORD[s[i]] + "</td><td>" + (a ? '<a href="' + a.getAttribute("href") + '">log</a>' : "") + "</td></tr>");
      }
      return "<table><tbody>" + rows.join("") + "</tbody></table>";
    }
    document.addEventListener("toggle", function (ev) {
      var d = ev.target;
      if (!d.classList || !d.classList.contains("ft") || !d.open) return;
      var h = d.querySelector(".hist");
      if (!h.innerHTML) { h.innerHTML = histHtml(d); dim(); }
    }, true);
    // Greys out the runs that the selected range leaves out of a test's verdict.
    function dim() {
      var n = range();
      each("details.ft .hist", function (h) {
        if (!h.innerHTML) return;
        var keep = {};
        runs(h.parentNode.querySelector(".trs").dataset.s, n).forEach(function (x) { keep[x[2]] = true; });
        Array.prototype.forEach.call(h.querySelectorAll("tr[data-i]"), function (tr) { tr.classList.toggle("out", !keep[tr.dataset.i]); });
      });
    }
    // Scripts per status, the same split as the Allure report: total, passed, failed, broken, skipped, unknown.
    function scriptLine(t, label, cur) {
      var ran = t.n - t.s, pct = ran ? Math.floor((ran - t.f - t.b - t.u) * 1000 / ran) / 10 : 100;
      if (!t.n) return '<div><span class="tl">' + label + '</span><span class="note">not run on the selected DUTs</span></div>';
      function cell(v, cls, word) { return '<span class="tc ' + (v ? cls : "z") + '"><b>' + v + "</b> " + word + "</span>"; }
      return '<div class="' + (cur ? "cur" : "") + '"><span class="tl">' + label + "</span>" +
        cell(t.n, "", "scripts") + cell(ran - t.f - t.b - t.u, "c-pass", "passed") + cell(t.f, "c-fail", "failed") +
        cell(t.b, "c-broken", "broken") + cell(t.s, "c-skip", "skipped") + cell(t.u, "c-unknown", "unknown") +
        '<span class="tc ' + (pct === 100 ? "c-pass" : pct >= 90 ? "c-skip" : "c-fail") + '"><b>' + pct.toFixed(1) + "%</b> coverage</span></div>";
    }
    function picked(box) {
      var v = {}, any = false;
      if (box) Array.prototype.forEach.call(box.querySelectorAll("button.chip.on[data-v]"), function (c) { v[c.dataset.v] = any = true; });
      return any ? v : null;
    }
    function match(el) {
      var d = picked(fdut), b = picked(fbr);
      return (!d || d[el.dataset.dut]) && (!b || b[el.dataset.br]);
    }

    function apply() {
      var n = range(), i;
      showRange(n);
      each(".spark", function (sp) {
        var t = sp.parentNode.querySelector(".trs"), keep = {};
        if (t) runs(t.dataset.s, n).forEach(function (x) { keep[x[2]] = true; });
        Array.prototype.forEach.call(sp.querySelectorAll("i[data-i]"), function (b) {
          var el = b.parentNode.classList.contains("sp-lnk") ? b.parentNode : b, i = +b.dataset.i;
          el.hidden = !inR(i, n) && !keep[i];
        });
      });
      each(".trs", function (t) { t.innerHTML = tags(verdict(t.dataset.s, t.dataset.c, n)); });

      // With "this run only" there is no history, so new / flaky / persistent are one "failed" filter.
      var scnt = { "new": 0, flaky: 0, persistent: 0, fail: 0, broken: 0, unknown: 0 }, want = {};
      each("input.fk", function (c) {
        want[c.value] = c.checked;
        c.parentNode.hidden = c.value === "fail" ? !n.none : c.value !== "broken" && c.value !== "unknown" && !!n.none;
      });
      groups.forEach(function (g) {
        var gc = { "new": 0, flaky: 0, persistent: 0, fail: 0, broken: 0, unknown: 0 }, ok = match(g), tests = g.querySelectorAll("details.ft");
        Array.prototype.forEach.call(tests, function (t) {
          var tr = t.querySelector(".trs");
          gc[tr.dataset.c === "b" ? "broken" : tr.dataset.c === "u" ? "unknown" : failClass(tr.dataset.s, n)[0]]++;
        });
        // Same as script_class in xml2html.rb: a script is in one chip by its own status, as in Allure, and lists all its tests.
        var sk = g.dataset.fst === "b" ? "broken" : g.dataset.fst === "u" ? "unknown" :
          ["new", "flaky", "persistent", "fail"].filter(function (k) { return gc[k]; })[0] || "fail";
        if (ok) scnt[sk]++;
        g.hidden = !ok || !want[sk];
        g._new = sk === "new" ? 1 : 0;
        g._n = tests.length;
        // "N failing" in red, "M broken" in purple, "K unknown" in grey, then the kinds in the filter order: new, flaky, persistent.
        var nf = gc["new"] + gc.flaky + gc.persistent + gc.fail, o = "";
        if (nf) o += '<b class="c-fail">' + nf + " failing</b>";
        if (gc.broken) o += (o ? " " : "") + '<b class="c-broken">' + gc.broken + " broken</b>";
        if (gc.unknown) o += (o ? " " : "") + '<b class="c-unknown">' + gc.unknown + " unknown</b>";
        ["new", "flaky", "persistent"].forEach(function (k) { if (gc[k]) o += ' <span class="tr ' + k + '">' + gc[k] + " " + k + "</span>"; });
        g.querySelector(".gc").innerHTML = o;
      });
      groups.slice().sort(function (a, b) { return (b._new - a._new) || (b._n - a._n) || (a.dataset.o - b.dataset.o); })
        .forEach(function (g) { $("fails").appendChild(g); });
      for (var k in scnt) {
        if ($("s-" + k)) { $("s-" + k).textContent = scnt[k]; $("sw-" + k).textContent = scnt[k] === 1 ? "script" : "scripts"; }
      }
      dim();

      var m = $("matrix");
      if (!m) return;
      var show = [];
      each("#matrix thead tr:first-child th", function (th, j) { show[j] = !th.dataset.dut || match(th); });
      var tot = { n: 0, f: 0, s: 0, b: 0, u: 0 }, stot = { nw: 0, fx: 0, fl: 0, bk: 0, uk: 0 };
      var q = mf.value.toLowerCase();
      each("#matrix tr", function (tr) {
        var anyFail = false;
        Array.prototype.forEach.call(tr.cells, function (td, j) {
          td.hidden = !show[j];
          if (td.hidden || td.dataset.x === undefined) return;
          var x = +td.dataset.x, nw = false, fl = false, ff = false, fx = false;
          (C[x] || []).forEach(function (str) {
            var v = verdict(str.slice(0, -1), str.slice(-1), n);
            if (v.k === "new") nw = true;
            if (v.k === "flaky") ff = true;
            if (v.k === "fixed") fx = true;
            if (v.k === "flaky" || v.k === "flakyp" || v.fl) fl = true;
          });
          // A broken or unknown script counts there only, not also as a new or flaky fail.
          var isF = td.classList.contains("c-f");
          if (isF && nw) stot.nw++; if (isF && ff && !nw) stot.fl++; if (fx) stot.fx++; if (td.classList.contains("c-b")) stot.bk++; if (td.classList.contains("c-u")) stot.uk++;
          td.querySelector(".mk").innerHTML = (nw ? '<b class="mn">N</b>' : "") + (fl ? '<b class="mf">~</b>' : "");
          var isFail = td.classList.contains("c-f"), h = td.dataset.h || "";
          tot.n++; if (isFail) tot.f++; if (td.classList.contains("c-s")) tot.s++; if (td.classList.contains("c-b")) tot.b++; if (td.classList.contains("c-u")) tot.u++;
          // The cell's bars: the file in each selected run, then this run; a row "has failures" if any of them failed.
          var bars = "";
          for (var k = n.a; rfrom && k <= n.b; k++) {
            bars += '<i class="sp-' + (h[k] === "-" || !h[k] ? "n" : h[k]) + '" title="' + fmt(H[k].t) + ": " + WORD[h[k] || "-"] + '"></i>';
            if (h[k] === "f" || h[k] === "b" || h[k] === "u") anyFail = true;
          }
          td.querySelector(".cb").innerHTML = bars;
          anyFail = anyFail || isFail || td.classList.contains("c-b") || td.classList.contains("c-u");
        });
        if (tr.dataset.k !== undefined) {
          tr.hidden = (q && tr.dataset.k.indexOf(q) < 0) || (mo.checked && !anyFail);
          tr.cells[0].className = anyFail ? "fn fn-fail" : "fn";
          tr.dataset.f = anyFail ? 1 : 0;
        }
      });
      // Suite row cells: scripts that failed on that DUT in this run, and in how many selected runs one did.
      each("#matrix tr.sh", function (sh) {
        var rows = sh.parentNode.querySelectorAll("tr.mr");
        Array.prototype.forEach.call(sh.cells, function (td, j) {
          td.hidden = !show[j];
          if (!td.classList.contains("sc")) return;
          var nowF = 0, nowB = 0, nowU = 0, ranN = 0, runF = {};
          Array.prototype.forEach.call(rows, function (r) {
            var c = r.cells[j];
            if (!c || c.dataset.x === undefined) return;
            ranN++;
            if (c.classList.contains("c-f")) nowF++;
            if (c.classList.contains("c-b")) nowB++;
            if (c.classList.contains("c-u")) nowU++;
            var h = c.dataset.h || "";
            for (var k = n.a; rfrom && k <= n.b; k++) if (h[k] === "f" || h[k] === "b" || h[k] === "u") runF[k] = true;
          });
          var nr = Object.keys(runF).length, sel = rfrom ? n.b - n.a + 1 : 0;
          // Same split as fb_cell in xml2html.rb: red failed, purple broken, grey unknown, one part each.
          var parts = [[nowF, "nf", "f"], [nowB, "nb", "b"], [nowU, "nu", "u"]].filter(function (x) { return x[0]; });
          td.innerHTML = parts.map(function (x) { return '<span class="' + x[1] + '">' + x[0] + "</span>"; }).join("");
          td.className = "c sc " + (!ranN ? "c-n" : parts.length ? "c-" + parts.map(function (x) { return x[2]; }).join("") : nr ? "c-w" : "c-p");
          var fw = [nowF ? nowF + " failed" : "", nowB ? nowB + " broken" : "", nowU ? nowU + " unknown" : ""].filter(Boolean).join(", ");
          td.title = !ranN ? "" : (fw || "none failed, broken or unknown") + " of " + ranN + " scripts in this run" +
            (sel ? "; a script failed, was broken or unknown in " + nr + " of the " + sel + " selected earlier runs" : "");
        });
      });
      // A suite with no file left after filtering is hidden; a text filter opens the suites it matches.
      each("#matrix tbody.ms", function (tb) {
        var shown = tb.querySelectorAll("tr.mr:not([hidden])").length;
        tb.hidden = !shown;
        tb.classList.toggle("q", !!q && shown > 0);
      });
      // Script totals: this run, then each selected run newest first; all for the selected DUTs and branches.
      function runTot(i) {
        var t = { n: 0, f: 0, s: 0, b: 0, u: 0 };
        for (var col in H[i].c) {
          var sl = col.indexOf("/");
          if (!match({ dataset: { dut: col.slice(0, sl), br: col.slice(sl + 1) } })) continue;
          t.n += H[i].c[col][0]; t.f += H[i].c[col][1]; t.s += H[i].c[col][2]; t.b += H[i].c[col][3] || 0; t.u += H[i].c[col][4] || 0;
        }
        return t;
      }
      var tl = scriptLine(tot, fmt(((window.XH || {}).cur || {}).t) + " (this run)", true);
      for (i = n.b; rfrom && i >= n.a; i--) tl += scriptLine(runTot(i), fmt(H[i].t));
      $("totals").innerHTML = tl;
      if ($("ds-new")) { $("ds-new").textContent = stot.nw; $("ds-fixed").textContent = stot.fx; $("ds-flaky").textContent = stot.fl; $("ds-broken").textContent = stot.bk; $("ds-unknown").textContent = stot.uk; }
    }

    // Start and end, as offsets from the newest run, are remembered across pages and runs.
    function showRange(n) {
      if (!rfrom) return;
      document.querySelector(".rs").hidden = !!n.none;
      if ($("vsline")) $("vsline").hidden = !!n.none;
      if (n.none) { $("rlbl").innerHTML = '<span class="note">no earlier run compared</span>'; return; }
      var L = H.length - 1 || 1, c1 = n.b - n.a + 1, sel = document.querySelector(".rs .sel");
      $("rlbl").innerHTML = "<b>start</b> " + fmt(H[n.a].t) + " &nbsp; <b>end</b> " + fmt(H[n.b].t) +
        ' &nbsp; <span class="note">' + c1 + " run" + (c1 === 1 ? "" : "s") + "</span>";
      sel.style.left = (n.a * 100 / L) + "%";
      sel.style.width = ((n.b - n.a) * 100 / L) + "%";
      each(".rs .tk i", function (b) { b.classList.toggle("in", inR(+b.dataset.i, n)); });
    }
    if (ronly) {
      ronly.checked = store("xml2html-only") === "1";
      ronly.addEventListener("change", function () { store("xml2html-only", ronly.checked ? "1" : "0"); apply(); });
    }
    if (rfrom) {
      var L0 = H.length - 1, sv = (store("xml2html-rng") || "0,0").split(","), tm = null;
      rfrom.value = Math.max(0, L0 - (+sv[0] || 0));
      rto.value = Math.max(0, L0 - (+sv[1] || 0));
      [rfrom, rto].forEach(function (el) {
        el.addEventListener("input", function () {
          var n = range();
          store("xml2html-rng", (L0 - n.a) + "," + (L0 - n.b));
          showRange(n);
          clearTimeout(tm);
          tm = setTimeout(apply, 120);
        });
      });
    }
    // DUT and branch chips; the selection is remembered on the index.
    [fdut, fbr].forEach(function (box) {
      if (!box) return;
      var all = box.querySelector("button.all"), saved = (store("xml2html-" + box.id) || "").split("\n");
      function sync() {
        var on = box.querySelectorAll("button.chip.on[data-v]");
        all.classList.toggle("on", !on.length);
        store("xml2html-" + box.id, Array.prototype.map.call(on, function (c) { return c.dataset.v; }).join("\n"));
        apply();
      }
      Array.prototype.forEach.call(box.querySelectorAll("button.chip[data-v]"), function (c) {
        if (saved.indexOf(c.dataset.v) >= 0) c.classList.add("on");
        c.addEventListener("click", function () { c.classList.toggle("on"); sync(); });
      });
      all.classList.toggle("on", !box.querySelector("button.chip.on[data-v]"));
      all.addEventListener("click", function () {
        Array.prototype.forEach.call(box.querySelectorAll("button.chip.on[data-v]"), function (c) { c.classList.remove("on"); });
        sync();
      });
    });
    if (mf) { mf.addEventListener("input", apply); mo.addEventListener("change", apply); }
    each("input.fk", function (c) { c.addEventListener("change", apply); });
    // Matrix suites open and close on a click of their row; the open ones are remembered.
    var openS = (store("xml2html-msopen") || "").split("\n");
    each("#matrix tbody.ms", function (tb) { if (openS.indexOf(tb.dataset.s) >= 0) tb.classList.add("open"); });
    function saveS() {
      store("xml2html-msopen", Array.prototype.map.call(document.querySelectorAll("#matrix tbody.ms.open"),
        function (tb) { return tb.dataset.s; }).join("\n"));
    }
    document.addEventListener("click", function (ev) {
      var tr = ev.target.closest("#matrix tr.sh");
      if (!tr) return;
      tr.parentNode.classList.toggle("open");
      saveS();
    });
    if ($("mexp")) {
      $("mexp").addEventListener("click", function () { each("#matrix tbody.ms", function (tb) { tb.classList.add("open"); }); saveS(); });
      $("mcol").addEventListener("click", function () { each("#matrix tbody.ms", function (tb) { tb.classList.remove("open"); }); saveS(); });
    }
    if ($("fexp")) {
      $("fexp").addEventListener("click", function () { groups.forEach(function (g) { if (!g.hidden) g.open = true; }); });
      $("fcol").addEventListener("click", function () { groups.forEach(function (g) { g.open = false; }); });
    }
    apply();
  })();
JS

# Per column ("<dut>/<branch>") of one history record: [scripts, failed, skipped, broken, unknown].
def col_totals(rec)
    out = Hash.new { |h, k| h[k] = [0, 0, 0, 0, 0] }
    (rec["fs"] || {}).each do |fk, fst|
        t = out[fk.split("::", 2)[0]]
        t[0] += 1
        t[1] += 1 if fst == "f"
        t[2] += 1 if fst == "s"
        t[3] += 1 if fst == "b"
        t[4] += 1 if fst == "u"
    end
    out
end

# XH lists the window runs (run id, start time, column totals) and this run, for the page script.
def page_html(title, body, js = "")
    hist = JSON.generate({ "h" => $HIST.map { |r| { "r" => when_s(r["ts"]), "t" => r["ts"].to_i, "c" => col_totals(r) } },
                           "cur" => { "r" => when_s($RUN_TS), "t" => $RUN_TS } }).gsub("</", "<\\/")
    "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">" \
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">" \
    "<title>#{esc(title)}</title><style>#{STYLE}</style></head><body>#{body}" \
    "<script>var XH=#{hist};#{js}</script><script src=\"app.js?v=#{Zlib.crc32(APP_JS).to_s(16)}\" defer></script></body></html>"
end

# ---------------------------------------------------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------------------------------------------------

# DUT, branch and suite of an XML from its path, local <system>/<branch>/suite_<suite>-<system>_ET.xml
# or Jenkins suites/suite_<suite>-<system>-<n>/<image>-suite_<suite>-<system>_ET.xml.
def xml_info(xml, dir)
    base = File.basename(xml).sub(/_ET\.xml\z/, "")
    info = { :suite => base.sub(/\A.*?suite_/, "") }
    return info unless dir
    parts = Pathname.new(xml).relative_path_from(Pathname.new(dir)).each_filename.to_a
    if parts.size == 3 && parts[0] == "suites" && parts[1] =~ /\Asuite_([a-z0-9_]+)-([^@]+?)(?:@.+)?-\d+\z/
        info[:suite], info[:sys] = $1, $2
    elsif parts.size == 3
        info[:sys], info[:branch] = parts[0], parts[1]
    end
    info[:suite] = info[:suite].sub(/-#{Regexp.escape(info[:sys])}\z/, "") if info[:sys]
    info
end

def first_ts(xml)
    File.open(xml) { |f| f.read(4096) }.to_s[/<test_run ts="(\d+)\./, 1].to_i
end

xmls = ARGV.dup
xmls += Dir.glob(File.join($options[:dir], "**", "*_ET.xml")) if $options[:dir]
xmls = xmls.uniq.sort

if $options[:out].nil? || xmls.empty?
    STDERR.puts("need -o OUTDIR and at least one *_ET.xml (via args or -d DIR)")
    exit(1)
end

outdir = $options[:out]
FileUtils.mkdir_p(outdir)
title = $options[:title] || "Test report"

$RUN_TS = xmls.map { |x| first_ts(x) }.select(&:positive?).min || Time.now.to_i
$RUN_ID = $options[:run_id] || Time.at($RUN_TS).strftime("%Y%m%d-%H%M")
$HIST = window(load_history($options[:hist_in]), $RUN_TS)
STDERR.puts("history: #{$HIST.size} earlier run(s) in window")

results = par_map(xmls, $options[:jobs]) do |xml|
    begin
        process_xml(xml, xml_info(xml, $options[:dir]), outdir)
    rescue => ex
        STDERR.puts("#{xml}: #{ex.class}: #{ex}")
        nil
    end
end
xmls.zip(results).each { |x, r| STDERR.puts("failed to render #{x}") if r.nil? }
entries = results.compact.flatten

record = { "run" => $RUN_ID, "v" => 1, "ts" => $RUN_TS, "nolink" => ($RUN_URL_TPL.nil? || nil),
           "fs" => entries.to_h { |e| [e[:filekey], e[:fst]] },
           "pg" => entries.to_h { |e| [e[:filekey], e[:page]] },
           "r" => entries.to_h { |e| [e[:filekey], e[:results]] } }
Zlib::GzipWriter.open(File.join(outdir, HIST_FILE)) do |gz|
    ($HIST + [record.compact]).each { |rec| gz.puts(JSON.generate(rec)) }
end

# A test whose name varies per run never builds up history, so report the overlap with the previous run.
if $HIST.any?
    prev = $HIST.last["r"] || {}
    cur_keys = entries.flat_map { |e| e[:results].keys.map { |k| "#{e[:filekey]}::#{k}" } }
    prev_keys = prev.flat_map { |fk, r| r.keys.map { |k| "#{fk}::#{k}" } }
    unseen = (cur_keys - prev_keys).size
    STDERR.puts("history: #{cur_keys.size} tests, #{unseen} not in run #{$HIST.last["run"]}, " \
                "#{(prev_keys - cur_keys).size} of its #{prev_keys.size} tests missing here")
end

File.write(File.join(outdir, "app.js"), APP_JS)
write_index(entries, outdir, title, $options[:link])
STDERR.puts("wrote #{entries.size} file page(s) + index.html to #{outdir}")
