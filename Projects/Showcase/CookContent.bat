@echo off
setlocal
set "profile=%~1"
if not defined profile set "profile=DevelopmentEditor"
if "%profile%"=="DebugEditor" goto cook
if "%profile%"=="DevelopmentEditor" goto cook
if "%profile%"=="ShippingEditor" goto cook
goto usage

:usage
echo Usage: CookContent.bat [DebugEditor^|DevelopmentEditor^|ShippingEditor] [gpu-crash] 1>&2
exit /b 1

:cook
for %%I in ("%~dp0..\..") do set "workspace=%%~fI"
set "variant=rider-clang"
set "shaderOptions="
if not "%~3"=="" goto usage
if not "%~2"=="" (
    if not "%~2"=="gpu-crash" goto usage
    set "variant=gpu-crash"
    set "shaderOptions=--debug-info"
)
set "tools=%workspace%\artifacts\%variant%\dev\Tools"
echo Cooking Showcase content [%profile%, %variant%].
for %%T in (ShaderCompiler AssetCooker TextureCooker) do (
    if not exist "%tools%\%%T\Binaries\%profile%\%%T.exe" (
        echo Build %%T in Rider for %profile% in %variant% before cooking. 1>&2
        exit /b 1
    )
)

if "%variant%"=="gpu-crash" if not exist "%tools%\ShaderCompiler\Binaries\%profile%\gpu-crash-product.json" (
    echo Build the SparkleCookTools target in the gpu-crash variant to publish the shader compiler receipt.
    exit /b 1
)

pushd "%~dp0" || exit /b 1
set "stage=Shader compilation"
echo [1/3] Compiling shaders...
"%tools%\ShaderCompiler\Binaries\%profile%\ShaderCompiler.exe" cook %shaderOptions%
if not "%errorlevel%"=="0" goto failed

set "stage=Texture cooking"
echo.
echo [2/3] Cooking textures...
"%tools%\AssetCooker\Binaries\%profile%\AssetCooker.exe" cook-textures --profile "%profile%" --root "%workspace%"
if not "%errorlevel%"=="0" goto failed

set "stage=Scene asset cooking"
echo.
echo [3/3] Cooking selected scene assets...
"%tools%\AssetCooker\Binaries\%profile%\AssetCooker.exe" cook-assets --profile "%profile%" --root "%workspace%"
if not "%errorlevel%"=="0" goto failed

popd
echo.
echo [Done] Showcase content cook complete.
exit /b 0

:failed
set "result=%errorlevel%"
popd
echo [Failed] %stage% failed with exit code %result%. 1>&2
exit /b %result%
