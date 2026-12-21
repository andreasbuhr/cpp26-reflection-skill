# cpp26-reflection-skill

A very short [Claude skill](https://code.claude.com/docs/en/skills) for **C++26 static reflection**
(P2996 `^^`, splicers `[: :]`, `<meta>`, `template for`, annotations, `define_aggregate`,
`define_static_*`), tuned empirically for **Claude Fable 5.2**.

It contains only what that model was *observed* to get wrong on its own: 17 one-line rules,
about 530 words (roughly 1,000 tokens), each backed by failed compiles or failed hidden checks in
measured runs. Everything the model already knows (and that is nearly all of the API) is left out, so the skill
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

| | hidden checks passed | cost of all 19 tasks | output tokens | failed compiles | of those about reflection |
|---|---|---|---|---|---|
| no skill | 40/42 | $20.56 | 278k | 150.7 | 50.5 |
| **this skill** | **19/19** | **$17.74** | **231k** | **30.0** | **18.0** |
| this skill, previous revision | 38/38 | $18.90 | 247k | 54.5 | 26.0 |
| arhwx | 20/20 | $20.38 | 243k | 30.0 | 21.5 |

Cost, tokens and compiles are the sum over the 19 tasks of the mean per task.

- **no skill**: Fable 5.2 alone.
- **this skill**: the `SKILL.md` in this repository, every task once; **previous revision**: the
  same without its last four additions, every task twice.
- **arhwx**: [arhwx/cpp26-reflection-skill](https://github.com/arhwx/cpp26-reflection-skill),
  the most complete public skill we found (about 16k tokens with its reference files).

A note on the name: this repository was named before we were aware of the arhwx skill. The
identical name is a coincidence; the two projects are unrelated.

Per-task numbers: [results/COMPARISON.md](results/COMPARISON.md); every single run:
[results/RESULTS.md](results/RESULTS.md) and `results/runs.jsonl`.

What the numbers say (details in [docs/OBSERVATIONS.md](docs/OBSERVATIONS.md)):

- **Fable 5.2 hardly needs help with the API.** Alone it passes 18 of 19 tasks every time. It knows
  `access_context`, `define_static_array` before `template for`, `dealias`, `reflect_function`,
  the lot. A skill that explains those only costs context.
- **Where it fails, it fails silently.** On the largest task (a CLI parser generated from annotated
  structs) it failed 2 of 3 runs without the skill, because generic code bound a reference to a
  spliced bit-field member and asked a class template specialization for its identifier. Its own
  tests did not cover either case. With the skill: 5 of 5.
- **Elsewhere the skill saves trial and error:** 14% less cost and 17% fewer output tokens than
  no skill, and the mistakes it targets nearly disappear
  ([results/PATTERNS.md](results/PATTERNS.md)): `a == ^^T && b` in 10 of 42 runs without the
  skill, 1 of 19 with it; consteval-only values in runtime code 7 → 0; missing `<ranges>` 5 → 0.
- **Compared with the best public skill** it reaches the same pass rate and the same number of
  failed compiles at about a twentieth of the size, which is why it is 13% cheaper per task
  instead of no cheaper than using no skill at all.
- **Wording matters more than content.** "`^^T && x` parses as `T&&`" changed nothing; "Style
  rule, no exceptions: write a reflect-expression in parentheses as an operand of `==`" did.
  State a habit, not a hazard.

The numbers are small samples (1 to 3 runs per task and column) of a noisy process; single-task
differences mean little, the sums and the per-mistake counts are the signal.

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
- `skill/claims/` — for every rule one snippet that must compile and one that must fail
  (`scripts/check_claims.sh`), to re-verify the skill against a newer compiler.
- `tasks/NN-name/` — `task.md` (the prompt), `files/` (given to the agent), `check/` (hidden),
  `reference/` (a solution that passes the check).
- `scripts/` — compiler image, task runner, metrics and reports.
- `results/` — metrics of every run. `docs/` — process, observations, research.

MIT license.
