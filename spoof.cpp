#include "spoof.h"
#include "mac.h"
#include "cpu.h"
#include "disk.h"
#include "gpu.h"
#include "bios.h"

namespace Spoof {

Result SpoofComponents(int mask, ProgressCallback cb) {
    Result r{};

    if (cb) cb(L"Spoofing MAC address...", 10);
    if (mask & static_cast<int>(Component::MAC)) {
        r.mac = Mac::SpoofAll();
    } else r.mac = true;

    if (cb) cb(L"Spoofing CPU serial...", 30);
    if (mask & static_cast<int>(Component::CPU)) {
        r.cpu = Cpu::SpoofAll();
    } else r.cpu = true;

    if (cb) cb(L"Spoofing disk serials...", 50);
    if (mask & static_cast<int>(Component::DISK)) {
        r.disk = Disk::SpoofAll();
    } else r.disk = true;

    if (cb) cb(L"Spoofing GPU UUID...", 70);
    if (mask & static_cast<int>(Component::GPU)) {
        r.gpu = Gpu::SpoofAll();
    } else r.gpu = true;

    if (cb) cb(L"Spoofing BIOS serials...", 90);
    if (mask & static_cast<int>(Component::BIOS)) {
        r.bios = Bios::SpoofAll();
    } else r.bios = true;

    if (cb) cb(L"Done.", 100);
    return r;
}

Result RestoreAll(ProgressCallback cb) {
    Result r{};
    if (cb) cb(L"Restoring MAC...", 10);
    r.mac = Mac::RestoreAll();
    if (cb) cb(L"Restoring CPU...", 30);
    r.cpu = Cpu::Restore();
    if (cb) cb(L"Restoring disk...", 50);
    r.disk = true;
    if (cb) cb(L"Restoring GPU...", 70);
    r.gpu = Gpu::Restore();
    if (cb) cb(L"Restoring BIOS...", 90);
    r.bios = Bios::Restore();
    if (cb) cb(L"Done.", 100);
    return r;
}

}
