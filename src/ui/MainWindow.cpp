#include "MainWindow.h"
#include "BrowseDialog.h"
#include "resource.h"
#include "../core/RegKey.h"

#include <commctrl.h>
#include <commdlg.h>

static const wchar_t kClassName[] = L"RegMonitorMainWindow";
static const wchar_t kWindowTitle[] = L"Монітор стану реєстру Windows";
static const wchar_t kSettingsKey[] = L"Software\\RegMonitor";
static const wchar_t kDefaultPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

static COLORREF ColorFor(ChangeType type)
{
    switch (type) {
    case ChangeType::KeyAdded:
    case ChangeType::ValueAdded:    return RGB(223, 245, 223);
    case ChangeType::KeyRemoved:
    case ChangeType::ValueRemoved:  return RGB(250, 222, 222);
    case ChangeType::ValueModified: return RGB(255, 246, 204);
    case ChangeType::TypeChanged:   return RGB(255, 228, 196);
    case ChangeType::Info:          return RGB(228, 237, 250);
    default:                        return RGB(255, 205, 205);
    }
}

static DWORD ReadDword(HKEY key, const wchar_t* name, DWORD def)
{
    DWORD value = def, size = sizeof(value);
    RegGetValueW(key, nullptr, name, RRF_RT_REG_DWORD, nullptr, &value, &size);
    return value;
}

static void WriteDword(HKEY key, const wchar_t* name, DWORD value)
{
    RegSetValueExW(key, name, 0, REG_DWORD, (const BYTE*)&value, sizeof(value));
}

MainWindow::~MainWindow()
{
    DeleteObject(font_);
    DestroyAcceleratorTable(accel_);
}

bool MainWindow::Create(HINSTANCE inst, int nCmdShow)
{
    inst_ = inst;

    HDC hdc = GetDC(nullptr);
    dpi_ = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(nullptr, hdc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProcStatic;
    wc.hInstance = inst;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = MAKEINTRESOURCEW(IDR_MAINMENU);
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(0, kClassName, kWindowTitle, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                            CW_USEDEFAULT, CW_USEDEFAULT, S(1150), S(680),
                            nullptr, nullptr, inst, this);
    if (!hwnd_)
        return false;

    ACCEL keys[] = {
        { FVIRTKEY, VK_F5, IDM_START },
        { FVIRTKEY | FSHIFT, VK_F5, IDM_STOP },
        { FVIRTKEY | FCONTROL, 'S', IDM_EXPORT },
    };
    accel_ = CreateAcceleratorTableW(keys, 3);

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    return true;
}

int MainWindow::Run()
{
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (TranslateAcceleratorW(hwnd_, accel_, &msg) || IsDialogMessageW(hwnd_, &msg))
            continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}

HWND MainWindow::CreateControl(const wchar_t* cls, const wchar_t* text, DWORD style, int id)
{
    HWND h = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0,
                             hwnd_, (HMENU)(INT_PTR)id, inst_, nullptr);
    SendMessageW(h, WM_SETFONT, (WPARAM)font_, FALSE);
    return h;
}

LRESULT CALLBACK MainWindow::WndProcStatic(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_NCCREATE) {
        MainWindow* window = (MainWindow*)((CREATESTRUCTW*)lParam)->lpCreateParams;
        window->hwnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)window);
    }
    MainWindow* self = (MainWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (self)
        return self->WndProc(msg, wParam, lParam);
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::WndProc(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        OnCreate();
        return 0;
    case WM_SIZE:
        OnSize(LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lParam)->ptMinTrackSize.x = S(880);
        ((MINMAXINFO*)lParam)->ptMinTrackSize.y = S(420);
        return 0;
    case WM_COMMAND:
        OnCommand(LOWORD(wParam));
        return 0;
    case WM_NOTIFY:
        return OnNotify((NMHDR*)lParam);
    case WM_APP_EVENTS:
        OnEventsArrived();
        return 0;
    case WM_CLOSE:
        SaveSettings();
        DestroyWindow(hwnd_);
        return 0;
    case WM_DESTROY:
        watcher_.Stop();
        logger_.Close();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd_, msg, wParam, lParam);
}

