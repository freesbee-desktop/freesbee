#include "shellsounds.h"
#include "sounds.h"

#include <freesbee/dbus.h>
#include <sound.h>

#include <QStringList>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#endif

ShellSounds::ShellSounds(QObject *parent)
    : QObject(parent)
{
}

void ShellSounds::start()
{
#ifdef FREESBEE_HAVE_DBUS
    // The service name itself is taken by ShellMenus.
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected())
        bus.registerObject(QString::fromLatin1(Freesbee::DBus::soundsPath), this, QDBusConnection::ExportScriptableSlots);
#endif
}

bool ShellSounds::allowed(const QString &name)
{
    if (!Freesbee::Sound::validName(name))
        return false;
    // The shell's, and the names that fall back to them
    // ("battery-low-critical" finds battery-low).
    static const QStringList shell{
        QStringLiteral("audio-volume-change"), QStringLiteral("battery"), QStringLiteral("power"),
        QStringLiteral("device"), QStringLiteral("desktop"),
    };
    for (const QString &own : shell) {
        if (name == own || name.startsWith(own + QLatin1Char('-')))
            return false;
    }
    return true;
}

bool ShellSounds::Play(const QString &name)
{
    return allowed(name) && Sounds::instance()->play(name);
}
