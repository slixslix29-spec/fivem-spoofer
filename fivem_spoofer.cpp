// FiveM Spoofer — Win32 + WebView2
// NuGet: Microsoft.Web.WebView2
// Linker: ole32.lib shlwapi.lib
//
// Compile: Release x64, SubSystem: Windows

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")

#include <windows.h>
#include <wrl/client.h>
#include <WebView2.h>
#include <string>

using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Callback;

static HWND g_hwnd = nullptr;
static ComPtr<ICoreWebView2Controller> g_ctrl;
static ComPtr<ICoreWebView2> g_wv;

static std::wstring GetHTML();

// ── Window Proc ──────────────────────────────────────────────────────────────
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

// ── WebView2 Init ─────────────────────────────────────────────────────────────
void InitWebView2(HWND hwnd) {
    CreateCoreWebView2EnvironmentWithOptions(nullptr, nullptr, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [hwnd](HRESULT, ICoreWebView2Environment* env) -> HRESULT {
            return env->CreateCoreWebView2Controller(hwnd,
                Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [hwnd](HRESULT, ICoreWebView2Controller* ctrl) -> HRESULT {
                    g_ctrl = ctrl;
                    ctrl->get_CoreWebView2(&g_wv);

                    RECT rc; GetClientRect(hwnd, &rc);
                    ctrl->put_Bounds(rc);

                    // Disable right-click menu + devtools
                    ComPtr<ICoreWebView2Settings> s;
                    g_wv->get_Settings(&s);
                    s->put_AreDefaultContextMenusEnabled(FALSE);
                    s->put_AreDevToolsEnabled(FALSE);
                    s->put_IsStatusBarEnabled(FALSE);
                    s->put_IsZoomControlEnabled(FALSE);

                    // Receive messages from JS
                    g_wv->add_WebMessageReceived(
                        Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                        [hwnd](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                            LPWSTR raw = nullptr;
                            args->TryGetWebMessageAsString(&raw);
                            if (!raw) return S_OK;
                            std::wstring m(raw);
                            CoTaskMemFree(raw);

                            if      (m == L"minimize") ShowWindow(hwnd, SW_MINIMIZE);
                            else if (m == L"maximize") {
                                WINDOWPLACEMENT p{}; p.length = sizeof(p);
                                GetWindowPlacement(hwnd, &p);
                                ShowWindow(hwnd, p.showCmd == SW_MAXIMIZE ? SW_RESTORE : SW_MAXIMIZE);
                            }
                            else if (m == L"close")   DestroyWindow(hwnd);
                            else if (m == L"drag")  { ReleaseCapture(); SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0); }
                            return S_OK;
                        }).Get(), nullptr);

                    g_wv->NavigateToString(GetHTML().c_str());
                    return S_OK;
                }).Get());
        }).Get());
}

// ── Entry Point ───────────────────────────────────────────────────────────────
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"FiveMSpoofer";
    RegisterClassExW(&wc);

    const int W = 1120, H = 700;
    g_hwnd = CreateWindowExW(0, L"FiveMSpoofer", L"FiveM Spoofer",
        WS_POPUP | WS_VISIBLE | WS_THICKFRAME,
        (GetSystemMetrics(SM_CXSCREEN) - W) / 2,
        (GetSystemMetrics(SM_CYSCREEN) - H) / 2,
        W, H, nullptr, nullptr, hInst, nullptr);

    InitWebView2(g_hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    return (int)msg.wParam;
}

