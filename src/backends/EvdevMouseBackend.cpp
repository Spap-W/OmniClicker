#include "backends/EvdevMouseBackend.h"

#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <thread>

#include <QDir>
#include <QFileInfo>

namespace {

QString errnoMessage(const QString& context)
{
    return QStringLiteral("%1: %2").arg(context, QString::fromLocal8Bit(std::strerror(errno)));
}

int uinputButton(MouseButton button)
{
    switch (button) {
    case MouseButton::Right:
        return BTN_RIGHT;
    case MouseButton::Middle:
        return BTN_MIDDLE;
    case MouseButton::Left:
    case MouseButton::CustomKey:
        return BTN_LEFT;
    }

    return BTN_LEFT;
}

bool bitIsSet(const unsigned long* bits, int bit)
{
    const unsigned long mask = 1UL << (bit % (8 * static_cast<int>(sizeof(long))));
    return (bits[bit / (8 * static_cast<int>(sizeof(long)))] & mask) != 0;
}

bool supportsMouseButton(int fd)
{
    unsigned long evBits[(EV_MAX + 8 * static_cast<int>(sizeof(long))) / (8 * static_cast<int>(sizeof(long)))] = {};
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evBits)), evBits) < 0 || !bitIsSet(evBits, EV_KEY)) {
        return false;
    }

    unsigned long keyBits[(KEY_MAX + 8 * static_cast<int>(sizeof(long))) / (8 * static_cast<int>(sizeof(long)))] = {};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keyBits)), keyBits) < 0) {
        return false;
    }

    return bitIsSet(keyBits, BTN_LEFT);
}

QString deviceName(int fd)
{
    char name[256] = {};
    if (ioctl(fd, EVIOCGNAME(sizeof(name)), name) < 0 || name[0] == '\0') {
        return QString();
    }
    return QString::fromLocal8Bit(name);
}

QStringList candidatePaths()
{
    QStringList paths;

    const QByteArray forced = qgetenv("OMNICLICKER_EVDEV_DEVICE");
    if (!forced.isEmpty()) {
        paths << QString::fromLocal8Bit(forced);
    }

    const QDir byId(QStringLiteral("/dev/input/by-id"));
    const QFileInfoList mouseLinks = byId.entryInfoList(
        QStringList() << QStringLiteral("*-event-mouse"),
        QDir::Files | QDir::System | QDir::NoDotAndDotDot,
        QDir::Name);
    for (const QFileInfo& info : mouseLinks) {
        paths << info.absoluteFilePath();
    }

    for (int i = 0; i < 64; ++i) {
        paths << QStringLiteral("/dev/input/event%1").arg(i);
    }

    return paths;
}

} // namespace

EvdevMouseBackend::~EvdevMouseBackend()
{
    if (fd_ >= 0) {
        close(fd_);
    }
}

QString EvdevMouseBackend::name() const
{
    if (devicePath_.isEmpty()) {
        return QStringLiteral("Wayland/evdev mouse device");
    }
    return QStringLiteral("Wayland/evdev mouse device (%1)").arg(deviceLabel_);
}

bool EvdevMouseBackend::ensureOpen(QString* error)
{
    if (fd_ >= 0) {
        return true;
    }

    const QStringList paths = candidatePaths();
    for (const QString& path : paths) {
        const int fd = ::open(path.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }
        if (!supportsMouseButton(fd)) {
            close(fd);
            continue;
        }

        fd_ = fd;
        devicePath_ = path;
        deviceLabel_ = deviceName(fd);
        if (deviceLabel_.isEmpty()) {
            deviceLabel_ = path;
        }
        return true;
    }

    if (error) {
        *error = QStringLiteral("No writable mouse device found under /dev/input. "
                                "Set OMNICLICKER_EVDEV_DEVICE to a mouse event device, "
                                "or grant write access to /dev/uinput so the virtual mouse backend can be used.");
    }
    return false;
}

bool EvdevMouseBackend::initialize(QString* error)
{
    return ensureOpen(error);
}

BackendCapabilities EvdevMouseBackend::capabilities() const
{
    BackendCapabilities caps;
    caps.supportsCurrentPositionClicking = true;
    caps.supportsFixedPositionClicking = false;
    caps.supportsCursorCapture = false;
    caps.limitations << QStringLiteral("Fallback backend: clicks are injected into an existing mouse device instead of a uinput virtual mouse.")
                     << QStringLiteral("Works without root, but clicks are dropped if a program grabs the mouse exclusively (raw-input fullscreen games).")
                     << QStringLiteral("Install the uinput rule to get the preferred virtual-mouse backend.")
                     << QStringLiteral("Custom keyboard keys cannot be sent through a mouse device; use mouse buttons only.");
    return caps;
}

bool EvdevMouseBackend::click(const ClickSettings& settings, QString* error)
{
    if (!ensureOpen(error)) {
        return false;
    }

    if (settings.positionMode == PositionMode::FixedCoordinate) {
        if (error) {
            *error = QStringLiteral("Fixed-coordinate clicking is not available through the evdev mouse fallback backend.");
        }
        return false;
    }

    if (settings.mouseButton == MouseButton::CustomKey) {
        if (error) {
            *error = QStringLiteral("Custom keyboard keys cannot be injected through a mouse device. Pick a mouse button instead.");
        }
        return false;
    }

    const int button = uinputButton(settings.mouseButton);
    const int repetitions = settings.clickType == ClickType::Double ? 2 : 1;

    for (int i = 0; i < repetitions; ++i) {
        if (!emitEvent(EV_KEY, static_cast<unsigned short>(button), 1, error) || !sync(error)) {
            return false;
        }
        if (settings.holdEnabled) {
            const int holdMs = settings.holdMilliseconds();
            if (holdMs > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(holdMs));
            }
        }
        if (!emitEvent(EV_KEY, static_cast<unsigned short>(button), 0, error) || !sync(error)) {
            return false;
        }

        if (settings.clickType == ClickType::Double && i == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(35));
        }
    }

    return true;
}

std::optional<QPoint> EvdevMouseBackend::currentPosition(QString* error)
{
    if (error) {
        *error = QStringLiteral("Wayland does not expose the global cursor position to normal applications.");
    }
    return std::nullopt;
}

bool EvdevMouseBackend::emitEvent(unsigned short type, unsigned short code, int value, QString* error)
{
    input_event event {};
    gettimeofday(&event.time, nullptr);
    event.type = type;
    event.code = code;
    event.value = value;

    const ssize_t written = write(fd_, &event, sizeof(event));
    if (written != static_cast<ssize_t>(sizeof(event))) {
        if (error) {
            *error = errnoMessage(QStringLiteral("Failed to write mouse device event to %1").arg(devicePath_));
        }
        return false;
    }

    return true;
}

bool EvdevMouseBackend::sync(QString* error)
{
    return emitEvent(EV_SYN, SYN_REPORT, 0, error);
}
