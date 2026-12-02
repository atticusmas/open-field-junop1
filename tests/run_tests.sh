#!/bin/sh
# junop1's checks on a computer: the voice (junop1/junop1_dsp.h, the very code the pack runs) under the address and
# undefined-behaviour sanitizers. Needs a C++17 compiler and nothing else.
#   sh tests/run_tests.sh
# sim_junop1: 40 patches (both sides, every switch), six voices a chord, 240 blocks each; one checksum a patch, held to
# tests/checksums.txt (the same sums the unit's compiler gives in a Blackfin simulator).
# gate_test: the envelope at a stolen voice and at a note shorter than a block.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
CXX=${CXX:-c++}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
FLAGS="-std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all"
$CXX $FLAGS -DON_MAC "$HERE/sim_junop1.cpp" -o "$WORK/sim_junop1"
$CXX $FLAGS "$HERE/gate_test.cpp" -o "$WORK/gate_test"
"$WORK/sim_junop1" | grep '^patch' > "$WORK/sums.txt"
if cmp -s "$WORK/sums.txt" "$HERE/checksums.txt"; then
  echo "sim_junop1: the same, $(wc -l < "$WORK/sums.txt" | tr -d ' ') patches"
else
  echo "sim_junop1: DIFFERS from tests/checksums.txt"; diff "$HERE/checksums.txt" "$WORK/sums.txt" || true; exit 1
fi
"$WORK/gate_test"
