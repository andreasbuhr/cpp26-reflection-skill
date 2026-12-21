#include "solution.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>
using namespace std::meta;

namespace fab {
struct Pod { int a; double b; };
enum Dim : unsigned short { d0, d1 };
enum class Mode : long { m0, m1 };
enum class Tiny : unsigned char { t0 };
union Cell { int i; float f; };
struct Own {                       // nothing trivial
    Own() {}
    Own(const Own&) {}
    Own(Own&&) noexcept {}
    Own& operator=(const Own&) { return *this; }
    Own& operator=(Own&&) noexcept { return *this; }
    ~Own() {}
};
struct Init { int v = 3; };        // only the default constructor is non-trivial
struct MoveOnly {
    MoveOnly() = default;
    MoveOnly(MoveOnly&&) = default;
    MoveOnly& operator=(MoveOnly&&) = default;
};
struct CopyCtorOnly {              // trivial copy constructor, user-provided everything else
    CopyCtorOnly() {}
    CopyCtorOnly(const CopyCtorOnly&) = default;
    CopyCtorOnly& operator=(const CopyCtorOnly&) { return *this; }
};
struct Dtor { ~Dtor() {} };
struct Virt { virtual void f() {} };
struct Ref { int& r; };
using PodAlias = Pod;
using Word = unsigned int;
}  // namespace fab

// --- category ------------------------------------------------------------------------------------
static_assert(sol::category(^^int) == "AFS" && sol::category(^^const long long) == "AFS");
static_assert(sol::category(^^unsigned) == "AFSU" && sol::category(^^fab::Word) == "AFSU");
static_assert(sol::category(^^bool) == "AFSU" && sol::category(^^char8_t) == "AFSU");
static_assert(sol::category(^^double) == "AFS");
static_assert(sol::category(^^void) == "F" && sol::category(^^std::nullptr_t) == "FS");
static_assert(sol::category(^^int*) == "SC" && sol::category(^^int fab::Pod::*) == "SC");
static_assert(sol::category(^^fab::Dim) == "SC" && sol::category(^^fab::Tiny) == "SC");   // an enum is never "unsigned"
static_assert(sol::category(^^fab::Pod) == "C" && sol::category(^^fab::Cell) == "C");
static_assert(sol::category(^^int&) == "C" && sol::category(^^unsigned[4]) == "C" && sol::category(^^void(int)) == "C");
static_assert(sol::category(^^std::meta::info) == "FS");

// --- triviality ----------------------------------------------------------------------------------
static_assert(sol::triviality(^^int) == "DCMAVXI");
static_assert(sol::triviality(^^fab::Pod) == "DCMAVXI" && sol::triviality(^^fab::PodAlias) == "DCMAVXI");
static_assert(sol::triviality(^^fab::Own) == "-------");
static_assert(sol::triviality(^^fab::Init) == "-CMAVXI");
static_assert(sol::triviality(^^fab::MoveOnly) == "D-M-VXI");
static_assert(sol::triviality(^^fab::CopyCtorOnly) == "-CM--XI");
static_assert(sol::triviality(^^fab::Dtor) == "---AV--");   // construction includes destruction; assignment does not
static_assert(sol::triviality(^^fab::Virt) == "-----X-");
static_assert(sol::triviality(^^fab::Ref) == "-CM--XI");
static_assert(sol::triviality(^^const int) == "DCM--XI");
static_assert(sol::triviality(^^int&) == "-CMAVX-");
static_assert(sol::triviality(^^fab::Own[2]) == "------I");
static_assert(sol::triviality(^^fab::Pod[3]) == "D----XI");
static_assert(sol::triviality(^^std::unique_ptr<int>) == "-------");
static_assert(sol::triviality(^^fab::Mode) == "DCMAVXI");

// --- forms_of ------------------------------------------------------------------------------------
consteval bool forms_are(info t, info c, info v, info cv, info no_v, info lref, info rref) {
    sol::forms f = sol::forms_of(t);
    return f.c == c && f.v == v && f.cv == cv && f.no_v == no_v && f.lref == lref && f.rref == rref;
}
static_assert(forms_are(^^int, ^^const int, ^^volatile int, ^^const volatile int, ^^int, ^^int&, ^^int&&));
static_assert(forms_are(^^fab::PodAlias, ^^const fab::Pod, ^^volatile fab::Pod, ^^const volatile fab::Pod, ^^fab::Pod,
                        ^^fab::Pod&, ^^fab::Pod&&));
static_assert(forms_are(^^const volatile long, ^^const volatile long, ^^const volatile long, ^^const volatile long,
                        ^^const long, ^^const volatile long&, ^^const volatile long&&));
static_assert(forms_are(^^volatile char* volatile, ^^volatile char* const volatile, ^^volatile char* volatile,
                        ^^volatile char* const volatile, ^^volatile char*, ^^volatile char* volatile&,
                        ^^volatile char* volatile&&));
