#include <meta>
struct S { int a; };
constexpr auto v = std::define_static_array(nonstatic_data_members_of(^^S, std::meta::access_context::unchecked()));
static_assert(v.size() == 1 && nonstatic_data_members_of(^^S, std::meta::access_context::unchecked()).size() == 1);
