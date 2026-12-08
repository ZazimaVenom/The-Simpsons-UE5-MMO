@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "B=%TEMP%\SimpsonsTest_%RANDOM%_%RANDOM%"
mkdir "%B%" || exit /b 1
set "result=1"
for %%T in (sim-test wire_test town_test town_wire_test raid_test raid_wire_test planet_test midway_test midway_wire_test midway_economy_test adventure_art_test stage_fx_test reel_rules_test backdrop_test today_test nxt_menu_test family_progress_test family_sim_test family_wire_test family_board_test family_buildings_test quest_save_test quest_board_test story_rules_test night_sim_test night_wire_test night_awards_test night_board_test crew_rules_test crew_walk_test crew_saves_test crew_raid_test) do (
  cl /nologo /std:c++20 /utf-8 /EHsc /O2 /W4 /WX /permissive- /I"..\..\Plugins\SimpsonsGame\Source\SimpsonsGame\Public" "%%T.cpp" /Fo"%B%\%%T.obj" /Fe"%B%\%%T.exe"
  if errorlevel 1 goto cleanup
  "%B%\%%T.exe"
  if errorlevel 1 goto cleanup
)
python -c "import sys, PIL; assert sys.version_info >= (3, 10)" >nul 2>&1
if errorlevel 1 (
  echo SKIP source and artwork checks. Install Python 3.10 or later and Pillow to run them.
) else (
  python -B source_check.py
  if errorlevel 1 goto cleanup
  python -B ..\CrewArt\check.py
  if errorlevel 1 goto cleanup
  python -B ..\NightArt\check.py
  if errorlevel 1 goto cleanup
  python -B ..\FamilyCast\check.py
  if errorlevel 1 goto cleanup
  python -B quest_art_test.py
  if errorlevel 1 goto cleanup
  python -B reel_art_test.py
  if errorlevel 1 goto cleanup
  python -B town_footprints_test.py
  if errorlevel 1 goto cleanup
)
python -c "import sys; assert sys.version_info >= (3, 10)" >nul 2>&1
if errorlevel 1 (
  echo SKIP host adapters. Install Python 3.10 or later to run them.
) else (
  python -B ..\NightScore\check.py
  if errorlevel 1 goto cleanup
  for %%T in (nxt_editor_test packaged_login_test packaged_slots_test server_scenario town_host_test home_navigation_test planet_host_test midway_host_test today_host_test nxt_audio_test family_host_test quest_host_test shop_host_test reel_host_test night_host_test crew_host_test night_editor_test) do (
    python -B %%T.py
    if errorlevel 1 goto cleanup
  )
)
set "result=0"
:cleanup
for %%T in (sim-test wire_test town_test town_wire_test raid_test raid_wire_test planet_test midway_test midway_wire_test midway_economy_test adventure_art_test stage_fx_test reel_rules_test backdrop_test today_test nxt_menu_test family_progress_test family_sim_test family_wire_test family_board_test family_buildings_test quest_save_test quest_board_test story_rules_test night_sim_test night_wire_test night_awards_test night_board_test crew_rules_test crew_walk_test crew_saves_test crew_raid_test) do del /q "%B%\%%T.exe" "%B%\%%T.obj" 2>nul
rmdir "%B%"
popd
exit /b %result%
