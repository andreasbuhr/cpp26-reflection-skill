# Observations: Claude Fable 5.2 on C++26 reflection (GCC trunk 17-20261220)

## Headline

Without any skill, Fable 5.2 passes 18 of the 19 tasks (all baseline runs of tasks 01-17 and 19).
It already knows the final API: `access_context` arguments, `define_static_array` before
`template for`, `dealias(^^std::string)`, `reflect_function` for overloads, `members_of` +
`unchecked()` for private members and constructors, `-std=c++26 -freflection`. On those tasks the
skill cannot buy pass rate, only fewer failed compiles, turns and tokens. Everything the well-known
"pitfall lists" on the web say about those basics would be dead weight for this model.

The exception is the largest task, 18 (a CLI parser generated from annotated structs): 1/3 without
the skill, failing both times for the same two reasons, neither of which the model's own tests caught:

- generic member code written as `auto& x = obj.[:m:]`, which does not compile once a spec has a
  bit-field member;
- `identifier_of` / `has_identifier` used on a class template specialization (`Window<double>`),
  which has no identifier.

With the skill (one line for each) it passes 5/5. So the lines that matter most are not about
syntax the compiler rejects at once, but about cases the model does not think of testing.

## What it does get wrong (and the skill line that answers it)

Counts are sessions in which the mistake cost a failed compile: `R` = headless task runs without
the skill, `A` = Fable agents authoring the tasks' reference solutions (8 sessions + mine).

| mistake | seen | skill line |
|---|---|---|
| `a == ^^T && b` (type-id swallows `&&`) | R: 01 (3/3), 07, 12, 13, 14; A: 7/7 | parenthesize rule |
| concept spliced as `template [:C:]<T>` | R: 02 (3/3); A: 2 | splice/substitute rule |
| bare `[:r:]` as template argument | A: 3 | splice rule |
| `define_static_array` of `string_view` / struct containing one / pointer to literal / `identifier_of(m).data()` | R: 10, 11, 13; A: 5 | structural rule |
| `std::meta::define_static_string` (wrong namespace) | R: 03; A: 1 | namespace rule |
| consteval-only expression inside runtime code (`printf("%d", a == b)`) | R: 05, 10; A: 3 | bind-first rule |
| plain `if` instead of `if constexpr` in `template for` | R: 06; A: 2 | if-constexpr rule |
| member queries on a non-class type, misread 'not a complete class type' | R: 11 (2/2); A: 1 | diagnostic hint |
| `type_of`/`return_type_of` of a constructor | R: 01, 06; A: 1 | ctor rule |
| `extract` with a converted type | A: 5 | extract rule |
| `extract`/`constant_of` of a non-constant variable inside try/catch | R: 14 (3/3) | extract rule |
| `has_ellipsis_parameter` | R: 06 | rename rule |
| enumerator annotation before the name | R: 11 | annotation rule |
| missing `#include <ranges>` | R: 10, 11, 13; A: 2 | ranges rule |
| reference bound to a spliced bit-field member | R: 18 (2/2, hidden check failed) | bit-field rule |
| identifier of a template specialization / literal operator | R: 18 (2/2, hidden check failed), 06 (hidden check failed once) | `has_identifier` rule |
| `current_class()` in a lambda expected to be the enclosing class | R: 16 (3/4) | lambda rule |
| `access_context::naming_class()` | R: 16 (2/6) | rename rule |
| `is_explicit_object_member_function` / `has_explicit_object_parameter` (do not exist) | R: 05, 08, 16 | rename rule |
| `constexpr auto v = f();` with `f` returning a consteval `std::vector` ('result of operator new') | R: 10, 11, 13, 16 (4 of 42 baseline runs, 3 of 38 with skill v10) | constexpr-variable rule |
| runtime index into a table of structs that have an `info` member | R: 18 (3/4) | consteval-only rule |
| `return_type_of(f) == ^^void` with an alias return type (silently false) | A: 1 blind solve of task 19 failed its hidden check | dealias rule |

