# Ties a GPU crash build to the exact sources and symbols that a crash dump needs later.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('Prepare','Publish')][string] $Action,
    [Parameter(Mandatory)][string] $RepositoryRoot,
    [Parameter(Mandatory)][string] $SnapshotPath,
    [Parameter(Mandatory)][string] $Profile,
    [string] $ExecutablePath,
    [string] $ReceiptPath,
    [string] $PdbPath,
    [string] $RuntimeFiles = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'SourceIdentity.ps1')
. (Join-Path $PSScriptRoot 'NativeSymbols.ps1')

function Assert-ArtifactUnder
{
    param([string] $Path, [string] $RelativeRoot)
    $prefix = (Join-Path $sourceRoot $RelativeRoot).Replace('/', '\') + '\'
    if (!$Path.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) { throw "GPU crash artifact escapes $RelativeRoot." }
}

function Write-Receipt
{
    param([string] $Path, [string] $Json)
    $Path = Resolve-LocalArtifactPath $Path
    $parent = [IO.Path]::GetDirectoryName($Path)
    $Path = ConvertTo-ArtifactIoPath $Path
    [void] [IO.Directory]::CreateDirectory((ConvertTo-ArtifactIoPath $parent))
    $temporary = $Path + '.' + [Guid]::NewGuid().ToString('N') + '.pending'
    try
    {
        [IO.File]::WriteAllText($temporary, $Json, [Text.UTF8Encoding]::new($false))
        if ([IO.File]::Exists($Path)) { [IO.File]::Replace($temporary, $Path, [NullString]::Value) }
        else { [IO.File]::Move($temporary, $Path) }
    }
    finally { if ([IO.File]::Exists($temporary)) { [IO.File]::Delete($temporary) } }
}

$sourceRoot = [IO.Path]::GetFullPath($RepositoryRoot)
$snapshot = Resolve-LocalArtifactPath $SnapshotPath
if (!(Test-Path -LiteralPath (Join-Path $sourceRoot '.sparkle') -PathType Leaf)) { throw 'Choose the source workspace root.' }
Assert-ArtifactUnder $snapshot 'build/variants/gpu-crash/private/gpu-crash'
if ($Action -eq 'Prepare')
{
    $receipt = Resolve-LocalArtifactPath $ReceiptPath
    Assert-ArtifactUnder $receipt 'artifacts/gpu-crash/dev'
    if ([IO.Path]::GetFileName($receipt) -cne 'gpu-crash-product.json') { throw 'Unexpected diagnostic receipt name.' }
    if ([IO.File]::Exists($receipt)) { [IO.File]::Delete((ConvertTo-ArtifactIoPath $receipt)) }
    Write-Receipt $snapshot ((Get-SourceCandidate $sourceRoot) | ConvertTo-Json -Compress)
    return
}

$binary = Get-LocalArtifactFile $ExecutablePath
$symbols = Get-LocalArtifactFile $PdbPath
Assert-ArtifactUnder $binary.FullName 'artifacts/gpu-crash/dev'
Assert-ArtifactUnder $symbols.FullName 'artifacts/gpu-crash/symbols'
$pe = Get-NativeSymbolIdentity $binary
$pdb = Get-NativeSymbolIdentity $symbols
if ($pe.Guid -cne $pdb.Guid -or $pe.Age -ne $pdb.Age) { throw 'PE/PDB identity mismatch.' }
$candidate = Get-SourceCandidate $sourceRoot -IncludeFiles
$before = Get-Content -LiteralPath $snapshot -Raw -Encoding UTF8 | ConvertFrom-Json
if ($before.revision -cne $candidate.revision -or $before.sourceInputsSha256 -cne $candidate.sourceInputsSha256)
{
    throw 'Source changed during the build; rebuild before using diagnostic receipts.'
}
$runtime = @(foreach ($path in $RuntimeFiles.Split('|', [StringSplitOptions]::RemoveEmptyEntries))
{
    $file = Get-LocalArtifactFile $path
    [ordered]@{ path = $file.Name; sha256 = Get-ArtifactHash $file.FullName }
})
$receipt = [ordered]@{
    product = $binary.BaseName; profile = $Profile; variant = 'gpu-crash'
    revision = $candidate.revision; sourceInputsSha256 = $candidate.sourceInputsSha256; sourceFiles = $candidate.sourceFiles
    executableSha256 = Get-ArtifactHash $binary.FullName
    cpuPdbGuid = $pdb.Guid; cpuPdbAge = $pdb.Age
    cpuPdbPath = $symbols.FullName; cpuPdbSha256 = Get-ArtifactHash $symbols.FullName
    runtimeFiles = $runtime
}
Write-Receipt (Join-Path $binary.DirectoryName 'gpu-crash-product.json') ($receipt | ConvertTo-Json -Depth 6 -Compress)
