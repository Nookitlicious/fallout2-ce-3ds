#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror -I src tests/o3ds_host/new_controls.cc -o "$tmp/new_controls"
"$tmp/new_controls"
