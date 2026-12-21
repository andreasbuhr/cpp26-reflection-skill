#include "solution.hpp"
#include <array>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <memory>
#include <meta>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std::meta;

namespace zoo {
using Real = double;
using Nothing = void;
struct Vec { int x, y; };
enum class Mode { off, on };

// ------------------------------------------------------------ interfaces
struct Device {
    using id_type = int;
    static constexpr int version = 3;
    explicit Device(int);
    Real level() const;
    Nothing set(const int value);
    void set(const std::string& key, Real v);
    std::string describe(Mode m, const Vec* origin) const noexcept;
    const std::string& label() const;
    int consume(std::unique_ptr<int> p);
    void fill(std::vector<int>& out, int n) const;
    bool operator==(const Device&) const;
    explicit operator bool() const;
    static int instances();
    template <class T> void visit(T&&);
    int reset() noexcept;
    void set(Vec&& v) noexcept;
    long tally(int arr[4], char const* const* names);
    ~Device();

  private:
    void internal();
    int cache;
};
template <class T> struct Stack {
    void push(T v);
    T pop();
    bool empty() const noexcept;
    const T& top() const;
};
template <class T, int Scale, bool Dense, std::size_t N> struct Grid { T cells[N]; };
struct Named {
    std::string title() const;
    [[=sol::slot{"rename"}]] void title(std::string t);
};
struct Secret { void secret(); };
struct Sized { int size() const noexcept; };
struct Panel : Named, private Secret, Sized {
    void draw(Grid<Vec, -2, true, 3>& g, const std::array<long, 4>& palette) const;
    [[=sol::slot{"resize_wh"}]] void resize(int w, int h);
    void resize(double factor);
    [[=sol::slot{"resize_like"}]] void resize(const Vec& like) noexcept;
    void title(int index);
};
template <class T> struct Queue : Sized {
    [[=sol::slot{"enqueue"}]] void put(T v);
    [[=sol::slot{"enqueue_n"}]] void put(T v, int n);
    T take();
};
struct Empty {};
struct Small {
    int ping() const noexcept;
    Vec& origin();
};

// ------------------------------------------------------------ implementations
struct Sensor {
    double lvl = 1.5;
    std::string name = "sensor";
    std::vector<std::string> trace;
    int resets = 0;
    Vec last{0, 0};

    Sensor() = default;
    explicit Sensor(double l) : lvl(l) {}
    bool operator==(const Sensor&) const = default;
    explicit operator bool() const { return true; }

    static void set(long) {}                                        // static: not an implementation
    template <class X> void set(X) { trace.push_back("template"); } // template: not an implementation
    void set(std::string key) { trace.push_back("wrong:" + key); }  // other parameter types
    double level() { return -1; }                                   // not const: not an implementation
    double level() const { return lvl; }
    void set(int value, int scale = 10) { lvl = value * scale; }    // extra defaulted parameter
    void set(this Sensor& self, const std::string& key, double v) { self.trace.push_back(key); self.lvl = v; }
    std::string describe(this const Sensor& self, Mode m, const Vec* origin) noexcept {
        return self.name + (m == Mode::on ? ":on:" : ":off:") + std::to_string(origin ? origin->x : -1);
    }
    const std::string& label() const { return name; }
    int consume(std::unique_ptr<int> p) { return p ? *p * 2 : -1; }
    void fill(std::vector<int>& out, int n) const { for (int i = 0; i < n; ++i) out.push_back(i); }
    int reset() const noexcept { return 7; }                        // const implements non-const; declared first
    int reset() noexcept { return ++resets; }
    void set(Vec&& v) noexcept { last = v; }
    long tally(int* arr, const char* const* names) { return arr[0] + (names ? 1 : 0); }
};

struct Base { double level() const { return 0; } int reset() noexcept { return 0; } };
struct Broken : Base {                                  // inherited level/reset do not count
    void set(int) = delete;                             // deleted
    void set(std::string& key, double v);               // string& is not string const&
    std::string describe(Mode, const Vec*) const;       // not noexcept
    std::string label() const;                          // other return type
    int consume(std::unique_ptr<int> p, int extra);     // extra parameter without default
    void fill(std::vector<int>& out, int n);            // not const
    void set(Vec&& v) && noexcept;                      // ref-qualified
    static long tally(int*, const char* const*);        // static

