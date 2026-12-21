#!/usr/bin/env python3
"""How many runs hit each known mistake? Greps the compile logs of all recorded runs.

  scripts/patterns.py baseline ours=final,final-v11 competitor-arhwx     table: mistake x column
  scripts/patterns.py baseline --show operator-new                       the source lines behind one pattern
  scripts/patterns.py ... --model claude-opus-5-5 --write                also write results/PATTERNS.md

A column is LABEL or NAME=LABEL[,LABEL...] as in compare.py. A run counts once per pattern, however
many compiles hit it. The patterns are compiler diagnostics (GCC wording); add one whenever a new
mistake earns a line in the skill, so that the line's effect stays measurable.
"""
import argparse, collections, glob, json, os, pathlib, re

REPO = pathlib.Path(__file__).resolve().parent.parent
RUNS = pathlib.Path(os.environ.get("CPP26_RUNS_DIR", pathlib.Path.home() / ".cache/cpp26-reflection-skill/runs"))

PATTERNS = {  # name: (regex on an error line, what the model did)
    "caret-and": (r"expected ',' before|cannot declare reference to|expected primary-expression before '&&'",
                  "`a == ^^T && b` and friends"),
    "bare-splice-arg": (r"unparenthesized splice", "bare `[:r:]` as template argument"),
    "reflect-constant": (r"reflect_constant failed", "non-structural value / pointer to literal in define_static_array, annotation"),
    "meta-define-static": (r"'define_static_\w+' is not a member of 'std::meta'", "`std::meta::define_static_*`"),
    "consteval-only": (r"consteval-only (value|expressions?|variable)", "consteval-only value in runtime code"),
    "operator-new": (r"result of 'operator new'", "`constexpr` variable holding a consteval vector/string"),
    "not-a-class": (r"not a complete class type", "member queries on a non-class type"),
    "bit-field": (r"cannot bind bit-field", "reference to a spliced bit-field member"),
    "ctor-type": (r"reflection does not have a type|does not represent a function or function type",
                  "`type_of`/`return_type_of` of a constructor"),
    "extract": (r"value cannot be extracted", "`extract<T>` with a converted type"),
    "no-identifier": (r"has_identifier false", "`identifier_of` on something without identifier"),
    "invented-name": (r"has_ellipsis_parameter|naming_class|explicit_object_(member_function|parameter)' was not|has_explicit_object",
                      "a metafunction name that does not exist"),
    "ranges-include": (r"'(std::)?(views|ranges)' (has not been declared|is not a member of 'std')|is not a member of 'std::(views|ranges)'",
                       "missing `#include <ranges>`"),
    "assert-comma": (r"macro 'assert' passed", "comma in `assert(...)` (not reflection)"),
}

ap = argparse.ArgumentParser()
ap.add_argument("columns", nargs="+")
ap.add_argument("--model", default="claude-fable-5-2")
ap.add_argument("--show", metavar="PATTERN")
ap.add_argument("--write", action="store_true")
a = ap.parse_args()
cols = []
for c in a.columns:
    name, _, labels = c.rpartition("=")
    cols.append((name or labels, set(labels.split(","))))

runs = [json.loads(l) for l in (REPO / "results/runs.jsonl").read_text().splitlines() if l.strip()]
hits = collections.defaultdict(collections.Counter)
total = collections.Counter()
missing = 0
for r in runs:
    if r["model"] != a.model: continue
    col = next((n for n, ls in cols if r.get("label") in ls), None)
    if not col: continue
    logdir = RUNS / r["task"] / r["run"] / "cclog"
    if not logdir.is_dir():
        missing += 1
        continue
    total[col] += 1
    seen = set()
    for err in sorted(glob.glob(str(logdir / "*.err"))):
        lines = open(err, errors="replace").read().splitlines()
        for i, line in enumerate(lines):
            if "error" not in line: continue
            for name, (rx, _) in PATTERNS.items():
                if not re.search(rx, line): continue
                if name not in seen:
                    seen.add(name); hits[name][col] += 1
                if a.show == name:
                    src = next((m.group(1).strip() for l in lines[i + 1:i + 4] if (m := re.match(r"\s*\d+ \| (.*)", l))), "")
                    print(f"{col:12} {r['task'][:2]} {r['run']}  {src[:170]}")
if a.show:
    raise SystemExit

names = [n for n, _ in cols]
out = [f"# Known mistakes per run ({a.model})", "",
       "Number of runs in which at least one compile failed with the diagnostic of a known mistake.", "",
       "| mistake | " + " | ".join(f"{n} ({total[n]} runs)" for n in names) + " |", "|---|" + "---|" * len(names)]
for name, (_, what) in PATTERNS.items():
    out.append(f"| {what} | " + " | ".join(str(hits[name][n]) for n in names) + " |")
text = "\n".join(out) + "\n"
print(text)
if missing:
    print(f"({missing} runs skipped: their logs are not in {RUNS})")
if a.write:
    (REPO / "results/PATTERNS.md").write_text(text)
