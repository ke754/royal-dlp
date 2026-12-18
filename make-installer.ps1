$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$InstallerDir = Join-Path $Root 'installer'
$StageDir = Join-Path $InstallerDir 'stage'
$SetupExe = Join-Path $Root 'RoyalDlp-Setup.exe'
$SedPath = Join-Path $InstallerDir 'RoyalDlpSetup.sed'
$IExpress = Join-Path $env:WINDIR 'System32\iexpress.exe'
$RuntimeBootstrapper = Join-Path $InstallerDir 'WebView2Bootstrapper.exe'

if (-not (Test-Path -LiteralPath $IExpress)) {
    throw "IExpress was not found: $IExpress"
}
if (-not (Test-Path -LiteralPath $RuntimeBootstrapper -PathType Leaf)) {
    throw "Microsoft WebView2 Bootstrapper is missing: $RuntimeBootstrapper"
}
$RuntimeSignature = Get-AuthenticodeSignature -LiteralPath $RuntimeBootstrapper
if ($RuntimeSignature.Status -ne 'Valid' -or $RuntimeSignature.SignerCertificate.Subject -notmatch 'Microsoft Corporation') {
    throw 'The Microsoft WebView2 Bootstrapper signature is invalid'
}

Write-Host '[1/3] Building Royal dlp application...'
& (Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe') `
    -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'build.ps1')
if ($LASTEXITCODE -ne 0) { throw 'Application build failed' }

New-Item -ItemType Directory -Force -Path $StageDir | Out-Null
$Payload = [ordered]@{
    'RoyalDlp.exe' = Join-Path $Root 'build\royal-dlp.exe'
    'MicrosoftEdgeWebView2Setup.exe' = $RuntimeBootstrapper
    'WebView2Loader.dll' = Join-Path $Root 'third_party\webview2\WebView2Loader.dll'
    'index.html' = Join-Path $Root 'web\index.html'
    'styles.css' = Join-Path $Root 'web\styles.css'
    'app.js' = Join-Path $Root 'web\app.js'
    'logo.png' = Join-Path $Root 'web\logo.png'
    'Install-RoyalDlp.ps1' = Join-Path $InstallerDir 'Install-RoyalDlp.ps1'
    'uninstall.ps1' = Join-Path $InstallerDir 'Uninstall-RoyalDlp.ps1'
    'WebView2-LICENSE.txt' = Join-Path $Root 'third_party\webview2\LICENSE.txt'
    'THIRD-PARTY-NOTICES.txt' = Join-Path $InstallerDir 'THIRD-PARTY-NOTICES.txt'
    'INSTALL-REQUIREMENTS.txt' = Join-Path $InstallerDir 'INSTALL-REQUIREMENTS.txt'
}

foreach ($Name in $Payload.Keys) {
    $Source = $Payload[$Name]
    if (-not (Test-Path -LiteralPath $Source -PathType Leaf)) {
        throw "Installer input is missing: $Source"
    }
    Copy-Item -LiteralPath $Source -Destination (Join-Path $StageDir $Name) -Force
}

if ($StageDir.Contains(' ') -or $SetupExe.Contains(' ')) {
    throw 'IExpress requires installer source and output paths without spaces.'
}

$FileNames = @($Payload.Keys)
$FileEntries = for ($i = 0; $i -lt $FileNames.Count; $i++) {
    "FILE$i=`"$($FileNames[$i])`""
}
$FileMapEntries = for ($i = 0; $i -lt $FileNames.Count; $i++) {
    "%FILE$i%="
}

$Sed = @"
[Version]
Class=IEXPRESS
SEDVersion=3
[Options]
PackagePurpose=InstallApp
ShowInstallProgramWindow=0
HideExtractAnimation=1
UseLongFileName=1
InsideCompressed=1
CAB_FixedSize=0
CAB_ResvCodeSigning=0
RebootMode=N
InstallPrompt=%InstallPrompt%
DisplayLicense=%DisplayLicense%
FinishMessage=%FinishMessage%
TargetName=%TargetName%
FriendlyName=%FriendlyName%
AppLaunched=%AppLaunched%
PostInstallCmd=%PostInstallCmd%
AdminQuietInstCmd=%AdminQuietInstCmd%
UserQuietInstCmd=%UserQuietInstCmd%
SourceFiles=SourceFiles
[Strings]
InstallPrompt=
DisplayLicense=
FinishMessage=
TargetName=$SetupExe
FriendlyName=Royal dlp Setup
AppLaunched=powershell.exe -STA -NoLogo -NoProfile -ExecutionPolicy Bypass -File Install-RoyalDlp.ps1
PostInstallCmd=<None>
AdminQuietInstCmd=
UserQuietInstCmd=
$($FileEntries -join "`r`n")
[SourceFiles]
SourceFiles0=$StageDir\
[SourceFiles0]
$($FileMapEntries -join "`r`n")
"@

[System.IO.File]::WriteAllText($SedPath, $Sed, [System.Text.Encoding]::ASCII)
Write-Host '[2/3] Packaging setup executable with Windows IExpress...'
Remove-Item -LiteralPath $SetupExe -Force -ErrorAction SilentlyContinue
$Packager = Start-Process -FilePath $IExpress -ArgumentList @('/N', '/Q', '/M', $SedPath) -WindowStyle Hidden -Wait -PassThru
for ($attempt = 0; $attempt -lt 15 -and -not (Test-Path -LiteralPath $SetupExe -PathType Leaf); $attempt++) {
    Start-Sleep -Milliseconds 500
}
if (-not (Test-Path -LiteralPath $SetupExe -PathType Leaf)) {
    throw 'IExpress failed to create RoyalDlp-Setup.exe'
}
$SetupInfo = Get-Item -LiteralPath $SetupExe
$Header = $null
for ($attempt = 0; $attempt -lt 60 -and -not $Header; $attempt++) {
    try {
        $stream = [System.IO.File]::Open($SetupExe, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
        $magic = New-Object byte[] 2
        if ($stream.Read($magic, 0, 2) -eq 2) { $Header = $magic }
        $stream.Dispose()
    } catch {
        Start-Sleep -Milliseconds 500
    }
}
if ($SetupInfo.Length -lt 500000 -or -not $Header -or $Header[0] -ne 0x4D -or $Header[1] -ne 0x5A) {
    throw 'IExpress produced an invalid or incomplete setup executable'
}
if ($Packager.ExitCode -ne 0) {
    Write-Warning "IExpress returned code $($Packager.ExitCode) but generated a valid setup executable."
}

Write-Host '[3/3] Setup package ready:'
Write-Host $SetupExe
Copy-Item -LiteralPath $SetupExe -Destination (Join-Path $InstallerDir 'RoyalDlp-Setup.exe') -Force
Compress-Archive -LiteralPath $InstallerDir -DestinationPath (Join-Path $Root 'installer.zip') -Force
