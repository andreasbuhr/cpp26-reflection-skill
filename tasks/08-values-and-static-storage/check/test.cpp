#include "solution.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <type_traits>
using namespace std::meta;

namespace lab {
struct Pt { int x, y; constexpr bool operator==(const Pt&) const = default; };
enum class Fruit { pear = 4, apple = 1, quince = 9, banana = 2, fig = 7 };
enum Solo { only };
enum class Nothing {};
class Record {
public:
    int id = 0;
    double weight_kg = 0;
    static int instances;
    static constexpr long limit = 77;
    static constexpr int make(int v) { return v + 1; }
private:
    const char* label_ = nullptr;
    unsigned flag_ : 1 = 0;
};
struct Empty {};
struct Ops {
    constexpr int inc(int v) const { return v + bias; }
    constexpr int dbl(int v) const { return 2 * v; }
    constexpr int dbl(double) const { return -1; }
    constexpr long wide(int v) const { return v; }
    constexpr int mut(int v) { return v; }
    static constexpr int stat(int v) { return v; }
    template <class T> constexpr int tpl(T) const { return 0; }
    constexpr int neg(int v) const { return -v; }
    constexpr int two(int a, int b) const { return a + b; }
    int bias = 1;
private:
    constexpr int hidden(int v) const { return v; }
};
struct NoOps { int f(int); };

constexpr int a = 3;
constexpr int b = 3;
constexpr long c = 3;
constexpr Pt p12{1, 2};
constexpr Pt q12{1, 2};
constexpr int arr[3] = {5, 6, 7};
constexpr char text[] = "abc";
constexpr const char* lit = "hello";
inline int counter = 0;
inline int& counter_ref = counter;
constexpr int twice(int v) { return 2 * v; }
constexpr int over(int) { return 1; }
constexpr int over(double) { return 2; }
template <class T> constexpr T zero() { return T{}; }
template <class T> constexpr int rank = sizeof(T);

template <const char* S> struct Tag { static constexpr std::string_view text{S}; };
template <const char* S> constexpr std::size_t length = std::string_view(S).size();
template <const char* S> const char* name_of() { return S; }
template <auto V> struct Const { static constexpr auto value = V; };
template <Pt P> constexpr int manhattan = P.x + P.y;
template <const Pt* P> struct ViaPtr { static constexpr int sum = P->x + P->y; };
}  // namespace lab
int lab::Record::instances = 0;

consteval std::string built(int n) { std::string s; for (int i = 0; i < n; ++i) s += char('a' + i); return s; }

// intern
static_assert(std::string_view(sol::intern("abc")) == "abc");
static_assert(sol::intern("abc") == sol::intern(built(3)));
static_assert(sol::intern("abc") != sol::intern("abd"));
static_assert(sol::intern(std::string_view("abcdef", 2))[2] == '\0');
static_assert(*sol::intern("") == '\0');
constexpr const char* runtime_str = sol::intern(built(5) + "!");

// joined_names
static_assert(sol::joined_names<lab::Pt> == "x, y");
static_assert(sol::joined_names<lab::Record> == "id, weight_kg, label_, flag_");
static_assert(sol::joined_names<lab::Empty> == "");
static_assert(sol::joined_names<lab::Record>.data()[sol::joined_names<lab::Record>.size()] == '\0');
static_assert(sol::joined_names<lab::Empty>.data()[0] == '\0');
static_assert(std::is_same_v<decltype(sol::joined_names<lab::Pt>), const std::string_view>);

// sorted_enumerator_names
static_assert(std::is_same_v<decltype(sol::sorted_enumerator_names<lab::Fruit>), const std::span<const char* const>>);
static_assert(sol::sorted_enumerator_names<lab::Fruit>.size() == 5);
static_assert(std::string_view(sol::sorted_enumerator_names<lab::Fruit>[0]) == "apple");
static_assert(std::string_view(sol::sorted_enumerator_names<lab::Fruit>[1]) == "banana");
static_assert(std::string_view(sol::sorted_enumerator_names<lab::Fruit>[4]) == "quince");
static_assert(std::string_view(sol::sorted_enumerator_names<lab::Solo>[0]) == "only");
static_assert(sol::sorted_enumerator_names<lab::Nothing>.empty());

