# Task: a drawer of small reflection reports

Write `solution.hpp` (self-contained, standard library only, no macros), everything in `namespace sol`.
It is a collection of small, independent `consteval` report functions over reflections
(`std::meta::info`). Implement them with the C++26 reflection library, generically — a hidden test
calls them with its own types, classes, functions and namespaces, mostly inside `static_assert`.

Common rules:

- Type aliases are transparent. Whenever a function *returns* a reflection of a type, it reflects the
  type itself, so that e.g. `result == ^^const int` holds.
- "null reflection" means `std::meta::info{}`.
- Where a parameter is described as "a type with a value category", the usual `std::declval`
  convention applies: `T&` stands for an lvalue, `T` or `T&&` for an rvalue.
- Unless stated otherwise the functions are only called with reflections for which the question makes
  sense (e.g. complete types where a type is expected) and need not handle anything else.
- A braced list such as `{^^int, ^^long}` or `{}` is passed for `std::vector` parameters.

## 1. Type reports

| declaration | meaning |
|---|---|
| `std::string category(std::meta::info type)` | the letters of the categories the type belongs to, in this order: `A` arithmetic, `F` fundamental, `S` scalar, `C` compound, `U` unsigned (as `std::is_unsigned`). E.g. `"AFS"` for `int`, `"AFSU"` for `unsigned`, `"SC"` for `int*`, `"C"` for a class, `"F"` for `void`. |
| `std::string triviality(std::meta::info type)` | exactly 7 characters, each either the letter or `-`: `D` trivially default-constructible, `C` trivially copy-constructible, `M` trivially move-constructible, `A` trivially copy-assignable, `V` trivially move-assignable, `X` trivially destructible, `I` implicit-lifetime type. E.g. `"DCMAVXI"` for `int`, `"-CMAVXI"` for `struct S { int v = 3; };`. |

## 2. Type transformations

```cpp
struct forms { std::meta::info c, v, cv, no_v, lref, rref; };
consteval forms forms_of(std::meta::info type);
```

For a type `T`: `c` = `T` with `const` added, `v` = with `volatile` added, `cv` = with both added,
`no_v` = `T` with a top-level `volatile` removed (`const` stays), `lref` / `rref` = `T` turned into an
lvalue / rvalue reference. All six follow the rules of the corresponding standard type
transformations — reference collapsing, references and functions cannot be cv-qualified, `void`
has no reference type (`lref` and `rref` of `void` are `void`), and so on.
Example: `forms_of(^^int&).rref == ^^int&`, `forms_of(^^const volatile long).no_v == ^^const long`.

| declaration | meaning |
|---|---|
| `std::meta::info flip_sign(std::meta::info r)` | If `r` reflects an integral type other than (cv) `bool`: the integer type of the same size with the opposite signedness (`unsigned long` → `long`, `short` → `unsigned short`, `char16_t` → `short`). If `r` reflects an enumeration type: the same, where the enumeration counts as signed or unsigned like its underlying type (`enum E : unsigned short` → `short`). cv-qualifiers of `r` are kept. In every other case (`bool`, floating-point, pointers, references, classes, anything that is not a type): the null reflection — never a compile error. |
| `std::meta::info common_ref(std::vector<std::meta::info> types)` | the common reference type of all the types (as `std::common_reference`): `{^^int&, ^^const int&}` → `^^const int&`. The null reflection if the list is empty or there is none — not a compile error. |
| `std::meta::info stored_type(std::meta::info type)` | the type `std::make_tuple` / `std::make_pair` store for an argument of that type: decayed, and a `std::reference_wrapper<X>` becomes `X&`. |

## 3. Operations on types

| declaration | meaning |
|---|---|
| `std::meta::info apply_type(std::meta::info f, std::meta::info tuple)` | the type of `std::apply(F, Tuple)` for a callable `f` and a tuple-like `tuple` (both types with a value category; `std::tuple`, `std::pair`, `std::array`). The null reflection if that call is not possible (also if `tuple` is not tuple-like). |
| `bool apply_nothrow(std::meta::info f, std::meta::info tuple)` | is that `std::apply` call possible and known not to throw? |
| `std::string invocation(std::meta::info f, std::meta::info ret, std::vector<std::meta::info> args)` | two characters about invoking (as `std::invoke`) a callable `f` with arguments `args` (types with value categories). First: `R` if the call is possible and its result is implicitly convertible to `ret` (anything is acceptable if `ret` is `void`), else `-`. Second: `N` if the call is possible and known not to throw — regardless of `ret` — else `-`. |
| `std::vector<std::string> conversion_matrix(std::vector<std::meta::info> types)` | a square matrix, one string per type: character `j` of string `i` tells whether `types[i]` is implicitly convertible to `types[j]`: `N` yes and the conversion is known not to throw, `c` yes but it may throw, `.` no. For `{^^int, ^^std::string}`: `{"N.", ".N"}`. |
| `char assign_kind(std::meta::info target, std::meta::info source)` | assigning a `source` to a `target` (types with value categories, as `std::is_assignable`): `'T'` possible and trivial, else `'N'` possible and non-throwing, else `'a'` possible, else `'-'`. `assign_kind(^^int&, ^^int) == 'T'`, `assign_kind(^^int, ^^int) == '-'`. |
| `char construct_kind(std::meta::info type, std::vector<std::meta::info> args)` | constructing a `type` from `args` (as `std::is_constructible`): `'T'` trivial, else `'N'` non-throwing, else `'c'` possible, else `'-'`. |
| `char swap_kind(std::meta::info a, std::meta::info b)` | swapping an `a` with a `b` (types with value categories, as `std::is_swappable_with`): `'N'` possible and non-throwing, else `'s'` possible, else `'-'`. |
| `std::string temporary_binding(std::meta::info ref, std::meta::info src)` | the dangling-reference check. Two characters: first `D` if *direct*-initializing a reference of type `ref` (`ref r(expr);`) from an expression of type `src` (a type with a value category) is well-formed and binds the reference to a temporary object, else `-`; second `C` likewise for *copy*-initialization (`ref r = expr;`), else `-`. `"--"` if `ref` is not a reference type. E.g. `(^^const std::string&, ^^const char*)` → `"DC"`, `(^^const int&, ^^int&)` → `"--"`. |
| `std::vector<std::meta::info> interconvertible_bases(std::meta::info cls)` | the types of those direct base classes `B` of the class `cls` (in declaration order, whatever their access) for which every `cls` object is pointer-interconvertible with its `B` subobject, i.e. the bases to which a pointer to a `cls` object may be `reinterpret_cast`. |

