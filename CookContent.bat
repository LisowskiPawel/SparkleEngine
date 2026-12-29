@echo off
rem Cooks all Showcase content with the tools of one build profile.
setlocal
set "profile=%~1"
if not defined profile set "profile=DevelopmentEditor"
for %%P in (DebugEditor DevelopmentEditor ShippingEditor) do if "%profile%"=="%%P" goto cook
goto usage

:usage
echo Usage: CookContent.bat [DebugEditor^|DevelopmentEditor^|ShippingEditor] [build variant] 1>&2
exit /b 1

:cook
for %%I in ("%~dp0.") do set "workspace=%%~fI"
set "variant=rider-clang"
set "shaderOptions="
if not "%~3"=="" goto usage
if not "%~2"=="" set "variant=%~2"
if "%variant%"=="gpu-crash" set "shaderOptions=--debug-info"
set "tools=%workspace%\artifacts\%variant%\dev\Tools"
echo Cooking Showcase content [%profile%, %variant%].
for %%T in (ShaderCompiler AssetCooker) do (
    if not exist "%tools%\%%T\Binaries\%profile%\%%T.exe" (
        echo Build %%T for %profile% in the %variant% variant before cooking. 1>&2
        exit /b 1
    )
)

if "%variant%"=="gpu-crash" if not exist "%tools%\ShaderCompiler\Binaries\%profile%\gpu-crash-product.json" (
    echo Build the SparkleCookTools target in the gpu-crash variant to publish the shader compiler receipt.
    exit /b 1
)

pushd "%workspace%\Projects\Showcase" || exit /b 1
set "stage=Shader compilation"
echo [1/3] Compiling shaders...
"%tools%\ShaderCompiler\Binaries\%profile%\ShaderCompiler.exe" cook %shaderOptions% || goto failed

set "stage=Texture cooking"
echo.
echo [2/3] Cooking textures...
"%tools%\AssetCooker\Binaries\%profile%\AssetCooker.exe" cook-textures --profile "%profile%" --root "%workspace%" || goto failed

set "stage=Scene asset cooking"
echo.
echo [3/3] Cooking selected scene assets...
"%tools%\AssetCooker\Binaries\%profile%\AssetCooker.exe" cook-assets --profile "%profile%" --root "%workspace%" || goto failed

popd
echo.
echo [Done] Showcase content cook complete.
exit /b 0

:failed
set "result=%errorlevel%"
popd
echo [Failed] %stage% failed with exit code %result%. 1>&2
exit /b %result%
