#include "solution.hpp"
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
using namespace std::meta;
using namespace std::string_view_literals;

namespace ship {
struct Anchor {
    int weight = 7;
    double chain = 2.5;
    constexpr int heavy(int k) const { return weight * k; }
    static constexpr int spare = 3;
};
constexpr int knots = 12;
constexpr long fathoms = 40;
constexpr Anchor best_anchor{9, 1.5};
constexpr int add_one(int v) { return v + 1; }
enum class Flag { red = 4, blue = 8 };
template <class T> struct Hold { T cargo; };
template <class T, class U> struct Pair { T a; U b; };
template <std::integral T> struct OnlyIntegral { T v; };
template <class T, int N> struct Rack { T slots[N]; };
template <class T> constexpr int rating = sizeof(T);
template <class T> constexpr T doubled(T v) { return v + v; }
template <class T> concept Small = sizeof(T) <= 2;
namespace dock {}
namespace dk = dock;
using Weight = int;
struct Mast : Anchor { int height; };
struct Rigging {
    const char* label;
    int strands;
    using cable = double*;
    cable main_line;
    int* const spare_line = nullptr;
    int knots_per_m[4];
    int& ref;
    int Anchor::* which;
    std::unique_ptr<int> owned;
    void (*on_snap)(int);
    Rigging* next;
};
class Sealed {
    int* hidden_ptr = nullptr;
    int visible = 0;
public:
    const void* pub_ptr = nullptr;
};
struct Clean { int a; double b; char c[3]; std::unique_ptr<int> p; };
struct Empty {};
struct Gauge {
    short pressure;
    float temperature;
    unsigned char valve;
    long long total;
    bool armed;
};
class Vault {
    int coins = 30;
    double bars = 2.5;
public:
    char grade = 'A';
    constexpr Vault() = default;
    constexpr Vault(int c, double b, char g) : coins(c), bars(b), grade(g) {}
};
struct Mixed {
    int id;
    static int population;
    unsigned mode : 3;
    mutable long cache;
    const int limit = 5;
    double ratio;
private:
    char tag;
    int* link;
};
}  // namespace ship

// ---------------------------------------------------------------- attempt / outcome
static_assert(std::is_same_v<decltype(sol::attempt([] { return 5; })), sol::outcome<int>>);
static_assert(std::is_same_v<decltype(sol::outcome<long>::value), std::optional<long>>);
static_assert(std::is_same_v<decltype(sol::outcome<long>::message), std::string_view>);
static_assert(std::is_same_v<decltype(sol::outcome<long>::origin), std::meta::info>);
static_assert(std::is_same_v<decltype(sol::outcome<long>::line), unsigned>);
static_assert(sol::attempt([] { return 5; }));
static_assert(sol::attempt([] { return 5; }).value == 5);
static_assert(sol::attempt([] { return 5; }).message.empty());
static_assert(sol::attempt([] { return 5; }).origin == info{});
static_assert(sol::attempt([] { return 5; }).line == 0);
static_assert(sol::attempt([] { return identifier_of(^^ship::knots); }).value == "knots"sv);
static_assert(sol::attempt([] { return type_of(^^ship::knots); }).value == ^^const int);
static_assert(!sol::attempt([] { return identifier_of(^^int); }));
static_assert(!sol::attempt([] { return identifier_of(^^int); }).value.has_value());
static_assert(!sol::attempt([] { return identifier_of(^^int); }).message.empty());
static_assert(sol::attempt([] { return identifier_of(^^int); }).origin == ^^std::meta::identifier_of);
static_assert(sol::attempt([] { return type_of(^^ship::dock); }).origin == ^^std::meta::type_of);
static_assert(sol::attempt([] { return parent_of(^^::); }).origin == ^^std::meta::parent_of);
static_assert(sol::attempt([] { return template_of(^^ship::Anchor); }).origin == ^^std::meta::template_of);
static_assert(sol::attempt([] { return enumerators_of(^^ship::Anchor).size(); }).origin == ^^std::meta::enumerators_of);
static_assert(sol::attempt([] { return offset_of(^^ship::Anchor::spare).bytes; }).origin == ^^std::meta::offset_of);
static_assert(sol::attempt([] { return members_of(^^ship::knots, access_context::unchecked()).size(); }).origin == ^^std::meta::members_of);
static_assert(sol::attempt([] { return enumerators_of(^^ship::Flag).size(); }).value == 2u);
static_assert(sol::attempt([] -> int { throw std::meta::exception("keel is cracked", ^^ship::Anchor); }).message == "keel is cracked");
static_assert(sol::attempt([] -> int { throw std::meta::exception("keel is cracked", ^^ship::Anchor); }).origin == ^^ship::Anchor);
static_assert(sol::attempt([] -> int { throw std::meta::exception(u8"rudder jammed", ^^ship::dock); }).message == "rudder jammed");
consteval int deep(int level) {
    if (level == 0) throw std::meta::exception(std::string("leak at depth ") + std::to_string(40 + 2), ^^deep);
    return deep(level - 1) + 1;
}
static_assert(sol::attempt([] { return deep(5); }).message == "leak at depth 42");
static_assert(sol::attempt([] { return deep(5); }).origin == ^^deep);
constexpr unsigned thrower_line = __LINE__ + 1;
consteval int thrower() { throw std::meta::exception("mast snapped", ^^ship::Mast); }
static_assert(sol::attempt([] { return thrower(); }).line == thrower_line);
static_assert(sol::attempt([] -> int {
    throw std::meta::exception("explicit place", ^^ship::Mast, std::source_location::current());
}).line == __LINE__ - 1);
// the outcome of a nested attempt
static_assert(sol::attempt([] { return sol::attempt([] { return identifier_of(^^int); }).origin; }).value == ^^std::meta::identifier_of);
// a capturing callable
consteval bool capture_case(info r) {
    auto o = sol::attempt([r] { return identifier_of(r); });
    return o ? *o.value == "Anchor" : o.origin == ^^std::meta::identifier_of;
}
static_assert(capture_case(^^ship::Anchor) && capture_case(^^ship::Hold<int>) && capture_case(info{}));

