Set-StrictMode -Version Latest

. (Join-Path $PSScriptRoot 'PreparedProducts.ps1')
. (Join-Path $PSScriptRoot '../../Artifacts/ShaderExport.ps1')

function Get-PackageShaderExport
{
    param([string] $RepositoryRoot, [string] $ShaderExport)
    Assert-ArtifactPath $ShaderExport
    $root = Join-Path $RepositoryRoot 'artifacts/symbols/shaders'
    $file = Get-LocalArtifactFile (Join-Path $RepositoryRoot $ShaderExport) 16777216
    if (!$file.FullName.StartsWith($root + '\', [StringComparison]::OrdinalIgnoreCase) -or $file.Name -cne 'shader-export.json')
    {
        throw 'Shader export escapes the configured symbol owner.'
    }
    $export = Get-ShaderExport $file.FullName
    if ($export.shaderCompilerExecutableSha256 -cnotmatch '^[a-f0-9]{64}$') { throw 'Final shader export has no compiler identity.' }
    $cooked = 'artifacts/dev/Projects/Showcase/Cooked/Shaders'
    $cookedFiles = @(foreach ($binding in @(@('GlobalShaderMap.smap','globalShaderMapSha256'), @('CookedShaderLibrary.slib','cookedShaderLibrarySha256')))
    {
        @{ Path = "$cooked/$($binding[0])"; Sha256 = $export.($binding[1]) }
    })
    return @{ Source = $ShaderExport; Sha256 = (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant()
        CompilerSha256 = $export.shaderCompilerExecutableSha256; CookedFiles = $cookedFiles }
}

function Get-PackageOutputIdentity
{
    param([string] $RepositoryRoot, $Products, $Inputs)
    $prepared = @(Get-PreparedProductInputs $RepositoryRoot $Products)
    $shader = Get-PackageShaderExport $RepositoryRoot $Inputs.ShaderExport
    foreach ($product in $prepared)
    {
        $member = @($Inputs.Files | Where-Object Path -ceq $product.Binary.Source)
        if ($member.Count -ne 1 -or $member[0].Size -ne $product.Binary.Size -or $member[0].Sha256 -cne $product.Binary.Sha256)
        {
            throw "Reviewed executable differs from the PDB-qualified product: '$($product.Component)'."
        }
    }
    foreach ($cooked in $shader.CookedFiles)
    {
        $member = @($Inputs.Files | Where-Object Path -ceq $cooked.Path)
        if ($member.Count -ne 1 -or $member[0].Source -cne $cooked.Path -or $member[0].Sha256 -cne $cooked.Sha256)
        {
            throw "Packaged shader differs from the final cooked export: '$($cooked.Path)'."
        }
    }
    return @{ Products = $prepared; ShaderExport = $shader }
}
