#include "solution.hpp"
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace app {
enum class Format { text, json, yaml_block [[=cli::name{"yaml"}]] };
enum Color { never, always, automatic [[=cli::name{"auto"}]] };
using Jobs = int;

struct Logging {
    [[=cli::short_name{'v'}, =cli::count, =cli::help{"increase verbosity"}]] unsigned char verbosity = 1;
    [[=cli::name{"file"}, =cli::env{"T18_LOG_FILE"}]] std::optional<std::string> log_file;
};
struct Tuning {
    [[=cli::range{0.25, 4.0}, =cli::help{"zoom factor"}]] double zoom = 1.0;
    [[=cli::range{-5, 5}, =cli::short_name{'n'}]] std::int8_t nice = 0;
    [[=cli::range{0, 1}]] std::vector<float> weights;
    std::uint64_t max_bytes = 18446744073709551615ull;
};
struct Common {
    [[=cli::short_name{'q'}, =cli::help{"no output"}]] bool quiet = false;
    [[=cli::prefix{"log-"}]] Logging logging;
};
struct [[=cli::help{"Convert documents between formats"}]] Convert : Common {
    [[=cli::short_name{'f'}, =cli::help{"output format"}]] Format format = Format::yaml_block;
    Color color = automatic;
    [[=cli::short_name{'j'}, =cli::env{"T18_JOBS"}, =cli::range{1, 64}, =cli::help{"worker threads"}]] Jobs jobs = 4;
    [[=cli::required, =cli::short_name{'o'}, =cli::help{"where to write"}]] std::string output;
    [[=cli::short_name{'D'}, =cli::name{"define"}]] std::vector<std::string> defines;
    [[=cli::prefix{"tune-"}]] Tuning tuning;
    std::optional<std::int64_t> seed;
    float scale = 1.5f;
    [[=cli::env{"T18_DRY"}, =cli::name{"dry"}]] bool dry_run = false;
    short level = -1;
    [[=cli::positional, =cli::help{"input file"}]] std::string input;
    [[=cli::positional]] std::string title = "untitled";
    [[=cli::positional]] std::optional<Format> input_format;
    [[=cli::positional, =cli::help{"page numbers"}]] std::vector<std::uint16_t> pages;
};

struct [[=cli::help{"Add files to the index"}]] Add {
    [[=cli::short_name{'f'}]] bool force = false;
    [[=cli::positional, =cli::required]] std::vector<std::string> paths;
};
struct [[=cli::name{"rm"}, =cli::help{"Remove files"}]] Remove {
    [[=cli::short_name{'r'}]] bool recursive = false;
    [[=cli::positional]] std::string path;
};
struct [[=cli::name{"add"}]] RemoteAdd {
    [[=cli::positional]] std::string name;
    [[=cli::positional]] std::string url;
};
struct [[=cli::name{"show"}]] RemoteShow {
    [[=cli::positional]] std::optional<std::string> name;
};
struct [[=cli::help{"Manage remotes"}]] Remote {
    [[=cli::short_name{'v'}]] bool verbose = false;
    std::variant<RemoteAdd, RemoteShow> action;
};
struct Status {};
struct Vcs {
    [[=cli::short_name{'C'}, =cli::help{"run as if started in DIR"}]] std::string dir = ".";
    [[=cli::env{"T18_PAGER"}, =cli::required]] std::string pager;
    std::variant<std::monostate, Add, Remove, Remote, Status> command;
    bool bare = false;
};
struct Wrapper {
    std::variant<Add, Status> cmd;
};
struct Outer {
    [[=cli::prefix{"w-"}]] Wrapper w;
    bool z = false;
};
struct Flags {
    [[=cli::short_name{'a'}]] bool all = false;
    [[=cli::short_name{'1'}, =cli::count]] long long ones = 10;
};

// ---- typed ranges, bit-fields, class templates as group / base / sub-command
constexpr cli::range<long long> wide_range{-1, 1'000'000'000'000};
struct Limits {
    [[=cli::range{0.1f, 0.9f}]] float ratio = 0.5f;
    [[=cli::range{0u, 4000000000u}]] std::uint64_t quota = 1;
    [[=wide_range]] std::optional<long long> offset;
    [[=cli::range<short>{-2, 2}]] std::vector<int> steps;
    unsigned level : 4 = 2;
    bool fast : 1 = false;
    [[=cli::count, =cli::short_name{'x'}]] unsigned extra : 3 = 0;
    static constexpr int revision = 7;
};
template <class V> struct Window {
    [[=cli::help{"lower bound"}]] V lo{};
    [[=cli::name{"hi"}]] V upper = V{};
    static inline int instances = 0;
};
template <class Derived> struct Tagged {
    [[=cli::short_name{'t'}]] std::vector<std::string> tags;
};
template <int N> struct [[=cli::help{"Run in batches"}]] Batch {
    [[=cli::positional]] int count = N;
    unsigned parallel : 5 = N;
};
struct [[=cli::name{"run"}]] Job : Tagged<Job> {
    [[=cli::prefix{"limit-"}]] Limits limits;
    [[=cli::prefix{"rows-"}]] Window<long> rows;
    [[=cli::prefix{"kind-"}]] Window<Format> kind;
    std::variant<std::monostate, Batch<4>, Status> command;
};

// ---- invalid specs
union Raw { int i; float f; };
struct Group { int g = 0; };
struct Bad1 {
    int alpha = 0;
    [[=cli::name{"alpha"}]] std::string other;
    [[=cli::short_name{'a'}]] bool first = false;
    [[=cli::short_name{'a'}, =cli::count]] bool second = false;
    [[=cli::short_name{'-'}]] bool dash = false;
    [[=cli::short_name{'-'}, =cli::name{"alpha"}]] int again = 0;
    [[=cli::count]] std::vector<int> counts;
    [[=cli::count, =cli::range{1, 2}]] std::string text;
    [[=cli::range{0.0, 1.0}]] std::optional<Format> fmt;
    [[=cli::range{1, 2}]] std::optional<int> fine;
    char ch = 'x';
    const char* ptr = nullptr;
    std::optional<bool> maybe;
    std::vector<std::vector<int>> nested;
    std::optional<Group> opt_group;
    int array[2] = {};
    std::variant<int, Group> mixed;
    std::variant<std::monostate> nothing;
    Raw raw{};
    [[=cli::name{"alpha"}, =cli::short_name{'a'}, =cli::count]] long double big = 0;
    wchar_t wide = 0;
    [[=cli::positional]] std::vector<int> many;
    [[=cli::positional]] int after = 0;
    [[=cli::positional]] std::vector<int> more;
};
struct Bad2 : Group {
    [[=cli::positional]] std::optional<int> a;
    [[=cli::positional]] int b = 3;
    [[=cli::positional]] int c;
    [[=cli::positional, =cli::required]] std::vector<int> d;
    [[=cli::positional, =cli::required]] std::optional<int> e;
    std::variant<Add, Remove> c1;
    std::variant<std::monostate, Status> c2;
    [[=cli::prefix{"g-"}]] Group grp;
    [[=cli::name{"g"}]] float dup = 0;
    int g_g = 0;
};
}  // namespace app

