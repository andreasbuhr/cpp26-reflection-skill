# cpp26-reflection-skill

A short Claude skill for **C++26 static reflection** (P2996 `^^`, splicers, `<meta>`,
and the companion papers), tuned empirically: it contains only what the target
model gets wrong on its own.

- `skill/cpp26-reflection/SKILL.md` — the skill (currently tuned for Claude Fable 5.2, GCC trunk).
- `tasks/` — programming tasks with hidden checks, used to measure the skill.
- `scripts/` — harness: build the compiler image, run a task with a headless agent, collect metrics.
- `results/` — metrics of every run; `docs/` — process and observations.

Work in progress; see `docs/PROCESS.md` for how to repeat the tuning loop for another model.
