#include "solution.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
using namespace std::string_view_literals;

namespace lab {
struct Vec { int x = 0, y = 0; };
struct Tagged { std::string label; };
struct Hollow {};
template <class T> struct Crate { T item; int qty; };
struct Approx {   // has its own ==, which ignores the fraction
    double v;
    constexpr bool operator==(const Approx& o) const { return static_cast<int>(v) == static_cast<int>(o.v); }
};
struct Inner { Vec pos; std::string_view note; };   // no operator== anywhere
struct Outer { struct Nested { int n; }; Nested first; Crate<Approx> second; };

class Gadget : public Tagged, Vec, protected Hollow {
    bool armed : 1 = true;
    unsigned level : 4;
    int : 3;
    Vec origin;
protected:
    double scale = 1.5;
    mutable int hits = 0;
public:
    int& link;
    const char* tag = "t";
    const int serial;
    static int instances;
    static constexpr int limit = 3;
    union { int as_int; float as_float; };
    int : 0;
    constexpr Gadget(int& target, unsigned lvl = 5, int ser = 11)
        : Tagged{"g"}, Vec{1, 2}, level(lvl), origin{3, 4}, link(target), serial(ser), as_int(0) {}
    constexpr void set_armed(bool b) { armed = b; }
    constexpr void set_origin(Vec v) { origin = v; }
    constexpr int get_hits() const { return hits; }
    constexpr double get_scale() const { return scale; }
};
int Gadget::instances = 0;

struct PubKid : Gadget { int k; };
struct PrivKid : private Gadget {
    int k;
    PrivKid(int& target, unsigned lvl, int k_) : Gadget(target, lvl, 1), k(k_) {}
};
struct ProtKid : protected Gadget { int k; };
struct DeepPub : PubKid {};
struct DeepPriv : PrivKid {};

class Vault {
    int a = 1;
    int b : 4 = 2;
    static inline int opened = 0;
protected:
    int c = 3;
    static constexpr int capacity = 8;
public:
    int d = 4;
    friend struct sol::observer;
};
class Locked {
    int a = 1;
protected:
    int c = 3;
public:
    int d = 4, e = 5;
};
class AllPrivate { int only = 1; };
struct PrivBaseOnly : private Vec { int a = 0; };

// virtual inheritance
struct Root { int r = 1; };
struct Left : virtual Root { int l = 2; };
struct Right : virtual protected Root { int rr = 3; };
struct Joint : Left, private virtual Right { int j = 4; };

struct Wrapped : Crate<int> {};
struct Mixed { bool ok; char c; long long big; double d; std::string_view sv; float f; unsigned short us : 9; };
struct RefHolder { Vec& v; const std::string& s; const int& n; };

struct Wire {
    int id = 7;
    double ratio = 2.5;
    std::string name = "wire";
    unsigned flag : 2 = 3;
    int extra = 1;
    int text = 5;
    int fixed = 8;
    int via_ref = 77;
    Vec nested{5, 6};
private:
    int hidden = 42;
};
class Record {
    int hidden = 0;
public:
    long id = 0;
    float ratio = 0;
    std::string name;
    unsigned flag : 3 = 0;
    int only_here = -1;
    Vec text{1, 2};          // Vec = int does not compile: skipped
    const int fixed = 1;     // const: not assignable, skipped
    int& via_ref;            // assigns through the reference
    Vec nested;
    int storage = 0;
    static int extra;        // static: not a field
    Record() : via_ref(storage) {}
    int get_hidden() const { return hidden; }
};
int Record::extra = 0;
}  // namespace lab
using namespace lab;

// ---------------------------------------------------------------- names and counts
static_assert(sol::class_name<Gadget> == "Gadget" && sol::class_name<Vec> == "Vec");
static_assert(sol::class_name<Crate<int>> == "Crate" && sol::class_name<Crate<Crate<Vec>>> == "Crate");
static_assert(sol::class_name<Outer::Nested> == "Nested");

static_assert(sol::field_count<Gadget> == 8 && sol::field_count<Vec> == 2 && sol::field_count<Hollow> == 0);
static_assert(sol::field_count<PubKid> == 1 && sol::field_count<Wrapped> == 0 && sol::field_count<Joint> == 1);
static_assert(sol::field_count<Vault> == 4 && sol::field_count<Crate<Vec>> == 2 && sol::field_count<Mixed> == 7);
static_assert(std::is_same_v<decltype(sol::field_names<Gadget>), const std::array<std::string_view, 8>>);
static_assert(sol::field_names<Gadget> ==
              std::array{"armed"sv, "level"sv, "origin"sv, "scale"sv, "hits"sv, "link"sv, "tag"sv, "serial"sv});
