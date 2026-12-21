#include "solution.hpp"
#include <array>
#include <cstddef>
#include <cstdio>
#include <format>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std::meta;

// ---------------------------------------------------------------- subjects
namespace geo {
struct Point { int x = 0, y = 0; };
enum class Unit { mm, cm };

constexpr double area(double r) { return 3.0 * r * r; }
constexpr int area(int w, int h) { return w * h; }
constexpr double area(const Point& a, const Point& b) noexcept { return double((b.x - a.x) * (b.y - a.y)); }
constexpr int clip(int value, int lo = 0, int hi = 255) noexcept { return value < lo ? lo : value > hi ? hi : value; }
void trace(const char* fmt, ...);
void sink(...) noexcept;
long mix(const int a, int arr[3], const Point* p, Point&& tmp, const char* const& label, bool flag = true);
int anon(int, double named, char);
int later(int, long);
int later(int first, long second = 2);
int clash(int a, int b);
int clash(int x, int b);
template <class T, class U> constexpr T convert(U from, int digits = 0) { return T(from) + digits; }
template <class T> const T* locate(T& in, const T* hint = nullptr) noexcept;
template <class... Ts> constexpr int count(bool head, Ts... tail) { return int(sizeof...(tail)) + head; }
Unit unit_of(Point p, const Unit u = Unit::mm);
const Point* const* table(Point* const* rows, const Point** cols, Point const& origin) noexcept;
std::string label(const std::string& s, std::size_t n);
std::string label(std::string_view s);
inline int take(std::unique_ptr<int> p, int k = 1) { return *p + k; }
constexpr int& pick(int& a, int& b, bool first) { return first ? a : b; }

struct Sprite {
    int id_ = 0;
    int x = 0;
    double scale = 1.0;
    constexpr Sprite() = default;
    constexpr Sprite(int id, double scale = 1.0) : id_(id), scale(scale) {}
    explicit Sprite(const char* name);
    constexpr Sprite(const Sprite&) = default;
    constexpr int id() const noexcept { return id_; }
    constexpr Sprite& move(int dx, int dy = 0) { x += dx + dy; return *this; }
    constexpr void grow(this Sprite& self, double factor) { self.scale *= factor; }
    template <class Self> constexpr int slot(this Self&& self, int index) { return self.id_ + index; }
    static constexpr Sprite make(int a, int b) { return Sprite(a + b); }
    const Point& at(int, Point* const* table, Point&& tmp) const;
    constexpr bool operator==(const Sprite&) const = default;
private:
    int hidden(long key) const;
};
}  // namespace geo

namespace shell {
inline int calls = 0;
inline int add(int a, int b = 10) { return a + b; }
inline int add(int a, int b, int c) { return a + b + c; }
inline long neg(long v) { return -v; }
inline unsigned twice(unsigned v) { return 2 * v; }
inline bool both(bool a, bool b) { return a && b; }
inline double half(double x) { return x / 2; }
inline std::string repeat(const std::string& s, int n = 2) {
    std::string r;
    for (int i = 0; i < n; ++i) r += s;
    return r;
}
inline std::string_view echo(std::string_view s) { return s; }
inline std::string join(std::string a, std::string b, const std::string sep = "+") { return a + sep + b; }
inline void bump() { ++calls; }
inline bool blank(std::string_view s = "") { return s.empty(); }
// things a dispatcher must ignore
struct Tok {};
inline bool operator==(Tok, Tok) { return true; }
constexpr int operator""_tok(unsigned long long v) { return int(v); }
template <class T> T ident(T v) { return v; }
inline int counter = 0;
using Number = int;
enum class Mode { fast, slow };
namespace sub { inline int only_here(int a) { return a; } }
}  // namespace shell

class Robot {
public:
    explicit Robot(int battery) : battery_(battery) {}
    static int version() { return 7; }
    static std::string model(bool verbose = false) { return verbose ? "RX-verbose" : "RX"; }
    int battery() const { return battery_; }
    void charge(int amount = 100) { battery_ += amount; }
    std::string say(const std::string& what, int times) const {
        std::string r;
        for (int i = 0; i < times; ++i) r += what;
        return r;
    }
    bool step(this Robot& self, int dx) { self.position += dx; return self.position > 0; }
    bool operator==(const Robot&) const = default;
    int position = 0;
private:
    static int secret_code() { return 1234; }
    void self_destruct() { battery_ = 0; }
    int battery_;
};

