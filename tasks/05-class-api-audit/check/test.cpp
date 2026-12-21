#include "solution.hpp"
#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>
using namespace std::meta;
using sol::fn_kind;
using sol::prop;
using K = sol::fn_kind;

// ---------------------------------------------------------------- helpers
template <class R> consteval bool eq(const R& r, std::initializer_list<std::string_view> want) {
    if (std::size_t(r.size()) != want.size()) return false;
    std::size_t i = 0;
    for (std::string_view w : want)
        if (std::string_view(r[i++]) != w) return false;
    return true;
}
template <class R, class E> consteval bool eq_seq(const R& r, std::initializer_list<E> want) {
    if (std::size_t(r.size()) != want.size()) return false;
    std::size_t i = 0;
    for (E w : want)
        if (E(r[i++]) != w) return false;
    return true;
}
template <class R> consteval bool same_names(const R& r, std::initializer_list<std::string_view> want) {
    std::vector<std::string_view> a, b(want);
    for (std::size_t i = 0; i < std::size_t(r.size()); ++i) a.push_back(std::string_view(r[i]));
    std::ranges::sort(a);
    std::ranges::sort(b);
    return a == b;
}
template <class R> consteval bool same_kinds(const R& r, std::initializer_list<fn_kind> want) {
    std::vector<fn_kind> a, b(want);
    for (std::size_t i = 0; i < std::size_t(r.size()); ++i) a.push_back(fn_kind(r[i]));
    std::ranges::sort(a);
    std::ranges::sort(b);
    return a == b;
}

// ---------------------------------------------------------------- subjects
namespace zoo {
struct Animal {
    Animal() = default;
    explicit Animal(int legs) noexcept;
    virtual ~Animal() noexcept(false);
    virtual const char* sound() const = 0;
    virtual int legs() const noexcept;
    virtual void feed(int grams);
    void rename(const char*);
    static int population() noexcept;
protected:
    virtual void tick() volatile;
    void age(int) &;
private:
    virtual bool hook() const noexcept = 0;
    int legs_ = 4;
};

struct Cat final : Animal {
    using Animal::rename;
    Cat(const Cat&) = delete;
    Cat(Cat&&) noexcept;
    Cat& operator=(const Cat&) = delete;
    Cat& operator=(Cat&&) noexcept;
    Cat& operator=(int lives);
    ~Cat();
    const char* sound() const override;
    int legs() const noexcept final;
    void feed(int grams);
    void feed(double grams);
    void purr(this const Cat& self);
    template <class Self> void stretch(this Self&& self);
    static Cat adopt() noexcept(false);
    friend void pet(Cat&) {}
private:
    bool hook() const noexcept override;
    void nap() const&&;
};
inline Cat::~Cat() = default;

struct Dog : Animal {
    const char* sound() const;
    int lives = 1;
};
struct Puppy : Dog {
    Puppy() noexcept;
    Puppy(const Puppy&) = default;
    Puppy(Puppy&&) = default;
    Puppy& operator=(const Puppy&) = default;
    Puppy& operator=(Puppy&&) = delete;
    ~Puppy() noexcept override = default;
    void feed(int grams) final;
private:
    bool hook() const noexcept final;
};
}  // namespace zoo

namespace la {
template <class T> struct Vec {
    T x{}, y{};
    Vec() = default;
    explicit(sizeof(T) > 4) Vec(T v) noexcept(sizeof(T) <= 4);
    template <class U> explicit Vec(const Vec<U>&);
    Vec(const Vec&, int tag = 0);
    Vec operator+(const Vec&) const noexcept;
    Vec& operator+=(const Vec&) &;
    Vec operator-() const;
    T& operator[](std::size_t) &;
    const T& operator[](std::size_t) const&;
    T operator[](std::size_t) &&;
    T operator()(T, T) const volatile;
    auto operator<=>(const Vec&) const = default;
    template <class U> Vec& operator*=(const U&);
    Vec& operator++();
    Vec operator++(int);
    T* operator->() noexcept;
    Vec& operator=(T) &;
    explicit operator bool() const noexcept;
    explicit(sizeof(T) == 1) operator T() const;
    template <class U> explicit operator Vec<U>() const;
    static Vec zero() noexcept;
    template <class U> static Vec from(U) noexcept;
    void reset() volatile noexcept(sizeof(T) > 4);
    void drop() = delete;
    friend Vec operator*(Vec a, T) { return a; }
    friend bool operator==(const Vec&, const Vec&) = default;
};
}  // namespace la

