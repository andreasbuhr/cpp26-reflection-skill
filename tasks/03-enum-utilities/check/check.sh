#!/bin/bash
# hidden check for task 03: the header must compile alone, satisfy every static_assert and pass the runtime part
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
g++ -std=c++26 -freflection -I. _check/test.cpp -o _check/test
./_check/test
