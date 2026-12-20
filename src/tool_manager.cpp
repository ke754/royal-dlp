#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x0A000000
#endif
#include "tool_manager.hpp"
#include "process_runner.hpp"
#include "download_history.hpp"
#include "utf8_win.hpp"

#include <knownfolders.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

namespace rdlp {

namespace fs = std::filesystem;

namespace {
std::wstring ManagedYtDlp() {
    wchar_t local[32768]{};
    auto n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, 32768);
    if (!n || n >= 32768) return {};
    auto root = fs::path(local) / L"RoyalDlp" / L"tools" / L"yt-dlp";
    std::ifstream pointer(root / L"current.txt", std::ios::binary);
    std::string tag;
    std::getline(pointer, tag);
    if (tag.size() < 10 || tag.size() > 20 ||
        !std::all_of(tag.begin(), tag.end(), [](unsigned char c) { return std::isdigit(c) || c == '.'; })) return {};
    auto path = (root / Utf8ToWide(tag) / L"yt-dlp.exe").wstring();
    return FileExistsW(path) ? path : L"";
}

bool IsTikTokUrl(const std::string& url) {
    auto scheme = url.find("://");
    if (scheme == std::string::npos) return false;
    auto start = scheme + 3;
    auto end = url.find_first_of("/?#", start);
    auto host = url.substr(start, end - start);
    std::transform(host.begin(), host.end(), host.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return host == "tiktok.com" || (host.size() > 11 && host.ends_with(".tiktok.com"));
}

bool IsYouTubePlaylistPage(const std::string& url) {
    auto scheme = url.find("://");
    if (scheme == std::string::npos) return false;
    auto hostStart = scheme + 3;
    auto pathStart = url.find('/', hostStart);
    if (pathStart == std::string::npos) return false;
    auto host = url.substr(hostStart, pathStart - hostStart);
    std::transform(host.begin(), host.end(), host.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (host != "youtube.com" && host != "www.youtube.com" && host != "m.youtube.com" && host != "music.youtube.com") return false;
    auto path = url.substr(pathStart, url.find_first_of("?#", pathStart) - pathStart);
    while (path.size() > 1 && path.back() == '/') path.pop_back();
    if (path == "/playlist") return true;
    auto last = path.rfind('/');
    if (last == std::string::npos || path.substr(last) != "/playlists") return false;
    auto channel = path.substr(1, last - 1);
    if (channel.empty()) return false;
    return channel[0] == '@' || channel.rfind("channel/", 0) == 0 ||
        channel.rfind("user/", 0) == 0 || channel.rfind("c/", 0) == 0;
}
} // namespace

nlohmann::json AppConfig::ToJson() const {
    return nlohmann::json{
        {"configVersion", 2},
        {"lang", lang},
        {"platform", platform},
        {"ytdlpPath", ytdlpPath},
        {"ffmpegPath", ffmpegPath},
        {"outputDir", outputDir},
        {"cookiesFile", cookiesFile},
        {"cookieSource", cookieSource},
        {"cookieBrowser", cookieBrowser},
        {"mode", mode},
        {"audioFormat", audioFormat},
        {"audioQuality", audioQuality},
        {"videoQuality", videoQuality},
        {"videoContainer", videoContainer},
        {"outputTemplate", outputTemplate},
        {"customFlags", customFlags},
        {"noPlaylist", noPlaylist},
        {"writeThumbnail", writeThumbnail},
        {"embedThumbnail", embedThumbnail},
        {"embedMetadata", embedMetadata},
        {"queueMode", queueMode},
        {"queueText", queueText},
        {"organizeChannel", organizeChannel},
        {"autoUpdate", autoUpdate}
    };
}

AppConfig AppConfig::FromJson(const nlohmann::json& j) {
    AppConfig c;
    const bool migrateThumbnailDefaults = !j.contains("configVersion");
    auto getStr = [&](const char* k, std::string& dst) {
        if (j.contains(k) && j[k].is_string()) dst = j[k].get<std::string>();
    };
    auto getBool = [&](const char* k, bool& dst) {
        if (j.contains(k) && j[k].is_boolean()) dst = j[k].get<bool>();
    };
    getStr("lang", c.lang);
    getStr("platform", c.platform);
    if (c.platform != "auto" && c.platform != "youtube" && c.platform != "tiktok") c.platform = "auto";
    getStr("ytdlpPath", c.ytdlpPath);
    getStr("ffmpegPath", c.ffmpegPath);
    getStr("outputDir", c.outputDir);
    getStr("cookiesFile", c.cookiesFile);
    getStr("cookieSource", c.cookieSource);
    getStr("cookieBrowser", c.cookieBrowser);
    getStr("mode", c.mode);
    getStr("audioFormat", c.audioFormat);
    getStr("audioQuality", c.audioQuality);
    getStr("videoQuality", c.videoQuality);
    getStr("videoContainer", c.videoContainer);
    getStr("outputTemplate", c.outputTemplate);
    getStr("customFlags", c.customFlags);
    getStr("queueText", c.queueText);
    getBool("queueMode", c.queueMode);
    getBool("organizeChannel", c.organizeChannel);
    getBool("autoUpdate", c.autoUpdate);
    getBool("noPlaylist", c.noPlaylist);
    getBool("writeThumbnail", c.writeThumbnail);
    getBool("embedThumbnail", c.embedThumbnail);
    getBool("embedMetadata", c.embedMetadata);
    if (migrateThumbnailDefaults) {
        c.writeThumbnail = false;
        c.embedThumbnail = true;
    }
    return c;
}

std::string ToolManager::DefaultOutputDir() {
    std::wstring preferred = L"D:\\صور وفديوهات\\فديوهات";
    if (DirExistsW(preferred)) {
        return WideToUtf8(preferred);
    }
    PWSTR downloadsPath = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, 0, nullptr, &downloadsPath)) && downloadsPath) {
        std::string res = WideToUtf8(downloadsPath);
        CoTaskMemFree(downloadsPath);
        return res;
    }
    return WideToUtf8(GetExeDirW());
}

