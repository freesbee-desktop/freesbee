#include "sounds.h"

#include <freesbee/freesbeesettings.h>

#include <QJSEngine>

#include <sound.h>

namespace {
// Notifications' key (notifications.cpp): Do Not Disturb.
constexpr auto dndKey = "notifications/doNotDisturb";
// The one sound Do Not Disturb lets through: it is about the computer
// turning off.
constexpr auto batteryLow = "battery-low";
} // namespace

Sounds *Sounds::instance()
{
    static Sounds sounds;
    return &sounds;
}

Sounds *Sounds::create(QQmlEngine *, QJSEngine *engine)
{
    Sounds *sounds = instance();
    // The engine must not delete it: C++ code holds it too.
    engine->setObjectOwnership(sounds, QJSEngine::CppOwnership);
    return sounds;
}

Sounds::Sounds(QObject *parent)
    : QObject(parent)
{
    connect(Freesbee::Settings::instance(), &Freesbee::Settings::changed, this, &Sounds::apply);
    apply();
}

void Sounds::start()
{
    m_started = true;
    apply();
}

void Sounds::apply()
{
    using namespace Freesbee::Sound;
    const auto *settings = Freesbee::Settings::instance();
    Player *player = Player::instance();
    player->setEnabled(m_started && settings->value(QLatin1String(effectsKey), effects).toBool());
    player->setVolume(settings->value(QLatin1String(effectsVolumeKey), effectsVolume).toInt());
    player->setTheme(settings->value(QLatin1String(themeKey), QString::fromLatin1(theme)).toString());
}

bool Sounds::play(const QString &name)
{
    if (name != QLatin1String(batteryLow)
        && Freesbee::Settings::instance()->value(QLatin1String(dndKey), false).toBool())
        return false;
    return Freesbee::Sound::Player::instance()->play(name);
}

bool Sounds::volumeFeedback() const
{
    using namespace Freesbee::Sound;
    return Freesbee::Settings::instance()->value(QLatin1String(volumeFeedbackKey), Freesbee::Sound::volumeFeedback).toBool();
}
