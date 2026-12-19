param(
    [switch]$Check,
    [switch]$Retry,
    [switch]$Apply,
    [string]$Package,
    [string]$ExpectedHash,
    [string]$InstallDir,
    [int]$WaitPid,
    [switch]$Restart
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$updates = Join-Path $env:LOCALAPPDATA 'RoyalDlp\updates'
$allowed = @('royal-dlp.exe', 'WebView2Loader.dll', 'RoyalDlp-Update.ps1', 'version.txt',
    'web/index.html', 'web/styles.css', 'web/app.js', 'web/logo.png')

function Get-ReleaseVersion([string]$tag) {
    if ($tag -notmatch '^setup-v(\d+\.\d+\.\d+)$') { throw 'Invalid release version' }
    return [version]$Matches[1]
}
function Get-Sha([string]$path) { return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() }
function Expand-VerifiedPackage([string]$path, [string]$hash, [string]$destination) {
    if ($hash -notmatch '^[a-fA-F0-9]{64}$' -or (Get-Sha $path) -ne $hash.ToLowerInvariant()) {
        throw 'Update package hash mismatch'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::OpenRead($path)
    try {
        if ($zip.Entries.Count -gt 20) { throw 'Too many update files' }
        $entries = @{}
        foreach ($entry in $zip.Entries) {
            $name = $entry.FullName.Replace('\', '/')
            if ($name.EndsWith('/') -and $entry.Length -eq 0) { continue }
            if ($name -ne 'manifest.json' -and $name -notin $allowed) { throw 'Unexpected update file' }
            if ($entries.ContainsKey($name) -or $entry.Length -gt 104857600) { throw 'Invalid update entry' }
            $entries[$name] = $entry
        }
        if (-not $entries.ContainsKey('manifest.json') -or $entries['manifest.json'].Length -gt 131072) {
            throw 'Missing update manifest'
        }
        $reader = New-Object IO.StreamReader ($entries['manifest.json'].Open())
        try { $manifest = $reader.ReadToEnd() | ConvertFrom-Json } finally { $reader.Dispose() }
        [void](Get-ReleaseVersion $manifest.version)
        foreach ($name in $allowed) {
            if (-not $entries.ContainsKey($name)) { throw "Missing update file: $name" }
            $expected = [string]$manifest.files.$name
            if ($expected -notmatch '^[a-fA-F0-9]{64}$') { throw "Missing file hash: $name" }
            $target = Join-Path $destination $name
            New-Item -ItemType Directory -Force -Path (Split-Path $target -Parent) | Out-Null
            $input = $entries[$name].Open()
            $output = [IO.File]::Create($target)
            try { $input.CopyTo($output) } finally { $output.Dispose(); $input.Dispose() }
            if ((Get-Sha $target) -ne $expected.ToLowerInvariant()) { throw "Invalid file hash: $name" }
        }
        if ((Get-Content -LiteralPath (Join-Path $destination 'version.txt') -Raw).Trim() -ne $manifest.version) {
            throw 'Update version mismatch'
        }
        return [string]$manifest.version
    } finally { $zip.Dispose() }
}

if ($Check) {
    try {
        $current = Get-ReleaseVersion ((Get-Content -LiteralPath (Join-Path $PSScriptRoot 'version.txt') -Raw).Trim())
        $headers = @{ 'User-Agent' = 'RoyalDlp-Updater'; Accept = 'application/vnd.github+json' }
        $release = Invoke-RestMethod -Uri 'https://api.github.com/repos/ke754/royal-dlp/releases/latest' -Headers $headers -TimeoutSec 45
        $version = Get-ReleaseVersion $release.tag_name
        if ($version -le $current) { [Console]::WriteLine('{"status":"current"}'); exit 0 }
        $failed = Join-Path $updates ($release.tag_name + '.failed')
        if (Test-Path -LiteralPath $failed) {
            if ($Retry) { Remove-Item -LiteralPath $failed -Force }
            else { throw 'Previous update failed. Use Check for updates to retry.' }
        }
        $asset = @($release.assets | Where-Object { $_.name -eq 'RoyalDlp-Update.zip' })
        if ($asset.Count -ne 1 -or $asset[0].digest -notmatch '^sha256:([a-fA-F0-9]{64})$') {
            throw 'Release lacks a verified update package'
        }
        $hash = $Matches[1].ToLowerInvariant()
        $expectedUrl = 'https://github.com/ke754/royal-dlp/releases/download/' + $release.tag_name + '/RoyalDlp-Update.zip'
        if ($asset[0].browser_download_url -ne $expectedUrl) { throw 'Unexpected update URL' }
        New-Item -ItemType Directory -Force -Path $updates | Out-Null
        $packagePath = Join-Path $updates ($release.tag_name + '.zip')
        if (-not (Test-Path -LiteralPath $packagePath) -or (Get-Sha $packagePath) -ne $hash) {
            $partial = $packagePath + '.download'
            Invoke-WebRequest -UseBasicParsing -Uri $expectedUrl -OutFile $partial -TimeoutSec 180
            if ((Get-Sha $partial) -ne $hash) { Remove-Item -LiteralPath $partial -Force; throw 'Download hash mismatch' }
            Move-Item -LiteralPath $partial -Destination $packagePath -Force
        }
        $verify = Join-Path $updates ('verify-' + [Guid]::NewGuid().ToString('N'))
        try {
            $verifiedVersion = Expand-VerifiedPackage $packagePath $hash $verify
            if ($verifiedVersion -ne $release.tag_name) { throw 'Release version mismatch' }
        } finally { if (Test-Path -LiteralPath $verify) { Remove-Item -LiteralPath $verify -Recurse -Force } }
        [Console]::WriteLine((@{ status = 'ready'; version = $release.tag_name; package = $packagePath; hash = $hash } | ConvertTo-Json -Compress))
    } catch {
        [Console]::WriteLine((@{ status = 'error'; message = $_.Exception.Message } | ConvertTo-Json -Compress))
    }
    exit 0
}

if ($Apply) {
    $stage = $null
    $backup = $null
    $changed = @()
    try {
        if (-not $InstallDir -or -not $Package -or -not $ExpectedHash) { throw 'Missing update parameters' }
        $root = [IO.Path]::GetFullPath($InstallDir).TrimEnd('\')
        $packageFull = [IO.Path]::GetFullPath($Package)
        if (-not $packageFull.StartsWith(([IO.Path]::GetFullPath($updates).TrimEnd('\') + '\'), [StringComparison]::OrdinalIgnoreCase)) {
            throw 'Invalid update location'
        }
        New-Item -ItemType Directory -Force -Path $updates | Out-Null
        $stage = Join-Path $updates ('stage-' + [Guid]::NewGuid().ToString('N'))
        $version = Expand-VerifiedPackage $packageFull $ExpectedHash $stage
        $current = Get-ReleaseVersion ((Get-Content -LiteralPath (Join-Path $root 'version.txt') -Raw).Trim())
        if ((Get-ReleaseVersion $version) -le $current) { throw 'Update is not newer' }
        if ($WaitPid -gt 0) {
            $process = Get-Process -Id $WaitPid -ErrorAction SilentlyContinue
            if ($process -and -not $process.WaitForExit(120000)) { throw 'Application did not exit' }
        }
        $backup = Join-Path $updates ('backup-' + [Guid]::NewGuid().ToString('N'))
        foreach ($name in $allowed) {
            $target = Join-Path $root $name
            $old = Join-Path $backup $name
            $existed = Test-Path -LiteralPath $target -PathType Leaf
            if ($existed) {
                New-Item -ItemType Directory -Force -Path (Split-Path $old -Parent) | Out-Null
                Copy-Item -LiteralPath $target -Destination $old -Force
            }
            $changed += @{ Name = $name; Existed = $existed }
            New-Item -ItemType Directory -Force -Path (Split-Path $target -Parent) | Out-Null
            Copy-Item -LiteralPath (Join-Path $stage $name) -Destination $target -Force
        }
        if ($Restart) { Start-Process -FilePath (Join-Path $root 'royal-dlp.exe') }
        $failed = Join-Path $updates ($version + '.failed')
        if (Test-Path -LiteralPath $failed) { Remove-Item -LiteralPath $failed -Force }
        exit 0
    } catch {
        try {
            New-Item -ItemType Directory -Force -Path $updates | Out-Null
            Add-Content -LiteralPath (Join-Path $updates 'apply.log') -Value ((Get-Date -Format o) + ' ' + $_.Exception.Message)
            $tag = [IO.Path]::GetFileNameWithoutExtension($Package)
            if ($tag -match '^setup-v\d+\.\d+\.\d+$') {
                [IO.File]::WriteAllText((Join-Path $updates ($tag + '.failed')), 'Update failed')
            }
        } catch {}
        if ($backup) {
            foreach ($item in $changed) {
                $target = Join-Path $root $item.Name
                $old = Join-Path $backup $item.Name
                try {
                    if ($item.Existed) { Copy-Item -LiteralPath $old -Destination $target -Force }
                    elseif (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Force }
                } catch {}
            }
        }
        if ($Restart -and $root) { try { Start-Process -FilePath (Join-Path $root 'royal-dlp.exe') } catch {} }
        exit 1
    } finally {
        if ($stage -and (Test-Path -LiteralPath $stage)) { Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue }
    }
}
