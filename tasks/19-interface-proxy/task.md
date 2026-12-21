# Task: interface proxies without virtual functions

An *interface* is described by a plain class that only **declares** member functions:

```cpp
struct Shape {
    double area() const;
    void scale(double factor);
    void scale(double fx, double fy) noexcept;
    std::string name() const noexcept;
};
```

Write `solution.hpp` (self-contained, standard library only), everything in `namespace sol`, that
generates function-pointer tables, a type-erased reference, a conformance check, a logging decorator
and a mock from such a class. Use C++26 reflection: no macros, no per-interface or per-function
hand-written code, no fixed maximum number of functions or parameters. A hidden test uses its own
interfaces and classes (also specializations of class templates, as interface and as implementation).

## Definitions

**Interface functions of `I`** (a complete non-union class type): first the interface functions
of each public direct base class of `I` (bases in declaration order; recursively, so each class
contributes its inherited functions before its own; no class is reached twice), then the public
non-static member functions declared in `I` itself that have an ordinary name, in declaration order.
Everything else a class may contain is not part of the interface and is ignored: constructors, a
destructor, operators, conversion functions, static member functions, member function templates,
non-public functions, non-public base classes, data members, nested types, and all implicitly
declared members. Interface functions are never ref-qualified, `volatile`, variadic, deleted, or
declared with an explicit object parameter, a deduced return type or default arguments. Their return
type is `void`, a non-reference type, or an lvalue reference type. Functions of different classes
that share a name are all kept (they are overloads as far as slot names are concerned).

Any type in an interface or an implementation may be written through a type alias
(`using Real = double; Real area() const;`). An alias never makes a difference anywhere in this task:
only the type it names counts.

**Slot name** of an interface function:

* if the function carries the annotation `[[=sol::slot{"text"}]]`, its slot name is `text`
  (`sol::slot` is an annotation type that your header defines; `text` is always a string literal
  that is a valid identifier);
* otherwise its name; but if `I` has several interface functions with that name *that have no
  `sol::slot` annotation*, the name followed by `_` and the 0-based position among those
  (`scale_0`, `scale_1` above; `area`, `name` stay as they are).

Had the second `scale` above been declared `[[=sol::slot{"scale_xy"}]] void scale(double fx, double fy) noexcept;`,
the slot names would be `area`, `scale`, `scale_xy`, `name`. The slot names of one interface are
always distinct.

**Signature text** of an interface function: `name(P1, P2, ...) -> R`, with ` const` and then
` noexcept` inserted before ` -> ` when the function is const-qualified / non-throwing, e.g.
`scale(double, double) noexcept -> void` and `name() const noexcept -> string`. `name` is the
function name (not the slot name), `P`*i* are the parameter types of the function's type (i.e. after
array-to-pointer adjustment and without top-level `const`), `R` is the return type. Types are spelled
recursively, whatever alias was used to write them:

* `void`, `bool`, `char`, `int`, `long`, `float`, `double` as written here; `std::string` as `string`;
* any other class or enumeration type that is not a template specialization: its unqualified name;
* any other specialization of a class template: the template's unqualified name, `<`, the spelled
  template arguments separated by `, `, `>` — all of them, also defaulted ones
  (`std::vector<int>` is `vector<int, allocator<int>>`). A template argument is either a type,
  spelled by these rules, or a constant of type `bool` (spelled `true` / `false`) or of some other
  integer type (spelled in decimal: `std::array<int, 4>` is `array<int, 4>`);
* a const-qualified type: the spelling of the unqualified type followed by ` const`; a pointer: the
  spelling of the pointee followed by `*`; a reference: the spelling of the referenced type followed
  by `&` or `&&`. So `const char* const&` is `char const* const&`. Other types do not occur.

**`T` implements the interface function `f`** (`T` is always a complete, cv-unqualified, non-union
class type) iff `T` has a member function `g` with all of these properties:

1. `g` is declared in `T` itself (inherited members do not count), is public, is not static, not
   deleted, not a template, has no ref-qualifier, and has the same name as `f`;
2. `g` has the same return type as `f`;
3. `g` has at least as many parameters as `f`; its first parameters have exactly the types of the
   parameters of `f` (the same types however they are spelled, top-level `const` ignored), and every
   additional parameter of `g` has a default argument;
4. if `f` is const-qualified, so is `g` (a const `g` may implement a non-const `f`);
5. if `f` is `noexcept`, so is `g`.

`g` may be declared with an explicit object parameter, which is always written `this T&` or
`this const T&`; that parameter is not one of its parameters in rule 3, and `g` counts as
const-qualified exactly in the second form. If several functions qualify, **the implementation of
`f` in `T`** is the first of them in the declaration order of `T`. Annotations play no role here.
The member functions of `T` are never variadic or `volatile` and never have a deduced return type;
`T` has no using-declarations.

## What to provide

```cpp
namespace sol {
struct /* or template */ slot;                      // the annotation described above
template <class I> /* class or alias */ vtable;     // generated, see below
template <class I> /* class or alias */ counters;   // generated
template <class I> /* class or alias */ results;    // generated

template <class I>          constexpr std::span<const std::string_view> signatures;
template <class T, class I> constexpr bool implements;
template <class T, class I> constexpr std::span<const std::string_view> missing;
template <class T, class I> constexpr vtable<I> vtable_for;

template <class I> class dyn;
template <class I> class logged;
template <class I> struct mock;
}
```

