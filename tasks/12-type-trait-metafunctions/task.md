# Task: type traits on reflections

Write `solution.hpp` (self-contained, standard library only), everything in `namespace sol`. Every
function below is `consteval` and works on *reflections of types* (`std::meta::info`) — single ones
and run-time-sized lists of them — so that the classic `std::is_xxx_v<T>` templates are of little use.
Implement them with the C++26 reflection library; no macros, no hand-written tables of user types.
A hidden test calls the functions with its own types.

Common rules:

- A type may be given through a type alias; the alias is transparent (the result is that for the type
  it names). Whenever a function *returns* reflections of types they reflect the types themselves,
  never an alias, so that e.g. `result == ^^int` holds.
- Unless a function says otherwise, it is only called with reflections of complete types (or `void`,
  functions, references, arrays of unknown bound) and need not care about anything else.
- "null reflection" means `std::meta::info{}`.

## Single types

| declaration | meaning |
|---|---|
| `std::string_view classify(std::meta::info r)` | the primary category of the type, cv-qualifiers ignored: `"void"`, `"nullptr"` (`std::nullptr_t`), `"integral"` (includes `bool` and character types), `"floating"`, `"array"`, `"pointer"`, `"lvalue-reference"`, `"rvalue-reference"`, `"member-object-pointer"`, `"member-function-pointer"`, `"enum"` (unscoped), `"scoped-enum"`, `"union"`, `"class"`, `"function"`, `"reflection"` (`std::meta::info` itself). If `r` does not reflect a type at all (a variable, namespace, template, concept, data member, enumerator, value, the null reflection ...): `"not-a-type"` — this must not be a compile error. |
| `std::string properties(std::meta::info r)` | `"?"` if `r` does not reflect a type. Otherwise the letters of the properties the type has, in this order: `A` aggregate, `F` final, `P` polymorphic, `B` abstract, `E` empty class, `V` has a virtual destructor, `S` structural type (usable as the type of a constant template parameter), `T` trivially copyable, `L` standard-layout. E.g. `"STL"` for `int`, `"ASTL"` for `struct P { int a; };`, `""` for `void`. |
| `bool is_wire_safe(std::meta::info r)` | true iff `r` reflects an object type that is trivially copyable, standard-layout, has unique object representations (no padding), and is not a pointer, a pointer to member or `std::nullptr_t`. `false` (not an error) for everything else, including non-type reflections, `void`, references and function types. |
| `std::string capabilities(std::meta::info t)` | exactly 7 characters, one per operation, in this order: `d` default-construct, `c` copy-construct, `m` move-construct, `a` copy-assign, `v` move-assign, `s` swap (with itself, as `std::is_swappable`), `x` destroy. Each position is `-` if the type does not support the operation, the lower-case letter if it supports it but the operation may throw, the upper-case letter if it is non-throwing. E.g. `"DCMAVSX"` for `int`, `"D-M-VSX"` for `std::unique_ptr<int>`. |
| `std::string_view relation(std::meta::info a, std::meta::info b)` | the first that applies of: `"not-types"` (`a` or `b` does not reflect a type), `"same"` (same type; cv-qualifiers matter, aliases do not), `"virtual-base"` (`a` is a virtual base class of `b`), `"base"` (`a` is another base class of `b`), `"derived"` (`b` is a base class of `a`), `"layout-compatible"` (e.g. `int` and `const int`, or two standard-layout structs with the same sequence of member types), `"convertible"` (`a` is implicitly convertible to `b`), `"unrelated"`. The class relations ignore cv-qualifiers, as the corresponding standard traits do. |

## Structure of a type

```cpp
struct peeled {
    std::meta::info core;       // what remains
    std::size_t pointers = 0;   // number of pointer levels removed
    std::size_t extents = 0;    // number of array dimensions removed (int[2][3] has 2, int[] has 1)
    std::size_t consts = 0;     // number of levels at which a const qualifier was removed
    bool reference = false;     // was a reference (lvalue or rvalue) removed?
};
consteval peeled peel(std::meta::info type);
```

`peel` removes a reference, then repeatedly cv-qualifiers, pointers and array dimensions until none is
left; `core` is the remaining cv-unqualified type (a function type, a pointer to member, a class ...
are not taken apart any further). `const` on the elements of a (multi-dimensional) array counts once.
Examples: `int* const* volatile&` → core `int`, 2 pointers, 1 const, reference;
`const char* const[4]` → core `char`, 1 pointer, 1 extent, 2 consts; `const int[2][3]` → 2 extents, 1 const;
`void (*)(int)` → core `void(int)`, 1 pointer.

