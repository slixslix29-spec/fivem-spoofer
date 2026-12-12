#include "cleaner.h"
#include "registry.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::wstring GetLocalAppData() {
    wchar_t buf[MAX_PATH]{};
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return buf;
}

static void RemoveAll(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

static void TruncateFile(const fs::path& p) {
    if (!fs::exists(p)) return;
    std::ofstream f(p, std::ios::trunc);
}

static void ClearDir(const fs::path& dir) {
    if (!fs::exists(dir)) return;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(dir, ec))
        fs::remove_all(e.path(), ec);
}

static void ClearByExtension(const fs::path& dir, const wchar_t* ext) {
    if (!fs::exists(dir)) return;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(dir, ec))
        if (e.path().extension().wstring() == ext)
            fs::remove(e.path(), ec);
}

namespace Cleaner {

std::wstring GetFiveMPath()  { return GetLocalAppData() + L"\\FiveM\\FiveM.app"; }
std::wstring GetFiveMLocal() { return GetLocalAppData() + L"\\FiveM"; }

bool CleanRegistry() {
    struct Entry { HKEY root; const wchar_t* path; };
    static const Entry keys[] = {
        {HKEY_CURRENT_USER,  L"Software\\CitizenFX"},
        {HKEY_LOCAL_MACHINE, L"SOFTWARE\\CitizenFX"},
        {HKEY_CURRENT_USER,  L"Software\\FiveM"},
        {HKEY_LOCAL_MACHINE, L"SOFTWARE\\FiveM"},
        {HKEY_CURRENT_USER,  L"Software\\Rockstar Games\\Grand Theft Auto V"},
        {HKEY_LOCAL_MACHINE, L"SOFTWARE\\Rockstar Games\\Grand Theft Auto V"},
        {HKEY_CURRENT_USER,  L"Software\\Classes\\fivem"},
        {HKEY_CURRENT_USER,  L"Software\\Classes\\fivem-mp"},
        {HKEY_CURRENT_USER,  L"Software\\Classes\\cfx"},
        {HKEY_CURRENT_USER,  L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\FiveM"},
    };
    for (const auto& k : keys) Registry::DeleteKey(k.root, k.path);
    Registry::DeleteValue(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"FiveM");
    return true;
}

bool CleanStorage() {
    fs::path stor = fs::path(GetFiveMPath()) / L"storage";
    std::error_code ec;

    static const wchar_t* files[] = {
        L"ros_id.json",    L"cfxToken",           L"session.json",
        L"auth.json",      L"user_token.json",    L"cfx_id",
        L"ros_entitlements.json",                 L"entitlements.json",
        L"rockstar_ticket.json",                  L"identity.json",
        L"hwid.bin",       L"hwid.dat",           L"ban.dat",
        L"ros_steam_ticket.json",                 L"auth_token",
        nullptr
    };
    for (int i = 0; files[i]; ++i) fs::remove(stor / files[i], ec);

    static const wchar_t* dirs[] = {
        L"ros_id", L"cfx_id", L"user_token", L"session", nullptr
    };
    for (int i = 0; dirs[i]; ++i) fs::remove_all(stor / dirs[i], ec);

    fs::path cit = fs::path(GetFiveMPath()) / L"citizen";
    fs::remove(cit / L"identity.json", ec);
    fs::remove(cit / L"auth.json",     ec);
    return true;
}

bool CleanCache() {
    fs::path app   = GetFiveMPath();
    fs::path local = GetFiveMLocal();
    ClearDir(app / L"cache");
    ClearDir(app / L"nui-storage");
    ClearDir(app / L"crashes");
    ClearDir(app / L"NUI");
    ClearDir(local / L"cache");
    ClearByExtension(app, L".dmp");
    ClearByExtension(app, L".mdmp");
    return true;
}

bool CleanLogs() {
    fs::path app = GetFiveMPath();
    fs::path logs = app / L"logs";
    if (fs::exists(logs)) {
        std::error_code ec;
        for (auto& e : fs::directory_iterator(logs, ec))
            if (e.path().extension() == L".log")
                TruncateFile(e.path());
    }
    RemoveAll(app / L"crashes");

    fs::path profiles = app / L"profiles";
    if (fs::exists(profiles)) {
        std::error_code ec;
        for (auto& p : fs::directory_iterator(profiles, ec))
            ClearDir(p.path() / L"logs");
    }
    return true;
}

bool CleanProfiles() {
    fs::path profiles = fs::path(GetFiveMPath()) / L"profiles";
    if (!fs::exists(profiles)) return true;
    std::error_code ec;
    static const wchar_t* sensitive[] = {
        L"id.json", L"auth.json", L"hwid.json", L"ban.json",
        L"ros_id.json", L"cfx_id.json", nullptr
    };
    for (auto& p : fs::directory_iterator(profiles, ec))
        for (int i = 0; sensitive[i]; ++i)
            fs::remove(p.path() / sensitive[i], ec);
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
