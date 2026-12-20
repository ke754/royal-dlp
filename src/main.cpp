#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x0A000000
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <knownfolders.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <atomic>
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "process_runner.hpp"
#include "channel_organizer.hpp"
#include "download_history.hpp"
#include "media_library.hpp"
#include "third_party/json.hpp"
#include "tool_manager.hpp"
#include "utf8_win.hpp"
#include "webview_host.hpp"

namespace {

using json = nlohmann::json;
namespace fs = std::filesystem;

constexpr UINT WM_APP_POST_WEB = WM_APP + 101;
constexpr int IDI_ROYAL_ICON = 101;
constexpr int kResizeBorder = 5;

struct AppState {
    HWND hwnd = nullptr;
    rdlp::WebViewHost webview;
    rdlp::ProcessRunner runner;
    std::unique_ptr<rdlp::MediaLibrary> library;
    std::thread channelWorker;
    std::atomic<bool> channelPreparing{false};
    std::atomic<bool> channelCancel{false};
    std::thread historyWorker, updateWorker;
    std::thread toolUpdateWorker;
    std::atomic<bool> toolUpdating{false}, toolUpdateCancel{false};
    std::atomic<bool> historyBusy{false}, historyCancel{false};
    std::atomic<bool> updateBusy{false}, updateCancel{false};
    std::string updatePackage, updateHash, updateVersion;

    std::mutex mu;
    rdlp::AppConfig config;
    rdlp::ToolStatus tools;
    rdlp::CookieStatus cookies;
    std::string lastRawUrl;
    std::atomic<bool> shuttingDown{false};
};

AppState* g_app = nullptr;

bool SafeQueueFolder(const std::string& value) {
    return !value.empty() && value.size() <= 100 &&
        std::all_of(value.begin(), value.end(), [](unsigned char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_';
        });
}

void PostToWebUi(const json& payload) {
    if (!g_app || !g_app->hwnd || g_app->shuttingDown.load()) return;
    try {
        std::string* msg = new std::string(payload.dump());
        if (!PostMessageW(g_app->hwnd, WM_APP_POST_WEB, 0, reinterpret_cast<LPARAM>(msg))) {
            delete msg;
        }
    } catch (...) {}
}

void StartHistoryRefresh() {
    if (!g_app || g_app->shuttingDown.load() || g_app->runner.IsRunning() ||
        g_app->channelPreparing.load() || g_app->historyBusy.exchange(true)) return;
    if (g_app->historyWorker.joinable()) g_app->historyWorker.join();
    std::string exe;
    { std::lock_guard<std::mutex> lock(g_app->mu); exe = g_app->tools.ytdlpPath; }
    g_app->historyCancel.store(false);
    g_app->historyWorker = std::thread([exe]() {
        try {
            rdlp::RefreshChannelCounts(rdlp::Utf8ToWide(exe), g_app->historyCancel, [] {
                PostToWebUi(json{{"type", "history_data"}, {"data", rdlp::ReadDownloadHistory()}});
            });
        } catch (...) {}
        g_app->historyBusy.store(false);
    });
}

std::wstring PowerShellPath() {
    wchar_t windows[MAX_PATH + 1]{};
    if (!GetWindowsDirectoryW(windows, MAX_PATH)) return {};
    return std::wstring(windows) + L"\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
}

void ProbeToolsAsync();

void StartManagedYtdlpUpdate(bool manual = false, bool force = false) {
    if (!g_app || g_app->shuttingDown.load()) return;
    if (g_app->toolUpdating.exchange(true)) {
        if (manual) PostToWebUi(json{{"type", "ytdlp_update_done"}, {"ok", true}, {"output", "busy"}});
        return;
    }
    if (g_app->toolUpdateWorker.joinable()) g_app->toolUpdateWorker.join();
    g_app->toolUpdateCancel.store(false);
    g_app->toolUpdateWorker = std::thread([manual, force]() {
        std::string status = "error", detail;
        fs::path script;
        try {
            wchar_t local[32768]{};
            auto n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, 32768);
            if (!n || n >= 32768) throw std::runtime_error("Local application data unavailable");
            auto dir = fs::path(local) / L"RoyalDlp" / L"tools" / L"yt-dlp";
            fs::create_directories(dir);
            script = dir / (L"update-" + std::to_wstring(GetCurrentProcessId()) + L".ps1");
            const wchar_t* source =
#include "managed_ytdlp_script.inc"
            ;
            {
                std::ofstream out(script, std::ios::binary | std::ios::trunc);
                auto bytes = rdlp::WideToUtf8(source);
                out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
                if (!out) throw std::runtime_error("Cannot write updater");
            }
            std::vector<std::wstring> args = {L"-NoLogo", L"-NoProfile", L"-NonInteractive",
                L"-ExecutionPolicy", L"Bypass", L"-File", script.wstring()};
            if (manual || force) args.push_back(L"-Force");
            std::string output;
            if (rdlp::ProcessRunner::RunQuickCapture(PowerShellPath(), args, output, 300000, &g_app->toolUpdateCancel)) {
                auto result = json::parse(output);
                status = result.value("status", std::string("error"));
                detail = result.value("message", std::string{});
            }
        } catch (const std::exception& e) { detail = e.what(); } catch (...) {}
        std::error_code ec;
        if (!script.empty()) fs::remove(script, ec);
        g_app->toolUpdating.store(false);
        if (g_app->shuttingDown.load()) return;
        if (status == "updated") ProbeToolsAsync();
        if (manual) PostToWebUi(json{{"type", "ytdlp_update_done"}, {"ok", status != "error"},
            {"output", detail.empty() ? status : detail}});
    });
}

