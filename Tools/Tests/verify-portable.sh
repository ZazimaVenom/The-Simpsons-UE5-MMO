#!/bin/sh
# Requires a C++20 compiler, libcrypto headers, Python 3 and Pillow.
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 -B source_check.py
python3 -B nxt_editor_test.py
python3 -B packaged_login_test.py
python3 -B packaged_slots_test.py
sh sim-test.sh
cxx=${CXX:-c++}
for test in wire_test town_test town_wire_test raid_test raid_wire_test planet_test \
    midway_test midway_wire_test midway_economy_test adventure_art_test stage_fx_test reel_rules_test backdrop_test today_test nxt_menu_test family_progress_test family_sim_test family_wire_test family_board_test family_buildings_test quest_save_test quest_board_test story_rules_test \
    night_sim_test night_wire_test night_awards_test night_board_test crew_rules_test crew_walk_test crew_saves_test crew_raid_test
do
    "$cxx" -std=c++20 -O2 -Wall -Wextra -Werror -Wpedantic \
        -I../../Plugins/SimpsonsGame/Source/SimpsonsGame/Public "$test.cpp" -o "$tmp/$test"
    "$tmp/$test"
done
"$cxx" -std=c++20 -O2 -Wall -Wextra -Werror -Wpedantic ../AuthTests/auth_test.cpp -lcrypto -o "$tmp/auth"
"$tmp/auth"

python3 -B ../CrewArt/check.py
python3 -B ../NightArt/check.py
python3 -B ../NightScore/check.py
python3 -B ../FamilyCast/check.py
python3 -B quest_art_test.py
python3 -B reel_art_test.py
python3 -B town_footprints_test.py
python3 -B server_scenario.py
python3 -B town_host_test.py
python3 -B home_navigation_test.py
python3 -B planet_host_test.py
python3 -B midway_host_test.py
python3 -B today_host_test.py
python3 -B nxt_audio_test.py
python3 -B family_host_test.py
python3 -B quest_host_test.py
python3 -B shop_host_test.py
python3 -B reel_host_test.py
python3 -B night_host_test.py
python3 -B crew_host_test.py
python3 -B night_editor_test.py
