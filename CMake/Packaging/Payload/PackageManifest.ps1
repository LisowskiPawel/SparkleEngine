Set-StrictMode -Version Latest

. (Join-Path $PSScriptRoot '../../Artifacts/ArtifactIdentity.ps1')

function Assert-PackageManifest
{
    param($Manifest)
    $files = @{}
    foreach ($file in $Manifest.Files)
    {
        Assert-ArtifactPath $file.Path
        if ($files.ContainsKey($file.Path) -or $file.Path -like 'manifests/*')
        {
            throw "Duplicate or reserved manifest path: '$($file.Path)'."
        }
        $files[$file.Path] = $file
        if ($file.Path -match '^Projects/(?!Showcase/)' -or
            $file.Path -match '^artifacts/dev/Projects/(?!Showcase/|Shared/Cooked/Shaders/)' -or
            $file.Path -match '^artifacts/dev/Tools/(?!SparkleLauncher/)' -or
            $file.Path -match '(^|/)(AssetCooker|TextureCooker|ShaderCompiler)(/|\.exe$)' -or
            $file.Path -match '(^|/)\.sparkle-project$' -or
            $file.Path.StartsWith('CMake/Diagnostics/', [StringComparison]::OrdinalIgnoreCase) -or
            $file.Path.StartsWith('artifacts/gpu-crash/', [StringComparison]::OrdinalIgnoreCase) -or
            $file.Path -match '(^|/)recook\.signal$' -or
            $file.Path -match '(^|/)\.publication-incomplete$' -or
            $file.Path -match '\.(cook-generation|sdep)$' -or
            $file.Path -match '^artifacts/dev/Projects/Showcase/Cooked/[^/]+\.sreg$' -or
            $file.Path -match '(^|/)CMakeLists\.txt$' -or
            $file.Path -match '\.(cmake|pdb|ilk|obj|lib|exp|cpp|cxx|h|hpp|hlsl|hlsli|slang|slang-module)$' -or
            $file.Path -match '(^|/)(build|_deps|\.git|Cache|Logs|Settings)(/|$)' -or
            $file.Path -match '(^|/)(Sponza|ModernSponza)/.*\.(glb|gltf|bin|dds|png|jpg|ktx2)$')
        {
            throw "Unadmitted source/debug/user-state/content payload: '$($file.Path)'."
        }
        if ($file.Component -notin @('Launcher','Editor','Game','CMake','Engine','Shared') -or
            $file.Role -notin @('Runtime','Helper','EngineContent','Recipe','Defaults','Notice') -or
            [string]::IsNullOrWhiteSpace($file.License) -or $file.License -match '^(NOASSERTION|NONE)$' -or
            $file.Signature -notin @('UnsignedBuild','VendorSigned','NotApplicable') -or
            $file.Size -lt 0 -or $file.Sha256 -cnotmatch '^[0-9a-f]{64}$')
        {
            throw "Incomplete payload inventory: '$($file.Path)'."
        }
        if (($file.Component -eq 'Game' -or $file.Path -match '^artifacts/dev/Projects/Showcase/Binaries/ShippingGame/') -and $file.Path -match '(?i)(Qt6|SparkleEditor|AssetCooker|TextureCooker|ShaderCompiler)')
        {
            throw "Editor/authoring dependency in Game component: '$($file.Path)'."
        }
        if ($file.Path -match '\.(exe|dll)$' -and $file.Role -notin @('Runtime','Helper'))
        {
            throw "PE payload has a non-executable role: '$($file.Path)'."
        }
    }
    foreach ($file in $Manifest.Files)
    {
        if ([string]::IsNullOrWhiteSpace($file.Notice) -or !$files.ContainsKey($file.Notice) -or $files[$file.Notice].Role -cne 'Notice')
        {
            throw "Notice is not admitted for '$($file.Path)'."
        }
    }
    Assert-PackageProducts $Manifest.Products $Manifest.Files $files
}

