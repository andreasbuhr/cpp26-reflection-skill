#!/usr/bin/env python3
"""Run one programming task with a headless Claude Code agent and record metrics.

  scripts/run_task.py tasks/01-foo [--model claude-fable-5-2] [--skill skill/cpp26-reflection | --no-skill]
                      [--label NAME] [--repeat N] [--effort LEVEL] [--timeout SEC] [--budget USD]

For every run it
  1. creates a fresh work dir OUTSIDE this repository (so the agent cannot see other
     tasks, reference solutions or older skill versions),
  2. installs the skill as a project skill (.claude/skills/<name>/SKILL.md) unless --no-skill,
  3. starts a compiler container and drops a `./dk` helper into the work dir,
  4. runs `claude -p` with web access, MCP servers and user settings disabled,
  5. runs the task's hidden check (tasks/<task>/check/check.sh) inside the container,
  6. writes metrics.json next to the transcript and appends one line to results/runs.jsonl.
"""
import argparse, datetime, hashlib, json, os, pathlib, shutil, subprocess, sys, uuid

REPO = pathlib.Path(__file__).resolve().parent.parent
RUNS = pathlib.Path(os.environ.get("CPP26_RUNS_DIR", pathlib.Path.home() / ".cache/cpp26-reflection-skill/runs"))
IMAGE = os.environ.get("CPP26_IMAGE", "cpp26-reflection-gcc:latest")
TOOLS = "Bash,Read,Write,Edit,Glob,Grep,Skill"

def sh(*cmd, **kw):
    return subprocess.run(cmd, text=True, capture_output=True, **kw)

def one_run(args, task, idx):
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    rid = f"{stamp}-{uuid.uuid4().hex[:6]}"
    rundir = RUNS / task.name / rid
    work, cclog = rundir / "work", rundir / "cclog"
    work.mkdir(parents=True); cclog.mkdir()
    # task files visible to the agent
    for f in (task / "files").glob("*") if (task / "files").is_dir() else []:
        shutil.copytree(f, work / f.name) if f.is_dir() else shutil.copy(f, work / f.name)
    skill_sha = None
    if args.skill:
        sk = pathlib.Path(args.skill).resolve()
        dst = work / ".claude/skills" / sk.name
        shutil.copytree(sk, dst)
        skill_sha = hashlib.sha256((sk / "SKILL.md").read_bytes()).hexdigest()[:12]
        skill_bytes = (sk / "SKILL.md").stat().st_size
    cname = f"cpp26run-{rid}"
    r = sh("docker", "run", "-d", "--rm", "--name", cname, "--network", "none",
           "-v", f"{work}:/work", "-v", f"{cclog}:/cclog",
           "-v", f"{REPO/'scripts/container'}:/harness:ro",
           "-e", "PATH=/harness:/opt/gcc-trunk/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin",
           IMAGE, "sleep", "infinity")
    if r.returncode: sys.exit("docker run failed: " + r.stderr)
    dk = work / "dk"
    dk.write_text(f'#!/bin/sh\n# run a command inside the compiler container (cwd = this directory)\nexec docker exec -w /work {cname} "$@"\n')
    dk.chmod(0o755)
    prompt = (task / "task.md").read_text() + "\n\n" + (REPO / "tasks/ENVIRONMENT.md").read_text()
    cmd = ["claude", "-p", prompt, "--model", args.model, "--output-format", "stream-json", "--verbose",
           "--setting-sources", "project", "--strict-mcp-config", "--tools", TOOLS,
           "--allowedTools", TOOLS, "--no-session-persistence", "--max-budget-usd", str(args.budget)]
    if args.effort: cmd += ["--effort", args.effort]
    timed_out = False
    try:
        with open(rundir / "transcript.jsonl", "w") as out, open(rundir / "stderr.txt", "w") as err:
            try:
                subprocess.run(cmd, cwd=work, stdout=out, stderr=err, timeout=args.timeout)
            except subprocess.TimeoutExpired:
                timed_out = True
        # hidden check
        passed, check_out = False, ""
        if (task / "check").is_dir():
            shutil.copytree(task / "check", work / "_check")
            c = sh("docker", "exec", "-e", "CCLOG_OFF=1", "-w", "/work", cname, "bash", "_check/check.sh", timeout=900)
            passed, check_out = c.returncode == 0, (c.stdout + c.stderr)[-6000:]
            (rundir / "check.txt").write_text(c.stdout + c.stderr)
    finally:
        sh("docker", "rm", "-f", cname)
    m = subprocess.run([sys.executable, str(REPO / "scripts/metrics.py"), str(rundir)], text=True, capture_output=True)
    metrics = json.loads(m.stdout) if m.returncode == 0 else {"metrics_error": m.stderr[-500:]}
    metrics.update(run=rid, task=task.name, model=args.model, effort=args.effort, label=args.label,
                   skill=(pathlib.Path(args.skill).name if args.skill else None), skill_sha=skill_sha,
                   skill_bytes=(skill_bytes if args.skill else 0), passed=passed, timed_out=timed_out)
    (rundir / "metrics.json").write_text(json.dumps(metrics, indent=1))
    with open(REPO / "results/runs.jsonl", "a") as f:
        f.write(json.dumps(metrics) + "\n")
    print(f"[{task.name} #{idx}] {'PASS' if passed else 'FAIL'} label={args.label} skill={skill_sha} "
          f"out_tok={metrics.get('output_tokens')} cost=${metrics.get('cost_usd')} turns={metrics.get('turns')} "
          f"compiles={metrics.get('compiles')} failed={metrics.get('failed_compiles')} "
          f"skill_used={metrics.get('skill_used')} dir={rundir}")
    return passed

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("task")
    ap.add_argument("--model", default=os.environ.get("CPP26_MODEL", "claude-fable-5-2"))
    ap.add_argument("--skill", default=str(REPO / "skill/cpp26-reflection"))
    ap.add_argument("--no-skill", action="store_true")
    ap.add_argument("--label", default="")
    ap.add_argument("--repeat", type=int, default=1)
    ap.add_argument("--effort", default=None)
    ap.add_argument("--timeout", type=int, default=2400)
    ap.add_argument("--budget", type=float, default=8.0)
    a = ap.parse_args()
    if a.no_skill: a.skill = None
    task = pathlib.Path(a.task).resolve()
    if not (task / "task.md").exists(): sys.exit(f"no task.md in {task}")
    ok = [one_run(a, task, i + 1) for i in range(a.repeat)]
    sys.exit(0 if all(ok) else 1)

if __name__ == "__main__":
    main()
