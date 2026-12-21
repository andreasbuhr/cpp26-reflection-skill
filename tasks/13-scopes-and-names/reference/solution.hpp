#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <vector>

namespace sol {
using std::meta::info;

// --- names
consteval std::string_view name_of(info r) {
    return has_identifier(r) ? identifier_of(r) : std::string_view{};
}
consteval std::u8string_view u8name_of(info r) {
    return has_identifier(r) ? u8identifier_of(r) : std::u8string_view{};
}

consteval std::string_view label_of(info r) {
    if (has_identifier(r)) return identifier_of(r);
    if (r == info{}) return "(unnamed)";
    if (has_template_arguments(r)) return label_of(template_of(r));
    if (is_namespace(r)) return r == ^^:: ? "::" : "(anonymous)";
    if (is_constructor(r) || is_constructor_template(r)) return "(constructor)";
    if (is_destructor(r)) return "(destructor)";
    if (is_conversion_function(r) || is_conversion_function_template(r)) return "(conversion)";
    if (is_operator_function(r) || is_operator_function_template(r))
        return std::define_static_string(std::string("operator") + std::string(symbol_of(operator_of(r))));
    return "(unnamed)";
}

consteval std::string_view qualified_name(info r) {
    if (r == ^^::) return "::";
    std::vector<std::string_view> parts;
    for (info cur = r;;) {
        // an unscoped enumeration adds nothing to the names of its enumerators
        bool transparent = cur != r && is_type(cur) && is_enum_type(cur) && !is_scoped_enum_type(cur);
        if (!transparent) parts.push_back(label_of(cur));
        if (!has_parent(cur)) break;  // e.g. entities with C language linkage
        cur = parent_of(cur);
        if (cur == ^^::) break;
    }
    std::string s;
    for (std::size_t i = parts.size(); i-- > 0;) {
        s += parts[i];
        if (i) s += "::";
    }
    return std::define_static_string(s);
}

// --- classification
consteval std::string_view kind_of(info r) {
    if (r == info{}) return "null";
    if (is_namespace_alias(r)) return "namespace-alias";
    if (is_namespace(r)) return "namespace";
    if (is_type_alias(r)) return "type-alias";
    if (is_type(r)) {
        if (is_enum_type(r)) return "enum";
        if (is_union_type(r)) return "union";
        if (is_class_type(r)) return "class";
        return "type";
    }
    if (is_class_template(r)) return "class-template";
    if (is_function_template(r)) return "function-template";
    if (is_variable_template(r)) return "variable-template";
    if (is_alias_template(r)) return "alias-template";
    if (is_concept(r)) return "concept";
    if (is_enumerator(r)) return "enumerator";
    if (is_structured_binding(r)) return "structured-binding";
    if (is_nonstatic_data_member(r)) return "data-member";
    if (is_bit_field(r)) return "unnamed-bit-field";
    if (is_variable(r)) return "variable";
    if (is_function(r)) return "function";
    if (is_function_parameter(r)) return "parameter";
    if (is_base(r)) return "base";
    if (is_data_member_spec(r)) return "data-member-spec";
    if (is_object(r)) return "object";
    if (is_value(r)) return "value";
    return "other";
}

consteval std::string_view storage_of(info r) {
    if (has_static_storage_duration(r)) return "static";
    if (has_thread_storage_duration(r)) return "thread";
    if (has_automatic_storage_duration(r)) return "automatic";
    return "none";
}

consteval std::string_view linkage_of(info r) {
    if (has_c_language_linkage(r)) return "c";
    if (has_internal_linkage(r)) return "internal";
    if (has_module_linkage(r)) return "module";
    if (has_external_linkage(r)) return "external";
    return "none";
}

consteval unsigned line_of(info r) { return source_location_of(r).line(); }

// --- scopes
consteval info resolve(info r) { return dealias(r); }

consteval bool is_inside(info a, info scope) {
    scope = dealias(scope);
    while (has_parent(a)) {
        a = parent_of(a);
        if (a == scope) return true;
    }
    return false;
}

consteval std::vector<std::string_view> names_in(info ns, std::string_view kind) {
    std::vector<std::string_view> out;
    for (info m : members_of(dealias(ns), std::meta::access_context::unchecked()))
        if (kind_of(m) == kind) out.push_back(label_of(m));
    std::ranges::sort(out);
    return out;
}

template <info NS>
inline constexpr auto function_names = [] consteval {
    std::array<std::string_view, names_in(NS, "function").size()> a{};
    std::ranges::copy(names_in(NS, "function"), a.begin());
    return a;
}();

// the default argument is evaluated where the call appears
consteval info enclosing_namespace(info s = std::meta::access_context::current().scope()) {
    while (!is_namespace(s)) s = parent_of(s);
    return s;
}
consteval info enclosing_class(info s = std::meta::access_context::current().scope()) {
    for (;; s = parent_of(s)) {
        if (is_type(s)) return s;
        if (is_namespace(s)) return info{};
    }
}
consteval info enclosing_function(info s = std::meta::access_context::current().scope()) {
    for (;; s = parent_of(s)) {
        if (is_function(s)) return s;
        if (is_namespace(s)) return info{};
    }
}
}  // namespace sol
