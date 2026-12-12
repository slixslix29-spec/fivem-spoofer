#include <windows.h>
#include <wrl/client.h>
#include <WebView2.h>
#include <string>
#include <sstream>
#include "spoof.h"
#include "cleaner.h"
#include "unlink.h"

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "advapi32.lib")

using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;

static HWND g_hwnd = nullptr;
static ComPtr<ICoreWebView2Controller> g_ctrl;
static ComPtr<ICoreWebView2> g_wv;

static bool IsElevated() {
    BOOL elevated = FALSE;
    HANDLE token;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION elev{};
        DWORD size;
        if (GetTokenInformation(token, TokenElevation, &elev, sizeof(elev), &size))
            elevated = elev.TokenIsElevated;
        CloseHandle(token);
    }
    return elevated;
}

static void SendToUI(const std::wstring& json) {
    if (g_wv) g_wv->PostWebMessageAsJson(json.c_str());
}

static void HandleMessage(const std::wstring& msg) {
    if (msg == L"\"minimize\"") { ShowWindow(g_hwnd, SW_MINIMIZE); return; }
    if (msg == L"\"maximize\"") {
        WINDOWPLACEMENT wp{}; wp.length = sizeof(wp);
        GetWindowPlacement(g_hwnd, &wp);
        ShowWindow(g_hwnd, wp.showCmd == SW_MAXIMIZE ? SW_RESTORE : SW_MAXIMIZE);
        return;
    }
    if (msg == L"\"close\"") { DestroyWindow(g_hwnd); return; }
    if (msg == L"\"drag\"") {
        ReleaseCapture();
        SendMessageW(g_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        return;
    }

    if (msg.find(L"\"spoof\"") != std::wstring::npos) {
        int mask = static_cast<int>(Spoof::Component::ALL);
        auto result = Spoof::SpoofComponents(mask, [](const wchar_t* step, int pct) {
            std::wostringstream ss;
            ss << L"{\"type\":\"progress\",\"step\":\"" << step
               << L"\",\"pct\":" << pct << L"}";
            SendToUI(ss.str());
        });
        std::wostringstream ss;
        ss << L"{\"type\":\"spoof_result\","
           << L"\"mac\":" << (result.mac ? L"true" : L"false") << L","
           << L"\"cpu\":" << (result.cpu ? L"true" : L"false") << L","
           << L"\"disk\":" << (result.disk ? L"true" : L"false") << L","
           << L"\"gpu\":" << (result.gpu ? L"true" : L"false") << L","
           << L"\"bios\":" << (result.bios ? L"true" : L"false") << L"}";
        SendToUI(ss.str());
        return;
    }

    if (msg.find(L"\"clean\"") != std::wstring::npos) {
        bool ok = Cleaner::CleanAll();
        std::wostringstream ss;
        ss << L"{\"type\":\"clean_result\",\"ok\":" << (ok ? L"true" : L"false") << L"}";
        SendToUI(ss.str());
        return;
    }

    if (msg.find(L"\"unlink\"") != std::wstring::npos) {
        bool ok = Unlink::DoAll();
        std::wostringstream ss;
        ss << L"{\"type\":\"unlink_result\",\"ok\":" << (ok ? L"true" : L"false") << L"}";
        SendToUI(ss.str());
        return;
    }

    if (msg.find(L"\"restore\"") != std::wstring::npos) {
        auto result = Spoof::RestoreAll([](const wchar_t* step, int pct) {
            std::wostringstream ss;
            ss << L"{\"type\":\"progress\",\"step\":\"" << step
               << L"\",\"pct\":" << pct << L"}";
            SendToUI(ss.str());
        });
        SendToUI(L"{\"type\":\"restore_result\",\"ok\":true}");
        return;
    }

    if (msg.find(L"\"check_admin\"") != std::wstring::npos) {
        std::wostringstream ss;
        ss << L"{\"type\":\"admin_status\",\"elevated\":"
           << (IsElevated() ? L"true" : L"false") << L"}";
        SendToUI(ss.str());
        return;
    }
}

extern std::wstring GetHTML();

static void InitWebView2(HWND hwnd) {
    CreateCoreWebView2EnvironmentWithOptions(nullptr, nullptr, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [hwnd](HRESULT, ICoreWebView2Environment* env) -> HRESULT {
                return env->CreateCoreWebView2Controller(hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [hwnd](HRESULT, ICoreWebView2Controller* ctrl) -> HRESULT {
                            g_ctrl = ctrl;
                            ctrl->get_CoreWebView2(&g_wv);

                            RECT r; GetClientRect(hwnd, &r);
                            ctrl->put_Bounds(r);

                            ComPtr<ICoreWebView2Settings> settings;
                            g_wv->get_Settings(&settings);
                            settings->put_AreDefaultContextMenusEnabled(FALSE);
                            settings->put_AreDevToolsEnabled(FALSE);
                            settings->put_IsStatusBarEnabled(FALSE);
                            settings->put_IsZoomControlEnabled(FALSE);

                            EventRegistrationToken tok{};
                            g_wv->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [hwnd](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        LPWSTR msg = nullptr;
                                        args->get_WebMessageAsJson(&msg);
                                        if (msg) { HandleMessage(msg); CoTaskMemFree(msg); }
                                        return S_OK;
                                    }).Get(), &tok);

                            g_wv->NavigateToString(GetHTML().c_str());
                            return S_OK;
                        }).Get());
            }).Get());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        if (g_ctrl) { RECT r; GetClientRect(hwnd, &r); g_ctrl->put_Bounds(r); }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    if (!IsElevated()) {
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        SHELLEXECUTEINFOW sei{};
        sei.cbSize = sizeof(sei);
        sei.lpVerb = L"runas";
        sei.lpFile = path;
        sei.nShow  = SW_SHOWNORMAL;
        ShellExecuteExW(&sei);
        return 0;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = L"FMSpoofer";
    RegisterClassExW(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);

    g_hwnd = CreateWindowExW(0, L"FMSpoofer", L"FiveM Spoofer",
        WS_POPUP | WS_VISIBLE | WS_THICKFRAME,
        (sw - 1200) / 2, (sh - 720) / 2, 1200, 720,
        nullptr, nullptr, hInst, nullptr);

    InitWebView2(g_hwnd);

    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    CoUninitialize();
    return 0;
}
