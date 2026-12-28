param()
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$manifest=Join-Path $root 'SHA256SUMS.txt'
$checked=@{}
foreach($row in [IO.File]::ReadAllLines($manifest)){
    if($row -notmatch '^([0-9a-f]{64})  ((?:(?:items|layers|characters|scenery|covers)/)?[a-zA-Z0-9_-]+\.[a-zA-Z0-9]+)$'){
        throw "Invalid manifest entry: $row"
    }
    $expected=$Matches[1]
    $key=$Matches[2]
    if($checked.ContainsKey($key)){throw "Duplicate entry: $key"}
    $file=Join-Path $root $key
    if((Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash -ne $expected){throw "Changed file: $key"}
    $checked.Add($key,$true)
}
$atlas=[IO.File]::ReadAllText((Join-Path $root 'atlas.json'))|ConvertFrom-Json
$names=@{}
$cells=0
foreach($item in $atlas.images){
    $key=$item.file
    if(!$checked.ContainsKey($key) -or $names.ContainsKey($key)){throw "Bad atlas path: $key"}
    if($item.columns -lt 1 -or $item.rows -lt 1 -or $item.tileWidth*$item.columns -ne $item.width -or $item.tileHeight*$item.rows -ne $item.height){throw "Bad grid: $key"}
    $stream=[IO.File]::OpenRead((Join-Path $root $key))
    try{
        $header=New-Object byte[] 24
        if($stream.Read($header,0,24) -ne 24 -or [BitConverter]::ToString($header,0,8) -ne '89-50-4E-47-0D-0A-1A-0A'){throw "Not a PNG: $key"}
        [Array]::Reverse($header,16,4)
        [Array]::Reverse($header,20,4)
        if([BitConverter]::ToUInt32($header,16) -ne $item.width -or [BitConverter]::ToUInt32($header,20) -ne $item.height){throw "Unexpected image size: $key"}
    }finally{$stream.Dispose()}
    $names.Add($key,$true)
    $cells+=$item.rows*$item.columns
}
if($names.Count -ne 146 -or $atlas.stations.Count -ne 12 -or $atlas.uniforms.Count -ne 8 -or $atlas.poses.Count -ne 11){throw 'Incomplete 0.9.0 album'}
if(($checked.Keys|Where-Object {$_ -like '*.png'}).Count -ne $names.Count){throw 'Image absent from atlas'}
"Verified $($checked.Count) files, $($names.Count) PNGs and $cells grid cells."
