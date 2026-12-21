#include "solution.hpp"
#include <array>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>
using namespace std::meta;

namespace lab {
struct Plain { int a; short b; short c; };
struct Padded { char c; int i; };
struct Twin { int x; short y; short z; };
union Either { int i; float f; };
enum Loose : unsigned short { l0, l1 };
enum class Tight : signed char { t0, t1 };
struct Root { virtual ~Root() = default; int r = 0; };
struct Mid : Root {};
struct Leaf : virtual Mid {};
struct Shared : virtual Plain {};
struct Deep : Mid { int d = 0; };
struct FromInt { FromInt(int) {} };
struct Pinned {
    Pinned() = delete;
    Pinned(const Pinned&) = delete;
    Pinned& operator=(const Pinned&) = delete;
};
struct Thrower {
    Thrower() noexcept(false) {}
    Thrower(const Thrower&) noexcept(false) {}
    Thrower(Thrower&&) noexcept {}
    Thrower& operator=(const Thrower&) noexcept(false) { return *this; }
    Thrower& operator=(Thrower&&) noexcept { return *this; }
    ~Thrower() {}
};
struct MoveOnly {
    MoveOnly(int) noexcept {}
    MoveOnly(MoveOnly&&) noexcept = default;
    MoveOnly& operator=(MoveOnly&&) = delete;
};
struct Hidden {
    Hidden() = default;
private:
    ~Hidden() = default;
};
struct Functor {
    double operator()(int) & noexcept;
    char operator()(int) const&;
    long operator()(const char*, int) noexcept;
};
struct Trio { int a; double b; char c; };
using Number = int;
using NumberPtr = const Number*;
using PlainAlias = Plain;
using TightAlias = Tight;
using Grid = int[2][3];
int value = 0;
template <class T> struct Wrap {};
template <class T> concept Any = true;
inline auto lambda = [](int a, long b) noexcept { return a + b; };
}  // namespace lab
template <> struct std::tuple_size<lab::Trio> : std::integral_constant<std::size_t, 3> {};
template <> struct std::tuple_element<0, lab::Trio> { using type = int; };
template <> struct std::tuple_element<1, lab::Trio> { using type = double; };
template <> struct std::tuple_element<2, lab::Trio> { using type = char; };

// --- classify
static_assert(sol::classify(^^void) == "void" && sol::classify(^^const void) == "void");
static_assert(sol::classify(^^std::nullptr_t) == "nullptr");
static_assert(sol::classify(^^bool) == "integral" && sol::classify(^^const char16_t) == "integral");
static_assert(sol::classify(^^lab::Number) == "integral");
static_assert(sol::classify(^^float) == "floating" && sol::classify(^^volatile long double) == "floating");
static_assert(sol::classify(^^lab::Grid) == "array" && sol::classify(^^char[]) == "array");
static_assert(sol::classify(^^lab::NumberPtr) == "pointer" && sol::classify(^^void (*const)(int)) == "pointer");
static_assert(sol::classify(^^lab::Plain&) == "lvalue-reference" && sol::classify(^^int&&) == "rvalue-reference");
static_assert(sol::classify(^^int lab::Plain::*) == "member-object-pointer");
static_assert(sol::classify(^^int (lab::Plain::*)(int) const) == "member-function-pointer");
static_assert(sol::classify(^^lab::Loose) == "enum" && sol::classify(^^lab::Tight) == "scoped-enum");
static_assert(sol::classify(^^lab::TightAlias) == "scoped-enum");
static_assert(sol::classify(^^lab::Either) == "union" && sol::classify(^^const lab::Root) == "class");
static_assert(sol::classify(^^decltype(lab::lambda)) == "class" && sol::classify(^^lab::Wrap<int>) == "class");
static_assert(sol::classify(^^int(double)) == "function" && sol::classify(^^void() const noexcept) == "function");
static_assert(sol::classify(^^std::meta::info) == "reflection" && sol::classify(^^decltype(^^int)) == "reflection");
static_assert(sol::classify(^^lab::value) == "not-a-type" && sol::classify(^^lab) == "not-a-type");
static_assert(sol::classify(^^lab::Wrap) == "not-a-type" && sol::classify(^^lab::Any) == "not-a-type");
static_assert(sol::classify(std::meta::info{}) == "not-a-type");
static_assert(sol::classify(std::meta::reflect_constant(3)) == "not-a-type");
static_assert(sol::classify(^^lab::Plain::a) == "not-a-type" && sol::classify(^^lab::l1) == "not-a-type");

