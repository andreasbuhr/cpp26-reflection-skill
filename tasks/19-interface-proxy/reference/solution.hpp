#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <meta>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace sol {
using std::meta::info;

// strings as constant template arguments: d.call<"slot">(...)
template <std::size_t N> struct fixed_string {
    char data[N]{};
    constexpr fixed_string(const char (&s)[N]) { std::copy_n(s, N, data); }
    constexpr std::string_view view() const { return {data, N - 1}; }
};

// annotation: [[=sol::slot{"name"}]] on an interface function names its slot.
// (A `const char*` to the literal itself could not be read back from the annotation.)
struct slot {
    const char* name;
    consteval slot(std::string_view s) : name(std::define_static_string(s)) {}
};

namespace impl {
constexpr auto pub = std::meta::access_context::unprivileged();

// ---- the interface functions of I, in declaration order
// is_function: no templates; has_identifier: no constructors, destructor, operators, conversions
consteval std::vector<info> functions_of(info I) {
    std::vector<info> v;
    for (info b : bases_of(I, pub)) v.append_range(functions_of(type_of(b)));  // public bases first
    for (info m : members_of(I, pub))
        if (is_function(m) && has_identifier(m) && !is_static_member(m)) v.push_back(m);
    return v;
}
consteval const char* explicit_slot(info f) {
    for (info a : annotations_of(f))
        if (remove_const(type_of(a)) == ^^slot) return extract<slot>(a).name;  // annotation types are const
    return nullptr;
}
consteval std::vector<std::string> slot_names(info I) {
    std::vector<info> fs = functions_of(I);
    std::vector<std::string> names;
    for (std::size_t i = 0; i < fs.size(); ++i) {
        if (const char* given = explicit_slot(fs[i])) {
            names.emplace_back(given);
            continue;
        }
        std::size_t same = 0, before = 0;
        for (std::size_t j = 0; j < fs.size(); ++j)
            if (!explicit_slot(fs[j]) && identifier_of(fs[j]) == identifier_of(fs[i])) {
                ++same;
                if (j < i) ++before;
            }
        std::string n(identifier_of(fs[i]));
        if (same > 1) n += "_" + std::to_string(before);
        names.push_back(n);
    }
    return names;
}
consteval info result_of(info f) { return dealias(return_type_of(f)); }  // return_type_of keeps aliases

// ---- R (*)([const] void*, P...) [noexcept] from the reflection of a member function
template <class R, bool NX, class... P> using slot_fn = R (*)(void*, P...) noexcept(NX);
template <class R, bool NX, class... P> using const_slot_fn = R (*)(const void*, P...) noexcept(NX);
consteval info slot_type(info f) {
    std::vector<info> args{result_of(f), std::meta::reflect_constant(is_noexcept(f))};
    for (info p : parameters_of(f)) args.push_back(type_of(p));
    return dealias(substitute(is_const(f) ? ^^const_slot_fn : ^^slot_fn, args));
}

// ---- generated aggregates (one nested incomplete class per interface, completed in place)
template <class I> struct vtable_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        std::vector<std::string> names = slot_names(^^I);
        std::size_t i = 0;
        for (info f : functions_of(^^I)) specs.push_back(data_member_spec(slot_type(f), {.name = names[i++]}));
        define_aggregate(^^type, specs);
    }
};
template <class I> struct counters_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        for (const std::string& n : slot_names(^^I)) specs.push_back(data_member_spec(^^std::size_t, {.name = n}));
        define_aggregate(^^type, specs);
    }
};
template <class I> struct results_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        std::vector<std::string> names = slot_names(^^I);
        std::size_t i = 0;
        for (info f : functions_of(^^I)) {
            if (result_of(f) != ^^void)
                specs.push_back(data_member_spec(remove_cvref(result_of(f)), {.name = names[i]}));
            ++i;
        }
        define_aggregate(^^type, specs);
    }
};