// ---------------------------------------------------------------- try_identifier
static_assert(sol::try_identifier(^^ship::Anchor) == "Anchor"sv);
static_assert(sol::try_identifier(^^ship::Anchor::chain) == "chain"sv);
static_assert(sol::try_identifier(^^ship::dk) == "dk"sv);
static_assert(sol::try_identifier(^^ship::Weight) == "Weight"sv);
static_assert(sol::try_identifier(^^ship::Hold) == "Hold"sv);
static_assert(sol::try_identifier(^^ship::Hold<int>) == std::nullopt);
static_assert(sol::try_identifier(^^int) == std::nullopt);
static_assert(sol::try_identifier(^^::) == std::nullopt);
static_assert(sol::try_identifier(info{}) == std::nullopt);
static_assert(sol::try_identifier(reflect_constant(3)) == std::nullopt);
static_assert(sol::try_identifier(^^ship::rating<int>) == std::nullopt);
static_assert(std::is_same_v<decltype(sol::try_identifier(^^int)), std::optional<std::string_view>>);

// ---------------------------------------------------------------- try_extract
static_assert(sol::try_extract<int>(reflect_constant(41)) == 41);
static_assert(sol::try_extract<int>(^^ship::knots) == 12);
static_assert(sol::try_extract<long>(^^ship::fathoms) == 40L);
static_assert(sol::try_extract<int>(^^ship::Anchor::spare) == 3);
static_assert(sol::try_extract<ship::Flag>(^^ship::Flag::blue) == ship::Flag::blue);
static_assert(sol::try_extract<int>(^^ship::rating<double>) == int(sizeof(double)));
static_assert(sol::try_extract<ship::Anchor>(^^ship::best_anchor).value().weight == 9);
static_assert(sol::try_extract<int (*)(int)>(^^ship::add_one).value()(4) == 5);
static_assert(sol::try_extract<int ship::Anchor::*>(^^ship::Anchor::weight) == &ship::Anchor::weight);
static_assert(sol::try_extract<int (ship::Anchor::*)(int) const>(^^ship::Anchor::heavy) == &ship::Anchor::heavy);
static_assert(sol::try_extract<long>(reflect_constant(41)) == std::nullopt);
static_assert(sol::try_extract<int>(^^ship::fathoms) == std::nullopt);
static_assert(sol::try_extract<int>(^^ship::Flag::blue) == std::nullopt);
static_assert(sol::try_extract<int>(^^int) == std::nullopt);
static_assert(sol::try_extract<int>(^^ship::dock) == std::nullopt);
static_assert(sol::try_extract<int>(info{}) == std::nullopt);
static_assert(sol::try_extract<int>(^^ship::add_one) == std::nullopt);
static_assert(sol::try_extract<double ship::Anchor::*>(^^ship::Anchor::weight) == std::nullopt);
static_assert(sol::try_extract<int (*)(long)>(^^ship::add_one) == std::nullopt);
static_assert(std::is_same_v<decltype(sol::try_extract<char>(^^int)), std::optional<char>>);

