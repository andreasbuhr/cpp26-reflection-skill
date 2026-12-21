// expect: is not a member of 'std::meta'
#include <meta>
constexpr const char* s = std::meta::define_static_string("x");