static_assert(forms_are(^^int&, ^^int&, ^^int&, ^^int&, ^^int&, ^^int&, ^^int&));                 // collapsing
static_assert(forms_are(^^volatile int&&, ^^volatile int&&, ^^volatile int&&, ^^volatile int&&, ^^volatile int&&,
                        ^^volatile int&, ^^volatile int&&));
static_assert(forms_are(^^void, ^^const void, ^^volatile void, ^^const volatile void, ^^void, ^^void, ^^void));
static_assert(forms_are(^^int(char), ^^int(char), ^^int(char), ^^int(char), ^^int(char), ^^int (&)(char), ^^int (&&)(char)));
static_assert(forms_are(^^volatile int[2], ^^const volatile int[2], ^^volatile int[2], ^^const volatile int[2], ^^int[2],
                        ^^volatile int (&)[2], ^^volatile int (&&)[2]));

// --- flip_sign -----------------------------------------------------------------------------------
static_assert(sol::flip_sign(^^int) == ^^unsigned);
static_assert(sol::flip_sign(^^unsigned) == ^^int);
static_assert(sol::flip_sign(^^fab::Word) == ^^int);
static_assert(sol::flip_sign(^^const unsigned long) == ^^const long);
static_assert(sol::flip_sign(^^const volatile short) == ^^const volatile unsigned short);
static_assert(sol::flip_sign(^^signed char) == ^^unsigned char);
static_assert(sol::flip_sign(^^unsigned char) == ^^signed char);
static_assert(sol::flip_sign(^^char) == (is_unsigned_type(^^char) ? ^^signed char : ^^unsigned char));
static_assert(sol::flip_sign(^^char16_t) == ^^short);
static_assert(sol::flip_sign(^^volatile char32_t) == ^^volatile int);
static_assert(sol::flip_sign(^^fab::Dim) == ^^short);                       // unsigned short underneath
static_assert(sol::flip_sign(^^const fab::Mode) == ^^const unsigned long);  // long underneath
static_assert(sol::flip_sign(^^fab::Tiny) == ^^signed char);
static_assert(sol::flip_sign(^^bool) == info{} && sol::flip_sign(^^const bool) == info{});
static_assert(sol::flip_sign(^^double) == info{} && sol::flip_sign(^^int*) == info{} && sol::flip_sign(^^int&) == info{});
static_assert(sol::flip_sign(^^fab::Pod) == info{} && sol::flip_sign(^^fab) == info{} && sol::flip_sign(info{}) == info{});
static_assert(sol::flip_sign(^^fab::d1) == info{});

// --- common_ref / stored_type --------------------------------------------------------------------
namespace fab {
struct Animal {};
struct Cat : Animal {};
struct Kitten : Cat {};
}
static_assert(sol::common_ref({^^int&, ^^const int&}) == ^^const int&);
static_assert(sol::common_ref({^^int&, ^^int&&}) == ^^const int&);
static_assert(sol::common_ref({^^int&&, ^^int&&}) == ^^int&&);
static_assert(sol::common_ref({^^int&, ^^long&}) == ^^long);
static_assert(sol::common_ref({^^fab::Kitten&, ^^fab::Animal&, ^^const fab::Cat&}) == ^^const fab::Animal&);
static_assert(sol::common_ref({^^fab::PodAlias&}) == ^^fab::Pod&);
static_assert(sol::common_ref({^^fab::Pod&, ^^fab::Cat&}) == info{});
static_assert(sol::common_ref({^^int, ^^long, ^^fab::Pod*}) == info{});
static_assert(sol::common_ref({}) == info{});

static_assert(sol::stored_type(^^const int&) == ^^int);
static_assert(sol::stored_type(^^fab::Pod[4]) == ^^fab::Pod*);
static_assert(sol::stored_type(^^const char (&)[6]) == ^^const char*);
static_assert(sol::stored_type(^^void(int)) == ^^void (*)(int));
static_assert(sol::stored_type(^^std::reference_wrapper<fab::Pod>) == ^^fab::Pod&);
static_assert(sol::stored_type(^^const std::reference_wrapper<const int>&) == ^^const int&);
static_assert(sol::stored_type(^^std::reference_wrapper<int>*) == ^^std::reference_wrapper<int>*);
static_assert(sol::stored_type(^^fab::PodAlias&&) == ^^fab::Pod);

