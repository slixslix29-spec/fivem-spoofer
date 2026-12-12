#pragma once
#include <string>
#include <vector>

namespace Disk {
    struct DriveInfo {
        std::wstring devicePath;
        std::wstring serial;
        std::wstring model;
        uint32_t     volumeSerial;
    };

    std::vector<DriveInfo> EnumDrives();
    bool SpoofDiskSerial(const std::wstring& devicePath, const std::wstring& newSerial);
    bool SpoofVolumeSerial(wchar_t driveLetter, uint32_t newSerial);
    std::wstring GenerateRandomSerial();
    uint32_t     GenerateRandomVolumeSerial();
    bool SpoofAll();
}