static_assert(sol::field_names<Vec> == std::array{"x"sv, "y"sv} && sol::field_names<Hollow>.empty());
static_assert(sol::field_names<Crate<long>> == std::array{"item"sv, "qty"sv});
static_assert(sol::static_field_count<Gadget> == 2 && sol::static_field_count<Vec> == 0 && sol::static_field_count<Record> == 1);
static_assert(sol::static_field_count<Vault> == 2 && sol::static_field_count<PubKid> == 0);   // private/protected ones count, inherited ones do not
static_assert(sol::unnamed_bit_field_count<Gadget> == 2 && sol::unnamed_bit_field_count<Vault> == 0);
static_assert(sol::unnamed_bit_field_count<Hollow> == 0 && sol::unnamed_bit_field_count<Mixed> == 0);
static_assert(sol::base_count<Gadget> == 3 && sol::base_count<Vec> == 0 && sol::base_count<Joint> == 2);
static_assert(sol::base_count<DeepPub> == 1 && sol::base_count<Left> == 1);

static_assert(sol::has_field<Gadget, "armed"> && sol::has_field<Gadget, "serial"> && sol::has_field<Gadget, "hits">);
static_assert(!sol::has_field<Gadget, "x"> && !sol::has_field<Gadget, "label">);          // inherited
static_assert(!sol::has_field<Gadget, "instances"> && !sol::has_field<Gadget, "limit">);  // static
static_assert(!sol::has_field<Gadget, "as_int"> && !sol::has_field<Gadget, "arme"> && !sol::has_field<Gadget, "armed_">);
static_assert(!sol::has_field<Hollow, "x"> && sol::has_field<Crate<int>, "qty">);

// ---------------------------------------------------------------- field descriptions
constexpr bool same(const sol::field_info& f, std::string_view n, char a, bool bf, bool mut, bool ref, bool def) {
    return f.name == n && f.access == a && f.bitfield == bf && f.mut == mut && f.ref == ref && f.has_init == def;
}
static_assert(std::is_same_v<decltype(sol::fields<Gadget>), const std::array<sol::field_info, 8>>);
static_assert(same(sol::fields<Gadget>[0], "armed", '-', true, false, false, true));
static_assert(same(sol::fields<Gadget>[1], "level", '-', true, false, false, false));
static_assert(same(sol::fields<Gadget>[2], "origin", '-', false, false, false, false));
static_assert(same(sol::fields<Gadget>[3], "scale", '#', false, false, false, true));
static_assert(same(sol::fields<Gadget>[4], "hits", '#', false, true, false, true));
static_assert(same(sol::fields<Gadget>[5], "link", '+', false, false, true, false));
static_assert(same(sol::fields<Gadget>[6], "tag", '+', false, false, false, true));
static_assert(same(sol::fields<Gadget>[7], "serial", '+', false, false, false, false));
static_assert(same(sol::fields<Vec>[1], "y", '+', false, false, false, true));
static_assert(same(sol::fields<Vault>[1], "b", '-', true, false, false, true));
static_assert(same(sol::fields<RefHolder>[1], "s", '+', false, false, true, false));
static_assert(same(sol::fields<Mixed>[6], "us", '+', true, false, false, false));
static_assert(same(sol::fields<Crate<Vec>>[0], "item", '+', false, false, false, false));
static_assert(same(sol::fields<Record>[0], "hidden", '-', false, false, false, true));
static_assert(sol::fields<Hollow>.empty());

// ---------------------------------------------------------------- base descriptions
constexpr bool same(const sol::base_info& b, std::string_view n, char a, bool v) {
    return b.name == n && b.access == a && b.virt == v;
}
static_assert(std::is_same_v<decltype(sol::bases<Gadget>), const std::array<sol::base_info, 3>>);
static_assert(same(sol::bases<Gadget>[0], "Tagged", '+', false));
static_assert(same(sol::bases<Gadget>[1], "Vec", '-', false));
static_assert(same(sol::bases<Gadget>[2], "Hollow", '#', false));
static_assert(same(sol::bases<Left>[0], "Root", '+', true));
static_assert(same(sol::bases<Right>[0], "Root", '#', true));
static_assert(same(sol::bases<Joint>[0], "Left", '+', false) && same(sol::bases<Joint>[1], "Right", '-', true));
static_assert(same(sol::bases<Wrapped>[0], "Crate", '+', false));
static_assert(same(sol::bases<PrivKid>[0], "Gadget", '-', false) && same(sol::bases<ProtKid>[0], "Gadget", '#', false));
static_assert(sol::bases<Vec>.empty());

