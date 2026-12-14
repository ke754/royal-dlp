#include "webview_host.hpp"
#include "utf8_win.hpp"

#include <atomic>
#include <filesystem>

namespace rdlp {

namespace {

constexpr IID kIidAgileObject = {
    0x94ea2b94, 0xe9cc, 0x49e0, {0xc0, 0xff, 0xee, 0x64, 0xca, 0x8f, 0x5b, 0x90}
};

template <typename BaseInterface, typename Arg1, typename Arg2, typename Fn>
class ComCallback final : public BaseInterface {
public:
    ComCallback(REFIID iid, Fn fn) : iid_(iid), fn_(std::move(fn)) {}
    ~ComCallback() = default;

    ULONG STDMETHODCALLTYPE AddRef() override {
        return static_cast<ULONG>(++refCount_);
    }

    ULONG STDMETHODCALLTYPE Release() override {
        ULONG c = static_cast<ULONG>(--refCount_);
        if (c == 0) delete this;
        return c;
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == iid_ || riid == kIidAgileObject) {
            *ppv = static_cast<BaseInterface*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE Invoke(Arg1 a1, Arg2 a2) override {
        return fn_(a1, a2);
    }

private:
    std::atomic<LONG> refCount_{1};
    IID iid_;
    Fn fn_;
};

template <typename BaseInterface, typename Arg1, typename Arg2, typename Fn>
BaseInterface* MakeCallback(REFIID iid, Fn&& fn) {
    return new ComCallback<BaseInterface, Arg1, Arg2, std::decay_t<Fn>>(iid, std::forward<Fn>(fn));
}

using CreateEnvFn = HRESULT(STDAPICALLTYPE*)(
    PCWSTR browserExecutableFolder,
    PCWSTR userDataFolder,
    ICoreWebView2EnvironmentOptions* environmentOptions,
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler* environmentCreatedHandler
);

} // namespace

WebViewHost::~WebViewHost() {
    Cleanup();
}

void WebViewHost::Cleanup() {
    ready_ = false;
    if (webview_ && webMessageToken_.value != 0) {
        webview_->remove_WebMessageReceived(webMessageToken_);
        webMessageToken_.value = 0;
    }
    if (controller_) {
        controller_->Close();
        controller_->Release();
        controller_ = nullptr;
    }
    if (webview_) {
        webview_->Release();
        webview_ = nullptr;
    }
    if (env_) {
        env_->Release();
        env_ = nullptr;
    }
    if (loaderModule_) {
        FreeLibrary(loaderModule_);
        loaderModule_ = nullptr;
    }
}

bool WebViewHost::Initialize(
    HWND hwnd,
    const std::wstring& webDir,
    const std::wstring& userDataDir,
    MessageHandler onMessage,
    ReadyHandler onReady
) {
    hwnd_ = hwnd;
    webDir_ = webDir;
    onMessage_ = std::move(onMessage);
    onReady_ = std::move(onReady);

    std::wstring exeDir = GetExeDirW();
    std::wstring loaderPaths[] = {
        (std::filesystem::path(exeDir) / L"WebView2Loader.dll").wstring(),
        (std::filesystem::path(exeDir) / L"third_party" / L"webview2" / L"WebView2Loader.dll").wstring(),
        L"WebView2Loader.dll"
    };

    for (const auto& lp : loaderPaths) {
        loaderModule_ = LoadLibraryW(lp.c_str());
        if (loaderModule_) break;
    }
    if (!loaderModule_) {
        return false;
    }

    auto createEnv = reinterpret_cast<CreateEnvFn>(
        reinterpret_cast<void*>(GetProcAddress(loaderModule_, "CreateCoreWebView2EnvironmentWithOptions"))
    );
    if (!createEnv) {
        return false;
    }

    auto* envHandler = MakeCallback<
        ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
        HRESULT,
        ICoreWebView2Environment*>(
        IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
        [this](HRESULT result, ICoreWebView2Environment* createdEnv) -> HRESULT {
            if (FAILED(result) || !createdEnv) {
                MessageBoxW(
                    hwnd_,
                    L"Failed to initialize WebView2 Environment. Please ensure Microsoft Edge WebView2 Runtime is installed.",
                    L"Royal dlp",
                    MB_ICONERROR
                );
                return result;
            }
            env_ = createdEnv;
            env_->AddRef();

            auto* ctrlHandler = MakeCallback<
                ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
                HRESULT,
                ICoreWebView2Controller*>(
                IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
                [this](HRESULT ctrlRes, ICoreWebView2Controller* controller) -> HRESULT {
                    if (FAILED(ctrlRes) || !controller) {
                        return ctrlRes;
                    }
                    controller_ = controller;
                    controller_->AddRef();

                    ICoreWebView2Controller2* ctrl2 = nullptr;
                    if (SUCCEEDED(controller_->QueryInterface(IID_ICoreWebView2Controller2, reinterpret_cast<void**>(&ctrl2))) && ctrl2) {
                        COREWEBVIEW2_COLOR bg{255, 11, 11, 12};
                        ctrl2->put_DefaultBackgroundColor(bg);
                        ctrl2->Release();
                    }

                    if (FAILED(controller_->get_CoreWebView2(&webview_)) || !webview_) {
                        return E_FAIL;
                    }

                    ICoreWebView2Settings* settings = nullptr;
                    if (SUCCEEDED(webview_->get_Settings(&settings)) && settings) {
                        settings->put_IsScriptEnabled(TRUE);
                        settings->put_IsWebMessageEnabled(TRUE);
                        settings->put_AreDefaultScriptDialogsEnabled(FALSE);
                        settings->put_IsStatusBarEnabled(FALSE);
                        settings->put_IsZoomControlEnabled(FALSE);
                        settings->put_AreDefaultContextMenusEnabled(FALSE);
                        settings->put_AreDevToolsEnabled(FALSE);
                        settings->Release();
                    }

                    ICoreWebView2_3* wv3 = nullptr;
                    if (SUCCEEDED(webview_->QueryInterface(IID_ICoreWebView2_3, reinterpret_cast<void**>(&wv3))) && wv3) {
                        wv3->SetVirtualHostNameToFolderMapping(
                            L"royaldlp.local",
                            webDir_.c_str(),
                            COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW
                        );
                        wv3->Release();
                    }

                    auto* msgHandler = MakeCallback<
                        ICoreWebView2WebMessageReceivedEventHandler,
                        ICoreWebView2*,
                        ICoreWebView2WebMessageReceivedEventArgs*>(
                        IID_ICoreWebView2WebMessageReceivedEventHandler,
                        [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                            LPWSTR rawJson = nullptr;
                            if (SUCCEEDED(args->get_WebMessageAsJson(&rawJson)) && rawJson) {
                                std::string utf8 = WideToUtf8(rawJson);
                                CoTaskMemFree(rawJson);
                                if (onMessage_) onMessage_(utf8);
                            }
                            return S_OK;
                        }
                    );
                    webview_->add_WebMessageReceived(msgHandler, &webMessageToken_);
                    msgHandler->Release();

                    RECT rc{};
                    GetClientRect(hwnd_, &rc);
                    controller_->put_Bounds(rc);
                    controller_->put_IsVisible(TRUE);

                    ready_ = true;
                    webview_->Navigate(L"https://royaldlp.local/index.html");

                    if (onReady_) onReady_();
                    return S_OK;
                }
            );

            HRESULT hr = env_->CreateCoreWebView2Controller(hwnd_, ctrlHandler);
            ctrlHandler->Release();
            return hr;
        }
    );

    HRESULT hr = createEnv(nullptr, userDataDir.c_str(), nullptr, envHandler);
    envHandler->Release();
    return SUCCEEDED(hr);
}

void WebViewHost::Resize(const RECT& bounds) {
    if (controller_) {
        controller_->put_Bounds(bounds);
    }
}

void WebViewHost::SetVisible(bool visible) {
    if (controller_) {
        controller_->put_IsVisible(visible ? TRUE : FALSE);
    }
}

void WebViewHost::PostJsonMessage(const std::string& jsonUtf8) {
    if (!webview_ || !ready_) return;
    std::wstring w = Utf8ToWide(jsonUtf8);
    webview_->PostWebMessageAsJson(w.c_str());
}

} // namespace rdlp
