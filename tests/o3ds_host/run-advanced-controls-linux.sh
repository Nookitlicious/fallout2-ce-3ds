#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
${CXX:-g++} -std=c++17 -Wall -Wextra -Werror -Isrc tests/o3ds_host/advanced_controls.cc -o "$tmp/advanced-controls"
"$tmp/advanced-controls"
