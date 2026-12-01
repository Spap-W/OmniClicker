#include "hotkeys/WindowsHotkeyBackend.h"

#include "backends/WindowsError.h"
#include "backends/WindowsKeyMap.h"

#include <QString>

#include <windows.h>

#include <chrono>
#include <utility>

#ifndef MOD_NOREPEAT
#define MOD_NOREPEAT 0x4000
#endif

namespace {

constexpr int HotkeyId = 1;
constexpr UINT StopMessage = WM_APP + 0x51;

UINT windowsModifiers(Qt::KeyboardModifiers modifiers, bool backtab)
{
    UINT result = 0;
    if (modifiers.testFlag(Qt::ControlModifier)) {
        result |= MOD_CONTROL;
    }
    if (modifiers.testFlag(Qt::AltModifier)) {
        result |= MOD_ALT;
    }
    if (modifiers.testFlag(Qt::ShiftModifier) || backtab) {
        result |= MOD_SHIFT;
    }
    if (modifiers.testFlag(Qt::MetaModifier)) {
        result |= MOD_WIN;
    }
    return result;
}

} // namespace

WindowsHotkeyBackend::~WindowsHotkeyBackend()
{
    stop();
}

QString WindowsHotkeyBackend::name() const
{
    return QStringLiteral("Windows RegisterHotKey");
}

bool WindowsHotkeyBackend::start(const Hotkey& hotkey, Callback callback,
                                 const QString& activationId, QString* error)
{
    Q_UNUSED(activationId);

    if (running_.load()) {
        if (error) {
            *error = QStringLiteral("A Windows global hotkey is already registered by this profile.");
        }
        return false;
    }

    // Wait for a previous worker that has already cleared running_ to finish
    // before starting a new one, so it cannot overwrite the new state.
    if (thread_.joinable()) {
        thread_.join();
    }
    running_ = true;

    callback_ = std::move(callback);
    {
        std::lock_guard<std::mutex> lock(startupMutex_);
        startupDone_ = false;
        startupOk_ = false;
        startupError_.clear();
    }

    thread_ = std::thread(&WindowsHotkeyBackend::threadMain, this, hotkey);

    QString startupError;
    {
        std::unique_lock<std::mutex> lock(startupMutex_);
        const bool finished = startupCv_.wait_for(lock, std::chrono::seconds(3), [this]() {
            return startupDone_;
        });
        if (!finished) {
            startupError = QStringLiteral("Timed out while registering the Windows global hotkey.");
        } else if (!startupOk_) {
            startupError = startupError_;
        }
    }

    if (!startupError.isEmpty()) {
        stop();
        if (error) {
            *error = startupError;
        }
        return false;
    }

    return true;
}

void WindowsHotkeyBackend::stop()
{
    running_ = false;

    if (void* window = window_.load()) {
        PostMessageW(static_cast<HWND>(window), StopMessage, 0, 0);
    }

    if (thread_.joinable() && thread_.get_id() != std::this_thread::get_id()) {
        thread_.join();
    }

    window_ = nullptr;
    callback_ = nullptr;
}

QString WindowsHotkeyBackend::limitation() const
{
    return QStringLiteral("Hotkeys work system-wide. Windows does not deliver them while an elevated app has focus unless Omni Clicker is elevated too.");
}

void WindowsHotkeyBackend::finishStartup(bool ok, const QString& error)
{
    {
        std::lock_guard<std::mutex> lock(startupMutex_);
        startupOk_ = ok;
        startupError_ = error;
        startupDone_ = true;
    }
    startupCv_.notify_all();
}

void WindowsHotkeyBackend::threadMain(Hotkey hotkey)
{
    WNDCLASSEXW windowClass {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = DefWindowProcW;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = L"OmniClickerGlobalHotkeyWindow";

    if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        finishStartup(false, omniclicker::win32::windowsErrorMessage(
            QStringLiteral("Could not register the Windows hotkey window class"), GetLastError()));
        running_ = false;
        return;
    }

    HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"", 0,
                                  0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                  windowClass.hInstance, nullptr);
    if (!window) {
        finishStartup(false, omniclicker::win32::windowsErrorMessage(
            QStringLiteral("Could not create the Windows hotkey window"), GetLastError()));
        running_ = false;
        return;
    }
    window_ = window;

    if (!running_.load()) {
        DestroyWindow(window);
        window_ = nullptr;
        finishStartup(false, QStringLiteral("Hotkey registration was cancelled."));
        return;
    }

    bool backtab = false;
    const UINT virtualKey = omniclicker::win32::virtualKeyForQtKey(hotkey.key, &backtab);
    if (virtualKey == 0) {
        DestroyWindow(window);
        window_ = nullptr;
        finishStartup(false, QStringLiteral("The selected hotkey is not supported by the Windows backend."));
        running_ = false;
        return;
    }

    const UINT modifiers = windowsModifiers(hotkey.modifiers, backtab) | MOD_NOREPEAT;
    if (!RegisterHotKey(window, HotkeyId, modifiers, virtualKey)) {
        const DWORD code = GetLastError();
        DestroyWindow(window);
        window_ = nullptr;
        finishStartup(false, omniclicker::win32::windowsErrorMessage(
            QStringLiteral("Could not register the global hotkey (it may already be in use)"), code));
        running_ = false;
        return;
    }

    finishStartup(true, QString());

    MSG message {};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (message.message == StopMessage) {
            break;
        }
        if (message.message == WM_HOTKEY && message.wParam == HotkeyId) {
            if (callback_) {
                callback_();
            }
            continue;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    UnregisterHotKey(window, HotkeyId);
    DestroyWindow(window);
    window_ = nullptr;
    running_ = false;
}
