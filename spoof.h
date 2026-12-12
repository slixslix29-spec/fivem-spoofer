#pragma once
#include <string>
#include <functional>

namespace Spoof {
    enum class Component {
        MAC     = 1 << 0,
        CPU     = 1 << 1,
        DISK    = 1 << 2,
        GPU     = 1 << 3,
        BIOS    = 1 << 4,
        ALL     = 0xFF
    };

    struct Result {
        bool mac;
        bool cpu;
        bool disk;
        bool gpu;
        bool bios;
        bool overall() const { return mac && cpu && disk && gpu && bios; }
    };

    using ProgressCallback = std::function<void(const wchar_t* step, int pct)>;

    Result SpoofComponents(int mask, ProgressCallback cb = nullptr);
    Result RestoreAll(ProgressCallback cb = nullptr);
}

inline Spoof::Component operator|(Spoof::Component a, Spoof::Component b) {
    return static_cast<Spoof::Component>(static_cast<int>(a) | static_cast<int>(b));
}
inline int operator&(Spoof::Component a, Spoof::Component b) {
    return static_cast<int>(a) & static_cast<int>(b);
}
