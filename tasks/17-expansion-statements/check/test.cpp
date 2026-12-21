#include "solution.hpp"
#include <array>
#include <cstdio>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>
using namespace std::meta;
using namespace std::string_view_literals;

static int failures = 0;
#define CHECK(...)                                                        \
    do {                                                                  \
        if (!(__VA_ARGS__)) {                                             \
            std::printf("FAIL line %d: %s\n", __LINE__, #__VA_ARGS__);    \
            ++failures;                                                   \
        }                                                                 \
    } while (0)

namespace yard {
enum class Phase { idle, busy };
class Gauge {                      // everything private
    int level_;
    double ratio_;
    bool armed_;
    std::string label_;
    unsigned char tick_;
    float bias_;
    Phase phase_ = Phase::busy;
public:
    constexpr Gauge(int l, double r, bool a, std::string s, unsigned char t, float b)
        : level_(l), ratio_(r), armed_(a), label_(std::move(s)), tick_(t), bias_(b) {}
    constexpr const double* ratio_address() const { return &ratio_; }
    constexpr const float* bias_address() const { return &bias_; }
};
struct Flags { bool a = true; bool b = true; std::string_view note = "n"; };
struct Hollow {};
struct Depths { long shallow = -7; short deep = -40; double mid = -7.5; };
struct Ties { int first = 4; long second = 4; char third = 4; float fourth = 3.5f; };
struct Wide { unsigned long long big = 18000000000000000000ull; double huge = 1e20; int small = 1; };
}  // namespace yard

// --- max_field -----------------------------------------------------------------------------------
static_assert(sol::max_field(yard::Gauge{3, 9.5, true, "g", 200, 9.25f}) == "tick_");
static_assert(sol::max_field(yard::Gauge{300, 9.5, true, "g", 200, 9.25f}) == "level_");
static_assert(sol::max_field(yard::Gauge{-3, -0.5, true, "g", 0, -0.25f}) == "tick_");
static_assert(sol::max_field(yard::Gauge{-3, 0.5, true, "g", 0, 0.75f}) == "bias_");     // `true` must not win
static_assert(sol::max_field(yard::Flags{}) == "" && sol::max_field(yard::Hollow{}) == "");
static_assert(sol::max_field(yard::Depths{}) == "shallow");                               // all negative
static_assert(sol::max_field(yard::Ties{}) == "first");                                   // first of equals
static_assert(sol::max_field(yard::Wide{}) == "huge");
static_assert(std::same_as<decltype(sol::max_field(yard::Hollow{})), std::string_view>);

// --- copy_matching -------------------------------------------------------------------------------
namespace yard {
struct Order {
    int id = 17;
    std::string name = "bolt";
    double price = 2.75;
    const char* tag = "steel";
    int skip = 5;
    int fixed = 9;
    int grid[2] = {1, 2};
    char unit = 'k';
};
class Row {
    std::string name = "?";
    long id = 0;
public:
    int price = 0;               // double -> int
    std::string tag;             // const char* -> std::string
    std::vector<int> skip;       // int -> vector: not assignable
    const int fixed = 1;         // const: not assignable
    int grid[2] = {0, 0};        // arrays: not assignable
    int extra = 99;              // no counterpart
    constexpr bool is(std::string_view n, long i) const { return name == n && id == i; }
};
struct Other { float weight = 1; };
}
constexpr bool check_copy() {
    yard::Order o;
    yard::Row r;
    if (sol::copy_matching(o, r) != 4) return false;
    if (!r.is("bolt", 17) || r.price != 2 || r.tag != "steel" || !r.skip.empty() || r.fixed != 1) return false;
    if (r.grid[0] != 0 || r.extra != 99) return false;
    yard::Order o2;
    o2.id = 1; o2.name = "nut"; o2.price = 0.5; o2.tag = "brass"; o2.skip = 0; o2.unit = 'g';
    if (sol::copy_matching(o, o2) != 7) return false;           // all but the array
    if (o2.id != 17 || o2.name != "bolt" || o2.price != 2.75 || o2.tag != "steel"sv || o2.skip != 5 || o2.unit != 'k') return false;
    yard::Other x;
    yard::Hollow h;
    return sol::copy_matching(o, x) == 0 && sol::copy_matching(h, o) == 0 && sol::copy_matching(o, h) == 0 && x.weight == 1;
}
static_assert(check_copy());

// --- find_first ----------------------------------------------------------------------------------
namespace yard {
struct Mix {
    unsigned u = 1;
    int a = 2;
    const int c = 3;
    int b = 4;
    long l = 5;
    std::string s = "six";
    int* p = nullptr;
};
}
constexpr bool check_find() {
    yard::Mix m;
    if (sol::find_first<int>(m) != &m.a || sol::find_first<const int>(m) != &m.c) return false;
    if (sol::find_first<unsigned>(m) != &m.u || sol::find_first<long>(m) != &m.l) return false;
    if (sol::find_first<std::string>(m) != &m.s || sol::find_first<int*>(m) != &m.p) return false;
    if (sol::find_first<short>(m) != nullptr || sol::find_first<double>(m) != nullptr) return false;
    *sol::find_first<int>(m) = 20;
    yard::Gauge g{1, 2.0, false, "g", 3, 4.0f};
    yard::Hollow h;
    return m.a == 20 && sol::find_first<double>(g) == g.ratio_address() && sol::find_first<float>(g) == g.bias_address() &&
           sol::find_first<int>(h) == nullptr && sol::find_first<long>(g) == nullptr;
}
static_assert(check_find());
static_assert(std::same_as<decltype(sol::find_first<const int>(std::declval<yard::Mix&>())), const int*>);

// --- run_product ---------------------------------------------------------------------------------
namespace yard {
struct Readings { int a = 3; double b = 0.0; unsigned c = 2; float d = 0.5f; long e = -1; short f = 50; };
struct Positive { char a = 2; unsigned long b = 5; };
}
static_assert(sol::run_product(std::tuple{2, 0, 1.5, 0u, 3L, -1, 100}) == 9.0);
static_assert(sol::run_product(std::tuple{2, 0.0, 4ull, 2.5f}) == 20.0);
static_assert(sol::run_product(std::tuple{-2.5, 4}) == 1.0 && sol::run_product(std::tuple<>{}) == 1.0);
static_assert(sol::run_product(std::pair{7, 0.5}) == 3.5 && sol::run_product(std::pair{0, -3}) == 1.0);
static_assert(sol::run_product(std::array{2, 3, 0, 5, -1, 7}) == 30.0 && sol::run_product(std::array<int, 0>{}) == 1.0);
static_assert(sol::run_product(yard::Readings{}) == 3.0 && sol::run_product(yard::Positive{}) == 10.0);
constexpr double product_of_c_array() {
    const long raw[5] = {4, 0, 5, -2, 9};
    return sol::run_product(raw);
}
static_assert(product_of_c_array() == 20.0);
static_assert(std::same_as<decltype(sol::run_product(std::pair{1, 2})), double>);

// --- reset ---------------------------------------------------------------------------------------
namespace yard {
struct Coord { int x = 0, y = 0; constexpr bool operator==(const Coord&) const = default; };
struct Panel { int width = 3; std::string title = "t"; Coord at{}; double gain = 0.0; Phase phase = Phase::busy; const char* hint = nullptr; };
}
constexpr bool check_reset() {
    std::tuple<int, std::string, double, yard::Coord, char> t{5, "", 2.5, {0, 1}, '\0'};
    if (sol::reset(t) != 3 || t != std::tuple<int, std::string, double, yard::Coord, char>{}) return false;
    if (sol::reset(t) != 0) return false;
    std::pair<std::string, long> p{"x", 0};
    if (sol::reset(p) != 1 || !p.first.empty()) return false;
    std::array<int, 4> a{0, 7, 0, 9};
    if (sol::reset(a) != 2 || a != std::array<int, 4>{}) return false;
    std::string raw[3] = {"a", "", "c"};
    if (sol::reset(raw) != 2 || !raw[0].empty() || !raw[2].empty()) return false;
    yard::Panel panel;
    if (sol::reset(panel) != 3) return false;
    if (panel.width != 0 || !panel.title.empty() || panel.phase != yard::Phase::idle || panel.hint != nullptr) return false;
    std::tuple<> none;
    yard::Hollow h;
    std::tuple<int&, int> refs{a[0], 4};
    a[0] = 8;
    return sol::reset(none) == 0 && sol::reset(h) == 0 && sol::reset(refs) == 2 && a[0] == 0;
}
static_assert(check_reset());

// --- weighted_sum --------------------------------------------------------------------------------
namespace yard {
struct Lot { int count; double price; };
struct Basket {
    std::pair<int, double> a{2, 1.5};
    Lot b{3, 2.0};
    std::array<float, 2> c{0.5f, 4.0f};
    int d[2] = {5, 2};
    std::tuple<long, char> e{2L, char{3}};
};
}
static_assert(sol::weighted_sum(std::tuple{std::pair{1, 2.0}, std::tuple{2, 3L}, yard::Lot{3, 0.5}, std::array{2, 2}}) == 13.5);
static_assert(sol::weighted_sum(yard::Basket{}) == 3.0 + 6.0 + 2.0 + 10.0 + 6.0);
static_assert(sol::weighted_sum(std::array{std::pair{1, 2}, std::pair{3, 4}, std::pair{-5, 6}}) == -16.0);
static_assert(sol::weighted_sum(std::tuple<>{}) == 0.0 && sol::weighted_sum(std::pair{yard::Lot{2, 0.25}, std::pair{4u, 2}}) == 8.5);
constexpr double weighted_c_array() {
    const yard::Lot lots[2] = {{1, 1.5}, {2, 2.5}};
    return sol::weighted_sum(lots);
}
static_assert(weighted_c_array() == 6.5);
static_assert(sol::weighted_sum(std::tuple{std::pair{4u, -2}, std::array{0.5, 3.0}}) == -6.5);   // computed in double

// --- dot -----------------------------------------------------------------------------------------
static_assert(sol::dot(std::tuple{1, 2.0, 3u}, std::array{4, 5, 6}) == 32.0);
static_assert(sol::dot(std::array{1.5, 2.0}, std::pair{2, -1L}) == 1.0);
static_assert(sol::dot(std::pair{3, 0.5f}, std::tuple{char{2}, 4ull}) == 8.0);
static_assert(sol::dot(std::tuple<>{}, std::array<int, 0>{}) == 0.0 && sol::dot(std::tuple{7}, std::tuple{0.5}) == 3.5);
static_assert(sol::dot(std::array{1, 2, 3, 4, 5, 6, 7, 8}, std::array{8, 7, 6, 5, 4, 3, 2, 1}) == 120.0);
static_assert(sol::dot(std::tuple{4u, 0.5}, std::pair{-2, 3}) == -6.5);                              // computed in double

// --- join ----------------------------------------------------------------------------------------
static_assert(sol::join(", ") == "" && sol::join("-", 7) == "7" && sol::join("", 1, 2, 3) == "123");
static_assert(sol::join(", ", 1, 'c', true, "lit", std::string("str"), "view"sv, false) == "1, c, true, lit, str, view, false");
static_assert(sol::join("|", -45, 18000000000000000000ull, short{-3}, 0u, -9000000000ll) == "-45|18000000000000000000|-3|0|-9000000000");
static_assert(sol::join(" <> ", static_cast<const char*>("p"), 'q') == "p <> q" && sol::join("ab", 'x', 'y', 'z') == "xabyabz");
static_assert(sol::join(",", "", "", 0) == ",,0" && sol::join("::", "a"sv) == "a");

// --- pipe ----------------------------------------------------------------------------------------
namespace yard {
constexpr int inc(int x) { return x + 1; }
constexpr int twice(int x) { return x * 2; }
constexpr long square(long x) { return x * x; }
struct Tools { static constexpr int negate(int x) { return -x; } };
inline int calls = 0;
inline int counted(int x) { ++calls; return x + 10; }
}
static_assert(sol::pipe<^^yard::inc, ^^yard::twice, ^^yard::inc>(3) == 9);
static_assert(sol::pipe<^^yard::twice, ^^yard::inc, ^^yard::inc>(3) == 8);
static_assert(sol::pipe<>(41) == 41 && sol::pipe<^^yard::Tools::negate>(5) == -5);
static_assert(sol::pipe<^^yard::inc, ^^yard::square, ^^yard::Tools::negate, ^^yard::twice>(2) == -18);
static_assert(sol::pipe<^^yard::twice, ^^yard::twice, ^^yard::twice, ^^yard::twice, ^^yard::twice, ^^yard::twice>(1) == 64);

// --- numeric_values ------------------------------------------------------------------------------
namespace yard {
class Sample {
    int n_ = 4;
    std::string id_ = "s";
    double mean_ = 2.5;
    bool ok_ = true;
    unsigned char raw_ = 200;
    Phase phase_ = Phase::idle;
    float dev_ = -0.5f;
    const long total_ = 1000;
    int* link_ = nullptr;
public:
    constexpr Sample() = default;
    constexpr explicit Sample(int n) : n_(n) {}
};
}
static_assert(std::same_as<decltype(sol::numeric_values(yard::Sample{})), std::array<double, 5>>);
static_assert(sol::numeric_values(yard::Sample{}) == std::array<double, 5>{4, 2.5, 200, -0.5, 1000});
static_assert(sol::numeric_values(yard::Sample{-8})[0] == -8.0);
static_assert(std::same_as<decltype(sol::numeric_values(yard::Flags{})), std::array<double, 0>>);
static_assert(std::same_as<decltype(sol::numeric_values(yard::Hollow{})), std::array<double, 0>>);
static_assert(sol::numeric_values(yard::Ties{}) == std::array<double, 4>{4, 4, 4, 3.5});

// --- to_tuple ------------------------------------------------------------------------------------
namespace yard {
struct Token {                      // not default-constructible
    int v;
    constexpr explicit Token(int x) : v(x) {}
    constexpr bool operator==(const Token&) const = default;
};
class Parcel {
    Token token_;
    std::string dest_;
    const char* note_;
    std::array<short, 2> dims_;
    Phase phase_;
    Coord at_;
    std::string_view via_;
public:
    constexpr Parcel(int t, std::string d) : token_(t), dest_(std::move(d)), note_("fragile"), dims_{3, 4}, phase_(Phase::busy), at_{1, 2}, via_("air") {}
};
struct Single { long only = 12; };
}
using ParcelTuple = std::tuple<yard::Token, std::string, const char*, std::array<short, 2>, yard::Phase, yard::Coord, std::string_view>;
static_assert(std::same_as<decltype(sol::to_tuple(yard::Parcel{1, "x"})), ParcelTuple>);
constexpr bool check_to_tuple() {
    ParcelTuple t = sol::to_tuple(yard::Parcel{7, "home"});
    return std::get<0>(t) == yard::Token{7} && std::get<1>(t) == "home" && std::get<2>(t) == "fragile"sv &&
           std::get<3>(t) == std::array<short, 2>{3, 4} && std::get<4>(t) == yard::Phase::busy &&
           std::get<5>(t) == yard::Coord{1, 2} && std::get<6>(t) == "air";
}
static_assert(check_to_tuple());
static_assert(std::same_as<decltype(sol::to_tuple(yard::Hollow{})), std::tuple<>>);
static_assert(sol::to_tuple(yard::Single{}) == std::tuple<long>{12});
static_assert(sol::to_tuple(yard::Ties{}) == std::tuple<int, long, char, float>{4, 4L, char{4}, 3.5f});
static_assert(std::same_as<decltype(sol::to_tuple(yard::Lot{1, 2.0})), std::tuple<int, double>>);

// --- widest (a lambda) ---------------------------------------------------------------------------
static_assert(is_class_type(remove_const(^^decltype(sol::widest))) && !has_identifier(remove_const(^^decltype(sol::widest))));
static_assert(sol::widest() == 0 && sol::widest('c') == 1 && sol::widest(1, 'c', 2.0L, 3.0f) == sizeof(long double));
static_assert(sol::widest(yard::Lot{1, 2.0}, std::array<char, 40>{}, 5ll) == 40 && sol::widest("abcdefghij", 1) == 11);
static_assert(std::same_as<decltype(sol::widest(1, 2)), std::size_t>);

// --- stats ---------------------------------------------------------------------------------------
namespace yard {
struct Entry { short qty = 4; double price = 9.5; bool sold = true; char grade = 'B'; unsigned long serial = 1000; std::string who = "w"; };
}
constexpr bool check_stats() {
    sol::stats s;
    if (s.sum != 0 || s.count != 0) return false;
    sol::stats& same = s.absorb(std::tuple{1, 2.5, 'a', true, -7L, "txt"});
    if (&same != &s || s.sum != 1 + 'a' - 7 || s.count != 3) return false;
    s.absorb(std::pair{10u, false}).absorb(std::array{1, 2, 3}).absorb(std::tuple<>{});
    if (s.sum != 1 + 'a' - 7 + 10 + 6 || s.count != 7) return false;
    const long long raw[2] = {100, 200};
    s.absorb(raw).absorb(yard::Entry{});
    return s.sum == 1 + 'a' - 7 + 10 + 6 + 300 + 4 + 'B' + 1000 && s.count == 12;
}
static_assert(check_stats());
static_assert(sol::stats{5, 1}.absorb(std::array<double, 3>{}).sum == 5 && sol::stats{5, 1}.absorb(yard::Hollow{}).count == 1);

// --- everything again at run time ----------------------------------------------------------------
int main(int argc, char**) {
    int one = argc > 0 ? 1 : 0;   // not a constant

    yard::Gauge g{3 * one, 9.5, true, "g", static_cast<unsigned char>(200 * one), 9.25f};
    std::string_view best = sol::max_field(g);
    CHECK(best == "tick_");
    CHECK(sol::max_field(yard::Gauge{300 * one, 9.5, true, "g", 200, 9.25f}) == "level_");
    CHECK(sol::max_field(yard::Flags{}).empty());

    CHECK(check_copy());
    yard::Order o;
    o.id = 40 + one;
    yard::Row r;
    CHECK(sol::copy_matching(o, r) == 4 && r.is("bolt", 41) && r.price == 2 && r.tag == "steel");

    CHECK(check_find());
    yard::Mix m;
    CHECK(sol::find_first<int>(m) == &m.a && sol::find_first<short>(m) == nullptr);

    CHECK(sol::run_product(std::tuple{2 * one, 0, 1.5, 0u, 3L, -one, 100}) == 9.0);
    long raw[4] = {4, 0, -2 * one, 9};
    CHECK(sol::run_product(raw) == 4.0);
    raw[2] = 2;
    CHECK(sol::run_product(raw) == 72.0);
    yard::Readings rd;
    rd.e = one;
    CHECK(sol::run_product(rd) == 150.0);

    CHECK(check_reset());
    yard::Panel panel;
    panel.gain = one;
    CHECK(sol::reset(panel) == 4 && panel.gain == 0.0 && panel.title.empty());
    int cells[3] = {one, 0, 2 * one};
    CHECK(sol::reset(cells) == 2 && cells[0] == 0 && cells[2] == 0);

    yard::Basket basket;
    basket.d[0] = 7 * one;
    CHECK(sol::weighted_sum(basket) == 3.0 + 6.0 + 2.0 + 14.0 + 6.0);
    CHECK(sol::dot(std::tuple{one, 2.0, 3u}, std::array{4, 5, 6}) == 32.0);

    std::string who = "str";
    CHECK(sol::join(", ", one, 'c', one == 1, "lit", who, std::string_view("view")) == "1, c, true, lit, str, view");
    CHECK(sol::join("; ").empty());

    CHECK((sol::pipe<^^yard::counted, ^^yard::twice, ^^yard::counted>(one) == 32) && yard::calls == 2);
    CHECK(sol::pipe<>(one) == 1);

    std::array<double, 5> nv = sol::numeric_values(yard::Sample{6 * one});
    CHECK(nv == std::array<double, 5>{6, 2.5, 200, -0.5, 1000});
    CHECK(check_to_tuple());
    std::string dest(40, 'd');     // no small-string optimization
    ParcelTuple pt = sol::to_tuple(yard::Parcel{one, dest});
    CHECK(std::get<0>(pt).v == 1 && std::get<1>(pt) == dest && std::get<6>(pt) == "air");

    CHECK(sol::widest(one, 'c', 2.0L) == sizeof(long double) && sol::widest() == 0);
    sol::stats s;
    s.absorb(std::tuple{one, 2.5, 'a', true}).absorb(yard::Entry{});
    CHECK(s.sum == 1 + 'a' + 4 + 'B' + 1000 && s.count == 5);

    if (failures) return 1;
    std::puts("PASS");
}
