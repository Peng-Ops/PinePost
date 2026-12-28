param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [string]$QtRoot = 'C:\Qt\6.11.0\mingw_64',
    [string]$CompilerRoot = 'C:\Qt\Tools\mingw1310_64',
    [string]$Destination = ''
)
$ErrorActionPreference = 'Stop'
$project = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (!$Destination) { $Destination = Join-Path $project 'play' }
$out = [IO.Path]::GetFullPath($Destination)
$entries = [ordered]@{}
function Add-PinePostFile([string]$source,[string]$relative) {
    $file = Get-Item -LiteralPath $source -ErrorAction Stop
    if ($file.PSIsContainer -or !$file.Length -or $entries.Contains($relative)) {
        throw "Missing or conflicting release input $relative"
    }
    $entries[$relative] = $file.FullName
}
function Add-PinePostFolder([string]$source,[string]$relative) {
    $root = (Get-Item -LiteralPath $source -ErrorAction Stop).FullName
    foreach ($licence in Get-ChildItem -LiteralPath $root -File -Recurse) {
        Add-PinePostFile $licence.FullName (Join-Path $relative $licence.FullName.Substring($root.Length + 1))
    }
}
# Only exact runtime inputs are deployed. No Qt Creator, test binary or user saves.
Add-PinePostFile $Executable 'PinePost.exe'
foreach ($dll in @('Qt6Core.dll','Qt6Gui.dll','Qt6Widgets.dll')) {
    Add-PinePostFile (Join-Path $QtRoot "bin\$dll") $dll
}
foreach ($dll in @('libgcc_s_seh-1.dll','libstdc++-6.dll','libwinpthread-1.dll')) {
    Add-PinePostFile (Join-Path $CompilerRoot "bin\$dll") $dll
}
Add-PinePostFile (Join-Path $QtRoot 'plugins\platforms\qwindows.dll') 'platforms\qwindows.dll'
Add-PinePostFile (Join-Path $QtRoot '..\..\Licenses\LICENSE') 'licenses\Qt-LICENSE.txt'
Add-PinePostFile (Join-Path $QtRoot 'sbom\qtbase-6.11.0.spdx') 'licenses\qtbase-6.11.0.spdx'
foreach ($sub in @('gcc','winpthreads','mingw-w64')) {
    Add-PinePostFolder (Join-Path $CompilerRoot "licenses\$sub") "licenses\$sub"
}
Add-PinePostFolder (Join-Path $project 'art\license') 'licenses\font'
Add-PinePostFile (Join-Path $project 'THIRD_PARTY.md') 'licenses\THIRD_PARTY.md'
Add-PinePostFile (Join-Path $project 'docs\PLAY.txt') 'PLAY.txt'
foreach ($track in 0..3) {
    Add-PinePostFile (Join-Path $project "sound\track$track.wav") "sound\track$track.wav"
}
foreach ($name in $entries.Keys) {
    $file = Join-Path $out $name
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file)) | Out-Null
    Copy-Item -LiteralPath $entries[$name] -Destination $file -Force
}
Set-Content -LiteralPath (Join-Path $out 'qt.conf') -Encoding ascii -Value @('[Paths]','Prefix=.','Plugins=.')
$items = @($entries.Keys) + 'qt.conf' | Sort-Object
$manifest = foreach($name in $items) {
    $hash = (Get-FileHash -LiteralPath (Join-Path $out $name) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $($name.Replace('\','/'))"
}
[IO.File]::WriteAllLines((Join-Path $out 'SHA256SUMS.txt'),[string[]]$manifest,[Text.UTF8Encoding]::new($false))
Write-Host "Ready: $out\PinePost.exe ($($items.Count) checksummed files)"
