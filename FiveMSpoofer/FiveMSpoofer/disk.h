#pragma once
#include <windows.h>
#include <string>
#include <vector>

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

std::wstring         GenerateRandomSerial();
uint32_t             GenerateRandomVolumeSerial();
std::vector<DriveInfo> EnumDrives();
bool                 WriteVolumeSerial(wchar_t letter, uint32_t newSerial);
bool                 SpoofWmiDiskSerial(const std::wstring& newSerial);
bool                 SpoofEnumDiskEntries(const std::wstring& newSerial);
bool                 SpoofAll();

}
