#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <format>
#include <initializer_list>
#include <meta>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {

namespace detail {
// the parameters of f without an explicit object parameter
consteval std::vector<std::meta::info> params(std::meta::info f) {
    std::vector<std::meta::info> out;
    for (std::meta::info p : std::meta::parameters_of(f))
        if (!std::meta::is_explicit_object_parameter(p)) out.push_back(p);
    return out;
}
consteval std::meta::info decayed_tuple(std::meta::info f) {
    std::vector<std::meta::info> ts;
    for (std::meta::info p : params(f)) ts.push_back(std::meta::decay(std::meta::type_of(p)));
    return std::meta::substitute(^^std::tuple, ts);
}
consteval std::string spell(std::meta::info t) {
    using namespace std::meta;
    t = dealias(t);
    if (is_lvalue_reference_type(t)) return spell(remove_reference(t)) + "&";
    if (is_rvalue_reference_type(t)) return spell(remove_reference(t)) + "&&";
    std::string cv = is_const_type(t) ? " const" : "";
    t = remove_const(t);
    if (is_pointer_type(t)) return spell(remove_pointer(t)) + "*" + cv;
    if (t == ^^void) return "void" + cv;
    if (t == ^^bool) return "bool" + cv;
    if (t == ^^char) return "char" + cv;
    if (t == ^^int) return "int" + cv;
    if (t == ^^long) return "long" + cv;
    if (t == ^^double) return "double" + cv;
    return std::string(identifier_of(t)) + cv;
}
consteval std::string sig(std::meta::info f) {
    using namespace std::meta;
    // a specialization of a function template has no identifier of its own
    std::string s(identifier_of(has_template_arguments(f) ? template_of(f) : f));
    s += "(";
    bool first = true;
    for (info p : params(f)) {
        if (!first) s += ", ";
        first = false;
        s += spell(type_of(p));
        if (has_identifier(p)) {
            s += " ";
            s += identifier_of(p);
        }
        if (has_default_argument(p)) s += " = ?";
    }
    if (is_vararg_function(f)) s += first ? "..." : ", ...";
    s += ")";
    if (is_const(f)) s += " const";
    if (is_noexcept(f)) s += " noexcept";
    s += " -> ";
    s += spell(return_type_of(f));
    return s;
}
consteval bool takes(std::meta::info f, std::initializer_list<std::meta::info> types) {
    auto ps = params(f);
    if (ps.size() != types.size()) return false;
    std::size_t i = 0;
    for (std::meta::info t : types)
        if (!std::meta::is_same_type(std::meta::type_of(ps[i++]), t)) return false;
    return true;
}
}  // namespace detail

// ------------------------------------------------------------------ static facts
template <std::meta::info F> constexpr std::size_t arity = detail::params(F).size();
template <std::meta::info F>
constexpr std::size_t required_arity =
    std::ranges::count_if(detail::params(F), [](std::meta::info p) { return !std::meta::has_default_argument(p); });
template <std::meta::info F> using param_tuple = [:detail::decayed_tuple(F):];
template <std::meta::info F> using return_type = [:std::meta::return_type_of(F):];
template <std::meta::info F>
constexpr auto param_names = [] consteval {
    std::array<std::string_view, arity<F>> names{};
    auto ps = detail::params(F);
    for (std::size_t i = 0; i < names.size(); ++i)
        if (std::meta::has_identifier(ps[i])) names[i] = std::meta::identifier_of(ps[i]);
    return names;
}();
template <std::meta::info F> constexpr bool is_variadic = std::meta::is_vararg_function(F);
template <std::meta::info F>
constexpr bool has_explicit_object =
    std::ranges::any_of(std::meta::parameters_of(F), std::meta::is_explicit_object_parameter);
template <std::meta::info F> constexpr std::string_view signature = std::define_static_string(detail::sig(F));

template <class Fn>
    requires std::is_function_v<Fn>
consteval std::string_view signature_of(Fn& fn) {
    return std::define_static_string(detail::sig(std::meta::reflect_function(fn)));
}

// ------------------------------------------------------------------ lookup
consteval std::meta::info find_overload(std::meta::info scope, std::string_view name,
                                        std::initializer_list<std::meta::info> param_types) {
    using namespace std::meta;
    for (info m : members_of(scope, access_context::unchecked()))
        if (is_function(m) && has_identifier(m) && identifier_of(m) == name && detail::takes(m, param_types)) return m;
    return info{};
}
consteval std::meta::info find_constructor(std::meta::info cls, std::initializer_list<std::meta::info> param_types) {
    using namespace std::meta;
    for (info m : members_of(cls, access_context::unchecked()))
        if (is_constructor(m) && detail::takes(m, param_types)) return m;
    return info{};
}

