#pragma once
#include <windows.h>
#include <string>
#include <vector>

namespace Registry {
    bool WriteString(HKEY root, const std::wstring& path, const std::wstring& name, const std::wstring& value);
    bool WriteDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD value);
    bool WriteQword(HKEY root, const std::wstring& path, const std::wstring& name, ULONGLONG value);
    bool WriteBinary(HKEY root, const std::wstring& path, const std::wstring& name, const void* data, DWORD size);
    bool ReadString(HKEY root, const std::wstring& path, const std::wstring& name, std::wstring& out);
    bool ReadDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD& out);
    bool ReadBinary(HKEY root, const std::wstring& path, const std::wstring& name, std::vector<BYTE>& out);
    bool ReadStringFromKey(HKEY hk, const std::wstring& name, std::wstring& out);
    bool DeleteValue(HKEY root, const std::wstring& path, const std::wstring& name);
    bool DeleteKey(HKEY root, const std::wstring& path);
    bool KeyExists(HKEY root, const std::wstring& path);
    std::vector<std::wstring> EnumSubkeys(HKEY root, const std::wstring& path);
    std::vector<std::wstring> EnumValues(HKEY root, const std::wstring& path);
}
