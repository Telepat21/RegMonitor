#pragma once

#include "../core/ChangeEvent.h"

#include <windows.h>
#include <string>
#include <vector>

class Logger {
public:
    ~Logger() { Close(); }

    bool Open(const std::wstring& path);
    void Close();
    bool IsOpen() const { return file_ != INVALID_HANDLE_VALUE; }
    std::wstring Path() const { return path_; }
    void Write(const ChangeEvent& e);

    static bool ExportCsv(const std::wstring& path, const std::vector<ChangeEvent>& events);

private:
    HANDLE file_ = INVALID_HANDLE_VALUE;
    std::wstring path_;
};
