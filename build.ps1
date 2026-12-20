$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $Root "build"
$ObjDir = Join-Path $BuildDir "obj"
$WebDist = Join-Path $BuildDir "web"

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null
New-Item -ItemType Directory -Force -Path $ObjDir | Out-Null
New-Item -ItemType Directory -Force -Path $WebDist | Out-Null

$CxxFlags = @(
    "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wno-unknown-pragmas",
    "-DUNICODE", "-D_UNICODE", "-D_WIN32_WINNT=0x0A00", "-DNTDDI_VERSION=0x0A000000",
    "-I$Root", "-I$Root\src"
)

Write-Host "[1/4] Compiling Windows resource & Royal logo icon..."
$ResFile = Join-Path $ObjDir "royal-dlp.res"
& windres (Join-Path $Root "assets\royal-dlp.rc") -O coff -o $ResFile
if ($LASTEXITCODE -ne 0) { throw "windres failed" }

$CppFiles = @(
    "src\main.cpp",
    "src\channel_organizer.cpp",
    "src\download_history.cpp",
    "src\media_library.cpp",
    "src\process_runner.cpp",
    "src\tool_manager.cpp",
    "src\webview_host.cpp"
)

$Headers = Get-ChildItem (Join-Path $Root "src\*.hpp")
$LatestHeaderTime = ($Headers | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime

$Objects = @()
Write-Host "[2/4] Compiling Royal dlp C++20 modules..."
foreach ($Rel in $CppFiles) {
    $Src = Join-Path $Root $Rel
    $Obj = Join-Path $ObjDir (([System.IO.Path]::GetFileNameWithoutExtension($Rel)) + ".o")
    $Objects += $Obj

    $NeedsRebuild = $true
    if (Test-Path $Obj) {
        $ObjTime = (Get-Item $Obj).LastWriteTime
        $SrcTime = (Get-Item $Src).LastWriteTime
        if ($Rel -eq 'src\main.cpp') {
            $ScriptTime = (Get-Item (Join-Path $Root 'src\managed_ytdlp_script.inc')).LastWriteTime
            if ($ScriptTime -gt $SrcTime) { $SrcTime = $ScriptTime }
        }
        if ($ObjTime -gt $SrcTime -and $ObjTime -gt $LatestHeaderTime) {
            $NeedsRebuild = $false
        }
    }

    if ($NeedsRebuild) {
        Write-Host "  CC $Rel"
        & g++ @CxxFlags -c $Src -o $Obj
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed for $Rel" }
    } else {
        Write-Host "  UP-TO-DATE $Rel"
    }
}

Write-Host "[3/4] Linking Royal dlp executable..."
$OutExe = Join-Path $BuildDir "royal-dlp.exe"
& g++ -mwindows -static @Objects $ResFile `
    -lole32 -loleaut32 -luuid -lcomdlg32 -lshell32 -ldwmapi -lshlwapi -lgdi32 -luser32 -lwinhttp -lgdiplus `
    -o $OutExe
if ($LASTEXITCODE -ne 0) { throw "Link failed" }

Write-Host "[4/4] Bundling WebView2Loader.dll & web assets..."
Copy-Item -Force (Join-Path $Root "third_party\webview2\WebView2Loader.dll") (Join-Path $BuildDir "WebView2Loader.dll")
Copy-Item -Force (Join-Path $Root "web\*") $WebDist
try {
    Copy-Item -Force $OutExe (Join-Path $Root "royal-dlp.exe")
    Write-Host "Convenience copy: $(Join-Path $Root 'royal-dlp.exe')"
} catch {
    $FallbackExe = Join-Path $Root "royal-dlp-updated.exe"
    Copy-Item -Force $OutExe $FallbackExe
    Write-Warning "royal-dlp.exe is in use; updated build copied to $FallbackExe"
}

Write-Host "Build complete: $OutExe"
