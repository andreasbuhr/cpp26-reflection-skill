#include "solution.hpp"
#include "attrs.hpp"
#include <cassert>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
using namespace std::meta;
using namespace std::string_view_literals;

namespace zoo {
// annotation types the solution has never seen
struct label {
    const char* text;
    int weight;
    consteval label(std::string_view s, int w) : text(std::define_static_string(s)), weight(w) {}
};
struct code {
    char c[4];
    constexpr bool operator==(const code&) const = default;
};
enum class stage { alpha, beta, stable };
enum flavour { sweet = 4, sour = 9 };
template <class T, int N> struct version {};
struct marker {};

struct [[=attrs::doc{"a habitat"}, =marker{}]] Habitat {
    [[=attrs::rename{"n"}, =label{"first", 3}, =label{"second", 5}]] int count = 0;
    [[=1, =1, =2, =1L, =marker{}, =marker{}, =stage::beta, =stage::beta, =code{"abc"}, =code{"abc"}, =code{"abd"}]] int packed = 0;
    [[=attrs::tagged<7>{}, =version<int, 2>{}, =sour, =stage::stable]] int tagged_one = 0;
    [[=attrs::rename{"same"}, =attrs::rename{"same"}, =attrs::rename{"other"}]] int twice = 0;
    int plain = 0;
};
using Home [[=attrs::doc{"alias doc"}, =5]] = Habitat;
using Home2 = Home;
using Number [[=attrs::unit::seconds]] = int;

template <int N> struct Slot {
    [[=attrs::tagged<N>{}, =N, =N * 2]] int value = 0;
};

enum class [[=attrs::doc{"colours"}]] Colour {
    crimson [[=attrs::rename{"red"}, =attrs::doc{"warm"}]],
    teal,
    navy [[=attrs::doc{"cold"}]] = 10,
};

[[=attrs::doc{"mixes"}, =stage::alpha]]
int mix([[=attrs::doc{"left side"}]] int lhs, int mid, [[=attrs::doc{"nameless"}]] long, [[=attrs::unit::kilograms, =attrs::doc{"heavy"}]] double mass);

namespace [[=attrs::doc{"inner ns"}]] inner {}
[[=attrs::doc{"a global"}, =attrs::unit::meters]] inline int global_var = 0;

// --- serialization / validation types
struct [[=attrs::skip{}]] Secret { int code = 1; };
using Opaque [[=attrs::skip{}]] = int;
struct Visible { int v = 4; };
using Shown [[=attrs::skip{}]] = Visible;

struct Origin {
    [[=attrs::rename{"id"}, =attrs::doc{"identity"}]] unsigned id = 7;
    [[=attrs::skip{}]] int scratch = 0;
};
struct Stamp {
    [[=attrs::doc{"epoch"}]] long when = 12;
};
struct Hidden { int h = 1; };
struct Animal : [[=attrs::rename{"origin"}, =attrs::doc{"where from"}]] Origin, Stamp, [[=attrs::skip{}]] Hidden {
    [[=attrs::rename{"species"}]] std::string name;
    [[=attrs::range{0, 40}, =attrs::doc{"in years"}]] long age = 0;
    bool tame = false;
    [[=attrs::skip{}]] int cache = 99;
    Colour colour = Colour::teal;
    [[=attrs::rename{"pos"}]] Visible where;
    Secret secret;
    Shown shown;
    Opaque opaque = 3;
    [[=attrs::range{-1.5, 1.5}, =attrs::skip{}, =attrs::range{-1, 0}]] double bias = 0;  // validated although skipped
    [[=attrs::range<short>{2, 4}]] char grade = 3;
    signed char tiny = -2;
};

class Vault {
    [[=attrs::rename{"k"}, =attrs::range{10, 20}, =attrs::doc{"the key"}]] int key_;
    [[=attrs::skip{}]] int junk_ = 0;
    Colour tint_;

public:
    constexpr Vault(int k, Colour c) : key_(k), tint_(c) {}
};
}  // namespace zoo

