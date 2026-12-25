#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Bridge between the QML shell and FreeBSD: system status, the controls in
// quick settings, and launching apps. Outside FreeBSD every value reads as
// unavailable (-1 or empty), and quick settings hides what it cannot show.
class System : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Battery charge in percent, or -1 when there is no battery (acpi_battery(4)).
    Q_PROPERTY(int battery READ battery NOTIFY changed)
    // Plugged in (hw.acpi.acline), and plugged in and not full.
    Q_PROPERTY(bool onAC READ onAC NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)
    // Master volume in percent (sound(4) mixer), or -1 without a mixer.
    Q_PROPERTY(int volume READ volume NOTIFY changed)
    // Screen brightness in percent (backlight(9)), or -1 without a backlight
    // the user may change (the device needs the video group).
    Q_PROPERTY(int brightness READ brightness NOTIFY changed)
    // The Wi-Fi network a wlan(4) interface is associated with, or "".
    Q_PROPERTY(QString wifiNetwork READ wifiNetwork NOTIFY changed)
    Q_PROPERTY(QString userName READ userName CONSTANT)
    // Whether this user may shut down and restart (shutdown(8): root and the
    // operator group) and suspend (/dev/acpi: the operator group). Always
    // false outside FreeBSD, where the actions below do nothing.
    Q_PROPERTY(bool canPowerOff READ canPowerOff CONSTANT)
    Q_PROPERTY(bool canSuspend READ canSuspend CONSTANT)

public:
    explicit System(QObject *parent = nullptr);

    int battery() const { return m_battery; }
    bool onAC() const { return m_onAC; }
    bool charging() const { return m_charging; }
    int volume() const { return m_volume; }
    int brightness() const { return m_brightness; }
    QString wifiNetwork() const { return m_wifiNetwork; }
    QString userName() const;

    // Reads everything again now (quick settings calls it when it opens).
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void setBrightness(int percent);

    // Starts a program from a command line ("foot", "firefox --new-window").
    Q_INVOKABLE bool launch(const QString &command);
    // Starts a program from its argument list (program first), as read from a
    // .desktop file: no splitting, so arguments with spaces stay whole.
    Q_INVOKABLE bool run(const QStringList &argv);

    bool canPowerOff() const;
    bool canSuspend() const;

    // The session: lock the screen (freesbee-lock), suspend (locked first),
    // restart, shut down, log out (ends labwc, and so the session). Each
    // returns false when it could not start.
    Q_INVOKABLE bool lock();
    Q_INVOKABLE bool suspend();
    Q_INVOKABLE bool restart();
    Q_INVOKABLE bool shutDown();
    Q_INVOKABLE bool logOut();

signals:
    void changed();

private:
    void readWifi();
    void readPower();

    int m_battery = -1;
    bool m_onAC = false;
    bool m_charging = false;
    int m_volume = -1;
    int m_brightness = -1;
    QString m_wifiNetwork;
    QTimer m_timer;
    QTimer m_powerTimer;
};
