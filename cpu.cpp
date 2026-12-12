#include "cpu.h"
#include "registry.h"
#include <windows.h>
#include <intrin.h>
#include <random>
#include <sstream>
#include <iomanip>

static constexpr wchar_t kCpuKey[] =
    L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";

namespace Cpu {

CpuInfo Query() {
    CpuInfo info;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpuKey, L"ProcessorNameString", info.identifier);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpuKey, L"Identifier", info.identifier);
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpuKey, L"VendorIdentifier", info.vendorId);

    int regs[4]{};
    __cpuid(regs, 1);
    wchar_t buf[64];
    swprintf_s(buf, L"%08X%08X%08X%08X",
        regs[3], regs[0], regs[1], regs[2]);
    info.processorId = buf;

    return info;
}

std::wstring GenerateRandomProcessorId() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFFF);
    wchar_t buf[64];
    swprintf_s(buf, L"BFEBFBFF%08X%08X%08X",
        d(rng), d(rng), d(rng));
    return buf;
}

bool SpoofProcessorId(const std::wstring& newId) {
    bool ok = true;
    ok &= Registry::WriteString(HKEY_LOCAL_MACHINE, kCpuKey, L"ProcessorId", newId);

    auto subkeys = Registry::EnumSubkeys(HKEY_LOCAL_MACHINE,
        L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor");
    for (auto& key : subkeys) {
        std::wstring path = std::wstring(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\") + key;
        Registry::WriteString(HKEY_LOCAL_MACHINE, path, L"ProcessorId", newId);
    }

    return ok;
}

bool SpoofIdentifier(const std::wstring& newId) {
    return Registry::WriteString(HKEY_LOCAL_MACHINE, kCpuKey, L"Identifier", newId);
}

bool SpoofAll() {
    std::wstring newId = GenerateRandomProcessorId();
    bool ok = true;
    ok &= SpoofProcessorId(newId);

    Registry::WriteString(HKEY_LOCAL_MACHINE, kCpuKey,
        L"_OriginalProcessorId", Query().processorId);

    return ok;
}

bool Restore() {
    std::wstring orig;
    Registry::ReadString(HKEY_LOCAL_MACHINE, kCpuKey, L"_OriginalProcessorId", orig);
    if (orig.empty()) return true;
    bool ok = SpoofProcessorId(orig);
    Registry::DeleteValue(HKEY_LOCAL_MACHINE, kCpuKey, L"_OriginalProcessorId");
    return ok;
}

}