// ---------------------------------------------------------------- try_substitute
static_assert(sol::try_substitute(^^ship::Hold, {^^int}) == ^^ship::Hold<int>);
static_assert(sol::try_substitute(^^ship::Pair, {^^int, ^^char}) == ^^ship::Pair<int, char>);
static_assert(sol::try_substitute(^^ship::Rack, {^^char, reflect_constant(3)}) == ^^ship::Rack<char, 3>);
static_assert(sol::try_substitute(^^ship::OnlyIntegral, {^^long}) == ^^ship::OnlyIntegral<long>);
static_assert(sol::try_substitute(^^ship::rating, {^^short}) == ^^ship::rating<short>);
static_assert(sol::try_substitute(^^ship::doubled, {^^int}) == ^^ship::doubled<int>);
static_assert(sol::try_substitute(^^std::vector, {^^int}) == ^^std::vector<int>);
static_assert(sol::try_substitute(^^ship::Hold, {}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::Hold, {^^int, ^^int}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::Hold, {reflect_constant(3)}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::Hold, {^^ship::dock}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::Rack, {^^char, ^^char}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::OnlyIntegral, {^^double}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::Anchor, {^^int}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::Hold<int>, {^^int}) == std::nullopt);
static_assert(sol::try_substitute(^^int, {}) == std::nullopt);
static_assert(sol::try_substitute(^^ship::dock, {^^int}) == std::nullopt);
static_assert(sol::try_substitute(info{}, {^^int}) == std::nullopt);
consteval bool substitute_then_use() {
    std::vector<info> args{^^double};
    auto r = sol::try_substitute(^^ship::Hold, args);
    return r && identifier_of(nonstatic_data_members_of(*r, access_context::unchecked())[0]) == "cargo";
}
static_assert(substitute_then_use());

// ---------------------------------------------------------------- has_type
static_assert(sol::has_type<^^ship::knots>);
static_assert(sol::has_type<^^ship::Anchor::weight>);
static_assert(sol::has_type<^^ship::Anchor::spare>);
static_assert(sol::has_type<^^ship::Anchor::heavy>);
static_assert(sol::has_type<^^ship::add_one>);
static_assert(sol::has_type<^^ship::Flag::red>);
static_assert(sol::has_type<^^ship::rating<int>>);
static_assert(sol::has_type<reflect_constant(5)>);
static_assert(!sol::has_type<^^int>);
static_assert(!sol::has_type<^^ship::Anchor>);
static_assert(!sol::has_type<^^ship::Weight>);
static_assert(!sol::has_type<^^ship::dock>);
static_assert(!sol::has_type<^^ship::dk>);
static_assert(!sol::has_type<^^::>);
static_assert(!sol::has_type<^^ship::Hold>);
static_assert(!sol::has_type<^^ship::rating>);
static_assert(!sol::has_type<^^ship::doubled>);
static_assert(!sol::has_type<^^ship::Small>);
static_assert(!sol::has_type<info{}>);
static_assert(std::is_same_v<decltype(sol::has_type<^^int>), const bool>);
template <info R> requires sol::has_type<R> constexpr int pick() { return 1; }
template <info R> requires (!sol::has_type<R>) constexpr int pick() { return 2; }
static_assert(pick<^^ship::knots>() == 1 && pick<^^ship::dock>() == 2 && pick<^^ship::Hold>() == 2);
template <info R> concept Typed = sol::has_type<R>;
static_assert(Typed<^^ship::Anchor::chain> && !Typed<^^ship::Anchor>);

