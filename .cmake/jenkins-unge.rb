#!/usr/bin/env ruby

# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

# Local equivalent of the build part of Jenkinsfile_UNGE (a push build, not
# the nightly). Runs the same stages, in the same order, with the same commands:
#
#   Checkout
#   Build in parallel    arm64 + coverity, arm, mips, lmstax-check,
#                        misc (style, copyright, license, docs)
#   Aggregate Binaries   (without the artifactory upload, unless --upload)
#
# What is built is the current state of this repo: HEAD plus the uncommitted
# changes to tracked files (staged or not). Untracked files are not included,
# stage them with `git add` if they are needed. The snapshot is made with
# `git stash create` + `git commit-tree`, which neither changes the working
# tree, the index nor any ref.
#
# Nothing is done in the tree this script is started from. Every Jenkins pod
# gets its own directory below the work dir (-w), stash/unstash is emulated by
# copying files through <work-dir>/stash, and each command that Jenkins runs
# inside a container is run inside the same docker image:
#   pod-mesa-base, pod-mesa-build -> mesa-build-env via `dr`
#   velocitysp-builder            -> the image from .cmake/pod-misra-lmstax.yaml
#
# Exit code: 0 = SUCCESS, 1 = FAILURE, 2 = UNSTABLE.

require 'optparse'
require 'fileutils'
require 'open3'
require 'yaml'
require 'shellwords'

# Same value as in Jenkinsfile_UNGE
TEST_NIGHTLY_BRANCH_NAME = 'master.nightly'

RESULT_ORDER = [:SUCCESS, :UNSTABLE, :FAILURE]

$log_mutex = Mutex.new

def log(msg, label = "jenkins")
    $log_mutex.synchronize do
        msg.to_s.each_line { |l| STDOUT.puts "#{Time.now.strftime('%H:%M:%S')} [#{label}] #{l.chomp}" }
        STDOUT.flush
    end
end

def capture(cmd, chdir:)
    out, st = Open3.capture2(cmd, chdir: chdir)
    raise "Command failed: #{cmd}" unless st.success?
    out
end

# ---------------------------------------------------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------------------------------------------------

$top = capture("git rev-parse --show-toplevel", chdir: __dir__).strip

