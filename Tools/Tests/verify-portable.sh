#!/bin/sh
# Requires a C++20 compiler, libcrypto headers, Python 3 and Pillow.
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 -B source_check.py
python3 -B packaged_login_test.py
python3 -B packaged_slots_test.py
sh sim-test.sh
cxx=${CXX:-c++}
for test in wire_test town_test town_wire_test raid_test raid_wire_test planet_test
do
    "$cxx" -std=c++20 -O2 -Wall -Wextra -Werror -Wpedantic \
        -I../../Plugins/SimpsonsGame/Source/SimpsonsGame/Public "$test.cpp" -o "$tmp/$test"
    "$tmp/$test"
done
"$cxx" -std=c++20 -O2 -Wall -Wextra -Werror -Wpedantic ../AuthTests/auth_test.cpp -lcrypto -o "$tmp/auth"
"$tmp/auth"

python3 -B town_footprints_test.py
python3 -B server_scenario.py
python3 -B town_host_test.py
python3 -B home_navigation_test.py
python3 -B planet_host_test.py
