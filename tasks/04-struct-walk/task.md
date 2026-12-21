# Task: walking the members and bases of any class

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
It must work for **any** class type using C++26 reflection: no macros, no per-type hand-written
code, no structured-binding or aggregate tricks (most test classes are not aggregates). A hidden
test uses its own classes with private and protected members, public/protected/private/virtual
base classes, bit-fields, unnamed bit-fields, mutable members, reference members, const members,
static members, anonymous unions, class templates and empty classes.

## Terms

- A **field** of `T` is a *named* non-static data member declared directly in `T` (not
  inherited), whatever its access. Bit-fields are fields. Unnamed bit-fields are not fields.
  An anonymous union is not a field and neither are its members: everything below ignores them.
  Static data members are not fields. Fields are always listed in declaration order.
- A **base** of `T` is a *direct* base class, whatever its access, virtual or not, in
  declaration order.
- **Unrelated code** is code that is neither a member nor a friend of any class involved,
  e.g. a function at namespace scope.
- Unless stated otherwise, everything reaches private and protected fields and bases too.

## Types you define

```cpp
struct field_info {
    std::string_view name;
    char access;        // '+' public, '#' protected, '-' private
    bool bitfield;      // is a bit-field
    bool mut;           // declared `mutable`
    bool ref;           // declared with a reference type
    bool has_init;      // has a default member initializer
};
struct base_info {
    std::string_view name;   // class_name of the base class (see below)
    char access;             // access of the base-specifier, same letters
    bool virt;               // virtual base
};
struct observer;             // a class; test classes may declare `friend struct sol::observer;`
```

plus a class template `fixed_string` (or whatever you need) such that string literals can be
used as template arguments exactly as written below, e.g. `sol::has_field<T, "x">`.

## Compile-time facts (variable templates, `T` is a complete class type)

| declaration | meaning |
|---|---|
| `template <class T> constexpr std::string_view class_name` | the unqualified name of the class; for a specialization of a class template the name of the template (`"Box"` for `Box<int>`) |
| `template <class T> constexpr std::size_t field_count` | number of fields |
| `template <class T> constexpr std::array<std::string_view, field_count<T>> field_names` | their names |
| `template <class T> constexpr std::array<field_info, field_count<T>> fields` | their descriptions |
| `template <class T> constexpr std::size_t static_field_count` | number of static data members declared in `T` |
| `template <class T> constexpr std::size_t unnamed_bit_field_count` | number of unnamed bit-fields declared in `T` (zero-width ones included) |
| `template <class T> constexpr std::size_t base_count` | number of bases |
| `template <class T> constexpr std::array<base_info, base_count<T>> bases` | their descriptions |
| `template <class T, fixed_string Name> constexpr bool has_field` | whether `T` has a field with that name |
| `template <class T> constexpr std::size_t visible_field_count` | number of fields that unrelated code may access |
| `template <class T> constexpr std::size_t visible_base_count` | number of bases that unrelated code may access |
| `template <class T> constexpr bool has_hidden_parts` | `true` iff at least one field or base of `T` is not accessible to unrelated code |
| `template <class T, fixed_string Name, class Via = T> constexpr bool field_visible` | `T` has a field `Name`, and `Via` is `T` or a class derived from `T`: whether unrelated code may access that field when naming it through class `Via` (i.e. whether `via_object.Name` passes access checking there) |
| `template <class T> constexpr std::size_t observer_field_count` | number of fields of `T` that code inside a member function of `sol::observer` may access: the public ones, or all of them if `T` declares `sol::observer` a friend |

## Working on objects

| declaration | meaning |
|---|---|
| `template <class T, class F> constexpr void for_each_field(T& obj, F&& f)` | calls `f(name, value)` for every field; `name` is a `std::string_view`. `value` is the lvalue `obj.field` itself (so it is `const` when `obj` is const and the field is not `mutable`; for a reference member it is the object referred to), **except** for bit-fields, where a copy of the current value is passed as a prvalue of the bit-field's declared type. `T` may be const-qualified. |
| `template <fixed_string Name, class T> constexpr decltype(auto) get_field(T& obj)` | the field named `Name`: the same lvalue as above (return type e.g. `int&`, `const double&`), or the value (return type e.g. `unsigned`) for a bit-field. Only called with existing names. Usage: `sol::get_field<"x">(obj) = 3;` |
| `template <std::size_t I, class T> constexpr auto& base_at(T& obj)` | the `I`-th base class subobject of `obj` (`const` if `obj` is), also for private, protected and virtual bases |
| `template <class T> std::string to_string(const T& obj)` | text form, see below (need not be `constexpr`) |
| `template <class T> constexpr bool equal(const T& a, const T& b)` | memberwise equality, see below |
| `template <class Src, class Dst> constexpr std::size_t copy_fields(const Src& src, Dst& dst)` | for every field of `Dst` for which the unrelated class `Src` has a field of the same name **and** the assignment `dst.name = src.name` would compile (ignoring access), performs that assignment; returns how many assignments were made. Other fields of `dst` stay untouched. |

**`to_string`** of a class object is `Name{item, item, ...}`: `Name` is `class_name`, the items
are separated by `", "`; first one item per base, which is `to_string` of that base
subobject, then one item `field=value` per field. An object without bases and fields gives
`Name{}`. Values are written as follows:

- arithmetic types (also bit-fields): exactly what `std::format("{}", v)` gives (`true`, `x`, `-7`, `2.5`);
- `std::string`, `std::string_view`, `const char*`: the text in double quotes, no escaping;
- reference members: the object referred to;
- any other class type: recursively as above.

No other field types (enums, arrays, other pointers, unions) occur in the test.

**`equal`** is true iff every base subobject of `a` is `equal` (this function, recursively) to
that of `b` and every field of `a` equals that of `b`, where two fields are compared with `==` if
their type supports `==`, and recursively with `equal` otherwise (class types without
`operator==`). Reference members compare the objects referred to.

## Example

```cpp
struct Pos { int x = 0, y = 0; };
struct Named { std::string label; };
class Item : public Named, Pos {
    unsigned stock : 5 = 3;
    Pos where{1, 2};
protected:
    mutable double price = 2.5;
public:
    bool& flag;
    static int made;
    Item(bool& f) : Named{"it"}, flag(f) {}
};
struct Dto { long stock = 9; double price = 1; int x = 1; };

bool b = true;  Item item(b);  Dto dto;
sol::field_count<Item> == 4;            sol::field_names<Item>[1] == "where";
sol::fields<Item>[0]  // {"stock", '-', true, false, false, true}
sol::fields<Item>[2]  // {"price", '#', false, true, false, true}
sol::bases<Item>[1]   // {"Pos", '-', false}
sol::visible_field_count<Item> == 1;    sol::visible_base_count<Item> == 1;   sol::has_hidden_parts<Item>;
sol::field_visible<Item, "flag">;       !sol::field_visible<Item, "price">;
sol::observer_field_count<Item> == 1;   // Item does not befriend sol::observer
sol::get_field<"stock">(item) == 3;     sol::get_field<"where">(item).y = 5;  sol::base_at<1>(item).x = 8;
sol::to_string(item) == "Item{Named{label=\"it\"}, Pos{x=8, y=0}, stock=3, where=Pos{x=1, y=5}, price=2.5, flag=true}";
sol::copy_fields(dto, item) == 2;       // stock and price; Item has no field x (Pos::x is inherited)
```
