#include "unlink.h"
#include "registry.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::wstring GetAppData() {
    wchar_t buf[MAX_PATH]{};
    SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf);
    return buf;
}

static std::wstring GetLocalAppData() {
    wchar_t buf[MAX_PATH]{};
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return buf;
}

static void TruncateFile(const fs::path& p) {
    if (!fs::exists(p)) return;
    std::ofstream f(p, std::ios::trunc);
}

namespace Unlink {

bool UnlinkDiscord() {
    std::wstring appdata = GetAppData();
    std::wstring local   = GetLocalAppData();
    std::error_code ec;

    fs::path ldb = fs::path(appdata) / L"discord" / L"Local Storage" / L"leveldb";
    if (fs::exists(ldb)) {
        static const wchar_t* keywords[] = {
            L"fivem", L"cfx", L"citizenfx", L"rockstar", nullptr
        };
        for (auto& e : fs::directory_iterator(ldb, ec)) {
            std::wstring name = e.path().filename().wstring();
            for (int i = 0; keywords[i]; ++i) {
                if (name.find(keywords[i]) != std::wstring::npos) {
                    fs::remove_all(e.path(), ec);
                    break;
                }
            }
        }
    }

    fs::remove_all(fs::path(appdata) / L"discord" / L"rpc", ec);

    fs::path cache = fs::path(local) / L"discord" / L"Cache";
    if (fs::exists(cache))
        for (auto& e : fs::directory_iterator(cache, ec))
            fs::remove(e.path(), ec);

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
    fs::path base = fs::path(GetLocalAppData()) / L"FiveM" / L"FiveM.app" / L"storage";
    std::error_code ec;

    static const wchar_t* tokens[] = {
        L"ros_id.json",    L"cfxToken",        L"session.json",
        L"auth.json",      L"user_token.json", L"cfx_id",
        L"ros_entitlements.json",              L"entitlements.json",
        L"rockstar_ticket.json",               L"auth_token",
        nullptr
    };
    for (int i = 0; tokens[i]; ++i) fs::remove(base / tokens[i], ec);

    static const wchar_t* regVals[] = {
        L"LastUser", L"AuthToken", L"RosTicket",
        L"SessionToken", L"CfxToken", L"AccessToken", nullptr
    };
    for (int i = 0; regVals[i]; ++i) {
        Registry::DeleteValue(HKEY_CURRENT_USER, L"Software\\CitizenFX", regVals[i]);
        Registry::DeleteValue(HKEY_CURRENT_USER, L"Software\\FiveM",     regVals[i]);
    }

    fs::path profiles = fs::path(GetLocalAppData()) / L"FiveM" / L"FiveM.app" / L"profiles";
    fs::remove_all(profiles, ec);
    return true;
}

bool CleanFiveMBridge() {
    fs::path base = fs::path(GetLocalAppData()) / L"FiveM" / L"FiveM.app" / L"logs";
    static const wchar_t* logFiles[] = {
        L"discord.log", L"auth.log", L"ros.log", nullptr
    };
    for (int i = 0; logFiles[i]; ++i)
        TruncateFile(base / logFiles[i]);
    return true;
}

bool DoAll() {
    LogoutFiveM();
    UnlinkDiscord();
    CleanFiveMBridge();
    return true;
}

}