void StartUpdateCheck(bool manual) {
    if (!g_app || g_app->shuttingDown.load() || g_app->updateBusy.exchange(true)) return;
    auto dir = fs::path(rdlp::GetExeDirW());
    if (!rdlp::FileExistsW((dir / L"royal-install.marker").wstring()) ||
        !rdlp::FileExistsW((dir / L"RoyalDlp-Update.ps1").wstring())) {
        g_app->updateBusy.store(false);
        if (manual) PostToWebUi(json{{"type", "update_status"}, {"status", "unavailable"}});
        return;
    }
    if (g_app->updateWorker.joinable()) g_app->updateWorker.join();
    g_app->updateCancel.store(false);
    g_app->updateWorker = std::thread([dir, manual]() {
        try {
            std::string output;
            std::vector<std::wstring> args = {
                L"-NoLogo", L"-NoProfile", L"-NonInteractive", L"-ExecutionPolicy", L"Bypass",
                L"-File", (dir / L"RoyalDlp-Update.ps1").wstring(), L"-Check"
            };
            if (manual) args.push_back(L"-Retry");
            if (rdlp::ProcessRunner::RunQuickCapture(PowerShellPath(), args, output, 240000, &g_app->updateCancel)) {
                auto result = json::parse(output);
                auto status = result.value("status", std::string{});
                if (status == "ready") {
                    std::lock_guard<std::mutex> lock(g_app->mu);
                    g_app->updatePackage = result.value("package", std::string{});
                    g_app->updateHash = result.value("hash", std::string{});
                    g_app->updateVersion = result.value("version", std::string{});
                    PostToWebUi(json{{"type", "update_ready"}, {"version", g_app->updateVersion}});
                } else if (manual) PostToWebUi(json{{"type", "update_status"}, {"status", status}});
            } else if (manual && !g_app->updateCancel.load()) {
                PostToWebUi(json{{"type", "update_status"}, {"status", "error"}});
            }
        } catch (...) { if (manual) PostToWebUi(json{{"type", "update_status"}, {"status", "error"}}); }
        g_app->updateBusy.store(false);
    });
}

void ApplyReadyUpdate() {
    if (g_app->runner.IsRunning() || g_app->channelPreparing.load()) return;
    std::string package, hash;
    { std::lock_guard<std::mutex> lock(g_app->mu); package = g_app->updatePackage; hash = g_app->updateHash; }
    if (package.empty() || hash.size() != 64) return;
    auto dir = fs::path(rdlp::GetExeDirW());
    auto exe = PowerShellPath();
    auto cmd = rdlp::BuildCommandLineW(exe, {L"-NoLogo", L"-NoProfile", L"-NonInteractive",
        L"-ExecutionPolicy", L"Bypass", L"-File", (dir / L"RoyalDlp-Update.ps1").wstring(),
        L"-Apply", L"-Package", rdlp::Utf8ToWide(package), L"-ExpectedHash", rdlp::Utf8ToWide(hash),
        L"-InstallDir", dir.wstring(), L"-WaitPid", std::to_wstring(GetCurrentProcessId()), L"-Restart"});
    STARTUPINFOW si{}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                       dir.c_str(), &si, &pi)) {
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        PostMessageW(g_app->hwnd, WM_CLOSE, 0, 0);
    } else PostToWebUi(json{{"type", "update_status"}, {"status", "error"}});
}

void RequestLibraryScan() {
    if (!g_app || !g_app->library || g_app->shuttingDown.load()) return;
    std::string folder, ffmpeg;
    {
        std::lock_guard<std::mutex> lock(g_app->mu);
        folder = g_app->config.outputDir;
        ffmpeg = g_app->tools.ffmpegPath;
    }
    std::wstring probe;
    if (!ffmpeg.empty()) {
        auto sibling = fs::path(rdlp::Utf8ToWide(ffmpeg)).parent_path() / L"ffprobe.exe";
        if (rdlp::FileExistsW(sibling.wstring())) probe = sibling.wstring();
    }
    if (probe.empty()) probe = rdlp::ToolManager::FindBinary("", {L"ffprobe.exe"});
    g_app->library->Scan(folder, rdlp::WideToUtf8(probe));
}

