#include "cleaner.h"
#include "registry.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace Cleaner {

std::wstring GetFiveMAppPath() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return std::wstring(buf) + L"\\FiveM\\FiveM.app";
}

std::wstring GetFiveMLocalPath() {
    wchar_t buf[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    return std::wstring(buf) + L"\\FiveM";
}

static void DeleteDirContents(const fs::path& dir, bool keepDirs = false) {
    if (!fs::exists(dir)) return;
    for (auto& entry : fs::directory_iterator(dir)) {
        std::error_code ec;
        if (keepDirs && entry.is_directory()) continue;
        fs::remove_all(entry.path(), ec);
    }
}

static void ClearFileContents(const fs::path& file) {
    if (!fs::exists(file)) return;
    std::ofstream f(file, std::ios::trunc);
}

bool CleanRegistry() {
    bool ok = true;

    ok &= Registry::DeleteKey(HKEY_CURRENT_USER, L"Software\\CitizenFX");
    ok &= Registry::DeleteKey(HKEY_LOCAL_MACHINE, L"SOFTWARE\\CitizenFX");
    ok &= Registry::DeleteKey(HKEY_CURRENT_USER, L"Software\\FiveM");
    ok &= Registry::DeleteKey(HKEY_LOCAL_MACHINE, L"SOFTWARE\\FiveM");

    Registry::DeleteValue(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"FiveM");

    return ok;
}

bool CleanCache() {
    std::wstring base = GetFiveMAppPath();

    fs::path cache      = fs::path(base) / L"cache";
    fs::path nui        = fs::path(base) / L"NUI";
    fs::path priv       = fs::path(base) / L"privacyMode.dat";
    fs::path gameCache  = fs::path(GetFiveMLocalPath()) / L"cache";

    DeleteDirContents(cache);
    DeleteDirContents(nui);
    DeleteDirContents(gameCache);

    std::error_code ec;
    fs::remove(priv, ec);

    return true;
}

bool CleanLogs() {
    std::wstring base = GetFiveMAppPath();
    fs::path logs = fs::path(base) / L"logs";

    if (fs::exists(logs)) {
        for (auto& entry : fs::directory_iterator(logs)) {
            if (entry.path().extension() == L".log") {
                ClearFileContents(entry.path());
            }
        }
    }

    fs::path crashLogs = fs::path(base) / L"crashes";
    DeleteDirContents(crashLogs);

    return true;
}

bool CleanCitizenData() {
    std::wstring base = GetFiveMAppPath();

    fs::path citizenDir = fs::path(base) / L"citizen";
    fs::path profileDir = fs::path(base) / L"profiles";
    fs::path storageDir = fs::path(base) / L"storage";

    std::error_code ec;

    fs::path hwid = fs::path(base) / L"hwid.bin";
    fs::remove(hwid, ec);

    fs::path identity = fs::path(base) / L"citizen" / L"identity.json";
    fs::remove(identity, ec);

    fs::path sessionStore = fs::path(base) / L"storage" / L"session.json";
    fs::remove(sessionStore, ec);

    fs::path tokenFile = fs::path(base) / L"storage" / L"ros_id.json";
    fs::remove(tokenFile, ec);

    fs::path cfxToken = fs::path(base) / L"storage" / L"cfxToken";
    fs::remove(cfxToken, ec);

    for (auto& subdir : {L"ros_id", L"cfx_id", L"user_token"}) {
        fs::path p = fs::path(base) / L"storage" / subdir;
        fs::remove_all(p, ec);
    }

    return true;
}

bool CleanAll() {
    bool ok = true;
    ok &= CleanRegistry();
    ok &= CleanCitizenData();
    ok &= CleanCache();
    ok &= CleanLogs();
    return ok;
}

}
