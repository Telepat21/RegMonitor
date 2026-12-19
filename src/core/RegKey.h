#pragma once

#include <windows.h>
#include <string>
#include <vector>

class RegKey {
public:
    RegKey() = default;
    ~RegKey() { Close(); }
    RegKey(const RegKey&) = delete;
    RegKey& operator=(const RegKey&) = delete;

    LONG Open(HKEY root, const std::wstring& subKey, REGSAM sam);
    void Close();
    HKEY Get() const { return h_; }

private:
    HKEY h_ = nullptr;
};

struct RootKeyInfo {
    std::wstring name;
    std::wstring shortName;
    HKEY hkey;
};

const std::vector<RootKeyInfo>& RootKeys();
std::wstring RootKeyName(HKEY root);
bool SplitRegistryPath(const std::wstring& path, HKEY& root, std::wstring& subKey);
std::wstring JoinRegistryPath(HKEY root, const std::wstring& subKey);
std::wstring ErrorToString(LONG code);
