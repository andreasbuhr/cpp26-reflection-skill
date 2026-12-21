# What already exists (researched 2026-12-21)

Method: GitHub code/repo search (SKILL.md, AGENTS.md, CLAUDE.md, .mdc, .cursorrules,
copilot-instructions, llms.txt), the skills.sh search API, web search, and reading the hits.

## Dedicated C++26 reflection skills

| What | Size | Verdict |
|---|---|---|
| [arhwx/cpp26-reflection-skill](https://github.com/arhwx/cpp26-reflection-skill) | SKILL.md ~4.2k tokens + ~12k tokens of references | The one to beat. Accurate, every snippet compiled, 89-task eval. Written to lift weak models; by its own table Fable 5.2 already passes 83/89 without it (87/89 with). Compiler-neutral, no flags, no compiler bugs. Eval is one-shot without a compiler, so it does not measure trial and error or tokens. |
| [publieople/hermes-config-kit (archived)](https://github.com/publieople/hermes-config-kit/blob/main/skills/_archive/cpp26-reflection/SKILL.md) | 7.4 KB | Useful error-to-fix table, but wrong explanations (claims `vector<info>` cannot be returned from consteval functions). |
| [0xkite/glove prompt](https://github.com/0xkite/glove/blob/main/docs/prompts/cpp26-reflection-skill.md) | 2.6 KB | Repo-specific, correct, shallow. |
| [filipsajdak/llmgate reflect-dont-hand-write](https://github.com/filipsajdak/llmgate/blob/main/.claude/skills/reflect-dont-hand-write/SKILL.md) | 8.2 KB | Repo-specific; verified GCC 16.2 do/don't table. |

## General C++ skills with a reflection section

- [trailofbits/skills modern-cpp](https://github.com/trailofbits/skills/blob/main/plugins/modern-cpp/skills/modern-cpp/references/cpp26-features.md)
  (most installed): reflection code does not compile (`nonstatic_data_members_of(^^T)` without
  `access_context`, `template for` over the raw vector).
- parasxos/cpp26-adapter, spdrman/agent-skills, andersonniprus/cpp-advanced-skill: same class of errors.
- isaiahoh/skills, OutlineDriven: outdated (`^T`, `name_of`).
- mohitmishra786/low-level-dev-skills, rustcircle/c101: short and correct, shallow.

No Cursor rules, Copilot instructions or llms.txt teaching reflection were found.

## Cheat sheets

- [homer6/cpp-docs](https://github.com/homer6/cpp-docs) reflection pages (tested on GCC 16).
- [cppreference: reflection](https://en.cppreference.com/w/cpp/meta/reflection.html) — index of all of `<meta>`.

## Compiler status

- **Upstream clang trunk (24.0.0)**: only `^^` on some types, `std::meta::is_type`, a cc1 flag.
  No splicers, no `<meta>` in libc++ ([status](https://clang.llvm.org/cxx_status.html),
  [libc++ tracking issue](https://github.com/llvm/llvm-project/issues/148123)). Verified locally with the
  2026-12-19 nightly. Not usable.
- **GCC**: 16.1/16.2 released with `-std=c++26 -freflection`
  ([changes](https://gcc.gnu.org/gcc-16/changes.html)); trunk is 17. This repo uses trunk snapshot
  `17-20261220`, where `-std=c++26` alone already enables reflection.
- **Bloomberg clang-p2996 fork**: lags the final wording (no `std::meta::exception`, `.width` instead of
  `.bit_width`, `annotation_of_type`, deprecated one-argument `members_of` still compiles).

## How this skill differs

1. A fraction of the size: it lists only what the target model measurably gets wrong.
2. Measured with a compiler in the loop: failed compiles, tokens and cost per task, not one-shot pass rate.
3. Concrete compiler specifics for GCC.

Claims from the sources above are treated as hypotheses: they go into the skill only if a baseline run
shows the model actually tripping over them on this compiler.
