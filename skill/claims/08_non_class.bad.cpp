// expect: not a complete class type
#include <meta>
static_assert(bases_of(^^double, std::meta::access_context::unchecked()).empty());
