#pragma once
#include <array>
#include <meta>
#include <utility>

namespace sol {
// --- types
template <std::meta::info R> using type_t = [:R:];
template <std::meta::info R> constexpr auto make() -> typename [:R:] { return typename [:R:]{}; }
template <std::meta::info R> constexpr std::size_t size_of_type = sizeof(typename [:R:]);
template <std::meta::info B> struct derive_from : [:B:] { int extra = 7; };
template <std::meta::info T, std::meta::info N> using array_of = std::array<typename [:T:], ([:N:])>;
template <std::meta::info T> using nested_value_type = typename [:T:]::value_type;
template <std::meta::info T> constexpr auto static_limit = [:T:]::limit;

// --- expressions
template <std::meta::info V> constexpr auto& variable() { return [:V:]; }
template <std::meta::info E> constexpr auto constant = [:E:];
template <std::meta::info F, class... A> constexpr decltype(auto) call(A&&... a) {
    return [:F:](std::forward<A>(a)...);
}

// --- members
template <std::meta::info M, class O> constexpr decltype(auto) get(O&& obj) {
    return (std::forward<O>(obj).[:M:]);
}
template <std::meta::info M> constexpr auto member_pointer = &[:M:];
template <std::meta::info MF, class O, class... A> constexpr decltype(auto) invoke_member(O&& obj, A&&... a) {
    return std::forward<O>(obj).[:MF:](std::forward<A>(a)...);
}

// --- templates
template <std::meta::info TT, class... Args> using instantiate = typename [:TT:]<Args...>;
template <std::meta::info FT, class T, class... A> constexpr decltype(auto) call_template(A&&... a) {
    return template [:FT:]<T>(std::forward<A>(a)...);
}
template <std::meta::info VT, class T> constexpr auto variable_template_value = template [:VT:]<T>;
template <std::meta::info C, class T> constexpr bool satisfies = [:substitute(C, {^^T}):];  // a concept cannot be spliced with template [:C:]<T>
template <std::meta::info MFT, class T, class O> constexpr decltype(auto) invoke_member_template(O&& obj) {
    return std::forward<O>(obj).template [:MFT:]<T>();
}

// --- namespaces
template <std::meta::info NS> constexpr int version_in = [:NS:]::version;
template <std::meta::info NS> using config_in = typename [:NS:]::Config;
template <std::meta::info NS> constexpr int sum_in() { return [:NS:]::a + [:NS:]::b; }
}  // namespace sol
