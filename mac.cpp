#include "mac.h"
#include "registry.h"
#include <windows.h>
#include <iphlpapi.h>
#include <winsock2.h>
#include <random>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

static constexpr wchar_t kNetClass[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4D36E972-E325-11CE-BFC1-08002BE10318}";

static std::wstring MacBytesToString(const BYTE* b) {
    wchar_t buf[20];
    swprintf_s(buf, L"%02X%02X%02X%02X%02X%02X", b[0], b[1], b[2], b[3], b[4], b[5]);
    return buf;
}

namespace Mac {

std::wstring GenerateRandomMac() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 255);

    BYTE b[6];
    for (auto& x : b) x = static_cast<BYTE>(dist(rng));
    b[0] &= 0xFE;
    b[0] |= 0x02;

    return MacBytesToString(b);
}

std::vector<Adapter> EnumAdapters() {
    std::vector<Adapter> result;

    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (auto& key : keys) {
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring guid, name, mac;

        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", guid);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverDesc", name);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", mac);

        if (!guid.empty() && !name.empty()) {
            result.push_back({guid, name, mac});
        }
    }

    return result;
}

bool SpoofAdapter(const std::wstring& guid, const std::wstring& newMac) {
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (auto& key : keys) {
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring id;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", id);
        if (id == guid) {
            Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", newMac);
            Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_OriginalNetworkAddress",
                [&]() -> std::wstring {
                    std::wstring orig;
                    Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", orig);
                    return orig.empty() ? L"DEFAULT" : orig;
                }());
            return true;
        }
    }
    return false;
}

bool RestoreAdapter(const std::wstring& guid) {
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kNetClass);
    for (auto& key : keys) {
        std::wstring path = std::wstring(kNetClass) + L"\\" + key;
        std::wstring id;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", id);
        if (id == guid) {
            std::wstring orig;
            Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_OriginalNetworkAddress", orig);
            if (orig == L"DEFAULT" || orig.empty()) {
                Registry::DeleteValue(HKEY_LOCAL_MACHINE, path, L"NetworkAddress");
            } else {
                Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"NetworkAddress", orig);
            }
            Registry::DeleteValue(HKEY_LOCAL_MACHINE, path, L"_OriginalNetworkAddress");
            return true;
        }
    }
    return false;
}

bool SpoofAll() {
    bool ok = true;
    for (auto& adapter : EnumAdapters()) {
        ok &= SpoofAdapter(adapter.guid, GenerateRandomMac());
    }
    return ok;
}

bool RestoreAll() {
    bool ok = true;
    for (auto& adapter : EnumAdapters()) {
        ok &= RestoreAdapter(adapter.guid);
    }
    return ok;
}

}
