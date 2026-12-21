# Task: template surgery

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
It is a toolkit for taking template specializations apart and putting new ones together, driven by
reflections (`std::meta::info`). Use C++26 reflection; no macros and no per-template hand-written
code: a hidden test uses its own templates, including templates that mix type parameters,
constant parameters (integers, enums, `double`, class types, references to objects and functions)
and template template parameters, where the classic `template <template <class...> class>`
pattern matching does not work.

"Looking through aliases" below means: if the reflection is a type alias (a plain alias, a member
typedef, or a specialization of an alias template), use the type it names instead.

Define exactly `template <class... Ts> struct typelist {};` in `namespace sol`.

**Queries** (all `consteval`, none may fail to compile for the inputs described)

| declaration | meaning |
|---|---|
| `bool is_specialization_of(std::meta::info type, std::meta::info tmpl)` | whether `type`, looking through aliases, is a specialization of the class template `tmpl`. `false` for anything that is not a specialization (`^^int`, a non-template class, ...). |
| `std::meta::info origin_template(std::meta::info r, bool through_aliases)` | the template that `r` is a specialization of; `r` may be a class, function, variable or alias template specialization. With `through_aliases == true` first look through aliases. With `false` take `r` as written: for `BoxOf<char>` (where `template <class T> using BoxOf = Box<T>;`) the result is `^^BoxOf` with `false` and `^^Box` with `true`; for `using IntBox = Box<int>;` it is the null reflection with `false` and `^^Box` with `true`. Returns the null reflection `std::meta::info{}` whenever there is no such template. |
| `std::size_t deep_arity(std::meta::info type)` | `0` if `type` (looking through aliases) is not a specialization; otherwise the number of its template arguments (defaulted ones count too) plus the `deep_arity` of every argument that is a type. `deep_arity(^^std::pair<std::vector<int>, std::array<char, 3>>)` is `2 + (2 + 1) + 2 == 7`. |
| `std::string arg_kinds(std::meta::info spec)` | one character per template argument of the specialization `spec` (looking through aliases): `'t'` a type, `'T'` a template, `'v'` a value (a constant of scalar type), `'o'` an object (the argument for a reference-to-object parameter, or a constant of class type), `'f'` a function (argument for a reference-to-function parameter). |
| `template <class T> T value_arg(std::meta::info spec, std::size_t i)` | the `i`-th (0-based) template argument of `spec` (looking through aliases) as a `T`. `T` is the exact type of a constant argument (`value_arg<std::size_t>(^^std::array<int, 5>, 1) == 5`; class types work too), an lvalue reference type for an argument that is an object, or a function pointer type for an argument that is a function. |
| `long long sum_integral_args(std::meta::info spec)` | the sum of all template arguments of `spec` that are values of an integral type (`bool`, `char`, `int`, `unsigned char`, `long`, `std::size_t`, ... whatever their type); every other argument (types, templates, enums, floating point, class types, references) is ignored. Not recursive. |
| `std::size_t min_explicit_args(std::meta::info spec)` | the smallest `k` such that naming the template of `spec` with only the first `k` arguments of `spec` (default template arguments supplying the rest) denotes the very same specialization. `1` for `std::vector<int>`, `2` for `std::array<int, 3>`, `0` for `X<>` and for `X<int>` if `template <class T = int> struct X;`. Looks through aliases. |
| `std::string_view template_kind(std::meta::info r)` | `"class template"`, `"function template"`, `"variable template"`, `"alias template"`, `"concept"`, or `"not a template"`. |
| `std::meta::info array_type(std::meta::info elem, std::size_t n)` | a reflection of the type `std::array<E, n>`, where `E` is the type reflected by `elem` (looking through aliases); `array_type(^^int, 3) == ^^std::array<int, 3>`. |

**Building specializations** (the reflections passed as template arguments may reflect types,
constants, objects, functions or templates, as the corresponding template parameter requires)

| declaration | meaning |
|---|---|
| `template <std::meta::info Spec, std::meta::info... Args> using rebind_t` | the type `TT<Args...>`, where `TT` is the class template that `Spec` (looking through aliases) is a specialization of. `rebind_t<^^std::array<int, 3>, ^^char, R>` is `std::array<char, 7>` if `R` reflects the constant `std::size_t{7}`. |
| `template <std::meta::info Tmpl, std::meta::info... Args> constexpr bool instantiable` | whether `Tmpl<Args...>` is a valid template-id: the arguments match the parameters of the class, alias or variable template `Tmpl` in number and kind (taking default arguments into account), its constraints are satisfied and, for an alias template, the substitution succeeds. Must be `false`, not a compile error, otherwise. |

**Type lists.** Below, a *list* `L` is a specialization of any class template whose arguments are
all types, e.g. `sol::typelist<int, char>`, `std::tuple<int, char>` or one of the test's own
templates; it may be empty. Unless stated otherwise the result is a specialization of the same
template as `L`. All results are real types (usable with `std::is_same_v`).

| declaration | meaning |
|---|---|
| `template <class L> using unique_t` | `L` without duplicates; the first occurrence of each type stays. |
| `template <class L> using sort_by_size_t` | the elements sorted by ascending `sizeof`; elements of equal size keep their relative order. |
| `template <class L, std::meta::info Pred> using filter_t` | the elements `T` for which the predicate holds, in order. `Pred` reflects either a variable template `template <class T> constexpr bool` or a concept with one type parameter. |
| `template <class L, std::meta::info Pred> using positions_t` | `std::index_sequence<I...>` of the 0-based positions (ascending) of the elements for which the predicate holds. |
| `template <std::meta::info Tmpl, class... Ls> using concat_into_t` | `TT<all elements of all lists Ls..., in order>` for the class template `TT` reflected by `Tmpl`; the lists may be specializations of different templates, and there may be none (`TT<>`). `concat_into_t<^^std::variant, std::tuple<int, char>>` is `std::variant<int, char>`. |
