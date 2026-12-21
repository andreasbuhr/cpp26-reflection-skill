#pragma once
#include <algorithm>
#include <array>
#include <meta>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sol {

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

enum class prop {
    virtual_, pure_virtual, overrides, final_,
    deleted, defaulted, user_provided,
    explicit_, noexcept_,
    const_, volatile_, lvalue_ref, rvalue_ref,
    static_,
};

consteval fn_kind kind_of(std::meta::info r) {
    using namespace std::meta;
    using enum fn_kind;
    if (is_constructor_template(r)) return constructor_template;
    if (is_conversion_function_template(r)) return conversion_function_template;
    if (is_operator_function_template(r)) return operator_function_template;
    if (is_literal_operator_template(r)) return literal_operator_template;
    if (is_function_template(r)) return function_template;
    if (!is_function(r)) return not_a_function;
    if (is_default_constructor(r)) return default_constructor;
    if (is_copy_constructor(r)) return copy_constructor;
    if (is_move_constructor(r)) return move_constructor;
    if (is_constructor(r)) return other_constructor;
    if (is_destructor(r)) return destructor;
    if (is_copy_assignment(r)) return copy_assignment;
    if (is_move_assignment(r)) return move_assignment;
    if (is_conversion_function(r)) return conversion_function;
    if (is_operator_function(r)) return operator_function;
    if (is_literal_operator(r)) return literal_operator;
    return function;
}

consteval std::string_view label_of(std::meta::info r) {
    using namespace std::meta;
    using enum fn_kind;
    switch (kind_of(r)) {
        case default_constructor: return "<default-ctor>";
        case copy_constructor: return "<copy-ctor>";
        case move_constructor: return "<move-ctor>";
        case other_constructor: return "<ctor>";
        case constructor_template: return "<ctor-template>";
        case destructor: return "<dtor>";
        case conversion_function: return "<conversion>";
        case conversion_function_template: return "<conversion-template>";
        case copy_assignment: case move_assignment: case operator_function: case operator_function_template:
            return std::define_static_string(std::string("operator") + std::string(symbol_of(operator_of(r))));
        case not_a_function: return "";
        default: return identifier_of(r);
    }
}

namespace detail {
consteval std::vector<std::meta::info> all_functions(std::meta::info cls) {
    using namespace std::meta;
    std::vector<info> out;
    for (info m : members_of(cls, access_context::unchecked()))
        if (is_function(m) || is_function_template(m)) out.push_back(m);
    return out;
}
// user-declared member functions and member function templates, in declaration order
consteval std::vector<std::meta::info> own(std::meta::info cls) {
    using namespace std::meta;
    std::vector<info> out;
    for (info m : all_functions(cls))
        if (is_function_template(m) || is_user_declared(m)) out.push_back(m);
    return out;
}
consteval bool has(std::meta::info f, prop p) {
    using namespace std::meta;
    switch (p) {
        case prop::virtual_: return is_virtual(f);
        case prop::pure_virtual: return is_pure_virtual(f);
        case prop::overrides: return is_override(f);
        case prop::final_: return is_final(f);
        case prop::deleted: return is_deleted(f);
        case prop::defaulted: return is_defaulted(f);
        case prop::user_provided: return is_user_provided(f);
        case prop::explicit_: return is_explicit(f);
        case prop::noexcept_: return is_noexcept(f);
        case prop::const_: return is_const(f);
        case prop::volatile_: return is_volatile(f);
        case prop::lvalue_ref: return is_lvalue_reference_qualified(f);
        case prop::rvalue_ref: return is_rvalue_reference_qualified(f);
        case prop::static_: return is_static_member(f);
    }
    return false;
}
consteval std::span<const char* const> labels(const std::vector<std::meta::info>& fs) {
    std::vector<const char*> out;
    for (auto f : fs) out.push_back(std::define_static_string(label_of(f)));
    return std::define_static_array(out);
}
consteval std::meta::info find_special(std::meta::info cls, fn_kind k) {
    for (auto m : all_functions(cls))
        if (kind_of(m) == k) return m;
    return {};
}
}  // namespace detail

template <class T> constexpr auto declared = detail::labels(detail::own(^^T));
template <class T> constexpr auto declared_kinds =
    std::define_static_array(detail::own(^^T) | std::views::transform(kind_of));
template <class T> constexpr auto implicit = [] consteval {
    std::vector<fn_kind> v;
    for (auto m : detail::all_functions(^^T))
        if (std::meta::is_function(m) && !std::meta::is_user_declared(m) && !std::meta::is_deleted(m))
            v.push_back(kind_of(m));
    return std::define_static_array(v);
}();
template <class T, prop P> constexpr auto with = [] consteval {
    std::vector<std::meta::info> v;
    for (auto m : detail::own(^^T))
        if (std::meta::is_function(m) && detail::has(m, P)) v.push_back(m);
    return detail::labels(v);
}();
template <class T> constexpr auto operator_kinds = [] consteval {
    std::vector<std::meta::operators> v;
    for (auto m : detail::own(^^T))
        if (std::meta::is_operator_function(m) || std::meta::is_operator_function_template(m))
            v.push_back(std::meta::operator_of(m));
    return std::define_static_array(v);
}();
template <std::meta::info NS> constexpr auto literal_suffixes = [] consteval {
    std::vector<std::meta::info> v;
    for (auto m : members_of(NS, std::meta::access_context::unchecked()))
        if (std::meta::is_literal_operator(m) || std::meta::is_literal_operator_template(m)) v.push_back(m);
    return detail::labels(v);
}();

struct dtor_info {
    bool user_declared, user_provided, is_virtual, is_deleted, is_noexcept;
    bool operator==(const dtor_info&) const = default;
};
template <class T> constexpr dtor_info destructor = [] consteval {
    using namespace std::meta;
    info d = detail::find_special(^^T, fn_kind::destructor);
    return dtor_info{is_user_declared(d), is_user_provided(d), is_virtual(d), is_deleted(d), is_noexcept(d)};
}();

struct class_info {
    bool is_final, is_abstract, is_polymorphic;
    bool operator==(const class_info&) const = default;
};
template <class T> constexpr class_info class_summary{
    std::meta::is_final(^^T), std::meta::is_abstract_type(^^T), std::meta::is_polymorphic_type(^^T)};

enum class rule { of_zero, of_three, of_five, other };
template <class T> constexpr rule rule_of = [] consteval {
    using namespace std::meta;
    auto ud = [](fn_kind k) {
        info m = detail::find_special(^^T, k);
        return m != info{} && is_user_declared(m);
    };
    bool d = ud(fn_kind::destructor), cc = ud(fn_kind::copy_constructor), ca = ud(fn_kind::copy_assignment);
    bool mc = ud(fn_kind::move_constructor), ma = ud(fn_kind::move_assignment);
    if (!d && !cc && !ca && !mc && !ma) return rule::of_zero;
    if (d && cc && ca && mc && ma) return rule::of_five;
    if (d && cc && ca && !mc && !ma) return rule::of_three;
    return rule::other;
}();

}  // namespace sol