// ---------------------------------------------------------------- helpers
template <class R> consteval bool names(const R& r, std::initializer_list<std::string_view> want) {
    if (std::size_t(r.size()) != want.size()) return false;
    std::size_t i = 0;
    for (std::string_view w : want)
        if (std::string_view(r[i++]) != w) return false;
    return true;
}
constexpr info area_d = sol::find_overload(^^geo, "area", {^^double});
constexpr info area_ii = sol::find_overload(^^geo, "area", {^^int, ^^int});
constexpr info area_pp = sol::find_overload(^^geo, "area", {^^const geo::Point&, ^^const geo::Point&});
constexpr info ctor_0 = sol::find_constructor(^^geo::Sprite, {});
constexpr info ctor_id = sol::find_constructor(^^geo::Sprite, {^^int, ^^double});
constexpr info ctor_name = sol::find_constructor(^^geo::Sprite, {^^const char*});
constexpr info ctor_copy = sol::find_constructor(^^geo::Sprite, {^^const geo::Sprite&});
using S = geo::Sprite;

// ---------------------------------------------------------------- lookup
static_assert(area_d != info{} && area_ii != info{} && area_pp != info{});
static_assert(area_d != area_ii && area_ii != area_pp);
static_assert(is_function(area_d) && identifier_of(area_pp) == "area");
static_assert(return_type_of(area_ii) == ^^int);
static_assert(return_type_of(area_pp) == ^^double);
static_assert(sol::find_overload(^^geo, "area", {^^float}) == info{});
static_assert(sol::find_overload(^^geo, "area", {^^int}) == info{});
static_assert(sol::find_overload(^^geo, "area", {^^geo::Point, ^^geo::Point}) == info{});
static_assert(sol::find_overload(^^geo, "nope", {}) == info{});
static_assert(sol::find_overload(^^geo, "clip", {^^int, ^^int, ^^int}) == ^^geo::clip);
static_assert(sol::find_overload(^^geo, "clip", {^^int}) == info{});
static_assert(sol::find_overload(^^geo, "convert", {^^char, ^^int}) == info{});
static_assert(sol::find_overload(^^geo, "label", {^^const std::string&, ^^std::size_t}) != info{});
static_assert(sol::find_overload(^^geo, "label", {^^const std::string&, ^^unsigned long}) != info{});
static_assert(sol::find_overload(^^geo, "label", {^^std::string, ^^std::size_t}) == info{});
static_assert(sol::find_overload(^^geo, "label", {^^std::string_view}) != info{});
static_assert(sol::find_overload(^^geo, "mix",
                                 {^^int, ^^int*, ^^const geo::Point*, ^^geo::Point&&, ^^const char* const&, ^^bool}) ==
              ^^geo::mix);
static_assert(sol::find_overload(^^geo, "sink", {}) == ^^geo::sink);
static_assert(sol::find_overload(^^S, "move", {^^int, ^^int}) == ^^S::move);
static_assert(sol::find_overload(^^S, "make", {^^int, ^^int}) == ^^S::make);
static_assert(sol::find_overload(^^S, "grow", {^^double}) == ^^S::grow);
static_assert(sol::find_overload(^^S, "hidden", {^^long}) != info{});
static_assert(sol::find_overload(^^S, "slot", {^^int}) == info{});
static_assert(sol::find_overload(^^S, "area", {^^double}) == info{});
static_assert(is_constructor(ctor_0) && is_default_constructor(ctor_0));
static_assert(is_constructor(ctor_id) && !is_special_member_function(ctor_id));
static_assert(is_constructor(ctor_name) && is_explicit(ctor_name));
static_assert(is_copy_constructor(ctor_copy));
static_assert(sol::find_constructor(^^S, {^^long}) == info{});
static_assert(sol::find_constructor(^^S, {^^int}) == info{});

