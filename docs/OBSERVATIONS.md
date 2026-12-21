# Observations: Claude Fable 5.2 on C++26 reflection (GCC trunk 17-20261220)

## Headline

Without any skill, Fable 5.2 passes 18 of the 19 tasks (all baseline runs of tasks 01-17 and 19).
It already knows the final API: `access_context` arguments, `define_static_array` before
`template for`, `dealias(^^std::string)`, `reflect_function` for overloads, `members_of` +
`unchecked()` for private members and constructors, `-std=c++26 -freflection`. On those tasks the
skill cannot buy pass rate, only fewer failed compiles, turns and tokens. Everything the well-known
"pitfall lists" on the web say about those basics would be dead weight for this model.

The exception is the largest task, 18 (a CLI parser generated from annotated structs): 0/2 without
the skill, both times for the same two reasons, neither of which the model's own tests caught:

- generic member code written as `auto& x = obj.[:m:]`, which does not compile once a spec has a
  bit-field member;
- `identifier_of` / `has_identifier` used on a class template specialization (`Window<double>`),
  which has no identifier.

With the skill (one line for each) it passes 2/2. So the lines that matter most are not about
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

## Compared with the best public skill

`results/RESULTS.md`, label `competitor-arhwx`: the same 15 tasks with
[arhwx/cpp26-reflection-skill](https://github.com/arhwx/cpp26-reflection-skill) (about 16k tokens
with references). It passes everything too, at about the cost of using no skill at all: what it
saves in failed compiles it spends on context. See the README for the current numbers.
