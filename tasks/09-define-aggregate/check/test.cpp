#include "solution.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std::meta;

namespace game {
struct Particle {
    float px, py;
    std::string tag;
    const char* label;
    unsigned id;
};
struct Stats { long hits; double ratio; };
struct Clash { int extra; double ratio; };
struct Tiny { char c; short s; int i; };
struct Nothing {};
struct Other {};
struct Wire {
    char kind;
    unsigned lo : 3;
    unsigned : 6;
    unsigned hi : 9;
    unsigned : 0;
    unsigned tail : 2;
    alignas(16) short wide;
    int& ref;
    double grid[3];
  private:
    long hidden;
    unsigned char last;
};
struct Limb { bool bent; alignas(8) char joint; };
}  // namespace game

constexpr access_context ctx = access_context::unchecked();
consteval std::size_t n_fields(info c) { return nonstatic_data_members_of(c, ctx).size(); }
consteval bool has_field(info c, std::size_t i, std::string_view name, info type) {
    auto f = nonstatic_data_members_of(c, ctx);
    return i < f.size() && has_identifier(f[i]) && identifier_of(f[i]) == name && dealias(type_of(f[i])) == dealias(type);
}
consteval std::size_t bit_pos(info m) { return static_cast<std::size_t>(offset_of(m).total_bits()); }
// same number of members (unnamed bit-fields included), same names, types, positions, widths, alignments
consteval bool same_layout(info a, info b) {
    auto keep = [](info c) {
        std::vector<info> v;
        for (info m : members_of(c, ctx))
            if (is_nonstatic_data_member(m) || is_bit_field(m)) v.push_back(m);
        return v;
    };
    std::vector<info> x = keep(a), y = keep(b);
    if (x.size() != y.size() || size_of(a) != size_of(b) || alignment_of(a) != alignment_of(b)) return false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        if (has_identifier(x[i]) != has_identifier(y[i])) return false;
        if (has_identifier(x[i]) && identifier_of(x[i]) != identifier_of(y[i])) return false;
        if (type_of(x[i]) != type_of(y[i]) || offset_of(x[i]) != offset_of(y[i])) return false;
        if (is_bit_field(x[i]) != is_bit_field(y[i]) || bit_size_of(x[i]) != bit_size_of(y[i])) return false;
        if (!is_bit_field(x[i]) && alignment_of(x[i]) != alignment_of(y[i])) return false;
    }
    return true;
}

// ---------------------------------------------------------------- soa
using PSoa = sol::soa<game::Particle>;
static_assert(std::is_same_v<decltype(std::declval<PSoa&>().px), std::vector<float>>);
static_assert(std::is_same_v<decltype(std::declval<PSoa&>().tag), std::vector<std::string>>);
static_assert(std::is_same_v<decltype(std::declval<PSoa&>().label), std::vector<const char*>>);
static_assert(std::is_same_v<decltype(std::declval<sol::soa<game::Stats>&>().ratio), std::vector<double>>);
static_assert(std::is_default_constructible_v<PSoa>);
constexpr bool soa_works() {
    sol::soa<game::Stats> s;
    if (s.size() != 0) return false;
    s.push_back({1, 0.5});
    s.push_back({2, 1.5});
    s.push_back({3, 2.5});
    game::Stats g = s.get(1);
    s.hits[2] = 30;
    return s.size() == 3 && s.hits.size() == 3 && s.ratio[2] == 2.5 && g.hits == 2 && g.ratio == 1.5 && s.get(2).hits == 30;
}
static_assert(soa_works());

// ---------------------------------------------------------------- record / union_of
static_assert(n_fields(^^sol::record<int, char>) == 2);
static_assert(has_field(^^sol::record<int, char>, 0, "_0", ^^int) && has_field(^^sol::record<int, char>, 1, "_1", ^^char));
static_assert(std::is_aggregate_v<sol::record<int, char>> && !std::is_union_v<sol::record<int, char>>);
static_assert(std::is_same_v<sol::record<int, char>, sol::record<int, char>>);
static_assert(!std::is_same_v<sol::record<int, char>, sol::record<int, long>>);
static_assert(n_fields(^^sol::record<>) == 0 && std::is_empty_v<sol::record<>>);
using Wide = sol::record<int, int, int, int, int, int, int, int, int, int, char, std::string>;
static_assert(has_field(^^Wide, 10, "_10", ^^char) && has_field(^^Wide, 11, "_11", ^^std::string));
constexpr sol::record<const char*, double, game::Tiny> rec{"hi", 2.5, {'c', 2, 3}};
static_assert(rec._1 == 2.5 && rec._2.i == 3 && rec._0[1] == 'i');
static_assert(has_field(^^sol::record<int&, const long>, 0, "_0", ^^int&) && has_field(^^sol::record<int&, const long>, 1, "_1", ^^const long));

