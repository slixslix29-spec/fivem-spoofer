#include "mac.h"
#include "registry.h"
#include <setupapi.h>
#include <devguid.h>
#include <cfgmgr32.h>
#include <iphlpapi.h>
#include <random>
#include <thread>
#include <chrono>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "cfgmgr32.lib")

static const wchar_t kNetClass[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4D36E972-E325-11CE-BFC1-08002BE10318}";

namespace Mac {

std::wstring GenerateRandomMac(bool unicastLocal) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> d(0, 255);
    BYTE b[6];
    for (auto& x : b) x = static_cast<BYTE>(d(rng));
    if (unicastLocal) {
        b[0] &= 0xFE;
        b[0] |= 0x02;
    }
    wchar_t buf[18];
    swprintf_s(buf, L"%02X%02X%02X%02X%02X%02X",
        b[0], b[1], b[2], b[3], b[4], b[5]);
    return buf;
}

std::vector<Adapter> EnumAdapters() {
    std::vector<Adapter> result;
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (const auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring guid, desc, friendly, current, spoofed;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", guid);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverDesc",       desc);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"FriendlyName",     friendly);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress",   current);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_SpoofedMac",      spoofed);
        if (!guid.empty() && !desc.empty())
            result.push_back({guid, desc, friendly, current, spoofed, true});
    }
    return result;
}

bool RestartAdapter(const std::wstring& targetGuid) {
    HDEVINFO hDev = SetupDiGetClassDevsW(&GUID_DEVCLASS_NET,
        nullptr, nullptr, DIGCF_PRESENT);
    if (hDev == INVALID_HANDLE_VALUE) return false;

    SP_DEVINFO_DATA dd{};
    dd.cbSize = sizeof(dd);
    bool found = false;

    for (DWORD i = 0; SetupDiEnumDeviceInfo(hDev, i, &dd); ++i) {
        HKEY hk = SetupDiOpenDevRegKey(hDev, &dd,
            DICS_FLAG_GLOBAL, 0, DIREG_DRV, KEY_READ);
        if (hk == INVALID_HANDLE_VALUE) continue;
        std::wstring id;
        Registry::ReadStringFromKey(hk, L"NetCfgInstanceId", id);
        RegCloseKey(hk);
        if (id != targetGuid) continue;

        found = true;

        SP_PROPCHANGE_PARAMS pcp{};
        pcp.ClassInstallHeader.cbSize           = sizeof(SP_CLASSINSTALL_HEADER);
        pcp.ClassInstallHeader.InstallFunction  = DIF_PROPERTYCHANGE;
        pcp.StateChange = DICS_DISABLE;
        pcp.Scope       = DICS_FLAG_CONFIGSPECIFIC;
        SetupDiSetClassInstallParamsW(hDev, &dd,
            &pcp.ClassInstallHeader, sizeof(pcp));
        SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, hDev, &dd);

        std::this_thread::sleep_for(std::chrono::milliseconds(600));

        pcp.StateChange = DICS_ENABLE;
        SetupDiSetClassInstallParamsW(hDev, &dd,
            &pcp.ClassInstallHeader, sizeof(pcp));
        SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, hDev, &dd);

        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        break;
    }

    SetupDiDestroyDeviceInfoList(hDev);
    return found;
}

bool SpoofAdapter(const std::wstring& targetGuid, const std::wstring& newMac) {
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (const auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring id;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", id);
        if (id != targetGuid) continue;
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", newMac);
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_SpoofedMac",   newMac);
        RestartAdapter(targetGuid);
        return true;
    }
    return false;
}

bool SpoofAll() {
    bool any = false;
    for (const auto& a : EnumAdapters()) {
        std::wstring newMac = GenerateRandomMac();
        if (SpoofAdapter(a.guid, newMac)) any = true;
    }
    return any;
}

}
