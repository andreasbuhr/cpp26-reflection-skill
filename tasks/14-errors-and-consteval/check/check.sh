#!/bin/bash
# hidden check for task 14: header compiles alone, test passes at compile time and run time,
# and the three negative files are rejected with the custom message in the diagnostics
set -e
CXX="g++ -std=c++26 -freflection -I."
echo '#include "solution.hpp"' > _check/alone.cpp
$CXX -fsyntax-only _check/alone.cpp
$CXX _check/test.cpp -o _check/test

# negative tests: each case must compile without -DBREAK and fail with it, mentioning the message
neg() {  # neg <case> <expected message>
    $CXX -fsyntax-only -DCASE=$1 _check/negative.cpp
    if $CXX -fsyntax-only -DCASE=$1 -DBREAK _check/negative.cpp 2> _check/neg$1.log; then
        echo "FAIL: negative case $1 compiled"; exit 1
    fi
    if ! grep -qF "$2" _check/neg$1.log; then
        echo "FAIL: negative case $1: diagnostics do not contain: $2"; exit 1
    fi
}
neg 1 "ballast tank count must be even"
neg 2 "Mooring: raw pointer members: bollard, chain"
neg 3 "Hatch: raw pointer members: hinge"

./_check/test
