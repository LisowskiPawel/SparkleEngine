Set-StrictMode -Version Latest

. (Join-Path $PSScriptRoot 'PackageManifest.ps1')

function New-PackageManifest
{
    param([string] $RepositoryRoot, [string] $Version, [string] $Revision, $Products, $Inputs)
    $manifest = [ordered]@{
        Version = $Version; Revision = $Revision
        Signing = 'UnsignedInternal'
        Products = @($Products | Select-Object Component, Target, Configuration, Path, Dependencies)
        SystemImports = @($Inputs.SystemImports)
        Files = @($Inputs.Files | Select-Object Path, Size, Sha256, Component, Role, License, Notice, Signature)
    }
    Assert-PackageManifest $manifest
    Assert-PackageLayout $manifest
    foreach ($file in $Inputs.Files) { Assert-ArtifactPath $file.Source }
    Assert-PackageProductInputs $RepositoryRoot $Products $Inputs
    foreach ($name in @('LaunchSparkle.cmd', 'README.md'))
    {
        $entry = @($Inputs.Files | Where-Object Path -ceq $name)
        if ($entry.Count -ne 1 -or $entry[0].Source -cne "CMake/Packaging/$name" -or $entry[0].Role -cne 'Recipe')
        {
            throw "Missing canonical package entry: '$name'."
        }
    }
    $notice = @($Inputs.Files | Where-Object Path -ceq 'notices/ThirdPartyNotices.txt')
    if ($notice[0].Source -cne 'CMake/Notices/ThirdPartyNotices.txt' -or $notice[0].Role -cne 'Notice')
    {
        throw 'Missing canonical third-party notices.'
    }
    Assert-PackageRecipeInputs $RepositoryRoot $Inputs
    return $manifest
}

function Assert-PackageProductInputs
{
    param([string] $RepositoryRoot, $Products, $Inputs)

    $files = @{}
    foreach ($file in $Inputs.Files) { $files[$file.Path] = $file }
    $owned = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $runtimeHashes = @{}
    foreach ($product in $Products)
    {
        if ([string]::IsNullOrWhiteSpace($product.Source) -or
            [IO.Path]::GetFullPath((Join-Path $RepositoryRoot $product.Path)) -ne [IO.Path]::GetFullPath($product.Source))
        {
            throw "Configured output differs from the product layout: '$($product.Component)'."
        }
        $directory = $product.Path.Substring(0, $product.Path.LastIndexOf('/') + 1)
        $required = @{$product.Path = 'Runtime'}
        foreach ($support in $product.RuntimeSupport) { $required[$directory + $support] = 'Helper' }
        foreach ($notice in $product.RuntimeNotices) { $required[$directory + $notice] = 'Notice' }
        if (@($product.MSVCRuntime).Count -eq 0) { throw 'Missing compiler-selected redistributables.' }
        foreach ($publisher in $product.MSVCRuntime)
        {
            $path = $directory + [IO.Path]::GetFileName($publisher)
            $required[$path] = 'Helper'
            if (!$runtimeHashes.ContainsKey($publisher))
            {
                $runtime = Get-LocalArtifactFile $publisher ([long]::MaxValue)
                $runtimeHashes[$publisher] = (Get-FileHash -LiteralPath $runtime.FullName).Hash.ToLowerInvariant()
            }
            $member = $files[$path]
            if ($null -eq $member -or $member.Signature -ne 'VendorSigned' -or $member.Sha256 -cne $runtimeHashes[$publisher])
            {
                throw "Reviewed runtime differs from the compiler-selected signed redistributable: '$path'."
            }
        }
        foreach ($path in $required.Keys)
        {
            Assert-ArtifactPath $path
            $member = $files[$path]
            if ($null -eq $member -or !$owned.Add($path) -or $member.Path -cne $path -or $member.Source -cne $path -or
                $member.Component -cne $product.Component -or $member.Role -cne $required[$path])
            {
                throw "Missing/incompatible declared product member: '$path'."
            }
        }
    }
    foreach ($file in $Inputs.Files)
    {
        if (($file.Component -in @('Launcher','Editor','Game') -or $file.Role -in @('Runtime','Helper')) -and !$owned.Contains($file.Path))
        {
            throw "File has no product staging owner: '$($file.Path)'."
        }
    }
}

function Assert-PackageRecipeInputs
{
    param([string] $RepositoryRoot, $Inputs)
    if (@($Inputs.Files | Where-Object Path -like 'artifacts/dev/Projects/Shared/Cooked/*').Count -ne 0)
    {
        throw 'Reviewer packages use the Showcase cooked publication. Shader validation output belongs in the build tree.'
    }

    foreach ($file in $Inputs.Files | Where-Object Path -like '*.gltf')
    {
        $gltf = Get-Content -LiteralPath (Join-Path $RepositoryRoot $file.Source) -Raw -Encoding UTF8 | ConvertFrom-Json
        $references = @($gltf.PSObject.Properties | Where-Object Name -in @('buffers','images') | ForEach-Object Value)
        foreach ($reference in $references)
        {
            $uri = $reference.PSObject.Properties['uri']
            if ($null -eq $uri -or $uri.Value.StartsWith('data:')) { continue }
            $directory = [IO.Path]::GetDirectoryName((Join-Path $RepositoryRoot $file.Path))
            $path = [IO.Path]::GetFullPath((Join-Path $directory ([Uri]::UnescapeDataString($uri.Value))))
            if (!$path.StartsWith($RepositoryRoot.TrimEnd('\','/') + '\', [StringComparison]::OrdinalIgnoreCase))
            {
                throw "glTF reference escapes the package: '$($file.Path)'."
            }
            $relative = $path.Substring($RepositoryRoot.TrimEnd('\','/').Length + 1).Replace('\','/')
            if (@($Inputs.Files | Where-Object { $_.Path -eq $relative -and $_.Role -in @('Recipe','EngineContent') }).Count -ne 1)
            {
                throw "Missing declared glTF buffer/image: '$relative' referenced by '$($file.Path)'."
            }
        }
    }
    $defaults = @($Inputs.Files | Where-Object Path -ceq 'Config/DefaultEngine.ini')
    if ($defaults.Count -ne 1 -or $defaults[0].Source -cne 'Config/DefaultEngine.ini' -or
        $defaults[0].Component -cne 'Shared' -or $defaults[0].Role -cne 'Defaults')
    {
        throw 'Rendering defaults differ from their configuration owner.'
    }
}
