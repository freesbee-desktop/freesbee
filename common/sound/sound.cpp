#include "sound.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QtGlobal>

#include <cmath>

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#if __has_include(<sys/soundcard.h>)
#include <sys/soundcard.h>
#define FREESBEE_HAVE_OSS 1
#endif

#ifdef FREESBEE_HAVE_VORBIS
#include <vorbis/vorbisfile.h>
#endif

namespace Freesbee::Sound {

bool validName(const QString &name)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9-]{1,64}$"));
    return pattern.match(name).hasMatch();
}

// ------------------------------------------------------------------ Theme
Theme::Theme(const QString &name, const QStringList &dataDirs)
    : m_name(name)
    , m_dataDirs(dataDirs.isEmpty() ? xdgDataDirs() : dataDirs)
{
    QStringList seen;
    load(name, seen);
    // Every theme falls back to freedesktop's, as the specification says.
    if (!seen.contains(QStringLiteral("freedesktop")))
        load(QStringLiteral("freedesktop"), seen);
}

QStringList Theme::xdgDataDirs()
{
    QStringList dirs{QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)};
    QString env = qEnvironmentVariable("XDG_DATA_DIRS");
    if (env.isEmpty())
        env = QStringLiteral("/usr/local/share:/usr/share");
    dirs += env.split(QLatin1Char(':'), Qt::SkipEmptyParts);
    dirs.removeDuplicates();
    return dirs;
}

void Theme::load(const QString &theme, QStringList &seen)
{
    // Theme names are directory names: nothing that climbs out.
    if (theme.isEmpty() || theme.contains(QLatin1Char('/')) || theme.startsWith(QLatin1Char('.'))
        || seen.contains(theme) || seen.size() > 8)
        return;
    seen << theme;
    QStringList inherits;
    for (const QString &data : m_dataDirs) {
        const QString base = data + QStringLiteral("/sounds/") + theme;
        const QString index = base + QStringLiteral("/index.theme");
        if (!QFileInfo::exists(index))
            continue;
        QSettings file(index, QSettings::IniFormat);
        file.beginGroup(QStringLiteral("Sound Theme"));
        QStringList subdirs = file.value(QStringLiteral("Directories")).toStringList();
        if (subdirs.size() == 1)
            subdirs = subdirs.first().split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (QString sub : subdirs) {
            sub = sub.trimmed();
            if (!sub.isEmpty() && !sub.contains(QStringLiteral("..")))
                m_dirs << base + QLatin1Char('/') + sub;
        }
        if (inherits.isEmpty()) {
            inherits = file.value(QStringLiteral("Inherits")).toStringList();
            if (inherits.size() == 1)
                inherits = inherits.first().split(QLatin1Char(','), Qt::SkipEmptyParts);
        }
    }
    for (const QString &parent : std::as_const(inherits))
        load(parent.trimmed(), seen);
}

QString Theme::find(const QString &name) const
{
    if (!validName(name))
        return {};
    QString n = name;
    for (;;) {
        for (const QString &dir : m_dirs) {
            for (const char *ext : {".oga", ".ogg"}) {
                const QString file = dir + QLatin1Char('/') + n + QLatin1String(ext);
                if (QFileInfo::exists(file))
                    return file;
            }
        }
        const qsizetype dash = n.lastIndexOf(QLatin1Char('-'));
        if (dash <= 0)
            return {};
        n.truncate(dash);
    }
}

// ----------------------------------------------------------------- Decode
bool canDecode()
{
#ifdef FREESBEE_HAVE_VORBIS
    return true;
#else
    return false;
#endif
}

QVector<qint16> decode(const QString &path)
{
    QVector<qint16> pcm;
#ifdef FREESBEE_HAVE_VORBIS
    OggVorbis_File vf;
    if (ov_fopen(QFile::encodeName(path).constData(), &vf) != 0)
        return pcm;
    const vorbis_info *info = ov_info(&vf, -1);
    if (info && info->channels == 2 && info->rate == 48000) {
        char buffer[16384];
        int section = 0;
        for (;;) {
            const long n = ov_read(&vf, buffer, sizeof buffer, 0, 2, 1, &section);
            if (n < 0) {   // a broken file: nothing rather than half a sound
                pcm.clear();
                break;
            }
            if (n == 0)
                break;
            const auto *samples = reinterpret_cast<const qint16 *>(buffer);
            pcm.append(QList<qint16>(samples, samples + n / qsizetype(sizeof(qint16))));
            if (pcm.size() > 48000 * 2 * 10)   // ten seconds: not an event sound
                break;
        }
    }
    ov_clear(&vf);
#else
    Q_UNUSED(path)
#endif
    return pcm;
}

