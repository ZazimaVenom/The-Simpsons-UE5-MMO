@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "B=%TEMP%\SimpsonsTest_%RANDOM%_%RANDOM%"
mkdir "%B%" || exit /b 1
set "result=1"
for %%T in (sim-test wire_test town_test town_wire_test raid_test raid_wire_test planet_test) do (
  cl /nologo /std:c++20 /EHsc /O2 /W4 /WX /permissive- /I"..\..\Plugins\SimpsonsGame\Source\SimpsonsGame\Public" "%%T.cpp" /Fo"%B%\%%T.obj" /Fe"%B%\%%T.exe"
  if errorlevel 1 goto cleanup
  "%B%\%%T.exe"
  if errorlevel 1 goto cleanup
)
python -c "import PIL" >nul 2>&1
if errorlevel 1 (
  echo SKIP sprite footprint checks. Install Python 3 and Pillow to run them.
) else (
  python -B town_footprints_test.py
  if errorlevel 1 goto cleanup
)
python -c "import sys; assert sys.version_info >= (3, 10)" >nul 2>&1
if errorlevel 1 (
  echo SKIP host adapters. Install Python 3.10 or later to run them.
) else (
  for %%T in (packaged_login_test packaged_slots_test server_scenario town_host_test home_navigation_test planet_host_test) do (
    python -B %%T.py
    if errorlevel 1 goto cleanup
  )
)
set "result=0"
:cleanup
for %%T in (sim-test wire_test town_test town_wire_test raid_test raid_wire_test planet_test) do del /q "%B%\%%T.exe" "%B%\%%T.obj" 2>nul
rmdir "%B%"
popd
exit /b %result%
