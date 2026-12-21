#pragma once
#include <array>
#include <cstddef>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {

template <class E>
constexpr bool is_reflectable_enum = std::is_enum_v<E> && std::meta::is_enumerable_type(^^E);

template <class E>
concept reflectable_enum = is_reflectable_enum<E>;

template <reflectable_enum E>
constexpr std::size_t enum_count = std::meta::enumerators_of(^^E).size();

namespace detail {
template <class E> consteval auto values() {
    std::array<E, enum_count<E>> r{};
    std::size_t i = 0;
    for (auto e : std::meta::enumerators_of(^^E)) r[i++] = std::meta::extract<E>(e);
    return r;
}
template <class E> consteval auto names() {
    std::array<std::string_view, enum_count<E>> r{};
    std::size_t i = 0;
    for (auto e : std::meta::enumerators_of(^^E)) r[i++] = std::meta::identifier_of(e);
    return r;
}
}  // namespace detail

template <reflectable_enum E> constexpr std::array<E, enum_count<E>> enum_values = detail::values<E>();
template <reflectable_enum E> constexpr std::array<std::string_view, enum_count<E>> enum_names = detail::names<E>();

template <reflectable_enum E> constexpr std::optional<std::size_t> enum_index(E e) {
    for (std::size_t i = 0; i < enum_count<E>; ++i)
        if (enum_values<E>[i] == e) return i;
    return std::nullopt;
}

template <reflectable_enum E> constexpr std::string_view enum_to_string(E e) {
    template for (constexpr auto en : std::define_static_array(std::meta::enumerators_of(^^E)))
        if (e == [:en:]) return std::meta::identifier_of(en);
    return {};
}

template <reflectable_enum E> constexpr std::optional<E> enum_from_string(std::string_view s) {
    for (std::size_t i = 0; i < enum_count<E>; ++i)
        if (enum_names<E>[i] == s) return enum_values<E>[i];
    return std::nullopt;
}

template <reflectable_enum E> constexpr bool enum_contains(std::underlying_type_t<E> v) {
    for (E e : enum_values<E>)
        if (std::to_underlying(e) == v) return true;
    return false;
}

template <reflectable_enum E> constexpr E enum_min = [] {
    E m = enum_values<E>[0];
    for (E e : enum_values<E>) if (std::to_underlying(e) < std::to_underlying(m)) m = e;
    return m;
}();
template <reflectable_enum E> constexpr E enum_max = [] {
    E m = enum_values<E>[0];
    for (E e : enum_values<E>) if (std::to_underlying(e) > std::to_underlying(m)) m = e;
    return m;
}();

template <reflectable_enum E> constexpr std::size_t enum_unique_count = [] {
    std::size_t n = 0;
    for (std::size_t i = 0; i < enum_count<E>; ++i) n += *enum_index(enum_values<E>[i]) == i;
    return n;
}();

template <reflectable_enum E> constexpr std::vector<std::string_view> enum_names_of(E e) {
    std::vector<std::string_view> r;
    for (std::size_t i = 0; i < enum_count<E>; ++i)
        if (enum_values<E>[i] == e) r.push_back(enum_names<E>[i]);
    return r;
}

template <reflectable_enum E> constexpr std::string_view enum_type_name =
    std::meta::has_identifier(^^E) ? std::meta::identifier_of(^^E) : std::string_view{};

template <reflectable_enum E, class F> constexpr void for_each_enumerator(F&& f) {
    template for (constexpr auto en : std::define_static_array(std::meta::enumerators_of(^^E)))
        f(std::integral_constant<E, ([:en:])>{}, std::string_view(std::meta::identifier_of(en)));
}

template <reflectable_enum E> constexpr std::string flags_to_string(E e) {
    using U = std::make_unsigned_t<std::underlying_type_t<E>>;
    U rest = static_cast<U>(e);
    if (rest == 0) {
        auto i = enum_index(e);
        return i ? std::string(enum_names<E>[*i]) : std::string("0");
    }
    std::string out;
    for (std::size_t i = 0; i < enum_count<E>; ++i) {
        U v = static_cast<U>(enum_values<E>[i]);
        if (v == 0 || (v & (v - 1)) != 0 || (rest & v) == 0) continue;
        if (!out.empty()) out += '|';
        out += enum_names<E>[i];
        rest &= static_cast<U>(~v);
    }
    if (rest != 0) {
        if (!out.empty()) out += '|';
        std::string hex;
        for (; rest != 0; rest >>= 4) hex.insert(hex.begin(), "0123456789abcdef"[rest & 15]);
        out += "0x" + hex;
    }
    return out;
}
}  // namespace sol