function Assert-PackageProducts
{
    param($Products, $Payload, [hashtable] $Files)

    $reviewerProducts = @{
        Launcher = @('SparkleLauncher', 'ShippingEditor', 'artifacts/dev/Tools/SparkleLauncher/Binaries/ShippingEditor/SparkleLauncher.exe')
        Editor = @('ShowcaseEditor', 'ShippingEditor', 'artifacts/dev/Projects/Showcase/Binaries/ShippingEditor/ShowcaseEditor.exe')
        Game = @('ShowcaseGame', 'ShippingGame', 'artifacts/dev/Projects/Showcase/Binaries/ShippingGame/ShowcaseGame.exe')
    }
    foreach ($product in $Products)
    {
        if (!$reviewerProducts.ContainsKey($product.Component)) { throw "Unadmitted or duplicate product: '$($product.Component)'." }
        $target, $configuration, $path = $reviewerProducts[$product.Component]
        if ($product.Target -cne $target -or $product.Configuration -cne $configuration -or $product.Path -cne $path -or
            !$files.ContainsKey($path) -or $files[$path].Role -cne 'Runtime' -or $files[$path].Component -cne $product.Component)
        {
            throw "Inventory disagrees with the product output: '$($product.Component)'."
        }
        $reviewerProducts.Remove($product.Component)
        $dependencies = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        foreach ($dependency in $product.Dependencies)
        {
            if ([string]::IsNullOrWhiteSpace($dependency.Name) -or [string]::IsNullOrWhiteSpace($dependency.Version) -or
                [string]::IsNullOrWhiteSpace($dependency.License) -or $dependency.License -match '^(NONE|NOASSERTION)$' -or
                !$dependencies.Add("$($dependency.Name)|$($dependency.Version)"))
            {
                throw "Incomplete or duplicate dependency for '$($product.Component)'."
            }
        }
        if ($dependencies.Count -eq 0) { throw "Missing dependency inventory for '$($product.Component)'." }
    }
    if ($reviewerProducts.Count -ne 0) { throw 'Missing reviewer product in the inventory.' }
    $productsByComponent = @{}
    foreach ($product in $Products) { $productsByComponent[$product.Component] = $product.Path }
    foreach ($file in $Payload | Where-Object Path -match '\.(exe|dll)$')
    {
        $executable = $productsByComponent[$file.Component]
        if ($null -eq $executable -or
            !$file.Path.StartsWith($executable.Substring(0, $executable.LastIndexOf('/') + 1), [StringComparison]::OrdinalIgnoreCase) -or
            ($file.Path -match '\.exe$' -and $file.Path -cne $executable))
        {
            throw "Native file lies outside its reviewer product: '$($file.Path)'."
        }
    }
}

function Assert-PackageLayout
{
    param($Manifest)
    $paths = [Collections.Generic.HashSet[string]]::new([string[]] @($Manifest.Files.Path), [StringComparer]::OrdinalIgnoreCase)
    foreach ($path in @('LaunchSparkle.cmd', '.sparkle', 'Engine/.sparkle-engine', 'Config/DefaultEngine.ini',
                        'Projects/Showcase/Levels.catalog', 'notices/ThirdPartyNotices.txt'))
    {
        if (@($Manifest.Files | Where-Object Path -ceq $path).Count -ne 1) { throw "Missing package recipe input: '$path'." }
    }
    foreach ($path in @('artifacts/dev/Projects/Showcase/Cooked/.publication-lock', 'artifacts/dev/Projects/Showcase/Cooked/Shaders/GlobalShaderMap.smap',
                        'artifacts/dev/Projects/Showcase/Cooked/Shaders/CookedShaderLibrary.slib'))
    {
        if (@($Manifest.Files | Where-Object Path -ceq $path).Count -ne 1) { throw "Missing installed content input: '$path'." }
    }
    if (!@($Manifest.Files | Where-Object { $_.Path -cmatch '^Projects/Showcase/Levels/[^/]+\.level$' }).Count)
    {
        throw 'Missing Showcase runtime level documents.'
    }
    if (!@($Manifest.Files | Where-Object { $_.Path.StartsWith('Engine/Assets/') -and $_.Role -eq 'EngineContent' }).Count)
    {
        throw 'Missing immutable engine assets.'
    }
    foreach ($file in $Manifest.Files)
    {
        if ($file.Path.EndsWith('.stex', [StringComparison]::OrdinalIgnoreCase))
        {
            $directory = $file.Path.Substring(0, $file.Path.LastIndexOf('/') + 1)
            if (!$paths.Contains($directory + '.publication-lock')) { throw "Missing texture publication guard: '$directory'." }
        }
        if ($file.Path -match '^Projects/Showcase/(Cache|Downloads)(/|$)')
        {
            throw "Writable selected-content output inside immutable package: '$($file.Path)'."
        }
    }
}
