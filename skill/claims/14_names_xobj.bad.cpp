// expect: is_explicit_object_member_function
#include <meta>
struct D { void f(this D&); };
static_assert(std::meta::is_explicit_object_member_function(^^D::f));
