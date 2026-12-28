param(
    [string]$Version = '0.10.0',
    [string]$Destination = '',
    [switch]$Source,
    [string]$Runtime = ''
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$project = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
if (!$Destination) { $Destination=Join-Path $project 'release' }
$dest = [IO.Directory]::CreateDirectory($Destination).FullName
if (!$Runtime) { $Runtime = Join-Path $project 'play' }
$folder = (Get-Item -LiteralPath $Runtime -ErrorAction Stop).FullName
$files = [Collections.Generic.List[string]]::new()
foreach ($item in [IO.File]::ReadAllLines((Join-Path $folder 'SHA256SUMS.txt'))) {
    if ($item -notmatch '^([0-9a-f]{64})  ([A-Za-z0-9_+./\-]+)$') {throw "Bad manifest line $item"}
    $expected=$Matches[1]
    $name=$Matches[2]
    $file = [IO.Path]::GetFullPath((Join-Path $folder $name))
    if (!$file.StartsWith($folder+'\',[StringComparison]::OrdinalIgnoreCase)) {throw 'Entry outside runtime folder'}
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $expected) {throw "Changed runtime file $name"}
    $files.Add($name)
}
$files.Add('SHA256SUMS.txt')
function Write-PinePostZip([string]$Directory,[string[]]$Names,[string]$Prefix,[string]$FilePath) {
    $stream=[IO.File]::Open($FilePath,[IO.FileMode]::Create,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {
        $zip=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create,$true,[Text.Encoding]::UTF8)
        try {
            foreach ($name in ($Names | Sort-Object -Unique)) {
                $path=[IO.Path]::GetFullPath((Join-Path $Directory $name))
                if (!$path.StartsWith($Directory+'\',[StringComparison]::OrdinalIgnoreCase)) {throw 'Entry outside folder'}
                $method=if ($path -match '\.(mp4|png|ico)$') {[IO.Compression.CompressionLevel]::NoCompression} else {[IO.Compression.CompressionLevel]::Optimal}
                $entry=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$path,"$Prefix/$($name.Replace('\','/'))",$method)
            }
        } finally { $zip.Dispose() }
    } finally { $stream.Dispose() }
    $item=Get-Item -LiteralPath $FilePath
    $sha=(Get-FileHash -LiteralPath $FilePath -Algorithm SHA256).Hash.ToLowerInvariant()
    Write-Host "$($item.Name)  $($item.Length) bytes  SHA256 $sha"
    return "$sha  $($item.Name)"
}
$info = @()
$info += Write-PinePostZip $folder $files.ToArray() 'PinePost' (Join-Path $dest "PinePost-$Version-win64.zip")
if($Source) {
    # Use an explicit allowlist. In particular exclude build caches, the video,
    # private source files, saved progress, distribution archives and .git.
    $paths=@('README.md','THIRD_PARTY.md','.gitignore','CMakeLists.txt','build.ps1','Start.cmd')
    foreach ($sub in @('art','docs','sound','src','tests','tools')) {
        foreach ($inputFile in Get-ChildItem -LiteralPath (Join-Path $project $sub) -File -Recurse) {
            $name=$inputFile.FullName.Substring($project.Length+1)
            if($name -match '^sound\\track[0-3]\.wav$|^art\\(license\\.*|fusion\.ttf|symbols\.ttf|pinepost\.ico|resources\.qrc|win\.rc)$|^docs\\(shots\\[^\\]+\.png|[^\\]+\.(txt|md))$|^(src|tools|tests)\\[^\\]+\.(cpp|h|inc|ps1)$|^tools\\make_symbols\.py$') {
                $paths += $name
            }
        }
    }
    $info += Write-PinePostZip $project $paths 'PinePost-Night' (Join-Path $dest "PinePost-$Version-source.zip")
}
# A locally recorded reel is a separate deliverable, never bundled in the game.
$reel = Join-Path $dest "NightShift-$Version.mp4"
if (Test-Path -LiteralPath $reel -PathType Leaf) {
    $digest=(Get-FileHash -LiteralPath $reel -Algorithm SHA256).Hash.ToLowerInvariant()
    $info += "$digest  NightShift-$Version.mp4"
}
[IO.File]::WriteAllLines((Join-Path $dest 'SHA256SUMS.txt'),[string[]]$info,[Text.UTF8Encoding]::new($false))
