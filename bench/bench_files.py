#!/usr/bin/env python3
"""Scripal vs. regex search tools on a directory of files (end to end, as an AI agent calls them).

Runs every task of tasks.tsv with the Scripal command line tool, ripgrep (PCRE2 and, where the
regex allows it, its default engine; multi-threaded and with -j1) and GNU grep -P, and checks
that every tool reports the same number of matches as Scripal.

usage: bench_files.py DIR [--tasks tasks.tsv] [--runs 3] [--scripal ../scripal] [--only a,b] [--csv out.csv]
"""
import argparse
import csv
import os
import shutil
import statistics
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))


def load_tasks(path):
    tasks = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            p = line.split("\t")
            if p[1] == "nearest":
                tasks.append({"name": p[0], "kind": "nearest", "scripal": p[2], "similarity": p[3], "regex": "-"})
            else:
                tasks.append({"name": p[0], "kind": "match", "scripal": p[2], "regex": p[3]})
    return tasks


def count_lines(out, prefix=None):
    if prefix is None:
        return out.count(b"\n")
    return sum(1 for l in out.splitlines() if l.startswith(prefix))


def count_sum(out):
    return sum(int(l) for l in out.split() if l.strip())


def run(cmd, counter, runs):
    times, n = [], None
    for i in range(runs + 1):                     # first run warms the file cache, not counted
        t = time.perf_counter()
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        dt = (time.perf_counter() - t) * 1000
        if p.returncode not in (0, 1):            # 1 = no match for grep/rg
            return None, None, p.stderr.decode(errors="replace").strip()[:120]
        n = counter(p.stdout)
        if i:
            times.append(dt)
    return statistics.median(times), n, ""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir")
    ap.add_argument("--tasks", default=os.path.join(HERE, "tasks.tsv"))
    ap.add_argument("--runs", type=int, default=3)
    ap.add_argument("--scripal", default=os.path.join(os.path.dirname(HERE), "scripal"))
    ap.add_argument("--only", default="")
    ap.add_argument("--csv", default="")
    a = ap.parse_args()

    rg, grep = shutil.which("rg"), shutil.which("grep")
    files = [f for f in os.listdir(a.dir) if f.endswith(".txt")]
    mb = sum(os.path.getsize(os.path.join(a.dir, f)) for f in files) / (1024 * 1024)
    only = set(filter(None, a.only.split(",")))
    print(f"directory: {a.dir} ({len(files)} files, {mb:.1f} MB), {a.runs} runs per tool, median, wall clock incl. process start\n")
    print(f"{'task':20}{'tool':16}{'ms':>10}{'MB/s':>9}{'matches':>10}  vs. Scripal")
    print("-" * 80)

    out = open(a.csv, "w", newline="") if a.csv else None
    w = csv.writer(out) if out else None
    if w:
        w.writerow(["task", "tool", "ms", "mb_per_s", "matches", "check"])

    diffs = 0
    for t in load_tasks(a.tasks):
        if only and t["name"] not in only:
            continue
        if t["kind"] == "nearest":
            tools = [("scripal", [a.scripal, "-f", t["similarity"], "-p", a.dir, "-q", "txt", t["scripal"]],
                      lambda o: count_lines(o, b"File:"))]
        else:
            rx = t["regex"]
            tools = [("scripal", [a.scripal, "-p", a.dir, "-q", "txt", t["scripal"]], lambda o: count_lines(o, b"File:"))]
            if rg:
                tools += [("rg -P", [rg, "-P", "--count-matches", "--no-filename", "-g", "*.txt", rx, a.dir], count_sum),
                          ("rg -P -j1", [rg, "-P", "-j1", "--count-matches", "--no-filename", "-g", "*.txt", rx, a.dir], count_sum)]
                if "(?<" not in rx and "*+" not in rx and "?+" not in rx:
                    tools += [("rg", [rg, "--count-matches", "--no-filename", "-g", "*.txt", rx, a.dir], count_sum)]
            if grep:
                tools += [("grep -P", [grep, "-P", "-o", "-h", "-r", "--include=*.txt", rx, a.dir], count_lines)]

        ref = None
        for name, cmd, counter in tools:
            ms, n, err = run(cmd, counter, a.runs)
            if ms is None:
                print(f"{t['name']:20}{name:16}  error: {err}")
                continue
            if name == "scripal":
                ref, check = n, "-"
            else:
                check = "ok" if n == ref else f"DIFF ({n} vs {ref})"
                diffs += check != "ok"
            print(f"{t['name']:20}{name:16}{ms:10.1f}{mb / (ms / 1000):9.0f}{n:10}  {check}")
            if w:
                w.writerow([t["name"], name, f"{ms:.1f}", f"{mb / (ms / 1000):.1f}", n, check])
        print()
    if diffs:
        print(f"{diffs} tool results differ from Scripal")
    sys.exit(1 if diffs else 0)


if __name__ == "__main__":
    main()