using U3 = sol::union_of<int, double, game::Tiny>;
static_assert(std::is_union_v<U3> && n_fields(^^U3) == 3);
static_assert(has_field(^^U3, 0, "_0", ^^int) && has_field(^^U3, 2, "_2", ^^game::Tiny));
static_assert(sizeof(U3) == sizeof(double) && alignof(U3) == alignof(double));
constexpr U3 u3{._1 = 4.25};
static_assert(u3._1 == 4.25);
static_assert(std::is_union_v<sol::union_of<char, std::string>> && sizeof(sol::union_of<char, std::string>) == sizeof(std::string));
static_assert(!std::is_same_v<sol::union_of<int, char>, sol::union_of<char, int>>);

// ---------------------------------------------------------------- make_struct
using Row = sol::make_struct<sol::field<"id", int>, sol::field<"name", std::string>, sol::field<"score", double>>;
static_assert(std::is_aggregate_v<Row> && std::is_class_v<Row> && n_fields(^^Row) == 3);
static_assert(has_field(^^Row, 0, "id", ^^int) && has_field(^^Row, 1, "name", ^^std::string) && has_field(^^Row, 2, "score", ^^double));
static_assert(std::is_same_v<Row, sol::make_struct<sol::field<"id", int>, sol::field<"name", std::string>, sol::field<"score", double>>>);
static_assert(!std::is_same_v<Row, sol::make_struct<sol::field<"idx", int>, sol::field<"name", std::string>, sol::field<"score", double>>>);
static_assert(has_field(^^sol::make_struct<sol::field<"a_rather_long_member_name_1", game::Tiny*>>, 0, "a_rather_long_member_name_1", ^^game::Tiny*));
static_assert(n_fields(^^sol::make_struct<>) == 0);
static_assert(n_fields(^^sol::union_of<>) == 0 && std::is_union_v<sol::union_of<>>);

// ---------------------------------------------------------------- bit_record / packed_flags
using Reg = sol::bit_record<sol::bits<"mode", 3>, sol::pad<5>, sol::bits<"count", 12>, sol::bits<"on", 1>>;
static_assert(n_fields(^^Reg) == 3 && sizeof(Reg) == sizeof(unsigned));
static_assert(is_bit_field(^^Reg::mode) && is_bit_field(^^Reg::count) && is_bit_field(^^Reg::on));
static_assert(type_of(^^Reg::mode) == (^^unsigned) && type_of(^^Reg::count) == (^^unsigned));
static_assert(bit_size_of(^^Reg::mode) == 3 && bit_size_of(^^Reg::count) == 12 && bit_size_of(^^Reg::on) == 1);
static_assert(bit_pos(^^Reg::mode) == 0 && bit_pos(^^Reg::count) == 8 && bit_pos(^^Reg::on) == 20);
using Split = sol::bit_record<sol::bits<"a", 4>, sol::pad<0>, sol::bits<"b", 4>, sol::pad<7>, sol::pad<2>, sol::bits<"c", 30>>;
static_assert(n_fields(^^Split) == 3 && sizeof(Split) == 3 * sizeof(unsigned));
static_assert(bit_pos(^^Split::a) == 0 && bit_pos(^^Split::b) == 8 * sizeof(unsigned) && bit_pos(^^Split::c) == 16 * sizeof(unsigned));
using Perm = sol::packed_flags<"read", "write", "exec", "sticky">;
static_assert(n_fields(^^Perm) == 4 && sizeof(Perm) == sizeof(unsigned));
static_assert(is_bit_field(^^Perm::read) && bit_size_of(^^Perm::sticky) == 1 && type_of(^^Perm::exec) == (^^unsigned));
static_assert(bit_pos(^^Perm::read) == 0 && bit_pos(^^Perm::write) == 1 && bit_pos(^^Perm::exec) == 2 && bit_pos(^^Perm::sticky) == 3);
static_assert(n_fields(^^sol::packed_flags<>) == 0 && n_fields(^^sol::bit_record<>) == 0);
static_assert(members_of(^^Perm, ctx).size() == members_of(^^sol::bit_record<sol::bits<"read", 1>, sol::bits<"write", 1>, sol::bits<"exec", 1>, sol::bits<"sticky", 1>>, ctx).size());

