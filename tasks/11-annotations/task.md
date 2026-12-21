# Task: an annotation toolkit

`attrs.hpp` (given, do not modify) defines the annotation types of a code base: `attrs::rename`,
`attrs::doc`, `attrs::skip`, `attrs::range<T>`, `attrs::unit`, `attrs::tagged<N>`. User code attaches
them — and values of its own types, and plain values such as `7` — to declarations as C++26
annotations:

```cpp
struct [[=attrs::doc{"a 2D point"}]] Point {
    [[=attrs::rename{"px"}, =attrs::range{0, 100}]] int x = 0;
    [[=attrs::skip{}]]                              int cache = 0;
    [[=attrs::unit::meters, =attrs::tagged<2>{}, =7, =7]] long height = 0;
    bool ok = false;
};
```

Write `solution.hpp` (includes `attrs.hpp`, otherwise standard library only), everything in
`namespace sol`, implemented with C++26 reflection: no macros, no per-type hand-written code. A hidden
test uses its own classes, enumerations, functions, aliases and its own annotation types.

In the tables, `r` is a `std::meta::info` reflecting an entity that can carry annotations: a type, a
type alias, a variable, a function, a function parameter, a namespace, an enumerator, a non-static data
member, or a direct base class relationship (an element of the list of bases of a class; the annotations
are those written on the base-specifier, `struct D : [[=attrs::skip{}]] B {}`). "Annotations of `r`"
always means the annotations of exactly that entity, in declaration order: for a type alias those
written on the alias, not those of the type it names.

**Queries** (all `consteval`)

| declaration | meaning |
|---|---|
| `std::size_t annotation_count(std::meta::info r)` | number of annotations of `r` |
| `std::vector<std::meta::info> annotation_types(std::meta::info r)` | for each annotation of `r`, in order, a reflection of its type **without cv-qualifiers**; for `Point::height` above: `{^^attrs::unit, ^^attrs::tagged<2>, ^^int, ^^int}` |
| `template <class A> bool has_annotation(std::meta::info r)` | does `r` have an annotation of type `A`? (`A` is cv-unqualified; `has_annotation<long>` is false for an annotation `=7`) |
| `bool has_annotation_of_template(std::meta::info r, std::meta::info tmpl)` | does `r` have an annotation whose type is a specialization of the class template reflected by `tmpl`? e.g. `(^^Point::height, ^^attrs::tagged)` and `(^^Point::x, ^^attrs::range)` are true |
| `template <class A> std::optional<A> first_annotation(std::meta::info r)` | the value of the first annotation of type `A` of `r`; `std::nullopt` if there is none |
| `template <class A> std::vector<A> all_annotations(std::meta::info r)` | the values of all annotations of type `A` of `r`, in order (`all_annotations<int>(^^Point::height)` is `{7, 7}`) |
| `std::size_t distinct_annotation_count(std::meta::info r)` | number of *different values* among the annotations of `r`. Two annotations are the same value iff they have the same type and equal value: `[[=7, =7, =7L, =attrs::skip{}, =attrs::skip{}, =attrs::rename{"a"}, =attrs::rename{"a"}]]` has 4 |
| `template <class E> std::string_view enum_annotation_name(std::meta::info r)` | `E` is an enumeration type: the identifier of the enumerator of `E` that is the value of the first annotation of type `E` of `r` (`enum_annotation_name<attrs::unit>(^^Point::height) == "meters"`); `""` if `r` has no such annotation |

**Documentation** (`consteval`)

| declaration | meaning |
|---|---|
| `std::string_view doc_of(std::meta::info r)` | the text of the first `attrs::doc` annotation of `r`, `""` if there is none |
| `std::vector<std::pair<std::string_view, std::string_view>> docs(std::meta::info r)` | `{name, text}` for every *documented* (= has an `attrs::doc` annotation) sub-entity of `r`, in declaration order; undocumented ones are left out. If `r` is a **class type**: first the documented direct base classes (doc on the base-specifier; `name` is the name of the base class), then the documented non-static data members, whatever their access. If `r` is an **enumeration type**: its documented enumerators. If `r` is a **function**: its documented parameters (`name` is the parameter name, `""` for an unnamed parameter). If `r` is a type alias, the result is that of the type it names. |

**Serialization** (run time)

```cpp
template <class T> std::string serialize(const T& obj);
```

`T` is a class type. The result is the concatenation of one item `key=value;` per sub-object, no
whitespace added:

1. First each direct base class in declaration order, unless its base-specifier is annotated with
   `attrs::skip`. `key` is the name given by an `attrs::rename` annotation on the base-specifier if
   there is one, otherwise the name of the base class; `value` is `{` + `serialize(`base sub-object`)` + `}`.
2. Then each non-static data member in declaration order, whatever its access. A member is left out
   if it is annotated with `attrs::skip`, or if its type is a class type that is itself annotated with
   `attrs::skip` (annotations on an alias used to name the member's type do not count, and the
   annotation on the class has no effect when an object of that class is passed to `serialize`
   directly or is a base class). `key` is the
   name given by the member's first `attrs::rename` annotation, otherwise the member's own name.
   `value` depends on the member's type:
   - `bool`: `true` or `false`;
   - any other integral type: the decimal number, as `std::to_string` prints it;
   - `std::string`: its characters, unchanged;
   - an enumeration type: the name of the enumerator equal to the value — the name from the enumerator's
     `attrs::rename` annotation if it has one, otherwise its identifier; if no enumerator has that
     value, the underlying integer value as a decimal number;
   - any other class type: `{` + `serialize(member)` + `}`.

   No other member types occur among the members that are not left out.

For the example: `sol::serialize(Point{3, 9, 20, true}) == "px=3;height=20;ok=true;"`.

**Validation** (usable both at compile time and at run time)

```cpp
template <class T> constexpr std::vector<std::string_view> validate(const T& obj);
```

Returns the names (the members' own identifiers, never the renamed ones) of the non-static data
members of `T` (direct members only, declaration order, whatever their access, `attrs::skip` is
irrelevant here) that violate at least one of their range annotations. A range annotation is an
annotation whose type is any specialization of `attrs::range` — not necessarily `range` of the member's
type, e.g. `[[=attrs::range{0, 100}]] long n;` or `[[=attrs::range{-0.5, 0.5}, =attrs::range{-1, 0}]] double d;`.
A member with value `v` violates `range{min, max}` iff `v < min || v > max`. Members without range
annotations are never reported.

For the example: `sol::validate(Point{101, 0, 0, false})` is `{"x"}`.
