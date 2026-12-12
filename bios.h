#pragma once
#include <string>

namespace Bios {
    struct BiosInfo {
        std::wstring serialNumber;
        std::wstring manufacturer;
        std::wstring version;
        std::wstring baseBoardSerial;
        std::wstring machineGuid;
    };

    BiosInfo Query();
    bool SpoofSerial(const std::wstring& newSerial);
    bool SpoofBaseBoardSerial(const std::wstring& newSerial);
    bool SpoofMachineGuid(const std::wstring& newGuid);
    std::wstring GenerateRandomSerial();
    std::wstring GenerateRandomGuid();
    bool SpoofAll();
    bool Restore();
}
