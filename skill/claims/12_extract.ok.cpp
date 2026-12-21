#include <meta>
enum class E { a = 1 };
struct C { int m; };
static_assert(extract<E>(^^E::a) == E::a);
static_assert(extract<int C::*>(^^C::m) == &C::m);