// --- apply ---------------------------------------------------------------------------------------
namespace fab {
struct Mixer {
    double operator()(int, long) & noexcept;
    char operator()(int, long) const&;
    Pod operator()() const noexcept;
    void operator()(std::unique_ptr<int>) const noexcept;
    int& operator()(int&, int&, int&) const;
};
struct Triple { int a; double b; char c; };   // an aggregate, not tuple-like
}
static_assert(sol::apply_type(^^fab::Mixer&, ^^std::tuple<int, long>) == ^^double);
static_assert(sol::apply_type(^^const fab::Mixer&, ^^std::pair<short, int>) == ^^char);
static_assert(sol::apply_type(^^fab::Mixer, ^^std::tuple<>) == ^^fab::Pod);
static_assert(sol::apply_type(^^fab::Mixer, ^^std::array<int, 3>&) == ^^int&);
static_assert(sol::apply_type(^^fab::Mixer, ^^std::array<int, 3>) == info{});            // rvalue elements
static_assert(sol::apply_type(^^fab::Mixer, ^^const std::array<int, 3>&) == info{});
static_assert(sol::apply_type(^^fab::Mixer, ^^std::tuple<std::unique_ptr<int>>) == ^^void);
static_assert(sol::apply_type(^^fab::Mixer, ^^std::tuple<std::unique_ptr<int>>&) == info{});
static_assert(sol::apply_type(^^fab::Mixer, ^^std::tuple<int&, int&, int&>) == ^^int&);
static_assert(sol::apply_type(^^fab::Mixer, ^^std::tuple<fab::Pod>) == info{});
static_assert(sol::apply_type(^^int (*)(int, double, char), ^^fab::Triple) == info{});
static_assert(sol::apply_type(^^int fab::Pod::*, ^^std::tuple<fab::Pod&>) == ^^int&);
static_assert(sol::apply_nothrow(^^fab::Mixer&, ^^std::tuple<int, long>));
static_assert(!sol::apply_nothrow(^^const fab::Mixer&, ^^std::tuple<int, long>));
static_assert(sol::apply_nothrow(^^fab::Mixer, ^^std::tuple<>));
static_assert(!sol::apply_nothrow(^^fab::Mixer, ^^std::tuple<fab::Pod>));
static_assert(!sol::apply_nothrow(^^fab::Mixer, ^^std::array<int, 3>&));
static_assert(sol::apply_nothrow(^^int fab::Pod::*, ^^std::tuple<fab::Pod&>));

// --- invocation ----------------------------------------------------------------------------------
static_assert(sol::invocation(^^fab::Mixer&, ^^float, {^^int, ^^long}) == "RN");
static_assert(sol::invocation(^^fab::Mixer&, ^^fab::Pod, {^^int, ^^long}) == "-N");      // double -> Pod impossible
static_assert(sol::invocation(^^const fab::Mixer&, ^^int, {^^int, ^^long}) == "R-");
static_assert(sol::invocation(^^fab::Mixer, ^^void, {}) == "RN");
static_assert(sol::invocation(^^fab::Mixer, ^^fab::Pod, {}) == "RN");
static_assert(sol::invocation(^^fab::Mixer, ^^int, {}) == "-N");
static_assert(sol::invocation(^^fab::Mixer, ^^int, {^^fab::Pod}) == "--");
static_assert(sol::invocation(^^int (*)(int), ^^long, {^^short}) == "R-");
static_assert(sol::invocation(^^int (*)(int) noexcept, ^^std::string, {^^short}) == "-N");
static_assert(sol::invocation(^^double fab::Pod::*, ^^const double&, {^^fab::Pod&}) == "RN");
static_assert(sol::invocation(^^int, ^^void, {}) == "--");

// --- conversion_matrix ---------------------------------------------------------------------------
namespace fab {
struct FromInt { FromInt(int) {} };
struct FromIntQuiet { FromIntQuiet(int) noexcept {} operator int() const { return 0; } };
struct Strict { explicit Strict(int) noexcept {} };
}
static_assert(sol::conversion_matrix({^^int, ^^fab::FromInt, ^^fab::FromIntQuiet, ^^fab::Strict, ^^double}) ==
              std::vector<std::string>{"NcN.N", ".N...", "c.N.c", "...N.", "NcN.N"});
static_assert(sol::conversion_matrix({^^fab::Kitten*, ^^fab::Animal*, ^^void*, ^^std::nullptr_t, ^^bool}) ==
              std::vector<std::string>{"NNN.N", ".NN.N", "..N.N", "NNNN.", "....N"});
static_assert(sol::conversion_matrix({^^const char*, ^^std::string, ^^fab::Pod&}) ==
              std::vector<std::string>{"Nc.", ".N.", "..N"});
static_assert(sol::conversion_matrix({}).empty());
static_assert(sol::conversion_matrix({^^void}) == std::vector<std::string>{"N"});

