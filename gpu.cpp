#include "gpu.h"
#include "registry.h"
#include <windows.h>
#include <random>
#include <sstream>
#include <iomanip>

static const wchar_t kVideoClass[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4D36E968-E325-11CE-BFC1-08002BE10318}";

namespace Gpu {

std::wstring GenerateRandomUuid() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFFF);
    std::uniform_int_distribution<uint16_t> d16(0, 0xFFFF);
    wchar_t buf[48];
    swprintf_s(buf, L"GPU-%08X-%04X-%04X-%04X-%012llX",
        d(rng), d16(rng) & 0x0FFF | 0x4000, d16(rng) & 0x3FFF | 0x8000,
        d16(rng), (static_cast<unsigned long long>(d(rng)) << 16) | d16(rng));
    return buf;
}

static std::wstring GenBusId() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> d(0, 15);
    wchar_t buf[16];
    swprintf_s(buf, L"\\Device\\GPU%d", d(rng));
    return buf;
}

std::vector<GpuInfo> EnumGpus() {
    std::vector<GpuInfo> result;
    auto keys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kVideoClass);
    for (auto& key : keys) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kVideoClass) + L"\\" + key;
        std::wstring name, driver, uuid, type;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverDesc", name);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverVersion", driver);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_SpoofUUID", uuid);
        if (name.empty()) continue;

        bool isNv = name.find(L"NVIDIA") != std::wstring::npos ||
                    name.find(L"GeForce") != std::wstring::npos;
        bool isAmd = name.find(L"AMD") != std::wstring::npos ||
                     name.find(L"Radeon") != std::wstring::npos;
        type = isNv ? L"NVIDIA" : (isAmd ? L"AMD" : L"Generic");
        result.push_back({key, name, driver, uuid, type});
    }
    return result;
}

static bool SpoofNvidiaRegistry(const std::wstring& newUuid) {
    static const wchar_t* nvPaths[] = {
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm",
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Parameters",
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Enum",
        nullptr
    };
    for (int i = 0; nvPaths[i]; ++i) {
        Registry::WriteString(HKEY_LOCAL_MACHINE, nvPaths[i], L"GPU-UUID", newUuid);
    }

    auto nvEnum = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm");
    for (auto& sub : nvEnum) {
        std::wstring p = std::wstring(L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\") + sub;
        std::wstring subSub;
        if (sub.find(L"0x") != std::wstring::npos || sub.find(L"GPU") != std::wstring::npos) {
            Registry::WriteString(HKEY_LOCAL_MACHINE, p, L"GPU-UUID", newUuid);
        }
        auto children = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, p);
        for (auto& c : children) {
            Registry::WriteString(HKEY_LOCAL_MACHINE, p + L"\\" + c, L"GPU-UUID", newUuid);
        }
    }
    return true;
}

static bool SpoofAmdRegistry(const std::wstring& newUuid) {
    static const wchar_t* amdPaths[] = {
        L"SYSTEM\\CurrentControlSet\\Services\\amdkmdag",
        L"SYSTEM\\CurrentControlSet\\Services\\amdkmdag\\Parameters",
        nullptr
    };
    for (int i = 0; amdPaths[i]; ++i) {
        Registry::WriteString(HKEY_LOCAL_MACHINE, amdPaths[i], L"GPU-UUID", newUuid);
    }
    return true;
}

bool SpoofGpuUuid(const std::wstring& deviceKey, const std::wstring& newUuid, const std::wstring& type) {
    std::wstring path = std::wstring(kVideoClass) + L"\\" + deviceKey;
    Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_SpoofUUID", newUuid);
    Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"GPU-UUID", newUuid);
    Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"RmGpu", newUuid);

    if (type == L"NVIDIA") SpoofNvidiaRegistry(newUuid);
    if (type == L"AMD")    SpoofAmdRegistry(newUuid);

    return true;
}

bool SpoofAll() {
    bool ok = true;
    for (auto& gpu : EnumGpus()) {
        std::wstring newUuid = GenerateRandomUuid();
        ok &= SpoofGpuUuid(gpu.deviceKey, newUuid, gpu.type);
    }
    return ok;
}

}
