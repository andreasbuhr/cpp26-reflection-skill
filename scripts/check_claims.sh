#!/bin/sh
# Verify every claim of the skill against the compiler image.
#   skill/claims/NN_name.ok.cpp    must compile
#   skill/claims/NN_name.bad.cpp   must fail, with a diagnostic matching the regex after "// expect:"
# The number NN is the rule's position in SKILL.md. Run after changing the skill or the compiler.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
IMAGE=${CPP26_IMAGE:-cpp26-reflection-gcc:latest}
docker run --rm --network none -v "$REPO/skill/claims:/claims:ro" -w /tmp "$IMAGE" sh -c '
bad=0
for f in /claims/*.cpp; do
  n=$(basename "$f")
  out=$(g++ -std=c++26 -freflection -fsyntax-only "$f" 2>&1); rc=$?
  case "$n" in
    *.ok.cpp)  [ $rc -eq 0 ] && echo "ok    $n" || { echo "FAIL  $n (should compile)"; echo "$out" | grep error | head -3; bad=1; } ;;
    *.bad.cpp) want=$(sed -n "1s,^// expect: ,,p" "$f")
               if [ $rc -ne 0 ] && echo "$out" | grep -E "error" | grep -Eq "$want"; then echo "ok    $n"
               else echo "FAIL  $n (should fail with: $want)"; echo "$out" | grep error | head -3; bad=1; fi ;;
  esac
done
exit $bad'
