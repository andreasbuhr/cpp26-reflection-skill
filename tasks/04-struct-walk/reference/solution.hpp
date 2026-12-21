#pragma once
#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <format>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {

template <std::size_t N> struct fixed_string {
    char data[N]{};
    constexpr fixed_string(const char (&s)[N]) { std::copy_n(s, N, data); }
    constexpr std::string_view view() const { return {data, N - 1}; }
};

struct field_info {
    std::string_view name;
    char access;  // '+' public, '#' protected, '-' private
    bool bitfield;
    bool mut;
    bool ref;
    bool has_init;
};
struct base_info {
    std::string_view name;
    char access;
    bool virt;
};

namespace detail {
using std::meta::info;
constexpr auto all = std::meta::access_context::unchecked();
constexpr auto pub = std::meta::access_context::unprivileged();

// named non-static data members: drops anonymous unions (unnamed bit-fields are not members at all)
consteval std::vector<info> named_fields(info t, std::meta::access_context ctx = all) {
    std::vector<info> r;
    for (info m : nonstatic_data_members_of(t, ctx))
        if (has_identifier(m)) r.push_back(m);
    return r;
}
consteval std::string_view class_name(info t) {
    return has_template_arguments(t) ? identifier_of(template_of(t)) : identifier_of(t);
}
consteval char access_char(info m) { return is_public(m) ? '+' : is_protected(m) ? '#' : '-'; }
consteval info find_field(info t, std::string_view name) {
    for (info m : named_fields(t))
        if (identifier_of(m) == name) return m;
    return info{};
}
template <class T> constexpr info type = ^^std::remove_cvref_t<T>;
template <class T> constexpr auto field_list = std::define_static_array(named_fields(type<T>));
template <class T> constexpr auto base_list = std::define_static_array(bases_of(type<T>, all));
}  // namespace detail

// ---------------------------------------------------------------- compile-time facts
template <class T> constexpr std::string_view class_name = detail::class_name(^^T);
template <class T> constexpr std::size_t field_count = detail::named_fields(^^T).size();
template <class T> constexpr std::size_t static_field_count = static_data_members_of(^^T, detail::all).size();
template <class T> constexpr std::size_t base_count = bases_of(^^T, detail::all).size();
template <class T> constexpr std::size_t unnamed_bit_field_count = [] {
    std::size_t n = 0;
    for (auto m : members_of(^^T, detail::all)) n += is_bit_field(m) && !has_identifier(m);
    return n;
}();

template <class T> constexpr std::array<std::string_view, field_count<T>> field_names = [] {
    std::array<std::string_view, field_count<T>> r;
    std::size_t i = 0;
    for (auto m : detail::named_fields(^^T)) r[i++] = identifier_of(m);
    return r;
}();
template <class T> constexpr std::array<field_info, field_count<T>> fields = [] {
    std::array<field_info, field_count<T>> r;
    std::size_t i = 0;
    for (auto m : detail::named_fields(^^T))
        r[i++] = {identifier_of(m),   detail::access_char(m),          is_bit_field(m),
                  is_mutable_member(m), is_reference_type(type_of(m)), has_default_member_initializer(m)};
    return r;
}();
template <class T> constexpr std::array<base_info, base_count<T>> bases = [] {
    std::array<base_info, base_count<T>> r;
    std::size_t i = 0;
    for (auto b : bases_of(^^T, detail::all))
        r[i++] = {detail::class_name(type_of(b)), detail::access_char(b), is_virtual(b)};
    return r;
}();

template <class T, fixed_string Name> constexpr bool has_field = detail::find_field(^^T, Name.view()) != std::meta::info{};

// ---------------------------------------------------------------- access control
template <class T> constexpr std::size_t visible_field_count = detail::named_fields(^^T, detail::pub).size();
template <class T> constexpr std::size_t visible_base_count = bases_of(^^T, detail::pub).size();
template <class T> constexpr bool has_hidden_parts = has_inaccessible_subobjects(^^T, detail::pub);
template <class T, fixed_string Name, class Via = T> constexpr bool field_visible =
    is_accessible(detail::find_field(^^T, Name.view()), detail::pub.via(^^Via));

struct observer {
    // access_context::current() must be evaluated inside a member of observer to pick up friendship
    template <class T> static consteval std::size_t count() {
        return detail::named_fields(^^T, std::meta::access_context::current()).size();
    }
};
template <class T> constexpr std::size_t observer_field_count = observer::count<T>();

// ---------------------------------------------------------------- objects
template <class T, class F> constexpr void for_each_field(T& obj, F&& f) {
    template for (constexpr auto m : detail::field_list<T>) {
        if constexpr (is_bit_field(m))
            f(identifier_of(m), auto(obj.[:m:]));  // a reference cannot bind to a bit-field
        else
            f(identifier_of(m), obj.[:m:]);
    }
}

template <fixed_string Name, class T> constexpr decltype(auto) get_field(T& obj) {
    constexpr auto m = detail::find_field(detail::type<T>, Name.view());
    if constexpr (is_bit_field(m))
        return auto(obj.[:m:]);
    else
        return (obj.[:m:]);
}

template <std::size_t I, class T> constexpr auto& base_at(T& obj) { return obj.[:detail::base_list<T>[I]:]; }

template <class T> std::string to_string(const T& v) {
    if constexpr (std::is_arithmetic_v<T>) {
        return std::format("{}", v);
    } else if constexpr (std::convertible_to<const T&, std::string_view>) {
        return '"' + std::string(std::string_view(v)) + '"';
    } else {
        std::string out;
        auto item = [&](const std::string& s) { out += (out.empty() ? "" : ", ") + s; };
        template for (constexpr auto b : detail::base_list<T>) item(to_string(v.[:b:]));
        for_each_field(v, [&](std::string_view n, const auto& x) { item(std::string(n) + "=" + to_string(x)); });
        return std::string(class_name<T>) + "{" + out + "}";
    }
}

template <class T> constexpr bool equal(const T& a, const T& b) {
    template for (constexpr auto base : detail::base_list<T>)
        if (!equal(a.[:base:], b.[:base:])) return false;
    template for (constexpr auto m : detail::field_list<T>) {
        if constexpr (requires { { a.[:m:] == b.[:m:] } -> std::convertible_to<bool>; }) {
            if (!(a.[:m:] == b.[:m:])) return false;
        } else {
            if (!equal(a.[:m:], b.[:m:])) return false;
        }
    }
    return true;
}

template <class Src, class Dst> constexpr std::size_t copy_fields(const Src& src, Dst& dst) {
    std::size_t n = 0;
    template for (constexpr auto d : detail::field_list<Dst>) {
        template for (constexpr auto s : detail::field_list<Src>) {
            if constexpr (identifier_of(d) == identifier_of(s)) {
                if constexpr (requires { dst.[:d:] = src.[:s:]; }) {
                    dst.[:d:] = src.[:s:];
                    ++n;
                }
            }
        }
    }
    return n;
}
}  // namespace sol