namespace rules {
struct Zero { int a; std::string s; };
struct Three {
    Three();
    ~Three();
    Three(const Three&);
    Three& operator=(const Three&);
};
struct Five {
    explicit Five(int = 0);
    ~Five() = default;
    Five(const Five&) = default;
    Five(Five&&) = delete;
    Five& operator=(const Five&) = default;
    Five& operator=(Five&&) = delete;
};
struct OnlyDtor { virtual ~OnlyDtor(); };
struct MoveOnly {
    MoveOnly(MoveOnly&&);
    MoveOnly& operator=(MoveOnly&&);
};
struct RefHolder { int& ref; };
struct NoDtor { ~NoDtor() = delete; };
struct HasNoDtor { NoDtor m; };
struct Odd {
    Odd(Odd&);
    Odd(const Odd&&, int = 1);
    template <class T> Odd(const T&);
    Odd(int, int);
    Odd& operator=(Odd);
    Odd& operator=(const volatile Odd&&);
    template <class T> Odd& operator=(const T&);
};
class Quiet {
    Quiet() = default;
    void secret() const;
    static void hidden();
    ~Quiet() = default;
};
}  // namespace rules

namespace lits {
struct Tag {};
constexpr long double operator""_deg(long double v) { return v; }
constexpr unsigned long long operator""_kb(unsigned long long v) noexcept { return v * 1024; }
constexpr std::size_t operator""_len(const char*, std::size_t n) { return n; }
template <char... Cs> constexpr int operator""_digits() { return sizeof...(Cs); }
constexpr int operator+(Tag, Tag) { return 0; }
template <class T> constexpr bool operator<(Tag, T) { return false; }
int helper(int);
template <class T> T id(T);
inline int counter = 0;
namespace nested { constexpr int operator""_inner(unsigned long long) { return 0; } }
}  // namespace lits
namespace nolits { int f(); }

// ---------------------------------------------------------------- kind_of / label_of
static_assert(sol::kind_of(^^int) == K::not_a_function);
static_assert(sol::kind_of(^^zoo::Cat) == K::not_a_function);
static_assert(sol::kind_of(^^lits) == K::not_a_function);
static_assert(sol::kind_of(^^lits::counter) == K::not_a_function);
static_assert(sol::kind_of(^^zoo::Dog::lives) == K::not_a_function);
static_assert(sol::kind_of(^^la::Vec) == K::not_a_function);
static_assert(sol::kind_of(^^lits::helper) == K::function);
static_assert(sol::kind_of(^^lits::id) == K::function_template);
static_assert(sol::kind_of(^^lits::id<int>) == K::function);
static_assert(sol::kind_of(^^lits::operator+) == K::operator_function);
static_assert(sol::kind_of(^^lits::operator<) == K::operator_function_template);
static_assert(sol::kind_of(^^lits::operator""_deg) == K::literal_operator);
static_assert(sol::kind_of(^^lits::operator""_digits) == K::literal_operator_template);
static_assert(sol::kind_of(^^zoo::Animal::rename) == K::function);
static_assert(sol::kind_of(^^zoo::Animal::population) == K::function);
static_assert(sol::kind_of(^^zoo::Cat::stretch) == K::function_template);
static_assert(sol::kind_of(^^la::Vec<int>::operator->) == K::operator_function);
static_assert(sol::kind_of(^^la::Vec<int>::operator*=) == K::operator_function_template);
static_assert(sol::kind_of(^^la::Vec<int>::operator bool) == K::conversion_function);

