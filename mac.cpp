#include "mac.h"
#include "registry.h"
#include <windows.h>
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

std::wstring GenerateRandomMac(bool unicast) {
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 255);
    BYTE b[6];
    for (auto& x : b) x = static_cast<BYTE>(d(rng));
    if (unicast) {
        b[0] &= 0xFE;
        b[0] |= 0x02;
    }
    wchar_t buf[16];
    swprintf_s(buf, L"%02X%02X%02X%02X%02X%02X", b[0], b[1], b[2], b[3], b[4], b[5]);
    return buf;
}

std::vector<Adapter> EnumAdapters() {
    std::vector<Adapter> result;
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring guid, name, friendly, current, spoofed;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", guid);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverDesc", name);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"FriendlyName", friendly);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", current);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_SpoofedMac", spoofed);
        if (!guid.empty() && !name.empty()) {
            result.push_back({guid, name, friendly, current, spoofed, true});
        }
    }
    return result;
}

bool RestartAdapter(const std::wstring& guid) {
    HDEVINFO hDev = SetupDiGetClassDevsW(&GUID_DEVCLASS_NET, nullptr, nullptr, DIGCF_PRESENT);
    if (hDev == INVALID_HANDLE_VALUE) return false;

    SP_DEVINFO_DATA devData{};
    devData.cbSize = sizeof(devData);
    bool found = false;

    for (DWORD i = 0; SetupDiEnumDeviceInfo(hDev, i, &devData); ++i) {
        HKEY hKey = SetupDiOpenDevRegKey(hDev, &devData, DICS_FLAG_GLOBAL, 0, DIREG_DRV, KEY_READ);
        if (hKey == INVALID_HANDLE_VALUE) continue;
        std::wstring id;
        Registry::ReadStringFromKey(hKey, L"NetCfgInstanceId", id);
        RegCloseKey(hKey);
        if (id != guid) continue;

        found = true;

        SP_PROPCHANGE_PARAMS pcp{};
        pcp.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
        pcp.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
        pcp.StateChange = DICS_DISABLE;
        pcp.Scope = DICS_FLAG_CONFIGSPECIFIC;
        pcp.HwProfile = 0;
        SetupDiSetClassInstallParamsW(hDev, &devData, &pcp.ClassInstallHeader, sizeof(pcp));
        SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, hDev, &devData);

        std::this_thread::sleep_for(std::chrono::milliseconds(600));

        pcp.StateChange = DICS_ENABLE;
        SetupDiSetClassInstallParamsW(hDev, &devData, &pcp.ClassInstallHeader, sizeof(pcp));
        SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, hDev, &devData);

        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        break;
    }

    SetupDiDestroyDeviceInfoList(hDev);
    return found;
}

bool SpoofAdapter(const std::wstring& guid, const std::wstring& newMac) {
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring id;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", id);
        if (id != guid) continue;

        std::wstring current;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", current);
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", newMac);
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_SpoofedMac", newMac);

        RestartAdapter(guid);
        return true;
    }
    return false;
}

bool SpoofAll() {
    bool any = false;
    for (auto& a : EnumAdapters()) {
        std::wstring newMac = GenerateRandomMac();
        if (SpoofAdapter(a.guid, newMac)) any = true;
    }
    return any;
}

}
