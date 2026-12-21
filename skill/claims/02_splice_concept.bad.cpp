// expect: error
#include <meta>
#include <concepts>
constexpr std::meta::info C = ^^std::integral;
static_assert(template [:C:]<int>);
