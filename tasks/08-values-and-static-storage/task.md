# Task: values, objects and static storage

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
The header deals with reflections of values, objects and functions and with promoting data that
was computed at compile time (in a `std::string` or `std::vector`) to static storage, so that it
is usable at run time and as a template argument. Use C++26 reflection and the C++26 standard
library facilities built on it; no macros and no per-type hand-written code. A hidden test uses
its own classes, enumerations, variables, functions and templates.

Functions declared `consteval` below must be callable with arguments that are not themselves
template arguments (e.g. with a `std::string` built inside another `consteval` function).

**Static storage**

| declaration | meaning |
|---|---|
| `consteval const char* intern(std::string_view s)` | pointer to a null-terminated copy of `s` in static storage. It can initialize a `constexpr const char*` that is read at run time and can be used as a constant template argument. Equal contents give the same pointer: `intern("abc") == intern(std::string("ab") + "c")`. |
| `template <class T> constexpr std::string_view joined_names` | the names of all non-static data members of class `T` (private ones and named bit-fields included, declaration order) joined with `", "`, e.g. `"x, y"`; `""` for a class without any. `joined_names<T>.data()` is null-terminated. |
| `template <class E> constexpr std::span<const char* const> sorted_enumerator_names` | the enumerator names of the enumeration `E` as null-terminated strings, sorted ascending (plain byte-wise comparison). Empty span for an enumeration without enumerators. |
| `consteval std::span<const int> primes_below(int n)` | all primes `< n`, ascending, in static storage (empty span if there are none). The result can initialize a `constexpr std::span<const int>` variable that is read at run time. Equal contents share storage: `primes_below(12).data() == primes_below(13).data()`. |
| `template <class T> consteval const T* static_object(const T& v)` | pointer to a constant object in static storage that equals `v` (`T` is a structural type: a scalar or a class with only public members). For class types equal values give the same pointer, different values different pointers, and the pointer is usable as a constant template argument. |
| `template <class T> consteval std::meta::info array_object(const std::vector<T>& v)` | for non-empty `v`: a reflection of an array object of type `const T[v.size()]` in static storage holding the elements of `v`. Equal element type and contents give equal reflections. |
| `consteval bool points_to_literal(const char* p)` | whether `p` points into a string literal (`"abc"`, `"abc" + 1`, a `constexpr const char*` variable initialized from a literal) as opposed to any other character array, such as a `constexpr char[]` variable or the result of `intern`. |

**Constant template arguments**

| declaration | meaning |
|---|---|
| `consteval std::meta::info with_string(std::meta::info tmpl, std::string_view s)` | a reflection of the specialization `tmpl<intern(s)>`; `tmpl` reflects a class, variable or function template with a single `const char*` parameter. |
| `template <class T> consteval std::meta::info with_value(std::meta::info tmpl, const T& v)` | a reflection of the specialization of `tmpl` whose single template argument is the constant `v`; `T` may be an arithmetic type, an enumeration, a pointer, a pointer to member or a structural class type. `with_value(^^Const, 3) == ^^Const<3>` for `template <auto V> struct Const;`. |

**Values, objects, functions**

| declaration | meaning |
|---|---|
| `template <class T> consteval std::meta::info as_value(const T& v)` | a reflection of the *value* of `v` (same `T` as for `with_value`): `as_value(a) == as_value(b)` exactly when `a` and `b` have the same type and value, no matter which variables they are. For a scalar `T` the reflected value has type `T` (no `const`). |
| `template <class T> consteval std::meta::info as_object(T& obj)` | a reflection of the *object* `obj` (static storage duration, possibly a subobject such as an array element, possibly not constant): two reflections are equal exactly when they denote the same object, and the reflection designates `obj` itself, not a copy. It differs from the reflection of the variable (`as_object(x) != ^^x`). |
| `consteval std::meta::info value_reflection(std::meta::info r)` | the reflection of the value of what `r` reflects, such that `value_reflection(^^x) == as_value(x)`. `r` may reflect a constexpr variable (also a static data member or a variable template specialization), an enumerator, an object with a constant value, or a value (returned unchanged). |
| `template <class T> consteval T get(std::meta::info r)` | what `r` reflects, as a `T`. Non-reference `T`: the value of the constexpr variable, enumerator, object or value that `r` reflects (its type is exactly `T`), or, for `T` a pointer to function / pointer to member, the address of the function, non-static data member or member function that `r` reflects. Reference `T`: a reference to the object or constexpr variable that `r` reflects. |
| `consteval std::string_view category(std::meta::info r)` | what `r` represents: `"type"`, `"function"`, `"variable"`, `"object"` (an object, not a variable), `"value"`, `"enumerator"`, or `"other"` (namespaces, templates, non-static data members, ...). Report what the reflection really represents under the C++26 rules, whichever function produced it (a constant of class type, for instance, is represented by an object). |
| `template <class F> consteval std::meta::info function_reflection(F* fp)` | given a constant function pointer, the reflection of the function it points to: `function_reflection(&f) == ^^f`; it works for a particular overload selected with a cast, static member functions and function template specializations. |
| `template <class C> constexpr std::array<int (C::*)(int) const, N> member_table` | pointers to all public non-static member functions of `C` whose type is exactly `int(int) const`, in declaration order (`N` is their number, possibly 0). Overloads with other signatures, static, private and non-const member functions and member function templates are skipped. |

Example:

```cpp
struct P { int x, y; };
constexpr const char* s = sol::intern(sol::joined_names<P>);     // "x, y", usable at run time
template <const char* S> struct Tag {};
static_assert(sol::with_string(^^Tag, "x, y") == ^^Tag<s>);
constexpr int a = 3, b = 3;
static_assert(sol::as_value(a) == sol::as_value(b) && sol::as_object(a) != sol::as_object(b));
```
