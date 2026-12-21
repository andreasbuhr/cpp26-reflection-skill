#!/bin/bash
set -e
echo '#include "solution.hpp"' > _check/alone.cpp
g++ -std=c++26 -freflection -I. -fsyntax-only _check/alone.cpp
# the task demands expansion statements: at least 10 of them
n=$(grep -o 'template[[:space:]]*for[[:space:]]*(' solution.hpp | wc -l)
if [ "$n" -lt 10 ]; then echo "FAIL: only $n expansion statements in solution.hpp (error)"; exit 1; fi
g++ -std=c++26 -freflection -I. _check/test.cpp -o _check/test
./_check/test