// ---------------------------------------------------------------- require
constexpr unsigned guarded_line = __LINE__ + 1;
consteval int guarded(int v) {
    sol::require(v > 0, "value must be positive");
    sol::require(v < 100, std::string("value ") + std::to_string(v) + " is too large");
    return v * 2;
}
static_assert(guarded(21) == 42);
static_assert(sol::attempt([] { return guarded(4); }).value == 8);
static_assert(sol::attempt([] { return guarded(0); }).message == "value must be positive");
static_assert(sol::attempt([] { return guarded(-3); }).origin == ^^sol::require);
static_assert(sol::attempt([] { return guarded(250); }).message == "value 250 is too large");
static_assert(sol::attempt([] { return guarded(250); }).origin == ^^sol::require);
// the failure is located at the call of require, not inside the solution
constexpr unsigned first_require_line = guarded_line + 1;
static_assert(sol::attempt([] { return guarded(0); }).line == first_require_line);
static_assert(sol::attempt([] { return guarded(250); }).line == first_require_line + 1);
static_assert(sol::attempt([] { sol::require(false, "here"); return 1; }).line == __LINE__);
static_assert(sol::attempt([] { sol::require(true, "here"); return 1; }).line == 0);
consteval bool caught_by_hand() {
    try {
        sol::require(false, "caught by hand");
    } catch (const std::meta::exception& e) {
        return std::string_view(e.what()) == "caught by hand" && e.u8what() == u8"caught by hand" && e.from() == ^^sol::require &&
               e.where().line() == __LINE__ - 3 && std::string_view(e.where().file_name()) == std::source_location::current().file_name();
    }
    return false;
}
static_assert(caught_by_hand());
consteval { sol::require(sizeof(ship::Anchor) >= sizeof(int), "never shown"); }
struct WithBlock {
    int v;
    consteval { sol::require(true, "never shown either"); }
};

// ---------------------------------------------------------------- require_no_raw_pointers / pointer_report / checked
consteval { sol::require_no_raw_pointers(^^ship::Clean); }
consteval { sol::require_no_raw_pointers(^^ship::Empty); }
consteval { sol::require_no_raw_pointers(^^ship::Gauge); }
static_assert(sol::attempt([] { sol::require_no_raw_pointers(^^ship::Clean); return true; }).value == true);
static_assert(sol::attempt([] { sol::require_no_raw_pointers(^^ship::Rigging); return true; }).message ==
              "Rigging: raw pointer members: label, main_line, spare_line, on_snap, next");
static_assert(sol::attempt([] { sol::require_no_raw_pointers(^^ship::Sealed); return true; }).message ==
              "Sealed: raw pointer members: hidden_ptr, pub_ptr");
static_assert(sol::attempt([] { sol::require_no_raw_pointers(^^ship::Mixed); return true; }).message ==
              "Mixed: raw pointer members: link");
static_assert(sol::pointer_report<^^ship::Clean> == "");
static_assert(sol::pointer_report<^^ship::Empty>.empty());
static_assert(sol::pointer_report<^^ship::Sealed> == "Sealed: raw pointer members: hidden_ptr, pub_ptr");
static_assert(std::is_same_v<decltype(sol::pointer_report<^^ship::Clean>), const std::string_view>);
static_assert(std::is_base_of_v<ship::Gauge, sol::checked<ship::Gauge>>);
static_assert(std::is_base_of_v<ship::Vault, sol::checked<ship::Vault>>);
static_assert(sizeof(sol::checked<ship::Gauge>) == sizeof(ship::Gauge));
static_assert(sol::checked<ship::Anchor>{}.weight == 7);
static_assert(sol::checked<ship::Vault>{}.grade == 'A');

// ---------------------------------------------------------------- member_reflections
static_assert(sol::member_reflections<ship::Gauge>.size() == 5);
static_assert(sol::member_reflections<ship::Gauge>[0] == ^^ship::Gauge::pressure);
static_assert(sol::member_reflections<ship::Gauge>[4] == ^^ship::Gauge::armed);
static_assert(sol::member_reflections<ship::Empty>.size() == 0);
static_assert(sol::member_reflections<ship::Mixed>.size() == 7);
static_assert(sol::member_reflections<ship::Mixed>[1] == ^^ship::Mixed::mode);
static_assert(identifier_of(sol::member_reflections<ship::Mixed>[5]) == "tag");
static_assert(sol::member_reflections<ship::Mast>.size() == 1);
static_assert(std::is_same_v<std::remove_cvref_t<decltype(sol::member_reflections<ship::Gauge>[0])>, info>);
constexpr ship::Gauge sample_gauge{3, 1.5f, 9, 1000, true};
static_assert(sample_gauge.[:sol::member_reflections<ship::Gauge>[2]:] == 9);
static_assert(sample_gauge.[:sol::member_reflections<ship::Gauge>[3]:] == 1000);
consteval std::size_t count_refl() {
    std::size_t n = 0;
    for (info m : sol::member_reflections<ship::Mixed>) n += has_identifier(m);
    return n;
}
static_assert(count_refl() == 7);