std::wstring ToolManager::FindBinary(const std::string& configuredUtf8, const std::vector<std::wstring>& candidateNames) {
    if (!configuredUtf8.empty()) {
        std::wstring cfgW = Utf8ToWide(configuredUtf8);
        if (FileExistsW(cfgW)) return cfgW;
    }

    std::wstring exeDir = GetExeDirW();
    std::vector<std::wstring> searchDirs = {
        exeDir,
        exeDir + L"\\bin",
        L"D:\\صور وفديوهات\\فديوهات",
        fs::path(exeDir).parent_path().wstring(),
        fs::path(exeDir).parent_path().parent_path().wstring()
    };

    for (const auto& dir : searchDirs) {
        if (dir.empty()) continue;
        for (const auto& name : candidateNames) {
            std::wstring full = (fs::path(dir) / name).wstring();
            if (FileExistsW(full)) return full;
        }
    }

    for (const auto& name : candidateNames) {
        std::wstring found(MAX_PATH, L'\0');
        DWORD len = SearchPathW(nullptr, name.c_str(), nullptr, (DWORD)found.size(), found.data(), nullptr);
        if (len > 0 && len < found.size()) {
            found.resize(len);
            if (FileExistsW(found)) return found;
        }
    }

    return L"";
}

ToolStatus ToolManager::DetectTools(const AppConfig& cfg, bool probeVersions) {
    ToolStatus status;

    std::wstring ytdlpW = ManagedYtDlp();
    if (ytdlpW.empty()) ytdlpW = FindBinary(cfg.ytdlpPath, {L"yt-dlp.exe"});
    if (!ytdlpW.empty()) {
        status.ytdlpFound = true;
        status.ytdlpPath = WideToUtf8(ytdlpW);
        if (probeVersions) {
            std::string out;
            if (ProcessRunner::RunQuickCapture(ytdlpW, {L"--version"}, out, 10000)) {
                std::istringstream iss(out);
                std::string line;
                if (std::getline(iss, line)) {
                    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
                    status.ytdlpVersion = line;
                }
            }
            std::string targets;
            if (ProcessRunner::RunQuickCapture(ytdlpW, {L"--ignore-config", L"--list-impersonate-targets"}, targets, 10000)) {
                std::transform(targets.begin(), targets.end(), targets.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                status.chromeImpersonation = targets.find("chrome") != std::string::npos;
            }
        }
    }

    std::wstring ffmpegW = FindBinary(cfg.ffmpegPath, {L"ffmpeg.exe"});
    if (!ffmpegW.empty()) {
        status.ffmpegFound = true;
        status.ffmpegPath = WideToUtf8(ffmpegW);
        if (probeVersions) {
            std::string out;
            if (ProcessRunner::RunQuickCapture(ffmpegW, {L"-version"}, out, 6000)) {
                auto pos = out.find("ffmpeg version ");
                if (pos != std::string::npos) {
                    pos += 15;
                    auto end = out.find_first_of(" \r\n-", pos);
                    if (end == std::string::npos) end = out.size();
                    status.ffmpegVersion = out.substr(pos, end - pos);
                }
            }
        }
    }

    return status;
}

CookieStatus ToolManager::InspectCookiesFile(const std::string& pathUtf8) {
    CookieStatus cs;
    cs.path = pathUtf8;
    if (pathUtf8.empty()) return cs;

    std::wstring pathW = Utf8ToWide(pathUtf8);
    if (!FileExistsW(pathW)) return cs;

    cs.exists = true;
    std::error_code ec;
    cs.sizeBytes = static_cast<size_t>(fs::file_size(fs::path(pathW), ec));

    std::ifstream ifs(fs::path(pathW), std::ios::binary);
    if (!ifs) return cs;

    std::string line;
    std::set<std::string> domains;
    bool hasNetscapeHeader = false;
    int count = 0;
    int lineNum = 0;

    while (std::getline(ifs, line) && lineNum < 20000) {
        ++lineNum;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (line.find("Netscape HTTP Cookie File") != std::string::npos) {
            hasNetscapeHeader = true;
            continue;
        }
        if (line[0] == '#') {
            if (line.rfind("#HttpOnly_", 0) != 0) continue;
        }
        std::istringstream ls(line);
        std::string domain;
        if (std::getline(ls, domain, '\t')) {
            int tabs = 0;
            for (char ch : line) if (ch == '\t') ++tabs;
            if (tabs >= 5 && !domain.empty()) {
                ++count;
                domains.insert(domain);
            }
        }
    }

    cs.cookieCount = count;
    cs.domainCount = static_cast<int>(domains.size());
    cs.valid = (count > 0) || hasNetscapeHeader;
    return cs;
}

std::string ToolManager::AutoDiscoverCookies(const std::string& outputDirUtf8) {
    std::vector<fs::path> candidates = {
        fs::path(GetExeDirW()) / L"cookies.txt",
        fs::path(Utf8ToWide(outputDirUtf8)) / L"cookies.txt",
        fs::path(GetExeDirW()).parent_path() / L"cookies.txt"
    };
    for (const auto& p : candidates) {
        if (FileExistsW(p.wstring())) {
            return WideToUtf8(p.wstring());
        }
    }
    return "";
}

static fs::path GetConfigFilePath() {
    fs::path portable = fs::path(GetExeDirW()) / L"royal-dlp.config.json";
    if (FileExistsW(portable.wstring())) return portable;

    PWSTR appData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &appData)) && appData) {
        fs::path dir = fs::path(appData) / L"RoyalDlp";
        CoTaskMemFree(appData);
        std::error_code ec;
        fs::create_directories(dir, ec);
        return dir / L"config.json";
    }
    return portable;
}

