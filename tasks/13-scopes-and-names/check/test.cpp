#include "solution.hpp"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
using namespace std::meta;
using namespace std::string_view_literals;

extern "C" void zoo_c_feed(int);
extern "C" int zoo_c_count;
int root_level;

namespace zoo {
inline namespace v3 {
int legs;
struct Keeper { int badge; };
}
namespace {
int secret_door;
struct Shadow { static void sneak(); int depth; };
void whisper();
}
namespace aviary {
void feed(int);
void feed(double);
void clean();
void clean();  // redeclaration of the same function
struct Perch { int height; };
int birds;
}
namespace av = aviary;
namespace av2 = av;
using Tag = unsigned long;
using Tag2 = Tag;
typedef aviary::Perch Roost;

constexpr int cage_line = __LINE__ + 1;
struct Cage {
    int id;
    static int count;
    unsigned flags : 3;
    int : 5;
    enum Mode { open_mode, closed_mode };
    enum class Lock { none, bolt };
    using handle = int*;
    Cage();
    Cage(int);
    template <class T> Cage(T*);
    ~Cage();
    Cage operator+(const Cage&) const;
    int operator()(int, int) const;
    int operator[](int) const;
    bool operator==(const Cage&) const;
    template <class T> Cage& operator<<(const T&);
    operator bool() const;
    template <class T> T as() const;
    static void rattle();
    struct { int q; } inner_box;
    struct Door { int hinges; enum Side { left, right }; };
};
union Either { int i; float f; };
enum Colour { crimson, teal };
enum class Mood { calm = 2, wild = 5 };
enum { loose_a, loose_b };
template <class T> struct Pen { T value; void shut(); struct Latch { int z; }; Pen(); };
template <> struct Pen<char> { int special; };
template <class T> using PenOf = Pen<T>;
template <class T> constexpr int weight = sizeof(T);
template <class T> concept Tiny = sizeof(T) == 1;
template <class T> T twice(T);
template <class T> static T hidden_twice(T);
int counter;
int grüße;
static int s_internal;
static void s_fn();
const int k_const = 1;
constexpr int k_cx = 1;
inline constexpr int k_icx = 1;
extern const int k_ext;
thread_local int tl_counter;
int& ref_counter = counter;
constexpr int fn_line = __LINE__ + 1;
void roam();
int operator+(Colour, Colour);
long operator""_kg(unsigned long long);
inline auto lam = [] { return 1; };
auto [sb_first, sb_second] = std::pair<int, long>{1, 2};
struct Animal { int age; };
struct Lion : Animal { int mane; };
consteval info local_member() { struct Den { int cubs; void growl(); }; return ^^Den::cubs; }
consteval info local_function() { struct Den { int cubs; void growl(); }; return ^^Den::growl; }
consteval info local_auto() { int steps = 0; return ^^steps; }
consteval info local_static() { static constexpr int marks = 0; return ^^marks; }
}  // namespace zoo
namespace zoo { int late_one; namespace aviary { int late_birds; void feed(char); } }
namespace zoo { void late_fn(); struct LateType; }

// a namespace with a bit of everything, reopened three times
namespace mix {
void b_fn();
int z_var;
struct S1 {};
union U1 { int a; };
enum E1 { e1_a };
namespace n2 {}
}
namespace mix {
void a_fn();
void a_fn(int);
void b_fn();
template <class T> void ft(T);
template <class T> struct CT {};
template <class T> constexpr int vt = 0;
template <class T> using AT = T;
template <class T> concept CC = true;
namespace { int in_anon; }
namespace n1 {}
inline namespace n0 { int in_inline; }
namespace na = n1;
using A2 = S1;
using A1 = int;
int a_var;
bool operator!(S1);
S1 operator-(S1, S1);
}
namespace mix {
void c_fn();
static int m_var;
struct S0;
}
namespace mx = mix;
namespace empty_ns {}

