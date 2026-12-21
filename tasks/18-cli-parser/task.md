# Task: a declarative command-line parser

`cli.hpp` (given, do not modify) defines a few annotation types. With them a command line is
described by a plain struct — a *spec* — whose data members are the options:

```cpp
enum class Level { debug, info, warning [[=cli::name{"warn"}]] };

struct Net {
    std::string host = "localhost";
    [[=cli::range{1, 65535}]] std::uint16_t port = 8080;
};

struct [[=cli::name{"serve"}, =cli::help{"Serve files over HTTP"}]] Serve {
    [[=cli::help{"more output"}, =cli::short_name{'v'}, =cli::count]]  int verbose = 0;
    [[=cli::name{"log-level"}, =cli::env{"SERVE_LOG"}]]                Level level = Level::info;
    [[=cli::short_name{'I'}, =cli::help{"extra include directory"}]]   std::vector<std::string> include_dirs;
    [[=cli::prefix{"net-"}]]                                           Net net;
    [[=cli::positional, =cli::help{"directory to serve"}]]             std::string root;
    [[=cli::positional]]                                               std::optional<int> depth;
};
```

Write `solution.hpp` (it includes `cli.hpp`, otherwise standard library only), everything in
`namespace sol`, implemented with C++26 reflection: no macros, no per-spec hand-written code.
A hidden test uses its own specs and enumerations.

```cpp
namespace sol {
template <class T> constexpr std::span<const std::string_view> problems;      // compile-time validation
template <class T> constexpr bool valid;                                      // problems<T>.empty()
template <class T> constexpr std::span<const std::string_view> option_names;
template <class T> constexpr std::string_view usage;                          // help text
template <class T> std::expected<T, std::string> parse(std::span<const std::string_view> args);  // run time
}
```

The first four are usable in `static_assert`.

## 1. Specs, entries, options

A spec is a non-union class type `T` whose non-static data members are all public and which can be
created with `T{}`. Its **entries** are found by walking its non-static data members: first those of
each direct base class (bases in declaration order, each base walked the same way), then its own
members in declaration order. Specs, their bases and groups may be specializations of class
templates. Static data members play no role. What a member contributes depends on its type (type
aliases are looked through; members are never cv-qualified; a member may be a bit-field, such as
`unsigned level : 4 = 2;`, and is then an option like any other member of its type — the test only
gives it values that fit):

| member type | contributes |
|---|---|
| `bool` | an option that is a **flag** |
| a *value type* `V` | an option that is **single** |
| `std::optional<V>` | an option that is **optional** |
| `std::vector<V>` | an option that is a **list** |
| `std::variant<A1, ..., An>` or `std::variant<std::monostate, A1, ..., An>`, `n >= 1`, every `Ai` a non-union class type other than `std::monostate` | a **sub-command entry**; the `Ai` are specs themselves. With `std::monostate` the sub-command is *optional*. |
| any other non-union class type (not `std::string`, not a specialization of `std::optional`, `std::vector`, `std::variant`; other standard library classes do not occur) | nothing itself; it is a **group**: the entries of that class are inserted at this position (recursively). Entries that come from a group or a base class are entries of `T` like all others — also a sub-command entry. |
| anything else | an **unsupported entry** |

*Value types*: the integer types `signed char`, `unsigned char`, `short`, `unsigned short`, `int`,
`unsigned`, `long`, `unsigned long`, `long long`, `unsigned long long` (so also `std::int8_t`,
`std::uint16_t`, `std::size_t`, ... but not `bool`, not `char` or any other character type), the
floating-point types `float` and `double`, `std::string`, and enumeration types.

Every **option** has

* a **name**: the text of the `cli::name` annotation of the member if it has one, otherwise the
  member's identifier with every `_` replaced by `-`; in front of it the prefixes of all groups the
  member is nested in, outermost first (also in front of a `cli::name` text, also for positional
  options). The prefix of a group is the text of the `cli::prefix` annotation on the group member
  (no annotation: no prefix).
* it is **positional** if the member has `cli::positional` (never used on `bool` members or together
  with `cli::count` or `cli::short_name`), otherwise **named**;
* a **display**: `--name` if named, `<name>` if positional;
* optionally a **short letter** (`cli::short_name`, named options only);
* it is a **counter** if it is a named single option of integer type with `cli::count`;
* it is **required** if the member has `cli::required`, or if it is a positional single option whose
  member declaration has no default member initializer;
* optionally an **environment variable** (`cli::env`; only used on named flags, single and optional
  options that are not counters), a **range** (`cli::range<X>`; `X` can be any integer or
  floating-point type other than `bool` and the character types, and need not be the value type of
  the option; never used on flags or counters) and a **help text** (`cli::help`).

