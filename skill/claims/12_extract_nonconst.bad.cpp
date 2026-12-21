// expect: error
#include <meta>
int g = 1;
consteval bool probe() { try { (void)extract<int>(^^g); return true; } catch (std::meta::exception&) { return false; } }
static_assert(!probe());