  private:
    int reset() noexcept;                               // private
};
struct Partial {
    double level() const { return 0; }
    void set(this const Partial&, int) {}                           // const explicit object: fine
    void set(const std::string&, double) const {}
    std::string describe(this Partial&, Mode, const Vec*) noexcept; // non-const object for a const function
    const std::string& label();
    int consume(std::unique_ptr<int>&& p);
    void fill(std::vector<int>&, int = 0, int = 1) const {}
    int reset() noexcept(false);
    void set(Vec&&, int = 0) noexcept {}
    long tally(int*, const char**);
};

struct Board {
    std::string t = "board";
    int w = 0, h = 0, n = 0;
    std::string title() const { return t; }
    void title(std::string s) { t = std::move(s); }
    int size() const noexcept { return w * h; }
    void draw(Grid<Vec, -2, true, 3>& g, const std::array<long, 4>& palette) const { g.cells[1].x = palette[3]; }
    void resize(int nw, int nh) { w = nw; h = nh; }
    void resize(double f) { w = static_cast<int>(w * f); h = static_cast<int>(h * f); }
    void resize(const Vec& like) noexcept { w = like.x; h = like.y; }
    void title(int index) { n = index; }
};
template <class T> struct Ring {
    std::vector<T> q;
    int size() const noexcept { return static_cast<int>(q.size()); }
    void put(T v) { q.push_back(std::move(v)); }
    void put(T v, int n) { while (n-- > 0) q.push_back(v); }
    T take() { T v = std::move(q.front()); q.erase(q.begin()); return v; }
};
template <class T> struct VecStack {
    std::vector<T> items;
    void push(T v) { items.push_back(std::move(v)); }
    T pop() { T v = std::move(items.back()); items.pop_back(); return v; }
    bool empty() const noexcept { return items.empty(); }
    const T& top() const { return items.back(); }
};
struct Fixed {
    int value;
    Vec o{1, 2};
    constexpr int ping() const noexcept { return value; }
    constexpr Vec& origin() { return o; }
};
}  // namespace zoo

// ============================================================ helpers
constexpr access_context all = access_context::unchecked();
consteval std::size_t n_fields(info c) { return nonstatic_data_members_of(c, all).size(); }
consteval bool has_field(info c, std::size_t i, std::string_view name, info type) {
    auto f = nonstatic_data_members_of(c, all);
    return i < f.size() && has_identifier(f[i]) && identifier_of(f[i]) == name && is_public(f[i]) &&
           dealias(type_of(f[i])) == dealias(type);
}
consteval bool plain_aggregate(info c) {
    return is_aggregate_type(c) && bases_of(c, all).empty() && static_data_members_of(c, all).empty();
}
template <class R, class W = std::initializer_list<std::string_view>>
constexpr bool list_is(const R& got, const W& want) {
    if (got.size() != want.size()) return false;
    std::size_t i = 0;
    for (std::string_view w : want)
        if (std::string_view(got[i++]) != w) return false;
    return true;
}

