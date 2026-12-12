#pragma once
#include <string>
#include <vector>

namespace Mac {
    struct Adapter {
        std::wstring guid;
        std::wstring name;
        std::wstring currentMac;
    };

    std::vector<Adapter> EnumAdapters();
    bool SpoofAdapter(const std::wstring& guid, const std::wstring& newMac);
    bool RestoreAdapter(const std::wstring& guid);
    std::wstring GenerateRandomMac();
    bool SpoofAll();
    bool RestoreAll();
}
