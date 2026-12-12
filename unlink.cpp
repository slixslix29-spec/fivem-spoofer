#include "unlink.h"
#include "registry.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

static std::wstring GetAppDataPath() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf);
    return buf;
}

static std::wstring GetLocalAppDataPath() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return buf;
}

namespace Unlink {

bool UnlinkDiscord() {
    std::wstring appdata = GetAppDataPath();
    fs::path discordStorage = fs::path(appdata) / L"discord" / L"Local Storage" / L"leveldb";

    if (!fs::exists(discordStorage)) return true;

    std::error_code ec;
    for (auto& entry : fs::directory_iterator(discordStorage, ec)) {
        auto name = entry.path().filename().wstring();
        if (name.find(L"fivem") != std::wstring::npos ||
            name.find(L"cfx") != std::wstring::npos ||
            name.find(L"citizenfx") != std::wstring::npos) {
            fs::remove_all(entry.path(), ec);
        }
    }

    fs::path discordRpc = fs::path(appdata) / L"discord" / L"rpc";
    fs::remove_all(discordRpc, ec);

    Registry::DeleteKey(HKEY_CURRENT_USER,
        L"Software\\Classes\\fivem\\shell\\open\\command");
    Registry::DeleteKey(HKEY_CURRENT_USER,
        L"Software\\Classes\\fivem");

    return true;
}

bool CleanFiveMTokens() {
    std::wstring local = GetLocalAppDataPath();
    fs::path base = fs::path(local) / L"FiveM" / L"FiveM.app" / L"storage";

    if (!fs::exists(base)) return true;

    static const wchar_t* targets[] = {
        L"ros_id.json",
        L"cfxToken",
        L"session.json",
        L"auth.json",
        L"user_token.json",
        L"cfx_id",
        L"ros_entitlements.json",
        L"entitlements.json",
        L"rockstar_ticket.json",
        nullptr
    };

    std::error_code ec;
    for (int i = 0; targets[i]; ++i) {
        fs::remove(base / targets[i], ec);
    }

    return true;
}

bool LogoutFiveM() {
    bool ok = CleanFiveMTokens();

    std::wstring local = GetLocalAppDataPath();
    fs::path profilePath = fs::path(local) / L"FiveM" / L"FiveM.app" / L"profiles";

    std::error_code ec;
    fs::remove_all(profilePath, ec);

    Registry::DeleteValue(HKEY_CURRENT_USER,
        L"Software\\CitizenFX", L"LastUser");
    Registry::DeleteValue(HKEY_CURRENT_USER,
        L"Software\\CitizenFX", L"AuthToken");
    Registry::DeleteValue(HKEY_CURRENT_USER,
        L"Software\\CitizenFX", L"RosTicket");

    return ok;
}

bool CleanDiscordFiveMBridge() {
    std::wstring local = GetLocalAppDataPath();
    fs::path bridgeLog = fs::path(local) / L"FiveM" / L"FiveM.app" / L"logs" / L"discord.log";
    std::error_code ec;
    fs::remove(bridgeLog, ec);

    Registry::DeleteKey(HKEY_CURRENT_USER,
        L"Software\\Classes\\fivem-mp");
    Registry::DeleteKey(HKEY_CURRENT_USER,
        L"Software\\Classes\\cfx");

    return true;
}

bool DoAll() {
    bool ok = true;
    ok &= LogoutFiveM();
    ok &= UnlinkDiscord();
    ok &= CleanDiscordFiveMBridge();
    return ok;
}

}