// primes_below
constexpr std::span<const int> primes = sol::primes_below(30);
static_assert(primes.size() == 10 && primes[0] == 2 && primes[9] == 29);
static_assert(std::is_same_v<decltype(sol::primes_below(5)), std::span<const int>>);
static_assert(sol::primes_below(2).empty() && sol::primes_below(-5).empty());
static_assert(sol::primes_below(3).size() == 1);
static_assert(sol::primes_below(100).size() == 25);
static_assert(sol::primes_below(12).data() == sol::primes_below(13).data());
static_assert(sol::primes_below(12).data() != sol::primes_below(14).data());

// static_object
constexpr const lab::Pt* sp = sol::static_object(lab::Pt{4, 5});
static_assert(sp->x == 4 && sp->y == 5);
static_assert(sp == sol::static_object(lab::Pt{4, 5}));
static_assert(sp != sol::static_object(lab::Pt{4, 6}));
static_assert(sol::static_object(lab::p12) == sol::static_object(lab::q12));
static_assert(sol::static_object(lab::p12) != &lab::p12);
static_assert(*sol::static_object(42) == 42);
static_assert(lab::ViaPtr<sol::static_object(lab::Pt{20, 22})>::sum == 42);
static_assert(std::is_same_v<lab::ViaPtr<sol::static_object(lab::Pt{1, 2})>, lab::ViaPtr<sol::static_object(lab::q12)>>);

// array_object
constexpr info ao = sol::array_object(std::vector<int>{10, 20, 30});
static_assert(is_object(ao) && type_of(ao) == ^^const int[3]);
static_assert([:ao:][1] == 20 && std::size([:ao:]) == 3);
static_assert(ao == sol::array_object(std::vector<int>{10, 20, 30}));
static_assert(ao != sol::array_object(std::vector<int>{10, 20, 31}));
static_assert(ao != sol::array_object(std::vector<long>{10, 20, 30}));
static_assert(type_of(sol::array_object(std::vector<lab::Pt>{{1, 2}, {3, 4}})) == ^^const lab::Pt[2]);
static_assert(extract<const lab::Pt*>(sol::array_object(std::vector<lab::Pt>{{1, 2}, {3, 4}}))[1].x == 3);

// points_to_literal
static_assert(sol::points_to_literal("abc"));
static_assert(sol::points_to_literal("abc" + 1));
static_assert(sol::points_to_literal(lab::lit));
static_assert(!sol::points_to_literal(lab::text));
static_assert(!sol::points_to_literal(sol::intern("abc")));
static_assert(!sol::points_to_literal(sol::joined_names<lab::Pt>.data()));

// with_string
static_assert([:sol::with_string(^^lab::Tag, "ab"):]::text == "ab");
static_assert(sol::with_string(^^lab::Tag, "abc") == sol::with_string(^^lab::Tag, built(3)));
static_assert(sol::with_string(^^lab::Tag, "abc") != sol::with_string(^^lab::Tag, "abd"));
static_assert(sol::with_string(^^lab::Tag, "abc") == ^^lab::Tag<sol::intern("abc")>);
static_assert([:sol::with_string(^^lab::length, built(11)):] == 11);
static_assert([:sol::with_string(^^lab::length, ""):] == 0);

// with_value
static_assert(sol::with_value(^^lab::Const, 3) == ^^lab::Const<3>);
static_assert(sol::with_value(^^lab::Const, 3) != ^^lab::Const<3L>);
static_assert(sol::with_value(^^lab::Const, lab::p12) == ^^lab::Const<lab::Pt{1, 2}>);
static_assert([:sol::with_value(^^lab::Const, lab::Pt{7, 8}):]::value.y == 8);
static_assert([:sol::with_value(^^lab::Const, lab::Fruit::fig):]::value == lab::Fruit::fig);
static_assert([:sol::with_value(^^lab::Const, 2.5):]::value == 2.5);
static_assert([:sol::with_value(^^lab::Const, &lab::counter):]::value == &lab::counter);
static_assert([:sol::with_value(^^lab::Const, &lab::Pt::y):]::value == &lab::Pt::y);
static_assert([:sol::with_value(^^lab::manhattan, lab::Pt{30, 12}):] == 42);

