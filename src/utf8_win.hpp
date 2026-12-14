#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <vector>
#include <filesystem>

namespace rdlp {

inline std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return L"";
    int needed = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), nullptr, 0);
    if (needed <= 0) return L"";
    std::wstring out(needed, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), out.data(), needed);
    return out;
}

inline std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) return "";
    int needed = WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return "";
    std::string out(needed, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), out.data(), needed, nullptr, nullptr);
    return out;
}

inline std::wstring GetExePathW() {
    std::wstring buf(MAX_PATH, L'\0');
    while (true) {
        DWORD len = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
        if (len == 0) return L"";
        if (len < buf.size() - 1) {
            buf.resize(len);
            return buf;
        }
        buf.resize(buf.size() * 2);
    }
}

inline std::wstring GetExeDirW() {
    std::filesystem::path p(GetExePathW());
    return p.parent_path().wstring();
}

inline bool FileExistsW(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

inline bool DirExistsW(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

// Exact Windows CommandLineToArgvW-compatible argument quoting.
inline std::wstring QuoteWinArgW(const std::wstring& arg) {
    if (arg.empty()) return L"\"\"";
    bool needsQuotes = false;
    for (wchar_t ch : arg) {
        if (ch == L' ' || ch == L'\t' || ch == L'\n' || ch == L'\v' || ch == L'"') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) return arg;

    std::wstring out;
    out.push_back(L'"');
    for (auto it = arg.begin(); ; ++it) {
        size_t numBackslashes = 0;
        while (it != arg.end() && *it == L'\\') {
            ++it;
            ++numBackslashes;
        }
        if (it == arg.end()) {
            out.append(numBackslashes * 2, L'\\');
            break;
        } else if (*it == L'"') {
            out.append(numBackslashes * 2 + 1, L'\\');
            out.push_back(L'"');
        } else {
            out.append(numBackslashes, L'\\');
            out.push_back(*it);
        }
    }
    out.push_back(L'"');
    return out;
}

inline std::wstring BuildCommandLineW(const std::wstring& exe, const std::vector<std::wstring>& args) {
    std::wstring cmd = QuoteWinArgW(exe);
    for (const auto& a : args) {
        cmd.push_back(L' ');
        cmd += QuoteWinArgW(a);
    }
    return cmd;
}

// Split custom flags string (shell-style quotes supported) into args.
inline std::vector<std::wstring> SplitArgsW(const std::wstring& input) {
    std::vector<std::wstring> result;
    std::wstring current;
    bool inQuotes = false;
    wchar_t quoteChar = 0;
    bool hasToken = false;

    for (size_t i = 0; i < input.size(); ++i) {
        wchar_t c = input[i];
        if (inQuotes) {
            if (c == quoteChar) {
                inQuotes = false;
            } else if (c == L'\\' && quoteChar == L'"' && i + 1 < input.size() && input[i + 1] == L'"') {
                current.push_back(L'"');
                ++i;
            } else {
                current.push_back(c);
            }
        } else {
            if (c == L'"' || c == L'\'') {
                inQuotes = true;
                quoteChar = c;
                hasToken = true;
            } else if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n') {
                if (hasToken) {
                    result.push_back(current);
                    current.clear();
                    hasToken = false;
                }
            } else {
                current.push_back(c);
                hasToken = true;
            }
        }
    }
    if (hasToken) {
        result.push_back(current);
    }
    return result;
}

} // namespace rdlp
