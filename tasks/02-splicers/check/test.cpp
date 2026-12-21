#include "solution.hpp"
#include <cassert>
#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>
using namespace std::meta;

namespace app {
namespace v1 { constexpr int version = 1; struct Config { int depth = 1; }; constexpr int a = 10, b = 20; }
namespace v2 { constexpr int version = 2; struct Config { int depth = 2; bool fast = true; }; constexpr int a = 1, b = 2; }
namespace latest = v2;
struct Base { int base_value = 5; };
struct Point {
    int x = 1, y = 2;
    static constexpr int limit = 99;
    using value_type = long;
    constexpr int sum() const { return x + y; }
    constexpr int scaled(int k) const { return (x + y) * k; }
    template <class T> constexpr T as() const { return static_cast<T>(x * 10 + y); }
    static constexpr int origin() { return 0; }
};
enum class Level { low = 3, high = 9 };
inline int counter = 0;
constexpr int answer = 42;
constexpr int add(int a, int b) { return a + b; }
template <class T> constexpr T twice(T v) { return v + v; }
template <class T> constexpr std::size_t bytes = sizeof(T);
template <class T> concept Tiny = sizeof(T) == 1;
template <class A, class B> struct Pair { A first; B second; };
}

// types
static_assert(std::is_same_v<sol::type_t<^^app::Point>, app::Point>);
static_assert(std::is_same_v<sol::type_t<^^const double*>, const double*>);
static_assert(sol::make<^^int>() == 0);
static_assert(sol::make<^^app::Point>().y == 2);
static_assert(sol::size_of_type<^^char[12]> == 12);
static_assert(std::is_base_of_v<app::Base, sol::derive_from<^^app::Base>>);
static_assert(sol::derive_from<^^app::Point>{}.extra == 7 && sol::derive_from<^^app::Point>{}.x == 1);
static_assert(std::is_same_v<sol::array_of<^^char, reflect_constant(4)>, std::array<char, 4>>);
static_assert(std::is_same_v<sol::array_of<^^app::Point, reflect_constant(std::size_t{2})>, std::array<app::Point, 2>>);
static_assert(std::is_same_v<sol::nested_value_type<^^app::Point>, long>);
static_assert(std::is_same_v<sol::nested_value_type<^^std::vector<short>>, short>);
static_assert(sol::static_limit<^^app::Point> == 99);
// expressions
static_assert(&sol::variable<^^app::answer>() == &app::answer);
static_assert(sol::constant<^^app::Level::high> == app::Level::high);
static_assert(sol::constant<^^app::answer> == 42);
static_assert(sol::constant<reflect_constant(7)> == 7);
static_assert(sol::call<^^app::add>(2, 3) == 5);
static_assert(sol::call<^^app::Point::origin>() == 0);
// members
constexpr app::Point pt{3, 4};
static_assert(sol::get<^^app::Point::y>(pt) == 4);
static_assert(std::is_same_v<decltype(sol::get<^^app::Point::x>(pt)), const int&>);
static_assert(std::is_same_v<decltype(sol::get<^^app::Point::x>(app::Point{})), int&&>);
static_assert(sol::member_pointer<^^app::Point::y> == &app::Point::y);
static_assert(sol::member_pointer<^^app::Point::sum> == &app::Point::sum);
static_assert(sol::invoke_member<^^app::Point::sum>(pt) == 7);
static_assert(sol::invoke_member<^^app::Point::scaled>(pt, 3) == 21);
// templates
static_assert(std::is_same_v<sol::instantiate<^^app::Pair, int, char>, app::Pair<int, char>>);
static_assert(std::is_same_v<sol::instantiate<^^std::vector, int>, std::vector<int>>);
static_assert(sol::call_template<^^app::twice, long>(4) == 8L);
static_assert(std::is_same_v<decltype(sol::call_template<^^app::twice, long>(4)), long>);
static_assert(sol::variable_template_value<^^app::bytes, int[3]> == 3 * sizeof(int));
static_assert(sol::satisfies<^^app::Tiny, char> && !sol::satisfies<^^app::Tiny, int>);
static_assert(sol::invoke_member_template<^^app::Point::as, long>(pt) == 34L);
// namespaces
static_assert(sol::version_in<^^app::v1> == 1 && sol::version_in<^^app::latest> == 2);
static_assert(std::is_same_v<sol::config_in<^^app::v2>, app::v2::Config>);
static_assert(sol::sum_in<^^app::v1>() == 30 && sol::sum_in<^^app::v2>() == 3);

int main() {
    sol::variable<^^app::counter>() = 5;
    assert(app::counter == 5);
    app::Point p;
    sol::get<^^app::Point::x>(p) = 11;
    assert(p.x == 11);
    p.*sol::member_pointer<^^app::Point::y> = 12;
    assert(sol::invoke_member<^^app::Point::sum>(p) == 23);
    sol::derive_from<^^app::Base> d;
    assert(d.base_value == 5 && d.extra == 7);
    std::puts("PASS");
}
