#include <meta>
enum class E { red [[=1]] };
static_assert(annotations_of(^^E::red).size() == 1);
