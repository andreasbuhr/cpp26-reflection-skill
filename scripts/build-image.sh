#!/usr/bin/env bash
# Build the compiler image used by all tasks. Usage: scripts/build-image.sh [GCC_SNAPSHOT]
# Snapshots: https://gcc.gnu.org/pub/gcc/snapshots/ (e.g. 17-20261220, or a release branch snapshot).
set -euo pipefail
cd "$(dirname "$0")/.."
SNAP="${1:-17-20261220}"
docker build --build-arg GCC_SNAPSHOT="$SNAP" -t cpp26-reflection-gcc:"$SNAP" -t cpp26-reflection-gcc:latest docker
docker run --rm cpp26-reflection-gcc:latest g++ --version | head -1
