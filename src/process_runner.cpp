#include "process_runner.hpp"
#include "utf8_win.hpp"

#include <algorithm>
#include <cctype>
#include <regex>

namespace rdlp {

namespace {

std::wstring BuildUtf8ChildEnvironment() {
    LPWCH rawEnv = GetEnvironmentStringsW();
    std::vector<std::wstring> entries;
    bool hasPyIo = false;
    bool hasPyUtf8 = false;

    if (rawEnv) {
        const wchar_t* p = rawEnv;
        while (*p) {
            std::wstring entry(p);
            size_t eq = entry.find(L'=');
            if (eq != std::wstring::npos && eq > 0) {
                std::wstring key = entry.substr(0, eq);
                if (_wcsicmp(key.c_str(), L"PYTHONIOENCODING") == 0) {
                    entries.push_back(L"PYTHONIOENCODING=utf-8");
                    hasPyIo = true;
                } else if (_wcsicmp(key.c_str(), L"PYTHONUTF8") == 0) {
                    entries.push_back(L"PYTHONUTF8=1");
                    hasPyUtf8 = true;
                } else {
                    entries.push_back(std::move(entry));
                }
            } else {
                entries.push_back(std::move(entry));
            }
            p += wcslen(p) + 1;
        }
        FreeEnvironmentStringsW(rawEnv);
    }

    if (!hasPyIo) entries.push_back(L"PYTHONIOENCODING=utf-8");
    if (!hasPyUtf8) entries.push_back(L"PYTHONUTF8=1");

    std::wstring block;
    for (const auto& e : entries) {
        block += e;
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    return block;
}

std::string TrimStr(const std::string& s) {
    size_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
    size_t e = s.size();
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
    return s.substr(b, e - b);
}

bool IsValidUtf8(const std::string& s) {
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        size_t extra = 0;
        if (c <= 0x7F) {
            extra = 0;
        } else if ((c & 0xE0) == 0xC0) {
            if (c < 0xC2) return false;
            extra = 1;
        } else if ((c & 0xF0) == 0xE0) {
            extra = 2;
        } else if ((c & 0xF8) == 0xF0) {
            if (c > 0xF4) return false;
            extra = 3;
        } else {
            return false;
        }
        if (i + extra >= s.size()) return false;
        for (size_t j = 1; j <= extra; ++j) {
            unsigned char cc = static_cast<unsigned char>(s[i + j]);
            if ((cc & 0xC0) != 0x80) return false;
        }
        i += extra + 1;
    }
    return true;
}

} // namespace

std::string ProcessRunner::SanitizeUtf8(const std::string& input) {
    if (input.empty() || IsValidUtf8(input)) return input;
    // Fallback: interpret as current Windows ANSI code page and convert to UTF-8.
    int wlen = MultiByteToWideChar(CP_ACP, 0, input.data(), (int)input.size(), nullptr, 0);
    if (wlen > 0) {
        std::wstring w(wlen, L'\0');
        MultiByteToWideChar(CP_ACP, 0, input.data(), (int)input.size(), w.data(), wlen);
        return WideToUtf8(w);
    }
    std::string out;
    out.reserve(input.size());
    for (unsigned char c : input) {
        out.push_back(c < 0x80 ? static_cast<char>(c) : '?');
    }
    return out;
}

ProcessRunner::~ProcessRunner() {
    Abort();
    Wait();
}

void ProcessRunner::Wait() {
    if (worker_.joinable()) {
        worker_.join();
    }
}

bool ProcessRunner::Start(
    const std::wstring& exePath,
    const std::vector<std::wstring>& args,
    const std::wstring& workingDir,
    ProcessCallbacks callbacks
) {
    if (running_.load()) return false;
    Wait();

    abortRequested_.store(false);
    running_.store(true);

    std::wstring cmdLine = BuildCommandLineW(exePath, args);
    worker_ = std::thread(&ProcessRunner::WorkerThread, this, std::move(cmdLine), workingDir, std::move(callbacks));
    return true;
}

void ProcessRunner::Abort() {
    abortRequested_.store(true);
    std::lock_guard<std::mutex> lock(handleMutex_);

    // Ask yt-dlp to stop cleanly first. Its console handler closes download
    // files and leaves resumable .part / .ytdl state behind. If signaling is
    // unavailable, fall back to the job termination path.
    bool signaled = false;
    if (processId_ != 0 && AttachConsole(processId_)) {
        SetConsoleCtrlHandler(nullptr, TRUE);
        signaled = GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, processId_) != FALSE;
        FreeConsole();
        SetConsoleCtrlHandler(nullptr, FALSE);
    }

