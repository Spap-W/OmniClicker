#include "backends/InputBackend.h"

#ifdef Q_OS_WIN
#include "backends/WindowsInputBackend.h"
#else
#include "backends/EvdevMouseBackend.h"
#include "backends/UInputBackend.h"
#include "backends/X11Backend.h"

#include <fcntl.h>
#include <unistd.h>
#endif

#include <QByteArray>

namespace {

QString envLower(const char* name)
{
    return QString::fromLocal8Bit(qgetenv(name)).trimmed().toLower();
}

#ifndef Q_OS_WIN
bool hasEnv(const char* name)
{
    return !qgetenv(name).isEmpty();
}

bool uinputIsWritable()
{
    const int fd = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }
    ::close(fd);
    return true;
}

std::unique_ptr<InputBackend> waylandBackend()
{
    if (uinputIsWritable()) {
        return std::make_unique<UInputBackend>();
    }
    return std::make_unique<EvdevMouseBackend>();
}
#endif

} // namespace

QString detectedSessionType()
{
#ifdef Q_OS_WIN
    return QStringLiteral("windows");
#else
    const QString forced = envLower("OMNICLICKER_BACKEND");
    if (forced == QStringLiteral("x11") || forced == QStringLiteral("uinput") || forced == QStringLiteral("wayland")) {
        return forced;
    }

    const QString session = envLower("XDG_SESSION_TYPE");
    if (!session.isEmpty()) {
        return session;
    }

    if (hasEnv("WAYLAND_DISPLAY")) {
        return QStringLiteral("wayland");
    }

    if (hasEnv("DISPLAY")) {
        return QStringLiteral("x11");
    }

    return QStringLiteral("unknown");
#endif
}

std::unique_ptr<InputBackend> createInputBackend(QString* error)
{
#ifdef Q_OS_WIN
    Q_UNUSED(error);
    return std::make_unique<WindowsInputBackend>();
#else
    const QString forced = envLower("OMNICLICKER_BACKEND");
    const QString session = detectedSessionType();

    if (forced == QStringLiteral("x11")) {
        return std::make_unique<X11Backend>();
    }

    if (forced == QStringLiteral("uinput")) {
        return std::make_unique<UInputBackend>();
    }

    if (forced == QStringLiteral("evdev")) {
        return std::make_unique<EvdevMouseBackend>();
    }

    if (forced == QStringLiteral("wayland") || session == QStringLiteral("wayland")) {
        return waylandBackend();
    }

    if (session == QStringLiteral("x11") || hasEnv("DISPLAY")) {
        return std::make_unique<X11Backend>();
    }

    if (error) {
        *error = QStringLiteral("Unable to detect a supported display server. Set OMNICLICKER_BACKEND=x11, OMNICLICKER_BACKEND=uinput or OMNICLICKER_BACKEND=evdev to force a backend.");
    }
    return nullptr;
#endif
}
