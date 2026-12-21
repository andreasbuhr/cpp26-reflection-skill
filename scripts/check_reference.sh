#!/usr/bin/env bash
# Verify that a task is solvable with the current compiler image:
# run the task's hidden check against tasks/<task>/reference/.
# Usage: scripts/check_reference.sh tasks/01-foo [more tasks...]   (no args = all tasks)
set -uo pipefail
cd "$(dirname "$0")/.."
IMAGE="${CPP26_IMAGE:-cpp26-reflection-gcc:latest}"
[ $# -eq 0 ] && set -- tasks/[0-9]*/
rc=0
for t in "$@"; do
  t="${t%/}"
  w="$(mktemp -d)"
  [ -d "$t/files" ] && cp -R "$t/files/." "$w/"
  cp -R "$t/reference/." "$w/"
  cp -R "$t/check" "$w/_check"
  if out=$(docker run --rm --network none -v "$w":/work "$IMAGE" bash _check/check.sh 2>&1); then
    echo "ok    $t"
  else
    echo "FAIL  $t"; echo "$out" | grep -E "error|FAIL|note:|assert" | head -${VERBOSE_LINES:-25}; rc=1
  fi
done
exit $rc
