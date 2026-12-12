#include "gpu.h"
#include "registry.h"
#include <windows.h>
#include <random>
#include <sstream>
#include <iomanip>

static constexpr wchar_t kVideoClass[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4D36E968-E325-11CE-BFC1-08002BE10318}";

static constexpr wchar_t kVideoEnum[] =
    L"SYSTEM\\CurrentControlSet\\Enum\\PCI";

namespace Gpu {

std::wstring GenerateRandomUuid() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFFF);
    wchar_t buf[48];
    swprintf_s(buf, L"GPU-%08X-%04X-%04X-%04X-%012llX",
        d(rng),
        d(rng) & 0xFFFF,
        (d(rng) & 0x0FFF) | 0x4000,
        (d(rng) & 0x3FFF) | 0x8000,
        (static_cast<unsigned long long>(d(rng)) << 16) | (d(rng) & 0xFFFF));
    return buf;
}

std::vector<GpuInfo> EnumGpus() {
    std::vector<GpuInfo> result;

    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kVideoClass);
    for (auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kVideoClass) + L"\\" + key;
        std::wstring name, driver, uuid, devId;

        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverDesc", name);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverVersion", driver);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"NetCfgInstanceId", devId);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_SpoofUuid", uuid);

        if (!name.empty()) {
            result.push_back({key, name, driver, uuid});
        }
    }

    return result;
}

bool SpoofGpuUuid(const std::wstring& deviceId, const std::wstring& newUuid) {
    std::wstring path = std::wstring(kVideoClass) + L"\\" + deviceId;

    std::wstring orig;
    if (Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_OrigUuid", orig) && orig.empty()) {
        std::wstring current;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_SpoofUuid", current);
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_OrigUuid", current);
    }

    bool ok = Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_SpoofUuid", newUuid);

    auto nvKeys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Enum");
    for (auto& nk : nvKeys) {
        std::wstring nvPath = L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Enum\\" + nk;
        Registry::WriteString(HKEY_LOCAL_MACHINE, nvPath, L"GPU-UUID", newUuid);
    }

    return ok;
}

bool SpoofAll() {
    bool ok = true;
    for (auto& gpu : EnumGpus()) {
        ok &= SpoofGpuUuid(gpu.deviceId, GenerateRandomUuid());
    }
    return ok;
}

bool Restore() {
    bool ok = true;
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kVideoClass);
    for (auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kVideoClass) + L"\\" + key;
        std::wstring orig;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_OrigUuid", orig);
        if (!orig.empty()) {
            Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_SpoofUuid", orig);
            Registry::DeleteValue(HKEY_LOCAL_MACHINE, path, L"_OrigUuid");
        }
    }
    return ok;
}

}