void MainWindow::OnCreate()
{
    NONCLIENTMETRICSW ncm{};
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    font_ = CreateFontIndirectW(&ncm.lfMessageFont);

    lblRoot_ = CreateControl(L"STATIC", L"Розділ:", SS_CENTERIMAGE, IDC_ROOT_LABEL);
    combo_ = CreateControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_ROOT_COMBO);
    for (const auto& r : RootKeys())
        SendMessageW(combo_, CB_ADDSTRING, 0, (LPARAM)r.name.c_str());

    lblPath_ = CreateControl(L"STATIC", L"Шлях:", SS_CENTERIMAGE, IDC_PATH_LABEL);
    edit_ = CreateControl(L"EDIT", kDefaultPath, WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, IDC_PATH_EDIT);
    browse_ = CreateControl(L"BUTTON", L"Огляд…", WS_TABSTOP, IDC_BROWSE_BTN);

    const DWORD check = BS_AUTOCHECKBOX | WS_TABSTOP;
    chkRecursive_ = CreateControl(L"BUTTON", L"Включно з підключами", check, IDC_RECURSIVE_CHK);
    chkWow32_ = CreateControl(L"BUTTON", L"32-бітне представлення (WOW6432Node)", check, IDC_WOW32_CHK);
    chkLog_ = CreateControl(L"BUTTON", L"Записувати журнал у файл", check, IDC_LOG_CHK);
    chkAutoScroll_ = CreateControl(L"BUTTON", L"Автопрокрутка", check, IDC_AUTOSCROLL_CHK);

    btnStart_ = CreateControl(L"BUTTON", L"▶ Старт", WS_TABSTOP, IDC_START_BTN);
    btnStop_ = CreateControl(L"BUTTON", L"■ Стоп", WS_TABSTOP, IDC_STOP_BTN);
    btnClear_ = CreateControl(L"BUTTON", L"Очистити", WS_TABSTOP, IDC_CLEAR_BTN);
    btnExport_ = CreateControl(L"BUTTON", L"Експорт CSV…", WS_TABSTOP, IDC_EXPORT_BTN);

    list_ = CreateControl(WC_LISTVIEWW, L"", WS_BORDER | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS |
                          LVS_SINGLESEL | WS_TABSTOP, IDC_EVENT_LIST);
    ListView_SetExtendedListViewStyle(list_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    const wchar_t* titles[] = { L"Час", L"Тип", L"Ключ", L"Значення", L"Було", L"Стало" };
    const int widths[] = { 160, 130, 340, 150, 200, 200 };
    for (int i = 0; i < 6; i++) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR)titles[i];
        col.cx = S(widths[i]);
        ListView_InsertColumn(list_, i, &col);
    }

    status_ = CreateControl(STATUSCLASSNAMEW, L"", SBARS_SIZEGRIP, IDC_STATUS_BAR);

    LoadSettings();
    UpdateUiState();
    UpdateStatus();
}

