#pragma once
#include <string>

namespace Cleaner {
    bool CleanRegistry();
    bool CleanCache();
    bool CleanLogs();
    bool CleanCitizenData();
    bool CleanAll();
    std::wstring GetFiveMAppPath();
    std::wstring GetFiveMLocalPath();
}
