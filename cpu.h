#pragma once
#include <string>

namespace Cpu {
    struct CpuInfo {
        std::wstring name;
        std::wstring identifier;
        std::wstring vendor;
        std::wstring processorId;
    };

    CpuInfo Query();
    std::wstring GenerateRandomProcessorId();
    std::wstring GenerateRandomIdentifier();
    bool SpoofAll();
}