static fs::path GetDownloadArchivePath() {
    PWSTR appData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &appData)) && appData) {
        fs::path dir = fs::path(appData) / L"RoyalDlp";
        CoTaskMemFree(appData);
        std::error_code ec;
        fs::create_directories(dir, ec);
        return dir / L"download-archive.txt";
    }
    return fs::path(GetExeDirW()) / L"download-archive.txt";
}

AppConfig ToolManager::LoadConfig() {
    AppConfig cfg;
    cfg.outputDir = DefaultOutputDir();

    fs::path p = GetConfigFilePath();
    if (FileExistsW(p.wstring())) {
        try {
            std::ifstream ifs(p, std::ios::binary);
            if (ifs) {
                nlohmann::json j;
                ifs >> j;
                cfg = AppConfig::FromJson(j);
            }
        } catch (...) {}
    }

    if (cfg.outputDir.empty() || !DirExistsW(Utf8ToWide(cfg.outputDir))) {
        cfg.outputDir = DefaultOutputDir();
    }
    if (cfg.cookiesFile.empty()) {
        cfg.cookiesFile = AutoDiscoverCookies(cfg.outputDir);
    }
    return cfg;
}

void ToolManager::SaveConfig(const AppConfig& cfg) {
    fs::path p = GetConfigFilePath();
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    try {
        std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
        if (ofs) {
            ofs << cfg.ToJson().dump(2);
        }
    } catch (...) {}
}

