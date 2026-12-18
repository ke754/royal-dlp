#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include "third_party/json.hpp"

namespace rdlp {

using LibraryMessage = nlohmann::json;

LibraryMessage ReadDownloadSession(const std::string& folder);
void SaveDownloadSession(const std::string& folder, const LibraryMessage& session);

class MediaLibrary {
public:
    using Callback = std::function<void(const LibraryMessage&)>;
    explicit MediaLibrary(Callback callback);
    ~MediaLibrary();
    MediaLibrary(const MediaLibrary&) = delete;
    MediaLibrary& operator=(const MediaLibrary&) = delete;

    void Scan(const std::string& folder, const std::string& ffprobePath);
    void Stop();

private:
    void Worker();
    void ScanFolder(const std::string& folder, const std::string& ffprobePath, unsigned long long generation);

    Callback callback_;
    std::mutex mutex_;
    std::condition_variable condition_;
    std::thread worker_;
    std::atomic<unsigned long long> generation_{0};
    bool stopping_ = false;
    std::string folder_;
    std::string ffprobePath_;
};

} // namespace rdlp
