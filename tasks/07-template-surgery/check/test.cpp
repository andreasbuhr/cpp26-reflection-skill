#include "solution.hpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <tuple>
#include <variant>
#include <type_traits>
using namespace std::meta;

namespace lab {
struct Pt { int x, y; };
enum class Mode { off, on = 9 };
inline int gobj = 3;
constexpr int twice(int v) { return 2 * v; }
template <class T, int N, template <class...> class C, auto& Ref, Pt P, int (&F)(int)> struct Mix {};
template <class T> struct Box {};
template <class T, std::size_t N = 4, class U = Box<T>> struct Buf {};
template <class T = int, char C = 'x'> struct AllDef {};
template <int A, unsigned char B, bool C, Mode M, long D, class T, double E> struct Nums {};
template <template <class...> class TT, template <class, std::size_t> class TA> struct Hosts {};
template <class T> requires (sizeof(T) <= 4) struct Small {};
template <class... Ts> struct Pack {};
template <class T> using BoxOf = Box<T>;
template <class T> using ElemOf = typename T::value_type;
using IntBox = Box<int>;
struct Holder { using inner = Buf<char, 2>; using plain = long; };
template <class T> constexpr bool is_small = sizeof(T) <= 2;
template <class T> concept Integral = std::is_integral_v<T>;
template <class T> constexpr T zero() { return T{}; }
template <class T> constexpr int rank = 1;
struct A1 { char c; }; struct A8 { double d; }; struct B1 { bool b; }; struct A4 { int i; }; struct B4 { float f; };
using MixT = Mix<long, -5, Pack, gobj, Pt{1, 2}, twice>;
}  // namespace lab

// is_specialization_of
static_assert(sol::is_specialization_of(^^lab::Box<int>, ^^lab::Box));
static_assert(sol::is_specialization_of(^^std::array<int, 3>, ^^std::array));
static_assert(sol::is_specialization_of(^^lab::MixT, ^^lab::Mix));
static_assert(sol::is_specialization_of(^^lab::Hosts<lab::Pack, std::array>, ^^lab::Hosts));
static_assert(sol::is_specialization_of(^^lab::IntBox, ^^lab::Box));
static_assert(sol::is_specialization_of(^^lab::BoxOf<char>, ^^lab::Box));
static_assert(sol::is_specialization_of(^^lab::Holder::inner, ^^lab::Buf));
static_assert(sol::is_specialization_of(^^std::string, ^^std::basic_string));
static_assert(!sol::is_specialization_of(^^lab::Box<int>, ^^lab::Buf));
static_assert(!sol::is_specialization_of(^^int, ^^lab::Box));
static_assert(!sol::is_specialization_of(^^lab::Holder::plain, ^^lab::Box));
static_assert(!sol::is_specialization_of(^^lab::Pt, ^^lab::Box));

// origin_template
static_assert(sol::origin_template(^^lab::BoxOf<char>, false) == ^^lab::BoxOf);
static_assert(sol::origin_template(^^lab::BoxOf<char>, true) == ^^lab::Box);
static_assert(sol::origin_template(^^lab::IntBox, false) == info{});
static_assert(sol::origin_template(^^lab::IntBox, true) == ^^lab::Box);
static_assert(sol::origin_template(^^lab::Holder::inner, true) == ^^lab::Buf);
static_assert(sol::origin_template(^^lab::Holder::plain, true) == info{});
static_assert(sol::origin_template(^^lab::zero<int>, false) == ^^lab::zero);
static_assert(sol::origin_template(^^lab::rank<char>, true) == ^^lab::rank);
static_assert(sol::origin_template(^^lab::gobj, true) == info{});
static_assert(sol::origin_template(^^lab::Box, false) == info{});

// deep_arity
static_assert(sol::deep_arity(^^int) == 0);
static_assert(sol::deep_arity(^^lab::Box<int>) == 1);
static_assert(sol::deep_arity(^^lab::Buf<char>) == 3 + 1);
static_assert(sol::deep_arity(^^lab::IntBox) == 1);
static_assert(sol::deep_arity(^^lab::Pack<>) == 0);
static_assert(sol::deep_arity(^^lab::Pack<lab::BoxOf<lab::Box<int>>, int, lab::Holder::inner>) == 3 + 2 + (3 + 1));
static_assert(sol::deep_arity(^^std::pair<std::vector<int>, std::array<char, 3>>) == 2 + (2 + 1) + 2);
static_assert(sol::deep_arity(^^lab::MixT) == 6);

// arg_kinds
static_assert(sol::arg_kinds(^^lab::MixT) == "tvToof");
static_assert(sol::arg_kinds(^^lab::Buf<int>) == "tvt");
static_assert(sol::arg_kinds(^^lab::Holder::inner) == "tvt");
static_assert(sol::arg_kinds(^^lab::Hosts<std::tuple, std::array>) == "TT");
static_assert(sol::arg_kinds(^^lab::Pack<>) == "");
static_assert(sol::arg_kinds(^^lab::Nums<1, 2, true, lab::Mode::on, 4, int, 2.5>) == "vvvvvtv");

