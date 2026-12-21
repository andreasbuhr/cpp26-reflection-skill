# Task: generating class types

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
Every type below must be *generated* from its template arguments with C++26 reflection: no
macros, no hand-written per-type code, no fixed maximum number of members. A hidden test uses
its own structs.

General rules

- Unless a row says otherwise, a generated type is an aggregate with no base classes whose
  non-static data members are exactly the ones described, public, in the stated order, with
  exactly the stated names and types, and nothing else.
- The same template arguments always name the same type; different arguments name different types.
- "The fields of `T`" means all non-static data members of the class `T`, in declaration order.
  Unless a row says otherwise, `T` is an aggregate with only public, named, non-bit-field members.
- Names are passed as string literals written directly as template arguments, e.g.
  `sol::field<"id", int>`. Define whatever you need to make that syntax valid.
- Each row may be a class template or an alias template, as long as the named type is as described.
- Every parameter pack may be empty.

**Types generated from packs and names**

| name | the type it names |
|---|---|
| `sol::record<Ts...>` | struct with one member per type in `Ts`, named `_0`, `_1`, ..., `_10`, ... (`record<>` is an empty struct) |
| `sol::union_of<Ts...>` | a `union` with the same members as `record<Ts...>` |
| `sol::make_struct<Fields...>` | each `Fields` is a `sol::field<"name", Type>`; struct with one member of that name and type per field (zero fields allowed) |
| `sol::bit_record<Fields...>` | each `Fields` is `sol::bits<"name", W>` (a bit-field `unsigned name : W;`) or `sol::pad<W>` (an unnamed bit-field `unsigned : W;`, `W` may be 0); struct with these bit-fields in order |
| `sol::packed_flags<"a", "b", ...>` | struct with one bit-field `unsigned <name> : 1;` per name |
| `sol::compressed_pair<A, B>` | struct with members `A first; B second;`, both declared `[[no_unique_address]]` |

**Types generated from another class**

| name | the type it names |
|---|---|
| `sol::optionalized<T>` | for each field `M m` of `T` a member `std::optional<M> m` |
| `sol::over_aligned<T, A>` | the fields of `T` with unchanged names and types, each one declared with alignment `A` (as if `alignas(A)`; `A` is a `std::size_t`, a power of two not smaller than any field's alignment) |
| `sol::renamed<T, "prefix", "suffix">` | the fields of `T` with unchanged types, each name replaced by prefix + name + suffix (either string may be empty) |
| `sol::merged<A, B>` | the fields of `A` followed by the fields of `B`; only used when `can_merge<A, B>` is true |
| `template <class A, class B> constexpr bool sol::can_merge` | `true` iff no field of `A` has the same name as a field of `B`; evaluating it never causes a compile error |
| `sol::soa<T>` | "struct of arrays", a class template (need not be an aggregate, may have a base): for each field `M m` of `T` an object `s` of type `soa<T>` has a public data member `s.m` of type `std::vector<M>`. Default constructible. Members, all `constexpr`: `void push_back(const T&)` appends each field to its vector, `T get(std::size_t i) const` rebuilds element `i`, `std::size_t size() const` |

**Functions**

```cpp
// true iff r is a data member description (the kind of reflection from which the standard
// library generates aggregates); false for every other reflection, e.g. of a type or of an
// actual data member, and for the null reflection
consteval bool is_field_spec(std::meta::info r);

// One data member description per non-static data member of the complete class `cls`, in
// declaration order, regardless of access. Here unnamed bit-fields count as well (also those
// of width 0): they appear at their position, without a name. Each description preserves
// name, type, bit-field width and an explicit over-alignment of the member (`alignas`).
// Generating an aggregate from the result therefore gives a type with the same size, alignment,
// member offsets and bit-field layout as `cls` (`cls` has no bases and no
// [[no_unique_address]] members).
consteval std::vector<std::meta::info> field_specs(std::meta::info cls);

// If the class `target` is incomplete: completes it with the members field_specs(source)
// describes and returns true. If `target` is already complete: changes nothing and returns
// false (not an error). Only called during constant evaluation at a point where the language
// allows `target` to be completed - also for a member class of a class template, so that each
// specialization gets its own generated type.
consteval bool define_like(std::meta::info target, std::meta::info source);
```

Examples

```cpp
struct P { int x; double y; };
sol::soa<P> s;  s.push_back({1, 2.0});  s.x[0] == 1;  s.get(0).y == 2.0;
sol::record<int, char> r{1, 'c'};                       // r._1 == 'c'
sol::make_struct<sol::field<"id", int>, sol::field<"name", std::string>> m{.id = 1, .name = "n"};
sol::bit_record<sol::bits<"mode", 3>, sol::pad<5>, sol::bits<"count", 12>> b{};  // count starts at bit 8
sol::renamed<P, "m_", "_"> q{.m_x_ = 1, .m_y_ = 2.0};
sol::optionalized<P> o{};                               // o.x is an empty std::optional<int>
```
