#include "gpu.h"
#include "registry.h"
#include <windows.h>
#include <random>

static const wchar_t kVideoClass[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4D36E968-E325-11CE-BFC1-08002BE10318}";

namespace Gpu {

std::wstring GenerateRandomUuid() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d32(0, 0xFFFFFFFFu);
    std::uniform_int_distribution<uint16_t> d16(0, 0xFFFFu);
    wchar_t buf[48];
    swprintf_s(buf, L"GPU-%08X-%04X-%04X-%04X-%012llX",
        d32(rng),
        d16(rng) & 0x0FFFu | 0x4000u,
        d16(rng) & 0x3FFFu | 0x8000u,
        d16(rng),
        (static_cast<unsigned long long>(d32(rng)) << 16) | d16(rng));
    return buf;
}

std::vector<GpuInfo> EnumGpus() {
    std::vector<GpuInfo> result;
    for (const auto& key : Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kVideoClass)) {
        if (key == L"Properties") continue;
        std::wstring path = std::wstring(kVideoClass) + L"\\" + key;
        std::wstring name, driver, uuid;
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverDesc",    name);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"DriverVersion", driver);
        Registry::ReadString(HKEY_LOCAL_MACHINE, path, L"_SpoofUUID",    uuid);
        if (name.empty()) continue;
        bool isNv  = name.find(L"NVIDIA") != std::wstring::npos ||
                     name.find(L"GeForce") != std::wstring::npos;
        bool isAmd = name.find(L"AMD") != std::wstring::npos ||
                     name.find(L"Radeon") != std::wstring::npos;
        std::wstring type = isNv ? L"NVIDIA" : (isAmd ? L"AMD" : L"Generic");
        result.push_back({key, name, driver, uuid, type});
    }
    return result;
}

static void SpoofNvidiaRegistry(const std::wstring& newUuid) {
    static const wchar_t* paths[] = {
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm",
        L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Parameters",
        nullptr
    };
    for (int i = 0; paths[i]; ++i)
        Registry::WriteString(HKEY_LOCAL_MACHINE, paths[i], L"GPU-UUID", newUuid);

    std::wstring base = L"SYSTEM\\CurrentControlSet\\Services\\nvlddmkm";
    for (const auto& sub : Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, base)) {
        if (sub.find(L"0x") == std::wstring::npos &&
            sub.find(L"GPU") == std::wstring::npos) continue;
        std::wstring p = base + L"\\" + sub;
        Registry::WriteString(HKEY_LOCAL_MACHINE, p, L"GPU-UUID", newUuid);
        for (const auto& child : Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, p))
            Registry::WriteString(HKEY_LOCAL_MACHINE, p + L"\\" + child, L"GPU-UUID", newUuid);
    }
}

static void SpoofAmdRegistry(const std::wstring& newUuid) {
    static const wchar_t* paths[] = {
        L"SYSTEM\\CurrentControlSet\\Services\\amdkmdag",
        L"SYSTEM\\CurrentControlSet\\Services\\amdkmdag\\Parameters",
        nullptr
    };
    for (int i = 0; paths[i]; ++i)
        Registry::WriteString(HKEY_LOCAL_MACHINE, paths[i], L"GPU-UUID", newUuid);
}

bool SpoofGpuUuid(const std::wstring& deviceKey,
                  const std::wstring& newUuid,
                  const std::wstring& type) {
    std::wstring path = std::wstring(kVideoClass) + L"\\" + deviceKey;
    Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"_SpoofUUID", newUuid);
    Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"GPU-UUID",   newUuid);
    Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"RmGpu",      newUuid);
    if (type == L"NVIDIA") SpoofNvidiaRegistry(newUuid);
    if (type == L"AMD")    SpoofAmdRegistry(newUuid);
    return true;
}

bool SpoofAll() {
    bool ok = true;
    for (const auto& gpu : EnumGpus()) {
        std::wstring newUuid = GenerateRandomUuid();
        ok &= SpoofGpuUuid(gpu.deviceKey, newUuid, gpu.type);
    }
    return ok;
}

}
