# Removes the generated outputs of a workspace, by scope and only after the user confirms what will be deleted.
param(
    [ValidatePattern('\A[A-Za-z0-9._-]*[A-Za-z0-9_-]\z')]
    [string] $Variant = 'rider-clang',
    [switch] $Canonical
)

$ErrorActionPreference = 'Stop'

function Get-BuildTreeTargets([string] $tree, [string[]] $names) {
    # Both kinds of compile output are listed in the generated Ninja files.
    foreach ($name in $names + @('build.ninja', 'build-*.ninja')) {
        Get-Item -Path (Join-Path $tree $name) -Force -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }
    }
}

function Get-CleanTargets([string] $scope) {
    if ($scope -in 'All', 'Content') {
        Join-Path $artifacts 'dev/Projects/Showcase/Cooked'
    }
    if ($scope -in 'All', 'Native') {
        'dev/Projects/Showcase/Binaries', 'dev/Engine/Binaries', 'dev/libraries', 'dev/Tools',
            'symbols/launcher', 'symbols/projects', 'symbols/runtime-support', 'symbols/tools' |
            ForEach-Object { Join-Path $artifacts $_ }
        $native = 'CMakeCache.txt', 'CMakeFiles', 'cmake_install.cmake', 'compile_commands.json', '.cmake/api/v1/reply',
            '.ninja_deps', '.ninja_log', 'Engine', 'Projects', 'Tools', 'SparkleLauncher', 'private/lib', 'private/runtime',
            'private/SourceDependencyAdmission.cmake'
        $trees | ForEach-Object { Get-BuildTreeTargets $_ $native }
    }
    if ($scope -in 'All', 'ThirdParty') {
        $trees | ForEach-Object { Get-BuildTreeTargets $_ 'ThirdParty' }
    }
}

# Only generated output trees may be cleaned, including when source folders are ignored by Git.
function Assert-CleanTarget([string] $path) {
    $comparison = [StringComparison]::OrdinalIgnoreCase
    if (-not $path.StartsWith("$build\", $comparison) -and -not $path.StartsWith("$artifacts\", $comparison)) {
        throw "Clean target is outside the build and artifact directories: $path"
    }
    for (; $path -ne $workspace; $path = [IO.Path]::GetDirectoryName($path)) {
        if ((Get-Item -LiteralPath $path -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Clean target crosses a filesystem redirect: $path"
        }
    }
}

$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../..')).Path
if (-not (Test-Path -LiteralPath (Join-Path $workspace '.sparkle') -PathType Leaf)) {
    throw 'Clean requires a Sparkle source checkout.'
}

$build = Join-Path $workspace 'build'
$artifacts = Join-Path $workspace 'artifacts'
if ($Canonical) {
    $trees = @($build, (Join-Path $build 'private/tools/SparkleLauncher'))
} else {
    $trees = @(Join-Path $build "variants/$Variant")
    $artifacts = Join-Path $artifacts $Variant
}

Write-Host "Clean $artifacts"
Write-Host '1. All'
Write-Host '2. Content'
Write-Host '3. Native compilation artifacts'
Write-Host '4. Third-party compilation artifacts'
$choice = Read-Host 'Select a scope (Enter to cancel)'
if (-not $choice) { exit 0 }
$scope = @{ '1' = 'All'; '2' = 'Content'; '3' = 'Native'; '4' = 'ThirdParty' }[$choice]
if (-not $scope) { throw 'Choose a scope from 1 to 4.' }

$existing = @(Get-CleanTargets $scope | Where-Object { Test-Path -LiteralPath $_ } | Resolve-Path | ForEach-Object { $_.Path } | Sort-Object -Unique)
if ($existing.Count -eq 0) {
    Write-Host 'No generated outputs match this scope.'
    exit 0
}
$existing | ForEach-Object { Write-Host "  $_" }
$existing | ForEach-Object { Assert-CleanTarget $_ }
if ((Read-Host 'Remove the listed outputs? [y/N]') -ne 'y') { exit 0 }

try {
    $lock = [IO.File]::Open((Join-Path $workspace '.sparkle-source-cache.lock'), 'OpenOrCreate', 'ReadWrite', 'None')
} catch [IO.IOException] {
    throw "Clean could not lock the workspace. Let active builds, configure or Sync settle and retry. $($_.Exception.Message)"
}
try {
    foreach ($target in $existing) {
        # rmdir removes a link inside the tree without entering it, and read-only files with the rest.
        if (Test-Path -LiteralPath $target -PathType Container) { & cmd.exe /c rmdir /s /q "$target" } else { Remove-Item -LiteralPath $target -Force }
        if (Test-Path -LiteralPath $target) { throw "Could not remove $target. Close the programs that use it and retry." }
    }
    Write-Host 'Clean finished.'
} finally {
    $lock.Dispose()
}