constexpr auto unch = access_context::unchecked();
consteval info nth_member(info cls, std::size_t i) { return members_of(cls, unch)[i]; }
consteval info find_fn(info cls, bool (*pred)(info), std::size_t skip = 0) {
    for (info m : members_of(cls, unch))
        if (pred(m) && skip-- == 0) return m;
    return info{};
}
consteval info unnamed_bit_field(info cls) {
    for (info m : members_of(cls, unch))
        if (is_bit_field(m) && !has_identifier(m)) return m;
    return info{};
}
consteval info cage_ctor(std::size_t n) { return find_fn(^^zoo::Cage, is_constructor, n); }
consteval info cage_dtor() { return find_fn(^^zoo::Cage, is_destructor); }
consteval info cage_conv() { return find_fn(^^zoo::Cage, is_conversion_function); }
consteval info cage_ctor_template() { return find_fn(^^zoo::Cage, is_constructor_template); }
consteval info anon_ns() { return parent_of(^^zoo::secret_door); }
consteval info closure() { return type_of(^^zoo::lam); }
consteval info closure_call() { return find_fn(closure(), is_operator_function); }
consteval info lion_base() { return bases_of(^^zoo::Lion, unch)[0]; }
struct Blob { int a; constexpr bool operator==(const Blob&) const = default; };
consteval bool eq(const std::vector<std::string_view>& v, std::initializer_list<std::string_view> il) {
    return std::ranges::equal(v, il);
}

// ---------------------------------------------------------------- name_of / u8name_of
static_assert(sol::name_of(^^zoo::Cage) == "Cage");
static_assert(sol::name_of(^^zoo::Cage::flags) == "flags");
static_assert(sol::name_of(^^zoo::av) == "av");
static_assert(sol::name_of(^^zoo::Tag2) == "Tag2");
static_assert(sol::name_of(^^zoo::Pen) == "Pen");
static_assert(sol::name_of(^^zoo::Tiny) == "Tiny");
static_assert(sol::name_of(^^zoo::Mood::wild) == "wild");
static_assert(sol::name_of(^^zoo::operator""_kg) == "_kg");
static_assert(sol::name_of(^^zoo::grüße) == "grüße");
static_assert(sol::name_of(^^zoo::Pen<int>) == "");
static_assert(sol::name_of(^^zoo::twice<int>) == "");
static_assert(sol::name_of(^^zoo::weight<int>) == "");
static_assert(sol::name_of(^^zoo::Cage::operator+) == "");
static_assert(sol::name_of(cage_ctor(0)) == "");
static_assert(sol::name_of(cage_dtor()) == "");
static_assert(sol::name_of(cage_conv()) == "");
static_assert(sol::name_of(unnamed_bit_field(^^zoo::Cage)) == "");
static_assert(sol::name_of(closure()) == "");
static_assert(sol::name_of(anon_ns()) == "");
static_assert(sol::name_of(^^::) == "");
static_assert(sol::name_of(^^int) == "");
static_assert(sol::name_of(^^const zoo::Cage*) == "");
static_assert(sol::name_of(info{}) == "");
static_assert(sol::name_of(reflect_constant(3)) == "");
static_assert(sol::name_of(data_member_spec(^^int, {.name = "spec_x"})) == "spec_x");
static_assert(sol::u8name_of(^^zoo::grüße) == u8"grüße");
static_assert(sol::u8name_of(^^zoo::Cage::Door) == u8"Door");
static_assert(sol::u8name_of(^^zoo::Pen<int>) == u8"");
static_assert(sol::u8name_of(cage_dtor()).empty());
static_assert(std::is_same_v<decltype(sol::u8name_of(^^int)), std::u8string_view>);

// ---------------------------------------------------------------- label_of
static_assert(sol::label_of(^^zoo::Cage::id) == "id");
static_assert(sol::label_of(^^zoo::Pen<int>) == "Pen");
static_assert(sol::label_of(^^zoo::Pen<char>) == "Pen");
static_assert(sol::label_of(^^zoo::PenOf<long>) == "PenOf");
static_assert(sol::label_of(^^zoo::twice<int>) == "twice");
static_assert(sol::label_of(^^zoo::weight<int>) == "weight");
static_assert(sol::label_of(^^zoo::Cage::as<int>) == "as");
static_assert(sol::label_of(^^::) == "::");
static_assert(sol::label_of(anon_ns()) == "(anonymous)");
static_assert(sol::label_of(cage_ctor(0)) == "(constructor)");
static_assert(sol::label_of(cage_ctor(1)) == "(constructor)");
static_assert(sol::label_of(cage_ctor_template()) == "(constructor)");
static_assert(sol::label_of(cage_dtor()) == "(destructor)");
static_assert(sol::label_of(cage_conv()) == "(conversion)");
static_assert(sol::label_of(^^zoo::Cage::operator+) == "operator+");
static_assert(sol::label_of(^^zoo::Cage::operator()) == "operator()");
static_assert(sol::label_of(^^zoo::Cage::operator[]) == "operator[]");
static_assert(sol::label_of(^^zoo::Cage::operator==) == "operator==");
static_assert(sol::label_of(^^zoo::Cage::operator<<) == "operator<<");
static_assert(sol::label_of(^^zoo::Cage::operator<< <int>) == "operator<<");
static_assert(sol::label_of(^^zoo::operator+) == "operator+");
static_assert(sol::label_of(^^zoo::operator""_kg) == "_kg");
static_assert(sol::label_of(unnamed_bit_field(^^zoo::Cage)) == "(unnamed)");
static_assert(sol::label_of(closure()) == "(unnamed)");
static_assert(sol::label_of(type_of(^^zoo::Cage::inner_box)) == "(unnamed)");
static_assert(sol::label_of(parent_of(^^zoo::loose_a)) == "(unnamed)");
static_assert(sol::label_of(closure_call()) == "operator()");

