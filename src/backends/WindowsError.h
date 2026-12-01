#pragma once

#include <QString>

#include <windows.h>

namespace omniclicker::win32 {

inline QString windowsErrorMessage(const QString& context, DWORD code)
{
    wchar_t* buffer = nullptr;
    const DWORD length = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, 0, reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);

    QString detail;
    if (length > 0 && buffer) {
        detail = QString::fromWCharArray(buffer, static_cast<int>(length)).trimmed();
    }
    if (buffer) {
        LocalFree(buffer);
    }
    if (detail.isEmpty()) {
        detail = QStringLiteral("unknown Windows error");
    }

    return QStringLiteral("%1 (error %2): %3").arg(context).arg(code).arg(detail);
}

} // namespace omniclicker::win32
