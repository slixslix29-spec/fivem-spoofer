#include "bios.h"
#include "registry.h"
#include <windows.h>
#include <combaseapi.h>
#include <random>
#include <sstream>
#include <iomanip>

static constexpr wchar_t kBiosKey[] =
    L"HARDWARE\\DESCRIPTION\\System\\BIOS";
static constexpr wchar_t kCryptoKey[] =
    L"SOFTWARE\\Microsoft\\Cryptography";
static constexpr wchar_t kComputerKey[] =
    L"SYSTEM\\CurrentControlSet\\Control\\ComputerName\\ComputerName";

namespace Bios {

BiosInfo Query() {
    BiosInfo info;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"BIOSVersion", info.version);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"SystemManufacturer", info.manufacturer);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"SystemSerialNumber", info.serialNumber);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"BaseBoardProduct", info.baseBoardSerial);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCryptoKey, L"MachineGuid", info.machineGuid);
    return info;
}

std::wstring GenerateRandomSerial() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFF);
    wchar_t buf[32];
    swprintf_s(buf, L"SN%06X%06X", d(rng), d(rng));
    return buf;
}

std::wstring GenerateRandomGuid() {
    GUID guid;
    CoCreateGuid(&guid);
    wchar_t buf[48];
    swprintf_s(buf, L"{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
        guid.Data1, guid.Data2, guid.Data3,
        guid.Data4[0], guid.Data4[1],
        guid.Data4[2], guid.Data4[3], guid.Data4[4],
        guid.Data4[5], guid.Data4[6], guid.Data4[7]);
    return buf;
}

bool SpoofSerial(const std::wstring& newSerial) {
    std::wstring orig;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"SystemSerialNumber", orig);
    if (!orig.empty())
        Registry::WriteString(HKEY_LOCAL_MACHINE, kBiosKey, L"_OrigSystemSerial", orig);

    return Registry::WriteString(HKEY_LOCAL_MACHINE, kBiosKey, L"SystemSerialNumber", newSerial);
}

bool SpoofBaseBoardSerial(const std::wstring& newSerial) {
    std::wstring orig;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"BaseBoardProduct", orig);
    if (!orig.empty())
        Registry::WriteString(HKEY_LOCAL_MACHINE, kBiosKey, L"_OrigBBSerial", orig);

    bool ok = Registry::WriteString(HKEY_LOCAL_MACHINE, kBiosKey, L"BaseBoardProduct", newSerial);
    ok &= Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter\\0\\DiskController\\0\\DiskPeripheral\\0",
        L"Identifier", newSerial);
    return ok;
}

bool SpoofMachineGuid(const std::wstring& newGuid) {
    std::wstring orig;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCryptoKey, L"MachineGuid", orig);
    if (!orig.empty())
        Registry::WriteString(HKEY_LOCAL_MACHINE, kCryptoKey, L"_OrigMachineGuid", orig);

    return Registry::WriteString(HKEY_LOCAL_MACHINE, kCryptoKey, L"MachineGuid", newGuid);
}

bool SpoofAll() {
    bool ok = true;
    ok &= SpoofSerial(GenerateRandomSerial());
    ok &= SpoofBaseBoardSerial(GenerateRandomSerial());
    ok &= SpoofMachineGuid(GenerateRandomGuid());
    return ok;
}

bool Restore() {
    bool ok = true;
    std::wstring orig;

    if (Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"_OrigSystemSerial", orig) && !orig.empty()) {
        Registry::WriteString(HKEY_LOCAL_MACHINE, kBiosKey, L"SystemSerialNumber", orig);
        Registry::DeleteValue(HKEY_LOCAL_MACHINE, kBiosKey, L"_OrigSystemSerial");
    }

    if (Registry::ReadString(HKEY_LOCAL_MACHINE, kBiosKey, L"_OrigBBSerial", orig) && !orig.empty()) {
        Registry::WriteString(HKEY_LOCAL_MACHINE, kBiosKey, L"BaseBoardProduct", orig);
        Registry::DeleteValue(HKEY_LOCAL_MACHINE, kBiosKey, L"_OrigBBSerial");
    }

    if (Registry::ReadString(HKEY_LOCAL_MACHINE, kCryptoKey, L"_OrigMachineGuid", orig) && !orig.empty()) {
        Registry::WriteString(HKEY_LOCAL_MACHINE, kCryptoKey, L"MachineGuid", orig);
        Registry::DeleteValue(HKEY_LOCAL_MACHINE, kCryptoKey, L"_OrigMachineGuid");
    }

    return ok;
}

}
