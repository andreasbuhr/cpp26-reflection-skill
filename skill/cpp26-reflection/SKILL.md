---
name: cpp26-reflection
description: C++26 static reflection (P2996 `^^`, splicers `[: :]`, `<meta>`, `template for`, annotations, `define_aggregate`). The few things you reliably get wrong. Read before writing or fixing reflection code.
---
# C++26 reflection: the mistakes you actually make

- Style rule, no exceptions: as an operand of `==`/`!=`, write a reflect-expression in parentheses: `x == (^^T)`. Unparenthesized, a following `&&`, `&`, `*`, `(`, `[` is parsed into the type, so `a == ^^int && b` does not compile.
- Splice as template argument: `typename [:T:]` for a type, `([:V:])` for a value, never bare `[:r:]`. Concepts and template template arguments cannot be spliced at all: use `[:substitute(tmpl, {args}):]`.
- `std::define_static_array` elements, `reflect_constant` arguments and annotation values must be structural and must not point into a string literal or `identifier_of` storage: `std::string_view`, `std::string` (also as a member of the element type), `"lit"` and `identifier_of(m).data()` all fail with `'reflect_constant failed'`. Use `const char*` from `std::define_static_string(s)`. To bring a consteval `std::vector<X>` with such an `X` to runtime, never `define_static_array` it; copy it: `constexpr auto a = [] { std::array<X, f().size()> a; std::ranges::copy(f(), a.begin()); return a; }();`
- `define_static_string`, `define_static_array`, `define_static_object` are in `std::`, not `std::meta::`.
- Runtime code cannot contain a consteval-only subexpression: `printf("%d", a == b)` on two `info`s or `f(members_of(..).size())` is an error. Bind first: `constexpr bool same = a == b;`. A struct with an `info` member is consteval-only as a whole: a table of them cannot be indexed at runtime (compile or link error), so keep `info` out of tables that runtime code reads.
- Never write `constexpr auto v = f();` for an `f` returning `std::vector` or `std::string` (`members_of`, your own consteval helpers): `'refers to a result of operator new'`. Write `constexpr auto v = std::define_static_array(f());`, or call `f()` inside the `static_assert`.
- In `template for`, guard per-element queries with `if constexpr (is_function(m))`; under a plain `if` they are still evaluated and throw.
- `'not a complete class type'` from `bases_of`/`nonstatic_data_members_of` usually means a non-class type (`int`, an enum) reached them, e.g. in a recursion over member types.
- A reflected member may be a bit-field: never bind `obj.[:m:]` to a non-const reference (`auto& x = obj.[:m:]`, a `T&` parameter). Under `if constexpr (is_bit_field(m))` copy it, work on the copy, then `obj.[:m:] = copy;`.
- `type_of` and `return_type_of` throw for constructors and destructors; use `parameters_of`.
- `return_type_of(f)` keeps a type alias (`using Nothing = void;`), unlike `type_of`: compare `dealias(return_type_of(f)) == (^^void)`.
- `extract<T>` needs the exact type, no conversions: `extract<E>` for an enumerator (not `int`), `extract<int C::*>` for a non-static member. On a non-constexpr variable `extract`/`constant_of` is a hard error that `try`/`catch` cannot intercept.
- `has_identifier` is false for template specializations, cv-qualified types, constructors, operators and conversion functions (go through `template_of` / `remove_cv` first), but true for a literal operator (its suffix): exclude those with `is_literal_operator`.
- Renamed: `is_vararg_function` (was `has_ellipsis_parameter`); `access_context::designating_class()` (there is no `naming_class`). There is no `is_explicit_object_member_function`: test `is_explicit_object_parameter` on the first of `parameters_of(f)`.
- `std::meta::current_class()` inside a lambda is the closure type, not the class around it.
- Annotations on an enumerator go after its name: `red [[=x]]`.
- `std::views::transform` etc. need `#include <ranges>`; you tend to forget it.
