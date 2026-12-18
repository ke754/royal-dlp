#include "media_library.hpp"
#include "process_runner.hpp"
#include "utf8_win.hpp"

#include <knownfolders.h>
#include <shlobj.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <vector>

namespace rdlp {
namespace {
namespace fs = std::filesystem;
std::mutex sessionMutex;

std::wstring Lower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return value;
}

std::wstring FolderKey(const std::string& folder) {
    std::error_code ec;
    auto path = fs::absolute(fs::path(Utf8ToWide(folder)), ec);
    return Lower(path.lexically_normal().wstring());
}

fs::path SessionPath(const std::wstring& key) {
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)) || !local) return {};
    fs::path dir = fs::path(local) / L"RoyalDlp" / L"sessions";
    CoTaskMemFree(local);
    unsigned long long hash = 14695981039346656037ULL;
    for (wchar_t c : key) {
        hash ^= static_cast<unsigned long long>(c);
        hash *= 1099511628211ULL;
    }
    std::wostringstream name;
    name << std::hex << hash << L".json";
    return dir / name.str();
}

bool IsMediaExtension(const std::wstring& ext) {
    static const std::set<std::wstring> extensions = {
        L".mp4", L".mkv", L".webm", L".mov", L".m4v", L".avi", L".flv", L".ts", L".mpeg", L".mpg",
        L".mp3", L".m4a", L".aac", L".flac", L".wav", L".opus", L".ogg", L".oga", L".wma", L".alac", L".aiff"
    };
    return extensions.contains(ext);
}

double JsonNumber(const LibraryMessage& obj, const char* name) {
    if (!obj.contains(name)) return 0;
    try {
        if (obj[name].is_number()) return obj[name].get<double>();
        if (obj[name].is_string()) return std::stod(obj[name].get<std::string>());
    } catch (...) {}
    return 0;
}

LibraryMessage InspectFile(const fs::path& path, bool partial, const std::wstring& ext, const std::string& probe) {
    std::error_code ec;
    auto bytes = fs::file_size(path, ec);
    if (ec) bytes = 0;
    LibraryMessage item = {
        {"name", WideToUtf8(path.filename().wstring())}, {"path", WideToUtf8(path.wstring())},
        {"format", WideToUtf8(ext.empty() ? L"" : ext.substr(1))}, {"bytes", bytes},
        {"partial", partial}, {"width", 0}, {"height", 0}, {"duration", 0},
        {"bitrate", 0}, {"codecs", ""}, {"probed", false}
    };
    if (partial || probe.empty()) return item;
    std::string output;
    if (!ProcessRunner::RunQuickCapture(Utf8ToWide(probe), {
            L"-v", L"error", L"-show_entries",
            L"format=duration,bit_rate:stream=codec_type,codec_name,width,height,bit_rate:stream_disposition=attached_pic",
            L"-of", L"json", path.wstring()
        }, output, 4000)) return item;
    try {
        auto data = LibraryMessage::parse(output);
        auto format = data.value("format", LibraryMessage::object());
        item["duration"] = JsonNumber(format, "duration");
        item["bitrate"] = JsonNumber(format, "bit_rate");
        std::set<std::string> codecs;
        if (data.contains("streams") && data["streams"].is_array()) {
            for (const auto& stream : data["streams"]) {
                if (!stream.is_object()) continue;
                if (stream.contains("disposition") && stream["disposition"].is_object() &&
                    JsonNumber(stream["disposition"], "attached_pic") > 0) continue;
                if (stream.contains("codec_name") && stream["codec_name"].is_string())
                    codecs.insert(stream["codec_name"].get<std::string>());
                if (stream.value("codec_type", "") == "video") {
                    auto height = JsonNumber(stream, "height");
                    if (height > item["height"].get<double>()) {
                        item["height"] = height;
                        item["width"] = JsonNumber(stream, "width");
                    }
                }
            }
        }
        std::string names;
        for (const auto& codec : codecs) { if (!names.empty()) names += ", "; names += codec; }
        item["codecs"] = names;
        item["probed"] = true;
    } catch (...) {}
    return item;
}
} // namespace

LibraryMessage ReadDownloadSession(const std::string& folder) {
    if (folder.empty()) return nullptr;
    std::lock_guard<std::mutex> lock(sessionMutex);
    try {
        auto key = FolderKey(folder);
        auto path = SessionPath(key);
        std::ifstream input(path, std::ios::binary);
        LibraryMessage session;
        if (!input || !(input >> session) || !session.is_object() || session.value("folderKey", "") != WideToUtf8(key)) return nullptr;
        return session;
    } catch (...) { return nullptr; }
}

