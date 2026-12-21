#include <meta>
struct W {
    static constexpr std::meta::info direct = std::meta::current_class();
    static constexpr std::meta::info lam = [] consteval { return std::meta::current_class(); }();
};
static_assert(W::direct == (^^W) && W::lam != (^^W) && parent_of(W::lam) == (^^W));
