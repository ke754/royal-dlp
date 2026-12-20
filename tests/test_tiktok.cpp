#include "tool_manager.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>

int main() {
    using namespace rdlp;
    AppConfig cfg;
    cfg.platform = "tiktok";
    cfg.mode = "video_hd";
    cfg.videoQuality = "1080";
    assert(AppConfig::FromJson(cfg.ToJson()).platform == "tiktok");
    auto has = [](const auto& args, const wchar_t* value) {
        return std::find(args.begin(), args.end(), value) != args.end();
    };
    auto args = ToolManager::BuildYtDlpArgs(cfg, {"https://vm.tiktok.com/example"}, "C:/ffmpeg/ffmpeg.exe", true, false, true);
    assert(has(args, L"--impersonate") && has(args, L"chrome"));
    assert(has(args, L"b[height<=?1080]/bv[height<=?1080]+ba"));
    args = ToolManager::BuildYtDlpArgs(cfg, {"https://www.tiktok.com/@user/video/123"}, "", true, false, false);
    assert(!has(args, L"--impersonate") && !has(args, L"--embed-thumbnail"));
    assert(has(args, L"b[height<=?1080]"));
    args = ToolManager::BuildYtDlpArgs(cfg, {"https://tiktok.com.example/video"}, "", true, false, true);
    assert(!has(args, L"--impersonate"));
    args = ToolManager::BuildYtDlpArgs(cfg, {"https://youtube.com/watch?v=123"}, "C:/ffmpeg/ffmpeg.exe", true, false, true);
    assert(!has(args, L"--impersonate") && has(args, L"bv*[height<=1080]+ba/b[height<=1080]"));
    std::cout << "TikTok command tests passed.\n";
}
