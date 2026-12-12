#include "registry.h"

namespace Registry {

bool WriteString(HKEY root, const std::wstring& path, const std::wstring& name, const std::wstring& value) {
    HKEY hk;
    if (RegCreateKeyExW(root, path.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_SET_VALUE, nullptr, &hk, nullptr) != ERROR_SUCCESS) return false;
    bool ok = RegSetValueExW(hk, name.c_str(), 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()),
        static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    RegCloseKey(hk);
    return ok;
}

bool WriteDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD value) {
    HKEY hk;
    if (RegCreateKeyExW(root, path.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_SET_VALUE, nullptr, &hk, nullptr) != ERROR_SUCCESS) return false;
    bool ok = RegSetValueExW(hk, name.c_str(), 0, REG_DWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(DWORD)) == ERROR_SUCCESS;
    RegCloseKey(hk);
    return ok;
}

bool WriteQword(HKEY root, const std::wstring& path, const std::wstring& name, ULONGLONG value) {
    HKEY hk;
    if (RegCreateKeyExW(root, path.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_SET_VALUE, nullptr, &hk, nullptr) != ERROR_SUCCESS) return false;
    bool ok = RegSetValueExW(hk, name.c_str(), 0, REG_QWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(ULONGLONG)) == ERROR_SUCCESS;
    RegCloseKey(hk);
    return ok;
}

bool WriteBinary(HKEY root, const std::wstring& path, const std::wstring& name, const void* data, DWORD size) {
    HKEY hk;
    if (RegCreateKeyExW(root, path.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_SET_VALUE, nullptr, &hk, nullptr) != ERROR_SUCCESS) return false;
    bool ok = RegSetValueExW(hk, name.c_str(), 0, REG_BINARY,
        reinterpret_cast<const BYTE*>(data), size) == ERROR_SUCCESS;
    RegCloseKey(hk);
    return ok;
}

bool ReadString(HKEY root, const std::wstring& path, const std::wstring& name, std::wstring& out) {
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return false;
    bool ok = ReadStringFromKey(hk, name, out);
    RegCloseKey(hk);
    return ok;
}

bool ReadStringFromKey(HKEY hk, const std::wstring& name, std::wstring& out) {
    DWORD type = 0, size = 0;
    if (RegQueryValueExW(hk, name.c_str(), nullptr, &type, nullptr, &size) != ERROR_SUCCESS) return false;
    out.resize(size / sizeof(wchar_t) + 1);
    LONG r = RegQueryValueExW(hk, name.c_str(), nullptr, &type,
        reinterpret_cast<BYTE*>(&out[0]), &size);
    if (r != ERROR_SUCCESS) return false;
    while (!out.empty() && out.back() == L'\0') out.pop_back();
    return true;
}

bool ReadDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD& out) {
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return false;
    DWORD size = sizeof(DWORD), type = 0;
    bool ok = RegQueryValueExW(hk, name.c_str(), nullptr, &type,
        reinterpret_cast<BYTE*>(&out), &size) == ERROR_SUCCESS;
    RegCloseKey(hk);
    return ok;
}

bool ReadBinary(HKEY root, const std::wstring& path, const std::wstring& name, std::vector<BYTE>& out) {
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return false;
    DWORD type = 0, size = 0;
    if (RegQueryValueExW(hk, name.c_str(), nullptr, &type, nullptr, &size) != ERROR_SUCCESS) {
        RegCloseKey(hk); return false;
    }
    out.resize(size);
    bool ok = RegQueryValueExW(hk, name.c_str(), nullptr, &type, out.data(), &size) == ERROR_SUCCESS;
    RegCloseKey(hk);
    return ok;
}

bool DeleteValue(HKEY root, const std::wstring& path, const std::wstring& name) {
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_SET_VALUE, &hk) != ERROR_SUCCESS) return true;
    RegDeleteValueW(hk, name.c_str());
    RegCloseKey(hk);
    return true;
}

bool DeleteKey(HKEY root, const std::wstring& path) {
    RegDeleteTreeW(root, path.c_str());
    return true;
}

bool KeyExists(HKEY root, const std::wstring& path) {
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return false;
    RegCloseKey(hk);
    return true;
}

std::vector<std::wstring> EnumSubkeys(HKEY root, const std::wstring& path) {
    std::vector<std::wstring> result;
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return result;
    wchar_t name[512];
    DWORD idx = 0, len;
    while (true) {
        len = 512;
        if (RegEnumKeyExW(hk, idx++, name, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        result.push_back(name);
    }
    RegCloseKey(hk);
    return result;
}

std::vector<std::wstring> EnumValues(HKEY root, const std::wstring& path) {
    std::vector<std::wstring> result;
    HKEY hk;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS) return result;
    wchar_t name[512];
    DWORD idx = 0, len;
    while (true) {
        len = 512;
        if (RegEnumValueW(hk, idx++, name, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        result.push_back(name);
    }
    RegCloseKey(hk);
    return result;
}

}
