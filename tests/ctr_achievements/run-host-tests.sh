#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/ledger" "$tmp/scan"
${CXX:-g++} -std=c++17 -Isrc tests/ctr_achievements/ledger_test.cc -o "$tmp/ledger-test"
"$tmp/ledger-test" "$tmp/ledger"
${CXX:-g++} -std=c++17 -D__3DS__ -Itests/ctr_achievements/sdk-stubs -Isrc tests/ctr_achievements/scan_test.cc -o "$tmp/scan-test"
(cd "$tmp/scan" && "$tmp/scan-test")
# Syntax only: fake SDK declarations are NOT a substitute for a real 3DS build.
printf '#include "platform/ctr/ctr_achievements_menu.h"\n' > "$tmp/menu.cc"
${CXX:-g++} -std=c++17 -D__3DS__ -Itests/ctr_achievements/sdk-stubs -Isrc -fsyntax-only src/combat.cc src/inventory.cc "$tmp/menu.cc"
echo 'PASS: modified source and achievement menu syntax with host SDK shims'
