#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QMutex>
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QThreadPool>
#include <QVector>

#include <atomic>

// Event sounds by their freedesktop names ("message-new-instant", "bell"),
// from a sound theme (Nectar, share/sounds/nectar), played on OSS.
//
// Each sound is its own short job: it opens /dev/dsp, writes the sound and
// closes it, so sounds that overlap play together (the kernel mixes them in
// virtual channels), nothing holds the device while idle, and the next sound
// goes to the default device even when that just changed. A missing or busy
// device plays nothing and says nothing. Tested in #54: about 15 ms from
// play() to sound.
namespace Freesbee::Sound {

// settings.ini, group sound.
constexpr auto effectsKey = "sound/effects";              // Play sound effects
constexpr auto effectsVolumeKey = "sound/effectsVolume";  // 0..100, a share of the main volume
constexpr auto volumeFeedbackKey = "sound/volumeFeedback"; // a drop when the volume changes
constexpr auto themeKey = "sound/theme";
constexpr bool effects = true;
constexpr int effectsVolume = 75;
constexpr bool volumeFeedback = true;
constexpr auto theme = "nectar";

// A name a sound may have: [a-z0-9-], not empty, at most 64. Names come
// from apps (a notification's sound-name), so nothing else is looked up.
bool validName(const QString &name);

// A sound theme on disk, by the freedesktop sound theme specification:
// share/sounds/<theme>/index.theme, its Directories and Inherits, in
// $XDG_DATA_HOME and $XDG_DATA_DIRS.
class Theme
{
public:
    // dataDirs: where to look ("<dir>/sounds/<theme>"); empty for the XDG
    // ones.
    explicit Theme(const QString &name, const QStringList &dataDirs = {});

    QString name() const { return m_name; }
    // The file for a name: the name, then without its last part
    // ("complete-download", then "complete"), each in the theme and then in
    // the themes it inherits. Empty when there is none.
    QString find(const QString &name) const;

    static QStringList xdgDataDirs();

private:
    void load(const QString &theme, QStringList &seen);

    QString m_name;
    QStringList m_dataDirs;
    QStringList m_dirs;   // every directory to look in, in order
};

// Decodes an Ogg Vorbis file (.oga, .ogg) to 48 kHz stereo s16 samples,
// interleaved. Empty when it can't (no libvorbisfile, another rate or
// channel count, a broken file).
QVector<qint16> decode(const QString &path);
// Whether decode() can do anything (built with libvorbisfile).
bool canDecode();

class Player : public QObject
{
    Q_OBJECT

public:
    explicit Player(QObject *parent = nullptr);
    ~Player() override;

    static Player *instance();

    // Off: play() does nothing. The shell turns it on; previews leave it off.
    void setEnabled(bool on) { m_enabled = on; }
    bool enabled() const { return m_enabled; }
    // 0..100: the share of the main volume sounds play at.
    void setVolume(int percent);
    int volume() const { return m_volume; }
    void setTheme(const QString &name, const QStringList &dataDirs = {});
    QString themeName() const { return m_theme.name(); }
    // The device ("/dev/dsp" unless FREESBEE_SOUND_DEVICE says otherwise).
    void setDevice(const QString &path) { m_device = path; }

    // Plays a sound by name, unless it is off, the name is not valid or not
    // in the theme, the same name played less than cooldownMs ago (a burst of
    // notifications makes one sound), or maxPlaying sounds are playing. True
    // when it started.
    bool play(const QString &name);

    // Waits until no sound plays (tests, and the shell when it quits).
    void waitForDone();

    static constexpr int cooldownMs = 400;
    static constexpr int maxPlaying = 4;

signals:
    // A sound started: its name and file (tests listen).
    void started(const QString &name, const QString &file);

private:
    QSharedPointer<const QVector<qint16>> samples(const QString &file);
    void output(const QVector<qint16> &pcm) const;

    bool m_enabled = false;
    int m_volume = effectsVolume;
    Theme m_theme;
    QString m_device;
    QHash<QString, QElapsedTimer> m_last;   // by name: when it last played
    QMutex m_cacheLock;
    QHash<QString, QSharedPointer<const QVector<qint16>>> m_cache;  // by file
    std::atomic<int> m_playing{0};
    QThreadPool m_pool;
};

} // namespace Freesbee::Sound
