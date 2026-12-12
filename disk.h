#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace Disk {
    struct DriveInfo {
        wchar_t      letter;
        std::wstring devicePath;
        std::wstring serial;
        std::wstring model;
        std::wstring fsType;
        uint32_t     volumeSerial;
        bool         isSystem;
    };

    std::vector<DriveInfo> EnumDrives();
    bool WriteVolumeSerial(wchar_t letter, uint32_t newSerial);
    bool SpoofWmiDiskSerial(const std::wstring& devicePath, const std::wstring& newSerial);
    bool SpoofEnumDiskEntries(const std::wstring& newSerial);
    std::wstring GenerateRandomSerial();
    uint32_t     GenerateRandomVolumeSerial();
    bool SpoofAll();
}
