#pragma once

#include <windows.h>
#include <string>

enum class ChangeType {
    KeyAdded,
    KeyRemoved,
    ValueAdded,
    ValueRemoved,
    ValueModified,
    TypeChanged,
    Info,
    Error
};

struct ChangeEvent {
    SYSTEMTIME time{};
    ChangeType type = ChangeType::Info;
    std::wstring keyPath;
    std::wstring valueName;
    std::wstring oldData;
    std::wstring newData;
};

std::wstring ChangeTypeToString(ChangeType type);
std::wstring FormatTime(const SYSTEMTIME& time);
ChangeEvent MakeEvent(ChangeType type, const std::wstring& keyPath, const std::wstring& valueName,
                      const std::wstring& oldData, const std::wstring& newData);
