# cpp26-reflection-skill

A very short [Claude skill](https://code.claude.com/docs/en/skills) for **C++26 static reflection**
(P2996 `^^`, splicers `[: :]`, `<meta>`, `template for`, annotations, `define_aggregate`,
`define_static_*`), tuned empirically for **Claude Fable 5.2**.

It contains only what that model was *observed* to get wrong on its own: @@WORDS@@ words,
@@LINES@@ lines, each one backed by failed compiles or failed hidden checks in measured runs.
Everything the model already knows (and that is nearly all of the API) is left out, so the skill
costs almost nothing next to your other skills.

## Install

```bash
cp -r skill/cpp26-reflection ~/.claude/skills/
```

or copy it to `.claude/skills/` of a project. The skill is the single file
[skill/cpp26-reflection/SKILL.md](skill/cpp26-reflection/SKILL.md).

Tested against GCC trunk (17.0.0, snapshot 20261220) with `-std=c++26 -freflection`. Upstream
clang trunk cannot be used yet: it parses `^^type` behind `-Xclang -freflection` but has no
splicers and no `<meta>`.

## Does it help?

19 programming tasks (see [tasks/](tasks)), each solved by a headless `claude -p` session that
can only edit files and call the compiler in a container; a hidden check decides pass or fail.
Together the reference solutions and checks use all 260 names of GCC's `<meta>`
([tasks/COVERAGE.md](tasks/COVERAGE.md)).

@@TABLE@@

- **no skill**: Fable 5.2 alone.
- **this skill**: the final `SKILL.md`, every task twice.
- **arhwx**: [arhwx/cpp26-reflection-skill](https://github.com/arhwx/cpp26-reflection-skill),
  the most complete public skill we found (about 16k tokens with its reference files; our
  repository happens to have the same name).

Per-task numbers: [results/COMPARISON.md](results/COMPARISON.md); every single run:
[results/RESULTS.md](results/RESULTS.md) and `results/runs.jsonl`.

What the numbers say (details in [docs/OBSERVATIONS.md](docs/OBSERVATIONS.md)):

@@FINDINGS@@

## Repeating this for another model

The whole loop is scripted so that it can be re-run for a cheaper or newer model:

```bash
scripts/build-image.sh                                   # GCC trunk in Docker
scripts/run_task.py tasks/02-splicers --no-skill --label baseline --model claude-opus-5-5
scripts/failures.py 02-splicers                          # where did it stumble?
scripts/run_task.py tasks/02-splicers --label v1 --model claude-opus-5-5
scripts/compare.py baseline v1 --model claude-opus-5-5
```

[docs/PROCESS.md](docs/PROCESS.md) describes the loop, [tasks/AUTHORING.md](tasks/AUTHORING.md)
how tasks are built, [docs/CANDIDATES.md](docs/CANDIDATES.md) lists every pitfall that came up but
did not (yet) earn a line for Fable 5.2 — the first place to look when a weaker model needs more —
and [docs/RESEARCH.md](docs/RESEARCH.md) the other skills and references that exist.

## Layout

- `skill/cpp26-reflection/SKILL.md` — the skill.
- `tasks/NN-name/` — `task.md` (the prompt), `files/` (given to the agent), `check/` (hidden),
  `reference/` (a solution that passes the check).
- `scripts/` — compiler image, task runner, metrics and reports.
- `results/` — metrics of every run. `docs/` — process, observations, research.

MIT license.
