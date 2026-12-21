// expect: views
#include <meta>
#include <vector>
struct S { int a; };
consteval auto n() { return nonstatic_data_members_of(^^S, std::meta::access_context::unchecked()) | std::views::transform(std::meta::identifier_of); }
