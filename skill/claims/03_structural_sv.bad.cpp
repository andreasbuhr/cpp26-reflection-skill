// expect: reflect_constant failed|not a structural|not structural|error
#include <meta>
#include <string_view>
#include <vector>
consteval std::vector<std::string_view> names() { return {"a", "b"}; }
constexpr auto r = std::define_static_array(names());
