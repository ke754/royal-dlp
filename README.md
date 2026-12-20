# Royal dlp — Royal Edition (C++20 & WebView2)

## Managed yt-dlp and workspace panels

Royal dlp checks the official yt-dlp stable release in the background at startup and periodically. Successful checks are cached for 24 hours. It verifies the GitHub asset SHA-256 digest before installing a versioned copy under `%LOCALAPPDATA%\RoyalDlp\tools\yt-dlp`. Existing external executables are left untouched and remain available as a fallback until the managed copy is ready. Network failures leave the current version in place. The yt-dlp status button can request a check manually.

Folder library and Download history open in side panels from the workspace navigation. Their scans run on demand. Command preview and console output are available in collapsible sections. Failed downloads show a diagnostic summary with a copy button. Access restrictions and unavailable formats can still prevent downloads.

## TikTok and YouTube

Select a platform above the link field, or leave detection on automatic. TikTok uses a purple, black and red theme. TikTok downloads prefer a combined audio/video format and can merge separate streams when FFmpeg is available. Without FFmpeg, video downloads require a combined format. MP3 conversion requires FFmpeg.

Royal dlp checks whether the selected yt-dlp supports Chrome impersonation and uses it for TikTok when available. The TikTok panel provides a button to run the selected executable's built-in updater. Standalone yt-dlp supports this command, while package-manager installations may need to be updated through their package manager. TikTok may still restrict access or change its extractor requirements. The console and localized hints help identify 403 and extraction errors.

## Updates and download history

The installed app checks the latest GitHub release on startup and every six hours when automatic updates are enabled. It verifies the update package against the SHA-256 digest published by GitHub and the files against the package manifest. When idle, the app offers a short countdown before restarting to apply the update. The countdown can be postponed. Use Settings to check manually or disable automatic updates. Updates back up managed files and attempt rollback if installation fails. The first upgrade from versions without the updater requires the new setup installer.

Completed downloads are recorded in `%LOCALAPPDATA%\RoyalDlp\download-history.jsonl`, including the video, source channel and saved path when available. The history shows unique downloaded videos per channel and can retrieve public video and Shorts counts from YouTube. Counts are cached for 24 hours and may be unavailable if a channel is private or a request fails. Old entries can be recovered from the existing download archive when metadata is accessible. Downloads absent from that archive cannot be reconstructed automatically.

Release builds include `RoyalDlp-Update.zip` alongside the installer. The release workflow creates the package with `updater/Build-UpdatePackage.py`. When adding application files, update the package builder and the updater's managed-file list together. Run `tests/Test-Update.ps1` and `installer/Verify-Setup.ps1` to check the update and installer payloads.

## YouTube channel folders

Enable **Organize YouTube channels** to download channel links as video. The selected destination receives a folder named after the channel, with separate folders for long videos, Shorts, and playlists. Each playlist is organized within the playlists folder. The channel avatar is converted to a Windows folder icon when available.

Live, upcoming, and archived livestreams are skipped. Turn off channel organization to use the normal download settings for channel links. Individual video and playlist links retain their existing behavior.

Native Windows desktop wrapper for `yt-dlp` and `FFmpeg`, combining a fast C++20 Win32 backend with a Royal Obsidian HTML5/CSS3/JS WebView2 interface.

## Download lists

Choose **Download list** in the download source selector and enter one HTTP or HTTPS link per line. Royal dlp processes the links in order and creates a separate folder for each link under the selected destination. Folder names use the host and a stable identifier derived from the link. YouTube playlist pages also create a folder for each playlist.

The list is saved with the application settings. If interrupted, run the list again to reuse existing files and resumable partial downloads. A failed link is counted and the next link is attempted. Stop ends the current download and the remaining list.

## Architecture

- **Backend (`src/`)**:
  - `main.cpp` — Frameless Windows 11 DWM custom-chrome window, native file/folder/clipboard dialogs, and bidirectional WebView2 JSON bridge.
  - `webview_host.cpp` — Direct COM host for Microsoft Edge WebView2 (`WebView2Loader.dll`) serving `web/` over virtual host `https://royaldlp.local/`.
  - `process_runner.cpp` — Asynchronous Win32 `CreateProcessW` + pipe streaming with UTF-8 child environment (`PYTHONIOENCODING=utf-8`), `\r`-aware progress parsing, and Win32 Job Object tree termination (`TerminateJobObject`) on Stop/Abort.
  - `tool_manager.cpp` — Auto-discovery & version probing for `yt-dlp.exe` and `ffmpeg.exe`, Netscape `cookies.txt` validation, real-time CLI argument builder, and persistent config (`%LOCALAPPDATA%\RoyalDlp\config.json`).
  - Downloads resume from partial `.part` / fragment state, while `%LOCALAPPDATA%\RoyalDlp\download-archive.txt` tracks completed video IDs to skip duplicate downloads. Thumbnails are embedded in media by default; saving an extra image file is optional.
- **Frontend (`web/`)**:
  - `index.html`, `styles.css`, `app.js`, `logo.png` — Royal Obsidian dark theme, Google jewel-toned mode cards, bilingual Arabic/English toggle (`AR / EN`), live command preview, SVG radial + linear progress telemetry, and integrated color-coded console log.
- **Assets (`assets/`)**:
  - `royal-dlp.ico`, `royal-dlp.rc`, `royal-dlp.manifest` — Multi-resolution application icon and Per-Monitor V2 DPI awareness manifest.

## Build

```powershell
powershell -ExecutionPolicy Bypass -File royal-dlp\build.ps1
```

Outputs `royal-dlp\build\royal-dlp.exe` with `WebView2Loader.dll` and `web\`, and copies `royal-dlp.exe` beside this README for easy access. The root copy uses the `web\` assets in this directory and the loader under `third_party\webview2\`.

## Windows setup installer

```powershell
powershell -ExecutionPolicy Bypass -File royal-dlp\make-installer.ps1
```

Creates `royal-dlp\RoyalDlp-Setup.exe`. The setup offers an installation-folder picker, checks for WebView2 Runtime, and can install it per user when missing. It creates Start menu and optional desktop shortcuts and registers an uninstaller. Internet access is needed if the Runtime must be downloaded. `yt-dlp.exe` and `ffmpeg.exe` remain separate requirements; see `installer\INSTALL-REQUIREMENTS.txt`.
