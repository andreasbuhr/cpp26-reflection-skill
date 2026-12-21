#pragma once
#include <array>
#include <cstddef>
#include <functional>
#include <meta>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

namespace sol {
using std::meta::info;

// --- classification ------------------------------------------------------------------------
consteval std::string_view classify(info r) {
    if (!is_type(r)) return "not-a-type";  // every *_type function throws for a non-type
    if (is_void_type(r)) return "void";
    if (is_null_pointer_type(r)) return "nullptr";
    if (is_integral_type(r)) return "integral";
    if (is_floating_point_type(r)) return "floating";
    if (is_array_type(r)) return "array";
    if (is_pointer_type(r)) return "pointer";
    if (is_lvalue_reference_type(r)) return "lvalue-reference";
    if (is_rvalue_reference_type(r)) return "rvalue-reference";
    if (is_member_object_pointer_type(r)) return "member-object-pointer";
    if (is_member_function_pointer_type(r)) return "member-function-pointer";
    if (is_scoped_enum_type(r)) return "scoped-enum";
    if (is_enum_type(r)) return "enum";
    if (is_union_type(r)) return "union";
    if (is_class_type(r)) return "class";
    if (is_function_type(r)) return "function";
    if (is_reflection_type(r)) return "reflection";
    return "other";
}

consteval bool is_wire_safe(info r) {
    return is_type(r) && is_object_type(r) && !is_pointer_type(r) && !is_member_pointer_type(r) &&
           !is_null_pointer_type(r) && is_trivially_copyable_type(r) && is_standard_layout_type(r) &&
           has_unique_object_representations(r);
}

consteval std::string properties(info r) {
    if (!is_type(r)) return "?";
    std::string s;
    if (is_aggregate_type(r)) s += 'A';
    if (is_final_type(r)) s += 'F';
    if (is_polymorphic_type(r)) s += 'P';
    if (is_abstract_type(r)) s += 'B';
    if (is_empty_type(r)) s += 'E';
    if (has_virtual_destructor(r)) s += 'V';
    if (is_structural_type(r)) s += 'S';
    if (is_trivially_copyable_type(r)) s += 'T';
    if (is_standard_layout_type(r)) s += 'L';
    return s;
}

consteval std::string_view relation(info a, info b) {
    if (!is_type(a) || !is_type(b)) return "not-types";
    if (is_same_type(a, b)) return "same";
    if (is_virtual_base_of_type(a, b)) return "virtual-base";
    if (is_base_of_type(a, b)) return "base";
    if (is_base_of_type(b, a)) return "derived";
    if (is_layout_compatible_type(a, b)) return "layout-compatible";
    if (is_convertible_type(a, b)) return "convertible";
    return "unrelated";
}

consteval std::string capabilities(info t) {
    auto pick = [](bool can, bool nothrow, char c) -> char {
        return !can ? '-' : nothrow ? static_cast<char>(c - 'a' + 'A') : c;
    };
    std::string s;
    s += pick(is_default_constructible_type(t), is_nothrow_default_constructible_type(t), 'd');
    s += pick(is_copy_constructible_type(t), is_nothrow_copy_constructible_type(t), 'c');
    s += pick(is_move_constructible_type(t), is_nothrow_move_constructible_type(t), 'm');
    s += pick(is_copy_assignable_type(t), is_nothrow_copy_assignable_type(t), 'a');
    s += pick(is_move_assignable_type(t), is_nothrow_move_assignable_type(t), 'v');
    s += pick(is_swappable_type(t), is_nothrow_swappable_type(t), 's');
    s += pick(is_destructible_type(t), is_nothrow_destructible_type(t), 'x');
    return s;
}

// --- structure -----------------------------------------------------------------------------
struct peeled {
    std::meta::info core;
    std::size_t pointers = 0;
    std::size_t extents = 0;
    std::size_t consts = 0;
    bool reference = false;
};

consteval peeled peel(info t) {
    peeled p{};
    if (is_reference_type(t)) {
        p.reference = true;
        t = remove_reference(t);
    }
    for (;;) {
        if (is_array_type(t)) {
            p.extents += rank(t);
            t = remove_all_extents(t);  // keeps the cv-qualification of the element type
        }
        if (is_const_type(t)) ++p.consts;
        t = remove_cv(t);
        if (!is_pointer_type(t)) break;
        ++p.pointers;
        t = remove_pointer(t);
    }
    p.core = t;
    return p;
}

consteval std::string describe(info t) {
    if (is_array_type(t)) {
        std::string n = is_bounded_array_type(t) ? std::to_string(extent(t)) : std::string{};
        return "array[" + n + "] of " + describe(remove_extent(t));
    }
    if (is_const_type(t) || is_volatile_type(t)) {
        std::string q = is_const_type(t) ? "const " : "";
        if (is_volatile_type(t)) q += "volatile ";
        return q + describe(remove_cv(t));
    }
    if (is_pointer_type(t)) return "pointer to " + describe(remove_pointer(t));
    if (is_lvalue_reference_type(t)) return "lvalue reference to " + describe(remove_reference(t));
    if (is_rvalue_reference_type(t)) return "rvalue reference to " + describe(remove_reference(t));
    if (is_void_type(t)) return "void";
    if (is_null_pointer_type(t)) return "nullptr_t";
    if (is_same_type(t, ^^bool)) return "bool";
    if (is_integral_type(t)) return (is_signed_type(t) ? "i" : "u") + std::to_string(size_of(t) * 8);
    if (is_floating_point_type(t)) return "f" + std::to_string(size_of(t) * 8);
    if (is_enum_type(t)) return "enum " + std::string(identifier_of(dealias(t)));
    if (is_union_type(t)) return "union " + std::string(identifier_of(dealias(t)));
    if (is_class_type(t)) return "class " + std::string(identifier_of(dealias(t)));
    if (is_function_type(t)) return "function";
    if (is_member_object_pointer_type(t)) return "member object pointer";
    if (is_member_function_pointer_type(t)) return "member function pointer";
    return "reflection";
}

consteval info storage_type(info t) {
    t = remove_cvref(t);
    if (has_template_arguments(t) && template_of(t) == ^^std::reference_wrapper) return unwrap_reference(t);
    if (is_bounded_array_type(t))
        return substitute(^^std::array, {storage_type(remove_extent(t)), std::meta::reflect_constant(extent(t))});
    if (is_unbounded_array_type(t)) return add_pointer(storage_type(remove_extent(t)));
    if (is_function_type(t)) return add_pointer(t);
    if (is_enum_type(t)) return underlying_type(t);
    return t;
}

// --- lists of types ------------------------------------------------------------------------
consteval std::vector<info> canonical_order(std::vector<info> v) {
    std::vector<info> out;
    for (info r : v) {
        if (!is_type(r)) continue;
        r = dealias(r);
        std::size_t i = 0;
        while (i < out.size() && type_order(out[i], r) < 0) ++i;
        if (i < out.size() && out[i] == r) continue;
        out.insert(out.begin() + i, r);
    }
    return out;
}

consteval info common_type_of(std::vector<info> v) {
    if (v.empty() || !can_substitute(^^std::common_type_t, v)) return info{};
    return common_type(v);
}

consteval info call_result(info f, std::vector<info> args) {
    return is_invocable_type(f, args) ? invoke_result(f, args) : info{};
}

consteval bool nothrow_callable_as(info f, info ret, std::vector<info> args) {
    return is_nothrow_invocable_r_type(ret, f, args);
}

consteval std::vector<info> elements_of(info t) {
    t = remove_cvref(t);
    std::vector<info> out;
    if (has_template_arguments(t) && template_of(t) == ^^std::variant) {
        for (std::size_t i = 0, n = variant_size(t); i < n; ++i) out.push_back(variant_alternative(i, t));
    } else {
        for (std::size_t i = 0, n = tuple_size(t); i < n; ++i) out.push_back(tuple_element(i, t));
    }
    return out;
}

consteval std::vector<std::size_t> constructible_alternatives(info variant, std::vector<info> args) {
    std::vector<std::size_t> out;
    auto alts = elements_of(variant);
    for (std::size_t i = 0; i < alts.size(); ++i)
        if (is_constructible_type(alts[i], args)) out.push_back(i);
    return out;
}
}  // namespace sol
