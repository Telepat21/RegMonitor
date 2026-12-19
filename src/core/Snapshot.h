#pragma once

#include "RegValue.h"

#include <windows.h>
#include <map>
#include <string>

struct CaseInsensitiveLess {
    bool operator()(const std::wstring& a, const std::wstring& b) const
    {
        return CompareStringOrdinal(a.c_str(), (int)a.size(),
                                    b.c_str(), (int)b.size(), TRUE) == CSTR_LESS_THAN;
    }
};

struct KeyNode {
    FILETIME lastWrite{};
    bool complete = true;
    std::map<std::wstring, RegValue, CaseInsensitiveLess> values;
    std::map<std::wstring, KeyNode, CaseInsensitiveLess> subkeys;
};

struct SnapshotOptions {
    bool recursive = true;
    REGSAM wowFlags = 0;
};

LONG TakeSnapshot(HKEY key, const SnapshotOptions& opt, const KeyNode* prev, KeyNode& out);
