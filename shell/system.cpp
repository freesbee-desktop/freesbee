#include "system.h"
#include "sounds.h"

#include <power.h>
#include <systemhelper.h>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>

#ifdef __FreeBSD__
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace {

#ifdef __FreeBSD__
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

bool writeVolume(int percent)
{
    const int fd = open("/dev/mixer", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return false;
    int value = percent | (percent << 8);
    const bool ok = ioctl(fd, SOUND_MIXER_WRITE_VOLUME, &value) == 0;
    close(fd);
    return ok;
}

// The kernel's mute (FreeBSD 14 and later): a mask of muted devices, which
// `mixer vol.mute` reads and writes too. 0 or 1, or -1 when there is none.
int readMute()
{
#ifdef SOUND_MIXER_READ_MUTE
    const int fd = open("/dev/mixer", O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;
    int mask = 0;
    const bool ok = ioctl(fd, SOUND_MIXER_READ_MUTE, &mask) == 0;
    close(fd);
    return ok ? ((mask & (1 << SOUND_MIXER_VOLUME)) ? 1 : 0) : -1;
#else
    return -1;
#endif
}

bool writeMute(bool muted)
{
#ifdef SOUND_MIXER_WRITE_MUTE
    const int fd = open("/dev/mixer", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return false;
    int mask = 0;
    bool ok = ioctl(fd, SOUND_MIXER_READ_MUTE, &mask) == 0;
    if (ok) {
        mask = muted ? (mask | (1 << SOUND_MIXER_VOLUME)) : (mask & ~(1 << SOUND_MIXER_VOLUME));
        ok = ioctl(fd, SOUND_MIXER_WRITE_MUTE, &mask) == 0;
    }
    close(fd);
    return ok;
#else
    Q_UNUSED(muted);
    return false;
#endif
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
    // So does the volume changed elsewhere (mixer(8), a keyboard's keys),
    // for the icon in the top bar.
    m_powerTimer.setInterval(2 * 1000);
    connect(&m_powerTimer, &QTimer::timeout, this, &System::readPower);
    connect(&m_powerTimer, &QTimer::timeout, this, &System::readSound);
    m_powerTimer.start();
    // The volume change sound, once the volume stops moving.
    m_volumeSound.setSingleShot(true);
    m_volumeSound.setInterval(250);
    connect(&m_volumeSound, &QTimer::timeout, this, [this] {
        if (!m_muted && m_volume > 0 && Sounds::instance()->volumeFeedback())
            Sounds::instance()->play(QStringLiteral("audio-volume-change"));
    });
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
    readSound();
    const int brightness = Freesbee::Power::brightness();
    if (brightness != m_brightness) {
        m_brightness = brightness;
        emit changed();
    }
    readWifi();
#endif
}

void System::readPower()
{
    const Freesbee::Power::Battery b = Freesbee::Power::battery();
    // The charger plugged in, on a computer with a battery (unplugging has
    // a sound of its own, off by default).
    if (m_powerRead && b.percent >= 0 && b.onAC && !m_onAC)
        Sounds::instance()->play(QStringLiteral("power-plug"));
    m_powerRead = true;
    if (b.percent != m_battery || b.onAC != m_onAC || b.charging != m_charging) {
        m_battery = b.percent;
        m_onAC = b.onAC;
        m_charging = b.charging;
        emit changed();
    }
}

void System::readSound()
{
#ifdef __FreeBSD__
    const int volume = readVolume();
    const int mute = readMute();
    // Without the kernel's mute, muted lasts while the level stays at the 0
    // muting set; raising it elsewhere ends it.
    const bool muted = mute >= 0 ? mute == 1 : (m_unmuteVolume >= 0 && volume == 0);
    if (mute < 0 && !muted)
        m_unmuteVolume = -1;
    if (volume != m_volume || muted != m_muted) {
        m_volume = volume;
        m_muted = muted;
        emit changed();
    }
#endif
}

void System::setVolume(int percent)
{
#ifdef __FreeBSD__
    percent = qBound(0, percent, 100);
    bool moved = false;
    if (m_muted) {
        if (!writeMute(false))
            m_unmuteVolume = -1;   // the level set below ends the stand-in mute
        m_muted = false;
        moved = true;
    }
    if (writeVolume(percent) && percent != m_volume) {
        m_volume = percent;
        moved = true;
    }
    if (moved)
        emit changed();
    m_volumeSound.start();
#else
    Q_UNUSED(percent);
#endif
}

void System::setMuted(bool muted)
{
#ifdef __FreeBSD__
    if (muted == m_muted || m_volume < 0)
        return;
    if (writeMute(muted)) {
        m_muted = muted;
        emit changed();
        return;
    }
    // No mute in this kernel: keep the level and set 0, then put it back.
    if (muted) {
        m_unmuteVolume = m_volume > 0 ? m_volume : 50;
        if (writeVolume(0)) {
            m_volume = 0;
            m_muted = true;
            emit changed();
        }
    } else {
        const int level = m_unmuteVolume > 0 ? m_unmuteVolume : 50;
        m_unmuteVolume = -1;
        if (writeVolume(level)) {
            m_volume = level;
            m_muted = false;
            emit changed();
        }
    }
#else
    Q_UNUSED(muted);
#endif
}

void System::setBrightness(int percent)
{
    if (Freesbee::Power::setBrightness(percent)) {
        percent = qBound(5, percent, 100);
        if (percent != m_brightness) {
            m_brightness = percent;
            emit changed();
        }
    }
}

// ifconfig(8) prints a block per interface: "wlan0: flags=8843<UP,…>" and
// indented lines, among them "ssid <name> channel …" and "status: associated"
// once connected. Read without blocking the shell.
void System::readWifi()
{
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process] {
        process->deleteLater();
        const WifiState state = parseWifi(QString::fromLocal8Bit(process->readAllStandardOutput()));
        // A change on its way: keep showing it until the system agrees, or
        // the helper said no (wifiPowerFinished).
        if (m_wifiPending >= 0 && state.on != bool(m_wifiPending))
            return;
        m_wifiPending = -1;
        if (state.device != m_wifiDevice || state.on != m_wifiOn || state.network != m_wifiNetwork) {
            m_wifiDevice = state.device;
            m_wifiOn = state.on;
            m_wifiNetwork = state.network;
            emit changed();
        }
    });
    connect(process, &QProcess::errorOccurred, process, &QObject::deleteLater);
    process->start(QStringLiteral("ifconfig"), {});
}

System::WifiState System::parseWifi(const QString &ifconfigOutput)
{
    WifiState state;
    static const QRegularExpression blockStart(QStringLiteral("^(?=\\S)"), QRegularExpression::MultilineOption);
    static const QRegularExpression flags(QStringLiteral("^\\S+: flags=[0-9a-fA-F]+<([^>]*)>"));
    static const QRegularExpression ssid(QStringLiteral("\\bssid (\"[^\"]*\"|\\S+) channel"));
    for (const QString &block : ifconfigOutput.split(blockStart, Qt::SkipEmptyParts)) {
        if (!block.startsWith(QLatin1String("wlan")))
            continue;
        // The first wlan interface, as the helper picks.
        state.device = true;
        const QRegularExpressionMatch f = flags.match(block);
        state.on = f.hasMatch() && f.captured(1).split(u',').contains(QLatin1String("UP"));
        if (block.contains(QLatin1String("status: associated"))) {
            const QRegularExpressionMatch match = ssid.match(block);
            if (match.hasMatch()) {
                state.network = match.captured(1);
                if (state.network.startsWith(u'"'))
                    state.network = state.network.mid(1, state.network.size() - 2);
            }
        }
        if (!state.on)
            state.network.clear();
        break;
    }
    return state;
}

void System::setWifi(bool on)
{
    if (!m_wifiDevice || on == m_wifiOn)
        return;
    if (!m_helper) {
        m_helper = new SystemHelper(this);
        connect(m_helper, &SystemHelper::finished, this,
                [this](const QString &op, bool ok, const QString &error, const QVariantMap &) {
            if (op != QLatin1String("wifi.power"))
                return;
            // Done either way: what ifconfig says now is the truth.
            m_wifiPending = -1;
            if (!ok) {
                qWarning("freesbee: Wi-Fi: %s", qPrintable(error));
                emit wifiFailed(error);
            }
            readWifi();
        });
    }
    // Show it at once; the next read confirms it (or the helper's answer
    // puts it back).
    m_wifiPending = on ? 1 : 0;
    m_wifiOn = on;
    if (!on)
        m_wifiNetwork.clear();
    emit changed();
    m_helper->run(QStringLiteral("wifi.power"), {{QStringLiteral("enabled"), on}});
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
    return Freesbee::Power::canSuspend();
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
