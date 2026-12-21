---
name: cpp26-reflection
description: C++26 static reflection (P2996 `^^`, splicers `[: :]`, `<meta>`, `template for`, annotations, `define_aggregate`). Pitfalls that are easy to get wrong. Read before writing or fixing reflection code.
---
# C++26 reflection: pitfalls

Build: `g++ -std=c++26 -freflection` (GCC 16+), `#include <meta>`.

- Style rule, no exceptions: as an operand of `==`/`!=`, write a reflect-expression in parentheses: `x == (^^T)`. Unparenthesized, a following `&&`, `&`, `*`, `(`, `[` is parsed into the type, so `a == ^^int && b` does not compile.
- A concept cannot be spliced (`template [:C:]<T>` is an error): use `[:substitute(C, {^^T}):]`.
- `type_of` throws for constructors and destructors; inspect `parameters_of` instead.
