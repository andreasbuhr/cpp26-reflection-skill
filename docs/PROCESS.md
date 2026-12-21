# The tuning loop, and how to repeat it for another model

The skill is tuned empirically: a line is in `SKILL.md` only because the target model was observed
to get that thing wrong, and it stays only if it measurably helps.

## One-time setup

```bash
scripts/build-image.sh            # GCC trunk snapshot in Docker (about 25 minutes)
scripts/check_reference.sh        # every task's reference solution must pass its hidden check
scripts/check_claims.sh           # every rule of the skill: one snippet that must compile, one that must fail
```

Requirements: Docker, Python 3, and the `claude` CLI logged in (`claude -p` is used headless).

## One run

```bash
scripts/run_task.py tasks/02-splicers --no-skill --label baseline     # model alone
scripts/run_task.py tasks/02-splicers --label v3                      # with skill/cpp26-reflection
scripts/run_task.py tasks/02-splicers --model claude-opus-5-5 --label v3 --repeat 3
```

What happens (see `scripts/run_task.py`):

- a fresh work directory outside the repository, containing only the task's `files/`, a `./dk`
  helper that runs commands in the compiler container, and (unless `--no-skill`) the skill as a
  project skill in `.claude/skills/`;
- `claude -p` with only `Bash,Read,Write,Edit,Glob,Grep,Skill`, no MCP servers, no user settings,
  no web access; the container has no network;
- inside the container `g++` is a logging wrapper (`scripts/container/g++`): every compiler
  invocation of the agent is recorded with its stderr, and the sources of failed compiles are kept;
- afterwards the hidden check `tasks/<task>/check/check.sh` decides pass/fail;
- one line of metrics is appended to `results/runs.jsonl`.

Run directories (transcript, compile log, work dir) live in `~/.cache/cpp26-reflection-skill/runs/`
(override with `CPP26_RUNS_DIR`); they are not committed.

## Reading a run

```bash
scripts/failures.py 10-layout -n 2      # last 2 runs of a task: each failed compile, its errors and the source line
scripts/metrics.py <rundir> --report    # the agent's commands in order + every failed compile with its errors
scripts/report.py                       # results/RESULTS.md: all runs as a table
scripts/compare.py baseline v3 --write   # results/COMPARISON.md: labels side by side, per task and summed
scripts/patterns.py baseline v3 --write  # results/PATTERNS.md: runs per known mistake (greps the compile logs)
scripts/coverage.py                     # tasks/COVERAGE.md: which <meta> names the tasks exercise
```

The numbers that matter, in this order:

1. **pass** — the hidden check.
2. **fail-c** — failed compiler invocations. Each one is a place where the model believed something
   false about the language, the library or the compiler.
3. **refl-fail** — the subset of failed compiles whose diagnostics are about reflection (a regex
   heuristic in `scripts/metrics.py`). The rest are ordinary slips in the model's own test code
   (wrong expectations, `assert` with commas), which no reflection skill should try to fix.
4. **cost / output tokens / turns** — the price of the trial and error.

Tasks with negative tests (14, 18) have intentional failed compiles; compare them by cost.

## The loop

For each task:

1. `--no-skill --label baseline`. If the model passes with no failed compile, the task teaches
   nothing: the skill gets no new line for it.
2. Read `failures.py <task>`. For each failed compile (and each hidden-check failure) write down
   the false belief behind it, e.g. "`^^T && x`: thought `^^` binds tighter than the declarator".
3. Add the shortest line to `SKILL.md` that corrects the belief: the wrong form, the right form,
   nothing else. Verify the claim with the compiler first and keep the probe as
   `skill/claims/NN_name.ok.cpp` / `.bad.cpp` (`scripts/check_claims.sh` runs them all). State a habit ("always write X"), not
   a hazard ("X can fail when..."): see the wording experiment in `docs/OBSERVATIONS.md`.
4. Re-run with the skill. Keep the line if failed compiles, cost or pass rate improve; otherwise
   reword or drop it. A single run is noisy: use `--repeat 3` before deciding close calls.
5. When all tasks are done, run everything once more with the final skill (regression pass),
   then `patterns.py`: a mistake that still shows up as often as without the skill means its line
   does not work (reword it) and a mistake that never shows up without the skill means its line
   is not needed for this model (delete it). Add a regex to `patterns.py` for every new line.

`docs/OBSERVATIONS.md` records, per task, what the model got wrong and which skill line answers it.

## Repeating for another model

```bash
export CPP26_MODEL=claude-opus-5-5     # or pass --model
for t in tasks/[0-9]*/; do scripts/run_task.py "$t" --no-skill --label baseline; done
scripts/report.py
```

Then start from the existing `SKILL.md` and run the loop: a weaker model will need additional lines
(expect the basics: `access_context` arguments, `define_static_array` before `template for`,
renamed functions), a stronger one will let you delete lines. Keep one skill directory per model
family if they diverge (`skill/cpp26-reflection` is the Fable 5.2 one).

For another compiler, change `docker/Dockerfile` (or `CPP26_IMAGE`) and `tasks/ENVIRONMENT.md`,
re-run `scripts/check_reference.sh`, and fix the reference solutions that no longer pass: those
differences are themselves candidates for the skill.

## Adding a task

See `tasks/AUTHORING.md`.