template <class R> constexpr bool list_is(const R& got, std::initializer_list<std::string_view> want) {
    if (got.size() != want.size()) return false;
    std::size_t i = 0;
    for (std::string_view w : want)
        if (got[i++] != w) return false;
    return true;
}

// ============================================================ problems / valid / option_names
static_assert(std::is_same_v<decltype(sol::problems<app::Bad1>), const std::span<const std::string_view>>);
static_assert(std::is_same_v<decltype(sol::option_names<app::Add>), const std::span<const std::string_view>>);
static_assert(std::is_same_v<decltype(sol::usage<app::Add>), const std::string_view>);
static_assert(sol::valid<app::Convert> && sol::problems<app::Convert>.empty());
static_assert(sol::valid<app::Vcs> && sol::valid<app::Add> && sol::valid<app::Remove> && sol::valid<app::Remote>);
static_assert(sol::valid<app::Status> && sol::valid<app::Outer> && sol::valid<app::Flags> && sol::valid<app::Group>);
static_assert(sol::valid<app::RemoteAdd> && sol::valid<app::RemoteShow> && sol::valid<app::Tuning>);

static_assert(!sol::valid<app::Bad1>);
static_assert(list_is(sol::problems<app::Bad1>, {
    "duplicate option '--alpha'",
    "duplicate short name '-a' for '--second'",
    "count on non-integer option '--second'",
    "invalid short name for '--dash'",
    "duplicate option '--alpha'",
    "invalid short name for '--alpha'",
    "duplicate short name '--' for '--alpha'",
    "count on non-integer option '--counts'",
    "count on non-integer option '--text'",
    "range on non-numeric option '--text'",
    "range on non-numeric option '--fmt'",
    "unsupported type for member 'ch'",
    "unsupported type for member 'ptr'",
    "unsupported type for member 'maybe'",
    "unsupported type for member 'nested'",
    "unsupported type for member 'opt_group'",
    "unsupported type for member 'array'",
    "unsupported type for member 'mixed'",
    "unsupported type for member 'nothing'",
    "unsupported type for member 'raw'",
    "unsupported type for member 'big'",
    "unsupported type for member 'wide'",
    "positional '<after>' after variadic '<many>'",
    "positional '<more>' after variadic '<many>'"}));
