#include <meta>
#include <algorithm>
#include <array>
#include <ranges>
#include <string_view>
#include <vector>
struct S { int alpha; int beta; };
struct Row { const char* name; };
consteval std::vector<Row> rows() {
    std::vector<Row> v;
    for (auto m : nonstatic_data_members_of(^^S, std::meta::access_context::unchecked()))
        v.push_back({std::define_static_string(identifier_of(m))});
    return v;
}
constexpr auto r = std::define_static_array(rows());
consteval std::vector<std::string_view> names() { return {"a", "b"}; }
constexpr auto a = [] { std::array<std::string_view, names().size()> a; std::ranges::copy(names(), a.begin()); return a; }();
int main() { return r.size() == 2 && a[1] == "b" && std::string_view(r[1].name) == "beta" ? 0 : 1; }
