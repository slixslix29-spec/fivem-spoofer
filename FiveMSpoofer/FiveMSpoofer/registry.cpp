#include "registry.h"

namespace Registry {

static HKEY OpenForWrite(HKEY root, const std::wstring& path) {
    HKEY hk = nullptr;
    RegCreateKeyExW(root, path.c_str(), 0, nullptr,
        REG_OPTION_NON_VOLATILE, KEY_SET_VALUE | KEY_CREATE_SUB_KEY,
        nullptr, &hk, nullptr);
    return hk;
}

static HKEY OpenForRead(HKEY root, const std::wstring& path) {
    HKEY hk = nullptr;
    RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk);
    return hk;
}

bool WriteString(HKEY root, const std::wstring& path, const std::wstring& name, const std::wstring& value) {
    HKEY hk = OpenForWrite(root, path);
    if (!hk) return false;
    DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
    LSTATUS r = RegSetValueExW(hk, name.c_str(), 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()), bytes);
    RegCloseKey(hk);
    return r == ERROR_SUCCESS;
}

bool WriteDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD value) {
    HKEY hk = OpenForWrite(root, path);
    if (!hk) return false;
    LSTATUS r = RegSetValueExW(hk, name.c_str(), 0, REG_DWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(DWORD));
    RegCloseKey(hk);
    return r == ERROR_SUCCESS;
}

bool WriteQword(HKEY root, const std::wstring& path, const std::wstring& name, ULONGLONG value) {
    HKEY hk = OpenForWrite(root, path);
    if (!hk) return false;
    LSTATUS r = RegSetValueExW(hk, name.c_str(), 0, REG_QWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(ULONGLONG));
    RegCloseKey(hk);
    return r == ERROR_SUCCESS;
}

bool WriteBinary(HKEY root, const std::wstring& path, const std::wstring& name, const void* data, DWORD size) {
    HKEY hk = OpenForWrite(root, path);
    if (!hk) return false;
    LSTATUS r = RegSetValueExW(hk, name.c_str(), 0, REG_BINARY,
        static_cast<const BYTE*>(data), size);
    RegCloseKey(hk);
    return r == ERROR_SUCCESS;
}

bool ReadString(HKEY root, const std::wstring& path, const std::wstring& name, std::wstring& out) {
    HKEY hk = OpenForRead(root, path);
    if (!hk) return false;
    bool ok = ReadStringFromKey(hk, name, out);
    RegCloseKey(hk);
    return ok;
}

bool ReadStringFromKey(HKEY hk, const std::wstring& name, std::wstring& out) {
    DWORD type = 0, size = 0;
    if (RegQueryValueExW(hk, name.c_str(), nullptr, &type, nullptr, &size) != ERROR_SUCCESS)
        return false;
    if (type != REG_SZ && type != REG_EXPAND_SZ) return false;
    std::wstring buf(size / sizeof(wchar_t) + 1, L'\0');
    if (RegQueryValueExW(hk, name.c_str(), nullptr, &type,
            reinterpret_cast<BYTE*>(buf.data()), &size) != ERROR_SUCCESS)
        return false;
    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
    out = buf;
    return true;
}

bool ReadDword(HKEY root, const std::wstring& path, const std::wstring& name, DWORD& out) {
    HKEY hk = OpenForRead(root, path);
    if (!hk) return false;
    DWORD type = 0, size = sizeof(DWORD);
    LSTATUS r = RegQueryValueExW(hk, name.c_str(), nullptr, &type,
        reinterpret_cast<BYTE*>(&out), &size);
    RegCloseKey(hk);
    return r == ERROR_SUCCESS && type == REG_DWORD;
}

bool ReadBinary(HKEY root, const std::wstring& path, const std::wstring& name, std::vector<BYTE>& out) {
    HKEY hk = OpenForRead(root, path);
    if (!hk) return false;
    DWORD size = 0;
    if (RegQueryValueExW(hk, name.c_str(), nullptr, nullptr, nullptr, &size) != ERROR_SUCCESS) {
        RegCloseKey(hk); return false;
    }
    out.resize(size);
    LSTATUS r = RegQueryValueExW(hk, name.c_str(), nullptr, nullptr, out.data(), &size);
    RegCloseKey(hk);
    return r == ERROR_SUCCESS;
}

bool DeleteValue(HKEY root, const std::wstring& path, const std::wstring& name) {
    HKEY hk = nullptr;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_SET_VALUE, &hk) != ERROR_SUCCESS)
        return true;
    RegDeleteValueW(hk, name.c_str());
    RegCloseKey(hk);
    return true;
}

bool DeleteKey(HKEY root, const std::wstring& path) {
    RegDeleteTreeW(root, path.c_str());
    return true;
}

bool KeyExists(HKEY root, const std::wstring& path) {
    HKEY hk = nullptr;
    if (RegOpenKeyExW(root, path.c_str(), 0, KEY_READ, &hk) != ERROR_SUCCESS)
        return false;
    RegCloseKey(hk);
    return true;
}

std::vector<std::wstring> EnumSubkeys(HKEY root, const std::wstring& path) {
    std::vector<std::wstring> result;
    HKEY hk = OpenForRead(root, path);
    if (!hk) return result;
    wchar_t name[256];
    for (DWORD i = 0; ; ++i) {
        DWORD sz = 256;
        if (RegEnumKeyExW(hk, i, name, &sz, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;
        result.emplace_back(name, sz);
    }
    RegCloseKey(hk);
    return result;
}

std::vector<std::wstring> EnumValues(HKEY root, const std::wstring& path) {
    std::vector<std::wstring> result;
    HKEY hk = OpenForRead(root, path);
    if (!hk) return result;
    wchar_t name[256];
    for (DWORD i = 0; ; ++i) {
        DWORD sz = 256;
        if (RegEnumValueW(hk, i, name, &sz, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;
        result.emplace_back(name, sz);
    }
    RegCloseKey(hk);
    return result;
}

}