// as_value / as_object
static_assert(sol::as_value(lab::a) == sol::as_value(lab::b));
static_assert(sol::as_value(lab::a) == sol::as_value(3));
static_assert(sol::as_value(lab::a) != sol::as_value(lab::c));
static_assert(sol::as_value(lab::a) != sol::as_value(4));
static_assert(sol::as_value(lab::a) != ^^lab::a);
static_assert(type_of(sol::as_value(lab::a)) == ^^int);
static_assert(sol::as_value(lab::p12) == sol::as_value(lab::q12));
static_assert(sol::as_value(lab::p12) == sol::as_value(lab::Pt{1, 2}));
static_assert(sol::as_value(lab::p12) != sol::as_value(lab::Pt{1, 3}));
static_assert([:sol::as_value(lab::Fruit::quince):] == lab::Fruit::quince);
static_assert(sol::as_object(lab::a) != sol::as_object(lab::b));
static_assert(sol::as_object(lab::a) == sol::as_object(lab::a));
static_assert(sol::as_object(lab::a) != ^^lab::a);
static_assert(sol::as_object(lab::a) == object_of(^^lab::a));
static_assert(sol::as_object(lab::a) != sol::as_value(lab::a));
static_assert(&[:sol::as_object(lab::a):] == &lab::a);
static_assert(sol::as_object(lab::p12) != sol::as_object(lab::q12));
static_assert(sol::as_object(lab::p12) != sol::as_value(lab::p12));
static_assert(sol::as_object(lab::arr[1]) != sol::as_object(lab::arr[2]));
static_assert(&[:sol::as_object(lab::arr[1]):] == &lab::arr[1]);
static_assert(sol::as_object(lab::counter) == sol::as_object(lab::counter_ref));
static_assert(type_of(sol::as_object(lab::a)) == ^^const int);

// value_reflection
static_assert(sol::value_reflection(^^lab::a) == reflect_constant(3));
static_assert(sol::value_reflection(^^lab::a) == sol::value_reflection(^^lab::b));
static_assert(sol::value_reflection(^^lab::a) != sol::value_reflection(^^lab::c));
static_assert(sol::value_reflection(sol::as_object(lab::a)) == sol::as_value(3));
static_assert(sol::value_reflection(sol::as_object(lab::arr[2])) == sol::as_value(7));
static_assert(sol::value_reflection(sol::as_value(3)) == sol::as_value(3));
static_assert(sol::value_reflection(^^lab::Fruit::pear) == reflect_constant(lab::Fruit::pear));
static_assert(sol::value_reflection(^^lab::Record::limit) == reflect_constant(77L));
static_assert(sol::value_reflection(^^lab::p12) == sol::value_reflection(^^lab::q12));
static_assert(sol::value_reflection(^^lab::p12) == reflect_constant(lab::Pt{1, 2}));
static_assert(sol::value_reflection(^^lab::rank<long>) == reflect_constant(int(sizeof(long))));
static_assert(sol::value_reflection(template_arguments_of(^^lab::Const<'q'>)[0]) == reflect_constant('q'));

// get
static_assert(sol::get<int>(^^lab::a) == 3);
static_assert(&sol::get<const int&>(^^lab::a) == &lab::a);
static_assert(&sol::get<int&>(sol::as_object(lab::counter)) == &lab::counter);
static_assert(&sol::get<const lab::Pt&>(^^lab::p12) == &lab::p12);
static_assert(sol::get<long>(^^lab::Record::limit) == 77);
static_assert(sol::get<lab::Fruit>(^^lab::Fruit::banana) == lab::Fruit::banana);
static_assert(sol::get<lab::Pt>(^^lab::p12) == lab::Pt{1, 2});
static_assert(sol::get<lab::Pt>(sol::as_value(lab::Pt{8, 9})).x == 8);
static_assert(sol::get<int>(sol::as_object(lab::arr[1])) == 6);
static_assert(sol::get<int (*)(int)>(^^lab::twice) == &lab::twice);
static_assert(sol::get<int (*)(int)>(^^lab::Record::make)(1) == 2);
static_assert(sol::get<int lab::Pt::*>(^^lab::Pt::y) == &lab::Pt::y);
static_assert(sol::get<int (lab::Ops::*)(int) const>(^^lab::Ops::inc) == &lab::Ops::inc);
static_assert(sol::get<const char*>(^^runtime_str) == runtime_str);
static_assert(std::string_view(sol::get<const char*>(sol::as_value(sol::intern("zebra")))) == "zebra");
static_assert(sol::get<const int*>(sol::array_object(std::vector<int>{4, 5}))[1] == 5);
static_assert(sol::get<char>(template_arguments_of(^^lab::Const<'q'>)[0]) == 'q');

