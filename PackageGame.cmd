@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem The Simpsons UE5 - Windows x64 shipping package.
rem Run the editor's Simpsons Setup once, save, and close the editor first.
rem Optional custom engine: set "UE_ROOT=D:\Epic Games\UE_5.8"
rem Use PackageGame.cmd /noPause for CI. VerifySetup.cmd runs the tests only.
set "QUIET_EXIT="
set "TEST_ONLY="
set "RC=1"
set "PUSHED="
:args
if "%~1"=="" goto start
if /i "%~1"=="/noPause" goto quiet
if /i "%~1"=="/verifyOnly" goto verifyMode
echo Usage: PackageGame.cmd [/noPause]
exit /b 2
:quiet
set "QUIET_EXIT=1"
shift
goto args
:verifyMode
set "TEST_ONLY=1"
shift
goto args

:start
if /i "%PROCESSOR_ARCHITECTURE%"=="AMD64" goto windows64
if /i "%PROCESSOR_ARCHITEW6432%"=="AMD64" goto windows64
echo This project targets 64-bit Windows on x64 hardware.
goto finish
:windows64
pushd "%~dp0"
if not "%ERRORLEVEL%"=="0" goto noFolder
set "PUSHED=1"
set "PROJECT=%CD%\SimpsonsUE5.uproject"
set "OUTPUT=%CD%\Packaged"
set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
if not exist "%PS%" goto noPS
if not exist "%PROJECT%" goto incomplete
if not exist "VerifyPackagedGame.cmd" goto incomplete
if not exist "Plugins\SimpsonsGame\SimpsonsGame.uplugin" goto incomplete
if not exist "Source\SimpsonsUE5Editor.Target.cs" goto incomplete
if not exist "Config\DefaultEngine.ini" goto incomplete
if not exist "Config\DefaultGame.ini" goto incomplete

rem A supplied UE_ROOT takes priority. Do not silently substitute another version.
if defined UE_ROOT goto found
if defined ProgramW6432 if exist "%ProgramW6432%\Epic Games\UE_5.8\Engine\Build\Build.version" set "UE_ROOT=%ProgramW6432%\Epic Games\UE_5.8"
if defined UE_ROOT goto found
if exist "%ProgramFiles%\Epic Games\UE_5.8\Engine\Build\Build.version" set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.8"
if defined UE_ROOT goto found
for /f "tokens=2,*" %%A in ('reg.exe query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8" /v InstalledDirectory /reg:64 2^>nul') do if /i "%%A"=="REG_SZ" set "UE_ROOT=%%B"
if not defined UE_ROOT goto noEngine
:found
for %%I in ("%UE_ROOT%") do set "UE_ROOT=%%~fI"
set "BUILD=%UE_ROOT%\Engine\Build\BatchFiles\Build.bat"
set "UAT=%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat"
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if not exist "%BUILD%" goto noEngine
if not exist "%UAT%" goto noEngine
if not exist "%UE_ROOT%\Engine\Build\Build.version" goto noEngine
"%PS%" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $v=Get-Content -LiteralPath (Join-Path $env:UE_ROOT 'Engine\Build\Build.version') -Raw -Encoding UTF8 | ConvertFrom-Json; if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 8) {throw 'UE 5.8 is required.'}"
if not "%ERRORLEVEL%"=="0" goto noEngine

echo [1/3] Building SimpsonsUE5Editor for Win64 Development.
echo Engine folder is "%UE_ROOT%"
call "%BUILD%" SimpsonsUE5Editor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE
if not "%ERRORLEVEL%"=="0" goto buildFailed
if not exist "%EDITOR%" goto noEngine

echo [2/3] Checking the imported game, maps, and startup settings.
for %%I in ("Maps\MainMenu.umap" "Maps\DreamWorld.umap" "Art\M_Dream.uasset" "Art\Title.uasset" "Art\White.uasset" "Art\TownBuildings.uasset" "Art\DreamAtlas.uasset" "Art\TownSky.uasset" "Art\PlanetSky.uasset" "Art\PlanetIcons.uasset" "Audio\Music_B04_01.uasset") do if not exist "Content\Simpsons\%%~I" goto setupRequired
"%PS%" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $d=Split-Path -LiteralPath $env:PROJECT; $ini=Get-Content -LiteralPath (Join-Path $d 'Config\DefaultEngine.ini') -Raw -Encoding UTF8; foreach ($k in 'GameDefaultMap','EditorStartupMap') {if ($ini -notmatch ('(?im)^\s*'+$k+'\s*=\s*\x22?/Game/Simpsons/Maps/MainMenu(?:\.MainMenu)?\x22?\s*$')) {throw ('Check '+$k)}}; if ($ini -notmatch '(?im)^\s*GameInstanceClass\s*=\s*\x22?/Script/SimpsonsGame\.DreamInstance\x22?\s*$') {throw 'Check GameInstanceClass'}"
if not "%ERRORLEVEL%"=="0" goto setupRequired
if defined TEST_ONLY goto tests

