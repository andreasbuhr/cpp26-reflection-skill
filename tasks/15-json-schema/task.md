# Task: JSON writer and compile-time schema

Write `solution.hpp` (self-contained, standard library only), everything in `namespace sol`, using
C++26 reflection: no macros and no per-type hand-written code for user-defined classes or enums.
A hidden test uses its own classes and enums.

```cpp
namespace sol {
template <class T> constexpr std::string_view schema;   // usable in static_assert
template <class T> std::string to_json(const T& value); // run time
}
```

Supported types `T` (cv-qualifiers are ignored), their schema text, and their JSON text:

| type | `schema<T>` | `to_json` |
|---|---|---|
| `bool` | `bool` | `true` / `false` |
| `char` | `char` | one-character string, e.g. `"A"` |
| other integer types | `i8` `i16` `i32` `i64` (signed) / `u8` `u16` `u32` `u64` (unsigned), by size | decimal number |
| `float`, `double` | `f32`, `f64` | `std::format("{}", x)` |
| `std::string`, `std::string_view`, `const char*` | `string` | quoted string; `"` and `\` are escaped with a backslash, nothing else is |
| enumeration | `enum(a\|b\|c)`: the enumerator names in declaration order | the enumerator name as a quoted string; the decimal underlying value if no enumerator has that value |
| `std::vector<X>` | `array<X>` | `[x,x,...]` |
| `std::array<X, N>` | `array<X,N>` | `[x,x,...]` |
| `std::optional<X>` | `optional<X>` | the value, or `null` |
| `std::map<std::string, X>` | `map<X>` | `{"key":x,...}` in map order |
| `std::pair<A, B>` | `pair<A,B>` | `[a,b]` |
| any other class | `{"field":F,...}` | `{"field":f,...}` |

`X`, `A`, `B`, `F` stand for the schema text of the nested type (not quoted), `N` is decimal.

For a class, the fields are all non-static data members **regardless of access**, in declaration
order, preceded by the fields of its direct base classes (recursively, flattened into the same
object, bases in declaration order). Static data members are ignored. An empty class gives `{}`.
There is no whitespace anywhere in the output.

Examples:

```cpp
enum class Color { red, green };
struct P { int x; std::vector<Color> cs; };
static_assert(sol::schema<P> == R"({"x":i32,"cs":array<enum(red|green)>})");
sol::to_json(P{1, {Color::green}})   // {"x":1,"cs":["green"]}
```
