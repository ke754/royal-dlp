$ErrorActionPreference = 'Stop'
$installDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$shell = New-Object -ComObject WScript.Shell
$runningApp = Get-Process -Name 'royal-dlp' -ErrorAction SilentlyContinue | Where-Object {
    $_.Path -and $_.Path.StartsWith($installDir, [System.StringComparison]::OrdinalIgnoreCase)
}
if ($runningApp) {
    $null = $shell.Popup('Close Royal dlp before uninstalling, then try again.', 0, 'Royal dlp Uninstall', 48)
    exit 1
}
$answer = $shell.Popup('Remove Royal dlp and its installed program files? Your downloads and settings will be kept.', 0, 'Royal dlp Uninstall', 4 + 32)
if ($answer -ne 6) { exit 0 }

$startMenuDir = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Royal dlp'
$desktopShortcut = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'Royal dlp.lnk'
Remove-Item -LiteralPath $startMenuDir -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $desktopShortcut -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\RoyalDlp' -Recurse -Force -ErrorAction SilentlyContinue

# Remove the installation after this script exits, because Windows keeps the
# running PowerShell process associated with files under the install directory.
$cmdPath = Join-Path $env:TEMP ('RoyalDlp-Uninstall-' + [Guid]::NewGuid().ToString('N') + '.cmd')
$cmdText = "@echo off`r`ntimeout /t 2 /nobreak >nul`r`nrmdir /s /q `"$installDir`"`r`ndel /q `"%~f0`"`r`n"
[System.IO.File]::WriteAllText($cmdPath, $cmdText, [System.Text.Encoding]::ASCII)
Start-Process -FilePath $env:ComSpec -ArgumentList @('/c', "`"$cmdPath`"") -WindowStyle Hidden
