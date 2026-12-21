#!/usr/bin/env python3
"""Metrics and struggle report for one run directory (transcript.jsonl + cclog/).

  scripts/metrics.py RUNDIR            -> JSON metrics on stdout
  scripts/metrics.py RUNDIR --report   -> human-readable: every failed compile with its errors,
                                          plus the agent's shell commands in order
"""
import json, pathlib, re, sys

def load(rundir):
    events = []
    f = rundir / "transcript.jsonl"
    if f.exists():
        for line in f.read_text().splitlines():
            try: events.append(json.loads(line))
            except json.JSONDecodeError: pass
    return events

def compiles(rundir):
    out = []
    for cmd in sorted((rundir / "cclog").glob("*.cmd")):
        base = cmd.with_suffix("")
        rc = pathlib.Path(str(base) + ".rc"); err = pathlib.Path(str(base) + ".err")
        rcv, ms = (rc.read_text().split() + ["0", "0"])[:2] if rc.exists() else ("-1", "0")
        lines = cmd.read_text().splitlines()
        out.append(dict(cwd=lines[0] if lines else "", args=lines[1] if len(lines) > 1 else "",
                        rc=int(rcv), ms=int(ms), err=err.read_text(errors="replace") if err.exists() else "",
                        src=pathlib.Path(str(base) + ".src")))
    return out

REFL = re.compile(r"std::meta|reflect|consteval|splice|\^\^|\[:|operator new|annotation|template for|"
                  r"expansion|define_static|define_aggregate|not a constant expression|constexpr string must be")

def reflection_related(c):
    """Heuristic: does this failed compile involve reflection (as opposed to an ordinary C++ slip)?
    True if an error message, or the source line an error points at, mentions reflection constructs."""
    for line in c["err"].splitlines():
        mm = re.match(r"([^:\s]+):(\d+):\d+: (?:fatal )?error: (.*)", line)
        if not mm: continue
        if REFL.search(mm.group(3)): return True
        sf = c["src"] / pathlib.Path(mm.group(1)).name
        if sf.exists():
            lines = sf.read_text(errors="replace").splitlines()
            ln = int(mm.group(2))
            if 0 < ln <= len(lines) and re.search(r"\^\^|\[:|template for|std::meta", lines[ln - 1]): return True
    return False

def metrics(rundir):
    ev = load(rundir)
    m = dict(input_tokens=None, output_tokens=None, cache_read_tokens=None, cache_creation_tokens=None,
             total_tokens=None, cost_usd=None, turns=None, duration_s=None, result=None)
    tools, skill_used = {}, False
    for e in ev:
        if e.get("type") == "assistant":
            for c in e.get("message", {}).get("content", []):
                if c.get("type") == "tool_use":
                    tools[c["name"]] = tools.get(c["name"], 0) + 1
                    inp = json.dumps(c.get("input", {}))
                    if c["name"] == "Skill" or "SKILL.md" in inp: skill_used = True
        elif e.get("type") == "result":
            u = e.get("usage", {})
            m.update(input_tokens=u.get("input_tokens"), output_tokens=u.get("output_tokens"),
                     cache_read_tokens=u.get("cache_read_input_tokens"),
                     cache_creation_tokens=u.get("cache_creation_input_tokens"),
                     cost_usd=round(e.get("total_cost_usd") or 0, 4), turns=e.get("num_turns"),
                     duration_s=round((e.get("duration_ms") or 0) / 1000), result=e.get("subtype"))
            m["total_tokens"] = sum(v or 0 for v in (m["input_tokens"], m["output_tokens"],
                                                      m["cache_read_tokens"], m["cache_creation_tokens"]))
    cs = compiles(rundir)
    m.update(tool_calls=tools, skill_used=skill_used, compiles=len(cs),
             failed_compiles=sum(1 for c in cs if c["rc"] != 0),
             refl_failed_compiles=sum(1 for c in cs if c["rc"] != 0 and reflection_related(c)),
             first_compile_ok=bool(cs) and cs[0]["rc"] == 0,
             compile_errors=sum(len(re.findall(r"\berror:", c["err"])) for c in cs),
             compile_s=round(sum(c["ms"] for c in cs) / 1000))
    return m

def report(rundir):
    ev = load(rundir)
    print("== shell commands and agent notes, in order")
    for e in ev:
        if e.get("type") != "assistant": continue
        for c in e.get("message", {}).get("content", []):
            if c.get("type") == "text" and c["text"].strip():
                print("  NOTE:", c["text"].strip().replace("\n", "\n        ")[:1500])
            elif c.get("type") == "tool_use":
                i = c.get("input", {})
                d = i.get("command") or i.get("file_path") or i.get("skill") or i.get("pattern") or ""
                print(f"  {c['name']}: {str(d)[:300]}")
    print("\n== failed compiles")
    for n, c in enumerate(compiles(rundir), 1):
        if c["rc"] == 0: continue
        errs = [l for l in c["err"].splitlines() if re.search(r"\b(error|note):", l)]
        print(f"\n--- compile #{n}: g++ {c['args']}  (rc={c['rc']}, sources kept in {c['src']})")
        for l in errs[:25]: print("   ", l[:400])
        if len(errs) > 25: print(f"    ... {len(errs) - 25} more error/note lines")
    print("\n== metrics"); print(json.dumps(metrics(rundir), indent=1))

if __name__ == "__main__":
    rd = pathlib.Path(sys.argv[1])
    report(rd) if "--report" in sys.argv else print(json.dumps(metrics(rd)))
