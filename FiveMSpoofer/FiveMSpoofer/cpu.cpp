#include "cpu.h"
#include "registry.h"
#include <windows.h>
#include <intrin.h>
#include <random>

static const wchar_t kCpuBase[] = L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor";
static const wchar_t kCpu0[]    = L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";
static const wchar_t kEnv[]     = L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment";

namespace Cpu {

CpuInfo Query() {
    CpuInfo info;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpu0, L"ProcessorNameString", info.name);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpu0, L"Identifier",          info.identifier);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpu0, L"VendorIdentifier",    info.vendor);
    int r[4]{};
    __cpuid(r, 1);
    wchar_t buf[20];
    swprintf_s(buf, L"%08X%08X",
        static_cast<unsigned>(r[3]),
        static_cast<unsigned>(r[0]));
    info.processorId = buf;
    return info;
}

std::wstring GenerateRandomProcessorId() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFFFu);
    wchar_t buf[18];
    swprintf_s(buf, L"BFEBFBFF%08X", d(rng));
    return buf;
}

std::wstring GenerateRandomIdentifier() {
    std::mt19937 rng(std::random_device{}());
    int fam  = std::uniform_int_distribution<int>(6, 11)(rng);
    int mod  = std::uniform_int_distribution<int>(0, 15)(rng);
    int step = std::uniform_int_distribution<int>(0,  9)(rng);
    wchar_t buf[80];
    swprintf_s(buf, L"Intel64 Family %d Model %d Stepping %d", fam, mod, step);
    return buf;
}

bool SpoofAll() {
    std::wstring newId    = GenerateRandomProcessorId();
    std::wstring newIdent = GenerateRandomIdentifier();

    for (const auto& key : Registry::EnumSubkeys(HKEY_LOCAL_MACHINE, kCpuBase)) {
        std::wstring path = std::wstring(kCpuBase) + L"\\" + key;
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"ProcessorId", newId);
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"Identifier",  newIdent);
    }

    Registry::WriteString(HKEY_LOCAL_MACHINE, kCpu0, L"ProcessorId", newId);
    Registry::WriteString(HKEY_LOCAL_MACHINE, kCpu0, L"Identifier",  newIdent);
    Registry::WriteString(HKEY_LOCAL_MACHINE, kEnv,  L"PROCESSOR_IDENTIFIER", newIdent);
    return true;
}

}