// ------------------------------------------------------------------ calling
template <std::meta::info F, class Tuple> constexpr decltype(auto) apply(Tuple&& args) {
    return [&]<std::size_t... I>(std::index_sequence<I...>) -> decltype(auto) {
        return [:F:](std::get<I>(std::forward<Tuple>(args))...);
    }(std::make_index_sequence<std::tuple_size_v<std::remove_cvref_t<Tuple>>>{});
}
template <std::meta::info F, class Obj, class Tuple> constexpr decltype(auto) apply(Obj&& obj, Tuple&& args) {
    return [&]<std::size_t... I>(std::index_sequence<I...>) -> decltype(auto) {
        return std::forward<Obj>(obj).[:F:](std::get<I>(std::forward<Tuple>(args))...);
    }(std::make_index_sequence<std::tuple_size_v<std::remove_cvref_t<Tuple>>>{});
}

namespace detail {
template <class T> T parse(std::string_view s) {
    if constexpr (std::same_as<T, bool>) {
        return s == "true";
    } else if constexpr (std::is_arithmetic_v<T>) {
        T v{};
        std::from_chars(s.data(), s.data() + s.size(), v);
        return v;
    } else {
        return T(s);
    }
}
template <class T> std::string render(const T& v) {
    if constexpr (std::same_as<T, bool>) return v ? "true" : "false";
    else if constexpr (std::is_arithmetic_v<T>) return std::format("{}", v);
    else return std::string(v);
}
// calls `call` with exactly K arguments parsed from text
template <std::meta::info F, std::size_t K, class Call>
std::string call_with(Call& call, std::span<const std::string_view> a) {
    return [&]<std::size_t... I>(std::index_sequence<I...>) -> std::string {
        if constexpr (std::is_void_v<return_type<F>>) {
            call(parse<std::tuple_element_t<I, param_tuple<F>>>(a[I])...);
            return {};
        } else {
            return render(call(parse<std::tuple_element_t<I, param_tuple<F>>>(a[I])...));
        }
    }(std::make_index_sequence<K>{});
}
// if F accepts a.size() arguments: call it, store the result and return true
template <std::meta::info F, class Call>
bool try_call(Call call, std::span<const std::string_view> a, std::string& out) {
    constexpr std::size_t lo = required_arity<F>, hi = arity<F>;
    if (a.size() < lo || a.size() > hi) return false;
    [&]<std::size_t... D>(std::index_sequence<D...>) {
        (void)((a.size() == lo + D ? (out = call_with<F, lo + D>(call, a), true) : false) || ...);
    }(std::make_index_sequence<hi - lo + 1>{});
    return true;
}
// public named functions of a namespace / static or non-static member functions of a class
consteval std::vector<std::meta::info> commands(std::meta::info scope, bool nonstatic) {
    using namespace std::meta;
    std::vector<info> out;
    for (info m : members_of(scope, access_context::unprivileged())) {
        // note: a literal operator has an identifier (its suffix) but is not a command
        if (!is_function(m) || !has_identifier(m) || is_literal_operator(m) || is_deleted(m)) continue;
        if (is_type(scope) && is_static_member(m) == nonstatic) continue;
        out.push_back(m);
    }
    return out;
}
}  // namespace detail

template <std::meta::info S> std::string dispatch(std::string_view name, std::span<const std::string_view> args) {
    std::string out;
    template for (constexpr std::meta::info m : std::define_static_array(detail::commands(S, false))) {
        if (name == std::meta::identifier_of(m) &&
            detail::try_call<m>([](auto&&... xs) -> decltype(auto) { return [:m:](std::forward<decltype(xs)>(xs)...); },
                                args, out))
            return out;
    }
    throw std::out_of_range("no such command");
}
template <std::meta::info S, class Obj>
std::string dispatch(Obj& obj, std::string_view name, std::span<const std::string_view> args) {
    std::string out;
    template for (constexpr std::meta::info m : std::define_static_array(detail::commands(S, true))) {
        if (name == std::meta::identifier_of(m) &&
            detail::try_call<m>(
                [&obj](auto&&... xs) -> decltype(auto) { return obj.[:m:](std::forward<decltype(xs)>(xs)...); }, args,
                out))
            return out;
    }
    throw std::out_of_range("no such command");
}

// ------------------------------------------------------------------ inside a function
consteval std::vector<std::meta::info> argument_variables(std::meta::info f = std::meta::current_function()) {
    std::vector<std::meta::info> out;
    for (std::meta::info p : std::meta::parameters_of(f)) out.push_back(std::meta::variable_of(p));
    return out;
}

}  // namespace sol
