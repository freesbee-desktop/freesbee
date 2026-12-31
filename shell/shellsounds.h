#pragma once

#include <QObject>
#include <QString>

// org.freesbee.Shell.Sounds on the session bus (freesbee/dbus.h): apps ask
// for a sound of the theme by name (Freesbee::playSound), and the shell plays
// it through Sounds, with Settings and Do Not Disturb. The shell's own sounds
// are its alone (the design guidelines): an app asking for battery-low would
// get through Do Not Disturb.
class ShellSounds : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freesbee.Shell.Sounds")

public:
    explicit ShellSounds(QObject *parent = nullptr);

    void start();

    // Whether an app may ask for this sound: a valid name, not the shell's.
    static bool allowed(const QString &name);

public slots:
    Q_SCRIPTABLE bool Play(const QString &name);
};
