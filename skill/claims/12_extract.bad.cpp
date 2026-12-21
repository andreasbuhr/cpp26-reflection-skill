// expect: uncaught exception|cannot be extracted
#include <meta>
enum class E { a = 1 };
constexpr int i = extract<int>(^^E::a);
