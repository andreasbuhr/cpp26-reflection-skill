#include "solution.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
using namespace std::string_view_literals;

namespace zoo {
enum class Fruit { apple, pear = 5, plum, fig = 5, last = plum, quince = -2 };
enum Legacy : unsigned char { LA = 200, LB = 1, LC = 255 };
enum class Opaque : int;                 // declared, never defined
enum OpaqueOld : short;                  // declared, never defined
enum class Nothing {};
enum class Mask : unsigned long long {
    none = 0, read = 1, write = 2, exec = 4, rw = 3, top = 1ull << 63, r2 = 1, all = ~0ull
};
enum class Tiny : signed char { mid = 0, lo = -128, hi = 127, also_lo = -128 };
enum Wide { w_small = -1, w_big = 0x1'0000'0000, w_zero = 0 };
enum class Switch : bool { off, on };
enum class Letter : char { a = 'a', z = 'z' };
enum class Bits : unsigned { a = 1, b = 2, c = 4, c_again = 4, ab = 3 };
enum SignedFlags : short { sf_lo = 1, sf_hi = short(0x8000 - 0x10000), sf_mid = 0x100 };
struct Holder {
    enum Kind { k_a, k_b, k_c };
    enum { anon_a, anon_b = 7 } field;
    enum class Inner : long { only = -5 };
};
typedef enum { td_x = 4, td_y } TdEnum;
struct NotAnEnum { int v; };
using FruitAlias = Fruit;
}  // namespace zoo
using namespace zoo;
using Unnamed = decltype(Holder::field);

// --- is_reflectable_enum
static_assert(sol::is_reflectable_enum<Fruit> && sol::is_reflectable_enum<Legacy> && sol::is_reflectable_enum<Nothing>);
static_assert(sol::is_reflectable_enum<Unnamed> && sol::is_reflectable_enum<Holder::Inner> && sol::is_reflectable_enum<Wide>);
static_assert(!sol::is_reflectable_enum<Opaque> && !sol::is_reflectable_enum<OpaqueOld>);
static_assert(!sol::is_reflectable_enum<int> && !sol::is_reflectable_enum<NotAnEnum> && !sol::is_reflectable_enum<void>);
static_assert(!sol::is_reflectable_enum<Fruit*> && !sol::is_reflectable_enum<std::string>);

template <class E> concept can_to_string = requires(E e) { sol::enum_to_string(e); };
template <class E> concept can_from_string = requires { sol::enum_from_string<E>("x"sv); };
template <class E> concept can_flags = requires(E e) { sol::flags_to_string(e); };
static_assert(can_to_string<Fruit> && can_from_string<Fruit> && can_flags<Mask>);
static_assert(!can_to_string<Opaque> && !can_from_string<Opaque> && !can_flags<Opaque>);
static_assert(!can_to_string<int> && !can_from_string<NotAnEnum> && !can_flags<OpaqueOld>);

// --- counts
static_assert(sol::enum_count<Fruit> == 6 && sol::enum_count<Legacy> == 3 && sol::enum_count<Nothing> == 0);
static_assert(sol::enum_count<Mask> == 8 && sol::enum_count<Unnamed> == 2 && sol::enum_count<Holder::Kind> == 3);
static_assert(sol::enum_count<FruitAlias> == 6 && sol::enum_count<TdEnum> == 2);
static_assert(sol::enum_unique_count<Fruit> == 4 && sol::enum_unique_count<Mask> == 7 && sol::enum_unique_count<Nothing> == 0);
static_assert(sol::enum_unique_count<Tiny> == 3 && sol::enum_unique_count<Bits> == 4);

// --- values / names
static_assert(std::is_same_v<decltype(sol::enum_values<Fruit>), const std::array<Fruit, 6>>);
static_assert(std::is_same_v<decltype(sol::enum_names<Legacy>), const std::array<std::string_view, 3>>);
static_assert(sol::enum_values<Fruit> ==
              std::array{Fruit::apple, Fruit::pear, Fruit::plum, Fruit::fig, Fruit::last, Fruit::quince});
static_assert(sol::enum_names<Fruit> == std::array{"apple"sv, "pear"sv, "plum"sv, "fig"sv, "last"sv, "quince"sv});
static_assert(sol::enum_values<Legacy> == std::array{LA, LB, LC});
static_assert(sol::enum_names<Legacy> == std::array{"LA"sv, "LB"sv, "LC"sv});
static_assert(sol::enum_values<Nothing>.empty() && sol::enum_names<Nothing>.empty());
static_assert(sol::enum_values<Unnamed>[1] == Holder::anon_b && sol::enum_names<Unnamed>[1] == "anon_b");
static_assert(sol::enum_names<Holder::Inner>[0] == "only" && sol::enum_values<Holder::Inner>[0] == Holder::Inner::only);
static_assert(sol::enum_values<Switch> == std::array{Switch::off, Switch::on});
static_assert(sol::enum_values<Mask>[5] == Mask::top && sol::enum_names<Mask>[7] == "all");
static_assert(sol::enum_names<TdEnum> == std::array{"td_x"sv, "td_y"sv});
constexpr std::array<int, sol::enum_values<Wide>.size()> sized_by_enum{};   // usable as a constant
static_assert(sized_by_enum.size() == 3);