void MainWindow::OnSize(int width, int height)
{
    SendMessageW(status_, WM_SIZE, 0, 0);
    RECT r{};
    GetWindowRect(status_, &r);
    int statusHeight = r.bottom - r.top;
    int parts[2] = { width - S(260), -1 };
    SendMessageW(status_, SB_SETPARTS, 2, (LPARAM)parts);

    int m = S(8), row = S(24), btn = S(30);
    int y = m;
    MoveWindow(lblRoot_, m, y, S(55), row, TRUE);
    MoveWindow(combo_, m + S(55), y, S(210), S(300), TRUE);
    MoveWindow(lblPath_, S(287), y, S(40), row, TRUE);
    MoveWindow(edit_, S(327), y, width - S(431), row, TRUE);
    MoveWindow(browse_, width - S(98), y, S(90), row, TRUE);

    y += row + S(6);
    MoveWindow(chkRecursive_, m, y, S(185), row, TRUE);
    MoveWindow(chkWow32_, S(199), y, S(275), row, TRUE);
    MoveWindow(chkLog_, S(480), y, S(200), row, TRUE);
    MoveWindow(chkAutoScroll_, S(686), y, S(140), row, TRUE);

    y += row + S(6);
    MoveWindow(btnStart_, m, y, S(110), btn, TRUE);
    MoveWindow(btnStop_, S(124), y, S(110), btn, TRUE);
    MoveWindow(btnClear_, S(240), y, S(110), btn, TRUE);
    MoveWindow(btnExport_, S(356), y, S(130), btn, TRUE);

    y += btn + S(6);
    MoveWindow(list_, m, y, width - 2 * m, height - statusHeight - m - y, TRUE);
}

void MainWindow::OnCommand(int id)
{
    switch (id) {
    case IDC_START_BTN:
    case IDM_START:      StartMonitoring(); break;
    case IDC_STOP_BTN:
    case IDM_STOP:       StopMonitoring(true); break;
    case IDC_CLEAR_BTN:
    case IDM_CLEAR:      ClearEvents(); break;
    case IDC_EXPORT_BTN:
    case IDM_EXPORT:     ExportEvents(); break;
    case IDC_BROWSE_BTN: BrowseKey(); break;
    case IDM_ABOUT:      ShowAbout(); break;
    case IDM_EXIT:       PostMessageW(hwnd_, WM_CLOSE, 0, 0); break;
    }
}

LRESULT MainWindow::OnNotify(NMHDR* hdr)
{
    if (hdr->hwndFrom != list_)
        return 0;

    if (hdr->code == LVN_GETDISPINFOW) {
        LVITEMW& item = ((NMLVDISPINFOW*)hdr)->item;
        if (item.mask & LVIF_TEXT) {
            const ChangeEvent& e = events_[item.iItem];
            std::wstring columns[] = { FormatTime(e.time), ChangeTypeToString(e.type),
                                       e.keyPath, e.valueName, e.oldData, e.newData };
            lstrcpynW(item.pszText, columns[item.iSubItem].c_str(), item.cchTextMax);
        }
    } else if (hdr->code == NM_CUSTOMDRAW) {
        NMLVCUSTOMDRAW* draw = (NMLVCUSTOMDRAW*)hdr;
        if (draw->nmcd.dwDrawStage == CDDS_PREPAINT)
            return CDRF_NOTIFYITEMDRAW;
        if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
            draw->clrTextBk = ColorFor(events_[draw->nmcd.dwItemSpec].type);
            return CDRF_NEWFONT;
        }
    } else if (hdr->code == NM_DBLCLK) {
        int index = ((NMITEMACTIVATE*)hdr)->iItem;
        if (index >= 0)
            ShowEventDetails(index);
    }
    return 0;
}

std::vector<ChangeEvent> MainWindow::TakeQueued()
{
    std::vector<ChangeEvent> batch;
    std::lock_guard<std::mutex> lock(queueMutex_);
    batch.swap(queue_);
    return batch;
}

void MainWindow::OnEventsArrived()
{
    bool failed = false;
    for (const auto& e : TakeQueued()) {
        AddEvent(e);
        if (e.type == ChangeType::Error)
            failed = true;
    }
    RefreshList();
    if (failed)
        StopMonitoring(false);
}

void MainWindow::AddEvent(const ChangeEvent& e)
{
    if (logger_.IsOpen())
        logger_.Write(e);
    if (e.type != ChangeType::Info && e.type != ChangeType::Error)
        changeCount_++;
    events_.push_back(e);
}

