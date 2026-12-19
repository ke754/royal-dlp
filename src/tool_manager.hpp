#pragma once

#include <string>
#include <vector>
#include "third_party/json.hpp"

namespace rdlp {

struct ToolStatus {
    bool ytdlpFound = false;
    std::string ytdlpPath;
    std::string ytdlpVersion;
    bool chromeImpersonation = false;

    bool ffmpegFound = false;
    std::string ffmpegPath;
    std::string ffmpegVersion;
};

struct CookieStatus {
    bool exists = false;
    bool valid = false;
    std::string path;
    size_t sizeBytes = 0;
    int cookieCount = 0;
    int domainCount = 0;
};

struct AppConfig {
    std::string lang = "en";
    std::string platform = "auto";
    std::string ytdlpPath;
    std::string ffmpegPath;
    std::string outputDir;
    std::string cookiesFile;
    std::string cookieSource = "none"; // "none", "file", "browser"
    std::string cookieBrowser = "chrome";
    std::string mode = "audio_mp3";    // "audio_mp3", "audio_raw", "video_hd", "custom"
    std::string audioFormat = "mp3";
    std::string audioQuality = "0";
    std::string videoQuality = "1080";
    std::string videoContainer = "mp4";
    std::string outputTemplate = "%(title)s.%(ext)s";
    std::string customFlags;
    bool noPlaylist = true;
    bool writeThumbnail = false;
    bool embedThumbnail = true;
    bool embedMetadata = false;
    bool queueMode = false;
    std::string queueText;
    bool organizeChannel = true;
    bool autoUpdate = true;

    nlohmann::json ToJson() const;
    static AppConfig FromJson(const nlohmann::json& j);
};

class ToolManager {
public:
    static std::wstring FindBinary(const std::string& configuredUtf8, const std::vector<std::wstring>& candidateNames);
    static ToolStatus DetectTools(const AppConfig& cfg, bool probeVersions);
    static CookieStatus InspectCookiesFile(const std::string& pathUtf8);
    static std::string DefaultOutputDir();
    static std::string AutoDiscoverCookies(const std::string& outputDirUtf8);

    static AppConfig LoadConfig();
    static void SaveConfig(const AppConfig& cfg);

    static std::vector<std::wstring> BuildYtDlpArgs(
        const AppConfig& req,
        const std::vector<std::string>& urlsUtf8,
        const std::string& ffmpegPathUtf8,
        bool includeInternalFlags = true,
        bool isolatedDownload = false,
        bool chromeImpersonation = false
    );

    static std::string BuildPreviewCommand(
        const AppConfig& req,
        const std::string& rawUrlInputUtf8,
        const ToolStatus& tools
    );
};

} // namespace rdlp