$options = {
    :branch   => %x(git -C #{$top} symbolic-ref --short -q HEAD).strip,
    :build_no => Time.now.strftime('%Y%m%d%H%M%S'),
    :work_dir => File.expand_path("../#{File.basename($top)}-jenkins", $top),
    :skip     => [],
}

STAGES = %w[arm64 coverity arm mips lmstax style copyright license docs aggregate]

OptionParser.new do |opts|
    opts.banner = "Usage: jenkins-unge.rb [options]"
    opts.on("-h", "--help", "This message") { puts opts; exit }
    opts.on("-w", "--work-dir dir",
            "Folder holding the pod directories (default: #{$options[:work_dir]})") { |v| $options[:work_dir] = File.expand_path(v) }
    opts.on("-b", "--branch name",
            "Branch name, as BRANCH_NAME in Jenkins (default: #{$options[:branch]})") { |v| $options[:branch] = v }
    opts.on("-n", "--build-number no",
            "BUILD_NUMBER (default: a time stamp)") { |v| $options[:build_no] = v }
    opts.on("--committed", "Only build HEAD, without the uncommitted changes") { $options[:committed] = true }
    opts.on("--skip stage", STAGES, "Skip a stage (repeatable): #{STAGES.join('|')}") { |v| $options[:skip] << v }
    opts.on("--upload",
            "Upload to artifactory, needs ARTIFACTORY_USER/ARTIFACTORY_PASS in the environment") { $options[:upload] = true }
    opts.on("-q", "--quiet", "Only write the output of the stages to the log files") { $options[:quiet] = true }
end.parse!

if $options[:upload] && !(ENV['ARTIFACTORY_USER'] && ENV['ARTIFACTORY_PASS'])
    abort "--upload needs ARTIFACTORY_USER and ARTIFACTORY_PASS"
end

$head = capture("git rev-parse HEAD", chdir: $top).strip
$sha  = $head
unless $options[:committed]
    stash_sha = capture("git stash create", chdir: $top).strip
    unless stash_sha.empty?
        $sha = capture("git commit-tree #{stash_sha}^{tree} -p HEAD -m 'jenkins-unge.rb: uncommitted changes'",
                       chdir: $top).strip
    end
end

$work      = $options[:work_dir]
$base      = File.join($work, "base")   # Workspace of the top level agent (pod-base.yaml)
$stash_dir = File.join($work, "stash")
$log_dir   = File.join($work, "logs")

# Environment of the pipeline (the environment block + withCredentials). It is
# written into the script run in the container, as `dr` can not pass on values
# with spaces in them.
$env = { 'USER' => 'jenkins-mesa', 'USER_NAME' => 'jenkins', 'BUILD_NUMBER' => $options[:build_no],
         'BLD_ID' => $options[:build_no], 'BRANCH_NAME' => $options[:branch],
         'GIT_BRANCH' => $options[:branch], 'GIT_COMMIT' => $sha }
$env.merge!('ARTIFACTORY_USER' => ENV['ARTIFACTORY_USER'], 'ARTIFACTORY_PASS' => ENV['ARTIFACTORY_PASS']) if $options[:upload]
ENV['BUILD_NUMBER'] = $options[:build_no]  # Also used by `dr` itself
ENV['BRANCH_NAME']  = $options[:branch]

# ---------------------------------------------------------------------------------------------------------------------
# Pipeline state
# ---------------------------------------------------------------------------------------------------------------------

$result = :SUCCESS
$stages = []  # [name, result]

class StageError < StandardError; end

def set_result(r)
    $log_mutex.synchronize { $result = r if RESULT_ORDER.index(r) > RESULT_ORDER.index($result) }
end

def error(msg)
    raise StageError, msg
end

def skipped?(name)
    $options[:skip].include?(name)
end

# Run a stage. Its block returns the stage result (or anything else for
# SUCCESS); an exception in the block makes it a FAILURE.
# warn: as warnError, a failure only makes the build UNSTABLE.
def stage(name, warn: false)
    if skipped?(name)
        log("Stage '#{name}' skipped (--skip)")
        $log_mutex.synchronize { $stages << [name, :SKIPPED] }
        return :SKIPPED
    end
    log("Stage '#{name}'")
    r = begin
            res = yield
            RESULT_ORDER.include?(res) ? res : :SUCCESS
        rescue => e
            log("#{warn ? 'WARNING' : 'ERROR'}: #{e.message}", name)
            warn ? :UNSTABLE : :FAILURE
        end
    set_result(r)
    $log_mutex.synchronize { $stages << [name, r] }
    log("Stage '#{name}' -> #{r}")
    r
end

# Jenkins parallel: all branches run to the end, the result is the worst one
def parallel(branches)
    results = branches.map { |n, b| Thread.new { b.call } }.map(&:value)
    results.max_by { |r| RESULT_ORDER.index(r) || -1 }
end

def abort_on_failure
    return unless $result == :FAILURE
    finish
end

# ---------------------------------------------------------------------------------------------------------------------
# Pods, sh, stash
# ---------------------------------------------------------------------------------------------------------------------

Pod = Struct.new(:name, :dir, :image)  # image nil -> mesa-build-env via `dr`

# `dr` looks for .docker.env from the current directory and up, and it reads
# .cmake/deps-docker.json next to it, so give a new build pod a copy of those.
def new_pod(name, image = nil)
    dir = File.join($work, "pod-#{name}")
    FileUtils.rm_rf(dir)
    FileUtils.mkdir_p(File.join(dir, ".cmake"))
    if image.nil?
        FileUtils.cp(File.join($base, ".docker.env"), dir)
        FileUtils.cp(File.join($base, ".cmake/deps-docker.json"), File.join(dir, ".cmake"))
    end
    Pod.new(name, dir, image)
end

SCRIPT_FILE = ".jenkins-unge.sh"

# The script is run from a file, as the entrypoint of the mesa-build-env image
# splits the arguments of the command. The file also sets the environment of
# the pipeline.
def write_script(pod, script)
    path = %w[support/scripts build-host/appl/test build-generic/appl/test].map { |d| "#{pod.dir}/#{d}" }.join(":")
    File.open(File.join(pod.dir, SCRIPT_FILE), "w", 0600) do |io|
        $env.each { |k, v| io.puts "export #{k}=#{Shellwords.escape(v)}" }
        io.puts "export PATH=#{path}:$PATH"
        io.puts script
    end
end

at_exit { Dir.glob(File.join($work, "{base,pod-*}", SCRIPT_FILE)).each { |f| FileUtils.rm_f(f) } }

def container_cmd(pod)
    return ["dr", "bash", "#{pod.dir}/#{SCRIPT_FILE}"] if pod.image.nil?

    ["docker", "run", "--rm", "--network", "host", "--tmpfs", "/tmp:exec", "-e", "HOME=#{pod.dir}",
     "-u", "#{Process.uid}:#{Process.gid}", "-v", "#{pod.dir}:#{pod.dir}", "-w", pod.dir,
     pod.image, "bash", "#{pod.dir}/#{SCRIPT_FILE}"]
end

# Run script in the pod's container. Output goes to the console (with the
# label) and to <log_dir>/<label>.log. Returns the exit code, or raises if
# status is false and the command failed.
def sh(pod, script, label, status: false)
    log("RUN: #{script.strip}", label)
    log_file = File.join($log_dir, "#{label.gsub(/[^\w.-]/, '_')}.log")
    rc = File.open(log_file, "a") do |f|
        # One pod runs one sh at a time (misc runs its stages in sequence)
        write_script(pod, script)
        Open3.popen2e(*container_cmd(pod), chdir: pod.dir) do |stdin, out, thr|
            stdin.close
            out.each_line do |l|
                f.write(l)
                f.flush
                log(l, label) unless $options[:quiet]
            end
            thr.value.exitstatus || 1
        end
    end
    error("script returned exit code #{rc}: #{script.strip}") if rc != 0 && !status
    rc
end

def git(dir, args, label)
    log("RUN: git #{args}", label)
    system("git #{args}", chdir: dir) or error("git #{args} failed")
end

# Ant style include patterns, as used by the Jenkins stash step
def stash_files(dir, includes)
    includes.split(",").map(&:strip).flat_map do |pat|
        pat = pat.sub(/\/\*\*$/, "/**/*")
        Dir.glob(pat, base: dir).select { |f| File.file?(File.join(dir, f)) }
    end.uniq
end

def stash(pod_dir, name, includes, label)
    files = stash_files(pod_dir, includes)
    error("stash '#{name}': no files match '#{includes}'") if files.empty?
    dst = File.join($stash_dir, name)
    FileUtils.rm_rf(dst)
    files.each do |f|
        FileUtils.mkdir_p(File.dirname(File.join(dst, f)))
        FileUtils.cp(File.join(pod_dir, f), File.join(dst, f))
    end
    log("Stashed #{files.size} file(s) as '#{name}'", label)
end

def unstash(pod_dir, name, label)
    src = File.join($stash_dir, name)
    error("No such saved stash '#{name}'") unless File.directory?(src)
    FileUtils.cp_r("#{src}/.", pod_dir)
    log("Unstashed '#{name}'", label)
end

# Clone of this repo with its own object store (hardlinked by a local clone).
# It can not use --shared: `dr` only mounts the pod directory, so an
# alternates file pointing into this repo is not valid inside the container.
# The snapshot commit is not on any ref, so it is fetched by its sha.
def clone(dir, label)
    alternates = File.join(dir, ".git/objects/info/alternates")
    FileUtils.rm_rf(dir) if File.exist?(alternates)  # Made by an older version of this script
    unless File.directory?(File.join(dir, ".git"))
        FileUtils.mkdir_p(File.dirname(dir))
        git($work, "clone -q --no-checkout '#{$top}' '#{dir}'", label)
    end
    upload_pack = "git -c uploadpack.allowAnySHA1InWant=true upload-pack"
    git(dir, "fetch -q --tags --force --upload-pack='#{upload_pack}' '#{$top}' #{$sha}", label)
end

# ---------------------------------------------------------------------------------------------------------------------
# Pipeline
# ---------------------------------------------------------------------------------------------------------------------

def finish
    log("=" * 60)
    $stages.each { |n, r| log("%-30s %s" % [n, r]) }
    log("Logs:     #{$log_dir}")
    log("Work dir: #{$work}")
    log("Pipeline #{{ SUCCESS: 'Success', UNSTABLE: 'Unstable', FAILURE: 'Failure' }[$result]}! " \
        "Branch: #{$options[:branch]}, Build Number: #{$options[:build_no]}")
    exit({ SUCCESS: 0, FAILURE: 1, UNSTABLE: 2 }[$result])
end

FileUtils.mkdir_p($work)
FileUtils.rm_rf($stash_dir)
FileUtils.rm_rf($log_dir)
FileUtils.mkdir_p($log_dir)

if $sha == $head
    log("Building HEAD #{$head[0, 10]}#{$options[:committed] ? '' : ' (no uncommitted changes)'}")
else
    log("Building HEAD #{$head[0, 10]} + uncommitted changes (snapshot #{$sha[0, 10]}):")
    log(capture("git diff --stat #{$head} #{$sha}", chdir: $top))
end
log("Branch #{$options[:branch]}, build number #{$options[:build_no]}, work dir #{$work}")

base_pod = Pod.new("base", $base, nil)

stage("Checkout") do
    clone($base, "checkout")
    git($base, "checkout -q --detach #{$sha}", "checkout")
    git($base, "clean -qffdx", "checkout")
    # Jenkins also does `git config --global --add safe.directory '*'`; not
    # needed here (same uid), and `dr` maps $HOME so it would change ~/.gitconfig
    sh(base_pod, ".cmake/source-prepare.rb ws && mkdir images", "checkout")
    stash($base, "src", "ws.tar", "checkout")
end
abort_on_failure

def build_arch(pod, arch, stash_name)
    unstash(pod.dir, "src", arch)
    sh(pod, "tar -xf ws.tar && rm ws.tar", arch)
    sh(pod, "./.cmake/create_cmake_project.rb --internal -vfnp #{arch} #{arch}", arch)
    stash(pod.dir, stash_name, "#{arch}.tar,build-#{arch}/cmake_target_db*.txt,bsp-spdx/**", arch)
end

lmstax_image = YAML.load_file(File.join($base, ".cmake/pod-misra-lmstax.yaml"))["spec"]["containers"]
                   .find { |c| c["name"] == "velocitysp-builder" }["image"]

branches = {
    "arm64 + coverity" => lambda do
        pod = new_pod("arm64")
        r = stage("arm64") { build_arch(pod, "arm64", "bin-arm64") }
        next r if r == :FAILURE
        $options[:skip] << "coverity" if r == :SKIPPED  # Runs in the arm64 pod
        stage("coverity") do
            # Running coverity only for arm64 compiler, as we are running coverity for MEPA lib
            rc = sh(pod, "./.cmake/mepa_coverity.rb -t arm64 static_analysis_reports", "coverity", status: true)
            res = case rc
                  when 0 then log("Coverity script completed successfully.", "coverity"); :SUCCESS
                  when 1 then log("Coverity script found issues. Marking build as UNSTABLE.", "coverity"); :UNSTABLE
                  else error("Coverity script failed with unexpected exit code: #{rc}")
                  end
            stash(pod.dir, "ana-report", "static_analysis_reports/**", "coverity")
            res
        end
    end,
    "arm"  => lambda { stage("arm")  { build_arch(new_pod("arm"), "arm", "bin-arm") } },
    "mips" => lambda { stage("mips") { build_arch(new_pod("mipsel"), "mipsel", "bin-mipsel") } },
    "lmstax-check" => lambda do
        stage("lmstax", warn: $options[:branch] == TEST_NIGHTLY_BRANCH_NAME) do
            pod = new_pod("lmstax", lmstax_image)
            unstash(pod.dir, "src", "lmstax")
            sh(pod, "tar -xf ws.tar", "lmstax")
            sh(pod, "./.cmake/misra-lan969x_lm", "lmstax")
        end
    end,
    "misc" => lambda do
        [["style",     "./.cmake/style -c -a"],
         ["copyright", "./.cmake/copyright.rb"],
         ["license",   "./.cmake/build-licenses.rb"],
         ["docs",      "./.cmake/build-docs.rb"]].map do |n, cmd|
            stage(n, warn: true) { sh(base_pod, cmd, n) }
        end.max_by { |r| RESULT_ORDER.index(r) || -1 }
    end,
}

log("Stage 'Build in parallel': #{branches.keys.join(', ')}")
parallel(branches)
abort_on_failure

stage("aggregate") do
    %w[bin-mipsel bin-arm64 bin-arm ana-report].each { |n| unstash($base, n, "aggregate") }
    sh(base_pod, ".cmake/aggr-artifacts.rb#{$options[:upload] ? '' : ' --no-upload'}", "aggregate")
    log("Images and SBOM: #{$base}/images", "aggregate")
end

finish
