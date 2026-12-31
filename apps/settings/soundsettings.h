#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Settings › Sound: the main volume and mute (the OSS mixer, read every
// couple of seconds while Settings is open, as the shell does), the output
// device's name, and the sound effects' defaults (common/sound; the shell
// follows settings.ini's [sound]). preview() plays a sound as the shell would.
class SoundSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Sound)
    QML_SINGLETON

    Q_PROPERTY(int volume READ volume NOTIFY changed)       // percent, -1: no mixer
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(bool canMute READ canMute NOTIFY changed)    // the kernel's mute
    Q_PROPERTY(QString output READ output NOTIFY changed)   // the default device's name, or ""

    Q_PROPERTY(bool effects READ effects CONSTANT)
    Q_PROPERTY(int effectsVolume READ effectsVolume CONSTANT)
    Q_PROPERTY(bool volumeFeedback READ volumeFeedback CONSTANT)

public:
    explicit SoundSettings(QObject *parent = nullptr);

    int volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    bool canMute() const { return m_canMute; }
    QString output() const { return m_output; }

    bool effects() const;
    int effectsVolume() const;
    bool volumeFeedback() const;

    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void setMuted(bool muted);
    // A sound of the theme at the effects volume given (0..100), even when
    // effects are off: the page lets you hear what you choose. False when it
    // cannot (not in the theme, just played).
    Q_INVOKABLE bool preview(const QString &name, int effectsVolume);
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    int m_volume = -1;
    bool m_muted = false;
    bool m_canMute = false;
    QString m_output;
    QTimer m_timer;
};
