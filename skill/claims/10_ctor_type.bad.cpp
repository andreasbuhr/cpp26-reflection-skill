// expect: uncaught exception
#include <meta>
struct S { S(int); };
consteval std::meta::info ctor() {
    for (auto m : members_of(^^S, std::meta::access_context::unchecked()))
        if (is_constructor(m) && !is_special_member_function(m)) return m;
    return {};
}
constexpr auto t = type_of(ctor());