// ---- conformance: does member g of some class implement interface function f?
consteval bool implements_fn(info g, info f) {
    if (!is_function(g) || !has_identifier(g) || is_static_member(g) || is_deleted(g)) return false;
    if (identifier_of(g) != identifier_of(f)) return false;
    if (is_lvalue_reference_qualified(g) || is_rvalue_reference_qualified(g)) return false;
    if (is_noexcept(f) && !is_noexcept(g)) return false;
    if (result_of(g) != result_of(f)) return false;
    std::vector<info> pf = parameters_of(f), pg = parameters_of(g);
    bool g_const = is_const(g);
    if (!pg.empty() && is_explicit_object_parameter(pg[0])) {  // void f(this [const] T& self, ...)
        g_const = is_const_type(remove_reference(type_of(pg[0])));
        pg.erase(pg.begin());
    }
    if (is_const(f) && !g_const) return false;
    if (pg.size() < pf.size()) return false;
    for (std::size_t i = 0; i < pg.size(); ++i)
        if (i < pf.size() ? type_of(pg[i]) != type_of(pf[i]) : !has_default_argument(pg[i])) return false;
    return true;
}
consteval info find_impl(info T, info f) {
    for (info g : members_of(T, pub))
        if (implements_fn(g, f)) return g;
    return info{};
}

// ---- signature text
template <auto V> constexpr long long as_long_long = V;  // extract<> needs the exact type of a constant
consteval std::string spell(info t) {
    if (!is_type(t))  // constant template argument
        return type_of(t) == ^^bool ? (extract<bool>(t) ? "true" : "false")
                                    : std::to_string(extract<long long>(substitute(^^as_long_long, {t})));
    if (is_lvalue_reference_type(t)) return spell(remove_reference(t)) + "&";
    if (is_rvalue_reference_type(t)) return spell(remove_reference(t)) + "&&";
    if (is_const_type(t)) return spell(remove_const(t)) + " const";
    if (is_pointer_type(t)) return spell(remove_pointer(t)) + "*";
    if (t == dealias(^^std::string)) return "string";
    if (t == ^^void) return "void";
    if (t == ^^bool) return "bool";
    if (t == ^^char) return "char";
    if (t == ^^int) return "int";
    if (t == ^^long) return "long";
    if (t == ^^float) return "float";
    if (t == ^^double) return "double";
    if (has_template_arguments(t)) {
        std::string s(identifier_of(template_of(t)));
        s += "<";
        bool first = true;
        for (info a : template_arguments_of(t)) {
            if (!first) s += ", ";
            first = false;
            s += spell(a);
        }
        return s + ">";
    }
    return std::string(identifier_of(t));
}
consteval std::string signature_of(info f) {
    std::string s(identifier_of(f));
    s += "(";
    bool first = true;
    for (info p : parameters_of(f)) {
        if (!first) s += ", ";
        first = false;
        s += spell(type_of(p));
    }
    s += ")";
    if (is_const(f)) s += " const";
    if (is_noexcept(f)) s += " noexcept";
    return s + " -> " + spell(result_of(f));
}
consteval std::vector<info> missing_fns(info T, info I) {
    std::vector<info> v;
    for (info f : functions_of(I))
        if (find_impl(T, f) == info{}) v.push_back(f);
    return v;
}
consteval std::vector<info> all_fns(info, info I) { return functions_of(I); }
template <info Which, class T, class I> constexpr std::size_t n_listed = [:Which:](^^T, ^^I).size();
// a static array of string_view: define_static_array cannot hold string_view elements
template <info Which, class T, class I> constexpr auto listed = [] {
    std::array<std::string_view, n_listed<Which, T, I>> a{};
    std::size_t i = 0;
    for (info f : [:Which:](^^T, ^^I)) a[i++] = std::define_static_string(signature_of(f));
    return a;
}();

template <class I> constexpr auto fns = std::define_static_array(functions_of(^^I));
template <class C>
constexpr auto fields = std::define_static_array(nonstatic_data_members_of(^^C, std::meta::access_context::unchecked()));
consteval info field_named(info cls, std::string_view name) {
    for (info m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
        if (identifier_of(m) == name) return m;
    throw std::meta::exception("no slot of that name", cls);
}
// `Ptr` is `void*` or `const void*`: the matching pointer to T
template <class Ptr, class T>
using self_ptr = std::conditional_t<std::is_const_v<std::remove_pointer_t<Ptr>>, const T*, T*>;
}  // namespace impl

template <class I> using vtable = impl::vtable_impl<I>::type;
template <class I> using counters = impl::counters_impl<I>::type;
template <class I> using results = impl::results_impl<I>::type;

template <class T, class I> constexpr bool implements = impl::n_listed<^^impl::missing_fns, T, I> == 0;
template <class T, class I>
constexpr std::span<const std::string_view> missing{impl::listed<^^impl::missing_fns, T, I>};
template <class I>
constexpr std::span<const std::string_view> signatures{impl::listed<^^impl::all_fns, void, I>};

