#include "solution.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace shop {
enum class Status : std::uint8_t { pending, shipped, cancelled };
enum Legacy { old_a = 5, old_b = 9 };
struct Vec2 { double x = 0, y = 0; };
struct Entity { std::uint64_t id = 0; };
class Tagged : public Entity {
public:
    explicit Tagged(std::string l) : label(std::move(l)) {}
    static int instances;
private:
    std::string label;
    std::int16_t weight = -3;
};
struct Item {
    std::uint32_t sku;
    std::string name;
    const float price;
    std::optional<Vec2> pos;
    std::vector<std::string> tags;
    Status status;
    char grade;
    bool active;
};
struct Order : Tagged {
    using Tagged::Tagged;
    std::vector<Item> items;
    std::map<std::string, std::int64_t> totals;
    std::array<unsigned char, 3> rgb{};
    std::pair<Legacy, std::optional<bool>> extra{old_b, std::nullopt};
    std::string_view note = "a \"q\" \\";
    std::size_t count = 0;
    const char* raw = "r";
    long long big = -1;
    signed char tiny = 1;
};
struct Empty {};
}

static_assert(sol::schema<int> == "i32");
static_assert(sol::schema<const unsigned short> == "u16");
static_assert(sol::schema<std::size_t> == "u64");
static_assert(sol::schema<std::string> == "string");
static_assert(sol::schema<shop::Status> == "enum(pending|shipped|cancelled)");
static_assert(sol::schema<shop::Vec2> == R"({"x":f64,"y":f64})");
static_assert(sol::schema<shop::Empty> == "{}");
static_assert(sol::schema<std::vector<std::optional<std::int8_t>>> == "array<optional<i8>>");
static_assert(sol::schema<std::array<shop::Vec2, 4>> == R"(array<{"x":f64,"y":f64},4>)");
static_assert(sol::schema<shop::Item> ==
    R"({"sku":u32,"name":string,"price":f32,"pos":optional<{"x":f64,"y":f64}>,"tags":array<string>,"status":enum(pending|shipped|cancelled),"grade":char,"active":bool})");
static_assert(sol::schema<shop::Order> ==
    R"({"id":u64,"label":string,"weight":i16,"items":array<{"sku":u32,"name":string,"price":f32,"pos":optional<{"x":f64,"y":f64}>,"tags":array<string>,"status":enum(pending|shipped|cancelled),"grade":char,"active":bool}>,"totals":map<i64>,"rgb":array<u8,3>,"extra":pair<enum(old_a|old_b),optional<bool>>,"note":string,"count":u64,"raw":string,"big":i64,"tiny":i8})");

static int fails = 0;
static void expect(const std::string& got, const std::string& want) {
    if (got != want) { ++fails; std::cout << "MISMATCH\n got: " << got << "\nwant: " << want << "\n"; }
}
int main() {
    expect(sol::to_json(42), "42");
    expect(sol::to_json(std::string("hi")), "\"hi\"");
    expect(sol::to_json(shop::Vec2{1.5, -2}), R"({"x":1.5,"y":-2})");
    expect(sol::to_json(shop::Empty{}), "{}");
    expect(sol::to_json(shop::Status::shipped), "\"shipped\"");
    expect(sol::to_json(static_cast<shop::Status>(7)), "7");
    expect(sol::to_json(std::vector<std::optional<int>>{1, std::nullopt, 3}), "[1,null,3]");
    shop::Item it{7u, "pen", 0.5f, shop::Vec2{1, 2}, {"a", "b"}, shop::Status::cancelled, 'A', true};
    expect(sol::to_json(it),
        R"({"sku":7,"name":"pen","price":0.5,"pos":{"x":1,"y":2},"tags":["a","b"],"status":"cancelled","grade":"A","active":true})");
    shop::Order o("L\"x");
    o.id = 9;
    o.items.push_back(shop::Item{1u, "n", 2.0f, std::nullopt, {}, shop::Status::pending, 'z', false});
    o.totals["eur"] = 5; o.totals["chf"] = -6;
    o.rgb = {1, 2, 255};
    expect(sol::to_json(o),
        R"({"id":9,"label":"L\"x","weight":-3,"items":[{"sku":1,"name":"n","price":2,"pos":null,"tags":[],"status":"pending","grade":"z","active":false}],"totals":{"chf":-6,"eur":5},"rgb":[1,2,255],"extra":["old_b",null],"note":"a \"q\" \\","count":0,"raw":"r","big":-1,"tiny":1})");
    if (fails) return 1;
    std::puts("PASS");
}
