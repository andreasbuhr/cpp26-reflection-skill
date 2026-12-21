#include "solution.hpp"
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
using namespace std::meta;

// The expectations below assume an LP64 Itanium-ABI target (x86-64 or AArch64 Linux).
static_assert(sizeof(void*) == 8 && alignof(void*) == 8 && sizeof(int) == 4 && alignof(double) == 8 && alignof(std::uint64_t) == 8);

namespace hw {
struct Empty {};
struct Tag {};
struct Plain {
    char a;
    std::int32_t b;
    char c;
    double d;
    std::int16_t e;
    static int counter;
    int method() const;
};
struct PlainSorted { double d; std::int32_t b; std::int16_t e; char a; char c; };
struct Header { std::uint16_t magic; std::uint8_t ver; };
struct Packet : Header {
    std::uint8_t flags;
    std::uint32_t seq : 20;
    std::uint32_t : 4;
    std::uint32_t urgent : 1;
    std::uint64_t stamp;
    std::uint16_t crc;
    static constexpr int version = 3;
    static constexpr std::size_t secret_offset();
  private:
    std::uint8_t secret[3];
};
constexpr std::size_t Packet::secret_offset() { return offsetof(Packet, secret); }
using PacketAlias = Packet;
struct Gap {
    std::uint32_t head : 5;
    std::uint32_t : 0;
    std::uint32_t tail : 7;
    std::uint32_t word;
};
union Value {
    std::uint8_t b;
    std::uint32_t w;
    double d;
    char text[12];
};
struct Compact : Empty {
    [[no_unique_address]] Tag t;
    std::uint32_t v;
};
struct Loose { Empty e; std::uint32_t v; };
struct Marker : Empty, Tag {};
struct Tagged : Tag { Empty e; std::uint8_t pad[3]; std::uint32_t v; };
struct Dense { std::uint32_t a; std::uint16_t b; std::uint8_t c, d; };
struct DenseBits { std::uint16_t lo : 9; std::uint16_t hi : 7; std::uint16_t next; };
struct Refs {
    char tag;
    const std::uint16_t& r;
    std::uint32_t arr[5];
    long double&& rr;
    alignas(32) std::uint8_t wide;
    std::uint8_t after;
};
struct RefsSorted {
    alignas(32) std::uint8_t wide;
    const std::uint16_t& r;
    long double&& rr;
    std::uint32_t arr[5];
    char tag;
    std::uint8_t after;
};
struct VBase { std::uint32_t id; };
struct Left : virtual VBase { std::uint32_t l; };
struct Diamond : Left, virtual VBase, Empty { std::uint32_t d; };
struct Hidden : private Header, protected Tag { char x; };
template <class A, class B> struct Pair { A first; B second; };
struct Vec2 { float x, y; };
using VecPair = Pair<Vec2, Empty>;
struct Shape : Empty { std::uint8_t kind; Vec2 origin; };
using Vec2Alias = Vec2;
struct Scene : Shape {
    const Vec2 size;
    Vec2 pts[2];
    union { std::int32_t i; float f; } u;
    unsigned on : 1;
    unsigned : 3;
    unsigned lvl : 4;
    Tag tag;
    Vec2Alias extra;
    double& ref;
};
}  // namespace hw
using namespace hw;