static_assert(sol::label_of(^^lits::helper) == "helper");
static_assert(sol::label_of(^^lits::id) == "id");
static_assert(sol::label_of(^^lits::operator+) == "operator+");
static_assert(sol::label_of(^^lits::operator<) == "operator<");
static_assert(sol::label_of(^^lits::operator""_kb) == "_kb");
static_assert(sol::label_of(^^lits::operator""_digits) == "_digits");
static_assert(sol::label_of(^^la::Vec<char>::operator()) == "operator()");
static_assert(sol::label_of(^^la::Vec<char>::operator<=>) == "operator<=>");
static_assert(sol::label_of(^^la::Vec<char>::operator*=) == "operator*=");
static_assert(sol::label_of(^^la::Vec<char>::operator bool) == "<conversion>");
static_assert(sol::label_of(^^zoo::Cat::purr) == "purr");

// ---------------------------------------------------------------- zoo::Animal
static_assert(eq(sol::declared<zoo::Animal>,
                 {"<default-ctor>", "<ctor>", "<dtor>", "sound", "legs", "feed", "rename", "population", "tick", "age", "hook"}));
static_assert(eq_seq(sol::declared_kinds<zoo::Animal>,
                     {K::default_constructor, K::other_constructor, K::destructor, K::function, K::function, K::function,
                      K::function, K::function, K::function, K::function, K::function}));
static_assert(same_kinds(sol::implicit<zoo::Animal>, {K::copy_constructor, K::copy_assignment}));
static_assert(eq(sol::with<zoo::Animal, prop::virtual_>, {"<dtor>", "sound", "legs", "feed", "tick", "hook"}));
static_assert(eq(sol::with<zoo::Animal, prop::pure_virtual>, {"sound", "hook"}));
static_assert(eq(sol::with<zoo::Animal, prop::overrides>, {}));
static_assert(eq(sol::with<zoo::Animal, prop::final_>, {}));
static_assert(eq(sol::with<zoo::Animal, prop::deleted>, {}));
static_assert(eq(sol::with<zoo::Animal, prop::defaulted>, {"<default-ctor>"}));
static_assert(eq(sol::with<zoo::Animal, prop::user_provided>,
                 {"<ctor>", "<dtor>", "sound", "legs", "feed", "rename", "population", "tick", "age", "hook"}));
static_assert(eq(sol::with<zoo::Animal, prop::explicit_>, {"<ctor>"}));
static_assert(eq(sol::with<zoo::Animal, prop::noexcept_>, {"<default-ctor>", "<ctor>", "legs", "population", "hook"}));
static_assert(eq(sol::with<zoo::Animal, prop::const_>, {"sound", "legs", "hook"}));
static_assert(eq(sol::with<zoo::Animal, prop::volatile_>, {"tick"}));
static_assert(eq(sol::with<zoo::Animal, prop::lvalue_ref>, {"age"}));
static_assert(eq(sol::with<zoo::Animal, prop::rvalue_ref>, {}));
static_assert(eq(sol::with<zoo::Animal, prop::static_>, {"population"}));
static_assert(eq_seq<decltype(sol::operator_kinds<zoo::Animal>), operators>(sol::operator_kinds<zoo::Animal>, {}));
static_assert(sol::destructor<zoo::Animal> == sol::dtor_info{true, true, true, false, false});
static_assert(sol::class_summary<zoo::Animal> == sol::class_info{false, true, true});
static_assert(sol::rule_of<zoo::Animal> == sol::rule::other);

// ---------------------------------------------------------------- zoo::Cat
static_assert(eq(sol::declared<zoo::Cat>,
                 {"<copy-ctor>", "<move-ctor>", "operator=", "operator=", "operator=", "<dtor>", "sound", "legs", "feed",
                  "feed", "purr", "stretch", "adopt", "hook", "nap"}));
static_assert(eq_seq(sol::declared_kinds<zoo::Cat>,
                     {K::copy_constructor, K::move_constructor, K::copy_assignment, K::move_assignment, K::operator_function,
                      K::destructor, K::function, K::function, K::function, K::function, K::function, K::function_template,
                      K::function, K::function, K::function}));
