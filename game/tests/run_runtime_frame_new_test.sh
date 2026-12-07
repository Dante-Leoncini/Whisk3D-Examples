#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CXX=${CXX:-g++}
TMP=${TMPDIR:-/tmp}/w3d-runtime-frame-new-test.$$
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP"

"$CXX" -std=c++03 -O2 -Wall -Wextra -Werror -pedantic -I"$ROOT/game" \
    "$ROOT/game/tests/runtime_frame_new_test.cpp" -o "$TMP/test"
"$TMP/test"
