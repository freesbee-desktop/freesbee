#include "powerstatus.h"

#include <power.h>

PowerStatus::PowerStatus(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(5 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &PowerStatus::read);
    m_timer.start();
    read();
}

void PowerStatus::setSample(bool sample)
{
    if (sample == m_sample)
        return;
    m_sample = sample;
    if (sample)
        m_timer.stop();
    else
        m_timer.start();
    read();
    emit changed();
}

void PowerStatus::read()
{
    Freesbee::Power::Battery b;
    if (m_sample) {
        b.percent = 86;
    } else {
        b = Freesbee::Power::battery();
    }
    if (b.percent != m_battery || b.onAC != m_onAC || b.charging != m_charging) {
        m_battery = b.percent;
        m_onAC = b.onAC;
        m_charging = b.charging;
        emit changed();
    }
}