// --- is_wire_safe
static_assert(sol::is_wire_safe(^^int) && sol::is_wire_safe(^^lab::Plain) && sol::is_wire_safe(^^const lab::Twin));
static_assert(sol::is_wire_safe(^^lab::Tight) && sol::is_wire_safe(^^lab::Plain[4]) && sol::is_wire_safe(^^lab::PlainAlias));
static_assert(!sol::is_wire_safe(^^lab::Padded));               // padding
static_assert(!sol::is_wire_safe(^^float));                     // no unique representation
static_assert(!sol::is_wire_safe(^^lab::Root));                 // not trivially copyable
static_assert(!sol::is_wire_safe(^^int*) && !sol::is_wire_safe(^^int lab::Plain::*));
static_assert(!sol::is_wire_safe(^^void (lab::Plain::*)()) && !sol::is_wire_safe(^^std::nullptr_t));
static_assert(!sol::is_wire_safe(^^int&) && !sol::is_wire_safe(^^void) && !sol::is_wire_safe(^^int(int)));
static_assert(!sol::is_wire_safe(^^lab::value) && !sol::is_wire_safe(^^lab) && !sol::is_wire_safe(^^lab::Wrap));
static_assert(!sol::is_wire_safe(std::meta::info{}) && !sol::is_wire_safe(^^lab::Plain::a));
namespace lab { struct Mixed { private: int a = 0; public: int b = 0; }; }
static_assert(!sol::is_wire_safe(^^lab::Mixed));                // not standard-layout

// --- properties
namespace lab {
struct Sealed final {};
struct Shape { virtual double area() const = 0; };
struct Disc final : Shape { double r = 1; double area() const override { return r * r * 3; } };
struct Guarded { mutable int m = 0; ~Guarded() {} };
struct Derived2 : Plain { int extra; };
}
static_assert(sol::properties(^^int) == "STL" && sol::properties(^^lab::Number) == "STL");
static_assert(sol::properties(^^lab::Plain) == "ASTL" && sol::properties(^^const lab::PlainAlias) == "ASTL");
static_assert(sol::properties(^^lab::Sealed) == "AFESTL");
static_assert(sol::properties(^^lab::Shape) == "PBS" && sol::properties(^^lab::Disc) == "FPS");
static_assert(sol::properties(^^lab::Root) == "PVS" && sol::properties(^^lab::Deep) == "PVS");
static_assert(sol::properties(^^lab::Guarded) == "AL");
static_assert(sol::properties(^^lab::Derived2) == "AST");
static_assert(sol::properties(^^lab::Mixed) == "T");
static_assert(sol::properties(^^lab::Either) == "ASTL");
static_assert(sol::properties(^^lab::Plain[2]) == "ATL" && sol::properties(^^lab::Tight) == "STL");  // arrays are not structural
static_assert(sol::properties(^^int&) == "S" && sol::properties(^^void) == "");
static_assert(sol::properties(^^int lab::Plain::*) == "STL" && sol::properties(^^int(int)) == "");
static_assert(sol::properties(^^std::unique_ptr<int>) == "L" && sol::properties(^^float) == "STL");
static_assert(sol::properties(^^lab::value) == "?" && sol::properties(^^lab::Wrap) == "?" && sol::properties(^^lab) == "?");
static_assert(sol::properties(std::meta::info{}) == "?");

// --- relation
static_assert(sol::relation(^^lab::Number, ^^int) == "same" && sol::relation(^^lab::Mid, ^^lab::Mid) == "same");
static_assert(sol::relation(^^lab::Root, ^^lab::Mid) == "base" && sol::relation(^^const lab::Root, ^^lab::Mid) == "base");
static_assert(sol::relation(^^lab::Mid, ^^lab::Leaf) == "virtual-base");
static_assert(sol::relation(^^lab::Root, ^^lab::Deep) == "base" && sol::relation(^^lab::Deep, ^^lab::Root) == "derived");
static_assert(sol::relation(^^lab::Plain, ^^lab::Shared) == "virtual-base");
static_assert(sol::relation(^^lab::Leaf, ^^lab::Mid) == "derived" && sol::relation(^^lab::Shared, ^^lab::Plain) == "derived");
static_assert(sol::relation(^^lab::Plain, ^^lab::Twin) == "layout-compatible");
static_assert(sol::relation(^^lab::Loose, ^^unsigned short) == "convertible");
static_assert(sol::relation(^^int, ^^const int) == "layout-compatible");
static_assert(sol::relation(^^int, ^^lab::FromInt) == "convertible" && sol::relation(^^lab::FromInt, ^^int) == "unrelated");
static_assert(sol::relation(^^lab::Deep*, ^^lab::Root*) == "convertible" && sol::relation(^^lab::Root*, ^^lab::Deep*) == "unrelated");
static_assert(sol::relation(^^lab::Tight, ^^signed char) == "unrelated");
static_assert(sol::relation(^^int, ^^lab::value) == "not-types" && sol::relation(^^lab, ^^int) == "not-types");
static_assert(sol::relation(^^lab::Wrap, ^^lab::Wrap) == "not-types");