// ---------------------------------------------------------------- qualified_name
static_assert(sol::qualified_name(^^::) == "::");
static_assert(sol::qualified_name(^^zoo) == "zoo");
static_assert(sol::qualified_name(^^root_level) == "root_level");
static_assert(sol::qualified_name(^^zoo::counter) == "zoo::counter");
static_assert(sol::qualified_name(^^zoo::legs) == "zoo::v3::legs");
static_assert(sol::qualified_name(^^zoo::Keeper::badge) == "zoo::v3::Keeper::badge");
static_assert(sol::qualified_name(^^zoo::secret_door) == "zoo::(anonymous)::secret_door");
static_assert(sol::qualified_name(^^zoo::Shadow::sneak) == "zoo::(anonymous)::Shadow::sneak");
static_assert(sol::qualified_name(anon_ns()) == "zoo::(anonymous)");
static_assert(sol::qualified_name(^^zoo::av) == "zoo::av");
static_assert(sol::qualified_name(^^zoo::av2) == "zoo::av2");
static_assert(sol::qualified_name(^^zoo::av2::Perch::height) == "zoo::aviary::Perch::height");
static_assert(sol::qualified_name(^^zoo::Tag2) == "zoo::Tag2");
static_assert(sol::qualified_name(^^zoo::Roost) == "zoo::Roost");
static_assert(sol::qualified_name(^^zoo::Cage::handle) == "zoo::Cage::handle");
static_assert(sol::qualified_name(^^zoo::Cage::Door::hinges) == "zoo::Cage::Door::hinges");
static_assert(sol::qualified_name(^^zoo::Cage::open_mode) == "zoo::Cage::open_mode");
static_assert(sol::qualified_name(^^zoo::Cage::Mode) == "zoo::Cage::Mode");
static_assert(sol::qualified_name(^^zoo::Cage::Lock::bolt) == "zoo::Cage::Lock::bolt");
static_assert(sol::qualified_name(^^zoo::Cage::Door::right) == "zoo::Cage::Door::right");
static_assert(sol::qualified_name(^^zoo::crimson) == "zoo::crimson");
static_assert(sol::qualified_name(^^zoo::Colour) == "zoo::Colour");
static_assert(sol::qualified_name(^^zoo::Mood::calm) == "zoo::Mood::calm");
static_assert(sol::qualified_name(^^zoo::loose_b) == "zoo::loose_b");
static_assert(sol::qualified_name(parent_of(^^zoo::loose_b)) == "zoo::(unnamed)");
static_assert(sol::qualified_name(^^zoo::Pen) == "zoo::Pen");
static_assert(sol::qualified_name(^^zoo::Pen<int>) == "zoo::Pen");
static_assert(sol::qualified_name(^^zoo::Pen<int>::value) == "zoo::Pen::value");
static_assert(sol::qualified_name(^^zoo::Pen<long>::Latch::z) == "zoo::Pen::Latch::z");
static_assert(sol::qualified_name(^^zoo::Pen<char>::special) == "zoo::Pen::special");
static_assert(sol::qualified_name(^^zoo::Pen<int>::shut) == "zoo::Pen::shut");
static_assert(sol::qualified_name(^^zoo::PenOf<int>) == "zoo::PenOf");
static_assert(sol::qualified_name(^^zoo::twice<short>) == "zoo::twice");
static_assert(sol::qualified_name(^^zoo::weight<short>) == "zoo::weight");
static_assert(sol::qualified_name(^^zoo::Cage::as<long>) == "zoo::Cage::as");
static_assert(sol::qualified_name(^^zoo::Cage::operator[]) == "zoo::Cage::operator[]");
static_assert(sol::qualified_name(cage_ctor(1)) == "zoo::Cage::(constructor)");
static_assert(sol::qualified_name(cage_dtor()) == "zoo::Cage::(destructor)");
static_assert(sol::qualified_name(cage_conv()) == "zoo::Cage::(conversion)");
static_assert(sol::qualified_name(find_fn(^^zoo::Pen<int>, is_constructor)) == "zoo::Pen::(constructor)");
static_assert(sol::qualified_name(unnamed_bit_field(^^zoo::Cage)) == "zoo::Cage::(unnamed)");
static_assert(sol::qualified_name(^^zoo::Cage::inner_box) == "zoo::Cage::inner_box");
static_assert(sol::qualified_name(type_of(^^zoo::Cage::inner_box)) == "zoo::Cage::(unnamed)");
static_assert(sol::qualified_name(closure()) == "zoo::(unnamed)");
static_assert(sol::qualified_name(closure_call()) == "zoo::(unnamed)::operator()");
static_assert(sol::qualified_name(zoo::local_member()) == "zoo::local_member::Den::cubs");
static_assert(sol::qualified_name(zoo::local_function()) == "zoo::local_function::Den::growl");
static_assert(sol::qualified_name(zoo::local_auto()) == "zoo::local_auto::steps");
static_assert(sol::qualified_name(^^zoo_c_feed) == "zoo_c_feed");
static_assert(sol::qualified_name(^^zoo_c_count) == "zoo_c_count");
static_assert(sol::qualified_name(^^zoo::grüße) == "zoo::grüße");
static_assert(sol::qualified_name(^^zoo::aviary::late_birds) == "zoo::aviary::late_birds");
static_assert(sol::qualified_name(^^std::meta::exception::what) == "std::meta::exception::what");

