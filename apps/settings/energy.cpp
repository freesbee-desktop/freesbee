#include "energy.h"

#include <power.h>

#include <QProcess>

namespace Idle = Freesbee::Power::Idle;

Energy::Energy(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(2 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &Energy::refresh);
    m_timer.start();
    refresh();
    readHealth();
}

void Energy::refresh()
{
    const Freesbee::Power::Battery b = Freesbee::Power::battery();
    const int brightness = Freesbee::Power::brightness();
    if (b.percent == m_battery && b.onAC == m_onAC && b.charging == m_charging
        && b.minutesLeft == m_minutesLeft && brightness == m_brightness)
        return;
    m_battery = b.percent;
    m_onAC = b.onAC;
    m_charging = b.charging;
    m_minutesLeft = b.minutesLeft;
    m_brightness = brightness;
    emit changed();
}

void Energy::setBrightness(int percent)
{
    if (Freesbee::Power::setBrightness(percent))
        refresh();
}

// acpiconf(8) -i 0 prints the first battery's design and last full capacity.
void Energy::readHealth()
{
    if (m_battery < 0)
        return;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process] {
        process->deleteLater();
        const int health = Freesbee::Power::batteryHealth(QString::fromLocal8Bit(process->readAllStandardOutput()));
        if (health != m_health) {
            m_health = health;
            emit changed();
        }
    });
    connect(process, &QProcess::errorOccurred, process, &QObject::deleteLater);
    process->start(QStringLiteral("/usr/sbin/acpiconf"), {QStringLiteral("-i"), QStringLiteral("0")});
}

bool Energy::canSuspend() const { return Freesbee::Power::canSuspend(); }
int Energy::displayOffBattery() const { return Idle::displayOffBattery; }
int Energy::displayOffAC() const { return Idle::displayOffAC; }
int Energy::suspendBattery() const { return Idle::suspendBattery; }
int Energy::suspendAC() const { return Idle::suspendAC; }
bool Energy::lockOnDisplayOff() const { return Idle::lockOnDisplayOff; }
