# Checks or applies the repository code style on the C++ and shader sources the repository owns.
[CmdletBinding()]
param(
    [ValidateSet("Check", "Format")]
    [string] $Mode = "Check",
    [string] $Path = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot 'CanonicalText.ps1')

$requiredVersion = '22.1.3'
$sourcePattern = '^((CMake|Engine|Tools|Projects)/|ThirdParty/[^/]+/Bindings/).*\.(c|cpp|h|hpp|hlsl|hlsli)$'

function Resolve-ClangFormat
{
    $executable = if ($env:SPARKLE_CLANG_FORMAT) { $env:SPARKLE_CLANG_FORMAT } else { 'clang-format' }
    if (-not (Get-Command $executable -CommandType Application -ErrorAction SilentlyContinue))
    {
        throw "clang-format $requiredVersion was not found. Put it on PATH or set SPARKLE_CLANG_FORMAT."
    }

    $version = (& $executable --version | Out-String).Trim()
    if ($version -notmatch "version $([regex]::Escape($requiredVersion))(\s|$)")
    {
        throw "Expected clang-format $requiredVersion, got '$version'."
    }
    return $executable
}

function Get-OwnedSourcePaths
{
    $listed = & git -c core.quotepath=false ls-files --cached --others --exclude-standard
    if ($LASTEXITCODE -ne 0) { throw "Failed to enumerate repository source files." }
    return $listed | Sort-Object -Unique | Where-Object { $_ -match $sourcePattern -and (Test-Path -LiteralPath $_ -PathType Leaf) }
}

Push-Location -LiteralPath (Join-Path $PSScriptRoot '../../..')
try
{
    [IO.Directory]::SetCurrentDirectory((Get-Location).Path)
    # clang-format writes UTF-8, which the console's own code page would garble.
    [Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
    $sourcePaths = @(Get-OwnedSourcePaths)
    if ($Path)
    {
        $selectedPath = $Path.Replace('\', '/')
        $sourcePaths = @($sourcePaths | Where-Object { $_ -eq $selectedPath })
        if ($sourcePaths.Count -eq 0) { throw "-Path must be the repository-relative path of an owned source file." }
    }

    $clangFormat = Resolve-ClangFormat
    $failed = $false
    foreach ($sourcePath in $sourcePaths)
    {
        $canonicalText = Get-CanonicalText -ClangFormat $clangFormat -Path $sourcePath
        $currentText = [IO.File]::ReadAllText($sourcePath).Replace("`r`n", "`n")
        if ($currentText -ceq $canonicalText) { continue }

        if ($Mode -eq 'Format')
        {
            [IO.File]::WriteAllText($sourcePath, $canonicalText, [Text.UTF8Encoding]::new($false))
        }
        else
        {
            [Console]::Error.WriteLine("${sourcePath}: code should be formatted")
            $failed = $true
        }
    }
    if ($failed) { throw "Code-style check failed." }
}
finally
{
    Pop-Location
}