// --- annotation_count: the entity's own annotations only
static_assert(sol::annotation_count(^^zoo::Habitat) == 2);
static_assert(sol::annotation_count(^^zoo::Habitat::count) == 3);
static_assert(sol::annotation_count(^^zoo::Habitat::packed) == 11);
static_assert(sol::annotation_count(^^zoo::Habitat::plain) == 0);
static_assert(sol::annotation_count(^^zoo::Home) == 2);
static_assert(sol::annotation_count(^^zoo::Home2) == 0);
static_assert(sol::annotation_count(dealias(^^zoo::Home2)) == 2);
static_assert(sol::annotation_count(^^zoo::Number) == 1 && sol::annotation_count(^^int) == 0);
static_assert(sol::annotation_count(^^zoo::Slot<4>::value) == 3);
static_assert(sol::annotation_count(^^zoo::Colour::crimson) == 2 && sol::annotation_count(^^zoo::Colour::teal) == 0);
static_assert(sol::annotation_count(^^zoo::mix) == 2);
static_assert(sol::annotation_count(parameters_of(^^zoo::mix)[3]) == 2);
static_assert(sol::annotation_count(^^zoo::inner) == 1 && sol::annotation_count(^^zoo::global_var) == 2);
static_assert(sol::annotation_count(bases_of(^^zoo::Animal, access_context::unchecked())[0]) == 2);
static_assert(sol::annotation_count(bases_of(^^zoo::Animal, access_context::unchecked())[1]) == 0);

// --- annotation_types: cv-unqualified, in order
static_assert(sol::annotation_types(^^zoo::Habitat::tagged_one) ==
              std::vector<info>{^^attrs::tagged<7>, ^^zoo::version<int, 2>, ^^zoo::flavour, ^^zoo::stage});
static_assert(sol::annotation_types(^^zoo::Habitat) == std::vector<info>{^^attrs::doc, ^^zoo::marker});
static_assert(sol::annotation_types(^^zoo::Slot<1>::value) == std::vector<info>{^^attrs::tagged<1>, ^^int, ^^int});
static_assert(sol::annotation_types(^^zoo::Habitat::plain).empty());
static_assert(sol::annotation_types(^^zoo::Animal::grade) == std::vector<info>{^^attrs::range<short>});
static_assert(sol::annotation_types(^^zoo::Animal::bias) == std::vector<info>{^^attrs::range<double>, ^^attrs::skip, ^^attrs::range<int>});

// --- has_annotation
static_assert(sol::has_annotation<zoo::marker>(^^zoo::Habitat) && !sol::has_annotation<zoo::marker>(^^zoo::Habitat::count));
static_assert(sol::has_annotation<int>(^^zoo::Habitat::packed) && sol::has_annotation<long>(^^zoo::Habitat::packed));
static_assert(!sol::has_annotation<short>(^^zoo::Habitat::packed) && !sol::has_annotation<unsigned>(^^zoo::Habitat::packed));
static_assert(sol::has_annotation<zoo::flavour>(^^zoo::Habitat::tagged_one));
static_assert(sol::has_annotation<attrs::tagged<7>>(^^zoo::Habitat::tagged_one));
static_assert(!sol::has_annotation<attrs::tagged<8>>(^^zoo::Habitat::tagged_one));
static_assert(sol::has_annotation<int>(^^zoo::Home) && !sol::has_annotation<zoo::marker>(^^zoo::Home));
static_assert(sol::has_annotation<attrs::skip>(^^zoo::Shown) && !sol::has_annotation<attrs::skip>(^^zoo::Visible));
static_assert(sol::has_annotation<attrs::skip>(bases_of(^^zoo::Animal, access_context::unchecked())[2]));
static_assert(!sol::has_annotation<attrs::skip>(^^zoo::Hidden));

// --- has_annotation_of_template
static_assert(sol::has_annotation_of_template(^^zoo::Habitat::tagged_one, ^^attrs::tagged));
static_assert(sol::has_annotation_of_template(^^zoo::Habitat::tagged_one, ^^zoo::version));
static_assert(!sol::has_annotation_of_template(^^zoo::Habitat::tagged_one, ^^attrs::range));
static_assert(!sol::has_annotation_of_template(^^zoo::Habitat::packed, ^^attrs::tagged));
static_assert(!sol::has_annotation_of_template(^^zoo::Habitat::plain, ^^attrs::tagged));
static_assert(sol::has_annotation_of_template(^^zoo::Slot<9>::value, ^^attrs::tagged));
static_assert(sol::has_annotation_of_template(^^zoo::Animal::age, ^^attrs::range));