static_assert(list_is(sol::option_names<app::Bad1>, {
    "--alpha", "--alpha", "--first", "--second", "--dash", "--alpha", "--counts", "--text", "--fmt", "--fine",
    "<many>", "<after>", "<more>"}));

static_assert(!sol::valid<app::Bad2>);
static_assert(list_is(sol::problems<app::Bad2>, {
    "positional '<a>' in a spec with sub-commands",
    "positional '<b>' in a spec with sub-commands",
    "required positional '<c>' after optional '<a>'",
    "positional '<c>' in a spec with sub-commands",
    "required positional '<d>' after optional '<a>'",
    "positional '<d>' in a spec with sub-commands",
    "positional '<e>' after variadic '<d>'",
    "required positional '<e>' after optional '<a>'",
    "positional '<e>' in a spec with sub-commands",
    "more than one sub-command member",
    "duplicate option '--g'",
    "duplicate option '--g-g'"}));

static_assert(list_is(sol::option_names<app::Convert>, {
    "--quiet", "--log-verbosity", "--log-file", "--format", "--color", "--jobs", "--output", "--define",
    "--tune-zoom", "--tune-nice", "--tune-weights", "--tune-max-bytes", "--seed", "--scale", "--dry", "--level",
    "<input>", "<title>", "<input-format>", "<pages>"}));
static_assert(list_is(sol::option_names<app::Vcs>, {"--dir", "--pager", "--bare"}));
static_assert(list_is(sol::option_names<app::Outer>, {"--z"}));
static_assert(sol::option_names<app::Status>.empty() && sol::problems<app::Status>.empty());

// ============================================================ usage
static_assert(sol::usage<app::Convert> ==
R"(Convert documents between formats

Usage: convert [OPTIONS] <input> [title] [input-format] [pages]...

Arguments:
  <input>         input file
  [title]         [default: untitled]
  [input-format]
  [pages]...      page numbers

Options:
  -q, --quiet                      no output
  -v, --log-verbosity              increase verbosity
      --log-file <string>          [env: T18_LOG_FILE]
  -f, --format <text|json|yaml>    output format [default: yaml]
      --color <never|always|auto>  [default: auto]
  -j, --jobs <int>                 worker threads [default: 4] [env: T18_JOBS]
  -o, --output <string>            where to write [required]
  -D, --define <string>...
      --tune-zoom <float>          zoom factor
  -n, --tune-nice <int>            [default: 0]
      --tune-weights <float>...
      --tune-max-bytes <int>       [default: 18446744073709551615]
      --seed <int>
      --scale <float>
      --dry                        [env: T18_DRY]
      --level <int>                [default: -1]
)");
static_assert(sol::usage<app::Vcs> ==
R"(Usage: vcs [OPTIONS] [COMMAND]

Options:
  -C, --dir <string>    run as if started in DIR [default: .]
      --pager <string>  [env: T18_PAGER] [required]
      --bare

Commands:
  add     Add files to the index
  rm      Remove files
  remote  Manage remotes
  status
)");
static_assert(sol::usage<app::Remote> ==
              "Manage remotes\n\nUsage: remote [OPTIONS] <COMMAND>\n\nOptions:\n  -v, --verbose\n\nCommands:\n  add\n  show\n");
static_assert(sol::usage<app::Add> ==
              "Add files to the index\n\nUsage: add [OPTIONS] <paths>...\n\nArguments:\n  <paths>...\n\nOptions:\n  -f, --force\n");
static_assert(sol::usage<app::RemoteShow> == "Usage: show [name]\n\nArguments:\n  [name]\n");
static_assert(sol::usage<app::Status> == "Usage: status\n");
static_assert(sol::usage<app::Outer> ==
              "Usage: outer [OPTIONS] <COMMAND>\n\nOptions:\n      --z\n\nCommands:\n  add     Add files to the index\n  status\n");
