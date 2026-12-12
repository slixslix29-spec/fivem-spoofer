#include "bios.h"
#include "registry.h"
#include <windows.h>
#include <combaseapi.h>
#include <random>

static const wchar_t kBios[]   = L"HARDWARE\\DESCRIPTION\\System\\BIOS";
static const wchar_t kCrypto[] = L"SOFTWARE\\Microsoft\\Cryptography";

namespace Bios {

BiosInfo Query() {
    BiosInfo info;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"SystemManufacturer",   info.manufacturer);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"SystemProductName",    info.productName);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"SystemVersion",        info.systemVersion);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"SystemSerialNumber",   info.systemSerial);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"BIOSVendor",           info.biosVendor);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"BIOSVersion",          info.biosVersion);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"BIOSReleaseDate",      info.biosDate);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"BaseBoardManufacturer",info.baseBoardMfr);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"BaseBoardProduct",     info.baseBoardProduct);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kBios, L"BaseBoardVersion",     info.baseBoardVersion);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCrypto, L"MachineGuid",        info.machineGuid);
    return info;
}

std::wstring GenerateSerial(int len) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFF);
    std::wstring s;
    for (int i = 0; i < len / 4; ++i) {
        wchar_t buf[8];
        swprintf_s(buf, L"%04X", d(rng));
        s += buf;
    }
    return s;
}

std::wstring GenerateGuid() {
    GUID g;
    CoCreateGuid(&g);
    wchar_t buf[48];
    swprintf_s(buf, L"{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
        g.Data1, g.Data2, g.Data3,
        g.Data4[0], g.Data4[1],
        g.Data4[2], g.Data4[3], g.Data4[4],
        g.Data4[5], g.Data4[6], g.Data4[7]);
    return buf;
}

bool SpoofAll() {
    std::wstring serial8  = GenerateSerial(8);
    std::wstring serial16 = GenerateSerial(16);
    std::wstring guid     = GenerateGuid();

    Registry::WriteString(HKEY_LOCAL_MACHINE, kBios, L"SystemSerialNumber",    serial8);
    Registry::WriteString(HKEY_LOCAL_MACHINE, kBios, L"BaseBoardProduct",      serial16);
    Registry::WriteString(HKEY_LOCAL_MACHINE, kBios, L"BaseBoardVersion",      L"Rev " + serial8.substr(0,4));
    Registry::WriteString(HKEY_LOCAL_MACHINE, kBios, L"SystemProductName",     L"System Product Name");
    Registry::WriteString(HKEY_LOCAL_MACHINE, kBios, L"BIOSVersion",
        serial8.substr(0,2) + L"." + serial8.substr(2,2));

    Registry::WriteString(HKEY_LOCAL_MACHINE, kCrypto, L"MachineGuid", guid);

    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Control\\ComputerName\\ComputerName",
        L"ComputerName", L"DESKTOP-" + serial8.substr(0,7));
    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Control\\ComputerName\\ActiveComputerName",
        L"ComputerName", L"DESKTOP-" + serial8.substr(0,7));

    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        L"InstallTime", serial16);
    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        L"DigitalProductId4", serial16);
    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        L"MachineId", guid);

    return true;
}

}