std::vector<std::wstring> ToolManager::BuildYtDlpArgs(
    const AppConfig& req,
    const std::vector<std::string>& urlsUtf8,
    const std::string& ffmpegPathUtf8,
    bool includeInternalFlags,
    bool isolatedDownload,
    bool chromeImpersonation
) {
    std::vector<std::wstring> args;
    const bool groupPlaylists = std::any_of(urlsUtf8.begin(), urlsUtf8.end(), IsYouTubePlaylistPage);
    const bool tiktok = !urlsUtf8.empty() && std::all_of(urlsUtf8.begin(), urlsUtf8.end(), IsTikTokUrl);
    const bool hasFfmpeg = !ffmpegPathUtf8.empty();

    if (tiktok) {
        args.insert(args.end(), {L"--retries", L"5", L"--fragment-retries", L"5", L"--socket-timeout", L"30"});
        if (chromeImpersonation) args.insert(args.end(), {L"--impersonate", L"chrome"});
    }

    if (includeInternalFlags) {
        args.push_back(L"--color");
        args.push_back(L"never");
        args.push_back(L"--progress");
    }
    // yt-dlp resumes partial .part files by default. Make that behavior
    // explicit and persist completed IDs so later runs skip them reliably.
    args.push_back(L"--continue");
    // A video can belong to several playlists. A global archive would skip it
    // in every folder after its first appearance.
    if (!groupPlaylists && !isolatedDownload) {
        args.push_back(L"--download-archive");
        args.push_back(GetDownloadArchivePath().wstring());
    } else {
        args.push_back(L"--no-download-archive");
    }

    if (!ffmpegPathUtf8.empty()) {
        std::wstring ffDir = fs::path(Utf8ToWide(ffmpegPathUtf8)).parent_path().wstring();
        if (!ffDir.empty()) {
            args.push_back(L"--ffmpeg-location");
            args.push_back(ffDir);
        }
    }

    if (req.cookieSource == "file" && !req.cookiesFile.empty()) {
        args.push_back(L"--cookies");
        args.push_back(Utf8ToWide(req.cookiesFile));
    } else if (req.cookieSource == "browser" && !req.cookieBrowser.empty()) {
        args.push_back(L"--cookies-from-browser");
        args.push_back(Utf8ToWide(req.cookieBrowser));
    }

    if (req.mode == "audio_mp3") {
        args.push_back(L"-f");
        args.push_back(L"ba");
        args.push_back(L"-x");
        args.push_back(L"--audio-format");
        args.push_back(Utf8ToWide(req.audioFormat.empty() ? "mp3" : req.audioFormat));
        args.push_back(L"--audio-quality");
        args.push_back(Utf8ToWide(req.audioQuality.empty() ? "0" : req.audioQuality));
    } else if (req.mode == "audio_raw") {
        args.push_back(L"-f");
        args.push_back(L"ba");
    } else if (req.mode == "video_hd") {
        args.push_back(L"-f");
        if (tiktok) {
            auto q = req.videoQuality == "best" || req.videoQuality.empty() ? L"" : L"[height<=?" + Utf8ToWide(req.videoQuality) + L"]";
            // Prefer a combined stream. Separate streams require FFmpeg.
            args.push_back(L"b" + q + (hasFfmpeg ? L"/bv" + q + L"+ba" : L""));
        } else if (!hasFfmpeg) {
            args.push_back(req.videoQuality == "best" || req.videoQuality.empty()
                ? L"b" : L"b[height<=?" + Utf8ToWide(req.videoQuality) + L"]");
        } else if (req.videoQuality == "best" || req.videoQuality.empty()) {
            args.push_back(L"bv*+ba/b");
        } else {
            std::wstring q = Utf8ToWide(req.videoQuality);
            args.push_back(L"bv*[height<=" + q + L"]+ba/b[height<=" + q + L"]");
        }
        if (!req.videoContainer.empty() && req.videoContainer != "auto") {
            args.push_back(L"--merge-output-format");
            args.push_back(Utf8ToWide(req.videoContainer));
        }
    }

    if (groupPlaylists) {
        args.push_back(L"--yes-playlist");
    } else if (req.noPlaylist) {
        args.push_back(L"--no-playlist");
    }
    if (req.writeThumbnail) {
        args.push_back(L"--write-thumbnail");
    }
    if (req.embedThumbnail && hasFfmpeg) {
        args.push_back(L"--embed-thumbnail");
    }
    if (req.embedMetadata && hasFfmpeg) {
        args.push_back(L"--embed-metadata");
    }

    if (!req.outputDir.empty()) {
        args.push_back(L"-P");
        args.push_back(Utf8ToWide(req.outputDir));
    }

    if (groupPlaylists) {
        args.push_back(L"-o");
        if (req.outputTemplate.empty() || req.outputTemplate == "%(title)s.%(ext)s") {
            args.push_back(L"%(playlist|Playlists)s/%(playlist_index&{} - |)s%(title)s [%(id)s].%(ext)s");
        } else {
            args.push_back(L"%(playlist|Playlists)s/" + Utf8ToWide(req.outputTemplate));
        }
    } else if (!req.outputTemplate.empty() && req.outputTemplate != "%(title)s.%(ext)s") {
        args.push_back(L"-o");
        args.push_back(Utf8ToWide(req.outputTemplate));
    }

    if (!req.customFlags.empty()) {
        auto extra = SplitArgsW(Utf8ToWide(req.customFlags));
        for (auto& a : extra) args.push_back(std::move(a));
    }

    if (includeInternalFlags) {
        args.push_back(L"--no-simulate");
        args.push_back(L"--no-quiet");
        args.push_back(L"--print-to-file");
        args.push_back(LR"(after_move:{"id":%(id|null)j,"title":%(title|null)j,"channel":%(channel,uploader|null)j,"channel_id":%(channel_id|null)j,"url":%(webpage_url|null)j,"path":%(filepath|null)j,"extractor":%(extractor_key|null)j,"epoch":%(epoch|null)j})");
        args.push_back(HistoryEventPath().wstring());
    }

    for (const auto& u : urlsUtf8) {
        if (!u.empty()) args.push_back(Utf8ToWide(u));
    }

    return args;
}

std::string ToolManager::BuildPreviewCommand(
    const AppConfig& req,
    const std::string& rawUrlInputUtf8,
    const ToolStatus& tools
) {
    std::vector<std::string> urls;
    std::istringstream iss(rawUrlInputUtf8);
    std::string line;
    while (std::getline(iss, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        size_t start = 0;
        while (start < line.size() && (line[start] == ' ' || line[start] == '\t')) ++start;
        if (start < line.size()) urls.push_back(line.substr(start));
    }
    if (urls.empty()) {
        urls.push_back("URL");
    }

    auto args = BuildYtDlpArgs(req, urls, tools.ffmpegPath, false, false, tools.chromeImpersonation);
    std::wstring exeName = L"yt-dlp.exe";
    std::wstring full = BuildCommandLineW(exeName, args);
    return WideToUtf8(full);
}

} // namespace rdlp
