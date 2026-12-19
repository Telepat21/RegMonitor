#include "ChangeEvent.h"

#include <cwchar>

std::wstring ChangeTypeToString(ChangeType type)
{
    switch (type) {
    case ChangeType::KeyAdded:      return L"Додано ключ";
    case ChangeType::KeyRemoved:    return L"Видалено ключ";
    case ChangeType::ValueAdded:    return L"Додано значення";
    case ChangeType::ValueRemoved:  return L"Видалено значення";
    case ChangeType::ValueModified: return L"Змінено значення";
    case ChangeType::TypeChanged:   return L"Змінено тип";
    case ChangeType::Info:          return L"Інформація";
    default:                        return L"Помилка";
    }
}

std::wstring FormatTime(const SYSTEMTIME& t)
{
    wchar_t buf[64];
    swprintf(buf, 64, L"%04d-%02d-%02d %02d:%02d:%02d.%03d",
             t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    return buf;
}

ChangeEvent MakeEvent(ChangeType type, const std::wstring& keyPath, const std::wstring& valueName,
                      const std::wstring& oldData, const std::wstring& newData)
{
    ChangeEvent e;
    GetLocalTime(&e.time);
    e.type = type;
    e.keyPath = keyPath;
    e.valueName = valueName;
    e.oldData = oldData;
    e.newData = newData;
    return e;
}