// ---------------------------------------------------------------- arity
static_assert(sol::arity<^^geo::clip> == 3 && sol::required_arity<^^geo::clip> == 1);
static_assert(sol::arity<^^geo::trace> == 1 && sol::required_arity<^^geo::trace> == 1);
static_assert(sol::arity<^^geo::sink> == 0 && sol::required_arity<^^geo::sink> == 0);
static_assert(sol::arity<^^geo::mix> == 6 && sol::required_arity<^^geo::mix> == 5);
static_assert(sol::arity<^^geo::later> == 2 && sol::required_arity<^^geo::later> == 1);
static_assert(sol::arity<^^geo::convert<long, char>> == 2 && sol::required_arity<^^geo::convert<long, char>> == 1);
static_assert(sol::arity<^^geo::count<>> == 1);
static_assert(sol::arity<^^geo::count<char, double>> == 3 && sol::required_arity<^^geo::count<char, double>> == 3);
static_assert(sol::arity<area_pp> == 2);
static_assert(sol::arity<^^S::id> == 0);
static_assert(sol::arity<^^S::move> == 2 && sol::required_arity<^^S::move> == 1);
static_assert(sol::arity<^^S::grow> == 1 && sol::required_arity<^^S::grow> == 1);
static_assert(sol::arity<^^S::slot<S&>> == 1);
static_assert(sol::arity<^^S::make> == 2);
static_assert(sol::arity<ctor_0> == 0);
static_assert(sol::arity<ctor_id> == 2 && sol::required_arity<ctor_id> == 1);
static_assert(sol::arity<ctor_name> == 1 && sol::required_arity<ctor_name> == 1);

// ---------------------------------------------------------------- types
static_assert(std::is_same_v<sol::param_tuple<^^geo::clip>, std::tuple<int, int, int>>);
static_assert(std::is_same_v<sol::param_tuple<^^geo::sink>, std::tuple<>>);
static_assert(std::is_same_v<sol::param_tuple<^^geo::mix>,
                             std::tuple<int, int*, const geo::Point*, geo::Point, const char*, bool>>);
static_assert(std::is_same_v<sol::param_tuple<area_pp>, std::tuple<geo::Point, geo::Point>>);
static_assert(std::is_same_v<sol::param_tuple<^^geo::convert<long, char>>, std::tuple<char, int>>);
static_assert(std::is_same_v<sol::param_tuple<^^geo::count<char, double>>, std::tuple<bool, char, double>>);
static_assert(std::is_same_v<sol::param_tuple<^^S::grow>, std::tuple<double>>);
static_assert(std::is_same_v<sol::param_tuple<^^S::slot<const S&>>, std::tuple<int>>);
static_assert(std::is_same_v<sol::param_tuple<ctor_name>, std::tuple<const char*>>);
static_assert(std::is_same_v<sol::param_tuple<ctor_copy>, std::tuple<S>>);
static_assert(std::is_same_v<sol::return_type<^^geo::mix>, long>);
static_assert(std::is_same_v<sol::return_type<^^geo::trace>, void>);
static_assert(std::is_same_v<sol::return_type<area_pp>, double>);
static_assert(std::is_same_v<sol::return_type<^^geo::convert<long, char>>, long>);
static_assert(std::is_same_v<sol::return_type<^^geo::unit_of>, geo::Unit>);
static_assert(std::is_same_v<sol::return_type<^^geo::table>, const geo::Point* const*>);
static_assert(std::is_same_v<sol::return_type<^^geo::pick>, int&>);
static_assert(std::is_same_v<sol::return_type<^^S::move>, S&>);
static_assert(std::is_same_v<sol::return_type<^^S::at>, const geo::Point&>);

// ---------------------------------------------------------------- names and flags
static_assert(names(sol::param_names<^^geo::clip>, {"value", "lo", "hi"}));
static_assert(names(sol::param_names<^^geo::sink>, {}));
static_assert(names(sol::param_names<^^geo::trace>, {"fmt"}));
static_assert(names(sol::param_names<^^geo::anon>, {"", "named", ""}));
static_assert(names(sol::param_names<^^geo::later>, {"first", "second"}));
static_assert(names(sol::param_names<^^geo::clash>, {"", "b"}));
static_assert(names(sol::param_names<^^geo::convert<long, char>>, {"from", "digits"}));
static_assert(names(sol::param_names<^^geo::count<char, double>>, {"head", "", ""}));
static_assert(names(sol::param_names<area_ii>, {"w", "h"}));
static_assert(names(sol::param_names<^^S::grow>, {"factor"}));
static_assert(names(sol::param_names<^^S::at>, {"", "table", "tmp"}));
static_assert(names(sol::param_names<ctor_id>, {"id", "scale"}));
static_assert(names(sol::param_names<ctor_name>, {"name"}));

