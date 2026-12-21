# Task: a generic enum toolkit

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
It must work for **any** enumeration type using C++26 reflection: no macros, no per-enum
hand-written code, no compiler-specific tricks such as parsing `__PRETTY_FUNCTION__`. A hidden
test uses its own enums: scoped and unscoped, nested in classes, unnamed, empty, with duplicate
values, and with underlying types from `bool` and `signed char` to `unsigned long long`.

"Enumerators" always means all enumerators of `E` in declaration order, duplicates included.
Two enumerators with the same value are *aliases*; wherever a value has to be mapped to one
name or one position, **the first declared one wins**.

| declaration | meaning |
|---|---|
| `template <class E> constexpr bool is_reflectable_enum` | `true` iff `E` is an enumeration type whose enumerator list is known, i.e. the enum has been *defined*. `false` for an enum that is only declared (`enum class Later : int;`) and for every non-enum type (`int`, classes, ...). |
| `template <class E> constexpr std::size_t enum_count` | number of enumerators |
| `template <class E> constexpr std::array<E, enum_count<E>> enum_values` | the enumerators' values |
| `template <class E> constexpr std::array<std::string_view, enum_count<E>> enum_names` | the enumerators' names |
| `template <class E> constexpr std::string_view enum_type_name` | the name of the enumeration itself without any qualification (`"Color"`); empty for an enumeration that has no name |
| `template <class E> constexpr std::string_view enum_to_string(E e)` | name of the enumerator with value `e`; empty if there is none |
| `template <class E> constexpr std::optional<E> enum_from_string(std::string_view s)` | the enumerator named exactly `s` (case-sensitive), else `std::nullopt` |
| `template <class E> constexpr std::optional<std::size_t> enum_index(E e)` | position of the enumerator with value `e`, else `std::nullopt` |
| `template <class E> constexpr std::vector<std::string_view> enum_names_of(E e)` | the names of *all* enumerators with value `e` (possibly empty) |
| `template <class E> constexpr bool enum_contains(std::underlying_type_t<E> v)` | whether some enumerator has the value `v` |
| `template <class E> constexpr std::size_t enum_unique_count` | number of distinct enumerator values |
| `template <class E> constexpr E enum_min`, `enum_max` | the enumerator with the numerically smallest / largest value (only used when `enum_count<E> > 0`) |
| `template <class E, class F> constexpr void for_each_enumerator(F&& f)` | for every enumerator calls `f(std::integral_constant<E, V>{}, name)`, where `V` is the enumerator's value and `name` a `std::string_view`. The type of the first argument differs from call to call, so `f` is e.g. a generic lambda. |
| `template <class E> constexpr std::string flags_to_string(E e)` | bit-flag formatting, see below |

**`flags_to_string`** Let `v` be the value of `e` as an unsigned integer of the width of the
underlying type. If `v == 0`, the result is the name of the enumerator with value 0, or `"0"`
if there is none. Otherwise visit the enumerators: an enumerator whose value has exactly one bit
set, with that bit set in `v`, contributes its name (aliases only once; enumerators with zero
or several bits set never contribute). If bits of `v` are left that no such enumerator covers,
they contribute one final element: those bits as lowercase hexadecimal with `0x` prefix. The
elements are joined with `|`. (Not used with underlying type `bool`.)

Further requirements

- All of the above must be usable in constant expressions; the functions must also work with
  run-time arguments.
- `enum_to_string`, `enum_from_string` and `flags_to_string` must be constrained so that they
  do not take part in overload resolution unless `is_reflectable_enum<E>` (the test checks
  this with a `requires`-expression). `is_reflectable_enum<E>` itself must compile for every type.
- An enum with no enumerators is valid: counts are 0, arrays are empty, nothing is found,
  `for_each_enumerator` calls nothing.

Example

```cpp
enum class Perm : unsigned char { none, read = 1, write = 2, exec = 4, rw = 3, r = read };

sol::enum_count<Perm> == 6;                 sol::enum_unique_count<Perm> == 5;
sol::enum_to_string(Perm::r) == "read";     sol::enum_to_string(Perm(64)) == "";
sol::enum_from_string<Perm>("r") == Perm::read;
sol::enum_index(Perm::r) == 1;              sol::enum_names_of(Perm::read)  // {"read", "r"}
sol::enum_contains<Perm>(3);                sol::enum_max<Perm> == Perm::exec;
sol::flags_to_string(Perm(5))    == "read|exec";
sol::flags_to_string(Perm(3))    == "read|write";
sol::flags_to_string(Perm(0x52)) == "write|0x50";
sol::flags_to_string(Perm(0))    == "none";
```
