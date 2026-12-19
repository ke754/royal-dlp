#pragma once
#include "third_party/json.hpp"
#include <atomic>
#include <filesystem>
#include <functional>
#include <string>

namespace rdlp {
std::filesystem::path HistoryEventPath();
nlohmann::json ReadDownloadHistory();
void RefreshChannelCounts(const std::wstring& ytdlp, const std::atomic<bool>& cancelled,
    const std::function<void()>& updated);
}
