#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sol {
template <class... Ts> struct typelist {};

namespace detail {
template <auto V> constexpr long long as_ll = V;
consteval std::vector<std::meta::info> args(std::meta::info r) {
    r = dealias(r);
    return has_template_arguments(r) ? template_arguments_of(r) : std::vector<std::meta::info>{};
}
consteval bool holds(std::meta::info pred, std::meta::info type) {
    return extract<bool>(substitute(pred, {type}));
}
consteval std::meta::info with_args_of(std::meta::info list, std::vector<std::meta::info> a) {
    return substitute(template_of(dealias(list)), a);
}
consteval std::meta::info unique(std::meta::info list) {
    std::vector<std::meta::info> out;
    for (auto a : args(list))
        if (std::ranges::find(out, a) == out.end()) out.push_back(a);
    return with_args_of(list, out);
}
consteval std::meta::info sort_by_size(std::meta::info list) {
    auto a = args(list);
    std::ranges::stable_sort(a, {}, std::meta::size_of);
    return with_args_of(list, a);
}
consteval std::meta::info filter(std::meta::info list, std::meta::info pred) {
    std::vector<std::meta::info> out;
    for (auto a : args(list))
        if (holds(pred, a)) out.push_back(a);
    return with_args_of(list, out);
}
consteval std::meta::info positions(std::meta::info list, std::meta::info pred) {
    std::vector<std::meta::info> out{^^std::size_t};
    std::size_t i = 0;
    for (auto a : args(list)) {
        if (holds(pred, a)) out.push_back(std::meta::reflect_constant(i));
        ++i;
    }
    return substitute(^^std::integer_sequence, out);
}
consteval std::meta::info concat(std::meta::info tmpl, std::vector<std::meta::info> lists) {
    std::vector<std::meta::info> out;
    for (auto l : lists) out.append_range(args(l));
    return substitute(tmpl, out);
}
}  // namespace detail

consteval bool is_specialization_of(std::meta::info type, std::meta::info tmpl) {
    type = dealias(type);
    return has_template_arguments(type) && template_of(type) == tmpl;
}

consteval std::meta::info origin_template(std::meta::info r, bool through_aliases) {
    if (through_aliases) r = dealias(r);
    return has_template_arguments(r) ? template_of(r) : std::meta::info{};
}

consteval std::size_t deep_arity(std::meta::info type) {
    if (!is_type(type)) return 0;
    auto a = detail::args(type);
    std::size_t n = a.size();
    for (auto x : a) n += deep_arity(x);
    return n;
}

consteval std::string arg_kinds(std::meta::info spec) {
    std::string out;
    for (auto a : detail::args(spec))
        out += is_type(a) ? 't' : is_template(a) ? 'T' : is_value(a) ? 'v' : is_object(a) ? 'o' : is_function(a) ? 'f' : '?';
    return out;
}

template <class T> consteval T value_arg(std::meta::info spec, std::size_t i) {
    return extract<T>(detail::args(spec)[i]);
}

consteval long long sum_integral_args(std::meta::info spec) {
    long long sum = 0;
    for (auto a : detail::args(spec))
        if (is_value(a) && is_integral_type(type_of(a)))
            sum += extract<long long>(substitute(^^detail::as_ll, {a}));
    return sum;
}

consteval std::size_t min_explicit_args(std::meta::info spec) {
    spec = dealias(spec);
    auto a = template_arguments_of(spec);
    auto t = template_of(spec);
    for (std::size_t k = 0; k < a.size(); ++k) {
        std::vector<std::meta::info> head(a.begin(), a.begin() + k);
        if (can_substitute(t, head) && substitute(t, head) == spec) return k;
    }
    return a.size();
}

consteval std::string_view template_kind(std::meta::info r) {
    return is_class_template(r)      ? "class template"
           : is_function_template(r) ? "function template"
           : is_variable_template(r) ? "variable template"
           : is_alias_template(r)    ? "alias template"
           : is_concept(r)           ? "concept"
                                     : "not a template";
}

consteval std::meta::info array_type(std::meta::info elem, std::size_t n) {
    return substitute(^^std::array, {elem, std::meta::reflect_constant(n)});
}

template <std::meta::info Spec, std::meta::info... Args>
using rebind_t = [:substitute(template_of(dealias(Spec)), {Args...}):];

template <std::meta::info Tmpl, std::meta::info... Args>
constexpr bool instantiable = can_substitute(Tmpl, {Args...});

template <class L> using unique_t = [:detail::unique(^^L):];
template <class L> using sort_by_size_t = [:detail::sort_by_size(^^L):];
template <class L, std::meta::info Pred> using filter_t = [:detail::filter(^^L, Pred):];
template <class L, std::meta::info Pred> using positions_t = [:detail::positions(^^L, Pred):];
template <std::meta::info Tmpl, class... Ls> using concat_into_t = [:detail::concat(Tmpl, {^^Ls...}):];
}  // namespace sol