## 4. Entities

| declaration | meaning |
|---|---|
| `std::string home_of(std::meta::info r)` | two characters. First: `A` if `r` represents an annotation, `C` if it represents a member of a class, `N` if it represents a member of a namespace, `-` otherwise (function parameter, local entity, base class relationship, value, null reflection ...). Second: `L` if `r` represents an entity whose name has linkage (of any kind — internal, module or external), else `-`. E.g. `"NL"` for a namespace-scope variable, `"C-"` for a non-static data member, `"N-"` for a namespace-scope type alias. |
| `std::string access_summary(std::meta::info cls, std::meta::access_context ctx)` | for a class `cls`: `B` if at least one direct base class of `cls` is inaccessible in `ctx`, then `M` if at least one non-static data member of `cls` is inaccessible in `ctx`; then, if `ctx` carries a class through which members are to be named (a context obtained from `via`), `@` followed by the identifier of that class. E.g. `""`, `"M"`, `"BM"`, `"M@Derived"`, `"@Derived"`. |
| `std::vector<std::string_view> private_names(std::meta::info cls)` | the identifiers of all *private* members of the class `cls` that have an identifier (data members, static members, functions, member templates, nested types, aliases — not the enumerators of a nested enumeration), in declaration order. |
| `std::size_t assignment_count(std::meta::info cls)` | the number of assignment operators (`operator=`) the class has: user-declared ones with any parameter type as well as the implicitly declared copy/move assignment operators, deleted or not. Member templates and compound assignments (`operator+=` ...) do not count. `2` for `struct P { int a; };`. |
| `std::u8string op_tag(std::meta::info r)` | a category letter, `:`, and the symbol of the operator function `r` in UTF-8 — see below. |

`op_tag` returns an empty string unless `r` represents an operator function (operator *templates*,
conversion functions and literal operators are not operator functions). Otherwise e.g. `u8"c:<=>"`,
`u8"a:+="`, `u8"x:()"`, `u8"x:new"`, `u8"x:delete[]"`. The categories:

- `c` comparison: `==` `!=` `<` `>` `<=` `>=` `<=>`
- `a` assignment: `=` and the ten compound assignments (`+=` ... `>>=`)
- `s` step: `++` `--`
- `l` logical: `!` `&&` `||`
- `m` arithmetic and bitwise: `+` `-` `*` `/` `%` `^` `&` `|` `~` `<<` `>>`
- `x` everything else: `()` `[]` `->` `->*` `,` `new` `delete` `new[]` `delete[]` `co_await`

## 5. Where am I?

```cpp
consteval std::meta::info class_here(/* your choice */);
consteval std::meta::info namespace_here(/* your choice */);
```

Both are called **without arguments** (give them whatever defaulted parameters you need) and report on
the place of the *call*: `namespace_here()` returns the innermost namespace enclosing the call — the
global namespace `^^::` if there is no other — and `class_here()` the innermost class enclosing the
call. `class_here()` is only called from inside a class: in member function bodies (also when defined
outside the class), in static data member initializers, in member functions of class templates, nested
and local classes and unions.

```cpp
namespace app {
struct W { static consteval std::meta::info me() { return sol::class_here(); } };   // ^^app::W
consteval std::meta::info where() { return sol::namespace_here(); }                  // ^^app
}
```

## 6. Strings and layout

```cpp
struct shown { std::string_view text; std::u8string_view u8text; };
consteval shown show(std::meta::info r);
```

`show` returns the implementation's own human-readable description of *any* reflection — the text a
compiler would use for it in a diagnostic — in the ordinary and in the UTF-8 encoding. It must work for
everything: types without a name (`int`, `const T*&`, closure types, `std::vector<int>`), templates,
namespaces, values such as `std::meta::reflect_constant(42)`, functions, operators, parameters, base
class relationships, annotations. The exact text is up to the implementation; the test only checks
that it is not empty, that both encodings agree and that different entities get different texts.
Both views must stay valid at run time.

| declaration | meaning |
|---|---|
| `std::meta::info joined_names(std::meta::info cls)` | a reflection of a **static-storage array object** of type `const char[N + 1]` holding the identifiers of the non-static data members of `cls` (all of them, whatever their access; members without a name, such as an anonymous union, are skipped) joined by `,` and terminated by `'\0'` — e.g. `"x,y,z"` with type `const char[6]`, `""` with type `const char[1]`. It must be an object reflection (splicing it gives the array lvalue; its reflected type is the array type), and two calls producing the same text must return equal reflections of the same object. |
| `std::meta::member_offset end_of(std::meta::info member)` | for a non-static data member or bit-field: the position one past its last bit, i.e. its offset plus its size in bits, normalized so that `0 <= bits < 8`. For `struct B { char c; int i; unsigned a : 3; unsigned b : 7; };`: `c` → `{1, 0}`, `i` → `{8, 0}`, `a` → `{8, 3}`, `b` → `{9, 2}`. |
