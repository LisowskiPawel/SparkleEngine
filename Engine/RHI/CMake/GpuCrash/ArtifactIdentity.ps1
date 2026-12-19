Set-StrictMode -Version Latest

function ConvertTo-ArtifactIoPath
{
    param([string] $Path)
    $resolved = [IO.Path]::GetFullPath($Path)
    if ($resolved -notmatch '^[a-zA-Z]:\\') { throw 'Choose a local artifact path, not a network/device path.' }
    # Keep the extended Windows syntax at the I/O boundary.
    return '\\?\' + $resolved
}

function Resolve-LocalArtifactPath
{
    param([string] $Path)
    $resolved = [IO.Path]::GetFullPath($Path)
    if ($resolved.StartsWith('\\')) { throw 'Choose a local artifact path, not a network/device path.' }
    # Missing tail components are allowed for new publication destinations.
    $current = $resolved
    while ($current)
    {
        try
        {
            $attributes = [IO.File]::GetAttributes((ConvertTo-ArtifactIoPath $current))
            if (($attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0)
            {
                throw 'Artifact input/output uses a reparse point.'
            }
        }
        catch [IO.FileNotFoundException] {}
        catch [IO.DirectoryNotFoundException] {}
        $current = [IO.Path]::GetDirectoryName($current)
    }
    return $resolved
}

function Get-LocalArtifactFile
{
    param([string] $Path, [long] $MaximumBytes)
    $resolved = Resolve-LocalArtifactPath $Path
    $item = Get-Item -LiteralPath $resolved -Force -ErrorAction Stop
    if ($item.PSIsContainer -or $item.Length -gt $MaximumBytes) { throw 'Artifact input is absent, not a file, or exceeds its byte limit.' }
    return $item
}

function Get-TextSha256
{
    param([string] $Text)
    $hash = [Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($hash.ComputeHash([Text.Encoding]::UTF8.GetBytes($Text))).Replace('-','').ToLowerInvariant() }
    finally { $hash.Dispose() }
}
