#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Settings → Network: the computer's cable (Ethernet) ports, read without
// root from ifconfig(8), route(8), sysrc(8) and /etc/resolv.conf. Turning
// DHCP on or off for a port goes through the system helper (ethernet.dhcp).
//
// FREESBEE_NETWORK_SAMPLE=<dir> reads ifconfig.txt, route.txt, rc.txt and
// resolv.conf from that folder instead, for tests and screenshots off FreeBSD.

namespace Freesbee::Network {

struct Port
{
    QString name;          // "em0"
    bool up = false;       // UP flag
    bool plugged = false;  // "status: active"
    QString mac;
    QString ipv4;
    QStringList ipv6;      // global addresses (link-local left out)
    int speedMbps = 0;     // from the media line; 0: unknown
};

// The wired ports in `ifconfig -a` output: Ethernet media, not Wi-Fi, not
// loopback or virtual interfaces (bridges, taps, epairs, VLANs, …).
QList<Port> parseIfconfig(const QString &text);
bool isWiredName(const QString &name);
// "1000baseT <full-duplex>" → 1000; "10Gbase-T" → 10000; 0 when unknown.
int speedFromMedia(const QString &media);

struct Route
{
    QString gateway;
    QString interface;
};
// `route -n get default` output.
Route parseDefaultRoute(const QString &text);

// The nameservers in resolv.conf.
QStringList parseResolvConf(const QString &text);

// `sysrc -a` output: ifconfig_<port> values by port ("em0" → "DHCP").
QHash<QString, QString> parseIfconfigVars(const QString &text);
// Whether an ifconfig_<port> value asks for DHCP ("DHCP", "SYNCDHCP", …).
bool isDhcp(const QString &value);

} // namespace Freesbee::Network

class SettingsNetwork : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(SettingsNetwork)
    QML_SINGLETON

    // [{ name, up, plugged, mac, ipv4, ipv6 (list), speedMbps,
    //    dhcp (bool), config (the ifconfig_<port> value, "" when none) }]
    Q_PROPERTY(QVariantList ports READ ports NOTIFY changed)
    Q_PROPERTY(QString gateway READ gateway NOTIFY changed)
    Q_PROPERTY(QString gatewayInterface READ gatewayInterface NOTIFY changed)
    Q_PROPERTY(QStringList dns READ dns NOTIFY changed)
    // The first reading is done.
    Q_PROPERTY(bool loaded READ loaded NOTIFY changed)

public:
    explicit SettingsNetwork(QObject *parent = nullptr);

    QVariantList ports() const { return m_ports; }
    QString gateway() const { return m_gateway; }
    QString gatewayInterface() const { return m_gatewayInterface; }
    QStringList dns() const { return m_dns; }
    bool loaded() const { return m_loaded; }

    // Reads everything again, without blocking; `changed` when done.
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    void runNext();
    void finish();

    QString m_sample;
    bool m_busy = false;
    QList<QPair<QString, QStringList>> m_queue;
    QStringList m_outputs;

    QVariantList m_ports;
    QString m_gateway;
    QString m_gatewayInterface;
    QStringList m_dns;
    bool m_loaded = false;
};
