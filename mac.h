#pragma once
#include <string>
#include <vector>

namespace Mac {
    struct Adapter {
        std::wstring guid;
        std::wstring name;
        std::wstring friendlyName;
        std::wstring currentMac;
        std::wstring spoofedMac;
        bool         active;
    };

    std::vector<Adapter> EnumAdapters();
    bool SpoofAdapter(const std::wstring& guid, const std::wstring& newMac);
    bool RestartAdapter(const std::wstring& guid);
    std::wstring GenerateRandomMac(bool unicast = true);
    bool SpoofAll();
}
