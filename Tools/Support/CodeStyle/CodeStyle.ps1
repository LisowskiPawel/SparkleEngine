[CmdletBinding()]
param(
    [ValidateSet("Check", "Format")]
    [string] $Mode = "Check",
    [ValidateSet("All", "Cpp", "Shaders")]
    [string] $SourceFamily = "All",
    [switch] $Staged,
    [string] $Path = "",
    [string] $ClangFormatPath = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot 'SourceSelection.ps1')
. (Join-Path $PSScriptRoot 'ClangTools.ps1')
. (Join-Path $PSScriptRoot 'SourceFormatting.ps1')

$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../..')).Path
$requiredClangFormatVersion = '22.1.3'
$selection = @{ RepositoryRoot = $repositoryRoot; SourceFamily = $SourceFamily; Staged = $Staged; Path = $Path }
$ownedSourcePaths = @(Get-SelectedSourcePaths @selection)

if (![string]::IsNullOrWhiteSpace($Path) -and $ownedSourcePaths.Count -ne 1)
{
    throw "-Path must identify an existing owned source file matching -SourceFamily."
}

if ($ownedSourcePaths.Count -eq 0)
{
    if ($Staged) { return }
    throw "No owned source files match the selection."
}

$clangFormat = Resolve-ClangFormat -ConfiguredPath $ClangFormatPath -RequiredVersion $requiredClangFormatVersion
if (Invoke-SourceFormatting -RepositoryRoot $repositoryRoot -Mode $Mode -Paths $ownedSourcePaths -ClangFormat $clangFormat)
{
    throw "Code-style $($Mode.ToLowerInvariant()) failed."
}
