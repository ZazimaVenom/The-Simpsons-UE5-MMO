@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem VerifySetup.cmd [/noPause] - build the editor and run all seventeen UE automation tests.
rem Optional custom engine: set "UE_ROOT=D:\Epic Games\UE_5.8"
if not exist "%~dp0PackageGame.cmd" goto missing
if "%~1"=="" goto run
if /i not "%~1"=="/noPause" goto usage
if not "%~2"=="" goto usage
call "%~dp0PackageGame.cmd" /verifyOnly /noPause
exit /b %ERRORLEVEL%
:run
call "%~dp0PackageGame.cmd" /verifyOnly
exit /b %ERRORLEVEL%
:usage
echo Usage: VerifySetup.cmd [/noPause]
exit /b 2
:missing
echo PackageGame.cmd must be next to VerifySetup.cmd.
exit /b 1