// ----------------------------------------------------------------- Player
Player::Player(QObject *parent)
    : QObject(parent)
    , m_theme(QString::fromLatin1(theme))
    , m_device(qEnvironmentVariable("FREESBEE_SOUND_DEVICE", QStringLiteral("/dev/dsp")))
{
    m_pool.setMaxThreadCount(maxPlaying);
    m_pool.setExpiryTimeout(5000);
}

Player::~Player()
{
    waitForDone();
}

Player *Player::instance()
{
    static Player player;
    return &player;
}

void Player::setVolume(int percent)
{
    m_volume = qBound(0, percent, 100);
}

void Player::setTheme(const QString &name, const QStringList &dataDirs)
{
    if (name == m_theme.name() && dataDirs.isEmpty())
        return;
    m_theme = Theme(name.isEmpty() ? QString::fromLatin1(theme) : name, dataDirs);
    QMutexLocker lock(&m_cacheLock);
    m_cache.clear();
}

bool Player::play(const QString &name)
{
    if (!m_enabled || m_volume == 0)
        return false;
    const QString file = m_theme.find(name);
    if (file.isEmpty())
        return false;
    QElapsedTimer &last = m_last[name];
    if (last.isValid() && last.elapsed() < cooldownMs)
        return false;
    if (m_playing.load() >= maxPlaying)
        return false;
    last.start();
    ++m_playing;
    emit started(name, file);
    const int volume = m_volume;
    m_pool.start([this, file, volume] {
        const QSharedPointer<const QVector<qint16>> pcm = samples(file);
        if (pcm && !pcm->isEmpty()) {
            if (volume >= 100) {
                output(*pcm);
            } else {
                // Perceived loudness follows a curve: 50% sounds about half.
                const double gain = std::pow(volume / 100.0, 2.0);
                QVector<qint16> scaled(pcm->size());
                for (qsizetype i = 0; i < pcm->size(); ++i)
                    scaled[i] = qint16(std::lround(pcm->at(i) * gain));
                output(scaled);
            }
        }
        --m_playing;
    });
    return true;
}

void Player::waitForDone()
{
    m_pool.waitForDone();
}

QSharedPointer<const QVector<qint16>> Player::samples(const QString &file)
{
    {
        QMutexLocker lock(&m_cacheLock);
        if (const auto found = m_cache.value(file))
            return found;
    }
    // Decoded on first use, about a millisecond a sound, then kept.
    auto pcm = QSharedPointer<const QVector<qint16>>::create(decode(file));
    QMutexLocker lock(&m_cacheLock);
    m_cache.insert(file, pcm);
    return pcm;
}

void Player::output(const QVector<qint16> &pcm) const
{
#ifdef FREESBEE_HAVE_OSS
    // Without blocking, so a busy device (virtual channels off, another
    // program holding it) or a missing one gives up at once.
    const int fd = ::open(QFile::encodeName(m_device).constData(), O_WRONLY | O_CLOEXEC | O_NONBLOCK);
    if (fd < 0)
        return;
    ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) & ~O_NONBLOCK);
    int format = AFMT_S16_LE;
    int channels = 2;
    int rate = 48000;
    // 8 fragments of 2 KiB (10.7 ms each): little waits in front of a sound.
    int fragments = (8 << 16) | 11;
    ::ioctl(fd, SNDCTL_DSP_SETFRAGMENT, &fragments);
    if (::ioctl(fd, SNDCTL_DSP_SETFMT, &format) < 0 || format != AFMT_S16_LE
        || ::ioctl(fd, SNDCTL_DSP_CHANNELS, &channels) < 0 || channels != 2
        || ::ioctl(fd, SNDCTL_DSP_SPEED, &rate) < 0 || rate != 48000) {
        ::close(fd);
        return;
    }
    const char *data = reinterpret_cast<const char *>(pcm.constData());
    qsizetype left = pcm.size() * qsizetype(sizeof(qint16));
    while (left > 0) {
        const ssize_t written = ::write(fd, data, size_t(left));
        if (written <= 0)
            break;
        data += written;
        left -= written;
    }
    ::close(fd);   // waits for the buffer to play out
#else
    Q_UNUSED(pcm)
#endif
}

} // namespace Freesbee::Sound
