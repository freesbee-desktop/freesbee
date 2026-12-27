#include "network.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>

namespace Freesbee::Network {

namespace {

// Interfaces that are not a cable port of the computer, even with Ethernet
// media: loopback, bridges, taps and tunnels, jail and VM plumbing, VLANs
// and aggregates (built on top of a real port, which is listed itself).
const QStringList virtualPrefixes = {
    QStringLiteral("lo"), QStringLiteral("bridge"), QStringLiteral("tap"), QStringLiteral("tun"),
    QStringLiteral("epair"), QStringLiteral("vlan"), QStringLiteral("lagg"), QStringLiteral("wg"),
    QStringLiteral("vm-"), QStringLiteral("gif"), QStringLiteral("gre"), QStringLiteral("stf"),
    QStringLiteral("pflog"), QStringLiteral("pfsync"), QStringLiteral("enc"), QStringLiteral("wlan"),
    QStringLiteral("ng"), QStringLiteral("vxlan"), QStringLiteral("ovpn"),
};

QByteArray readFile(const QString &path, qint64 limit = 256 * 1024)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(limit) : QByteArray();
}

} // namespace

bool isWiredName(const QString &name)
{
    static const QRegularExpression shape(QStringLiteral("^[a-z][a-z0-9_]*[0-9]+$"));
    if (name.size() > 15 || !shape.match(name).hasMatch())
        return false;
    for (const QString &prefix : virtualPrefixes) {
        if (name.startsWith(prefix))
            return false;
    }
    return true;
}

int speedFromMedia(const QString &media)
{
    // The active subtype is in parentheses when autoselected:
    // "Ethernet autoselect (1000baseT <full-duplex>)"; else right after
    // "Ethernet": "Ethernet 100baseTX <full-duplex>".
    static const QRegularExpression speed(QStringLiteral("(\\d+(?:\\.\\d+)?)(G?)base"),
                                          QRegularExpression::CaseInsensitiveOption);
    QString part = media;
    const int open = media.indexOf(u'(');
    if (open >= 0)
        part = media.mid(open + 1);
    const QRegularExpressionMatch m = speed.match(part);
    if (!m.hasMatch())
        return 0;
    const double value = m.captured(1).toDouble();
    return int(m.captured(2).isEmpty() ? value : value * 1000);
}

QList<Port> parseIfconfig(const QString &text)
{
    QList<Port> ports;
    Port current;
    bool wired = false;
    bool inside = false;
    auto close = [&] {
        if (inside && wired && isWiredName(current.name))
            ports.append(current);
        current = Port();
        wired = false;
        inside = false;
    };

    static const QRegularExpression header(QStringLiteral("^([A-Za-z0-9_.-]+): flags=[0-9a-f]+<([^>]*)>"));
    const QStringList lines = text.split(u'\n');
    for (const QString &line : lines) {
        if (line.isEmpty())
            continue;
        if (!line.at(0).isSpace()) {
            close();
            const QRegularExpressionMatch m = header.match(line);
            if (!m.hasMatch())
                continue;
            inside = true;
            current.name = m.captured(1);
            current.up = m.captured(2).split(u',').contains(QLatin1String("UP"));
            continue;
        }
        if (!inside)
            continue;
        const QStringList words = line.trimmed().split(u' ', Qt::SkipEmptyParts);
        if (words.isEmpty())
            continue;
        const QString &key = words.first();
        if (key == QLatin1String("ether") && words.size() > 1) {
            current.mac = words.at(1);
        } else if (key == QLatin1String("inet") && words.size() > 1 && current.ipv4.isEmpty()) {
            current.ipv4 = words.at(1);
        } else if (key == QLatin1String("inet6") && words.size() > 1) {
            const QString address = words.at(1).section(u'%', 0, 0);
            if (!address.startsWith(QLatin1String("fe80:"), Qt::CaseInsensitive))
                current.ipv6.append(address);
        } else if (key == QLatin1String("media:")) {
            const QString media = line.trimmed().mid(7).trimmed();
            wired = media.startsWith(QLatin1String("Ethernet")) && !media.contains(QLatin1String("802.11"));
            current.speedMbps = speedFromMedia(media);
        } else if (key == QLatin1String("status:") && words.size() > 1) {
            current.plugged = words.at(1) == QLatin1String("active");
        }
    }
    close();
    return ports;
}