// ---------------------------------------------------------------- what unrelated code can see
static_assert(sol::visible_field_count<Gadget> == 3 && sol::visible_base_count<Gadget> == 1 && sol::has_hidden_parts<Gadget>);
static_assert(sol::visible_field_count<Vec> == 2 && sol::visible_base_count<Vec> == 0 && !sol::has_hidden_parts<Vec>);
static_assert(sol::visible_field_count<Vault> == 1 && sol::has_hidden_parts<Vault>);
static_assert(sol::visible_field_count<Locked> == 2 && sol::has_hidden_parts<Locked>);
static_assert(sol::visible_field_count<AllPrivate> == 0 && sol::has_hidden_parts<AllPrivate>);
static_assert(sol::visible_field_count<PrivBaseOnly> == 1 && sol::visible_base_count<PrivBaseOnly> == 0);
static_assert(sol::has_hidden_parts<PrivBaseOnly> && sol::has_hidden_parts<ProtKid>);
static_assert(!sol::has_hidden_parts<PubKid> && sol::visible_base_count<PubKid> == 1);   // only direct parts count
static_assert(!sol::has_hidden_parts<Hollow> && !sol::has_hidden_parts<Wrapped> && !sol::has_hidden_parts<Left>);
static_assert(sol::visible_base_count<Joint> == 1 && sol::has_hidden_parts<Joint> && sol::has_hidden_parts<Right>);
static_assert(sol::visible_field_count<Record> == 10 && sol::field_count<Record> == 11);

static_assert(sol::field_visible<Gadget, "tag"> && sol::field_visible<Gadget, "link"> && sol::field_visible<Gadget, "serial">);
static_assert(!sol::field_visible<Gadget, "scale"> && !sol::field_visible<Gadget, "armed"> && !sol::field_visible<Gadget, "hits">);
static_assert(sol::field_visible<Gadget, "tag", Gadget> && sol::field_visible<Gadget, "tag", PubKid>);
static_assert(!sol::field_visible<Gadget, "tag", PrivKid> && !sol::field_visible<Gadget, "tag", ProtKid>);
static_assert(sol::field_visible<Gadget, "tag", DeepPub> && !sol::field_visible<Gadget, "tag", DeepPriv>);
static_assert(!sol::field_visible<Gadget, "scale", PubKid> && !sol::field_visible<Gadget, "origin", DeepPub>);
static_assert(sol::field_visible<Vec, "x"> && sol::field_visible<Vec, "x", Vec> && !sol::field_visible<Vec, "x", PrivBaseOnly>);
static_assert(!sol::field_visible<Vec, "y", Gadget> && !sol::field_visible<Vec, "y", PubKid>);
static_assert(sol::field_visible<PubKid, "k", DeepPub> && sol::field_visible<PrivKid, "k", DeepPriv>);
static_assert(sol::field_visible<Vault, "d"> && !sol::field_visible<Vault, "a"> && !sol::field_visible<Vault, "c">);

static_assert(sol::observer_field_count<Vault> == 4);    // friend: everything
static_assert(sol::observer_field_count<Locked> == 2);   // no friend: public only
static_assert(sol::observer_field_count<Gadget> == 3 && sol::observer_field_count<AllPrivate> == 0);
static_assert(sol::observer_field_count<Vec> == 2 && sol::observer_field_count<Hollow> == 0);

