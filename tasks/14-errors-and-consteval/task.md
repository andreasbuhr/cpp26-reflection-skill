# Task: failures, diagnostics and the compile-time / run-time boundary

Write `solution.hpp` (self-contained, standard library only, no macros). Everything goes in
`namespace sol` and must be implemented with C++26 reflection, generically: a hidden test uses it
with its own classes, templates and functions, in `static_assert`s, in `consteval` blocks, at run
time, and in a few files that are required *not* to compile.

In this task a **failure** is the way the standard reflection library reports an error while a
constant expression is being evaluated (what happens when you ask for the name of `^^int`, the
enclosing scope of `^^::` or the template of a non-specialization). A failure carries a message
text and a reflection that says where it came from. Nothing below may make the program
ill-formed unless the text says so.

## 1. Failures as values

```cpp
template <class T> struct outcome {
    std::optional<T> value;      // engaged if and only if the call succeeded
    std::string_view message;    // text of the failure; empty on success
    std::meta::info  origin;     // the reflection the failure carries; null reflection on success
    unsigned line;               // line number of the source location the failure carries; 0 on success
    constexpr explicit operator bool() const;   // true on success
};
template <class F> consteval auto attempt(F f) -> outcome<std::invoke_result_t<F>>;

consteval std::optional<std::string_view> try_identifier(std::meta::info r);
template <class T> consteval std::optional<T> try_extract(std::meta::info r);
consteval std::optional<std::meta::info> try_substitute(std::meta::info templ, std::vector<std::meta::info> args);
template <std::meta::info R> constexpr bool has_type = /* ... */;
```

- `attempt(f)` calls `f()` (no arguments, non-`void` result, possibly a capturing lambda). If the
  call ends with a failure, the result holds its message and its origin instead of a value.
  For failures of the standard library the origin is the library function that failed, e.g.
  `sol::attempt([] { return std::meta::parent_of(^^::); }).origin == ^^std::meta::parent_of`;
  their message text is unspecified but not empty, their `line` is unspecified. `message` must
  still be readable at run time when stored in a `constexpr std::string_view` variable.
- `try_identifier(r)`: the identifier of what `r` represents, or `std::nullopt` if it has none
  (`^^int`, `Box<int>`, the global namespace, the null reflection, a value ...).
- `try_extract<T>(r)`: the value of the constant, constant variable, enumerator, function or
  class member that `r` represents, as a `T` (a function as a pointer to function, a non-static
  member as a pointer to member), or `std::nullopt` if `r` does not provide a value of exactly
  that type (wrong type, e.g. `long` for an `int` constant, or no value at all, e.g. a type or
  namespace).
- `try_substitute(templ, args)`: the specialization of the template `templ` for the template
  arguments `args` (reflections of types, constants ...), or `std::nullopt` if `templ` is not a
  template or the arguments do not fit (wrong number or kind, unsatisfied constraints).
  Works for class, function, variable and alias templates.
- `has_type<R>`: `true` if asking for the type of what `R` represents succeeds (variables,
  functions, data members, enumerators, values ...), `false` if it is a failure (types, aliases,
  namespaces, templates, concepts, the null reflection). It is an ordinary `bool` constant and is
  used in `static_assert` and in `requires`-clauses.

## 2. Reporting your own errors at compile time

```cpp
consteval void require(bool condition, std::string_view message /* , defaulted parameters if you need them */);
consteval void require_no_raw_pointers(std::meta::info cls);
template <std::meta::info C> constexpr std::string_view pointer_report = /* ... */;
template <class T> struct checked;   // publicly derived from T, adds nothing
```

- `require(true, m)` does nothing. `require(false, m)` produces a failure (in the sense above)
  whose message is exactly `m`, whose origin is `^^sol::require` (so `require` must be a single,
  non-template function) and whose source location is the place where `require` was **called**,
  not a place inside `solution.hpp`. So
  `sol::attempt([] { sol::require(false, "tank is empty"); return 0; })` has that message and
  origin and, as `line`, the line this very call is written on. When nothing handles the failure, e.g. in
  `consteval { sol::require(n % 2 == 0, "n must be even"); }` at namespace or class scope,
  the program does not compile and the compiler's diagnostics contain `n must be even`.
- `require_no_raw_pointers(cls)`: `cls` reflects a named class. It collects the non-static data
  members of that class itself (not of its bases), of **any** access, whose type is a pointer to
  object or pointer to function (`int*`, `const char*`, `int* const`, `void (*)(int)`, also when
  spelled through an alias); arrays, references, pointers to members and smart pointers do not
  count. If there are none it does nothing. Otherwise it fails exactly like `require` with the
  message `<class name>: raw pointer members: <names in declaration order, joined by ", ">`,
  e.g. `Node: raw pointer members: next, payload`.
- `pointer_report<C>`: that message for the class reflected by `C`, or an empty string if the
  class has no such member. It is a `constexpr std::string_view` that is also read at run time.
- `checked<T>` is a class publicly derived from `T` without additional members or constructors
  (`checked<T>{}` works whenever `T{}` does). Instantiating `checked<T>` for a class `T` with raw
  pointer members must be a compile error whose diagnostics contain the `pointer_report` message
  of `T`; for every other class it compiles.

## 3. Reflection data at run time

```cpp
template <class T> constexpr /* array-like of std::meta::info */ member_reflections = /* ... */;
template <class T> struct field {
    std::string_view name;
    std::size_t offset;                 // in bytes
    double (*read)(const T&);           // the member's value converted to double
};
template <class T> constexpr /* array-like of field<T> */ fields = /* ... */;
template <class T> constexpr int field_index(std::string_view name);
template <class P> consteval std::vector<std::string_view> names_where(std::meta::info cls, P pred);
```

"Array-like" means a `constexpr` object with `size()`, `operator[]` and `begin()`/`end()`.
All four consider the non-static data members of the class itself (not of its bases), of any
access, in declaration order.

- `member_reflections<T>`: their reflections, each element usable as a constant expression
  (the test compares them with `^^T::member` and uses them to access members of objects).
- `fields<T>`: one `field<T>` per member; only used with classes whose members all have
  arithmetic types and are not bit-fields. The table is used at run time:
  `for (const sol::field<T>& f : sol::fields<T>) sum += f.read(obj);`. `read` must work for
  private members too.
- `field_index<T>(name)`: position of the member called `name`, or `-1`. Callable in constant
  expressions **and** at run time with a string computed at run time.
- `names_where(cls, pred)`: the names of the members of the class reflected by `cls` for which
  `pred(member_reflection)` is true. `pred` is a lambda (maybe generic or capturing) or a
  `consteval` function taking a `std::meta::info`, e.g.
  `sol::names_where(^^T, [](std::meta::info m) { return std::meta::is_public(m); })`.

## 4. Defining a class at most once

```cpp
consteval bool define_once(std::meta::info target, std::meta::info source);
```

`target` and `source` reflect classes. If `target` is still incomplete, complete it as a class
with one public non-static data member per non-static data member (any access) of `source`, with
the same names and types in the same order, and return `true`. If `target` is already complete
(defined by an earlier call or written by hand), change nothing and return `false`. It is always
called from a `consteval` block in the namespace where `target` was declared:

```cpp
struct Mirror;
consteval { sol::require(sol::define_once(^^Mirror, ^^Original), "first call defines"); }
consteval { sol::require(!sol::define_once(^^Mirror, ^^Original), "second call is a no-op"); }
```
