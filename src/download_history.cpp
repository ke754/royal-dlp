#include "download_history.hpp"
#include "process_runner.hpp"
#include "utf8_win.hpp"
#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <vector>

namespace rdlp {
namespace fs = std::filesystem;
using json = nlohmann::json;
namespace {
fs::path DataDir() {
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)) || !local) return {};
    fs::path dir = fs::path(local) / L"RoyalDlp";
    CoTaskMemFree(local);
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}
std::string Str(const json& j, const char* key) {
    return j.contains(key) && j[key].is_string() ? j[key].get<std::string>() : "";
}
bool ChannelId(const std::string& id) {
    return id.size() == 24 && id.substr(0, 2) == "UC" &&
        std::all_of(id.begin() + 2, id.end(), [](unsigned char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_';
        });
}
json Counts() {
    std::ifstream in(DataDir() / L"channel-counts.json", std::ios::binary);
    try { json j; if (in >> j && j.is_object()) return j; } catch (...) {}
    return json::object();
}
void SaveCounts(const json& counts) {
    auto path = DataDir() / L"channel-counts.json";
    auto temp = path; temp += L".tmp";
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out) return;
    out << counts.dump(); out.close();
    if (out) MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
json Events() {
    json items = json::array();
    std::ifstream in(HistoryEventPath(), std::ios::binary);
    std::string line;
    std::set<std::string> seen;
    while (std::getline(in, line)) {
        if (line.size() > 1024 * 1024) continue;
        try {
            auto item = json::parse(line);
            if (!item.is_object() || Str(item, "id").empty()) continue;
            auto key = Str(item, "extractor") + ":" + Str(item, "id") + ":" + Str(item, "path");
            if (seen.insert(key).second) items.push_back(std::move(item));
        } catch (...) {}
    }
    std::set<std::string> youtubeIds;
    for (const auto& item : items) {
        auto extractor = Str(item, "extractor");
        std::transform(extractor.begin(), extractor.end(), extractor.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extractor == "youtube") youtubeIds.insert(Str(item, "id"));
    }
    std::ifstream archive(DataDir() / L"download-archive.txt");
    while (std::getline(archive, line)) {
        std::istringstream row(line);
        std::string extractor, id;
        if (!(row >> extractor >> id) || extractor != "youtube" || id.size() != 11 || !youtubeIds.insert(id).second) continue;
        items.push_back({{"id", id}, {"title", id}, {"extractor", "youtube"}, {"legacy", true},
                         {"url", "https://www.youtube.com/watch?v=" + id}, {"channel", ""}, {"path", ""}});
    }
    return items;
}
int ProbeCount(const std::wstring& exe, const std::string& id, const wchar_t* tab,
               const std::atomic<bool>& cancelled) {
    std::string output;
    auto url = L"https://www.youtube.com/channel/" + Utf8ToWide(id) + L"/" + tab;
    if (!ProcessRunner::RunQuickCapture(exe, {L"--ignore-config", L"--flat-playlist",
        L"--skip-download", L"--no-warnings", L"--print", L"playlist:%(playlist_count)s", url},
        output, 180000, &cancelled)) {
        std::transform(output.begin(), output.end(), output.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        auto tabName = WideToUtf8(tab);
        if (output.find("does not have a " + tabName + " tab") != std::string::npos) return 0;
        return -1;
    }
    try {
        size_t used = 0;
        int count = std::stoi(output, &used);
        if (count >= 0) return count;
    } catch (...) {}
    return -1;
}
}
fs::path HistoryEventPath() { return DataDir() / L"download-history.jsonl"; }

json ReadDownloadHistory() {
    auto items = Events();
    auto counts = Counts();
    std::map<std::string, std::set<std::string>> videos;
    std::map<std::string, std::string> names;
    for (const auto& item : items) {
        auto id = Str(item, "channel_id");
        if (!id.empty()) {
            videos[id].insert(Str(item, "id"));
            names[id] = Str(item, "channel");
        }
    }
    json channels = json::array();
    for (const auto& [id, ids] : videos) {
        json count = counts.contains(id) ? counts[id] : json::object();
        channels.push_back({{"id", id}, {"name", names[id]}, {"downloaded", ids.size()},
                            {"videos", count.value("videos", -1)}, {"shorts", count.value("shorts", -1)}});
    }
    return {{"items", std::move(items)}, {"channels", std::move(channels)}};
}

void RefreshChannelCounts(const std::wstring& ytdlp, const std::atomic<bool>& cancelled,
                          const std::function<void()>& updated) {
    if (ytdlp.empty()) return;
    auto events = Events();
    // Older archive entries contain only YouTube IDs. Resolve a small batch
    // without blocking the interface; unavailable videos remain in the history.
    int resolved = 0;
    for (const auto& event : events) {
        if (cancelled.load() || resolved >= 25) break;
        if (!event.value("legacy", false) || !Str(event, "channel_id").empty()) continue;
        auto id = Str(event, "id");
        if (id.size() != 11 || !std::all_of(id.begin(), id.end(), [](unsigned char c) {
            return std::isalnum(c) || c == '-' || c == '_';
        })) continue;
        ++resolved;
        std::string output;
        if (!ProcessRunner::RunQuickCapture(ytdlp, {L"--ignore-config", L"--skip-download", L"--no-playlist",
            L"--no-warnings", L"--dump-single-json", L"https://www.youtube.com/watch?v=" + Utf8ToWide(id)},
            output, 45000, &cancelled)) continue;
        try {
            auto info = json::parse(output);
            if (!ChannelId(Str(info, "channel_id"))) continue;
            json record = {{"id", id}, {"title", Str(info, "title")}, {"extractor", "youtube"}, {"legacy", true},
                {"url", Str(info, "webpage_url")}, {"channel", Str(info, "channel")},
                {"channel_id", Str(info, "channel_id")}, {"path", ""}};
            std::ofstream out(HistoryEventPath(), std::ios::binary | std::ios::app);
            if (out) { out << record.dump() << "\n"; out.close(); updated(); }
        } catch (...) {}
    }
    events = Events();
    auto counts = Counts();
    std::set<std::string> ids;
    for (auto it = events.rbegin(); it != events.rend(); ++it) {
        auto id = Str(*it, "channel_id");
        if (ChannelId(id)) ids.insert(id);
    }
    const auto now = static_cast<long long>(std::time(nullptr));
    for (const auto& id : ids) {
        if (cancelled.load()) return;
        if (counts.contains(id) && counts[id].is_object() &&
            now - counts[id].value("checked", 0LL) < 86400) continue;
        int videos = ProbeCount(ytdlp, id, L"videos", cancelled);
        if (cancelled.load()) return;
        int shorts = ProbeCount(ytdlp, id, L"shorts", cancelled);
        if (cancelled.load()) return;
        counts[id] = {{"videos", videos}, {"shorts", shorts}, {"checked", now}};
        SaveCounts(counts);
        updated();
    }
}
} // namespace rdlp
