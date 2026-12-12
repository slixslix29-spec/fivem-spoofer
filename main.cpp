#include <windows.h>
#include <wrl/client.h>
#include <wrl/event.h>
#include <wrl/implements.h>
#include <wrl/module.h>
#include <WebView2.h>
#include <WebView2EnvironmentOptions.h>
#include <string>
#include <sstream>
#include "spoof.h"
#include "cleaner.h"
#include "unlink.h"

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "version.lib")

using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;

static HWND                            g_hwnd = nullptr;
static ComPtr<ICoreWebView2Controller> g_ctrl;
static ComPtr<ICoreWebView2>           g_wv;

static bool IsElevated() {
    BOOL elevated = FALSE;
    HANDLE token  = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION elev{};
        DWORD sz = sizeof(elev);
        if (GetTokenInformation(token, TokenElevation, &elev, sz, &sz))
            elevated = elev.TokenIsElevated;
        CloseHandle(token);
    }
    return elevated != FALSE;
}

static void Post(const std::wstring& json) {
    if (g_wv) g_wv->PostWebMessageAsJson(json.c_str());
}

static void HandleMsg(HWND hwnd, const std::wstring& msg) {
    if (msg == L"\"minimize\"") { ShowWindow(hwnd, SW_MINIMIZE); return; }
    if (msg == L"\"maximize\"") {
        WINDOWPLACEMENT wp{}; wp.length = sizeof(wp);
        GetWindowPlacement(hwnd, &wp);
        ShowWindow(hwnd, wp.showCmd == SW_MAXIMIZE ? SW_RESTORE : SW_MAXIMIZE);
        return;
    }
    if (msg == L"\"close\"")  { DestroyWindow(hwnd); return; }
    if (msg == L"\"drag\"")   { ReleaseCapture(); SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0); return; }

    if (msg.find(L"\"spoof\"") != std::wstring::npos) {
        int mask = Spoof::COMP_ALL;
        auto res = Spoof::Run(mask, [](const wchar_t* step, int pct) {
            std::wostringstream ss;
            ss << L"{\"type\":\"progress\",\"step\":\"" << step << L"\",\"pct\":" << pct << L"}";
            Post(ss.str());
        });
        std::wostringstream ss;
        ss << L"{\"type\":\"spoof_done\","
           << L"\"mac\":"  << (res.mac  ? L"true" : L"false") << L","
           << L"\"cpu\":"  << (res.cpu  ? L"true" : L"false") << L","
           << L"\"disk\":" << (res.disk ? L"true" : L"false") << L","
           << L"\"gpu\":"  << (res.gpu  ? L"true" : L"false") << L","
           << L"\"bios\":" << (res.bios ? L"true" : L"false") << L"}";
        Post(ss.str());
        return;
    }

    if (msg.find(L"\"clean\"") != std::wstring::npos) {
        bool ok = Cleaner::CleanAll();
        Post(ok ? L"{\"type\":\"clean_done\",\"ok\":true}" : L"{\"type\":\"clean_done\",\"ok\":false}");
        return;
    }

    if (msg.find(L"\"unlink\"") != std::wstring::npos) {
        bool ok = Unlink::DoAll();
        Post(ok ? L"{\"type\":\"unlink_done\",\"ok\":true}" : L"{\"type\":\"unlink_done\",\"ok\":false}");
        return;
    }

    if (msg.find(L"\"check_admin\"") != std::wstring::npos) {
        Post(IsElevated() ? L"{\"type\":\"admin\",\"ok\":true}" : L"{\"type\":\"admin\",\"ok\":false}");
        return;
    }
}

extern std::wstring GetHTML();

static HWND g_initHwnd = nullptr;

static void InitWebView(HWND hwnd) {
    g_initHwnd = hwnd;

    auto envHandler = Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [hwnd](HRESULT hr, ICoreWebView2Environment* env) -> HRESULT {
            if (FAILED(hr) || !env) return hr;

            auto ctrlHandler = Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [hwnd](HRESULT hr2, ICoreWebView2Controller* ctrl) -> HRESULT {
                    if (FAILED(hr2) || !ctrl) return hr2;

                    g_ctrl = ctrl;
                    ctrl->get_CoreWebView2(&g_wv);

                    RECT r{};
                    GetClientRect(hwnd, &r);
                    ctrl->put_Bounds(r);

                    ComPtr<ICoreWebView2Settings> settings;
                    g_wv->get_Settings(&settings);
                    if (settings) {
                        settings->put_AreDefaultContextMenusEnabled(FALSE);
                        settings->put_AreDevToolsEnabled(FALSE);
                        settings->put_IsStatusBarEnabled(FALSE);
                        settings->put_IsZoomControlEnabled(FALSE);
                    }

                    EventRegistrationToken msgToken{};
                    auto msgHandler = Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                        [hwnd](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                            LPWSTR raw = nullptr;
                            args->get_WebMessageAsJson(&raw);
                            if (raw) {
                                HandleMsg(hwnd, raw);
                                CoTaskMemFree(raw);
                            }
                            return S_OK;
                        });
                    g_wv->add_WebMessageReceived(msgHandler.Get(), &msgToken);
                    g_wv->NavigateToString(GetHTML().c_str());
                    return S_OK;
                });

            return env->CreateCoreWebView2Controller(hwnd, ctrlHandler.Get());
        });

    ComPtr<ICoreWebView2EnvironmentOptions> opts;
    CreateCoreWebView2EnvironmentWithOptions(nullptr, nullptr, opts.Get(), envHandler.Get());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_SIZE:
            if (g_ctrl) {
                RECT r{}; GetClientRect(hwnd, &r); g_ctrl->put_Bounds(r);
            }
            break;
        case WM_GETMINMAXINFO: {
            auto* mm = reinterpret_cast<MINMAXINFO*>(lp);
            mm->ptMinTrackSize = {800, 500};
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        case WM_NCHITTEST: {
            LRESULT hit = DefWindowProcW(hwnd, msg, wp, lp);
            if (hit == HTCLIENT) return HTCLIENT;
            return hit;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    if (!IsElevated()) {
        wchar_t path[MAX_PATH]{};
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
    wc.lpszClassName = L"FMSpooferWnd";
    RegisterClassExW(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);

    g_hwnd = CreateWindowExW(
        0,
        L"FMSpooferWnd",
        L"FiveM Spoofer",
        WS_POPUP | WS_VISIBLE | WS_THICKFRAME | WS_SYSMENU,
        (sw - 1120) / 2, (sh - 700) / 2,
        1120, 700,
        nullptr, nullptr, hInst, nullptr);

    InitWebView(g_hwnd);

    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    CoUninitialize();
    return static_cast<int>(m.wParam);
}
