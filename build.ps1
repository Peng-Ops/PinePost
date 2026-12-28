param(
    [string]$QtRoot = 'C:\Qt\6.11.0\mingw_64',
    [string]$CompilerRoot = 'C:\Qt\Tools\mingw1310_64',
    [string]$ToolsRoot = 'C:\Qt\Tools',
    [switch]$IncludeReel,
    [switch]$Screenshots,
    [switch]$Archive
)
$ErrorActionPreference = 'Stop'
$cmake = Join-Path $ToolsRoot 'CMake_64\bin\cmake.exe'
$ctest = Join-Path $ToolsRoot 'CMake_64\bin\ctest.exe'
$ninja = Join-Path $ToolsRoot 'Ninja\ninja.exe'
$compiler = Join-Path $CompilerRoot 'bin\g++.exe'
foreach($item in @($cmake,$ctest,$ninja,$compiler,"$QtRoot\bin\Qt6Core.dll")) {
    if (!(Test-Path -LiteralPath $item)) { throw "Missing tool: $item" }
}
$b = Join-Path $PSScriptRoot 'build'
$tmp = Join-Path $b 'tmp'
New-Item -ItemType Directory -Path $tmp -Force | Out-Null
$oldPath=$env:PATH
$oldTemp=$env:TEMP
$oldTmp=$env:TMP
$oldFonts=$env:QT_QPA_FONTDIR
$oldPlatform=$env:QT_QPA_PLATFORM
$oldLogging=$env:QT_FORCE_STDERR_LOGGING
function Check-PinePostCommand { if($LASTEXITCODE -ne 0) {throw "Command failed: $LASTEXITCODE"} }
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:TEMP=$tmp
    $env:TMP=$tmp
    $env:PATH="$CompilerRoot\bin;$QtRoot\bin;$env:PATH"
    $reel=if($IncludeReel){'ON'}else{'OFF'}
    & $cmake -S . -B $b -G Ninja "-DCMAKE_PREFIX_PATH=$QtRoot" "-DCMAKE_CXX_COMPILER=$compiler" "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_BUILD_TYPE=Release "-DPINEPOST_REEL=$reel"
    Check-PinePostCommand
    & $cmake --build $b --parallel 4
    Check-PinePostCommand
    $env:QT_QPA_PLATFORM='offscreen'
    $env:QT_QPA_FONTDIR=$tmp
    $env:QT_FORCE_STDERR_LOGGING='1'
    & $ctest --test-dir $b --output-on-failure
    Check-PinePostCommand
    if ($Screenshots) {
        & "$b\bin\test_desk.exe" "$b\shots"
        Check-PinePostCommand
    }
    & "$PSScriptRoot\tools\package.ps1" -Executable "$b\bin\PinePost.exe" -QtRoot $QtRoot -CompilerRoot $CompilerRoot
    if ($Archive) { & "$PSScriptRoot\tools\archive.ps1" -Source }
} finally {
    $env:PATH=$oldPath
    $env:TEMP=$oldTemp
    $env:TMP=$oldTmp
    $env:QT_QPA_FONTDIR=$oldFonts
    $env:QT_QPA_PLATFORM=$oldPlatform
    $env:QT_FORCE_STDERR_LOGGING=$oldLogging
    Pop-Location
}