// --- first_annotation / all_annotations
static_assert(sol::first_annotation<zoo::label>(^^zoo::Habitat::count).has_value());
static_assert(sol::first_annotation<zoo::label>(^^zoo::Habitat::count)->text == "first"sv);
static_assert(sol::first_annotation<zoo::label>(^^zoo::Habitat::count)->weight == 3);
static_assert(!sol::first_annotation<zoo::label>(^^zoo::Habitat::packed).has_value());
static_assert(sol::first_annotation<long>(^^zoo::Habitat::packed) == std::optional<long>{1});
static_assert(sol::first_annotation<zoo::code>(^^zoo::Habitat::packed)->c[2] == 'c');
static_assert(sol::first_annotation<zoo::flavour>(^^zoo::Habitat::tagged_one) == std::optional{zoo::sour});
static_assert(sol::first_annotation<attrs::rename>(^^zoo::Colour::crimson)->name == "red"sv);
static_assert(sol::first_annotation<attrs::unit>(^^zoo::Number) == std::optional{attrs::unit::seconds});
static_assert(!sol::first_annotation<attrs::unit>(^^int).has_value());
static_assert(sol::first_annotation<int>(^^zoo::Slot<21>::value) == std::optional{21});
static_assert(std::is_same_v<decltype(sol::first_annotation<zoo::stage>(^^zoo::mix)), std::optional<zoo::stage>>);
static_assert(sol::first_annotation<zoo::stage>(^^zoo::mix) == std::optional{zoo::stage::alpha});

static_assert(sol::all_annotations<int>(^^zoo::Habitat::packed) == std::vector<int>{1, 1, 2});
static_assert(sol::all_annotations<int>(^^zoo::Slot<6>::value) == std::vector<int>{6, 12});
static_assert(sol::all_annotations<zoo::stage>(^^zoo::Habitat::packed) == std::vector{zoo::stage::beta, zoo::stage::beta});
static_assert(sol::all_annotations<zoo::code>(^^zoo::Habitat::packed) ==
              std::vector<zoo::code>{{"abc"}, {"abc"}, {"abd"}});
static_assert(sol::all_annotations<zoo::label>(^^zoo::Habitat::count).size() == 2);
static_assert(sol::all_annotations<zoo::label>(^^zoo::Habitat::count)[1].text == "second"sv);
static_assert(sol::all_annotations<zoo::label>(^^zoo::Habitat::count)[1].weight == 5);
static_assert(sol::all_annotations<zoo::marker>(^^zoo::Habitat::count).empty());
static_assert(sol::all_annotations<attrs::range<int>>(^^zoo::Animal::bias).size() == 1);
static_assert(sol::all_annotations<attrs::range<double>>(^^zoo::Animal::bias)[0].max == 1.5);

// --- distinct_annotation_count
static_assert(sol::distinct_annotation_count(^^zoo::Habitat::packed) == 7);  // 1, 2, 1L, marker, beta, abc, abd
static_assert(sol::distinct_annotation_count(^^zoo::Habitat::twice) == 2);
static_assert(sol::distinct_annotation_count(^^zoo::Habitat::count) == 3);
static_assert(sol::distinct_annotation_count(^^zoo::Habitat::plain) == 0);
static_assert(sol::distinct_annotation_count(^^zoo::Slot<0>::value) == 2);  // tagged<0>, 0, 0
static_assert(sol::distinct_annotation_count(^^zoo::Slot<3>::value) == 3);

// --- enum_annotation_name
static_assert(sol::enum_annotation_name<zoo::stage>(^^zoo::Habitat::packed) == "beta");
static_assert(sol::enum_annotation_name<zoo::stage>(^^zoo::Habitat::tagged_one) == "stable");
static_assert(sol::enum_annotation_name<zoo::flavour>(^^zoo::Habitat::tagged_one) == "sour");
static_assert(sol::enum_annotation_name<zoo::flavour>(^^zoo::Habitat::packed) == "");
static_assert(sol::enum_annotation_name<attrs::unit>(^^zoo::Number) == "seconds");
static_assert(sol::enum_annotation_name<attrs::unit>(parameters_of(^^zoo::mix)[3]) == "kilograms");
static_assert(sol::enum_annotation_name<attrs::unit>(^^zoo::global_var) == "meters");
static_assert(sol::enum_annotation_name<zoo::stage>(^^zoo::mix) == "alpha");

// --- doc_of
static_assert(sol::doc_of(^^zoo::Habitat) == "a habitat");
static_assert(sol::doc_of(^^zoo::Home) == "alias doc");
static_assert(sol::doc_of(^^zoo::Home2) == "");
static_assert(sol::doc_of(^^zoo::Habitat::count) == "");
static_assert(sol::doc_of(^^zoo::Colour) == "colours" && sol::doc_of(^^zoo::Colour::navy) == "cold");
static_assert(sol::doc_of(^^zoo::mix) == "mixes" && sol::doc_of(parameters_of(^^zoo::mix)[0]) == "left side");
static_assert(sol::doc_of(^^zoo::inner) == "inner ns" && sol::doc_of(^^zoo::global_var) == "a global");
static_assert(sol::doc_of(bases_of(^^zoo::Animal, access_context::unchecked())[0]) == "where from");
static_assert(sol::doc_of(^^zoo::Origin) == "");

