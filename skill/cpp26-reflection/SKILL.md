---
name: cpp26-reflection
description: C++26 static reflection (P2996 `^^`, splicers `[: :]`, `<meta>`, `template for`, annotations, `define_aggregate`). Pitfalls that are easy to get wrong. Read before writing or fixing reflection code.
---
# C++26 reflection: pitfalls

Build: `g++ -std=c++26 -freflection` (GCC 16+), `#include <meta>`.

- `^^T && x` parses `T&&` as a type: write `(^^T) && x`. Same for `^^T & x`, `^^T * x`.
- A concept cannot be spliced (`template [:C:]<T>` is an error): use `[:substitute(C, {^^T}):]`.
