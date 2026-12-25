#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Settings → Energy: the battery and the screen's brightness, read every
// couple of seconds while Settings is open, and the defaults for what happens
// when nobody uses the computer (common/power; the shell acts on them).
class Energy : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Energy)
    QML_SINGLETON

    Q_PROPERTY(int battery READ battery NOTIFY changed)          // percent, -1: no battery
    Q_PROPERTY(bool onAC READ onAC NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)
    Q_PROPERTY(int minutesLeft READ minutesLeft NOTIFY changed)  // on battery; -1: unknown
    // Capacity now against the battery's design, percent; -1: unknown.
    Q_PROPERTY(int health READ health NOTIFY changed)
    Q_PROPERTY(int brightness READ brightness NOTIFY changed)    // percent, -1: not available
    Q_PROPERTY(bool canSuspend READ canSuspend CONSTANT)

    Q_PROPERTY(int displayOffBattery READ displayOffBattery CONSTANT)
    Q_PROPERTY(int displayOffAC READ displayOffAC CONSTANT)
    Q_PROPERTY(int suspendBattery READ suspendBattery CONSTANT)
    Q_PROPERTY(int suspendAC READ suspendAC CONSTANT)
    Q_PROPERTY(bool lockOnDisplayOff READ lockOnDisplayOff CONSTANT)

public:
    explicit Energy(QObject *parent = nullptr);

    int battery() const { return m_battery; }
    bool onAC() const { return m_onAC; }
    bool charging() const { return m_charging; }
    int minutesLeft() const { return m_minutesLeft; }
    int health() const { return m_health; }
    int brightness() const { return m_brightness; }
    bool canSuspend() const;

    int displayOffBattery() const;
    int displayOffAC() const;
    int suspendBattery() const;
    int suspendAC() const;
    bool lockOnDisplayOff() const;

    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    void readHealth();

    int m_battery = -1;
    bool m_onAC = false;
    bool m_charging = false;
    int m_minutesLeft = -1;
    int m_health = -1;
    int m_brightness = -1;
    QTimer m_timer;
};
