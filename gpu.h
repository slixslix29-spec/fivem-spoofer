#pragma once
#include <string>
#include <vector>

namespace Gpu {
    struct GpuInfo {
        std::wstring deviceKey;
        std::wstring name;
        std::wstring driverVersion;
        std::wstring uuid;
        std::wstring type;
    };

    std::vector<GpuInfo> EnumGpus();
    bool SpoofGpuUuid(const std::wstring& deviceKey, const std::wstring& newUuid, const std::wstring& type);
    std::wstring GenerateRandomUuid();
    bool SpoofAll();
}
