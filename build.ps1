param(
    [string]$QtRoot = 'C:\Qt\6.11.0\mingw_64',
    [string]$CompilerRoot = 'C:\Qt\Tools\mingw1310_64',
    [string]$BuildDirectory = 'build',
    [switch]$SkipTests
)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$cmake = 'C:\Qt\Tools\CMake_64\bin\cmake.exe'
$ninja = 'C:\Qt\Tools\Ninja\ninja.exe'
$compiler = Join-Path $CompilerRoot 'bin\g++.exe'
$python = (Get-Command python -ErrorAction Stop).Source
$buildPath = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot $BuildDirectory))
$workspacePrefix = [IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\') + '\'
if (!$buildPath.StartsWith($workspacePrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'BuildDirectory must be inside this project.'
}
$binaryDirectory = Join-Path $buildPath 'bin'
$compilerTemporaryDirectory = Join-Path $buildPath '.tmp'
New-Item -ItemType Directory -Path $compilerTemporaryDirectory -Force | Out-Null
$env:TEMP = $compilerTemporaryDirectory
$env:TMP = $compilerTemporaryDirectory
foreach ($tool in @($cmake, $ninja, $compiler, (Join-Path $QtRoot 'bin\windeployqt.exe'))) {
    if (!(Test-Path -LiteralPath $tool)) { throw "Tool not found: $tool" }
}
$env:PATH = "$CompilerRoot\bin;$QtRoot\bin;$env:PATH"
function Check-Exit { if ($LASTEXITCODE -ne 0) { throw "Command failed: $LASTEXITCODE" } }
& $cmake -S . -B $buildPath -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" `
    "-DCMAKE_CXX_COMPILER=$compiler" "-DCMAKE_PREFIX_PATH=$QtRoot" `
    "-DPython3_EXECUTABLE=$python" -DCMAKE_BUILD_TYPE=Release
Check-Exit
& $cmake --build $buildPath --parallel 4
Check-Exit
# Native executables can be briefly locked by Windows scanners after linking.
# Native tools write warnings to stderr; with redirection PowerShell would turn
# those into terminating errors under $ErrorActionPreference = 'Stop'. We check
# the exit code explicitly below, so relax the preference for this call only.
$deployPreference = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
for ($deployAttempt = 1; $deployAttempt -le 3; $deployAttempt++) {
    & "$QtRoot\bin\windeployqt.exe" --release --compiler-runtime --no-translations "$binaryDirectory\AlgoMotion.exe"
    if ($LASTEXITCODE -eq 0) { break }
    if ($deployAttempt -eq 3) { Check-Exit }
    Start-Sleep -Milliseconds 500
}
$ErrorActionPreference = $deployPreference
Copy-Item -LiteralPath "$QtRoot\plugins\platforms\qoffscreen.dll" -Destination "$binaryDirectory\platforms\qoffscreen.dll" -Force
Copy-Item -LiteralPath "$QtRoot\bin\Qt6Test.dll" -Destination "$binaryDirectory\Qt6Test.dll" -Force
if (!$SkipTests) {
    & $cmake -E chdir $buildPath 'C:\Qt\Tools\CMake_64\bin\ctest.exe' --output-on-failure
    Check-Exit
}
Write-Host "Ready: $binaryDirectory\AlgoMotion.exe"
