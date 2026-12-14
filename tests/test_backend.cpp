#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "process_runner.hpp"
#include "tool_manager.hpp"
#include "utf8_win.hpp"

namespace fs = std::filesystem;

int main() {
    using namespace rdlp;

    // 1. Test UTF-8 <-> Wide roundtrip with Arabic paths
    std::string arabicPath = "D:\\صور وفديوهات\\فديوهات";
    std::wstring w = Utf8ToWide(arabicPath);
    assert(WideToUtf8(w) == arabicPath);

    // 2. Test Windows command-line quoting
    std::wstring quoted = QuoteWinArgW(w);
    assert(quoted.front() == L'"' && quoted.back() == L'"');

    // 3. Test Tool discovery (yt-dlp.exe and ffmpeg.exe)
    AppConfig cfg;
    cfg.outputDir = ToolManager::DefaultOutputDir();
    ToolStatus tools = ToolManager::DetectTools(cfg, true);
    std::cout << "ytdlpFound=" << tools.ytdlpFound << " ver=" << tools.ytdlpVersion << " path=" << tools.ytdlpPath << "\n";
    std::cout << "ffmpegFound=" << tools.ffmpegFound << " ver=" << tools.ffmpegVersion << " path=" << tools.ffmpegPath << "\n";
    assert(tools.ytdlpFound);
    assert(tools.ffmpegFound);

    // 4. Test Command Builder across modes
    cfg.mode = "audio_mp3";
    cfg.cookieSource = "file";
    cfg.cookiesFile = "C:\\temp\\cookies.txt";
    std::string mp3Cmd = ToolManager::BuildPreviewCommand(cfg, "https://youtu.be/dQw4w9WgXcQ", tools);
    std::cout << "MP3 Preview: " << mp3Cmd << "\n";
    assert(mp3Cmd.find("-f ba -x --audio-format mp3 --audio-quality 0") != std::string::npos);
    assert(mp3Cmd.find("--cookies") != std::string::npos);

    cfg.mode = "video_hd";
    cfg.videoQuality = "360";
    cfg.videoContainer = "mkv";
    cfg.cookieSource = "none";
    std::string vidCmd = ToolManager::BuildPreviewCommand(cfg, "https://youtu.be/test", tools);
    std::cout << "Video Preview: " << vidCmd << "\n";
    assert(vidCmd.find("bv*[height<=360]+ba/b[height<=360]") != std::string::npos);
    assert(vidCmd.find("--merge-output-format mkv") != std::string::npos);

    // 5. Test cookies.txt parser on a temp file
    fs::path tmpCookie = fs::temp_directory_path() / "royal_dlp_test_cookies.txt";
    {
        std::ofstream ofs(tmpCookie, std::ios::binary);
        ofs << "# Netscape HTTP Cookie File\n";
        ofs << ".youtube.com\tTRUE\t/\tTRUE\t1893456000\tSID\tabc123\n";
        ofs << ".google.com\tTRUE\t/\tTRUE\t1893456000\tNID\txyz789\n";
    }
    CookieStatus cs = ToolManager::InspectCookiesFile(WideToUtf8(tmpCookie.wstring()));
    fs::remove(tmpCookie);
    assert(cs.exists && cs.valid);
    assert(cs.cookieCount == 2);
    assert(cs.domainCount == 2);

    // 6. Test ProcessRunner async execution & real yt-dlp --simulate --print title (or --help) + Abort test
    {
        ProcessRunner runner;
        std::vector<std::string> lines;
        bool finishedCalled = false;
        DWORD exitCodeOut = 999;

        ProcessCallbacks cb;
        cb.onOutput = [&](const std::string& line, bool) {
            lines.push_back(line);
        };
        cb.onFinished = [&](DWORD ec, bool aborted, const std::string& phase) {
            finishedCalled = true;
            exitCodeOut = ec;
            std::cout << "Quick run finished: ec=" << ec << " aborted=" << aborted << " phase=" << phase << "\n";
        };
        assert(runner.Start(Utf8ToWide(tools.ytdlpPath), {L"--version"}, L"", std::move(cb)));
        runner.Wait();
        assert(finishedCalled);
        assert(exitCodeOut == 0);
        assert(!lines.empty());
    }

    // 7. Test ProcessRunner Abort via Job Object on long-running command
    {
        ProcessRunner runner;
        bool finishedCalled = false;
        bool wasAborted = false;
        ProcessCallbacks cb;
        cb.onFinished = [&](DWORD, bool aborted, const std::string& phase) {
            finishedCalled = true;
            wasAborted = aborted;
            std::cout << "Abort test finished: aborted=" << aborted << " phase=" << phase << "\n";
        };
        assert(runner.Start(L"C:\\Windows\\System32\\ping.exe", {L"-n", L"30", L"127.0.0.1"}, L"", std::move(cb)));
        Sleep(350);
        assert(runner.IsRunning());
        runner.Abort();
        runner.Wait();
        assert(finishedCalled);
        assert(wasAborted);
        assert(!runner.IsRunning());
    }

    std::cout << "ALL BACKEND TESTS PASSED!\n";
    return 0;
}
