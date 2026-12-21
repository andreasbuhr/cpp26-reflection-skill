# Task: scopes, names, linkage and storage

Write `solution.hpp` (self-contained, standard library only, no macros). Everything goes in
`namespace sol` and must be implemented with C++26 reflection, generically: a hidden test calls
it with reflections of its own namespaces, classes, templates, functions and variables, mostly
inside `static_assert`, partly at run time.

Every function below is `consteval`, takes reflections (`std::meta::info`) and **must never make
the program ill-formed, whatever reflection it is given**, unless stated otherwise. All returned
`std::string_view`s must stay valid at run time (the test stores them in `constexpr` variables
and reads them in `main`).

## Names

```cpp
consteval std::string_view   name_of(std::meta::info r);
consteval std::u8string_view u8name_of(std::meta::info r);   // same, UTF-8
consteval std::string_view   label_of(std::meta::info r);
consteval std::string_view   qualified_name(std::meta::info r);
```

`name_of` / `u8name_of`: the identifier of what `r` represents if it has one, otherwise an empty
string (e.g. for `^^int`, the null reflection, a value, an operator function, a constructor,
a template specialization such as `Crate<int>`, a lambda's closure type, an unnamed bit-field,
the global namespace). A literal operator `operator""_kg` has the identifier `_kg`.

`label_of`: a printable name for everything. The first matching rule wins:

| `r` represents | result |
|---|---|
| something that has an identifier | that identifier |
| a specialization of a template (class, function, variable, alias or member template) | `label_of` of that template, e.g. `Crate` for `Crate<int>` |
| the global namespace | `::` |
| any other namespace without identifier | `(anonymous)` |
| a constructor or constructor template | `(constructor)` |
| a destructor | `(destructor)` |
| a conversion function or conversion function template | `(conversion)` |
| an operator function or operator function template | `operator` immediately followed by the operator's symbol: `operator+`, `operator()`, `operator[]`, `operator==`, `operator<<` |
| anything else (unnamed class/union/enum, closure type, unnamed bit-field, null reflection ...) | `(unnamed)` |

`qualified_name(r)`: `r` represents the global namespace, or a namespace, namespace alias, type
alias, class, enumeration, enumerator, variable, function, template, data member, bit-field or a
specialization, declared in any scope. The result is the `label_of` of every enclosing scope,
outermost first, then `label_of(r)`, joined by `::`, with these rules:

- the global namespace contributes nothing (`shop::total`, never `::shop::total`), but
  `qualified_name(^^::)` itself is `::`;
- inline namespaces and unnamed namespaces are scopes like any other:
  `shop::v2::stock`, `shop::(anonymous)::ledger`;
- an alias is named where the alias is declared (`shop::wh`, `shop::Sku2`), not where its target is;
- an *unscoped* enumeration contributes nothing to the names of its enumerators
  (`shop::red`, `shop::Till::idle`); a scoped one does (`shop::Size::small`);
  the enumeration itself is `shop::Tint`;
- specializations appear under their template's name, without arguments, also as scopes:
  `shop::Crate` for `Crate<int>`, `shop::Crate::Lid::z` for `Crate<long>::Lid::z`;
- functions are scopes of their local entities: `shop::make::Local::n` for the member
  `n` of the local class `Local` of function `shop::make`, and `f::x` for a local variable;
- a function or variable with C language linkage (`extern "C"`) belongs to no scope at all:
  its qualified name is just its name, in whichever namespace it was declared.

Examples: `shop::Till::operator[]`, `shop::Till::(constructor)`, `shop::Till::(unnamed)` (an
unnamed bit-field or unnamed member class of `Till`), `shop::(unnamed)::operator()` (call
operator of a lambda defined at namespace scope in `shop`).

## Classification

```cpp
consteval std::string_view kind_of(std::meta::info r);
consteval std::string_view storage_of(std::meta::info r);
consteval std::string_view linkage_of(std::meta::info r);
consteval unsigned         line_of(std::meta::info r);
```

`kind_of` returns exactly one of these strings; the first matching row wins:

| result | `r` is |
|---|---|
| `null` | the null reflection `std::meta::info{}` |
| `namespace-alias` | a namespace alias |
| `namespace` | a namespace (global, named, inline or unnamed) |
| `type-alias` | a type alias (`using`/`typedef`, member or not, also a specialization of an alias template such as `CrateOf<int>`) |
| `enum` | an enumeration type |
| `union` | a union type |
| `class` | any other class type (struct/class, closure type, class template specialization, possibly cv-qualified) |
| `type` | any other type (`int`, `Till*`, `Till&`, `int(double)` ...) |
| `class-template`, `function-template`, `variable-template`, `alias-template`, `concept` | a template of that sort (member templates, constructor/operator templates are function templates) |
| `enumerator` | an enumerator |
| `structured-binding` | a structured binding |
| `data-member` | a non-static data member, including a named bit-field |
| `unnamed-bit-field` | an unnamed bit-field |
| `variable` | a variable: namespace-scope, local, static data member, reference, specialization of a variable template |
| `function` | a function: free, member, static member, constructor, destructor, operator, conversion, specialization of a function template |
| `parameter` | a function parameter |
| `base` | a direct base class relationship |
| `data-member-spec` | a data member description (the reflections used to describe the members of a class that is to be generated) |
| `object` | an object that is not a variable (e.g. the object a variable names, or a class-type constant) |
| `value` | a value (e.g. the constant `42` or an enumeration value) |

`storage_of`: `static`, `thread` or `automatic` for a variable or object with that storage
duration, `none` for everything else (types, functions, non-static data members, values, null ...).

`linkage_of`: `c` if `r` is a function or variable with C language linkage; otherwise `internal`,
`module` or `external` if the name of the entity has that linkage; otherwise `none`
(local variables and local classes, non-static data members, enumerators, values, null ...).

`line_of`: the source line of the declaration of the entity (tested only with entities declared
exactly once).

## Scopes

```cpp
consteval std::meta::info resolve(std::meta::info r);
consteval bool is_inside(std::meta::info a, std::meta::info scope);
consteval std::vector<std::string_view> names_in(std::meta::info ns, std::string_view kind);
template <std::meta::info NS> constexpr /* array-like */ function_names;
consteval std::meta::info enclosing_namespace(/* see below */);
consteval std::meta::info enclosing_class(/* see below */);
consteval std::meta::info enclosing_function(/* see below */);
```

- `resolve(r)`: if `r` is a namespace alias or type alias (also an alias of an alias), the
  namespace or type it finally denotes; any other `r` is returned unchanged.
- `is_inside(a, scope)`: whether `a` is declared directly or transitively inside `scope`
  (a namespace, class, enumeration or function; an alias given as `scope` means its target).
  Nothing is inside itself. `a` itself is never replaced by its target: an alias is inside the
  scope where the alias is declared. Enumerators are inside their enumeration (scoped or not) and
  everything that encloses it; members of `Crate<int>` are inside `Crate<int>` but not inside
  `Crate<long>`. Things without an enclosing scope (`^^int`, the global namespace, `extern "C"`
  functions) are inside nothing.
- `names_in(ns, kind)`: `ns` is a namespace or namespace alias. Returns `label_of(m)` for every
  direct member `m` of that namespace with `kind_of(m) == kind`, sorted ascending by plain
  `std::string_view` comparison. One entry per entity: a namespace that is opened several times
  is one namespace with all its members, a function declared twice is one function, two overloads
  are two entries with the same name. Members of nested namespaces (also inline or unnamed ones)
  are not direct members; the nested namespace itself is (kind `namespace`).
- `function_names<NS>`: the result of `names_in(NS, "function")` as a `constexpr` object usable
  at run time, with `size()`, `operator[]` and `begin()`/`end()`, whose elements are
  `std::string_view`s (e.g. a `std::array<std::string_view, N>`).
- `enclosing_namespace()`, `enclosing_class()`, `enclosing_function()` are **called with no
  arguments** (the parameter list is yours to design) and describe the place where the call is
  written: the innermost namespace, class or function enclosing the call expression. If the call
  is not inside any class (resp. function), the result is the null reflection. A member function
  body is inside the function, inside its class, and so on outwards; a member function of a local
  class is the innermost function there; the body of a lambda is inside the lambda's call
  operator. They are only called from non-template code, e.g.

```cpp
namespace yard { struct Gate {
    static constexpr std::meta::info f = sol::enclosing_function();   // null reflection
    void swing() {
        static_assert(sol::enclosing_function()  == ^^swing);
        static_assert(sol::enclosing_class()     == ^^Gate);
        static_assert(sol::enclosing_namespace() == ^^yard);
    }
}; }
```

Other examples:

```cpp
static_assert(sol::qualified_name(^^shop::Crate<long>::Lid::z) == "shop::Crate::Lid::z");
static_assert(sol::kind_of(^^shop::wh) == "namespace-alias");
static_assert(sol::names_in(^^shop::wh, "function") == std::vector<std::string_view>{"clean", "feed", "feed"});
```