The **value name** of an enumerator is the text of its `cli::name` annotation if it has one,
otherwise its identifier. The **command name** of a class is the text of its `cli::name` annotation
(unchanged) if it has one; otherwise its identifier — for a specialization of a class template: the
identifier of the template — with the ASCII upper-case letters converted to lower case and nothing
else changed (`Run_It` and `Run_It<4>` are `run_it`). Its help text is that of its `cli::help`
annotation.

In the example the options are `--verbose` (counter, `-v`), `--log-level`, `--include-dirs`
(list, `-I`), `--net-host`, `--net-port`, `<root>` (required) and `<depth>`.

## 2. `problems<T>`, `valid<T>`, `option_names<T>`

`problems<T>` can be evaluated for **every** non-union class type `T` with public data members and
never fails to compile. It lists the problems found when going through the entries in order; for
one entry the applicable lines of this table are reported from top to bottom:

| condition | text |
|---|---|
| unsupported entry (nothing else is reported for it, and it is ignored by all other rules) | `unsupported type for member 'ID'` — `ID` is the member's identifier |
| a sub-command entry that is not the first sub-command entry | `more than one sub-command member` |
| a named option with the same name as an earlier named option | `duplicate option '--NAME'` |
| a short letter that is not an ASCII letter or digit | `invalid short name for 'DISPLAY'` |
| a short letter equal to the short letter of an earlier option | `duplicate short name '-C' for 'DISPLAY'` |
| `cli::count` on an option that is not a single option of integer type | `count on non-integer option 'DISPLAY'` |
| `cli::range` on an option whose value type `V` is not an integer or floating-point type | `range on non-numeric option 'DISPLAY'` |
| a positional option after a positional list option | `positional 'DISPLAY' after variadic 'OTHER'` — `OTHER` is the display of the first positional list option |
| a required positional option after a positional option that is neither required nor a list | `required positional 'DISPLAY' after optional 'OTHER'` — `OTHER` is the display of the first such option |
| a positional option when the spec has a sub-command entry anywhere | `positional 'DISPLAY' in a spec with sub-commands` |

"Earlier"/"after" refer to the order of the entries; an invalid short letter is still a short
letter for the next row. The alternatives of a sub-command entry are not looked into (they are specs
with their own `problems`; in the test they are always valid).

`option_names<T>` holds the displays of all options of `T` in entry order.

**Everything below is only used with valid specs.** Using `usage<T>` or `parse<T>` with a spec that
has problems must be a compile-time error, and the compiler's error output must contain the text
`invalid cli spec: ` immediately followed by the first problem, e.g.
`invalid cli spec: duplicate option '--port'`.

## 3. `usage<T>`

The text consists of these parts, each line terminated by `\n`:

1. if `T` has a help text: that text, then an empty line;
2. the line `Usage: ` + command name of `T`, then ` [OPTIONS]` if there is at least one named
   option, then ` TOKEN` for every positional option in order, then ` <COMMAND>` if `T` has a
   (non-optional) sub-command entry or ` [COMMAND]` if it has an optional one.
   `TOKEN` is `<name>` for a required positional and `[name]` otherwise, followed by `...` if it is
   a list;
3. if there are positional options: an empty line, the line `Arguments:`, and one row per
   positional option with `LEFT` = its `TOKEN`;
4. if there are named options: an empty line, the line `Options:`, and one row per named option.
   `LEFT` is `-c, ` (with its short letter) or four spaces if it has none, then the display, then
   nothing for flags and counters, ` <TYPE>` for single and optional options, ` <TYPE>...` for lists.
   `TYPE` is `int` for integer types, `float` for floating-point types, `string` for `std::string`,
   and for an enumeration its value names joined by `|`;
5. if there is a sub-command entry: an empty line, the line `Commands:`, and one row per
   alternative `Ai` with `LEFT` = its command name and its help text as description.

A row is two spaces, `LEFT`, then — only if the description is not empty — spaces up to the width
of the longest `LEFT` of that section plus two, and the description. The description of an option
consists of these parts, in this order, joined by single spaces (absent parts are left out):

* its help text;
* `[default: X]` if the option is single, not a counter, not of floating-point type, and its member
  declaration has a default member initializer. `X` is the value that member has in `T{}`: an
  integer in decimal, a string as it is, an enumeration value as its value name;
* `[env: VARIABLE]`;
* `[required]` for a required named option.

For the example:

```
Serve files over HTTP

Usage: serve [OPTIONS] <root> [depth]

Arguments:
  <root>   directory to serve
  [depth]

Options:
  -v, --verbose                      more output
      --log-level <debug|info|warn>  [default: info] [env: SERVE_LOG]
  -I, --include-dirs <string>...     extra include directory
      --net-host <string>            [default: localhost]
      --net-port <int>               [default: 8080]
```

