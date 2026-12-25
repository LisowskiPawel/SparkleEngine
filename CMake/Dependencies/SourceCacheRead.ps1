# Runs one build command as a reader of the source cache, so the cache cannot change underneath it.
$ErrorActionPreference = 'Stop'
# Forward the native command text so compiler switches, definitions and quotes keep their spelling.
$argument = '("[^"]*"|\S+)'
if ([Environment]::CommandLine -notmatch "(?s)\s\S?-File\S?\s+$argument\s+$argument\s+$argument(.*)$")
{
    throw 'Invoke with powershell -File SourceCacheRead.ps1 <lock file> <executable> [arguments].'
}
$lockFile = $Matches[2].Trim('"')
$start = [Diagnostics.ProcessStartInfo]::new($Matches[3].Trim('"'), $Matches[4])
$start.UseShellExecute = $false
$sharing = [IO.FileShare]::Read -bor [IO.FileShare]::Inheritable
try { $reader = [IO.File]::Open($lockFile, [IO.FileMode]::Open, [IO.FileAccess]::Read, $sharing) }
catch [IO.IOException]
{
    throw "Cannot read source dependency cache through '$lockFile'. Retry after configure or Clean settles. $($_.Exception.Message)"
}
# The inherited handle keeps the cache readable until the command and its children exit.
$process = [Diagnostics.Process]::Start($start)
$process.WaitForExit()
exit $process.ExitCode