static_assert(sol::usage<app::Flags> == "Usage: flags [OPTIONS]\n\nOptions:\n  -a, --all\n  -1, --ones\n");
static_assert(sol::usage<app::Tuning> ==
R"(Usage: tuning [OPTIONS]

Options:
      --zoom <float>        zoom factor
  -n, --nice <int>          [default: 0]
      --weights <float>...
      --max-bytes <int>     [default: 18446744073709551615]
)");

static_assert(sol::valid<app::Job> && sol::valid<app::Limits> && sol::valid<app::Batch<4>> && sol::valid<app::Window<int>>);
static_assert(list_is(sol::option_names<app::Job>, {
    "--tags", "--limit-ratio", "--limit-quota", "--limit-offset", "--limit-steps", "--limit-level", "--limit-fast",
    "--limit-extra", "--rows-lo", "--rows-hi", "--kind-lo", "--kind-hi"}));
static_assert(sol::usage<app::Job> ==
R"(Usage: run [OPTIONS] [COMMAND]

Options:
  -t, --tags <string>...
      --limit-ratio <float>
      --limit-quota <int>         [default: 1]
      --limit-offset <int>
      --limit-steps <int>...
      --limit-level <int>         [default: 2]
      --limit-fast
  -x, --limit-extra
      --rows-lo <int>             lower bound [default: 0]
      --rows-hi <int>             [default: 0]
      --kind-lo <text|json|yaml>  lower bound [default: text]
      --kind-hi <text|json|yaml>  [default: text]

Commands:
  batch   Run in batches
  status
)");
static_assert(sol::usage<app::Batch<16>> ==
              "Run in batches\n\nUsage: batch [OPTIONS] [count]\n\nArguments:\n  [count]  [default: 16]\n\n"
              "Options:\n      --parallel <int>  [default: 16]\n");
static_assert(sol::usage<app::Window<double>> == "Usage: window [OPTIONS]\n\nOptions:\n      --lo <float>  lower bound\n      --hi <float>\n");

