#pragma once
#include <windows.h>
#include <string>
#include <vector>

namespace Mac {

struct Adapter {
    std::wstring guid;
    std::wstring driverDesc;
    std::wstring friendlyName;
    std::wstring currentMac;
    std::wstring spoofedMac;
    bool         active;
};

std::wstring        GenerateRandomMac(bool unicastLocal = true);
std::vector<Adapter> EnumAdapters();
bool                RestartAdapter(const std::wstring& guid);
bool                SpoofAdapter(const std::wstring& guid, const std::wstring& newMac);
bool                SpoofAll();

}
