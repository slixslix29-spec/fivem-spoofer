#pragma once
#include <string>
#include <vector>

namespace Gpu {
    struct GpuInfo {
        std::wstring deviceId;
        std::wstring name;
        std::wstring driverVersion;
        std::wstring uuid;
    };

    std::vector<GpuInfo> EnumGpus();
    bool SpoofGpuUuid(const std::wstring& deviceId, const std::wstring& newUuid);
    std::wstring GenerateRandomUuid();
    bool SpoofAll();
    bool Restore();
}
