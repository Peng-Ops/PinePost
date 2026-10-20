param(
    [string]$QtRoot = 'C:\Qt\6.11.0\mingw_64',
    [string]$CompilerRoot = 'C:\Qt\Tools\mingw1310_64',
    [switch]$SkipTests
)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$cmake = 'C:\Qt\Tools\CMake_64\bin\cmake.exe'
$ninja = 'C:\Qt\Tools\Ninja\ninja.exe'
$compiler = Join-Path $CompilerRoot 'bin\g++.exe'
$python = (Get-Command python -ErrorAction Stop).Source
foreach ($tool in @($cmake, $ninja, $compiler, (Join-Path $QtRoot 'bin\windeployqt.exe'))) {
    if (!(Test-Path -LiteralPath $tool)) { throw "Tool not found: $tool" }
}
$env:PATH = "$CompilerRoot\bin;$QtRoot\bin;$env:PATH"
function Check-Exit { if ($LASTEXITCODE -ne 0) { throw "Command failed: $LASTEXITCODE" } }
& $cmake -S . -B build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" `
    "-DCMAKE_CXX_COMPILER=$compiler" "-DCMAKE_PREFIX_PATH=$QtRoot" `
    "-DPython3_EXECUTABLE=$python" -DCMAKE_BUILD_TYPE=Release
Check-Exit
& $cmake --build build --parallel 4
Check-Exit
& "$QtRoot\bin\windeployqt.exe" --release --compiler-runtime --no-translations build\bin\AlgoMotion.exe
Check-Exit
Copy-Item -LiteralPath "$QtRoot\plugins\platforms\qoffscreen.dll" -Destination 'build\bin\platforms\qoffscreen.dll' -Force
Copy-Item -LiteralPath "$QtRoot\bin\Qt6Test.dll" -Destination 'build\bin\Qt6Test.dll' -Force
if (!$SkipTests) {
    & $cmake -E chdir build 'C:\Qt\Tools\CMake_64\bin\ctest.exe' --output-on-failure
    Check-Exit
}
Write-Host 'Ready: build\bin\AlgoMotion.exe'