std::string ClassifyConsoleLine(const std::string& line) {
    if (line.rfind("ERROR:", 0) == 0 || line.find("ERROR:") != std::string::npos) return "error";
    if (line.rfind("WARNING:", 0) == 0) return "warn";
    if (line.find("[ffmpeg]") != std::string::npos || line.find("[ExtractAudio]") != std::string::npos ||
        line.find("[Merger]") != std::string::npos || line.find("[EmbedThumbnail]") != std::string::npos ||
        line.find("[Metadata]") != std::string::npos) {
        return "ffmpeg";
    }
    if (line.find("[download]") != std::string::npos) return "download";
    if (line.find("[royal]") != std::string::npos) return "royal";
    return "info";
}

std::vector<std::string> ParseUrls(const std::string& raw) {
    std::vector<std::string> urls;
    std::istringstream iss(raw);
    std::string line;
    while (std::getline(iss, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        size_t s = 0;
        while (s < line.size() && (line[s] == ' ' || line[s] == '\t')) ++s;
        if (s < line.size()) urls.push_back(line.substr(s));
    }
    return urls;
}

std::string ReadClipboardUtf8(HWND hwnd) {
    if (!OpenClipboard(hwnd)) return "";
    std::string result;
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        const wchar_t* wstr = static_cast<const wchar_t*>(GlobalLock(hData));
        if (wstr) {
            result = rdlp::WideToUtf8(wstr);
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();
    return result;
}

bool WriteClipboardUtf8(HWND hwnd, const std::string& text) {
    std::wstring w = rdlp::Utf8ToWide(text);
    if (!OpenClipboard(hwnd)) return false;
    EmptyClipboard();
    size_t bytes = (w.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        CloseClipboard();
        return false;
    }
    void* dst = GlobalLock(hMem);
    if (dst) {
        memcpy(dst, w.c_str(), bytes);
        GlobalUnlock(hMem);
    }
    SetClipboardData(CF_UNICODETEXT, hMem);
    CloseClipboard();
    return true;
}

std::string PickFolderDialog(HWND owner, const std::string& initialUtf8) {
    std::string chosen;
    IFileOpenDialog* pfd = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd))) && pfd) {
        DWORD opts = 0;
        pfd->GetOptions(&opts);
        pfd->SetOptions(opts | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST | FOS_FORCEFILESYSTEM);
        pfd->SetTitle(L"Select Download Destination Folder");

        std::wstring initW = rdlp::Utf8ToWide(initialUtf8);
        if (!initW.empty() && rdlp::DirExistsW(initW)) {
            IShellItem* psi = nullptr;
            if (SUCCEEDED(SHCreateItemFromParsingName(initW.c_str(), nullptr, IID_PPV_ARGS(&psi))) && psi) {
                pfd->SetFolder(psi);
                psi->Release();
            }
        }

        if (SUCCEEDED(pfd->Show(owner))) {
            IShellItem* psiRes = nullptr;
            if (SUCCEEDED(pfd->GetResult(&psiRes)) && psiRes) {
                PWSTR pathW = nullptr;
                if (SUCCEEDED(psiRes->GetDisplayName(SIGDN_FILESYSPATH, &pathW)) && pathW) {
                    chosen = rdlp::WideToUtf8(pathW);
                    CoTaskMemFree(pathW);
                }
                psiRes->Release();
            }
        }
        pfd->Release();
    }
    return chosen;
}

std::string PickFileDialog(HWND owner, const wchar_t* title, const wchar_t* filter, const std::string& initialUtf8) {
    wchar_t fileBuf[MAX_PATH * 2]{};
    std::wstring initW = rdlp::Utf8ToWide(initialUtf8);
    if (!initW.empty()) {
        wcsncpy(fileBuf, initW.c_str(), _countof(fileBuf) - 1);
    }

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = _countof(fileBuf);
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn)) {
        return rdlp::WideToUtf8(fileBuf);
    }
    return "";
}

json ToolsToJson(const rdlp::ToolStatus& t) {
    return json{
        {"ytdlpFound", t.ytdlpFound},
        {"ytdlpPath", t.ytdlpPath},
        {"ytdlpVersion", t.ytdlpVersion},
        {"chromeImpersonation", t.chromeImpersonation},
        {"ffmpegFound", t.ffmpegFound},
        {"ffmpegPath", t.ffmpegPath},
        {"ffmpegVersion", t.ffmpegVersion}
    };
}

json CookiesToJson(const rdlp::CookieStatus& c) {
    return json{
        {"exists", c.exists},
        {"valid", c.valid},
        {"path", c.path},
        {"sizeBytes", c.sizeBytes},
        {"cookieCount", c.cookieCount},
        {"domainCount", c.domainCount}
    };
}

