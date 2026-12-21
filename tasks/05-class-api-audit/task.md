# Task: a class API auditor

Write `solution.hpp` (self-contained, standard library only). Everything goes in `namespace sol`.
It answers questions about the member functions and special members of arbitrary classes. Use C++26
reflection; no macros, no per-class hand-written code. A hidden test applies it to its own classes,
class template specializations and namespaces (public, protected and private members alike).

## Classifying one function

```cpp
enum class fn_kind {
    not_a_function,
    default_constructor, copy_constructor, move_constructor, other_constructor, constructor_template,
    destructor,
    copy_assignment, move_assignment,
    conversion_function, conversion_function_template,
    operator_function, operator_function_template,
    literal_operator, literal_operator_template,
    function, function_template,
};
consteval fn_kind          kind_of(std::meta::info r);
consteval std::string_view label_of(std::meta::info r);
```

`kind_of(r)` is the first row that applies; `label_of(r)` is the text in the same row. `r` may be any
reflection (member or namespace-scope function, template, variable, type, namespace, ...).

| `r` represents | `kind_of` | `label_of` |
|---|---|---|
| a constructor template | `constructor_template` | `<ctor-template>` |
| a conversion function template | `conversion_function_template` | `<conversion-template>` |
| a template of an overloaded operator | `operator_function_template` | `operator` directly followed by the operator's symbol |
| a literal operator template | `literal_operator_template` | the literal suffix, e.g. `_km` |
| any other function template | `function_template` | its name |
| something that is not a function | `not_a_function` | (unspecified) |
| a default / copy / move constructor | `default_constructor` / `copy_constructor` / `move_constructor` | `<default-ctor>` / `<copy-ctor>` / `<move-ctor>` |
| any other constructor | `other_constructor` | `<ctor>` |
| a destructor | `destructor` | `<dtor>` |
| a copy / move assignment operator | `copy_assignment` / `move_assignment` | `operator=` |
| a conversion function | `conversion_function` | `<conversion>` |
| any other overloaded operator (including an `operator=` that is neither copy nor move assignment) | `operator_function` | `operator` directly followed by the symbol: `operator+`, `operator[]`, `operator()`, `operator<=>`, `operator->`, `operator++`, `operator=` |
| a literal operator | `literal_operator` | the literal suffix |
| any other function (including a specialization of a function template) | `function` | its name |

"Default/copy/move" is meant exactly as the language defines these special members (default arguments,
cv-qualified parameters etc. included).

## Lists per class

Below, the **own functions** of a class `T` are the member functions and member function templates
that are declared by the user in `T` itself, in declaration order and regardless of access. Functions
inherited from base classes (also when named by a using-declaration), friends and the special members
that the compiler declares implicitly are *not* own functions.

Every list is a `constexpr` variable template whose value `v` is any object for which `v.size()` and
`std::string_view(v[i])` (resp. `fn_kind(v[i])`, `std::meta::operators(v[i])`) are constant
expressions — e.g. a `std::array` or a `std::span` over static storage.

| declaration | value |
|---|---|
| `template <class T> constexpr auto declared` | `label_of` of every own function of `T` |
| `template <class T> constexpr auto declared_kinds` | `kind_of` of every own function of `T` (parallel to `declared<T>`) |
| `template <class T> constexpr auto implicit` | `kind_of` of every special member function that the compiler declares implicitly for `T` and that is not deleted; in any order |
| `template <class T, prop P> constexpr auto with` | `label_of` of every own function of `T` that is **not a template** and has property `P` |
| `template <class T> constexpr auto operator_kinds` | for every own function of `T` that is an overloaded operator or a template of one (copy/move assignment included; conversion functions excluded): its `std::meta::operators` value |
| `template <std::meta::info NS> constexpr auto literal_suffixes` | `label_of` of every literal operator and literal operator template that is a direct member of the namespace reflected by `NS`; in any order |

```cpp
enum class prop {
    virtual_,       // virtual, whether or not the keyword is written
    pure_virtual,
    overrides,      // overrides a virtual function of a base class, whether or not marked `override`
    final_,         // marked `final`
    deleted,        // `= delete`
    defaulted,      // `= default`, on its first declaration or on an out-of-class definition
    user_provided,  // user-provided in the sense of the C++ standard
    explicit_,      // constructor or conversion function that is explicit (`explicit(cond)` with a true condition counts)
    noexcept_,      // has a non-throwing exception specification, written or implied
    const_, volatile_,       // const- / volatile-qualified member function
    lvalue_ref, rvalue_ref,  // `&`- / `&&`-qualified member function
    static_,        // static member function
};
```

A function with an explicit object parameter (`void f(this const T& self)`) has no cv- or ref-qualifier
and is not static.

## Per-class summaries

```cpp
struct dtor_info {
    bool user_declared, user_provided, is_virtual, is_deleted, is_noexcept;
    bool operator==(const dtor_info&) const = default;
};
template <class T> constexpr dtor_info destructor;      // describes T's destructor, also when it is implicitly declared

struct class_info {
    bool is_final, is_abstract, is_polymorphic;
    bool operator==(const class_info&) const = default;
};
template <class T> constexpr class_info class_summary;

enum class rule { of_zero, of_three, of_five, other };
template <class T> constexpr rule rule_of;
```

The `dtor_info` fields mean the same as the corresponding `prop` values (`is_deleted` also covers an
implicitly deleted destructor; `is_noexcept` is about the exception specification only, so it can be
`true` for a deleted destructor).

`rule_of<T>` looks at which of the five functions destructor, copy constructor, copy assignment, move
constructor, move assignment are declared by the user in `T` (`= default` and `= delete` count as
declared): none → `of_zero`; all five → `of_five`; exactly destructor + copy constructor + copy
assignment → `of_three`; anything else → `other`.

## Example

```cpp
struct Shape {
    virtual ~Shape() = default;
    virtual double area() const = 0;
    explicit Shape(int id) noexcept;
    template <class T> void visit(T&&);
    bool operator==(const Shape&) const = default;
};
// declared<Shape>                     : "<dtor>", "area", "<ctor>", "visit", "operator=="
// with<Shape, prop::virtual_>         : "<dtor>", "area"
// with<Shape, prop::defaulted>        : "<dtor>", "operator=="
// with<Shape, prop::noexcept_>        : "<dtor>", "<ctor>", "operator=="
// implicit<Shape>                     : copy_constructor, copy_assignment      (any order)
// operator_kinds<Shape>               : std::meta::op_equals_equals
// destructor<Shape>                   : {true, false, true, false, true}
// class_summary<Shape>                : {false, true, true}
// rule_of<Shape>                      : rule::other
```