// ---------------------------------------------------------------- constexpr use on objects
constexpr int sum_ints(const Vec& v) {
    int s = 0;
    sol::for_each_field(v, [&](std::string_view name, const int& x) { s += x * static_cast<int>(name.size()); });
    return s;
}
static_assert(sum_ints(Vec{3, 4}) == 7);
constexpr Vec bumped() {
    Vec v{1, 2};
    sol::for_each_field(v, [](std::string_view, int& x) { x *= 10; });
    sol::get_field<"y">(v) += 5;
    return v;
}
static_assert(bumped().x == 10 && bumped().y == 25);
static_assert(sol::equal(Vec{1, 2}, Vec{1, 2}) && !sol::equal(Vec{1, 2}, Vec{1, 3}) && !sol::equal(Vec{0, 2}, Vec{1, 2}));
static_assert(sol::equal(Hollow{}, Hollow{}));
static_assert(sol::equal(Inner{{1, 2}, "n"}, Inner{{1, 2}, "n"}));
static_assert(!sol::equal(Inner{{1, 2}, "n"}, Inner{{1, 9}, "n"}) && !sol::equal(Inner{{1, 2}, "n"}, Inner{{1, 2}, "m"}));
static_assert(sol::equal(Crate<Approx>{{1.2}, 1}, Crate<Approx>{{1.9}, 1}));    // Approx::operator== decides
static_assert(!sol::equal(Crate<Approx>{{1.2}, 1}, Crate<Approx>{{2.0}, 1}) && !sol::equal(Crate<Approx>{{1.2}, 1}, Crate<Approx>{{1.2}, 2}));
static_assert(sol::equal(Outer{{1}, {{2.5}, 3}}, Outer{{1}, {{2.25}, 3}}) && !sol::equal(Outer{{1}, {{2.5}, 3}}, Outer{{7}, {{2.5}, 3}}));
static_assert(sol::equal(Wrapped{{1, 2}}, Wrapped{{1, 2}}) && !sol::equal(Wrapped{{1, 2}}, Wrapped{{5, 2}}));   // difference in a base
static_assert(sol::equal(PrivBaseOnly{}, PrivBaseOnly{}));
constexpr bool gadget_checks() {
    int t1 = 9, t2 = 9;
    Gadget a(t1), b(t2);
    const Gadget& ca = a;
    bool ok = sol::equal(a, b);
    ok = ok && sol::get_field<"armed">(ca) && sol::get_field<"level">(ca) == 5u && sol::get_field<"scale">(ca) == 1.5;
    b.as_int = 123;                                // anonymous union: ignored
    ok = ok && sol::equal(a, b);
    t2 = 10;                                       // reference member: compares the referenced ints
    ok = ok && !sol::equal(a, b);
    t2 = 9;
    b.set_armed(false);                            // private bit-field
    ok = ok && !sol::equal(a, b);
    b.set_armed(true);
    sol::get_field<"hits">(ca) = 6;                // mutable member through a const object
    ok = ok && a.get_hits() == 6 && !sol::equal(a, b);
    sol::get_field<"hits">(b) = 6;
    ok = ok && sol::equal(a, b);
    sol::base_at<1>(b).y = 77;                     // private base Vec
    ok = ok && !sol::equal(a, b);
    sol::base_at<1>(b).y = 2;
    sol::get_field<"origin">(b).x = -1;            // private class member
    ok = ok && !sol::equal(a, b);
    b.set_origin({3, 4});
    sol::get_field<"link">(ca) = 21;               // reference member: writes t1
    ok = ok && t1 == 21 && !sol::equal(a, b);
    sol::get_field<"label">(sol::base_at<0>(b)) = "other";
    t2 = 21;
    ok = ok && !sol::equal(a, b);
    return ok;
}
static_assert(gadget_checks());
constexpr std::size_t copy_vec() {
    Vec a{5, 6}, b;
    Crate<Vec> c{{0, 0}, 0};
    std::size_t n = sol::copy_fields(a, b) * 10 + sol::copy_fields(a, c) + sol::copy_fields(Hollow{}, b);
    return (b.x == 5 && b.y == 6) ? n : 99;
}
static_assert(copy_vec() == 20);