// --- assign_kind / construct_kind / swap_kind ----------------------------------------------------
namespace fab {
struct Sink {
    Sink& operator=(int) noexcept { return *this; }
    Sink& operator=(const char*) { return *this; }
    void operator=(double) && {}
};
struct Build {
    Build() = default;
    Build(int) noexcept {}
    Build(int, int) {}
    explicit Build(const char*) noexcept {}
    int payload = 0;
};
struct Named { std::string s; int n; };   // aggregate
struct Left {};
struct Right {};
void swap(Left&, Right&) noexcept {}
void swap(Right&, Left&) noexcept {}
struct Loud {};
void swap(Loud&, Loud&) {}
struct Half {};
void swap(Half&, Left&) noexcept {}   // only one direction
}
static_assert(sol::assign_kind(^^int&, ^^int) == 'T' && sol::assign_kind(^^int&, ^^double) == 'T');
static_assert(sol::assign_kind(^^int, ^^int) == '-' && sol::assign_kind(^^const int&, ^^int) == '-');
static_assert(sol::assign_kind(^^fab::Pod&, ^^const fab::Pod&) == 'T' && sol::assign_kind(^^fab::Pod, ^^fab::Pod) == 'T');
static_assert(sol::assign_kind(^^fab::Own&, ^^const fab::Own&) == 'a' && sol::assign_kind(^^fab::Own&, ^^fab::Own) == 'N');
static_assert(sol::assign_kind(^^fab::Sink&, ^^int) == 'N' && sol::assign_kind(^^fab::Sink&, ^^const char*) == 'a');
static_assert(sol::assign_kind(^^fab::Sink&, ^^double) == 'N');   // double -> int, then operator=(int)
static_assert(sol::assign_kind(^^fab::Sink, ^^double) == 'a');    // rvalue target: operator=(double) &&
static_assert(sol::assign_kind(^^fab::Sink&, ^^fab::Pod) == '-');
static_assert(sol::assign_kind(^^fab::Sink&, ^^fab::Sink&) == 'T');
static_assert(sol::assign_kind(^^std::string&, ^^const char*) == 'a' && sol::assign_kind(^^std::string&, ^^std::string) == 'N');
static_assert(sol::assign_kind(^^fab::MoveOnly&, ^^fab::MoveOnly&) == '-');

static_assert(sol::construct_kind(^^int, {}) == 'T' && sol::construct_kind(^^int, {^^double}) == 'T');
static_assert(sol::construct_kind(^^int, {^^int, ^^int}) == '-' && sol::construct_kind(^^int&, {}) == '-');
static_assert(sol::construct_kind(^^fab::Pod, {^^const fab::Pod&}) == 'T' && sol::construct_kind(^^fab::Pod, {^^int, ^^double}) == 'T');
static_assert(sol::construct_kind(^^fab::Named, {^^const char*, ^^int}) == 'c' && sol::construct_kind(^^fab::Named, {^^std::string, ^^int}) == 'N');
static_assert(sol::construct_kind(^^fab::Named, {^^int, ^^int}) == '-');
static_assert(sol::construct_kind(^^fab::Build, {}) == 'N' && sol::construct_kind(^^fab::Build, {^^int}) == 'N');
static_assert(sol::construct_kind(^^fab::Build, {^^int, ^^int}) == 'c' && sol::construct_kind(^^fab::Build, {^^const char*}) == 'N');
static_assert(sol::construct_kind(^^fab::Build, {^^fab::Build}) == 'T' && sol::construct_kind(^^fab::Build, {^^fab::Pod}) == '-');
static_assert(sol::construct_kind(^^fab::Own, {^^const fab::Own&}) == 'c' && sol::construct_kind(^^fab::Own, {^^fab::Own}) == 'N');
static_assert(sol::construct_kind(^^const int&, {^^int}) == 'T' && sol::construct_kind(^^int&, {^^int}) == '-');
static_assert(sol::construct_kind(^^std::string, {^^const char*}) == 'c');

static_assert(sol::swap_kind(^^int&, ^^int&) == 'N' && sol::swap_kind(^^int, ^^int) == '-');
static_assert(sol::swap_kind(^^int&, ^^long&) == '-');
static_assert(sol::swap_kind(^^fab::Left&, ^^fab::Right&) == 'N' && sol::swap_kind(^^fab::Right&, ^^fab::Left&) == 'N');
static_assert(sol::swap_kind(^^fab::Loud&, ^^fab::Loud&) == 's');
static_assert(sol::swap_kind(^^fab::Half&, ^^fab::Left&) == '-');
static_assert(sol::swap_kind(^^fab::Own&, ^^fab::Own&) == 'N' && sol::swap_kind(^^const fab::Own&, ^^const fab::Own&) == '-');
static_assert(sol::swap_kind(^^fab::CopyCtorOnly&, ^^fab::CopyCtorOnly&) == 's');
static_assert(sol::swap_kind(^^fab::Pod&, ^^fab::Left&) == '-');

