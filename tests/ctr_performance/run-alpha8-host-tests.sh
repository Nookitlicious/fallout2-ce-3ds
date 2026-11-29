#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
${CXX:-g++} -std=c++17 -DO3DS_TEST_ALPHA7 -DO3DS_TEST_ALPHA8 -DO3DS_TEST_ARCHIVE_POOL -ffunction-sections -fdata-sections -Isrc -Itests/ctr_performance/host-stubs tests/ctr_performance/alpha8_archive_test.cc src/dfile.cc -Wl,--gc-sections,--wrap=malloc,--wrap=inflate -lz -o "$tmp/archive-test"
"$tmp/archive-test" "$tmp/test.dat"
