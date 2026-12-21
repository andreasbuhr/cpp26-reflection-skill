// attrs.hpp - annotation types used by the code base (given, do not modify).
// They are applied with the C++26 annotation syntax, e.g.
//
//   struct [[=attrs::doc{"a 2D point"}]] Point {
//       [[=attrs::rename{"px"}, =attrs::range{0, 100}]] int x;
//       [[=attrs::skip{}]]                              int cache;
//       [[=attrs::unit::meters, =attrs::tagged<2>{}, =7]] long height;
//   };
#pragma once
#include <meta>
#include <string_view>

namespace attrs {

// Use this name instead of the entity's own name.
struct rename {
    const char* name;  // null-terminated, static storage
    consteval rename(std::string_view s) : name(std::define_static_string(s)) {}
};

// Human readable documentation of an entity.
struct doc {
    const char* text;  // null-terminated, static storage
    consteval doc(std::string_view s) : text(std::define_static_string(s)) {}
};

// Leave the entity out.
struct skip {};

// Inclusive bounds for a value; `attrs::range{0, 100}` is range<int>, `attrs::range{0.5, 1.5}` is range<double>.
template <class T>
struct range {
    T min, max;
};

// A physical unit.
enum class unit { meters, seconds, kilograms };

// A numbered marker.
template <int N>
struct tagged {};

}  // namespace attrs
