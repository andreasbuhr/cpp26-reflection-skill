#!/bin/bash
# hidden check for task 13: the header compiles alone, every static_assert holds, run-time part prints PASS
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
g++ -std=c++26 -freflection -I. _check/test.cpp -o _check/test
./_check/test
