#include <meta>
struct S { S(int); };
consteval std::meta::info ctor() {
    for (auto m : members_of(^^S, std::meta::access_context::unchecked()))
        if (is_constructor(m) && !is_special_member_function(m)) return m;
    return {};
}
static_assert(parameters_of(ctor()).size() == 1 && type_of(parameters_of(ctor())[0]) == (^^int));