static_assert(same_kinds(sol::implicit<zoo::Cat>, {}));
static_assert(eq(sol::with<zoo::Cat, prop::virtual_>, {"<dtor>", "sound", "legs", "feed", "hook"}));
static_assert(eq(sol::with<zoo::Cat, prop::pure_virtual>, {}));
static_assert(eq(sol::with<zoo::Cat, prop::overrides>, {"<dtor>", "sound", "legs", "feed", "hook"}));
static_assert(eq(sol::with<zoo::Cat, prop::final_>, {"legs"}));
static_assert(eq(sol::with<zoo::Cat, prop::deleted>, {"<copy-ctor>", "operator="}));
static_assert(eq(sol::with<zoo::Cat, prop::defaulted>, {"<dtor>"}));
static_assert(eq(sol::with<zoo::Cat, prop::user_provided>,
                 {"<move-ctor>", "operator=", "operator=", "<dtor>", "sound", "legs", "feed", "feed", "purr", "adopt", "hook", "nap"}));
static_assert(eq(sol::with<zoo::Cat, prop::explicit_>, {}));
static_assert(eq(sol::with<zoo::Cat, prop::noexcept_>, {"<move-ctor>", "operator=", "legs", "hook"}));
static_assert(eq(sol::with<zoo::Cat, prop::const_>, {"sound", "legs", "hook", "nap"}));
static_assert(eq(sol::with<zoo::Cat, prop::volatile_>, {}));
static_assert(eq(sol::with<zoo::Cat, prop::lvalue_ref>, {}));
static_assert(eq(sol::with<zoo::Cat, prop::rvalue_ref>, {"nap"}));
static_assert(eq(sol::with<zoo::Cat, prop::static_>, {"adopt"}));
static_assert(eq_seq(sol::operator_kinds<zoo::Cat>, {op_equals, op_equals, op_equals}));
static_assert(sol::destructor<zoo::Cat> == sol::dtor_info{true, true, true, false, false});
static_assert(sol::class_summary<zoo::Cat> == sol::class_info{true, false, true});
static_assert(sol::rule_of<zoo::Cat> == sol::rule::of_five);

// ---------------------------------------------------------------- zoo::Dog / zoo::Puppy
static_assert(eq(sol::declared<zoo::Dog>, {"sound"}));
static_assert(same_kinds(sol::implicit<zoo::Dog>, {K::default_constructor, K::copy_constructor, K::copy_assignment,
                                                   K::move_constructor, K::move_assignment, K::destructor}));
static_assert(eq(sol::with<zoo::Dog, prop::virtual_>, {"sound"}));
static_assert(eq(sol::with<zoo::Dog, prop::overrides>, {"sound"}));
static_assert(eq(sol::with<zoo::Dog, prop::pure_virtual>, {}));
static_assert(sol::destructor<zoo::Dog> == sol::dtor_info{false, false, true, false, false});
static_assert(sol::class_summary<zoo::Dog> == sol::class_info{false, true, true});
static_assert(sol::rule_of<zoo::Dog> == sol::rule::of_zero);

static_assert(eq(sol::declared<zoo::Puppy>,
                 {"<default-ctor>", "<copy-ctor>", "<move-ctor>", "operator=", "operator=", "<dtor>", "feed", "hook"}));
static_assert(same_kinds(sol::implicit<zoo::Puppy>, {}));
static_assert(eq(sol::with<zoo::Puppy, prop::defaulted>, {"<copy-ctor>", "<move-ctor>", "operator=", "<dtor>"}));
static_assert(eq(sol::with<zoo::Puppy, prop::deleted>, {"operator="}));
static_assert(eq(sol::with<zoo::Puppy, prop::user_provided>, {"<default-ctor>", "feed", "hook"}));
static_assert(eq(sol::with<zoo::Puppy, prop::final_>, {"feed", "hook"}));
static_assert(eq(sol::with<zoo::Puppy, prop::overrides>, {"<dtor>", "feed", "hook"}));
static_assert(sol::destructor<zoo::Puppy> == sol::dtor_info{true, false, true, false, true});
static_assert(sol::class_summary<zoo::Puppy> == sol::class_info{false, false, true});
static_assert(sol::rule_of<zoo::Puppy> == sol::rule::of_five);

