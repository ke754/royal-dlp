$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()

$runtimeGuid = '{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'
$runtimeKeys = @(
    "HKCU:\Software\Microsoft\EdgeUpdate\Clients\$runtimeGuid",
    "HKLM:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$runtimeGuid",
    "HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\$runtimeGuid"
)

function Get-WebViewRuntimeVersion {
    foreach ($key in $runtimeKeys) {
        try {
            $value = (Get-ItemProperty -LiteralPath $key -Name pv -ErrorAction Stop).pv
            $version = [version]'0.0.0.0'
            if ([version]::TryParse([string]$value, [ref]$version) -and $version -gt [version]'0.0.0.0') {
                return [string]$version
            }
        } catch { }
    }
    return $null
}

function Show-Message([string]$message, [System.Windows.Forms.MessageBoxIcon]$icon = 'Information') {
    [void][System.Windows.Forms.MessageBox]::Show(
        $message, 'Royal dlp Setup', [System.Windows.Forms.MessageBoxButtons]::OK, $icon)
}

$runtimeVersion = Get-WebViewRuntimeVersion
$defaultInstallDir = Join-Path $env:LOCALAPPDATA 'Programs\RoyalDlp'

$form = New-Object System.Windows.Forms.Form
$setupIcon = Join-Path $PSScriptRoot 'royal-setup.ico'
if (Test-Path -LiteralPath $setupIcon -PathType Leaf) {
    $form.Icon = New-Object System.Drawing.Icon($setupIcon)
}
$form.Text = 'Royal dlp Setup'
$form.ClientSize = New-Object System.Drawing.Size(540, 310)
$form.FormBorderStyle = [System.Windows.Forms.FormBorderStyle]::FixedDialog
$form.MaximizeBox = $false
$form.MinimizeBox = $false
$form.StartPosition = [System.Windows.Forms.FormStartPosition]::CenterScreen
$form.RightToLeft = [System.Windows.Forms.RightToLeft]::Yes
$form.RightToLeftLayout = $true

$title = New-Object System.Windows.Forms.Label
$title.Text = 'تثبيت Royal dlp'
$title.Font = New-Object System.Drawing.Font('Segoe UI', 15, [System.Drawing.FontStyle]::Bold)
$title.Location = New-Object System.Drawing.Point(24, 18)
$title.Size = New-Object System.Drawing.Size(490, 32)
$form.Controls.Add($title)

$pathLabel = New-Object System.Windows.Forms.Label
$pathLabel.Text = 'اختر مجلد تثبيت الأداة:'
$pathLabel.Location = New-Object System.Drawing.Point(24, 62)
$pathLabel.Size = New-Object System.Drawing.Size(490, 22)
$form.Controls.Add($pathLabel)

$pathBox = New-Object System.Windows.Forms.TextBox
$pathBox.Text = $defaultInstallDir
$pathBox.Location = New-Object System.Drawing.Point(24, 88)
$pathBox.Size = New-Object System.Drawing.Size(390, 25)
$pathBox.RightToLeft = [System.Windows.Forms.RightToLeft]::No
$form.Controls.Add($pathBox)

$browse = New-Object System.Windows.Forms.Button
$browse.Text = 'استعراض...'
$browse.Location = New-Object System.Drawing.Point(422, 86)
$browse.Size = New-Object System.Drawing.Size(92, 28)
$browse.Add_Click({
    $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
    $dialog.Description = 'اختر مجلد تثبيت Royal dlp'
    $dialog.ShowNewFolderButton = $true
    if (Test-Path -LiteralPath $pathBox.Text -PathType Container) { $dialog.SelectedPath = $pathBox.Text }
    if ($dialog.ShowDialog($form) -eq [System.Windows.Forms.DialogResult]::OK) { $pathBox.Text = $dialog.SelectedPath }
    $dialog.Dispose()
})
$form.Controls.Add($browse)

$runtimeCheck = New-Object System.Windows.Forms.CheckBox
$runtimeCheck.Text = 'تثبيت WebView2 Runtime تلقائياً إذا لم يكن موجوداً (موصى به)'
$runtimeCheck.Checked = $true
$runtimeCheck.Location = New-Object System.Drawing.Point(24, 132)
$runtimeCheck.Size = New-Object System.Drawing.Size(490, 25)
$form.Controls.Add($runtimeCheck)

$runtimeStatus = New-Object System.Windows.Forms.Label
$runtimeStatus.Location = New-Object System.Drawing.Point(48, 160)
$runtimeStatus.Size = New-Object System.Drawing.Size(466, 38)
$runtimeStatus.ForeColor = [System.Drawing.Color]::DimGray
$runtimeStatus.Text = if ($runtimeVersion) { "WebView2 Runtime موجود بالفعل ($runtimeVersion)، وسيتم تخطي تثبيته." } else { 'يلزم اتصال بالإنترنت لتنزيل WebView2 Runtime عند الحاجة.' }
$form.Controls.Add($runtimeStatus)