    const bool stoppedCleanly = signaled && procHandle_ &&
        WaitForSingleObject(procHandle_, 2000) == WAIT_OBJECT_0;
    if (!stoppedCleanly) {
        if (jobHandle_) {
            TerminateJobObject(jobHandle_, 1);
        } else if (procHandle_) {
            TerminateProcess(procHandle_, 1);
        }
        if (pipeRead_) CancelIoEx(pipeRead_, nullptr);
    }
}

void ProcessRunner::WorkerThread(
    std::wstring cmdLine,
    std::wstring workingDir,
    ProcessCallbacks callbacks
) {
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 65536)) {
        running_.store(false);
        if (callbacks.onFinished) callbacks.onFinished(1, false, "error");
        return;
    }
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
        jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = nullptr;

    PROCESS_INFORMATION pi{};
    std::wstring envBlock = BuildUtf8ChildEnvironment();

    const wchar_t* cwdPtr = (!workingDir.empty() && DirExistsW(workingDir)) ? workingDir.c_str() : nullptr;

    BOOL created = CreateProcessW(
        nullptr,
        cmdLine.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NEW_PROCESS_GROUP | CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED,
        envBlock.data(),
        cwdPtr,
        &si,
        &pi
    );

    CloseHandle(writePipe);

    if (!created) {
        DWORD err = GetLastError();
        CloseHandle(readPipe);
        if (job) CloseHandle(job);
        running_.store(false);
        if (callbacks.onOutput) {
            callbacks.onOutput("ERROR: Failed to launch executable (Win32 error " + std::to_string(err) + ")", false);
        }
        if (callbacks.onFinished) callbacks.onFinished(err, false, "error");
        return;
    }

    if (job && !AssignProcessToJobObject(job, pi.hProcess)) {
        CloseHandle(job);
        job = nullptr;
    }

    {
        // Publish the process handles and resume it under the same lock used by
        // Abort(). Otherwise an abort between CreateProcess and ResumeThread
        // can be lost and the download continues after the user pressed Stop.
        std::lock_guard<std::mutex> lock(handleMutex_);
        jobHandle_ = job;
        procHandle_ = pi.hProcess;
        pipeRead_ = readPipe;
        processId_ = pi.dwProcessId;
        if (abortRequested_.load()) {
            if (jobHandle_) TerminateJobObject(jobHandle_, 1);
            else TerminateProcess(procHandle_, 1);
        } else {
            ResumeThread(pi.hThread);
        }
    }

    CloseHandle(pi.hThread);

    DownloadProgress progressState;
    progressState.phase = "initializing";
    if (callbacks.onProgress) callbacks.onProgress(progressState);

    std::string pending;
    char buffer[4096];
    DWORD bytesRead = 0;

    while (ReadFile(readPipe, buffer, sizeof(buffer), &bytesRead, nullptr) && bytesRead > 0) {
        for (DWORD i = 0; i < bytesRead; ++i) {
            char ch = buffer[i];
            if (ch == '\n' || ch == '\r') {
                if (!pending.empty()) {
                    bool isCr = (ch == '\r');
                    std::string clean = SanitizeUtf8(TrimStr(pending));
                    pending.clear();
                    if (!clean.empty()) {
                        ParseLine(clean, progressState, callbacks, isCr);
                    }
                }
            } else {
                pending.push_back(ch);
            }
        }
    }

    if (!pending.empty()) {
        std::string clean = SanitizeUtf8(TrimStr(pending));
        if (!clean.empty()) {
            ParseLine(clean, progressState, callbacks, false);
        }
    }

    WaitForSingleObject(pi.hProcess, 5000);
    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    {
        std::lock_guard<std::mutex> lock(handleMutex_);
        pipeRead_ = nullptr;
        procHandle_ = nullptr;
        jobHandle_ = nullptr;
        processId_ = 0;
    }

    CloseHandle(readPipe);
    CloseHandle(pi.hProcess);
    if (job) CloseHandle(job);

    bool aborted = abortRequested_.load();
    std::string finalPhase = aborted ? "aborted" : (exitCode == 0 ? "completed" : "error");
    if (!aborted && exitCode == 0) {
        progressState.percent = 100.0;
        progressState.phase = "completed";
        if (callbacks.onProgress) callbacks.onProgress(progressState);
    }

    running_.store(false);
    if (callbacks.onFinished) {
        callbacks.onFinished(exitCode, aborted, finalPhase);
    }
}

