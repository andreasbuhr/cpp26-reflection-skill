# Task: a function signature toolkit

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
It inspects and calls functions that are given as C++26 reflections. Use C++26 reflection; no macros,
no per-function hand-written code. A hidden test uses its own functions, classes and namespaces.

Below, `F` (a constant template argument of type `std::meta::info`) reflects a function: a
namespace-scope function, a static or non-static member function, a constructor, or a specialization
of a function template such as `^^ns::convert<long, char>`.

**The parameters of `F`** are its declared parameters in order, with these rules that apply to every
item of this task: the object parameter of a member function is never a parameter — neither the
implicit one nor an explicit one (`void grow(this Sprite& self, double factor)` has the single
parameter `factor`); a C-style ellipsis (`...`) is not a parameter; a function parameter pack of a
template specialization contributes one parameter per element.

## Facts

| declaration | meaning |
|---|---|
| `template <std::meta::info F> constexpr std::size_t arity` | number of parameters |
| `template <std::meta::info F> constexpr std::size_t required_arity` | number of parameters without a default argument |
| `template <std::meta::info F> using param_tuple` | `std::tuple<P...>` of the decayed (`std::decay_t`) parameter types |
| `template <std::meta::info F> using return_type` | the return type (not used with constructors) |
| `template <std::meta::info F> constexpr auto param_names` | the parameter names: an object `v` for which `v.size()` and `std::string_view(v[i])` are constant expressions (e.g. a `std::array<std::string_view, N>`). A parameter has a name only if at least one declaration of the function names it and all declarations that name it agree; otherwise its entry is `""` |
| `template <std::meta::info F> constexpr bool is_variadic` | declared with a C-style ellipsis |
| `template <std::meta::info F> constexpr bool has_explicit_object` | member function with an explicit object parameter |
| `template <std::meta::info F> constexpr std::string_view signature` | see below (not used with constructors, operators or conversion functions) |
| `template <class Fn> consteval std::string_view signature_of(Fn& fn)` | the same string for the function that `fn` refers to; `Fn` is a function type, so one overload can be picked with `sol::signature_of<double(double)>(geo::area)` |

### The signature string

```
name(param, param, ...) const noexcept -> return-type
```

* `name`: the function's name; for a specialization of a function template, the template's name.
* each `param`: the spelled parameter type, then ` ` and the parameter name if it has one (as for
  `param_names`), then ` = ?` if it has a default argument. Parameters are separated by `, `.
  A C-style ellipsis adds a final `...` element (`f(int a, ...)`, `g(...)`).
* ` const` only for a const-qualified member function, ` noexcept` only for a function that is noexcept.
* Types are spelled recursively: `void`, `bool`, `char`, `int`, `long`, `double` as written here; a class or
  enumeration by its unqualified name; a const-qualified type as the spelling of the unqualified type
  followed by ` const`; a pointer as the spelling of the pointee followed by `*`; references as the
  spelling of the referenced type followed by `&` or `&&`. Other types do not occur.
  Parameter types are those of the function's type, i.e. after array-to-pointer adjustment and without
  top-level `const`.

```cpp
int clamp(int value, const int lo = 0, int hi = 100) noexcept;        // "clamp(int value, int lo = ?, int hi = ?) noexcept -> int"
void log(const char* fmt, ...);                                       // "log(char const* fmt, ...) -> void"
const Point& Shape::at(int, Point* const* table, Point&& tmp) const;  // "at(int, Point* const* table, Point&& tmp) const -> Point const&"
```

## Lookup

```cpp
consteval std::meta::info find_overload(std::meta::info scope, std::string_view name,
                                        std::initializer_list<std::meta::info> param_types);
consteval std::meta::info find_constructor(std::meta::info cls,
                                           std::initializer_list<std::meta::info> param_types);
```

`find_overload` returns the reflection of the function called `name` that is a direct member of the
namespace or class reflected by `scope` (any access; static or non-static) and whose parameter types
are exactly the types reflected by `param_types` — the same types, however they are spelled, so
`^^std::size_t` matches a parameter declared `unsigned long`, while `^^std::string` does not match
`const std::string&`. Function templates are not considered. `find_constructor` does the same for
the constructors of a class. Both return `std::meta::info{}` when there is no such function.

## Calling

```cpp
template <std::meta::info F, class Tuple>            constexpr decltype(auto) apply(Tuple&& args);
template <std::meta::info F, class Obj, class Tuple> constexpr decltype(auto) apply(Obj&& obj, Tuple&& args);
```

The first form calls the namespace-scope or static member function `F` with the elements of the
tuple-like `args` (`std::tuple`, `std::pair`, `std::array`), the second calls the non-static member
function `F` on `obj`. Elements are forwarded (a move-only element of an rvalue tuple is moved), the
result is returned unchanged (references stay references), and `args` may have fewer elements than `F`
has parameters when the remaining parameters have default arguments.

```cpp
template <std::meta::info S>
std::string dispatch(std::string_view name, std::span<const std::string_view> args);
template <std::meta::info S, class Obj>
std::string dispatch(Obj& obj, std::string_view name, std::span<const std::string_view> args);
```

A text command dispatcher. The candidates of the first form are the named functions that are direct
members of the namespace reflected by `S`, or, if `S` reflects a class, its public static member
functions. The candidates of the second form are the public non-static member functions of class `S`
(including ones with an explicit object parameter); they are called on `obj`. Everything else in the scope
(function templates, operators, literal operators, constructors, variables, types, nested namespaces and
their contents, private members) is ignored. Among the candidates called `name`, the one that can
be called with `args.size()` arguments (default arguments may fill the rest; the test guarantees
there is at most one) is called with each string converted to the decayed parameter type, and its
result is returned as text. If there is no such candidate, `std::out_of_range` is thrown.

| type | parameter from text | result to text |
|---|---|---|
| `bool` | `"true"` / `"false"` | `"true"` / `"false"` |
| other integer types (`int`, `long`, `unsigned`, ...; no character types) | decimal, e.g. `"-12"` | decimal |
| `double` | e.g. `"2.5"` | `std::format("{}", value)` |
| `std::string`, `std::string_view` | the text itself | the text itself |
| `void` | — | `""` |

All candidates have only these (decayed) parameter types and these return types.

## Inside a function

```cpp
consteval std::vector<std::meta::info> argument_variables(/* no argument needed */);
```

Called as `sol::argument_variables()` in the body of a function `g`, it returns one reflection per
parameter of `g`, in order, each representing that parameter as the variable usable inside `g`: code in
`g` can turn each element into an expression that reads (or assigns to) the corresponding argument,
and its identifier is the parameter name. The call site passes nothing — the function must find `g` on
its own. All parameters of `g` are named.

## Examples

```cpp
namespace geo { double area(double r); int area(int w, int h); int clamp(int value, int lo = 0, int hi = 100); }
// sol::arity<^^geo::clamp> == 3, sol::required_arity<^^geo::clamp> == 1
// sol::param_tuple<^^geo::clamp> is std::tuple<int, int, int>
// sol::find_overload(^^geo, "area", {^^int, ^^int}) reflects the second overload
// sol::apply<^^geo::clamp>(std::tuple{500}) == 100
// namespace calc { int add(int a, int b = 10); }   sol::dispatch<^^calc>("add", args) == "11" for args {"1"}
```