// --- temporary_binding ---------------------------------------------------------------------------
static_assert(sol::temporary_binding(^^const std::string&, ^^const char*) == "DC");
static_assert(sol::temporary_binding(^^const std::string&, ^^std::string&) == "--");
static_assert(sol::temporary_binding(^^const std::string&, ^^std::string) == "DC");     // a prvalue is a temporary
static_assert(sol::temporary_binding(^^std::string_view&&, ^^std::string&) == "DC");
static_assert(sol::temporary_binding(^^const long&, ^^int&) == "DC" && sol::temporary_binding(^^const int&, ^^int&) == "--");
static_assert(sol::temporary_binding(^^int&&, ^^int) == "DC" && sol::temporary_binding(^^int&&, ^^int&&) == "--");
static_assert(sol::temporary_binding(^^int&, ^^long&) == "--");                         // does not compile at all
static_assert(sol::temporary_binding(^^const fab::FromInt&, ^^int) == "DC");
static_assert(sol::temporary_binding(^^const fab::Animal&, ^^fab::Kitten&) == "--");
static_assert(sol::temporary_binding(^^const fab::Animal&, ^^fab::Kitten) == "DC");
static_assert(sol::temporary_binding(^^int, ^^int) == "--" && sol::temporary_binding(^^std::string, ^^const char*) == "--");
static_assert(sol::temporary_binding(^^const int&, ^^std::reference_wrapper<int>) == "--");
static_assert(sol::temporary_binding(^^const int&, ^^fab::FromIntQuiet&) == "DC");

// --- interconvertible_bases ----------------------------------------------------------------------
namespace fab {
struct Head { int id; };
struct Tag {};
struct Packet : Tag, Head {};
struct Fat : Head { int extra; };
struct Poly : Head { virtual ~Poly() = default; };
struct Shy : private Head, protected Tag {};
struct Loop : virtual Tag {};
struct Solo { int x; };
}
static_assert(sol::interconvertible_bases(^^fab::Packet) == std::vector<info>{^^fab::Tag, ^^fab::Head});
static_assert(sol::interconvertible_bases(^^fab::Fat).empty());
static_assert(sol::interconvertible_bases(^^fab::Poly).empty());
static_assert(sol::interconvertible_bases(^^fab::Shy) == std::vector<info>{^^fab::Head, ^^fab::Tag});
static_assert(sol::interconvertible_bases(^^fab::Loop).empty());
static_assert(sol::interconvertible_bases(^^fab::Solo).empty());
static_assert(sol::interconvertible_bases(^^fab::Kitten) == std::vector<info>{^^fab::Cat});

// --- home_of -------------------------------------------------------------------------------------
namespace fab {
int gv = 0;
static int sv = 0;
namespace { int av = 0; struct Hid { int h; void hf(); }; }
namespace deep {}
struct [[=7]] Box {
    int m;
    static int s;
    void f(int p);
    using T = int;
    enum Kind { k0 };
    struct Inner {};
    template <class U> void tf();
};
using BoxAlias = Box;
void fn(int par);
template <class T> struct Tm {};
template <class T> T vt = T{};
consteval std::string local_var() { int local = 0; return sol::home_of(^^local); }
consteval std::string local_class() { struct L { int lm; void lf() {} }; return sol::home_of(^^L) + sol::home_of(^^L::lm) + sol::home_of(^^L::lf); }
}
static_assert(sol::home_of(^^fab::gv) == "NL" && sol::home_of(^^fab::sv) == "NL" && sol::home_of(^^fab::av) == "NL");
static_assert(sol::home_of(^^fab::Box) == "NL" && sol::home_of(^^fab::BoxAlias) == "N-" && sol::home_of(^^fab::deep) == "NL");
static_assert(sol::home_of(^^fab::fn) == "NL" && sol::home_of(^^fab::Tm) == "NL" && sol::home_of(^^fab::vt) == "NL");
static_assert(sol::home_of(^^fab::Box::m) == "C-" && sol::home_of(^^fab::Box::s) == "CL" && sol::home_of(^^fab::Box::f) == "CL");
static_assert(sol::home_of(^^fab::Box::T) == "C-" && sol::home_of(^^fab::Box::Kind) == "CL" && sol::home_of(^^fab::Box::Inner) == "CL");
static_assert(sol::home_of(^^fab::Box::tf) == "CL" && sol::home_of(^^fab::Hid::h) == "C-" && sol::home_of(^^fab::Hid::hf) == "CL");
static_assert(sol::home_of(parameters_of(^^fab::fn)[0]) == "--" && sol::home_of(parameters_of(^^fab::Box::f)[0]) == "--");
static_assert(sol::home_of(annotations_of(^^fab::Box)[0]) == "A-");
static_assert(sol::home_of(bases_of(^^fab::Packet, access_context::unchecked())[1]) == "--");
static_assert(sol::home_of(info{}) == "--" && sol::home_of(reflect_constant(5)) == "--");
static_assert(fab::local_var() == "--" && fab::local_class() == "--C-C-");

