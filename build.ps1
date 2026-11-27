param(
    [string]$Target = "",
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Config = "Debug"
)

# Qt version comes from qt-versions.env-style pinning; the local Qt path comes
# from qt-local.env. QT_DIR / QT_ROOT_DIR / QTDIR override it for one command.
$vcvars = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
$cmakeGen = "Ninja"
$ninja = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"

function Get-QtPrefixFromLocalConfig {
    $configFile = Join-Path $PSScriptRoot "qt-local.env"
    if (-not (Test-Path $configFile)) {
        return $null
    }

    $root = $null
    $kit = $null
    foreach ($line in Get-Content $configFile) {
        if ($line -match '^\s*QT_ROOT\s*=\s*(.+?)\s*$') {
            $root = $Matches[1].Trim('"')
        } elseif ($line -match '^\s*QT_KIT\s*=\s*(.+?)\s*$') {
            $kit = $Matches[1].Trim('"')
        }
    }
    if (-not $root) {
        return $null
    }
    if (Test-Path (Join-Path $root 'bin/qmake.exe')) {
        return $root
    }
    if (-not $kit) {
        $kit = "msvc2022_64"
    }
    return Join-Path $root $kit
}

$qtFromConfig = Get-QtPrefixFromLocalConfig
if ($env:QT_DIR) {
    $qtPrefix = $env:QT_DIR
} elseif ($env:QT_ROOT_DIR) {
    $qtPrefix = $env:QT_ROOT_DIR
} elseif ($env:QTDIR) {
    $qtPrefix = $env:QTDIR
} elseif ($qtFromConfig) {
    $qtPrefix = $qtFromConfig
} else {
    # Qt Online Installer's default Windows location is %USERPROFILE%\Qt.
    $userProfile = if ($env:USERPROFILE) { $env:USERPROFILE } else { "$env:HOMEDRIVE$env:HOMEPATH" }
    $qtPrefix = Join-Path $userProfile "Qt/6.11.1/msvc2022_64"
}
$buildDir = "build"

if (-not (Test-Path "$buildDir/CMakeCache.txt")) {
    $cmakeConfigure = "cmake -S . -B $buildDir -G `"$cmakeGen`" -DCMAKE_MAKE_PROGRAM=`"$ninja`" -DCMAKE_PREFIX_PATH=`"$qtPrefix`" -DCMAKE_BUILD_TYPE=$Config"
} else {
    $cmakeConfigure = "@rem configure skipped"
}

$cmakeBuild = "cmake --build $buildDir"
if ($Target -ne "") {
    $cmakeBuild = "cmake --build $buildDir --target $Target"
}

$cmds = @()
if (-not $env:VSINSTALLDIR) {
    $cmds += "`"$vcvars`""
}
$cmds += $cmakeConfigure
$cmds += $cmakeBuild

cmd /c ($cmds -join " && ") 2>&1
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
