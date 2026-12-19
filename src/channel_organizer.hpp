#pragma once

#include "tool_manager.hpp"
#include <atomic>

namespace rdlp {
// Returns the canonical channel URL for a channel or channel-tab link.
std::string YouTubeChannelBase(const std::string& url);
nlohmann::json PrepareChannel(const std::string& url, const std::string& root,
    const AppConfig& config, const std::string& ytdlp, const std::atomic<bool>& cancelled);
std::wstring ChannelSectionFolder(const std::string& section);
}
