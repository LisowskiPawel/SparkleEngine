Set-StrictMode -Version Latest

. (Join-Path $PSScriptRoot '../../Artifacts/NativeSymbols.ps1')

function Get-PackageProducts
{
    param([string] $BuildDirectory, [string] $Version)
    $products = @()
    foreach ($configuration in @('ShippingEditor','ShippingGame'))
    {
        $declaration = Get-Content -LiteralPath (Join-Path $BuildDirectory "private/release-products/$configuration.json") -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($declaration.Version -cne $Version) { throw 'Configured release identity is stale.' }
        if (@($declaration.Products | Where-Object Configuration -cne $configuration).Count)
        {
            throw "Configured products contain a different profile: '$configuration'."
        }
        $products += @($declaration.Products)
    }
    return $products
}

function Get-PreparedProductInputs
{
    param([string] $RepositoryRoot, $Products)
    $artifactRoot = Join-Path $RepositoryRoot 'artifacts'
    foreach ($product in $Products)
    {
        try
        {
            foreach ($path in @($product.Source, $product.Symbols))
            {
                if ([string]::IsNullOrWhiteSpace($path) -or
                    ![IO.Path]::GetFullPath($path).StartsWith($artifactRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase))
                {
                    throw 'Configured product/symbol input is absent or outside the repository-owned artifact tree.'
                }
            }
            $binary = Get-LocalArtifactFile $product.Source ([long]::MaxValue)
            $symbols = Get-LocalArtifactFile $product.Symbols ([long]::MaxValue)
            $binaryId = Get-NativeSymbolIdentity $binary.FullName
            $symbolId = Get-NativeSymbolIdentity $symbols.FullName
            if ($binaryId.Guid -cne $symbolId.Guid -or $binaryId.Age -ne $symbolId.Age)
            {
                throw 'PE/PDB build identity mismatch.'
            }
            @{ Component = $product.Component
                Binary = @{ Source = $binary.FullName.Substring($RepositoryRoot.Length + 1).Replace('\','/')
                    Size = $binary.Length; Sha256 = (Get-FileHash -LiteralPath $binary.FullName).Hash.ToLowerInvariant() }
                Symbols = @{ Source = $symbols.FullName.Substring($RepositoryRoot.Length + 1).Replace('\','/')
                    Sha256 = (Get-FileHash -LiteralPath $symbols.FullName).Hash.ToLowerInvariant()
                    Guid = $symbolId.Guid; Age = $symbolId.Age } }
        }
        catch { throw "Prepared product '$($product.Component)' failed verification: $($_.Exception.Message)" }
    }
}
