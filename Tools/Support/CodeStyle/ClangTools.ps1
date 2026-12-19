Set-StrictMode -Version Latest

function Resolve-ClangFormat
{
    param(
        [string] $ConfiguredPath,
        [string] $RequiredVersion
    )

    $pathCommand = Get-Command clang-format -CommandType Application -ErrorAction SilentlyContinue
    $candidates = @(
        $ConfiguredPath
        $env:SPARKLE_CLANG_FORMAT
        if ($pathCommand) { $pathCommand[0].Source }
        Join-Path $env:ProgramFiles 'LLVM/bin/clang-format.exe'
    )
    foreach ($candidate in $candidates)
    {
        if ($candidate -and (Test-Path -LiteralPath $candidate -PathType Leaf))
        {
            $executable = (Resolve-Path -LiteralPath $candidate).Path
            $version = (& $executable --version 2>&1 | Out-String).Trim()
            if ($LASTEXITCODE -ne 0 -or $version -notmatch "version $([regex]::Escape($RequiredVersion))(?:\s|$)")
            {
                throw "Expected clang-format $RequiredVersion, got '$version'."
            }

            return $executable
        }
    }

    throw "clang-format $RequiredVersion was not found. Pass its configured path or set SPARKLE_CLANG_FORMAT."
}