void ProcessRunner::ParseLine(
    const std::string& line,
    DownloadProgress& state,
    const ProcessCallbacks& callbacks,
    bool isCr
) {
    static const std::regex kProgressRe(
        R"(\[download\]\s+([0-9]+(?:\.[0-9]+)?)%\s+of\s+(?:~\s*)?([^\s]+)(?:\s+at\s+([^\s]+))?(?:\s+ETA\s+([^\s]+))?)"
    );
    static const std::regex kDoneRe(
        R"(\[download\]\s+100(?:\.0)?%\s+of\s+([^\s]+)\s+in\s+([^\s]+)(?:\s+at\s+([^\s]+))?)"
    );
    static const std::regex kItemRe(
        R"(\[download\]\s+Downloading item\s+(\d+)\s+of\s+(\d+))"
    );

    bool isProgressLine = false;
    std::smatch m;

    if (std::regex_search(line, m, kProgressRe)) {
        isProgressLine = true;
        try {
            state.percent = std::stod(m[1].str());
        } catch (...) {}
        state.sizeStr = m[2].str();
        state.speedStr = m[3].matched ? m[3].str() : "";
        state.etaStr = m[4].matched ? m[4].str() : "";
        state.phase = "downloading";
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (std::regex_search(line, m, kDoneRe)) {
        isProgressLine = false;
        state.percent = 100.0;
        state.sizeStr = m[1].str();
        state.speedStr = m[3].matched ? m[3].str() : "";
        state.etaStr = "00:00";
        state.phase = "downloading";
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (std::regex_search(line, m, kItemRe)) {
        try {
            state.itemIndex = std::stoi(m[1].str());
            state.itemTotal = std::stoi(m[2].str());
        } catch (...) {}
        state.percent = 0.0;
        state.phase = "downloading";
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (line.find("[ExtractAudio]") != std::string::npos) {
        state.phase = "extracting";
        auto pos = line.find("Destination: ");
        if (pos != std::string::npos) state.destination = line.substr(pos + 13);
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (line.find("[Merger]") != std::string::npos) {
        state.phase = "merging";
        auto pos = line.find("Merging formats into ");
        if (pos != std::string::npos) state.destination = line.substr(pos + 21);
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (line.find("[ffmpeg]") != std::string::npos || line.find("[Metadata]") != std::string::npos || line.find("[EmbedThumbnail]") != std::string::npos) {
        state.phase = "postprocessing";
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (line.find("[download] Destination: ") != std::string::npos) {
        state.destination = line.substr(line.find("Destination: ") + 13);
        state.phase = "downloading";
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (line.find("has already been downloaded") != std::string::npos) {
        state.percent = 100.0;
        state.phase = "completed";
        if (callbacks.onProgress) callbacks.onProgress(state);
    } else if (line.rfind("ERROR:", 0) == 0) {
        state.phase = "error";
        if (callbacks.onProgress) callbacks.onProgress(state);
    }

    if (callbacks.onOutput) {
        callbacks.onOutput(line, isProgressLine && isCr);
    }
}

bool ProcessRunner::RunQuickCapture(
    const std::wstring& exePath,
    const std::vector<std::wstring>& args,
    std::string& outStdout,
    DWORD timeoutMs,
    const std::atomic<bool>* cancelled
) {
    outStdout.clear();
    if (!FileExistsW(exePath)) return false;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 16384)) return false;
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;

    PROCESS_INFORMATION pi{};
    std::wstring cmdLine = BuildCommandLineW(exePath, args);
    std::wstring envBlock = BuildUtf8ChildEnvironment();

    BOOL ok = CreateProcessW(
        nullptr,
        cmdLine.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
        envBlock.data(),
        nullptr,
        &si,
        &pi
    );

    CloseHandle(writePipe);
    if (!ok) {
        CloseHandle(readPipe);
        return false;
    }

    // Drain while the process runs so a full pipe cannot deadlock it. Reading
    // after closing the pipe used to race the reader and truncate JSON output.
    std::string raw;
    const ULONGLONG deadline = GetTickCount64() + timeoutMs;
    bool timedOut = false;
    while (true) {
        if (cancelled && cancelled->load()) { timedOut = true; break; }
        DWORD available = 0;
        if (PeekNamedPipe(readPipe, nullptr, 0, nullptr, &available, nullptr) && available) {
            char buf[4096];
            DWORD n = 0;
            if (!ReadFile(readPipe, buf, std::min<DWORD>(available, sizeof(buf)), &n, nullptr) || !n) break;
            raw.append(buf, n);
            if (raw.size() > 2 * 1024 * 1024) { timedOut = true; break; }
            continue;
        }
        if (WaitForSingleObject(pi.hProcess, 0) == WAIT_OBJECT_0) {
            if (PeekNamedPipe(readPipe, nullptr, 0, nullptr, &available, nullptr) && available) continue;
            break;
        }
        if (GetTickCount64() >= deadline) { timedOut = true; break; }
        Sleep(10);
    }
    if (timedOut) {
        TerminateProcess(pi.hProcess, 1);
        WaitForSingleObject(pi.hProcess, 1000);
    }
    CloseHandle(readPipe);

    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    outStdout = SanitizeUtf8(raw);
    return !timedOut && exitCode == 0;
}

} // namespace rdlp