// ---------------------------------------------------------------- kind_of
static_assert(sol::kind_of(info{}) == "null");
static_assert(sol::kind_of(^^::) == "namespace");
static_assert(sol::kind_of(^^zoo::v3) == "namespace");
static_assert(sol::kind_of(anon_ns()) == "namespace");
static_assert(sol::kind_of(^^zoo::av) == "namespace-alias");
static_assert(sol::kind_of(^^zoo::av2) == "namespace-alias");
static_assert(sol::kind_of(^^zoo::Tag) == "type-alias");
static_assert(sol::kind_of(^^zoo::Roost) == "type-alias");
static_assert(sol::kind_of(^^zoo::Cage::handle) == "type-alias");
static_assert(sol::kind_of(^^zoo::PenOf<int>) == "type-alias");
static_assert(sol::kind_of(^^zoo::Cage) == "class");
static_assert(sol::kind_of(^^const zoo::Cage) == "class");
static_assert(sol::kind_of(^^zoo::Pen<int>) == "class");
static_assert(sol::kind_of(closure()) == "class");
static_assert(sol::kind_of(dealias(^^zoo::Roost)) == "class");
static_assert(sol::kind_of(^^zoo::Either) == "union");
static_assert(sol::kind_of(^^zoo::Colour) == "enum");
static_assert(sol::kind_of(^^zoo::Mood) == "enum");
static_assert(sol::kind_of(^^zoo::Cage::Mode) == "enum");
static_assert(sol::kind_of(^^int) == "type");
static_assert(sol::kind_of(^^zoo::Cage*) == "type");
static_assert(sol::kind_of(^^zoo::Cage&) == "type");
static_assert(sol::kind_of(^^int(double)) == "type");
static_assert(sol::kind_of(dealias(^^zoo::Tag2)) == "type");
static_assert(sol::kind_of(^^zoo::Pen) == "class-template");
static_assert(sol::kind_of(^^zoo::twice) == "function-template");
static_assert(sol::kind_of(^^zoo::Cage::as) == "function-template");
static_assert(sol::kind_of(^^zoo::Cage::operator<<) == "function-template");
static_assert(sol::kind_of(^^zoo::weight) == "variable-template");
static_assert(sol::kind_of(^^zoo::PenOf) == "alias-template");
static_assert(sol::kind_of(^^zoo::Tiny) == "concept");
static_assert(sol::kind_of(^^zoo::crimson) == "enumerator");
static_assert(sol::kind_of(^^zoo::Mood::wild) == "enumerator");
static_assert(sol::kind_of(^^zoo::sb_first) == "structured-binding");
static_assert(sol::kind_of(^^zoo::Cage::id) == "data-member");
static_assert(sol::kind_of(^^zoo::Cage::flags) == "data-member");
static_assert(sol::kind_of(^^zoo::Pen<int>::value) == "data-member");
static_assert(sol::kind_of(unnamed_bit_field(^^zoo::Cage)) == "unnamed-bit-field");
static_assert(sol::kind_of(^^zoo::counter) == "variable");
static_assert(sol::kind_of(^^zoo::Cage::count) == "variable");
static_assert(sol::kind_of(^^zoo::weight<int>) == "variable");
static_assert(sol::kind_of(^^zoo::ref_counter) == "variable");
static_assert(sol::kind_of(^^zoo::lam) == "variable");
static_assert(sol::kind_of(zoo::local_auto()) == "variable");
static_assert(sol::kind_of(^^zoo::roam) == "function");
static_assert(sol::kind_of(^^zoo::twice<int>) == "function");
static_assert(sol::kind_of(^^zoo::Cage::rattle) == "function");
static_assert(sol::kind_of(^^zoo::Cage::operator+) == "function");
static_assert(sol::kind_of(cage_ctor(0)) == "function");
static_assert(sol::kind_of(cage_dtor()) == "function");
static_assert(sol::kind_of(cage_conv()) == "function");
static_assert(sol::kind_of(^^zoo_c_feed) == "function");
static_assert(sol::kind_of(parameters_of(^^zoo_c_feed)[0]) == "parameter");
static_assert(sol::kind_of(parameters_of(^^zoo::Cage::operator())[1]) == "parameter");
static_assert(sol::kind_of(reflect_constant(42)) == "value");
static_assert(sol::kind_of(reflect_constant(zoo::Mood::calm)) == "value");
static_assert(sol::kind_of(reflect_object(zoo::counter)) == "object");
static_assert(sol::kind_of(reflect_constant(Blob{4})) == "object");
static_assert(sol::kind_of(lion_base()) == "base");
static_assert(sol::kind_of(data_member_spec(^^int, {.name = "x"})) == "data-member-spec");

