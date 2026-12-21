// expect: uncaught exception
#include <meta>
struct S { int a; void f(); };
consteval int count() {
    int n = 0;
    template for (constexpr auto m : std::define_static_array(members_of(^^S, std::meta::access_context::unchecked()))) {
        if (is_function(m)) { constexpr auto r = return_type_of(m); n += r == ^^void; }
    }
    return n;
}
static_assert(count() >= 1);
