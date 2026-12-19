#include "RegKey.h"

#include <cwchar>

LONG RegKey::Open(HKEY root, const std::wstring& subKey, REGSAM sam)
{
    Close();
    return RegOpenKeyExW(root, subKey.c_str(), 0, sam, &h_);
}

void RegKey::Close()
{
    if (h_)
        RegCloseKey(h_);
    h_ = nullptr;
}

const std::vector<RootKeyInfo>& RootKeys()
{
    static const std::vector<RootKeyInfo> roots = {
        { L"HKEY_CLASSES_ROOT",   L"HKCR", HKEY_CLASSES_ROOT },
        { L"HKEY_CURRENT_USER",   L"HKCU", HKEY_CURRENT_USER },
        { L"HKEY_LOCAL_MACHINE",  L"HKLM", HKEY_LOCAL_MACHINE },
        { L"HKEY_USERS",          L"HKU",  HKEY_USERS },
        { L"HKEY_CURRENT_CONFIG", L"HKCC", HKEY_CURRENT_CONFIG },
    };
    return roots;
}

std::wstring RootKeyName(HKEY root)
{
    for (const auto& r : RootKeys()) {
        if (r.hkey == root)
            return r.name;
    }
    return L"";
}

bool SplitRegistryPath(const std::wstring& path, HKEY& root, std::wstring& subKey)
{
    size_t slash = path.find(L'\\');
    std::wstring head = path.substr(0, slash);
    for (const auto& r : RootKeys()) {
        if (_wcsicmp(head.c_str(), r.name.c_str()) == 0 ||
            _wcsicmp(head.c_str(), r.shortName.c_str()) == 0) {
            root = r.hkey;
            subKey = (slash == std::wstring::npos) ? L"" : path.substr(slash + 1);
            return true;
        }
    }
    return false;
}

std::wstring JoinRegistryPath(HKEY root, const std::wstring& subKey)
{
    if (subKey.empty())
        return RootKeyName(root);
    return RootKeyName(root) + L"\\" + subKey;
}

std::wstring ErrorToString(LONG code)
{
    wchar_t buf[512] = L"";
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, code, 0, buf, 512, nullptr);
    return buf + std::wstring(L"(код ") + std::to_wstring(code) + L")";
}
