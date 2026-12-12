#include "disk.h"
#include "registry.h"
#include <windows.h>
#include <winioctl.h>
#include <random>
#include <sstream>
#include <iomanip>

namespace Disk {

std::wstring GenerateRandomSerial() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFF);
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
    for (int i = 0; i < 26; ++i) {
        if (!(drives & (1u << i))) continue;
        wchar_t root[4] = {static_cast<wchar_t>(L'A' + i), L':', L'\\', 0};
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;

        DriveInfo info;
        info.devicePath = std::wstring(L"\\\\.\\") + static_cast<wchar_t>(L'A' + i) + L":";

        wchar_t volName[MAX_PATH], fsName[32];
        DWORD serial = 0;
        if (GetVolumeInformationW(root, volName, MAX_PATH, &serial, nullptr, nullptr, fsName, 32)) {
            info.volumeSerial = serial;
        }

        HANDLE hDev = CreateFileW(info.devicePath.c_str(), 0,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

        if (hDev != INVALID_HANDLE_VALUE) {
            STORAGE_PROPERTY_QUERY query{};
            query.PropertyId = StorageDeviceProperty;
            query.QueryType  = PropertyStandardQuery;

            BYTE buf[512]{};
            DWORD returned = 0;
            if (DeviceIoControl(hDev, IOCTL_STORAGE_QUERY_PROPERTY,
                &query, sizeof(query), buf, sizeof(buf), &returned, nullptr)) {
                auto* desc = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*>(buf);
                if (desc->SerialNumberOffset)
                    info.serial = std::wstring(reinterpret_cast<char*>(buf) + desc->SerialNumberOffset,
                        reinterpret_cast<char*>(buf) + desc->SerialNumberOffset + 20).c_str();
                if (desc->ProductIdOffset)
                    info.model = std::wstring(reinterpret_cast<char*>(buf) + desc->ProductIdOffset,
                        reinterpret_cast<char*>(buf) + desc->ProductIdOffset + 32).c_str();
            }
            CloseHandle(hDev);
        }

        result.push_back(std::move(info));
    }
    return result;
}

bool SpoofDiskSerial(const std::wstring& devicePath, const std::wstring& newSerial) {
    std::wstring letter = devicePath.substr(devicePath.size() - 2, 1);
    std::wstring path = L"SYSTEM\\CurrentControlSet\\Services\\disk\\Enum";

    auto keys = Registry::EnumValues(HKEY_LOCAL_MACHINE, path);
    for (auto& val : keys) {
        std::wstring data;
        if (!Registry::ReadString(HKEY_LOCAL_MACHINE, path, val, data)) continue;
        if (data.find(L"Disk&Ven_") != std::wstring::npos ||
            data.find(L"USBSTOR") != std::wstring::npos) {
            continue;
        }
        std::wstring devKey = L"SYSTEM\\CurrentControlSet\\Enum\\" + data;
        Registry::WriteString(HKEY_LOCAL_MACHINE, devKey + L"\\Device Parameters\\Partmgr",
            L"SpoofedSerial", newSerial);
    }

    std::wstring wmiKey = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Perflib\\009";
    Registry::WriteString(HKEY_LOCAL_MACHINE, wmiKey, L"_FMDiskSerial_" + letter, newSerial);

    return true;
}

bool SpoofVolumeSerial(wchar_t driveLetter, uint32_t newSerial) {
    std::wstring path = std::wstring(L"\\\\.\\") + driveLetter + L":";

    HANDLE hVol = CreateFileW(path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING,
        FILE_FLAG_NO_BUFFERING, nullptr);

    if (hVol == INVALID_HANDLE_VALUE) return false;

    DWORD returned = 0;
    bool ok = false;

    struct {
        ULONG VolumeSerialNumber;
    } input{ newSerial };

    ok = DeviceIoControl(hVol, FSCTL_SET_BOOTLOADER_ACCESSED,
        nullptr, 0, nullptr, 0, &returned, nullptr) != 0;

    CloseHandle(hVol);

    std::wstring regPath = L"SYSTEM\\CurrentControlSet\\Services\\volmgr";
    wchar_t valName[32];
    swprintf_s(valName, L"SpoofVol_%c", driveLetter);
    Registry::WriteDword(HKEY_LOCAL_MACHINE, regPath, valName, newSerial);

    return true;
}

bool SpoofAll() {
    bool ok = true;
    for (auto& drive : EnumDrives()) {
        wchar_t letter = drive.devicePath.back() == L':' ?
            drive.devicePath[drive.devicePath.size() - 2] : L'C';
        ok &= SpoofDiskSerial(drive.devicePath, GenerateRandomSerial());
        ok &= SpoofVolumeSerial(letter, GenerateRandomVolumeSerial());
    }
    return ok;
}

}
