#pragma once
#include <algorithm>
#include <cstddef>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sol {
using std::meta::info;

// --- strings as constant template arguments
template <std::size_t N> struct fixed_string {
    char data[N]{};
    constexpr fixed_string(const char (&s)[N]) { std::copy_n(s, N, data); }
    constexpr std::string_view view() const { return {data, N - 1}; }
};

namespace detail {
consteval std::vector<info> fields(info cls) {
    return nonstatic_data_members_of(cls, std::meta::access_context::unchecked());
}
consteval info named(info type, std::string_view name) { return data_member_spec(type, {.name = name}); }
consteval std::vector<info> numbered(std::initializer_list<info> types) {
    std::vector<info> specs;
    std::size_t i = 0;
    for (info t : types) specs.push_back(named(t, "_" + std::to_string(i++)));
    return specs;
}
}  // namespace detail

// --- data member descriptions
consteval bool is_field_spec(info r) { return is_data_member_spec(r); }

consteval std::vector<info> field_specs(info cls) {
    std::vector<info> specs;
    // unnamed bit-fields are members of the class but not non-static data members
    for (info m : members_of(cls, std::meta::access_context::unchecked())) {
        if (!is_nonstatic_data_member(m) && !is_bit_field(m)) continue;
        std::meta::data_member_options opt;
        if (has_identifier(m)) opt.name = identifier_of(m);
        if (is_bit_field(m))
            opt.bit_width = static_cast<int>(bit_size_of(m));
        else if (alignment_of(m) != alignment_of(type_of(m)))
            opt.alignment = static_cast<int>(alignment_of(m));
        specs.push_back(data_member_spec(type_of(m), opt));
    }
    return specs;
}

consteval bool define_like(info target, info source) {
    if (is_complete_type(target)) return false;
    define_aggregate(target, field_specs(source));
    return true;
}

// --- struct of vectors
namespace detail {
template <class T> struct soa_columns {
    struct type;
    consteval {
        std::vector<info> specs;
        for (info m : fields(^^T)) specs.push_back(named(substitute(^^std::vector, {type_of(m)}), identifier_of(m)));
        define_aggregate(^^type, specs);
    }
};
template <class T> constexpr auto members_of_type = std::define_static_array(fields(^^T));
}  // namespace detail

template <class T> struct soa : detail::soa_columns<T>::type {
    using columns = detail::soa_columns<T>::type;
    constexpr std::size_t size() const {
        const auto& [... cols] = static_cast<const columns&>(*this);
        return cols...[0].size();
    }
    constexpr void push_back(const T& v) {
        template for (constexpr std::size_t i : std::views::iota(0uz, detail::members_of_type<T>.size()))
            this->[:detail::members_of_type<columns>[i]:].push_back(v.[:detail::members_of_type<T>[i]:]);
    }
    constexpr T get(std::size_t i) const {
        const auto& [... cols] = static_cast<const columns&>(*this);
        return T{cols[i]...};
    }
};

// --- pack -> struct / union with members _0, _1, ...
namespace detail {
template <class... Ts> struct record_impl {
    struct type;
    consteval { define_aggregate(^^type, numbered({^^Ts...})); }
};
template <class... Ts> struct union_impl {
    union type;
    consteval { define_aggregate(^^type, numbered({^^Ts...})); }
};
}  // namespace detail
template <class... Ts> using record = detail::record_impl<Ts...>::type;
template <class... Ts> using union_of = detail::union_impl<Ts...>::type;

// --- (name, type) pairs
template <fixed_string Name, class T> struct field {
    static constexpr std::string_view name = Name.view();
    using type = T;
};
namespace detail {
template <class... Fs> struct struct_impl {
    struct type;
    consteval { define_aggregate(^^type, {named(^^typename Fs::type, Fs::name)...}); }
};
}  // namespace detail
template <class... Fields> using make_struct = detail::struct_impl<Fields...>::type;

// --- bit-fields
template <fixed_string Name, int Width> struct bits {
    static consteval info spec() { return data_member_spec(^^unsigned, {.name = Name.view(), .bit_width = Width}); }
};
template <int Width> struct pad {
    static consteval info spec() { return data_member_spec(^^unsigned, {.bit_width = Width}); }
};
namespace detail {
template <class... Fs> struct bit_impl {
    struct type;
    consteval { define_aggregate(^^type, {Fs::spec()...}); }
};
}  // namespace detail
template <class... Fields> using bit_record = detail::bit_impl<Fields...>::type;
template <fixed_string... Names> using packed_flags = bit_record<bits<Names, 1>...>;

// --- transformed copies of a struct
namespace detail {
template <class T> struct optional_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        for (info m : fields(^^T)) specs.push_back(named(substitute(^^std::optional, {type_of(m)}), identifier_of(m)));
        define_aggregate(^^type, specs);
    }
};
template <class T, std::size_t A> struct aligned_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        for (info m : fields(^^T))
            specs.push_back(data_member_spec(type_of(m), {.name = identifier_of(m), .alignment = static_cast<int>(A)}));
        define_aggregate(^^type, specs);
    }
};
template <class A, class B> struct pair_impl {
    struct type;
    consteval {
        define_aggregate(^^type, {data_member_spec(^^A, {.name = "first", .no_unique_address = true}),
                                  data_member_spec(^^B, {.name = "second", .no_unique_address = true})});
    }
};
template <class T, fixed_string Prefix, fixed_string Suffix> struct renamed_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        for (info m : fields(^^T))
            specs.push_back(named(type_of(m), std::string(Prefix.view()) + std::string(identifier_of(m)) + std::string(Suffix.view())));
        define_aggregate(^^type, specs);
    }
};
consteval bool names_disjoint(info a, info b) {
    for (info x : fields(a))
        for (info y : fields(b))
            if (identifier_of(x) == identifier_of(y)) return false;
    return true;
}
template <class A, class B> struct merged_impl {
    struct type;
    consteval {
        std::vector<info> specs;
        for (info c : {^^A, ^^B})
            for (info m : fields(c)) specs.push_back(named(type_of(m), identifier_of(m)));
        define_aggregate(^^type, specs);
    }
};
}  // namespace detail
template <class T> using optionalized = detail::optional_impl<T>::type;
template <class T, std::size_t A> using over_aligned = detail::aligned_impl<T, A>::type;
template <class A, class B> using compressed_pair = detail::pair_impl<A, B>::type;
template <class T, fixed_string Prefix, fixed_string Suffix> using renamed = detail::renamed_impl<T, Prefix, Suffix>::type;
template <class A, class B> constexpr bool can_merge = detail::names_disjoint(^^A, ^^B);
template <class A, class B> using merged = detail::merged_impl<A, B>::type;
}  // namespace sol
