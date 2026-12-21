// expect: operator new
#include <meta>
struct S { int a; };
constexpr auto v = nonstatic_data_members_of(^^S, std::meta::access_context::unchecked());
