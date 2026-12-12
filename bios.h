#pragma once
#include <string>

namespace Bios {
    struct BiosInfo {
        std::wstring manufacturer;
        std::wstring productName;
        std::wstring systemVersion;
        std::wstring systemSerial;
        std::wstring biosVendor;
        std::wstring biosVersion;
        std::wstring biosDate;
        std::wstring baseBoardMfr;
        std::wstring baseBoardProduct;
        std::wstring baseBoardVersion;
        std::wstring machineGuid;
    };

    BiosInfo Query();
    std::wstring GenerateSerial(int len = 8);
    std::wstring GenerateGuid();
    bool SpoofAll();
}