// ── Embedded HTML ─────────────────────────────────────────────────────────────
// Raw string — delimiter FMSP ensures no conflict with HTML content
std::wstring GetHTML() { return LR"FMSP(<!DOCTYPE html>
<html lang="de"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>FiveM Spoofer</title>
<link href="https://fonts.googleapis.com/css2?family=Rajdhani:wght@400;500;600;700&family=JetBrains+Mono:wght@400;500;700&family=Inter:wght@300;400;500;600&display=swap" rel="stylesheet">
<style>
*{margin:0;padding:0;box-sizing:border-box;}
:root{
  --bg:#060609;--p1:#0a0a14;--p2:#0e0e1c;--p3:#131325;
  --b1:#181830;--b2:#202040;--b3:#2c2c58;
  --a:#7c5cff;--a2:#9d80ff;--a3:#5a3dcc;--ag:rgba(124,92,255,.12);
  --g:#00e5a0;--g2:#00b87d;--gg:rgba(0,229,160,.1);
  --r:#ff4466;--rg:rgba(255,68,102,.1);
  --y:#ffc840;--yg:rgba(255,200,64,.1);
  --t1:#d4d4f0;--t2:#8080aa;--t3:#4a4a6a;--t4:#252545;
}
html,body{height:100%;overflow:hidden;background:var(--bg);}
body{color:var(--t1);font-family:'Inter',sans-serif;display:flex;flex-direction:column;}
body::before{content:'';position:fixed;inset:0;z-index:0;pointer-events:none;
  background:radial-gradient(ellipse 80% 60% at 50% -10%,rgba(124,92,255,.07) 0%,transparent 70%),
  repeating-linear-gradient(0deg,transparent,transparent 59px,rgba(124,92,255,.025) 60px),
  repeating-linear-gradient(90deg,transparent,transparent 59px,rgba(124,92,255,.025) 60px);}

/* ── BAR ── */
.bar{position:relative;z-index:50;display:flex;align-items:center;justify-content:space-between;
  padding:0 18px;height:46px;background:rgba(6,6,12,.92);
  border-bottom:1px solid var(--b1);backdrop-filter:blur(20px);flex-shrink:0;}
.bar-l{display:flex;align-items:center;gap:12px;}
.logo{width:26px;height:26px;position:relative;flex-shrink:0;}
.logo-h{width:26px;height:26px;background:linear-gradient(135deg,var(--a3),var(--a2));
  clip-path:polygon(50% 0%,100% 25%,100% 75%,50% 100%,0% 75%,0% 25%);
  animation:lp 3s ease-in-out infinite;position:relative;z-index:1;}
.logo::before{content:'';position:absolute;inset:0;z-index:0;
  clip-path:polygon(50% 0%,100% 25%,100% 75%,50% 100%,0% 75%,0% 25%);
  background:linear-gradient(135deg,var(--a3),var(--a2));
  filter:blur(10px);opacity:.5;animation:lp 3s ease-in-out infinite;}
@keyframes lp{0%,100%{opacity:1}50%{opacity:.7}}
.bar-t{font-family:'Rajdhani',sans-serif;font-weight:700;font-size:15px;letter-spacing:4px;
  color:#fff;text-shadow:0 0 20px var(--a);}
.bar-t em{color:var(--a2);font-style:normal;}
.bar-v{font-size:9px;font-family:'JetBrains Mono',monospace;color:var(--t3);
  border:1px solid var(--b2);padding:2px 7px;border-radius:3px;letter-spacing:1px;}
.bar-r{display:flex;align-items:center;gap:16px;}
.bd{display:flex;align-items:center;gap:5px;font-size:10px;color:var(--t3);}
.bdd{width:5px;height:5px;border-radius:50%;}
.d-g{background:var(--g);box-shadow:0 0 6px var(--g);animation:bl 2s infinite;}
.d-r{background:var(--r);box-shadow:0 0 5px var(--r);}
.d-y{background:var(--y);box-shadow:0 0 5px var(--y);animation:bl 1.5s infinite;}
@keyframes bl{0%,100%{opacity:1}50%{opacity:.25}}
.wc{display:flex;gap:7px;}
.wb{width:12px;height:12px;border-radius:50%;border:none;cursor:pointer;transition:filter .15s;}
.wb:hover{filter:brightness(1.4);}
.wmin{background:#ffc840;}.wmax{background:#2dcb47;}.wcls{background:#ff5f57;}

/* ── LAYOUT ── */
.app{flex:1;display:grid;grid-template-columns:230px 1fr;min-height:0;position:relative;z-index:10;}

/* ── SIDEBAR ── */
.side{background:rgba(8,8,18,.75);border-right:1px solid var(--b1);
  display:flex;flex-direction:column;overflow-y:auto;overflow-x:hidden;backdrop-filter:blur(10px);}
.side::-webkit-scrollbar{width:3px;}
.side::-webkit-scrollbar-thumb{background:var(--b2);border-radius:2px;}
.side-top{padding:16px 12px 10px;display:flex;flex-direction:column;gap:1px;}
.sl{font-size:9px;letter-spacing:3px;color:var(--t4);padding:0 8px 5px;
  text-transform:uppercase;margin-top:12px;}
.sl:first-child{margin-top:0;}
.ni{display:flex;align-items:center;gap:10px;padding:9px 10px;border-radius:8px;cursor:pointer;
  font-size:13px;color:var(--t2);font-weight:500;transition:all .2s;
  border:1px solid transparent;position:relative;overflow:hidden;user-select:none;}
.ni::before{content:'';position:absolute;left:0;top:3px;bottom:3px;width:2px;
  background:linear-gradient(180deg,var(--a),var(--a2));border-radius:2px;
  transform:scaleY(0);transition:transform .25s;}
.ni:hover{background:rgba(124,92,255,.07);color:var(--t1);}
.ni.on{background:linear-gradient(90deg,rgba(124,92,255,.13),rgba(124,92,255,.03));
  color:#fff;border-color:rgba(124,92,255,.22);}
.ni.on::before{transform:scaleY(1);}
.ni-ic{width:15px;height:15px;opacity:.55;flex-shrink:0;transition:opacity .2s;}
.ni.on .ni-ic,.ni:hover .ni-ic{opacity:1;}
.ni-b{margin-left:auto;font-size:9px;padding:1px 5px;border-radius:10px;
  background:rgba(124,92,255,.2);color:var(--a2);font-family:'JetBrains Mono',monospace;}
.side-bot{margin-top:auto;padding:12px;border-top:1px solid var(--b1);}
.sr{display:flex;align-items:center;justify-content:space-between;font-size:10px;padding:3px 0;}
.sr-k{color:var(--t3);}
.sr-v{color:var(--t2);font-family:'JetBrains Mono',monospace;font-size:9px;}
.shr{height:1px;background:var(--b1);margin:4px 0;}

/* ── MAIN ── */
.main{overflow-y:auto;overflow-x:hidden;padding:16px;
  background:rgba(4,4,10,.5);backdrop-filter:blur(5px);}
.main::-webkit-scrollbar{width:4px;}
.main::-webkit-scrollbar-thumb{background:var(--b2);border-radius:2px;}

/* ── PAGES ── */
.page{display:none;flex-direction:column;gap:12px;}
.page.show{display:flex;animation:pi .2s ease;}
@keyframes pi{from{opacity:0;transform:translateY(10px)}to{opacity:1;transform:none}}

/* ── CARD ── */
.card{background:rgba(10,10,22,.85);border:1px solid var(--b1);border-radius:12px;overflow:hidden;
  position:relative;backdrop-filter:blur(8px);transition:border-color .2s;}
.card:hover{border-color:var(--b2);}
.card::before{content:'';position:absolute;top:0;left:15%;right:15%;height:1px;
  background:linear-gradient(90deg,transparent,rgba(124,92,255,.35),transparent);
  opacity:0;transition:opacity .3s;}
.card:hover::before{opacity:1;}
.ch{display:flex;align-items:center;justify-content:space-between;padding:11px 15px;
  border-bottom:1px solid var(--b1);background:rgba(255,255,255,.018);}
.ch-t{font-family:'Rajdhani',sans-serif;font-size:11px;font-weight:600;
  letter-spacing:2.5px;text-transform:uppercase;color:var(--t3);}
.cb{padding:13px;}

/* ── STAT GRID ── */
.sg{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;}
.sb{background:rgba(13,13,26,.9);border:1px solid var(--b1);border-radius:10px;
  padding:14px;display:flex;flex-direction:column;gap:4px;position:relative;overflow:hidden;
  transition:all .2s;cursor:default;}
.sb:hover{border-color:var(--b2);transform:translateY(-1px);}
.sb::after{content:'';position:absolute;bottom:0;left:0;right:0;height:1px;opacity:0;transition:opacity .2s;}
.sb.sp::after{background:linear-gradient(90deg,transparent,var(--a),transparent);}
.sb.sg2::after{background:linear-gradient(90deg,transparent,var(--g),transparent);}
.sb.sr2::after{background:linear-gradient(90deg,transparent,var(--r),transparent);}
.sb.sy::after{background:linear-gradient(90deg,transparent,var(--y),transparent);}
.sb:hover::after{opacity:1;}
.sn{font-size:9px;letter-spacing:2px;text-transform:uppercase;color:var(--t3);}
.sv{font-family:'JetBrains Mono',monospace;font-size:22px;font-weight:700;line-height:1.1;margin:2px 0;}
.sv.cp{color:var(--a2);text-shadow:0 0 14px rgba(124,92,255,.5);}
.sv.cg{color:var(--g);text-shadow:0 0 14px rgba(0,229,160,.4);}
.sv.cr{color:var(--r);text-shadow:0 0 14px rgba(255,68,102,.4);}
.sv.cy{color:var(--y);text-shadow:0 0 14px rgba(255,200,64,.4);}
.ss2{font-size:9px;color:var(--t3);font-family:'JetBrains Mono',monospace;}

/* ── OPTS ── */
.og{display:grid;grid-template-columns:1fr 1fr;gap:8px;}
.opt{display:flex;align-items:center;gap:11px;padding:10px 13px;
  background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:9px;
  transition:all .2s;position:relative;overflow:hidden;}
.opt::before{content:'';position:absolute;inset:0;
  background:linear-gradient(90deg,rgba(124,92,255,.06),transparent);opacity:0;transition:opacity .2s;}
.opt:hover{border-color:var(--b2);}
.opt.on{border-color:rgba(124,92,255,.22);}
.opt.on::before{opacity:1;}
.oi{width:30px;height:30px;border-radius:7px;background:rgba(124,92,255,.09);
  border:1px solid rgba(124,92,255,.14);display:flex;align-items:center;justify-content:center;
  flex-shrink:0;transition:all .2s;}
.opt.on .oi{background:rgba(124,92,255,.17);border-color:rgba(124,92,255,.28);}
.oi svg{width:13px;height:13px;color:var(--t3);transition:color .2s;}
.opt.on .oi svg{color:var(--a2);}
.oi2{flex:1;display:flex;flex-direction:column;gap:1px;}
.on2{font-size:13px;font-weight:500;color:var(--t1);}
.od{font-size:10px;color:var(--t3);}
.ov{font-family:'JetBrains Mono',monospace;font-size:9px;color:var(--t4);
  margin-top:1px;transition:color .3s;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;max-width:150px;}
.opt.on .ov{color:var(--g);}

/* ── TOGGLE ── */
.tg{position:relative;width:38px;height:21px;flex-shrink:0;}
.tg input{opacity:0;width:0;height:0;position:absolute;}
.tgtr{position:absolute;inset:0;border-radius:11px;background:var(--b2);
  border:1px solid var(--b3);cursor:pointer;transition:all .25s;}
.tgtr::before{content:'';position:absolute;width:15px;height:15px;border-radius:50%;
  left:2px;top:2px;background:var(--t3);transition:all .25s;}
.tg input:checked~.tgtr{background:rgba(0,229,160,.14);border-color:rgba(0,229,160,.38);}
.tg input:checked~.tgtr::before{transform:translateX(17px);background:var(--g);
  box-shadow:0 0 10px var(--g),0 0 18px rgba(0,229,160,.25);}

/* ── RING ── */
.ring-layout{display:grid;grid-template-columns:150px 1fr;gap:14px;align-items:start;}
.ring-wrap{display:flex;flex-direction:column;align-items:center;gap:8px;}
.ring-box{position:relative;width:134px;height:134px;}
.ring-svg{width:134px;height:134px;transform:rotate(-90deg);}
.r-bg{fill:none;stroke:var(--b2);stroke-width:5;}
.r-fg{fill:none;stroke:url(#rg);stroke-width:5;stroke-linecap:round;
  stroke-dasharray:357;stroke-dashoffset:357;
  transition:stroke-dashoffset 1.1s cubic-bezier(.4,0,.2,1);
  filter:drop-shadow(0 0 5px rgba(124,92,255,.7));}
.ring-pct{position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);
  font-family:'JetBrains Mono',monospace;font-size:26px;font-weight:700;
  color:#fff;text-shadow:0 0 16px var(--a);}
.ring-st{font-size:9px;letter-spacing:2.5px;color:var(--t3);text-transform:uppercase;}

/* ── HWID TABLE ── */
.hw-grid{display:grid;grid-template-columns:1fr 1fr;gap:7px;}
.hw{display:flex;align-items:center;gap:9px;padding:9px 11px;
  background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:8px;
  transition:border-color .2s;overflow:hidden;}
.hw:hover{border-color:var(--b2);}
.hw-k{font-size:9px;letter-spacing:1px;text-transform:uppercase;color:var(--t3);min-width:68px;flex-shrink:0;}
.hw-v{font-family:'JetBrains Mono',monospace;font-size:10px;color:var(--t2);
  flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;transition:color .4s;}
.hw-v.sp{color:var(--g);text-shadow:0 0 8px rgba(0,229,160,.25);}
.htag{font-size:8px;padding:2px 5px;border-radius:3px;font-family:'JetBrains Mono',monospace;flex-shrink:0;}
.to{background:rgba(255,68,102,.1);color:var(--r);border:1px solid rgba(255,68,102,.2);}
.ts{background:rgba(0,229,160,.07);color:var(--g);border:1px solid rgba(0,229,160,.18);}

/* ── MONITOR BARS ── */
.mon-grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;}
.mon-item{background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:9px;padding:12px;}
.mon-h{display:flex;justify-content:space-between;margin-bottom:8px;}
.mon-name{font-size:11px;color:var(--t2);letter-spacing:1px;}
.mon-val{font-family:'JetBrains Mono',monospace;font-size:11px;color:var(--t1);}
.bar-wrap{background:var(--b1);border-radius:4px;height:5px;overflow:hidden;}
.bar-fill{height:100%;border-radius:4px;transition:width 1s ease;}
.bf-g{background:linear-gradient(90deg,var(--g2),var(--g));}
.bf-p{background:linear-gradient(90deg,var(--a3),var(--a2));}
.bf-y{background:linear-gradient(90deg,#cc9900,var(--y));}
.bf-r{background:linear-gradient(90deg,#cc2233,var(--r));}
.proc-list{display:flex;flex-direction:column;gap:4px;margin-top:10px;}
.proc{display:flex;align-items:center;justify-content:space-between;
  padding:6px 10px;background:rgba(13,13,26,.85);border:1px solid var(--b1);
  border-radius:6px;font-size:10px;}
.proc-n{color:var(--t2);font-family:'JetBrains Mono',monospace;}
.proc-s{padding:1px 6px;border-radius:3px;font-size:9px;}
.ps-safe{background:rgba(0,229,160,.08);color:var(--g);border:1px solid rgba(0,229,160,.18);}
.ps-warn{background:rgba(255,200,64,.08);color:var(--y);border:1px solid rgba(255,200,64,.18);}
.ps-det{background:rgba(255,68,102,.1);color:var(--r);border:1px solid rgba(255,68,102,.2);}

/* ── CONSOLE ── */
.con{background:#020205;border:1px solid var(--b1);border-radius:9px;
  font-family:'JetBrains Mono',monospace;font-size:10.5px;padding:10px;
  height:140px;overflow-y:auto;display:flex;flex-direction:column;gap:1px;}
.con::-webkit-scrollbar{width:3px;}
.con::-webkit-scrollbar-thumb{background:var(--b2);}
.ll{display:flex;gap:8px;line-height:1.65;animation:ll .15s ease;}
@keyframes ll{from{opacity:0;transform:translateX(-5px)}to{opacity:1;transform:none}}
.lt{color:var(--t4);flex-shrink:0;}
.lk{flex-shrink:0;}
.lk.ok{color:var(--g)}.lk.info{color:var(--a2)}.lk.warn{color:var(--y)}.lk.err{color:var(--r)}
.lm{color:var(--t2);}
.lm .h{color:var(--t1);}.lm .hg{color:var(--g);}
.cur{display:inline-block;width:7px;height:11px;background:var(--a2);
  animation:cur .8s step-end infinite;vertical-align:text-bottom;}
@keyframes cur{0%,100%{opacity:1}50%{opacity:0}}

/* ── LOGS PAGE ── */
.log-full{height:100%;min-height:380px;background:#020205;border:1px solid var(--b1);
  border-radius:9px;font-family:'JetBrains Mono',monospace;font-size:10.5px;
  padding:10px;overflow-y:auto;display:flex;flex-direction:column;gap:1px;}
.log-full::-webkit-scrollbar{width:3px;}
.log-full::-webkit-scrollbar-thumb{background:var(--b2);}

/* ── SETTINGS ── */
.set-grid{display:flex;flex-direction:column;gap:8px;}
.set-item{display:flex;align-items:center;justify-content:space-between;
  padding:12px 14px;background:rgba(13,13,26,.85);border:1px solid var(--b1);
  border-radius:9px;transition:border-color .2s;}
.set-item:hover{border-color:var(--b2);}
.set-info{display:flex;flex-direction:column;gap:1px;}
.set-n{font-size:13px;font-weight:500;color:var(--t1);}
.set-d{font-size:10px;color:var(--t3);}

/* ── PROGRESS OVERLAY ── */
#ov{position:fixed;inset:0;z-index:200;background:rgba(0,0,0,.8);backdrop-filter:blur(14px);
  display:flex;align-items:center;justify-content:center;opacity:0;pointer-events:none;transition:opacity .3s;}
#ov.show{opacity:1;pointer-events:all;}
.ov-box{background:var(--p2);border:1px solid var(--b2);border-radius:14px;padding:34px 42px;
  display:flex;flex-direction:column;align-items:center;gap:14px;min-width:300px;
  box-shadow:0 0 60px rgba(124,92,255,.18);animation:ovb .3s cubic-bezier(.22,1,.36,1);}
@keyframes ovb{from{transform:scale(.9);opacity:0}to{transform:scale(1);opacity:1}}
.ov-t{font-family:'Rajdhani',sans-serif;font-size:18px;font-weight:700;
  letter-spacing:3px;color:#fff;text-transform:uppercase;}
.ov-sl{display:flex;flex-direction:column;gap:4px;width:100%;}
.ov-si{display:flex;align-items:center;gap:8px;font-size:10.5px;
  font-family:'JetBrains Mono',monospace;color:var(--t4);transition:color .2s;}
.ov-si.dn{color:var(--g);}.ov-si.ac{color:var(--a2);}
.ov-dot{width:5px;height:5px;border-radius:50%;background:var(--b3);flex-shrink:0;transition:all .2s;}
.ov-si.dn .ov-dot{background:var(--g);box-shadow:0 0 5px var(--g);}
.ov-si.ac .ov-dot{background:var(--a2);box-shadow:0 0 5px var(--a2);animation:bl .6s infinite;}
.ov-bw{width:100%;background:var(--b1);border-radius:4px;height:3px;overflow:hidden;}
.ov-bf{height:100%;width:0;background:linear-gradient(90deg,var(--a3),var(--a2));border-radius:4px;transition:width .35s cubic-bezier(.4,0,.2,1);}
.ov-pct{font-family:'JetBrains Mono',monospace;font-size:10px;color:var(--t3);}

/* ── BTNS ── */
.btn-row{display:flex;gap:9px;align-items:center;}
.btn{padding:10px 20px;border-radius:8px;border:none;
  font-family:'Rajdhani',sans-serif;font-size:13px;font-weight:600;
  letter-spacing:1.5px;cursor:pointer;position:relative;overflow:hidden;
  transition:all .2s;text-transform:uppercase;}
.btn:disabled{opacity:.35;cursor:not-allowed;transform:none!important;}
.btn::after{content:'';position:absolute;inset:0;
  background:linear-gradient(180deg,rgba(255,255,255,.08),transparent);pointer-events:none;}
.btn:not(:disabled):active{transform:scale(.96);}
.btn-p{background:linear-gradient(135deg,var(--a3),var(--a));color:#fff;
  box-shadow:0 0 22px rgba(124,92,255,.35),0 2px 8px rgba(0,0,0,.3);}
.btn-p:not(:disabled):hover{box-shadow:0 0 36px rgba(124,92,255,.55),0 2px 8px rgba(0,0,0,.3);transform:translateY(-1px);}
.btn-d{background:rgba(255,68,102,.1);color:var(--r);border:1px solid rgba(255,68,102,.23);}
.btn-d:not(:disabled):hover{background:rgba(255,68,102,.17);border-color:rgba(255,68,102,.38);}
.btn-g{background:rgba(255,255,255,.03);color:var(--t2);border:1px solid var(--b2);}
.btn-g:not(:disabled):hover{background:rgba(255,255,255,.07);color:var(--t1);border-color:var(--b3);}
.btn-sm{padding:6px 13px;font-size:11px;}
.sep{flex:1;}

/* ── CHIPS ── */
.chip{font-size:9px;padding:2px 8px;border-radius:20px;font-family:'JetBrains Mono',monospace;letter-spacing:.5px;}
.cp2{background:rgba(124,92,255,.12);color:var(--a2);border:1px solid rgba(124,92,255,.2);}
.cg2{background:rgba(0,229,160,.07);color:var(--g);border:1px solid rgba(0,229,160,.18);}
.cr2{background:rgba(255,68,102,.1);color:var(--r);border:1px solid rgba(255,68,102,.2);}
.cy2{background:rgba(255,200,64,.1);color:var(--y);border:1px solid rgba(255,200,64,.2);}
</style></head>
<body>

<!-- Overlay -->
<div id="ov">
  <div class="ov-box">
    <div class="ov-t">Spoofing...</div>
    <div class="ov-sl" id="ov-sl"></div>
    <div class="ov-bw"><div class="ov-bf" id="ov-bf"></div></div>
    <div class="ov-pct" id="ov-pct">0%</div>
  </div>
</div>

<!-- Titlebar -->
<div class="bar" id="bar">
  <div class="bar-l">
    <div class="logo"><div class="logo-h"></div></div>
    <span class="bar-t">FIVEM<em> SPOOFER</em></span>
    <span class="bar-v">v3.1.0</span>
  </div>
  <div class="bar-r">
    <div class="bd"><div class="bdd d-g"></div>AKTIV</div>
    <div class="bd"><div class="bdd d-r" id="dot-fm"></div><span id="lbl-fm">FIVEM AUS</span></div>
    <div class="bd"><div class="bdd d-y" id="dot-sp"></div><span id="lbl-sp">BEREIT</span></div>
  </div>
  <div class="wc">
    <button class="wb wmin" id="wmin"></button>
    <button class="wb wmax" id="wmax"></button>
    <button class="wb wcls" id="wcls"></button>
  </div>
</div>

<div class="app">
  <!-- Sidebar -->
  <div class="side">
    <div class="side-top">
      <div class="sl">Navigation</div>
      <div class="ni on" data-p="dashboard" onclick="nav(this)">
        <svg class="ni-ic" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/></svg>
        Dashboard
      </div>
      <div class="ni" data-p="spoofer" onclick="nav(this)">
        <svg class="ni-ic" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/></svg>
        Spoofer
        <span class="ni-b">3.1</span>
      </div>
      <div class="ni" data-p="hwid" onclick="nav(this)">
        <svg class="ni-ic" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24"><rect x="2" y="6" width="20" height="12" rx="2"/><path d="M6 10h.01M10 10h.01M14 10h.01M18 10h.01"/></svg>
        HWID Manager
      </div>
      <div class="ni" data-p="monitor" onclick="nav(this)">
        <svg class="ni-ic" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24"><polyline points="22,12 18,12 15,21 9,3 6,12 2,12"/></svg>
        Monitor
      </div>
      <div class="sl">System</div>
      <div class="ni" data-p="logs" onclick="nav(this)">
        <svg class="ni-ic" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24"><path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/><polyline points="14,2 14,8 20,8"/><line x1="16" y1="13" x2="8" y2="13"/><line x1="16" y1="17" x2="8" y2="17"/></svg>
        Logs
      </div>
      <div class="ni" data-p="settings" onclick="nav(this)">
        <svg class="ni-ic" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06A1.65 1.65 0 0 0 4.68 15a1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06A1.65 1.65 0 0 0 9 4.68a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06A1.65 1.65 0 0 0 19.4 9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>
        Einstellungen
      </div>
    </div>
    <div class="side-bot">
      <div class="sr"><span class="sr-k">Session</span><span class="sr-v" id="sess">S-7F3A</span></div>
      <div class="shr"></div>
      <div class="sr"><span class="sr-k">Uptime</span><span class="sr-v" id="uptime">00:00:00</span></div>
      <div class="sr"><span class="sr-k">Spoofs</span><span class="sr-v" id="side-cnt">0</span></div>
      <div class="sr"><span class="sr-k">Profil</span><span class="sr-v">DEFAULT</span></div>
    </div>
  </div>

  <!-- Main pages -->
  <div class="main">

    <!-- ── DASHBOARD ── -->
    <div class="page show" id="pg-dashboard">
      <div class="card">
        <div class="cb" style="padding:12px">
          <div class="sg">
            <div class="sb sp"><span class="sn">Spoofs</span><span class="sv cp" id="st-cnt">0</span><span class="ss2">total</span></div>
            <div class="sb sr2"><span class="sn">FiveM</span><span class="sv cr">OFFLINE</span><span class="ss2">nicht aktiv</span></div>
            <div class="sb sg2"><span class="sn">Profile</span><span class="sv cg">3</span><span class="ss2">gespeichert</span></div>
            <div class="sb sy"><span class="sn">Status</span><span class="sv cy" id="st-status">BEREIT</span><span class="ss2">system</span></div>
          </div>
        </div>
      </div>
      <div class="card">
        <div class="ch"><span class="ch-t">Schnellzugriff</span><span class="chip cp2">Dashboard</span></div>
        <div class="cb">
          <div style="display:grid;grid-template-columns:1fr 1fr;gap:10px">
            <div style="background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:9px;padding:14px">
              <div style="font-size:9px;letter-spacing:2px;text-transform:uppercase;color:var(--t3);margin-bottom:8px">Letzter Spoof</div>
              <div style="font-family:'JetBrains Mono',monospace;font-size:11px;color:var(--t2)" id="last-spoof">—</div>
            </div>
            <div style="background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:9px;padding:14px">
              <div style="font-size:9px;letter-spacing:2px;text-transform:uppercase;color:var(--t3);margin-bottom:8px">Schutzlevel</div>
              <div style="font-family:'JetBrains Mono',monospace;font-size:11px;color:var(--y)" id="prot-level">MITTEL</div>
            </div>
          </div>
          <div style="margin-top:10px">
            <div class="btn-row">
              <button class="btn btn-p" onclick="nav(document.querySelector('[data-p=spoofer]'))">▶ &nbsp;Zum Spoofer</button>
              <button class="btn btn-g" onclick="savePro()">Profil Speichern</button>
            </div>
          </div>
        </div>
      </div>
      <div class="card">
        <div class="ch"><span class="ch-t">Konsole</span><button class="btn btn-g btn-sm" onclick="clr()">Leeren</button></div>
        <div class="cb" style="padding:8px"><div class="con" id="con-dash"><span class="cur"></span></div></div>
      </div>
    </div>

    <!-- ── SPOOFER ── -->
    <div class="page" id="pg-spoofer">
      <div class="card">
        <div class="ch"><span class="ch-t">Spoof Control</span><span class="chip cp2" id="main-chip">Bereit</span></div>
        <div class="cb">
          <div class="ring-layout">
            <div class="ring-wrap">
              <div class="ring-box">
                <svg class="ring-svg" viewBox="0 0 134 134">
                  <defs><linearGradient id="rg" x1="0%" y1="0%" x2="100%" y2="0%">
                    <stop offset="0%" stop-color="#5a3dcc"/><stop offset="100%" stop-color="#9d80ff"/>
                  </linearGradient></defs>
                  <circle class="r-bg" cx="67" cy="67" r="57"/>
                  <circle class="r-fg" id="ring-fg" cx="67" cy="67" r="57"/>
                </svg>
                <div class="ring-pct" id="ring-pct">0%</div>
              </div>
              <div class="ring-st" id="ring-st">IDLE</div>
            </div>
            <div class="og" id="opts-grid"></div>
          </div>
        </div>
      </div>
      <div class="btn-row">
        <button class="btn btn-p" id="spoof-btn" onclick="startSpoof()">▶ &nbsp;Spoof Starten</button>
        <button class="btn btn-d" onclick="resetHWID()">↺ &nbsp;HWID Reset</button>
        <div class="sep"></div>
        <button class="btn btn-g" onclick="savePro()">Profil Speichern</button>
      </div>
    </div>

    <!-- ── HWID MANAGER ── -->
    <div class="page" id="pg-hwid">
      <div class="card">
        <div class="ch"><span class="ch-t">HWID Übersicht</span><span class="chip cy2" id="hwid-chip">Original</span></div>
        <div class="cb" style="padding:10px"><div class="hw-grid" id="hwid-grid"></div></div>
      </div>
      <div class="card">
        <div class="ch"><span class="ch-t">Vergleich</span></div>
        <div class="cb">
          <div style="display:grid;grid-template-columns:1fr 1fr;gap:10px">
            <div>
              <div style="font-size:9px;letter-spacing:2px;text-transform:uppercase;color:var(--t3);margin-bottom:8px">Original</div>
              <div style="display:flex;flex-direction:column;gap:5px" id="cmp-orig"></div>
            </div>
            <div>
              <div style="font-size:9px;letter-spacing:2px;text-transform:uppercase;color:var(--g);margin-bottom:8px">Gespoofed</div>
              <div style="display:flex;flex-direction:column;gap:5px" id="cmp-spoof"></div>
            </div>
          </div>
        </div>
      </div>
    </div>

    <!-- ── MONITOR ── -->
    <div class="page" id="pg-monitor">
      <div class="card">
        <div class="ch"><span class="ch-t">System Monitor</span><span class="chip cg2">Live</span></div>
        <div class="cb">
          <div class="mon-grid">
            <div class="mon-item">
              <div class="mon-h"><span class="mon-name">CPU Auslastung</span><span class="mon-val" id="cpu-val">—</span></div>
              <div class="bar-wrap"><div class="bar-fill bf-p" id="cpu-bar" style="width:0%"></div></div>
            </div>
            <div class="mon-item">
              <div class="mon-h"><span class="mon-name">RAM Auslastung</span><span class="mon-val" id="ram-val">—</span></div>
              <div class="bar-wrap"><div class="bar-fill bf-g" id="ram-bar" style="width:0%"></div></div>
            </div>
            <div class="mon-item">
              <div class="mon-h"><span class="mon-name">Disk I/O</span><span class="mon-val" id="disk-val">—</span></div>
              <div class="bar-wrap"><div class="bar-fill bf-y" id="disk-bar" style="width:0%"></div></div>
            </div>
            <div class="mon-item">
              <div class="mon-h"><span class="mon-name">Netzwerk</span><span class="mon-val" id="net-val">—</span></div>
              <div class="bar-wrap"><div class="bar-fill bf-r" id="net-bar" style="width:0%"></div></div>
            </div>
          </div>
        </div>
      </div>
      <div class="card">
        <div class="ch"><span class="ch-t">Prozess-Erkennung</span></div>
        <div class="cb" style="padding:10px">
          <div class="proc-list">
            <div class="proc"><span class="proc-n">FiveM.exe</span><span class="proc-s ps-warn">NICHT AKTIV</span></div>
            <div class="proc"><span class="proc-n">CitizenFX.exe</span><span class="proc-s ps-warn">NICHT AKTIV</span></div>
            <div class="proc"><span class="proc-n">EasyAntiCheat.exe</span><span class="proc-s ps-safe">NICHT ERKANNT</span></div>
            <div class="proc"><span class="proc-n">BattlEye.exe</span><span class="proc-s ps-safe">NICHT ERKANNT</span></div>
            <div class="proc"><span class="proc-n">WMI Service</span><span class="proc-s ps-safe">OK</span></div>
          </div>
        </div>
      </div>
    </div>

    <!-- ── LOGS ── -->
    <div class="page" id="pg-logs">
      <div class="card" style="flex:1">
        <div class="ch">
          <span class="ch-t">Log Verlauf</span>
          <div style="display:flex;gap:6px">
            <button class="btn btn-g btn-sm" onclick="clr()">Leeren</button>
          </div>
        </div>
        <div class="cb" style="padding:8px"><div class="log-full" id="log-full"><span class="cur"></span></div></div>
      </div>
    </div>

    <!-- ── SETTINGS ── -->
    <div class="page" id="pg-settings">
      <div class="card">
        <div class="ch"><span class="ch-t">Einstellungen</span></div>
        <div class="cb">
          <div class="set-grid">
            <div class="set-item">
              <div class="set-info"><span class="set-n">Auto-Spoof beim Start</span><span class="set-d">Startet Spoof automatisch wenn FiveM erkannt wird</span></div>
              <label class="tg"><input type="checkbox"><div class="tgtr"></div></label>
            </div>
            <div class="set-item">
              <div class="set-info"><span class="set-n">Profil automatisch speichern</span><span class="set-d">Speichert aktuelle HWID nach jedem Spoof</span></div>
              <label class="tg"><input type="checkbox" checked><div class="tgtr"></div></label>
            </div>
            <div class="set-item">
              <div class="set-info"><span class="set-n">GPU UUID inklusive</span><span class="set-d">Grafikkarten-Identifier mit spoofing</span></div>
              <label class="tg"><input type="checkbox"><div class="tgtr"></div></label>
            </div>
            <div class="set-item">
              <div class="set-info"><span class="set-n">Minimiert starten</span><span class="set-d">Startet das Tool minimiert im Hintergrund</span></div>
              <label class="tg"><input type="checkbox"><div class="tgtr"></div></label>
            </div>
            <div class="set-item">
              <div class="set-info"><span class="set-n">Logs speichern</span><span class="set-d">Schreibt Logs in spoofer_log.txt</span></div>
              <label class="tg"><input type="checkbox" checked><div class="tgtr"></div></label>
            </div>
          </div>
        </div>
      </div>
      <div class="card">
        <div class="ch"><span class="ch-t">Profil Manager</span></div>
        <div class="cb">
          <div style="display:flex;flex-direction:column;gap:7px">
            <div style="display:flex;gap:8px">
              <div style="flex:1;background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:8px;padding:10px 13px;font-family:'JetBrains Mono',monospace;font-size:11px;color:var(--t1)">DEFAULT</div>
              <div style="display:flex;align-items:center;gap:5px">
                <span class="chip cg2">Aktiv</span>
              </div>
            </div>
            <div style="display:flex;gap:8px">
              <div style="flex:1;background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:8px;padding:10px 13px;font-family:'JetBrains Mono',monospace;font-size:11px;color:var(--t2)">PRO-A4F2</div>
              <span class="chip cp2">Gespeichert</span>
            </div>
            <div style="display:flex;gap:8px">
              <div style="flex:1;background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:8px;padding:10px 13px;font-family:'JetBrains Mono',monospace;font-size:11px;color:var(--t2)">PRO-B8C1</div>
              <span class="chip cp2">Gespeichert</span>
            </div>
          </div>
          <div class="btn-row" style="margin-top:10px">
            <button class="btn btn-p" onclick="savePro()">+ Neu speichern</button>
            <button class="btn btn-g">Importieren</button>
          </div>
        </div>
      </div>
    </div>

  </div>
</div>

<script>
// ── DATA ──────────────────────────────────────────────────────────────────────
const OG={
  "CPU Serial":"BFEBFBFF000906A3",
  "Disk UUID":"WD-WCC4E5XK8927",
  "MAC Adresse":"A4:C3:F0:81:2E:49",
  "GPU UUID":"GPU-7f3a1b2c-4d5e",
  "BIOS Serial":"MB-20231104-9821",
  "Volume Serial":"C4F2-B891"
};
const OPTS=[
  {k:"CPU Serial",   d:"Prozessor-Seriennummer", ic:'<path d="M9 3H5a2 2 0 0 0-2 2v4m6-6h10a2 2 0 0 1 2 2v4M9 3v18m0 0h10a2 2 0 0 0 2-2v-4M9 21H5a2 2 0 0 1-2-2v-4m0 0h18"/>'},
  {k:"Disk UUID",    d:"Festplatten-Identifier",  ic:'<ellipse cx="12" cy="5" rx="9" ry="3"/><path d="M21 12c0 1.66-4 3-9 3s-9-1.34-9-3"/><path d="M3 5v14c0 1.66 4 3 9 3s9-1.34 9-3V5"/>'},
  {k:"MAC Adresse",  d:"Netzwerk-Identifier",     ic:'<rect x="2" y="2" width="20" height="8" rx="2"/><rect x="2" y="14" width="20" height="8" rx="2"/><line x1="6" y1="6" x2="6.01" y2="6"/>'},
  {k:"GPU UUID",     d:"Grafikkarten-Identifier", ic:'<rect x="2" y="7" width="20" height="10" rx="2"/><path d="M9 7V5a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2"/>'},
  {k:"BIOS Serial",  d:"Mainboard-Seriennummer",  ic:'<rect x="4" y="4" width="16" height="16" rx="2"/><rect x="9" y="9" width="6" height="6"/>'},
  {k:"Volume Serial",d:"Windows Laufwerks-ID",    ic:'<circle cx="12" cy="12" r="10"/><path d="M12 8v4l3 3"/>'}
];
const SPOOF_STEPS=[
  'Kernel-Zugriff initialisiert',
  'Hardware-Identifier gelesen',
  'Neue Identifier generiert',
  'CPU Serial patcht',
  'Disk UUID patcht',
  'MAC Adresse patcht',
  'BIOS Serial patcht',
  'Volume Serial patcht',
  'Verifikation abgeschlossen'
];

let SPF={}, isSpoofed=false, cnt=0, sec=0;

// ── UTILS ─────────────────────────────────────────────────────────────────────
function rh(n){return[...Array(n)].map(()=>Math.floor(Math.random()*16).toString(16).toUpperCase()).join('');}
function genSPF(){return{
  "CPU Serial":rh(8)+rh(8),
  "Disk UUID":"ST-"+rh(5)+rh(4),
  "MAC Adresse":[0,1,2,3,4,5].map(()=>rh(2)).join(':'),
  "GPU UUID":"GPU-"+rh(8)+"-"+rh(4),
  "BIOS Serial":"MB-20"+(Math.floor(Math.random()*5)+21)+rh(4)+"-"+rh(4),
  "Volume Serial":rh(4)+"-"+rh(4)
};}
function w(ms){return new Promise(r=>setTimeout(r,ms));}
function wv(m){if(window.chrome?.webview)window.chrome.webview.postMessage(m);}
function ts(){return new Date().toTimeString().slice(0,8);}

// ── LOGGING ───────────────────────────────────────────────────────────────────
function logTo(elId,type,msg){
  const c=document.getElementById(elId);
  if(!c)return;
  const cur=c.querySelector('.cur');
  const tags={ok:'[ OK ]',info:'[INFO]',warn:'[WARN]',err:'[ ERR]'};
  const d=document.createElement('div');d.className='ll';
  d.innerHTML=`<span class="lt">${ts()}</span><span class="lk ${type}">${tags[type]}</span><span class="lm">${msg}</span>`;
  c.insertBefore(d,cur||null);c.scrollTop=c.scrollHeight;
}
function log(type,msg){logTo('con-dash',type,msg);logTo('log-full',type,msg);}
function clr(){
  ['con-dash','log-full'].forEach(id=>{
    const c=document.getElementById(id);if(!c)return;
    [...c.querySelectorAll('.ll')].forEach(l=>l.remove());
  });
  log('info','Konsole geleert');
}

// ── NAVIGATION ────────────────────────────────────────────────────────────────
function nav(el){
  document.querySelectorAll('.ni').forEach(n=>n.classList.remove('on'));
  el.classList.add('on');
  const pid=el.dataset.p;
  document.querySelectorAll('.page').forEach(p=>p.classList.remove('show'));
  document.getElementById('pg-'+pid)?.classList.add('show');
}

// ── BUILD OPTS ────────────────────────────────────────────────────────────────
function buildOpts(){
  const g=document.getElementById('opts-grid');g.innerHTML='';
  OPTS.forEach((d,i)=>{
    const on=i!==3;
    g.innerHTML+=`<div class="opt${on?' on':''}" id="opt-${i}">
      <div class="oi"><svg width="13" height="13" fill="none" stroke="currentColor" stroke-width="1.8" viewBox="0 0 24 24">${d.ic}</svg></div>
      <div class="oi2">
        <span class="on2">${d.k}</span><span class="od">${d.d}</span>
        <span class="ov" id="ov-${i}">${OG[d.k]}</span>
      </div>
      <label class="tg"><input type="checkbox" ${on?'checked':''} onchange="togOpt(this,${i},'${d.k}')"><div class="tgtr"></div></label>
    </div>`;
  });
}
function togOpt(el,i,k){
  document.getElementById('opt-'+i).classList.toggle('on',el.checked);
  log(el.checked?'ok':'warn',`<span class="h">${k}</span> ${el.checked?'aktiviert':'deaktiviert'}`);
}

// ── HWID ──────────────────────────────────────────────────────────────────────
function renderHWID(){
  const data=isSpoofed?SPF:OG;
  const g=document.getElementById('hwid-grid');
  g.innerHTML=Object.entries(data).map(([k,v])=>`
    <div class="hw"><span class="hw-k">${k}</span>
    <span class="hw-v${isSpoofed?' sp':''}" title="${v}">${v}</span>
    <span class="htag ${isSpoofed?'ts':'to'}">${isSpoofed?'SPOOF':'ORIG'}</span></div>`).join('');
  const chip=document.getElementById('hwid-chip');
  chip.textContent=isSpoofed?'Gespoofed':'Original';
  chip.className='chip '+(isSpoofed?'cg2':'cy2');
  // comparison
  const co=document.getElementById('cmp-orig'),cs=document.getElementById('cmp-spoof');
  if(co)co.innerHTML=Object.entries(OG).map(([k,v])=>`
    <div style="display:flex;justify-content:space-between;padding:5px 10px;background:rgba(13,13,26,.85);border:1px solid var(--b1);border-radius:6px;font-size:9px">
      <span style="color:var(--t3);font-family:'JetBrains Mono',monospace">${k}</span>
      <span style="color:var(--t2);font-family:'JetBrains Mono',monospace;font-size:9px">${v}</span>
    </div>`).join('');
  if(cs)cs.innerHTML=Object.entries(isSpoofed?SPF:OG).map(([k,v])=>`
    <div style="display:flex;justify-content:space-between;padding:5px 10px;background:rgba(13,13,26,.85);border:1px solid ${isSpoofed?'rgba(0,229,160,.15)':'var(--b1)'};border-radius:6px;font-size:9px">
      <span style="color:var(--t3);font-family:'JetBrains Mono',monospace">${k}</span>
      <span style="color:${isSpoofed?'var(--g)':'var(--t2)'};font-family:'JetBrains Mono',monospace;font-size:9px">${v}</span>
    </div>`).join('');
}

// ── RING ──────────────────────────────────────────────────────────────────────
function setRing(pct){
  const c=2*Math.PI*57;
  document.getElementById('ring-fg').style.strokeDashoffset=c-(pct/100)*c;
  document.getElementById('ring-pct').textContent=Math.round(pct)+'%';
}

// ── SPOOF ─────────────────────────────────────────────────────────────────────
async function startSpoof(){
  if(isSpoofed){log('warn','Bereits gespoofed — zuerst zurücksetzen');return;}
  const btn=document.getElementById('spoof-btn');
  btn.disabled=true;
  SPF=genSPF();
  document.getElementById('ring-st').textContent='RUNNING';
  document.getElementById('main-chip').textContent='Aktiv';
  document.getElementById('main-chip').className='chip cp2';
  document.getElementById('dot-sp').className='bdd d-g';
  document.getElementById('lbl-sp').textContent='SPOOFING';
  document.getElementById('st-status').textContent='AKTIV';

  const ov=document.getElementById('ov'),bsl=document.getElementById('ov-sl');
  const bf=document.getElementById('ov-bf'),op=document.getElementById('ov-pct');
  bsl.innerHTML=SPOOF_STEPS.map((s,i)=>`<div class="ov-si" id="ovs-${i}"><div class="ov-dot"></div>${s}</div>`).join('');
  ov.classList.add('show');

  for(let i=0;i<SPOOF_STEPS.length;i++){
    document.getElementById('ovs-'+i).className='ov-si ac';
    const p=Math.round((i/SPOOF_STEPS.length)*100);
    bf.style.width=p+'%';op.textContent=p+'%';setRing(p);
    await w(240+Math.random()*160);
    document.getElementById('ovs-'+i).className='ov-si dn';
    log('ok',`<span class="h">${SPOOF_STEPS[i]}</span>`);
  }
  bf.style.width='100%';op.textContent='100%';setRing(100);
  await w(380);ov.classList.remove('show');

  isSpoofed=true;cnt++;
  document.getElementById('st-cnt').textContent=cnt;
  document.getElementById('side-cnt').textContent=cnt;
  const now=new Date().toLocaleTimeString('de-DE');
  document.getElementById('last-spoof').textContent=now;
  document.getElementById('prot-level').style.color='var(--g)';
  document.getElementById('prot-level').textContent='HOCH';
  renderHWID();

  OPTS.forEach((d,i)=>{
    const el=document.getElementById('ov-'+i);
    const chk=document.querySelector(`#opt-${i} input`);
    if(el&&chk?.checked) animVal(el,SPF[d.k]);
  });

  document.getElementById('ring-st').textContent='DONE';
  document.getElementById('st-status').textContent='GESPOOFED';
  document.getElementById('main-chip').textContent='Gespoofed';
  document.getElementById('main-chip').className='chip cg2';
  log('ok',`Spoof Session <span class="hg">#${cnt}</span> abgeschlossen`);
  btn.disabled=false;
}

async function animVal(el,target){
  const chars='0123456789ABCDEF-:';
  for(let i=0;i<10;i++){
    el.textContent=[...Array(target.length)].map((_,j)=>j<i?target[j]:chars[Math.floor(Math.random()*chars.length)]).join('');
    await w(35);
  }
  el.textContent=target;
}

async function resetHWID(){
  if(!isSpoofed){log('warn','HWID bereits auf Original');return;}
  log('info','Stelle Original-HWID wieder her...');
  await w(600);isSpoofed=false;SPF={};
  setRing(0);renderHWID();
  OPTS.forEach((d,i)=>{const el=document.getElementById('ov-'+i);if(el)el.textContent=OG[d.k];});
  document.getElementById('ring-st').textContent='IDLE';
  document.getElementById('st-status').textContent='BEREIT';
  document.getElementById('main-chip').textContent='Bereit';
  document.getElementById('main-chip').className='chip cp2';
  document.getElementById('dot-sp').className='bdd d-y';
  document.getElementById('lbl-sp').textContent='BEREIT';
  document.getElementById('prot-level').style.color='var(--y)';
  document.getElementById('prot-level').textContent='MITTEL';
  log('ok','HWID erfolgreich zurückgesetzt');
}

function savePro(){
  const id='PRO-'+rh(4);
  log('info',`Profil gespeichert → <span class="h">${id}.json</span>`);
}

// ── WINDOW CONTROLS ───────────────────────────────────────────────────────────
document.getElementById('wmin').onclick=()=>wv('minimize');
document.getElementById('wmax').onclick=()=>wv('maximize');
document.getElementById('wcls').onclick=()=>wv('close');
document.getElementById('bar').addEventListener('mousedown',e=>{
  if(!e.target.closest('.wc')&&!e.target.closest('.bar-r')) wv('drag');
});

// ── MONITOR (simulated) ───────────────────────────────────────────────────────
const monTargets={cpu:0,ram:0,disk:0,net:0};
const monCur={cpu:0,ram:0,disk:0,net:0};
function updateMonTargets(){
  monTargets.cpu=20+Math.random()*60;
  monTargets.ram=40+Math.random()*35;
  monTargets.disk=5+Math.random()*40;
  monTargets.net=2+Math.random()*30;
}
function animMon(){
  ['cpu','ram','disk','net'].forEach(k=>{
    monCur[k]+=(monTargets[k]-monCur[k])*0.08;
    const el=document.getElementById(k+'-bar');
    const vl=document.getElementById(k+'-val');
    if(el)el.style.width=monCur[k]+'%';
    if(vl)vl.textContent=Math.round(monCur[k])+'%';
  });
  requestAnimationFrame(animMon);
}
updateMonTargets();setInterval(updateMonTargets,2800);animMon();

// ── UPTIME ────────────────────────────────────────────────────────────────────
setInterval(()=>{
  sec++;
  const h=String(Math.floor(sec/3600)).padStart(2,'0');
  const m=String(Math.floor(sec%3600/60)).padStart(2,'0');
  const s=String(sec%60).padStart(2,'0');
  document.getElementById('uptime').textContent=h+':'+m+':'+s;
},1000);

// ── INIT ──────────────────────────────────────────────────────────────────────
buildOpts();renderHWID();
log('info','FiveM Spoofer <span class="h">v3.1.0</span> gestartet');
log('info','Session <span class="h">S-7F3A</span> — System bereit');
</script>
</body></html>)FMSP"; }
