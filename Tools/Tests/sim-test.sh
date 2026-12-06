#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wpedantic -Wshadow -O2 -I../../Plugins/SimpsonsGame/Source/SimpsonsGame/Public sim-test.cpp -o "$tmp/sim-test"
"$tmp/sim-test"