static_assert(sol::is_variadic<^^geo::trace> && sol::is_variadic<^^geo::sink>);
static_assert(!sol::is_variadic<^^geo::clip> && !sol::is_variadic<^^geo::count<char, double>> && !sol::is_variadic<ctor_id>);
static_assert(sol::has_explicit_object<^^S::grow> && sol::has_explicit_object<^^S::slot<S&>>);
static_assert(!sol::has_explicit_object<^^S::move> && !sol::has_explicit_object<^^S::make> &&
              !sol::has_explicit_object<^^geo::clip> && !sol::has_explicit_object<ctor_id>);

// ---------------------------------------------------------------- signature strings
static_assert(sol::signature<^^geo::clip> == "clip(int value, int lo = ?, int hi = ?) noexcept -> int");
static_assert(sol::signature<^^geo::trace> == "trace(char const* fmt, ...) -> void");
static_assert(sol::signature<^^geo::sink> == "sink(...) noexcept -> void");
static_assert(sol::signature<^^geo::mix> ==
              "mix(int a, int* arr, Point const* p, Point&& tmp, char const* const& label, bool flag = ?) -> long");
static_assert(sol::signature<^^geo::anon> == "anon(int, double named, char) -> int");
static_assert(sol::signature<^^geo::later> == "later(int first, long second = ?) -> int");
static_assert(sol::signature<^^geo::clash> == "clash(int, int b) -> int");
static_assert(sol::signature<^^geo::unit_of> == "unit_of(Point p, Unit u = ?) -> Unit");
static_assert(sol::signature<^^geo::table> ==
              "table(Point* const* rows, Point const** cols, Point const& origin) noexcept -> Point const* const*");
static_assert(sol::signature<^^geo::pick> == "pick(int& a, int& b, bool first) -> int&");
static_assert(sol::signature<^^geo::convert<long, char>> == "convert(char from, int digits = ?) -> long");
static_assert(sol::signature<^^geo::convert<double, long>> == "convert(long from, int digits = ?) -> double");
static_assert(sol::signature<^^geo::locate<geo::Point>> == "locate(Point& in, Point const* hint = ?) noexcept -> Point const*");
static_assert(sol::arity<^^geo::locate<int>> == 2 && sol::required_arity<^^geo::locate<int>> == 1);
static_assert(std::is_same_v<sol::param_tuple<^^geo::locate<const char>>, std::tuple<char, const char*>>);
static_assert(sol::signature<^^geo::count<char, double>> == "count(bool head, char, double) -> int");
static_assert(sol::signature<area_d> == "area(double r) -> double");
static_assert(sol::signature<area_pp> == "area(Point const& a, Point const& b) noexcept -> double");
static_assert(sol::signature<^^S::id> == "id() const noexcept -> int");
static_assert(sol::signature<^^S::move> == "move(int dx, int dy = ?) -> Sprite&");
static_assert(sol::signature<^^S::grow> == "grow(double factor) -> void");
static_assert(sol::signature<^^S::slot<const S&>> == "slot(int index) -> int");
static_assert(sol::signature<^^S::make> == "make(int a, int b) -> Sprite");
static_assert(sol::signature<^^S::at> == "at(int, Point* const* table, Point&& tmp) const -> Point const&");

static_assert(sol::signature_of(geo::clip) == sol::signature<^^geo::clip>);
static_assert(sol::signature_of(geo::trace) == "trace(char const* fmt, ...) -> void");
static_assert(sol::signature_of<double(double)>(geo::area) == "area(double r) -> double");
static_assert(sol::signature_of<int(int, int)>(geo::area) == "area(int w, int h) -> int");
static_assert(sol::signature_of(static_cast<double (&)(const geo::Point&, const geo::Point&) noexcept>(geo::area)) ==
              "area(Point const& a, Point const& b) noexcept -> double");
static_assert(sol::signature_of(S::make) == "make(int a, int b) -> Sprite");

