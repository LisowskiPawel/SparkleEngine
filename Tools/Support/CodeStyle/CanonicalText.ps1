# The canonical text of a source, including shader syntax that clang-format cannot express.

function ConvertTo-CanonicalShaderText
{
    param([string] $Text)

    $canonicalText = [regex]::Replace(
        $Text,
        '^[\t ]*(?<Attribute>\[(?:shader|numthreads)[^\]\r\n]*\])[\t ]+(?<Code>\S[^\r\n]*)$',
        '${Attribute}' + "`n" + '${Code}',
        [Text.RegularExpressions.RegexOptions]::Multiline)
    $canonicalText = [regex]::Replace(
        $canonicalText,
        '^(?<Indent>[\t ]*)(?<Attribute>\[[^\]\r\n]+\])[\t ]+(?<Code>\S[^\r\n]*)$',
        '${Indent}${Attribute}' + "`n" + '${Indent}${Code}',
        [Text.RegularExpressions.RegexOptions]::Multiline)

    $lines = $canonicalText.Split([string[]] @("`n"), [StringSplitOptions]::None)
    for ($lineIndex = 0; $lineIndex -lt $lines.Count; ++$lineIndex)
    {
        if ($lines[$lineIndex] -notmatch '^\[(?:shader|numthreads)')
        {
            continue
        }

        $signatureLineIndex = $lineIndex + 1
        if ($signatureLineIndex -ge $lines.Count)
        {
            continue
        }

        $lines[$signatureLineIndex] = $lines[$signatureLineIndex].TrimStart()
        for (++$signatureLineIndex; $signatureLineIndex -lt $lines.Count -and $lines[$signatureLineIndex].Trim() -ne "{"; ++$signatureLineIndex)
        {
            $lines[$signatureLineIndex] = "`t" + $lines[$signatureLineIndex].TrimStart()
        }
    }

    return $lines -join "`n"
}

function Get-CanonicalText
{
    param([string] $ClangFormat, [string] $Path)

    # Compare formatted text: clang-format 22 can report no-op replacements in --dry-run.
    $formattedLines = @(& $ClangFormat --Werror --style=file $Path)
    if ($LASTEXITCODE -ne 0) { throw "clang-format could not format '$Path'." }

    $canonicalText = ($formattedLines -join "`n") + "`n"
    if ($Path -match '\.hlsli?$')
    {
        # clang-format uses its C++ parser for HLSL; restore own-line shader attributes.
        return ConvertTo-CanonicalShaderText -Text $canonicalText
    }
    return $canonicalText
}
