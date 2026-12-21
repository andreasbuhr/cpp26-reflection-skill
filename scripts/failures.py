#!/usr/bin/env python3
"""Compact view of what went wrong in the latest runs of a task.

  scripts/failures.py 07-template-surgery [-n 4] [--label baseline]

For every failed compile: the first error lines and the source line each one points at.
For a failed hidden check: the tail of check.txt.
"""
import argparse, json, os, pathlib, re

RUNS = pathlib.Path(os.environ.get("CPP26_RUNS_DIR", pathlib.Path.home() / ".cache/cpp26-reflection-skill/runs"))
ap = argparse.ArgumentParser()
ap.add_argument("task"); ap.add_argument("-n", type=int, default=4); ap.add_argument("--label")
ap.add_argument("--errors", type=int, default=4, help="max distinct errors shown per failed compile")
a = ap.parse_args()
dirs = sorted(d for d in (RUNS / pathlib.Path(a.task).name).iterdir() if (d / "metrics.json").exists())
if a.label: dirs = [d for d in dirs if json.loads((d / "metrics.json").read_text()).get("label") == a.label]
for d in dirs[-a.n:]:
    m = json.loads((d / "metrics.json").read_text())
    print(f"=== {d.name} label={m.get('label')} {'PASS' if m.get('passed') else 'FAIL'} cost=${m.get('cost_usd')} "
          f"out={m.get('output_tokens')} turns={m.get('turns')} compiles={m.get('compiles')} failed={m.get('failed_compiles')}")
    for err in sorted((d / "cclog").glob("*.err")):
        rc = pathlib.Path(str(err)[:-4] + ".rc")
        if not rc.exists() or rc.read_text().split()[0] == "0": continue
        src = pathlib.Path(str(err)[:-4] + ".src")
        cmd = pathlib.Path(str(err)[:-4] + ".cmd").read_text().splitlines()[-1]
        print(f"  -- g++ {cmd[:110]}")
        seen = 0
        for line in err.read_text(errors="replace").splitlines():
            mm = re.match(r"([^:\s]+):(\d+):(\d+): (?:fatal )?error: (.*)", line)
            if not mm: continue
            f, ln, col, msg = mm.group(1), int(mm.group(2)), int(mm.group(3)), mm.group(4)
            print(f"     {f}:{ln}: {msg[:230]}")
            sf = src / pathlib.Path(f).name
            if sf.exists():
                lines = sf.read_text(errors="replace").splitlines()
                if 0 < ln <= len(lines):
                    text = lines[ln - 1]
                    lo = max(0, col - 110)
                    print(f"        > {text[lo:lo + 230].strip()}")
            seen += 1
            if seen >= a.errors: break
    if not m.get("passed") and (d / "check.txt").exists():
        print("  -- hidden check failed:")
        for line in [l for l in (d / "check.txt").read_text(errors="replace").splitlines() if re.search(r"error|MISMATCH|FAIL|assert|got|want", l)][:12]:
            print("     " + line[:240])
