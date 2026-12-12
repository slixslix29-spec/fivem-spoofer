#include "spoof.h"
#include "mac.h"
#include "cpu.h"
#include "disk.h"
#include "gpu.h"
#include "bios.h"

namespace Spoof {

Result Run(int mask, Progress cb) {
    Result r;

    if (cb) cb(L"Spoofing MAC address...", 10);
    r.mac  = (mask & COMP_MAC)  ? Mac::SpoofAll()  : true;

    if (cb) cb(L"Spoofing CPU serial...", 30);
    r.cpu  = (mask & COMP_CPU)  ? Cpu::SpoofAll()  : true;

    if (cb) cb(L"Spoofing disk serials...", 50);
    r.disk = (mask & COMP_DISK) ? Disk::SpoofAll() : true;

    if (cb) cb(L"Spoofing GPU UUID...", 70);
    r.gpu  = (mask & COMP_GPU)  ? Gpu::SpoofAll()  : true;

    if (cb) cb(L"Spoofing BIOS + MachineGuid...", 90);
    r.bios = (mask & COMP_BIOS) ? Bios::SpoofAll() : true;

    if (cb) cb(L"Complete.", 100);
    return r;
}

}
