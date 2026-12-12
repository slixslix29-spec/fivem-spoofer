#pragma once
#include <windows.h>
#include <string>
#include <vector>

namespace Registry {
    bool WriteString(HKEY root, const std::wstring& path, const std::wstring& name, const std::wstring& value);
    bool WriteDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD value);
    bool ReadString(HKEY root, const std::wstring& path, const std::wstring& name, std::wstring& out);
    bool DeleteValue(HKEY root, const std::wstring& path, const std::wstring& name);
    bool DeleteKey(HKEY root, const std::wstring& path);
    bool KeyExists(HKEY root, const std::wstring& path);
    std::vector<std::wstring> EnumSubkeys(HKEY root, const std::wstring& path);
    std::vector<std::wstring> EnumValues(HKEY root, const std::wstring& path);
}
