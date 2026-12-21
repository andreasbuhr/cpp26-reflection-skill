// cli.hpp - annotations for declarative command line specs (given, do not modify).
//
// A command line is described by a plain struct; its data members are the options:
//
//   enum class Level { debug, info, [[=cli::name{"warn"}]] warning };
//
//   struct [[=cli::name{"serve"}, =cli::help{"Serve files over HTTP"}]] Serve {
//       [[=cli::help{"more output"}, =cli::short_name{'v'}, =cli::count]]      int verbose = 0;
//       [[=cli::help{"port to listen on"}, =cli::env{"SERVE_PORT"},
//         =cli::range{1, 65535}]]                                              std::uint16_t port = 8080;
//       [[=cli::name{"log-level"}]]                                            Level level = Level::info;
//       [[=cli::positional, =cli::help{"directory to serve"}]]                 std::string root;
//   };
#pragma once
#include <meta>
#include <string_view>

namespace cli {

// One line of documentation: for an option (on a data member) or for a program / sub-command (on a class).
struct help {
    const char* text;  // null-terminated, static storage
    consteval help(std::string_view s) : text(std::define_static_string(s)) {}
};

// Replaces the name that would be derived from the declaration: of an option (on a data member),
// of a value (on an enumerator), of a program / sub-command (on a class).
struct name {
    const char* text;  // null-terminated, static storage
    consteval name(std::string_view s) : text(std::define_static_string(s)) {}
};

// One-letter form of an option: `-v`.
struct short_name {
    char letter;
};

// The option can also be given through this environment variable.
struct env {
    const char* variable;  // null-terminated, static storage
    consteval env(std::string_view s) : variable(std::define_static_string(s)) {}
};

// On a data member of class type (a group of options): text put in front of the names of its options.
struct prefix {
    const char* text;  // null-terminated, static storage
    consteval prefix(std::string_view s) : text(std::define_static_string(s)) {}
};

// Inclusive bounds for a numeric value: `cli::range{1, 65535}` is a range<int>, `cli::range{0.0, 1.0}` a range<double>.
template <class T>
struct range {
    T min, max;
};

// Markers, used as `[[=cli::positional]]`, `[[=cli::required]]`, `[[=cli::count]]`.
struct positional_t {};
struct required_t {};
struct count_t {};
inline constexpr positional_t positional{};  // given by position instead of by name
inline constexpr required_t required{};      // must be given
inline constexpr count_t count{};            // integer option that counts its occurrences: -vvv

}  // namespace cli
