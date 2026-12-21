#include <meta>
#include <vector>
struct C { C(); bool operator==(const C&) const; operator int() const; };
int operator""_tok(unsigned long long);
static_assert(!has_identifier(^^std::vector<int>) && identifier_of(template_of(^^std::vector<int>)) == "vector");
static_assert(!has_identifier(^^const C) && has_identifier(remove_cv(^^const C)));
static_assert(!has_identifier(^^C::operator==) && !has_identifier(^^C::operator int));
static_assert(has_identifier(^^operator""_tok) && is_literal_operator(^^operator""_tok));
