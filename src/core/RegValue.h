#pragma once

#include <windows.h>
#include <string>
#include <vector>

struct RegValue {
    DWORD type = REG_NONE;
    std::vector<BYTE> data;

    std::wstring ToString() const;
};

std::wstring RegTypeToString(DWORD type);
std::wstring DisplayValueName(const std::wstring& name);
