#pragma once
#include <array>
#include <cstddef>
#include <meta>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {
using std::meta::info;

// --- turning failures into values
template <class T> struct outcome {
    std::optional<T> value;
    std::string_view message;
    std::meta::info origin;
    unsigned line = 0;
    constexpr explicit operator bool() const { return value.has_value(); }
};

template <class F> consteval auto attempt(F f) -> outcome<std::invoke_result_t<F>> {
    try {
        return {f(), {}, {}, 0};
    } catch (const std::meta::exception& e) {
        // what() points into the exception object: promote it to static storage
        return {std::nullopt, std::define_static_string(std::string_view(e.what())), e.from(), e.where().line()};
    }
}

consteval std::optional<std::string_view> try_identifier(info r) {
    try { return identifier_of(r); } catch (const std::meta::exception&) { return std::nullopt; }
}
template <class T> consteval std::optional<T> try_extract(info r) {
    try { return extract<T>(r); } catch (const std::meta::exception&) { return std::nullopt; }
}
consteval std::optional<info> try_substitute(info templ, std::vector<info> args) {
    try { return substitute(templ, args); } catch (const std::meta::exception&) { return std::nullopt; }
}

namespace detail {
consteval bool type_query_ok(info r) {
    try { (void)type_of(r); return true; } catch (const std::meta::exception&) { return false; }
}
}  // namespace detail
template <info R> constexpr bool has_type = detail::type_query_ok(R);

// --- custom compile-time diagnostics
consteval void require(bool condition, std::string_view message,
                       std::source_location where = std::source_location::current()) {
    if (!condition) throw std::meta::exception(message, ^^require, where);
}

namespace detail {
consteval std::string pointer_message(info cls) {
    std::string list;
    for (info m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
        if (is_pointer_type(type_of(m))) {
            if (!list.empty()) list += ", ";
            list += identifier_of(m);
        }
    if (list.empty()) return {};
    return std::string(identifier_of(cls)) + ": raw pointer members: " + list;
}
}  // namespace detail

consteval void require_no_raw_pointers(info cls) {
    std::string msg = detail::pointer_message(cls);
    require(msg.empty(), msg);
}

template <info C>
constexpr std::string_view pointer_report = std::define_static_string(detail::pointer_message(C));

template <class T> struct checked : T {
    consteval { require_no_raw_pointers(^^T); }
};

// --- reflection data that survives to run time
template <class T>
constexpr auto member_reflections = [] consteval {
    constexpr auto ctx = std::meta::access_context::unchecked();
    std::array<info, nonstatic_data_members_of(^^T, ctx).size()> a{};
    std::size_t i = 0;
    for (info m : nonstatic_data_members_of(^^T, ctx)) a[i++] = m;
    return a;
}();

template <class T> struct field {
    std::string_view name;
    std::size_t offset;
    double (*read)(const T&);
};

namespace detail {
template <class T, info M> double read_member(const T& obj) { return static_cast<double>(obj.[:M:]); }
template <class T, std::size_t... I> consteval auto make_fields(std::index_sequence<I...>) {
    return std::array<field<T>, sizeof...(I)>{
        field<T>{identifier_of(member_reflections<T>[I]),
                 static_cast<std::size_t>(offset_of(member_reflections<T>[I]).bytes),
                 &read_member<T, member_reflections<T>[I]>}...};
}
}  // namespace detail

template <class T>
constexpr auto fields = detail::make_fields<T>(std::make_index_sequence<member_reflections<T>.size()>{});

template <class T> constexpr int field_index(std::string_view name) {
    int i = 0;
    for (const field<T>& f : fields<T>) {
        if (f.name == name) return i;
        ++i;
    }
    return -1;
}

// --- predicates over reflections
template <class P> consteval std::vector<std::string_view> names_where(info cls, P pred) {
    std::vector<std::string_view> out;
    for (info m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
        if (pred(m)) out.push_back(identifier_of(m));
    return out;
}

// --- generating a definition at most once
consteval bool define_once(info target, info source) {
    if (is_complete_type(target)) return false;
    std::vector<info> specs;
    for (info m : nonstatic_data_members_of(source, std::meta::access_context::unchecked()))
        specs.push_back(data_member_spec(type_of(m), {.name = identifier_of(m)}));
    define_aggregate(target, specs);
    return true;
}
}  // namespace sol
