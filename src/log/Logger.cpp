#include "Logger.h"

static std::string ToUtf8(const std::wstring& s)
{
    int len = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string out(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], len, nullptr, nullptr);
    return out;
}

static std::wstring CsvField(const std::wstring& s)
{
    std::wstring r = L"\"";
    for (wchar_t c : s) {
        if (c == L'"')
            r += L'"';
        r += c;
    }
    return r + L"\"";
}

static std::string CsvHeader()
{
    return "\xEF\xBB\xBF" + ToUtf8(L"Час;Тип;Ключ;Значення;Було;Стало\r\n");
}

static std::string CsvLine(const ChangeEvent& e)
{
    return ToUtf8(CsvField(FormatTime(e.time)) + L";" +
                  CsvField(ChangeTypeToString(e.type)) + L";" +
                  CsvField(e.keyPath) + L";" +
                  CsvField(e.valueName) + L";" +
                  CsvField(e.oldData) + L";" +
                  CsvField(e.newData) + L"\r\n");
}

static void WriteText(HANDLE file, const std::string& text)
{
    DWORD written = 0;
    WriteFile(file, text.data(), (DWORD)text.size(), &written, nullptr);
}

bool Logger::Open(const std::wstring& path)
{
    Close();
    path_ = path;
    file_ = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file_ == INVALID_HANDLE_VALUE)
        return false;
    if (GetLastError() != ERROR_ALREADY_EXISTS)
        WriteText(file_, CsvHeader());
    return true;
}

void Logger::Close()
{
    if (IsOpen())
        CloseHandle(file_);
    file_ = INVALID_HANDLE_VALUE;
}

void Logger::Write(const ChangeEvent& e)
{
    WriteText(file_, CsvLine(e));
}

bool Logger::ExportCsv(const std::wstring& path, const std::vector<ChangeEvent>& events)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    WriteText(file, CsvHeader());
    for (const auto& e : events)
        WriteText(file, CsvLine(e));
    CloseHandle(file);
    return true;
}
