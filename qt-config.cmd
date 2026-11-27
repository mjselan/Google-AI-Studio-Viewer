@echo off
rem ============================================================================
rem qt-config.cmd - Load qt-local.env and export QT_DIR for Windows scripts.
rem
rem Precedence (this helper never overrides an already resolved value):
rem   1. QT_DIR (explicit kit prefix)
rem   2. QT_ROOT_DIR (CI, set by jurplel/install-qt-action)
rem   3. QTDIR (Qt Creator / conventional environment variable)
rem   4. QT_ROOT from qt-local.env, with QT_KIT appended when needed
rem
rem Usage: call "%~dp0qt-config.cmd"   (from a script in the repo root)
rem        call "%~dp0..\..\qt-config.cmd" (from Installer\Windows)
rem ============================================================================
if defined QT_DIR goto :eof
if defined QT_ROOT_DIR goto :eof
if defined QTDIR goto :eof

set "QT_ROOT_FROM_CONFIG="
set "QT_KIT_FROM_CONFIG="
if exist "%~dp0qt-local.env" (
    for /f "usebackq tokens=1* delims==" %%A in ("%~dp0qt-local.env") do (
        if /I "%%A"=="QT_ROOT" set "QT_ROOT_FROM_CONFIG=%%B"
        if /I "%%A"=="QT_KIT" set "QT_KIT_FROM_CONFIG=%%B"
    )
)

if not defined QT_ROOT_FROM_CONFIG goto :eof
for /f "delims=" %%Q in ("%QT_ROOT_FROM_CONFIG%") do set "QT_ROOT_FROM_CONFIG=%%~Q"
if defined QT_KIT_FROM_CONFIG for /f "delims=" %%K in ("%QT_KIT_FROM_CONFIG%") do set "QT_KIT_FROM_CONFIG=%%~K"
set "QT_ROOT=%QT_ROOT_FROM_CONFIG%"

if exist "%QT_ROOT%\lib\cmake\Qt6" (
    set "QT_DIR=%QT_ROOT%"
    goto :eof
)
if exist "%QT_ROOT%\bin\qmake.exe" (
    set "QT_DIR=%QT_ROOT%"
    goto :eof
)

if defined QT_KIT_FROM_CONFIG (
    set "QT_DIR=%QT_ROOT%\%QT_KIT_FROM_CONFIG%"
) else (
    set "QT_DIR=%QT_ROOT%\msvc2022_64"
)