// --- access_summary ------------------------------------------------------------------------------
namespace fab {
struct Vault { int open; protected: int guarded; private: int secret; };
struct Shelf { int open; protected: int guarded; };
struct Glass { int open; int clear; };
struct ShelfUser : Shelf { static consteval access_context ctx() { return access_context::current(); } };
struct Closed : private Shelf { static consteval access_context ctx() { return access_context::current(); } };
struct Semi : protected Vault, public Glass {};
struct SemiUser : Semi { static consteval access_context ctx() { return access_context::current(); } };
class Keeper { int k = 0; friend consteval access_context keeper_ctx(); };
consteval access_context keeper_ctx() { return access_context::current(); }
}
static_assert(sol::access_summary(^^fab::Vault, access_context::unprivileged()) == "M");
static_assert(sol::access_summary(^^fab::Vault, access_context::unchecked()) == "");
static_assert(sol::access_summary(^^fab::Glass, access_context::unprivileged()) == "");
static_assert(sol::access_summary(^^fab::Closed, access_context::unprivileged()) == "B");
static_assert(sol::access_summary(^^fab::Closed, fab::Closed::ctx()) == "");
static_assert(sol::access_summary(^^fab::Semi, access_context::unprivileged()) == "B");
static_assert(sol::access_summary(^^fab::Semi, fab::SemiUser::ctx()) == "");
static_assert(sol::access_summary(^^fab::Keeper, access_context::unprivileged()) == "M");
static_assert(sol::access_summary(^^fab::Keeper, fab::keeper_ctx()) == "");
static_assert(sol::access_summary(^^fab::Shelf, fab::ShelfUser::ctx()) == "M");            // Shelf::guarded named through Shelf
static_assert(sol::access_summary(^^fab::Shelf, fab::ShelfUser::ctx().via(^^fab::ShelfUser)) == "@ShelfUser");
static_assert(sol::access_summary(^^fab::Glass, access_context::unprivileged().via(^^fab::Glass)) == "@Glass");
static_assert(sol::access_summary(^^fab::Shelf, access_context::unprivileged().via(^^fab::Closed)) == "M@Closed");
static_assert(sol::access_summary(^^fab::Closed, access_context::unprivileged().via(^^fab::Closed)) == "B@Closed");
static_assert(sol::access_summary(^^fab::Vault, access_context::unchecked().via(^^fab::Semi)) == "@Semi");

// --- private_names / assignment_count ------------------------------------------------------------
namespace fab {
class Ledger {
    int balance = 0;
    static int count;
    void audit() {}
    using Amount = long;
    struct Entry {};
    enum Flag { on };
    int : 4;
    template <class T> void visit(T) {}
    Ledger& operator+=(int) { return *this; }
public:
    int id = 0;
    Ledger() = default;
    Ledger& operator=(int) { return *this; }
    Ledger& operator=(const char*) { return *this; }
    template <class T> Ledger& operator=(T*) { return *this; }
protected:
    int reserve = 0;
private:
    int tail = 0;
};
struct NoAssign { const int c = 0; int& r; };
struct Both { Both& operator=(const Both&) = default; Both& operator=(Both&&) = delete; };
}
static_assert(sol::private_names(^^fab::Ledger) ==
              std::vector<std::string_view>{"balance", "count", "audit", "Amount", "Entry", "Flag", "visit", "tail"});
static_assert(sol::private_names(^^fab::Pod).empty() && sol::private_names(^^fab::Keeper) == std::vector<std::string_view>{"k"});
static_assert(sol::assignment_count(^^fab::Ledger) == 4);    // two user-declared + implicit copy and move
static_assert(sol::assignment_count(^^fab::Pod) == 2 && sol::assignment_count(^^fab::Both) == 2);
static_assert(sol::assignment_count(^^fab::Own) == 2 && sol::assignment_count(^^fab::Sink) == 5);