// ---------------------------------------------------------------- la::Vec<T>
using VI = la::Vec<int>;
using VD = la::Vec<double>;
using VC = la::Vec<char>;
static_assert(eq(sol::declared<VI>,
                 {"<default-ctor>", "<ctor>", "<ctor-template>", "<copy-ctor>", "operator+", "operator+=", "operator-",
                  "operator[]", "operator[]", "operator[]", "operator()", "operator<=>", "operator*=", "operator++",
                  "operator++", "operator->", "operator=", "<conversion>", "<conversion>", "<conversion-template>", "zero",
                  "from", "reset", "drop"}));
static_assert(eq_seq(sol::declared_kinds<VD>,
                     {K::default_constructor, K::other_constructor, K::constructor_template, K::copy_constructor,
                      K::operator_function, K::operator_function, K::operator_function, K::operator_function,
                      K::operator_function, K::operator_function, K::operator_function, K::operator_function,
                      K::operator_function_template, K::operator_function, K::operator_function, K::operator_function,
                      K::operator_function, K::conversion_function, K::conversion_function,
                      K::conversion_function_template, K::function, K::function_template, K::function, K::function}));
static_assert(same_kinds(sol::implicit<VI>, {K::copy_assignment, K::destructor}));
static_assert(eq_seq(sol::operator_kinds<VI>,
                     {op_plus, op_plus_equals, op_minus, op_square_brackets, op_square_brackets, op_square_brackets,
                      op_parentheses, op_spaceship, op_star_equals, op_plus_plus, op_plus_plus, op_arrow, op_equals}));
static_assert(eq(sol::with<VI, prop::explicit_>, {"<conversion>"}));
static_assert(eq(sol::with<VD, prop::explicit_>, {"<ctor>", "<conversion>"}));
static_assert(eq(sol::with<VC, prop::explicit_>, {"<conversion>", "<conversion>"}));
static_assert(eq(sol::with<VI, prop::noexcept_>,
                 {"<default-ctor>", "<ctor>", "operator+", "operator<=>", "operator->", "<conversion>", "zero"}));
static_assert(eq(sol::with<VD, prop::noexcept_>,
                 {"<default-ctor>", "operator+", "operator<=>", "operator->", "<conversion>", "zero", "reset"}));
static_assert(eq(sol::with<VI, prop::const_>,
                 {"operator+", "operator-", "operator[]", "operator()", "operator<=>", "<conversion>", "<conversion>"}));
static_assert(eq(sol::with<VI, prop::volatile_>, {"operator()", "reset"}));
static_assert(eq(sol::with<VI, prop::lvalue_ref>, {"operator+=", "operator[]", "operator[]", "operator="}));
static_assert(eq(sol::with<VI, prop::rvalue_ref>, {"operator[]"}));
static_assert(eq(sol::with<VI, prop::static_>, {"zero"}));
static_assert(eq(sol::with<VI, prop::deleted>, {"drop"}));
static_assert(eq(sol::with<VI, prop::defaulted>, {"<default-ctor>", "operator<=>"}));
static_assert(eq(sol::with<VI, prop::virtual_>, {}));
static_assert(sol::destructor<VI> == sol::dtor_info{false, false, false, false, true});
static_assert(sol::class_summary<VI> == sol::class_info{false, false, false});
static_assert(sol::rule_of<VI> == sol::rule::other);

// ---------------------------------------------------------------- rules
static_assert(eq(sol::declared<rules::Zero>, {}));
static_assert(same_kinds(sol::implicit<rules::Zero>, {K::default_constructor, K::copy_constructor, K::move_constructor,
                                                      K::copy_assignment, K::move_assignment, K::destructor}));
static_assert(sol::rule_of<rules::Zero> == sol::rule::of_zero);
static_assert(sol::destructor<rules::Zero> == sol::dtor_info{false, false, false, false, true});

