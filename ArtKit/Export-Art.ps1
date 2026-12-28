param(
    [string]$GameRoot = (Join-Path $PSScriptRoot '..'),
    [string]$QtRoot = 'C:\Qt\6.11.0\mingw_64',
    [string]$CompilerRoot = 'C:\Qt\Tools\mingw1310_64',
    [string]$ToolsRoot = 'C:\Qt\Tools'
)
$ErrorActionPreference='Stop'
$game = (Resolve-Path -LiteralPath $GameRoot).ProviderPath
$cmake = Join-Path $ToolsRoot 'CMake_64\bin\cmake.exe'
$ninja = Join-Path $ToolsRoot 'Ninja\ninja.exe'
$compiler = Join-Path $CompilerRoot 'bin\g++.exe'
foreach($file in @($cmake,$compiler,$ninja,"$QtRoot\bin\Qt6Widgets.dll","$game\src\story.cpp")) {
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){ throw "Missing dependency: $file" }
}
$build = Join-Path $PSScriptRoot 'build'
$out = Join-Path $build 'album'
$tmp = Join-Path $build 'tmp'
[IO.Directory]::CreateDirectory($tmp) | Out-Null
$before = @{}
foreach($key in 'PATH','TEMP','TMP','QT_QPA_PLATFORM','QT_QPA_FONTDIR','QT_FORCE_STDERR_LOGGING'){
    $before[$key] = [Environment]::GetEnvironmentVariable($key,'Process')
}
try {
    $env:PATH="$CompilerRoot\bin;$QtRoot\bin;$env:PATH"
    $env:TEMP=$tmp
    $env:TMP=$tmp
    & $cmake -S $PSScriptRoot -B $build -G Ninja "-DGAME_ROOT=$game" "-DCMAKE_PREFIX_PATH=$QtRoot" "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_CXX_COMPILER=$compiler" -DCMAKE_BUILD_TYPE=Release
    if($LASTEXITCODE){throw "CMake configuration failed: $LASTEXITCODE"}
    & $cmake --build $build --target art_export --parallel 4
    if($LASTEXITCODE){throw "Build failed: $LASTEXITCODE"}
    $env:QT_QPA_PLATFORM='offscreen'
    $env:QT_QPA_FONTDIR=$tmp
    $env:QT_FORCE_STDERR_LOGGING='1'
    & (Join-Path $build 'art_export.exe') $out
    if($LASTEXITCODE){throw "Export failed: $LASTEXITCODE"}
    foreach($name in 'index.html','album.css','album.js'){
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $out $name) -Force
    }
    Write-Host "Album: $out\index.html"
} finally {
    foreach($entry in $before.GetEnumerator()){[Environment]::SetEnvironmentVariable($entry.Key,$entry.Value,'Process')}
}
