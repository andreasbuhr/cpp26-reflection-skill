#!/bin/bash
# hidden check for task 10: the header must compile alone, then pass the static and runtime tests
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
g++ -std=c++26 -freflection -Wno-invalid-offsetof -I. _check/test.cpp -o _check/test
./_check/test