consteval sol::member_info get(info cls, std::string_view name) {
    for (const sol::member_info& m : sol::members(cls))
        if (m.name == name) return m;
    throw "no such member";
}
// non-bit-field member: name, offset, alignment, storage bits, sizeof declared type
consteval bool plain(info cls, std::string_view name, std::size_t offset, std::size_t align, std::size_t size, std::size_t type_size) {
    sol::member_info m = get(cls, name);
    return m.byte_offset == offset && m.bit_offset == 0 && m.bit_size == 8 * size && m.alignment == align && m.type_size == type_size && !m.is_bit_field;
}
consteval bool plain(info cls, std::string_view name, std::size_t offset, std::size_t align, std::size_t size) {
    return plain(cls, name, offset, align, size, size);
}
consteval bool bitf(const sol::member_info& m, std::string_view name, std::size_t byte, std::size_t bit, std::size_t width, std::size_t type_size) {
    return m.name == name && m.byte_offset == byte && m.bit_offset == bit && m.bit_size == width && m.alignment == 0 && m.type_size == type_size && m.is_bit_field;
}
consteval std::vector<std::string_view> names(info cls) {
    std::vector<std::string_view> v;
    for (const sol::member_info& m : sol::members(cls)) v.push_back(m.name);
    return v;
}
consteval bool holes_are(info cls, std::initializer_list<sol::hole> expected) {
    std::vector<sol::hole> h = sol::holes(cls);
    if (h.size() != expected.size()) return false;
    std::size_t i = 0, total = 0;
    for (sol::hole e : expected) {
        if (h[i].bit_offset != e.bit_offset || h[i].bit_count != e.bit_count) return false;
        total += e.bit_count;
        ++i;
    }
    return sol::padding_bits(cls) == total && sol::is_tightly_packed(cls) == (total == 0);
}

// ---------------------------------------------------------------- members
static_assert(names(^^Plain) == std::vector<std::string_view>{"a", "b", "c", "d", "e"});
static_assert(plain(^^Plain, "a", offsetof(Plain, a), 1, 1) && plain(^^Plain, "b", offsetof(Plain, b), 4, 4));
static_assert(plain(^^Plain, "c", offsetof(Plain, c), 1, 1) && plain(^^Plain, "d", offsetof(Plain, d), alignof(double), 8));
static_assert(plain(^^Plain, "e", offsetof(Plain, e), 2, 2));

static_assert(names(^^Packet) == std::vector<std::string_view>{"flags", "seq", "", "urgent", "stamp", "crc", "secret"});
static_assert(plain(^^Packet, "flags", offsetof(Packet, flags), 1, 1) && plain(^^Packet, "stamp", offsetof(Packet, stamp), 8, 8));
static_assert(plain(^^Packet, "crc", offsetof(Packet, crc), 2, 2) && plain(^^Packet, "secret", Packet::secret_offset(), 1, 3));
static_assert(bitf(sol::members(^^Packet)[1], "seq", 5, 0, 20, 4));
static_assert(bitf(sol::members(^^Packet)[2], "", 7, 4, 4, 4));
static_assert(bitf(sol::members(^^Packet)[3], "urgent", 8, 0, 1, 4));
static_assert(sol::members(^^PacketAlias).size() == 7 && sol::members(^^PacketAlias)[6].name == "secret");

static_assert(names(^^Gap) == std::vector<std::string_view>{"head", "", "tail", "word"});
static_assert(bitf(sol::members(^^Gap)[0], "head", 0, 0, 5, 4) && bitf(sol::members(^^Gap)[2], "tail", 4, 0, 7, 4));
static_assert(sol::members(^^Gap)[1].is_bit_field && sol::members(^^Gap)[1].bit_size == 0 && sol::members(^^Gap)[1].alignment == 0);
static_assert(bitf(sol::members(^^DenseBits)[1], "hi", 1, 1, 7, 2));

static_assert(sol::members(^^Value).size() == 4);
static_assert(plain(^^Value, "b", 0, 1, 1) && plain(^^Value, "w", 0, 4, 4) && plain(^^Value, "d", 0, 8, 8) && plain(^^Value, "text", 0, 1, 12));

static_assert(sol::members(^^Empty).empty() && sol::bases(^^Empty).empty());
static_assert(plain(^^Compact, "t", 0, 1, 1) && plain(^^Compact, "v", 0, 4, 4) && sizeof(Compact) == 4);
static_assert(plain(^^Loose, "e", 0, 1, 1) && plain(^^Loose, "v", 4, 4, 4));