// --- type name
static_assert(sol::enum_type_name<Fruit> == "Fruit" && sol::enum_type_name<Legacy> == "Legacy");
static_assert(sol::enum_type_name<Holder::Kind> == "Kind" && sol::enum_type_name<Holder::Inner> == "Inner");
static_assert(sol::enum_type_name<FruitAlias> == "Fruit");
static_assert(sol::enum_type_name<Unnamed> == "" && sol::enum_type_name<Unnamed>.empty());

// --- to_string / from_string / index / names_of
static_assert(sol::enum_to_string(Fruit::apple) == "apple" && sol::enum_to_string(Fruit::quince) == "quince");
static_assert(sol::enum_to_string(Fruit::fig) == "pear" && sol::enum_to_string(Fruit::last) == "plum");
static_assert(sol::enum_to_string(Fruit(77)) == "" && sol::enum_to_string(Nothing{}) == "");
static_assert(sol::enum_to_string(LC) == "LC" && sol::enum_to_string(Legacy(0)).empty());
static_assert(sol::enum_to_string(Holder::anon_b) == "anon_b" && sol::enum_to_string(Holder::k_c) == "k_c");
static_assert(sol::enum_to_string(Switch::on) == "on" && sol::enum_to_string(Letter::z) == "z");
static_assert(sol::enum_to_string(Mask::top) == "top" && sol::enum_to_string(Mask::all) == "all");
static_assert(sol::enum_to_string(Mask::r2) == "read" && sol::enum_to_string(Tiny::also_lo) == "lo");
static_assert(sol::enum_to_string(w_big) == "w_big" && sol::enum_to_string(td_y) == "td_y");
static_assert(std::is_same_v<decltype(sol::enum_to_string(Fruit::fig)), std::string_view>);

static_assert(sol::enum_from_string<Fruit>("fig") == Fruit::pear && sol::enum_from_string<Fruit>("last") == Fruit::plum);
static_assert(sol::enum_from_string<Fruit>("quince") == Fruit::quince);
static_assert(!sol::enum_from_string<Fruit>("Fig") && !sol::enum_from_string<Fruit>("") && !sol::enum_from_string<Fruit>("figs"));
static_assert(!sol::enum_from_string<Fruit>("fi") && !sol::enum_from_string<Nothing>("x"));
static_assert(sol::enum_from_string<Legacy>("LC") == LC && sol::enum_from_string<Mask>("top") == Mask::top);
static_assert(sol::enum_from_string<Unnamed>("anon_a") == Holder::anon_a);
static_assert(std::is_same_v<decltype(sol::enum_from_string<Tiny>("lo")), std::optional<Tiny>>);

static_assert(sol::enum_index(Fruit::apple) == 0u && sol::enum_index(Fruit::last) == 2u && sol::enum_index(Fruit::fig) == 1u);
static_assert(sol::enum_index(Fruit::quince) == 5u && !sol::enum_index(Fruit(1)) && !sol::enum_index(Nothing(3)));
static_assert(sol::enum_index(Tiny::also_lo) == 1u && sol::enum_index(Mask::all) == 7u);
static_assert(std::is_same_v<decltype(sol::enum_index(LA)), std::optional<std::size_t>>);

static_assert(sol::enum_names_of(Fruit::plum) == std::vector{"plum"sv, "last"sv});
static_assert(sol::enum_names_of(Fruit::fig) == std::vector{"pear"sv, "fig"sv});
static_assert(sol::enum_names_of(Fruit::apple) == std::vector{"apple"sv} && sol::enum_names_of(Fruit(99)).empty());
static_assert(sol::enum_names_of(Mask::read) == std::vector{"read"sv, "r2"sv});

// --- contains / min / max
static_assert(sol::enum_contains<Legacy>(200) && sol::enum_contains<Legacy>(255) && !sol::enum_contains<Legacy>(2));
static_assert(sol::enum_contains<Fruit>(-2) && sol::enum_contains<Fruit>(6) && !sol::enum_contains<Fruit>(1));
static_assert(sol::enum_contains<Mask>(1ull << 63) && sol::enum_contains<Mask>(~0ull) && !sol::enum_contains<Mask>(1ull << 62));
static_assert(sol::enum_contains<Wide>(0x1'0000'0000) && !sol::enum_contains<Wide>(1));
static_assert(sol::enum_contains<Switch>(true) && sol::enum_contains<Letter>('z') && !sol::enum_contains<Letter>('b'));
static_assert(!sol::enum_contains<Nothing>(0));
static_assert(sol::enum_min<Tiny> == Tiny::lo && sol::enum_max<Tiny> == Tiny::hi);
static_assert(sol::enum_min<Legacy> == LB && sol::enum_max<Legacy> == LC);
static_assert(sol::enum_min<Fruit> == Fruit::quince && sol::enum_max<Fruit> == Fruit::plum);
static_assert(sol::enum_min<Mask> == Mask::none && sol::enum_max<Mask> == Mask::all);
static_assert(sol::enum_min<Wide> == w_small && sol::enum_max<Wide> == w_big);
static_assert(sol::enum_min<Holder::Inner> == Holder::Inner::only && sol::enum_max<Holder::Inner> == Holder::Inner::only);
static_assert(std::is_same_v<decltype(sol::enum_min<Tiny>), const Tiny>);

