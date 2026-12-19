#include "Snapshot.h"
#include "RegKey.h"

#include <vector>

static const int kMaxDepth = 32;

static LONG ReadValues(HKEY key, DWORD maxDataLen, KeyNode& node)
{
    std::vector<wchar_t> name(16384);
    std::vector<BYTE> data(maxDataLen + 1);
    DWORD index = 0;

    while (true) {
        DWORD nameLen = (DWORD)name.size();
        DWORD dataLen = (DWORD)data.size();
        DWORD type = 0;
        LONG rc = RegEnumValueW(key, index, name.data(), &nameLen, nullptr,
                                &type, data.data(), &dataLen);
        if (rc == ERROR_NO_MORE_ITEMS)
            return ERROR_SUCCESS;
        if (rc == ERROR_MORE_DATA) {
            data.resize(dataLen);
            continue;
        }
        if (rc != ERROR_SUCCESS)
            return rc;

        RegValue value;
        value.type = type;
        value.data.assign(data.begin(), data.begin() + dataLen);
        node.values[name.data()] = value;
        index++;
    }
}

static std::vector<std::wstring> ReadSubkeyNames(HKEY key)
{
    std::vector<std::wstring> names;
    wchar_t name[256];
    DWORD len = 256;
    for (DWORD i = 0; RegEnumKeyExW(key, i, name, &len, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; i++) {
        names.push_back(name);
        len = 256;
    }
    return names;
}

static LONG SnapshotKey(HKEY key, const SnapshotOptions& opt, int depth, const KeyNode* prev, KeyNode& out)
{
    DWORD maxDataLen = 0;
    LONG rc = RegQueryInfoKeyW(key, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                               nullptr, nullptr, &maxDataLen, nullptr, &out.lastWrite);
    if (rc != ERROR_SUCCESS)
        return rc;

    if (prev && prev->complete && CompareFileTime(&prev->lastWrite, &out.lastWrite) == 0)
        out.values = prev->values;
    else
        rc = ReadValues(key, maxDataLen, out);
    if (rc != ERROR_SUCCESS)
        return rc;

    for (const auto& name : ReadSubkeyNames(key)) {
        KeyNode& child = out.subkeys[name];
        child.complete = false;
        if (!opt.recursive || depth >= kMaxDepth)
            continue;

        const KeyNode* prevChild = nullptr;
        if (prev && prev->subkeys.count(name))
            prevChild = &prev->subkeys.at(name);

        RegKey childKey;
        if (childKey.Open(key, name, KEY_READ | opt.wowFlags) == ERROR_SUCCESS)
            child.complete = SnapshotKey(childKey.Get(), opt, depth + 1, prevChild, child) == ERROR_SUCCESS;
    }
    return ERROR_SUCCESS;
}

LONG TakeSnapshot(HKEY key, const SnapshotOptions& opt, const KeyNode* prev, KeyNode& out)
{
    return SnapshotKey(key, opt, 0, prev, out);
}
