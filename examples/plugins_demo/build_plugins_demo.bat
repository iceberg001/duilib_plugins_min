@echo off
setlocal enabledelayedexpansion

REM One-click build for the plugin component demo (Windows / VS2022 / Debug x64).
REM Usage:
REM   build_plugins_demo.bat             generate and build
REM   build_plugins_demo.bat /NoBuild    generate solution only

set "SCRIPT_DIR=%~dp0"
pushd "%SCRIPT_DIR%..\.." >nul
set "PROJECT_ROOT=%CD%"
popd >nul

set "SRC_DIR=%SCRIPT_DIR%"
set "BUILD_DIR=%PROJECT_ROOT%\build\build_temp\vs2022_x64_Debug\plugins_demo"
set "SKU=%DUILIB_SKIA_LIB_SUBPATH%"
if "%SKU%"=="" set "SKU=llvm.x64.debug.md"

REM MSBuild reports MSB6001 when both upper-case and lower-case proxy variables exist.
set "http_proxy="
set "https_proxy="

if not exist "%PROJECT_ROOT%\..\skia\out\%SKU%\skia.lib" (
    echo [ERROR] Skia library not found: %PROJECT_ROOT%\..\skia\out\%SKU%\skia.lib
    echo         Build Skia first, or pass another subpath via DUILIB_SKIA_LIB_SUBPATH.
    exit /b 1
)

echo [1/2] Generating solution: %BUILD_DIR%
cmake --fresh -G "Visual Studio 17 2022" -A x64 -S "%SRC_DIR%." -B "%BUILD_DIR%" -DDUILIB_SKIA_LIB_SUBPATH=%SKU% -DDUILIB_MD=ON
if errorlevel 1 exit /b 1

if /i "%~1"=="/NoBuild" (
    echo [Done] Solution generated: %BUILD_DIR%\plugins_demo.sln
    exit /b 0
)

echo [2/2] Building Debug x64
cmake --build "%BUILD_DIR%" --config Debug
if errorlevel 1 exit /b 1

echo.
echo [Done] Output directory: %SCRIPT_DIR%bin
echo         plugin_center.exe / duilib.dll / PluginA.dll / PluginB.dll
exit /b 0