void MainWindow::RefreshList()
{
    int count = (int)events_.size();
    ListView_SetItemCountEx(list_, count, LVSICF_NOSCROLL);
    if (IsChecked(chkAutoScroll_))
        ListView_EnsureVisible(list_, count - 1, FALSE);
    UpdateStatus();
}

void MainWindow::StartMonitoring()
{
    if (monitoring_)
        return;

    HKEY root = SelectedRoot();
    std::wstring path = GetPath();
    if (SplitRegistryPath(path, root, path)) {
        SendMessageW(combo_, CB_SELECTSTRING, (WPARAM)-1, (LPARAM)RootKeyName(root).c_str());
        SetWindowTextW(edit_, path.c_str());
    }

    RegistryWatcher::Config cfg;
    cfg.root = root;
    cfg.subKey = path;
    cfg.recursive = IsChecked(chkRecursive_);
    cfg.wowFlags = SelectedView();

    auto onEvent = [this](const ChangeEvent& e) {
        std::lock_guard<std::mutex> lock(queueMutex_);
        if (queue_.empty())
            PostMessageW(hwnd_, WM_APP_EVENTS, 0, 0);
        queue_.push_back(e);
    };

    std::wstring error;
    if (!watcher_.Start(cfg, onEvent, error)) {
        MessageBoxW(hwnd_, error.c_str(), L"Помилка", MB_ICONERROR);
        return;
    }
    monitoring_ = true;
    if (IsChecked(chkLog_) && !logger_.Open(LogFilePath()))
        MessageBoxW(hwnd_, L"Не вдалося відкрити файл журналу.", L"Журнал", MB_ICONWARNING);
    UpdateUiState();
    UpdateStatus();
}

void MainWindow::StopMonitoring(bool byUser)
{
    if (!monitoring_)
        return;

    watcher_.Stop();
    monitoring_ = false;

    for (const auto& e : TakeQueued())
        AddEvent(e);
    if (byUser)
        AddEvent(MakeEvent(ChangeType::Info, watcher_.WatchedPath(), L"", L"", L"Моніторинг зупинено."));
    logger_.Close();

    RefreshList();
    UpdateUiState();
}

void MainWindow::ClearEvents()
{
    ListView_SetItemCount(list_, 0);
    events_.clear();
    changeCount_ = 0;
    UpdateStatus();
}

void MainWindow::ExportEvents()
{
    wchar_t file[MAX_PATH] = L"registry_changes.csv";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFilter = L"CSV-файли (*.csv)\0*.csv\0Усі файли (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"csv";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn))
        return;

    if (Logger::ExportCsv(file, events_))
        MessageBoxW(hwnd_, L"Журнал збережено.", L"Експорт", MB_ICONINFORMATION);
    else
        MessageBoxW(hwnd_, L"Не вдалося створити файл.", L"Експорт", MB_ICONERROR);
}

void MainWindow::BrowseKey()
{
    std::wstring path = GetPath();
    if (ShowBrowseDialog(hwnd_, inst_, SelectedRoot(), SelectedView(), path))
        SetWindowTextW(edit_, path.c_str());
}

void MainWindow::ShowEventDetails(int index)
{
    const ChangeEvent& e = events_[index];
    std::wstring text = L"Час: " + FormatTime(e.time) +
                        L"\nТип: " + ChangeTypeToString(e.type) +
                        L"\nКлюч: " + e.keyPath +
                        L"\nЗначення: " + e.valueName +
                        L"\n\nБуло: " + e.oldData +
                        L"\n\nСтало: " + e.newData;
    MessageBoxW(hwnd_, text.c_str(), L"Подробиці події", MB_ICONINFORMATION);
}

void MainWindow::ShowAbout()
{
    MessageBoxW(hwnd_, L"Монітор стану реєстру Windows\n\n"
                L"Курсова робота з дисципліни «Системне програмне забезпечення».",
                L"Про програму", MB_ICONINFORMATION);
}