// ---------------------------------------------------------------- optionalized
using OP = sol::optionalized<game::Particle>;
static_assert(n_fields(^^OP) == 5 && std::is_aggregate_v<OP>);
static_assert(has_field(^^OP, 0, "px", ^^std::optional<float>) && has_field(^^OP, 2, "tag", ^^std::optional<std::string>));
static_assert(has_field(^^OP, 3, "label", ^^std::optional<const char*>) && has_field(^^OP, 4, "id", ^^std::optional<unsigned>));
constexpr sol::optionalized<game::Stats> ostats{.ratio = 0.25};
static_assert(!ostats.hits && ostats.ratio && *ostats.ratio == 0.25);

// ---------------------------------------------------------------- over_aligned
using TA = sol::over_aligned<game::Tiny, 32>;
static_assert(alignof(TA) == 32 && sizeof(TA) == 96 && n_fields(^^TA) == 3);
static_assert(has_field(^^TA, 0, "c", ^^char) && has_field(^^TA, 1, "s", ^^short) && has_field(^^TA, 2, "i", ^^int));
static_assert(alignment_of(^^TA::c) == 32 && alignment_of(^^TA::s) == 32 && alignment_of(^^TA::i) == 32);
static_assert(offset_of(^^TA::s).bytes == 32 && offset_of(^^TA::i).bytes == 64);
static_assert(alignof(sol::over_aligned<game::Stats, 8>) == 8 && sizeof(sol::over_aligned<game::Stats, 8>) == 16);
static_assert(!std::is_same_v<sol::over_aligned<game::Tiny, 16>, TA> && alignof(sol::over_aligned<game::Tiny, 16>) == 16);

// ---------------------------------------------------------------- compressed_pair
static_assert(sizeof(sol::compressed_pair<game::Nothing, int>) == sizeof(int));
static_assert(sizeof(sol::compressed_pair<double, game::Nothing>) == sizeof(double));
static_assert(sizeof(sol::compressed_pair<game::Nothing, game::Other>) == 1);
static_assert(sizeof(sol::compressed_pair<char, int>) == 2 * sizeof(int));
static_assert(has_field(^^sol::compressed_pair<game::Nothing, int>, 0, "first", ^^game::Nothing));
static_assert(has_field(^^sol::compressed_pair<game::Nothing, int>, 1, "second", ^^int));
static_assert(n_fields(^^sol::compressed_pair<game::Nothing, int>) == 2);
constexpr sol::compressed_pair<game::Nothing, int> cp{.second = 9};
static_assert(cp.second == 9);

// ---------------------------------------------------------------- renamed
using RN = sol::renamed<game::Stats, "m_", "_v2">;
static_assert(n_fields(^^RN) == 2 && has_field(^^RN, 0, "m_hits_v2", ^^long) && has_field(^^RN, 1, "m_ratio_v2", ^^double));
constexpr RN rn{.m_hits_v2 = 4, .m_ratio_v2 = 0.5};
static_assert(rn.m_hits_v2 == 4);
using RN2 = sol::renamed<game::Particle, "", "_">;
static_assert(n_fields(^^RN2) == 5 && has_field(^^RN2, 2, "tag_", ^^std::string) && has_field(^^RN2, 3, "label_", ^^const char*));
static_assert(has_field(^^sol::renamed<game::Tiny, "tiny_", "">, 1, "tiny_s", ^^short));
static_assert(same_layout(^^sol::renamed<game::Tiny, "", "">, ^^game::Tiny));

// ---------------------------------------------------------------- can_merge / merged
static_assert(sol::can_merge<game::Stats, game::Tiny> && sol::can_merge<game::Tiny, game::Particle>);
static_assert(!sol::can_merge<game::Stats, game::Clash> && !sol::can_merge<game::Clash, game::Stats>);
static_assert(!sol::can_merge<game::Tiny, game::Tiny>);
static_assert(sol::can_merge<game::Nothing, game::Nothing> && sol::can_merge<game::Stats, game::Nothing>);
using MG = sol::merged<game::Stats, game::Tiny>;
static_assert(n_fields(^^MG) == 5 && std::is_aggregate_v<MG>);
static_assert(has_field(^^MG, 0, "hits", ^^long) && has_field(^^MG, 1, "ratio", ^^double) && has_field(^^MG, 2, "c", ^^char));
static_assert(has_field(^^MG, 3, "s", ^^short) && has_field(^^MG, 4, "i", ^^int));
static_assert(!std::is_same_v<MG, sol::merged<game::Tiny, game::Stats>>);
static_assert(has_field(^^sol::merged<game::Tiny, game::Stats>, 0, "c", ^^char));
static_assert(same_layout(^^sol::merged<game::Nothing, game::Stats>, ^^game::Stats));