`docs/CANDIDATES.md` lists everything else that tripped an authoring agent but has not (yet)
shown up in a task run; those are deliberately not in the skill.

## Wording matters more than content: the `^^T &&` experiment

Task 01, three runs per wording, counting runs with a failed compile caused by `x == ^^T && y`:

| wording of the line | runs with the mistake |
|---|---|
| no skill | 3/3 |
| "`^^T && x` parses `T&&` as a type: write `(^^T) && x`" | 1/1 |
| "`^^` swallows a following `&&` ... Parenthesize whenever anything follows" | 2/2 |
| bold warning: "this is the mistake you make most ... check every `^^` that is not last" | 2/3 |
| "Always parenthesize a reflect-expression used as an operand: `x == (^^T)`, never `x == ^^T`" | 1/1 |
| "Style rule, no exceptions: as an operand of `==`/`!=`, write a reflect-expression in parentheses: `x == (^^T)`" | 0/6 |

The model reads the skill first every time, yet conditional advice ("when followed by `&&`...")
does not change what it types in a long `static_assert` chain. An unconditional style rule tied to
the exact place where the token is written does. Lesson for future lines: state a habit, not a
hazard.

## A diagnostic hint can be worth a line

`bases_of(^^double, ctx)` reports `'not a complete class type'`. With no hint, one run needed four
compiles to find that a `double` member had fallen into its "class" branch; with the hint
("usually means a non-class type reached them") the next two runs fixed it in one.

## Per-mistake counts

`scripts/patterns.py` greps the compile logs of every run for the diagnostics of the known
mistakes ([results/PATTERNS.md](../results/PATTERNS.md)). Runs with at least one such failure:

| mistake | no skill (42 runs) | skill v10 (38) | skill v11, shipped (19) | arhwx (20) |
|---|---|---|---|---|
| `a == ^^T && b` | 10 | 2 | 1 | 4 |
| non-structural `define_static_array` / annotation value | 4 | 0 | 0 | 2 |
| consteval-only value in runtime code | 7 | 4 | 0 | 1 |
| `constexpr` variable holding a consteval vector | 4 | 3 | 0 | 0 |
| member queries on a non-class type | 2 | 3 | 2 | 1 |
| missing `#include <ranges>` | 5 | 1 | 0 | 1 |

The two rows where v10 did not help are what v11 added lines for. "Member queries on a non-class
type" is not prevented by its line (the model forgets a `double` or pointer case in its own type
switch); the line only makes the fix take one compile instead of several.

What remains with the skill is almost entirely outside reflection: wrong expectations in the
model's own tests, `assert(a == &x<T, U>)` (a comma inside a macro argument, in 2 of 19 runs),
platform facts (`wchar_t` is unsigned on aarch64). A reflection skill should not grow lines for
those.

## Compared with the best public skill

Label `competitor-arhwx`: the same 19 tasks with
[arhwx/cpp26-reflection-skill](https://github.com/arhwx/cpp26-reflection-skill) (about 16k tokens
with references). It passes everything (20/20, including task 18 twice) and has as few failed
compiles as our skill, but at the cost of using no skill at all ($20.38 against $20.56 without and
$17.74 with ours): what it saves in trial and error it spends on context. See
[results/COMPARISON.md](../results/COMPARISON.md).

## Limits of these numbers

- 1 to 3 runs per task and label; a single run of the same task varies by a factor of two in cost.
  Sums over the tasks and the per-mistake counts are meaningful, single cells are not.
- The final regression ran twice per task on skill v10 and once per task on v11 (v10 plus four
  additions). Labels `skill-v0` .. `skill-v9` in `results/RESULTS.md` are earlier states of the text.
- Tasks 14 and 18 contain negative tests, so their failed-compile counts are mostly intentional.
- One compiler (GCC trunk 17 snapshot 20261220), one platform (aarch64 Linux in Docker).
- The tasks were written by the same model family that solves them, with reference solutions
  checked by the compiler; a task can still be unfair in ways neither noticed.
