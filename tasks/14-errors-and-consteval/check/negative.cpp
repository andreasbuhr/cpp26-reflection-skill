// each CASE must compile as is, and must be rejected when BREAK is defined
#include "solution.hpp"

#if CASE == 1
constexpr int ballast_tanks =
#ifdef BREAK
    3;
#else
    4;
#endif
consteval { sol::require(ballast_tanks % 2 == 0, "ballast tank count must be even"); }
struct Hull {
    int ribs;
    consteval { sol::require(ballast_tanks % 2 == 0, "ballast tank count must be even"); }
};
#endif

#if CASE == 2
struct Mooring {
    int length;
#ifdef BREAK
    const char* bollard;
#else
    char bollard[8];
#endif
    double load;
#ifdef BREAK
private:
    Mooring* chain = nullptr;
#endif
};
consteval { sol::require_no_raw_pointers(^^Mooring); }
#endif

#if CASE == 3
struct Hatch {
    int width = 2;
#ifdef BREAK
    void (*hinge)() = nullptr;
#else
    int hinge = 0;
#endif
};
sol::checked<Hatch> hatch;
int use = hatch.width + sizeof(hatch.hinge);
#endif
