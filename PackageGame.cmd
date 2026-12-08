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
for %%I in ("Art\Crew_Cast.uasset" "Art\Crew_Green.uasset" "Art\Night_Icons.uasset" "Art\Night_Plow.uasset" "Art\Night_Sky.uasset" "Art\Night_Space.uasset" "Audio\Night_Theme.uasset" "Audio\Night_Jazz.uasset" "Audio\Night_Win.uasset" "Audio\Night_Miss.uasset" "Audio\Night_Note0.uasset" "Audio\Night_Note1.uasset" "Audio\Night_Note2.uasset" "Audio\Night_Note3.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Block Party or After Dark content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\Airship.uasset" "Art\Apu.uasset" "Art\Barney.uasset" "Art\Bart.uasset" "Art\BartRun0.uasset" "Art\BartRun1.uasset" "Art\BartRun2.uasset" "Art\BartRun3.uasset" "Art\BartRun4.uasset" "Art\BartRun5.uasset" "Art\BartRun6.uasset" "Art\BartRun7.uasset" "Art\Bartman.uasset" "Art\Bartzilla.uasset" "Art\BartzillaRun0.uasset" "Art\BartzillaRun1.uasset" "Art\BartzillaRun2.uasset" "Art\BartzillaRun3.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\Basketball.uasset" "Art\Bedroom.uasset" "Art\Blood.uasset" "Art\BloodBart.uasset" "Art\BloodBartRun0.uasset" "Art\BloodBartRun1.uasset" "Art\BloodBartRun2.uasset" "Art\BloodBartRun3.uasset" "Art\BlueZ.uasset" "Art\Boss.uasset" "Art\Building.uasset" "Art\Burns.uasset" "Art\Cat.uasset" "Art\City.uasset" "Art\Debris.uasset" "Art\Door.uasset" "Art\Egg.uasset" "Art\FairyLisa.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\Family.uasset" "Art\FloorTile.uasset" "Art\Frog.uasset" "Art\Germ.uasset" "Art\GreenRival.uasset" "Art\HUD.uasset" "Art\Hazard.uasset" "Art\Helicopter.uasset" "Art\HeroBart.uasset" "Art\HeroBartRun0.uasset" "Art\HeroBartRun1.uasset" "Art\HeroBartRun2.uasset" "Art\HeroBartRun3.uasset" "Art\Hit.uasset" "Art\Homework.uasset" "Art\Imp.uasset" "Art\Itchy.uasset" "Art\Itchy2.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\ItchyBart.uasset" "Art\ItchyBartRun0.uasset" "Art\ItchyBartRun1.uasset" "Art\ItchyBartRun2.uasset" "Art\ItchyBartRun3.uasset" "Art\ItchyMouse.uasset" "Art\Life.uasset" "Art\Logo.uasset" "Art\Mailbox.uasset" "Art\Mouse.uasset" "Art\Night.uasset" "Art\Page.uasset" "Art\PageFlutter0.uasset" "Art\PageFlutter1.uasset" "Art\PageFlutter2.uasset" "Art\PageFlutter3.uasset" "Art\PageFlutter4.uasset" "Art\PageFlutter5.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\PageFlutter6.uasset" "Art\PageFlutter7.uasset" "Art\Paper.uasset" "Art\Plane.uasset" "Art\Projectile.uasset" "Art\Radar.uasset" "Art\Reel_1.uasset" "Art\Reel_2.uasset" "Art\Reel_3.uasset" "Art\Reel_4.uasset" "Art\Reel_5.uasset" "Art\Reel_6.uasset" "Art\Reel_7.uasset" "Art\Reel_8.uasset" "Art\Reel_9.uasset" "Art\Rotor.uasset" "Art\Shadow.uasset" "Art\Shield.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\Smithers.uasset" "Art\SmithersEncore.uasset" "Art\Street.uasset" "Art\Tank.uasset" "Art\Television.uasset" "Art\Temple.uasset" "Art\Temple2.uasset" "Art\TempleBart.uasset" "Art\TempleBartRun0.uasset" "Art\TempleBartRun1.uasset" "Art\TempleBartRun2.uasset" "Art\TempleBartRun3.uasset" "Art\Tool.uasset" "Art\Tower.uasset" "Art\TowerBart.uasset" "Art\TowerBartRun0.uasset" "Art\TowerBartRun1.uasset" "Art\TowerBartRun2.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Art\TowerBartRun3.uasset" "Art\Twins.uasset" "Art\Vacuum.uasset" "Art\Virus.uasset" "Art\Window.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing Dream Reels content "Content\Simpsons\%%~I".
    goto setupRequired
)
for %%I in ("Maps\MainMenu.umap" "Maps\DreamWorld.umap" "Art\M_Dream.uasset" "Art\Title.uasset" "Art\Quest_1.uasset" "Art\Quest_2.uasset" "Art\Quest_3.uasset" "Art\Quest_4.uasset" "Art\Quest_5.uasset" "Art\Quest_Clues.uasset" "Art\Shop_Decor.uasset" "Art\Trip_Bart.uasset" "Art\Trip_Homer.uasset" "Art\Trip_Marge.uasset" "Art\Trip_Lisa.uasset" "Art\Trip_Maggie.uasset" "Art\Trip_Gear.uasset" "Art\Trip_Landmarks.uasset" "Art\Trip_School.uasset" "Art\Trip_Monorail.uasset" "Art\Trip_Plant.uasset" "Art\Trip_Pier.uasset" "Art\Trip_Gorge.uasset" "Art\Trip_School2.uasset" "Art\Trip_Monorail2.uasset" "Art\Trip_Plant2.uasset" "Art\Trip_Pier2.uasset" "Art\Trip_Gorge2.uasset" "Art\NXT_Logo.uasset" "Art\NXT_Springfield.uasset" "Art\NXT_Channel6.uasset" "Audio\NXT_Menu.uasset" "Audio\NXT_Switch.uasset" "Audio\NXT_Confirm.uasset" "Audio\NXT_Welcome.uasset" "Art\White.uasset" "Art\TownBuildings.uasset" "Art\DreamAtlas.uasset" "Art\TownSky.uasset" "Art\PlanetSky.uasset" "Art\PlanetIcons.uasset" "Art\Krustyland.uasset" "Art\MidwayIcons.uasset" "Art\AdventureProps.uasset" "Art\HD_JadeBlock.uasset" "Art\HD_BasaltBlock.uasset" "Art\HD_Street.uasset" "Art\HD_Bartman.uasset" "Art\HD_City.uasset" "Art\HD_Tower.uasset" "Art\HD_Blood.uasset" "Art\HD_Temple.uasset" "Art\HD_Temple2.uasset" "Art\HD_Itchy.uasset" "Art\HD_Itchy_A.uasset" "Art\HD_Itchy_B.uasset" "Art\HD_Itchy_C.uasset" "Art\HD_Itchy2.uasset" "Art\HD_Itchy2_A.uasset" "Art\HD_Itchy2_B.uasset" "Art\HD_Itchy2_C.uasset" "Audio\Music_B04_01.uasset") do if not exist "Content\Simpsons\%%~I" (
    echo Missing imported content "Content\Simpsons\%%~I".
    goto setupRequired
)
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
echo [3/3] Checking content, accounts, towns, maps, invasions, Krustyland, Springfield Today, the NXT menu, Family Road Trip, Springfield Stories, the shop, Dream Reels, Springfield After Dark and Block Party.
set "REPORT=%CD%\Saved\Automation\Setup-%RANDOM%-%RANDOM%"
if exist "%REPORT%" goto tests
mkdir "%REPORT%"
if not "%ERRORLEVEL%"=="0" goto testFailed
echo Automation report folder is "%REPORT%"
"%EDITOR%" "%PROJECT%" -unattended -nop4 -nosplash -nosound -NullRHI -stdout -FullStdOutLogOutput -ExecCmds="Automation RunTests Simpsons.Setup.ImportedContent+TheSimpsonsUE5.Accounts.Credentials+TheSimpsonsUE5.Towns.BotData+TheSimpsonsUE5.WorldMap.Layout+TheSimpsonsUE5.Towns.LiveInvasion+TheSimpsonsUE5.Towns.PlotAlignment+TheSimpsonsUE5.Invasions.Board+TheSimpsonsUE5.Planet.Board+TheSimpsonsUE5.Planet.Ledger+TheSimpsonsUE5.Midway.Board+TheSimpsonsUE5.Today.Board+TheSimpsonsUE5.NXT.Menu+TheSimpsonsUE5.Family.RoadTrip+TheSimpsonsUE5.Quests.Board+TheSimpsonsUE5.Shop.Board+TheSimpsonsUE5.Quests.Rewards+TheSimpsonsUE5.AfterDark.Board;Quit" -TestExit="Automation Test Queue Empty" -ReportExportPath="%REPORT%"
if not "%ERRORLEVEL%"=="0" goto testFailed
if not exist "%REPORT%\index.json" goto testFailed
rem A successful process exit alone does not prove that all tests ran.
"%PS%" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $r=Get-Content -LiteralPath (Join-Path $env:REPORT 'index.json') -Raw -Encoding UTF8 | ConvertFrom-Json; foreach ($n in 'Simpsons.Setup.ImportedContent','TheSimpsonsUE5.Accounts.Credentials','TheSimpsonsUE5.Towns.BotData','TheSimpsonsUE5.WorldMap.Layout','TheSimpsonsUE5.Towns.LiveInvasion','TheSimpsonsUE5.Towns.PlotAlignment','TheSimpsonsUE5.Invasions.Board','TheSimpsonsUE5.Planet.Board','TheSimpsonsUE5.Planet.Ledger','TheSimpsonsUE5.Midway.Board','TheSimpsonsUE5.Today.Board','TheSimpsonsUE5.NXT.Menu','TheSimpsonsUE5.Family.RoadTrip','TheSimpsonsUE5.Quests.Board','TheSimpsonsUE5.Shop.Board','TheSimpsonsUE5.Quests.Rewards','TheSimpsonsUE5.AfterDark.Board') { $t=@($r.tests | Where-Object { $_.fullTestPath -eq $n }); if ($t.Count -ne 1 -or $t[0].state -ne 'Success') {throw ('Missing or unsuccessful test '+$n)} }; if ($r.failed -gt 0) {throw 'An automation test failed'}"
if not "%ERRORLEVEL%"=="0" goto testFailed
echo All seventeen Unreal automation tests passed.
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
