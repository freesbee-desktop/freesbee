#include "system.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>

#ifdef __FreeBSD__
#include <sys/types.h>
#include <sys/backlight.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <sys/sysctl.h>
#include <fcntl.h>
#include <unistd.h>
#endif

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

// OSS mixer ioctls on /dev/mixer: left and right in 0..100, one byte each.
int readVolume()
{
    const int fd = open("/dev/mixer", O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;
    int value = 0;
    const bool ok = ioctl(fd, SOUND_MIXER_READ_VOLUME, &value) == 0;
    close(fd);
    return ok ? qMax(value & 0x7f, (value >> 8) & 0x7f) : -1;
}

int readBrightness()
{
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
}
#endif

} // namespace

System::System(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(30 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &System::refresh);
    m_timer.start();
    // Plugging in the charger should show within a moment: two sysctls
    // every couple of seconds cost next to nothing.
    m_powerTimer.setInterval(2 * 1000);
    connect(&m_powerTimer, &QTimer::timeout, this, &System::readPower);
    m_powerTimer.start();
    refresh();
}

QString System::userName() const
{
    return qEnvironmentVariable("USER");
}

void System::refresh()
{
#ifdef __FreeBSD__
    readPower();
    const int volume = readVolume();
    const int brightness = readBrightness();
    if (volume != m_volume || brightness != m_brightness) {
        m_volume = volume;
        m_brightness = brightness;
        emit changed();
    }
    readWifi();
#endif
}

void System::readPower()
{
#ifdef __FreeBSD__
    const int battery = sysctlInt("hw.acpi.battery.life", -1);
    const bool onAC = battery >= 0 && sysctlInt("hw.acpi.acline", 0) == 1;
    const bool charging = onAC && battery < 100;
    if (battery != m_battery || onAC != m_onAC || charging != m_charging) {
        m_battery = battery;
        m_onAC = onAC;
        m_charging = charging;
        emit changed();
    }
#endif
}

void System::setVolume(int percent)
{
#ifdef __FreeBSD__
    percent = qBound(0, percent, 100);
    const int fd = open("/dev/mixer", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return;
    int value = percent | (percent << 8);
    const bool ok = ioctl(fd, SOUND_MIXER_WRITE_VOLUME, &value) == 0;
    close(fd);
    if (ok && percent != m_volume) {
        m_volume = percent;
        emit changed();
    }
#else
    Q_UNUSED(percent);
#endif
}

void System::setBrightness(int percent)
{
#ifdef __FreeBSD__
    // Not all the way to 0: a black screen is hard to bring back by touch.
    percent = qBound(5, percent, 100);
    const QString device = backlightDevice();
    if (device.isEmpty())
        return;
    const int fd = open(QFile::encodeName(device).constData(), O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return;
    struct backlight_props props = {};
    props.brightness = uint32_t(percent);
    const bool ok = ioctl(fd, BACKLIGHTUPDATESTATUS, &props) == 0;
    close(fd);
    if (ok && percent != m_brightness) {
        m_brightness = percent;
        emit changed();
    }
#else
    Q_UNUSED(percent);
#endif
}

// ifconfig(8) prints "ssid <name> channel ..." and "status: associated" for a
// connected wlan interface. Read without blocking the shell.
void System::readWifi()
{
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process] {
        process->deleteLater();
        const QString output = QString::fromLocal8Bit(process->readAllStandardOutput());
        QString network;
        // One block per interface: a line starting at column 0, then indented lines.
        static const QRegularExpression blockStart(QStringLiteral("^(?=\\S)"),
                                                   QRegularExpression::MultilineOption);
        static const QRegularExpression ssid(QStringLiteral("\\bssid (\"[^\"]*\"|\\S+) channel"));
        for (const QString &block : output.split(blockStart, Qt::SkipEmptyParts)) {
            if (!block.startsWith(QLatin1String("wlan")) || !block.contains(QLatin1String("status: associated")))
                continue;
            const QRegularExpressionMatch match = ssid.match(block);
            if (match.hasMatch()) {
                network = match.captured(1);
                if (network.startsWith(u'"'))
                    network = network.mid(1, network.size() - 2);
                break;
            }
        }
        if (network != m_wifiNetwork) {
            m_wifiNetwork = network;
            emit changed();
        }
    });
    connect(process, &QProcess::errorOccurred, process, &QObject::deleteLater);
    process->start(QStringLiteral("ifconfig"), {});
}

bool System::canPowerOff() const
{
#if defined(__FreeBSD__)
    return access("/sbin/shutdown", X_OK) == 0;
#else
    return false;
#endif
}

bool System::canSuspend() const
{
#if defined(__FreeBSD__)
    return access("/dev/acpi", W_OK) == 0;
#else
    return false;
#endif
}

bool System::lock()
{
    // freesbee-lock watches itself (it starts again if it crashes) and gives
    // up at once when the screen is already locked.
    return QProcess::startDetached(QStringLiteral("freesbee-lock"), {});
}

bool System::suspend()
{
    // Locks first and suspends once the screens are covered, so nothing shows
    // for a moment on waking. Already locked: it just suspends.
    if (!canSuspend())
        return false;
    return QProcess::startDetached(QStringLiteral("freesbee-lock"), {QStringLiteral("--suspend")});
}

bool System::restart()
{
    if (!canPowerOff())
        return false;
    return QProcess::startDetached(QStringLiteral("/sbin/shutdown"), {QStringLiteral("-r"), QStringLiteral("now")});
}

bool System::shutDown()
{
    if (!canPowerOff())
        return false;
    return QProcess::startDetached(QStringLiteral("/sbin/shutdown"), {QStringLiteral("-p"), QStringLiteral("now")});
}

bool System::logOut()
{
#if defined(__FreeBSD__)
    // labwc --exit ends the labwc in LABWC_PID: ours, which started the shell.
    return QProcess::startDetached(QStringLiteral("labwc"), {QStringLiteral("--exit")});
#else
    return false;
#endif
}

bool System::launch(const QString &command)
{
    return run(QProcess::splitCommand(command));
}

bool System::run(const QStringList &argv)
{
    if (argv.isEmpty())
        return false;
    // Apps start in the home directory, not wherever the shell was started.
    return QProcess::startDetached(argv.first(), argv.mid(1), QDir::homePath());
}