// --- capabilities
static_assert(sol::capabilities(^^int) == "DCMAVSX");
static_assert(sol::capabilities(^^lab::Thrower) == "dcMaVSX");
static_assert(sol::capabilities(^^lab::Pinned) == "------X");
static_assert(sol::capabilities(^^lab::MoveOnly) == "--M---X");
static_assert(sol::capabilities(^^lab::Hidden) == "---AV--");
static_assert(sol::capabilities(^^const int) == "DCM---X");
static_assert(sol::capabilities(^^int&) == "-CMAVSX");
static_assert(sol::capabilities(^^std::string) == "DcMaVSX");
static_assert(sol::capabilities(^^std::unique_ptr<int>) == "D-M-VSX");
static_assert(sol::capabilities(^^int[3]) == "D----SX");

// --- peel
consteval bool peel_is(info t, info core, std::size_t pointers, std::size_t extents, std::size_t consts, bool ref) {
    sol::peeled p = sol::peel(t);
    return p.core == core && p.pointers == pointers && p.extents == extents && p.consts == consts && p.reference == ref;
}
static_assert(peel_is(^^int, ^^int, 0, 0, 0, false));
static_assert(peel_is(^^lab::Number, ^^int, 0, 0, 0, false));
static_assert(peel_is(^^lab::PlainAlias&&, ^^lab::Plain, 0, 0, 0, true));
static_assert(peel_is(^^const lab::Number, ^^int, 0, 0, 1, false));
static_assert(peel_is(^^lab::NumberPtr, ^^int, 1, 0, 1, false));
static_assert(peel_is(^^int* const* volatile&, ^^int, 2, 0, 1, true));
static_assert(peel_is(^^const char* const[4], ^^char, 1, 1, 2, false));
static_assert(peel_is(^^const lab::Grid, ^^int, 0, 2, 1, false));
static_assert(peel_is(^^lab::Grid*, ^^int, 1, 2, 0, false));
static_assert(peel_is(^^const double (*const (&)[5])[7][9], ^^double, 1, 3, 2, true));
static_assert(peel_is(^^void (*)(int), ^^void(int), 1, 0, 0, false));
static_assert(peel_is(^^int lab::Plain::* const*, ^^int lab::Plain::*, 1, 0, 1, false));
static_assert(peel_is(^^const volatile void*, ^^void, 1, 0, 1, false));
static_assert(peel_is(^^volatile lab::Tight[], ^^lab::Tight, 0, 1, 0, false));

// --- describe
static_assert(sol::describe(^^int) == "i32" && sol::describe(^^unsigned long long) == "u64");
static_assert(sol::describe(^^bool) == "bool" && sol::describe(^^signed char) == "i8" && sol::describe(^^char16_t) == "u16");
static_assert(sol::describe(^^double) == "f64" && sol::describe(^^const float) == "const f32");
static_assert(sol::describe(^^void) == "void" && sol::describe(^^std::nullptr_t) == "nullptr_t");
static_assert(sol::describe(^^lab::Plain) == "class Plain" && sol::describe(^^lab::PlainAlias) == "class Plain");
static_assert(sol::describe(^^lab::Either) == "union Either" && sol::describe(^^lab::TightAlias) == "enum Tight");
static_assert(sol::describe(^^lab::Loose) == "enum Loose");
static_assert(sol::describe(^^const int (*)[3]) == "pointer to array[3] of const i32");
static_assert(sol::describe(^^const lab::Grid) == "array[2] of array[3] of const i32");
static_assert(sol::describe(^^lab::NumberPtr const) == "const pointer to const i32");
static_assert(sol::describe(^^const volatile short&) == "lvalue reference to const volatile i16");
static_assert(sol::describe(^^lab::Root* volatile&&) == "rvalue reference to volatile pointer to class Root");
static_assert(sol::describe(^^char8_t*[]) == "array[] of pointer to u8");
static_assert(sol::describe(^^unsigned (*const)[10][12]) == "const pointer to array[10] of array[12] of u32");
static_assert(sol::describe(^^void (*)(int)) == "pointer to function");
static_assert(sol::describe(^^int lab::Plain::* const) == "const member object pointer");
static_assert(sol::describe(^^void (lab::Plain::*)()) == "member function pointer");
static_assert(sol::describe(^^std::meta::info[2]) == "array[2] of reflection");
static_assert(sol::describe(^^const lab::Tight* const*) == "pointer to const pointer to const enum Tight");