// ============================================================ run time
static int fails = 0;
#define CHECK(...) \
    do { if (!(__VA_ARGS__)) { ++fails; std::cout << "FAILED line " << __LINE__ << ": " #__VA_ARGS__ "\n"; } } while (0)

template <class T> std::expected<T, std::string> P(std::initializer_list<std::string_view> a) {
    return sol::parse<T>(std::span<const std::string_view>(a.begin(), a.size()));
}
template <class T> void expect_error(int line, std::initializer_list<std::string_view> a, std::string_view want) {
    auto r = P<T>(a);
    std::string got = r ? "<no error>" : r.error();
    if (got != want) {
        ++fails;
        std::cout << "FAILED line " << line << ":\n   got: " << got << "\n  want: " << want << "\n";
    }
}
#define ERR(T, want, ...) expect_error<T>(__LINE__, {__VA_ARGS__}, want)

int main() {
    using app::Convert, app::Vcs, app::Format;
    for (const char* v : {"T18_LOG_FILE", "T18_JOBS", "T18_DRY", "T18_PAGER"}) unsetenv(v);

    // ---- defaults
    {
        auto r = P<Convert>({"-o", "out", "in"});
        CHECK(r.has_value());
        if (r) {
            CHECK(!r->quiet && r->logging.verbosity == 1 && !r->logging.log_file);
            CHECK(r->format == Format::yaml_block && r->color == app::automatic && r->jobs == 4 && r->output == "out");
            CHECK(r->defines.empty() && r->tuning.zoom == 1.0 && r->tuning.nice == 0 && r->tuning.weights.empty());
            CHECK(r->tuning.max_bytes == 18446744073709551615ull && !r->seed && r->scale == 1.5f && !r->dry_run);
            CHECK(r->level == -1 && r->input == "in" && r->title == "untitled" && !r->input_format && r->pages.empty());
        }
    }
    // ---- everything given
    {
        auto r = P<Convert>({"-qvvv", "--log-file=l.txt", "-fjson", "--color", "auto", "-j", "8", "-oout", "-Da=1", "-D",
                             "b", "--define=c", "--tune-zoom=2.5", "-n-3", "--tune-weights", "0.5", "--tune-weights=1",
                             "--tune-max-bytes", "0", "--seed=-9000000000", "--scale", "1e2", "--dry", "--level=-32768",
                             "in.md", "My Title", "text", "1", "2", "65535"});
        CHECK(r.has_value());
        if (r) {
            CHECK(r->quiet && r->logging.verbosity == 4 && r->logging.log_file == "l.txt");
            CHECK(r->format == Format::json && r->color == app::automatic && r->jobs == 8 && r->output == "out");
            CHECK(r->defines == std::vector<std::string>{"a=1", "b", "c"} && r->tuning.zoom == 2.5);
            CHECK(r->tuning.nice == -3 && r->tuning.weights == std::vector<float>{0.5f, 1.0f} && r->tuning.max_bytes == 0);
            CHECK(r->seed == -9000000000 && r->scale == 100.0f && r->dry_run && r->level == -32768);
            CHECK(r->input == "in.md" && r->title == "My Title" && r->input_format == Format::text);
            CHECK(r->pages == std::vector<std::uint16_t>{1, 2, 65535});
        }
    }
    // ---- clusters, value consumption, "--", "-"
    {
        auto r = P<Convert>({"-qvo", "out", "in"});
        CHECK(r && r->quiet && r->logging.verbosity == 2 && r->output == "out" && r->input == "in");
        r = P<Convert>({"-vqD", "x", "-o=o", "in", "--log-verbosity"});
        CHECK(r && r->quiet && r->logging.verbosity == 3 && r->defines.size() == 1 && r->output == "=o");
        r = P<Convert>({"-o", "--", "in"});
        CHECK(r && r->output == "--" && r->input == "in");
        r = P<Convert>({"--output", "-q", "-"});
        CHECK(r && r->output == "-q" && !r->quiet && r->input == "-");
        r = P<Convert>({"-o", "o", "--", "-q", "--jobs", "yaml", "7"});
        CHECK(r && !r->quiet && r->input == "-q" && r->title == "--jobs" && r->input_format == Format::yaml_block);
        CHECK(r && r->pages == std::vector<std::uint16_t>{7} && r->jobs == 4);
        ERR(Convert, "option '--tune-zoom' given more than once", "a", "-o", "o", "--tune-zoom", "4", "--tune-zoom=0.25");
        r = P<Convert>({"a", "--color=never", "b", "-o", "o", "text", "-n", "-5", "--tune-zoom", "4"});
        CHECK(r && r->input == "a" && r->title == "b" && r->color == app::never && r->tuning.nice == -5 && r->tuning.zoom == 4.0);
        r = P<Convert>({"--jobs=64", "--tune-nice=5", "--tune-weights=0", "-oo", "i", "--seed", "-1", "--scale=-0.5"});
        CHECK(r && r->jobs == 64 && r->tuning.nice == 5 && r->seed == -1 && r->scale == -0.5f);
    }
    // ---- errors
    ERR(Convert, "unknown option '--nope'", "-o", "o", "in", "--nope");
    ERR(Convert, "unknown option '--nope'", "--nope=3", "-o");
    ERR(Convert, "unknown option '--Quiet'", "--Quiet");
    ERR(Convert, "unknown option '--log_verbosity'", "--log_verbosity");
    ERR(Convert, "unknown option '--dry-run'", "--dry-run");
    ERR(Convert, "unknown option '--verbosity'", "--verbosity");
    ERR(Convert, "unknown option '--input'", "--input=x");
    ERR(Convert, "unknown option '-x'", "-qx");
    ERR(Convert, "unknown option '-='", "-q=1");
    ERR(Convert, "option '--quiet' takes no value", "--quiet=true");
    ERR(Convert, "option '--log-verbosity' takes no value", "--log-verbosity=2");
    ERR(Convert, "option '--jobs' requires a value", "-o", "o", "--jobs");
    ERR(Convert, "option '--jobs' requires a value", "-vj");
    ERR(Convert, "option '--define' requires a value", "-qD");
    ERR(Convert, "option '--quiet' given more than once", "-q", "-q");
    ERR(Convert, "option '--quiet' given more than once", "--quiet", "-vvq");
    ERR(Convert, "option '--jobs' given more than once", "-j1", "--jobs=x");
    ERR(Convert, "option '--seed' given more than once", "--seed=1", "--seed=2");
    ERR(Convert, "option '--dry' given more than once", "--dry", "--dry");
    ERR(Convert, "invalid value 'x' for '--jobs'", "-jx");
    ERR(Convert, "invalid value '' for '--jobs'", "--jobs=");
    ERR(Convert, "invalid value '+5' for '--jobs'", "--jobs", "+5");
    ERR(Convert, "invalid value '5 ' for '--jobs'", "--jobs=5 ");
    ERR(Convert, "invalid value '0x10' for '--jobs'", "--jobs=0x10");
    ERR(Convert, "invalid value '1.0' for '--jobs'", "--jobs=1.0");
    ERR(Convert, "value '65' for '--jobs' is out of range 1..64", "--jobs=65");
    ERR(Convert, "value '-1' for '--jobs' is out of range 1..64", "--jobs", "-1");
    ERR(Convert, "invalid value '200' for '--tune-nice'", "--tune-nice=200");
    ERR(Convert, "value '6' for '--tune-nice' is out of range -5..5", "-n6");
    ERR(Convert, "value '0.1' for '--tune-zoom' is out of range 0.25..4", "--tune-zoom=0.1");
    ERR(Convert, "value '1e1' for '--tune-zoom' is out of range 0.25..4", "--tune-zoom", "1e1");
    ERR(Convert, "invalid value 'abc' for '--tune-zoom'", "--tune-zoom=abc");
    ERR(Convert, "invalid value '1.5x' for '--tune-zoom'", "--tune-zoom=1.5x");
    ERR(Convert, "value '1.5' for '--tune-weights' is out of range 0..1", "--tune-weights=0.5", "--tune-weights=1.5");
    ERR(Convert, "invalid value '-1' for '--tune-max-bytes'", "--tune-max-bytes=-1");
    ERR(Convert, "invalid value '18446744073709551616' for '--tune-max-bytes'", "--tune-max-bytes=18446744073709551616");
    ERR(Convert, "invalid value '40000' for '--level'", "--level=40000");
    ERR(Convert, "invalid value 'abc' for '--seed'", "--seed", "abc");
    ERR(Convert, "invalid value 'YAML' for '--format'", "--format=YAML");
    ERR(Convert, "invalid value 'yaml_block' for '--format'", "-fyaml_block");
    ERR(Convert, "invalid value '2' for '--format'", "-f", "2");
    ERR(Convert, "invalid value 'automatic' for '--color'", "--color=automatic");
    ERR(Convert, "missing required '<input>'", "-o", "o");
    ERR(Convert, "missing required '--output'", "in");
    ERR(Convert, "missing required '--output'");
    ERR(Convert, "invalid value 'x' for '<pages>'", "-o", "o", "in", "t", "json", "7", "x");
    ERR(Convert, "invalid value '70000' for '<pages>'", "in", "t", "json", "70000");
    ERR(Convert, "invalid value 'xml' for '<input-format>'", "-o", "o", "in", "t", "xml");
    ERR(Convert, "invalid value '--' for '<pages>'", "-o", "o", "--", "-in", "--title", "text", "--", "5");
    ERR(app::Flags, "unexpected argument 'x'", "-a", "x");
    ERR(app::Flags, "unexpected argument '-'", "-");
    ERR(app::Flags, "unexpected argument '-a'", "--", "-a");
    ERR(app::Flags, "option '--all' given more than once", "-a1a");
    ERR(app::Remove, "unexpected argument 'b'", "a", "b");
    ERR(app::RemoteAdd, "missing required '<url>'", "origin");
    {
        auto f = P<app::Flags>({"-1", "-11a", "--ones"});
        CHECK(f && f->all && f->ones == 14);
        auto s = P<app::RemoteShow>({});
        CHECK(s && !s->name);
        s = P<app::RemoteShow>({"--", "--"});
        CHECK(s && s->name == "--");
    }

    // ---- environment
    {
        setenv("T18_JOBS", "16", 1);
        setenv("T18_LOG_FILE", "/var/log/x", 1);
        setenv("T18_DRY", "true", 1);
        auto r = P<Convert>({"-o", "o", "in"});
        CHECK(r && r->jobs == 16 && r->logging.log_file == "/var/log/x" && r->dry_run);
        r = P<Convert>({"-o", "o", "in", "-j2", "--log-file", "mine"});
        CHECK(r && r->jobs == 2 && r->logging.log_file == "mine" && r->dry_run);
        setenv("T18_DRY", "0", 1);
        r = P<Convert>({"-o", "o", "in"});
        CHECK(r && !r->dry_run);
        setenv("T18_DRY", "1", 1);
        r = P<Convert>({"-o", "o", "in"});
        CHECK(r && r->dry_run);
        r = P<Convert>({"-o", "o", "in", "--dry"});
        CHECK(r && r->dry_run);
        setenv("T18_DRY", "yes", 1);
        ERR(Convert, "invalid value 'yes' for '--dry'", "-o", "o", "in");
        ERR(Convert, "invalid value 'yes' for '--dry'");                      // environment before required
        ERR(Convert, "unknown option '--what'", "--what");                    // arguments before environment
        CHECK(P<Convert>({"-o", "o", "in", "--dry"}).has_value());            // not consulted when given
        setenv("T18_JOBS", "abc", 1);
        ERR(Convert, "invalid value 'abc' for '--jobs'", "-o", "o", "in");    // --jobs comes before --dry
        setenv("T18_JOBS", "100", 1);
        ERR(Convert, "value '100' for '--jobs' is out of range 1..64", "-o", "o", "in", "--dry");
        CHECK(P<Convert>({"-o", "o", "in", "--dry", "-j", "3"}).has_value());
        for (const char* v : {"T18_LOG_FILE", "T18_JOBS", "T18_DRY"}) unsetenv(v);
    }

    // ---- sub-commands
    {
        auto r = P<Vcs>({"--pager", "less", "add", "-f", "a", "b"});
        CHECK(r && r->pager == "less" && r->dir == "." && !r->bare && r->command.index() == 1);
        if (r && r->command.index() == 1) {
            const app::Add& add = std::get<app::Add>(r->command);
            CHECK(add.force && add.paths == std::vector<std::string>{"a", "b"});
        }
        r = P<Vcs>({"--pager=p"});
        CHECK(r && r->command.index() == 0);
        r = P<Vcs>({"--bare", "-C", "/repo", "--pager=p", "rm", "-r", "--", "-weird"});
        CHECK(r && r->bare && r->dir == "/repo" && r->command.index() == 2);
        if (r && r->command.index() == 2)
            CHECK(std::get<app::Remove>(r->command).recursive && std::get<app::Remove>(r->command).path == "-weird");
        r = P<Vcs>({"--pager=p", "--", "add", "x", "--", "--pager"});
        CHECK(r && r->command.index() == 1 && std::get<app::Add>(r->command).paths == std::vector<std::string>{"x", "--pager"});
        r = P<Vcs>({"--pager=p", "remote", "-v", "show"});
        CHECK(r && r->command.index() == 3);
        if (r && r->command.index() == 3) {
            const app::Remote& remote = std::get<app::Remote>(r->command);
            CHECK(remote.verbose && remote.action.index() == 1 && !std::get<app::RemoteShow>(remote.action).name);
        }
        r = P<Vcs>({"--pager=p", "remote", "add", "origin", "https://x"});
        CHECK(r && r->command.index() == 3);
        if (r && r->command.index() == 3) {
            const app::Remote& remote = std::get<app::Remote>(r->command);
            CHECK(!remote.verbose && remote.action.index() == 0 && std::get<app::RemoteAdd>(remote.action).url == "https://x");
        }
        r = P<Vcs>({"--pager=p", "status"});
        CHECK(r && r->command.index() == 4);

        ERR(Vcs, "missing required '--pager'", "add", "x");
        ERR(Vcs, "missing required '<paths>'", "add");                 // the sub-command's error comes first
        ERR(Vcs, "missing required '--pager'");
        ERR(Vcs, "missing command", "--pager=p", "remote");
        ERR(Vcs, "missing command", "--pager=p", "remote", "-v");
        ERR(Vcs, "missing required '<url>'", "--pager=p", "remote", "add", "origin");
        ERR(Vcs, "unknown command 'commit'", "--pager=p", "commit", "-m");
        ERR(Vcs, "unknown command 'Add'", "Add");
        ERR(Vcs, "unknown command 'remove'", "--pager=p", "remove");
        ERR(Vcs, "unknown command 'push'", "--pager=p", "remote", "push");
        ERR(Vcs, "unknown option '--bare'", "--pager=p", "status", "--bare");
        ERR(Vcs, "unexpected argument 'extra'", "--pager=p", "status", "extra");
        ERR(Vcs, "unexpected argument 'b'", "--pager=p", "rm", "a", "b");
        ERR(Vcs, "missing required '<path>'", "rm", "-r");
        ERR(Vcs, "option '--pager' given more than once", "--pager=p", "--pager=q", "nonsense");
        ERR(Vcs, "unknown option '-f'", "-f", "add");

        setenv("T18_PAGER", "more", 1);
        r = P<Vcs>({});
        CHECK(r && r->pager == "more" && r->command.index() == 0);
        r = P<Vcs>({"status"});
        CHECK(r && r->pager == "more" && r->command.index() == 4);
        r = P<Vcs>({"--pager", "less", "status"});
        CHECK(r && r->pager == "less");
        unsetenv("T18_PAGER");

        auto o = P<app::Outer>({"--z", "add", "p"});
        CHECK(o && o->z && o->w.cmd.index() == 0 && std::get<app::Add>(o->w.cmd).paths.size() == 1);
        o = P<app::Outer>({"status"});
        CHECK(o && !o->z && o->w.cmd.index() == 1);
        ERR(app::Outer, "missing command", "--z");
        ERR(app::Outer, "unknown option '--w-z'", "--w-z");
        ERR(app::Remote, "missing command");
    }

    // ---- typed ranges, bit-fields, class templates
    {
        using app::Job;
        auto r = P<Job>({});
        CHECK(r && r->limits.ratio == 0.5f && r->limits.quota == 1 && !r->limits.offset && r->limits.level == 2);
        CHECK(r && !r->limits.fast && r->limits.extra == 0 && r->rows.lo == 0 && r->kind.upper == Format::text);
        r = P<Job>({"--limit-ratio=0.9", "--limit-quota", "4000000000", "--limit-offset=1000000000000", "--limit-steps=-2",
                    "--limit-steps", "2", "--limit-level=15", "--limit-fast", "-xxtone", "-x", "--rows-lo=-7",
                    "--rows-hi", "9", "--kind-lo=json", "--kind-hi", "yaml", "-t", "two"});
        CHECK(r.has_value());
        if (r) {
            CHECK(r->limits.ratio == 0.9f && r->limits.quota == 4000000000u && r->limits.offset == 1000000000000);
            CHECK(r->limits.steps == std::vector<int>{-2, 2} && r->limits.level == 15 && r->limits.fast);
            CHECK(r->limits.extra == 3 && r->tags == std::vector<std::string>{"one", "two"});
            CHECK(r->rows.lo == -7 && r->rows.upper == 9 && r->kind.lo == Format::json && r->kind.upper == Format::yaml_block);
            CHECK(r->command.index() == 0);
        }
        r = P<Job>({"--limit-ratio", "0.1", "--limit-offset=-1", "--limit-quota=0", "batch", "--parallel=31", "12"});
        CHECK(r && r->limits.ratio == 0.1f && r->limits.offset == -1 && r->command.index() == 1);
        if (r && r->command.index() == 1)
            CHECK(std::get<1>(r->command).parallel == 31 && std::get<1>(r->command).count == 12);
        r = P<Job>({"batch"});
        CHECK(r && r->command.index() == 1 && std::get<1>(r->command).parallel == 4 && std::get<1>(r->command).count == 4);
        ERR(Job, "value '0.95' for '--limit-ratio' is out of range 0.1..0.9", "--limit-ratio=0.95");
        ERR(Job, "value '0' for '--limit-ratio' is out of range 0.1..0.9", "--limit-ratio", "0");
        ERR(Job, "value '4000000001' for '--limit-quota' is out of range 0..4000000000", "--limit-quota=4000000001");
        ERR(Job, "value '-2' for '--limit-offset' is out of range -1..1000000000000", "--limit-offset=-2");
        ERR(Job, "value '3' for '--limit-steps' is out of range -2..2", "--limit-steps=1", "--limit-steps=3");
        ERR(Job, "option '--limit-level' given more than once", "--limit-level=1", "--limit-level=2");
        ERR(Job, "option '--limit-fast' given more than once", "--limit-fast", "--limit-fast");
        ERR(Job, "invalid value 'x' for '--limit-level'", "--limit-level=x");
        ERR(Job, "option '--limit-extra' takes no value", "--limit-extra=2");
        ERR(Job, "invalid value 'yaml_block' for '--kind-hi'", "--kind-hi=yaml_block");
        ERR(Job, "unknown command 'batch<4>'", "batch<4>");
        ERR(Job, "invalid value 'many' for '<count>'", "batch", "many");
        auto b = P<app::Batch<16>>({"--parallel", "1"});
        CHECK(b && b->parallel == 1 && b->count == 16);
    }

    if (fails) return 1;
    std::puts("PASS");
}
