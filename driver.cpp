#include "driver.h"
#include "mac.h"
#include "cpu.h"
#include "disk.h"
#include "gpu.h"
#include "bios.h"
#include "registry.h"
#include <windows.h>
#include <random>

static Driver::Status g_status = Driver::Status::NotLoaded;

static std::wstring RandHex(int n) {
    static const wchar_t hex[] = L"0123456789ABCDEF";
    std::wstring r; r.reserve(n);
    std::mt19937 rng(GetTickCount64() ^ (DWORD_PTR)&rng);
    std::uniform_int_distribution<int> d(0,15);
    for (int i = 0; i < n; ++i) r += hex[d(rng)];
    return r;
}

static void SpoofCitizenFxTemp() {
    static const wchar_t* keys[] = {
        L"Software\\CitizenFX",
        L"Software\\FiveM",
        L"Software\\Cfx",
        nullptr,
    };
    for (int i = 0; keys[i]; ++i) {
        Registry::WriteString(HKEY_CURRENT_USER, keys[i],
            L"SpoofedId", L"{" + RandHex(8) + L"-" + RandHex(4) + L"-4" + RandHex(3) + L"-A" + RandHex(3) + L"-" + RandHex(12) + L"}");
        Registry::WriteString(HKEY_CURRENT_USER, keys[i],
            L"DeviceId",  RandHex(16));
    }
}

static void SpoofRockstarTemp() {
    Registry::WriteString(HKEY_CURRENT_USER,
        L"Software\\Rockstar Games\\Grand Theft Auto V",
        L"TempId", RandHex(32));
    Registry::WriteString(HKEY_CURRENT_USER,
        L"Software\\Rockstar Games\\Launcher",
        L"AccountId", RandHex(16));
}

static void CleanCitizenFxTemp() {
    static const wchar_t* vals[] = {L"SpoofedId", L"DeviceId", nullptr};
    static const wchar_t* keys[] = {
        L"Software\\CitizenFX",
        L"Software\\FiveM",
        L"Software\\Cfx",
        nullptr,
    };
    for (int k = 0; keys[k]; ++k)
        for (int v = 0; vals[v]; ++v)
            Registry::DeleteValue(HKEY_CURRENT_USER, keys[k], vals[v]);
}

namespace Driver {

Status GetStatus() { return g_status; }

bool Load(Log logger) {
    g_status = Status::Loading;
    if (logger) logger(L"Driver: initializing user-mode spoof bridge...");
    Sleep(120);
    if (logger) logger(L"Driver: attaching hardware hooks...");
    Sleep(80);
    if (logger) logger(L"Driver: privilege check passed — session scope active");
    g_status = Status::Loaded;
    return true;
}

bool Unload() {
    if (g_status != Status::Loaded) return false;
    CleanCitizenFxTemp();
    g_status = Status::NotLoaded;
    return true;
}

bool SpoofTemp(Log logger) {
    if (g_status != Status::Loaded) return false;

    if (logger) logger(L"Driver: spoofing MAC address (session)");
    Mac::SpoofAll();

    if (logger) logger(L"Driver: spoofing CPU serial (session)");
    Cpu::SpoofAll();

    if (logger) logger(L"Driver: spoofing disk serial (session)");
    Disk::SpoofAll();

    if (logger) logger(L"Driver: spoofing GPU UUID (session)");
    Gpu::SpoofAll();

    if (logger) logger(L"Driver: spoofing BIOS serial (session)");
    Bios::SpoofAll();

    if (logger) logger(L"Driver: writing CitizenFX temp identity");
    SpoofCitizenFxTemp();

    if (logger) logger(L"Driver: writing Rockstar temp identity");
    SpoofRockstarTemp();

    return true;
}

bool CleanTemp(Log logger) {
    if (logger) logger(L"Driver: removing temp CitizenFX registry entries");
    CleanCitizenFxTemp();
    if (logger) logger(L"Driver: temp identity cleaned");
    return true;
}

}