// ============================================================ vtable
using DV = sol::vtable<zoo::Device>;
static_assert(plain_aggregate(^^DV) && n_fields(^^DV) == 10);
static_assert(has_field(^^DV, 0, "level", ^^double (*)(const void*)));
static_assert(has_field(^^DV, 1, "set_0", ^^void (*)(void*, int)));
static_assert(has_field(^^DV, 2, "set_1", ^^void (*)(void*, const std::string&, double)));
static_assert(has_field(^^DV, 3, "describe", ^^std::string (*)(const void*, zoo::Mode, const zoo::Vec*) noexcept));
static_assert(has_field(^^DV, 4, "label", ^^const std::string& (*)(const void*)));
static_assert(has_field(^^DV, 5, "consume", ^^int (*)(void*, std::unique_ptr<int>)));
static_assert(has_field(^^DV, 6, "fill", ^^void (*)(const void*, std::vector<int>&, int)));
static_assert(has_field(^^DV, 7, "reset", ^^int (*)(void*) noexcept));
static_assert(has_field(^^DV, 8, "set_2", ^^void (*)(void*, zoo::Vec&&) noexcept));
static_assert(has_field(^^DV, 9, "tally", ^^long (*)(void*, int*, const char* const*)));
static_assert(std::is_same_v<sol::vtable<zoo::Device>, DV>);

using SI = sol::vtable<zoo::Stack<int>>;
using SS = sol::vtable<zoo::Stack<std::string>>;
static_assert(!std::is_same_v<SI, SS> && plain_aggregate(^^SS) && n_fields(^^SI) == 4 && n_fields(^^SS) == 4);
static_assert(has_field(^^SI, 0, "push", ^^void (*)(void*, int)) && has_field(^^SI, 1, "pop", ^^int (*)(void*)));
static_assert(has_field(^^SI, 2, "empty", ^^bool (*)(const void*) noexcept));
static_assert(has_field(^^SI, 3, "top", ^^const int& (*)(const void*)));
static_assert(has_field(^^SS, 0, "push", ^^void (*)(void*, std::string)));
static_assert(has_field(^^SS, 3, "top", ^^const std::string& (*)(const void*)));
static_assert(plain_aggregate(^^sol::vtable<zoo::Empty>) && n_fields(^^sol::vtable<zoo::Empty>) == 0);

// ---- base interfaces, explicitly named slots, constant template arguments
using PV = sol::vtable<zoo::Panel>;
static_assert(plain_aggregate(^^PV) && n_fields(^^PV) == 8);
static_assert(has_field(^^PV, 0, "title_0", ^^std::string (*)(const void*)));
static_assert(has_field(^^PV, 1, "rename", ^^void (*)(void*, std::string)));
static_assert(has_field(^^PV, 2, "size", ^^int (*)(const void*) noexcept));
static_assert(has_field(^^PV, 3, "draw", ^^void (*)(const void*, zoo::Grid<zoo::Vec, -2, true, 3>&, const std::array<long, 4>&)));
static_assert(has_field(^^PV, 4, "resize_wh", ^^void (*)(void*, int, int)));
static_assert(has_field(^^PV, 5, "resize", ^^void (*)(void*, double)));
static_assert(has_field(^^PV, 6, "resize_like", ^^void (*)(void*, const zoo::Vec&) noexcept));
static_assert(has_field(^^PV, 7, "title_1", ^^void (*)(void*, int)));
using QV = sol::vtable<zoo::Queue<long>>;
static_assert(n_fields(^^QV) == 4 && has_field(^^QV, 0, "size", ^^int (*)(const void*) noexcept));
static_assert(has_field(^^QV, 1, "enqueue", ^^void (*)(void*, long)) && has_field(^^QV, 2, "enqueue_n", ^^void (*)(void*, long, int)));
static_assert(has_field(^^QV, 3, "take", ^^long (*)(void*)));
static_assert(has_field(^^sol::counters<zoo::Panel>, 1, "rename", ^^std::size_t) && n_fields(^^sol::counters<zoo::Panel>) == 8);
static_assert(has_field(^^sol::counters<zoo::Panel>, 7, "title_1", ^^std::size_t));
static_assert(n_fields(^^sol::results<zoo::Panel>) == 2 && has_field(^^sol::results<zoo::Panel>, 0, "title_0", ^^std::string));
static_assert(has_field(^^sol::results<zoo::Panel>, 1, "size", ^^int));
static_assert(list_is(sol::signatures<zoo::Panel>, {
    "title() const -> string",
    "title(string) -> void",
    "size() const noexcept -> int",
    "draw(Grid<Vec, -2, true, 3>&, array<long, 4> const&) const -> void",
    "resize(int, int) -> void",
    "resize(double) -> void",
    "resize(Vec const&) noexcept -> void",
    "title(int) -> void"}));
