@echo off
REM ============================================================================
REM build.bat - build nd-lang on 64-bit Windows with MinGW GCC (w64devkit),
REM CMake and Ninja. The same tool chain as the sibling repository nd500x.
REM No other Windows compiler is supported.
REM
REM Usage:
REM   build.bat              release build into build\win\
REM   build.bat debug        debug build into build\win-debug\
REM   build.bat test         release build, then the tests (ctest)
REM   build.bat clean        delete build\win\ and build\win-debug\
REM
REM Where the tools come from:
REM   gcc, cmake and ninja must be found on PATH, or the environment variable
REM   W64DEVKIT must name the folder w64devkit was unpacked to:
REM       set W64DEVKIT=<folder of w64devkit>
REM       build.bat
REM   This script holds no path of its own. It puts %W64DEVKIT%\bin in front of
REM   PATH for this one run only; your PATH is not changed.
REM
REM build\ is the folder .gitignore already names; the WSL build uses build\ itself
REM and never looks into these two.
REM
REM The submodule external\ndmonlib must be there:
REM       git submodule update --init --recursive external/ndmonlib
REM ============================================================================

setlocal enableextensions enabledelayedexpansion

REM --- the tools ---------------------------------------------------------------
if not "%W64DEVKIT%"=="" (
    if not exist "%W64DEVKIT%\bin\gcc.exe" (
        echo ERROR: W64DEVKIT is set to "%W64DEVKIT%" and there is no bin\gcc.exe in it.
        exit /b 1
    )
    REM In front, so that gcc, cmake, ninja and sh all come from the same w64devkit
    REM and not from another MinGW, MSYS2 or Cygwin that is also on PATH.
    set "PATH=%W64DEVKIT%\bin;!PATH!"
)

where gcc   >nul 2>&1 || ( echo ERROR: gcc not found. Put w64devkit\bin on PATH or set W64DEVKIT.   & exit /b 1 )
where cmake >nul 2>&1 || ( echo ERROR: cmake not found. Put w64devkit\bin on PATH or set W64DEVKIT. & exit /b 1 )
where ninja >nul 2>&1 || ( echo ERROR: ninja not found. Put w64devkit\bin on PATH or set W64DEVKIT. & exit /b 1 )

if not exist "external\ndmonlib\CMakeLists.txt" (
    echo ERROR: the submodule external\ndmonlib is not there.
    echo        git submodule update --init --recursive external/ndmonlib
    exit /b 1
)

for /f "tokens=*" %%v in ('gcc --version ^| findstr /r "^gcc"') do echo Compiler: %%v

REM --- what to do --------------------------------------------------------------
set "TARGET=release"
if /i "%~1"=="debug" set "TARGET=debug"
if /i "%~1"=="test"  set "TARGET=test"
if /i "%~1"=="clean" set "TARGET=clean"

if "%TARGET%"=="clean" (
    if exist build\win       rmdir /s /q build\win
    if exist build\win-debug rmdir /s /q build\win-debug
    echo Cleaned.
    exit /b 0
)

if "%TARGET%"=="debug" (
    set "OUTDIR=build\win-debug"
    set "BUILDTYPE=Debug"
) else (
    set "OUTDIR=build\win"
    set "BUILDTYPE=Release"
)

REM --- configure ---------------------------------------------------------------
REM -G Ninja is needed: left alone, CMake on Windows picks the Visual Studio
REM generator, which wants MSVC and cannot drive MinGW. CMAKE_C_COMPILER=gcc
REM for the same reason: CMake must not go looking for another compiler.
echo Configuring %BUILDTYPE% in %OUTDIR%\ ...
cmake -S . -B %OUTDIR% -G Ninja -DCMAKE_BUILD_TYPE=%BUILDTYPE% -DCMAKE_C_COMPILER=gcc
if errorlevel 1 (
    echo CONFIGURE FAILED.
    exit /b 1
)

REM --- build -------------------------------------------------------------------
cmake --build %OUTDIR%
if errorlevel 1 (
    echo BUILD FAILED.
    exit /b 1
)

if "%TARGET%"=="test" (
    ctest --test-dir %OUTDIR% --output-on-failure
    if errorlevel 1 (
        echo TESTS FAILED.
        exit /b 1
    )
)

echo.
echo Build complete: %OUTDIR%\
echo   The compiler:        %OUTDIR%\planc.exe  (planc --lsp: editor mode; planc --lint: linter)
echo   The host runtime:    %OUTDIR%\src\planc\runtime\libplanc.a
endlocal