// --- storage_type
static_assert(sol::storage_type(^^const int&) == ^^int);
static_assert(sol::storage_type(^^lab::Number) == ^^int);
static_assert(sol::storage_type(^^volatile lab::PlainAlias&&) == ^^lab::Plain);
static_assert(sol::storage_type(^^std::reference_wrapper<lab::Plain>) == ^^lab::Plain&);
static_assert(sol::storage_type(^^const std::reference_wrapper<const int>&) == ^^const int&);
static_assert(sol::storage_type(^^int[3]) == ^^std::array<int, 3>);
static_assert(sol::storage_type(^^const lab::Grid&) == ^^std::array<std::array<int, 3>, 2>);
static_assert(sol::storage_type(^^lab::Tight[2]) == ^^std::array<signed char, 2>);
static_assert(sol::storage_type(^^int(char)) == ^^int (*)(char));
static_assert(sol::storage_type(^^void (&)()) == ^^void (*)());
static_assert(sol::storage_type(^^lab::Loose) == ^^unsigned short);
static_assert(sol::storage_type(^^const lab::TightAlias) == ^^signed char);
static_assert(sol::storage_type(^^const char*) == ^^const char*);
static_assert(sol::storage_type(^^int* const) == ^^int*);
static_assert(sol::storage_type(^^double[]) == ^^double*);

// --- canonical_order
consteval bool strictly_sorted(const std::vector<info>& v) {
    for (std::size_t i = 1; i < v.size(); ++i)
        if (!(type_order(v[i - 1], v[i]) < 0)) return false;
    return true;
}
consteval bool contains(const std::vector<info>& v, info t) {
    for (info x : v)
        if (x == t) return true;
    return false;
}
consteval bool check_canonical() {
    auto a = sol::canonical_order({^^lab::Plain, ^^int, ^^lab::value, ^^lab::Number, ^^const int, ^^double, ^^lab::PlainAlias,
                                   ^^lab::Wrap, ^^std::string, ^^int*, ^^lab::Tight, ^^lab, ^^lab::TightAlias});
    auto b = sol::canonical_order({^^lab::TightAlias, ^^int*, ^^std::string, ^^double, ^^const int, ^^lab::Number,
                                   ^^lab::PlainAlias, ^^int, ^^int, ^^lab::Plain});
    if (a.size() != 7 || a != b || !strictly_sorted(a)) return false;
    for (info t : {^^lab::Plain, ^^int, ^^const int, ^^double, dealias(^^std::string), ^^int*, ^^lab::Tight})
        if (!contains(a, t)) return false;
    return sol::canonical_order({}).empty() && sol::canonical_order({^^lab::Number}) == std::vector<info>{^^int};
}
static_assert(check_canonical());

// --- common_type_of
static_assert(sol::common_type_of({^^int, ^^long, ^^double}) == ^^double);
static_assert(sol::common_type_of({^^lab::Number}) == ^^int);
static_assert(sol::common_type_of({^^const int&}) == ^^int);
static_assert(sol::common_type_of({^^lab::Leaf*, ^^lab::Root*, ^^lab::Mid*}) == ^^lab::Root*);
static_assert(sol::common_type_of({^^int, ^^lab::FromInt}) == ^^lab::FromInt);
static_assert(sol::common_type_of({^^int, ^^lab::Plain}) == std::meta::info{});
static_assert(sol::common_type_of({^^int, ^^long, ^^lab::Plain*}) == std::meta::info{});
static_assert(sol::common_type_of({}) == std::meta::info{});

