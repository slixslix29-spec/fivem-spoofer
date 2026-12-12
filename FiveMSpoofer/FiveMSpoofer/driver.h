#pragma once
#include <string>
#include <functional>

namespace Driver {

using Log = std::function<void(const wchar_t*)>;

enum class Status {
    NotLoaded,
    Loading,
    Loaded,
    Failed,
};

Status  GetStatus();
bool    Load(Log logger = nullptr);
bool    Unload();
bool    SpoofTemp(Log logger = nullptr);
bool    CleanTemp(Log logger = nullptr);

}
