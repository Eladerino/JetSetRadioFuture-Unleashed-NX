#!/usr/bin/env python3
"""check_log.py -- match a JSRF Switch log's build line against this repo.

Usage: check_log.py <log-file> [repo-dir]

Reads the [SWITCH] build line the title prints at startup
("[SWITCH] build <version> (<date>, commit <hash>)") and checks it
against the repo given (default: the repo this script lives in):
the commit hash must be the repo's HEAD (a -dirty suffix on the log's
hash is reported, not hidden), and the version must match
`git describe --tags --match 'v[0-9]*'` with its leading 'v' stripped.
Also counts the [SWITCH] alive heartbeat lines, so a log with none is
flagged as predating (or missing) the heartbeat.

Exit 0: build line matches HEAD. Exit 1: mismatch. Exit 2: no build
line in the log, the log cannot be read, or the repo is not a git
checkout.

Written fresh for JSRF (same shape as Shadow-nx's tools/check_log.py,
no code copied from it); JSRF is MIT, Shadow-nx is GPL-3.0.
"""
import os
import re
import subprocess
import sys

BUILD_RE = re.compile(r"^\[SWITCH\] build (\S+) \(([^,]+), commit ([0-9a-f]+(-dirty)?)\)\s*$")
ALIVE_RE = re.compile(r"^\[SWITCH\] alive\s*$")


def git(repo, *args):
    r = subprocess.run(["git"] + list(args), cwd=repo,
                       capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None


def main(argv):
    if len(argv) < 2 or len(argv) > 3:
        print("usage: check_log.py <log-file> [repo-dir]", file=sys.stderr)
        return 2
    log_path = argv[1]
    if len(argv) == 3:
        repo = argv[2]
    else:
        repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    try:
        lines = open(log_path, errors="replace").read().splitlines()
    except OSError as e:
        print("cannot read %s: %s" % (log_path, e), file=sys.stderr)
        return 2

    build = None
    alive = 0
    for line in lines:
        if build is None:
            m = BUILD_RE.match(line)
            if m:
                build = m
        if ALIVE_RE.match(line):
            alive += 1
    if build is None:
        print("no [SWITCH] build line in %s" % log_path)
        print("alive heartbeat lines: %d" % alive)
        return 2
    version, date, commit, dirty = build.groups()
    commit = commit[:-len("-dirty")] if dirty else commit

    head = git(repo, "rev-parse", "HEAD")
    if head is None:
        print("%s is not a git checkout" % repo, file=sys.stderr)
        return 2
    short = git(repo, "rev-parse", "--short=12", "HEAD") or head[:12]
    describe = git(repo, "describe", "--tags", "--match", "v[0-9]*")
    expected_version = describe[1:] if describe and describe.startswith("v") else describe

    commit_ok = head.startswith(commit) or commit.startswith(short)
    version_ok = expected_version is None or version == expected_version

    print("log build line: version %s (%s, commit %s%s)"
          % (version, date, commit, " -dirty" if dirty else ""))
    print("repo HEAD: %s (%s)" % (head, short))
    print("repo version: %s" % (expected_version or "(no tag describe)"))
    print("commit match: %s" % ("yes" if commit_ok else "NO -- log is not this HEAD"))
    print("version match: %s" % ("yes" if version_ok else "NO"))
    if dirty:
        print("note: the log's build came from a dirty tree")
    print("alive heartbeat lines: %d%s"
          % (alive, "" if alive else " -- none (predates the heartbeat, or logging off)"))
    return 0 if (commit_ok and version_ok) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