static_assert(list_is(sol::signatures<zoo::Queue<zoo::Grid<bool, 7, false, 0>>>, {
    "size() const noexcept -> int",
    "put(Grid<bool, 7, false, 0>) -> void",
    "put(Grid<bool, 7, false, 0>, int) -> void",
    "take() -> Grid<bool, 7, false, 0>"}));
static_assert(sol::implements<zoo::Board, zoo::Panel> && sol::implements<zoo::Board, zoo::Named>);
static_assert(sol::implements<zoo::Ring<long>, zoo::Queue<long>> && sol::implements<zoo::Ring<long>, zoo::Sized>);
static_assert(list_is(sol::missing<zoo::Ring<long>, zoo::Queue<int>>, {"put(int) -> void", "put(int, int) -> void", "take() -> int"}));
static_assert(list_is(sol::missing<zoo::Panel, zoo::Panel>, {"title() const -> string", "title(string) -> void", "size() const noexcept -> int"}));

// ============================================================ signatures / implements / missing
static_assert(list_is(sol::signatures<zoo::Device>, {
    "level() const -> double",
    "set(int) -> void",
    "set(string const&, double) -> void",
    "describe(Mode, Vec const*) const noexcept -> string",
    "label() const -> string const&",
    "consume(unique_ptr<int, default_delete<int>>) -> int",
    "fill(vector<int, allocator<int>>&, int) const -> void",
    "reset() noexcept -> int",
    "set(Vec&&) noexcept -> void",
    "tally(int*, char const* const*) -> long"}));
static_assert(list_is(sol::signatures<zoo::Stack<zoo::Vec*>>, {
    "push(Vec*) -> void", "pop() -> Vec*", "empty() const noexcept -> bool", "top() const -> Vec* const&"}));
static_assert(list_is(sol::signatures<zoo::Small>, {"ping() const noexcept -> int", "origin() -> Vec&"}));
static_assert(sol::signatures<zoo::Empty>.empty());
static_assert(std::is_same_v<decltype(sol::signatures<zoo::Empty>), const std::span<const std::string_view>>);
static_assert(std::is_same_v<decltype(sol::missing<zoo::Vec, zoo::Empty>), const std::span<const std::string_view>>);

static_assert(sol::implements<zoo::Sensor, zoo::Device> && sol::missing<zoo::Sensor, zoo::Device>.empty());
static_assert(sol::implements<zoo::VecStack<int>, zoo::Stack<int>>);
static_assert(sol::implements<zoo::VecStack<std::string>, zoo::Stack<std::string>>);
static_assert(!sol::implements<zoo::VecStack<int>, zoo::Stack<long>>);
static_assert(list_is(sol::missing<zoo::VecStack<int>, zoo::Stack<long>>,
                      {"push(long) -> void", "pop() -> long", "top() const -> long const&"}));
static_assert(sol::implements<zoo::Fixed, zoo::Small> && sol::implements<zoo::Fixed, zoo::Empty>);
static_assert(sol::implements<zoo::Vec, zoo::Empty> && sol::implements<zoo::Empty, zoo::Empty>);
static_assert(!sol::implements<zoo::Empty, zoo::Small> && sol::missing<zoo::Empty, zoo::Small>.size() == 2);
static_assert(!sol::implements<zoo::Device, zoo::Small>);

