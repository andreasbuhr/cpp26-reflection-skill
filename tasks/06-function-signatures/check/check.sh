#!/bin/bash
# hidden check for task 06: the solution header must compile alone; test.cpp holds static_asserts and runtime checks
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
g++ -std=c++26 -freflection -I. _check/test.cpp -o _check/test
./_check/test
