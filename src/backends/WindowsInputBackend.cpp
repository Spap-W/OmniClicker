#include "backends/WindowsInputBackend.h"

#include "backends/WindowsError.h"
#include "backends/WindowsKeyMap.h"
#include "hotkeys/Hotkey.h"

#include <QString>

#include <windows.h>

#include <chrono>
#include <thread>
#include <vector>

namespace {

INPUT keyInput(UINT vk, bool up)
{
    INPUT input {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = static_cast<WORD>(vk);
    input.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    if (omniclicker::win32::isExtendedKey(vk)) {
        input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    }
    return input;
}

bool sendInputs(const std::vector<INPUT>& inputs, QString* error)
{
    if (inputs.empty()) {
        return true;
    }

    const UINT sent = SendInput(static_cast<UINT>(inputs.size()),
                                const_cast<INPUT*>(inputs.data()),
                                sizeof(INPUT));
    if (sent != inputs.size()) {
        if (error) {
            *error = omniclicker::win32::windowsErrorMessage(QStringLiteral("Windows blocked the synthetic input"), GetLastError());
        }
        return false;
    }
    return true;
}

void holdIfRequested(const ClickSettings& settings)
{
    const int holdMs = settings.holdMilliseconds();
    if (holdMs > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(holdMs));
    }
}

std::vector<UINT> modifierKeys(Qt::KeyboardModifiers modifiers, bool backtab)
{
    std::vector<UINT> keys;
    if (modifiers.testFlag(Qt::ControlModifier)) {
        keys.push_back(VK_CONTROL);
    }
    if (modifiers.testFlag(Qt::AltModifier)) {
        keys.push_back(VK_MENU);
    }
    if (modifiers.testFlag(Qt::ShiftModifier) || backtab) {
        keys.push_back(VK_SHIFT);
    }
    if (modifiers.testFlag(Qt::MetaModifier)) {
        keys.push_back(VK_LWIN);
    }
    return keys;
}

bool sendCustomKey(const ClickSettings& settings, QString* error)
{
    const std::optional<Hotkey> hotkey = parseHotkey(settings.customKey, error);
    if (!hotkey) {
        return false;
    }

    bool backtab = false;
    const UINT vk = omniclicker::win32::virtualKeyForQtKey(hotkey->key, &backtab);
    if (vk == 0) {
        if (error) {
            *error = QStringLiteral("The selected custom key is not supported by the Windows input backend.");
        }
        return false;
    }

    const std::vector<UINT> modifiers = modifierKeys(hotkey->modifiers, backtab);
    const int repetitions = settings.clickType == ClickType::Double ? 2 : 1;

    for (int repetition = 0; repetition < repetitions; ++repetition) {
        std::vector<INPUT> events;
        events.reserve(modifiers.size() * 2 + 2);
        for (UINT modifier : modifiers) {
            events.push_back(keyInput(modifier, false));
        }
        events.push_back(keyInput(vk, false));

        if (!sendInputs(events, error)) {
            return false;
        }

        holdIfRequested(settings);

        events.clear();
        events.push_back(keyInput(vk, true));
        for (auto it = modifiers.rbegin(); it != modifiers.rend(); ++it) {
            events.push_back(keyInput(*it, true));
        }
        if (!sendInputs(events, error)) {
            return false;
        }

        if (settings.clickType == ClickType::Double && repetition == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(35));
        }
    }

    return true;
}

bool mouseFlags(MouseButton button, DWORD* down, DWORD* up)
{
    switch (button) {
    case MouseButton::Left:
    case MouseButton::CustomKey:
        *down = MOUSEEVENTF_LEFTDOWN;
        *up = MOUSEEVENTF_LEFTUP;
        return true;
    case MouseButton::Right:
        *down = MOUSEEVENTF_RIGHTDOWN;
        *up = MOUSEEVENTF_RIGHTUP;
        return true;
    case MouseButton::Middle:
        *down = MOUSEEVENTF_MIDDLEDOWN;
        *up = MOUSEEVENTF_MIDDLEUP;
        return true;
    }

    return false;
}

bool sendMouseClick(const ClickSettings& settings, QString* error)
{
    DWORD down = 0;
    DWORD up = 0;
    if (!mouseFlags(settings.mouseButton, &down, &up)) {
        if (error) {
            *error = QStringLiteral("Unsupported mouse button.");
        }
        return false;
    }

    if (settings.positionMode == PositionMode::FixedCoordinate) {
        if (!SetCursorPos(settings.fixedPosition.x(), settings.fixedPosition.y())) {
            if (error) {
                *error = omniclicker::win32::windowsErrorMessage(QStringLiteral("Could not move the mouse cursor"), GetLastError());
            }
            return false;
        }
    }

    const int repetitions = settings.clickType == ClickType::Double ? 2 : 1;
    for (int repetition = 0; repetition < repetitions; ++repetition) {
        INPUT press {};
        press.type = INPUT_MOUSE;
        press.mi.dwFlags = down;
        if (!sendInputs({ press }, error)) {
            return false;
        }

        holdIfRequested(settings);

        INPUT release {};
        release.type = INPUT_MOUSE;
        release.mi.dwFlags = up;
        if (!sendInputs({ release }, error)) {
            return false;
        }

        if (settings.clickType == ClickType::Double && repetition == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(35));
        }
    }

    return true;
}

} // namespace

QString WindowsInputBackend::name() const
{
    return QStringLiteral("Windows SendInput");
}

bool WindowsInputBackend::initialize(QString*)
{
    return true;
}

BackendCapabilities WindowsInputBackend::capabilities() const
{
    BackendCapabilities caps;
    caps.supportsCurrentPositionClicking = true;
    caps.supportsFixedPositionClicking = true;
    caps.supportsCursorCapture = true;
    caps.limitations << QStringLiteral("Uses the Windows SendInput API.")
                     << QStringLiteral("Windows blocks synthetic input to elevated (administrator) apps unless Omni Clicker is elevated too.")
                     << QStringLiteral("Some anti-cheat protected games ignore synthetic mouse and keyboard input.");
    return caps;
}

bool WindowsInputBackend::click(const ClickSettings& settings, QString* error)
{
    if (settings.mouseButton == MouseButton::CustomKey) {
        return sendCustomKey(settings, error);
    }
    return sendMouseClick(settings, error);
}

std::optional<QPoint> WindowsInputBackend::currentPosition(QString* error)
{
    POINT point {};
    if (!GetCursorPos(&point)) {
        if (error) {
            *error = omniclicker::win32::windowsErrorMessage(QStringLiteral("Could not read the mouse cursor position"), GetLastError());
        }
        return std::nullopt;
    }
    return QPoint(point.x, point.y);
}
