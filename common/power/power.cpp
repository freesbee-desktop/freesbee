#include "power.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

#ifdef __FreeBSD__
#include <sys/types.h>
#include <sys/backlight.h>
#include <sys/ioctl.h>
#include <sys/sysctl.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace Freesbee::Power {

namespace {

#ifdef __FreeBSD__
int sysctlInt(const char *name, int fallback)
{
    int value = fallback;
    size_t size = sizeof(value);
    if (sysctlbyname(name, &value, &size, nullptr, 0) != 0)
        return fallback;
    return value;
}

// The first backlight(9) device, or "".
QString backlightDevice()
{
    const QStringList devices = QDir(QStringLiteral("/dev/backlight")).entryList(QDir::System | QDir::Files);
    return devices.isEmpty() ? QString() : QStringLiteral("/dev/backlight/") + devices.first();
}
#endif

} // namespace

Battery battery()
{
    Battery b;
#ifdef __FreeBSD__
    b = batteryFromAcpi(sysctlInt("hw.acpi.battery.life", -1), sysctlInt("hw.acpi.acline", 0),
                        sysctlInt("hw.acpi.battery.state", -1), sysctlInt("hw.acpi.battery.time", -1));
#endif
    return b;
}

Battery batteryFromAcpi(int life, int acline, int state, int minutes)
{
    Battery b;
    if (life < 0)
        return b;
    b.percent = qMin(life, 100);
    b.onAC = acline == 1;
    // ACPI's own word (acpi_battery.h: 0x02 charging), not a guess from the
    // percentage: life is remaining over last full capacity, and most
    // firmware stops charging a little short of it, at 98 or 99.
    constexpr int charging = 0x02;
    b.charging = b.onAC && state >= 0 && (state & charging);
    // Plugged in, the firmware done charging and that close to full: full.
    // Further away it is a charge limit (Lenovo's conservation mode stops at
    // about 60), which stays as it is.
    if (b.onAC && !b.charging && state >= 0 && b.percent >= 95)
        b.percent = 100;
    if (!b.onAC)
        b.minutesLeft = minutes;
    return b;
}

int brightness()
{
#ifdef __FreeBSD__
    const QString device = backlightDevice();
    if (device.isEmpty())
        return -1;
    const int fd = open(QFile::encodeName(device).constData(), O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return -1;  // no permission: hide the slider rather than show one that does nothing
    struct backlight_props props = {};
    const bool ok = ioctl(fd, BACKLIGHTGETSTATUS, &props) == 0;
    close(fd);
    return ok ? int(props.brightness) : -1;
#else
    return -1;
#endif
}

bool setBrightness(int percent)
{
#ifdef __FreeBSD__
    // Not all the way to 0: a black screen is hard to bring back by touch.
    percent = qBound(5, percent, 100);
    const QString device = backlightDevice();
    if (device.isEmpty())
        return false;
    const int fd = open(QFile::encodeName(device).constData(), O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return false;
    struct backlight_props props = {};
    props.brightness = uint32_t(percent);
    const bool ok = ioctl(fd, BACKLIGHTUPDATESTATUS, &props) == 0;
    close(fd);
    return ok;
#else
    Q_UNUSED(percent);
    return false;
#endif
}

bool canSuspend()
{
#ifdef __FreeBSD__
    return access("/dev/acpi", W_OK) == 0;
#else
    return false;
#endif
}

int batteryHealth(const QString &acpiconfOutput)
{
    static const QRegularExpression design(QStringLiteral("^Design capacity:\\s*(\\d+)"),
                                           QRegularExpression::MultilineOption);
    static const QRegularExpression full(QStringLiteral("^Last full capacity:\\s*(\\d+)"),
                                         QRegularExpression::MultilineOption);
    const QRegularExpressionMatch d = design.match(acpiconfOutput);
    const QRegularExpressionMatch f = full.match(acpiconfOutput);
    if (!d.hasMatch() || !f.hasMatch())
        return -1;
    const qint64 designed = d.captured(1).toLongLong();
    const qint64 now = f.captured(1).toLongLong();
    if (designed <= 0 || now <= 0)
        return -1;
    return int(qMin<qint64>(100, (now * 100 + designed / 2) / designed));
}

} // namespace Freesbee::Power
