# Task: name every entity with a reflection

`entities.hpp` (given, do not modify) declares a small library. Write `solution.hpp` that
includes it and defines, in `namespace sol`, one `inline constexpr std::meta::info` variable
per row below, each holding a C++26 reflection of exactly the entity described.

| variable | must represent |
|---|---|
| `global_ns` | the global namespace |
| `ns_lib` | namespace `lib` |
| `ns_v2` | the inline namespace `lib::v2` |
| `ns_alias_d` | the namespace alias `lib::d` itself (not the namespace it names) |
| `type_widget` | class `lib::Widget` |
| `alias_id` | the type alias `lib::Id` itself |
| `type_of_id` | the type that `lib::Id` names |
| `type_const_int_ref` | the type `const int&` |
| `type_fn` | the function type `int(double)` |
| `tmpl_box` | class template `lib::Box` |
| `spec_box_int` | the specialization `lib::Box<int>` |
| `alias_tmpl` | alias template `lib::BoxOf` |
| `var_tmpl` | variable template `lib::rank` |
| `var_tmpl_spec` | the variable `lib::rank<long>` |
| `concept_small` | concept `lib::Small` |
| `fn_tmpl` | function template `lib::twice` |
| `fn_tmpl_spec` | the function `lib::twice<char>` |
| `enum_color` | enumeration `lib::Color` |
| `enumerator_green` | enumerator `lib::Color::green` |
| `var_counter` | variable `lib::counter` |
| `fn_free` | function `lib::free_fn` |
| `fn_helper_double` | the overload `double lib::detail::helper(double)` |
| `mem_id` | non-static data member `Widget::id` |
| `mem_count` | static data member `Widget::count` |
| `mem_flags` | bit-field `Widget::flags` |
| `mem_secret` | private data member `Widget::secret` |
| `mem_mode` | nested enumeration `Widget::Mode` |
| `mem_handle` | member type alias `Widget::handle` itself |
| `memfn_draw` | member function `Widget::draw` |
| `memfn_plus` | `Widget::operator+` |
| `memfn_conv` | the conversion function to `bool` |
| `memfn_tmpl` | member function template `Widget::as` |
| `ctor_default` | the default constructor of `Widget` |
| `ctor_int` | the constructor `Widget(int)` |
| `dtor` | the destructor of `Widget` |

Also define in `namespace sol`:

```cpp
// reflection of the type that T::value_type names, e.g. value_type_of<std::vector<int>> == ^^int
template <class T> constexpr std::meta::info value_type_of = /* ... */;
```

Use the reflection operator directly wherever the language allows it; use `<meta>` library
functions only where it does not. `solution.hpp` must compile on its own.