// ---------------------------------------------------------------- types of the accessors
void type_checks(Gadget& g, const Gadget& cg, Joint& j, const Joint& cj, Mixed& m) {
    static_assert(std::is_same_v<decltype(sol::get_field<"armed">(g)), bool>);
    static_assert(std::is_same_v<decltype(sol::get_field<"level">(cg)), unsigned>);
    static_assert(std::is_same_v<decltype(sol::get_field<"us">(m)), unsigned short>);
    static_assert(std::is_same_v<decltype(sol::get_field<"origin">(g)), Vec&>);
    static_assert(std::is_same_v<decltype(sol::get_field<"origin">(cg)), const Vec&>);
    static_assert(std::is_same_v<decltype(sol::get_field<"scale">(g)), double&>);
    static_assert(std::is_same_v<decltype(sol::get_field<"scale">(cg)), const double&>);
    static_assert(std::is_same_v<decltype(sol::get_field<"hits">(cg)), int&>);          // mutable
    static_assert(std::is_same_v<decltype(sol::get_field<"link">(cg)), int&>);          // reference member
    static_assert(std::is_same_v<decltype(sol::get_field<"tag">(g)), const char*&>);
    static_assert(std::is_same_v<decltype(sol::get_field<"serial">(g)), const int&>);
    static_assert(std::is_same_v<decltype(sol::base_at<0>(g)), Tagged&>);
    static_assert(std::is_same_v<decltype(sol::base_at<1>(g)), Vec&>);
    static_assert(std::is_same_v<decltype(sol::base_at<1>(cg)), const Vec&>);
    static_assert(std::is_same_v<decltype(sol::base_at<2>(cg)), const Hollow&>);
    static_assert(std::is_same_v<decltype(sol::base_at<1>(j)), Right&>);
    static_assert(std::is_same_v<decltype(sol::base_at<0>(cj)), const Left&>);
}

struct Seen {
    std::string name;
    bool is_lvalue, is_const;
    bool operator==(const Seen&) const = default;
};
struct Recorder {
    std::vector<Seen> seen;
    template <class V> void operator()(std::string_view name, V&& v) {
        seen.push_back({std::string(name), std::is_lvalue_reference_v<V&&>, std::is_const_v<std::remove_reference_t<V>>});
        (void)v;
    }
};

