@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Test the actual archived Win64 executable, without a listener or real accounts.
rem Pass a Windows archive folder as the first argument for a custom output path.
set "ROOT=%~dp0Packaged\Windows"
if not exist "%ROOT%\SimpsonsUE5.exe" set "ROOT=%~dp0Packaged\WindowsNoEditor"
if not "%~1"=="" if /I not "%~1"=="/noPause" set "ROOT=%~f1"
set "RC=1"
set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
set "CHECK_EXE=%ROOT%\SimpsonsUE5\Binaries\Win64\SimpsonsUE5-Win64-Shipping.exe"
if not exist "%CHECK_EXE%" set "CHECK_EXE=%ROOT%\SimpsonsUE5\Binaries\Win64\SimpsonsUE5.exe"
if not exist "%CHECK_EXE%" goto missing
echo Checking the packaged menu, world, temporary registration, save, sign-in and town...
echo Executable "%CHECK_EXE%"
"%PS%" -NoLogo -NoProfile -NonInteractive -Command ^
 "$ErrorActionPreference='Stop';" ^
 "$id=[guid]::NewGuid().ToString('N').ToUpperInvariant();" ^
 "$report=Join-Path $env:TEMP ('SimpsonsUE5-'+$id+'.txt');" ^
 "if (Test-Path -LiteralPath $report) {throw 'Test report already exists'};" ^
 "$start=New-Object System.Diagnostics.ProcessStartInfo;" ^
 "$start.FileName=$env:CHECK_EXE; $start.WorkingDirectory=[IO.Path]::GetDirectoryName($start.FileName);" ^
 "$start.UseShellExecute=$false; $start.CreateNoWindow=$true;" ^
 "$start.Arguments='-unattended -nullrhi -nosound -nosplash -windowed -ResX=800 -ResY=600';" ^
 "$start.EnvironmentVariables['SIMPSONS_PACKAGE_TEST_ID']=$id;" ^
 "$child=[Diagnostics.Process]::Start($start);" ^
 "try {" ^
 "  if (-not $child.WaitForExit(180000)) { $child.Kill(); throw 'The offline package check timed out after 180 seconds.' };" ^
 "  if (-not (Test-Path -LiteralPath $report -PathType Leaf)) {throw ('No verification report. Check the selected build and its startup maps. Exit code '+$child.ExitCode)};" ^
 "  $message=[IO.File]::ReadAllText($report); Write-Host $message;" ^
 "  if ($child.ExitCode -ne 0 -or $message -cne 'PASS MainMenu DreamWorld Register Save Reload Login Town') { throw 'The archived game did not complete verification.' };" ^
 "  Remove-Item -LiteralPath $report;" ^
 "} finally { $child.Dispose() }"
if not "%ERRORLEVEL%"=="0" goto failed
echo Packaged offline login test passed.
set "RC=0"
goto done
:missing
echo No packaged game binary found under "%ROOT%\SimpsonsUE5\Binaries\Win64".
echo Pass the Windows folder containing the packaged launcher as the first argument.
goto done
:failed
echo Offline package verification failed. Keep the archive and check the first error above.
:done
if /I not "%~1"=="/noPause" if /I not "%~2"=="/noPause" pause
endlocal & exit /b %RC%
