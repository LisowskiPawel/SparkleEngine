@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0CMake\Workspace\CleanWorkspace.ps1" %*
exit /b %errorlevel%
