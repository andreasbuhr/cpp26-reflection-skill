#!/bin/bash
# hidden check for task 18: the header must compile alone, pass the static and runtime tests,
# and reject invalid specs at compile time with the required message
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
g++ -std=c++26 -freflection -I. _check/test.cpp -o _check/test
./_check/test

# a spec with problems: usage<T> / parse<T> must not compile, and the diagnostics must name the first problem
for mode in USE_PARSE USE_USAGE; do
  if g++ -std=c++26 -freflection -I. -D$mode -fsyntax-only _check/invalid.cpp 2> _check/invalid_$mode.log; then
    echo "FAIL: invalid.cpp compiled with -D$mode"; exit 1
  fi
  if ! grep -qF "invalid cli spec: duplicate short name '-x' for '--second-one'" _check/invalid_$mode.log; then
    echo "FAIL: required text missing from the compiler output (-D$mode)"; exit 1
  fi
done
# the same file without a use of usage/parse must compile: problems<T> alone is never an error
g++ -std=c++26 -freflection -I. -fsyntax-only _check/invalid.cpp
echo PASS-ALL