static_assert(!sol::implements<zoo::Broken, zoo::Device>);
static_assert(list_is(sol::missing<zoo::Broken, zoo::Device>, sol::signatures<zoo::Device>));
static_assert(!sol::implements<zoo::Partial, zoo::Device>);
static_assert(list_is(sol::missing<zoo::Partial, zoo::Device>, {
    "describe(Mode, Vec const*) const noexcept -> string",
    "label() const -> string const&",
    "consume(unique_ptr<int, default_delete<int>>) -> int",
    "reset() noexcept -> int",
    "tally(int*, char const* const*) -> long"}));
// an interface is not an implementation of itself only if ... it is: same public declarations
static_assert(sol::implements<zoo::Small, zoo::Small>);

static_assert(std::is_constructible_v<sol::dyn<zoo::Device>, zoo::Sensor&>);
static_assert(!std::is_constructible_v<sol::dyn<zoo::Device>, zoo::Broken&>);
static_assert(!std::is_constructible_v<sol::dyn<zoo::Device>, zoo::Partial&>);
static_assert(std::is_constructible_v<sol::dyn<zoo::Empty>, zoo::Vec&>);
static_assert(std::is_copy_constructible_v<sol::dyn<zoo::Device>>);

// ============================================================ vtable_for is usable at compile time
constexpr zoo::Fixed fx{41};
static_assert(sol::vtable_for<zoo::Fixed, zoo::Small>.ping != nullptr);
static_assert(sol::vtable_for<zoo::Fixed, zoo::Small>.ping(&fx) == 41);
constexpr int via_table() {
    zoo::Fixed f{5};
    const sol::vtable<zoo::Small>& t = sol::vtable_for<zoo::Fixed, zoo::Small>;
    t.origin(&f).y = 30;
    return t.ping(&f) + f.o.y;
}
static_assert(via_table() == 35);

// ============================================================ counters / results
using DC = sol::counters<zoo::Device>;
static_assert(plain_aggregate(^^DC) && n_fields(^^DC) == 10);
static_assert(has_field(^^DC, 0, "level", ^^std::size_t) && has_field(^^DC, 1, "set_0", ^^std::size_t));
static_assert(has_field(^^DC, 2, "set_1", ^^std::size_t) && has_field(^^DC, 8, "set_2", ^^std::size_t));
static_assert(has_field(^^DC, 9, "tally", ^^std::size_t));
using DR = sol::results<zoo::Device>;
static_assert(plain_aggregate(^^DR) && n_fields(^^DR) == 6);
static_assert(has_field(^^DR, 0, "level", ^^double) && has_field(^^DR, 1, "describe", ^^std::string));
static_assert(has_field(^^DR, 2, "label", ^^std::string) && has_field(^^DR, 3, "consume", ^^int));
static_assert(has_field(^^DR, 4, "reset", ^^int) && has_field(^^DR, 5, "tally", ^^long));
static_assert(n_fields(^^sol::results<zoo::Small>) == 2 && has_field(^^sol::results<zoo::Small>, 1, "origin", ^^zoo::Vec));
static_assert(n_fields(^^sol::results<zoo::Empty>) == 0 && n_fields(^^sol::counters<zoo::Empty>) == 0);
static_assert(has_field(^^sol::results<zoo::Stack<zoo::Vec>>, 2, "top", ^^zoo::Vec));
static_assert(n_fields(^^sol::results<zoo::Stack<zoo::Vec>>) == 3);

