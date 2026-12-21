#!/bin/bash
# hidden check for task 05: the solution header must compile alone and satisfy every static_assert
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/test.cpp
echo PASS
