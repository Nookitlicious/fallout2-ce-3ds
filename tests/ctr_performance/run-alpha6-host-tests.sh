#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
${CXX:-g++} -std=c++17 -DO3DS_TEST_ALPHA6 -ffunction-sections -fdata-sections -Isrc tests/ctr_performance/alpha6_art_test.cc -Wl,--gc-sections -o "$tmp/art"
"$tmp/art"
