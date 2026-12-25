# Removes the generated outputs of a workspace, by scope and only after the user confirms what will be deleted.
param(
    [ValidatePattern('\A[A-Za-z0-9._-]*[A-Za-z0-9_-]\z')]
    [string] $Variant = 'rider-clang',
    [switch] $Canonical
)

$ErrorActionPreference = 'Stop'

function Assert-CleanPath([string] $target) {
    $path = [IO.Path]::GetFullPath($target)
    if (-not $path.StartsWith($workspace + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw "Clean target is outside the workspace: $path"
    }
    while ($path -ne $workspace) {
        $item = Get-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue
        if ($item -and ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Clean target crosses a filesystem redirect: $path"
        }
        $path = [IO.Path]::GetDirectoryName($path)
    }
}

function Invoke-CleanTarget([IO.FileSystemInfo] $item, [bool] $remove) {
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Clean target contains a filesystem redirect: $($item.FullName)"
    }
    if ($item.PSIsContainer) {
        Get-ChildItem -LiteralPath $item.FullName -Force | ForEach-Object { Invoke-CleanTarget $_ $remove }
        if ($remove) { [IO.Directory]::Delete($item.FullName) }
    } elseif ($remove) {
        Remove-Item -LiteralPath $item.FullName -Force
    }
}

function Get-CleanTargets([string] $scope) {
    $cleanContent = $scope -in '1', '2'
    $cleanNative = $scope -in '1', '3'
    $cleanThirdParty = $scope -in '1', '4'
    $targets = @()
    if ($cleanContent) {
        $targets += Join-Path $artifacts 'dev/Projects/Showcase/Cooked'
    }
    if ($cleanNative) {
        $targets += 'dev/Projects/Showcase/Binaries', 'dev/Engine/Binaries', 'dev/libraries', 'dev/Tools',
            'symbols/launcher', 'symbols/projects', 'symbols/runtime-support', 'symbols/tools' |
            ForEach-Object { Join-Path $artifacts $_ }
        if ($Canonical) {
            $targets += Join-Path $launcherBuild 'SparkleLauncher'
        }
    }
    if ($cleanNative -or $cleanThirdParty) {
        foreach ($tree in $trees) {
            Assert-CleanPath $tree
            if ($cleanNative) {
                $targets += 'CMakeCache.txt', 'CMakeFiles', 'cmake_install.cmake', 'compile_commands.json',
                    '.cmake/api/v1/reply', '.ninja_deps', '.ninja_log', 'Engine', 'Projects', 'Tools',
                    'private/lib', 'private/runtime', 'private/SourceDependencyAdmission.cmake' |
                    ForEach-Object { Join-Path $tree $_ }
            }
            if ($cleanThirdParty) {
                $targets += Join-Path $tree 'ThirdParty'
            }
            $targets += Join-Path $tree 'build.ninja'
            if (Test-Path -LiteralPath $tree -PathType Container) {
                $targets += Get-ChildItem -LiteralPath $tree -Filter 'build-*.ninja' -File | ForEach-Object { $_.FullName }
            }
        }
    }
    $targets
}

$workspace =(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../..')).Path
if (-not (Test-Path -LiteralPath (Join-Path $workspace '.sparkle') -PathType Leaf)) {
    throw 'Clean requires a Sparkle source checkout.'
}

$build = Join-Path $workspace 'build'
$artifacts = Join-Path $workspace 'artifacts'
if ($Canonical) {
    $launcherBuild = Join-Path $build 'private/tools/SparkleLauncher'
    $trees = @($build, $launcherBuild)
} else {
    $trees = @(Join-Path $build "variants/$Variant")
    $artifacts = Join-Path $artifacts $Variant
}

Write-Host "Clean $artifacts"
Write-Host '1. All'
Write-Host '2. Content'
Write-Host '3. Native compilation artifacts'
Write-Host '4. Third-party compilation artifacts'
$scope = Read-Host 'Select a scope (Enter to cancel)'
if (-not $scope) { exit 0 }
if ($scope -notin '1', '2', '3', '4') { throw 'Choose a scope from 1 to 4.' }

$existing = @(Get-CleanTargets $scope | Where-Object {
    Assert-CleanPath $_
    Test-Path -LiteralPath $_
})
if ($existing.Count -eq 0) {
    Write-Host 'No generated outputs match this scope.'
    exit 0
}
$existing | ForEach-Object { Write-Host "  $_" }
if ((Read-Host 'Remove the listed outputs? [y/N]') -ne 'y') { exit 0 }

$lockPath = Join-Path $workspace '.sparkle-source-cache.lock'
Assert-CleanPath $lockPath
try {
    $lock = [IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None')
} catch [IO.IOException] {
    throw "Clean could not lock the workspace. Let active builds, configure or Sync settle and retry. $($_.Exception.Message)"
}
try {
    foreach ($remove in $false, $true) {
        foreach ($target in $existing) {
            Assert-CleanPath $target
            if (Test-Path -LiteralPath $target) {
                Invoke-CleanTarget (Get-Item -LiteralPath $target -Force) $remove
            }
        }
    }
    Write-Host 'Clean finished.'
} finally {
    $lock.Dispose()
}