static_assert(names(^^Refs) == std::vector<std::string_view>{"tag", "r", "arr", "rr", "wide", "after"});
static_assert(plain(^^Refs, "tag", 0, 1, 1));
static_assert(plain(^^Refs, "r", 8, alignof(void*), sizeof(void*), sizeof(std::uint16_t)));
static_assert(plain(^^Refs, "arr", offsetof(Refs, arr), 4, 20));
static_assert(plain(^^Refs, "rr", 40, alignof(void*), sizeof(void*), sizeof(long double)));
static_assert(plain(^^Refs, "wide", offsetof(Refs, wide), 32, 1) && offsetof(Refs, wide) == 64);
static_assert(plain(^^Refs, "after", offsetof(Refs, after), 1, 1));

static_assert(plain(^^Pair<char, std::uint64_t>, "first", 0, 1, 1) && plain(^^Pair<char, std::uint64_t>, "second", 8, 8, 8));
static_assert(plain(^^Pair<Vec2, Empty>, "second", offsetof(VecPair, second), 1, 1));
static_assert(plain(^^Scene, "u", offsetof(Scene, u), 4, 4) && plain(^^Scene, "pts", offsetof(Scene, pts), 4, 16));
static_assert(plain(^^Left, "l", offsetof(Left, l), 4, 4) && sol::members(^^Left).size() == 1);

// ---------------------------------------------------------------- bases
static_assert(sol::bases(^^Plain).empty());
static_assert(sol::bases(^^Packet).size() == 1 && sol::bases(^^Packet)[0].type == ^^Header);
static_assert(sol::bases(^^Packet)[0].byte_offset == 0 && !sol::bases(^^Packet)[0].is_virtual);
static_assert(sol::bases(^^Hidden).size() == 2 && sol::bases(^^Hidden)[0].type == (^^Header) && sol::bases(^^Hidden)[1].type == ^^Tag);
static_assert(sol::bases(^^Diamond).size() == 3);
static_assert(sol::bases(^^Diamond)[0].type == (^^Left) && !sol::bases(^^Diamond)[0].is_virtual && sol::bases(^^Diamond)[0].byte_offset == 0);
static_assert(sol::bases(^^Diamond)[1].type == (^^VBase) && sol::bases(^^Diamond)[1].is_virtual);
static_assert(sol::bases(^^Diamond)[2].type == (^^Empty) && !sol::bases(^^Diamond)[2].is_virtual);
static_assert(sol::bases(^^Left).size() == 1 && sol::bases(^^Left)[0].is_virtual && sol::bases(^^Left)[0].type == ^^VBase);
static_assert(sol::bases(^^Scene).size() == 1 && sol::bases(^^Scene)[0].type == ^^Shape);
constexpr std::size_t vbase_in_diamond = sol::bases(^^Diamond)[1].byte_offset;
constexpr std::size_t vbase_in_left = sol::bases(^^Left)[0].byte_offset;

// ---------------------------------------------------------------- offsets as constants
static_assert(sol::byte_offset_v<^^Plain::d> == offsetof(Plain, d) && sol::byte_offset_v<^^Plain::a> == 0);
static_assert(sol::bit_offset_v<^^Plain::e> == 8 * offsetof(Plain, e));
static_assert(std::is_same_v<decltype(sol::byte_offset_v<^^Plain::d>), const std::size_t>);
static_assert(std::is_same_v<decltype(sol::bit_offset_v<^^Plain::d>), const std::size_t>);
static_assert(std::is_same_v<std::array<char, sol::byte_offset_v<^^Plain::e>>, std::array<char, offsetof(Plain, e)>>);
static_assert(sol::byte_offset_v<^^Packet::urgent> == 8 && sol::bit_offset_v<^^Packet::urgent> == 64);
static_assert(sol::byte_offset_v<^^Packet::seq> == 5 && sol::bit_offset_v<^^Packet::seq> == 40);
static_assert(sol::byte_offset_v<^^DenseBits::hi> == 1 && sol::bit_offset_v<^^DenseBits::hi> == 9);
static_assert(sol::byte_offset_v<^^Refs::rr> == 40 && sol::byte_offset_v<^^Value::text> == 0);
static_assert(sol::byte_offset_v<bases_of(^^Diamond, access_context::unchecked())[1]> == vbase_in_diamond);
static_assert(sol::bit_offset_v<bases_of(^^Scene, access_context::unchecked())[0]> == 0);

