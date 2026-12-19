#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace rdlp {

struct DownloadProgress {
    double percent = -1.0;
    std::string sizeStr;
    std::string speedStr;
    std::string etaStr;
    std::string phase;       // "initializing", "downloading", "extracting", "merging", "completed", "aborted", "error"
    std::string destination; // last detected file path
    int itemIndex = 0;
    int itemTotal = 0;
};

struct ProcessCallbacks {
    std::function<void(const std::string& line, bool isProgressUpdate)> onOutput;
    std::function<void(const DownloadProgress& progress)> onProgress;
    std::function<void(DWORD exitCode, bool aborted, const std::string& finalPhase)> onFinished;
};

class ProcessRunner {
public:
    ProcessRunner() = default;
    ~ProcessRunner();

    ProcessRunner(const ProcessRunner&) = delete;
    ProcessRunner& operator=(const ProcessRunner&) = delete;

    bool IsRunning() const { return running_.load(); }

    bool Start(
        const std::wstring& exePath,
        const std::vector<std::wstring>& args,
        const std::wstring& workingDir,
        ProcessCallbacks callbacks
    );

    void Abort();
    void Wait();

    // Synchronous quick runner for version checks (with timeout).
    static bool RunQuickCapture(
        const std::wstring& exePath,
        const std::vector<std::wstring>& args,
        std::string& outStdout,
        DWORD timeoutMs = 6000,
        const std::atomic<bool>* cancelled = nullptr
    );

    static std::string SanitizeUtf8(const std::string& input);

private:
    void WorkerThread(
        std::wstring cmdLine,
        std::wstring workingDir,
        ProcessCallbacks callbacks
    );

    void ParseLine(const std::string& line, DownloadProgress& state, const ProcessCallbacks& callbacks, bool isCr);

    std::atomic<bool> running_{false};
    std::atomic<bool> abortRequested_{false};
    std::mutex handleMutex_;
    HANDLE jobHandle_ = nullptr;
    HANDLE procHandle_ = nullptr;
    HANDLE pipeRead_ = nullptr;
    DWORD processId_ = 0;
    std::thread worker_;
};

} // namespace rdlp
