@echo off
rem Removes the generated outputs of the workspace.
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Workspace\CleanWorkspace.ps1" %*
exit /b %errorlevel%