// ---------------------------------------------------------------- padding
static_assert(holes_are(^^Plain, {{8, 24}, {72, 56}, {208, 48}}));
static_assert(holes_are(^^Packet, {{60, 4}, {65, 63}, {232, 24}}));
static_assert(holes_are(^^PacketAlias, {{60, 4}, {65, 63}, {232, 24}}));
static_assert(holes_are(^^Gap, {{5, 27}, {39, 25}}));
static_assert(holes_are(^^Value, {{96, 32}}));
static_assert(holes_are(^^Empty, {{0, 8}}));
static_assert(holes_are(^^Compact, {}));
static_assert(holes_are(^^Loose, {{0, 32}}));
static_assert(holes_are(^^Marker, {{0, 8}}) && sol::bases(^^Marker).size() == 2);
static_assert(holes_are(^^Tagged, {{0, 8}}) && offsetof(Tagged, pad) == 1);
static_assert(holes_are(^^Dense, {}));
static_assert(holes_are(^^DenseBits, {}));
static_assert(holes_are(^^Refs, {{8, 56}, {288, 32}, {384, 128}, {528, 240}}));
static_assert(holes_are(^^Pair<char, std::uint64_t>, {{8, 56}}));
static_assert(holes_are(^^Pair<std::uint64_t, std::uint64_t>, {}));
static_assert(holes_are(^^Hidden, {{40, 8}}));
static_assert(sol::padding_bits(^^Plain) == 128 && !sol::is_tightly_packed(^^Plain) && sol::is_tightly_packed(^^Dense));
static_assert(sol::is_tightly_packed(^^Vec2) && !sol::is_tightly_packed(^^Shape));

// ---------------------------------------------------------------- reordering
static_assert(sol::reordered_size(^^Plain) == sizeof(PlainSorted) && sizeof(PlainSorted) < sizeof(Plain));
static_assert(sol::reordered_size(^^PlainSorted) == sizeof(PlainSorted));
static_assert(sol::reordered_size(^^Refs) == sizeof(RefsSorted) && sizeof(RefsSorted) == 64);
static_assert(sol::reordered_size(^^Empty) == 1 && sol::reordered_size(^^Dense) == sizeof(Dense));
static_assert(sol::reordered_size(^^Pair<char, std::uint64_t>) == 16);
static_assert(sol::reordered_size(^^Pair<Pair<char, std::int16_t>, Pair<char, std::uint32_t>>) == 12);
static_assert(sol::reordered_size(^^Loose) == 8);

// ---------------------------------------------------------------- dump
static_assert(sol::dump(^^Empty) == "Empty size=1 align=1\n");
static_assert(sol::dump(^^Packet) ==
              "Packet size=32 align=8\n"
              "  base Header @0\n"
              "  flags @4 size=1 align=1\n"
              "  seq @5.0 bits=20\n"
              "  - @7.4 bits=4\n"
              "  urgent @8.0 bits=1\n"
              "  stamp @16 size=8 align=8\n"
              "  crc @24 size=2 align=2\n"
              "  secret @26 size=3 align=1\n");
static_assert(sol::dump(^^Diamond) ==
              "Diamond size=24 align=8\n"
              "  base Left @0\n"
              "  virtual base VBase @16\n"
              "  base Empty @0\n"
              "  d @12 size=4 align=4\n");