// category
static_assert(sol::category(^^lab::a) == "variable");
static_assert(sol::category(^^lab::counter_ref) == "variable");
static_assert(sol::category(^^lab::Record::instances) == "variable");
static_assert(sol::category(^^lab::rank<int>) == "variable");
static_assert(sol::category(sol::as_object(lab::a)) == "object");
static_assert(sol::category(sol::as_object(lab::arr[0])) == "object");
static_assert(sol::category(sol::as_value(lab::a)) == "value");
static_assert(sol::category(sol::as_value(lab::Fruit::fig)) == "value");
static_assert(sol::category(sol::as_value(&lab::twice)) == "value");
static_assert(sol::category(sol::as_value(lab::p12)) == "object");
static_assert(sol::category(sol::value_reflection(^^lab::p12)) == "object");
static_assert(sol::category(ao) == "object");
static_assert(sol::category(^^lab::Fruit::fig) == "enumerator");
static_assert(sol::category(^^lab::twice) == "function");
static_assert(sol::category(^^lab::Record::make) == "function");
static_assert(sol::category(^^lab::Ops::inc) == "function");
static_assert(sol::category(^^lab::zero<int>) == "function");
static_assert(sol::category(sol::function_reflection(&lab::twice)) == "function");
static_assert(sol::category(^^lab::Pt) == "type");
static_assert(sol::category(^^const int*) == "type");
static_assert(sol::category(^^lab::Pt::x) == "other");
static_assert(sol::category(^^lab) == "other");
static_assert(sol::category(^^lab::zero) == "other");
static_assert(sol::category(^^lab::rank) == "other");
static_assert(sol::category(template_arguments_of(^^lab::Const<5>)[0]) == "value");
static_assert(sol::category(template_arguments_of(^^lab::Const<lab::Pt{5, 5}>)[0]) == "object");

// function_reflection
static_assert(sol::function_reflection(&lab::twice) == ^^lab::twice);
static_assert(sol::function_reflection(lab::twice) == ^^lab::twice);
static_assert(sol::function_reflection(&lab::Record::make) == ^^lab::Record::make);
static_assert(sol::function_reflection(&lab::zero<long>) == ^^lab::zero<long>);
static_assert(sol::function_reflection(&lab::zero<long>) != ^^lab::zero<int>);
static_assert(type_of(sol::function_reflection(static_cast<int (*)(double)>(&lab::over))) == ^^int(double));
static_assert([:sol::function_reflection(static_cast<int (*)(double)>(&lab::over)):](0) == 2);
static_assert([:sol::function_reflection(static_cast<int (*)(int)>(&lab::over)):](0.5) == 1);
constexpr int (*fptr)(int) = lab::twice;
static_assert([:sol::function_reflection(fptr):](21) == 42);

// member_table
static_assert(std::is_same_v<decltype(sol::member_table<lab::Ops>), const std::array<int (lab::Ops::*)(int) const, 3>>);
static_assert(sol::member_table<lab::Ops>[0] == &lab::Ops::inc);
static_assert(sol::member_table<lab::Ops>[1] == static_cast<int (lab::Ops::*)(int) const>(&lab::Ops::dbl));
static_assert(sol::member_table<lab::Ops>[2] == &lab::Ops::neg);
static_assert((lab::Ops{}.*sol::member_table<lab::Ops>[1])(21) == 42);
static_assert(std::is_same_v<decltype(sol::member_table<lab::NoOps>), const std::array<int (lab::NoOps::*)(int) const, 0>>);

int main() {
    assert(std::strcmp(runtime_str, "abcde!") == 0);
    assert(std::strlen(sol::joined_names<lab::Record>.data()) == 28);
    const char* expected[] = {"apple", "banana", "fig", "pear", "quince"};
    int i = 0;
    for (const char* n : sol::sorted_enumerator_names<lab::Fruit>) assert(std::strcmp(n, expected[i++]) == 0);
    assert(i == 5);
    int sum = 0;
    for (int p : primes) sum += p;
    assert(sum == 129);
    assert(sp->x + sp->y == 9);
    assert(std::strcmp([:sol::with_string(^^lab::name_of, "runtime"):](), "runtime") == 0);
    [:sol::as_object(lab::counter):] = 5;
    assert(lab::counter == 5);
    sol::get<int&>(sol::as_object(lab::counter)) += 1;
    assert(lab::counter == 6);
    lab::Ops ops{.bias = 10};
    int acc = 0;
    for (auto pm : sol::member_table<lab::Ops>) acc += (ops.*pm)(3);
    assert(acc == 13 + 6 - 3);
    assert([:sol::function_reflection(&lab::twice):](4) == 8);
    std::puts("PASS");
}
