# Known mistakes per run (claude-fable-5-2)

Number of runs in which at least one compile failed with the diagnostic of a known mistake.

| mistake | no skill (42 runs) | this skill (19 runs) | previous revision (38 runs) | arhwx (20 runs) |
|---|---|---|---|---|
| `a == ^^T && b` and friends | 10 | 1 | 2 | 4 |
| bare `[:r:]` as template argument | 2 | 0 | 0 | 1 |
| non-structural value / pointer to literal in define_static_array, annotation | 4 | 0 | 0 | 2 |
| `std::meta::define_static_*` | 1 | 0 | 0 | 0 |
| consteval-only value in runtime code | 7 | 0 | 4 | 1 |
| `constexpr` variable holding a consteval vector/string | 4 | 0 | 3 | 0 |
| member queries on a non-class type | 2 | 2 | 3 | 1 |
| reference to a spliced bit-field member | 0 | 0 | 1 | 0 |
| `type_of`/`return_type_of` of a constructor | 2 | 0 | 0 | 0 |
| `extract<T>` with a converted type | 0 | 0 | 0 | 0 |
| `identifier_of` on something without identifier | 0 | 0 | 0 | 0 |
| a metafunction name that does not exist | 1 | 0 | 2 | 0 |
| missing `#include <ranges>` | 5 | 0 | 1 | 1 |
| comma in `assert(...)` (not reflection) | 6 | 2 | 2 | 2 |