// ---------------------------------------------------------------- apply (compile time)
static_assert(sol::apply<^^geo::clip>(std::tuple{300}) == 255);
static_assert(sol::apply<^^geo::clip>(std::tuple{-5, 10}) == 10);
static_assert(sol::apply<^^geo::clip>(std::array{50, 60, 70}) == 60);
static_assert(sol::apply<area_ii>(std::pair{3, 4}) == 12);
static_assert(sol::apply<area_d>(std::tuple{2.0}) == 12.0);
static_assert(sol::apply<^^geo::convert<long, char>>(std::tuple{'a'}) == 97L);
static_assert(sol::apply<^^geo::count<char, double>>(std::tuple{true, 'x', 1.5}) == 3);
static_assert(sol::apply<^^S::make>(std::tuple{1, 2}).id() == 3);
static_assert(sol::apply<^^S::id>(S{41}, std::tuple{}) == 41);
static_assert(std::is_same_v<decltype(sol::apply<^^S::move>(std::declval<S&>(), std::tuple{1, 2})), S&>);
static_assert(std::is_same_v<decltype(sol::apply<^^geo::pick>(std::declval<std::tuple<int&, int&, bool>>())), int&>);
static_assert(std::is_same_v<decltype(sol::apply<^^geo::clip>(std::tuple{1})), int>);
static_assert(std::is_same_v<decltype(sol::apply<^^S::grow>(std::declval<S&>(), std::tuple{2.0})), void>);
constexpr int moved_twice() {
    S s{1};
    sol::apply<^^S::move>(s, std::tuple{2}).move(3, 4);
    sol::apply<^^S::grow>(s, std::tuple{4.0});
    return s.x * int(s.scale) + sol::apply<^^S::slot<S&>>(s, std::tuple{10});
}
static_assert(moved_twice() == 9 * 4 + 11);

// ---------------------------------------------------------------- inside a function
std::string traced(int count, double ratio, const std::string& label, bool flag, long& sink) {
    std::string out;
    static constexpr auto vars = std::define_static_array(sol::argument_variables());
    static_assert(vars.size() == 5);
    template for (constexpr info v : vars) {
        static_assert(is_variable(v));
        out += identifier_of(v);
        out += '=';
        out += std::format("{}", [:v:]);
        out += ';';
    }
    [:vars[4]:] = 77;
    [:vars[0]:] += 1;
    out += std::format("{}", count);
    return out;
}
struct Accumulator {
    int total = 0;
    int add(int amount, int times) {
        template for (constexpr info v : std::define_static_array(sol::argument_variables())) total += [:v:];
        return total;
    }
    template <class T> static std::string show(T first, T second) {
        std::string out;
        template for (constexpr info v : std::define_static_array(sol::argument_variables())) {
            out += identifier_of(v);
            out += std::format(":{} ", [:v:]);
        }
        return out;
    }
};

// ---------------------------------------------------------------- runtime
static int failures = 0;
#define CHECK(cond)                                              \
    do {                                                         \
        if (!(cond)) {                                           \
            ++failures;                                          \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);  \
        }                                                        \
    } while (0)

using Args = std::vector<std::string_view>;
template <class F> bool throws_out_of_range(F f) {
    try {
        f();
    } catch (const std::out_of_range&) {
        return true;
    } catch (...) {
    }
    return false;
}

