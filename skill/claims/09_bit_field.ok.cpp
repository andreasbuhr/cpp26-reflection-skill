#include <meta>
struct S { unsigned level : 4 = 2; int plain = 1; };
template <std::meta::info M> void bump(S& s) {
    if constexpr (is_bit_field(M)) { auto copy = s.[:M:]; ++copy; s.[:M:] = copy; }
    else { auto& x = s.[:M:]; ++x; }
}
int main() { S s; bump<^^S::level>(s); bump<^^S::plain>(s); return s.level == 3 && s.plain == 2 ? 0 : 1; }
