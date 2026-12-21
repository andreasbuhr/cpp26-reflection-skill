#include <meta>
using Nothing = void;
struct I { Nothing set(Nothing*); Nothing* m; };
static_assert(return_type_of(^^I::set) != (^^void));            // the alias is kept
static_assert(dealias(return_type_of(^^I::set)) == (^^void));
static_assert(type_of(parameters_of(^^I::set)[0]) == (^^void*)); // type_of is not affected
static_assert(type_of(^^I::m) == (^^void*));
