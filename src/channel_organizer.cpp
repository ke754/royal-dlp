#include "channel_organizer.hpp"
#include "process_runner.hpp"
#include "utf8_win.hpp"
#include <windows.h>
#include <winhttp.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlobj.h>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace rdlp {
namespace fs = std::filesystem;
namespace {
std::string LowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool AvatarHost(const std::wstring& input) {
    std::wstring host = input;
    std::transform(host.begin(), host.end(), host.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    for (const auto& domain : {std::wstring(L"googleusercontent.com"), std::wstring(L"ggpht.com"), std::wstring(L"ytimg.com")}) {
        if (host == domain || (host.size() > domain.size() &&
            host.compare(host.size() - domain.size(), domain.size(), domain) == 0 &&
            host[host.size() - domain.size() - 1] == L'.')) return true;
    }
    return false;
}

std::vector<unsigned char> DownloadAvatar(const std::string& url, const std::atomic<bool>& cancelled) {
    std::vector<unsigned char> bytes;
    auto wide = Utf8ToWide(url);
    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS ||
        parts.nPort != INTERNET_DEFAULT_HTTPS_PORT) return bytes;
    std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    if (!AvatarHost(host)) return bytes;
    std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
    if (parts.dwExtraInfoLength) path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
    HINTERNET session = WinHttpOpen(L"RoyalDlp/2.1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return bytes;
    WinHttpSetTimeouts(session, 5000, 5000, 5000, 5000);
    HINTERNET connection = WinHttpConnect(session, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
    if (request) {
        DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));
        if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(request, nullptr)) {
            DWORD status = 0, length = sizeof(status);
            WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX, &status, &length, WINHTTP_NO_HEADER_INDEX);
            if (status == 200) {
                unsigned char buffer[8192];
                DWORD read = 0;
                while (!cancelled.load() && bytes.size() <= 4 * 1024 * 1024 &&
                       WinHttpReadData(request, buffer, sizeof(buffer), &read) && read) {
                    bytes.insert(bytes.end(), buffer, buffer + read);
                }
                if (bytes.size() > 4 * 1024 * 1024 || cancelled.load()) bytes.clear();
            }
        }
        WinHttpCloseHandle(request);
    }
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    return bytes;
}

bool WriteIcon(const std::vector<unsigned char>& image, const fs::path& target) {
    if (image.empty()) return false;
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, nullptr) != Gdiplus::Ok) return false;
    bool ok = false;
    {
        HGLOBAL input = GlobalAlloc(GMEM_MOVEABLE, image.size());
        void* memory = input ? GlobalLock(input) : nullptr;
        if (memory) { std::memcpy(memory, image.data(), image.size()); GlobalUnlock(input); }
        IStream* stream = nullptr;
        if (memory && SUCCEEDED(CreateStreamOnHGlobal(input, TRUE, &stream))) {
            {
                Gdiplus::Bitmap source(stream);
                if (source.GetLastStatus() == Gdiplus::Ok && source.GetWidth() && source.GetHeight()) {
                    Gdiplus::Bitmap scaled(256, 256, PixelFormat32bppARGB);
                    {
                        Gdiplus::Graphics graphics(&scaled);
                        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                        graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
                        graphics.DrawImage(&source, 0, 0, 256, 256);
                    }
                    CLSID png{};
                    CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
                    IStream* output = nullptr;
                    if (SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &output))) {
                        if (scaled.Save(output, &png, nullptr) == Gdiplus::Ok) {
                            STATSTG stat{};
                            HGLOBAL packed = nullptr;
                            if (SUCCEEDED(output->Stat(&stat, STATFLAG_NONAME)) &&
                                stat.cbSize.QuadPart > 0 && stat.cbSize.QuadPart < 4 * 1024 * 1024 &&
                                SUCCEEDED(GetHGlobalFromStream(output, &packed))) {
                                void* pngData = GlobalLock(packed);
                                if (pngData) {
                                    std::ofstream file(target, std::ios::binary | std::ios::trunc);
                                    uint16_t header[] = {0, 1, 1};
                                    unsigned char entry[] = {0, 0, 0, 0, 1, 0, 32, 0};
                                    uint32_t size = static_cast<uint32_t>(stat.cbSize.QuadPart), offset = 22;
                                    file.write(reinterpret_cast<char*>(header), sizeof(header));
                                    file.write(reinterpret_cast<char*>(entry), sizeof(entry));
                                    file.write(reinterpret_cast<char*>(&size), 4);
                                    file.write(reinterpret_cast<char*>(&offset), 4);
                                    file.write(static_cast<char*>(pngData), size);
                                    file.close();
                                    ok = static_cast<bool>(file);
                                    GlobalUnlock(packed);
                                }
                            }
                        }
                        output->Release();
                    }
                }
            }
            stream->Release();
        } else if (input) GlobalFree(input);
    }
    Gdiplus::GdiplusShutdown(token);
    return ok;
}