```cpp
consteval std::string describe(std::meta::info type);
```

A description built by recursion over the structure of the type; the first matching rule applies:

1. array of known bound `N`: `"array[N] of "` + describe(element type); of unknown bound: `"array[] of "` + describe(element type). (cv-qualifiers of an array are those of its elements and are described there: `const int[3]` is `"array[3] of const i32"`.)
2. cv-qualified: `"const "`, `"volatile "` or `"const volatile "` + describe(the type without these top-level qualifiers)
3. pointer: `"pointer to "` + describe(pointee)
4. reference: `"lvalue reference to "` / `"rvalue reference to "` + describe(referenced type)
5. `"void"`; `"nullptr_t"`; `"bool"`
6. any other integral type: `i` (signed) or `u` (unsigned) followed by its width in bits (size × 8): `"i32"`, `"u8"`, `"u64"`
7. floating-point type: `f` followed by its width in bits: `"f64"`
8. `"enum "` / `"union "` / `"class "` (also for `struct`) + the name of the type, e.g. `"class Plain"`, `"enum Colour"` (never the name of an alias; only non-template types with a name occur)
9. `"function"`; `"member object pointer"`; `"member function pointer"`; `"reflection"` (`std::meta::info`)

Example: `describe(^^const int (*)[3]) == "pointer to array[3] of const i32"`,
`describe(^^Plain* const&) == "lvalue reference to const pointer to class Plain"`.

```cpp
consteval std::meta::info storage_type(std::meta::info type);
```

The type of a data member suitable to hold a value of `type`. First drop a reference and top-level
cv-qualifiers, then:

- a specialization `std::reference_wrapper<X>` → `X&`
- an array `E[N]` → `std::array<S, N>` where `S` is `storage_type(E)` (so `const int[2][3]` gives `std::array<std::array<int, 3>, 2>`); an array of unknown bound `E[]` → pointer to `storage_type(E)`
- a function type → pointer to that function type
- an enumeration → its underlying type
- anything else → that (cv-unqualified) type

## Lists of types

| declaration | meaning |
|---|---|
| `std::vector<std::meta::info> canonical_order(std::vector<std::meta::info> v)` | drops the elements that do not reflect types, removes duplicates (the same type named through different aliases is a duplicate; `int` and `const int` are different types) and sorts the rest ascending by the implementation-defined total order of all types that C++26 provides for exactly this purpose (do not invent an order of your own, e.g. by name). The result does not depend on the order of `v`. |
| `std::meta::info common_type_of(std::vector<std::meta::info> v)` | the common type of all types in `v` (as `std::common_type`); the null reflection if `v` is empty or there is no common type — not a compile error |
| `std::meta::info call_result(std::meta::info f, std::vector<std::meta::info> args)` | the type of the result of invoking (as `std::invoke`) a callable of type `f` with arguments of types `args`; the null reflection if that is not possible. `f` and `args` carry value categories the usual `std::declval` way (`F&` is an lvalue, `F` an rvalue); `f` can be a function pointer type, a class type with call operators, a pointer to member ... |
| `bool nothrow_callable_as(std::meta::info f, std::meta::info ret, std::vector<std::meta::info> args)` | is invoking `f` with `args` possible, known not to throw, and the result implicitly convertible to `ret` (anything is acceptable if `ret` is `void`) — again without throwing? |
| `std::vector<std::meta::info> elements_of(std::meta::info type)` | `type` is — after dropping a reference and cv-qualifiers — either a specialization of `std::variant` or a tuple-like type (`std::tuple`, `std::pair`, `std::array`, or a user-defined type that implements the tuple protocol used by structured bindings). Returns the alternative types of the variant, or the element types of the tuple-like type, in order, exactly as declared (`std::tuple<int, const char*, long&>` → `{^^int, ^^const char*, ^^long&}`). |
| `std::vector<std::size_t> constructible_alternatives(std::meta::info variant, std::vector<std::meta::info> args)` | `variant` is a (possibly cv-/ref-qualified) specialization of `std::variant`: the ascending indices of the alternatives that can be constructed from arguments of types `args` (as `std::is_constructible`). For `std::variant<std::monostate, std::string, int>` and `{^^const char*}`: `{1}`; with `{}`: `{0, 1, 2}`. |

Note: a braced list such as `{^^int, ^^long}` or `{}` is passed for the `std::vector` parameters.
