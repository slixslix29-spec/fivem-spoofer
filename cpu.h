#pragma once
#include <string>

namespace Cpu {
    struct CpuInfo {
        std::wstring processorId;
        std::wstring identifier;
        std::wstring vendorId;
    };

    CpuInfo Query();
    bool SpoofProcessorId(const std::wstring& newId);
    bool SpoofIdentifier(const std::wstring& newId);
    std::wstring GenerateRandomProcessorId();
    bool SpoofAll();
    bool Restore();
}