echo [3/3] Building, cooking, staging, and archiving Shipping for Win64.
call "%UAT%" BuildCookRun -project="%PROJECT%" -noP4 -unattended -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -map=/Game/Simpsons/Maps/MainMenu+/Game/Simpsons/Maps/DreamWorld -stage -pak -iostore -compressed -prereqs -archive -archivedirectory="%OUTPUT%"
if not "%ERRORLEVEL%"=="0" goto packageFailed
if exist "%OUTPUT%\Windows\SimpsonsUE5.exe" goto packed
if exist "%OUTPUT%\WindowsNoEditor\SimpsonsUE5.exe" goto packed
echo AutomationTool returned success but the archived launcher was not found.
goto finish
:packed
echo Verifying the archived Shipping executable.
call "%~dp0VerifyPackagedGame.cmd" /noPause
if not "%ERRORLEVEL%"=="0" goto packageCheckFailed
echo Shipping host and client package is under "%OUTPUT%".
set "RC=0"
goto finish

:tests
echo [3/3] Checking content, accounts, bot towns, world map, live invasions and plot alignment.
set "REPORT=%CD%\Saved\Automation\Setup-%RANDOM%-%RANDOM%"
if exist "%REPORT%" goto tests
mkdir "%REPORT%"
if not "%ERRORLEVEL%"=="0" goto testFailed
echo Automation report folder is "%REPORT%"
"%EDITOR%" "%PROJECT%" -unattended -nop4 -nosplash -nosound -NullRHI -stdout -FullStdOutLogOutput -ExecCmds="Automation RunTests Simpsons.Setup.ImportedContent+TheSimpsonsUE5.Accounts.Credentials+TheSimpsonsUE5.Towns.BotData+TheSimpsonsUE5.WorldMap.Layout+TheSimpsonsUE5.Towns.LiveInvasion+TheSimpsonsUE5.Towns.PlotAlignment+TheSimpsonsUE5.Invasions.Board+TheSimpsonsUE5.Planet.Board+TheSimpsonsUE5.Planet.Ledger;Quit" -TestExit="Automation Test Queue Empty" -ReportExportPath="%REPORT%"
if not "%ERRORLEVEL%"=="0" goto testFailed
if not exist "%REPORT%\index.json" goto testFailed
rem A successful process exit alone does not prove that all tests ran.
"%PS%" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $r=Get-Content -LiteralPath (Join-Path $env:REPORT 'index.json') -Raw -Encoding UTF8 | ConvertFrom-Json; foreach ($n in 'Simpsons.Setup.ImportedContent','TheSimpsonsUE5.Accounts.Credentials','TheSimpsonsUE5.Towns.BotData','TheSimpsonsUE5.WorldMap.Layout','TheSimpsonsUE5.Towns.LiveInvasion','TheSimpsonsUE5.Towns.PlotAlignment','TheSimpsonsUE5.Invasions.Board','TheSimpsonsUE5.Planet.Board','TheSimpsonsUE5.Planet.Ledger') { $t=@($r.tests | Where-Object { $_.fullTestPath -eq $n }); if ($t.Count -ne 1 -or $t[0].state -ne 'Success') {throw ('Missing or unsuccessful test '+$n)} }; if ($r.failed -gt 0) {throw 'An automation test failed'}"
if not "%ERRORLEVEL%"=="0" goto testFailed
echo All nine Unreal automation tests passed.
set "RC=0"
goto finish

:noFolder
echo Failed to open the folder containing this script.
goto finish
:noPS
echo Windows PowerShell is required to check the engine, project, and automation report.
goto finish
:incomplete
echo Missing source, configuration, plugin or project descriptor. Unzip the complete project.
goto finish
:noEngine
echo UE 5.8 was not found or its installation is incomplete.
echo Set UE_ROOT to the folder containing Engine, for example D:\Epic Games\UE_5.8.
goto finish
:buildFailed
echo Editor build failed. Close Unreal Editor and review the compiler output above.
goto finish
:setupRequired
echo Setup is missing or incomplete. Open SimpsonsUE5.uproject and click Simpsons Setup.
echo Save all assets and settings, close Unreal Editor, and run this command again.
goto finish
:packageCheckFailed
echo The game was archived but did not pass the packaged login check.
echo Run VerifyPackagedGame.cmd to retest that archive without rebuilding.
goto finish
:packageFailed
echo Packaging failed. Review the AutomationTool output above.
goto finish
:testFailed
echo One or more automation tests failed or did not run. Check the log and report in "%REPORT%".
:finish
if defined PUSHED popd
if not defined QUIET_EXIT pause
endlocal & exit /b %RC%
