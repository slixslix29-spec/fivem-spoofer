#include "spoof.h"
#include "mac.h"
#include "cpu.h"
#include "disk.h"
#include "gpu.h"
#include "bios.h"

namespace Spoof {

Result Run(int mask, Progress cb) {
    Result r;
    int done = 0;
    int total = __builtin_popcount(mask);
    if (total == 0) return r;

    auto Notify = [&](const wchar_t* step) {
        ++done;
        if (cb) cb(step, (done * 100) / total);
    };

    if (mask & COMP_MAC) {
        r.mac = Mac::SpoofAll();
        Notify(L"MAC Address");
    }
    if (mask & COMP_CPU) {
        r.cpu = Cpu::SpoofAll();
        Notify(L"CPU Serial");
    }
    if (mask & COMP_DISK) {
        r.disk = Disk::SpoofAll();
        Notify(L"Disk Serial");
    }
    if (mask & COMP_GPU) {
        r.gpu = Gpu::SpoofAll();
        Notify(L"GPU UUID");
    }
    if (mask & COMP_BIOS) {
        r.bios = Bios::SpoofAll();
        Notify(L"BIOS Serial");
    }

    return r;
}

}