// ---------------------------------------------------------------- fields / field_index
static_assert(std::is_same_v<decltype(sol::field<ship::Gauge>::name), std::string_view>);
static_assert(std::is_same_v<decltype(sol::field<ship::Gauge>::offset), std::size_t>);
static_assert(std::is_same_v<decltype(sol::field<ship::Gauge>::read), double (*)(const ship::Gauge&)>);
static_assert(sol::fields<ship::Gauge>.size() == 5);
static_assert(sol::fields<ship::Gauge>[0].name == "pressure");
static_assert(sol::fields<ship::Gauge>[3].name == "total");
static_assert(sol::fields<ship::Gauge>[1].offset == offsetof(ship::Gauge, temperature));
static_assert(sol::fields<ship::Gauge>[3].offset == offsetof(ship::Gauge, total));
static_assert(sol::fields<ship::Gauge>[4].offset == offsetof(ship::Gauge, armed));
static_assert(sol::fields<ship::Empty>.size() == 0);
static_assert(sol::fields<ship::Vault>.size() == 3);
static_assert(sol::fields<ship::Vault>[0].name == "coins" && sol::fields<ship::Vault>[2].name == "grade");
static_assert(sol::field_index<ship::Gauge>("pressure") == 0);
static_assert(sol::field_index<ship::Gauge>("armed") == 4);
static_assert(sol::field_index<ship::Gauge>("arme") == -1);
static_assert(sol::field_index<ship::Gauge>("") == -1);
static_assert(sol::field_index<ship::Vault>("bars") == 1);
static_assert(sol::field_index<ship::Empty>("x") == -1);
static_assert(std::is_same_v<decltype(sol::field_index<ship::Gauge>("x")), int>);

// ---------------------------------------------------------------- names_where
consteval bool eq(const std::vector<std::string_view>& v, std::initializer_list<std::string_view> il) {
    return std::ranges::equal(v, il);
}
consteval bool is_wide(info m) { return size_of(m) >= 8; }
static_assert(eq(sol::names_where(^^ship::Mixed, [](info) { return true; }), {"id", "mode", "cache", "limit", "ratio", "tag", "link"}));
static_assert(eq(sol::names_where(^^ship::Mixed, [](info m) { return is_public(m); }), {"id", "mode", "cache", "limit", "ratio"}));
static_assert(eq(sol::names_where(^^ship::Mixed, [](info m) { return is_bit_field(m); }), {"mode"}));
static_assert(eq(sol::names_where(^^ship::Mixed, [](info m) { return is_mutable_member(m) || is_const(m); }), {"cache", "limit"}));
static_assert(eq(sol::names_where(^^ship::Mixed, [](info m) { return type_of(m) == ^^double; }), {"ratio"}));
static_assert(eq(sol::names_where(^^ship::Mixed, [](info m) { return has_default_member_initializer(m); }), {"limit"}));
static_assert(eq(sol::names_where(^^ship::Gauge, is_wide), {"total"}));
static_assert(eq(sol::names_where(^^ship::Gauge, [](auto m) { return identifier_of(m).size() == 5; }), {"valve", "total", "armed"}));
static_assert(eq(sol::names_where(^^ship::Empty, [](info) { return true; }), {}));
consteval bool with_capture(info wanted) {
    return eq(sol::names_where(^^ship::Gauge, [wanted](info m) { return type_of(m) == wanted; }), {"temperature"});
}
static_assert(with_capture(^^float));