static_assert(sol::dump(^^Refs) ==
              "Refs size=96 align=32\n"
              "  tag @0 size=1 align=1\n"
              "  r @8 size=8 align=8\n"
              "  arr @16 size=20 align=4\n"
              "  rr @40 size=8 align=8\n"
              "  wide @64 size=1 align=32\n"
              "  after @65 size=1 align=1\n");
static_assert(sol::dump(^^Gap) ==
              "Gap size=12 align=4\n"
              "  head @0.0 bits=5\n"
              "  - @4.0 bits=0\n"
              "  tail @4.0 bits=7\n"
              "  word @8 size=4 align=4\n");
static_assert(std::is_same_v<decltype(sol::dump(^^Empty)), std::string>);

// ---------------------------------------------------------------- flatten
consteval bool flat_is(info cls, std::initializer_list<sol::flat_member> expected) {
    std::vector<sol::flat_member> f = sol::flatten(cls);
    if (f.size() != expected.size()) return false;
    std::size_t i = 0;
    for (sol::flat_member e : expected) {
        if (f[i].member != e.member || f[i].bit_offset != e.bit_offset) return false;
        ++i;
    }
    return true;
}
static_assert(flat_is(^^Vec2, {{^^Vec2::x, 0}, {^^Vec2::y, 32}}));
static_assert(flat_is(^^Empty, {}));
static_assert(flat_is(^^Shape, {{^^Shape::kind, 0}, {^^Vec2::x, 8 * offsetof(Shape, origin)}, {^^Vec2::y, 8 * offsetof(Shape, origin) + 32}}));
static_assert(flat_is(^^Scene, {
    {^^Shape::kind, 0},
    {^^Vec2::x, 8 * offsetof(Scene, origin)},
    {^^Vec2::y, 8 * offsetof(Scene, origin) + 32},
    {^^Vec2::x, 8 * offsetof(Scene, size)},
    {^^Vec2::y, 8 * offsetof(Scene, size) + 32},
    {^^Scene::pts, 8 * offsetof(Scene, pts)},
    {^^Scene::u, 8 * offsetof(Scene, u)},
    {^^Scene::on, 8 * offsetof(Scene, u) + 32},
    {^^Scene::lvl, 8 * offsetof(Scene, u) + 36},
    {^^Vec2::x, 8 * offsetof(Scene, extra)},
    {^^Vec2::y, 8 * offsetof(Scene, extra) + 32},
    {^^Scene::ref, 8 * (sizeof(Scene) - sizeof(void*))},
}));
static_assert(flat_is(^^Packet, {
    {^^Header::magic, 0}, {^^Header::ver, 16}, {^^Packet::flags, 32}, {^^Packet::seq, 40}, {^^Packet::urgent, 64},
    {^^Packet::stamp, 128}, {^^Packet::crc, 192}, {nonstatic_data_members_of(^^Packet, access_context::unchecked())[5], 208},
}));
static_assert(flat_is(^^Pair<Pair<char, std::int16_t>, Value>, {
    {^^Pair<char, std::int16_t>::first, 0}, {^^Pair<char, std::int16_t>::second, 16}, {^^Pair<Pair<char, std::int16_t>, Value>::second, 64},
}));

int main() {
    Diamond dm;
    assert(vbase_in_diamond == static_cast<std::size_t>(reinterpret_cast<char*>(static_cast<VBase*>(&dm)) - reinterpret_cast<char*>(&dm)));
    Left lf;
    assert(vbase_in_left == static_cast<std::size_t>(reinterpret_cast<char*>(static_cast<VBase*>(&lf)) - reinterpret_cast<char*>(&lf)));
    Packet pk{};
    assert(static_cast<std::size_t>(reinterpret_cast<char*>(&pk.stamp) - reinterpret_cast<char*>(&pk)) == get(^^Packet, "stamp").byte_offset);
    std::puts("PASS");
}