void ProbeToolsAsync() {
    std::thread([]() {
        rdlp::AppConfig cfgCopy;
        std::string urlCopy;
        {
            if (!g_app) return;
            std::lock_guard<std::mutex> lk(g_app->mu);
            cfgCopy = g_app->config;
            urlCopy = g_app->lastRawUrl;
        }
        rdlp::ToolStatus probed = rdlp::ToolManager::DetectTools(cfgCopy, true);
        rdlp::CookieStatus cs = rdlp::ToolManager::InspectCookiesFile(cfgCopy.cookiesFile);
        std::string preview;
        {
            if (!g_app || g_app->shuttingDown.load()) return;
            std::lock_guard<std::mutex> lk(g_app->mu);
            g_app->tools = probed;
            g_app->cookies = cs;
            preview = rdlp::ToolManager::BuildPreviewCommand(g_app->config, g_app->lastRawUrl, g_app->tools);
        }
        PostToWebUi(json{
            {"type", "tools_status"},
            {"tools", ToolsToJson(probed)},
            {"cookies", CookiesToJson(cs)},
            {"preview", preview}
        });
    }).detach();
}

void HandleWebMessage(const std::string& rawJson) {
    if (!g_app) return;
    json msg;
    try {
        msg = json::parse(rawJson);
    } catch (...) {
        return;
    }
    if (!msg.is_object() || !msg.contains("type") || !msg["type"].is_string()) return;
    std::string type = msg["type"].get<std::string>();

    if (type == "ui_ready") {
        json initPayload;
        {
            std::lock_guard<std::mutex> lk(g_app->mu);
            g_app->tools = rdlp::ToolManager::DetectTools(g_app->config, false);
            g_app->cookies = rdlp::ToolManager::InspectCookiesFile(g_app->config.cookiesFile);
            std::string preview = rdlp::ToolManager::BuildPreviewCommand(g_app->config, g_app->lastRawUrl, g_app->tools);
            initPayload = json{
                {"type", "init"},
                {"config", g_app->config.ToJson()},
                {"tools", ToolsToJson(g_app->tools)},
                {"cookies", CookiesToJson(g_app->cookies)},
                {"preview", preview},
                {"maximized", IsZoomed(g_app->hwnd) != FALSE},
                {"running", g_app->runner.IsRunning()}
            };
        }
        PostToWebUi(initPayload);
        ProbeToolsAsync();
        StartManagedYtdlpUpdate();
        if (g_app->config.autoUpdate) StartUpdateCheck(false);
    } else if (type == "load_history") {
        PostToWebUi(json{{"type", "history_data"}, {"data", rdlp::ReadDownloadHistory()}});
        StartHistoryRefresh();
    } else if (type == "check_updates") {
        StartUpdateCheck(true);
    } else if (type == "apply_update") {
        ApplyReadyUpdate();
    } else if (type == "open_history_url") {
        auto url = msg.value("url", std::string{});
        if (url.size() < 4096 && (url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0))
            ShellExecuteW(g_app->hwnd, L"open", rdlp::Utf8ToWide(url).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    } else if (type == "update_config") {
        json reply;
        {
            std::lock_guard<std::mutex> lk(g_app->mu);
            if (msg.contains("config") && msg["config"].is_object()) {
                g_app->config = rdlp::AppConfig::FromJson(msg["config"]);
                rdlp::ToolManager::SaveConfig(g_app->config);
                g_app->cookies = rdlp::ToolManager::InspectCookiesFile(g_app->config.cookiesFile);
            }
            if (msg.contains("url") && msg["url"].is_string()) {
                g_app->lastRawUrl = msg["url"].get<std::string>();
            }
            std::string preview = rdlp::ToolManager::BuildPreviewCommand(g_app->config, g_app->lastRawUrl, g_app->tools);
            reply = json{
                {"type", "preview"},
                {"command", preview},
                {"cookies", CookiesToJson(g_app->cookies)}
            };
        }
        PostToWebUi(reply);
    } else if (type == "scan_library") {
        RequestLibraryScan();
    } else if (type == "prepare_channel") {
        if (g_app->runner.IsRunning() || g_app->channelPreparing.load()) return;
        g_app->historyCancel.store(true);
        if (g_app->channelWorker.joinable()) g_app->channelWorker.join();
        auto cfg = rdlp::AppConfig::FromJson(msg.value("config", json::object()));
        auto url = msg.value("url", std::string{});
        auto queueFolder = msg.value("queueFolder", std::string{});
        std::string ytdlp;
        {
            std::lock_guard<std::mutex> lock(g_app->mu);
            ytdlp = g_app->tools.ytdlpPath;
        }
        if (!queueFolder.empty()) {
            if (!SafeQueueFolder(queueFolder)) {
                PostToWebUi(json{{"type", "channel_failed"}, {"aborted", false}});
                return;
            }
            cfg.outputDir = rdlp::WideToUtf8((fs::path(rdlp::Utf8ToWide(cfg.outputDir)) /
                rdlp::Utf8ToWide(queueFolder)).wstring());
        }
        g_app->channelCancel.store(false);
        g_app->channelPreparing.store(true);
        g_app->channelWorker = std::thread([cfg, url, ytdlp]() {
            try {
                auto result = rdlp::PrepareChannel(url, cfg.outputDir, cfg, ytdlp, g_app->channelCancel);
                result["type"] = "channel_ready";
                g_app->channelPreparing.store(false);
                PostToWebUi(result);
            } catch (const std::exception& e) {
                g_app->channelPreparing.store(false);
                PostToWebUi(json{{"type", "channel_failed"}, {"aborted", g_app->channelCancel.load()}, {"detail", e.what()}});
            } catch (...) {
                g_app->channelPreparing.store(false);
                PostToWebUi(json{{"type", "channel_failed"}, {"aborted", g_app->channelCancel.load()}});
            }
        });
    } else if (type == "update_ytdlp") {
        StartManagedYtdlpUpdate(true);
    } else if (type == "recover_ytdlp") {
        static bool checkedAfterFailure = false;
        if (!checkedAfterFailure) {
            checkedAfterFailure = true;
            StartManagedYtdlpUpdate(false, true);
        }
    } else if (type == "start_download") {
        g_app->historyCancel.store(true);
        if (g_app->runner.IsRunning()) {
            PostToWebUi(json{{"type", "toast"}, {"level", "warn"}, {"key", "already_running"}});
            return;
        }

        rdlp::AppConfig cfgCopy;
        rdlp::ToolStatus toolsCopy;
        std::string rawUrl;
        {
            std::lock_guard<std::mutex> lk(g_app->mu);
            if (msg.contains("config") && msg["config"].is_object()) {
                g_app->config = rdlp::AppConfig::FromJson(msg["config"]);
                rdlp::ToolManager::SaveConfig(g_app->config);
            }
            if (msg.contains("url") && msg["url"].is_string()) {
                rawUrl = msg["url"].get<std::string>();
                g_app->lastRawUrl = rawUrl;
            }
            if (!g_app->tools.ytdlpFound) {
                g_app->tools = rdlp::ToolManager::DetectTools(g_app->config, false);
            }
            cfgCopy = g_app->config;
            toolsCopy = g_app->tools;
        }

        std::vector<std::string> urls = ParseUrls(rawUrl);
        const std::string queueFolder = msg.value("queueFolder", "");
        auto queueFailure = [&] {
            if (!queueFolder.empty() || msg.contains("channelSection")) {
                PostToWebUi(json{{"type", "finished"}, {"exitCode", 1}, {"aborted", false}, {"phase", "error"}});
            }
        };
        if (urls.empty()) {
            PostToWebUi(json{{"type", "toast"}, {"level", "error"}, {"key", "missing_url"}});
            queueFailure();
            return;
        }
        if (!toolsCopy.ytdlpFound) {
            PostToWebUi(json{{"type", "toast"}, {"level", "error"}, {"key", "missing_ytdlp"}});
            queueFailure();
            return;
        }
        if (cfgCopy.mode == "audio_mp3" && !toolsCopy.ffmpegFound) {
            PostToWebUi(json{{"type", "toast"}, {"level", "warn"}, {"key", "missing_ffmpeg"}});
            queueFailure();
            return;
        }
        if (!queueFolder.empty()) {
            const bool safe = SafeQueueFolder(queueFolder);
            if (!safe || cfgCopy.outputDir.empty()) {
                queueFailure();
                return;
            }
            cfgCopy.outputDir = rdlp::WideToUtf8((fs::path(rdlp::Utf8ToWide(cfgCopy.outputDir)) /
                rdlp::Utf8ToWide(queueFolder)).wstring());
        }

        const auto section = msg.value("channelSection", std::string{});
        if (!section.empty()) {
            auto sectionName = rdlp::ChannelSectionFolder(section);
            auto name = rdlp::Utf8ToWide(msg.value("channelFolder", std::string{}));
            fs::path component(name);
            if (sectionName.empty() || name.empty() || component != component.filename() ||
                name == L"." || name == L".." || cfgCopy.outputDir.empty()) {
                PostToWebUi(json{{"type", "finished"}, {"exitCode", 1}, {"aborted", false}, {"phase", "error"}});
                return;
            }
            cfgCopy.outputDir = rdlp::WideToUtf8((fs::path(rdlp::Utf8ToWide(cfgCopy.outputDir)) /
                component / sectionName).wstring());
            cfgCopy.noPlaylist = false;
            cfgCopy.mode = "video_hd";
        }

        if (!cfgCopy.outputDir.empty()) {
            std::error_code ec;
            fs::create_directories(fs::path(rdlp::Utf8ToWide(cfgCopy.outputDir)), ec);
        }

        auto args = rdlp::ToolManager::BuildYtDlpArgs(cfgCopy, urls, toolsCopy.ffmpegPath, true, !queueFolder.empty() || !section.empty(), toolsCopy.chromeImpersonation);
        if (!section.empty()) {
            auto at = args.end() - static_cast<std::ptrdiff_t>(urls.size());
            args.insert(at, {L"--yes-playlist", L"--match-filter",
                L"!is_live & !was_live & live_status !=? 'is_upcoming' & live_status !=? 'post_live'"});
        }
        std::wstring ytdlpW = rdlp::Utf8ToWide(toolsCopy.ytdlpPath);
        std::wstring workDirW = rdlp::Utf8ToWide(cfgCopy.outputDir);
        std::string cmdPreview = rdlp::ToolManager::BuildPreviewCommand(cfgCopy, rawUrl, toolsCopy);
        auto session = std::make_shared<json>(json{
            {"url", rawUrl}, {"config", cfgCopy.ToJson()}, {"status", "running"},
            {"percent", 0}, {"phase", "initializing"}, {"destination", ""},
            {"updated", static_cast<long long>(std::time(nullptr))}
        });
        auto lastSaved = std::make_shared<ULONGLONG>(GetTickCount64());
        const std::string sessionFolder = cfgCopy.outputDir;
        rdlp::SaveDownloadSession(sessionFolder, *session);

        PostToWebUi(json{
            {"type", "started"},
            {"command", cmdPreview}
        });
        PostToWebUi(json{
            {"type", "console"},
            {"line", "[royal] Executing: " + cmdPreview},
            {"replace", false},
            {"level", "royal"}
        });

        rdlp::ProcessCallbacks cb;
        cb.onOutput = [](const std::string& line, bool isProgressUpdate) {
            PostToWebUi(json{
                {"type", "console"},
                {"line", line},
                {"replace", isProgressUpdate},
                {"level", ClassifyConsoleLine(line)}
            });
        };
        cb.onProgress = [session, lastSaved, sessionFolder](const rdlp::DownloadProgress& p) {
            (*session)["percent"] = p.percent < 0 ? 0 : p.percent;
            (*session)["phase"] = p.phase;
            if (!p.destination.empty()) (*session)["destination"] = p.destination;
            (*session)["updated"] = static_cast<long long>(std::time(nullptr));
            auto now = GetTickCount64();
            if (now - *lastSaved >= 2000) {
                rdlp::SaveDownloadSession(sessionFolder, *session);
                *lastSaved = now;
            }
            PostToWebUi(json{
                {"type", "progress"},
                {"percent", p.percent},
                {"size", p.sizeStr},
                {"speed", p.speedStr},
                {"eta", p.etaStr},
                {"phase", p.phase},
                {"destination", p.destination},
                {"itemIndex", p.itemIndex},
                {"itemTotal", p.itemTotal}
            });
        };
        cb.onFinished = [session, sessionFolder](DWORD exitCode, bool aborted, const std::string& finalPhase) {
            (*session)["status"] = (!aborted && exitCode == 0) ? "completed" : "interrupted";
            (*session)["phase"] = finalPhase;
            (*session)["updated"] = static_cast<long long>(std::time(nullptr));
            rdlp::SaveDownloadSession(sessionFolder, *session);
            PostToWebUi(json{
                {"type", "finished"},
                {"exitCode", static_cast<unsigned long>(exitCode)},
                {"aborted", aborted},
                {"phase", finalPhase}
            });
        };

        if (!g_app->runner.Start(ytdlpW, args, workDirW, std::move(cb))) {
            (*session)["status"] = "interrupted";
            rdlp::SaveDownloadSession(sessionFolder, *session);
            PostToWebUi(json{
                {"type", "finished"},
                {"exitCode", 1},
                {"aborted", false},
                {"phase", "error"}
            });
        }
    } else if (type == "abort_download") {
        if (g_app->channelPreparing.load()) g_app->channelCancel.store(true);
        if (g_app->runner.IsRunning()) {
            PostToWebUi(json{
                {"type", "console"},
                {"line", "[royal] Abort requested — terminating yt-dlp and child processes..."},
                {"replace", false},
                {"level", "warn"}
            });
            g_app->runner.Abort();
        }
    } else if (type == "paste_clipboard") {
        std::string txt = ReadClipboardUtf8(g_app->hwnd);
        PostToWebUi(json{{"type", "clipboard_text"}, {"text", txt}});
    } else if (type == "copy_text") {
        std::string txt = msg.value("text", "");
        WriteClipboardUtf8(g_app->hwnd, txt);
        PostToWebUi(json{{"type", "toast"}, {"level", "success"}, {"key", "copied"}});
    } else if (type == "browse_folder") {
        std::string init = msg.value("initial", "");
        std::string chosen = PickFolderDialog(g_app->hwnd, init);
        if (!chosen.empty()) {
            std::string preview;
            {
                std::lock_guard<std::mutex> lk(g_app->mu);
                g_app->config.outputDir = chosen;
                rdlp::ToolManager::SaveConfig(g_app->config);
                preview = rdlp::ToolManager::BuildPreviewCommand(g_app->config, g_app->lastRawUrl, g_app->tools);
            }
            PostToWebUi(json{
                {"type", "picked_folder"},
                {"path", chosen},
                {"preview", preview}
            });
            RequestLibraryScan();
        }
    } else if (type == "browse_cookies") {
        std::string init;
        {
            std::lock_guard<std::mutex> lk(g_app->mu);
            init = g_app->config.cookiesFile;
        }
        std::string chosen = PickFileDialog(
            g_app->hwnd,
            L"Select Netscape cookies.txt File",
            L"Cookie Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0",
            init
        );
        if (!chosen.empty()) {
            rdlp::CookieStatus cs = rdlp::ToolManager::InspectCookiesFile(chosen);
            std::string preview;
            {
                std::lock_guard<std::mutex> lk(g_app->mu);
                g_app->config.cookiesFile = chosen;
                g_app->config.cookieSource = "file";
                g_app->cookies = cs;
                rdlp::ToolManager::SaveConfig(g_app->config);
                preview = rdlp::ToolManager::BuildPreviewCommand(g_app->config, g_app->lastRawUrl, g_app->tools);
            }
            PostToWebUi(json{
                {"type", "picked_cookies"},
                {"path", chosen},
                {"cookies", CookiesToJson(cs)},
                {"preview", preview}
            });
        }
    } else if (type == "browse_tool") {
        std::string which = msg.value("tool", "");
        if (which == "ytdlp" || which == "ffmpeg") {
            std::string chosen = PickFileDialog(
                g_app->hwnd,
                which == "ytdlp" ? L"Locate yt-dlp.exe" : L"Locate ffmpeg.exe",
                L"Executable (*.exe)\0*.exe\0All Files (*.*)\0*.*\0",
                ""
            );
            if (!chosen.empty()) {
                {
                    std::lock_guard<std::mutex> lk(g_app->mu);
                    if (which == "ytdlp") g_app->config.ytdlpPath = chosen;
                    else g_app->config.ffmpegPath = chosen;
                    rdlp::ToolManager::SaveConfig(g_app->config);
                }
                ProbeToolsAsync();
            }
        }
    } else if (type == "open_folder") {
        std::string path = msg.value("path", "");
        if (!path.empty()) {
            std::wstring w = rdlp::Utf8ToWide(path);
            if (rdlp::DirExistsW(w)) {
                ShellExecuteW(g_app->hwnd, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
        }
    } else if (type == "refresh_tools") {
        ProbeToolsAsync();
    } else if (type == "window_action") {
        std::string act = msg.value("action", "");
        if (act == "minimize") {
            ShowWindow(g_app->hwnd, SW_MINIMIZE);
        } else if (act == "maximize") {
            ShowWindow(g_app->hwnd, IsZoomed(g_app->hwnd) ? SW_RESTORE : SW_MAXIMIZE);
        } else if (act == "close") {
            PostMessageW(g_app->hwnd, WM_CLOSE, 0, 0);
        } else if (act == "drag") {
            ReleaseCapture();
            SendMessageW(g_app->hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        }
    }
}

void UpdateWebViewBounds(HWND hwnd) {
    if (!g_app) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    if (!IsZoomed(hwnd)) {
        rc.left += kResizeBorder;
        rc.right -= kResizeBorder;
        rc.top += 2;
        rc.bottom -= kResizeBorder;
        if (rc.right < rc.left) rc.right = rc.left;
        if (rc.bottom < rc.top) rc.bottom = rc.top;
    }
    g_app->webview.Resize(rc);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_NCCALCSIZE: {
            if (wParam == TRUE) {
                auto* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                if (IsZoomed(hwnd)) {
                    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
                    MONITORINFO mi{};
                    mi.cbSize = sizeof(mi);
                    if (GetMonitorInfoW(mon, &mi)) {
                        params->rgrc[0] = mi.rcWork;
                    }
                }
                return 0;
            }
            break;
        }
        case WM_NCHITTEST: {
            if (IsZoomed(hwnd)) return HTCLIENT;
            RECT rc{};
            GetWindowRect(hwnd, &rc);
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            const int b = kResizeBorder + 2;
            bool left = x < rc.left + b;
            bool right = x >= rc.right - b;
            bool top = y < rc.top + b;
            bool bottom = y >= rc.bottom - b;
            if (top && left) return HTTOPLEFT;
            if (top && right) return HTTOPRIGHT;
            if (bottom && left) return HTBOTTOMLEFT;
            if (bottom && right) return HTBOTTOMRIGHT;
            if (left) return HTLEFT;
            if (right) return HTRIGHT;
            if (top) return HTTOP;
            if (bottom) return HTBOTTOM;
            return HTCLIENT;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 960;
            mmi->ptMinTrackSize.y = 660;
            return 0;
        }
        case WM_SIZE: {
            UpdateWebViewBounds(hwnd);
            if (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED) {
                PostToWebUi(json{{"type", "window_state"}, {"maximized", IsZoomed(hwnd) != FALSE}});
            }
            return 0;
        }
        case WM_ERASEBKGND: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            HBRUSH br = CreateSolidBrush(RGB(11, 11, 12));
            FillRect(hdc, &rc, br);
            DeleteObject(br);
            return 1;
        }
        case WM_APP_POST_WEB: {
            auto* str = reinterpret_cast<std::string*>(lParam);
            if (str) {
                if (g_app && !g_app->shuttingDown.load()) {
                    g_app->webview.PostJsonMessage(*str);
                }
                delete str;
            }
            return 0;
        }
        case WM_TIMER: {
            if (wParam == 901 && g_app) StartManagedYtdlpUpdate();
            if (wParam == 901 && g_app && !g_app->runner.IsRunning() && !g_app->channelPreparing.load()) {
                bool enabled;
                { std::lock_guard<std::mutex> lock(g_app->mu); enabled = g_app->config.autoUpdate; }
                if (enabled) StartUpdateCheck(false);
            }
            return 0;
        }
        case WM_CLOSE: {
            if (g_app) {
                g_app->shuttingDown.store(true);
                g_app->historyCancel.store(true);
                g_app->updateCancel.store(true);
                g_app->toolUpdateCancel.store(true);
                if (g_app->toolUpdateWorker.joinable()) g_app->toolUpdateWorker.join();
                if (g_app->historyWorker.joinable()) g_app->historyWorker.join();
                if (g_app->updateWorker.joinable()) g_app->updateWorker.join();
                g_app->channelCancel.store(true);
                if (g_app->channelWorker.joinable()) g_app->channelWorker.join();
                g_app->runner.Abort();
                g_app->runner.Wait();
                if (g_app->library) g_app->library->Stop();
                g_app->webview.Cleanup();
            }
            DestroyWindow(hwnd);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void EnablePerMonitorDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        auto fn = reinterpret_cast<SetDpiCtxFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"))
        );
        if (fn) {
            fn(reinterpret_cast<HANDLE>(-4)); // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
            return;
        }
    }
    SetProcessDPIAware();
}

void ApplyWindows11RoyalChrome(HWND hwnd) {
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &darkMode, sizeof(darkMode));
    DWORD cornerPref = 2 /* DWMWCP_ROUND */;
    DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &cornerPref, sizeof(cornerPref));
    COLORREF goldBorder = RGB(212, 175, 55);
    DwmSetWindowAttribute(hwnd, 34 /* DWMWA_BORDER_COLOR */, &goldBorder, sizeof(goldBorder));
    MARGINS margins{0, 0, 0, 1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    EnablePerMonitorDpiAwareness();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    AppState app;
    g_app = &app;
    app.config = rdlp::ToolManager::LoadConfig();

    const wchar_t* kClassName = L"RoyalDlpWindowClass";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_ROYAL_ICON));
    wc.hIconSm = static_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(IDI_ROYAL_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
    wc.hbrBackground = CreateSolidBrush(RGB(11, 11, 12));
    wc.lpszClassName = kClassName;

    if (!RegisterClassExW(&wc)) {
        CoUninitialize();
        return 1;
    }

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = std::min(1280, screenW - 80);
    int winH = std::min(820, screenH - 80);
    int posX = (screenW - winW) / 2;
    int posY = (screenH - winH) / 2;

    HWND hwnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        kClassName,
        L"Royal dlp — Royal Edition",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        posX, posY, winW, winH,
        nullptr, nullptr, hInst, nullptr
    );

    if (!hwnd) {
        CoUninitialize();
        return 1;
    }
    app.hwnd = hwnd;
    SetTimer(hwnd, 901, 6 * 60 * 60 * 1000, nullptr);
    app.library = std::make_unique<rdlp::MediaLibrary>([](const json& message) { PostToWebUi(message); });
    ApplyWindows11RoyalChrome(hwnd);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

    std::wstring exeDir = rdlp::GetExeDirW();
    std::wstring webDir = (fs::path(exeDir) / L"web").wstring();
    if (!rdlp::DirExistsW(webDir)) {
        webDir = (fs::path(exeDir).parent_path() / L"web").wstring();
    }

    std::wstring userDataDir;
    PWSTR localAppData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)) && localAppData) {
        userDataDir = (fs::path(localAppData) / L"RoyalDlp" / L"WebView2").wstring();
        CoTaskMemFree(localAppData);
    } else {
        userDataDir = (fs::path(exeDir) / L"webview2_data").wstring();
    }

    bool wvOk = app.webview.Initialize(
        hwnd,
        webDir,
        userDataDir,
        [](const std::string& jsonMsg) { HandleWebMessage(jsonMsg); },
        [hwnd]() { UpdateWebViewBounds(hwnd); }
    );

    if (!wvOk) {
        MessageBoxW(
            hwnd,
            L"Could not load WebView2Loader.dll or initialize Microsoft Edge WebView2.",
            L"Royal dlp",
            MB_ICONERROR
        );
        DestroyWindow(hwnd);
        CoUninitialize();
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    g_app = nullptr;
    CoUninitialize();
    return static_cast<int>(m.wParam);
}
