LR"PS(
param([switch]$Force)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$root = Join-Path $env:LOCALAPPDATA 'RoyalDlp\tools\yt-dlp'
$mutex = New-Object Threading.Mutex($false, 'Local\RoyalDlp-YtDlp-Update')
$locked = $false
$partial = $null
try {
    $locked = $mutex.WaitOne(0)
    if (-not $locked) { [Console]::WriteLine('{"status":"busy"}'); exit 0 }
    New-Item -ItemType Directory -Force -Path $root | Out-Null
    $checked = Join-Path $root 'last-check.txt'
    if (-not $Force -and (Test-Path -LiteralPath $checked) -and
        ((Get-Date).ToUniversalTime() - (Get-Item -LiteralPath $checked).LastWriteTimeUtc).TotalHours -lt 24) {
        [Console]::WriteLine('{"status":"recent"}'); exit 0
    }
    $release = Invoke-RestMethod -Uri 'https://api.github.com/repos/yt-dlp/yt-dlp/releases/latest' -Headers @{
        'User-Agent' = 'RoyalDlp'; Accept = 'application/vnd.github+json'
    } -TimeoutSec 45
    $tag = [string]$release.tag_name
    if ($tag -notmatch '^\d{4}\.\d{2}\.\d{2}(?:\.\d+)?$') { throw 'Unexpected release tag' }
    $name = if ([Environment]::Is64BitOperatingSystem) { 'yt-dlp.exe' } else { 'yt-dlp_x86.exe' }
    $assets = @($release.assets | Where-Object { $_.name -eq $name })
    if ($assets.Count -ne 1 -or $assets[0].digest -notmatch '^sha256:([a-fA-F0-9]{64})$') { throw 'Missing release digest' }
    $hash = $Matches[1].ToLowerInvariant()
    $url = "https://github.com/yt-dlp/yt-dlp/releases/download/$tag/$name"
    if ($assets[0].browser_download_url -ne $url) { throw 'Unexpected release URL' }
    $dir = Join-Path $root $tag
    $exe = Join-Path $dir 'yt-dlp.exe'
    if (-not (Test-Path -LiteralPath $exe)) {
        $partial = Join-Path $root ([Guid]::NewGuid().ToString('N') + '.download.exe')
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $partial -TimeoutSec 180
        if ((Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash.ToLowerInvariant() -ne $hash) { throw 'Digest mismatch' }
        $version = & $partial --version
        if ($LASTEXITCODE -ne 0 -or ([string]$version).Trim() -ne $tag) { throw 'Version verification failed' }
        New-Item -ItemType Directory -Force -Path $dir | Out-Null
        Move-Item -LiteralPath $partial -Destination $exe
        $partial = $null
    } elseif ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant() -ne $hash) {
        throw 'Existing managed executable has an unexpected digest'
    }
    $pointer = Join-Path $root 'current.txt'
    $old = if (Test-Path -LiteralPath $pointer) { (Get-Content -LiteralPath $pointer -Raw).Trim() } else { '' }
    if ($old -ne $tag) {
        $temp = Join-Path $root ([Guid]::NewGuid().ToString('N') + '.tmp')
        [IO.File]::WriteAllText($temp, $tag, [Text.Encoding]::ASCII)
        if (Test-Path -LiteralPath $pointer) {
            $backup = $temp + '.bak'
            [IO.File]::Replace($temp, $pointer, $backup)
            Remove-Item -LiteralPath $backup -Force -ErrorAction SilentlyContinue
        }
        else { [IO.File]::Move($temp, $pointer) }
    }
    [IO.File]::WriteAllText($checked, [DateTime]::UtcNow.ToString('o'))
    $status = if ($old -eq $tag) { 'current' } else { 'updated' }
    [Console]::WriteLine((@{ status = $status; version = $tag } | ConvertTo-Json -Compress))
} catch {
    [Console]::WriteLine((@{ status = 'error'; message = $_.Exception.Message } | ConvertTo-Json -Compress))
} finally {
    if ($partial -and (Test-Path -LiteralPath $partial)) { Remove-Item -LiteralPath $partial -Force -ErrorAction SilentlyContinue }
    if ($locked) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
)PS"
