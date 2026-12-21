#include <meta>
struct B {}; struct D : B { void f(this D&); void g(); };
void v(int, ...);
static_assert(is_vararg_function(^^v));
static_assert(std::meta::access_context::unchecked().via(^^D).designating_class() == (^^D));
static_assert(is_explicit_object_parameter(parameters_of(^^D::f)[0]) && parameters_of(^^D::g).empty());
