#pragma once

#include "../core/ChangeEvent.h"
#include "../core/RegistryWatcher.h"
#include "../log/Logger.h"

#include <windows.h>
#include <mutex>
#include <string>
#include <vector>

class MainWindow {
public:
    ~MainWindow();

    bool Create(HINSTANCE inst, int nCmdShow);
    int Run();

private:
    static const UINT WM_APP_EVENTS = WM_APP + 1;

    static LRESULT CALLBACK WndProcStatic(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT WndProc(UINT msg, WPARAM wParam, LPARAM lParam);

    void OnCreate();
    void OnSize(int width, int height);
    void OnCommand(int id);
    LRESULT OnNotify(NMHDR* hdr);
    void OnEventsArrived();

    void StartMonitoring();
    void StopMonitoring(bool byUser);
    void ClearEvents();
    void ExportEvents();
    void BrowseKey();
    void ShowEventDetails(int index);
    void ShowAbout();

    HWND CreateControl(const wchar_t* cls, const wchar_t* text, DWORD style, int id);
    void AddEvent(const ChangeEvent& e);
    void RefreshList();
    void UpdateUiState();
    void UpdateStatus();
    std::vector<ChangeEvent> TakeQueued();
    HKEY SelectedRoot() const;
    REGSAM SelectedView() const;
    bool IsChecked(HWND h) const;
    void SetChecked(HWND h, bool on);
    std::wstring GetPath() const;
    std::wstring LogFilePath() const;
    int S(int px) const { return MulDiv(px, dpi_, 96); }
    void LoadSettings();
    void SaveSettings();

    HINSTANCE inst_ = nullptr;
    HWND hwnd_ = nullptr;
    HACCEL accel_ = nullptr;
    HFONT font_ = nullptr;
    int dpi_ = 96;

    HWND lblRoot_ = nullptr, combo_ = nullptr, lblPath_ = nullptr, edit_ = nullptr, browse_ = nullptr;
    HWND chkRecursive_ = nullptr, chkWow32_ = nullptr, chkLog_ = nullptr, chkAutoScroll_ = nullptr;
    HWND btnStart_ = nullptr, btnStop_ = nullptr, btnClear_ = nullptr, btnExport_ = nullptr;
    HWND list_ = nullptr, status_ = nullptr;

    RegistryWatcher watcher_;
    Logger logger_;
    bool monitoring_ = false;
    std::vector<ChangeEvent> events_;
    size_t changeCount_ = 0;

    std::mutex queueMutex_;
    std::vector<ChangeEvent> queue_;
};
