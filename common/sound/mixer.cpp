#include "mixer.h"

#include <QFile>
#include <QRegularExpression>
#include <QStringList>
#include <QtGlobal>

#ifdef __FreeBSD__
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <unistd.h>
#endif

namespace Freesbee::Sound::Mixer {

// OSS mixer ioctls on /dev/mixer: left and right in 0..100, one byte each.
int volume()
{
#ifdef __FreeBSD__
    const int fd = open("/dev/mixer", O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;
    int value = 0;
    const bool ok = ioctl(fd, SOUND_MIXER_READ_VOLUME, &value) == 0;
    close(fd);
    return ok ? qMax(value & 0x7f, (value >> 8) & 0x7f) : -1;
#else
    return -1;
#endif
}

bool setVolume(int percent)
{
#ifdef __FreeBSD__
    percent = qBound(0, percent, 100);
    const int fd = open("/dev/mixer", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return false;
    int value = percent | (percent << 8);
    const bool ok = ioctl(fd, SOUND_MIXER_WRITE_VOLUME, &value) == 0;
    close(fd);
    return ok;
#else
    Q_UNUSED(percent)
    return false;
#endif
}

// A mask of muted devices, which `mixer vol.mute` reads and writes too.
int muted()
{
#if defined(__FreeBSD__) && defined(SOUND_MIXER_READ_MUTE)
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

bool setMuted(bool on)
{
#if defined(__FreeBSD__) && defined(SOUND_MIXER_WRITE_MUTE)
    const int fd = open("/dev/mixer", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        return false;
    int mask = 0;
    bool ok = ioctl(fd, SOUND_MIXER_READ_MUTE, &mask) == 0;
    if (ok) {
        mask = on ? (mask | (1 << SOUND_MIXER_VOLUME)) : (mask & ~(1 << SOUND_MIXER_VOLUME));
        ok = ioctl(fd, SOUND_MIXER_WRITE_MUTE, &mask) == 0;
    }
    close(fd);
    return ok;
#else
    Q_UNUSED(on)
    return false;
#endif
}

QString outputName()
{
    QFile file(QStringLiteral("/dev/sndstat"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return outputNameFromSndstat(QString::fromUtf8(file.read(64 * 1024)));
}

QString outputNameFromSndstat(const QString &sndstat)
{
    // pcm0: <Realtek ALC257 (0x10ec0257) (Analog)> (play/rec) default
    static const QRegularExpression line(QStringLiteral("^pcm\\d+: <(.*)>.*\\bdefault\\s*$"),
                                         QRegularExpression::MultilineOption);
    static const QRegularExpression id(QStringLiteral("\\s*\\(0x[0-9a-fA-F]+\\)"));
    const QRegularExpressionMatch match = line.match(sndstat);
    if (!match.hasMatch())
        return {};
    return match.captured(1).remove(id).simplified();
}

} // namespace Freesbee::Sound::Mixer