// ---------------------------------------------------------------- storage_of
static_assert(sol::storage_of(^^zoo::counter) == "static");
static_assert(sol::storage_of(^^zoo::Cage::count) == "static");
static_assert(sol::storage_of(^^zoo::weight<int>) == "static");
static_assert(sol::storage_of(^^zoo::k_cx) == "static");
static_assert(sol::storage_of(^^zoo::ref_counter) == "static");
static_assert(sol::storage_of(zoo::local_static()) == "static");
static_assert(sol::storage_of(reflect_object(zoo::counter)) == "static");
static_assert(sol::storage_of(^^zoo::tl_counter) == "thread");
static_assert(sol::storage_of(zoo::local_auto()) == "automatic");
static_assert(sol::storage_of(^^zoo::Cage::id) == "none");
static_assert(sol::storage_of(^^zoo::Cage) == "none");
static_assert(sol::storage_of(^^zoo::roam) == "none");
static_assert(sol::storage_of(^^zoo::crimson) == "none");
static_assert(sol::storage_of(^^zoo::weight) == "none");
static_assert(sol::storage_of(^^zoo) == "none");
static_assert(sol::storage_of(reflect_constant(1)) == "none");
static_assert(sol::storage_of(info{}) == "none");

// ---------------------------------------------------------------- linkage_of
static_assert(sol::linkage_of(^^zoo::counter) == "external");
static_assert(sol::linkage_of(^^zoo::roam) == "external");
static_assert(sol::linkage_of(^^zoo::Cage) == "external");
static_assert(sol::linkage_of(^^zoo::Cage::count) == "external");
static_assert(sol::linkage_of(^^zoo::Cage::rattle) == "external");
static_assert(sol::linkage_of(^^zoo::Cage::Door) == "external");
static_assert(sol::linkage_of(^^zoo::k_icx) == "external");
static_assert(sol::linkage_of(^^zoo::k_ext) == "external");
static_assert(sol::linkage_of(^^zoo::tl_counter) == "external");
static_assert(sol::linkage_of(^^zoo::Pen) == "external");
static_assert(sol::linkage_of(^^zoo::twice) == "external");
static_assert(sol::linkage_of(^^zoo::aviary) == "external");
static_assert(sol::linkage_of(^^zoo::secret_door) == "internal");
static_assert(sol::linkage_of(^^zoo::Shadow) == "internal");
static_assert(sol::linkage_of(^^zoo::Shadow::sneak) == "internal");
static_assert(sol::linkage_of(^^zoo::whisper) == "internal");
static_assert(sol::linkage_of(anon_ns()) == "internal");
static_assert(sol::linkage_of(^^zoo::s_internal) == "internal");
static_assert(sol::linkage_of(^^zoo::s_fn) == "internal");
static_assert(sol::linkage_of(^^zoo::k_const) == "internal");
static_assert(sol::linkage_of(^^zoo::k_cx) == "internal");
static_assert(sol::linkage_of(^^zoo::hidden_twice) == "internal");
static_assert(sol::linkage_of(^^zoo_c_feed) == "c");
static_assert(sol::linkage_of(^^zoo_c_count) == "c");
static_assert(sol::linkage_of(^^zoo::Cage::id) == "none");
static_assert(sol::linkage_of(^^zoo::Shadow::depth) == "none");
static_assert(sol::linkage_of(^^zoo::crimson) == "none");
static_assert(sol::linkage_of(^^zoo::Mood::wild) == "none");
static_assert(sol::linkage_of(zoo::local_auto()) == "none");
static_assert(sol::linkage_of(zoo::local_static()) == "none");
static_assert(sol::linkage_of(parent_of(zoo::local_member())) == "none");
static_assert(sol::linkage_of(zoo::local_function()) == "none");
static_assert(sol::linkage_of(reflect_constant(1)) == "none");
static_assert(sol::linkage_of(info{}) == "none");

