#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <meta>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sol {
// --- static storage
consteval const char* intern(std::string_view s) { return std::define_static_string(s); }

namespace detail {
template <class T> consteval std::string join_names() {
    std::string out;
    for (auto m : nonstatic_data_members_of(^^T, std::meta::access_context::unchecked())) {
        if (!out.empty()) out += ", ";
        out += identifier_of(m);
    }
    return out;
}
template <class E> consteval std::span<const char* const> sorted_names() {
    std::vector<std::string_view> names;
    for (auto e : enumerators_of(^^E)) names.push_back(identifier_of(e));
    std::ranges::sort(names);
    std::vector<const char*> out;
    for (auto n : names) out.push_back(std::define_static_string(n));
    return std::define_static_array(out);
}
template <class C> consteval std::vector<std::meta::info> table_members() {
    std::vector<std::meta::info> out;
    for (auto m : members_of(^^C, std::meta::access_context::unchecked()))
        if (is_function(m) && is_public(m) && !is_static_member(m) && !is_special_member_function(m) &&
            type_of(m) == ^^int(int) const)
            out.push_back(m);
    return out;
}
}  // namespace detail

template <class T> constexpr std::string_view joined_names = std::define_static_string(detail::join_names<T>());
template <class E> constexpr std::span<const char* const> sorted_enumerator_names = detail::sorted_names<E>();

consteval std::span<const int> primes_below(int n) {
    std::vector<int> p;
    for (int i = 2; i < n; ++i)
        if (std::ranges::none_of(p, [i](int d) { return i % d == 0; })) p.push_back(i);
    return std::define_static_array(p);
}

template <class T> consteval const T* static_object(const T& v) { return std::define_static_object(v); }
template <class T> consteval std::meta::info array_object(const std::vector<T>& v) {
    return std::meta::reflect_constant_array(v);
}
consteval bool points_to_literal(const char* p) { return std::is_string_literal(p); }

// --- constant template arguments
consteval std::meta::info with_string(std::meta::info tmpl, std::string_view s) {
    return substitute(tmpl, {std::meta::reflect_constant(std::define_static_string(s))});
}
template <class T> consteval std::meta::info with_value(std::meta::info tmpl, const T& v) {
    return substitute(tmpl, {std::meta::reflect_constant(v)});
}

// --- values, objects, functions
template <class T> consteval std::meta::info as_value(const T& v) { return std::meta::reflect_constant(v); }
template <class T> consteval std::meta::info as_object(T& obj) { return std::meta::reflect_object(obj); }
consteval std::meta::info value_reflection(std::meta::info r) { return constant_of(r); }
template <class T> consteval T get(std::meta::info r) { return extract<T>(r); }
consteval std::string_view category(std::meta::info r) {
    return is_type(r)         ? "type"
           : is_function(r)   ? "function"
           : is_variable(r)   ? "variable"
           : is_object(r)     ? "object"
           : is_value(r)      ? "value"
           : is_enumerator(r) ? "enumerator"
                              : "other";
}
template <class F> consteval std::meta::info function_reflection(F* fp) { return std::meta::reflect_function(*fp); }

template <class C>
constexpr auto member_table = [] {
    std::array<int (C::*)(int) const, detail::table_members<C>().size()> out{};
    std::size_t i = 0;
    for (auto m : detail::table_members<C>()) out[i++] = extract<int (C::*)(int) const>(m);
    return out;
}();
}  // namespace sol
