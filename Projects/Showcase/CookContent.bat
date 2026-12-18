@echo off
setlocal
set "profile=%~1"
if not defined profile set "profile=DevelopmentEditor"
if "%profile%"=="DebugEditor" goto cook
if "%profile%"=="DevelopmentEditor" goto cook
if "%profile%"=="ShippingEditor" goto cook
echo Usage: CookContent.bat [DebugEditor^|DevelopmentEditor^|ShippingEditor] 1>&2
exit /b 1

:cook
for %%I in ("%~dp0..\..") do set "workspace=%%~fI"
set "tools=%workspace%\artifacts\rider-clang\dev\Tools"
for %%T in (ShaderCompiler AssetCooker TextureCooker) do (
    if not exist "%tools%\%%T\Binaries\%profile%\%%T.exe" (
        echo Build %%T in Rider for %profile% before cooking. 1>&2
        exit /b 1
    )
)

pushd "%~dp0" || exit /b 1
"%tools%\ShaderCompiler\Binaries\%profile%\ShaderCompiler.exe" cook ^
    && "%tools%\AssetCooker\Binaries\%profile%\AssetCooker.exe" cook-textures --profile "%profile%" --root "%workspace%" ^
    && "%tools%\AssetCooker\Binaries\%profile%\AssetCooker.exe" cook-assets --profile "%profile%" --root "%workspace%"
set "result=%errorlevel%"
popd
exit /b %result%