// ---------------------------------------------------------------- line_of
static_assert(sol::line_of(^^zoo::Cage) == zoo::cage_line);
static_assert(sol::line_of(^^zoo::roam) == zoo::fn_line);
static_assert(sol::line_of(^^zoo::Cage::id) == zoo::cage_line + 1);
static_assert(sol::line_of(^^zoo::Cage::Door) > sol::line_of(^^zoo::Cage::rattle));
static_assert(sol::line_of(^^zoo::late_one) > sol::line_of(^^zoo::roam));

// ---------------------------------------------------------------- resolve
static_assert(sol::resolve(^^zoo::av) == ^^zoo::aviary);
static_assert(sol::resolve(^^zoo::av2) == ^^zoo::aviary);
static_assert(sol::resolve(^^zoo::Tag2) == ^^unsigned long);
static_assert(sol::resolve(^^zoo::Roost) == ^^zoo::aviary::Perch);
static_assert(sol::resolve(^^zoo::Cage::handle) == ^^int*);
static_assert(sol::resolve(^^zoo::PenOf<int>) == ^^zoo::Pen<int>);
static_assert(sol::resolve(^^zoo::Cage) == ^^zoo::Cage);
static_assert(sol::resolve(^^zoo::counter) == ^^zoo::counter);
static_assert(sol::resolve(^^zoo::aviary) == ^^zoo::aviary);
static_assert(sol::resolve(info{}) == info{});
static_assert(sol::qualified_name(sol::resolve(^^zoo::av2)) == "zoo::aviary");
static_assert(sol::qualified_name(sol::resolve(^^zoo::Roost)) == "zoo::aviary::Perch");
static_assert(sol::kind_of(sol::resolve(^^zoo::av2)) == "namespace");

// ---------------------------------------------------------------- is_inside
static_assert(sol::is_inside(^^zoo::counter, ^^zoo));
static_assert(sol::is_inside(^^zoo::counter, ^^::));
static_assert(!sol::is_inside(^^zoo::counter, ^^zoo::counter));
static_assert(!sol::is_inside(^^zoo, ^^zoo));
static_assert(!sol::is_inside(^^zoo, ^^zoo::aviary));
static_assert(sol::is_inside(^^zoo::aviary::Perch::height, ^^zoo::aviary));
static_assert(sol::is_inside(^^zoo::aviary::Perch::height, ^^zoo::av2));
static_assert(sol::is_inside(^^zoo::aviary::Perch::height, ^^zoo::Roost));
static_assert(sol::is_inside(^^zoo::aviary::Perch::height, ^^zoo));
static_assert(!sol::is_inside(^^zoo::aviary::Perch::height, ^^zoo::Cage));
static_assert(sol::is_inside(^^zoo::legs, ^^zoo::v3));
static_assert(sol::is_inside(^^zoo::legs, ^^zoo));
static_assert(sol::is_inside(^^zoo::secret_door, anon_ns()));
static_assert(sol::is_inside(^^zoo::Cage::Door::right, ^^zoo::Cage::Door::Side));
static_assert(sol::is_inside(^^zoo::Cage::Door::right, ^^zoo::Cage));
static_assert(!sol::is_inside(^^zoo::Cage::Door::right, ^^zoo::Cage::Mode));
static_assert(sol::is_inside(^^zoo::crimson, ^^zoo::Colour));
static_assert(sol::is_inside(^^zoo::Pen<int>::value, ^^zoo::Pen<int>));
static_assert(sol::is_inside(^^zoo::Pen<int>::value, ^^zoo::PenOf<int>));
static_assert(!sol::is_inside(^^zoo::Pen<int>::value, ^^zoo::Pen<long>));
static_assert(sol::is_inside(^^zoo::Pen<int>::Latch::z, ^^zoo));
static_assert(sol::is_inside(zoo::local_member(), ^^zoo::local_member));
static_assert(!sol::is_inside(zoo::local_member(), ^^zoo::local_function));
static_assert(sol::is_inside(^^zoo::Tag2, ^^zoo));
static_assert(!sol::is_inside(^^zoo_c_feed, ^^::));  // C language linkage: belongs to no scope
static_assert(!sol::is_inside(^^::, ^^::));
static_assert(!sol::is_inside(^^int, ^^::));
static_assert(sol::is_inside(^^root_level, ^^::));

