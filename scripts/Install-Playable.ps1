[CmdletBinding()]
param([switch]$Launch)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$release = 'https://github.com/Ttony-yaoran/StarlightMagicCollege-Playable/releases/download/v0.14.2-toby07'
$downloadDir = Join-Path $root 'Downloads'
$gameDir = Join-Path $root 'Game'
$manifest = Join-Path $root 'SHA256SUMS.txt'
$prefix = 'StarlightMagicCollege-0.14.2-toby07-Windows.zip'
if (Test-Path $gameDir) { throw "Game already exists. Use the existing folder or clone into a fresh repository." }
$entries = @(Get-Content $manifest | Where-Object { $_ -match '^[0-9a-fA-F]{64}  StarlightMagicCollege-0\.14\.2-toby07-Windows\.zip\.00[1-3]$' })
if ($entries.Count -ne 3) { throw 'Invalid download manifest.' }
New-Item -ItemType Directory -Path $downloadDir -Force | Out-Null
$parts = @()
foreach ($entry in ($entries | Sort-Object { ($_ -split '  ',2)[1] })) {
    $hash, $name = $entry -split '  ',2
    $path = Join-Path $downloadDir $name
    if (!(Test-Path $path) -or (Get-FileHash $path -Algorithm SHA256).Hash -ne $hash) {
        $tmp = "$path.download"
        if (Test-Path $tmp) { throw "An incomplete download exists: $tmp. Review it before retrying." }
        Write-Host "Downloading $name"
        Invoke-WebRequest -UseBasicParsing -Uri "$release/$name" -OutFile $tmp
        if ((Get-FileHash $tmp -Algorithm SHA256).Hash -ne $hash) { throw "Checksum failed for $name." }
        if (Test-Path $path) { throw "Existing file has wrong hash: $path. Review it before replacing." }
        Move-Item -LiteralPath $tmp -Destination $path
    }
    $parts += $path
}
$zip = Join-Path $downloadDir $prefix
if (Test-Path $zip) { throw "Combined archive already exists. Use a fresh folder." }
$out = [IO.File]::Open($zip,[IO.FileMode]::CreateNew)
try {
    foreach ($part in $parts) {
        $inputStream = [IO.File]::OpenRead($part)
        try { $inputStream.CopyTo($out) } finally { $inputStream.Dispose() }
    }
} finally { $out.Dispose() }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    foreach ($entry in $archive.Entries) {
        $target = [IO.Path]::GetFullPath((Join-Path $gameDir $entry.FullName))
        if (!$target.StartsWith($gameDir + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) {
            throw 'Unsafe archive path.'
        }
    }
} finally { $archive.Dispose() }
[IO.Compression.ZipFile]::ExtractToDirectory($zip,$gameDir)
$exe = Join-Path $gameDir 'Windows\Starlight.exe'
$manifestBuild = Get-Content (Join-Path $root 'BUILD_SHA256SUMS.txt')
foreach ($line in $manifestBuild) {
    $hash,$name = $line -split '  ',2
    $file = Join-Path $gameDir $name
    if (!(Test-Path $file) -or (Get-FileHash $file -Algorithm SHA256).Hash -ne $hash) {
        throw "Extracted file checksum failed: $name"
    }
}
if (!(Test-Path $exe)) { throw 'Game executable missing.' }
Write-Host "Verified playable build installed at: $exe"
if ($Launch) { Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) }