static_assert(eq(sol::declared<rules::Three>, {"<default-ctor>", "<dtor>", "<copy-ctor>", "operator="}));
static_assert(same_kinds(sol::implicit<rules::Three>, {}));
static_assert(sol::rule_of<rules::Three> == sol::rule::of_three);
static_assert(eq(sol::with<rules::Three, prop::noexcept_>, {"<dtor>"}));

static_assert(eq(sol::declared<rules::Five>,
                 {"<default-ctor>", "<dtor>", "<copy-ctor>", "<move-ctor>", "operator=", "operator="}));
static_assert(eq_seq(sol::declared_kinds<rules::Five>, {K::default_constructor, K::destructor, K::copy_constructor,
                                                        K::move_constructor, K::copy_assignment, K::move_assignment}));
static_assert(sol::rule_of<rules::Five> == sol::rule::of_five);
static_assert(eq(sol::with<rules::Five, prop::explicit_>, {"<default-ctor>"}));
static_assert(eq(sol::with<rules::Five, prop::user_provided>, {"<default-ctor>"}));
static_assert(eq(sol::with<rules::Five, prop::deleted>, {"<move-ctor>", "operator="}));
static_assert(sol::destructor<rules::Five> == sol::dtor_info{true, false, false, false, true});

static_assert(same_kinds(sol::implicit<rules::OnlyDtor>, {K::default_constructor, K::copy_constructor, K::copy_assignment}));
static_assert(sol::rule_of<rules::OnlyDtor> == sol::rule::other);
static_assert(sol::destructor<rules::OnlyDtor> == sol::dtor_info{true, true, true, false, true});
static_assert(sol::class_summary<rules::OnlyDtor> == sol::class_info{false, false, true});

static_assert(eq(sol::declared<rules::MoveOnly>, {"<move-ctor>", "operator="}));
static_assert(same_kinds(sol::implicit<rules::MoveOnly>, {K::destructor}));
static_assert(sol::rule_of<rules::MoveOnly> == sol::rule::other);

static_assert(same_kinds(sol::implicit<rules::RefHolder>, {K::copy_constructor, K::move_constructor, K::destructor}));
static_assert(sol::rule_of<rules::RefHolder> == sol::rule::of_zero);

static_assert(sol::destructor<rules::NoDtor> == sol::dtor_info{true, false, false, true, true});
static_assert(eq(sol::with<rules::NoDtor, prop::deleted>, {"<dtor>"}));
static_assert(sol::destructor<rules::HasNoDtor> == sol::dtor_info{false, false, false, true, true});
static_assert(same_kinds(sol::implicit<rules::HasNoDtor>, {K::copy_assignment, K::move_assignment}));
static_assert(eq(sol::with<rules::HasNoDtor, prop::deleted>, {}));

static_assert(eq(sol::declared<rules::Odd>,
                 {"<copy-ctor>", "<move-ctor>", "<ctor-template>", "<ctor>", "operator=", "operator=", "operator="}));
static_assert(eq_seq(sol::declared_kinds<rules::Odd>,
                     {K::copy_constructor, K::move_constructor, K::constructor_template, K::other_constructor,
                      K::copy_assignment, K::move_assignment, K::operator_function_template}));
static_assert(same_kinds(sol::implicit<rules::Odd>, {K::destructor}));
static_assert(sol::rule_of<rules::Odd> == sol::rule::other);

static_assert(eq(sol::declared<rules::Quiet>, {"<default-ctor>", "secret", "hidden", "<dtor>"}));
static_assert(eq(sol::with<rules::Quiet, prop::static_>, {"hidden"}));
static_assert(eq(sol::with<rules::Quiet, prop::const_>, {"secret"}));
static_assert(sol::destructor<rules::Quiet> == sol::dtor_info{true, false, false, false, true});
static_assert(sol::class_summary<rules::Quiet> == sol::class_info{false, false, false});

// ---------------------------------------------------------------- literal operators
static_assert(same_names(sol::literal_suffixes<^^lits>, {"_deg", "_kb", "_len", "_digits"}));
static_assert(same_names(sol::literal_suffixes<^^lits::nested>, {"_inner"}));
static_assert(same_names(sol::literal_suffixes<^^nolits>, {}));

int main() {}