namespace impl {
// A generic lambda without captures converts to exactly the function pointer type of the slot:
// `auto* self` deduces [const] void, `auto... args` deduces the parameter types (references included).
template <class T, class I> constexpr vtable<I> make_vtable() {
    vtable<I> vt{};
    template for (constexpr std::size_t k : std::views::iota(0uz, fns<I>.size())) {
        constexpr info f = fns<I>[k];
        constexpr info g = find_impl(^^T, f);
        vt.[:fields<vtable<I>>[k]:] =
            [](auto* self, auto... args) noexcept(is_noexcept(f)) -> typename [:result_of(f):] {
                return static_cast<self_ptr<decltype(self), T>>(self)->[:g:](static_cast<decltype(args)&&>(args)...);
            };
    }
    return vt;
}
}  // namespace impl

template <class T, class I> constexpr vtable<I> vtable_for = impl::make_vtable<T, I>();

template <class I> class dyn {
    void* obj_;
    const vtable<I>* vt_;

public:
    template <class T>
        requires implements<T, I>
    constexpr dyn(T& obj) : obj_(&obj), vt_(&vtable_for<T, I>) {}
    constexpr dyn(void* object, const vtable<I>* table) : obj_(object), vt_(table) {}
    constexpr void* object() const { return obj_; }
    constexpr const vtable<I>* table() const { return vt_; }
    template <fixed_string Slot, class... A> constexpr decltype(auto) call(A&&... args) const {
        return (vt_->[:impl::field_named(^^vtable<I>, Slot.view()):])(obj_, std::forward<A>(args)...);
    }
    template <fixed_string Name, class... A> constexpr decltype(auto) invoke(A&&... args) const {
        template for (constexpr std::size_t k : std::views::iota(0uz, impl::fns<I>.size())) {
            constexpr info slot = impl::fields<vtable<I>>[k];
            if constexpr (identifier_of(impl::fns<I>[k]) == Name.view() &&
                          std::is_invocable_v<typename [:type_of(slot):], void*, A...>)
                return (vt_->[:slot:])(obj_, std::forward<A>(args)...);
        }
    }
};

template <class I> class logged {
    dyn<I> inner_;
    mutable std::vector<std::string> log_;

    static constexpr vtable<I> make() {
        vtable<I> vt{};
        template for (constexpr std::size_t k : std::views::iota(0uz, impl::fns<I>.size())) {
            constexpr info f = impl::fns<I>[k];
            constexpr info slot = impl::fields<vtable<I>>[k];
            vt.[:slot:] = [](auto* self, auto... args) noexcept(is_noexcept(f)) -> typename [:impl::result_of(f):] {
                const logged* me = static_cast<const logged*>(self);
                me->log_.push_back(std::string(identifier_of(f)) + "(" + std::to_string(sizeof...(args)) + ")");
                return (me->inner_.table()->[:slot:])(me->inner_.object(), static_cast<decltype(args)&&>(args)...);
            };
        }
        return vt;
    }
    static constexpr vtable<I> table_ = make();

public:
    explicit logged(dyn<I> inner) : inner_(inner) {}
    dyn<I> as_dyn() { return dyn<I>(this, &table_); }
    const std::vector<std::string>& log() const { return log_; }
};

template <class I> struct mock {
    counters<I> calls{};
    results<I> returns{};
    dyn<I> as_dyn() { return dyn<I>(this, &table_); }

private:
    static constexpr vtable<I> make() {
        vtable<I> vt{};
        template for (constexpr std::size_t k : std::views::iota(0uz, impl::fns<I>.size())) {
            constexpr info f = impl::fns<I>[k];
            constexpr info slot = impl::fields<vtable<I>>[k];
            vt.[:slot:] = [](auto* self, auto...) noexcept(is_noexcept(f)) -> typename [:impl::result_of(f):] {
                mock* me = const_cast<mock*>(static_cast<const mock*>(self));
                ++me->calls.[:impl::fields<counters<I>>[k]:];
                if constexpr (impl::result_of(f) != ^^void)
                    return me->returns.[:impl::field_named(^^results<I>, identifier_of(slot)):];
            };
        }
        return vt;
    }
    static constexpr vtable<I> table_ = make();
};
}  // namespace sol
