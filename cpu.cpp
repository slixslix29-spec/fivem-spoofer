#include "cpu.h"
#include "registry.h"
#include <windows.h>
#include <intrin.h>
#include <random>

static const wchar_t kCpuBase[] = L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor";
static const wchar_t kCpu0[]    = L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";

namespace Cpu {

CpuInfo Query() {
    CpuInfo info;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpu0, L"ProcessorNameString", info.name);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpu0, L"Identifier", info.identifier);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpu0, L"VendorIdentifier", info.vendor);

    int r[4]{};
    __cpuid(r, 1);
    wchar_t buf[64];
    swprintf_s(buf, L"%08X%08X", static_cast<unsigned>(r[3]), static_cast<unsigned>(r[0]));
    info.processorId = buf;

    return info;
}

std::wstring GenerateRandomProcessorId() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFFF);
    wchar_t buf[20];
    swprintf_s(buf, L"BFEBFBFF%08X", d(rng));
    return buf;
}

std::wstring GenerateRandomIdentifier() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> fam(6, 11);
    std::uniform_int_distribution<int> mod(0, 15);
    std::uniform_int_distribution<int> step(0, 9);
    wchar_t buf[80];
    swprintf_s(buf, L"Intel64 Family %d Model %d Stepping %d",
        fam(rng), mod(rng), step(rng));
    return buf;
}

bool SpoofAll() {
    std::wstring newId   = GenerateRandomProcessorId();
    std::wstring newIdent = GenerateRandomIdentifier();

    auto subkeys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kCpuBase);
    for (auto& key : subkeys) {
        std::wstring path = std::wstring(kCpuBase) + L"\\" + key;
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"ProcessorId",  newId);
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"Identifier",   newIdent);
    }

    Registry::WriteString(HKEY_LOCAL_MACHINE, kCpu0, L"ProcessorId", newId);
    Registry::WriteString(HKEY_LOCAL_MACHINE, kCpu0, L"Identifier",  newIdent);

    Registry::WriteString(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment",
        L"PROCESSOR_IDENTIFIER", newIdent);

    return true;
}

}
