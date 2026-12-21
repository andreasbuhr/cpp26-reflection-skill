#pragma once
#include "attrs.hpp"
#include <cstddef>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {
using std::meta::info;

// --- queries -------------------------------------------------------------------------------
consteval std::size_t annotation_count(info r) { return annotations_of(r).size(); }

// type_of(annotation) is `const T` for class types and plain `T` for scalars
consteval std::vector<info> annotation_types(info r) {
    std::vector<info> out;
    for (info a : annotations_of(r)) out.push_back(remove_const(type_of(a)));
    return out;
}

template <class A> consteval bool has_annotation(info r) {
    return !annotations_of_with_type(r, ^^A).empty();
}

consteval bool has_annotation_of_template(info r, info tmpl) {
    for (info t : annotation_types(r))
        if (has_template_arguments(t) && template_of(t) == tmpl) return true;
    return false;
}

template <class A> consteval std::optional<A> first_annotation(info r) {
    auto v = annotations_of_with_type(r, ^^A);
    if (v.empty()) return std::nullopt;
    return extract<A>(v.front());
}

template <class A> consteval std::vector<A> all_annotations(info r) {
    std::vector<A> out;
    for (info a : annotations_of_with_type(r, ^^A)) out.push_back(extract<A>(a));
    return out;
}

// two annotations are always different reflections; their values are compared via constant_of
consteval std::size_t distinct_annotation_count(info r) {
    std::vector<info> seen;
    for (info a : annotations_of(r)) {
        info c = constant_of(a);
        bool dup = false;
        for (info s : seen) dup = dup || s == c;
        if (!dup) seen.push_back(c);
    }
    return seen.size();
}

template <class E> consteval std::string_view enum_annotation_name(info r) {
    auto v = annotations_of_with_type(r, ^^E);
    if (v.empty()) return {};
    E value = extract<E>(v.front());
    for (info e : enumerators_of(^^E))
        if (extract<E>(e) == value) return identifier_of(e);
    return {};
}

// --- documentation -------------------------------------------------------------------------
consteval std::string_view doc_of(info r) {
    auto v = annotations_of_with_type(r, ^^attrs::doc);
    return v.empty() ? std::string_view{} : std::string_view{extract<attrs::doc>(v.front()).text};
}

consteval std::vector<std::pair<std::string_view, std::string_view>> docs(info r) {
    std::vector<std::pair<std::string_view, std::string_view>> out;
    auto add = [&](info e, std::string_view name) {
        if (has_annotation<attrs::doc>(e)) out.emplace_back(name, doc_of(e));
    };
    if (is_function(r)) {
        for (info p : parameters_of(r)) add(p, has_identifier(p) ? identifier_of(p) : std::string_view{});
        return out;
    }
    r = dealias(r);
    if (is_enum_type(r)) {
        for (info e : enumerators_of(r)) add(e, identifier_of(e));
    } else {
        auto ctx = std::meta::access_context::unchecked();
        for (info b : bases_of(r, ctx)) add(b, identifier_of(type_of(b)));
        for (info m : nonstatic_data_members_of(r, ctx)) add(m, identifier_of(m));
    }
    return out;
}

// --- serialization -------------------------------------------------------------------------
namespace detail {
consteval std::string_view key_of(info e, std::string_view fallback) {
    auto v = annotations_of_with_type(e, ^^attrs::rename);
    return v.empty() ? fallback : std::string_view{extract<attrs::rename>(v.front()).name};
}
consteval bool skipped(info e) { return has_annotation<attrs::skip>(e); }
}  // namespace detail

template <class T> std::string serialize(const T& obj);

namespace detail {
template <class V> void write_value(std::string& out, const V& v) {
    if constexpr (std::is_same_v<V, bool>) {
        out += v ? "true" : "false";
    } else if constexpr (std::is_integral_v<V>) {
        out += std::to_string(v);
    } else if constexpr (std::is_same_v<V, std::string>) {
        out += v;
    } else if constexpr (std::is_enum_v<V>) {
        template for (constexpr info e : std::define_static_array(enumerators_of(^^V))) {
            if (v == [:e:]) {
                out += key_of(e, identifier_of(e));
                return;
            }
        }
        out += std::to_string(static_cast<std::underlying_type_t<V>>(v));
    } else {
        out += '{';
        out += sol::serialize(v);
        out += '}';
    }
}
}  // namespace detail

template <class T> std::string serialize(const T& obj) {
    std::string out;
    constexpr auto ctx = std::meta::access_context::unchecked();
    template for (constexpr info b : std::define_static_array(bases_of(^^T, ctx))) {
        if constexpr (!detail::skipped(b)) {
            out += detail::key_of(b, identifier_of(type_of(b)));
            out += "={";
            out += sol::serialize(static_cast<const typename [:type_of(b):]&>(obj));
            out += "};";
        }
    }
    template for (constexpr info m : std::define_static_array(nonstatic_data_members_of(^^T, ctx))) {
        if constexpr (!detail::skipped(m) && !(is_class_type(type_of(m)) && detail::skipped(type_of(m)))) {
            out += detail::key_of(m, identifier_of(m));
            out += '=';
            detail::write_value(out, obj.[:m:]);
            out += ';';
        }
    }
    return out;
}

// --- validation ----------------------------------------------------------------------------
template <class T> constexpr std::vector<std::string_view> validate(const T& obj) {
    std::vector<std::string_view> out;
    template for (constexpr info m :
                  std::define_static_array(nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()))) {
        bool bad = false;
        template for (constexpr info a : std::define_static_array(annotations_of(m))) {
            constexpr info t = remove_const(type_of(a));
            if constexpr (has_template_arguments(t) && template_of(t) == ^^attrs::range) {
                constexpr auto r = extract<typename [:t:]>(a);
                if (obj.[:m:] < r.min || obj.[:m:] > r.max) bad = true;
            }
        }
        if (bad) out.push_back(identifier_of(m));
    }
    return out;
}
}  // namespace sol
