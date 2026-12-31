#include <freesbee/dbus.h>
#include <freesbee/sound.h>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#endif

namespace Freesbee {

void playSound(const QString &name)
{
#ifdef FREESBEE_HAVE_DBUS
    QDBusMessage call = QDBusMessage::createMethodCall(
        QString::fromLatin1(DBus::service), QString::fromLatin1(DBus::soundsPath),
        QString::fromLatin1(DBus::soundsInterface), QStringLiteral("Play"));
    call << name;
    call.setAutoStartService(false);
    QDBusConnection::sessionBus().send(call);
#else
    Q_UNUSED(name)
#endif
}

} // namespace Freesbee
