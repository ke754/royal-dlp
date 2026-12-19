$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$InstallerDir = Join-Path $Root 'installer'
$StageDir = Join-Path $InstallerDir 'stage'
$BuildDir = Join-Path $Root 'build'
$SetupExe = Join-Path $Root 'RoyalDlp-Setup.exe'
$RuntimeBootstrapper = Join-Path $InstallerDir 'WebView2Bootstrapper.exe'

$signature = Get-AuthenticodeSignature -LiteralPath $RuntimeBootstrapper
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft Corporation') {
    throw 'The Microsoft WebView2 Bootstrapper signature is invalid'
}
Write-Host '[1/3] Building Royal dlp...'
& (Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe') `
    -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'build.ps1')
if ($LASTEXITCODE -ne 0) { throw 'Application build failed' }
New-Item -ItemType Directory -Force -Path $StageDir, $BuildDir | Out-Null
$Payload = [ordered]@{
    'RoyalDlp.exe' = Join-Path $BuildDir 'royal-dlp.exe'
    'MicrosoftEdgeWebView2Setup.exe' = $RuntimeBootstrapper
    'WebView2Loader.dll' = Join-Path $Root 'third_party\webview2\WebView2Loader.dll'
    'index.html' = Join-Path $Root 'web\index.html'
    'styles.css' = Join-Path $Root 'web\styles.css'
    'app.js' = Join-Path $Root 'web\app.js'
    'logo.png' = Join-Path $Root 'web\logo.png'
    'royal-setup.ico' = Join-Path $Root 'assets\royal-setup.ico'
    'RoyalDlp-Update.ps1' = Join-Path $Root 'updater\RoyalDlp-Update.ps1'
    'version.txt' = Join-Path $Root 'updater\version.txt'
    'Install-RoyalDlp.ps1' = Join-Path $InstallerDir 'Install-RoyalDlp.ps1'
    'uninstall.ps1' = Join-Path $InstallerDir 'Uninstall-RoyalDlp.ps1'
    'WebView2-LICENSE.txt' = Join-Path $Root 'third_party\webview2\LICENSE.txt'
    'THIRD-PARTY-NOTICES.txt' = Join-Path $InstallerDir 'THIRD-PARTY-NOTICES.txt'
    'INSTALL-REQUIREMENTS.txt' = Join-Path $InstallerDir 'INSTALL-REQUIREMENTS.txt'
}
foreach ($name in $Payload.Keys) {
    if (-not (Test-Path -LiteralPath $Payload[$name] -PathType Leaf)) { throw "Missing payload: $name" }
    Copy-Item -LiteralPath $Payload[$name] -Destination (Join-Path $StageDir $name) -Force
}
Write-Host '[2/3] Embedding setup payload and icon...'
$payloadPath = Join-Path $BuildDir 'setup-payload.bin'
$writer = New-Object IO.BinaryWriter ([IO.File]::Create($payloadPath))
try {
    $writer.Write([byte[]][Text.Encoding]::ASCII.GetBytes('RDL1'))
    $writer.Write([uint32]$Payload.Count)
    foreach ($name in $Payload.Keys) {
        $nameBytes = [Text.Encoding]::ASCII.GetBytes($name)
        $bytes = [IO.File]::ReadAllBytes((Join-Path $StageDir $name))
        $writer.Write([uint32]$nameBytes.Length)
        $writer.Write([byte[]]$nameBytes)
        $writer.Write([uint64]$bytes.Length)
        $writer.Write([byte[]]$bytes)
    }
} finally { $writer.Dispose() }
$resource = Join-Path $BuildDir 'setup-resource.o'
& windres -I (Join-Path $Root 'assets') -I $BuildDir (Join-Path $InstallerDir 'setup.rc') -O coff -o $resource
if ($LASTEXITCODE -ne 0) { throw 'Setup resource compilation failed' }
$builtSetup = Join-Path $BuildDir 'RoyalDlp-Setup.exe'
& g++ -std=c++20 -O2 -mwindows -static (Join-Path $InstallerDir 'setup.cpp') $resource -o $builtSetup -luser32
if ($LASTEXITCODE -ne 0) { throw 'Setup compilation failed' }
Copy-Item -LiteralPath $builtSetup -Destination $SetupExe -Force
Copy-Item -LiteralPath $SetupExe -Destination (Join-Path $InstallerDir 'RoyalDlp-Setup.exe') -Force
Compress-Archive -LiteralPath $InstallerDir -DestinationPath (Join-Path $Root 'installer.zip') -Force
Write-Host '[3/3] Setup package ready:'
Write-Host $SetupExe
