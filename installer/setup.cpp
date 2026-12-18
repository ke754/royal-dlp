#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {
struct PayloadReader {
    const unsigned char* p;
    size_t left;
    bool Read(void* out, size_t n) {
        if (n > left) return false;
        std::memcpy(out, p, n);
        p += n;
        left -= n;
        return true;
    }
};

bool SafeName(const std::string& name) {
    if (name.empty() || name.size() > 120 || name == "." || name == "..") return false;
    for (unsigned char c : name) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.')) return false;
    }
    return true;
}

int Install(HINSTANCE instance) {
    HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(102), MAKEINTRESOURCEW(10));
    if (!resource) return 1;
    HGLOBAL loaded = LoadResource(instance, resource);
    auto data = static_cast<const unsigned char*>(LockResource(loaded));
    if (!data) return 1;
    PayloadReader reader{data, SizeofResource(instance, resource)};
    char magic[4];
    uint32_t count = 0;
    if (!reader.Read(magic, 4) || std::memcmp(magic, "RDL1", 4) ||
        !reader.Read(&count, 4) || count == 0 || count > 64) return 1;

    wchar_t temp[MAX_PATH + 1]{};
    if (!GetTempPathW(MAX_PATH, temp)) return 1;
    std::wstring dir;
    for (unsigned i = 0; i < 100; ++i) {
        dir = std::wstring(temp) + L"RoyalDlpSetup-" + std::to_wstring(GetCurrentProcessId()) +
              L"-" + std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(i);
        if (CreateDirectoryW(dir.c_str(), nullptr)) break;
        dir.clear();
    }
    if (dir.empty()) return 1;
    std::vector<std::wstring> files;
    int result = 1;
    bool extracted = true;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t nameSize = 0;
        uint64_t size = 0;
        if (!reader.Read(&nameSize, 4) || nameSize == 0 || nameSize > 120) { extracted = false; break; }
        std::string name(nameSize, '\0');
        if (!reader.Read(name.data(), nameSize) || !SafeName(name) ||
            !reader.Read(&size, 8) || size > reader.left || size > MAXDWORD) { extracted = false; break; }
        std::wstring path = dir + L"\\" + std::wstring(name.begin(), name.end());
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) { extracted = false; break; }
        files.push_back(path);
        DWORD written = 0;
        bool ok = WriteFile(file, reader.p, static_cast<DWORD>(size), &written, nullptr) && written == size;
        CloseHandle(file);
        if (!ok) { extracted = false; break; }
        reader.p += size;
        reader.left -= static_cast<size_t>(size);
    }
    if (extracted) {
        wchar_t windows[MAX_PATH + 1]{};
        if (GetWindowsDirectoryW(windows, MAX_PATH)) {
            std::wstring exe = std::wstring(windows) + L"\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
            std::wstring cmd = L"\"" + exe + L"\" -STA -NoLogo -NoProfile -ExecutionPolicy Bypass -File \"" +
                               dir + L"\\Install-RoyalDlp.ps1\"";
            STARTUPINFOW si{};
            si.cb = sizeof(si);
            PROCESS_INFORMATION pi{};
            if (CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                               nullptr, dir.c_str(), &si, &pi)) {
                WaitForSingleObject(pi.hProcess, INFINITE);
                DWORD code = 1;
                GetExitCodeProcess(pi.hProcess, &code);
                result = static_cast<int>(code);
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
        }
    }
    for (const auto& file : files) DeleteFileW(file.c_str());
    RemoveDirectoryW(dir.c_str());
    return result;
}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    int result = Install(instance);
    if (result != 0) MessageBoxW(nullptr, L"Setup could not complete. Please run the installer again.",
                                L"Royal dlp Setup", MB_OK | MB_ICONERROR);
    return result;
}
