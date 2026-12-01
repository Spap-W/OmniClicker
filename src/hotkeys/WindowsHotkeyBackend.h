#pragma once

#include "hotkeys/HotkeyBackend.h"

#include <QString>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

class WindowsHotkeyBackend final : public HotkeyBackend {
public:
    WindowsHotkeyBackend() = default;
    ~WindowsHotkeyBackend() override;

    QString name() const override;
    bool start(const Hotkey& hotkey, Callback callback, const QString& activationId, QString* error) override;
    void stop() override;
    QString limitation() const override;

private:
    void threadMain(Hotkey hotkey);
    void finishStartup(bool ok, const QString& error);

    std::thread thread_;
    std::atomic_bool running_ = false;
    std::atomic<void*> window_ = nullptr;
    Callback callback_;

    std::mutex startupMutex_;
    std::condition_variable startupCv_;
    bool startupDone_ = false;
    bool startupOk_ = false;
    QString startupError_;
};