// --- op_tag --------------------------------------------------------------------------------------
namespace fab {
struct Num {
    int v = 0;
    auto operator<=>(const Num&) const = default;
    bool operator==(const Num&) const = default;
    Num& operator+=(const Num&) { return *this; }
    Num& operator<<=(int) { return *this; }
    Num& operator=(int) { return *this; }
    Num operator-() const { return *this; }
    Num operator~() const { return *this; }
    bool operator!() const { return false; }
    Num& operator--() { return *this; }
    int operator()(int) const { return 0; }
    int operator[](int) const { return 0; }
    Num* operator->() { return this; }
    int operator->*(int) const { return 0; }
    int operator,(int) const { return 0; }
    static void* operator new(std::size_t n) { return ::operator new(n); }
    static void operator delete[](void* p) { ::operator delete[](p); }
    explicit operator bool() const { return true; }
    template <class T> Num operator*(T) const { return *this; }
    void plain() {}
};
Num operator%(Num a, Num) { return a; }
Num operator>>(Num a, int) { return a; }
bool operator&&(Num, Num) { return true; }
bool operator||(Num, int) { return true; }
bool operator>=(Num, int) { return true; }
bool operator!=(Num, int) { return true; }
Num operator^(Num a, Num) { return a; }
Num& operator|=(Num& a, Num) { return a; }
Num& operator++(Num& a) { return a; }
long double operator""_num(long double x) { return x; }
}
static_assert(sol::op_tag(^^fab::Num::operator<=>) == u8"c:<=>" && sol::op_tag(^^fab::Num::operator==) == u8"c:==");
static_assert(sol::op_tag(^^fab::operator>=) == u8"c:>=" && sol::op_tag(^^fab::operator!=) == u8"c:!=");
static_assert(sol::op_tag(^^fab::Num::operator+=) == u8"a:+=" && sol::op_tag(^^fab::Num::operator<<=) == u8"a:<<=");
static_assert(sol::op_tag(^^fab::operator|=) == u8"a:|=");
static_assert(sol::op_tag(^^fab::Num::operator-) == u8"m:-" && sol::op_tag(^^fab::Num::operator~) == u8"m:~");
static_assert(sol::op_tag(^^fab::operator%) == u8"m:%" && sol::op_tag(^^fab::operator>>) == u8"m:>>" && sol::op_tag(^^fab::operator^) == u8"m:^");
static_assert(sol::op_tag(^^fab::Num::operator!) == u8"l:!" && sol::op_tag(^^fab::operator&&) == u8"l:&&" && sol::op_tag(^^fab::operator||) == u8"l:||");
static_assert(sol::op_tag(^^fab::Num::operator--) == u8"s:--" && sol::op_tag(^^fab::operator++) == u8"s:++");
static_assert(sol::op_tag(^^fab::Num::operator()) == u8"x:()" && sol::op_tag(^^fab::Num::operator[]) == u8"x:[]");
static_assert(sol::op_tag(^^fab::Num::operator->) == u8"x:->" && sol::op_tag(^^fab::Num::operator->*) == u8"x:->*");
static_assert(sol::op_tag(^^fab::Num::operator,) == u8"x:," && sol::op_tag(^^fab::Num::operator new) == u8"x:new");
static_assert(sol::op_tag(^^fab::Num::operator delete[]) == u8"x:delete[]");
static_assert(sol::op_tag(^^fab::Num::plain).empty() && sol::op_tag(^^fab::Num::operator bool).empty());
static_assert(sol::op_tag(^^fab::Num::operator*).empty() && sol::op_tag(^^fab::operator""_num).empty());
static_assert(sol::op_tag(^^fab::Num).empty() && sol::op_tag(^^fab::Num::v).empty() && sol::op_tag(info{}).empty());

// --- class_here / namespace_here -----------------------------------------------------------------
static_assert(sol::namespace_here() == ^^::);
namespace fab {
static_assert(sol::namespace_here() == ^^fab);
namespace { static_assert(parent_of(sol::namespace_here()) == ^^fab && !has_identifier(sol::namespace_here())); }
inline namespace v3 { static_assert(sol::namespace_here() == ^^fab::v3); }
consteval info ns_in_function() { return sol::namespace_here(); }
struct Site {
    static constexpr info self = sol::class_here();
    static consteval info in_member() { return sol::class_here(); }
    static consteval info ns_in_member() { return sol::namespace_here(); }
    static consteval info in_local() {
        struct Local { static consteval info get() { return sol::class_here(); } };
        return Local::get();
    }
    struct Nested { static consteval info get() { return sol::class_here(); } };
    template <class T> static consteval info in_template() { return sol::class_here(); }
    consteval info in_nonstatic() const;
};
consteval info Site::in_nonstatic() const { return sol::class_here(); }
template <class T> struct Slot {
    static consteval info get() { return sol::class_here(); }
    static consteval info ns() { return sol::namespace_here(); }
};
union Either { int i; static consteval info get() { return sol::class_here(); } };
namespace deep { consteval info get() { return sol::namespace_here(); } }
}
static_assert(fab::ns_in_function() == ^^fab && fab::deep::get() == ^^fab::deep);
static_assert(fab::Site::self == ^^fab::Site);
static_assert(fab::Site::in_member() == ^^fab::Site);
static_assert(fab::Site::ns_in_member() == ^^fab);
static_assert(is_class_type(fab::Site::in_local()) && identifier_of(fab::Site::in_local()) == "Local");
static_assert(fab::Site::Nested::get() == ^^fab::Site::Nested);
static_assert(fab::Site::in_template<int>() == ^^fab::Site);
static_assert(fab::Site{}.in_nonstatic() == ^^fab::Site);
static_assert(fab::Slot<long>::get() == ^^fab::Slot<long>);
static_assert(fab::Slot<char>::get() == ^^fab::Slot<char>);
static_assert(fab::Slot<long>::ns() == ^^fab && fab::Either::get() == ^^fab::Either);

