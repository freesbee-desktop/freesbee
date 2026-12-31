#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// The battery for the lock screen's corner (LockScreen.qml): read straight
// from FreeBSD (Freesbee::Power, as the shell's top bar does) every few
// seconds, so plugging in the charger shows while the screen is locked.
// With sample, the preview's fixed values (86%, on battery).
class PowerStatus : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool sample READ sample WRITE setSample NOTIFY changed)
    // Charge in percent, or -1 when there is no battery (a desktop).
    Q_PROPERTY(int battery READ battery NOTIFY changed)
    Q_PROPERTY(bool onAC READ onAC NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)

public:
    explicit PowerStatus(QObject *parent = nullptr);

    bool sample() const { return m_sample; }
    void setSample(bool sample);
    int battery() const { return m_battery; }
    bool onAC() const { return m_onAC; }
    bool charging() const { return m_charging; }

signals:
    void changed();

private:
    void read();

    QTimer m_timer;
    bool m_sample = false;
    int m_battery = -1;
    bool m_onAC = false;
    bool m_charging = false;
};
