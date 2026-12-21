// expect: cannot bind bit-field
#include <meta>
struct S { unsigned level : 4 = 2; };
template <std::meta::info M> void bump(S& s) { auto& x = s.[:M:]; ++x; }
int main() { S s; bump<^^S::level>(s); }