// ---------------------------------------------------------------- is_field_spec / field_specs / define_like
static_assert(sol::is_field_spec(data_member_spec(^^int, {.name = "x"})));
static_assert(sol::is_field_spec(data_member_spec(^^unsigned, {.bit_width = 3})));
static_assert(!sol::is_field_spec(^^int) && !sol::is_field_spec(^^game::Tiny) && !sol::is_field_spec(^^game::Tiny::c));
static_assert(!sol::is_field_spec(^^game::Wire::lo) && !sol::is_field_spec(info{}) && !sol::is_field_spec(^^game));

consteval bool all_specs(const std::vector<info>& v) {
    for (info r : v)
        if (!sol::is_field_spec(r)) return false;
    return true;
}
static_assert(sol::field_specs(^^game::Tiny).size() == 3 && all_specs(sol::field_specs(^^game::Tiny)));
static_assert(sol::field_specs(^^game::Wire).size() == 11 && all_specs(sol::field_specs(^^game::Wire)));
static_assert(sol::field_specs(^^game::Nothing).empty());
static_assert(type_of(sol::field_specs(^^game::Wire)[1]) == (^^unsigned) && identifier_of(sol::field_specs(^^game::Wire)[1]) == "lo");
static_assert(!has_identifier(sol::field_specs(^^game::Wire)[2]) && bit_size_of(sol::field_specs(^^game::Wire)[2]) == 6);

struct WireClone;
consteval { define_aggregate(^^WireClone, sol::field_specs(^^game::Wire)); }
static_assert(same_layout(^^WireClone, ^^game::Wire));
struct LimbClone;
consteval { define_aggregate(^^LimbClone, sol::field_specs(^^game::Limb)); }
static_assert(same_layout(^^LimbClone, ^^game::Limb) && alignof(LimbClone) == 8);

struct Later;
struct Never;
static_assert(!is_complete_type(^^Later));
consteval { if (!sol::define_like(^^Later, ^^game::Wire)) throw "define_like must return true for an incomplete class"; }
static_assert(is_complete_type(^^Later) && same_layout(^^Later, ^^game::Wire));
consteval { if (sol::define_like(^^Later, ^^game::Tiny)) throw "define_like must return false for a complete class"; }
consteval { if (sol::define_like(^^game::Stats, ^^game::Tiny)) throw "define_like must return false for a complete class"; }
static_assert(same_layout(^^Later, ^^game::Wire) && !is_complete_type(^^Never));

template <class T> struct Mirror {
    struct type;
    consteval { sol::define_like(^^type, ^^T); }
};
static_assert(same_layout(^^Mirror<game::Tiny>::type, ^^game::Tiny) && same_layout(^^Mirror<game::Limb>::type, ^^game::Limb));
static_assert(!std::is_same_v<Mirror<game::Tiny>::type, Mirror<game::Limb>::type>);

int main() {
    sol::soa<game::Particle> ps;
    ps.push_back({1.0f, 2.0f, "alpha", "a", 7});
    ps.push_back({3.0f, 4.0f, "a considerably longer tag that is not stored inline", "b", 8});
    assert(ps.size() == 2 && ps.px.size() == 2 && ps.tag.size() == 2 && ps.id[1] == 8);
    ps.py[0] = 20.0f;
    game::Particle p = ps.get(0), q = ps.get(1);
    assert(p.px == 1.0f && p.py == 20.0f && p.tag == "alpha" && p.label[0] == 'a' && p.id == 7);
    assert(q.tag.size() > 30 && q.label[0] == 'b');

    sol::union_of<char, std::string> us{._0 = 'z'};
    assert(us._0 == 'z');

    Row row{.id = 3, .name = "row", .score = 1.5};
    assert(row.id == 3 && row.name == "row" && row.score == 1.5);

    Reg reg{};
    reg.mode = 7; reg.count = 4095; reg.on = 1;
    reg.mode = 8;  // truncated to 3 bits
    assert(reg.mode == 0 && reg.count == 4095 && reg.on == 1);
    Perm perm{.read = 1, .write = 0, .exec = 1, .sticky = 0};
    assert(perm.read && !perm.write && perm.exec && !perm.sticky);

    OP op{};
    assert(!op.px && !op.tag && !op.label);
    op.tag = "t";
    assert(op.tag->size() == 1);

    TA ta{'x', 2, 3};
    assert(reinterpret_cast<std::uintptr_t>(&ta.s) % 32 == 0 && ta.i == 3);

    MG mg{.hits = 1, .ratio = 2.0, .c = 'c', .s = 4, .i = 5};
    assert(mg.hits + mg.s + mg.i == 10);

    int target = 5;
    Later later{.kind = 'k', .lo = 5, .hi = 300, .tail = 3, .wide = 2, .ref = target, .grid = {1, 2, 3}};
    later.ref = 6;
    assert(target == 6 && later.lo == 5 && later.hi == 300 && later.tail == 3 && later.grid[2] == 3);
    std::puts("PASS");
}