$desktopCheck = New-Object System.Windows.Forms.CheckBox
$desktopCheck.Text = 'إنشاء اختصار على سطح المكتب'
$desktopCheck.Checked = $true
$desktopCheck.Location = New-Object System.Drawing.Point(24, 208)
$desktopCheck.Size = New-Object System.Drawing.Size(490, 24)
$form.Controls.Add($desktopCheck)

$installButton = New-Object System.Windows.Forms.Button
$installButton.Text = 'تثبيت'
$installButton.Location = New-Object System.Drawing.Point(318, 256)
$installButton.Size = New-Object System.Drawing.Size(94, 32)
$installButton.DialogResult = [System.Windows.Forms.DialogResult]::OK
$form.Controls.Add($installButton)

$cancelButton = New-Object System.Windows.Forms.Button
$cancelButton.Text = 'إلغاء'
$cancelButton.Location = New-Object System.Drawing.Point(420, 256)
$cancelButton.Size = New-Object System.Drawing.Size(94, 32)
$cancelButton.DialogResult = [System.Windows.Forms.DialogResult]::Cancel
$form.Controls.Add($cancelButton)
$form.AcceptButton = $installButton
$form.CancelButton = $cancelButton

if ($form.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) {
    $form.Dispose()
    exit 0
}

$installDir = $null
$progressForm = $null
try {
    $installDir = [System.IO.Path]::GetFullPath($pathBox.Text.Trim())
    if ([string]::IsNullOrWhiteSpace($installDir) -or
        $installDir.TrimEnd('\') -eq [System.IO.Path]::GetPathRoot($installDir).TrimEnd('\')) {
        throw 'اختر مجلداً صالحاً غير جذر القرص.'
    }
    if (Test-Path -LiteralPath $installDir -PathType Leaf) { throw 'المسار المحدد اسم ملف وليس مجلداً.' }
    $directoryExisted = Test-Path -LiteralPath $installDir -PathType Container
    New-Item -ItemType Directory -Force -Path $installDir | Out-Null
    $writeProbe = Join-Path $installDir ('.royaldlp-write-test-' + [Guid]::NewGuid().ToString('N'))
    [System.IO.File]::WriteAllText($writeProbe, 'test')
    Remove-Item -LiteralPath $writeProbe -Force
    if (-not $directoryExisted -and -not (Get-ChildItem -LiteralPath $installDir -Force | Select-Object -First 1)) {
        Remove-Item -LiteralPath $installDir -Force
    }

    $progressForm = New-Object System.Windows.Forms.Form
    if ($form.Icon) { $progressForm.Icon = $form.Icon }
    $progressForm.Text = 'Royal dlp Setup'
    $progressForm.ClientSize = New-Object System.Drawing.Size(430, 110)
    $progressForm.FormBorderStyle = [System.Windows.Forms.FormBorderStyle]::FixedDialog
    $progressForm.ControlBox = $false
    $progressForm.StartPosition = [System.Windows.Forms.FormStartPosition]::CenterScreen
    $progressForm.RightToLeft = [System.Windows.Forms.RightToLeft]::Yes
    $progressForm.RightToLeftLayout = $true
    $progressLabel = New-Object System.Windows.Forms.Label
    $progressLabel.Text = 'جارٍ تجهيز التثبيت...'
    $progressLabel.Location = New-Object System.Drawing.Point(20, 34)
    $progressLabel.Size = New-Object System.Drawing.Size(390, 32)
    $progressForm.Controls.Add($progressLabel)
    $progressForm.Show()
    [System.Windows.Forms.Application]::DoEvents()

    if (-not $runtimeVersion) {
        if ($runtimeCheck.Checked) {
            $sourceDir = Split-Path -Parent $MyInvocation.MyCommand.Path
            $bootstrapper = Join-Path $sourceDir 'MicrosoftEdgeWebView2Setup.exe'
            if (-not (Test-Path -LiteralPath $bootstrapper -PathType Leaf)) {
                throw 'ملف تثبيت WebView2 المرفق غير موجود.'
            }
            $signature = Get-AuthenticodeSignature -LiteralPath $bootstrapper
            if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft Corporation') {
                throw 'تعذر التحقق من التوقيع الرقمي لمثبت WebView2 من Microsoft.'
            }

            $progressLabel.Text = 'جارٍ تنزيل وتثبيت WebView2 Runtime من Microsoft...'
            $progressForm.Refresh()
            [System.Windows.Forms.Application]::DoEvents()
            $runtimeProcess = Start-Process -FilePath $bootstrapper -ArgumentList @('/silent', '/install') -WindowStyle Hidden -PassThru
            while (-not $runtimeProcess.HasExited) {
                [System.Windows.Forms.Application]::DoEvents()
                Start-Sleep -Milliseconds 300
                $runtimeProcess.Refresh()
            }
            $runtimeVersion = $null
            for ($attempt = 0; $attempt -lt 40 -and -not $runtimeVersion; $attempt++) {
                $runtimeVersion = Get-WebViewRuntimeVersion
                if (-not $runtimeVersion) {
                    [System.Windows.Forms.Application]::DoEvents()
                    Start-Sleep -Milliseconds 500
                }
            }
            if (-not $runtimeVersion) {
                throw "لم يكتمل تثبيت WebView2 Runtime (رمز الخروج $($runtimeProcess.ExitCode)). تحقق من اتصال الإنترنت ثم أعد تشغيل Setup."
            }
        } else {
            $choice = [System.Windows.Forms.MessageBox]::Show(
                'WebView2 Runtime غير موجود، والواجهة لن تعمل بدونه. هل تريد المتابعة من دونه؟',
                'Royal dlp Setup', [System.Windows.Forms.MessageBoxButtons]::YesNo,
                [System.Windows.Forms.MessageBoxIcon]::Warning)
            if ($choice -ne [System.Windows.Forms.DialogResult]::Yes) { exit 0 }
        }
    }

    $progressLabel.Text = 'جارٍ نسخ ملفات Royal dlp وإنشاء الاختصارات...'
    $progressForm.Refresh()
    [System.Windows.Forms.Application]::DoEvents()
    $sourceDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    $webDir = Join-Path $installDir 'web'
    $binDir = Join-Path $installDir 'bin'
    $startMenuDir = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Royal dlp'
    New-Item -ItemType Directory -Force -Path $installDir, $webDir, $binDir, $startMenuDir | Out-Null

    Copy-Item -Force (Join-Path $sourceDir 'RoyalDlp.exe') (Join-Path $installDir 'royal-dlp.exe')
    Copy-Item -Force (Join-Path $sourceDir 'WebView2Loader.dll') (Join-Path $installDir 'WebView2Loader.dll')
    foreach ($asset in @('RoyalDlp-Update.ps1', 'version.txt')) {
        Copy-Item -Force (Join-Path $sourceDir $asset) (Join-Path $installDir $asset)
    }
    [IO.File]::WriteAllText((Join-Path $installDir 'royal-install.marker'), 'Royal dlp')
    foreach ($asset in @('index.html', 'styles.css', 'app.js', 'logo.png')) {
        Copy-Item -Force (Join-Path $sourceDir $asset) (Join-Path $webDir $asset)
    }
    foreach ($notice in @('WebView2-LICENSE.txt', 'THIRD-PARTY-NOTICES.txt', 'INSTALL-REQUIREMENTS.txt', 'uninstall.ps1')) {
        Copy-Item -Force (Join-Path $sourceDir $notice) (Join-Path $installDir $notice)
    }

    $appPath = Join-Path $installDir 'royal-dlp.exe'
    $shell = New-Object -ComObject WScript.Shell
    $shortcutPaths = @((Join-Path $startMenuDir 'Royal dlp.lnk'))
    if ($desktopCheck.Checked) { $shortcutPaths += Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'Royal dlp.lnk' }
    foreach ($shortcutPath in $shortcutPaths) {
        $shortcut = $shell.CreateShortcut($shortcutPath)
        $shortcut.TargetPath = $appPath
        $shortcut.WorkingDirectory = $installDir
        $shortcut.IconLocation = "$appPath,0"
        $shortcut.Description = 'Royal dlp media downloader'
        $shortcut.Save()
    }

    $uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\RoyalDlp'
    New-Item -Path $uninstallKey -Force | Out-Null
    $uninstallCommand = '"{0}" -NoProfile -ExecutionPolicy Bypass -File "{1}"' -f `
        (Join-Path $PSHOME 'powershell.exe'), (Join-Path $installDir 'uninstall.ps1')
    Set-ItemProperty -Path $uninstallKey -Name DisplayName -Value 'Royal dlp'
    Set-ItemProperty -Path $uninstallKey -Name DisplayVersion -Value '2.0.0'
    Set-ItemProperty -Path $uninstallKey -Name Publisher -Value 'Royal dlp'
    Set-ItemProperty -Path $uninstallKey -Name DisplayIcon -Value $appPath
    Set-ItemProperty -Path $uninstallKey -Name InstallLocation -Value $installDir
    Set-ItemProperty -Path $uninstallKey -Name UninstallString -Value $uninstallCommand
    New-ItemProperty -Path $uninstallKey -Name NoModify -PropertyType DWord -Value 1 -Force | Out-Null
    New-ItemProperty -Path $uninstallKey -Name NoRepair -PropertyType DWord -Value 1 -Force | Out-Null

    if ($runtimeVersion) {
        $message = "تم تثبيت Royal dlp بنجاح.`nWebView2 Runtime: $runtimeVersion`n`nضع yt-dlp.exe وffmpeg.exe داخل مجلد bin في مجلد التثبيت أو اخترهما من داخل الأداة."
    } else {
        $message = "تم تثبيت ملفات Royal dlp.`nيجب تثبيت WebView2 Runtime وyt-dlp.exe وffmpeg.exe قبل استخدام الأداة."
    }
    $progressForm.Close()
    Show-Message $message 'Information'
} catch {
    if ($progressForm) { $progressForm.Close() }
    Show-Message "فشل التثبيت:`n$($_.Exception.Message)" 'Error'
    exit 1
} finally {
    if ($progressForm) { $progressForm.Dispose() }
    $form.Dispose()
}
