#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// The shell's event sounds: the Nectar theme (share/sounds/nectar), played
// by FreesbeeSound's player. Everything that sounds goes through play(), which
// follows Settings: sound effects on or off, their volume, and Do Not Disturb,
// which silences every sound but the low battery.
//
// Silent until start(): the shell starts it, the desktop preview does not.
class Sounds : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static Sounds *instance();
    static Sounds *create(QQmlEngine *, QJSEngine *engine);

    void start();

    // A sound by its freedesktop name; false when nothing plays (off, Do Not
    // Disturb, not in the theme, the same sound a moment ago).
    Q_INVOKABLE bool play(const QString &name);

    // Whether the volume change sound is on (Settings).
    bool volumeFeedback() const;

private:
    explicit Sounds(QObject *parent = nullptr);
    void apply();

    bool m_started = false;
};
