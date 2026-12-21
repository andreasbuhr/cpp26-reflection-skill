#pragma once
#include "entities.hpp"
#include <meta>

namespace sol {
namespace impl {
constexpr auto U = std::meta::access_context::unchecked();
consteval std::meta::info pick(std::meta::info scope, auto pred) {
    for (std::meta::info m : members_of(scope, U)) if (pred(m)) return m;
    throw "not found";
}
}
inline constexpr std::meta::info global_ns = ^^::;
inline constexpr std::meta::info ns_lib = ^^lib;
inline constexpr std::meta::info ns_v2 = ^^lib::v2;
inline constexpr std::meta::info ns_alias_d = ^^lib::d;
inline constexpr std::meta::info type_widget = ^^lib::Widget;
inline constexpr std::meta::info alias_id = ^^lib::Id;
inline constexpr std::meta::info type_of_id = dealias(^^lib::Id);
inline constexpr std::meta::info type_const_int_ref = ^^const int&;
inline constexpr std::meta::info type_fn = ^^int(double);
inline constexpr std::meta::info tmpl_box = ^^lib::Box;
inline constexpr std::meta::info spec_box_int = ^^lib::Box<int>;
inline constexpr std::meta::info alias_tmpl = ^^lib::BoxOf;
inline constexpr std::meta::info var_tmpl = ^^lib::rank;
inline constexpr std::meta::info var_tmpl_spec = ^^lib::rank<long>;
inline constexpr std::meta::info concept_small = ^^lib::Small;
inline constexpr std::meta::info fn_tmpl = ^^lib::twice;
inline constexpr std::meta::info fn_tmpl_spec = ^^lib::twice<char>;
inline constexpr std::meta::info enum_color = ^^lib::Color;
inline constexpr std::meta::info enumerator_green = ^^lib::Color::green;
inline constexpr std::meta::info var_counter = ^^lib::counter;
inline constexpr std::meta::info fn_free = ^^lib::free_fn;
// ^^ cannot name an overload set: select the overload through its type
inline constexpr std::meta::info fn_helper_double =
    std::meta::reflect_function(*static_cast<double (*)(double)>(lib::detail::helper));
inline constexpr std::meta::info mem_id = ^^lib::Widget::id;
inline constexpr std::meta::info mem_count = ^^lib::Widget::count;
inline constexpr std::meta::info mem_flags = ^^lib::Widget::flags;
// ^^ is access-checked: private members only via members_of + unchecked context
inline constexpr std::meta::info mem_secret = impl::pick(^^lib::Widget, [](std::meta::info m) {
    return has_identifier(m) && identifier_of(m) == "secret"; });
inline constexpr std::meta::info mem_mode = ^^lib::Widget::Mode;
inline constexpr std::meta::info mem_handle = ^^lib::Widget::handle;
inline constexpr std::meta::info memfn_draw = ^^lib::Widget::draw;
inline constexpr std::meta::info memfn_plus = ^^lib::Widget::operator+;
inline constexpr std::meta::info memfn_conv = ^^lib::Widget::operator bool;
inline constexpr std::meta::info memfn_tmpl = ^^lib::Widget::as;
// constructors and destructors cannot be named by ^^
inline constexpr std::meta::info ctor_default = impl::pick(^^lib::Widget, std::meta::is_default_constructor);
inline constexpr std::meta::info ctor_int = impl::pick(^^lib::Widget, [](std::meta::info m) {
    return is_constructor(m) && parameters_of(m).size() == 1 && type_of(parameters_of(m)[0]) == ^^int; });
inline constexpr std::meta::info dtor = impl::pick(^^lib::Widget, std::meta::is_destructor);

template <class T> constexpr std::meta::info value_type_of = dealias(^^typename T::value_type);
}  // namespace sol
