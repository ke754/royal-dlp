$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$test = Join-Path (Join-Path $root 'build') ('update-test-' + [Guid]::NewGuid().ToString('N'))
$oldLocal = $env:LOCALAPPDATA
try {
    $env:LOCALAPPDATA = Join-Path $test 'local'
    $updates = Join-Path $env:LOCALAPPDATA 'RoyalDlp\updates'
    $payload = Join-Path $test 'payload'
    $install = Join-Path $test 'install'
    New-Item -ItemType Directory -Force -Path $updates, $payload, $install | Out-Null
    $names = @('royal-dlp.exe', 'WebView2Loader.dll', 'RoyalDlp-Update.ps1', 'version.txt',
        'web/index.html', 'web/styles.css', 'web/app.js', 'web/logo.png')
    $hashes = @{}
    foreach ($name in $names) {
        $file = Join-Path $payload $name
        New-Item -ItemType Directory -Force -Path (Split-Path $file -Parent) | Out-Null
        $content = if ($name -eq 'version.txt') { 'setup-v2.2.1' } else { 'new ' + $name }
        [IO.File]::WriteAllText($file, $content)
        $hashes[$name] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    @{ version = 'setup-v2.2.1'; files = $hashes } | ConvertTo-Json -Depth 5 |
        Set-Content -LiteralPath (Join-Path $payload 'manifest.json') -Encoding UTF8
    [IO.File]::WriteAllText((Join-Path $install 'version.txt'), 'setup-v2.2.0')
    [IO.File]::WriteAllText((Join-Path $install 'royal-dlp.exe'), 'old executable')
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = Join-Path $updates 'test.zip'
    [IO.Compression.ZipFile]::CreateFromDirectory($payload, $zip)
    $hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
    $script = Join-Path $root 'updater\RoyalDlp-Update.ps1'
    & powershell -NoProfile -ExecutionPolicy Bypass -File $script -Apply -Package $zip -ExpectedHash ('0' * 64) -InstallDir $install
    if ($LASTEXITCODE -eq 0 -or (Get-Content -LiteralPath (Join-Path $install 'royal-dlp.exe') -Raw) -ne 'old executable') {
        throw 'Invalid package was not rejected'
    }
    & powershell -NoProfile -ExecutionPolicy Bypass -File $script -Apply -Package $zip -ExpectedHash $hash -InstallDir $install
    if ($LASTEXITCODE -ne 0) { throw 'Valid package failed to apply' }
    if ((Get-Content -LiteralPath (Join-Path $install 'version.txt') -Raw).Trim() -ne 'setup-v2.2.1') {
        throw 'Version was not updated'
    }
    Write-Host 'Update verification and installation tests passed.'
} finally {
    $env:LOCALAPPDATA = $oldLocal
    if (Test-Path -LiteralPath $test) {
        $resolved = (Resolve-Path -LiteralPath $test).Path
        $build = (Resolve-Path -LiteralPath (Join-Path $root 'build')).Path + [IO.Path]::DirectorySeparatorChar
        if ($resolved.StartsWith($build, [StringComparison]::OrdinalIgnoreCase)) {
            Remove-Item -LiteralPath $resolved -Recurse -Force
        }
    }
}
