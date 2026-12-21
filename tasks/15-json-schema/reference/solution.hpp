#pragma once
#include <array>
#include <cstdint>
#include <format>
#include <map>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sol {
namespace impl {
using std::meta::info;
constexpr auto U = std::meta::access_context::unchecked();

consteval bool is_spec_of(info t, info tmpl) {
    return has_template_arguments(t) && template_of(t) == tmpl;
}
consteval std::vector<info> all_fields(info t) {   // bases first, flattened
    std::vector<info> out;
    for (info b : bases_of(t, U)) out.append_range(all_fields(type_of(b)));
    out.append_range(nonstatic_data_members_of(t, U));
    return out;
}
consteval std::string schema_of(info t) {
    t = dealias(remove_cv(t));
    if (t == ^^bool) return "bool";
    if (t == ^^char) return "char";
    if (t == ^^float) return "f32";
    if (t == ^^double) return "f64";
    if (t == dealias(^^std::string) || t == dealias(^^std::string_view) || t == ^^const char*) return "string";
    if (is_integral_type(t))
        return (is_signed_type(t) ? "i" : "u") + std::format("{}", size_of(t) * 8);
    if (is_enum_type(t)) {
        std::string s = "enum(";
        bool first = true;
        for (info e : enumerators_of(t)) { if (!first) s += '|'; first = false; s += identifier_of(e); }
        return s + ")";
    }
    if (is_spec_of(t, ^^std::vector)) return "array<" + schema_of(template_arguments_of(t)[0]) + ">";
    if (is_spec_of(t, ^^std::optional)) return "optional<" + schema_of(template_arguments_of(t)[0]) + ">";
    if (is_spec_of(t, ^^std::map)) return "map<" + schema_of(template_arguments_of(t)[1]) + ">";
    if (is_spec_of(t, ^^std::pair))
        return "pair<" + schema_of(template_arguments_of(t)[0]) + "," + schema_of(template_arguments_of(t)[1]) + ">";
    if (is_spec_of(t, ^^std::array))
        return "array<" + schema_of(template_arguments_of(t)[0]) + "," +
               std::format("{}", extract<std::size_t>(template_arguments_of(t)[1])) + ">";
    std::string s = "{";
    bool first = true;
    for (info m : all_fields(t)) {
        if (!first) s += ',';
        first = false;
        s += '"'; s += identifier_of(m); s += "\":"; s += schema_of(type_of(m));
    }
    return s + "}";
}

template <class T> constexpr bool is_vector = false;
template <class T, class A> constexpr bool is_vector<std::vector<T, A>> = true;
template <class T> constexpr bool is_array = false;
template <class T, std::size_t N> constexpr bool is_array<std::array<T, N>> = true;
template <class T> constexpr bool is_optional = false;
template <class T> constexpr bool is_optional<std::optional<T>> = true;
template <class T> constexpr bool is_map = false;
template <class V, class C, class A> constexpr bool is_map<std::map<std::string, V, C, A>> = true;
template <class T> constexpr bool is_pair = false;
template <class A, class B> constexpr bool is_pair<std::pair<A, B>> = true;

inline void quote(std::string& out, std::string_view s) {
    out += '"';
    for (char c : s) { if (c == '"' || c == '\\') out += '\\'; out += c; }
    out += '"';
}
template <class T> void write(std::string& out, const T& v);

template <class T> void write_fields(std::string& out, const T& v, bool& first) {
    template for (constexpr info b : std::define_static_array(bases_of(^^T, U)))
        write_fields<typename [:type_of(b):]>(out, static_cast<const typename [:type_of(b):]&>(v), first);
    template for (constexpr info m : std::define_static_array(nonstatic_data_members_of(^^T, U))) {
        if (!first) out += ',';
        first = false;
        quote(out, identifier_of(m));
        out += ':';
        write(out, v.[:m:]);
    }
}
template <class T> void write(std::string& out, const T& v) {
    if constexpr (std::is_same_v<T, bool>) out += v ? "true" : "false";
    else if constexpr (std::is_same_v<T, char>) quote(out, std::string_view(&v, 1));
    else if constexpr (std::is_arithmetic_v<T>) out += std::format("{}", v);
    else if constexpr (std::is_convertible_v<const T&, std::string_view>) quote(out, v);
    else if constexpr (std::is_enum_v<T>) {
        template for (constexpr info e : std::define_static_array(enumerators_of(^^T)))
            if (v == [:e:]) { quote(out, identifier_of(e)); return; }
        out += std::format("{}", std::to_underlying(v));
    }
    else if constexpr (is_vector<T> || is_array<T>) {
        out += '[';
        bool first = true;
        for (const auto& e : v) { if (!first) out += ','; first = false; write(out, e); }
        out += ']';
    }
    else if constexpr (is_optional<T>) { if (v) write(out, *v); else out += "null"; }
    else if constexpr (is_map<T>) {
        out += '{';
        bool first = true;
        for (const auto& [k, e] : v) { if (!first) out += ','; first = false; quote(out, k); out += ':'; write(out, e); }
        out += '}';
    }
    else if constexpr (is_pair<T>) { out += '['; write(out, v.first); out += ','; write(out, v.second); out += ']'; }
    else { out += '{'; bool first = true; write_fields(out, v, first); out += '}'; }
}
}  // namespace impl

template <class T> constexpr std::string_view schema = std::define_static_string(impl::schema_of(^^T));
template <class T> std::string to_json(const T& v) { std::string s; impl::write(s, v); return s; }
}  // namespace sol
