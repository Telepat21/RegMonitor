#pragma once

#include <windows.h>
#include <string>

bool ShowBrowseDialog(HWND owner, HINSTANCE inst, HKEY root, REGSAM wowFlags, std::wstring& path);
