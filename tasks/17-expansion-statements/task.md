# Task: expansion statements

Write `solution.hpp` (self-contained, standard library only, no macros), everything in `namespace sol`.
Every entity below is to be implemented with **C++26 expansion statements** (the compile-time
"loop" that is instantiated once per element), combined with C++26 reflection where members of a
class have to be found. No per-type hand-written code: a hidden test uses its own classes, tuples and
functions. It calls everything **both in constant expressions (`static_assert`) and at run time**,
so all functions must be `constexpr` (not `consteval`). The check also counts: `solution.hpp` must
contain at least 10 expansion statements.

Terms used below:

- *data members of `T`*: all non-static data members of the class `T` in declaration order,
  **including private ones**; `T` has no base classes. "Number" means a member/element whose type is an
  arithmetic type other than `bool` (cv-qualifiers ignored; `char` is a number, an enumeration is not).
- *sequence*: an object that can be taken apart into a fixed number of elements of possibly different
  types — a `std::tuple`, a `std::pair`, a `std::array`, a built-in array, or an aggregate class with
  only public data members (its elements are the members). Sequences may be empty (`std::tuple<>`,
  `struct E {};`, `std::array<int, 0>`).

## Members of a class

| declaration | meaning |
|---|---|
| `template <class T> constexpr std::string_view max_field(const T& obj)` | the name of the number among the data members of `obj` that has the greatest value (values compared after conversion to `long double`; the first one wins among equals). Empty if `T` has no such member. The view must stay valid at run time. |
| `template <class From, class To> constexpr std::size_t copy_matching(const From& from, To& to)` | for every data member `t` of `to` for which `From` has a data member `f` **with the same name** such that the assignment `to.t = from.f` is well-formed (as `std::is_assignable<TypeOfT&, const TypeOfF&>`): perform that assignment. All other members of `to` are left untouched (no counterpart, not assignable, `const`, arrays ...). Returns the number of members assigned. |
| `template <class U, class T> constexpr U* find_first(T& obj)` | a pointer to the first data member of `obj` whose declared type is exactly `U` (`int`, `const int` and `unsigned` are three different types), `nullptr` if there is none. Called as `sol::find_first<int>(obj)`. |
| `template <class T> constexpr auto numeric_values(const T& obj)` | a `std::array<double, K>` holding the values of the `K` numbers among the data members of `obj`, in declaration order, each converted to `double`. `K` is exactly the count of such members (`std::array<double, 0>` if there are none). |
| `template <class T> constexpr auto to_tuple(const T& obj)` | a `std::tuple<M1, ..., Mn>` whose element types are exactly the declared types of the data members of `T` (which are neither references nor cv-qualified here), holding copies of the members; `std::tuple<>` for a class without data members. The member types are copy-constructible but **not necessarily default-constructible**. |

## Sequences

| declaration | meaning |
|---|---|
| `template <class T> constexpr double run_product(const T& seq)` | `seq` is a sequence of numbers of mixed types. Multiply its elements in order (as `double`), starting from `1.0`, with two run-time rules: an element equal to `0` is skipped; at the first negative element the function stops and ignores it and everything after it. `run_product(std::tuple{2, 0, 1.5, -1, 100}) == 3.0`. |
| `template <class T> constexpr std::size_t reset(T& x)` | sets every element of the sequence `x` to a value-initialized object of that element's own type (`0`, `""`, `nullptr`, `E{}` ...) and returns how many elements were *not* already equal to that value. Element types are default-constructible, assignable and comparable with `==`. For a `std::tuple` with reference elements the referenced objects are reset. |
| `template <class T> constexpr double weighted_sum(const T& pairs)` | `pairs` is a sequence whose elements are themselves two-element sequences of numbers (a `std::pair`, a 2-tuple, a `std::array<X, 2>`, an `X[2]`, a struct with two public members — freely mixed): the sum over all elements of *first × second*, computed in `double`. `0.0` for an empty sequence. |
| `template <class A, class B> constexpr double dot(const A& a, const B& b)` | `a` and `b` are `std::tuple`s, `std::pair`s or `std::array`s (any mix) with the same number of elements, all numbers: the sum of the products of the elements at equal positions, computed in `double` (`std::get<I>` works on all three). `0.0` if they are empty. |
| `struct stats { long sum = 0; std::size_t count = 0; /* member function absorb */ };` | an aggregate with exactly these two data members and a member function template `template <class T> constexpr stats& absorb(const T& x)`: for every element of the sequence `x` whose type is an integral type other than `bool` (so `char` counts, `double` does not), add it to `sum` and increment `count`; elements of other types are ignored. Returns `*this`, so calls can be chained. |

## Argument lists

| declaration | meaning |
|---|---|
| `template <class... A> constexpr std::string join(std::string_view sep, const A&... args)` | the texts of all arguments, in order, separated by `sep`; empty without arguments. The text of a `bool` is `true` / `false`; of a `char` that character; of any other integral type its decimal representation (`std::to_string` is usable in constant expressions here); every other argument is convertible to `std::string_view` (string literals, `const char*`, `std::string`, `std::string_view`) and contributes that text. `join(", ", 1, 'c', true, "x") == "1, c, true, x"`. |
| `template <std::meta::info... Fs> constexpr int pipe(int x)` | every `Fs` reflects a function (or static member function) that can be called with an `int` and returns something convertible to `int`. Feeds `x` through all of them in order — `pipe<^^f, ^^g, ^^h>(x)` is `h(g(f(x)))` — and returns the result; `pipe<>(x)` is `x`. Each function is called exactly once. |
| `inline constexpr auto widest = /* a generic lambda */;` | `sol::widest` must be a **lambda** (its type a closure type) callable with any number of arguments of any types: `sol::widest(args...)` returns, as `std::size_t`, the largest `sizeof` among its arguments — `0` without arguments. |

Example:

```cpp
struct P { int x = 3; double y = 2.5; std::string s = "hi"; };
sol::max_field(P{})                              // "x"
sol::numeric_values(P{})                         // std::array<double, 2>{3.0, 2.5}
sol::to_tuple(P{})                               // std::tuple<int, double, std::string>{3, 2.5, "hi"}
std::tuple t{5, std::string("a"), 0.0};
sol::reset(t)                                    // 2, t is now {0, "", 0.0}
sol::weighted_sum(std::tuple{std::pair{1, 2.0}, std::array{2, 2}})   // 6.0
sol::stats{}.absorb(std::tuple{1, 2.5, 'a'}).absorb(std::array{2, 3}).count   // 4
```
