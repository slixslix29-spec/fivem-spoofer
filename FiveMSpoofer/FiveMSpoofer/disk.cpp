#include "disk.h"
#include "registry.h"
#include <winioctl.h>
#include <random>
#include <cstring>

#pragma comment(lib, "advapi32.lib")

namespace Disk {

std::wstring GenerateRandomSerial() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFu);
    wchar_t buf[32];
    swprintf_s(buf, L"%06X%06X%06X", d(rng), d(rng), d(rng));
    return buf;
}

uint32_t GenerateRandomVolumeSerial() {
    std::mt19937 rng(std::random_device{}());
    return std::uniform_int_distribution<uint32_t>(0x10000000u, 0xFFFFFFFFu)(rng);
}

std::vector<DriveInfo> EnumDrives() {
    std::vector<DriveInfo> result;
    DWORD drives = GetLogicalDrives();
    wchar_t sysDir[4]{};
    GetSystemDirectoryW(sysDir, 4);

    for (int i = 0; i < 26; ++i) {
        if (!(drives & (1u << i))) continue;
        wchar_t root[4] = {static_cast<wchar_t>(L'A' + i), L':', L'\\', 0};
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;

        DriveInfo info{};
        info.letter     = static_cast<wchar_t>(L'A' + i);
        info.devicePath = std::wstring(L"\\\\.\\") + info.letter + L":";
        info.isSystem   = (towupper(sysDir[0]) == towupper(info.letter));

        wchar_t volName[MAX_PATH], fsName[32];
        DWORD serial = 0;
        if (GetVolumeInformationW(root, volName, MAX_PATH,
                &serial, nullptr, nullptr, fsName, 32)) {
            info.volumeSerial = serial;
            info.fsType       = fsName;
        }

        HANDLE hDev = CreateFileW(info.devicePath.c_str(), 0,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, 0, nullptr);
        if (hDev != INVALID_HANDLE_VALUE) {
            STORAGE_PROPERTY_QUERY q{};
            q.PropertyId = StorageDeviceProperty;
            q.QueryType  = PropertyStandardQuery;
            BYTE buf[1024]{};
            DWORD returned = 0;
            if (DeviceIoControl(hDev, IOCTL_STORAGE_QUERY_PROPERTY,
                    &q, sizeof(q), buf, sizeof(buf), &returned, nullptr)) {
                auto* desc = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*>(buf);
                auto readStr = [&](DWORD offset, std::wstring& out) {
                    if (!offset || offset >= returned) return;
                    const char* s = reinterpret_cast<char*>(buf) + offset;
                    int len = 0;
                    while (s[len] && len < 64) ++len;
                    out.assign(s, s + len);
                    while (!out.empty() && out.back() == L' ') out.pop_back();
                };
                readStr(desc->SerialNumberOffset, info.serial);
                readStr(desc->ProductIdOffset,    info.model);
            }
            CloseHandle(hDev);
        }
        result.push_back(std::move(info));
    }
    return result;
}

bool WriteVolumeSerial(wchar_t letter, uint32_t newSerial) {
    std::wstring path = std::wstring(L"\\\\.\\") + letter + L":";
    HANDLE hVol = CreateFileW(path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING,
        FILE_FLAG_NO_BUFFERING, nullptr);
    if (hVol == INVALID_HANDLE_VALUE) return false;

    BYTE sector[512]{};
    DWORD bytesRead = 0;
    bool ok = false;

    if (ReadFile(hVol, sector, 512, &bytesRead, nullptr) && bytesRead == 512) {
        const bool isNtfs  = (memcmp(sector + 3,  "NTFS    ", 8) == 0);
        const bool isFat32 = (memcmp(sector + 82, "FAT32   ", 8) == 0);
        const bool isFat16 = (memcmp(sector + 54, "FAT16   ", 8) == 0);

        if (isNtfs) {
            uint64_t current;
            memcpy(&current, sector + 0x48, 8);
            uint64_t fresh = (current & 0xFFFFFFFF00000000ULL) | newSerial;
            memcpy(sector + 0x48, &fresh, 8);
        } else if (isFat32) {
            memcpy(sector + 0x43, &newSerial, 4);
        } else if (isFat16) {
            memcpy(sector + 0x27, &newSerial, 4);
        } else {
            CloseHandle(hVol);
            return false;
        }

        LARGE_INTEGER li{};
        SetFilePointerEx(hVol, li, nullptr, FILE_BEGIN);
        DWORD written = 0;
        ok = WriteFile(hVol, sector, 512, &written, nullptr) && written == 512;
        if (ok) FlushFileBuffers(hVol);
    }

    CloseHandle(hVol);
    return ok;
}

bool SpoofWmiDiskSerial(const std::wstring& newSerial) {
    static const wchar_t* buses[] = {
        L"SYSTEM\\CurrentControlSet\\Enum\\IDE",
        L"SYSTEM\\CurrentControlSet\\Enum\\SCSI",
        nullptr
    };
    for (int b = 0; buses[b]; ++b) {
        for (const auto& vendor : Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, buses[b])) {
            std::wstring vPath = std::wstring(buses[b]) + L"\\" + vendor;
            for (const auto& dev : Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, vPath)) {
                std::wstring dPath = vPath + L"\\" + dev;
                Registry::WriteString(HKEY_LOCAL_MACHINE,
                    dPath + L"\\Device Parameters\\Partmgr", L"DiskId", newSerial);
            }
        }
    }
    return true;
}

bool SpoofEnumDiskEntries(const std::wstring& newSerial) {
    static const wchar_t kEnum[] = L"SYSTEM\\CurrentControlSet\\Services\\disk\\Enum";
    DWORD count = 0;
    Registry::ReadDword(HKEY_LOCAL_MACHINE, kEnum, L"Count", count);
    for (DWORD i = 0; i < count; ++i) {
        wchar_t idx[16];
        swprintf_s(idx, L"%u", i);
        std::wstring val;
        Registry::ReadString(HKEY_LOCAL_MACHINE, kEnum, idx, val);
        if (val.empty()) continue;
        std::wstring devPath = L"SYSTEM\\CurrentControlSet\\Enum\\" + val;
        Registry::WriteString(HKEY_LOCAL_MACHINE, devPath,
            L"HardwareID", L"Disk&Ven_SPOOF&Prod_DISK&Rev_0001");
        Registry::WriteString(HKEY_LOCAL_MACHINE,
            devPath + L"\\Device Parameters\\Partmgr", L"DiskId", newSerial);
    }
    return true;
}

bool SpoofAll() {
    bool ok = true;
    std::wstring newSerial = GenerateRandomSerial();

    for (const auto& drive : EnumDrives()) {
        uint32_t newVol = GenerateRandomVolumeSerial();
        if (!WriteVolumeSerial(drive.letter, newVol) && drive.isSystem)
            ok = false;
    }

    SpoofWmiDiskSerial(newSerial);
    SpoofEnumDiskEntries(newSerial);

    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter\\0"
        L"\\DiskController\\0\\DiskPeripheral\\0",
        L"Identifier", newSerial);

    return ok;
}

}