// ============================================================ run time
static int fails = 0;
#define CHECK(...) \
    do { if (!(__VA_ARGS__)) { ++fails; std::cout << "FAILED line " << __LINE__ << ": " #__VA_ARGS__ "\n"; } } while (0)

int main() {
    // ---- dyn over a conforming object
    zoo::Sensor s;
    sol::dyn<zoo::Device> d(s);
    CHECK(d.object() == &s);
    CHECK(d.table() == &sol::vtable_for<zoo::Sensor, zoo::Device>);
    static_assert(std::is_same_v<decltype(d.call<"level">()), double>);
    static_assert(std::is_same_v<decltype(d.call<"set_0">(1)), void>);
    static_assert(std::is_same_v<decltype(d.call<"label">()), const std::string&>);
    static_assert(std::is_same_v<decltype(d.call<"describe">(zoo::Mode::on, nullptr)), std::string>);
    CHECK(d.call<"level">() == 1.5);
    d.call<"set_0">(4);
    CHECK(s.lvl == 40 && s.trace.empty());
    d.call<"set_1">("gain", 2.5);
    CHECK(s.lvl == 2.5 && s.trace.size() == 1 && s.trace[0] == "gain");
    zoo::Vec at{9, 8};
    CHECK(d.call<"describe">(zoo::Mode::on, &at) == "sensor:on:9");
    CHECK(d.call<"describe">(zoo::Mode::off, nullptr) == "sensor:off:-1");
    CHECK(&d.call<"label">() == &s.name);
    CHECK(d.call<"consume">(std::make_unique<int>(21)) == 42);
    auto up = std::make_unique<int>(5);
    CHECK(d.call<"consume">(std::move(up)) == 10 && !up);
    std::vector<int> out;
    d.call<"fill">(out, 3);
    CHECK(out.size() == 3 && out[2] == 2);
    CHECK(d.call<"reset">() == 7 && s.resets == 0);  // first qualifying function in declaration order
    d.call<"set_2">(zoo::Vec{3, 4});
    CHECK(s.last.x == 3 && s.last.y == 4);
    int arr[4] = {6, 0, 0, 0};
    CHECK(d.call<"tally">(arr, nullptr) == 6);
    const sol::dyn<zoo::Device> copy = d;
    CHECK(copy.call<"level">() == 2.5 && copy.table() == d.table());

    // ---- direct use of the table
    const auto& table = sol::vtable_for<zoo::Sensor, zoo::Device>;
    table.set_0(&s, 2);
    CHECK(table.level(&s) == 20.0 && table.label(&s) == "sensor");

    // ---- interface that is a template specialization
    zoo::VecStack<std::string> vs;
    sol::dyn<zoo::Stack<std::string>> st(vs);
    CHECK(st.call<"empty">());
    st.call<"push">("a");
    st.call<"push">(std::string(40, 'b'));
    CHECK(!st.call<"empty">() && st.call<"top">().size() == 40 && &st.call<"top">() == &vs.items.back());
    CHECK(st.call<"pop">().size() == 40 && st.call<"pop">() == "a" && vs.items.empty());

    // ---- base interfaces, explicit slot names, selection by function name
    {
        zoo::Board b;
        sol::dyn<zoo::Panel> p(b);
        CHECK(p.call<"title_0">() == "board");
        p.call<"rename">("main");
        p.call<"title_1">(4);
        CHECK(b.t == "main" && b.n == 4);
        p.call<"resize_wh">(6, 4);
        CHECK(p.call<"size">() == 24);
        p.call<"resize">(0.5);
        CHECK(b.w == 3 && b.h == 2);
        p.call<"resize_like">(zoo::Vec{9, 9});
        CHECK(b.w == 9);
        zoo::Grid<zoo::Vec, -2, true, 3> g{};
        p.call<"draw">(g, std::array<long, 4>{1, 2, 3, 44});
        CHECK(g.cells[1].x == 44);

        static_assert(std::is_same_v<decltype(p.invoke<"title">()), std::string>);
        static_assert(std::is_same_v<decltype(p.invoke<"title">(3)), void>);
        static_assert(std::is_same_v<decltype(p.invoke<"size">()), int>);
        CHECK(p.invoke<"title">() == "main");
        p.invoke<"title">(std::string("side"));
        p.invoke<"title">(8);
        CHECK(b.t == "side" && b.n == 8);
        p.invoke<"resize">(2, 5);
        CHECK(p.invoke<"size">() == 10);
        p.invoke<"resize">(3.0);
        CHECK(b.w == 6 && b.h == 15);
        p.invoke<"resize">(zoo::Vec{1, 1});
        CHECK(b.w == 1 && b.h == 1);
        p.invoke<"draw">(g, std::array<long, 4>{0, 0, 0, 5});
        CHECK(g.cells[1].x == 5);

        d.invoke<"set">(3);
        CHECK(s.lvl == 30);
        d.invoke<"set">("inv", 0.5);
        CHECK(s.lvl == 0.5 && s.trace.back() == "inv");
        d.invoke<"set">(zoo::Vec{7, 7});
        CHECK(s.last.x == 7 && d.invoke<"level">() == 0.5 && &d.invoke<"label">() == &s.name);
        static_assert(std::is_same_v<decltype(d.invoke<"label">()), const std::string&>);

        zoo::Ring<std::string> ring;
        sol::dyn<zoo::Queue<std::string>> q(ring);
        q.call<"enqueue">("a");
        q.call<"enqueue_n">("b", 2);
        q.invoke<"put">("c");
        q.invoke<"put">(std::string("d"), 2);
        CHECK(q.call<"size">() == 6 && q.call<"take">() == "a" && q.invoke<"take">() == "b" && ring.q.back() == "d");

        sol::logged<zoo::Panel> lg{p};
        auto lp = lg.as_dyn();
        lp.call<"rename">("x");
        lp.invoke<"resize">(2, 2);
        lp.invoke<"title">(1);
        CHECK(lp.call<"size">() == 4 && lp.call<"title_0">() == "x");
        CHECK(list_is(lg.log(), {"title(1)", "resize(2)", "title(1)", "size(0)", "title(0)"}));

        sol::mock<zoo::Panel> m;
        m.returns.title_0 = "mock";
        m.returns.size = 12;
        auto mp = m.as_dyn();
        mp.invoke<"resize">(1.0);
        mp.call<"resize_like">(zoo::Vec{});
        mp.call<"resize_like">(zoo::Vec{});
        CHECK(mp.invoke<"title">() == "mock" && mp.call<"size">() == 12);
        CHECK(m.calls.resize == 1 && m.calls.resize_like == 2 && m.calls.resize_wh == 0 && m.calls.title_0 == 1);
        CHECK(m.calls.title_1 == 0 && m.calls.rename == 0 && m.calls.size == 1 && m.calls.draw == 0);
    }

    // ---- hand-written table
    struct Counter { int n = 0; zoo::Vec v{0, 0}; } counter;
    sol::vtable<zoo::Small> custom{
        .ping = [](const void* p) noexcept -> int { return static_cast<const Counter*>(p)->n + 100; },
        .origin = [](void* p) -> zoo::Vec& { ++static_cast<Counter*>(p)->n; return static_cast<Counter*>(p)->v; }};
    sol::dyn<zoo::Small> raw(&counter, &custom);
    CHECK(raw.object() == &counter && raw.table() == &custom);
    raw.call<"origin">().x = 5;
    CHECK(raw.call<"ping">() == 101 && counter.v.x == 5);
    static_assert(std::is_same_v<decltype(raw.call<"origin">()), zoo::Vec&>);

    // ---- empty interface
    zoo::Vec plain{1, 2};
    sol::dyn<zoo::Empty> e(plain);
    CHECK(e.object() == &plain && e.table() == &sol::vtable_for<zoo::Vec, zoo::Empty>);

    // ---- logging decorator
    {
        zoo::Sensor t(3.0);
        sol::logged<zoo::Device> lg{sol::dyn<zoo::Device>(t)};
        CHECK(lg.log().empty());
        sol::dyn<zoo::Device> ld = lg.as_dyn();
        CHECK(ld.object() == &lg && ld.table() != &sol::vtable_for<zoo::Sensor, zoo::Device>);
        CHECK(ld.table() == lg.as_dyn().table());
        CHECK(ld.call<"level">() == 3.0);
        ld.call<"set_1">("k", 1.25);
        ld.call<"set_0">(3);
        CHECK(t.lvl == 30 && t.trace.size() == 1);
        CHECK(ld.call<"describe">(zoo::Mode::off, &at) == "sensor:off:9");
        CHECK(&ld.call<"label">() == &t.name);
        CHECK(ld.call<"consume">(std::make_unique<int>(4)) == 8);
        std::vector<int> o2;
        ld.call<"fill">(o2, 2);
        CHECK(o2.size() == 2);
        ld.call<"set_2">(zoo::Vec{1, 1});
        CHECK(ld.call<"reset">() == 7 && t.last.x == 1);
        CHECK(ld.call<"tally">(arr, nullptr) == 6);
        CHECK(list_is(lg.log(), {"level(0)", "set(2)", "set(1)", "describe(2)", "label(0)", "consume(1)", "fill(2)",
                                 "set(1)", "reset(0)", "tally(2)"}));
        // a decorated decorator
        sol::logged<zoo::Device> outer{ld};
        outer.as_dyn().call<"fill">(o2, 1);
        CHECK(o2.size() == 3 && outer.log().size() == 1 && outer.log()[0] == "fill(2)" && lg.log().size() == 11);
    }

    // ---- mock
    {
        sol::mock<zoo::Device> m;
        CHECK(m.calls.level == 0 && m.calls.set_2 == 0 && m.returns.level == 0.0 && m.returns.label.empty());
        m.returns.level = 2.5;
        m.returns.label = "mocked";
        m.returns.describe = "desc";
        m.returns.consume = 11;
        m.returns.tally = -4;
        sol::dyn<zoo::Device> md = m.as_dyn();
        CHECK(md.object() == &m);
        CHECK(md.call<"level">() == 2.5 && md.call<"level">() == 2.5);
        md.call<"set_0">(1);
        md.call<"set_1">("x", 1.0);
        md.call<"set_1">("y", 2.0);
        md.call<"set_1">("z", 3.0);
        md.call<"set_2">(zoo::Vec{});
        CHECK(md.call<"describe">(zoo::Mode::on, nullptr) == "desc");
        CHECK(&md.call<"label">() == &m.returns.label && md.call<"label">() == "mocked");
        CHECK(md.call<"consume">(std::make_unique<int>(1)) == 11);
        std::vector<int> o3;
        md.call<"fill">(o3, 5);
        CHECK(o3.empty() && md.call<"reset">() == 0 && md.call<"tally">(arr, nullptr) == -4);
        CHECK(m.calls.level == 2 && m.calls.set_0 == 1 && m.calls.set_1 == 3 && m.calls.set_2 == 1);
        CHECK(m.calls.describe == 1 && m.calls.label == 2 && m.calls.consume == 1 && m.calls.fill == 1);
        CHECK(m.calls.reset == 1 && m.calls.tally == 1);

        // logging a mock
        sol::logged<zoo::Device> lg{md};
        lg.as_dyn().call<"reset">();
        CHECK(m.calls.reset == 2 && lg.log().size() == 1 && lg.log()[0] == "reset(0)");

        sol::mock<zoo::Small> sm;
        sm.returns.ping = 9;
        sm.returns.origin = zoo::Vec{7, 7};
        sol::dyn<zoo::Small> sd = sm.as_dyn();
        sd.call<"origin">().y = 1;
        CHECK(sd.call<"ping">() == 9 && sm.returns.origin.x == 7 && sm.returns.origin.y == 1);
        CHECK(sm.calls.ping == 1 && sm.calls.origin == 1);

        sol::mock<zoo::Stack<int>> ms;
        ms.returns.top = 3;
        ms.returns.empty = true;
        auto msd = ms.as_dyn();
        msd.call<"push">(1);
        CHECK(msd.call<"top">() == 3 && msd.call<"empty">() && msd.call<"pop">() == 0 && ms.calls.push == 1);
    }

    if (fails) return 1;
    std::puts("PASS");
}