// ---------------------------------------------------------------- names_in / function_names
static_assert(eq(sol::names_in(^^mix, "function"), {"a_fn", "a_fn", "b_fn", "c_fn", "operator!", "operator-"}));
static_assert(eq(sol::names_in(^^mix, "variable"), {"a_var", "m_var", "z_var"}));
static_assert(eq(sol::names_in(^^mix, "class"), {"S0", "S1"}));
static_assert(eq(sol::names_in(^^mix, "union"), {"U1"}));
static_assert(eq(sol::names_in(^^mix, "enum"), {"E1"}));
static_assert(eq(sol::names_in(^^mix, "namespace"), {"(anonymous)", "n0", "n1", "n2"}));
static_assert(eq(sol::names_in(^^mix, "namespace-alias"), {"na"}));
static_assert(eq(sol::names_in(^^mix, "type-alias"), {"A1", "A2"}));
static_assert(eq(sol::names_in(^^mix, "class-template"), {"CT"}));
static_assert(eq(sol::names_in(^^mix, "function-template"), {"ft"}));
static_assert(eq(sol::names_in(^^mix, "variable-template"), {"vt"}));
static_assert(eq(sol::names_in(^^mix, "alias-template"), {"AT"}));
static_assert(eq(sol::names_in(^^mix, "concept"), {"CC"}));
static_assert(eq(sol::names_in(^^mix, "enumerator"), {}));
static_assert(eq(sol::names_in(^^mix, "data-member"), {}));
static_assert(eq(sol::names_in(^^mx, "variable"), {"a_var", "m_var", "z_var"}));
static_assert(eq(sol::names_in(^^mix::n0, "variable"), {"in_inline"}));
static_assert(eq(sol::names_in(^^mix::na, "variable"), {}));
static_assert(eq(sol::names_in(^^empty_ns, "function"), {}));
static_assert(eq(sol::names_in(^^zoo::av2, "function"), {"clean", "feed", "feed", "feed"}));
static_assert(eq(sol::names_in(^^zoo::aviary, "variable"), {"birds", "late_birds"}));
static_assert(eq(sol::names_in(^^zoo, "namespace"), {"(anonymous)", "aviary", "v3"}));
static_assert(eq(sol::names_in(^^zoo, "function-template"), {"hidden_twice", "twice"}));
static_assert(eq(sol::names_in(^^zoo, "enum"), {"(unnamed)", "Colour", "Mood"}));
static_assert(eq(sol::names_in(^^zoo, "function"), {"_kg", "late_fn", "local_auto", "local_function", "local_member", "local_static", "operator+", "roam", "s_fn"}));

static_assert(sol::function_names<^^mix>.size() == 6);
static_assert(sol::function_names<^^mix>[0] == "a_fn" && sol::function_names<^^mix>[5] == "operator-");
static_assert(sol::function_names<^^empty_ns>.size() == 0);
static_assert(std::ranges::equal(sol::function_names<^^zoo::av>, std::vector{"clean"sv, "feed"sv, "feed"sv, "feed"sv}));