void SaveDownloadSession(const std::string& folder, const LibraryMessage& session) {
    if (folder.empty()) return;
    std::lock_guard<std::mutex> lock(sessionMutex);
    try {
        auto key = FolderKey(folder);
        auto path = SessionPath(key);
        if (path.empty()) return;
        std::error_code ec;
        fs::create_directories(path.parent_path(), ec);
        auto temp = path;
        temp += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        auto copy = session;
        copy["folderKey"] = WideToUtf8(key);
        std::ofstream output(temp, std::ios::binary | std::ios::trunc);
        if (!output) return;
        output << copy.dump();
        output.close();
        if (output) MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    } catch (...) {}
}

MediaLibrary::MediaLibrary(Callback callback) : callback_(std::move(callback)), worker_(&MediaLibrary::Worker, this) {}
MediaLibrary::~MediaLibrary() { Stop(); }

void MediaLibrary::Scan(const std::string& folder, const std::string& ffprobePath) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_) return;
        folder_ = folder;
        ffprobePath_ = ffprobePath;
        ++generation_;
    }
    condition_.notify_one();
}

void MediaLibrary::Stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        ++generation_;
    }
    condition_.notify_one();
    if (worker_.joinable()) worker_.join();
}

void MediaLibrary::Worker() {
    unsigned long long handled = 0;
    while (true) {
        std::string folder, probe;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            condition_.wait(lock, [&] { return stopping_ || generation_.load() != handled; });
            if (stopping_) return;
            handled = generation_.load();
            folder = folder_;
            probe = ffprobePath_;
        }
        try { ScanFolder(folder, probe, handled); } catch (...) {
            if (generation_.load() == handled) callback_({{"type", "library_done"}, {"scanId", handled}, {"error", true}});
        }
    }
}

void MediaLibrary::ScanFolder(const std::string& folder, const std::string& probe, unsigned long long generation) {
    auto cancelled = [&] { return generation_.load() != generation; };
    callback_({{"type", "library_begin"}, {"scanId", generation}, {"folder", folder},
               {"hasProbe", !probe.empty()}, {"session", ReadDownloadSession(folder)}});
    std::error_code ec;
    fs::path root(Utf8ToWide(folder));
    if (folder.empty() || !fs::is_directory(root, ec)) {
        callback_({{"type", "library_done"}, {"scanId", generation}, {"error", true}});
        return;
    }
    struct Entry { fs::path path; std::wstring ext; bool partial; };
    std::vector<Entry> entries;
    bool limited = false;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    while (it != end && !cancelled()) {
        auto path = it->path();
        DWORD attr = GetFileAttributesW(path.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_REPARSE_POINT)) {
            if (attr & FILE_ATTRIBUTE_DIRECTORY) it.disable_recursion_pending();
        } else if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            auto ext = Lower(path.extension().wstring());
            bool partial = ext == L".part" || ext == L".ytdl";
            auto name = Lower(path.filename().wstring());
            if (name.find(L".part-frag") == std::wstring::npos) {
                if (partial) {
                    auto base = path; base.replace_extension();
                    ext = Lower(base.extension().wstring());
                    if (Lower(path.extension().wstring()) == L".ytdl" && fs::exists(base.wstring() + L".part", ec)) ext.clear();
                }
                if (IsMediaExtension(ext)) entries.push_back({path, ext, partial});
            }
        }
        if (entries.size() >= 10000) { limited = true; break; }
        ec.clear();
        it.increment(ec);
        if (ec) ec.clear();
    }
    if (cancelled()) return;
    LibraryMessage batch = LibraryMessage::array();
    size_t count = 0;
    for (const auto& entry : entries) {
        if (cancelled()) return;
        batch.push_back(InspectFile(entry.path, entry.partial, entry.ext, probe));
        ++count;
        if (batch.size() >= 25 || count == entries.size()) {
            callback_({{"type", "library_batch"}, {"scanId", generation}, {"items", std::move(batch)},
                       {"count", count}, {"total", entries.size()}});
            batch = LibraryMessage::array();
        }
    }
    if (!cancelled()) callback_({{"type", "library_done"}, {"scanId", generation}, {"count", count}, {"limited", limited}, {"error", false}});
}
} // namespace rdlp
