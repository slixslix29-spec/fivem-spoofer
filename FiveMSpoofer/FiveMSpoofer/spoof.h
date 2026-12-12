#pragma once
#include <functional>
#include <string>

namespace Spoof {

constexpr int COMP_MAC  = 1 << 0;
constexpr int COMP_CPU  = 1 << 1;
constexpr int COMP_DISK = 1 << 2;
constexpr int COMP_GPU  = 1 << 3;
constexpr int COMP_BIOS = 1 << 4;
constexpr int COMP_ALL  = COMP_MAC | COMP_CPU | COMP_DISK | COMP_GPU | COMP_BIOS;

using Progress = std::function<void(const wchar_t* step, int percent)>;

struct Result {
    bool mac  = false;
    bool cpu  = false;
    bool disk = false;
    bool gpu  = false;
    bool bios = false;
    bool Ok() const { return mac && cpu && disk && gpu && bios; }
};

Result Run(int mask = COMP_ALL, Progress cb = nullptr);

}
