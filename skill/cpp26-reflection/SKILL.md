---
name: cpp26-reflection
description: C++26 static reflection (P2996 `^^`, splicers `[: :]`, `<meta>`, `template for`, annotations, `define_aggregate`). The few things you reliably get wrong. Read before writing or fixing reflection code.
---
# C++26 reflection: the mistakes you actually make

- Style rule, no exceptions: as an operand of `==`/`!=`, write a reflect-expression in parentheses: `x == (^^T)`. Unparenthesized, a following `&&`, `&`, `*`, `(`, `[` is parsed into the type, so `a == ^^int && b` does not compile.
- Splice as template argument: `typename [:T:]` for a type, `([:V:])` for a value, never bare `[:r:]`. Concepts and template template arguments cannot be spliced at all: use `[:substitute(tmpl, {args}):]`.
- Reflected constants must be structural and must not point into a string literal. This covers `define_static_array` elements (including members of an element struct), `reflect_constant` arguments and annotation values: `std::string_view`, `std::string` and `"lit"` fail with `'reflect_constant failed'`. Store `const char*` obtained from `std::define_static_string(s)`.
- `define_static_string`, `define_static_array`, `define_static_object` are in `std::`, not `std::meta::`.
- Runtime code cannot contain a consteval-only subexpression: `printf("%d", a == b)` on two `info`s or `f(members_of(..).size())` is an error. Bind first: `constexpr bool same = a == b;`.
- In `template for`, guard per-element queries with `if constexpr (is_function(m))`; under a plain `if` they are still evaluated and throw.
- `'not a complete class type'` from `bases_of`/`nonstatic_data_members_of` usually means a non-class type (`int`, an enum) reached them, e.g. in a recursion over member types.
- `type_of` and `return_type_of` throw for constructors and destructors; use `parameters_of`.
- `extract<T>` needs the exact type, no conversions: `extract<E>` for an enumerator (not `int`), `extract<int C::*>` for a non-static member. On a non-constexpr variable `extract`/`constant_of` is a hard error that `try`/`catch` cannot intercept.
- `has_ellipsis_parameter` is now `is_vararg_function`.
- Annotations on an enumerator go after its name: `red [[=x]]`.