// value_arg
static_assert(sol::value_arg<std::size_t>(^^std::array<int, 5>, 1) == 5);
static_assert(sol::value_arg<int>(^^lab::MixT, 1) == -5);
static_assert(sol::value_arg<lab::Pt>(^^lab::MixT, 4).y == 2);
static_assert(&sol::value_arg<int&>(^^lab::MixT, 3) == &lab::gobj);
static_assert(sol::value_arg<int (*)(int)>(^^lab::MixT, 5) == &lab::twice);
static_assert(sol::value_arg<lab::Mode>(^^lab::Nums<1, 2, true, lab::Mode::on, 4, int, 2.5>, 3) == lab::Mode::on);
static_assert(sol::value_arg<double>(^^lab::Nums<1, 2, true, lab::Mode::on, 4, int, 2.5>, 6) == 2.5);
static_assert(sol::value_arg<std::size_t>(^^lab::Holder::inner, 1) == 2);

// sum_integral_args
static_assert(sol::sum_integral_args(^^lab::Nums<1, 2, true, lab::Mode::on, 40, int, 2.5>) == 44);
static_assert(sol::sum_integral_args(^^lab::Nums<-100, 255, false, lab::Mode::off, 5'000'000'000, char, 0.0>) == 5'000'000'155);
static_assert(sol::sum_integral_args(^^lab::MixT) == -5);
static_assert(sol::sum_integral_args(^^lab::Buf<int>) == 4);
static_assert(sol::sum_integral_args(^^lab::AllDef<>) == 'x');
static_assert(sol::sum_integral_args(^^lab::Pack<int, char>) == 0);

// min_explicit_args
static_assert(sol::min_explicit_args(^^lab::Buf<int>) == 1);
static_assert(sol::min_explicit_args(^^lab::Buf<int, 4, lab::Box<int>>) == 1);
static_assert(sol::min_explicit_args(^^lab::Buf<int, 5>) == 2);
static_assert(sol::min_explicit_args(^^lab::Buf<int, 4, lab::Box<char>>) == 3);
static_assert(sol::min_explicit_args(^^lab::AllDef<>) == 0);
static_assert(sol::min_explicit_args(^^lab::AllDef<int, 'x'>) == 0);
static_assert(sol::min_explicit_args(^^lab::AllDef<int, 'y'>) == 2);
static_assert(sol::min_explicit_args(^^lab::AllDef<char>) == 1);
static_assert(sol::min_explicit_args(^^lab::Holder::inner) == 2);
static_assert(sol::min_explicit_args(^^lab::Pack<int, char>) == 2);
static_assert(sol::min_explicit_args(^^lab::Pack<>) == 0);
static_assert(sol::min_explicit_args(^^std::vector<int>) == 1);
static_assert(sol::min_explicit_args(^^std::map<int, char, std::greater<int>>) == 3);
static_assert(sol::min_explicit_args(^^std::array<int, 3>) == 2);

// template_kind
static_assert(sol::template_kind(^^lab::Box) == "class template");
static_assert(sol::template_kind(^^lab::zero) == "function template");
static_assert(sol::template_kind(^^lab::rank) == "variable template");
static_assert(sol::template_kind(^^lab::BoxOf) == "alias template");
static_assert(sol::template_kind(^^lab::Integral) == "concept");
static_assert(sol::template_kind(^^lab::Box<int>) == "not a template");
static_assert(sol::template_kind(^^lab::twice) == "not a template");
static_assert(sol::template_kind(^^std::vector) == "class template");

// array_type
static_assert(sol::array_type(^^int, 3) == ^^std::array<int, 3>);
static_assert(sol::array_type(^^lab::IntBox, 0) == ^^std::array<lab::Box<int>, 0>);
static_assert(std::is_same_v<typename [:sol::array_type(^^lab::Holder::plain, sizeof(lab::Pt)):], std::array<long, sizeof(lab::Pt)>>);

// rebind_t
static_assert(std::is_same_v<sol::rebind_t<^^lab::Box<int>, ^^char>, lab::Box<char>>);
static_assert(std::is_same_v<sol::rebind_t<^^std::array<int, 3>, ^^lab::Pt, reflect_constant(std::size_t{7})>, std::array<lab::Pt, 7>>);
static_assert(std::is_same_v<sol::rebind_t<^^lab::Hosts<lab::Pack, std::array>, ^^std::tuple, ^^lab::Buf>, lab::Hosts<std::tuple, lab::Buf>>);
static_assert(std::is_same_v<sol::rebind_t<^^lab::BoxOf<int>, ^^lab::IntBox>, lab::Box<lab::Box<int>>>);
static_assert(std::is_same_v<sol::rebind_t<^^lab::Holder::inner, ^^short>, lab::Buf<short, 4, lab::Box<short>>>);
static_assert(std::is_same_v<sol::rebind_t<^^lab::MixT, ^^char, reflect_constant(1), ^^lab::Box, reflect_object(lab::gobj), reflect_constant(lab::Pt{3, 4}), ^^lab::twice>,
                             lab::Mix<char, 1, lab::Box, lab::gobj, lab::Pt{3, 4}, lab::twice>>);
static_assert(std::is_same_v<sol::rebind_t<^^lab::Pack<int, char>>, lab::Pack<>>);

// instantiable
static_assert(sol::instantiable<^^lab::Box, ^^int>);
static_assert(!sol::instantiable<^^lab::Box>);
static_assert(!sol::instantiable<^^lab::Box, ^^int, ^^int>);
static_assert(!sol::instantiable<^^lab::Box, reflect_constant(1)>);
static_assert(!sol::instantiable<^^lab::Box, ^^lab::Box>);
static_assert(sol::instantiable<^^lab::Buf, ^^int> && sol::instantiable<^^lab::Buf, ^^int, reflect_constant(2)>);
static_assert(!sol::instantiable<^^lab::Buf, ^^int, ^^int>);
static_assert(sol::instantiable<^^lab::AllDef>);
static_assert(sol::instantiable<^^lab::Small, ^^char> && !sol::instantiable<^^lab::Small, ^^double>);
static_assert(sol::instantiable<^^lab::Hosts, ^^lab::Pack, ^^std::array> && !sol::instantiable<^^lab::Hosts, ^^lab::Pack, ^^lab::Pack>);
static_assert(sol::instantiable<^^lab::ElemOf, ^^std::vector<int>> && !sol::instantiable<^^lab::ElemOf, ^^int>);
static_assert(sol::instantiable<^^lab::rank, ^^int> && !sol::instantiable<^^lab::rank, reflect_constant(3)>);
static_assert(sol::instantiable<^^std::array, ^^int, reflect_constant(3)> && !sol::instantiable<^^std::array, ^^int>);

// typelists
using sol::typelist;
static_assert(std::is_same_v<sol::unique_t<typelist<int, char, int, lab::IntBox, lab::Box<int>, char, long>>, typelist<int, char, lab::Box<int>, long>>);
static_assert(std::is_same_v<sol::unique_t<std::tuple<>>, std::tuple<>>);
static_assert(std::is_same_v<sol::unique_t<lab::Pack<lab::Pt, lab::Pt>>, lab::Pack<lab::Pt>>);
static_assert(std::is_same_v<sol::sort_by_size_t<typelist<lab::A8, lab::B4, lab::A1, lab::A4, lab::B1, char>>, typelist<lab::A1, lab::B1, char, lab::B4, lab::A4, lab::A8>>);
static_assert(std::is_same_v<sol::sort_by_size_t<std::tuple<lab::B4, lab::A4, lab::B1, lab::A1>>, std::tuple<lab::B1, lab::A1, lab::B4, lab::A4>>);
static_assert(std::is_same_v<sol::filter_t<typelist<char, double, short, lab::A1, lab::A8>, ^^lab::is_small>, typelist<char, short, lab::A1>>);
static_assert(std::is_same_v<sol::filter_t<std::tuple<char, double, short, lab::A1, unsigned>, ^^lab::Integral>, std::tuple<char, short, unsigned>>);
static_assert(std::is_same_v<sol::filter_t<lab::Pack<double>, ^^lab::Integral>, lab::Pack<>>);
static_assert(std::is_same_v<sol::filter_t<lab::Pack<float, int>, ^^std::is_floating_point_v>, lab::Pack<float>>);
static_assert(std::is_same_v<sol::positions_t<typelist<char, double, short, lab::A1, unsigned>, ^^lab::Integral>, std::index_sequence<0, 2, 4>>);
static_assert(std::is_same_v<sol::positions_t<std::tuple<double, lab::A1>, ^^lab::is_small>, std::index_sequence<1>>);
static_assert(std::is_same_v<sol::positions_t<std::tuple<double>, ^^lab::is_small>, std::index_sequence<>>);
static_assert(std::is_same_v<sol::concat_into_t<^^std::variant, std::tuple<int, char>>, std::variant<int, char>>);
static_assert(std::is_same_v<sol::concat_into_t<^^sol::typelist, std::tuple<int, char>, lab::Pack<>, typelist<lab::Pt>, std::pair<int, long>>, typelist<int, char, lab::Pt, int, long>>);
static_assert(std::is_same_v<sol::concat_into_t<^^lab::Pack>, lab::Pack<>>);

int main() {
    sol::rebind_t<^^std::vector<int>, ^^double> v{1.5, 2.5};
    assert(v.size() == 2 && v[1] == 2.5);
    sol::concat_into_t<^^std::variant, std::tuple<int>, sol::typelist<const char*>> var = "x";
    assert(var.index() == 1);
    typename [:sol::array_type(^^int, 3):] arr{1, 2, 3};
    assert(arr.size() == 3 && arr[2] == 3);
    std::puts("PASS");
}
