#pragma once
#include <string>

namespace Cleaner {
    std::wstring GetFiveMPath();
    std::wstring GetFiveMLocal();
    bool CleanRegistry();
    bool CleanStorage();
    bool CleanCache();
    bool CleanLogs();
    bool CleanProfiles();
    bool CleanAll();
}