**Generated types.** Each is an aggregate without base classes whose non-static data members are
exactly the ones listed — public, in the declaration order of the interface functions, each named
with the slot name of its function — and nothing else. The same `I` always names the same type.

| type | one member per | member type |
|---|---|---|
| `vtable<I>` | interface function | pointer to function: `R (*)(void*, P...)`, for a const-qualified function `R (*)(const void*, P...)`; a pointer to a `noexcept` function if the interface function is `noexcept`. `R` and `P...` as in the signature. |
| `counters<I>` | interface function | `std::size_t` |
| `results<I>` | interface function whose return type is not `void` | the return type without reference and cv-qualifiers |

For `Shape`: `vtable<Shape>` is like
`struct { double (*area)(const void*); void (*scale_0)(void*, double); void (*scale_1)(void*, double, double) noexcept; std::string (*name)(const void*) noexcept; }`,
and `results<Shape>` is like `struct { double area; std::string name; }`.

**Lists.** `signatures<I>` holds the signature texts of all interface functions of `I` in order.
`missing<T, I>` holds the signature texts of those interface functions of `I` that `T` does not
implement, in order; `implements<T, I>` is true iff that list is empty. All three are usable in
`static_assert` for every complete class `T` and never fail to compile (a class with no interface
functions gives empty lists).

**`vtable_for<T, I>`** (only used when `implements<T, I>`): a table in which each slot, called as
`slot(p, args...)` with `p` pointing to an object of type `T`, calls the implementation of that
function in `T` on `*p` with `args...` — by-value parameters are moved on, not copied (a move-only
parameter type works), additional defaulted parameters of the implementation take their default
values — and returns its result. The table and its slots are usable in constant expressions whenever
the implementation is a `constexpr` function: `static_assert(sol::vtable_for<T, I>.area(&obj) == 3.0)`
for a `constexpr T obj`.

**`dyn<I>`**: a copyable, non-owning reference to "some object plus a table".

| member | meaning |
|---|---|
| `template <class T> dyn(T& obj)` | refers to `obj` and to `vtable_for<T, I>` (that very object). Only participates in overload resolution if `implements<T, I>`, so `std::is_constructible_v<dyn<I>, T&>` is false otherwise. `T` is a class type as described above and never `dyn<I>` itself: copying a `dyn` always copies. |
| `dyn(void* object, const vtable<I>* table)` | refers to exactly these |
| `void* object() const`, `const vtable<I>* table() const` | what it refers to |
| `d.call<"slot">(args...)` (const member) | calls the slot with that slot name: `table()->slot(object(), args...)`, arguments perfectly forwarded, and returns exactly what the slot returns (a reference stays a reference). The name is a string literal written as template argument; define whatever is needed to make this syntax valid. Only used with existing slot names. |
| `d.invoke<"name">(args...)` (const member) | like `call`, but `name` is a *function* name: it selects, among the interface functions with that name, the one whose slot can be called with `(object(), args...)`. The test only uses it when exactly one of them can. |

**`logged<I>`**: a decorator. `explicit logged(dyn<I> inner)`; `dyn<I> as_dyn()` returns a `dyn<I>`
whose `object()` is the address of this `logged<I>` object and whose table is the same object on every
call; `const std::vector<std::string>& log() const`. Every call of an interface function through
(a copy of) the result of `as_dyn()` first appends an entry `name(n)` to the log — the function name
(not the slot name) and its number of parameters in decimal, e.g. `scale(2)` — and then forwards the
call to `inner` and returns its result. The log starts empty.

**`mock<I>`**: a recorder class with two public data members, `counters<I> calls` and
`results<I> returns`, both value-initialized by `sol::mock<I> m;` (all counters 0), and a member
`dyn<I> as_dyn()` whose `object()` is the address of the mock. Every call of an interface function
through (a copy of) the result of `as_dyn()` increments the member of `calls` for that function,
ignores its arguments, and — unless the function returns `void` — returns the member of `returns` for
that function: a copy of it if the function returns by value, a reference to that very member if it
returns a reference. (Mocked interfaces only return copyable, default-constructible types.)

## Example

```cpp
struct Circle {
    double r = 1;
    double area() const { return 3 * r * r; }
    void scale(double f, int times = 1) { while (times-- > 0) r *= f; }
    void scale(double fx, double fy) noexcept { r *= fx * fy; }
    std::string name() const noexcept { return "circle"; }
};
struct Square { double area() const; void scale(double); std::string name() const; };

static_assert(sol::implements<Circle, Shape>);
static_assert(sol::missing<Square, Shape>.size() == 2);
static_assert(sol::missing<Square, Shape>[0] == "scale(double, double) noexcept -> void");
static_assert(sol::missing<Square, Shape>[1] == "name() const noexcept -> string");

Circle c;
sol::dyn<Shape> d(c);
d.call<"scale_0">(2);            // c.scale(2.0, 1)
double a = d.call<"area">();     // 12

d.invoke<"scale">(1, 1);         // c.scale(1.0, 1.0)

sol::logged<Shape> lg(d);
lg.as_dyn().call<"scale_1">(1, 1);   // lg.log() == {"scale(2)"}

sol::mock<Shape> m;
m.returns.area = 2.5;
m.as_dyn().call<"area">();       // 2.5, and m.calls.area == 1
```
