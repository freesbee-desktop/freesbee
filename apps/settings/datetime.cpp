#include "datetime.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QLocale>
#include <QRegularExpression>
#include <QTimeZone>

#include <algorithm>

namespace {

const QStringList areas = {
    QStringLiteral("Africa"), QStringLiteral("America"), QStringLiteral("Antarctica"),
    QStringLiteral("Arctic"), QStringLiteral("Asia"), QStringLiteral("Atlantic"),
    QStringLiteral("Australia"), QStringLiteral("Europe"), QStringLiteral("Indian"),
    QStringLiteral("Pacific"),
};

QString offsetText(const QTimeZone &zone)
{
    const int seconds = zone.offsetFromUtc(QDateTime::currentDateTimeUtc());
    if (seconds == 0)
        return QStringLiteral("UTC");
    const int minutes = qAbs(seconds) / 60;
    return QStringLiteral("UTC%1%2:%3")
        .arg(seconds < 0 ? QChar(0x2212) : QChar(u'+'))
        .arg(minutes / 60, 2, 10, QChar(u'0'))
        .arg(minutes % 60, 2, 10, QChar(u'0'));
}

// The country of each zone, from zone.tab: "America/Fortaleza" → "BR".
const QHash<QString, QString> &countries()
{
    static const QHash<QString, QString> table = [] {
        QHash<QString, QString> result;
        QFile file(QStringLiteral("/usr/share/zoneinfo/zone.tab"));
        if (file.open(QIODevice::ReadOnly)) {
            for (const QByteArray &line : file.readAll().split('\n')) {
                if (line.isEmpty() || line.startsWith('#'))
                    continue;
                const QList<QByteArray> fields = line.split('\t');
                if (fields.size() >= 3)
                    result.insert(QString::fromUtf8(fields[2]), QString::fromLatin1(fields[0]));
            }
        }
        return result;
    }();
    return table;
}

QVariantMap describe(const QString &id)
{
    const QTimeZone zone(id.toUtf8());
    const QString city = id.section(u'/', -1).replace(u'_', u' ');
    // The country when known ("Brazil"), else the area ("America").
    QString region;
    const QString code = countries().value(id);
    if (!code.isEmpty()) {
        const QLocale::Territory territory = QLocale::codeToTerritory(code);
        if (territory != QLocale::AnyTerritory)
            region = QLocale::territoryToString(territory);
    }
    if (region.isEmpty() && id.contains(u'/'))
        region = id.section(u'/', 0, -2).replace(u'_', u' ');
    const QString offset = offsetText(zone);
    const QString label = region.isEmpty() ? QStringLiteral("%1 — %2").arg(city, offset)
                                           : QStringLiteral("%1 (%2) — %3").arg(city, region, offset);
    return {{QStringLiteral("id"), id}, {QStringLiteral("city"), city}, {QStringLiteral("region"), region},
            {QStringLiteral("offset"), offset}, {QStringLiteral("label"), label}};
}

// The zone tzsetup recorded (FreeBSD), or the one /etc/localtime points at.
QString readZone()
{
    QFile recorded(QStringLiteral("/var/db/zoneinfo"));
    if (recorded.open(QIODevice::ReadOnly)) {
        const QString name = QString::fromUtf8(recorded.readAll()).trimmed();
        if (!name.isEmpty())
            return name;
    }
    const QString target = QFileInfo(QStringLiteral("/etc/localtime")).symLinkTarget();
    const qsizetype at = target.indexOf(QLatin1String("zoneinfo/"));
    if (at >= 0)
        return target.mid(at + 9);
    return QString::fromUtf8(QTimeZone::systemTimeZoneId());
}

// ntpd_enable in /etc/rc.conf (the last assignment wins, as in sh).
bool readNtpEnabled()
{
    QFile rc(QStringLiteral("/etc/rc.conf"));
    if (!rc.open(QIODevice::ReadOnly))
        return false;
    static const QRegularExpression line(QStringLiteral("^\\s*ntpd_enable\\s*=\\s*\"?([A-Za-z]+)\"?"));
    bool enabled = false;
    for (const QByteArray &raw : rc.readAll().split('\n')) {
        const auto match = line.match(QString::fromUtf8(raw));
        if (match.hasMatch())
            enabled = match.captured(1).compare(QLatin1String("YES"), Qt::CaseInsensitive) == 0;
    }
    return enabled;
}

} // namespace

DateTimeSettings::DateTimeSettings(QObject *parent)
    : QObject(parent)
{
    refresh();
}

void DateTimeSettings::refresh()
{
    const QString zone = readZone();
    const bool automatic = readNtpEnabled();
    if (zone != m_zone || automatic != m_automatic) {
        m_zone = zone;
        m_automatic = automatic;
        emit changed();
    }
}

QString DateTimeSettings::zoneLabel() const
{
    return m_zone.isEmpty() ? QString() : describe(m_zone).value(QStringLiteral("label")).toString();
}

QVariantList DateTimeSettings::zones() const
{
    if (!m_zones.isEmpty())
        return m_zones;
    QList<QVariantMap> list;
    // One name per place: zone.tab's (no old aliases such as "Brazil/East"
    // or "America/Fort_Wayne"), and UTC. Without zone.tab, Qt's list.
    QStringList ids = countries().keys();
    if (!ids.isEmpty()) {
        ids.append(QStringLiteral("UTC"));
    } else {
        const QList<QByteArray> known = QTimeZone::availableTimeZoneIds();
        for (const QByteArray &raw : known)
            ids.append(QString::fromUtf8(raw));
    }
    for (const QString &id : std::as_const(ids)) {
        if (id != QLatin1String("UTC") && !areas.contains(id.section(u'/', 0, 0)))
            continue;
        if (!id.contains(u'/') && id != QLatin1String("UTC"))
            continue;
        list.append(describe(id));
    }
    std::sort(list.begin(), list.end(), [](const QVariantMap &a, const QVariantMap &b) {
        const int byCity = QString::localeAwareCompare(a.value(QStringLiteral("city")).toString(),
                                                       b.value(QStringLiteral("city")).toString());
        return byCity != 0 ? byCity < 0 : a.value(QStringLiteral("id")).toString() < b.value(QStringLiteral("id")).toString();
    });
    for (const QVariantMap &zone : std::as_const(list))
        m_zones.append(zone);
    return m_zones;
}
