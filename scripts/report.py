#!/usr/bin/env python3
"""Summarise results/runs.jsonl into results/RESULTS.md (one block per model, one row per task x label).

  scripts/report.py            write results/RESULTS.md and print it
"""
import collections, json, pathlib, statistics

REPO = pathlib.Path(__file__).resolve().parent.parent
runs = [json.loads(l) for l in (REPO / "results/runs.jsonl").read_text().splitlines() if l.strip()]
groups = collections.OrderedDict()
for r in runs:
    groups.setdefault((r["model"], r["task"], r.get("label") or ("skill" if r.get("skill") else "no-skill")), []).append(r)

def avg(rs, k):
    v = [r[k] for r in rs if r.get(k) is not None]
    return statistics.mean(v) if v else 0

out = ["# Results", "",
       "One row per task and label (a label is one state of the skill; `baseline` = no skill).",
       "Averages over the runs with that label. `fail-c` = compiler invocations by the agent that failed; `refl-fail` = those that involve reflection\n(heuristic in `scripts/metrics.py`; it also counts intentional negative tests, which inflates task 14).", ""]
for model in dict.fromkeys(k[0] for k in groups):
    out += [f"## {model}", "", "| task | label | runs | pass | cost $ | out tok | turns | compiles | fail-c | refl-fail | time s |",
            "|---|---|---|---|---|---|---|---|---|---|---|"]
    for (m, task, label), rs in sorted(groups.items(), key=lambda kv: (kv[0][1], runs.index(kv[1][0]))):
        if m != model: continue
        out.append(f"| {task} | {label} | {len(rs)} | {sum(1 for r in rs if r.get('passed'))}/{len(rs)} | "
                   f"{avg(rs,'cost_usd'):.2f} | {avg(rs,'output_tokens'):.0f} | "
                   f"{avg(rs,'turns'):.1f} | {avg(rs,'compiles'):.1f} | {avg(rs,'failed_compiles'):.1f} | "
                   f"{avg(rs,'refl_failed_compiles'):.1f} | {avg(rs,'duration_s'):.0f} |")
    out.append("")
(REPO / "results/RESULTS.md").write_text("\n".join(out))
print("\n".join(out))