void MainWindow::UpdateUiState()
{
    for (HWND h : { combo_, edit_, browse_, chkRecursive_, chkWow32_, chkLog_, btnStart_ })
        EnableWindow(h, !monitoring_);
    EnableWindow(btnStop_, monitoring_);
    SetFocus(monitoring_ ? btnStop_ : btnStart_);

    EnableMenuItem(GetMenu(hwnd_), IDM_START, monitoring_ ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(GetMenu(hwnd_), IDM_STOP, monitoring_ ? MF_ENABLED : MF_GRAYED);
}

void MainWindow::UpdateStatus()
{
    std::wstring left = L"Моніторинг зупинено";
    if (monitoring_)
        left = L"Моніторинг: " + watcher_.WatchedPath();
    if (logger_.IsOpen())
        left += L"   |   Журнал: " + logger_.Path();
    std::wstring right = L"Змін: " + std::to_wstring(changeCount_) +
                         L"    Подій: " + std::to_wstring(events_.size());
    SendMessageW(status_, SB_SETTEXTW, 0, (LPARAM)left.c_str());
    SendMessageW(status_, SB_SETTEXTW, 1, (LPARAM)right.c_str());
}

HKEY MainWindow::SelectedRoot() const
{
    return RootKeys()[SendMessageW(combo_, CB_GETCURSEL, 0, 0)].hkey;
}

REGSAM MainWindow::SelectedView() const
{
    return IsChecked(chkWow32_) ? KEY_WOW64_32KEY : KEY_WOW64_64KEY;
}

bool MainWindow::IsChecked(HWND h) const
{
    return SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void MainWindow::SetChecked(HWND h, bool on)
{
    SendMessageW(h, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
}

std::wstring MainWindow::GetPath() const
{
    wchar_t buf[1024] = L"";
    GetWindowTextW(edit_, buf, 1024);
    std::wstring path = buf;
    while (!path.empty() && (path.back() == L'\\' || path.back() == L' '))
        path.pop_back();
    return path;
}

std::wstring MainWindow::LogFilePath() const
{
    wchar_t buf[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring path = buf;
    return path.substr(0, path.rfind(L'\\') + 1) + L"RegMonitor_log.csv";
}

void MainWindow::LoadSettings()
{
    RegKey key;
    key.Open(HKEY_CURRENT_USER, kSettingsKey, KEY_READ);

    SendMessageW(combo_, CB_SETCURSEL, ReadDword(key.Get(), L"Root", 1), 0);
    SetChecked(chkRecursive_, ReadDword(key.Get(), L"Recursive", 1));
    SetChecked(chkWow32_, ReadDword(key.Get(), L"Wow32", 0));
    SetChecked(chkLog_, ReadDword(key.Get(), L"Log", 0));
    SetChecked(chkAutoScroll_, ReadDword(key.Get(), L"AutoScroll", 1));

    wchar_t path[1024] = L"";
    DWORD size = sizeof(path);
    if (RegGetValueW(key.Get(), nullptr, L"Path", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS)
        SetWindowTextW(edit_, path);
}

void MainWindow::SaveSettings()
{
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kSettingsKey, 0, nullptr, 0, KEY_WRITE,
                        nullptr, &key, nullptr) != ERROR_SUCCESS)
        return;

    std::wstring path = GetPath();
    RegSetValueExW(key, L"Path", 0, REG_SZ, (const BYTE*)path.c_str(),
                   (DWORD)((path.size() + 1) * sizeof(wchar_t)));
    WriteDword(key, L"Root", (DWORD)SendMessageW(combo_, CB_GETCURSEL, 0, 0));
    WriteDword(key, L"Recursive", IsChecked(chkRecursive_));
    WriteDword(key, L"Wow32", IsChecked(chkWow32_));
    WriteDword(key, L"Log", IsChecked(chkLog_));
    WriteDword(key, L"AutoScroll", IsChecked(chkAutoScroll_));
    RegCloseKey(key);
}
