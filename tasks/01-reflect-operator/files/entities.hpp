#pragma once
#include <vector>

namespace lib {
inline namespace v2 {
struct Widget {
    Widget();
    explicit Widget(int id);
    ~Widget();
    int id;
    static int count;
    unsigned flags : 3;
    enum Mode { fast, slow };
    using handle = Widget*;
    void draw() const;
    int operator+(int) const;
    explicit operator bool() const;
    template <class U> U as() const;
private:
    int secret;
};
}  // namespace v2

namespace detail {
int helper(int);
double helper(double);
}  // namespace detail
namespace d = detail;

using Id = unsigned long;
template <class T> struct Box { T value; };
template <class T> using BoxOf = Box<T>;
template <class T> constexpr int rank = 0;
template <class T> concept Small = sizeof(T) <= 8;
template <class T> T twice(T);
enum class Color { red, green };
extern int counter;
int free_fn(int);
}  // namespace lib
