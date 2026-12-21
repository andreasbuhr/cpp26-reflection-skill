#!/usr/bin/env python3
"""Head-to-head of labels over the tasks all of them ran: per-task means, then the sum of the means.

  scripts/compare.py baseline final competitor-arhwx            print the table
  scripts/compare.py baseline ours=skill-v4,skill-v5 --write    several labels as one column; write results/COMPARISON.md
  scripts/compare.py ... --model claude-opus-5-5
"""
import argparse, collections, json, pathlib, statistics

REPO = pathlib.Path(__file__).resolve().parent.parent
ap = argparse.ArgumentParser()
ap.add_argument("columns", nargs="+", help="LABEL or NAME=LABEL[,LABEL...]")
ap.add_argument("--model", default="claude-fable-5-2")
ap.add_argument("--write", action="store_true")
a = ap.parse_args()

cols = []
for c in a.columns:
    name, _, labels = c.rpartition("=")
    cols.append((name or labels, set(labels.split(","))))
runs = [json.loads(l) for l in (REPO / "results/runs.jsonl").read_text().splitlines() if l.strip()]
runs = [r for r in runs if r["model"] == a.model]
cell = collections.defaultdict(list)
for r in runs:
    for name, labels in cols:
        if r.get("label") in labels:
            cell[r["task"], name].append(r)
tasks = sorted(t for t in {r["task"] for r in runs} if all(cell[t, n] for n, _ in cols))

def mean(rs, k):
    return statistics.mean(r.get(k) or 0 for r in rs)

METRICS = [("cost_usd", "cost $", "{:.2f}"), ("output_tokens", "out tok", "{:.0f}"),
           ("failed_compiles", "fail-c", "{:.1f}"), ("refl_failed_compiles", "refl-fail", "{:.1f}"),
           ("turns", "turns", "{:.1f}")]
names = [n for n, _ in cols]
out = [f"# Comparison ({a.model})", "",
       "Mean per task over the runs of each column, then the sum of those means. `pass` = hidden check;",
       "`fail-c` = failed compiler invocations; `refl-fail` = those with a reflection-related diagnostic.", ""]
head = "| task | " + " | ".join(f"{n} runs/pass" for n in names)
for _, title, _ in METRICS:
    head += " | " + " | ".join(f"{title} {n}" for n in names)
out += [head + " |", "|" + "---|" * (1 + len(names) * (1 + len(METRICS)))]
tot = collections.defaultdict(float)
npass = collections.Counter(); nruns = collections.Counter()
for t in tasks:
    row = f"| {t} | " + " | ".join(
        f"{sum(1 for r in cell[t, n] if r.get('passed'))}/{len(cell[t, n])}" for n in names)
    for n in names:
        npass[n] += sum(1 for r in cell[t, n] if r.get("passed")); nruns[n] += len(cell[t, n])
    for k, _, fmt in METRICS:
        for n in names:
            v = mean(cell[t, n], k); tot[k, n] += v
        row += " | " + " | ".join(fmt.format(mean(cell[t, n], k)) for n in names)
    out.append(row + " |")
row = f"| **sum ({len(tasks)} tasks)** | " + " | ".join(f"{npass[n]}/{nruns[n]}" for n in names)
for k, _, fmt in METRICS:
    row += " | " + " | ".join("**" + fmt.format(tot[k, n]) + "**" for n in names)
out.append(row + " |")
out += ["", "## Totals", "", "| | runs passed | " + " | ".join(t for _, t, _ in METRICS) + " |", "|---|---|" + "---|" * len(METRICS)]
for n in names:
    out.append(f"| {n} | {npass[n]}/{nruns[n]} | " + " | ".join(fmt.format(tot[k, n]) for k, _, fmt in METRICS) + " |")
text = "\n".join(out) + "\n"
print(text)
if a.write:
    (REPO / "results/COMPARISON.md").write_text(text)