int main() {
    int target = 9;
    Gadget g(target);
    const Gadget& cg = g;

    // --- for_each_field: value categories
    Recorder rec;
    sol::for_each_field(cg, rec);
    assert((rec.seen == std::vector<Seen>{{"armed", false, false},  {"level", false, false}, {"origin", true, true},
                                          {"scale", true, true},    {"hits", true, false},   {"link", true, false},
                                          {"tag", true, true},      {"serial", true, true}}));
    Recorder rec2;
    sol::for_each_field(g, rec2);
    assert((rec2.seen == std::vector<Seen>{{"armed", false, false},  {"level", false, false}, {"origin", true, false},
                                           {"scale", true, false},   {"hits", true, false},   {"link", true, false},
                                           {"tag", true, false},     {"serial", true, true}}));
    int calls = 0;
    Hollow hollow;
    sol::for_each_field(hollow, [&](auto&&...) { ++calls; });
    Wrapped w{{1, 2}};
    sol::for_each_field(w, [&](auto&&...) { ++calls; });
    assert(calls == 0);
    struct Bump {
        void operator()(std::string_view, int& i) const { i += 100; }
        void operator()(std::string_view, double& d) const { d *= 2; }
        void operator()(std::string_view, Vec& v) const { v.x = -v.x; }
        void operator()(std::string_view, unsigned) const {}      // bit-fields arrive by value
        void operator()(std::string_view, bool) const {}
        void operator()(std::string_view, const char*& p) const { p = "bumped"; }
        void operator()(std::string_view, const int&) const {}
    };
    sol::for_each_field(g, Bump{});
    assert(target == 109 && g.get_hits() == 100 && g.get_scale() == 3.0 && std::string_view(g.tag) == "bumped");
    assert(sol::get_field<"origin">(cg).x == -3 && sol::get_field<"level">(g) == 5u && g.serial == 11);

    // --- base_at
    assert(&sol::base_at<0>(g) == static_cast<Tagged*>(&g));
    assert(sol::base_at<1>(cg).x == 1 && sol::base_at<1>(cg).y == 2);
    sol::base_at<1>(g).x = 50;
    sol::base_at<0>(g).label = "renamed";

    // --- to_string
    assert(sol::to_string(g) ==
           "Gadget{Tagged{label=\"renamed\"}, Vec{x=50, y=2}, Hollow{}, armed=true, level=5, origin=Vec{x=-3, y=4}, "
           "scale=3, hits=100, link=109, tag=\"bumped\", serial=11}");
    assert(sol::to_string(Vec{1, -2}) == "Vec{x=1, y=-2}");
    assert(sol::to_string(Hollow{}) == "Hollow{}");
    assert(sol::to_string(Crate<Vec>{{1, 2}, 3}) == "Crate{item=Vec{x=1, y=2}, qty=3}");
    assert(sol::to_string(Crate<std::string>{"hi there", 1}) == "Crate{item=\"hi there\", qty=1}");
    assert(sol::to_string(Crate<Crate<bool>>{{false, 0}, 7}) == "Crate{item=Crate{item=false, qty=0}, qty=7}");
    assert(sol::to_string(w) == "Wrapped{Crate{item=1, qty=2}}");
    assert(sol::to_string(Mixed{false, 'x', -9000000000LL, 0.25, "v", 2.5f, 300}) ==
           "Mixed{ok=false, c=x, big=-9000000000, d=0.25, sv=\"v\", f=2.5, us=300}");
    assert(sol::to_string(Outer{{4}, {{1.5}, 2}}) == "Outer{first=Nested{n=4}, second=Crate{item=Approx{v=1.5}, qty=2}}");
    Vec rv{8, 9};
    std::string rs = "q";
    RefHolder rh{rv, rs, target};
    assert(sol::to_string(rh) == "RefHolder{v=Vec{x=8, y=9}, s=\"q\", n=109}");
    Joint j;
    j.r = 6;
    assert(sol::to_string(j) == "Joint{Left{Root{r=6}, l=2}, Right{Root{r=6}, rr=3}, j=4}");
    Vault vault;
    assert(sol::to_string(vault) == "Vault{a=1, b=2, c=3, d=4}");
    PrivKid pk(target, 3, 5);
    assert(sol::to_string(pk) ==
           "PrivKid{Gadget{Tagged{label=\"g\"}, Vec{x=1, y=2}, Hollow{}, armed=true, level=3, origin=Vec{x=3, y=4}, "
           "scale=1.5, hits=0, link=109, tag=\"t\", serial=1}, k=5}");

    // --- virtual bases
    assert(&sol::base_at<0>(j) == static_cast<Left*>(&j));
    assert(&sol::base_at<0>(sol::base_at<0>(j)) == static_cast<Root*>(&j));
    assert(sol::base_at<1>(j).rr == 3);
    Joint j2;
    assert(!sol::equal(j, j2));
    j2.r = 6;
    assert(sol::equal(j, j2));
    sol::base_at<1>(j2).rr = 0;
    assert(!sol::equal(j, j2));

    // --- equal at run time
    RefHolder rh2{rv, rs, target};
    assert(sol::equal(rh, rh2));
    Vec other{8, 9};
    std::string other_s = "q";
    int other_n = 109;
    RefHolder rh3{other, other_s, other_n};
    assert(sol::equal(rh, rh3));          // different objects, equal values
    other_s = "p";
    assert(!sol::equal(rh, rh3));
    Vault v1, v2;
    assert(sol::equal(v1, v2));
    sol::get_field<"c">(v2) = 30;
    assert(!sol::equal(v1, v2) && sol::get_field<"b">(v1) == 2);
    PrivKid pk2(target, 3, 5);
    assert(sol::equal(pk, pk2));
    PrivKid pk3(target, 4, 5);
    assert(!sol::equal(pk, pk3));         // difference in a private bit-field of a private base

    // --- copy_fields
    Wire wire;
    Record record;
    std::size_t n = sol::copy_fields(wire, record);
    assert(n == 7);
    assert(record.get_hidden() == 42 && record.id == 7 && record.ratio == 2.5f && record.name == "wire");
    assert(record.flag == 3 && record.only_here == -1 && record.text.x == 1 && record.text.y == 2 && record.fixed == 1);
    assert(record.storage == 77 && &record.via_ref == &record.storage && record.nested.x == 5 && record.nested.y == 6);
    assert(Record::extra == 0);
    Record back;
    Wire wire2;
    wire2.id = 0;
    back.id = 123456;
    back.flag = 6;
    // into Wire: hidden, id, ratio, name, flag (truncated to 2 bits), fixed, via_ref, nested; not text (int = Vec), not extra (static in Record)
    assert(sol::copy_fields(back, wire2) == 8);
    assert(wire2.id == 123456 && wire2.flag == 2 && wire2.fixed == 1 && wire2.text == 5 && wire2.extra == 1 && wire2.via_ref == 0);
    assert(sol::copy_fields(Hollow{}, record) == 0 && sol::copy_fields(wire, g) == 0);
    Vault vault2;
    Locked locked;
    sol::get_field<"a">(vault2) = 10;
    assert(sol::copy_fields(vault2, locked) == 3 && sol::to_string(locked) == "Locked{a=10, c=3, d=4, e=5}");

    std::puts("PASS");
}
