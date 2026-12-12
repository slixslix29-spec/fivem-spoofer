#include "cleaner.h"
#include "registry.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

static std::wstring LocalAppData() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return buf;
}

static std::wstring AppData() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf);
    return buf;
}

static void RemoveAll(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

static void RemoveFile(const fs::path& p) {
    std::error_code ec;
    fs::remove(p, ec);
}

static void ClearDir(const fs::path& dir, bool recursive = true) {
    if (!fs::exists(dir)) return;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(dir, ec)) {
        if (recursive) fs::remove_all(e.path(), ec);
        else fs::remove(e.path(), ec);
    }
}

namespace Cleaner {

std::wstring GetFiveMPath()   { return LocalAppData() + L"\\FiveM\\FiveM.app"; }
std::wstring GetFiveMLocal()  { return LocalAppData() + L"\\FiveM"; }

bool CleanRegistry() {
    static const struct { HKEY root; const wchar_t* path; } keys[] = {
        { HKEY_CURRENT_USER,  L"Software\\CitizenFX" },
        { HKEY_LOCAL_MACHINE, L"SOFTWARE\\CitizenFX" },
        { HKEY_CURRENT_USER,  L"Software\\FiveM" },
        { HKEY_LOCAL_MACHINE, L"SOFTWARE\\FiveM" },
        { HKEY_CURRENT_USER,  L"Software\\Rockstar Games\\Grand Theft Auto V" },
        { HKEY_LOCAL_MACHINE, L"SOFTWARE\\Rockstar Games\\Grand Theft Auto V" },
        { HKEY_CURRENT_USER,  L"Software\\Classes\\fivem" },
        { HKEY_CURRENT_USER,  L"Software\\Classes\\fivem-mp" },
        { HKEY_CURRENT_USER,  L"Software\\Classes\\cfx" },
        { HKEY_CURRENT_USER,  L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\FiveM" },
    };
    for (auto& k : keys) Registry::DeleteKey(k.root, k.path);

    Registry::DeleteValue(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"FiveM");

    return true;
}

bool CleanStorage() {
    std::wstring base = GetFiveMPath();
    fs::path stor = fs::path(base) / L"storage";

    static const wchar_t* files[] = {
        L"ros_id.json",    L"cfxToken",        L"session.json",
        L"auth.json",      L"user_token.json",  L"cfx_id",
        L"ros_entitlements.json", L"entitlements.json",
        L"rockstar_ticket.json",  L"identity.json",
        L"hwid.bin",        L"hwid.dat",        L"ban.dat",
        L"ros_steam_ticket.json", L"auth_token",
        nullptr
    };

    std::error_code ec;
    for (int i = 0; files[i]; ++i)
        fs::remove(stor / files[i], ec);

    static const wchar_t* dirs[] = {
        L"ros_id", L"cfx_id", L"user_token", L"session", nullptr
    };
    for (int i = 0; dirs[i]; ++i)
        fs::remove_all(stor / dirs[i], ec);

    fs::path cit = fs::path(base) / L"citizen";
    fs::remove(cit / L"identity.json", ec);
    fs::remove(cit / L"auth.json", ec);

    return true;
}

bool CleanCache() {
    std::wstring base = GetFiveMPath();
    std::wstring local = GetFiveMLocal();

    ClearDir(fs::path(base) / L"cache");
    ClearDir(fs::path(base) / L"nui-storage");
    ClearDir(fs::path(base) / L"crashes");
    ClearDir(fs::path(local) / L"cache");

    fs::path nui = fs::path(base) / L"NUI";
    ClearDir(nui);

    std::error_code ec;
    for (auto& e : fs::directory_iterator(fs::path(base), ec)) {
        auto ext = e.path().extension().wstring();
        if (ext == L".dmp" || ext == L".mdmp") fs::remove(e.path(), ec);
    }

    return true;
}

bool CleanLogs() {
    std::wstring base = GetFiveMPath();
    fs::path logs = fs::path(base) / L"logs";
    if (fs::exists(logs)) {
        std::error_code ec;
        for (auto& e : fs::directory_iterator(logs, ec)) {
            if (e.path().extension() == L".log") {
                std::ofstream f(e.path(), std::ios::trunc);
            }
        }
    }

    RemoveAll(fs::path(base) / L"crashes");

    fs::path profileLogs = fs::path(base) / L"profiles";
    if (fs::exists(profileLogs)) {
        std::error_code ec;
        for (auto& e : fs::directory_iterator(profileLogs, ec)) {
            ClearDir(e.path() / L"logs");
        }
    }

    return true;
}

bool CleanProfiles() {
    std::wstring base = GetFiveMPath();
    fs::path profiles = fs::path(base) / L"profiles";

    std::error_code ec;
    if (!fs::exists(profiles)) return true;

    for (auto& p : fs::directory_iterator(profiles, ec)) {
        static const wchar_t* sensitive[] = {
            L"id.json", L"auth.json", L"hwid.json", L"ban.json",
            L"ros_id.json", L"cfx_id.json", nullptr
        };
        for (int i = 0; sensitive[i]; ++i)
            fs::remove(p.path() / sensitive[i], ec);
    }

    return true;
}

bool CleanAll() {
    CleanRegistry();
    CleanStorage();
    CleanCache();
    CleanLogs();
    CleanProfiles();
    return true;
}

}
