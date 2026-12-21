#include <meta>
#include <array>
#include <concepts>
#include <vector>
constexpr std::meta::info T = ^^int, N = std::meta::reflect_constant(3);
std::array<typename [:T:], ([:N:])> a;
template <template <class...> class C> struct holder {};
// concept and template template argument through substitute
static_assert([:substitute(^^std::integral, {^^int}):]);
using H = [:substitute(^^holder, {^^std::vector}):];
