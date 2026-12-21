#include "solution.hpp"
#include <string>
using namespace std::meta;
constexpr auto U = access_context::unchecked();
consteval info member_named(info cls, std::string_view n) {
    for (info m : members_of(cls, U)) if (has_identifier(m) && identifier_of(m) == n) return m;
    throw "no such member";
}
consteval info ctor_with_params(std::size_t n) {
    for (info m : members_of(^^lib::Widget, U))
        if (is_constructor(m) && !is_copy_constructor(m) && !is_move_constructor(m) && parameters_of(m).size() == n) return m;
    throw "no ctor";
}
consteval info the_dtor() {
    for (info m : members_of(^^lib::Widget, U)) if (is_destructor(m)) return m;
    throw "no dtor";
}
consteval info helper_double() {
    for (info m : members_of(^^lib::detail, U))
        if (is_function(m) && return_type_of(m) == ^^double) return m;
    throw "no helper";
}
static_assert(sol::global_ns == ^^::);
static_assert(sol::ns_lib == ^^lib);
static_assert(sol::ns_v2 == ^^lib::v2);
static_assert(sol::ns_alias_d == (^^lib::d) && is_namespace_alias(sol::ns_alias_d));
static_assert(sol::type_widget == ^^lib::Widget);
static_assert(sol::alias_id == (^^lib::Id) && is_type_alias(sol::alias_id));
static_assert(sol::type_of_id == (^^unsigned long) && !is_type_alias(sol::type_of_id));
static_assert(sol::type_const_int_ref == ^^const int&);
static_assert(sol::type_fn == dealias(^^std::type_identity_t<int(double)>) && is_function_type(sol::type_fn));
static_assert(sol::tmpl_box == (^^lib::Box) && is_class_template(sol::tmpl_box));
static_assert(sol::spec_box_int == ^^lib::Box<int>);
static_assert(sol::alias_tmpl == (^^lib::BoxOf) && is_alias_template(sol::alias_tmpl));
static_assert(sol::var_tmpl == (^^lib::rank) && is_variable_template(sol::var_tmpl));
static_assert(sol::var_tmpl_spec == (^^lib::rank<long>) && is_variable(sol::var_tmpl_spec));
static_assert(sol::concept_small == (^^lib::Small) && is_concept(sol::concept_small));
static_assert(sol::fn_tmpl == (^^lib::twice) && is_function_template(sol::fn_tmpl));
static_assert(sol::fn_tmpl_spec == (^^lib::twice<char>) && is_function(sol::fn_tmpl_spec));
static_assert(sol::enum_color == ^^lib::Color);
static_assert(sol::enumerator_green == (^^lib::Color::green) && is_enumerator(sol::enumerator_green));
static_assert(sol::var_counter == (^^lib::counter) && is_variable(sol::var_counter));
static_assert(sol::fn_free == ^^lib::free_fn);
static_assert(sol::fn_helper_double == helper_double());
static_assert(sol::mem_id == ^^lib::Widget::id);
static_assert(sol::mem_count == ^^lib::Widget::count);
static_assert(sol::mem_flags == (^^lib::Widget::flags) && is_bit_field(sol::mem_flags));
static_assert(sol::mem_secret == member_named(^^lib::Widget, "secret"));
static_assert(sol::mem_mode == ^^lib::Widget::Mode);
static_assert(sol::mem_handle == (^^lib::Widget::handle) && is_type_alias(sol::mem_handle));
static_assert(sol::memfn_draw == ^^lib::Widget::draw);
static_assert(sol::memfn_plus == ^^lib::Widget::operator+);
static_assert(sol::memfn_conv == (^^lib::Widget::operator bool) && is_conversion_function(sol::memfn_conv));
static_assert(sol::memfn_tmpl == (^^lib::Widget::as) && is_function_template(sol::memfn_tmpl));
static_assert(sol::ctor_default == ctor_with_params(0) && is_default_constructor(sol::ctor_default));
static_assert(sol::ctor_int == ctor_with_params(1));
static_assert(sol::dtor == the_dtor());
struct HasVT { using value_type = const char*; };
static_assert(dealias(sol::value_type_of<std::vector<int>>) == ^^int);
static_assert(dealias(sol::value_type_of<HasVT>) == ^^const char*);
static_assert(dealias(sol::value_type_of<std::string>) == ^^char);
int main() {}
