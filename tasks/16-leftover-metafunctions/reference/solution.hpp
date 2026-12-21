#pragma once
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <vector>

namespace sol {
using std::meta::info;

// --- type reports ------------------------------------------------------------------------------
consteval std::string category(info t) {
    std::string s;
    if (is_arithmetic_type(t)) s += 'A';
    if (is_fundamental_type(t)) s += 'F';
    if (is_scalar_type(t)) s += 'S';
    if (is_compound_type(t)) s += 'C';
    if (is_unsigned_type(t)) s += 'U';
    return s;
}

consteval std::string triviality(info t) {
    std::string s;
    s += is_trivially_default_constructible_type(t) ? 'D' : '-';
    s += is_trivially_copy_constructible_type(t) ? 'C' : '-';
    s += is_trivially_move_constructible_type(t) ? 'M' : '-';
    s += is_trivially_copy_assignable_type(t) ? 'A' : '-';
    s += is_trivially_move_assignable_type(t) ? 'V' : '-';
    s += is_trivially_destructible_type(t) ? 'X' : '-';
    s += is_implicit_lifetime_type(t) ? 'I' : '-';
    return s;
}

// --- type transformations ----------------------------------------------------------------------
struct forms {
    info c, v, cv, no_v, lref, rref;
};
consteval forms forms_of(info t) {
    return {add_const(t), add_volatile(t), add_cv(t), remove_volatile(t), add_lvalue_reference(t), add_rvalue_reference(t)};
}

consteval info flip_sign(info t) {
    if (!is_type(t)) return info{};
    bool is_enum = is_enum_type(t);
    if (!is_enum && (!is_integral_type(t) || remove_cv(t) == ^^bool)) return info{};
    return is_unsigned_type(is_enum ? underlying_type(t) : t) ? make_signed(t) : make_unsigned(t);
}

consteval info common_ref(std::vector<info> v) {
    if (v.empty() || !can_substitute(^^std::common_reference_t, v)) return info{};
    return common_reference(v);
}

consteval info stored_type(info t) { return unwrap_ref_decay(t); }

// --- operations --------------------------------------------------------------------------------
consteval info apply_type(info f, info tuple) { return is_applicable_type(f, tuple) ? apply_result(f, tuple) : info{}; }
consteval bool apply_nothrow(info f, info tuple) { return is_nothrow_applicable_type(f, tuple); }

consteval std::string invocation(info f, info ret, std::vector<info> args) {
    std::string s;
    s += is_invocable_r_type(ret, f, args) ? 'R' : '-';
    s += is_nothrow_invocable_type(f, args) ? 'N' : '-';
    return s;
}

consteval std::vector<std::string> conversion_matrix(std::vector<info> types) {
    std::vector<std::string> rows;
    for (info from : types) {
        std::string row;
        for (info to : types)
            row += is_nothrow_convertible_type(from, to) ? 'N' : is_convertible_type(from, to) ? 'c' : '.';
        rows.push_back(row);
    }
    return rows;
}

consteval char assign_kind(info target, info source) {
    return is_trivially_assignable_type(target, source)   ? 'T'
           : is_nothrow_assignable_type(target, source)   ? 'N'
           : is_assignable_type(target, source)           ? 'a'
                                                          : '-';
}
consteval char construct_kind(info t, std::vector<info> args) {
    return is_trivially_constructible_type(t, args)   ? 'T'
           : is_nothrow_constructible_type(t, args)   ? 'N'
           : is_constructible_type(t, args)           ? 'c'
                                                      : '-';
}
consteval char swap_kind(info a, info b) {
    return is_nothrow_swappable_with_type(a, b) ? 'N' : is_swappable_with_type(a, b) ? 's' : '-';
}

consteval std::string temporary_binding(info ref, info src) {
    std::string s;
    s += reference_constructs_from_temporary(ref, src) ? 'D' : '-';
    s += reference_converts_from_temporary(ref, src) ? 'C' : '-';
    return s;
}

consteval std::vector<info> interconvertible_bases(info cls) {
    std::vector<info> out;
    for (info b : bases_of(cls, std::meta::access_context::unchecked()))
        if (is_pointer_interconvertible_base_of_type(type_of(b), cls)) out.push_back(type_of(b));
    return out;
}

// --- entities ----------------------------------------------------------------------------------
consteval std::string home_of(info r) {
    std::string s;
    s += is_annotation(r) ? 'A' : is_class_member(r) ? 'C' : is_namespace_member(r) ? 'N' : '-';
    s += has_linkage(r) ? 'L' : '-';
    return s;
}

consteval std::string access_summary(info cls, std::meta::access_context ctx) {
    std::string s;
    if (has_inaccessible_bases(cls, ctx)) s += 'B';
    if (has_inaccessible_nonstatic_data_members(cls, ctx)) s += 'M';
    if (ctx.designating_class() != info{}) {
        s += '@';
        s += identifier_of(ctx.designating_class());
    }
    return s;
}

consteval std::vector<std::string_view> private_names(info cls) {
    std::vector<std::string_view> out;
    for (info m : members_of(cls, std::meta::access_context::unchecked()))
        if (is_private(m) && has_identifier(m)) out.push_back(identifier_of(m));
    return out;
}

consteval std::size_t assignment_count(info cls) {
    std::size_t n = 0;
    for (info m : members_of(cls, std::meta::access_context::unchecked()))
        if (is_assignment(m)) ++n;
    return n;
}

consteval std::u8string op_tag(info fn) {
    using namespace std::meta;
    if (!is_operator_function(fn)) return {};
    operators op = operator_of(fn);
    char8_t c = u8'x';
    switch (op) {
        case op_equals_equals: case op_exclamation_equals: case op_less: case op_greater:
        case op_less_equals: case op_greater_equals: case op_spaceship:
            c = u8'c'; break;
        case op_equals: case op_plus_equals: case op_minus_equals: case op_star_equals: case op_slash_equals:
        case op_percent_equals: case op_caret_equals: case op_ampersand_equals: case op_pipe_equals:
        case op_less_less_equals: case op_greater_greater_equals:
            c = u8'a'; break;
        case op_plus_plus: case op_minus_minus:
            c = u8's'; break;
        case op_exclamation: case op_ampersand_ampersand: case op_pipe_pipe:
            c = u8'l'; break;
        case op_plus: case op_minus: case op_star: case op_slash: case op_percent: case op_caret:
        case op_ampersand: case op_pipe: case op_tilde: case op_less_less: case op_greater_greater:
            c = u8'm'; break;
        default: break;
    }
    std::u8string s{c, u8':'};
    s += u8symbol_of(op);
    return s;
}

// --- where am I --------------------------------------------------------------------------------
// The default arguments are evaluated at the call site.
consteval info class_here(info c = std::meta::current_class()) { return c; }
consteval info namespace_here(info n = std::meta::current_namespace()) { return n; }

// --- strings and layout ------------------------------------------------------------------------
struct shown {
    std::string_view text;
    std::u8string_view u8text;
};
consteval shown show(info r) { return {display_string_of(r), u8display_string_of(r)}; }

consteval info joined_names(info cls) {
    std::string s;
    for (info m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked())) {
        if (!has_identifier(m)) continue;
        if (!s.empty()) s += ',';
        s += identifier_of(m);
    }
    return std::meta::reflect_constant_string(s);
}

consteval std::meta::member_offset end_of(info member) {
    std::meta::member_offset o = offset_of(member);
    std::ptrdiff_t bits = o.total_bits() + static_cast<std::ptrdiff_t>(bit_size_of(member));
    return std::meta::member_offset{bits / 8, bits % 8};
}
}  // namespace sol
