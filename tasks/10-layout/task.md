# Task: an object layout inspector

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
It inspects the layout of arbitrary class types with C++26 reflection: no macros, no
hand-written per-type code, no `offsetof`. A hidden test applies it to its own structs, unions
and class template specializations (also through type aliases), including private members and
private bases, bit-fields, references, arrays, empty classes and virtual bases.

In every function `cls` is a reflection of a complete class type (struct, class or union) or of
an alias of one. All functions must be usable in constant expressions (e.g. `static_assert`).

## Data types (define exactly these aggregates, members in this order)

```cpp
struct member_info {
    std::string_view name;     // empty if the member has no name
    std::size_t byte_offset;   // offset of the byte in which the member starts
    std::size_t bit_offset;    // 0..7: where it starts inside that byte (0 unless a bit-field)
    std::size_t bit_size;      // bits of storage: the width of a bit-field, else 8 * the member's size;
                               // a reference member has the size of a pointer
    std::size_t alignment;     // alignment requirement of the member itself (an `alignas` on the member
                               // counts; a reference member is aligned like a pointer); 0 for bit-fields
    std::size_t type_size;     // sizeof(X), X = the member's declared type without its reference:
                               // `unsigned f : 3` -> sizeof(unsigned), `int& r` -> sizeof(int),
                               // `double a[3]` -> 3 * sizeof(double)
    bool is_bit_field;
};
struct base_info {
    std::meta::info type;      // the base class type, e.g. equal to ^^Base
    std::size_t byte_offset;   // offset of the base subobject; for a virtual base its offset in a
                               // complete object of type cls (cls is then never abstract)
    bool is_virtual;
};
struct hole { std::size_t bit_offset; std::size_t bit_count; };
struct flat_member { std::meta::info member; std::size_t bit_offset; };
```
No comparison operators are required for these types.

## Functions

```cpp
consteval std::vector<member_info> members(std::meta::info cls);
```
One entry per non-static data member in declaration order, whatever its access. Unnamed
bit-fields are included too (also those of width 0); static members are not.

```cpp
consteval std::vector<base_info> bases(std::meta::info cls);
```
One entry per direct base class in declaration order, whatever its access.

```cpp
template <std::meta::info M> constexpr std::size_t byte_offset_v;  // = byte_offset
template <std::meta::info M> constexpr std::size_t bit_offset_v;   // = 8 * byte_offset + bit_offset
```
`M` reflects a non-static data member (possibly a bit-field) or is the reflection of a direct
base class relationship. Usable as template arguments, and equal to `offsetof` where that is defined.

```cpp
consteval std::vector<hole> holes(std::meta::info cls);
consteval std::size_t padding_bits(std::meta::info cls);
consteval bool is_tightly_packed(std::meta::info cls);
```
Number the bits of an object of type `cls` from 0 to `8 * sizeof - 1`. A bit is *occupied* if it
belongs to

- a non-static data member `m` listed by `members(cls)` that is not an unnamed bit-field and
  whose type is not an empty class (`std::is_empty`): bits `[8 * byte_offset + bit_offset, ... + bit_size)`, or
- a direct base class subobject whose type is not an empty class: all `8 * sizeof(Base)` bits
  starting at its offset.

Everything else is padding (so unnamed bit-fields, members of empty class type and empty bases
occupy nothing; a bit covered several times, as in a union, counts once; nothing is looked up
inside bases or members). `holes` returns the maximal runs of consecutive padding bits in
ascending order, `padding_bits` their total length, `is_tightly_packed` whether there are none.
These three are only used with classes without virtual functions and virtual bases.

```cpp
consteval std::size_t reordered_size(std::meta::info cls);
```
The size `cls` would have if its members were declared in order of descending alignment: take
each member's size (`bit_size / 8`) and `alignment` from `members(cls)`, stable-sort by
descending alignment, place each member at the lowest offset that is not below the end of the
previous one and is a multiple of its alignment, and round the end of the last member up to a
multiple of the largest alignment. A class without members gives 1. Only used with classes
without bases, bit-fields and `[[no_unique_address]]` members.

```cpp
consteval std::string dump(std::meta::info cls);
```
Every line ends with `'\n'`; class names are unqualified; `cls` and its bases are non-template
classes, not given through an alias:

```
<class name> size=<sizeof> align=<alignof>
  base <base class name> @<byte_offset>              one per direct base, "  virtual base ..." if virtual
  <name> @<byte_offset> size=<bytes> align=<alignment>         one per entry of members(cls), not a bit-field
  <name> @<byte_offset>.<bit_offset> bits=<bit_size>           ... a bit-field
```
`<name>` is `-` for a member without a name; `<bytes>` is `bit_size / 8`. Bases come first, then members; lines other than the first start with two spaces.

```cpp
consteval std::vector<flat_member> flatten(std::meta::info cls);
```
The leaf subobjects of an object of type `cls`, depth first: direct base classes in declaration
order, then non-static data members in declaration order (unnamed bit-fields are skipped here).
A base class, or a member whose type is a non-union class type (possibly cv-qualified or named
through an alias), is replaced by the flattened subobjects of that class; anything else is a
leaf (scalars, bit-fields, references, arrays - also arrays of classes -, unions). `member` is
the reflection of the leaf data member (e.g. equal to `^^Inner::x`), `bit_offset` its offset in
bits from the start of the `cls` object. Not used with virtual bases.

## Example (typical 64-bit Linux)

```cpp
struct Base { short tag; };
struct Demo : Base {
    char c;
    unsigned lo : 3;
    unsigned : 2;
    unsigned hi : 11;
    double d;
};
```
`sol::dump(^^Demo)` is

```
Demo size=16 align=8
  base Base @0
  c @2 size=1 align=1
  lo @3.0 bits=3
  - @3.3 bits=2
  hi @4.0 bits=11
  d @8 size=8 align=8
```
`sol::holes(^^Demo)` is `{{27, 5}, {43, 21}}` (bits 27-31: the unnamed bit-field and the unused
rest of that byte; bits 43-63), `sol::padding_bits(^^Demo) == 26`, `sol::byte_offset_v<^^Demo::d> == 8`,
`sol::bit_offset_v<^^Demo::hi> == 32`, and `sol::flatten(^^Demo)` is
`{{^^Base::tag, 0}, {^^Demo::c, 16}, {^^Demo::lo, 24}, {^^Demo::hi, 32}, {^^Demo::d, 64}}`.