// --- for_each_enumerator: every call gets its own type
template <class E> constexpr long long tally() {
    long long n = 0;
    sol::for_each_enumerator<E>([&]<E V>(std::integral_constant<E, V>, std::string_view name) {
        n = n * 100 + static_cast<long long>(V) * 10 + static_cast<long long>(name.size());
    });
    return n;
}
static_assert(tally<Bits>() == (((11 * 100 + 21) * 100 + 41) * 100 + 47) * 100 + 32);
static_assert(tally<Nothing>() == 0);
static_assert(tally<Holder::Kind>() == (3 * 100 + 13) * 100 + 23);
struct PickPear {
    std::string_view hit;
    int others = 0;
    constexpr void operator()(std::integral_constant<Fruit, Fruit::pear>, std::string_view n) { if (hit.empty()) hit = n; else ++others; }
    template <Fruit V> constexpr void operator()(std::integral_constant<Fruit, V>, std::string_view) { ++others; }
};
constexpr PickPear pick_pear() { PickPear p; sol::for_each_enumerator<Fruit>(p); return p; }
static_assert(pick_pear().hit == "pear" && pick_pear().others == 5);   // "fig" is the same value: second hit counts as other

// --- flags
static_assert(sol::flags_to_string(Mask(5)) == "read|exec");
static_assert(sol::flags_to_string(Mask::rw) == "read|write");
static_assert(sol::flags_to_string(Mask::none) == "none");
static_assert(sol::flags_to_string(Mask::top) == "top");
static_assert(sol::flags_to_string(Mask((1ull << 63) | 0x30 | 2)) == "write|top|0x30");
static_assert(sol::flags_to_string(Mask(0x8)) == "0x8");
static_assert(sol::flags_to_string(Mask::all) == "read|write|exec|top|0x7ffffffffffffff8");
static_assert(sol::flags_to_string(Bits(0)) == "0" && sol::flags_to_string(Nothing(0)) == "0");
static_assert(sol::flags_to_string(Bits(7)) == "a|b|c" && sol::flags_to_string(Bits::ab) == "a|b");
static_assert(sol::flags_to_string(Bits(0xABC00004u)) == "c|0xabc00000");
static_assert(sol::flags_to_string(Nothing(6)) == "0x6");
static_assert(sol::flags_to_string(Legacy(3)) == "LB|0x2");
static_assert(sol::flags_to_string(SignedFlags(sf_hi | sf_lo)) == "sf_lo|sf_hi");
static_assert(sol::flags_to_string(SignedFlags(-1)) == "sf_lo|sf_hi|sf_mid|0x7efe");
static_assert(sol::flags_to_string(Tiny(-128)) == "lo" && sol::flags_to_string(Tiny(-64)) == "lo|0x40" && sol::flags_to_string(Tiny(0)) == "mid");
static_assert(std::is_same_v<decltype(sol::flags_to_string(Bits::a)), std::string>);

int main() {
    volatile int six = 6, five = 5;
    assert(sol::enum_to_string(Fruit(six)) == "plum");
    assert(sol::enum_to_string(Fruit(five)) == "pear");
    assert(sol::enum_to_string(Fruit(six + 100)).empty());
    std::string s = "qui";
    s += "nce";
    assert(sol::enum_from_string<Fruit>(s) == Fruit::quince);
    assert(!sol::enum_from_string<Fruit>(s + "!"));
    assert(sol::enum_index(Legacy(five - 4)) == 1u);
    assert(sol::enum_names_of(Fruit(six)).size() == 2 && sol::enum_names_of(Fruit(six))[1] == "last");
    assert(sol::enum_contains<Legacy>(static_cast<unsigned char>(five + 195)));
    assert(sol::flags_to_string(Mask(six)) == "write|exec");
    assert(sol::flags_to_string(Bits(five * 0)) == "0");
    assert(sol::flags_to_string(Mask(six + 10)) == "0x10");
    std::string joined;
    sol::for_each_enumerator<Legacy>([&](auto v, std::string_view name) {
        joined += std::string(name) + "=" + std::to_string(static_cast<int>(v.value)) + ";";
    });
    assert(joined == "LA=200;LB=1;LC=255;");
    std::puts("PASS");
}
