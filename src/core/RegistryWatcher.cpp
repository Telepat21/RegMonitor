#include "RegistryWatcher.h"
#include "DiffEngine.h"

#include <utility>

bool RegistryWatcher::Start(const Config& cfg, Callback callback, std::wstring& error)
{
    cfg_ = cfg;
    callback_ = callback;
    rootPath_ = JoinRegistryPath(cfg.root, cfg.subKey);

    LONG rc = key_.Open(cfg.root, cfg.subKey, KEY_READ | cfg.wowFlags);
    if (rc != ERROR_SUCCESS) {
        error = L"Не вдалося відкрити ключ " + rootPath_ + L"\n" + ErrorToString(rc);
        return false;
    }

    stopEvent_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    changeEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    running_ = true;
    thread_ = std::thread(&RegistryWatcher::ThreadProc, this);
    return true;
}

void RegistryWatcher::Stop()
{
    if (!thread_.joinable())
        return;
    SetEvent(stopEvent_);
    thread_.join();
    CloseHandle(stopEvent_);
    CloseHandle(changeEvent_);
    key_.Close();
}

LONG RegistryWatcher::Arm()
{
    return RegNotifyChangeKeyValue(key_.Get(), cfg_.recursive,
                                   REG_NOTIFY_CHANGE_NAME | REG_NOTIFY_CHANGE_LAST_SET,
                                   changeEvent_, TRUE);
}

void RegistryWatcher::ThreadProc()
{
    SnapshotOptions opt;
    opt.recursive = cfg_.recursive;
    opt.wowFlags = cfg_.wowFlags;

    KeyNode current;
    LONG rc = Arm();
    if (rc == ERROR_SUCCESS)
        rc = TakeSnapshot(key_.Get(), opt, nullptr, current);
    if (rc == ERROR_SUCCESS) {
        size_t keys = 0, values = 0;
        CountTree(current, keys, values);
        callback_(MakeEvent(ChangeType::Info, rootPath_, L"", L"",
                            L"Моніторинг запущено. Ключів: " + std::to_wstring(keys) +
                            L", значень: " + std::to_wstring(values)));
    }

    HANDLE handles[2] = { stopEvent_, changeEvent_ };
    while (rc == ERROR_SUCCESS) {
        if (WaitForMultipleObjects(2, handles, FALSE, INFINITE) == WAIT_OBJECT_0)
            break;
        if (WaitForSingleObject(stopEvent_, 200) == WAIT_OBJECT_0)
            break;

        KeyNode next;
        rc = Arm();
        if (rc == ERROR_SUCCESS)
            rc = TakeSnapshot(key_.Get(), opt, &current, next);
        if (rc != ERROR_SUCCESS)
            break;

        for (const auto& e : DiffSnapshots(current, next, rootPath_))
            callback_(e);
        current = std::move(next);
    }

    if (rc == ERROR_KEY_DELETED)
        callback_(MakeEvent(ChangeType::Error, rootPath_, L"", L"",
                            L"Ключ видалено. Моніторинг зупинено."));
    else if (rc != ERROR_SUCCESS)
        callback_(MakeEvent(ChangeType::Error, rootPath_, L"", L"", ErrorToString(rc)));
    running_ = false;
}
