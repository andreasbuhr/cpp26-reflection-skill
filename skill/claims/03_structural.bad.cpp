// expect: reflect_constant failed|not a structural|not structural
#include <meta>
#include <string_view>
#include <vector>
struct S { int alpha; };
struct Row { const char* name; };
consteval std::vector<Row> rows() {
    return {{identifier_of(^^S::alpha).data()}};
}
constexpr auto r = std::define_static_array(rows());