// ---------------------------------------------------------------- define_once
namespace gen {
struct Twin;
struct Second;
struct Ready { int already; };
struct FromPrivate;
struct Untouched;
constexpr bool was_incomplete = !is_complete_type(^^Twin);
consteval {
    sol::require(sol::define_once(^^Twin, ^^ship::Gauge), "first call must define Twin");
}
consteval {
    sol::require(!sol::define_once(^^Twin, ^^ship::Gauge), "second call must be a no-op");
    sol::require(!sol::define_once(^^Twin, ^^ship::Anchor), "a different source must not matter");
    sol::require(!sol::define_once(^^Ready, ^^ship::Gauge), "hand-written class must be left alone");
    sol::require(!sol::define_once(^^ship::Anchor, ^^ship::Gauge), "complete source class as target");
}
consteval {
    bool a = sol::define_once(^^Second, ^^ship::Anchor);
    bool b = sol::define_once(^^Second, ^^ship::Anchor);
    bool c = sol::define_once(^^FromPrivate, ^^ship::Vault);
    sol::require(a && !b && c, "define_once results");
}
static_assert(was_incomplete && is_complete_type(^^Twin) && !is_complete_type(^^Untouched));
static_assert(sizeof(Twin) == sizeof(ship::Gauge) && alignof(Twin) == alignof(ship::Gauge));
static_assert(std::is_aggregate_v<Twin>);
static_assert(std::is_same_v<decltype(Twin::pressure), short> && std::is_same_v<decltype(Twin::total), long long>);
static_assert(offsetof(Twin, armed) == offsetof(ship::Gauge, armed));
static_assert(nonstatic_data_members_of(^^Twin, access_context::unchecked()).size() == 5);
static_assert(std::is_same_v<decltype(Second::weight), int> && std::is_same_v<decltype(Second::chain), double>);
static_assert(nonstatic_data_members_of(^^Second, access_context::unchecked()).size() == 2);
static_assert(std::is_same_v<decltype(FromPrivate::coins), int> && std::is_same_v<decltype(FromPrivate::grade), char>);
static_assert(sizeof(Ready) == sizeof(int));
}  // namespace gen

// ---------------------------------------------------------------- run time
constexpr std::string_view rt_message = sol::attempt([] { return guarded(-1); }).message;
constexpr std::string_view rt_library_message = sol::attempt([] { return identifier_of(^^int); }).message;
constexpr std::optional<std::string_view> rt_id = sol::try_identifier(^^ship::Anchor::chain);
constexpr auto rt_member_ptr = sol::try_extract<double ship::Anchor::*>(^^ship::Anchor::chain);
constexpr auto rt_fn_ptr = sol::try_extract<int (*)(int)>(^^ship::add_one);

int main(int argc, char**) {
    assert(std::string(rt_message) == "value must be positive");
    assert(!std::string(rt_library_message).empty());
    assert(rt_id && std::string(*rt_id) == "chain");
    ship::Anchor a{1, 4.5};
    assert(rt_member_ptr && a.*(*rt_member_ptr) == 4.5);
    assert(rt_fn_ptr && (*rt_fn_ptr)(argc) == argc + 1);

    assert(std::string(sol::pointer_report<^^ship::Rigging>) ==
           "Rigging: raw pointer members: label, main_line, spare_line, on_snap, next");
    assert(std::string(sol::pointer_report<^^ship::Gauge>).empty());

    sol::checked<ship::Gauge> cg{};
    cg.total = 5;
    assert(cg.total == 5);

    // the table drives run-time code
    ship::Gauge g{static_cast<short>(argc + 2), 1.5f, 200, 1LL << 40, true};
    double sum = 0;
    std::string names;
    for (const sol::field<ship::Gauge>& f : sol::fields<ship::Gauge>) {
        sum += f.read(g);
        names += f.name;
        names += ';';
    }
    assert(names == "pressure;temperature;valve;total;armed;");
    assert(sum == (argc + 2) + 1.5 + 200 + double(1LL << 40) + 1);
    const char* base = reinterpret_cast<const char*>(&g);
    assert(*reinterpret_cast<const float*>(base + sol::fields<ship::Gauge>[1].offset) == 1.5f);
    assert(*reinterpret_cast<const long long*>(base + sol::fields<ship::Gauge>[3].offset) == 1LL << 40);

    ship::Vault v(11, 0.25, 'C');
    const auto& vf = sol::fields<ship::Vault>;
    assert(vf[0].read(v) == 11 && vf[1].read(v) == 0.25 && vf[2].read(v) == double('C'));

    std::string key = argc > 100 ? "none" : "valve";
    int idx = sol::field_index<ship::Gauge>(key);
    assert(idx == 2 && sol::fields<ship::Gauge>[idx].read(g) == 200);
    key += "s";
    assert(sol::field_index<ship::Gauge>(key) == -1);

    gen::Twin t{1, 2.0f, 3, 4, false};
    assert(t.pressure == 1 && t.total == 4);
    gen::Second s{5, 6.5};
    assert(s.weight == 5 && s.chain == 6.5);
    std::puts("PASS");
}
