#include <meta>
#include <cstdio>
int main() { constexpr bool same = ^^int == ^^long; std::printf("%d", same); }
