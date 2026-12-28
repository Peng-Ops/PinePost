param(
    [string]$Runtime = '',
    [string]$Archives = '',
    [switch]$Launch,
    [switch]$ScaleSweep
)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if(!$Runtime){$Runtime=Join-Path $root 'play'}
function Test-PinePostManifest([string]$Folder, [string[]]$Required) {
    $base=(Get-Item -LiteralPath $Folder).FullName
    $list=Join-Path $base 'SHA256SUMS.txt'
    $entries=@{}
    foreach ($line in [IO.File]::ReadAllLines($list)) {
        if ($line -notmatch '^([a-f0-9]{64})  ([A-Za-z0-9_+./\-]+)$') {
            throw "Invalid checksum line in $list"
        }
        $digest=$Matches[1]
        $name=$Matches[2]
        if ($entries.ContainsKey($name) -or ($name -split '/') -contains '..') {
            throw "Duplicate or invalid file: $name"
        }
        $path=[IO.Path]::GetFullPath((Join-Path $base $name))
        if (!$path.StartsWith($base+'\',[StringComparison]::OrdinalIgnoreCase)) {
            throw "File outside folder: $name"
        }
        $measured=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
        if($measured -ne $digest){throw "File contents changed: $name"}
        $entries[$name]=$true
    }
    foreach($name in $Required) {
        if(!$entries.ContainsKey($name)){throw "Missing from checksum list: $name"}
    }
    if(!$entries.Count){throw "Empty manifest: $list"}
    Write-Host "Verified $($entries.Count) files in $base"
}
Test-PinePostManifest $Runtime @('PinePost.exe','qt.conf','Qt6Widgets.dll','Qt6Gui.dll','Qt6Core.dll',
    'platforms/qwindows.dll','sound/track0.wav','sound/track1.wav','sound/track2.wav','sound/track3.wav','PLAY.txt')
if ($Archives) { Test-PinePostManifest $Archives @() }
if ($Launch -or $ScaleSweep) {
    # Use Windows' native Qt platform, never the SDK or an installed Qt plugin.
    $dir=(Get-Item -LiteralPath $Runtime).FullName
    $oldPath=$env:PATH
    $oldQt=@{}
    try {
        foreach($var in Get-ChildItem Env:){
            if($var.Name -match '^(QT_|QML|CMAKE_|MINGW)'){
                $oldQt[$var.Name]=$var.Value
                [Environment]::SetEnvironmentVariable($var.Name,$null,'Process')
            }
        }
        $env:PATH="$env:SystemRoot\System32;$env:SystemRoot"
        $env:QT_QPA_PLATFORM='windows'
        $factors = @('default')
        if($ScaleSweep){$factors = @('0.75','1','1.25','1.5','1.75','2')}
        foreach($factor in $factors) {
            if($factor -ne 'default'){$env:QT_SCALE_FACTOR=$factor}
            $proc=Start-Process -FilePath (Join-Path $dir 'PinePost.exe') -ArgumentList '--smoke-test' -WorkingDirectory $env:SystemRoot -WindowStyle Hidden -PassThru
            try {
                if(!$proc.WaitForExit(60000)){throw "Native self-test timed out at scale $factor"}
                if($proc.ExitCode -ne 0){throw "Native self-test at scale $factor exited with code $($proc.ExitCode)"}
                Write-Host "Verified native startup, input, three modes, profile switching and audio at Qt scale $factor."
            } finally { $proc.Dispose() }
        }
    } finally {
        $env:PATH=$oldPath
        [Environment]::SetEnvironmentVariable('QT_SCALE_FACTOR',$null,'Process')
        [Environment]::SetEnvironmentVariable('QT_QPA_PLATFORM',$null,'Process')
        foreach($name in $oldQt.Keys){
            [Environment]::SetEnvironmentVariable($name,$oldQt[$name],'Process')
        }
    }
}