// ---------------------------------------------------------------- enclosing_*
static_assert(sol::enclosing_namespace() == ^^::);
static_assert(sol::enclosing_class() == info{});
static_assert(sol::enclosing_function() == info{});
namespace park {
namespace pond {
constexpr info ns_here = sol::enclosing_namespace();
constexpr info cls_here = sol::enclosing_class();
constexpr info fn_here = sol::enclosing_function();
struct Boat {
    static constexpr info ns_here = sol::enclosing_namespace();
    static constexpr info fn_here = sol::enclosing_function();
    void row() {
        static_assert(sol::enclosing_function() == ^^row);
        static_assert(sol::enclosing_class() == ^^Boat);
        static_assert(sol::enclosing_namespace() == ^^pond);
        {
            for (int i = 0; i < 1; ++i) { static_assert(sol::enclosing_function() == ^^row); }
        }
        struct Oar {
            void dip() {
                static_assert(sol::enclosing_function() == ^^dip);
                static_assert(sol::enclosing_class() == ^^Oar);
                static_assert(sol::enclosing_namespace() == ^^pond);
            }
        };
        auto wave = [] {
            static_assert(sol::enclosing_function() != ^^row);
            static_assert(is_operator_function(sol::enclosing_function()));
            static_assert(sol::is_inside(sol::enclosing_function(), ^^row));
            static_assert(sol::enclosing_namespace() == ^^pond);
        };
        (void)wave;
    }
    struct Cabin {
        int bunk() {
            static_assert(sol::enclosing_class() == ^^Cabin);
            return 0;
        }
        static constexpr info cls_here = sol::enclosing_class();
    };
    static int dock();
};
inline int Boat::dock() {
    static_assert(sol::enclosing_function() == ^^Boat::dock);
    static_assert(sol::enclosing_class() == ^^Boat);
    static_assert(sol::enclosing_namespace() == ^^pond);
    return 1;
}
inline void drift() {
    static_assert(sol::enclosing_function() == ^^drift);
    static_assert(sol::enclosing_class() == info{});
    static_assert(sol::enclosing_namespace() == ^^pond);
}
}  // namespace pond
namespace { constexpr info anon_here = sol::enclosing_namespace(); }
inline namespace fresh { constexpr info inline_here = sol::enclosing_namespace(); }
}  // namespace park
static_assert(park::pond::ns_here == ^^park::pond);
static_assert(park::pond::cls_here == info{});
static_assert(park::pond::fn_here == info{});
static_assert(park::pond::Boat::ns_here == ^^park::pond);
static_assert(park::pond::Boat::fn_here == info{});
static_assert(park::pond::Boat::Cabin::cls_here == ^^park::pond::Boat::Cabin);
static_assert(park::anon_here == parent_of(^^park::anon_here) && park::anon_here != ^^park);
static_assert(park::inline_here == ^^park::fresh);

// results must survive to run time
constexpr std::string_view rt_qualified = sol::qualified_name(^^zoo::Pen<long>::Latch::z);
constexpr std::string_view rt_label = sol::label_of(^^zoo::Cage::operator[]);
constexpr std::string_view rt_name = sol::name_of(^^zoo::Cage::inner_box);
constexpr std::string_view rt_kind = sol::kind_of(^^zoo::av);
constexpr std::u8string_view rt_u8 = sol::u8name_of(^^zoo::grüße);

void locals_check() {
    int local = 0;
    static int local_static = 0;
    thread_local int local_thread = 0;
    static_assert(sol::storage_of(^^local) == "automatic");
    static_assert(sol::storage_of(^^local_static) == "static");
    static_assert(sol::storage_of(^^local_thread) == "thread");
    static_assert(sol::linkage_of(^^local) == "none");
    static_assert(sol::kind_of(^^local) == "variable");
    static_assert(sol::qualified_name(^^local) == "locals_check::local");
    static_assert(sol::is_inside(^^local, ^^locals_check));
    static_assert(sol::enclosing_function() == ^^locals_check);
    (void)local; (void)local_static; (void)local_thread;
}

int main() {
    auto volatile_eq = [](std::string_view a, std::string_view b) { return std::string(a) == std::string(b); };
    assert(volatile_eq(rt_qualified, "zoo::Pen::Latch::z"));
    assert(volatile_eq(rt_label, "operator[]"));
    assert(volatile_eq(rt_name, "inner_box"));
    assert(volatile_eq(rt_kind, "namespace-alias"));
    assert(std::u8string(rt_u8) == u8"grüße");
    std::string joined;
    for (std::string_view s : sol::function_names<^^mix>) { joined += s; joined += ','; }
    assert(joined == "a_fn,a_fn,b_fn,c_fn,operator!,operator-,");
    assert(sol::function_names<^^zoo::aviary>.size() == 4);
    locals_check();
    std::puts("PASS");
}
