# Qt6 Build Environment

Qt version pins live in `qt-versions.env` at the repo root (`QT_VERSION`
= local default, `QT_VERSION_WINDOWS_CI` = pinned CI version). The local Qt
install path lives in `qt-local.env` (copy `qt-local.env.example` and set
`QT_ROOT`, e.g. `D:/Qt/6.11.1`). All build scripts read these files.

## Environment Variables
`QT_ROOT` in `qt-local.env` is the normal way to set the Qt path. Without it,
the default is `%USERPROFILE%\Qt\<QT_VERSION>\msvc2022_64` (the Qt Online
Installer location). The following environment variables override it for a
single command:
```
QT_DIR=D:\Qt\<QT_VERSION>\msvc2022_64
PATH=%QT_DIR%\bin;%PATH%
```

## Compiler
Visual Studio 2026 — MSVC
Installed at: `C:\Program Files\Microsoft Visual Studio\18\Community`

Initialize x64 environment:
```
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
```

## CMake
Bundled with Visual Studio (or installed separately and available on `PATH`):
`C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`

## Ninja
Bundled with Visual Studio:
`C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe`

## Build Commands
Qt Creator uses the Visual Studio generator preset, which sets up the MSVC
environment automatically:
```bat
cmake --preset Qt-Release
cmake --build --preset Qt-Release
```

For a command-line Ninja build, initialize the MSVC environment first:
```bat
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=%QT_DIR%
cmake --build build
```

## Project Settings
- C++20 (`-std:c++20`)
- Qt6 modules: Core, Gui, Widgets, Network, Concurrent
- CMake: AUTOMOC, AUTOUIC, AUTORCC enabled
