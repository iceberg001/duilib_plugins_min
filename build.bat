@echo off
setlocal

REM CMake writes custom-build commands as UTF-8. When the project path contains
REM non-ASCII characters (for example a Chinese folder name), the default OEM/ANSI
REM code page would garble those paths. Switch the console to UTF-8 for the build.
chcp 65001 >nul 2>&1

REM ===========================================================================
REM  duilib_demo one-click build  (Windows / Visual Studio 2022 / x64)
REM
REM  Usage:
REM    build.bat                     Build Debug x64 using bundled duilib.dll
REM    build.bat /NoBuild            Generate the VS solution only
REM    build.bat /RebuildDuilib      Rebuild duilib.dll from source (needs skia)
REM    build.bat /Clean              Delete the build directory first
REM
REM  Output: output\  (plugin_center.exe, duilib.dll, plugins\*.dll, resources\)
REM  Requirements: Visual Studio 2022 (Desktop development with C++) + CMake
REM  Note: bundled runtime is Debug x64 (/MDd). Keep CONFIG=Debug.
REM ===========================================================================

set "ROOT=%~dp0"
set "BUILD_DIR=%ROOT%build\vs2022_x64"
set "CONFIG=Debug"
set "REBUILD=OFF"
set "NOBUILD=0"
set "CLEAN=0"

:parse_args
if "%~1"=="" goto args_done
if /i "%~1"=="/NoBuild"       (set "NOBUILD=1"  & shift & goto parse_args)
if /i "%~1"=="/RebuildDuilib" (set "REBUILD=ON"  & shift & goto parse_args)
if /i "%~1"=="/Clean"         (set "CLEAN=1"     & shift & goto parse_args)
echo [ERROR] Unknown option: %~1
exit /b 1

:args_done

REM MSBuild reports MSB6001 when both upper-case and lower-case proxy variables exist.
set "http_proxy="
set "https_proxy="
set "HTTP_PROXY="
set "HTTPS_PROXY="

if "%CLEAN%"=="1" (
    echo [Clean] Removing "%BUILD_DIR%"
    if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
)

echo.
echo [1/2] Generating solution: "%BUILD_DIR%"
echo       Mode: DUILIB_DEMO_REBUILD_DUILIB=%REBUILD% , Config: %CONFIG%
cmake -G "Visual Studio 17 2022" -A x64 -S "%ROOT%." -B "%BUILD_DIR%" -DDUILIB_DEMO_REBUILD_DUILIB=%REBUILD%
if errorlevel 1 goto failed

if "%NOBUILD%"=="1" (
    echo.
    echo [Done] Solution generated: "%BUILD_DIR%\duilib_demo.sln"
    exit /b 0
)

echo.
echo [2/2] Building %CONFIG% x64 ...
cmake --build "%BUILD_DIR%" --config %CONFIG%
if not errorlevel 1 goto build_ok
echo [WARN] First build attempt failed (possibly a transient file lock), retrying once ...
cmake --build "%BUILD_DIR%" --config %CONFIG%
if errorlevel 1 goto failed

:build_ok
echo.
echo [Done] Output directory: "%ROOT%output"
echo        plugin_center.exe , duilib.dll , resources\
echo        plugins\PluginA.dll , plugins\PluginB.dll
exit /b 0

:failed
echo.
echo [ERROR] Build failed. See the messages above.
exit /b 1
