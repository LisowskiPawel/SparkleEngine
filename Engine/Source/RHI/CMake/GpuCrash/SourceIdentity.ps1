# Identifies the source state a build came from, including uncommitted files.
. (Join-Path $PSScriptRoot 'ArtifactIdentity.ps1')

function Get-SourceCandidate
{
    param([string] $RepositoryRoot, [switch] $IncludeFiles)

    $revision = & git -C $RepositoryRoot rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $revision -cnotmatch '^[a-f0-9]{40}$') { throw 'Source revision is unavailable.' }
    $encoding = [Console]::OutputEncoding
    try
    {
        [Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
        $paths = @(& git -c core.quotepath=false -C $RepositoryRoot ls-files --deduplicate --cached --others --exclude-standard)
    }
    finally { [Console]::OutputEncoding = $encoding }
    if ($LASTEXITCODE -ne 0) { throw 'Cannot inventory source inputs.' }
    $paths = [string[]] $paths
    [Array]::Sort($paths, [StringComparer]::Ordinal)
    $files = @(foreach ($path in $paths)
    {
        if ($path.StartsWith('"')) { throw 'Cannot bind an escaped Git source path.' }
        $source = Join-Path $RepositoryRoot $path
        $digest = $null
        if (Test-Path -LiteralPath $source -PathType Leaf) { $digest = Get-ArtifactHash $source }
        [ordered]@{ Path = $path; Sha256 = $digest }
    })
    $source = ConvertTo-Json -InputObject $files -Depth 5 -Compress
    $candidate = [ordered]@{ revision = $revision; sourceInputsSha256 = Get-TextSha256 $source }
    if ($IncludeFiles) { $candidate.sourceFiles = $files }
    return $candidate
}
