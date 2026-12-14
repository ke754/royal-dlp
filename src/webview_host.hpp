#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <unknwn.h>
#include "third_party/webview2/WebView2.h"

#include <functional>
#include <string>

namespace rdlp {

class WebViewHost {
public:
    using MessageHandler = std::function<void(const std::string& jsonUtf8)>;
    using ReadyHandler = std::function<void()>;

    WebViewHost() = default;
    ~WebViewHost();

    WebViewHost(const WebViewHost&) = delete;
    WebViewHost& operator=(const WebViewHost&) = delete;

    bool Initialize(
        HWND hwnd,
        const std::wstring& webDir,
        const std::wstring& userDataDir,
        MessageHandler onMessage,
        ReadyHandler onReady
    );

    void Resize(const RECT& bounds);
    void PostJsonMessage(const std::string& jsonUtf8);
    void SetVisible(bool visible);
    void Cleanup();

private:
    HWND hwnd_ = nullptr;
    HMODULE loaderModule_ = nullptr;
    ICoreWebView2Environment* env_ = nullptr;
    ICoreWebView2Controller* controller_ = nullptr;
    ICoreWebView2* webview_ = nullptr;
    EventRegistrationToken webMessageToken_{};
    MessageHandler onMessage_;
    ReadyHandler onReady_;
    std::wstring webDir_;
    bool ready_ = false;
};

} // namespace rdlp
