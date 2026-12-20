$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$base = Join-Path (Join-Path $root 'build') ('managed-test-' + [Guid]::NewGuid().ToString('N'))
$originalLocal = $env:LOCALAPPDATA
New-Item -ItemType Directory -Path $base | Out-Null
try {
    $env:LOCALAPPDATA = Join-Path $base 'local'
    $scriptFile = Join-Path $base 'update.ps1'
    $lines = Get-Content -LiteralPath (Join-Path $root 'src/managed_ytdlp_script.inc') |
        Select-Object -Skip 1 | Select-Object -SkipLast 1
    Set-Content -LiteralPath $scriptFile -Value $lines -Encoding ASCII
    function Invoke-RestMethod {
        param($Uri, $Headers, $TimeoutSec)
        return @{ tag_name = $global:fakeTag; assets = @(@{
            name = 'yt-dlp.exe'; digest = 'sha256:' + $global:fakeHash
            browser_download_url = "https://github.com/yt-dlp/yt-dlp/releases/download/$global:fakeTag/yt-dlp.exe"
        }) }
    }
    function Invoke-WebRequest {
        param([switch]$UseBasicParsing, $Uri, $OutFile, $TimeoutSec)
        Copy-Item -LiteralPath $global:fakeFixture -Destination $OutFile
    }
    function Invoke-TestUpdate {
        param([switch]$Force)
        $previous = [Console]::Out
        $writer = New-Object IO.StringWriter
        try {
            [Console]::SetOut($writer)
            & $scriptFile -Force:$Force
        } finally { [Console]::SetOut($previous) }
        return ($writer.ToString() | ConvertFrom-Json)
    }
    foreach ($i in 1..2) {
        $global:fakeTag = if ($i -eq 1) { '2026.12.12' } else { '2026.12.13' }
        $global:fakeFixture = Join-Path $base ("fixture$i.exe")
        $code = 'public class FakeYtdlp' + $i + ' { public static void Main() { System.Console.WriteLine("' + $global:fakeTag + '"); } }'
        Add-Type -TypeDefinition $code -OutputAssembly $global:fakeFixture -OutputType ConsoleApplication
        $global:fakeHash = (Get-FileHash -LiteralPath $global:fakeFixture -Algorithm SHA256).Hash.ToLowerInvariant()
        $result = Invoke-TestUpdate -Force
        if ($result.status -ne 'updated') { throw "Update failed: $($result.message)" }
    }
    $result = Invoke-TestUpdate
    if ($result.status -ne 'recent') { throw 'Cache check failed' }
    $global:fakeTag = '2026.12.14'
    $global:fakeHash = '0' * 64
    $result = Invoke-TestUpdate -Force
    if ($result.status -ne 'error') { throw 'Invalid digest was accepted' }
    $pointer = Join-Path $env:LOCALAPPDATA 'RoyalDlp/tools/yt-dlp/current.txt'
    if ((Get-Content -LiteralPath $pointer -Raw).Trim() -ne '2026.12.13') { throw 'Pointer changed after failure' }
    Write-Host 'Managed yt-dlp tests passed.'
} finally {
    $env:LOCALAPPDATA = $originalLocal
    $resolved = [IO.Path]::GetFullPath($base)
    $build = [IO.Path]::GetFullPath((Join-Path $root 'build')) + [IO.Path]::DirectorySeparatorChar
    if ($resolved.StartsWith($build, [StringComparison]::OrdinalIgnoreCase)) {
        Remove-Item -LiteralPath $resolved -Recurse -Force -ErrorAction SilentlyContinue
    }
}