std::wstring SafeFolder(std::wstring name) {
    for (auto& c : name) if (c < 32 || std::wstring(L"<>:\"/\\|?*").find(c) != std::wstring::npos) c = L'_';
    while (!name.empty() && (name.back() == L'.' || name.back() == L' ')) name.pop_back();
    if (name.size() > 100) name.resize(100);
    if (name.empty() || name == L"." || name == L"..") name = L"Channel";
    auto stem = name.substr(0, name.find(L'.'));
    std::transform(stem.begin(), stem.end(), stem.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towupper(c)); });
    if (stem == L"CON" || stem == L"PRN" || stem == L"AUX" || stem == L"NUL" ||
        (stem.size() == 4 && (stem.substr(0, 3) == L"COM" || stem.substr(0, 3) == L"LPT") &&
         stem[3] >= L'1' && stem[3] <= L'9')) name.insert(name.begin(), L'_');
    return name;
}

bool SetFolderIcon(const fs::path& folder, const std::vector<unsigned char>& avatar) {
    auto icon = folder / L"channel.ico";
    auto temp = folder / L"channel-new.ico";
    if (!WriteIcon(avatar, temp)) { std::error_code ec; fs::remove(temp, ec); return false; }
    if (GetFileAttributesW(icon.c_str()) != INVALID_FILE_ATTRIBUTES)
        SetFileAttributesW(icon.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (!MoveFileExW(temp.c_str(), icon.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        std::error_code ec; fs::remove(temp, ec); return false;
    }
    auto ini = folder / L"desktop.ini";
    SetFileAttributesW(ini.c_str(), FILE_ATTRIBUTE_NORMAL);
    std::ofstream out(ini, std::ios::binary | std::ios::trunc);
    const wchar_t content[] = L"\xFEFF[.ShellClassInfo]\r\nIconResource=channel.ico,0\r\n";
    out.write(reinterpret_cast<const char*>(content), sizeof(content) - sizeof(wchar_t));
    out.close();
    if (!out) return false;
    SetFileAttributesW(ini.c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
    SetFileAttributesW(icon.c_str(), FILE_ATTRIBUTE_HIDDEN);
    auto attrs = GetFileAttributesW(folder.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES) SetFileAttributesW(folder.c_str(), attrs | FILE_ATTRIBUTE_READONLY);
    SHChangeNotify(SHCNE_UPDATEITEM, SHCNF_PATHW, folder.c_str(), nullptr);
    return true;
}
} // namespace

std::string YouTubeChannelBase(const std::string& url) {
    auto scheme = url.find("://");
    if (scheme == std::string::npos || (LowerAscii(url.substr(0, scheme)) != "https" &&
        LowerAscii(url.substr(0, scheme)) != "http")) return {};
    auto start = url.find('/', scheme + 3);
    if (start == std::string::npos) return {};
    auto host = LowerAscii(url.substr(scheme + 3, start - scheme - 3));
    if (host != "youtube.com" && host != "www.youtube.com" && host != "m.youtube.com") return {};
    auto end = url.find_first_of("?#", start);
    auto path = url.substr(start + 1, end == std::string::npos ? end : end - start - 1);
    while (!path.empty() && path.back() == '/') path.pop_back();
    std::vector<std::string> parts;
    std::istringstream input(path);
    std::string part;
    while (std::getline(input, part, '/')) parts.push_back(part);
    size_t base = 0;
    if (!parts.empty() && parts[0].size() > 1 && parts[0][0] == '@') base = 1;
    else if (parts.size() >= 2 && (parts[0] == "channel" || parts[0] == "c" || parts[0] == "user") &&
             !parts[1].empty()) base = 2;
    if (!base || parts.size() > base + 1) return {};
    if (parts.size() == base + 1 && parts[base] != "videos" && parts[base] != "shorts" &&
        parts[base] != "playlists" && parts[base] != "streams" && parts[base] != "featured") return {};
    std::string result = "https://www.youtube.com";
    for (size_t i = 0; i < base; ++i) result += "/" + parts[i];
    return result;
}

std::wstring ChannelSectionFolder(const std::string& section) {
    if (section == "videos") return L"الفيديوهات الطويلة";
    if (section == "shorts") return L"الشورتز";
    if (section == "playlists") return L"قوائم التشغيل";
    return {};
}

nlohmann::json PrepareChannel(const std::string& url, const std::string& root,
    const AppConfig& config, const std::string& ytdlp, const std::atomic<bool>& cancelled) {
    auto base = YouTubeChannelBase(url);
    if (base.empty() || root.empty()) throw std::runtime_error("Invalid channel or destination");
    std::vector<std::wstring> args = {L"--ignore-config", L"--flat-playlist", L"--dump-single-json",
        L"--playlist-end", L"1", L"--skip-download", L"--no-warnings"};
    if (config.cookieSource == "file" && !config.cookiesFile.empty()) {
        args.push_back(L"--cookies"); args.push_back(Utf8ToWide(config.cookiesFile));
    } else if (config.cookieSource == "browser") {
        args.push_back(L"--cookies-from-browser"); args.push_back(Utf8ToWide(config.cookieBrowser));
    }
    args.push_back(Utf8ToWide(base));
    std::string output;
    if (!ProcessRunner::RunQuickCapture(Utf8ToWide(ytdlp), args, output, 45000, &cancelled))
        throw std::runtime_error("Could not read channel metadata");
    auto info = nlohmann::json::parse(output);
    auto id = info.value("channel_id", std::string{});
    auto name = info.value("channel", std::string{});
    if (name.empty()) name = info.value("uploader", std::string{});
    if (id.size() != 24 || id.substr(0, 2) != "UC" || name.empty())
        throw std::runtime_error("Channel identity is unavailable");
    if (cancelled.load()) throw std::runtime_error("Cancelled");
    auto folderName = SafeFolder(Utf8ToWide(name));
    auto folder = fs::path(Utf8ToWide(root)) / folderName;
    std::error_code ec;
    const auto initialName = folderName;
    for (unsigned attempt = 0; fs::exists(folder, ec) && !fs::is_empty(folder, ec); ++attempt) {
        std::ifstream marker(folder / L".royal-channel-id", std::ios::binary);
        std::string existing((std::istreambuf_iterator<char>(marker)), std::istreambuf_iterator<char>());
        if (existing == id) break;
        if (attempt >= 100) throw std::runtime_error("Cannot choose a channel folder");
        folderName = initialName + L" [" + Utf8ToWide(id) + L"]";
        if (attempt) folderName += L" " + std::to_wstring(attempt + 1);
        folder = fs::path(Utf8ToWide(root)) / folderName;
    }
    fs::create_directories(folder, ec);
    if (ec) throw std::runtime_error("Cannot create channel folder");
    for (const auto& section : {"videos", "shorts", "playlists"}) {
        fs::create_directories(folder / ChannelSectionFolder(section), ec);
        if (ec) throw std::runtime_error("Cannot create channel sections");
    }
    auto markerPath = folder / L".royal-channel-id";
    if (!fs::exists(markerPath, ec)) {
        std::ofstream marker(markerPath, std::ios::binary | std::ios::trunc);
        marker << id; marker.close();
    }
    SetFileAttributesW(markerPath.c_str(), FILE_ATTRIBUTE_HIDDEN);
    std::vector<std::string> avatars;
    if (info.contains("thumbnails") && info["thumbnails"].is_array()) {
        for (const auto& thumb : info["thumbnails"]) {
            if (thumb.is_object() && thumb.value("id", std::string{}).find("avatar") != std::string::npos &&
                thumb.contains("url") && thumb["url"].is_string()) {
                avatars.push_back(thumb["url"].get<std::string>());
            }
        }
    }
    bool icon = false;
    for (auto it = avatars.rbegin(); it != avatars.rend() && !cancelled.load(); ++it) {
        if (SetFolderIcon(folder, DownloadAvatar(*it, cancelled))) { icon = true; break; }
    }
    if (!icon && fs::exists(folder / L"channel.ico", ec) && fs::exists(folder / L"desktop.ini", ec)) icon = true;
    return {{"folder", WideToUtf8(folderName)}, {"name", name}, {"id", id}, {"icon", icon}};
}
} // namespace rdlp
