#pragma once
#include <functional>

namespace Spoof {
    enum : int {
        COMP_MAC  = 1 << 0,
        COMP_CPU  = 1 << 1,
        COMP_DISK = 1 << 2,
        COMP_GPU  = 1 << 3,
        COMP_BIOS = 1 << 4,
        COMP_ALL  = 0x1F
    };

    struct Result {
        bool mac  = false;
        bool cpu  = false;
        bool disk = false;
        bool gpu  = false;
        bool bios = false;
        bool ok() const { return mac && cpu && disk && gpu && bios; }
    };

    using Progress = std::function<void(const wchar_t* step, int pct)>;

    Result Run(int mask, Progress cb = nullptr);
}
