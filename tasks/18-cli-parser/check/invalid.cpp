#include "solution.hpp"
#include <span>
#include <string>
#include <string_view>

namespace broken {
struct Inner {
    [[=cli::short_name{'x'}]] int one = 0;
};
struct Spec {
    [[=cli::prefix{"first-"}]] Inner inner;
    [[=cli::short_name{'x'}]] bool second_one = false;
    [[=cli::positional]] std::string file;
    [[=cli::name{"first-one"}]] int clash = 0;
};
}  // namespace broken

static_assert(!sol::valid<broken::Spec> && sol::problems<broken::Spec>.size() == 2);
static_assert(sol::problems<broken::Spec>[0] == "duplicate short name '-x' for '--second-one'");
static_assert(sol::problems<broken::Spec>[1] == "duplicate option '--first-one'");
static_assert(sol::option_names<broken::Spec>.size() == 4);

#ifdef USE_PARSE
bool run(std::span<const std::string_view> args) { return sol::parse<broken::Spec>(args).has_value(); }
#endif
#ifdef USE_USAGE
constexpr std::string_view text = sol::usage<broken::Spec>;
#endif
int main() {}