// --- docs
using doc_list = std::vector<std::pair<std::string_view, std::string_view>>;
static_assert(sol::docs(^^zoo::Colour) == doc_list{{"crimson", "warm"}, {"navy", "cold"}});
static_assert(sol::docs(^^zoo::mix) == doc_list{{"lhs", "left side"}, {"", "nameless"}, {"mass", "heavy"}});
static_assert(sol::docs(^^zoo::Animal) == doc_list{{"Origin", "where from"}, {"age", "in years"}});
static_assert(sol::docs(^^zoo::Origin) == doc_list{{"id", "identity"}});
static_assert(sol::docs(^^zoo::Vault) == doc_list{{"key_", "the key"}});
static_assert(sol::docs(^^zoo::Habitat).empty());
static_assert(sol::docs(^^zoo::Home2).empty());
namespace zoo {
using Beast [[=attrs::doc{"unused"}]] = Animal;
using Paint = Colour;
}
static_assert(sol::docs(^^zoo::Beast) == doc_list{{"Origin", "where from"}, {"age", "in years"}});
static_assert(sol::docs(^^zoo::Paint).size() == 2);

// --- validate
constexpr zoo::Animal good{{}, {}, {}, "cat", 3, true, 99, zoo::Colour::navy, {}, {}, {}, 3, -0.5, 4, -2};
static_assert(sol::validate(good).empty());
constexpr zoo::Animal bad{{}, {}, {}, "owl", 41, true, 99, zoo::Colour::navy, {}, {}, {}, 3, 0.5, 5, -2};
static_assert(sol::validate(bad) == std::vector<std::string_view>{"age", "bias", "grade"});
constexpr zoo::Animal low{{}, {}, {}, "bat", -1, true, 0, zoo::Colour::navy, {}, {}, {}, 3, -1.25, 1, -2};
static_assert(sol::validate(low) == std::vector<std::string_view>{"age", "bias", "grade"});
constexpr zoo::Animal edge{{}, {}, {}, "eel", 40, true, 0, zoo::Colour::navy, {}, {}, {}, 3, 1.25, 2, -2};
static_assert(sol::validate(edge) == std::vector<std::string_view>{"bias"});
static_assert(sol::validate(zoo::Vault{15, zoo::Colour::teal}).empty());
static_assert(sol::validate(zoo::Vault{21, zoo::Colour::teal}) == std::vector<std::string_view>{"key_"});
static_assert(sol::validate(zoo::Habitat{}).empty());

int main() {
    zoo::Animal a{{}, {}, {}, "red panda", 6, true, 99, zoo::Colour::crimson, {8}, {}, {5}, 3, 0.0, 3, -2};
    a.id = 42;
    std::string s = sol::serialize(a);
    const char* expect =
        "origin={id=42;};Stamp={when=12;};species=red panda;age=6;tame=true;colour=red;pos={v=8;};"
        "shown={v=5;};opaque=3;grade=3;tiny=-2;";
    if (s != expect) {
        std::printf("FAIL serialize(Animal)\n got: %s\nwant: %s\n", s.c_str(), expect);
        return 1;
    }
    a.colour = zoo::Colour::navy;
    a.tame = false;
    assert(sol::serialize(a).find("tame=false;colour=navy;") != std::string::npos);
    a.colour = static_cast<zoo::Colour>(77);
    assert(sol::serialize(a).find("colour=77;") != std::string::npos);
    assert(sol::serialize(zoo::Vault{11, zoo::Colour::teal}) == "k=11;tint_=teal;");
    assert(sol::serialize(zoo::Origin{}) == "id=7;");
    assert(sol::serialize(zoo::Habitat{4, 5, 6, 7, 8}) == "n=4;packed=5;tagged_one=6;same=7;plain=8;");
    assert(sol::serialize(zoo::Secret{}) == "code=1;");
    assert(sol::serialize(zoo::Hidden{}) == "h=1;");
    // validate also works at run time
    a.age = 400;
    auto v = sol::validate(a);
    assert(v.size() == 1 && v[0] == "age");
    std::puts("PASS");
}
