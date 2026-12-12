#include "unlink.h"
#include "registry.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::wstring AppData() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf);
    return buf;
}

static std::wstring LocalAppData() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return buf;
}

static bool RunHidden(const std::wstring& cmd) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    std::wstring full = L"cmd.exe /c " + cmd;
    if (!CreateProcessW(nullptr, &full[0], nullptr, nullptr, FALSE,
            CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return false;
    WaitForSingleObject(pi.hProcess, 8000);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

namespace Unlink {

bool UnlinkDiscord() {
    std::wstring appdata = AppData();
    std::error_code ec;

    fs::path discordLs = fs::path(appdata) / L"discord" / L"Local Storage" / L"leveldb";
    if (fs::exists(discordLs)) {
        for (auto& e : fs::directory_iterator(discordLs, ec)) {
            std::wstring name = e.path().filename().wstring();
            for (auto& kw : {L"fivem", L"cfx", L"citizenfx", L"rockstar"}) {
                if (name.find(kw) != std::wstring::npos) {
                    fs::remove_all(e.path(), ec);
                    break;
                }
            }
        }
    }

    fs::path discordRpc = fs::path(appdata) / L"discord" / L"rpc";
    fs::remove_all(discordRpc, ec);

    fs::path discordCache = fs::path(LocalAppData()) / L"discord" / L"Cache";
    if (fs::exists(discordCache)) {
        for (auto& e : fs::directory_iterator(discordCache, ec)) {
            fs::remove(e.path(), ec);
        }
    }

    static const wchar_t* regKeys[] = {
        L"Software\\Classes\\fivem\\shell\\open\\command",
        L"Software\\Classes\\fivem",
        L"Software\\Classes\\fivem-mp\\shell\\open\\command",
        L"Software\\Classes\\fivem-mp",
        L"Software\\Classes\\cfx\\shell\\open\\command",
        L"Software\\Classes\\cfx",
        nullptr
    };
    for (int i = 0; regKeys[i]; ++i)
        Registry::DeleteKey(HKEY_CURRENT_USER, regKeys[i]);

    return true;
}

bool LogoutFiveM() {
    std::wstring local = LocalAppData();
    fs::path base = fs::path(local) / L"FiveM" / L"FiveM.app" / L"storage";
    std::error_code ec;

    static const wchar_t* tokens[] = {
        L"ros_id.json",   L"cfxToken",          L"session.json",
        L"auth.json",     L"user_token.json",    L"cfx_id",
        L"ros_entitlements.json", L"entitlements.json",
        L"rockstar_ticket.json",  L"auth_token",
        nullptr
    };
    for (int i = 0; tokens[i]; ++i)
        fs::remove(base / tokens[i], ec);

    static const wchar_t* regVals[] = {
        L"LastUser", L"AuthToken", L"RosTicket", L"SessionToken",
        L"CfxToken", L"AccessToken", nullptr
    };
    for (int i = 0; regVals[i]; ++i) {
        Registry::DeleteValue(HKEY_CURRENT_USER, L"Software\\CitizenFX", regVals[i]);
        Registry::DeleteValue(HKEY_CURRENT_USER, L"Software\\FiveM",     regVals[i]);
    }

    fs::path profiles = fs::path(local) / L"FiveM" / L"FiveM.app" / L"profiles";
    fs::remove_all(profiles, ec);

    return true;
}

bool CleanFiveMBridge() {
    std::wstring local = LocalAppData();
    std::error_code ec;

    static const wchar_t* logFiles[] = {
        L"FiveM\\FiveM.app\\logs\\discord.log",
        L"FiveM\\FiveM.app\\logs\\auth.log",
        L"FiveM\\FiveM.app\\logs\\ros.log",
        nullptr
    };
    for (int i = 0; logFiles[i]; ++i) {
        fs::path p = fs::path(local) / logFiles[i];
        if (fs::exists(p)) {
            std::ofstream f(p, std::ios::trunc);
        }
    }

    return true;
}

bool DoAll() {
    LogoutFiveM();
    UnlinkDiscord();
    CleanFiveMBridge();
    return true;
}

}
