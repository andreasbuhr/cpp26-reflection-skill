// expect: consteval-only
#include <meta>
#include <cstdio>
int main() { std::printf("%d", ^^int == ^^long); }
