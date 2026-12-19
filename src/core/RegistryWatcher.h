#pragma once

#include "ChangeEvent.h"
#include "RegKey.h"
#include "Snapshot.h"

#include <windows.h>
#include <atomic>
#include <functional>
#include <string>
#include <thread>

class RegistryWatcher {
public:
    struct Config {
        HKEY root = HKEY_CURRENT_USER;
        std::wstring subKey;
        bool recursive = true;
        REGSAM wowFlags = 0;
    };

    using Callback = std::function<void(const ChangeEvent&)>;

    ~RegistryWatcher() { Stop(); }

    bool Start(const Config& cfg, Callback callback, std::wstring& error);
    void Stop();
    bool IsRunning() const { return running_; }
    std::wstring WatchedPath() const { return rootPath_; }

private:
    void ThreadProc();
    LONG Arm();

    Config cfg_;
    Callback callback_;
    RegKey key_;
    std::wstring rootPath_;
    HANDLE stopEvent_ = nullptr;
    HANDLE changeEvent_ = nullptr;
    std::thread thread_;
    std::atomic<bool> running_{false};
};