Route parseDefaultRoute(const QString &text)
{
    Route route;
    const QStringList lines = text.split(u'\n');
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(QLatin1String("gateway:")))
            route.gateway = trimmed.mid(8).trimmed();
        else if (trimmed.startsWith(QLatin1String("interface:")))
            route.interface = trimmed.mid(10).trimmed();
    }
    return route;
}

QStringList parseResolvConf(const QString &text)
{
    QStringList servers;
    const QStringList lines = text.split(u'\n');
    for (const QString &line : lines) {
        const QStringList words = line.trimmed().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (words.size() >= 2 && words.first() == QLatin1String("nameserver") && !servers.contains(words.at(1)))
            servers.append(words.at(1));
    }
    return servers;
}

QHash<QString, QString> parseIfconfigVars(const QString &text)
{
    QHash<QString, QString> vars;
    static const QRegularExpression shape(QStringLiteral("^ifconfig_([A-Za-z0-9_]+): ?(.*)$"));
    const QStringList lines = text.split(u'\n');
    for (const QString &line : lines) {
        const QRegularExpressionMatch m = shape.match(line);
        if (m.hasMatch())
            vars.insert(m.captured(1), m.captured(2).trimmed());
    }
    return vars;
}

bool isDhcp(const QString &value)
{
    const QStringList words = value.split(u' ', Qt::SkipEmptyParts);
    for (const QString &word : words) {
        if (word.compare(QLatin1String("DHCP"), Qt::CaseInsensitive) == 0
            || word.compare(QLatin1String("SYNCDHCP"), Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

} // namespace Freesbee::Network

using namespace Freesbee::Network;

SettingsNetwork::SettingsNetwork(QObject *parent)
    : QObject(parent)
    , m_sample(qEnvironmentVariable("FREESBEE_NETWORK_SAMPLE"))
{
    refresh();
}

void SettingsNetwork::refresh()
{
    if (m_busy)
        return;
    m_busy = true;
    m_outputs.clear();
    if (!m_sample.isEmpty()) {
        const QDir dir(m_sample);
        for (const char *name : {"ifconfig.txt", "route.txt", "rc.txt"})
            m_outputs.append(QString::fromLocal8Bit(readFile(dir.filePath(QString::fromLatin1(name)))));
        finish();
        return;
    }
    // By absolute path; each one is quick. A missing one gives "".
    m_queue = {
        {QStringLiteral("/sbin/ifconfig"), {QStringLiteral("-a")}},
        {QStringLiteral("/sbin/route"), {QStringLiteral("-n"), QStringLiteral("get"), QStringLiteral("default")}},
        {QStringLiteral("/usr/sbin/sysrc"), {QStringLiteral("-a")}},
    };
    runNext();
}

void SettingsNetwork::runNext()
{
    if (m_queue.isEmpty()) {
        finish();
        return;
    }
    const auto [program, args] = m_queue.takeFirst();
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && code == 0;
        m_outputs.append(ok ? QString::fromLocal8Bit(process->readAllStandardOutput().left(1024 * 1024)) : QString());
        process->deleteLater();
        runNext();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_outputs.append(QString());
        process->deleteLater();
        runNext();
    });
    process->start(program, args, QIODevice::ReadOnly);
}

void SettingsNetwork::finish()
{
    const QList<Port> parsed = parseIfconfig(m_outputs.value(0));
    const Route route = parseDefaultRoute(m_outputs.value(1));
    const QHash<QString, QString> vars = parseIfconfigVars(m_outputs.value(2));
    const QString resolv = m_sample.isEmpty() ? QStringLiteral("/etc/resolv.conf")
                                              : QDir(m_sample).filePath(QStringLiteral("resolv.conf"));

    m_ports.clear();
    for (const Port &port : parsed) {
        const QString config = vars.value(port.name);
        m_ports.append(QVariantMap{
            {QStringLiteral("name"), port.name},
            {QStringLiteral("up"), port.up},
            {QStringLiteral("plugged"), port.plugged},
            {QStringLiteral("mac"), port.mac},
            {QStringLiteral("ipv4"), port.ipv4},
            {QStringLiteral("ipv6"), port.ipv6},
            {QStringLiteral("speedMbps"), port.speedMbps},
            {QStringLiteral("dhcp"), isDhcp(config)},
            {QStringLiteral("config"), config},
        });
    }
    m_gateway = route.gateway;
    m_gatewayInterface = route.interface;
    m_dns = parseResolvConf(QString::fromLocal8Bit(readFile(resolv)));
    m_loaded = true;
    m_busy = false;
    emit changed();
}