// --- show ----------------------------------------------------------------------------------------
consteval bool shows(info r) {
    sol::shown s = sol::show(r);
    if (s.text.empty() || s.text.size() != s.u8text.size()) return false;
    for (std::size_t i = 0; i < s.text.size(); ++i)
        if (static_cast<unsigned char>(s.text[i]) != static_cast<unsigned char>(s.u8text[i])) return false;
    return true;
}
constexpr auto closure = [](int x) { return x; };
static_assert(shows(^^int) && shows(^^const fab::Pod*&) && shows(^^std::vector<int>) && shows(^^std::vector));
static_assert(shows(^^fab::Num::operator+=) && shows(^^fab) && shows(^^::) && shows(^^decltype(closure)));
static_assert(shows(reflect_constant(42)) && shows(^^fab::Box::m) && shows(^^fab::Mode::m1) && shows(^^fab::fn));
static_assert(shows(parameters_of(^^fab::Box::f)[0]) && shows(bases_of(^^fab::Packet, access_context::unchecked())[0]));
static_assert(shows(annotations_of(^^fab::Box)[0]) && shows(^^fab::BoxAlias));
static_assert(sol::show(^^int).text != sol::show(^^long).text && sol::show(^^fab::Pod).text != sol::show(^^fab::Box).text);
constexpr sol::shown shown_pod = sol::show(^^fab::Pod);   // must be readable at run time

// --- joined_names --------------------------------------------------------------------------------
namespace fab {
struct Rec { int alpha; const char* beta; int : 3; double gamma; static int not_me; private: char delta = 0; };
struct Rec2 { long alpha, beta, gamma, delta; };
struct One { int only; };
struct Anon { int head; union { int i; float f; }; int : 5; int tail; };
struct None { static int s; void f(); };
}
constexpr info rec_names = sol::joined_names(^^fab::Rec);
static_assert(is_object(rec_names) && type_of(rec_names) == ^^const char[23]);
static_assert(std::string_view([:rec_names:]) == "alpha,beta,gamma,delta" && sizeof([:rec_names:]) == 23);
static_assert(std::string_view(extract<const char*>(rec_names)) == "alpha,beta,gamma,delta");
static_assert(sol::joined_names(^^fab::Rec2) == rec_names);                 // same contents, same object
static_assert(std::addressof([:sol::joined_names(^^fab::Rec2):]) == std::addressof([:rec_names:]));
static_assert(type_of(sol::joined_names(^^fab::One)) == ^^const char[5] && std::string_view([:sol::joined_names(^^fab::One):]) == "only");
static_assert(type_of(sol::joined_names(^^fab::None)) == ^^const char[1] && [:sol::joined_names(^^fab::None):][0] == '\0');
static_assert(sol::joined_names(^^fab::Pod) != rec_names);
static_assert(std::string_view([:sol::joined_names(^^fab::Anon):]) == "head,tail");

// --- end_of --------------------------------------------------------------------------------------
namespace fab {
struct Bits {
    char c;
    int i;
    unsigned a : 3;
    unsigned b : 7;
    unsigned : 0;
    unsigned char w : 8;
    bool flag : 1;
    double d;
    char tail[3];
};
struct Lone { char only; };
}
consteval member_offset end(info cls, std::size_t i) {
    return sol::end_of(nonstatic_data_members_of(cls, access_context::unchecked())[i]);
}
static_assert(end(^^fab::Bits, 0) == member_offset{1, 0} && end(^^fab::Bits, 1) == member_offset{8, 0});
static_assert(end(^^fab::Bits, 2) == member_offset{8, 3} && end(^^fab::Bits, 3) == member_offset{9, 2});
static_assert(end(^^fab::Bits, 4) == member_offset{13, 0} && end(^^fab::Bits, 5) == member_offset{13, 1});
static_assert(end(^^fab::Bits, 6) == member_offset{24, 0} && end(^^fab::Bits, 7) == member_offset{27, 0});
static_assert(end(^^fab::Lone, 0) == member_offset{1, 0} && sol::end_of(^^fab::Pod::b) == member_offset{16, 0});
static_assert(std::same_as<decltype(sol::end_of(^^fab::Pod::a)), member_offset>);

int main() {
    if (shown_pod.text.empty() || shown_pod.u8text.size() != shown_pod.text.size()) return 1;
    if (std::memcmp(shown_pod.text.data(), shown_pod.u8text.data(), shown_pod.text.size()) != 0) return 1;
    if (std::strcmp([:rec_names:], "alpha,beta,gamma,delta") != 0) return 1;
    std::puts("PASS");
}
