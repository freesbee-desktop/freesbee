#include "soundsettings.h"

#include <mixer.h>
#include <sound.h>

namespace Mixer = Freesbee::Sound::Mixer;

SoundSettings::SoundSettings(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(2 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &SoundSettings::refresh);
    m_timer.start();
    refresh();
}

void SoundSettings::refresh()
{
    const int volume = Mixer::volume();
    const int mute = Mixer::muted();
    const QString output = volume >= 0 ? Mixer::outputName() : QString();
    if (volume == m_volume && (mute == 1) == m_muted && (mute >= 0) == m_canMute && output == m_output)
        return;
    m_volume = volume;
    m_muted = mute == 1;
    m_canMute = mute >= 0;
    m_output = output;
    emit changed();
}

void SoundSettings::setVolume(int percent)
{
    // Moving the volume unmutes, as in the shell.
    if (m_muted)
        Mixer::setMuted(false);
    if (Mixer::setVolume(percent))
        refresh();
}

void SoundSettings::setMuted(bool muted)
{
    if (Mixer::setMuted(muted))
        refresh();
}

bool SoundSettings::preview(const QString &name, int effectsVolume)
{
    auto *player = Freesbee::Sound::Player::instance();
    player->setEnabled(true);
    player->setVolume(effectsVolume);
    return player->play(name);
}

bool SoundSettings::effects() const
{
    return Freesbee::Sound::effects;
}

int SoundSettings::effectsVolume() const
{
    return Freesbee::Sound::effectsVolume;
}

bool SoundSettings::volumeFeedback() const
{
    return Freesbee::Sound::volumeFeedback;
}