// --- call_result / nothrow_callable_as
static_assert(sol::call_result(^^int (*)(double), {^^float}) == ^^int);
static_assert(sol::call_result(^^int (*)(double), {^^lab::Plain}) == std::meta::info{});
static_assert(sol::call_result(^^int (*)(double), {}) == std::meta::info{});
static_assert(sol::call_result(^^lab::Functor&, {^^int}) == ^^double);
static_assert(sol::call_result(^^const lab::Functor&, {^^int}) == ^^char);
static_assert(sol::call_result(^^lab::Functor, {^^int}) == ^^char);
static_assert(sol::call_result(^^lab::Functor, {^^const char*, ^^int}) == ^^long);
static_assert(sol::call_result(^^const lab::Functor, {^^const char*, ^^int}) == std::meta::info{});
static_assert(sol::call_result(^^int lab::Plain::*, {^^lab::Plain&}) == ^^int&);
static_assert(sol::call_result(^^int lab::Plain::*, {^^const lab::Plain*}) == ^^const int&);
static_assert(sol::call_result(^^int lab::Plain::*, {^^lab::Plain}) == ^^int&&);
static_assert(sol::call_result(^^int lab::Plain::*, {^^int}) == std::meta::info{});
static_assert(sol::call_result(^^void (lab::Root::*)(int) const, {^^lab::Leaf&, ^^short}) == ^^void);
static_assert(sol::call_result(^^void (lab::Root::*)(int) const, {^^lab::Plain&, ^^short}) == std::meta::info{});
static_assert(sol::call_result(^^decltype(lab::lambda), {^^int, ^^int}) == ^^long);
static_assert(sol::call_result(^^int, {}) == std::meta::info{});

static_assert(sol::nothrow_callable_as(^^lab::Functor&, ^^float, {^^int}));
static_assert(!sol::nothrow_callable_as(^^const lab::Functor&, ^^int, {^^int}));       // may throw
static_assert(!sol::nothrow_callable_as(^^lab::Functor&, ^^lab::Plain, {^^int}));      // result not convertible
static_assert(sol::nothrow_callable_as(^^lab::Functor, ^^void, {^^const char*, ^^int}));
static_assert(sol::nothrow_callable_as(^^decltype(lab::lambda), ^^double, {^^int, ^^int}));
static_assert(!sol::nothrow_callable_as(^^decltype(lab::lambda), ^^double, {^^int}));
static_assert(!sol::nothrow_callable_as(^^int (*)(int), ^^int, {^^int}));
static_assert(sol::nothrow_callable_as(^^int (*)(int) noexcept, ^^long, {^^int}));

// --- elements_of
static_assert(sol::elements_of(^^std::tuple<int, lab::Plain&, const char*>) == std::vector<info>{^^int, ^^lab::Plain&, ^^const char*});
static_assert(sol::elements_of(^^const std::pair<lab::Number, double>&) == std::vector<info>{^^int, ^^double});
static_assert(sol::elements_of(^^std::array<lab::Tight, 3>) == std::vector<info>{^^lab::Tight, ^^lab::Tight, ^^lab::Tight});
static_assert(sol::elements_of(^^std::tuple<>).empty());
static_assert(sol::elements_of(^^lab::Trio) == std::vector<info>{^^int, ^^double, ^^char});
static_assert(sol::elements_of(^^std::variant<int, std::string, lab::Plain>) == std::vector<info>{^^int, dealias(^^std::string), ^^lab::Plain});
static_assert(sol::elements_of(^^const std::variant<const int, double>&&) == std::vector<info>{^^const int, ^^double});
namespace lab { using Choice = std::variant<std::monostate, FromInt, std::string, MoveOnly, std::vector<int>>; }
static_assert(sol::elements_of(^^lab::Choice).size() == 5);
static_assert(sol::elements_of(^^lab::Choice)[3] == ^^lab::MoveOnly);

// --- constructible_alternatives
static_assert(sol::constructible_alternatives(^^lab::Choice, {}) == std::vector<std::size_t>{0, 2, 4});
static_assert(sol::constructible_alternatives(^^lab::Choice, {^^int}) == std::vector<std::size_t>{1, 3, 4});
static_assert(sol::constructible_alternatives(^^lab::Choice, {^^const char*}) == std::vector<std::size_t>{2});
static_assert(sol::constructible_alternatives(^^lab::Choice, {^^int, ^^char}) == std::vector<std::size_t>{2, 4});
static_assert(sol::constructible_alternatives(^^const lab::Choice&, {^^lab::MoveOnly}) == std::vector<std::size_t>{3});
static_assert(sol::constructible_alternatives(^^lab::Choice, {^^lab::Plain}).empty());
static_assert(sol::constructible_alternatives(^^std::variant<int, long>, {^^short}) == std::vector<std::size_t>{0, 1});

int main() { std::puts("PASS"); }
