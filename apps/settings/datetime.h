#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Date & Time: the system's time zone and whether ntpd keeps the clock right.
// Only reads; changes go through SystemHelper (timezone.set, ntp.set).
class DateTimeSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(DateTimeSettings)
    QML_SINGLETON

    // "America/Sao_Paulo"; "" when unknown.
    Q_PROPERTY(QString zone READ zone NOTIFY changed)
    // "São Paulo (America) — UTC−03:00", for the row.
    Q_PROPERTY(QString zoneLabel READ zoneLabel NOTIFY changed)
    // ntpd_enable in rc.conf.
    Q_PROPERTY(bool automatic READ automatic NOTIFY changed)
    // Every zone: { id, city, region, offset, label }, sorted by city.
    Q_PROPERTY(QVariantList zones READ zones CONSTANT)

public:
    explicit DateTimeSettings(QObject *parent = nullptr);

    QString zone() const { return m_zone; }
    QString zoneLabel() const;
    bool automatic() const { return m_automatic; }
    QVariantList zones() const;

    // Reads the system again, after a change.
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    QString m_zone;
    bool m_automatic = false;
    mutable QVariantList m_zones;
};