int main() {
    // apply with move-only and reference elements
    CHECK(sol::apply<^^geo::take>(std::tuple{std::make_unique<int>(4), 3}) == 7);
    CHECK(sol::apply<^^geo::take>(std::tuple{std::make_unique<int>(4)}) == 5);
    int a = 1, b = 2;
    sol::apply<^^geo::pick>(std::forward_as_tuple(a, b, false)) = 9;
    CHECK(a == 1 && b == 9);
    geo::Sprite sp{5};
    geo::Sprite& same = sol::apply<^^S::move>(sp, std::tuple{2, 3});
    CHECK(&same == &sp && sp.x == 5);
    const geo::Sprite csp{8};
    CHECK(sol::apply<^^S::id>(csp, std::tuple{}) == 8);

    // dispatch: namespace
    CHECK(sol::dispatch<^^shell>("add", Args{"1"}) == "11");
    CHECK(sol::dispatch<^^shell>("add", Args{"1", "2"}) == "3");
    CHECK(sol::dispatch<^^shell>("add", Args{"1", "2", "-30"}) == "-27");
    CHECK(sol::dispatch<^^shell>("neg", Args{"7"}) == "-7");
    CHECK(sol::dispatch<^^shell>("neg", Args{"-5000000000"}) == "5000000000");
    CHECK(sol::dispatch<^^shell>("twice", Args{"21"}) == "42");
    CHECK(sol::dispatch<^^shell>("both", Args{"true", "false"}) == "false");
    CHECK(sol::dispatch<^^shell>("both", Args{"true", "true"}) == "true");
    CHECK(sol::dispatch<^^shell>("half", Args{"5"}) == "2.5");
    CHECK(sol::dispatch<^^shell>("half", Args{"0.5"}) == "0.25");
    CHECK(sol::dispatch<^^shell>("repeat", Args{"ab"}) == "abab");
    CHECK(sol::dispatch<^^shell>("repeat", Args{"ab", "3"}) == "ababab");
    CHECK(sol::dispatch<^^shell>("echo", Args{"hello world"}) == "hello world");
    CHECK(sol::dispatch<^^shell>("join", Args{"x", "y"}) == "x+y");
    CHECK(sol::dispatch<^^shell>("join", Args{"x", "y", "::"}) == "x::y");
    CHECK(sol::dispatch<^^shell>("blank", Args{}) == "true");
    CHECK(sol::dispatch<^^shell>("blank", Args{"q"}) == "false");
    CHECK(shell::calls == 0);
    CHECK(sol::dispatch<^^shell>("bump", Args{}) == "");
    CHECK(sol::dispatch<^^shell>("bump", Args{}).empty());
    CHECK(shell::calls == 2);
    std::array<std::string_view, 2> two{"40", "2"};
    CHECK(sol::dispatch<^^shell>("add", two) == "42");
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("nope", Args{}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("add", Args{}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("add", Args{"1", "2", "3", "4"}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("bump", Args{"1"}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("ident", Args{"1"}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("only_here", Args{"1"}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("counter", Args{}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("_tok", Args{"1"}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^shell>("", Args{}); }));
    CHECK(sol::dispatch<^^shell::sub>("only_here", Args{"6"}) == "6");

    // dispatch: class
    CHECK(sol::dispatch<^^Robot>("version", Args{}) == "7");
    CHECK(sol::dispatch<^^Robot>("model", Args{}) == "RX");
    CHECK(sol::dispatch<^^Robot>("model", Args{"true"}) == "RX-verbose");
    CHECK(throws_out_of_range([] { sol::dispatch<^^Robot>("battery", Args{}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^Robot>("secret_code", Args{}); }));
    CHECK(throws_out_of_range([] { sol::dispatch<^^Robot>("version", Args{"1"}); }));
    Robot robot{50};
    CHECK(sol::dispatch<^^Robot>(robot, "battery", Args{}) == "50");
    CHECK(sol::dispatch<^^Robot>(robot, "charge", Args{"5"}) == "");
    CHECK(robot.battery() == 55);
    CHECK(sol::dispatch<^^Robot>(robot, "charge", Args{}) == "");
    CHECK(robot.battery() == 155);
    CHECK(sol::dispatch<^^Robot>(robot, "say", Args{"hi", "3"}) == "hihihi");
    CHECK(sol::dispatch<^^Robot>(robot, "step", Args{"-4"}) == "false");
    CHECK(sol::dispatch<^^Robot>(robot, "step", Args{"9"}) == "true");
    CHECK(robot.position == 5);
    CHECK(throws_out_of_range([&] { sol::dispatch<^^Robot>(robot, "version", Args{}); }));
    CHECK(throws_out_of_range([&] { sol::dispatch<^^Robot>(robot, "self_destruct", Args{}); }));
    CHECK(throws_out_of_range([&] { sol::dispatch<^^Robot>(robot, "say", Args{"hi"}); }));
    CHECK(throws_out_of_range([&] { sol::dispatch<^^Robot>(robot, "position", Args{}); }));
    CHECK(robot.battery() == 155);

    // argument variables
    long sink = 0;
    CHECK(traced(3, 0.5, "hey", true, sink) == "count=3;ratio=0.5;label=hey;flag=true;sink=0;4");
    CHECK(sink == 77);
    Accumulator acc;
    CHECK(acc.add(3, 4) == 7 && acc.add(10, 20) == 37);
    CHECK(Accumulator::show(1, 2) == "first:1 second:2 ");
    CHECK(Accumulator::show<std::string>("a", "b") == "first:a second:b ");

    if (failures) return 1;
    std::puts("PASS");
}