## 4. `parse<T>(args)`

`args` are the arguments without the program name. The result starts as `T{}`; every option is
initially *not given*. The arguments are handled from left to right. The **first error** ends
parsing and is returned as `std::unexpected(message)`.

For each argument `a`:

1. If `a` is exactly `--` and no `--` was seen before: it is dropped, and all later arguments are
   plain arguments (rule 4) whatever they look like.
2. Otherwise, if `a` starts with `--`: let `NAME` be the text after `--` up to (not including) the
   first `=`, or all of it without `=`. If no named option is called `NAME`: error
   `unknown option '--NAME'`. For a flag or counter: with `=`, error
   `option '--NAME' takes no value`; otherwise it *occurs*. For any other option the value text is
   the text after the first `=`; without `=` it is the next argument, which is consumed whatever it
   looks like; if there is none: error `option '--NAME' requires a value`. The value text is
   *assigned* to the option.
3. Otherwise, if `a` starts with `-` and is longer than one character: its remaining characters are
   handled one by one as short letters. No named option with that letter: error
   `unknown option '-C'`. A flag or counter *occurs*, and the next character follows. For any other
   option the value text is the rest of `a` after that letter if this is not empty, otherwise the
   next argument (consumed whatever it looks like), otherwise error
   `option 'DISPLAY' requires a value`; the value text is *assigned*, and `a` is finished.
4. Otherwise `a` is a plain argument.
   * If `T` has a sub-command entry: `a` must be the command name of one of the alternatives
     (otherwise error `unknown command 'a'`). All arguments after `a` are parsed as the arguments of
     that alternative `Ai`, exactly as by `parse<Ai>`. If that fails, its error is the error of this
     parse; otherwise the member is set to the result. No arguments remain.
   * Otherwise the positional options are filled in entry order: the value text `a` is *assigned*
     to the first positional option that is not yet given — except that a positional list option,
     once it has been reached, also gets all further plain arguments. If no positional option is
     left: error `unexpected argument 'a'`.

An option that **occurs**: a flag that is already given is the error
`option 'DISPLAY' given more than once`; otherwise it becomes `true`. A counter is incremented by one
(any number of times, starting from the value in `T{}`). The option is now given.

A value text `v` **assigned** to an option: if the option is not a list and already given: error
`option 'DISPLAY' given more than once`. Then `v` is converted to the value type `V`:

* integer types: decimal digits, for signed types optionally preceded by `-`; nothing else, and the
  value must be representable in `V`;
* floating-point types: the whole of `v` must be a number as `std::from_chars` accepts it;
* `std::string`: `v` itself;
* enumerations: the enumerator whose value name is `v`.

If that is not possible: error `invalid value 'v' for 'DISPLAY'`. If the option has a range and the
converted value is (mathematically) less than `min` or greater than `max`: error
`value 'v' for 'DISPLAY' is out of range MIN..MAX`, each bound printed with `std::format("{}", bound)`
for the bound as it is in the annotation, i.e. with its type `X`: `1..65535` for
`cli::range{1, 65535}`, `0.5..2` for `cli::range{0.5, 2.0}`, `0.1..0.9` for `cli::range{0.1f, 0.9f}`.
Otherwise the value is stored — a single option becomes the value, an optional option holds it, a
list gets it appended — and the option is given.

When no arguments remain (also after a sub-command has been parsed):

1. Every option, in entry order, that is not given and has an environment variable that is set
   (`std::getenv`): its content is used as if given on the command line. For a flag, `1` or `true`
   make it `true`, `0` or `false` make it `false`, anything else is the error
   `invalid value 'v' for 'DISPLAY'`; for other options the content is the value text that is
   *assigned*. The option is then given.
2. The first option in entry order that is required but not given: error `missing required 'DISPLAY'`.
3. If `T` has a non-optional sub-command entry and no command was parsed: error `missing command`.

Examples for the spec above (assuming `SERVE_LOG` is not set):

```cpp
// {"-vv", "--net-port=99", "-Ia", "-I", "b", "www", "3"}
//      -> verbose 2, net.port 99, include_dirs {"a","b"}, root "www", depth 3
// {"--log-level", "warn", "--", "-x"}   -> level Level::warning, root "-x"
// {"www", "--net-port", "0"}            -> error "value '0' for '--net-port' is out of range 1..65535"
// {"-v", "--log-level=loud", "www"}     -> error "invalid value 'loud' for '--log-level'"
// {"-vI"}                               -> error "option '--include-dirs' requires a value"
// {"www", "1", "2"}                     -> error "unexpected argument '2'"
// {}                                    -> error "missing required '<root>'"
```
