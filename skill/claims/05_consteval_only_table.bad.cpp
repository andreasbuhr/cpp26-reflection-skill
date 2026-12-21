// expect: consteval-only
#include <meta>
#include <array>
struct S { int a; };
struct Row { std::meta::info m; bool opt; };
constexpr std::array<Row, 1> rows = {{{^^S::a, true}}};
int main(int c, char**) { return rows[c - 1].opt; }
