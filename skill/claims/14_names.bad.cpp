// expect: has_ellipsis_parameter
#include <meta>
void v(int, ...);
static_assert(std::meta::has_ellipsis_parameter(^^v));
