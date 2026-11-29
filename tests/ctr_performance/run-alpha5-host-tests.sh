#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cxx=${CXX:-g++}
for name in proto art; do
    "$cxx" -std=c++17 -DO3DS_TEST_ALPHA5 -ffunction-sections -fdata-sections -Isrc \
        "tests/ctr_performance/alpha5_${name}_test.cc" -Wl,--gc-sections -o "$tmp/$name"
    "$tmp/$name"
done
