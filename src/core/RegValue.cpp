#include "RegValue.h"

#include <cstring>
#include <cwchar>

static std::wstring BytesToString(const std::vector<BYTE>& data)
{
    std::wstring s((const wchar_t*)data.data(), data.size() / sizeof(wchar_t));
    while (!s.empty() && s.back() == L'\0')
        s.pop_back();
    return s;
}

static std::wstring MultiToString(const std::vector<BYTE>& data)
{
    std::wstring result = L"[\"";
    for (wchar_t c : BytesToString(data)) {
        if (c == L'\0')
            result += L"\" | \"";
        else
            result += c;
    }
    return result + L"\"]";
}

static std::wstring HexDump(const std::vector<BYTE>& data)
{
    const size_t maxBytes = 64;
    std::wstring s;
    wchar_t buf[8];
    for (size_t i = 0; i < data.size() && i < maxBytes; i++) {
        swprintf(buf, 8, L"%02X ", data[i]);
        s += buf;
    }
    if (data.size() > maxBytes)
        s += L"... (усього " + std::to_wstring(data.size()) + L" байт)";
    return s;
}

std::wstring RegValue::ToString() const
{
    wchar_t buf[64];

    if (type == REG_SZ || type == REG_EXPAND_SZ)
        return L"\"" + BytesToString(data) + L"\"";

    if (type == REG_MULTI_SZ)
        return MultiToString(data);

    if (type == REG_DWORD && data.size() == 4) {
        unsigned long v = 0;
        memcpy(&v, data.data(), 4);
        swprintf(buf, 64, L"%lu (0x%08lX)", v, v);
        return buf;
    }

    if (type == REG_QWORD && data.size() == 8) {
        unsigned long long v = 0;
        memcpy(&v, data.data(), 8);
        swprintf(buf, 64, L"%llu (0x%016llX)", v, v);
        return buf;
    }

    return HexDump(data);
}

std::wstring RegTypeToString(DWORD type)
{
    switch (type) {
    case REG_NONE:      return L"REG_NONE";
    case REG_SZ:        return L"REG_SZ";
    case REG_EXPAND_SZ: return L"REG_EXPAND_SZ";
    case REG_BINARY:    return L"REG_BINARY";
    case REG_DWORD:     return L"REG_DWORD";
    case REG_MULTI_SZ:  return L"REG_MULTI_SZ";
    case REG_QWORD:     return L"REG_QWORD";
    default:            return L"Тип " + std::to_wstring(type);
    }
}

std::wstring DisplayValueName(const std::wstring& name)
{
    return name.empty() ? L"(За замовчуванням)" : name;
}
