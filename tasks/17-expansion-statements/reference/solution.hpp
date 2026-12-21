#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <meta>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {
namespace detail {
// A constexpr range of reflections with static storage: usable as the range of an expansion
// statement (a std::vector is not, and neither is a non-static constexpr local variable).
template <class T>
inline constexpr auto members =
    std::define_static_array(nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()));

consteval bool is_number(std::meta::info type) {
    return is_arithmetic_type(type) && remove_cv(type) != ^^bool;
}
template <class E> concept number = std::is_arithmetic_v<E> && !std::same_as<std::remove_cv_t<E>, bool>;

consteval std::meta::info tuple_type(std::meta::info cls) {
    std::vector<std::meta::info> types;
    for (std::meta::info m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
        types.push_back(type_of(m));
    return substitute(^^std::tuple, types);
}
}  // namespace detail

// --- iterating over reflections ----------------------------------------------------------------
template <class T> constexpr std::string_view max_field(const T& obj) {
    std::string_view best;
    long double best_value = 0;
    template for (constexpr auto m : detail::members<T>) {
        if constexpr (detail::is_number(type_of(m))) {
            constexpr std::string_view name = std::define_static_string(identifier_of(m));
            long double v = static_cast<long double>(obj.[:m:]);
            if (best.empty() || v > best_value) {
                best = name;
                best_value = v;
            }
        }
    }
    return best;
}

// nested expansions: every member of To against every member of From
template <class From, class To> constexpr std::size_t copy_matching(const From& from, To& to) {
    std::size_t n = 0;
    template for (constexpr auto t : detail::members<To>) {
        template for (constexpr auto f : detail::members<From>) {
            if constexpr (identifier_of(t) == identifier_of(f) &&
                          is_assignable_type(add_lvalue_reference(type_of(t)),
                                             add_lvalue_reference(add_const(type_of(f))))) {
                to.[:t:] = from.[:f:];
                ++n;
            }
        }
    }
    return n;
}

// early return from inside an expansion
template <class U, class T> constexpr U* find_first(T& obj) {
    template for (constexpr auto m : detail::members<T>) {
        if constexpr (type_of(m) == ^^U) return &obj.[:m:];
    }
    return nullptr;
}

// --- destructuring -----------------------------------------------------------------------------
template <class T> constexpr double run_product(const T& seq) {
    double p = 1;
    template for (const auto& e : seq) {
        if (e == 0) continue;
        if (e < 0) break;
        p *= static_cast<double>(e);
    }
    return p;
}

template <class T> constexpr std::size_t reset(T& x) {
    std::size_t n = 0;
    template for (auto& e : x) {
        using E = std::remove_reference_t<decltype(e)>;   // a different type in every expansion
        E fresh{};
        if (!(e == fresh)) {
            e = fresh;
            ++n;
        }
    }
    return n;
}

template <class T> constexpr double weighted_sum(const T& pairs) {
    double s = 0;
    template for (const auto& [value, weight] : pairs) s += static_cast<double>(value) * static_cast<double>(weight);
    return s;
}

// --- iterating over indices --------------------------------------------------------------------
template <class A, class B> constexpr double dot(const A& a, const B& b) {
    double s = 0;
    template for (constexpr std::size_t i : std::views::iota(std::size_t{0}, std::tuple_size_v<A>))
        s += static_cast<double>(std::get<i>(a)) * static_cast<double>(std::get<i>(b));
    return s;
}

// --- enumerating -------------------------------------------------------------------------------
template <class... A> constexpr std::string join(std::string_view sep, const A&... args) {
    std::string out;
    bool first = true;
    template for (const auto& a : {args...}) {
        using E = std::remove_cvref_t<decltype(a)>;
        if (!first) out += sep;
        first = false;
        if constexpr (std::same_as<E, bool>)
            out += a ? "true" : "false";
        else if constexpr (std::same_as<E, char>)
            out += a;
        else if constexpr (std::is_integral_v<E>)
            out += std::to_string(a);
        else
            out += std::string_view(a);
    }
    return out;
}

template <std::meta::info... Fs> constexpr int pipe(int x) {
    template for (constexpr auto f : {Fs...}) x = [:f:](x);
    return x;
}

// --- results whose type depends on what is iterated ---------------------------------------------
template <class T> constexpr auto numeric_values(const T& obj) {
    // the count is needed as a constant (it is part of the type) ...
    constexpr std::size_t count = std::ranges::count_if(
        detail::members<T>, [](std::meta::info m) { return detail::is_number(type_of(m)); });
    std::array<double, count> out{};
    std::size_t k = 0;   // ... the position is an ordinary run-time counter
    template for (constexpr auto m : detail::members<T>) {
        if constexpr (detail::is_number(type_of(m))) out[k++] = static_cast<double>(obj.[:m:]);
    }
    return out;
}

template <class T> constexpr auto to_tuple(const T& obj) {
    // An expansion statement cannot declare the result piece by piece: expand a pack of indices.
    return [&]<std::size_t... I>(std::index_sequence<I...>) {
        return typename [:detail::tuple_type(^^T):](obj.[:detail::members<T>[I]:]...);
    }(std::make_index_sequence<detail::members<T>.size()>{});
}

// --- inside a lambda and inside a member function ------------------------------------------------
inline constexpr auto widest = [](const auto&... args) constexpr -> std::size_t {
    std::size_t w = 0;
    template for (const auto& a : {args...}) w = std::max(w, sizeof(a));
    return w;
};

struct stats {
    long sum = 0;
    std::size_t count = 0;

    template <class T> constexpr stats& absorb(const T& x) {
        template for (const auto& e : x) {
            using E = std::remove_cvref_t<decltype(e)>;
            if constexpr (std::is_integral_v<E> && !std::same_as<E, bool>) {
                sum += static_cast<long>(e);
                ++count;
            }
        }
        return *this;
    }
};
}  // namespace sol
