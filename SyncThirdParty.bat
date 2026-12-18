@echo off
setlocal
set "sparkleCmake=cmake"
if defined SPARKLE_CMAKE_EXE set "sparkleCmake=%SPARKLE_CMAKE_EXE%"
"%sparkleCmake%" -P "%~dp0CMake\Dependencies\Sync\SyncThirdParty.cmake"
exit /b %errorlevel%
