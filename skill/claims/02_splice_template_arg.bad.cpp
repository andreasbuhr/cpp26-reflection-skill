// expect: unparenthesized splice
#include <meta>
#include <array>
constexpr std::meta::info T = ^^int, N = std::meta::reflect_constant(3);
std::array<[:T:], [:N:]> a;
