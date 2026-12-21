# Task: a splicing toolkit

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
Each entity takes one or more reflections (`std::meta::info`) as constant template arguments and
must be implemented with C++26 splice specifiers. A hidden test instantiates them with its own
types, functions, templates and namespaces.

**Types**

| declaration | meaning |
|---|---|
| `template <std::meta::info R> using type_t` | the type reflected by `R` |
| `template <std::meta::info R> constexpr auto make()` | returns a value-initialized object of the type reflected by `R` |
| `template <std::meta::info R> constexpr std::size_t size_of_type` | `sizeof` that type |
| `template <std::meta::info B> struct derive_from` | a struct publicly derived from the class reflected by `B`, with one extra member `int extra = 7;` |
| `template <std::meta::info T, std::meta::info N> using array_of` | `std::array` whose element type is reflected by `T` and whose size is the constant reflected by `N` (e.g. `N = std::meta::reflect_constant(4)`) |
| `template <std::meta::info T> using nested_value_type` | the member type `value_type` of the class reflected by `T` |
| `template <std::meta::info T> constexpr auto static_limit` | the value of the static data member `limit` of the class reflected by `T` |

**Expressions**

| declaration | meaning |
|---|---|
| `template <std::meta::info V> constexpr auto& variable()` | reference to the variable reflected by `V` |
| `template <std::meta::info E> constexpr auto constant` | the value of the enumerator, constexpr variable or constant value reflected by `E` |
| `template <std::meta::info F, class... A> constexpr decltype(auto) call(A&&... a)` | calls the function (or static member function) reflected by `F` with `a...` |

**Members**

| declaration | meaning |
|---|---|
| `template <std::meta::info M, class O> constexpr decltype(auto) get(O&& obj)` | the non-static data member reflected by `M` of `obj`, with the value category/constness of `obj` (`const int&` for a const lvalue, `int&&` for an rvalue) |
| `template <std::meta::info M> constexpr auto member_pointer` | the pointer-to-member for the non-static data member or member function reflected by `M` |
| `template <std::meta::info MF, class O, class... A> constexpr decltype(auto) invoke_member(O&& obj, A&&... a)` | calls the member function reflected by `MF` on `obj` |

**Templates**

| declaration | meaning |
|---|---|
| `template <std::meta::info TT, class... Args> using instantiate` | the specialization `TT<Args...>` of the class template reflected by `TT` |
| `template <std::meta::info FT, class T, class... A> constexpr decltype(auto) call_template(A&&... a)` | calls the specialization `<T>` of the function template reflected by `FT` with `a...` (explicit template argument, no deduction) |
| `template <std::meta::info VT, class T> constexpr auto variable_template_value` | the value of the specialization `<T>` of the variable template reflected by `VT` |
| `template <std::meta::info C, class T> constexpr bool satisfies` | whether `T` satisfies the (single type parameter) concept reflected by `C` |
| `template <std::meta::info MFT, class T, class O> constexpr decltype(auto) invoke_member_template(O&& obj)` | calls, on `obj`, the specialization `<T>` of the member function template reflected by `MFT` (no arguments) |

**Namespaces**

| declaration | meaning |
|---|---|
| `template <std::meta::info NS> constexpr int version_in` | the value of the variable `version` in the namespace (or namespace alias) reflected by `NS` |
| `template <std::meta::info NS> using config_in` | the type `Config` declared in that namespace |
| `template <std::meta::info NS> constexpr int sum_in()` | returns `a + b`, where `a` and `b` are variables in that namespace |

Example: `sol::get<^^Point::x>(p) = 3;`, `sol::call<^^add>(1, 2)`, `sol::instantiate<^^std::vector, int>`,
`sol::version_in<^^app::v1>`.
